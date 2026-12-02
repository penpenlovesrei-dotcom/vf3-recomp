// The Model 3 Step 1.0 board as Virtua Fighter 3 uses it: the PowerPC's memory map, the IRQ controller and system
// registers, the inputs and EEPROM, the JTAG chain, the MPC105 PCI bridge, the 53C810 (whose SCRIPTS processor
// carries display lists to the Real3D), the Real3D's and tile generator's registers and memories, and the frame
// timing.
//
// Written for this project. Every value the PowerPC can see follows the reference build (Supermodel), so a run
// here can be compared with it frame by frame; the comments say where the reference's behaviour is followed
// rather than known hardware behaviour.
#pragma once
#include "../../third_party/mame/315-5881/crypt_315_5881.h"
#include "../ppc/ppc.h"
#include "profile.h"
#include "state_io.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace m3 {

// The switches, as the game reads them (true = pressed)
struct Controls
{
	bool coin[2] = {}, start[2] = {}, test[2] = {}, service[2] = {};
	bool up[2] = {}, down[2] = {}, left[2] = {}, right[2] = {};
	bool punch[2] = {}, kick[2] = {}, guard[2] = {}, escape[2] = {};
};

// The IRQ controller: eight maskable lines, and lines above bit 7 that aren't masked (the 53C810's)
class Irq
{
public:
	ppc::Cpu *cpu = nullptr;
	unsigned enable = 0, state = 0;
	void assert_(unsigned bits);
	void deassert(unsigned bits);
	void reset() { enable = 0; state = 0; }
	template <class IO> void save_state(IO &io) { io.pod(enable); io.pod(state); }
};

// The 93C46 serial EEPROM (64 words) behind input register 0
class Eeprom
{
public:
	uint16_t regs[64];
	Eeprom();
	void write(unsigned cs, unsigned clk, unsigned di);
	unsigned read();
	void reset();
	template <class IO> void save_state(IO &io)
	{
		io.pod(regs); io.pod(CS); io.pod(CLK); io.pod(DI); io.pod(DO); io.pod(out); io.pod(in);
		io.pod(bits_out); io.pod(receiving); io.pod(addr); io.pod(busy); io.pod(locked);
		if constexpr (IO::loading) addr &= 0x3F;   // (a state from elsewhere: kept to the 64 words)
	}
private:
	unsigned CS = 0, CLK = 0, DI = 0, DO = 0;
	uint32_t out = 0, in = 0;
	int bits_out = 0;
	bool receiving = true;
	unsigned addr = 0;
	int busy = 0;
	bool locked = true;
};

// The JTAG chain to the Real3D's ASICs and 3D-RAMs (the game reads the ID codes). Step 1.x has ten devices on
// the chain, Step 2.x seventeen (a second Earth, two more Mars, four more 3D-RAMs), with their own ID codes.
class Jtag
{
public:
	void write(bool tck, bool tms, bool tdi, bool trst);
	bool read() const { return tdo; }
	void reset();
	void configure(int stepping);   // which chain: 0x10 Step 1.0, 0x15 Step 1.5, 0x20 Step 2.0, 0x21 Step 2.1
	uint32_t modeword[5] = {};  // per ASIC kind, for the renderer
	template <class IO> void save_state(IO &io)
	{
		for (Device &d : dev) {
			io.pod(d.asic); io.pod(d.kind); io.pod(d.id); io.pod(d.shift); io.pod(d.size); io.pod(d.ir); io.pod(d.mode);
		}
		io.pod(state); io.pod(last_tck); io.pod(tdo); io.pod(modeword);
		if constexpr (IO::loading) {   // (a state from elsewhere: which ASIC and the shift's length kept in range)
			for (Device &d : dev) {
				if (d.kind < -1 || d.kind > 4) d.kind = -1;
				d.size = d.size < 1 ? 1 : d.size > 64 ? 64 : d.size;
			}
			if (!io.check(state >= 0 && state < 16)) state = 0;   // (the TAP's state: a row of FSM)
		}
	}
private:
	struct Device
	{
		bool asic = false;
		int kind = -1;          // which ASIC (0 Mercury .. 4 Jupiter), -1 for a dummy or a 3D-RAM
		uint32_t id = 0;
		uint64_t shift = 0;
		int size = 0;
		uint8_t ir = 0;
		uint32_t mode = 0;
	};
	Device dev[17];
	int n_dev = 10;             // how many of them are on this board's chain
	int state = 0;
	bool last_tck = false, tdo = false;
	void dev_reset(Device &d);
	void capture_dr(Device &d);
	void capture_ir(Device &d);
	void update_dr(Device &d);
public:
	Jtag();
};

class Model3;

// The NCR/LSI 53C810: the registers and the SCRIPTS memory-move and interrupt instructions
class Scsi
{
public:
	Model3 *board = nullptr;
	uint8_t regs[0x60];
	uint32_t temp = 0, dsp = 0, dsps = 0, dbc = 0;
	uint8_t dcmd = 0, dcntl = 0, dmode = 0, dstat = 0, dien = 0, istat = 0;
	bool halt = false;
	uint8_t base = 0;
	void reset();
	template <class IO> void save_state(IO &io)
	{
		io.pod(regs); io.pod(temp); io.pod(dsp); io.pod(dsps); io.pod(dbc);
		io.pod(dcmd); io.pod(dcntl); io.pod(dmode); io.pod(dstat); io.pod(dien); io.pod(istat); io.pod(halt); io.pod(base);
	}
	uint8_t read(unsigned reg);
	void write(unsigned reg, uint8_t data);
private:
	bool running = false;   // (not in the state: a frame never ends in a run)
	void run(bool single);
	void run_once(bool single);
	bool exec();
	uint32_t fetch(uint32_t off);
};

