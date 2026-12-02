// The package's sound, played in the sound board's place (sound/fv2_cri.h).
#include "fv2_cri.h"
#include "hca.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fv2cri {

namespace {

constexpr uint32_t COMMAND = 0xA00000;   // the top byte every CueId in this bank carries
constexpr uint8_t BANK_CONTROL = 0x00;   // not a bank: the driver's control word (A0 00 01/02/03 clear the tracks)
constexpr uint8_t BANK_FIRST = 0x10, BANK_LAST = 0x60;   // the range 0x6025F2 accepts, and it rejects the rest

// How many data bytes a MIDI status takes, so that a byte this class does not act on still moves the
// reader along by the right amount instead of shifting everything after it.
int data_bytes(uint8_t status)
{
	switch (status & 0xF0) {
	case 0xC0: case 0xD0: return 1;
	case 0xF0: return 0;   // the game sends a bare FF (reset); nothing else of that range
	default: return 2;     // 8n 9n An Bn En
	}
}

} // namespace

Sound::Sound() = default;

Sound::~Sound()
{
	if (worker_.joinable()) worker_.join();
}

bool Sound::load(const std::string &folder, std::string &error)
{
	folder_ = folder;
	return bank_.load(folder + "/fv2.acb", folder + "/fv2.awb", error);
}

void Sound::reset()
{
	if (worker_.joinable()) worker_.join();
	worker_running_ = false;
	std::lock_guard<std::mutex> lk(m_);
	playing_.reset();
	decoded_.reset();
	for (Voice &v : voices_) { v.clip.reset(); v.at = 0; }
	at_ = 0;
	limit_ = 1.0;
	wanted_ = decoding_ = -1;
	status_ = 0;
	args_ = 0;
	counts_ = Counts();
	unknown_.clear();
}

void Sound::set_volumes(float music, float effects)
{
	std::lock_guard<std::mutex> lk(m_);
	music_vol_ = music;
	effects_vol_ = effects;
}

Sound::Counts Sound::counts() const
{
	std::lock_guard<std::mutex> lk(m_);
	return counts_;
}

std::vector<std::string> Sound::unknown_report() const
{
	std::lock_guard<std::mutex> lk(m_);
	std::vector<std::pair<uint32_t, int>> v = unknown_;
	std::sort(v.begin(), v.end(), [](const std::pair<uint32_t, int> &a, const std::pair<uint32_t, int> &b) {
		return a.second > b.second;
	});
	std::vector<std::string> out;
	for (const auto &e : v) {
		char line[64];
		snprintf(line, sizeof line, "%02X:%02X x%d", e.first >> 8, e.first & 0xFF, e.second);
		out.push_back(line);
	}
	return out;
}

void Sound::midi_in(uint8_t byte)
{
	if (byte >= 0x80) {
		status_ = byte;
		args_ = 0;
		if (byte == 0xFF) { stop_music(); status_ = 0; }   // the reset the game sends at power-on
		return;
	}
	if (status_ == 0) return;
	if (args_ < 2) arg_[args_] = byte;
	args_++;
	if (args_ < data_bytes(status_)) return;
	args_ = 0;   // (the status stays: the game may send another pair under it, as MIDI allows)

	if ((status_ & 0xF0) != 0xA0) return;   // the game's own protocol is the A commands and nothing else
	const uint8_t bank = arg_[0], index = arg_[1];

	if (bank == BANK_CONTROL) {
		// A0 00 01, 02 and 03 are all three control words, and all three clear the sequencer's tracks at
		// 0x300-0x370 (read out of the arcade sound driver: the word compare cmpi.w #$A000). Here the music
		// is a recorded stream rather than a sequence, so clearing the tracks is stopping it.
		stop_music();
		std::lock_guard<std::mutex> lk(m_);
		counts_.stops++;
		return;
	}

	// A BANK THE ARCADE'S OWN DRIVER REFUSES, and so this does. 0x6025F2 offsets the bank by 0x10 and
	// rejects anything below 0x10 or at 0x60 and above, before it looks at its tables at all -- so a byte
	// in that range asks the board for nothing, and a cue missing for it is not a gap in the package. The
	// game does send a few: measured over a fight played from the package the 2026-12-02, six A1 0B 02 and
	// one A0 03 60 out of 884 commands, and nothing else outside the range.
	if (bank < BANK_FIRST || bank >= BANK_LAST) {
		std::lock_guard<std::mutex> lk(m_);
		counts_.rejected++;
		return;
	}

	// The command, looked up as the cue id it is. The channel is left out: all 595 ids in this bank carry
	// 0xA0, so the bank and the index are what name a sound, and the channel only told the arcade's driver
	// which of its own objects to play it on.
	const int cue = bank_.cue_by_id(COMMAND | uint32_t(bank) << 8 | index);
	cri::Wave w;
	if (cue >= 0 && !bank_.wave_of_cue(cue, w)) {
		// A cue with no waveform is a command, not a sound: the twelve of them in this bank are named
		// <sound>_off, and they tell a sound that loops -- the bicycle, the fire, the waterfall, the
		// helicopter -- to stop. Which sound is read off the name, and that is an inference from the
		// naming, not something the tables say.
		const std::string &n = bank_.cue_name(cue);
		if (n.size() > 4 && n.compare(n.size() - 4, 4, "_off") == 0) {
			const int base = bank_.cue_by_name(n.substr(0, n.size() - 4));
			std::lock_guard<std::mutex> lk(m_);
			counts_.stops++;
			for (Voice &v : voices_)
				if (v.clip && v.clip->cue == base) { v.clip.reset(); v.at = 0; }
			return;
		}
	}
	if (cue < 0 || !bank_.wave_of_cue(cue, w)) {
		std::lock_guard<std::mutex> lk(m_);
		counts_.unknown_commands++;
		const uint32_t key = uint32_t(bank) << 8 | index;
		for (auto &e : unknown_) if (e.first == key) { e.second++; return; }
		unknown_.push_back({ key, 1 });
		return;
	}
	if (w.streaming) start_music(cue);   // one of the twenty pieces in fv2.awb
	else play_sound(cue);
}

