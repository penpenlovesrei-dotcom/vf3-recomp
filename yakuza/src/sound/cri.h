// The sound bank Yakuza Kiwami 2 carries beside Fighting Vipers 2's ROM data: CRI's `fv2.acb` with the
// cue names and the effects, and `fv2.awb` with the twenty pieces of music as streams.
//
// What this reads, and nothing else:
//
//   fv2.acb   an @UTF table (third_party/criutf, vgmstream's reader) holding CueTable, CueNameTable,
//             SynthTable, WaveformTable -- and, in its AwbFile column, a whole AFS2 archive of its own
//             (2.1 MB) with the 340 effects and voices.
//   fv2.awb   an AFS2 archive of 20 entries: the music, one HCA stream each.
//
// The chain from a name to its bytes, as this package has it (measured on fv2.acb, the 2026-12-01: all
// 595 cues are ReferenceType 3, and every Synth's ReferenceItems is a single pair):
//
//   cue name -> CueNameTable.CueIndex -> CueTable[cue].ReferenceIndex -> SynthTable[that].ReferenceItems
//            -> the pair (0x0001, waveform) -> WaveformTable[waveform]
//            -> Streaming 0: MemoryAwbId, in the archive inside the .acb
//            -> Streaming 2: StreamAwbId, in fv2.awb beside it
//
// Nothing here decodes audio: a waveform is handed back as the bytes of its HCA (sound/hca.h).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace cri {

// One waveform's HCA, in whichever archive holds it. The bytes belong to the Bank and live as long as it.
struct Wave {
	const uint8_t *hca = nullptr;
	size_t size = 0;
	int channels = 0;
	int rate = 0;
	int samples = 0;        // NumSamples, as the table declares it (not what the decoder will make)
	bool streaming = false; // from fv2.awb rather than from the .acb's own archive
	int waveform = -1;      // its row in WaveformTable
};

class Bank {
public:
	// `acb` is the path of fv2.acb; `awb` that of fv2.awb beside it, which may be empty (then the music is
	// simply not there and only the effects resolve). Both files are read whole into memory: 2.2 MB and
	// 44 MB, against the 200 MB of ROM the board already holds.
	bool load(const std::string &acb, const std::string &awb, std::string &error);

	bool loaded() const { return !cues_.empty(); }
	int cue_count() const { return int(cues_.size()); }
	const std::string &cue_name(int cue) const;      // "" when out of range
	int cue_by_name(const std::string &name) const;  // -1 when there is no such cue

	// A cue's CueId -- AND THAT IS THE GAME'S OWN COMMAND. Every one of the 595 in this package reads
	// 0xA0_<bank>_<index>, which is the three bytes the main board sends its sound board (A0 10 07 for the
	// piece called 07_Beginning, A0 30 00 for SEGAlogo_22, and so on through banks 0x10 to 0x30 -- the very
	// range the arcade's driver accepts). So the whole map from what the game asks for to what this bank
	// holds is in the bank, and none of it is guessed.
	uint32_t cue_id(int cue) const;
	int cue_by_id(uint32_t id) const;                // -1 when nothing carries that id

	// The waveform a cue plays. False when the cue has none, or its archive has not been loaded.
	bool wave_of_cue(int cue, Wave &out) const;

	// What the archives hold, for a report: how many cues, how many waveforms, how many streams.
	int waveform_count() const { return int(waves_.size()); }
	int stream_count() const { return int(stream_at_.size()); }

private:
	struct WaveRow { int memory_id, stream_id, channels, rate, samples, streaming; };
	struct Entry { size_t at, size; };

	std::vector<uint8_t> acb_, awb_;
	std::vector<std::string> cues_;        // by cue index
	std::vector<uint32_t> cue_id_;         // by cue index: the command that asks for it
	std::vector<int> cue_wave_;            // cue index -> waveform row, -1 if none
	std::vector<WaveRow> waves_;
	std::vector<Entry> memory_at_, stream_at_;   // by AWB id
	size_t memory_awb_at_ = 0;
};

// An AFS2 archive's entries, by id: where each one starts in `data` and how long it is. False when those
// bytes are not an AFS2 at all. (Both archives here are AFS2; the one in the .acb is at an offset.)
bool afs2_entries(const uint8_t *data, size_t size, std::vector<std::pair<size_t, size_t>> &out,
                  std::string &error);

} // namespace cri