class Model3 : public ppc::Bus
{
public:
	ppc::Cpu cpu;
	Irq irq;
	Eeprom eeprom;
	Jtag jtag;
	Scsi scsi;
	Controls controls;
	const Profile *profile = &VF3_REV_D;   // the program's (profile.h): set before load

	// Which board and which game the loaded set is. Step 1.0 (Virtua Fighter 3) and Step 2.0 (Fighting Vipers 2)
	// differ in the CPU's clock, the PCI bridge (MPC105 or MPC106, at different addresses), the SCSI controller
	// (Step 1.x only) and the Real3D's DMA port and JTAG chain; everything the two share is one piece of code.
	int stepping = 0x10;             // 0x10 Step 1.0, 0x20 Step 2.0
	std::string set, title;          // MAME's name for the set, and the game's title
	uint32_t crypto_key = 0;         // the 315-5881 security chip's key (0: the board has no security board)
	bool step2() const { return stepping >= 0x20; }
	// The 315-5881 on a keyed board (Fighting Vipers 2), and how often the game has asked it for a word and
	// programmed it. A set with no key never builds one and never comes here.
	mame::Crypt5881 crypt;
	uint64_t security_reads = 0, security_writes = 0;

	std::vector<uint8_t> ram;        // 8 MB, host-order words
	std::vector<uint8_t> crom;       // fixed CROM, 8 MB, host-order words
	std::vector<uint8_t> banked;     // banked CROM, 128 MB, host-order words
	std::vector<uint8_t> vrom;       // 64 MB
	std::vector<uint8_t> sound_rom, samples;   // the sound board's: 68000 program, samples (16-bit words, host order)
	// Whether those two were there to read. The Yakuza package has neither (that version plays recorded streams
	// instead), so a set read from fv2.par with no MAME set beside it leaves both at zeros, and the host leaves
	// the sound board alone rather than running a 68000 on nothing.
	bool sound_roms = true;
	std::vector<uint8_t> backup;     // 128 KB backup RAM, host-order words