// A cue's bytes turned into what run() mixes: 44.1 kHz stereo. The bank's effects are mono at 22050 Hz,
// so they are stepped up and doubled here, once, when the cue is first asked for.
std::shared_ptr<Sound::Clip> Sound::decode_cue(int cue)
{
	cri::Wave w;
	hca::Info info;
	std::vector<int16_t> pcm;
	if (!bank_.wave_of_cue(cue, w) || !hca::decode(w.hca, w.size, info, pcm) || info.channels < 1) {
		fprintf(stderr, "the package's cue %d (%s): %s\n", cue, bank_.cue_name(cue).c_str(),
		        info.why.empty() ? "no waveform for it" : info.why.c_str());
		return nullptr;
	}
	auto c = std::make_shared<Clip>();
	c->cue = cue;
	const size_t frames = info.samples;
	const double step = double(info.rate) / 44100.0;
	const size_t out_frames = step > 0 ? size_t(double(frames) / step) : 0;
	c->pcm.resize(out_frames * 2);
	for (size_t i = 0; i < out_frames; i++) {
		const size_t src = std::min(size_t(double(i) * step), frames ? frames - 1 : 0);
		const size_t at = src * size_t(info.channels);
		const int16_t l = at < pcm.size() ? pcm[at] : 0;
		const int16_t r = info.channels > 1 && at + 1 < pcm.size() ? pcm[at + 1] : l;
		c->pcm[i * 2] = l;
		c->pcm[i * 2 + 1] = r;
	}
	if (info.looping) {
		c->looping = true;
		c->loop_start = size_t(double(info.loop_start) / step);
		c->loop_end = std::min(size_t(double(info.loop_end) / step), out_frames);
		if (c->loop_start >= c->loop_end) c->looping = false;
	}
	return c;
}

void Sound::play_sound(int cue)
{
	std::shared_ptr<Clip> clip;
	{
		std::lock_guard<std::mutex> lk(m_);
		counts_.sounds_started++;
		auto it = sounds_.find(cue);
		if (it != sounds_.end()) clip = it->second;
	}
	if (!clip) {
		clip = decode_cue(cue);   // a fraction of a second of mono: decoded where it is asked for
		if (!clip) return;
		std::lock_guard<std::mutex> lk(m_);
		sounds_[cue] = clip;
	}
	std::lock_guard<std::mutex> lk(m_);
	// A free voice, or else the one furthest through what it was playing: the arcade board, with five
	// objects and a fixed slot each, takes a new sound over an old one too.
	Voice *take = nullptr;
	double most = -1;
	for (Voice &v : voices_) {
		if (!v.clip) { take = &v; break; }
		const size_t frames = v.clip->pcm.size() / 2;
		const double through = frames ? double(v.at) / double(frames) : 1.0;
		if (through > most) { most = through; take = &v; }
	}
	if (!take) return;
	take->clip = clip;
	take->at = 0;
}

