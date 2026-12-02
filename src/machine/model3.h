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
	// instead), and nothing is taken from a zip beside it to stand in, so a set read from fv2.par leaves both at
	// zeros and the host leaves the sound board alone rather than running a 68000 on nothing.
	bool sound_roms = true;
	std::vector<uint8_t> backup;     // 128 KB backup RAM, host-order words

	// The test menu's COIN ASSIGNMENTS > COIN/CREDIT SETTING, in backup RAM (found by setting each in the test menu,
	// leaving it, and comparing; Revision D's at 0x1E033, 0x1E037 and 0x1E03B, Fighting Vipers 2's one byte at
	// 0x17: the profile's coin): the setting's number (1-27) at `setting`; where a program has the other two,
	// #1-#26 put the same at `credits` and 0 at `free_play`, and #27, FREE PLAY, sets `free_play` to 1 and leaves
	// `credits`. A program whose `credits` and `free_play` are 0 keeps the whole of it in the one byte. No
	// checksum. A board that has never run has 0 there until the game writes its settings (by frame 120): -1,
	// not written yet.
	//
	// WHERE EACH GAME KEEPS IT. Both number the setting the same way, 1 to 27, 27 being FREE PLAY.
	//
	// Virtua Fighter 3: 0x1E033, with the number repeated at 0x1E037 and a flag at 0x1E03B.
	//
	// Fighting Vipers 2: 0x17, near the start of the backup RAM, and ONE byte is the whole of it. Found the same
	// way as Virtua Fighter 3's -- by setting FREE PLAY in the game's own test menu, driven from an input script,
	// and comparing the backup RAM before and after. That moved seven bytes: four of them four apart (0x0B, 0x0F,
	// 0x13, 0x17, which are the four lines of that page) and three more that look like bookkeeping. The one that
	// matters was then picked out by putting the other six back and leaving only 0x17 at 27: the game still came
	// up in FREE PLAY, and its picture was byte-identical to the run with all seven changed. So there is no
	// checksum to keep and no neighbour to agree with.
	//
	// (This is the console build's measurement, brought over whole with the three places that read it. The
	// console build is this port's other branch, where it was made and used first.)
	static constexpr int COIN_FACTORY = 1, COIN_FREE_PLAY = 27;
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
		return !profile->coin.free_play || backup[profile->coin.free_play] == 1;   // (no flag: the one byte said it)
	}
	// Blanks the FREE PLAY notices (the PC way: always free play, nothing to say), in the fixed CROM the boot copies
	// the program from (so from the next boot). Checked against the known data around them first; returns how many
	// it changed (2; 0: not the data known). show_free_play_text puts them back.
	int hide_free_play_text();
	void show_free_play_text();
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
	// Fighting Vipers 2's hidden fighters, selectable: the gate on the character select opened, and the cursor's
	// row widened to hold them -- without the fifteenth cell, which is a second Kuhn under his old development
	// name wearing Bahn's name plate. The patch is in RAM, which the boot unpacks the program into, so it reads
	// before it writes: 1 if it wrote, 0 if what is there is not the instruction Sega wrote (the boot not done
	// yet, or the patch already in), -1 for any other game.
	// Off (on == false) is the same walk the other way round: what this port wrote is what is read, and
	// Sega's own three instructions go back, which closes the row again (Game > Hidden fighters).
	int unlock_roster(bool on = true);
	// ---- Fighting Vipers 2's SURVIVAL and RANDOM (Japan Revision A) ----
	// A word of RAM to read and three bytes to write, measured for this port's console way and carried here
	// with what they mean. Gated on that one set, as the roster patch is: the other build was never measured.
	//   0x00700000  the entry1 task's state, a word: 0 all through the attract loop, 5 on the select screen,
	//               0x2A in a fight. Read as "0 or not": is a game running.
	//   0x0058145F  SURVIVAL FLAG, with 0x00120550 the operator setting that has to agree with it, both 0 on a
	//               stock board. Written during the attract loop the flag stops the game starting at all, so it
	//               is written only once a game runs -- and then every frame, nothing saying the game does not
	//               clear it -- and put back at the end: left on, it blocks the next game.
	//   0x0058145E  RANDOM_CHARA, Sega's own name for it on their MODE_INFO page, beside the Survival flag. Set,
	//               the select screen says RANDOM MODE. Written once is enough and it has no attract-loop trap,
	//               both measured; it is put back at the end all the same.
	// The entry1 task's state as a word: 0 all through the attract loop, 5 on the select screen, 0x2A in a
	// fight. -1 for any other game.
	int fv2_task_state() const;
	bool fv2_in_attract() const { return fv2_task_state() <= 0; }   // true: no game running (and for any other game)
	// EITHER RELEASE of Fighting Vipers 2: Revision A, and the first release the Yakuza package carries. Every
	// reader and writer below asks this and not the set's name, because what they reach into is work RAM and
	// the two releases lay that out identically (model3.cpp says what was measured).
	bool is_fv2() const { return set == "fvipers2" || set == "fvipers2o"; }
	// AND THE ADDRESSES THAT ARE NOT. These are in the program itself, which the two releases do not share:
	// the first release's is 0x328 shorter in the stretch that holds all of them. nullptr for any other game.
	struct Fv2Sites
	{
		uint32_t roster[3];        // unlock_roster's gate and its two bounds
		uint32_t honey[2];         // honey_costume's armour test and win counter
		uint32_t model_entry[2];   // fv2_redo_fighter_model's two entry points
		uint32_t fighter_ptr[2];   // the two fighter records' pointers (fv2_fighter)
	};
	const Fv2Sites *fv2_sites() const;
	// Honey's other costume, the one Sega gated behind thirty straight wins: two instructions in her own
	// cloth handler, turned always-true, in the same shape as the roster patch -- read before every write, and
	// the caller keeps calling. It goes both ways, the costume being chosen per match. 1 if it wrote just now,
	// 0 if there was nothing to do, -1 for a game this isn't known for.
	int honey_costume(bool on);
	// The select screen's preview built again, for the player whose cursor has not moved: the game builds a
	// fighter's model when the cursor lands on him and nothing watches it afterwards, so a colour chosen
	// between two landings is not seen until this asks for the model again (docs/fv2-honey.md).
	void fv2_redo_fighter_model(int player);
	// A player's *1P COLOR, the costume number the select screen toggles: 0 or 1, -1 for any other game. It is
	// byte 185 of his fighter record (0x00700500, the other player's 0x7000 further on), the entry the colour
	// list is indexed by -- docs/fv2-colours.md. Read rather than counted, because the only thing that knows
	// how many times the player has changed costume is the game.
	int fv2_colour(int player) const;
	// A player's cursor on the select row, 0 to 13 with the hidden fighters in: 12 is KUHN. -1 for any other
	// game (docs/fv2-roster.md).
	int fv2_cursor(int player) const;
	int fv2_survival();             // 1 on, 0 off, -1 not this game
	void fv2_set_survival(bool on);   // (the flag and the operator setting together: the game wants both)
	int fv2_random_chara();         // 1 on, 0 off, -1 not this game
	void fv2_set_random_chara(bool on);
	// ---- what the widescreen HUD asks of the game (main.cpp) ----
	// The game's own state machine, Sega's names, left in RAM as eighty strings in one run: MODE_MAIN at
	// 0x0058FD98 and MODE_SUB beside it. A fight is mode 6 (GAME_INT) or 7 (GAME_DSP) -- and the HUD belongs
	// to those two and to no other screen -- while its sub-states 4 to 10 are the round's announcement, the
	// rows ROUND X is drawn in. 0x00581461 is MODE_INFO's BONUS_STG_FLAG, beside the Survival flag: the
	// bonus stage says so in a byte of its own, and its foot carries BONUS STAGE instead of STAGE n.
	int fv2_mode() const;    // 2 ADV_INT 3 ADV_DSP 4 SEL_INT 5 SEL_DSP 6 GAME_INT 7 GAME_DSP ...; -1 not this game
	int fv2_submode() const; // (only GAME, SEL and ADV mean anything by it)
	int fv2_bonus_stage();   // 1 while the match is the bonus stage, 0 otherwise, -1 not this game
	// ---- WHAT A TWO-PLAYER VERSUS ASKS OF THE GAME (src/host/fv2_versus.h) ----
	//
	// The versus is a mode the BOARD has: player 2 pressing Start on the select screen steps into player 1's
	// game, which the game calls INTRUDE. So nothing below invents a mode -- it is the handful of the game's
	// own bytes that have to be read, asked for or held to reach that mode from a menu, to choose the arena it
	// fights in, and to stand where GAME OVER stands at the end of it. Every address and every rule was
	// measured on this port's console build and is carried over with its measurement (model3.cpp).
	int fv2_submode_request() const;   // what the game is asking for, one tick before it is where it asked to be
	void fv2_hold_submode();           // the sub-state it is in asked for again: held where it stands
	void fv2_cut_submode();            // or the next one asked for: this one cut short
	bool fv2_on_title() const;         // the game's own title screen, as against "no game running"
	// The game parked in Sega's own empty STAGE_SEL while the stage page is up, which is the opposite of a
	// freeze: the game goes on drawing the select screen and the board goes on playing, because it never
	// stopped. Refuses anywhere but the select screen -- sub-state 2 means ROUND_MASK_DSP in a fight.
	bool fv2_park_stage_select();
	bool fv2_leave_stage_select();     // and let go: DECIDE_INT, the one SELECT would have gone to itself
	// The arena, by the stage draw's own table of 27 bytes rather than by a patch on its code: leave one entry
	// free and the draw returns it. A write to DATA, which is what keeps the recompiler on -- a patched
	// instruction drops the PowerPC to the interpreter. HELD, the draw marking its own choice used as it takes
	// it, and given back exactly as it was found.
	static constexpr uint32_t FV2_STAGE_DRAW = 0x004836FF;
	static constexpr int FV2_STAGE_DRAW_N = 27;
	uint8_t fv2_draw_was[FV2_STAGE_DRAW_N] = {};
	bool fv2_draw_held = false;
	int fv2_hold_stage(int scene);
	int fv2_release_stage();
	int fv2_players() const;           // 1 one player, 3 two: the match's branch point asks it first
	int fv2_vs_finish() const;         // the setting a decided versus is read against, in the working copy
	bool fv2_set_vs_finish(int v);     // lent for the length of a way out; the player's own copy is untouched
	// Two of its neighbours in the same GAME ASSIGNMENTS block, which the Versus page offers before the match:
	// MATCH COUNT VS (the test menu's own name for the rounds needed to WIN, 2 to 5) and ROUND TIME VS (the
	// round's length in seconds, 20 to 60 by 5). The LIVE copy, the one the game reads as a match begins, so a
	// change takes at once and goes back to the backup RAM's value at the next boot. -1 where there is none.
	int fv2_rounds_vs() const;
	bool fv2_set_rounds_vs(int v);
	int fv2_round_time_vs() const;
	bool fv2_set_round_time_vs(int v);
	bool fv2_match_over() const;       // the bit NEXT_PROG_SEL branches on: the match, not merely the round
	void fv2_hold_match_over();        // and it put back every frame, the game writing its own count over it
	int fv2_end_match();               // the game's own two conditions, in a round being fought and nowhere else
	void fv2_request_game_over();      // what NEXT_PROG_SEL's own two-player road writes, where it writes it
	// Another match with the same fighters in the same arena, by the road the game takes between two rounds.
	// The two task values must have been read WHILE THE ROUND WAS BEING FOUGHT: the winner inherits the game,
	// so the loser's register is already stopped by the time a panel is up.
	int fv2_rematch(uint32_t entry1_live, uint32_t entry2_live);
	int fv2_task2_state() const;       // player 2's task register, the companion of fv2_task_state
	int fv2_screen_timer() const;      // signed: an expired screen reads negative
	void fv2_expire_screen();          // CONTINUE and GAME OVER are modes of their own: their counter is the lever
	int fv2_scene_index() const;       // the arena now loaded; a change says the end-of-game screens are past
	void fv2_attract_to_title();       // the attract sequencer walked off the end of its own list
	uint32_t fv2_fighter(int player) const;   // 0 when there is no block to speak of
	int fv2_life(int player) const;
	int fv2_life_max(int player) const;
	bool fv2_set_life(int player, int v);
	// THE ROUND'S CLOCK STOPPED BY THE GAME'S OWN SWITCH: bit 0 of CONFIG_CB_DISP (0x0011F04C), which
	// fv2_game_FIGHT_DSP tests before it decrements the timer at all. Held, because that block is a working
	// copy the game loads from its backup. model3.cpp carries the instructions it was read from. TRAINING's
	// first lever (fv2_versus.h).
	int fv2_freeze_timer(bool on);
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