	// The test menu's COIN ASSIGNMENTS > COIN/CREDIT SETTING, in backup RAM (found by setting each in the test menu,
	// leaving it, and comparing; Revision D's at 0x1E033, 0x1E037 and 0x1E03B, Fighting Vipers 2's one byte at
	// 0x17: the profile's coin): the setting's number (1-27) at `setting`; where a program has the other two,
	// #1-#26 put the same at `credits` and 0 at `free_play`, and #27, FREE PLAY, sets `free_play` to 1 and leaves
	// `credits`. A program whose `credits` and `free_play` are 0 keeps the whole of it in the one byte. No
	// checksum. A board that has never run has 0 there until the game writes its settings (by frame 120): -1,
	// not written yet.
	static constexpr int COIN_FACTORY = 1, COIN_FREE_PLAY = 27;
	// Where a game keeps its test menu's COIN ASSIGNMENTS > COIN/CREDIT SETTING in the backup RAM, or -1 for one
	// this port has not been shown. Both games number that setting the same way, 1 to 27, 27 being FREE PLAY.
	//
	// Virtua Fighter 3: 0x1E033, with the number repeated at 0x1E037 and a flag at 0x1E03B.
	//
	// Fighting Vipers 2: 0x17, near the start of the backup RAM, and ONE byte is the whole of it. Found the same
	// way as Virtua Fighter 3's -- by setting FREE PLAY in the game's own test menu and comparing the backup RAM
	// before and after. That moved seven bytes: four of them four apart (0x0B, 0x0F, 0x13, 0x17, which are the
	// four lines of that page) and three more that look like bookkeeping. The one that matters was then picked
	// out by putting the other six back and leaving only 0x17 at 27: the game still came up in FREE PLAY, and
	// its picture was byte-identical to the run with all seven changed. So there is no checksum to keep and no
	// neighbour to agree with.
	int coin_setting() const
	{
		const Profile::Coin &k = profile->coin;
		const int v = k.setting && backup.size() > k.setting ? backup[k.setting] : 0;   // (0: not known for this program)
		return v >= 1 && v <= COIN_FREE_PLAY ? v : -1;
	}
	bool set_coin_setting(int v)   // (true if it changed)
	{
		if (coin_setting() < 0 || v < 1 || v > COIN_FREE_PLAY) return false;
		const Profile::Coin &k = profile->coin;
		if (!k.credits && !k.free_play) {   // Fighting Vipers 2: the one byte, and that is all of it
			const uint8_t was = backup[k.setting];
			backup[k.setting] = uint8_t(v);
			return was != backup[k.setting];
		}
		const uint8_t was[3] = { backup[k.setting], backup[k.credits], backup[k.free_play] };
		backup[k.setting] = uint8_t(v);
		if (v == COIN_FREE_PLAY) backup[k.free_play] = 1;
		else backup[k.credits] = uint8_t(v), backup[k.free_play] = 0;
		return was[0] != backup[k.setting] || was[1] != backup[k.credits] || was[2] != backup[k.free_play];
	}
	bool free_play() const
	{
		if (coin_setting() != COIN_FREE_PLAY) return false;
		return !profile->coin.free_play || backup[profile->coin.free_play] == 1;
	}
	// Fighting Vipers 2's GAME ASSIGNMENTS -- its operator settings -- WHERE THEY LAST, which is the backup RAM.
	//
	// The block the game reads them from at 0x00120520 is only a working copy; it is loaded from the backup when
	// the game starts, so writing it does not survive a restart. Watching who writes it (vf3run --watch 120540)
	// gives a memcpy, and its two callers give the whole picture: 0x00020D80 loads the block from the backup at
	// 0xFE0C0000, 0x00020F38 loads it from a factory table at 0x00120D24, and 0x00020F98 chooses between them on
	// three fields at the head of a first block -- "SEGA", 0x8221, 0x0312. Four blocks in all, contiguous in RAM
	// from 0x0011F024, on four separate pages of the backup. docs/fv2-console-options.md has the reading.
	//
	// The loader reads one 32-bit word of backup per 16-bit halfword of settings (lwbrx then sthu), so each value
	// sits in two of every four bytes. For the live byte at 0x00120520 + k that works out as below -- and the
	// formula gives back this port's own coin byte, 0x17, which had been found by hand: k = 11, which is
	// 0x0012052B, in the COIN ASSIGNMENTS where it belongs.
	//
	// Measured end to end, not just read: a run with the backup poked and a control beside it changed five
	// settings through the backup and the game loaded all five.
	// BOTH COPIES ARE WRITTEN, and that is the whole point of writing this down. The backup is what makes a
	// setting LAST; the working copy is what makes it TAKE EFFECT, because the running game reads that one and
	// nothing else. Writing only the backup would mean restarting the game to be read -- which is what Virtua
	// Fighter 3's Arcade settings page does here, and what a console's options screen must not do.
	static int fv2_option_index(int k) { return k % 2 == 0 ? 2 * k + 2 : 2 * k + 1; }
	static constexpr int FV2_OPTIONS_LIVE = 0x00120520;
	// Read from the working copy: that is the game's own truth while it runs. Before the game has loaded it --
	// the first frames -- it reads as zeros, and the caller's range check turns that into a dash rather than a
	// number nobody can account for.
	int fv2_option(int live, int bytes) const
	{
		if (set != "fvipers2" || ram.size() <= size_t(live) + size_t(bytes)) return -1;
		int v = 0;
		for (int i = 0; i < bytes; i++) v = v << 8 | ram[(uint32_t(live + i)) ^ 3];
		return v;
	}
	// True if it wrote anything, so the caller can tell a real change from a value stepped there and back.
	bool fv2_set_option(int live, int bytes, int v)
	{
		if (set != "fvipers2" || ram.size() <= size_t(live) + size_t(bytes)) return false;
		bool changed = false;
		for (int i = 0; i < bytes; i++) {
			const uint8_t now = uint8_t(v >> (8 * (bytes - 1 - i)));
			uint8_t &live_byte = ram[(uint32_t(live + i)) ^ 3];
			changed = changed || live_byte != now;
			live_byte = now;
			const size_t at = size_t(fv2_option_index(live - FV2_OPTIONS_LIVE + i));
			if (at < backup.size()) backup[at] = now;
		}
		fv2_recook_option(live, v);
		return changed;
	}
	// AND THE COOKED COPIES, because for some settings the working copy is not what the match reads.
	//
	// Frederic set ROUND TIME to 60 and the round still ran 30. Measured: the game turns that setting into a
	// count of frames ONCE, at frame 223 of the boot (0x00038DB8, `rlwinm ...,6`, so sixty-four frames a
	// second of its own), and keeps it at 0x00581418 for one player and 0x0058141C for two. The match reads
	// those words and never the setting again -- 0x0000C2EC picks between them on 0x0058145A, the two-player
	// flag. Writing the setting alone could not be seen, and that is exactly what he saw.
	//
	// Which settings are cooked was not guessed either: two boots were dumped, one with the settings poked and
	// one without, and the whole of 0x00580000-0x00582000 compared. The energies moved nothing, so they are
	// read live and need nothing here.
	//
	// AND ADVERTISE SOUND WAS HERE BY MISTAKE, put in on the strength of 0x0058142C moving with it. It does
	// not: 0x0058142C is the MATCH POINT, the rounds a match is won in, and the first reading was a
	// coincidence -- ADVERTISE SOUND was 1, so "the setting plus one" was 2, and MATCH COUNT 1P was 2 as
	// well. Measured properly, one setting at a time: ADVERTISE SOUND at 0 leaves 0x0058142C at 2 and moves
	// a dozen bytes in the sound tables at 0x00580E8D and 0x0058135D..6F instead, while MATCH COUNT 1P at 5
	// makes 0x0058142C read 5. The game reads that word when a blow would win a round -- FUN_000136B0
	// compares rounds-won plus the blow's worth against it -- so writing the wrong number there shortens or
	// lengthens every match.
	//
	// It needs nothing in its place: the game RECOOKS the match point at the start of every match. Poked live
	// during the attract, it reads 5 in the fight that follows. ADVERTISE SOUND, for its part, is spread into
	// sound tables at boot and has no one word to write; it takes a restart, which this page does not do.
	void fv2_recook_option(int live, int v)
	{
		auto poke32 = [&](uint32_t a, uint32_t w) {
			if (ram.size() <= size_t(a) + 4) return;
			for (int i = 0; i < 4; i++) ram[(a + uint32_t(i)) ^ 3] = uint8_t(w >> (24 - 8 * i));
		};
		uint32_t at = 0, word = 0;
		if (live == 0x120555) at = 0x00581418, word = uint32_t(v) << 6;        // ROUND TIME 1P
		else if (live == 0x120556) at = 0x0058141C, word = uint32_t(v) << 6;   // ROUND TIME VS
		if (!at) return;
		poke32(at, word);
		// (tests: VF3_OPTION_LOG=1 says what the page wrote and where, so the cooked copy can be seen leaving
		// the page rather than taken on trust.)
		if (getenv("VF3_OPTION_LOG"))
			fprintf(stderr, "option %06X = %d, cooked %08X = %u (%.0f s)\n", live, v, at, word, double(word) / 64.0);
	}
	// Blanks the FREE PLAY notices (the PC way: always free play, nothing to say), in the fixed CROM the boot copies
	// the program from (so from the next boot). Checked against the known data around them first; returns how many
	// it changed (2; 0: not the data known). show_free_play_text puts them back.
	int hide_free_play_text();
	void show_free_play_text();
	// Fighting Vipers 2's hidden fighters, made selectable: the one instruction that gates the select screen's
	// wider cursor, turned always-on (see the comment on it in model3.cpp, and docs/fv2-roster.md). Unlike the
	// notices above, the address is in RAM, so there is nothing to do until the boot has unpacked the program --
	// which is why this reads before it writes and the caller keeps calling. Returns 1 if it wrote the patch just
	// now, 0 if there was nothing to do (already there, or the program isn't unpacked yet), -1 for a game this
	// isn't known for.
	// Fighting Vipers 2's hidden fighters: the gate of the wider select row, and the two bounds that say how
	// wide. Del Sol, Kuhn and BM come in; the row stops at cursor 13, so the second Kuhn -- cursor 14, id 12,
	// wearing Bahn's name plate -- does not. Read before every write, and the caller keeps calling. 1 if it
	// wrote just now, 0 if there was nothing to do, -1 for a game this isn't known for.
	int unlock_roster();
	// WHICH ARENA THE GAME FIGHTS IN: the draw at 0x0007111C picks a random index and takes the first FREE
	// entry of a table of twenty-seven bytes at 0x004836FF. So leaving one entry free is the whole lever,
	// and it is a write to DATA -- which matters here and nowhere else, because a write to the game's CODE
	// turns this port's recompiler off and drops the PowerPC to the interpreter. model3.cpp carries the
	// twenty instructions it was read from and the measurement that replaced the old code patch. HELD,
	// because the draw marks its own choice used as it takes it; given back exactly as it was found.
	int fv2_hold_stage(int scene);
	int fv2_release_stage();
	static constexpr uint32_t FV2_STAGE_DRAW = 0x004836FF;
	static constexpr int FV2_STAGE_DRAW_N = 27;
	uint8_t fv2_draw_was[FV2_STAGE_DRAW_N] = {};
	bool fv2_draw_held = false;
	// And the half that actually commands a game's FIRST arena, which the picker above does not: one byte of
	// the game's own route table, 0x000B4100 -- eight bytes a match, four (arena, opponent) pairs, the pair
	// chosen by 0x0058145D. model3.cpp carries the instructions it was read from.
	int fv2_hold_training_stage(int scene);
	int fv2_release_training_stage();
	uint8_t fv2_route_was = 0;
	bool fv2_route_held = false;
	// Honey's other costume, the one Sega gated behind thirty straight wins (docs/fv2-honey.md). Two
	// instructions in her own cloth handler, turned always-true, in the same shape as the roster patch above:
	// read before every write, and the caller keeps calling. 1 if it wrote just now, 0 if there was nothing to
	// do, -1 for a game this isn't known for.
	int honey_costume(bool on);
	// Makes the game build a fighter's model again, now, without the cursor having moved. What that is for: the
	// select screen's preview is the same model, built by the same task, and it is built once when the cursor
	// lands -- so a costume chosen afterwards would not show until the fight. See docs/fv2-honey.md.
	void fv2_redo_fighter_model(int player);

