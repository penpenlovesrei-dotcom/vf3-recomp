// Fighting Vipers 2's sound, played out of Yakuza Kiwami 2's bank instead of the arcade's sound board.
//
// THE POINT OF THIS CLASS is that it takes exactly what the sound board takes and gives exactly what the
// sound board gives: midi_in() a byte at a time, run() a frame's worth of 44.1 kHz stereo added to a
// buffer, set_volumes() the music/effects split. The host therefore chooses one or the other at load time
// and changes nothing else -- and the two never run together, which is the whole brief: the port plays
// from a MAME set alone, or from the Yakuza package alone.
//
// WHAT THE GAME SENDS, and how it is read here (read out of the arcade sound driver, and measured again
// on the 2026-12-01 over the attract loop played from the package):
//
//     A<channel> <bank> <index>
//
// The arcade's driver takes that triple, looks the bank up in a two-level table in its own ROM and plays
// what it finds. Channel 0 is the music and the sequencer, channels 0x0B to 0x0F the effects and the
// voices; bank 0x00 is not a bank at all but the driver's control word, and the banks proper run from
// 0x10 to 0x5F.
//
// AND THE PACKAGE CARRIES THAT SAME TRIPLE. Every cue in fv2.acb has a CueId of 0xA0_<bank>_<index> --
// 0xA01007 for 07_Beginning, which is the `A0 10 07` the attract loop sends; 0xA03000 for SEGAlogo_22,
// which is its `A0 30 00`. All 595 of them, all distinct, over banks 0x10 to 0x30. So there is no table
// to deduce and nothing to match by ear: a command IS a cue id, and this class looks it up.
//
// MEASURED OVER A REAL FIGHT, the 2026-12-02 (tools/scripts/fv2-long.txt, replayed by
// yakuza/tools/sound/play_midi): 884 commands, 81 distinct, over eleven banks, and NOT ONE of them without a
// cue to answer it. Seven bytes resolve to nothing -- six A1 0B 02 and one A0 03 60 -- and those are the two
// whose bank the arcade's own driver refuses before it looks at its tables at all, so they ask the board for
// nothing either; this class refuses them the same way and counts them apart.
//
// What a cue turns out to be decides how it is played, and that too comes from the bank rather than from
// a rule written here: a cue whose waveform is one of the twenty streams in fv2.awb is a piece of music,
// one piece at a time and looping where its own header says; anything else is a sound, mixed into a voice
// beside the others and left to finish.
#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "cri.h"

namespace fv2cri {

class Sound {
public:
	Sound();
	~Sound();

	// `folder` is where fv2.acb and fv2.awb are: the `sound` folder beside fv2.par in the package as it
	// ships. False, with a reason, when they are not there or will not read.
	bool load(const std::string &folder, std::string &error);
	bool ready() const { return bank_.loaded(); }

	void reset();
	void midi_in(uint8_t byte);
	// Runs for `seconds` and ADDS the stereo samples made to `out`, as the sound board does.
	void run(double seconds, std::vector<int16_t> &out);
	void set_volumes(float music, float effects);
	double gain = 1.0;

	// For a report after a run: what was asked for, and what had no cue to answer it.
	struct Counts { int music_started = 0, sounds_started = 0, stops = 0, unknown_commands = 0, rejected = 0; };
	Counts counts() const;
	// The commands no cue in the bank carries, most asked for first ("2B:05 x12"), so that a gap is a
	// measurement and not a shrug.
	std::vector<std::string> unknown_report() const;

	// How many voices a sound can be laid over. Twenty-four is well past what the arcade board's two SCSPs
	// give this game (five objects, 0x0F to 0x13), so nothing is cut short that the board would have kept.
	static constexpr int VOICES = 24;

private:
	// Everything held here is 44.1 kHz stereo, whatever the bank stored: the effects are mono at 22 kHz
	// and are stepped up and doubled once, when they are first decoded, and never again.
	struct Clip {
		std::vector<int16_t> pcm;
		size_t loop_start = 0, loop_end = 0;
		bool looping = false;
		int cue = -1;
	};
	struct Voice {
		std::shared_ptr<Clip> clip;
		size_t at = 0;
	};

	std::shared_ptr<Clip> decode_cue(int cue);   // nullptr when it will not decode
	void start_music(int cue);
	void stop_music();
	void play_sound(int cue);
	void take_decoded();

	cri::Bank bank_;
	std::string folder_;

	// the game's command, assembled as its bytes arrive
	uint8_t status_ = 0;
	uint8_t arg_[2] = { 0, 0 };
	int args_ = 0;

	mutable std::mutex m_;
	std::shared_ptr<Clip> playing_;
	size_t at_ = 0;
	float music_vol_ = 1.0f, effects_vol_ = 1.0f;
	// The peak limiter's state, as the sound board keeps it (src/sound/soundboard.cpp): down at once,
	// back up over about a tenth of a second. This bank needs it even at gain 1 -- its music is
	// mastered to full scale, so an effect laid over the music has nowhere to go but through the
	// ceiling, and a hard clamp there is heard as crackle.
	double limit_ = 1.0;
	// the slice being mixed, normalised to +-1; kept here so a frame allocates nothing
	std::vector<double> acc_;

	Voice voices_[VOICES];
	std::map<int, std::shared_ptr<Clip>> sounds_;   // decoded effects and voices, kept: they come back

	// A piece of music is 2 to 3 MB of HCA and takes about a second to decode, which is far too long to
	// hold a frame up, so it is done on a thread of its own and taken up when it lands.
	std::thread worker_;
	std::shared_ptr<Clip> decoded_;
	int wanted_ = -1, decoding_ = -1;
	bool worker_running_ = false;

	Counts counts_;
	std::vector<std::pair<uint32_t, int>> unknown_;
};

} // namespace fv2cri
