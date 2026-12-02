// The package's sound driven by what the game actually sent, without the game.
//
//   play_midi <sound folder> <midi log> <out.wav> [--seconds N]
//
// The MIDI log is the one vf3run writes with VF3_MIDI_LOG: one line per byte, "<frame> <hex byte>". This
// feeds those bytes to fv2cri::Sound at the frame they were sent, runs the mix a frame at a time at the
// board's own rate, and writes what comes out. So a run of the attract loop can be listened to exactly as
// the port would play it -- the right piece, starting at the right moment, looping where the stream says.
#include "../../src/sound/fv2_cri.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr double FRAME_HZ = 57.52416;   // the board's frame, as the host has it

bool write_wav(const std::string &path, const std::vector<int16_t> &pcm)
{
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) return false;
	const uint32_t data_bytes = uint32_t(pcm.size() * sizeof(int16_t)), rate = 44100, byte_rate = 44100 * 2 * 2;
	const uint16_t ch = 2, align = 4, bits = 16, tag = 1;
	const uint32_t riff = 36 + data_bytes, fmt_size = 16;
	fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVE", 1, 4, f);
	fwrite("fmt ", 1, 4, f); fwrite(&fmt_size, 4, 1, f);
	fwrite(&tag, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&rate, 4, 1, f);
	fwrite(&byte_rate, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
	fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
	fwrite(pcm.data(), 1, data_bytes, f);
	fclose(f);
	return true;
}

} // namespace

int main(int argc, char **argv)
{
	if (argc < 4) {
		fprintf(stderr, "usage: play_midi <sound folder> <midi log> <out.wav> [--seconds N]\n");
		return 2;
	}
	const std::string folder = argv[1], log = argv[2], out_path = argv[3];
	double seconds = 0;
	for (int i = 4; i < argc; i++)
		if (std::string(argv[i]) == "--seconds" && i + 1 < argc) seconds = atof(argv[++i]);

	fv2cri::Sound sound;
	std::string error;
	if (!sound.load(folder, error)) { fprintf(stderr, "play_midi: %s\n", error.c_str()); return 1; }

	// the log, by frame
	std::multimap<uint64_t, uint8_t> bytes;
	FILE *f = fopen(log.c_str(), "r");
	if (!f) { fprintf(stderr, "play_midi: can't read %s\n", log.c_str()); return 1; }
	unsigned long long frame = 0;
	unsigned value = 0;
	while (fscanf(f, "%llu %x", &frame, &value) == 2) bytes.insert({ frame, uint8_t(value) });
	fclose(f);
	if (bytes.empty()) { fprintf(stderr, "play_midi: no MIDI in %s\n", log.c_str()); return 1; }

	const uint64_t last = bytes.rbegin()->first;
	const uint64_t frames = seconds > 0 ? uint64_t(seconds * FRAME_HZ) : last + uint64_t(20 * FRAME_HZ);
	printf("%llu bytes of MIDI, the last at frame %llu; playing %llu frames (%.0f s)\n",
	       (unsigned long long)bytes.size(), (unsigned long long)last, (unsigned long long)frames,
	       double(frames) / FRAME_HZ);

	std::vector<int16_t> pcm;
	int music_was = 0;
	for (uint64_t fr = 0; fr < frames; fr++) {
		for (auto it = bytes.lower_bound(fr); it != bytes.upper_bound(fr); ++it) sound.midi_in(it->second);
		sound.run(1.0 / FRAME_HZ, pcm);
		// A piece of music is decoded on a thread of its own, and this tool runs far faster than the
		// board does: where the game has whole real seconds between its frames, here there are none, so
		// a frame that ASKED FOR A PIECE OF MUSIC waits for the decode to land. The port does not wait --
		// it simply starts the piece a moment later, which is a moment of the game's own time.
		//
		// Only music waits. An effect is decoded where it is asked for, with no thread to wait for, and a
		// fight asks for hundreds of them: waiting on each turned a run of a few seconds into a quarter of
		// an hour, and waited for nothing.
		const int music_now = sound.counts().music_started;
		if (music_now != music_was) {
			music_was = music_now;
			std::this_thread::sleep_for(std::chrono::milliseconds(1500));
		}
	}

	const fv2cri::Sound::Counts c = sound.counts();
	printf("music asked for %d time(s), %d stop(s), %d out of the driver's own range, "
	       "%d command(s) with no cue of their own\n",
	       c.music_started, c.stops, c.rejected, c.unknown_commands);
	for (const std::string &s : sound.unknown_report()) printf("    not named yet: %s\n", s.c_str());

	int peak = 0;
	for (int16_t s : pcm) { const int a = s < 0 ? -int(s) : int(s); if (a > peak) peak = a; }
	printf("%zu stereo frames, peak %d\n", pcm.size() / 2, peak);
	if (!write_wav(out_path, pcm)) { fprintf(stderr, "play_midi: can't write %s\n", out_path.c_str()); return 1; }
	printf("written to %s\n", out_path.c_str());
	return peak > 0 ? 0 : 1;
}