	// ---- Fighting Vipers 2's console mode (docs/fv2-console.md) ----
	// What the host has to read and write to put a console's own menu over this game. Every address below was
	// measured in this port before it was used, not carried over.
	//
	// The state of the task Sega's tables call entry1 -- the select screen's -- as a word. Measured through
	// tools/scripts/fv2-fight.txt: 0 for the whole attract loop, 5 on the select screen, 0x2A in a fight. What
	// is used is only "0 or not", which answers "is a game running". It is NOT a screen detector and must not
	// be made into one: which attract screen is up does not matter, because the menu covers the screen itself.
	// -1 for a game this isn't known for.
	int fv2_task_state() const;
	bool fv2_in_attract() const { return fv2_task_state() == 0; }
	// Player 2's task register (0x00700100), the companion of fv2_task_state. The versus is player 2 stepping
	// into player 1's game, and the loser's task is stopped at the end of a match, so the host watches both
	// while a fight runs and hands back whichever has fallen to 0 (fv2_rematch).
	int fv2_task2_state() const;
	// THE SAME TWO FIGHTERS, THE SAME ARENA, ANOTHER MATCH, with no loading: August's REMATCH, which asks the
	// game for the branch it already takes between two rounds. The two arguments are the task values the host
	// saw while the fight was running, to hand back to whichever player was stopped; 0 means "never seen", and
	// then that one is left alone. model3.cpp says what the five writes are and why the order matters.
	int fv2_rematch(uint32_t entry1_live, uint32_t entry2_live);
	// LEAVING A MATCH, and by the GAME'S OWN BRANCH POINT rather than from outside it: the round ends
	// because fv2_game_FIGHT_DSP's own timer ran out, and the match ends because fv2_game_NEXT_PROG_SEL was
	// told the match was decided. Two words, both of them conditions the game tests every frame, read out of
	// docs/fv2-match-flow.md. Nobody's life is touched and nothing is held. Call it only while a round is
	// being fought; it says so if it is called anywhere else. It is TITLE SCREEN's and CHANGE YOUR VIPER's
	// road both, and the host drives it (console_play.h).
	int fv2_end_match();
	void fv2_hold_match_over();   // the same bit put back, every frame, until the branch point reads it
	// VS FINISH, the arcade's own setting, read in the WORKING COPY and written there only. At the end of a
	// two-player match the game reads it (0x0000DBE8) and, when it is on, asks for mode 18 -- GAME OVER --
	// instead of handing the winner the ladder. It is the door out of a versus, and it is the game's own.
	// The STORED setting is not touched: this is a loan for the length of one way out, not a change the
	// player did not ask for (fv2_set_option writes both, which is what the OPTIONS page wants and not
	// what this wants).
	// HOW MANY ARE PLAYING, the game's own byte and not a flag of this port's: 1 for one player, 3 for two.
	// It is the first thing the match's branch point asks (0x0000DB60), and this file already names it
	// elsewhere -- 0x0000C2EC picks the round's length on it. Measured on three scripted roads the
	// 2026-10-27: 3 through a versus and through a training (which is a versus with a mode on top).
	int fv2_players() const { return fv2_option(0x0058145A, 1); }
	int fv2_vs_finish() const { return fv2_option(0x00120558, 1); }
	// AND THE WORKING COPY OF IT WRITTEN, which is the one the branch point reads: what the player chose
	// in OPTIONS, kept in the backup, is not touched. Lent for the length of a way out (console_play.h).
	bool fv2_set_vs_finish(int v)
	{
		if (set != "fvipers2" || ram.size() <= 0x00120559) return false;
		ram[0x00120558 ^ 3] = uint8_t(v);
		return true;
	}
	// THE END-OF-GAME SCREEN A DECIDED VERSUS GOES TO, asked for with the game's own write.
	//
	// NEXT_PROG_SEL's two-player road ends in three instructions -- li r0,18 ; stb r0,[0x0058FD9A] -- and
	// that road is unreachable once the winner's pose is over: the byte it branches on, 0x0058145A, falls
	// from 3 to 1 in the very frame the branch runs (docs/fv2-console.md, measured the 2026-10-28), the
	// board's INTRUDE rule handing the winner the game. Lending the 3 back was tried and does not take,
	// the handover being in the same tick and after the lend. So the port writes what that road writes,
	// where it writes it: not a lever invented here, Sega's own three instructions.
	void fv2_request_game_over();
	// THE ENDING'S TWO BYTES: where the staff roll is in its list of segments, and which half of the
	// current one is on screen -- a page of credits or a replay. August measured both; model3.cpp says
	// what they are. The console's Dreamcast ending hangs its illustrations off them.
	int fv2_ending_seq() const;
	int fv2_ending_replay() const;
	int fv2_ending_sub() const;      // which of the ending's seven states runs (0x0058FDB4)
	int fv2_cut_ending_sub();        // ask it to move on
	int fv2_ending_timer() const;    // the ending's own clock (0x0058FD54): at zero the game leaves
	void fv2_set_ending_timer(int v);
	int fv2_game_timer() const;        // Sega's *GAME TIMER: what FIGHT_DSP counts down, and 0 ends the round
	int fv2_screen_timer() const;      // signed: an expired screen is negative
	void fv2_expire_screen();          // CONTINUE and GAME OVER are modes of their own: this is the only lever there
	int fv2_scene_index() const;       // the arena now loaded; a change says the end-of-game screens are past
	// THE TWO FIGHTERS, reached through the game's own two pointers (0x0007511C and 0x00075120) rather than
	// by the addresses those pointers happen to hold -- which is how fv2_game_FIGHT_DSP itself reads them.
	// The health is at block+0x66 and the round's starting health at block+0x68; an implausible starting
	// health means this is not a fighter's block and then nothing is written. It is what REMATCH refills
	// and what TRAINING holds.
	uint32_t fv2_fighter(int player) const;    // 0 when there is no fighter block to speak of
	int fv2_life(int player) const;
	int fv2_life_max(int player) const;
	bool fv2_set_life(int player, int v);
	// THE ROUND'S CLOCK STOPPED BY THE GAME'S OWN SWITCH: bit 0 of CONFIG_CB_DISP (0x0011F04C), which
	// fv2_game_FIGHT_DSP tests before it decrements the timer at all. Held, because that block is a working
	// copy the game loads from its backup. model3.cpp carries the instructions it was read from.
	int fv2_freeze_timer(bool on);
	// Survival: a flag the game reads, and the operator setting that has to agree with it. Measured as 0 and 0
	// on a stock board. The flag must NOT be set during the attract loop -- set there it stops the game
	// starting at all, the injected Start is ignored and no credit is ever taken -- so the host arms it and
	// only writes once a game is running, then holds it (docs/fv2-console.md).
	int fv2_survival() const;            // 1 on, 0 off, -1 not this game
	int fv2_bonus_stage() const;         // 1 while the bonus stage is the match, -1 not this game
	void fv2_set_bonus_stage(bool on);   // tests: VF3_BONUS puts the word on an ordinary match
	void fv2_set_survival(bool on);
	// RANDOM: the game's own flag for it, which Sega's debug tables name RANDOM_CHARA (0x0058145E, beside the
	// Survival flag). Set, the select screen says RANDOM MODE. It does not need holding; model3.cpp says what
	// it replaces and why.
	int fv2_random_chara() const;        // 1 on, 0 off, -1 not this game
	void fv2_set_random_chara(bool on);
	// The region byte. Measured 0 on this Japanese revision; 0 Japan, 1 U.S.A., 2 Export, 3 Asia. The game does
	// not write it back, so one write holds.
	int fv2_region() const;              // -1: not this game
	void fv2_set_region(int r);

