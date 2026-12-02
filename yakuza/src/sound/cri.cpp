// The reader of fv2.acb and fv2.awb (sound/cri.h).
//
// The @UTF tables are read with vgmstream's own reader (third_party/criutf), which is C: it is included
// here through extern "C", and served from memory by third_party/streamfile.h. Nothing of the format is
// written here that the reader already knows -- what this file holds is the way THIS package is laid out,
// and that was measured on the file itself.
#include "cri.h"

#include <cstdio>
#include <cstring>

extern "C" {
#include "../../third_party/criutf/cri_utf.h"
}

namespace {

bool read_whole(const std::string &path, std::vector<uint8_t> &out, std::string &error)
{
	FILE *f = fopen(path.c_str(), "rb");
	if (!f) { error = path + ": can't open it"; return false; }
	fseek(f, 0, SEEK_END);
	const long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (n <= 0) { fclose(f); error = path + ": empty"; return false; }
	out.resize(size_t(n));
	const size_t got = fread(out.data(), 1, out.size(), f);
	fclose(f);
	if (got != out.size()) { error = path + ": short read"; return false; }
	return true;
}

uint32_t be32(const uint8_t *p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
uint32_t le32(const uint8_t *p) { return uint32_t(p[3]) << 24 | uint32_t(p[2]) << 16 | uint32_t(p[1]) << 8 | p[0]; }

const std::string NO_NAME;

} // namespace

namespace cri {

// AFS2, as both archives here have it:
//   0x00 "AFS2"; 0x04 the kind (2); 0x05 how many bytes an offset takes (4); 0x06-0x07 how many an id takes
//   (4 here, which is why the ids start at 0x10 and not before); 0x08 how many entries; 0x0C what the
//   offsets are rounded up to (0x20).
// Then the ids, then one offset per entry PLUS one for the end, all from the head of the archive. An
// entry starts at its offset rounded up to the alignment and ends where the next one's offset says --
// which is why the end offset is there.
bool afs2_entries(const uint8_t *data, size_t size, std::vector<std::pair<size_t, size_t>> &out,
                  std::string &error)
{
	out.clear();
	if (size < 0x10 || memcmp(data, "AFS2", 4) != 0) { error = "not an AFS2 archive"; return false; }
	const unsigned offset_size = data[5];
	const unsigned id_size = data[6] ? data[6] : 2;
	const uint32_t count = le32(data + 8);
	const uint32_t align = le32(data + 12);
	if (offset_size != 4 || (id_size != 2 && id_size != 4)) { error = "an AFS2 laid out some other way"; return false; }
	if (count == 0 || count > 0x10000 || align == 0 || align > 0x1000) { error = "AFS2: counts out of range"; return false; }

	const size_t ids_at = 0x10;
	const size_t offs_at = ids_at + size_t(count) * id_size;
	if (offs_at + size_t(count + 1) * 4 > size) { error = "AFS2: the tables run past the end"; return false; }

	out.resize(count);
	for (uint32_t i = 0; i < count; i++) {
		const size_t raw = le32(data + offs_at + size_t(i) * 4);
		const size_t end = le32(data + offs_at + size_t(i + 1) * 4);
		const size_t at = (raw + align - 1) / align * align;
		if (at > size || end > size || end < at) { error = "AFS2: an entry lies outside the archive"; return false; }
		// The id the entry carries is its own index in this package (measured: 0..19 in fv2.awb, in order),
		// so the entry's place IS its id and no reordering is needed.
		out[i] = { at, end - at };
	}
	return true;
}

const std::string &Bank::cue_name(int cue) const
{
	return cue >= 0 && cue < int(cues_.size()) ? cues_[size_t(cue)] : NO_NAME;
}

int Bank::cue_by_name(const std::string &name) const
{
	for (size_t i = 0; i < cues_.size(); i++)
		if (cues_[i] == name) return int(i);
	return -1;
}

uint32_t Bank::cue_id(int cue) const
{
	return cue >= 0 && cue < int(cue_id_.size()) ? cue_id_[size_t(cue)] : 0;
}

int Bank::cue_by_id(uint32_t id) const
{
	for (size_t i = 0; i < cue_id_.size(); i++)
		if (cue_id_[i] == id) return int(i);
	return -1;
}

bool Bank::load(const std::string &acb, const std::string &awb, std::string &error)
{
	cues_.clear(); cue_wave_.clear(); waves_.clear(); memory_at_.clear(); stream_at_.clear();
	if (!read_whole(acb, acb_, error)) return false;

	sf_memoire_t sf;
	sf_memoire_init(&sf, acb_.data(), acb_.size());
	int rows = 0;
	utf_context *acb_utf = utf_open(&sf.sf, 0, &rows, nullptr);
	if (!acb_utf || rows < 1) { if (acb_utf) utf_close(acb_utf); error = acb + ": no @UTF table in it"; return false; }

	// The .acb's one row holds the other tables as binary columns, each an @UTF of its own.
	struct Sub { const char *name; uint32_t at, size; utf_context *utf; int rows; };
	Sub subs[] = { { "CueNameTable", 0, 0, nullptr, 0 }, { "CueTable", 0, 0, nullptr, 0 },
	               { "SynthTable", 0, 0, nullptr, 0 }, { "WaveformTable", 0, 0, nullptr, 0 },
	               { "SequenceTable", 0, 0, nullptr, 0 } };
	bool ok = true;
	for (Sub &s : subs) {
		if (!utf_query_data(acb_utf, 0, s.name, &s.at, &s.size) || s.size == 0) {
			error = acb + ": no " + s.name + " in it";
			ok = false;
			break;
		}
		s.utf = utf_open(&sf.sf, s.at, &s.rows, nullptr);
		if (!s.utf) { error = acb + ": " + s.name + " is not a table"; ok = false; break; }
	}
	uint32_t awb_at = 0, awb_size = 0;
	const bool has_memory_awb = ok && utf_query_data(acb_utf, 0, "AwbFile", &awb_at, &awb_size) && awb_size > 0;

	if (ok) {
		utf_context *names = subs[0].utf, *cue_t = subs[1].utf, *synth = subs[2].utf, *wave = subs[3].utf,
		            *sequence = subs[4].utf;

		// The waveforms. EncodeType 2 is HCA on this package (measured: all 360 rows).
		waves_.resize(size_t(subs[3].rows));
		for (int i = 0; i < subs[3].rows; i++) {
			uint16_t mem = 0, str = 0, rate_hi = 0;
			uint8_t ch = 0, streaming = 0;
			uint32_t samples = 0, rate = 0;
			utf_query_u16(wave, i, "MemoryAwbId", &mem);
			utf_query_u16(wave, i, "StreamAwbId", &str);
			utf_query_u8(wave, i, "NumChannels", &ch);
			utf_query_u8(wave, i, "Streaming", &streaming);
			utf_query_u32(wave, i, "NumSamples", &samples);
			// SamplingRate is a 16-bit column here (44100 fits); another package could have it 32-bit.
			if (utf_query_u16(wave, i, "SamplingRate", &rate_hi)) rate = rate_hi;
			else utf_query_u32(wave, i, "SamplingRate", &rate);
			waves_[size_t(i)] = { mem, str, ch, int(rate), int(samples), streaming };
		}

		// The cues, by name, and the waveform each one reaches.
		cues_.resize(size_t(subs[1].rows));
		cue_id_.assign(size_t(subs[1].rows), 0);
		cue_wave_.assign(size_t(subs[1].rows), -1);
		for (int i = 0; i < subs[0].rows; i++) {
			const char *n = nullptr;
			uint16_t index = 0;
			if (utf_query_string(names, i, "CueName", &n) && n && utf_query_u16(names, i, "CueIndex", &index)
			    && index < cues_.size())
				cues_[index] = n;
		}
		for (int cue = 0; cue < subs[1].rows; cue++) {
			uint8_t type = 0;
			uint16_t ref = 0;
			uint32_t id = 0;
			if (utf_query_u32(cue_t, cue, "CueId", &id)) cue_id_[size_t(cue)] = id;
			if (!utf_query_u8(cue_t, cue, "ReferenceType", &type) || !utf_query_u16(cue_t, cue, "ReferenceIndex", &ref))
				continue;
			if (type == 1) {   // straight at a waveform (not how this package does it, kept for the format)
				if (ref < waves_.size()) cue_wave_[size_t(cue)] = ref;
				continue;
			}

			// Type 3 -- which is what all 595 cues here are -- points at a SEQUENCE, and the sequence's
			// first track is what carries the sound. The track's own row says EventIndex, and in this
			// package that is the row's own number for all 590 of them, with SynthTable holding exactly
			// one row per track: so track N's sound is synth N.
			//
			// THIS WAS WORTH GETTING RIGHT: reading the cue's ReferenceIndex as a synth directly -- which
			// it looks like, since cue 7 does land on synth 7 -- gives the WRONG sound for 190 of the 595,
			// a neighbour's. What settles it is the cue's own Length: through the sequence and its track,
			// 548 of the 555 cues that declare one match the waveform's length to within a millisecond
			// and a half.
			int from = -1;
			if (type == 2) {
				from = ref;
			} else if (type == 3 && ref < uint16_t(subs[4].rows)) {
				uint16_t tracks = 0;
				uint32_t ti = 0, tn = 0;
				if (!utf_query_u16(sequence, ref, "NumTracks", &tracks) || tracks == 0) continue;
				if (!utf_query_data(sequence, ref, "TrackIndex", &ti, &tn) || tn < 2 || ti + tn > acb_.size()) continue;
				from = int(uint32_t(acb_[ti]) << 8 | acb_[ti + 1]);
			}
			if (from < 0 || from >= subs[2].rows) continue;

			// SynthTable.ReferenceItems: pairs of big-endian 16-bit words, (kind, index); kind 1 is a
			// waveform. A cue with no pair at all is not broken -- the twelve of them here are the
			// commands whose names end in _off, which tell a sound that loops to stop.
			uint32_t at = 0, n = 0;
			if (!utf_query_data(synth, from, "ReferenceItems", &at, &n) || n < 4 || at + n > acb_.size()) continue;
			const uint8_t *p = acb_.data() + at;
			const uint32_t kind = uint32_t(p[0]) << 8 | p[1], index = uint32_t(p[2]) << 8 | p[3];
			if (kind == 1 && index < waves_.size()) cue_wave_[size_t(cue)] = int(index);
		}
	}

	for (Sub &s : subs) if (s.utf) utf_close(s.utf);
	utf_close(acb_utf);
	if (!ok) return false;

	// The archive inside the .acb: the effects and the voices.
	if (has_memory_awb && awb_at + awb_size <= acb_.size()) {
		std::string why;
		std::vector<std::pair<size_t, size_t>> e;
		if (afs2_entries(acb_.data() + awb_at, awb_size, e, why)) {
			memory_awb_at_ = awb_at;
			memory_at_.resize(e.size());
			for (size_t i = 0; i < e.size(); i++) memory_at_[i] = { e[i].first, e[i].second };
		}
	}

	// The archive beside it: the music. Missing is not an error -- the effects still play.
	if (!awb.empty()) {
		std::string why;
		if (read_whole(awb, awb_, why)) {
			std::vector<std::pair<size_t, size_t>> e;
			if (afs2_entries(awb_.data(), awb_.size(), e, why)) {
				stream_at_.resize(e.size());
				for (size_t i = 0; i < e.size(); i++) stream_at_[i] = { e[i].first, e[i].second };
			} else {
				awb_.clear();
			}
		}
	}

	if (cues_.empty() || waves_.empty()) { error = acb + ": no cues or no waveforms in it"; return false; }
	return true;
}

bool Bank::wave_of_cue(int cue, Wave &out) const
{
	out = Wave();
	if (cue < 0 || cue >= int(cue_wave_.size())) return false;
	const int row = cue_wave_[size_t(cue)];
	if (row < 0 || row >= int(waves_.size())) return false;
	const WaveRow &w = waves_[size_t(row)];

	const std::vector<Entry> &table = w.streaming ? stream_at_ : memory_at_;
	const int id = w.streaming ? w.stream_id : w.memory_id;
	if (id < 0 || id >= int(table.size())) return false;
	const Entry &e = table[size_t(id)];

	const std::vector<uint8_t> &file = w.streaming ? awb_ : acb_;
	const size_t base = w.streaming ? 0 : memory_awb_at_;
	if (file.empty() || base + e.at + e.size > file.size()) return false;

	out.hca = file.data() + base + e.at;
	out.size = e.size;
	out.channels = w.channels;
	out.rate = w.rate;
	out.samples = w.samples;
	out.streaming = w.streaming != 0;
	out.waveform = row;
	return true;
}

} // namespace cri