void Sound::stop_music()
{
	std::lock_guard<std::mutex> lk(m_);
	playing_.reset();
	at_ = 0;
	wanted_ = -1;
}

void Sound::start_music(int cue)
{
	{
		std::lock_guard<std::mutex> lk(m_);
		counts_.music_started++;
		if (decoding_ == cue) return;                             // already on its way
		if (playing_ && playing_->cue == cue) { at_ = 0; return; } // asked for again: from the top
		wanted_ = cue;
	}
	if (worker_.joinable()) {
		if (worker_running_) return;   // one decode at a time; a later request is taken on the next ask
		worker_.join();
	}
	{
		std::lock_guard<std::mutex> lk(m_);
		decoding_ = wanted_;
		worker_running_ = true;
	}
	worker_ = std::thread([this, cue] {
		std::shared_ptr<Clip> c = decode_cue(cue);
		std::lock_guard<std::mutex> lk(m_);
		decoded_ = c;
		decoding_ = -1;
		worker_running_ = false;
	});
}

void Sound::take_decoded()
{
	if (!decoded_) return;
	// Only if it is still the one wanted: the game may have changed its mind while it was decoding.
	if (wanted_ < 0 || decoded_->cue == wanted_) {
		playing_ = decoded_;
		at_ = 0;
	}
	decoded_.reset();
}

void Sound::run(double seconds, std::vector<int16_t> &out)
{
	// The frames this slice is worth, carrying the remainder so that the board's 57.5 frames a second come
	// to exactly 44100 samples a second over time.
	static thread_local double carry = 0;
	carry += seconds * 44100.0;
	const size_t n = size_t(carry);
	carry -= double(n);
	if (n == 0) return;

	const size_t base = out.size();
	out.resize(base + n * 2, 0);

	std::lock_guard<std::mutex> lk(m_);
	take_decoded();

	// The music and every voice are summed in floating point, normalised to +-1 as the sound board's
	// own mix is, and the limiter below is passed the sum. Clamping each voice as it went in was what
	// made this bank crackle: its music is mastered to full scale, so the sum left the ceiling at the
	// first effect and the clamp cut the tops off square.
	acc_.assign(n * 2, 0.0);

	auto mix = [&](const Clip &c, size_t &at, double v, bool loop) {
		const size_t frames = c.pcm.size() / 2;
		const double g = v / 32768.0;
		for (size_t i = 0; i < n; i++) {
			if (loop && c.looping && at >= c.loop_end) at = c.loop_start;
			if (at >= frames) {
				if (!loop || !c.looping) return false;   // done: the voice is free again
				at = c.loop_start;
			}
			acc_[i * 2] += double(c.pcm[at * 2]) * g;
			acc_[i * 2 + 1] += double(c.pcm[at * 2 + 1]) * g;
			at++;
		}
		return true;
	};

	if (playing_ && !playing_->pcm.empty()) {
		if (!mix(*playing_, at_, music_vol_ * gain, true) && !playing_->looping) playing_.reset();
	}
	for (Voice &v : voices_) {
		if (!v.clip || v.clip->pcm.empty()) continue;
		// A sound that carries loop bounds of its own keeps going until its _off command comes, which is
		// how the ambiences work; everything else plays once and frees its voice.
		if (!mix(*v.clip, v.at, effects_vol_ * gain, v.clip->looping)) { v.clip.reset(); v.at = 0; }
	}

	// The same peak limiter the sound board uses, with the same ceiling and the same release
	// (src/sound/soundboard.cpp): the loudest moments are held under -1 dBFS and come back over about
	// a tenth of a second, so what used to be a square-topped crackle is now a dip nobody hears.
	constexpr double CEILING = 0.891, RELEASE = 1.0 / (0.1 * 44100);
	for (size_t i = 0; i < n; i++) {
		double l = acc_[i * 2], r = acc_[i * 2 + 1];
		const double peak = std::max(std::fabs(l), std::fabs(r));
		const double want = peak > CEILING ? CEILING / peak : 1.0;
		limit_ = want < limit_ ? want : limit_ + (want - limit_) * RELEASE;
		l *= limit_;
		r *= limit_;
		int16_t &ol = out[base + i * 2], &orr = out[base + i * 2 + 1];
		ol = int16_t(std::clamp(long(ol) + std::lround(l * 32768.0), -32768l, 32767l));
		orr = int16_t(std::clamp(long(orr) + std::lround(r * 32768.0), -32768l, 32767l));
	}
}

} // namespace fv2cri