	// ---- The game's own state machine (docs/fv2-states.md) ----
	// Four contiguous bytes that Sega's own code reads and writes every frame: the mode, that mode's sub-state,
	// and the two that REQUEST a mode and a sub-state. The names are the game's own, left in RAM as eighty
	// strings in one run at 0x00024494, the first twenty-four of them the modes.
	//
	// All of it was measured on the ROM, on Supermodel, between the 14th and the 20th of August 2026 -- by
	// freezing the game one sub-state at a time and looking at the screen, because the names alone put the
	// attract slice two out, and a slicing taken from the names was caught wrong three separate times. A
	// contiguous table does not say where its slices begin.
	int fv2_mode() const;        // 2 ADV_INT 3 ADV_DSP 4 SEL_INT 5 SEL_DSP 6 GAME_INT 7 GAME_DSP ...; -1 not this game
	int fv2_submode() const;     // only GAME, SEL and ADV mean anything by it; every other mode leaves the byte alone
	// The game's own title screen is on screen: the mode is ADV and the sub-state is FV2_TITLE_INT or
	// FV2_TITLE_DSP. This is NOT the question fv2_in_attract answers -- that one is "is a game running", and it
	// is true of the warning, the SEGA logo, the title, the presentations, the demos and the rankings alike.
	bool fv2_on_title() const;
	// Asks the game for its title screen. The mode and sub-state here are a REQUEST: the dispatcher at
	// 0x0000ABC4 copies the request into the mode before it jumps, so the mode is not forced, it is asked for --
	// and it takes two frames. Written ONCE and never held: holding a request is what broke the select screen
	// and its countdown, twice.
	// It commands nothing from inside a fight, and the measurement that established that is worth more than the
	// failure: the bytes were still intact a second later, so nobody had read them.
	void fv2_request_title();
	// CUTS THE SUB-STATE THE GAME IS IN SHORT, by asking for the next one -- which is exactly what its own
	// handlers do between themselves ("simply asks for the next sub mode", docs/fv2-match-flow.md).
	// Measured on the fight's presentation: ROUND_MASK_DSP runs 2319-2450 of its own accord on the bench
	// road, and a ONE-FRAME write of 3 at image 2360 brought ROUND_MASK_OUT to 2361, with ROUND_INT,
	// SET_INT and SET_DSP following normally. So the request IS read there -- unlike inside a fight, where
	// the note above records that nobody reads it. Written once and never held, like every request here.
	void fv2_cut_submode();
	// and the opposite of it: the sub-state the game is in asked for AGAIN, which is what the game itself
	// holds there every other frame. For a surface that freezes the game in the middle of a sub-state
	// after that sub-state has asked to move on -- the versus end-of-match panel -- so that nothing is
	// left pending behind it (console_play::step_vs_over).
	void fv2_hold_submode();
	// THE CONSOLE'S STAGE PAGE DOES NOT FREEZE THE GAME: it parks it in Sega's own empty STAGE_SEL sub-state,
	// where the game runs its whole frame -- drawing, music, sound board -- and advances nothing. Held every
	// frame while the page is up, and that holding is deliberate (model3.cpp says why it is not the mistake
	// fv2_request_title warns about). fv2_submode_request is what the game is ASKING FOR, which is one tick
	// ahead of where it is, and that tick is how the page opens before DECIDE_INT has ever run.
	// Both refuse outside SEL and say so: the sub-state numbers mean other things in other modes, and the
	// carousel is opened from the pause menu too (model3.cpp).
	bool fv2_park_stage_select();
	bool fv2_leave_stage_select();
	int fv2_submode_request() const;
	// The game's own ending -- the staff roll -- asked for from the title screen, where the console's OPTIONS
	// page is the only thing that asks. It runs about a hundred seconds and goes back to the attract loop by
	// itself; model3.cpp says how that was measured before it was wired.
	void fv2_request_ending();
	// The game's own road to that ending: its match word says when a MATCH (not a round) is over, and the
	// "ladder is finished" bit makes its own branch point take the ending, replays and all. model3.cpp says
	// what was measured, and why the moment is the whole of it.
	bool fv2_match_over() const;
	void fv2_finish_ladder();
	// The attract sequencer's OWN road to the title screen, which is not the same thing and leaves a very
	// different screen behind: pushed to the end of its list with its timer expired, the game walks off the
	// end itself and installs the title screen the way it does on its own. Works from the attract loop and
	// only there. See model3.cpp for what the picture probe measured against the request above.
	void fv2_attract_to_title();
	// Asks the attract loop to start over (DONT_RECYCLE_INT), which is how the game itself leaves a replay --
	// and the restart is where it clears the tasks that draw. model3.cpp says how that was watched.
	void fv2_restart_attract();
	// Play as Dural (Game > Play as Dural, offline only; issue #12): the patches she needs to the program
	// (src/machine/dural.cpp, the profile's DuralPatch), in the fixed CROM the boot copies from (so from the next boot),
	// each checked against the known words first: the dojo's extra model (stage 14) checks its share of the model pool
	// (with Dural in the fight the pool is full, and the allocator's -1 was copied to: over RAM 0, the program, the
	// arcade's freeze); her select portrait loads her own head, made chrome as a fight makes it; and either player's
	// cursor can move onto her, a seventh column of the grid. On: returns how many words changed (0: not the program
	// known, nothing changed). Off: puts them back.
	// `offline` (the PC's own games only, never online, where the other side's build plays without them): the
	// arcade's Dural boss stages for her as a player too (the DuralPatch's offline list; issue #30)
	// `legacy`: v0.1.16-alpha's set (the DuralPatch's legacy_count: without issue #23's fix), for an online match on
	// an older version's Dural flag, so both sides' program words are the same
	int set_dural(bool on, bool offline = false, bool legacy = false);
	// Arcade settings > Debug mode (offline only, never on an online match's board): the arcade's own, as its secret code gives
	// it (the profile's debug_flags, set before each frame) with DIP switch 7 on (8 is: the board's 0x7F), which lets
	// it read all eight: the CPU load, polygons, hits and damage on the screen. P2 Guard held and P2 Start pause the
	// game (0x4250), P1 Start then runs a frame, P1 Start with P2 Start held goes on. A setting, not in the saved
	// state; off, nothing (the game as ever). (Switch 3 too, 0x04, would add the CPU's time per task: a screenful.)
	bool debug_mode = false;
	static constexpr uint8_t DEBUG_DIPS = 0x40;
	bool dural_on() const { return !dural_words.empty(); }
	bool dural_offline = false;   // the offline patches are among dural_words
	bool dural_legacy = false;    // v0.1.16-alpha's set
	std::vector<std::pair<size_t, uint32_t>> dural_words;   // what set_dural replaced (the program's word addresses)
	std::vector<uint8_t> security;   // 128 KB, host-order words
	std::vector<std::pair<size_t, std::vector<uint8_t>>> free_play_text;   // what hide_free_play_text replaced

	// The tile generator: its RAM as the device stores it (little-endian words) and its registers
	std::vector<uint8_t> tile_ram;   // 0x120000
	uint32_t tile_regs[64] = {};

	// The Real3D: what the CPU and the 53C810 write, kept as the device sees it (little-endian words)
	static constexpr size_t CULL_PAD = 0x10000;   // zero words past each culling RAM's end (model3.cpp)
	std::vector<uint32_t> cull_lo, cull_hi, poly_ram, tex_fifo;
	uint32_t r3d_config[4] = {};
	uint32_t vrom_fifo[2] = {};
	bool dma_running = false;   // (a DMA's copy under way: not in the state, a frame never ends in one)
	int vrom_fifo_n = 0;
	bool ping_pong = false, ping_pong_copy = false;
	unsigned flushes = 0;            // writes to 0x88000000 this frame
	uint32_t dma_src = 0, dma_dst = 0, dma_len = 0, dma_data = 0;
	uint8_t dma_status = 0, dma_config = 0;
	// The texture RAM: two 2048x1024 sheets of 16-bit texels (sheet 1 from row 1024), filled from the texture FIFO
	std::vector<uint16_t> tex_ram;
	uint32_t tex_serial = 0;         // counts texture uploads (renderers keep their copies by it)
	struct TexUpload { unsigned x, y, w, h; };
	std::vector<TexUpload> tex_uploads;   // the areas written since a renderer last took them
	bool command_written = false, tilegen_draw = false;
	// Writes to the high culling RAM and polygon RAM after the ping-pong flip wait for the next vertical blank
	std::vector<std::pair<uint32_t, uint32_t>> pending_hi, pending_poly;

	// The MIDI bytes sent to the sound board (played by the sound board once it exists)
	std::deque<uint8_t> midi;
	// WHO OWNS THE SOUND, and this is the host's say (src/host/console_state.h). In the states where the
	// console owns it -- the list and the OPTIONS tree, and above all the half where the game is walking
	// home behind the menu -- what the GAME says to its sound board is dropped at the one place the game
	// says anything: the write below. What the port itself puts in this queue is untouched, so a menu that
	// beeps goes on beeping over a game that has gone quiet.
	bool mute_game_midi = false;
	uint8_t midi_ctrl = 0;

	uint64_t frame = 0;
	std::function<void()> after_slice;   // checking: called after every slice the CPU runs (vf3lock)
	std::function<void(unsigned)> on_line;  // the video: called at the start of each of the 384 active lines

	bool load(const std::string &zip, std::string &error);
	void reset();
	// A reset as from cold, as the board is just loaded: also what reset() leaves as it was (the security RAM, the
	// Real3D's flush count and VROM FIFO, the outputs, the MIDI bytes not taken). Netplay's start, so both sides
	// begin alike whatever each ran before.
	void power_on();
	void run_frame();
	// a frame in two halves (the host's smooth motion: each half in its own picture's time): the vertical blank and
	// lines 0-191, then lines 192-383
	void run_frame_start();
	void run_frame_end();
	void run_lines(unsigned from, unsigned to);
	uint32_t flip_line_ = 0;   // (read at the frame's start, as one loop did)

	// ppc::Bus
	uint8_t read8(uint32_t addr) override;
	uint16_t read16(uint32_t addr) override;
	uint32_t read32(uint32_t addr) override;
	uint64_t read64(uint32_t addr) override;
	void write8(uint32_t addr, uint8_t data) override;
	void write16(uint32_t addr, uint16_t data) override;
	void write32(uint32_t addr, uint32_t data) override;
	void write64(uint32_t addr, uint64_t data) override;

	// Save states (state_io.h): everything the game's run depends on, the PowerPC's state, the board's registers and
	// all its memories but the ROMs (about 27 MB; the sound board is apart: it only hears the MIDI bytes, and nothing
	// it does reaches this board). save_state reuses the buffer's memory; sections, if given, are filled with where
	// each part starts. load_state restores one this build saved, and false (the board then half restored: reset
	// it) if it isn't one. The renderers are told which textures changed, and the recompiled code rechecks RAM.
	void save_state(std::vector<uint8_t> &out, std::vector<StateSection> *sections = nullptr);
	bool load_state(const uint8_t *p, size_t n);
	size_t fixed_state_size() const;   // (the memories' part, and its header: a state's least)
	static constexpr uint32_t STATE_MAGIC = 0x53334656, STATE_VERSION = 2;   // "VF3S"
	// The state's first bytes are for this board's saves alone (which board, since which reset, which save): two
	// boards in the same state have the same bytes after them, and only those are compared or hashed
	static constexpr size_t STATE_HEADER = 24;
	// The real-time clock: the host's local time, or (rtc_time >= 0: netplay, tests) this time, seconds since 1970,
	// as UTC, the same on every machine
	int64_t rtc_time = -1;

	uint64_t ram_hash() const;
	// RAM or CROM as the CPU reads it, without its side effects (0 elsewhere)
	uint16_t peek16(uint32_t addr) const;
	uint32_t peek32(uint32_t addr) const;
	std::vector<uint32_t> program_image() const;  // the program the boot puts in RAM 0, host-order words
	// The same stretch of RAM as it stands now. The recompiler is built from program_image() before the game
	// runs, and a game that patches its own program afterwards -- Fighting Vipers 2 writes its own handlers into
	// three of the PowerPC's exception vectors once the boot has unpacked it -- no longer agrees with it. One
	// word of disagreement turns the recompiler off entirely (there is no per-word fallback: the native code is
	// a straight-line translation and an instruction can be reached by falling into it), so once the boot is
	// over the recompiler is built again from this.
	std::vector<uint32_t> ram_program_image(size_t words) const;

	// How often the board reckons the CPU runs, for the frame's pacing: 66 MHz on Step 1.0, 166 MHz on Step 2.0.
	// The reference build paces a frame by this while the core counts its cycles at the bus multiplier's exact
	// rate (2.5 x 66 = 165 MHz on Step 2.0), and the decrementer's ratio comes from the two together; kept as it
	// does, so a frame here is the reference's frame.
	int ppc_hz = 66000000;

private:
	// The program image the boot unpacks, for sets that carry it compressed (Fighting Vipers 2: a gzip in the
	// CROM). Empty for a set whose program the boot copies from the CROM as it stands (Virtua Fighter 3).
	std::vector<uint32_t> unpacked_program;
	uint8_t crom_bank_reg = 0xFF;
	const uint8_t *crom_bank = nullptr;
	uint8_t input_bank = 0, serial1 = 0, serial2 = 0, adc_channel = 0, gun_reg = 0;
	uint8_t outputs[2] = {};
	bool gpus_ready = false;

	// The PCI bridge: an MPC105 on Step 1.x, an MPC106 on Step 2.x. Same registers, a different device ID, a
	// different set of reset values, and its CONFIG_ADDR and CONFIG_DATA ports at different addresses.
	int pci_model = 0x105;
	uint8_t pci_regs[256];
	uint32_t pci_bus = 0, pci_device = 0, pci_function = 0, pci_reg = 0;
	bool security_first_read = true;   // the security board answers its first data read with 0xFFFF0000
	void pci_reset();
	void pci_config_address(uint32_t data);
	uint32_t pci_config_read(unsigned bits, unsigned offset);
	void pci_config_write(unsigned bits, unsigned offset, uint32_t data);

	void set_crom_bank(uint8_t v);
	uint8_t read_inputs(unsigned reg);
	void write_inputs(unsigned reg, uint8_t data);
	uint8_t read_sysreg(unsigned reg);
	void write_sysreg(unsigned reg, uint8_t data);
	uint8_t read_rtc(unsigned reg);
	uint32_t read_security(unsigned reg);
	void write_security(unsigned reg, uint32_t data);
	uint16_t read_security_ram(uint32_t addr) const;   // what the 315-5881 reads: the security board's RAM
	bool scsi_mapped(uint32_t addr) const;

	template <class IO> void state(IO &io);
	bool state_sane() const;   // (a loaded state's values used as an index, a count or an address: as the board makes them)
	bool textures_loaded = false;
	// Save states copy the device memories by the 4 KB pages written since (save_state): each page's save number
	// when last written. The RAM is copied whole (the recompiled code writes it directly).
	static constexpr int PAGED = 5;   // the tile RAM, the culling RAMs, the polygon RAM, the texture RAM
	static constexpr size_t PAGE = 4096;
	struct Paged { uint8_t *base = nullptr; size_t bytes = 0; std::vector<uint32_t> gen; };
	Paged paged[PAGED];
	uint32_t snap_id = 0, snap_epoch = 0, snap_gen = 1;
	void touch(int r, size_t byte) { paged[r].gen[byte / PAGE] = snap_gen; }
	void setup_pages();

	uint32_t r3d_register(unsigned reg) const;
	void r3d_flush();
	void r3d_flush_textures();
	void r3d_upload(uint32_t header, const uint16_t *data, size_t avail);
	void r3d_store(unsigned x, unsigned y, unsigned w, unsigned h, const uint16_t *&data, const uint16_t *end, bool sixteen, bool lsb, bool msb);
	void r3d_texture_port(unsigned reg, uint32_t data);
	void r3d_dma_write32(unsigned reg, uint32_t data);
	uint32_t r3d_dma_read32(unsigned reg) const;
	void tile_ram_write32(unsigned addr, uint32_t data);
	void tile_reg_write(unsigned reg, uint32_t data);
};

} // namespace m3
