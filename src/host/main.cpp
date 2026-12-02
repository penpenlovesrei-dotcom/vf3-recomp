// Desktop host: an SDL3 window with VF3's picture in it (widescreen in the fights), keyboard and gamepads for
// both players, pacing at the Model 3's 57.52 Hz (by the sound queue when there is sound, else the clock), smooth
// motion (a picture for each refresh of the screen, up to 120 a second), the in-game menu (as VF1's and VF2's),
// and the board's NVRAM (backup RAM and EEPROM) and the menu's settings kept in a data folder.
//
//   vf3 [vf3.zip] [--arcade] [--fullscreen | --window] [--no-sound] [--volume N] [--music N] [--effects N]
//       [--scale N] [--aspect fit|4:3|16:10|16:9|21:9] [--show-boot] [--interp] [--roms <folder>]
//       [--host [--port N] | --join ADDRESS[:PORT]]   (online by address: a LAN or a VPN, as Online > Play by address)
//       [--game vf3|tb]   (this run's version, Revision D or Team Battle: Game > Version's choice kept as it was)
//
// --volume, --music and --effects (0-100) as the menu's Sound page: the overall volume, and the music's and the
// effects' and voices' within it.
//
// The game's PowerPC code is recompiled to native code from the player's ROM as it starts (src/rec, about 0.2
// s); --interp (or VF3_INTERP=1) runs it on the interpreter instead, the reference it matches frame for frame.
//
// The game and the data folder (the saves, settings.ini, Screenshots, log.txt): a zip named on the command line,
// with vf3_data beside it; else the player's own, roms/vf3.zip in their data folder, which is the program's own
// folder in portable mode (a file named portable.txt beside the program or in the folder above, or beside a Mac's .app: nothing is read
// or written anywhere else), else a "roms" folder's beside the program (the Steam Deck package keeps everything
// in its folder), else the source tree's roms/vf3.zip (from the current folder: vf3_data beside it), else the
// system's (~/Library/Application Support, %APPDATA%, ~/.local/share: "Virtua Fighter 3 Recomp"). The player's
// own is asked for the first time: a file picker for MAME's vf3.zip (Revision D), checked, then copied into
// roms/. A ROM folder of the player's own (--roms <folder>, VF3_ROMS, or roms_folder = <folder> in settings.ini,
// in that order) is looked in first for vf3.zip, and never written to unless a set is picked while it has none.
//
// The menu (Esc, or on a pad View tapped, L3 + R3 or the touchpad click) pauses the game and its sound: Display
// (render scale, antialiasing, picture shape, 3D renderer, smooth motion, background and screen filters, FPS,
// fullscreen), Sound (volume, music, effects and voices), Game (PC or arcade play style, reset), Arcade settings
// (the arcade's own, and its service menu), Controls (each player's pad, keys and pad buttons) and Quit. Its
// choices are kept in settings.ini in the data folder ("key = value"), written when the menu closes (and within
// 3 s of a hotkey's change); the command line wins over them.
//
// The default is the PC way of playing: no boot to sit through (it runs unseen, about two seconds), and free play
// (the game's own coin setting FREE PLAY, the arcade's kept in settings.ini's arcade_coins and given back for the
// arcade way; its FREE PLAY notices hidden), so Start starts. --arcade (or Game > Play style: Arcade) shows the
// boot and takes coins (the 5 and 6 keys, or the Coin bindings).
//
// --scale N (1-6) draws the 3D at N times the arcade's 384 lines; the 2D (text, the HUD) is the arcade's,
// enlarged. Until one is chosen, the scale fits the window as it first opens. F5 steps through them.
// The player's settings are kept as set (as VF1's and VF2's): the governor that held smooth motion to 60 and lowered the
// scale when the computer couldn't keep up runs only in tests (VF3_GOVERN).
//
// --aspect sets the picture's shape; F6 steps through them. The default, fit, follows the window's shape (between
// 4:3 and 80:9). Wider than 4:3, the 3D's view opens out to the sides (the same vertical view) where it covers the
// whole screen (the fights); the 2D stays in the middle 4:3.
//
// Keys:  player 1: arrows, Z guard, X punch, C kick, V escape, 1 start
//        player 2: I J K L, B guard, N punch, M kick, comma escape, 2 start (both remapped in Controls)
//        5 / 6 coins, F2 test, 9 service, Esc the menu, P pause, F3 reset, F5 render scale, F6 picture shape,
//        F9 the timings in the title bar, F11 (or F, Alt+Enter) fullscreen, F12 a screenshot (the picture, into Screenshots in the
//        data folder), Tab held: as fast as it goes, F4 the free camera (free_cam.h: WASD and the mouse, E or Space up,
//        Q or Ctrl down, Shift x4, Alt x0.25, the wheel its speed, the arrows look, R back to the game's camera). In the
//        arcade's test menu Down moves and Start selects.
// Pads:  d-pad or left stick, X guard, A punch, B kick, Y escape, LT guard+punch, RB punch+kick, LB guard+kick,
//        RT all three, Start; Menu (View tapped by default), L3 + R3 or the touchpad click: the menu (View
//        + Start too; View tapped is a coin only when it's set as Coin); View + LB: render scale; View + RB:
//        picture shape; View + R3: the free camera (the left stick moves, the right looks, LT / RT down / up, L3 held
//        x4, LB / RB its speed, Y back to the game's camera).
// Sticks: a joystick SDL doesn't know as a pad (a DirectInput arcade stick) is given a fighting stick's layout
//        (give_stick_layout); Controls > Player > Set up buttons makes one from its own presses (settings.ini's
//        pad_mapping); a gamecontrollerdb.txt in the data folder or beside the program is read too.
//
// Testing without a display:
//   VF3_HIDDEN=1         no window on screen, no sound out (the board still runs); never a dialog
//   VF3_INTERP=1         the PowerPC on the interpreter (as --interp)
//   VF3_QUIT_AFTER=N     quit after N game frames, writing build/host_last.png (the frame) and
//                        build/host_window.png (the window as drawn); such runs save nothing
//   VF3_SCRIPT=file      inputs from an input script (src/host/input_script.h), frame by frame from the boot;
//                        its shots go to build/host_<name>.png
//   VF3_WINDOW=WxH       the window's size in points
//   VF3_DATA=dir         the data folder
//   VF3_PACE_LOG=1       the pacing and the pictures' times every 2 s
//   VF3_KEYS=k@F,...     presses key k (an SDL key name) when game frame F is reached; the window 3 frames later
//                        goes to build/host_window_F.png
//   VF3_HOST_ROOM=1      hosts a room code's match at pass 60 (the code in log.txt), as Online > Host a match
//   VF3_JOIN_CODE=XXXXXX joins that room at pass 60, as Online > Join with a code (VF_LOBBY: another lobby)
//   VF3_RANDOM=1         looks for a random opponent at pass 60, as Online > Random
//   VF3_WATCH_CODE=XXXXXX watches that match at pass 60, as Online > Rooms > Watch (VF_LOBBY: another lobby)
//   VF3_HOST_PUBLIC=1    VF3_HOST_ROOM's room listed in Rooms (its matches may be watched by its code either way)
//   VF3_MENU_KEYS=k,...  presses these keys (esc, up, down, left, right, enter, or SDL key names) 6 passes of the
//                        loop apart from pass 30
//   VF3_TEST_VJOY=...    a virtual stick SDL doesn't know (10 buttons, a hat, 2 axes), pressed at these passes of
//                        the loop: b3@200 its button 3, h1@260 its hat (1 up, 2 right, 4 down, 8 left), +0@300 or
//                        -1@300 an axis to one end (each 8 passes), q@900 quit (a run that saves), p@100 plugged
//                        in then (not at the start); "1": no presses
//   VF3_SHOT_AT=n,...    the window as drawn at these passes of the loop, to build/host_window_at_N.png
//   VF3_TEST_RESIZE=WxH@n the window resized to W x H points at pass n, as by hand (Display > Window size goes Free);
//                        WxH+X+Y@n: and moved to X, Y
//   VF3_TEST_WINDOW_LOG=1 the window's pixels, Window size and the picture's place every 20 passes
//   VF3_ROMS=folder      the player's ROM folder (as --roms)
//   VF3_3D=cpu|gpu|auto  the 3D renderer for this run (as Display > 3D renderer)
//   VF3_GPU3D_NO_PROBE=1 no start-up probe of Direct3D 12 (a quad drawn and read back) before the GPU's check
//   VF3_GPU3D_PROBE_ANY=1 the probe on any driver, not only Direct3D 12
//   VF3_GPU_CHECK_DIR=d  the GPU's start-up check's pictures (gpu.png, cpu.png) into d
//   VF3_WIDE_SKY=0       the stages' 2D sky kept to the middle 4:3 (tests)
//   VF3_SKY_LAG=1        the stages' sky as the game scrolls it (3 frames behind the camera: sky_lead.h)
//   VF3_NO_SKY_ROM=1     the free camera's sky from the tiles in the pattern RAM only, none decoded from the ROM (tests)
//   VF3_NO_SKY_PAST=1    the stages' sky past the screen's top and bottom the screen mirrored, not the game's map
//                        of the backdrop (TileGen::sky_past; tests)
//   VF3_RECORD=dir       a recording (a trailer's footage): from game frame VF3_RECORD_FROM (default 0; before it as
//                        fast as it goes) to VF3_RECORD_TO, 60 pictures a second by the game's clock, not the
//                        real one (smooth motion's in-betweens), the window's whole picture to dir/video.mp4 (by
//                        ffmpeg) and the sound to dir/sound.wav, in step. Use with VF3_HIDDEN and VF3_WINDOW.
//                        VF3_RECORD_HZ=n: n pictures a second instead (120: a 120 Hz screen's in-betweens)
//   VF3_GOVERN=1         the governor on (off for players and tests: the settings as set)
//   VF3_THREADS=N        threads drawing the 3D (default: the cores less 1, 12 at most)
//   VF3_TEST_LOAD=ms:s   each picture ms longer (by the scale's square, from 1x) for the first s seconds after the
//                        start's grace (the governor's tests)
//   VF3_TEST_RAM_LOG=f   the game's RAM hashed every 30 game frames to f (a display setting changes no frame)
//   VF3_TEST_CHIME_WAV=f the match found chime's sound (the game's coin, made at the start) to f, a .wav
//   VF3_TEST_FREECAM_PATH=f the free camera flown along the path in f (free_cam_path.h: keys, orbits round the fighters,
//                        pause and unpause, on the same clock as VF3_TEST_FREECAM's), for footage with VF3_RECORD
//                        (a recording goes on through a pause: a picture each pass, the sound silent meanwhile).
//                        VF3_TEST_FREECAM_PATH_LOG=1: every 30 ticks where the game's camera is round the fighters, as a
//                        path's "rel" key has it (for writing one)
//   VF3_TEST_CRT_FAILED=1 Screen filter and colours' rows as with a renderer that can't do the CRT colours (the line under them)
//   VF3_TEST_BANKS=1     log@F lists the backdrop map's banks too (where the table and the screen have each) and its rows'
//   VF3_TEST_FREECAM=... the free camera at these times: on@F, off@F, yaw@F=deg, pitch@F=deg (from the game's camera as it
//                        was when the free camera started, not added up), move@F=x,y,z (right,
//                        world up, forward as it looks, in view units), reset@F, pause@F (P), shot@F=name (the window
//                        to build/host_freecam_name.png), log@F (the game camera, the models' place, the sky's map), trace@F (each frame's camera and backdrop place), quit@F; F a game frame, counted on by the passes while the
//                        game is stopped (paused), so a paused game's camera can be flown and shot
#include "version.h"      // VF3_VERSION, VF3_DATE (made by the Makefile from git)
#include "online.h"
#include "links.h"
#include "text.h"
#include "chime.h"
#include "fv2_modes.h"
#include "fv2_versus.h"
#include "fv2_stages.h"
#include "fv2_training.h"   // TRAINING's column of inputs (it includes the glyph sheet it writes with)
#include "../video/hud_names.h"
#include "../video/dural_cell.h"
#include "../video/tex3d_hd.h"
#include "../video/fv2_kuhn_name.h"
#include "../video/fv2_bm_name.h"
#include "../video/fv2_hud_name.h"
#include "flags.h"
#include "../machine/fv2_portraits.h"
#include "../machine/model3.h"
#include "../machine/romset.h"
#include "../rec/ppc_rec.h"
#include "../sound/soundboard.h"
// The Yakuza package's own sound, which stands in for the whole sound board when the game is played from
// that package: it takes the same MIDI and gives the same samples (yakuza/src/sound/fv2_cri.h).
#include "fv2_cri.h"
#include "../sound/coin_sound.h"
#include "../video/tilegen.h"
#include "../video/tile_worker.h"
#include "../video/sky_lead.h"
#include "../video/r3d_scene.h"
#include "../video/r3d_raster.h"
#include "../video/parallel.h"
#include "png.h"
#include "input_script.h"
#include "dural_stage.h"
#include "free_cam.h"
#include "free_cam_path.h"
#include "menu.h"
#include "crt_colours.h"
#include "controls.h"
#include "sysinfo.h"
#include "d3d11_map.h"
#include "../gpu/r3d_gpu.h"
#include <SDL3/SDL.h>
#ifdef _WIN32
#include <SDL3/SDL_main.h>   // WinMain, and argv as UTF-8
// A laptop with two graphics chips (NVIDIA Optimus, AMD switchable graphics): the game on the faster one, not the one
// in the processor, whatever Windows would pick. The drivers look for these two in the program's exports.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif
#include <algorithm>
#include <utility>
#include <cctype>
#include <array>
#include <chrono>
#include <condition_variable>
#include <future>
#include <mutex>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <map>
#include <atomic>
#include <deque>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <thread>
#if defined(__APPLE__)
#include <pthread.h>
#include <sys/qos.h>
#endif
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>   // (relaunch: CreateProcessW)
#include <io.h>
#define isatty _isatty
#define fileno _fileno
#else
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <mach-o/dyld.h>   // (_NSGetExecutablePath: relaunch)
#include <spawn.h>         // (posix_spawn: relaunch, the app opened again by macOS)
extern char **environ;
#endif

// Every message box goes through here: a test run (VF3_HIDDEN) never shows one (nor a file picker); the message
// goes to stderr (log.txt without a console) instead.
static bool message_box(SDL_MessageBoxFlags flags, const char *title, const std::string &msg)
{
	if (getenv("VF3_HIDDEN")) { fprintf(stderr, "(hidden: no dialog) %s\n", msg.c_str()); return false; }
	return SDL_ShowSimpleMessageBox(flags, title, msg.c_str(), nullptr);
}

namespace {

constexpr double FRAME_HZ = 57.524160;       // the Model 3's frame rate (the reference's timing)
constexpr int SOUND_RATE = 44100;
constexpr float LEVEL = 4.0f;                 // --volume 100: the board's output raised 12 dB (it peaks well under full scale), limited
// And the package's bank, which is the other kind of source: mastered to the ceiling, where the board
// peaks 18 dB under it. Measured over one arcade route played from the archive (176 s, the sound
// commands captured with VF3_MIDI_LOG and replayed by yakuza/tools/sound/play_midi), loudest three
// seconds against loudest three seconds: the board as the player hears it -20.9 dBFS, the bank -10.3,
// so the bank was 10.7 dB louder than the same game played the other way. This brings them together.
constexpr float BANK_LEVEL = 0.29f;
constexpr int MAX_SCALE = 6;

std::string find_assets()
{
	const char *base = SDL_GetBasePath();
	const std::string b = base ? base : "";
	for (const std::string &d : { b + "assets", b + "../../assets", std::string("assets") })
		if (FILE *f = fopen((d + "/ui/menu.rml").c_str(), "rb")) { fclose(f); return d; }
	return "assets";
}

// A folder as the player writes it: "~" (or "~/...") is their home folder; quotes around it are dropped; a
// relative one is taken from `base` (settings.ini's folder) or the current folder.
std::string player_folder(std::string f, const std::string &base = std::string())
{
	while (!f.empty() && (f.back() == ' ' || f.back() == '\t')) f.pop_back();
	if (f.size() >= 2 && (f[0] == '"' || f[0] == '\'') && f.back() == f[0]) f = f.substr(1, f.size() - 2);
	if (f.empty()) return f;
	if (f[0] == '~' && (f.size() == 1 || f[1] == '/' || f[1] == '\\')) {
		const char *h = getenv("HOME");
		if (!h || !*h) h = getenv("USERPROFILE");
		if (h && *h) f = std::string(h) + f.substr(1);
	}
	std::filesystem::path p(f);
	std::error_code ec;
	if (p.is_relative()) p = base.empty() ? std::filesystem::absolute(p, ec) : std::filesystem::path(base) / p;
	p = p.lexically_normal();
	if (!p.has_filename() && p.has_relative_path()) p = p.parent_path();
	return p.string();
}

// The program's folder, with a separator at the end: a Mac app's is the folder the .app is in
std::string program_folder()
{
	const char *base = SDL_GetBasePath();
	std::string b = base ? base : "";
	const std::string in_app = ".app/Contents/Resources/";
	if (b.size() > in_app.size() && b.compare(b.size() - in_app.size(), in_app.size(), in_app) == 0) {
		b.resize(b.size() - in_app.size());
		b.resize(b.find_last_of('/') + 1);
	}
	return b;
}

// Portable mode, as the player asks for it: a file named portable.txt beside the program, or in the folder above it
// (its name as found, else null). Any contents; "portable" and Windows' portable.txt.txt (a New Text Document renamed
// with its extension hidden) count too. The folder above: the download unzips into a folder of its own, and a
// portable.txt put in the folder it was unzipped to went unseen (VF2, a player's report). Looked for with SDL (UTF-8
// names, as on a drive whose folders have accents), not std::filesystem (Windows' code page there). As VF2's.
const char *portable_marker(const std::string &folder)
{
	if (folder.empty()) return nullptr;
	std::string up = folder;
	while (!up.empty() && (up.back() == '/' || up.back() == '\\')) up.pop_back();
	const size_t cut = up.find_last_of("/\\");
	up = cut == std::string::npos ? std::string() : up.substr(0, cut + 1);
	static const char *const NAMES[] = { "portable.txt", "portable", "portable.txt.txt" };
	static const char *const BESIDE[] = { "portable.txt beside the program", "portable beside the program", "portable.txt.txt beside the program" };
	static const char *const ABOVE[] = { "portable.txt in the folder above", "portable in the folder above", "portable.txt.txt in the folder above" };
	for (int above = 0; above < 2; above++) {
		const std::string &dir = above ? up : folder;
		if (dir.empty()) continue;
		for (int k = 0; k < 3; k++) {
			SDL_PathInfo info;
			if (SDL_GetPathInfo((dir + NAMES[k]).c_str(), &info) && info.type == SDL_PATHTYPE_FILE) return above ? ABOVE[k] : BESIDE[k];
		}
	}
	return nullptr;
}

const float ASPECTS[] = { 0.0f, 4.0f / 3.0f, 16.0f / 10.0f, 16.0f / 9.0f, 64.0f / 27.0f };
const char *const ASPECT_NAMES[] = { "fit", "4:3", "16:10", "16:9", "21:9" };
constexpr int N_ASPECTS = 5;

bool g_pc_mode = true;

struct pad_state
{
	bool back_was = false, back_combo = false, start_was = false;
	bool menu_was = false, touch_was = false, sticks_was = false;   // the menu's other buttons (edges)
	int coin_frames = 0, start_seq = -1;
};

enum class hotkey { none, menu, scale, aspect };

// The cabinet's own buttons (the players' are in controls.h, set in the menu)
struct sys_key { SDL_Scancode key; int what; };
enum { SK_COIN1, SK_COIN2, SK_TEST, SK_SERVICE };
const sys_key SYS_KEYS[] = {
	{ SDL_SCANCODE_5, SK_COIN1 }, { SDL_SCANCODE_6, SK_COIN2 }, { SDL_SCANCODE_F2, SK_TEST }, { SDL_SCANCODE_9, SK_SERVICE },
};

// The controls for the next frame, from the keyboard and the pads, and the hotkeys pressed on a pad. The PC way's
// Start: two coins (a credit, as the game is set), then Start.
hotkey read_inputs(m3::Controls &c, SDL_Gamepad *pads[2], pad_state ps[2], const player_controls ctl[2])
{
	c = m3::Controls();
	const bool *ks = SDL_GetKeyboardState(nullptr);
	for (const auto &k : SYS_KEYS)
		if (ks[k.key]) {
			if (k.what == SK_COIN1) c.coin[0] = true;
			if (k.what == SK_COIN2) c.coin[1] = true;
			if (k.what == SK_TEST) c.test[0] = true;
			if (k.what == SK_SERVICE) c.service[0] = true;
		}
	auto key = [&](SDL_Scancode k) { return k != SDL_SCANCODE_UNKNOWN && ks[k]; };
	auto keys = [&](const player_controls &c, int a) { return key(c.key[a]) || key(c.key2[a]); };   // (either of a control's keys)
	hotkey hk = hotkey::none;
	static bool key_start_was[2], key_coin_was[2], pad_coin_was[2], key_menu_was[2];
	for (int p = 0; p < 2; p++) {
		pad_state &st = ps[p];
		bool up = false, down = false, left = false, right = false, g = false, pu = false, k = false, e = false;
		auto act = [&](int a) {
			switch (a) {
			case C_UP: up = true; break;
			case C_DOWN: down = true; break;
			case C_LEFT: left = true; break;
			case C_RIGHT: right = true; break;
			case C_GUARD: g = true; break;
			case C_PUNCH: pu = true; break;
			case C_KICK: k = true; break;
			case C_ESCAPE: e = true; break;
			case C_GUARD_PUNCH: g = pu = true; break;
			case C_PUNCH_KICK: pu = k = true; break;
			case C_GUARD_KICK: g = k = true; break;
			case C_ALL_THREE: g = pu = k = true; break;
			default: break;
			}
		};
		auto press_start = [&] {
			st.start_seq = 0;
		};
		for (int a = 0; a < C_START; a++)
			if (keys(ctl[p], a)) act(a);
		const bool kstart = keys(ctl[p], C_START);
		bool start_held = kstart;   // (held, as the cabinet's: a character chosen with Start held is in the 2P outfit)
		if (kstart && !key_start_was[p]) press_start();
		key_start_was[p] = kstart;
		const bool kcoin = keys(ctl[p], C_COIN);
		if (kcoin && !key_coin_was[p] && !g_pc_mode) st.coin_frames = 6;
		key_coin_was[p] = kcoin;
		// a key set as Menu opens it too (Esc always does)
		const bool kmenu = keys(ctl[p], C_MENU);
		if (kmenu && !key_menu_was[p]) hk = hotkey::menu;
		key_menu_was[p] = kmenu;
		if (SDL_Gamepad *gp = pads[p]) {
			auto btn = [&](SDL_GamepadButton x) { return SDL_GetGamepadButton(gp, x); };
			const int lx = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTX), ly = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTY);
			const int dead = 12000;
			const bool back = btn(SDL_GAMEPAD_BUTTON_BACK);
			const bool start = ctl[p].pad_either(gp, C_START);
			// Coin and Menu on View are its tap (below), so View + LB and the like stay hotkeys
			const int coin_code = ctl[p].pad[C_COIN], menu_code = ctl[p].pad[C_MENU];
			const bool pcoin = (coin_code != SDL_GAMEPAD_BUTTON_BACK && player_controls::pad_down(gp, coin_code)) || player_controls::pad_down(gp, ctl[p].pad2[C_COIN]);
			if (pcoin && !pad_coin_was[p] && !g_pc_mode) st.coin_frames = 6;
			pad_coin_was[p] = pcoin;
			const bool pmenu = (menu_code != SDL_GAMEPAD_BUTTON_BACK && player_controls::pad_down(gp, menu_code)) || player_controls::pad_down(gp, ctl[p].pad2[C_MENU]);
			if (pmenu && !st.menu_was && !back) hk = hotkey::menu;   // (View held: LB and RB are its hotkeys)
			st.menu_was = pmenu;
			// L3 + R3 and the touchpad click (a PlayStation pad's) always open the menu as well, so a
			// pad without a View button, or with Menu moved, can't be locked out of it
			const bool sticks = btn(SDL_GAMEPAD_BUTTON_LEFT_STICK) && btn(SDL_GAMEPAD_BUTTON_RIGHT_STICK);
			if (sticks && !st.sticks_was) hk = hotkey::menu;
			st.sticks_was = sticks;
			bool touch_bound = false;
			for (int a = C_GUARD; a < C_COUNT; a++) touch_bound |= ctl[p].pad[a] == SDL_GAMEPAD_BUTTON_TOUCHPAD || ctl[p].pad2[a] == SDL_GAMEPAD_BUTTON_TOUCHPAD;
			const bool touch = !touch_bound && btn(SDL_GAMEPAD_BUTTON_TOUCHPAD);
			if (touch && !st.touch_was) hk = hotkey::menu;
			st.touch_was = touch;
			if (btn(SDL_GAMEPAD_BUTTON_DPAD_UP) || ly < -dead) up = true;
			if (btn(SDL_GAMEPAD_BUTTON_DPAD_DOWN) || ly > dead) down = true;
			if (btn(SDL_GAMEPAD_BUTTON_DPAD_LEFT) || lx < -dead) left = true;
			if (btn(SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || lx > dead) right = true;
			if (back) {
				const bool pstart = btn(SDL_GAMEPAD_BUTTON_START);
				const bool lb = btn(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER), rb = btn(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
				if (pstart && !st.start_was) { hk = hotkey::menu; st.back_combo = true; }
				static bool lb_was[2], rb_was[2];
				if (lb && !lb_was[p]) { hk = hotkey::scale; st.back_combo = true; }
				if (rb && !rb_was[p]) { hk = hotkey::aspect; st.back_combo = true; }
				if (btn(SDL_GAMEPAD_BUTTON_RIGHT_STICK)) st.back_combo = true;   // (View + R3: the free camera's, read each pass)
				lb_was[p] = lb; rb_was[p] = rb;
			} else {
				for (int a = C_GUARD; a < C_START; a++)
					if (ctl[p].pad_either(gp, a)) act(a);
				if (start && !st.start_was) press_start();
				start_held |= start;
			}
			// View tapped on its own: whichever of Menu and Coin it's set as
			if (!back && st.back_was && !st.back_combo) {
				if (menu_code == SDL_GAMEPAD_BUTTON_BACK) hk = hotkey::menu;
				else if (coin_code == SDL_GAMEPAD_BUTTON_BACK && !g_pc_mode) st.coin_frames = 6;
			}
			if (!back) st.back_combo = false;
			st.back_was = back;
			st.start_was = back ? btn(SDL_GAMEPAD_BUTTON_START) : start;
		}
		c.up[p] = up; c.down[p] = down; c.left[p] = left; c.right[p] = right;
		c.guard[p] = g; c.punch[p] = pu; c.kick[p] = k; c.escape[p] = e;
		if (st.coin_frames > 0) { c.coin[p] = true; st.coin_frames--; }
		// Start, held 6 frames
		if (st.start_seq >= 0) {
			const int s = st.start_seq++;
			if (s < 6) c.start[p] = true;
			else st.start_seq = -1;
		}
		if (start_held) c.start[p] = true;
	}
	static const bool vjoy_log = getenv("VF3_TEST_VJOY") != nullptr;   // (tests: player 1's controls as they change)
	if (vjoy_log) {
		static std::string was;
		std::string now;
		const bool *f[] = { c.up, c.down, c.left, c.right, c.guard, c.punch, c.kick, c.escape, c.start };
		static const char *const N[] = { "up", "down", "left", "right", "guard", "punch", "kick", "escape", "start" };
		for (int i = 0; i < 9; i++) if (f[i][0]) now += std::string(now.empty() ? "" : " ") + N[i];
		if (now != was) fprintf(stderr, "(test) player 1: %s\n", now.empty() ? "-" : now.c_str());
		was = now;
	}
	return hk;
}

// ---- sticks SDL doesn't know ----
// A joystick SDL has no gamepad mapping for (a DirectInput arcade stick: HORI's Virtua Stick, the Astro City Mini's)
// isn't a gamepad to SDL, and the game reads only gamepads (Supermodel reads the joystick's own buttons). Each is
// given a fighting stick's layout by its GUID, a mapping as SDL's own database has them (buttons 0-7 as A B X Y LB RB
// LT RT, 8 View and 9 Start, the hat the d-pad, axes 0 and 1 the left stick), so it shows up as a pad and the rest
// (Controls' Pad and Pad buttons, the menu, online) is as for any pad. Controls > Player > Set up buttons makes one of
// its own from what's pressed, kept in settings.ini's pad_mapping lines. A gamecontrollerdb.txt in the data folder or
// beside the program is read first, and the player's own mappings after it: both win over the layout given here.
// The GUIDs given the stick's layout here (Any pad takes the pads SDL knows first, then these)
std::set<std::string> g_stick_guids;

std::string joystick_guid(SDL_JoystickID id)
{
	char buf[64];
	SDL_GUIDToString(SDL_GetJoystickGUIDForID(id), buf, sizeof buf);
	return buf;
}

// a name as a mapping holds it (no commas: they part its fields)
std::string mapping_name(const char *n)
{
	std::string s = n && *n ? n : "Joystick";
	for (char &c : s) if (c == ',') c = ' ';
	return s;
}

// A joystick that isn't a gamepad given the stick's layout (true if it was). Not wheels, flight sticks and the like
// (an axis held at one end would hold a direction), nor one without buttons.
bool give_stick_layout(SDL_JoystickID id)
{
	static std::set<SDL_JoystickID> looked;   // (each joystick once: opening a DirectInput one is slow, and open_pads asks often)
	if (SDL_IsGamepad(id) || !looked.insert(id).second) return false;
	switch (SDL_GetJoystickTypeForID(id)) {
	case SDL_JOYSTICK_TYPE_WHEEL: case SDL_JOYSTICK_TYPE_FLIGHT_STICK: case SDL_JOYSTICK_TYPE_THROTTLE:
	case SDL_JOYSTICK_TYPE_GUITAR: case SDL_JOYSTICK_TYPE_DRUM_KIT: return false;
	default: break;
	}
	SDL_Joystick *j = SDL_OpenJoystick(id);
	if (!j) return false;
	const int nb = SDL_GetNumJoystickButtons(j), nh = SDL_GetNumJoystickHats(j), na = SDL_GetNumJoystickAxes(j);
	const std::string name = mapping_name(SDL_GetJoystickName(j)), guid = joystick_guid(id);
	// (axes 0 and 1 the left stick only if both rest in the middle: a slider or a trigger resting at one end would hold
	// a direction)
	bool centred = na >= 2;
	SDL_UpdateJoysticks();   // (a DirectInput device's axes read once: its initial state isn't always known yet)
	for (int a = 0; a < 2 && centred; a++) {
		Sint16 rest = 0;
		if (SDL_GetJoystickAxisInitialState(j, a, &rest) && std::abs(int(rest)) > 8000) centred = false;
		if (std::abs(int(SDL_GetJoystickAxis(j, a))) > 8000) centred = false;
	}
	SDL_CloseJoystick(j);
	// (a fighting stick: buttons, and a hat, six buttons, or four with a stick's two axes; anything less, as the HID
	// device a keyboard's lights or a media key can show up as, isn't made a pad, or it would take a player)
	if (nb <= 0 || (nh == 0 && nb < 6 && !(nb >= 4 && centred))) {
		if (nb > 0 || nh > 0) fprintf(stderr, "a joystick SDL doesn't know: %s (%s): %d buttons, %d hats, %d axes: not a stick, left alone\n", name.c_str(), guid.c_str(), nb, nh, na);
		return false;
	}
	static const char *const BUTTONS[] = { "a", "b", "x", "y", "leftshoulder", "rightshoulder", "lefttrigger", "righttrigger" };
	std::string m = guid + "," + name + ",";
	for (int b = 0; b < std::min(nb, 8); b++) m += std::string(BUTTONS[b]) + ":b" + std::to_string(b) + ",";
	if (nb >= 10) m += "back:b8,start:b9,";   // (most sticks' Select and Start, after their eight)
	else if (nb == 9) m += "start:b8,";
	if (nh > 0) m += "dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,";
	if (centred) m += "leftx:a0,lefty:a1,";
	if (SDL_AddGamepadMapping(m.c_str()) < 0) {
		fprintf(stderr, "a joystick SDL doesn't know: %s (%s): couldn't give it a stick's layout: %s\n", name.c_str(), guid.c_str(), SDL_GetError());
		return false;
	}
	g_stick_guids.insert(guid);
	fprintf(stderr, "a joystick SDL doesn't know: %s (%s): given a stick's layout; set its buttons in Controls\n", name.c_str(), guid.c_str());
	return true;
}

void give_unknown_sticks()
{
	int n = 0;
	SDL_JoystickID *ids = SDL_GetJoysticks(&n);
	for (int i = 0; i < n; i++) give_stick_layout(ids[i]);
	SDL_free(ids);
}

// The player's gamecontrollerdb.txt (SDL's community database's format), in the data folder or beside the program,
// then their own mappings (Set up buttons'), before the pads are opened: so both win over a stick's layout.
void load_pad_mappings(const std::string &data, const std::string &program, const std::vector<std::string> &own)
{
	std::set<std::string> seen;
	for (std::string dir : { data, program }) {
		while (!dir.empty() && (dir.back() == '/' || dir.back() == '\\')) dir.pop_back();
		if (dir.empty()) continue;
		const std::string f = dir + "/gamecontrollerdb.txt";   // (as UTF-8, for SDL: not std::filesystem's, Windows' code page)
		if (!seen.insert(f).second) continue;
		SDL_PathInfo info;
		if (!SDL_GetPathInfo(f.c_str(), &info) || info.type != SDL_PATHTYPE_FILE) continue;
		const int n = SDL_AddGamepadMappingsFromFile(f.c_str());
		if (n < 0) fprintf(stderr, "pads: couldn't read %s: %s\n", f.c_str(), SDL_GetError());
		else fprintf(stderr, "pads: %d mappings from %s\n", n, f.c_str());
	}
	for (const std::string &m : own)
		if (SDL_AddGamepadMapping(m.c_str()) < 0) fprintf(stderr, "pads: a pad_mapping in settings.ini wasn't taken (%s): %s\n", SDL_GetError(), m.c_str());
		else {
			const size_t a = m.find(','), b = m.find(',', a + 1);
			fprintf(stderr, "pads: the buttons set up in Controls for %s (%s)\n", m.substr(a + 1, b - a - 1).c_str(), m.substr(0, a).c_str());
		}
}

// A save is used only if it's the right size.
bool load_blob(const std::string &path, void *dst, size_t n)
{
	FILE *f = fopen(path.c_str(), "rb");
	if (!f) return false;
	std::vector<uint8_t> buf(n + 1);
	const size_t got = fread(buf.data(), 1, n + 1, f);
	fclose(f);
	if (got != n) return false;
	memcpy(dst, buf.data(), n);
	return true;
}

bool flush_to_disk(FILE *f)
{
	if (fflush(f) != 0) return false;
#ifdef _WIN32
	return _commit(_fileno(f)) == 0;
#else
	return fsync(fileno(f)) == 0;
#endif
}

bool replace_file(const std::string &path, const std::string &tmp)
{
	std::error_code ec;
	std::filesystem::rename(tmp, path, ec);
	if (ec) { std::filesystem::remove(tmp, ec); return false; }
	return true;
}

// Written beside the old file, flushed to the disk, then swapped in: a crash mid-save leaves the previous one whole.
bool save_blob(const std::string &path, const void *src, size_t n)
{
	const std::string tmp = path + ".tmp";
	FILE *f = fopen(tmp.c_str(), "wb");
	if (!f) return false;
	const bool ok = fwrite(src, 1, n, f) == n && flush_to_disk(f);
	if (fclose(f) != 0 || !ok) { std::error_code ec; std::filesystem::remove(tmp, ec); return false; }
	return replace_file(path, tmp);
}

// The GPU's start marker: written in place and flushed (no swap: a rename's not on the disk until the folder is, and
// a crash that takes the machine down in the driver would lose it).
bool write_marker(const std::string &path, const char *text)
{
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) return false;
	const size_t n = strlen(text);
	const bool ok = fwrite(text, 1, n, f) == n && flush_to_disk(f);
	return fclose(f) == 0 && ok;
}

// Saves written off the game's thread (as VF1's and VF2's): each flushed to the disk took tens of milliseconds on a
// hard disk, a hitch every few seconds while the arcade's bookkeeping kept changing the backup RAM in play. put copies
// the bytes and returns; the writer thread writes the newest copy of each file; finish writes what's left and stops
// (a put after it is dropped: the caller writes the final copies itself).
struct bg_saver
{
	std::mutex m;
	std::condition_variable cv;
	std::map<std::string, std::vector<uint8_t>> pending;
	bool stop = false;
	std::thread writer{ [this] { run(); } };   // (last: started once the rest is made)

	void put(const std::string &path, const void *src, size_t n)
	{
		std::vector<uint8_t> bytes(static_cast<const uint8_t *>(src), static_cast<const uint8_t *>(src) + n);
		{
			std::lock_guard<std::mutex> lk(m);
			if (stop) return;
			pending[path] = std::move(bytes);
		}
		cv.notify_one();
	}
	void run()
	{
		for (;;) {
			std::map<std::string, std::vector<uint8_t>> now;
			{
				std::unique_lock<std::mutex> lk(m);
				cv.wait(lk, [&] { return stop || !pending.empty(); });
				if (pending.empty() && stop) return;
				now.swap(pending);
			}
			for (auto &[path, bytes] : now)
				if (!save_blob(path, bytes.data(), bytes.size())) fprintf(stderr, "couldn't save %s\n", path.c_str());
		}
	}
	void finish()
	{
		{
			std::lock_guard<std::mutex> lk(m);
			stop = true;
		}
		cv.notify_one();
		if (writer.joinable()) writer.join();
	}
	~bg_saver() { finish(); }
};

uint64_t fnv(const void *p, size_t n, uint64_t h = 1469598103934665603ull)
{
	for (size_t i = 0; i < n; i++) h = (h ^ static_cast<const uint8_t *>(p)[i]) * 1099511628211ull;
	return h;
}

// The menu's choices and the controls, kept in settings.ini in the data folder ("key = value").
// scale 0: none chosen yet (the one that fits the window).
struct settings
{
	static constexpr int VERSION = 3;
	int version = VERSION;
	bool upgraded = false;   // (an upgrade made as it was read: saved at once)
	int scale = 0, aspect = 0, volume = 100, renderer3d = 2;   // renderer3d: 0 the CPU, 1 the GPU, 2 Auto
	int music = 100, effects = 100;   // within the volume
	int arcade_coin = -2;   // the arcade way's coin setting, while the PC way's FREE PLAY replaces it (-1 none to give back, -2 none kept yet)
	std::string roms_folder;
	int dural = 0;      // Dural on the select (a cheat): 0 off, else on (1-3, from when it was per player)
	int dural_stage = 0;   // Dural's stage (a cheat, issue #22): the stage screen's pick confirmed with 1 Guard, 2 Start (0 off)
	bool random_order = false;   // Revision D's CPU opponents in a random order (issue #30; offline only)
	bool debug_mode = false;     // Arcade settings > Debug mode, the arcade's own (Model3::debug_mode; offline only, issue #37)
	std::string language = "auto";   // Game > Language: auto (the system's), or a language's code (tr::choice_key)
	bool log = true;    // log.txt written (Game > Log file: read before the log's opened, so from the next start)
	bool full_roster = true;   // Fighting Vipers 2's hidden fighters open (Game > Hidden fighters): this port's default, and what the package was made for
	bool toonz = true;  // Display > Imai Toonz Portraits: the select screen's sixteen faces redrawn, on from the first start
	bool tb_one = true; // Team Battle: a Start that begins a game held Down with it, the arcade's way into 1 vs 1 (false: 3 vs 3)
	std::string game;   // the program played, its set's name ("vf3", "vf3tb"): Game > Version, when the zips hold both
	static constexpr const char *BUILD = VF3_VERSION " " VF3_DATE " " VF3_COMMIT;   // (what gpu3d_failed was learnt by)
	std::string gpu3d_failed;   // SDL_GPU's drivers whose 3D failed here ("direct3d12 vulkan"): the next start tries the next
	bool fullscreen = false, arcade = false, show_fps = false, smooth = true;
	bool hud = true;    // Display > HUD: the 2D over a fight (energy bars, timer, names...) drawn; off: the 3D and the backdrop only
	bool wide_hud = true;   // Display > Picture > Widescreen HUD: in a fight, the HUD's bands spread to the edges of a picture wider than 4:3
	bool vsync = true;  // Display > V-Sync: each picture presented at a refresh (off: at once, maybe torn)
	int frame_limit = -1;    // Display > Frame limit: the pictures a second at most, 30 60 120 144; 0 none, -1 the screen's refresh rate (a first start's;
	                         // a settings.ini from before it was kept there, or from when 120 was the default and unsaved, stays at 120: load)
	// Fullscreen as a borderless window a line taller than the screen, never the driver's own (issue #7: AMD's Vulkan
	// on Windows froze in its exclusive fullscreen): the way on Windows unless fullscreen_exclusive = 1 (Display >
	// Fullscreen mode); elsewhere the system's own (a Mac's Spaces, the Deck's gamescope) unless fullscreen_window = 1
	// (the key issue #7's test was, kept: on Windows it's the default anyway)
	bool fs_window = false, fs_exclusive = false;
	bool timings = false;    // F9: the timings in the title bar
	bool smooth_bg = true;   // the 2D backgrounds (the layers below the 3D) scaled smoothly, not as blocks
	bool sharp_textures = true;   // the 3D's textures' mipmap levels for the picture's size (false: the arcade's, video::Raster::arcade_lod)
	int filter = 0;          // the screen filter: 0 off, 1 scanlines, 2 CRT
	OnlineSettings online;   // the Online page's
	int crt_colours = 0;     // an arcade monitor's colours: 0 off, 1-5 as Supermodel's (crt::PRESETS)
	int brightness = 100, gamma = 100;   // the player's brightness and gamma (%: crt_colours.h)
	int graphics = 0;        // Windows: the GPU renderer's driver, 0 Auto (Vulkan first, Direct3D 12 if it fails), 1 Direct3D 12 first
	int aa = 1;              // antialiasing: the 3D drawn aa times larger each way and averaged (1 off)
	int window_scale = 0;    // Display > Window size: the window k times the arcade's 384 lines high, its 4:3 512 x k wide
	                         // (each arcade line k of the screen's); 0 Free (as the player sizes it)
	// The window's place and size as last left in a window (issue #21: an OBS capture kept from start to start), in
	// the window's own units (points on a Mac, as SDL_CreateWindow takes them); window_w 0: none yet. Maximised: the
	// size under it kept, maximised again at the start
	int window_w = 0, window_h = 0, window_x = 0, window_y = 0;
	bool window_max = false;
	player_controls ctl[2] = { player_controls::defaults(0), player_controls::defaults(1) };
	std::vector<std::string> pad_mappings;   // pad_mapping lines: SDL mappings made in Controls > Set up buttons (one a pad)

	void load(const std::string &path)
	{
		FILE *f = fopen(path.c_str(), "r");
		if (!f) return;
		std::map<std::string, std::string> kv;
		char line[1100], key[64], val[1024];
		while (fgets(line, sizeof line, f))
			if (sscanf(line, " %63[a-z0-9_] = %1023[^\r\n]", key, val) == 2) {
				if (!strcmp(key, "pad_mapping")) pad_mappings.push_back(val);   // (several: one a pad)
				else kv[key] = val;
			}
		fclose(f);
		auto num = [&](const char *k, int &v, int lo, int hi) {
			auto it = kv.find(k);
			if (it != kv.end()) v = std::clamp(atoi(it->second.c_str()), lo, hi);
		};
		auto flag = [&](const char *k, bool &v) { int i = v; num(k, i, 0, 1); v = i; };
		num("scale", scale, 0, MAX_SCALE);
		num("picture_shape", aspect, 0, N_ASPECTS - 1);
		num("volume", volume, 0, 100);
		num("music_volume", music, 0, 100);
		num("effects_volume", effects, 0, 100);
		num("arcade_coins", arcade_coin, -2, m3::Model3::COIN_FREE_PLAY - 1);
		num("renderer_3d", renderer3d, 0, 2);
		if (auto it = kv.find("roms_folder"); it != kv.end()) roms_folder = it->second;
		if (auto it = kv.find("game"); it != kv.end() && m3::find_profile(it->second.c_str())) game = it->second;
		num("cheat_dural", dural, 0, 3);
		num("cheat_dural_stage", dural_stage, 0, 2);
		if (dural_stage == 2) dural_stage = 1;   // (Start as the trigger took the game's own Start + button away: issue #36; Guard now)
		flag("arcade_random_order", random_order);
		flag("cheat_debug_mode", debug_mode);
		if (auto it = kv.find("online_name"); it != kv.end()) online.name = online_menu::clean_name(it->second);
		if (auto it = kv.find("online_address"); it != kv.end()) online.address = online_menu::clean_address(it->second);
		if (auto it = kv.find("online_lobby"); it != kv.end() && (it->second.rfind("https://", 0) == 0 || it->second.rfind("http://", 0) == 0))
			online.lobby = it->second.substr(0, 200);   // (another lobby than the built-in one: tests, a server of one's own)
		num("online_delay", online.delay, -1, 10);
		num("online_port", online.port, 1024, 65535);
		num("online_connection", online.show_connection, 0, 2);
		flag("online_hide_ip", online.hide_ip);
		num("online_max_ping", online.max_ping, 0, 1000);
		flag("online_chime", online.chime);
		flag("online_stage_select", online.stage_select);
		if (auto it = kv.find("online_room_name"); it != kv.end()) online.room_name = online_menu::clean_room(it->second);
		num("online_room_listed", online.room_who, 0, 2);
		num("online_rooms_show", online.rooms_show, 0, 2);
		flag("online_quick_listed", online.quick_listed);
		// Stage select online turned on once for everyone (issue #32, as VF1's vs_rounds_3): a settings.ini without the
		// online_stage_select_on marker has it on at this build's first start (saved at once, the marker with it; not
		// written, tried again later and on again at the next start), the player's Off kept after it
		if (!kv.empty() && !kv.count("online_stage_select_on")) {
			if (!online.stage_select) fprintf(stderr, "settings: stage select online turned on (once: Online > Settings turns it off)\n");
			online.stage_select = true;
			upgraded = true;
		}
		if (auto it = kv.find("gpu_3d_failed"); it != kv.end()) gpu3d_failed = it->second;
		std::string failed_build;
		if (auto it = kv.find("gpu_3d_failed_build"); it != kv.end()) failed_build = it->second;
		flag("fullscreen", fullscreen);
		flag("arcade_mode", arcade);
		flag("frame_timings", timings);
		flag("show_fps", show_fps);
		flag("hud", hud);
		flag("vsync", vsync);
		if (!kv.count("frame_limit")) frame_limit = 120;   // (settings kept by a version whose limit was 120: no one's changes under them)
		num("frame_limit", frame_limit, -1, 1000);
		if (frame_limit != -1 && frame_limit != 0 && frame_limit != 30 && frame_limit != 60 && frame_limit != 144) frame_limit = 120;
		flag("smooth_motion", smooth);
		flag("smooth_backgrounds", smooth_bg);
		flag("background_filter", smooth_bg);   // (VF1's and VF2's name)
		flag("sharp_textures", sharp_textures);
		// (quad_rendering, Display > Quad rendering's (issue #39) up to v0.1.18-alpha: not read. The quads are always drawn
		// as quads now, video::Raster::quad_rendering, an Off saved then too; the key isn't written again)
		num("screen_filter", filter, 0, 2);
		num("crt_colours", crt_colours, 0, crt::N_PRESETS - 1);
		num("brightness", brightness, crt::BRIGHT_MIN, crt::BRIGHT_MAX);
		num("gamma", gamma, crt::GAMMA_MIN, crt::GAMMA_MAX);
		num("graphics", graphics, 0, 1);
		num("antialiasing", aa, 0, 3);
		num("window_scale", window_scale, 0, 16);
		num("window_w", window_w, 0, 65535);
		num("window_h", window_h, 0, 65535);
		num("window_x", window_x, -65535, 65535);
		num("window_y", window_y, -65535, 65535);
		flag("window_maximised", window_max);
		if (window_w < 64 || window_h < 48) window_w = window_h = 0;
		flag("team_battle_1v1", tb_one);
		flag("log", log);
		flag("full_roster", full_roster);
		flag("imai_toonz_portraits", toonz);
		flag("wide_hud", wide_hud);
		if (auto it = kv.find("language"); it != kv.end()) {   // (one this build doesn't know: auto)
			tr::choice c;
			language = tr::choice_from(it->second, c) ? it->second : "auto";
		}
		flag("fullscreen_window", fs_window);
		flag("fullscreen_exclusive", fs_exclusive);
		if (aa == 0) aa = 1;   // (VF2's Low, edges smoothed after drawing: not in this game's renderer)
		for (int p = 0; p < 2; p++) ctl[p].load(kv, p);
		// Upgrades, by the version the settings were written with (saved at once when one is made)
		version = 0;
		num("settings_version", version, 0, 1000);
		// 1, before the Menu button: Arcade mode's View tapped was a coin. It stays one (as Coin, so the menu is
		// L3 + R3, the touchpad, View + Start or Esc), so a cabinet's coin button keeps working after the update
		if (arcade && !kv.count("p1_pad_menu"))
			for (auto &c : ctl)
				if (c.pad[C_COIN] == PAD_NONE && c.pad[C_MENU] == SDL_GAMEPAD_BUTTON_BACK) {
					c.pad[C_COIN] = SDL_GAMEPAD_BUTTON_BACK;
					c.pad[C_MENU] = PAD_NONE;
					upgraded = true;
					fprintf(stderr, "settings: View tapped stays the arcade way's coin (the menu: L3 + R3, the touchpad, View + Start or Esc)\n");
				}
		// 3, after the release review (as VF2's): a GPU failure remembered by an older build forgotten once, so the
		// next start tries the GPU again (the failures it remembers now are only its start-up's)
		if (version < 3 && !gpu3d_failed.empty()) {
			fprintf(stderr, "settings: the GPU's failures remembered by an older build forgotten (%s): the GPU tried again\n", gpu3d_failed.c_str());
			gpu3d_failed.clear();
			upgraded = true;
		}
		// A GPU failure remembered by another build (another version or commit) forgotten, so each new build
		// tries the GPU again: a driver updated since, or a fix here. (Remembered for ever, one bad start had kept a
		// Windows player's 3D on the CPU at every start after, its cost growing with the scale: slow above 1x.)
		if (!gpu3d_failed.empty() && failed_build != BUILD) {
			fprintf(stderr, "settings: the GPU's failures remembered by %s forgotten (%s): this build tries the GPU again\n",
			        failed_build.empty() ? "an older build" : failed_build.c_str(), gpu3d_failed.c_str());
			gpu3d_failed.clear();
			upgraded = true;
		}
		if (version < VERSION && !kv.empty()) upgraded = true;
		version = VERSION;
	}

	// false if it couldn't be written (said once in the log; the caller tries again later)
	bool save(const std::string &path) const
	{
		const std::string tmp = path + ".tmp";
		std::error_code dec;
		std::filesystem::create_directories(std::filesystem::path(path).parent_path(), dec);   // (not made yet: a zip on the command line)
		FILE *f = fopen(tmp.c_str(), "w");
		static bool said = false;
		if (!f) {
			if (!said) fprintf(stderr, "couldn't save the settings in %s\n", path.c_str());
			said = true;
			return false;
		}
		fprintf(f, "# Virtua Fighter 3 settings (the in-game menu writes these)\n");
		fprintf(f, "settings_version = %d\n", VERSION);
		fprintf(f, "scale = %d\npicture_shape = %d\nfullscreen = %d\nvolume = %d\narcade_mode = %d\nshow_fps = %d\n"
				"smooth_motion = %d\nrenderer_3d = %d\nbackground_filter = %d\n", scale, aspect, int(fullscreen), volume, int(arcade), int(show_fps),
				int(smooth), renderer3d, int(smooth_bg));
		if (!roms_folder.empty()) fprintf(f, "roms_folder = %s\n", roms_folder.c_str());
		if (!game.empty()) fprintf(f, "game = %s\n", game.c_str());
		if (dural) fprintf(f, "cheat_dural = %d\n", dural);
		if (dural_stage) fprintf(f, "cheat_dural_stage = %d\n", dural_stage);
		if (random_order) fprintf(f, "arcade_random_order = 1\n");
		if (debug_mode) fprintf(f, "cheat_debug_mode = 1\n");
		fprintf(f, "team_battle_1v1 = %d\n", int(tb_one));
		if (!log) fprintf(f, "log = 0\n");
		if (!full_roster) fprintf(f, "full_roster = 0\n");   // (on is the default: only the off is written)
		if (!toonz) fprintf(f, "imai_toonz_portraits = 0\n");   // (the same)
		if (!wide_hud) fprintf(f, "wide_hud = 0\n");         // (the same: on from the first start)
		fprintf(f, "language = %s\n", language.c_str());
		if (fs_window) fprintf(f, "fullscreen_window = 1\n");
		if (fs_exclusive) fprintf(f, "fullscreen_exclusive = 1\n");
		if (!gpu3d_failed.empty()) fprintf(f, "gpu_3d_failed = %s\ngpu_3d_failed_build = %s\n", gpu3d_failed.c_str(), BUILD);
		fprintf(f, "crt_colours = %d\nbrightness = %d\ngamma = %d\nsharp_textures = %d\n", crt_colours, brightness, gamma, int(sharp_textures));
		fprintf(f, "hud = %d\nvsync = %d\nframe_limit = %d\n", int(hud), int(vsync), frame_limit);
		if (graphics) fprintf(f, "graphics = %d\n", graphics);
		fprintf(f, "window_scale = %d\n", window_scale);
		if (window_w > 0) fprintf(f, "window_w = %d\nwindow_h = %d\nwindow_x = %d\nwindow_y = %d\nwindow_maximised = %d\n", window_w, window_h, window_x, window_y, int(window_max));
		fprintf(f, "screen_filter = %d\nantialiasing = %d\nmusic_volume = %d\neffects_volume = %d\narcade_coins = %d\nframe_timings = %d\n", filter, aa, music, effects, arcade_coin, int(timings));
		fprintf(f, "online_name = %s\nonline_delay = %d\nonline_connection = %d\nonline_port = %d\n", online.name.c_str(), online.delay,
				online.show_connection, online.port);
		if (!online.address.empty()) fprintf(f, "online_address = %s\n", online.address.c_str());
		if (!online.lobby.empty()) fprintf(f, "online_lobby = %s\n", online.lobby.c_str());
		fprintf(f, "online_hide_ip = %d\nonline_max_ping = %d\nonline_chime = %d\n", int(online.hide_ip), online.max_ping, int(online.chime));
		fprintf(f, "online_stage_select = %d\nonline_stage_select_on = 1\n", int(online.stage_select));
		if (!online.room_name.empty()) fprintf(f, "online_room_name = %s\n", online.room_name.c_str());
		fprintf(f, "online_room_listed = %d\nonline_rooms_show = %d\nonline_quick_listed = %d\n", online.room_who, online.rooms_show, int(online.quick_listed));
		for (int p = 0; p < 2; p++) ctl[p].save(f, p);
		for (const std::string &m : pad_mappings) fprintf(f, "pad_mapping = %s\n", m.c_str());
		const bool flushed = flush_to_disk(f);
		if (fclose(f) == 0 && flushed && replace_file(path, tmp)) return true;
		std::error_code ec;
		std::filesystem::remove(tmp, ec);
		if (!said) fprintf(stderr, "couldn't save the settings in %s\n", path.c_str());
		said = true;
		return false;
	}
};

// A file copied whole: to a temporary name, then renamed (as VF1's: std::filesystem::copy_file left an empty file
// in Valve's container on a shared folder, and a cut-short copy mustn't look like a set)
bool copy_whole(const std::filesystem::path &from, const std::filesystem::path &to, std::string &why)
{
	FILE *in = fopen(from.string().c_str(), "rb");
	if (!in) { why = "can't read " + from.string(); return false; }
	const std::filesystem::path tmp = to.string() + ".tmp";
	FILE *out = fopen(tmp.string().c_str(), "wb");
	if (!out) { fclose(in); why = "can't write " + tmp.string(); return false; }
	std::vector<char> buf(1 << 20);
	bool ok = true;
	for (size_t n; (n = fread(buf.data(), 1, buf.size(), in)) > 0;)
		if (fwrite(buf.data(), 1, n, out) != n) { ok = false; break; }
	ok = ok && !ferror(in);
	fclose(in);
	ok = (fclose(out) == 0) && ok;
	if (ok) ok = replace_file(to.string(), tmp.string());
	else { std::error_code ec; std::filesystem::remove(tmp, ec); }
	if (!ok) why = "couldn't write " + to.string();
	return ok;
}

// The zips a program can be in, by name (vf3.zip, vf3tb.zip: each profile's set's), and the first in a folder that
// holds one (by the profiles' order); none there: the folder's vf3.zip (to say where it goes)
std::filesystem::path set_zip(const std::filesystem::path &dir)
{
	std::error_code ec;
	for (const m3::Profile *const *p = m3::PROFILES; *p; p++) {
		const std::filesystem::path z = dir / (std::string((*p)->set) + ".zip");
		if (std::filesystem::is_regular_file(z, ec) && !romset::sets_in(z.string()).empty()) return z;
	}
	// The Yakuza package, which is no zip and carries no set name of its own: it goes by the name it has in
	// the game it comes from (yakuza/README.md). Looked for after the zips, so a folder with a MAME set in it
	// is found exactly as it always was.
	const std::filesystem::path par = dir / "fv2.par";
	if (std::filesystem::is_regular_file(par, ec) && romset::set_in_par(par.string())) return par;
	return dir / (std::string(m3::PROFILES[0]->set) + ".zip");
}

// The player's own game, the first time: no complete set in their data folder's roms/ yet, so ask for MAME's
// vf3.zip (or vf3tb.zip, Team Battle's) with a file picker, check it, and copy it in. The player's ROM folder
// (`folder`) is looked in first and only read. `keep`: the player's data folder when the data folder is the
// program's own (the Steam Deck package): a copy of the zips is kept there too, so an update unpacked into a new
// folder doesn't ask for them again (as VF1's). The zip's path in `out` (the others beside it: game_zips); false if
// they cancel.
bool first_launch(const std::string &data, const std::string &keep, const std::string &folder, std::string &out, std::string &first_link)
{
	namespace fs = std::filesystem;
	const fs::path own = fs::path(data) / "roms";
	const fs::path roms = folder.empty() ? own : fs::path(folder), zip = set_zip(roms);
	const fs::path kept = !folder.empty() || keep.empty() ? own : fs::path(keep) / "roms";
	std::error_code ec;
	auto keep_copy = [&] {   // (each set's zip, when it isn't there already)
		if (kept == roms || !folder.empty()) return;
		for (const m3::Profile *const *p = m3::PROFILES; *p; p++) {
			const std::string name = std::string((*p)->set) + ".zip";
			if (!fs::is_regular_file(roms / name, ec)) continue;
			if (fs::is_regular_file(kept / name, ec) && fs::file_size(kept / name, ec) == fs::file_size(roms / name, ec)) continue;
			fs::create_directories(kept, ec);
			std::string why;
			if (copy_whole(roms / name, kept / name, why)) fprintf(stderr, "a copy of %s kept in %s (for the next update)\n", name.c_str(), kept.string().c_str());
			else fprintf(stderr, "couldn't keep a copy of %s: %s\n", name.c_str(), why.c_str());
		}
	};
	std::string problem;
	auto check = [&](const fs::path &z) -> bool {
		// A Yakuza package is no zip, and says which program it holds by the ROM data in it rather than by the
		// CRCs in a directory (yakuza/README.md): read as a zip it would be turned away here, and the player
		// would be asked for a set they already have.
		const m3::Profile *in_par = romset::set_in_par(z.string());
		const std::vector<const m3::Profile *> sets = romset::sets_in(z.string());
		romset::result r = in_par ? romset::load_par(z.string(), *in_par)
		                          : romset::load(z.string(), sets.empty() ? m3::VF3_REV_D : *sets[0]);
		if (r.ok) { out = z.string(); return true; }
		problem = r.error + "\n\n";
		return false;
	};
	if (!folder.empty()) {
		if (fs::is_regular_file(zip, ec)) fprintf(stderr, "the game from the ROM folder %s\n", roms.string().c_str());
		else {
			fprintf(stderr, "ROM folder: no vf3.zip or vf3tb.zip in %s%s: looking in %s next\n", roms.string().c_str(),
					fs::is_directory(roms, ec) ? "" : " (no such folder)", own.string().c_str());
			if (fs::is_regular_file(set_zip(own), ec) && check(set_zip(own))) {
				fprintf(stderr, "the game from %s\n", own.string().c_str());
				return true;
			}
		}
	}
	if (fs::is_regular_file(zip, ec) && check(zip)) {
		keep_copy();
		return true;
	}
	// an update in a new folder: the sets kept from before (copied back beside each other: a split vf3tb.zip needs vf3.zip)
	if (kept != roms && fs::is_regular_file(set_zip(kept), ec) && check(set_zip(kept))) {
		fprintf(stderr, "the game from %s\n", kept.string().c_str());
		return true;
	}
	if (getenv("VF3_HIDDEN")) {
		fprintf(stderr, "%sno set this build knows in %s\n", problem.c_str(), roms.string().c_str());
		return false;
	}
	SDL_Init(SDL_INIT_VIDEO);
	const char *title = "Virtua Fighter 3";
	// (the player's ROM folder holds a zip that isn't a set: the one chosen goes in the data folder's roms, not over
	// the player's own file)
	const fs::path into = !folder.empty() && fs::exists(zip, ec) ? own : roms;
	const std::string where = tr::fill(tr::ROMS_COPIED_INTO, { { "folder", into.string() } });
	std::string note = problem + tr::fill(tr::ROMS_CHOOSE, { { "where", where } });
	for (;;) {
		if (!message_box(SDL_MESSAGEBOX_INFORMATION, title, note)) return false;
		// (the callback may run on another thread: what it writes is read only after done, set last)
		struct pick { std::atomic<bool> done{ false }; bool failed = false; std::vector<std::string> files; } chosen;
		static std::string filter_name;
		filter_name = tr::G_ZIP_FILTER;
		static const SDL_DialogFileFilter filters[] = { { filter_name.c_str(), "zip;par" } };
		SDL_ShowOpenFileDialog([](void *ud, const char *const *list, int) {
			auto *c = static_cast<pick *>(ud);
			if (!list) c->failed = true;
			else for (; *list; list++) c->files.push_back(*list);
			c->done.store(true, std::memory_order_release);
		}, &chosen, nullptr, filters, 1, nullptr, false);
		while (!chosen.done.load(std::memory_order_acquire)) {
			SDL_Event e;
			while (SDL_PollEvent(&e))   // (a link that started the app, a Mac's open-URL event, kept for once the game's up)
				if (e.type == SDL_EVENT_DROP_FILE && e.drop.data && links::is_link(e.drop.data)) first_link = std::string(e.drop.data).substr(0, 64);
			SDL_Delay(10);
		}
		if (chosen.failed) {
			fs::create_directories(roms, ec);
			message_box(SDL_MESSAGEBOX_INFORMATION, title, tr::fill(tr::ROMS_NO_PICKER, { { "folder", roms.string() } }));
			return false;
		}
		if (chosen.files.empty()) return false;
		const std::string f = chosen.files[0];
		// A Yakuza package says which program it holds by the ROM data in it, a zip by the CRCs in its
		// directory: either way the file itself decides, and nothing on the command line has to.
		const m3::Profile *in_par = romset::set_in_par(f);
		const std::vector<const m3::Profile *> sets = romset::sets_in(f);
		romset::result r = in_par ? romset::load_par(f, *in_par)
		                          : romset::load(f, sets.empty() ? m3::VF3_REV_D : *sets[0]);
		if (!r.ok) {
			note = tr::fill(tr::ROMS_NOT_A_SET, { { "file", fs::path(f).filename().string() }, { "why", r.error }, { "where", where } });
			continue;
		}
		fs::create_directories(into, ec);
		std::string why;
		// kept under its set's own name, whichever game was picked (Team Battle's whole set vf3tb.zip, a set of
		// both, Revision D's vf3.zip, Fighting Vipers 2's fvipers2.zip)
		const fs::path into_zip = into / (in_par ? std::string("fv2.par") : r.set + ".zip");
		if (!fs::equivalent(f, into_zip, ec) && !copy_whole(f, into_zip, why)) {
			note = tr::fill(tr::ROMS_NO_COPY, { { "folder", into.string() }, { "why", why } });
			continue;
		}
		if (into == roms) keep_copy();
		out = into_zip.string();
		return true;
	}
}

// The programs the zip and the set zips beside it hold (each with the zip it loads from: its own name's first),
// in the profiles' order
std::vector<std::pair<const m3::Profile *, std::string>> game_zips(const std::string &zip)
{
	namespace fs = std::filesystem;
	std::vector<std::string> zips;
	std::error_code ec;
	const fs::path dir = fs::path(zip).parent_path();
	for (const m3::Profile *const *p = m3::PROFILES; *p; p++) {
		const fs::path z = dir / (std::string((*p)->set) + ".zip");
		if (fs::is_regular_file(z, ec)) zips.push_back(z.string());
	}
	// and the Yakuza package beside them, if it is there: it holds the first release, which no zip in this
	// folder need hold, so it is one more way to play and is listed as one.
	const fs::path par = dir / "fv2.par";
	const m3::Profile *par_set = fs::is_regular_file(par, ec) ? romset::set_in_par(par.string()) : nullptr;
	if (std::find(zips.begin(), zips.end(), zip) == zips.end()) zips.insert(zips.begin(), zip);
	std::vector<std::pair<const m3::Profile *, std::string>> out;
	for (const m3::Profile *const *p = m3::PROFILES; *p; p++) {
		std::string from;
		for (const std::string &z : zips) {
			const std::vector<const m3::Profile *> sets = romset::sets_in(z);
			if (std::find(sets.begin(), sets.end(), *p) == sets.end()) continue;
			if (from.empty() || fs::path(z).stem() == (*p)->set) from = z;
		}
		if (from.empty() && par_set == *p) from = par.string();
		if (!from.empty()) out.push_back({ *p, from });
	}
	return out;
}

// The game started again, in place (Game > Version: the other program): the same program file and arguments, after
// everything's saved and closed. Linux: this process becomes the new one (execv); a Mac app: opened again by macOS (open -n); Windows: a new process, then this
// one ends. False if it couldn't (the player is told to start it again).
bool relaunch(int argc, char **argv)
{
	// (without --game: the version just chosen in the menu is the one the next start plays)
	std::vector<char *> kept;
	for (int i = 0; i < argc; i++) {
		if (i > 0 && !strcmp(argv[i], "--game")) { i++; continue; }
		if (i > 0 && !strncmp(argv[i], "--game=", 7)) continue;
		kept.push_back(argv[i]);
	}
	argc = int(kept.size());
	kept.push_back(nullptr);
	argv = kept.data();
	(void)argc; (void)argv;
#ifdef _WIN32
	wchar_t exe[32768];
	const DWORD n = GetModuleFileNameW(nullptr, exe, 32768);
	if (n == 0 || n >= 32768) return false;
	STARTUPINFOW si{};
	si.cb = sizeof si;
	PROCESS_INFORMATION pi{};
	std::wstring cmd = GetCommandLineW();
	for (const wchar_t *g : { L" --game=vf3", L" --game=tb", L" --game=vf3tb", L" --game vf3", L" --game tb", L" --game vf3tb" })
		for (size_t at; (at = cmd.find(g)) != std::wstring::npos && (at + wcslen(g) == cmd.size() || cmd[at + wcslen(g)] == L' ');)
			cmd.erase(at, wcslen(g));
	if (!CreateProcessW(exe, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return false;
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return true;
#else
	std::string exe;
#ifdef __APPLE__
	uint32_t size = 0;
	_NSGetExecutablePath(nullptr, &size);
	exe.resize(size);
	if (_NSGetExecutablePath(exe.data(), &size) != 0) return false;
	exe.resize(strlen(exe.c_str()));
	// The app: opened again by macOS as a new instance (open -n), as the Finder opens it, and this one ends. execv
	// here made a process macOS doesn't take for an app in front: its task policy refused ("Task policy set failed"),
	// it ran throttled on an M4 Max (a frame 18 ms, not 2; the boot 10 s; the switch some 30 s)
	if (const size_t app = exe.find(".app/Contents/MacOS/"); app != std::string::npos) {
		const std::string bundle = exe.substr(0, app + 4);
		std::vector<std::string> args = { "open", "-n", bundle };
		if (argc > 1) { args.push_back("--args"); for (int i = 1; i < argc; i++) args.push_back(argv[i]); }
		std::vector<char *> av;
		for (auto &a : args) av.push_back(a.data());
		av.push_back(nullptr);
		pid_t pid = 0;
		return posix_spawn(&pid, "/usr/bin/open", nullptr, nullptr, av.data(), environ) == 0;
	}
#else
	std::error_code ec;
	exe = std::filesystem::read_symlink("/proc/self/exe", ec).string();
	if (ec) exe = argv[0];
#endif
	execv(exe.c_str(), argv);   // (returns only if it failed)
	return false;
#endif
}

// The board and what makes its pictures and sound
// The game's, the sound's and the pictures' threads: macOS runs a thread that doesn't say on whichever cores it likes,
// the efficiency cores among them (a frame that took 7 ms there took more: late for the picture that waits on it)
// Where the game is (issue #26: a joiner's game stopped at a match's start, a core busy, the log saying nothing): each
// thread's last step, and the main loop's passes; a watchdog says them in the log when the passes stop for 5 s
static std::atomic<const char *> g_where{ "starting" }, g_emu_where{ "idle" };
static std::atomic<uint64_t> g_passes{ 0 };
static void start_watchdog()
{
	std::thread([] {
		uint64_t seen = g_passes.load(), stuck = 0;
		for (;;) {
			std::this_thread::sleep_for(std::chrono::seconds(1));
			const uint64_t now = g_passes.load();
			if (now != seen) {
				if (stuck >= 5) fprintf(stderr, "watchdog: going again after %llu s\n", (unsigned long long)stuck);
				seen = now;
				stuck = 0;
				continue;
			}
			if (++stuck == 5 || (stuck > 5 && stuck % 30 == 0))
				fprintf(stderr, "watchdog: no picture for %llu s: the main loop at \"%s\", the game's thread at \"%s\"\n", (unsigned long long)stuck,
				        g_where.load(), g_emu_where.load());
		}
	}).detach();
}

static void fast_thread()
{
#if defined(__APPLE__)
	pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
}

struct Game
{
	m3::Model3 board;
	ppcrec::Rec rec;
	bool recompiled = false;
	SoundBoard sound;
	// THE OTHER SOUND, and there is never a mix of the two: the arcade board above when the game is played
	// from a MAME set, this one when it is played from the Yakuza package. fv2cri::Sound takes exactly what
	// SoundBoard takes and gives exactly what it gives, so every site below says snd_* and none of them has
	// to know which is playing.
	fv2cri::Sound cri;
	bool cri_on = false;
	void snd_midi(uint8_t b) { if (cri_on) cri.midi_in(b); else sound.midi_in(b); }
	void snd_run(double seconds, std::vector<int16_t> &out) { if (cri_on) cri.run(seconds, out); else sound.run(seconds, out); }
	void snd_reset() { if (cri_on) cri.reset(); else sound.reset(); }
	// THE VOLUME, and the two sources do not take the same number. LEVEL is the arcade board's own
	// 12 dB: its two SCSPs peak well under full scale, and the board limits the loudest moments. The
	// package's bank is the other way round -- every one of its twenty music streams peaks at or within
	// a hair of full scale, six of them exactly at it (measured: yakuza/tools/sound/dump_cri) -- so it
	// takes BANK_LEVEL instead, which is measured against the board over the same game. Handed the
	// board's 12 dB it was both four times too loud and clipped on a third of its samples, which is what
	// "very loud, and it crackles" was.
	void snd_gain(double v) { cri.gain = BANK_LEVEL * v; sound.gain = LEVEL * v; }
	void snd_volumes(float music, float effects) { cri.set_volumes(music, effects); sound.set_volumes(music, effects); }
	video::TileGen tiles;
	// the tile lines drawn on a thread of their own as the game reaches each (their registers copied): half a
	// fight frame's time on the game's own thread before (2.8 of 5.5 ms; a Steam Deck's ~4-5 of 11)
	video::TileWorker tile_worker{ tiles, board };
	video::SceneBuilder builder;
	// the last two frames' scenes (smooth motion goes between them) and their 2D layers
	video::Scene scene[2];
	int newest = 0;
	bool have_prev = false;
	std::vector<uint32_t> below = std::vector<uint32_t>(video::W * video::H), above = std::vector<uint32_t>(video::W * video::H);
	std::vector<uint32_t> below_wide = std::vector<uint32_t>(video::WW * video::HT);   // (widescreen's, and the sky past the screen's top and bottom: tilegen.h)
	bool full_3d = false;
	bool no_stage_screen = false;   // (the newest frame's: the character select's or the ranking's, never a stage)
	bool fight_screen = false;      // (the newest frame's: a fight, mode 7: Display > HUD Off hides the 2D over it)
	video::TileGen::Scroll prev_scroll;   // the frame before's (for bg_dx, bg_dy)
	std::vector<uint32_t> prev_below;
	bool bg_moved = false;                // the layer below the 3D scrolled this frame by bg_dx, bg_dy
	float bg_dx = 0, bg_dy = 0;   // the newest frame's 3D drawn full width (a stage)
	video::SkyLead sky;           // how far the stage's sky is behind the 3D camera (sky_lead.h)
	bool sky_lead_known = true;   // whether that was measured for the loaded game (Virtua Fighter 3's was)
	// How many rows may carry 2D at the 4:3 edges and still be a stage: fewer than video::H / this. The tight 20
	// is Virtua Fighter 3's, whose HUD never reaches the edges, and it keeps that game's close-ups and its
	// full-screen pictures out. Fighting Vipers 2 puts a player's icon hard against each edge above the health
	// bars: 26 such rows, measured right through a round, against the 19 that limit allows. What really tells a
	// stage from a picture is the other two tests -- the 3D drawn full width, and the 2D covering under half.
	int stage_edge_divisor = 20;
	std::vector<int16_t> audio;
	std::shared_future<std::vector<int16_t>> coin;   // the game's coin sound (coin_sound.h: the match found chime), made at load
	const std::vector<int16_t> &coin_pcm() const { static const std::vector<int16_t> none; return coin.valid() ? coin.get() : none; }
	uint64_t frame = 0;
	bool tiles_on = true;   // (off for the boot run unseen: the 2D layers drawn a line at a time for nothing)

	bool load(const std::string &zip, std::string &error, bool interp)
	{
		if (!board.load(zip, error)) return false;
		sky_lead_known = board.set == "vf3";   // (sky_lead.h was measured on that game's stages)
		stage_edge_divisor = board.set == "vf3" ? 20 : 8;
		if (!interp) {
			ppcrec::Stats st;
			built_image = board.program_image();
			recompiled = rec.build(board.cpu, built_image, board.profile->map, board.profile->map_count, &st);
			if (recompiled) {
				board.cpu.rec = &rec;
				fprintf(stderr, "recompiled %zu instructions (%zu native) to %zu KB of native code in %.0f ms\n",
						st.instructions, st.native, st.code_bytes / 1024, st.ms);
			} else fprintf(stderr, "couldn't recompile the game (no executable memory?): running it on the slower interpreter instead\n");
		}
		// THE SOUND, one of the two ways and never a mix of them. A MAME set brings the arcade's sound board with
		// its two ROMs, and it runs as it always has. The Yakuza package has NEITHER of them -- that version plays
		// recorded streams instead -- so the 68000 and the two SCSPs are left alone and the package's own bank plays:
		// fv2.acb and fv2.awb in the `sound` folder beside the archive, where that package keeps them
		// (yakuza/README.md). Nothing of one way is borrowed for the other; with no bank there the game is silent
		// and says so.
		if (board.sound_roms) {
			sound.attach(&board.sound_rom, &board.samples);
			// the match found chime: the game's coin sound, made by a sound board of its own on a thread of its own (about
			// 0.4 s of work, done long before any match; the ROM's sound program and samples stay as loaded)
			coin = std::async(std::launch::async, [this] { return chime::coin_or_bell(coin_sound::make(board.sound_rom, board.samples, LEVEL), coin_sound::RATE); }).share();
		} else {
			const std::filesystem::path beside = std::filesystem::path(zip).parent_path() / "sound";
			std::string why;
			if (cri.load(beside.string(), why)) {
				cri_on = true;
				fprintf(stderr, "the sound from the package's own bank, %s\n", beside.string().c_str());
			} else {
				fprintf(stderr, "no sound board in the package and no bank beside the archive (%s): silent\n", why.c_str());
			}
		}
		// the music/effects split reads Virtua Fighter 3's sound driver, and the DSP's MADRS mirror is the game's
		// own (scsp.h): both are Virtua Fighter 3's, neither is Fighting Vipers 2's
		sound.driver_known = board.set == "vf3" || board.set == "vf3tb";
		sound.madrs_mirror = board.set == "vf3" || board.set == "vf3tb";
		board.on_line = [this](unsigned y) {
			if (!tiles_on) return;
			tile_worker.line(y);
		};
		return true;
	}
	// The program changed since its native code was made (the PC way's FREE PLAY notices: an instruction in the
	// CROM the boot copies from): made again, or the copied program wouldn't match it and the interpreter would run
	// everything
	std::vector<uint32_t> built_image;
	// the loaded game's address map (src/rec), kept for a rebuild
	void program_changed()
	{
		if (!recompiled) return;
		std::vector<uint32_t> img = board.program_image();
		if (img == built_image) return;
		built_image = std::move(img);
		ppcrec::Stats st;
		if (rec.build(board.cpu, built_image, board.profile->map, board.profile->map_count, &st))
			fprintf(stderr, "recompiled again (the program changed): %zu instructions in %.0f ms\n", st.instructions, st.ms);
		else fprintf(stderr, "couldn't recompile the changed program: the interpreter runs it\n");
	}
	// Once the boot has run: a game that patched its own program is now disagreeing with what the native code
	// was made from, and one word of that turns the whole recompiler off (model3.h, ram_program_image). Built
	// again from RAM as it stands, it agrees and runs natively. A game that patched nothing has nothing to do
	// here -- Virtua Fighter 3 never comes past the first line.
	bool rebuilt_after_boot = false;   // (the check below is made once, when the boot is over)
	// A PROFILE THAT DECLARES NO BOOT -- boot_frames 0, because nothing of that program's boot was ever measured
	// -- reaches the check below at FRAME 0, when the program RAM is still all zeros. (The first release was such
	// a profile until its boot was measured: 960 frames, the same as Revision A's, the two programs walking the
	// same state through the same transitions at the same frames. It now declares it, and comes here once.) Built
	// from that, the recompiler holds nothing and agrees with nothing: 0 instructions, and not one word in
	// disagreement left to ask for another try. The game then runs on the interpreter for good, which is a sixth of
	// its speed (49 frames a second in the window against 57, measured the 2026-12-01). So a build that yields NO
	// INSTRUCTION is not taken: it is noted, and tried again every thirty frames until the boot has unpacked the
	// program (settle_recompiler, called beside hold_roster in the main loop).
	bool rebuild_pending = false;
	size_t patched_words = 0;
	// `when` only names the moment in the log: this is called from the boot, as soon as the program has
	// stopped moving, and once more when the boot is over (the roster patch goes in between the two).
	void rebuild_from_ram_if_stale(const char *when = "after the boot")
	{
		if (!recompiled) return;
		const size_t n = rec.mismatch_count();
		if (n == 0 && !rebuild_pending) return;
		if (n > 0) patched_words = n;
		std::vector<uint32_t> img = board.ram_program_image(built_image.size());
		ppcrec::Stats st;
		const bool built = rec.build(board.cpu, img, board.profile->map, board.profile->map_count, &st);
		if (built && rec.mismatch_count() == 0 && st.instructions > 0) {
			const bool late = rebuild_pending;
			built_image = std::move(img);
			rebuild_pending = false;
			fprintf(stderr, "recompiled from RAM %s (%zu words the game had patched): %zu instructions in %.0f ms\n",
			        late ? "once the boot had unpacked the program" : when, patched_words, st.instructions, st.ms);
		} else if (built && st.instructions == 0) {
			if (!rebuild_pending)
				fprintf(stderr, "the program is not in RAM yet (this profile declares no boot): the native code is "
				        "made again as soon as it is\n");
			rebuild_pending = true;
		} else {
			fprintf(stderr, "the game patched %zu words of its own program and the rebuild didn't settle it %s: "
			        "the interpreter runs everything\n", patched_words, when);
		}
	}
	// The retry that goes with it, and it costs nothing where there is nothing to retry.
	void settle_recompiler(uint64_t frame)
	{
		if (!rebuild_pending || frame % 30 != 0) return;
		rebuild_from_ram_if_stale();
	}
	// Fighting Vipers 2's hidden fighters, held open. The patch is in RAM, so it waits for the boot to unpack the
	// program; Model3::unlock_roster reads before it writes and says whether it wrote, so this can be called as
	// often as one likes, and it does nothing at all for Virtua Fighter 3. The write that matters is the one just
	// before the rebuild after the boot, which is what makes the native code from the patched program.
	bool full_roster = true;   // (Game > Hidden fighters: on from the first start, and off takes the patch out again)
	uint64_t roster_written = 0;
	void hold_roster() { if (full_roster) write_roster(true); }
	void write_roster(bool on)
	{
		if (board.unlock_roster(on) <= 0) return;
		roster_written++;
		// Before the boot's own rebuild there is nothing more to do: that rebuild makes the native code from the
		// patched program. After it, any write at all -- the game having reloaded that stretch of its code --
		// leaves one word of RAM disagreeing with the instruction its native code was made from, and one word
		// turns the whole recompiler off. So it is built again from RAM, where it agrees. (Getting this wrong is
		// what made the game run at a sixth of its speed once before: docs/step2-fvipers2.md, section 19.)
		if (!rebuilt_after_boot) return;
		fprintf(stderr, "the hidden fighters: the patch %s after the boot (%llu), the native code made again\n",
		        on ? "went in" : "came out", (unsigned long long)roster_written);
		rebuild_from_ram_if_stale();
	}
	// The sound board runs on a thread of its own, a frame behind the game (its ~3 ms a frame alongside the next
	// frame's work, not in a picture's time): it hears only the game's bytes, and its sound is queued a frame later
	// (the queue kept a frame shorter for it: QUEUED)
	std::thread sound_thread;
	std::mutex sound_m;
	std::condition_variable sound_cv;
	bool sound_busy = false, sound_quit = false, sound_job_on = false;
	std::vector<uint8_t> sound_midi;
	std::vector<int16_t> sound_out;
	// A netplay match's sound: the sound board run to the real clock instead, on its thread, the queue kept topped up
	// (free_target bytes) whatever the frames do. Its frames come when the session lets them: one held back for the
	// other side, a slow frame on a Steam Deck (a character select's 2D), and the sound made a frame at a time ran
	// dry (choppy). The sound board only hears the game's bytes, never sends any back: they're queued here as the
	// frames make them and played as it reaches them, the music and the voices in their own time and pitch.
	SDL_AudioStream *free_stream = nullptr;
	std::vector<uint8_t> free_midi;   // (a frame's bytes, taken)
	// A watcher's frames caught up unseen (Adapter::midi_unheard): each frame's bytes, for the thread to run through
	// the sound board unheard, a frame each, as fast as it can, before anything heard; and, while it catches up
	// (Online::watch_hushed), nothing to the real clock: so at the live point the board is a from-the-start watcher's,
	// the stage's music playing (dropped, it had none till the next round's song). The catch-up waits for it
	// (unheard_waiting, Online::step); none kept with no stream (no sound playing)
	std::deque<std::vector<uint8_t>> unheard;
	std::atomic<bool> sound_held{ false };
	void put_unheard(const std::vector<uint8_t> &b)
	{
		{
			std::lock_guard<std::mutex> lk(sound_m);
			if (!free_stream) return;
			unheard.push_back(b);
		}
		sound_cv.notify_all();
	}
	size_t unheard_waiting()
	{
		std::lock_guard<std::mutex> lk(sound_m);
		return unheard.size();
	}
	int free_target = 0;
	std::atomic<int> sound_dry{ 0 };   // (the queue found empty: a drop heard; the log's pace line)
	void sound_wait()
	{
		std::unique_lock<std::mutex> lk(sound_m);
		sound_cv.wait(lk, [this] { return !sound_busy; });
	}
	// A change to the sound board, between its runs (a match's sound thread makes none meanwhile)
	template <class F> void sound_do(F f)
	{
		std::unique_lock<std::mutex> lk(sound_m);
		sound_cv.wait(lk, [this] { return !sound_busy; });
		f();
	}
	// The match's sound to the real clock (a stream), or back to a frame's at a time (nullptr)
	void set_sound_free(SDL_AudioStream *stream, int target_bytes)
	{
		if (stream == free_stream) return;
		if (emu_thread.joinable()) job_wait();   // (no frame half done meanwhile)
		if (!sound_thread.joinable()) sound_start();
		sound_wait();
		{
			std::lock_guard<std::mutex> lk(sound_m);
			if (stream && !sound_out.empty())   // (the last frame's own, made meanwhile: played first)
				SDL_PutAudioStreamData(stream, sound_out.data(), int(sound_out.size() * sizeof(int16_t)));
			if (stream) sound_out.clear();
			sound_midi.clear();
			unheard.clear();
			free_stream = stream;
			free_target = target_bytes;
		}
		sound_cv.notify_all();
	}
	void sound_start()
	{
		sound_thread = std::thread([this] {
			fast_thread();
			std::unique_lock<std::mutex> lk(sound_m);
			std::vector<uint8_t> midi;
			std::vector<int16_t> out;
			bool fed = false;   // (this match's sound begun)
			for (;;) {
				if (!free_stream) fed = false;
				if (free_stream) {
					// (a look every 4 ms: a frame's sound, 17 ms, made whenever the queue's under its mark)
					if (unheard.empty()) sound_cv.wait_for(lk, std::chrono::milliseconds(4));
					if (sound_quit) return;
					for (int n = 0; free_stream && n < 16 && !unheard.empty(); n++) {   // (a watcher's frames caught up: unheard)
						midi.swap(unheard.front());
						unheard.pop_front();
						sound_busy = true;
						lk.unlock();
						for (uint8_t b : midi) snd_midi(b);
						midi.clear();
						out.clear();
						snd_run(1.0 / FRAME_HZ, out);
						lk.lock();
						sound_busy = false;
						sound_cv.notify_all();
					}
					if (!unheard.empty() || sound_held) continue;   // (catching up: none to the real clock, none sped up)
					if (free_stream && fed && SDL_GetAudioStreamQueued(free_stream) == 0) sound_dry++;   // (not before its first)
					for (int n = 0; free_stream && n < 4 && SDL_GetAudioStreamQueued(free_stream) < free_target; n++) {
						SDL_AudioStream *to = free_stream;
						midi.swap(sound_midi);
						sound_midi.clear();
						sound_busy = true;   // (reset_host waits for it)
						lk.unlock();
						for (uint8_t b : midi) snd_midi(b);
						midi.clear();
						out.clear();
						snd_run(1.0 / FRAME_HZ, out);
						SDL_PutAudioStreamData(to, out.data(), int(out.size() * sizeof(int16_t)));
						fed = true;
						lk.lock();
						sound_busy = false;
						sound_cv.notify_all();
					}
					continue;
				}
				sound_cv.wait(lk, [this] { return sound_busy || sound_quit || free_stream; });
				if (sound_quit) return;
				if (free_stream) continue;
				lk.unlock();
				for (uint8_t b : sound_midi) snd_midi(b);
				sound_out.clear();
				snd_run(1.0 / FRAME_HZ, sound_out);
				if (!sound_job_on) sound_out.clear();
				lk.lock();
				sound_busy = false;
				sound_cv.notify_all();
			}
		});
	}
	~Game()
	{
		if (emu_thread.joinable()) {
			job_wait();
			{ std::lock_guard<std::mutex> lk(emu_m); emu_quit = true; }
			emu_cv.notify_all();
			emu_thread.join();
		}
		if (sound_thread.joinable()) {
			{ std::lock_guard<std::mutex> lk(sound_m); sound_quit = true; }
			sound_cv.notify_all();
			sound_thread.join();
		}
	}
	void reset()
	{
		reset_host();
		board.reset();
	}
	// all but the board: the sound board, the pictures (a netplay match starts its board itself)
	void reset_host()
	{
		if (emu_thread.joinable()) job_wait();
		{
			std::unique_lock<std::mutex> lk(sound_m);   // (held: a match's sound thread makes none meanwhile)
			sound_cv.wait(lk, [this] { return !sound_busy; });
			sound_out.clear();
			sound_midi.clear();
			unheard.clear();
			snd_reset();
		}
		builder.clear_cache();
		have_prev = false;
		scene[0] = scene[1] = video::Scene();
		frame = 0;
	}
	std::function<void(std::vector<uint8_t> &)> take_midi;   // (a netplay match's: the adapter's)
	std::string hud_names[2];   // (a netplay match's: the players' names under the energy bars)
	video::HudFlag hud_flags[2];   // (and their countries' flags, beside them: none if not known)
	std::atomic<int> hud_in{ 3 };   // (who's in the game, as the score holds it: each name shown only while they are; the host's)
	int hud_flag_at[2][2] = { { -1, -1 }, { -1, -1 } };   // (where hud_names left each flag's place: the host draws it)
	// One frame: the board, the sound board, the frame's scene and 2D layers. In two halves for smooth motion
	// (start_frame, finish_frame): the first half run a picture before the frame is due, so no picture's time holds
	// a whole frame (at 120 a second a picture has 8.3 ms, a frame took 7-10 on an M4 Max: every other picture missed
	// its refresh, about 80 a second)
	void run_frame(bool sound_on, bool picture)
	{
		start_frame();
		finish_frame(sound_on, picture);
		sysinfo::note_frame();   // (on the thread that ran it: the game's own, when it has one)
	}
	// what a frame's parts cost, ms in all (the pace line's: where a slow machine's time goes), and how many frames
	double part_ms[5] = {};   // the board, waiting for the sound, the scene, the 2D layers, the sky
	uint64_t part_n = 0;
	static double ms_since(uint64_t t) { return double(SDL_GetTicksNS() - t) / 1e6; }
	// Play as Dural: her spot on the select is the program's (Model3::set_dural); its picture the host's (dural_cell)
	std::atomic<int> dural_players{ 0 };
	video::DuralPicture dural_pic;   // (decoded from the ROM when first needed)
	video::DuralWide dural_wide;     // (her cell whole, for widescreen's right side)
	video::BMName bm_art;            // B.M.'s name on the select, which Sega left blank (fv2_bm_name.h)
	video::Fv2HudNames hud_art;      // and the three names on the energy bar the game has none for (fv2_hud_name.h)
	void start_frame()
	{
		const uint64_t t = SDL_GetTicksNS();
		board.run_frame_start();
		part_ms[0] += ms_since(t);
	}
	// TRAINING: THE TWO LINES THE ANNOUNCER SAYS BEFORE A FIGHT, DROPPED. Cutting the seven states of the
	// announcement takes their PICTURES away and not their sounds -- the handlers still run their own frame
	// each, and what they say to the sound board is said (fv2_versus.h, THE ANNOUNCEMENT). Bank 0x2B is the
	// one whose index changes with the state, 0x0E at READY and 0x0F at FIGHT; A0 <bank> <index> is the shape
	// the owner established by sending them and listening. Held only across those frames and never during the
	// fight, where the same bank carries what the blows say.
	bool mute_fight_voice = false;
	void finish_frame(bool sound_on, bool picture)
	{
		uint64_t t = SDL_GetTicksNS();
		board.run_frame_end();
		part_ms[0] += ms_since(t);
		// HERE AND NOT AT EITHER CONSUMER: the frame's commands are read in two places below (a match's own
		// thread, and this one), and a drop written twice is a drop that will one day be made once.
		if (mute_fight_voice) {
			for (size_t i = 0; i + 2 < board.midi.size();) {
				if (board.midi[i] == 0xA0 && board.midi[i + 1] == 0x2B)
					board.midi.erase(board.midi.begin() + long(i), board.midi.begin() + long(i) + 3);
				else
					i++;
			}
		}
		t = SDL_GetTicksNS();
		if (!sound_thread.joinable()) sound_start();
		if (free_stream) {   // (a match's: the frame's bytes queued for the sound board, which runs on its own)
			free_midi.clear();
			if (take_midi) take_midi(free_midi);
			else {
				free_midi.assign(board.midi.begin(), board.midi.end());
				board.midi.clear();
			}
			std::lock_guard<std::mutex> lk(sound_m);
			sound_midi.insert(sound_midi.end(), free_midi.begin(), free_midi.end());
			part_n++;
		} else {
			sound_wait();   // (the frame before's sound, made meanwhile)
			part_ms[1] += ms_since(t);
			part_n++;
			audio.insert(audio.end(), sound_out.begin(), sound_out.end());
			sound_out.clear();
			{
				std::lock_guard<std::mutex> lk(sound_m);
				if (take_midi) take_midi(sound_midi);   // (a match: a frame run again sends only what it hadn't)
				else {
					sound_midi.assign(board.midi.begin(), board.midi.end());
					board.midi.clear();
				}
				sound_job_on = sound_on;
				sound_busy = true;
			}
			sound_cv.notify_all();
		}
		frame++;
		if (!picture) { tile_worker.finish(); have_prev = false; sky.reset(); return; }
		newest ^= 1;
		// the 2D layers put together on the tile worker (its last lines first) while the 3D's scene is built here
		tile_worker.then([this] {
			tiles.aligned(below, above);
			const int in = hud_in;   // (a side the CPU has: the game's own name there)
			const std::string shown[2] = { in & 1 ? hud_names[0] : std::string(), in & 2 ? hud_names[1] : std::string() };
			if (!shown[0].empty() || !shown[1].empty()) {   // (a netplay match's)
				const video::HudFlag *fl[2] = { &hud_flags[0], &hud_flags[1] };
				if (!video::hud_names(board, above, shown, fl, hud_flag_at))
					for (auto &a : hud_flag_at) a[0] = a[1] = -1;
			} else
				for (auto &a : hud_flag_at) a[0] = a[1] = -1;
			dural_wide.on = false;
			if (dural_players.load(std::memory_order_relaxed)) video::dural_cell(board, tiles, above, dural_pic, &dural_wide);   // (her spot's picture)
			tiles.aligned_tall(below_wide);
		});
		t = SDL_GetTicksNS();
		builder.build(board, scene[newest]);
		part_ms[2] += ms_since(t);
		have_prev = frame > 1;
		t = SDL_GetTicksNS();
		tile_worker.finish();   // (the frame's layers its own, put together)
		part_ms[3] += ms_since(t);
		t = SDL_GetTicksNS();
		bg_moved = video::TileGen::scrolled(prev_scroll, tiles.scroll, prev_below, below, bg_dx, bg_dy) && have_prev;
		prev_scroll = tiles.scroll;
		prev_below = below;
		static const bool sky_lag = getenv("VF3_SKY_LAG") != nullptr;   // (tests: the game's own backdrop, 3 frames behind)
		// The lead is how far Virtua Fighter 3's backdrop trails its camera, measured on that game's stages
		// (sky_lead.h: 3 frames, 1.11 across and 1.08 up). Another game scrolls its own way, so it is left alone
		// until the same thing has been measured for it -- its backdrop then simply moves as the game moves it.
		if (have_prev && !sky_lag && sky_lead_known) sky.frame(prev(), cur(), bg_moved, bg_dx, bg_dy);
		else sky.reset();
		{
			// the stage's sky past the screen's top and bottom, as far as this frame's pictures reach (draw_below's
			// bg_shift: the sky's lead, and smooth motion's in-between back towards the frame before: the most at
			// either end), and a line or two for the smooth backgrounds' filter
			const float s0 = (bg_moved ? bg_dy : 0.0f) - sky.at_y(0), s1 = -sky.at_y(1);
			auto lines = [](float v) { return v > 0.01f ? std::min(video::EY, int(std::ceil(v)) + 2) : 0; };
			tiles.sky_past(board, lines(std::max(s0, s1)), lines(-std::min(s0, s1)), below_wide);
			// (the free camera on: the stage's whole backdrop from the game's map, its sky wherever it looks)
			if (builder.cull_off) tiles.panorama(board, pano);
			else pano.ok = false;
		}
		part_ms[4] += ms_since(t);
		bool full = false;   // (the 3D drawn full width: a stage; a close-up's or a title's 3D isn't)
		for (auto &v : scene[newest].viewports) full |= v.full_screen && !v.models.empty();
		full_3d = full;
		// The game's mode (profile.h): no stage, whatever the 3D and the 2D look like, from Start through the character
		// select (4, 5; the stage select too: its 3D heads full width, its 2D clear of the edges as it fades in, the sides
		// were its backdrop's rows carried on) and on the ranking after a game (16, 17: its bands, opaque all across, held
		// as a stage's letterbox for 20 frames)
		const int mode = board.profile->mode ? board.ram[board.profile->mode ^ 3] : -1;
		no_stage_screen = mode == 4 || mode == 5 || mode == 16 || mode == 17;
		fight_screen = mode == 7;
	}
	const video::Scene &cur() const { return scene[newest]; }
	const video::Scene &prev() const { return scene[newest ^ 1]; }
	// The newest frame's scene built again from the board as it stands, as the builder is set now (the free camera
	// turned on while paused: nothing culled against the game's camera); only between frames, none running
	void rebuild_view()
	{
		builder.build(board, scene[newest]);
		view.scene[view.newest] = scene[newest];
		tiles.panorama(board, pano);
		publish_pano();
	}
	video::TileGen::Panorama pano;   // (the stage's whole backdrop, made while the free camera is on: TileGen::panorama)
	void publish_pano()
	{
		video::TileGen::Panorama &v = view.pano;
		const bool fresh = pano.ok && (v.version != pano.version || v.px.size() != pano.px.size());
		if (fresh) v.px = pano.px;   // (the picture only when it was made again)
		v.ok = pano.ok; v.w = pano.w; v.h = pano.h; v.x = pano.x; v.y = pano.y; v.above = pano.above; v.below = pano.below;
		if (pano.ok) v.version = pano.version;
	}
	void forget_prev() { have_prev = false; view.have_prev = false; }

	// What the pictures are drawn from: the last two frames' scenes, their 2D layers, the sky's lead and a copy of the
	// texture RAM, taken from the game as each frame ends (publish). The game's frames run on a thread of their own
	// (job_start, job_wait) while the pictures are drawn: the pictures never read what the game is writing.
	struct View {
		video::Scene scene[2];
		int newest = 0;
		bool have_prev = false, full_3d = false, bg_moved = false, no_stage_screen = false, fight_screen = false;
		float bg_dx = 0, bg_dy = 0;
		std::vector<uint32_t> below = std::vector<uint32_t>(video::W * video::H), above = std::vector<uint32_t>(video::W * video::H);
		std::vector<uint32_t> below_wide = std::vector<uint32_t>(video::WW * video::HT);
		int hud_flag_at[2][2] = { { -1, -1 }, { -1, -1 } };
		video::DuralWide dural_wide;
		video::SkyLead sky;
		video::TileGen::Panorama pano;
		std::vector<uint16_t> tex;
		std::vector<m3::Model3::TexUpload> uploads;   // (the areas changed since a renderer last took them)
		const video::Scene &cur() const { return scene[newest]; }
		const video::Scene &prev() const { return scene[newest ^ 1]; }
	} view;
	// ---- HONEY'S FOUR COSTUMES (the two Sega ships, and the two without the skirt) ----
	//
	// The costume players have told each other about for twenty-odd years turns out to be in Sega's own code.
	// The cloth task switches on the fighter's id through a table of twelve handlers, and hers is the only one
	// of the twelve that reads a counter: it zeroes three halfwords of her cloth model when her LOWER armour
	// has actually been knocked off AND the current run of straight wins is past 29 -- thirty in a row, both
	// players in the machine. Two instructions decide it, and turning them always-true is the whole of it:
	//
	//     00057A24   beq +0x40      the armour test   ->  nop
	//     00057A30   cmpwi r0,29    the win counter   ->  cmpwi r0,-1
	//
	// Patching only the first does nothing at all -- the counter test then fails -- so the pair go in together
	// or not at all (Model3::honey_costume, which reads both words before it writes either).
	//
	// THE SAME WHEEL AS KUHN'S BELOW, and for the same reason: her colour needs no help, the game's own toggle
	// already reaching positions 2 and 3 as its colours 0 and 1. What these two positions add is the skirt
	// gone. And the wheel FOLLOWS THE GAME rather than counting presses -- the long comment under Kuhn says why
	// in full: Up and Down both flip the game's toggle, a held stick repeats, and anything that counts edges
	// drifts into one costume's body under another's number.
	//
	// ONE PROGRAM, SO ONE SKIRT. The patch is two words of the game's code, not a texture of hers, so both
	// Honeys in a match wear what the wheel last chose. That is the same trade Kuhn's textures make.
	//
	// NOT A SETTING. Positions 0 and 1 are Sega's own two, so nothing is taken from anyone by the wheel always
	// being there -- and a line in a menu is a line a player never finds.
	int honey_cycle = 0;          // 0-3 while the select screen is up
	int honey_colour_was = -1;    // the game's own *1P COLOR as the last frame left it (-1: not looked at yet)
	int honey_cursor_was = -1;    // and the cursor it belonged to
	int honey_dir = 1;            // which way the wheel turns: the last direction a player asked for
	bool honey_skirt_off = false; // what the program is wearing now, so the two words move only on a change
	static constexpr int HONEY_CURSOR = 8;   // her place on the select row (fighter 6)
	bool honey_on_select = false, honey_up_was = false, honey_down_was = false;
	void honey_wear(int cycle)
	{
		const bool off = cycle >= 2;
		if (off == honey_skirt_off) return;   // (nothing changed: the words stay as they are, and no native code is remade)
		if (board.honey_costume(off) <= 0) return;
		honey_skirt_off = off;
		// The two words are the program the recompiler made its native code from, so that code is no longer what
		// the program says. Before the boot is over there is nothing made yet and nothing to redo.
		if (rebuilt_after_boot) rebuild_from_ram_if_stale();
	}
	// Whose *1P COLOR the wheel follows: the player whose cursor is on her, player 1 first.
	int honey_whose() const
	{
		for (int p = 0; p < 2; p++)
			if (board.fv2_cursor(p) == HONEY_CURSOR) return p;
		return 0;
	}
	void honey_tick(bool up_now, bool down_now)
	{
		if (!m3::is_fv2(board.profile)) return;
		const bool on_select = board.fv2_task_state() == 5;
		if (on_select && !honey_on_select) {   // the screen just opened: back to the first costume
			honey_cycle = 0;
			honey_colour_was = -1;
			honey_cursor_was = -1;
			honey_up_was = honey_down_was = false;
			honey_dir = 1;
			honey_wear(0);
		}
		if (on_select) {
			if (up_now && !honey_up_was) honey_dir = 1;
			else if (down_now && !honey_down_was) honey_dir = -1;
			honey_up_was = up_now;
			honey_down_was = down_now;
			// The cursor is watched with the byte, for the reason Kuhn's comment gives: *1P COLOR is a field of
			// whoever the cursor is on, so walking the row makes it take each fighter's own costume number in turn.
			// A step counts only while the cursor stays where it is, and leaving her puts the skirt back.
			const int who = honey_whose();
			const int cur = board.fv2_cursor(who);
			const int now = board.fv2_colour(who);
			const bool on_honey = cur == HONEY_CURSOR;
			if (cur != honey_cursor_was || !on_honey) {
				honey_cursor_was = cur;
				honey_colour_was = now;
				const int want = (on_honey && (now == 0 || now == 1)) ? now : 0;
				if (want != honey_cycle) {
					honey_cycle = want;
					honey_wear(honey_cycle);
				}
			} else if (now == 0 || now == 1) {
				if (now != honey_colour_was) {
					honey_cycle = (honey_cycle + honey_dir) & 3;
					honey_wear(honey_cycle);
					// The preview has to be asked for: nothing in this game watches the cursor, her model is built
					// when the cursor lands on her, and her cloth handler runs exactly then.
					for (int p = 0; p < 2; p++) board.fv2_redo_fighter_model(p);
					fprintf(stderr, "Honey: costume %d of 4%s (the game's own %d)\n", honey_cycle + 1,
					        honey_cycle >= 2 ? ", no skirt" : "", now);
				}
				honey_colour_was = now;
			}
		}
		// The game over and the attract loop back: Sega's own two come back with it, the attract playing demo
		// fights in which a Honey is Sega's Honey.
		if (honey_cycle && board.fv2_task_state() == 0) {
			honey_cycle = 0;
			honey_wear(0);
		}
		honey_on_select = on_select;
	}
	// ---- KUHN'S FOUR COLOURS (the two Sega drew, and the two this package adds) ----
	//
	// Positions 2 and 3 of a four-long cycle, turned by the same presses the game turns its own two with.
	//
	// THE WHEEL FOLLOWS THE GAME, IT DOES NOT COUNT PRESSES. Its two lower positions ARE the game's own two,
	// and the game's *1P COLOR is a toggle that UP and DOWN both flip -- the screen has nothing above or below
	// the row to move to. Counting presses was tried twice and is wrong both times: counting only Up drifts the
	// moment a player presses Down, and counting both still drifts, because the stick held down REPEATS and
	// the game toggles once a repeat while a press-and-release is one edge. What comes out of a drift is one
	// colour's armour under another colour's name, which is exactly what it looks like.
	//
	// So the step comes from Model3::fv2_colour: the game's own byte, read every frame, and the wheel turns one
	// position each time THAT changes. The wheel's parity is then the game's colour by construction and cannot
	// come apart, whatever the pad does. Up and Down only say which way to turn (Game::kuhn_dir).
	// What those two positions add is the colour, and it comes IN THREE HALVES, because Kuhn does:
	//
	//   * while the armour holds, his whole body is that armour, and the armour is ONE FLAT SQUARE OF TEXTURE;
	//   * once the armour is knocked off, the model under it has ten textures of its own;
	//   * and his name on the select screen is neither -- it is tiles the game lays itself, so it is drawn over
	//     instead (src/video/fv2_kuhn_name.h).
	//
	// The first two are textures, so both come out of one folder of the 3D texture pack (src/video/tex3d_hd.h):
	// the ten images of the model under the armour, and the armour's own square -- RGB(49,49,66) for his colour 0
	// and RGB(115,90,8) for his colour 1, measured on this port's own dump. That square is the whole of his
	// colour, and it is a flat aplat, not a polygon colour. A flat texture is refused by default, because its
	// content names every flat square of that size and colour anywhere on the screen, so the pack is told to
	// accept them once a set of his is there -- the trade tex3d_hd.cpp's find() describes, taken here on purpose.
	//
	// NOT A SETTING. Positions 0 and 1 are Sega's own chrome and gold, and they are what the game does without
	// anyone's leave; the folders are read because they are there. Where they are not, the wheel still turns and
	// nothing is drawn differently.
	//
	// THE PREVIEW HAS TO BE ASKED FOR. Nothing in this game watches the cursor: the fighter's model is built when
	// the cursor lands on him and never again, so a colour chosen between two landings would not be seen until
	// the player moved off and back. fv2_redo_fighter_model asks for it again. The textures themselves need no
	// asking -- they are recognised when they are drawn.
	int kuhn_cycle = 0;           // 0-3 while the select screen is up
	int kuhn_colour_was = -1;     // the game's own *1P COLOR as the last frame left it (-1: not looked at yet)
	int kuhn_cursor_was = -1;     // and the cursor it belonged to, the byte being a field of that fighter's record
	int kuhn_dir = 1;             // which way the wheel turns: the last direction a player asked for
	static constexpr int KUHN_CURSOR = 12;   // his place on the row the roster patch opens (docs/fv2-two-kuhn.md)
	bool kuhn_on_select = false, kuhn_up_was = false, kuhn_down_was = false, kuhn_said = false;
	video::KuhnName kuhn_art;
	// The two sets, named by their folders under the pack folder. Position 2 is the game's colour 0 and position
	// 3 its colour 1, and the sets were made that way round: the blue is a recolouring of his chrome, the black
	// of his gold.
	static constexpr const char *KUHN_SKIN[2] = { "CHARACTERS/Kuhn/blue", "CHARACTERS/Kuhn/black" };
	void kuhn_wear(int cycle)
	{
		for (int i = 0; i < 2; i++)
			video::hd3d().use_variant(KUHN_SKIN[i], cycle >= 2 && (cycle & 1) == i);
	}
	// Whose *1P COLOR the wheel follows: the player whose cursor is on Kuhn, player 1 first. There is one wheel
	// for the two of them -- a texture is recognised by its content, so both Kuhns in a match wear whatever it
	// last chose -- and this is only about which byte to watch.
	int kuhn_whose() const
	{
		for (int p = 0; p < 2; p++)
			if (board.fv2_cursor(p) == KUHN_CURSOR) return p;
		return 0;
	}
	void kuhn_tick(bool up_now, bool down_now)
	{
		if (!m3::is_fv2(board.profile)) return;
		const bool on_select = board.fv2_task_state() == 5;
		if (on_select && !kuhn_on_select) {   // the screen just opened: nothing watched yet
			kuhn_cycle = 0;
			kuhn_colour_was = -1;
			kuhn_cursor_was = -1;
			kuhn_up_was = kuhn_down_was = false;
			kuhn_dir = 1;
			kuhn_wear(0);
		}
		if (on_select) {
			// The direction only. A press of Down turns the wheel backwards from here on; the turn itself waits
			// for the game. Held and repeating, the key stays what it is, so the repeats turn the same way.
			if (up_now && !kuhn_up_was) kuhn_dir = 1;
			else if (down_now && !kuhn_down_was) kuhn_dir = -1;
			kuhn_up_was = up_now;
			kuhn_down_was = down_now;
			// THE CURSOR HAS TO BE WATCHED TOO, and this is the trap the byte sets. *1P COLOR is a field of the
			// fighter record, and the record is the record of WHOEVER THE CURSOR IS ON: walk the row and the
			// byte takes each fighter's own costume number in turn. Watching the byte alone, the wheel turned
			// three times while the cursor merely walked from Emi to Kuhn (traced: cursor 11 cycle 3, cursor 13
			// cycle 0, cursor 12 cycle 1, nobody having touched Up or Down). So a step counts only while the
			// cursor stays where it is, and a move of the cursor sets the wheel back to what the game is showing
			// -- which is one of Sega's two, since landing on a fighter is landing on his own costume.
			const int who = kuhn_whose();
			const int cur = board.fv2_cursor(who);
			const int now = board.fv2_colour(who);
			const bool on_kuhn = cur == KUHN_CURSOR;
			if (cur != kuhn_cursor_was || !on_kuhn) {
				kuhn_cursor_was = cur;
				kuhn_colour_was = now;
				const int want = (on_kuhn && (now == 0 || now == 1)) ? now : 0;
				if (want != kuhn_cycle) {
					kuhn_cycle = want;
					kuhn_wear(kuhn_cycle);
				}
			} else if (now == 0 || now == 1) {
				if (now != kuhn_colour_was) {
					kuhn_cycle = (kuhn_cycle + kuhn_dir) & 3;
					kuhn_wear(kuhn_cycle);
					for (int p = 0; p < 2; p++) board.fv2_redo_fighter_model(p);
					if (kuhn_cycle >= 2 && !video::hd3d().variant_found(KUHN_SKIN[kuhn_cycle & 1]) && !kuhn_said) {
						kuhn_said = true;
						fprintf(stderr, "Kuhn: his two extra colours are folders of the 3D texture pack (%s and %s), "
						                "and this run has neither: his own two are all he has\n", KUHN_SKIN[0], KUHN_SKIN[1]);
					}
					fprintf(stderr, "Kuhn: colour %d of 4%s (the game's own %d)\n", kuhn_cycle + 1,
					        kuhn_cycle >= 2 ? (kuhn_cycle == 2 ? ", the blue" : ", the black") : "", now);
				}
				kuhn_colour_was = now;
			}
		}
		// The game over and the attract loop back: Sega's own two come back with it. Not for tidiness -- the
		// attract plays demo fights, and a Kuhn in one of them is Sega's Kuhn, not the colour somebody picked two
		// games ago. The select screen opening resets the wheel as well, so this only matters for between.
		if (kuhn_cycle && board.fv2_task_state() == 0) {
			kuhn_cycle = 0;
			kuhn_wear(0);
		}
		kuhn_on_select = on_select;
	}
	void publish()
	{
		// Kuhn's name in the colour the wheel is on, over the one Sega drew (fv2_kuhn_name.h). After the
		// layers are finished and before they are published, so nothing that measures them -- the scroll, the
		// stage test, the sides' colours -- ever sees it.
		video::kuhn_name(board, above, kuhn_cycle, kuhn_art);
		// And B.M.'s name, where the game draws none at all: cell 13 is the one portrait Sega left unlabelled,
		// the lookup there handing him MAHLER's (fv2_bm_name.h). Same place in the picture, same moment.
		video::bm_name(board, above, 1, bm_art);
		// And on the energy bar, the three costumes the game draws no name for: B.M.'s second colour, which
		// gets his gold plate, and Kuhn's blue and black, which get one of Sega's two (fv2_hud_name.h). The
		// wheel's place is passed in because no byte of the game holds it.
		video::fv2_hud_name(board, above, kuhn_cycle, hud_art);
		view.newest ^= 1;
		view.scene[view.newest] = scene[newest];
		view.have_prev = have_prev;
		view.full_3d = full_3d;
		view.no_stage_screen = no_stage_screen;
		view.fight_screen = fight_screen;
		view.bg_moved = bg_moved;
		view.bg_dx = bg_dx;
		view.bg_dy = bg_dy;
		view.below = below;
		view.above = above;
		publish_pano();
		memcpy(view.hud_flag_at, hud_flag_at, sizeof hud_flag_at);
		view.dural_wide = dural_wide;
		view.below_wide = below_wide;
		view.sky = sky;
		// the texture RAM: the rows written since the last (all of it the first time, or after many)
		auto &ups = board.tex_uploads;
		if (view.tex.size() != board.tex_ram.size() || ups.size() > 256) {
			view.tex = board.tex_ram;
			view.uploads.assign(1, m3::Model3::TexUpload{ 0, 0, 2048, 2048 });
		} else {
			for (auto &u : ups) {
				const size_t y0 = u.y & 2047, h = std::min<size_t>(u.h, 2048 - y0);
				memcpy(view.tex.data() + y0 * 2048, board.tex_ram.data() + y0 * 2048, h * 2048 * sizeof(uint16_t));
				view.uploads.push_back(u);
			}
			if (view.uploads.size() > 512) view.uploads.assign(1, m3::Model3::TexUpload{ 0, 0, 2048, 2048 });
		}
		ups.clear();
	}
	std::thread emu_thread;
	std::mutex emu_m;
	std::condition_variable emu_cv;
	bool emu_busy = false, emu_quit = false, emu_sound_on = true;
	std::function<void()> emu_job;   // (instead of a frame: a netplay match's step, its rollback with it)
	std::thread::id emu_id;
	void job_start(bool sound_on)
	{
		if (!emu_thread.joinable())
			emu_thread = std::thread([this] {
				fast_thread();
				std::unique_lock<std::mutex> lk(emu_m);
				emu_id = std::this_thread::get_id();
				for (;;) {
					emu_cv.wait(lk, [this] { return emu_busy || emu_quit; });
					if (emu_quit) return;
					const bool snd = emu_sound_on;
					std::function<void()> job = std::move(emu_job);
					emu_job = nullptr;
					lk.unlock();
					g_emu_where = job ? "a match's step" : "a frame";
					if (job) job();
					else run_frame(snd, true);
					g_emu_where = "idle";
					lk.lock();
					emu_busy = false;
					emu_cv.notify_all();
				}
			});
		{
			std::lock_guard<std::mutex> lk(emu_m);
			emu_sound_on = sound_on;
			emu_busy = true;
		}
		emu_cv.notify_all();
	}
	// Anything on the game's thread: a match's step (the session's saves and loads, the frames it runs again)
	void job_run(std::function<void()> f)
	{
		{
			std::lock_guard<std::mutex> lk(emu_m);
			emu_job = std::move(f);
		}
		job_start(true);
	}
	void job_wait()
	{
		if (std::this_thread::get_id() == emu_id) return;   // (the job itself, settling before a save: nothing to wait for)
		std::unique_lock<std::mutex> lk(emu_m);
		emu_cv.wait(lk, [this] { return !emu_busy; });
	}
};

} // namespace

int main(int argc, char **argv)
{
	if (getenv("VF3_HIDDEN")) SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
	const bool pace_log = getenv("VF3_PACE_LOG") != nullptr;
	std::string zip;
	bool arg_arcade = false, sound = true, show_boot = false, arg_interp = getenv("VF3_INTERP") != nullptr;
	int arg_volume = -1, arg_music = -1, arg_effects = -1, arg_scale = 0, arg_aspect = -1, arg_full = -1;
	std::string arg_roms;
	// Playing by address from the command line (a LAN, a VPN): --host waits for a player, --join ADDRESS joins one;
	// --port N the host's UDP port (7700); as Online > Play by address, started as the game is up
	bool arg_host = false;
	std::string arg_join;
	int arg_port = 0;
	// --game vf3|tb (issue #27): this run's version, whatever Game > Version remembers (not saved: the next start
	// without it plays the remembered one)
	std::string arg_game;
	std::string arg_link;   // (a link from the Online page on the web: vf3recomp://vf3/join/CODE, links.h)
	for (int i = 1; i < argc; i++) {
		const std::string a = argv[i];
		if (a == "--help" || a == "-h") {
			printf("usage: vf3 [vf3.zip] [--arcade] [--fullscreen | --window] [--no-sound] [--volume N] [--music N] [--effects N]\n"
			       "           [--scale N] [--aspect fit|4:3|16:10|16:9|21:9] [--show-boot] [--interp] [--roms <folder>]\n"
			       "           [--host [--port N] | --join ADDRESS[:PORT]] [--game vf3|tb]\n"
			       "  --game vf3|tb   play Revision D (vf3) or Team Battle (tb) this time, whatever Game > Version remembers\n");
			return 0;
		}
		else if (a == "--arcade") arg_arcade = true;
		else if (a == "--roms" && i + 1 < argc) arg_roms = argv[++i];
		else if (a.rfind("--roms=", 0) == 0) arg_roms = a.substr(7);
		else if (a == "--interp") arg_interp = true;
		else if (a == "--fullscreen") arg_full = 1;
		else if (a == "--window") arg_full = 0;
		else if (a == "--no-sound") sound = false;
		else if (a == "--volume" && i + 1 < argc) arg_volume = std::clamp(atoi(argv[++i]), 0, 100);
		else if (a == "--music" && i + 1 < argc) arg_music = std::clamp(atoi(argv[++i]), 0, 100);
		else if (a == "--effects" && i + 1 < argc) arg_effects = std::clamp(atoi(argv[++i]), 0, 100);
		else if (a == "--scale" && i + 1 < argc) arg_scale = std::clamp(atoi(argv[++i]), 1, MAX_SCALE);
		else if (a == "--aspect" && i + 1 < argc) {
			const std::string v = argv[++i];
			for (int k = 0; k < N_ASPECTS; k++) if (v == ASPECT_NAMES[k] || (k == 0 && v == "auto")) arg_aspect = k;
			if (arg_aspect < 0) { fprintf(stderr, "--aspect: fit, 4:3, 16:10, 16:9 or 21:9\n"); return 2; }
		}
		else if (a == "--show-boot") show_boot = true;
		else if (a == "--host") arg_host = true;
		else if (a == "--join" && i + 1 < argc) arg_join = argv[++i];
		else if (a.rfind("--join=", 0) == 0) arg_join = a.substr(7);
		else if (a == "--port" && i + 1 < argc) arg_port = std::clamp(atoi(argv[++i]), 1024, 65535);
		else if (a.rfind("--port=", 0) == 0) arg_port = std::clamp(atoi(a.c_str() + 7), 1024, 65535);
		else if (a == "--game" || a.rfind("--game=", 0) == 0) {
			if (a == "--game" && i + 1 >= argc) { fprintf(stderr, "--game: vf3 (Revision D) or tb (Team Battle)\n"); return 2; }
			const std::string v = a == "--game" ? argv[++i] : a.substr(7);
			if (v == "vf3") arg_game = m3::VF3_REV_D.set;
			else if (v == "tb" || v == "vf3tb") arg_game = m3::VF3_TB.set;
			// any other program this build knows, by its set's name ("fvipers2")
			else if (const m3::Profile *p = m3::find_profile(v.c_str())) arg_game = p->set;
			else { fprintf(stderr, "--game %s: vf3 (Revision D) or tb (Team Battle)\n", v.c_str()); return 2; }
		}
		else if (links::is_link(a)) { arg_link = a.substr(0, 64); break; }   // (nothing after a link read: on Windows that would be its own text, past a quote in it)
		else if (a.rfind("--", 0) == 0) { fprintf(stderr, "unknown option %s\n", a.c_str()); return 2; }
		else if (a.rfind("-psn_", 0) == 0) {}
		else {
			std::error_code ec;
			if (!std::filesystem::is_regular_file(a, ec)) { fprintf(stderr, "%s: no such file (options start with --)\n", a.c_str()); return 2; }
			zip = a;
		}
	}
	const bool hidden = getenv("VF3_HIDDEN") != nullptr;
	const int64_t quit_after = getenv("VF3_QUIT_AFTER") ? atoll(getenv("VF3_QUIT_AFTER")) : -1;
	InputScript script;
	bool scripted = false;
	if (const char *sp = getenv("VF3_SCRIPT")) {
		std::string err;
		if (!script.load(sp, err)) { fprintf(stderr, "%s\n", err.c_str()); return 2; }
		scripted = true;
	}
	auto fail = [](const tr::line &what) {   // (the log in English, the box in the menus' language)
		fprintf(stderr, "%s\n", what.en().c_str());
		if (!getenv("VF3_HIDDEN")) message_box(SDL_MESSAGEBOX_ERROR, "Virtua Fighter 3", what.str());
		return 1;
	};

	// The game and the data folder (see the top)
	std::error_code ec;
	std::string data = getenv("VF3_DATA") ? getenv("VF3_DATA") : "";
	bool players = false;
	std::string keep_data;   // (the Steam Deck package's: where its zip is kept across updates)
	const std::string home = program_folder();
	const char *portable = portable_marker(home);
	if (zip.empty()) {
		const char *base = SDL_GetBasePath();
		const std::string here = base ? base : "";
		if (portable) {
			if (data.empty()) data = home;
			players = true;
		} else if (!here.empty() && std::filesystem::is_directory(here + "roms", ec)) {
			if (data.empty()) {
				data = here;
				// the zip kept in the player's data folder too, for the next update (not while testing: VF3_DATA)
				char *pref = SDL_GetPrefPath(nullptr, "Virtua Fighter 3 Recomp");
				if (pref) keep_data = pref;
				SDL_free(pref);
				while (!keep_data.empty() && keep_data.back() == '/') keep_data.pop_back();
			}
			players = true;
		} else if (arg_roms.empty() && !getenv("VF3_ROMS") && std::filesystem::is_regular_file("roms/vf3.zip", ec)) zip = "roms/vf3.zip";
		else {
			if (data.empty()) {
				char *pref = SDL_GetPrefPath(nullptr, "Virtua Fighter 3 Recomp");
				data = pref ? pref : ".";
				SDL_free(pref);
			}
			players = true;
		}
		while (data.size() > 1 && (data.back() == '/' || data.back() == '\\') && data[data.size() - 2] != ':') data.pop_back();
	}
	if (data.empty()) data = (std::filesystem::path(zip).parent_path() / "vf3_data").string();
	if (data.empty()) data = "vf3_data";
	// a link with the game already running (Windows, Linux): handed to it, and this copy's done, before anything of the
	// data folder's is touched (its log.txt the running copy's own)
	if (!arg_link.empty() && links::hand_over(data, arg_link)) { fprintf(stderr, "links: handed %s to the copy running\n", arg_link.c_str()); return 0; }
	// settings.ini's log = 0 (Game > Log file): no log.txt written, the program's messages thrown away (issue #16);
	// read here, before the log's opened (the settings themselves are read below)
	bool log_on = true;
	if (FILE *sf = fopen((data + "/settings.ini").c_str(), "r")) {
		char line[256];
		while (fgets(line, sizeof line, sf)) {
			int v = 1;
			if (sscanf(line, " log = %d", &v) == 1) log_on = v != 0;
		}
		fclose(sf);
	}
	if (!log_on) {
#ifdef _WIN32
		if (!freopen("NUL", "w", stderr)) {}
#else
		if (!freopen("/dev/null", "w", stderr)) {}
#endif
	} else if (!isatty(fileno(stderr))) {
		std::filesystem::create_directories(data, ec);
		// the last runs' logs kept (log.1.txt the one before, to log.3.txt): a match's report survives the game being
		// opened again before its log is sent
		for (int i = 3; i >= 1; i--) {
			const std::filesystem::path from = data + (i == 1 ? std::string("/log.txt") : "/log." + std::to_string(i - 1) + ".txt"),
			                            to = data + "/log." + std::to_string(i) + ".txt";
			std::filesystem::remove(to, ec);
			std::filesystem::rename(from, to, ec);
		}
		if (freopen((data + "/log.txt").c_str(), "w", stderr)) setvbuf(stderr, nullptr, _IONBF, 0);
	}
	sysinfo::tune();
	fast_thread();
	const std::string system = sysinfo::describe();
	fprintf(stderr, "Virtua Fighter 3 Recomp %s (%s, online %s) on %s\n", VF3_VERSION, VF3_DATE, vf3net::online_version(VF3_VERSION).c_str(), system.c_str());
	// a Steam Deck, with Steam (its SteamDeck variable) or not (its APU: the LCD model's 0405, the OLED's 0932)
	const bool deck = getenv("SteamDeck") || system.find("Custom APU 0405") != std::string::npos || system.find("Custom APU 0932") != std::string::npos;
	if (deck && !getenv("SteamDeck")) fprintf(stderr, "a Steam Deck (its APU), started without Steam\n");
	if (portable) fprintf(stderr, "portable (%s): everything in %s\n", portable, data.c_str());
	else if (home.find("/AppTranslocation/") != std::string::npos)   // (macOS runs a downloaded app from a hidden copy until it's moved)
		fprintf(stderr, "run from macOS's hidden copy of the app (App Translocation): a portable.txt beside it isn't seen until the app is moved with the Finder\n");
	// this one's the copy links go to (a link handed over above, if one was running), and this user's system told it
	// opens them (not in tests)
	links::running(data);
	if (!getenv("VF3_HIDDEN") && !getenv("VF3_QUIT_AFTER")) { const std::string said = links::register_scheme(); if (!said.empty()) fprintf(stderr, "%s\n", said.c_str()); }
	const std::string settings_path = data + "/settings.ini";
	settings cfg;
	bool cfg_dirty = false;
	if (deck) { cfg.fullscreen = true; cfg.aspect = 2; cfg.scale = 2; }
	cfg.load(settings_path);
	// (the menus' language: Game > Language, Auto the system's; only what the menus and the game's own dialogs show
	// (choosing the ROM, a failed start), never the game, a match or a save)
	{
		tr::choice c;
		tr::choice_from(cfg.language, c);
		tr::set(tr::resolve(c));
		fprintf(stderr, "the menus' language: %s (Game > Language: %s)\n", tr::code(tr::current()), cfg.language.c_str());
	}
	if (cfg.upgraded && !getenv("VF3_QUIT_AFTER") && !cfg.save(settings_path)) cfg_dirty = true;   // (not written: tried again later)
	if (arg_scale) cfg.scale = arg_scale;
	if (arg_aspect >= 0) cfg.aspect = arg_aspect;
	if (arg_full >= 0) cfg.fullscreen = arg_full;
	if (arg_arcade) cfg.arcade = true;
	if (arg_volume >= 0) cfg.volume = arg_volume;
	if (arg_music >= 0) cfg.music = arg_music;
	if (arg_effects >= 0) cfg.effects = arg_effects;
	g_pc_mode = !cfg.arcade;
	int aspect_i = cfg.aspect;

	if (players) {
		std::string roms_folder, from;
		if (!arg_roms.empty()) roms_folder = player_folder(arg_roms), from = "--roms";
		else if (const char *e = getenv("VF3_ROMS"); e && *e) roms_folder = player_folder(e), from = "VF3_ROMS";
		else if (!cfg.roms_folder.empty()) roms_folder = player_folder(cfg.roms_folder, data), from = "settings.ini";
		if (!roms_folder.empty()) fprintf(stderr, "ROM folder (%s): %s\n", from.c_str(), roms_folder.c_str());
		else fprintf(stderr, "ROM folder: %s\n", (std::filesystem::path(data) / "roms").string().c_str());
		std::string first_link;   // (a link that came while the ROM was being chosen: a Mac's, the app started by it)
		if (!first_launch(data, keep_data, roms_folder, zip, first_link)) return hidden ? 1 : 0;
		if (arg_link.empty() && !first_link.empty()) arg_link = first_link;
	}
#ifdef _WIN32
	SDL_SetHint(SDL_HINT_FORCE_RAISEWINDOW, "1");
#endif
	// A PAD IS HEARD BY A WINDOW THAT HASN'T THE FOCUS. SDL holds back every joystick event while the window is not
	// the one in front, and Windows gives the focus to a game started from a shell or a shortcut only when it feels
	// like it: the window comes up, the pad is open and named in the log, and not one button reaches the game --
	// nothing in the menu, nothing in a fight, Set up buttons reading nothing -- until the player happens to click
	// the window. Nothing in the log says why, because as far as the program can tell no button was ever pressed.
	// This is a game played at one machine, so the pad is heard whatever window the desktop has in front. Set before
	// the gamepad subsystem starts, which is where SDL reads it.
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	if (!SDL_Init(SDL_INIT_VIDEO)) return fail(tr::line(tr::FAIL_VIDEO, { { "why", SDL_GetError() } }));
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) fprintf(stderr, "no gamepads: %s\n", SDL_GetError());
	// VF3_TEST_VJOY (tests): a virtual stick SDL doesn't know (10 buttons, a hat, 2 axes), pressed as it says (below)
	SDL_Joystick *test_vjoy = nullptr;
	auto attach_vjoy = [&] {
		SDL_VirtualJoystickDesc d;
		SDL_INIT_INTERFACE(&d);
		d.type = SDL_JOYSTICK_TYPE_UNKNOWN;
		d.vendor_id = 0x1234;
		d.product_id = 0x5678;
		d.naxes = 2;
		d.nbuttons = 10;
		d.nhats = 1;
		d.name = "VF3 Test Stick";
		const SDL_JoystickID id = SDL_AttachVirtualJoystick(&d);
		test_vjoy = id ? SDL_OpenJoystick(id) : nullptr;
		fprintf(stderr, "(test) a virtual stick: %s, %s\n", id ? joystick_guid(id).c_str() : SDL_GetError(),
		        id && SDL_IsGamepad(id) ? "a gamepad to SDL" : "not a gamepad to SDL");
	};
	if (const char *v = getenv("VF3_TEST_VJOY"); v && !strchr(v, 'p')) attach_vjoy();   // (p@N: plugged in at pass N instead)
	load_pad_mappings(data, program_folder(), cfg.pad_mappings);
	give_unknown_sticks();
	if (sound && !SDL_InitSubSystem(SDL_INIT_AUDIO)) fprintf(stderr, "no sound: %s\n", SDL_GetError());
	int win_w = 1366, win_h = 768;
	const bool fixed_window = getenv("VF3_WINDOW") && sscanf(getenv("VF3_WINDOW"), "%dx%d", &win_w, &win_h) == 2;
	bool win_placed = false;   // (the window put where it was last left: issue #21)
	int win_x = 0, win_y = 0;
	if (!fixed_window) {
		SDL_Rect usable;
		if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable) && usable.w > 0 && usable.h > 0) {
			const float k = std::min({ 1.0f, usable.w * 0.9f / win_w, usable.h * 0.9f / win_h });
			win_w = int(win_w * k); win_h = int(win_h * k);
		}
		// The window as last left (settings.ini's window_w ...): there if it's still all on a connected screen's usable
		// area; else at that size (no larger than the screen) in the middle of the screen it was most on, or the primary
		if (cfg.window_w > 0) {
			int n = 0;
			SDL_DisplayID *ds = SDL_GetDisplays(&n);
			const SDL_Rect r{ cfg.window_x, cfg.window_y, cfg.window_w, cfg.window_h };
			SDL_Rect best{ 0, 0, 0, 0 };
			long long best_area = -1;
			for (int i = 0; ds && i < n; i++) {
				SDL_Rect u, in;
				if (!SDL_GetDisplayUsableBounds(ds[i], &u) || u.w <= 0 || u.h <= 0) continue;
				const long long a = SDL_GetRectIntersection(&r, &u, &in) ? (long long)in.w * in.h : 0;
				if (r.x >= u.x && r.y >= u.y && r.x + r.w <= u.x + u.w && r.y + r.h <= u.y + u.h) { best = u; best_area = LLONG_MAX; break; }
				if (a > best_area || (best_area <= 0 && ds[i] == SDL_GetPrimaryDisplay())) { best = u; best_area = a; }
			}
			SDL_free(ds);
			if (best.w > 0) {
				win_w = std::min(cfg.window_w, best.w);
				win_h = std::min(cfg.window_h, best.h);
				if (best_area == LLONG_MAX) { win_x = cfg.window_x; win_y = cfg.window_y; }
				else { win_x = best.x + (best.w - win_w) / 2; win_y = best.y + (best.h - win_h) / 2; }
				win_placed = true;
				fprintf(stderr, "the window as last left: %d x %d at %d, %d%s%s\n", win_w, win_h, win_x, win_y,
				        best_area == LLONG_MAX ? "" : " (centred: not all on a screen now)", cfg.window_max ? ", maximised" : "");
			}
		}
	}
#ifdef _WIN32
	static constexpr bool FS_BORDERLESS_DEFAULT = true;
#else
	static constexpr bool FS_BORDERLESS_DEFAULT = false;   // (a Mac's green button and Spaces, the Deck's gamescope)
#endif
	auto fs_borderless = [&] { return !cfg.fs_exclusive && (FS_BORDERLESS_DEFAULT || cfg.fs_window); };
	SDL_PropertiesID wp = SDL_CreateProperties();
	SDL_SetStringProperty(wp, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "Fighting Vipers 2");   // (the game is not loaded yet: its own name below)
	SDL_SetNumberProperty(wp, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, win_w);
	SDL_SetNumberProperty(wp, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, win_h);
	if (win_placed) {
		SDL_SetNumberProperty(wp, SDL_PROP_WINDOW_CREATE_X_NUMBER, win_x);
		SDL_SetNumberProperty(wp, SDL_PROP_WINDOW_CREATE_Y_NUMBER, win_y);
	}
	SDL_SetNumberProperty(wp, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY |
		(cfg.fullscreen && !fs_borderless() ? SDL_WINDOW_FULLSCREEN : 0) | (win_placed && cfg.window_max ? SDL_WINDOW_MAXIMIZED : 0) | SDL_WINDOW_HIDDEN);
	SDL_Window *win = SDL_CreateWindowWithProperties(wp);
	SDL_DestroyProperties(wp);
	if (!win) return fail(tr::line(tr::FAIL_WINDOW, { { "why", SDL_GetError() } }));
	SDL_HideCursor();
	// the window's icon (the Mac app and the Windows exe carry their own)
	if (SDL_Surface *icon = SDL_LoadPNG((find_assets() + "/icon/icon.png").c_str())) {
		SDL_SetWindowIcon(win, icon);
		SDL_DestroySurface(icon);
	}

	// ---- THE LOADING SCREEN, which is the port's own and owes the game nothing ----
	//
	// Drawn on the WINDOW'S SURFACE, not through a renderer: the renderer cannot exist yet, choosing it
	// probing the GPU with the game's own texture memory. A surface needs none. The picture is the
	// Dreamcast's loading art the curtain already uses, scaled to fit with black around it.
	//
	// `splash` is called again from the boot below, which runs the game unseen for hundreds of frames: a
	// window that neither draws nor reads its events for forty seconds is one Windows paints over with
	// "not responding". Each call pumps the events and puts the picture back.
	SDL_Surface *splash_art = hidden ? nullptr : SDL_LoadPNG((find_assets() + "/loading.png").c_str());
	// CLOSING THE WINDOW WHILE IT LOADS CLOSES THE GAME. It has to: the loading screen is the first window
	// this port ever showed before the game was ready, and a window that swallows the cross is one the player
	// ends through the task manager -- which, landing in the second where the GPU renderer is starting, leaves
	// gpu-start.crashed behind and costs them the GPU for every run after that (ten pictures a second instead
	// of three hundred). Frederic, the 2026-10-29: "le jeu tourne a 12fps".
	bool quit_while_loading = false;
	auto splash = [&] {
		if (!splash_art) return;
		SDL_Event e;
		while (SDL_PollEvent(&e))
			if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) quit_while_loading = true;
		SDL_Surface *face = SDL_GetWindowSurface(win);
		if (!face) return;
		// IT SAYS WHAT IT IS DRAWING ON, and again whenever that changes. The picture is 3630 by 2048 and
		// the window is asked for in 16:9, so it should cover all but a hair of it; bars of any width mean
		// the surface is not the shape the window is showing, and a surface that changes size under us
		// means the first one was taken before the window had settled.
		static int said_w = -1, said_h = -1;
		if (face->w != said_w || face->h != said_h) {
			said_w = face->w; said_h = face->h;
			int pw = 0, ph = 0;
			SDL_GetWindowSizeInPixels(win, &pw, &ph);
			fprintf(stderr, "the loading screen draws on a %d by %d surface (the window is %d by %d in pixels)\n",
				face->w, face->h, pw, ph);
		}
		SDL_FillSurfaceRect(face, nullptr, SDL_MapSurfaceRGB(face, 0, 0, 0));
		const float k = std::min(float(face->w) / float(splash_art->w), float(face->h) / float(splash_art->h));
		SDL_Rect to = { int((face->w - splash_art->w * k) * 0.5f), int((face->h - splash_art->h * k) * 0.5f),
			int(splash_art->w * k), int(splash_art->h * k) };
		SDL_BlitSurfaceScaled(splash_art, nullptr, face, &to, SDL_SCALEMODE_LINEAR);
		SDL_UpdateWindowSurface(win);
	};
	if (splash_art) {
		SDL_ShowWindow(win);
		SDL_RaiseWindow(win);
		// THE WINDOW IS WAITED FOR BEFORE THE FIRST STROKE. Showing a window is a request to the system,
		// not a fact: the size and the shape it ends up with -- a screen with its own scale, a title bar,
		// a desktop that snaps it -- are known a moment later. A surface taken before that is the wrong
		// size, and what is drawn on it is stretched into the real window with whatever was behind it
		// showing where it falls short.
		SDL_SyncWindow(win);
		splash();
		fprintf(stderr, "the loading screen is up, the picture %d by %d\n", splash_art->w, splash_art->h);
	}

	static Game game;   // (large: not on the stack)
	// The program: the one last played (Game > Version) if the zips hold it, else the first they hold (Revision D's
	// before Team Battle's)
	const std::vector<std::pair<const m3::Profile *, std::string>> programs = game_zips(zip);
	if (!programs.empty()) {
		auto pick = programs.front();
		const std::string &want = arg_game.empty() ? cfg.game : arg_game;
		bool found = false;
		for (const auto &pz : programs) if (want == pz.first->set) pick = pz, found = true;
		if (!arg_game.empty() && !found)
			fprintf(stderr, "--game: %s isn't in the ROM folder's zips: playing %s\n", m3::find_profile(arg_game.c_str()) ? m3::find_profile(arg_game.c_str())->title : arg_game.c_str(), pick.first->title);
		else if (!arg_game.empty()) fprintf(stderr, "--game: %s for this run (Game > Version kept as it was)\n", pick.first->title);
		game.board.profile = pick.first;
		zip = pick.second;
	}
	for (const auto &pz : programs)
		fprintf(stderr, "%s %s: %s\n", pz.first == game.board.profile ? "playing" : "also here,", pz.first->title, pz.second.c_str());
	{
		std::string err;
		if (!game.load(zip, err, arg_interp)) return fail(err);
	}
	if (const char *cw = getenv("VF3_TEST_CHIME_WAV")) {   // (tests: the match found chime's sound, the game's coin, to a .wav)
		const std::vector<int16_t> &pcm = game.coin_pcm();
		if (FILE *wf = fopen(cw, "wb")) {
			const uint32_t rate = coin_sound::RATE, br = rate * 4, db = uint32_t(pcm.size() * 2), sz = 36 + db, sixteen = 16;
			const uint16_t fmt = 1, ch = 2, al = 4, bits = 16;
			fwrite("RIFF", 1, 4, wf); fwrite(&sz, 4, 1, wf); fwrite("WAVEfmt ", 1, 8, wf); fwrite(&sixteen, 4, 1, wf); fwrite(&fmt, 2, 1, wf);
			fwrite(&ch, 2, 1, wf); fwrite(&rate, 4, 1, wf); fwrite(&br, 4, 1, wf); fwrite(&al, 2, 1, wf); fwrite(&bits, 2, 1, wf);
			fwrite("data", 1, 4, wf); fwrite(&db, 4, 1, wf); fwrite(pcm.data(), 2, pcm.size(), wf);
			fclose(wf);
		}
		fprintf(stderr, "(test) the match found chime: the game's coin sound, %.2f s\n", double(pcm.size() / 2) / coin_sound::RATE);
	}
	m3::Model3 &board = game.board;
	SDL_SetWindowTitle(win, board.profile->name);   // (made before the game was loaded: named now)
	// The hidden fighters as the player left them, before the boot writes them in: the setting is read here
	// and nowhere else, so a run that is told off never patches anything at all (Game > Hidden fighters).
	game.full_roster = cfg.full_roster;
	// Kuhn's two extra colours: two folders of the 3D texture pack, and the two name pictures beside them
	// (Game::kuhn_tick, src/video/tex3d_hd.h, src/video/fv2_kuhn_name.h). Read because they are there -- there
	// is no setting in front of them -- and asked for BY NAME, so load() reads those two folders and no other:
	// a pack folder may hold anything else the player keeps there, and pages of texture memory are not to be
	// spent on folders nobody asked for.
	//
	// HIS GAME ONLY -- either release of it. A pack loaded is Raster::resolve_hd installed for every polygon of
	// every picture, and that is exactly what Virtua Fighter 3 is not to feel: it shares this program and
	// settings.ini with him.
	// Imai Toonz Portraits (Display > Imai Toonz Portraits): where the pictures are read from, and Sega's own
	// two sheets as they came out of the zip. Both are kept out here because the line in the menu needs them.
	std::string toonz_dir;
	std::vector<uint8_t> sega_portraits;
	if (m3::is_fv2(board.profile)) {
		std::error_code ec;
		std::string pack = data + "/texture_replacement";
		if (!std::filesystem::is_directory(pack, ec)) pack = data + "/texture_remplacement";
		for (const char *skin : Game::KUHN_SKIN) video::hd3d().want_variant(skin);
		std::string report;
		if (!video::hd3d().load(pack, report, false))
			fprintf(stderr, "Kuhn's colours: nothing read from %s: his own two are all he has\n", pack.c_str());
		else
			fprintf(stderr, "%s\n", report.c_str());
		// His armour IS a flat square of texture, and a flat one is refused by default because its content names
		// every flat square of that size and colour anywhere on the screen (tex3d_hd.cpp, find). With a set of
		// his loaded the refusal is lifted, which is the trade: these folders hold his two squares and nothing
		// else flat, so what else could be caught is another 64 x 64 of exactly his grey or his gold.
		if (video::hd3d().variant_found(Game::KUHN_SKIN[0]) || video::hd3d().variant_found(Game::KUHN_SKIN[1])) {
			video::hd3d().allow_flat_textures(true);
			fprintf(stderr, "Kuhn's colours: the flat textures are accepted, his armour being one\n");
		}
		video::kuhn_name_load(pack, game.kuhn_art);
		// B.M.'s name, two pictures beside the program rather than in the pack: his is not a texture of the
		// board at all, it is the name Sega never drew, so there is nothing to replace and nothing to hash.
		video::bm_name_load(find_assets(), game.bm_art);
		video::fv2_hud_name_load(find_assets(), pack, game.hud_art);
		// THE SELECT SCREEN'S OWN SIXTEEN FACES, redrawn. They are not tiles and not a pack texture: they are two
		// 256x256 Real3D sheets in the VROM, so that is where they are written -- in the image this process holds,
		// never in the player's zip, and once, the VROM being a ROM the game never writes itself
		// (src/machine/fv2_portraits.h, docs/fv2-portraits.md). Sega's own two are copied out first, whatever the
		// setting says, so the line in the menu can put them back at any moment without restarting the game.
		toonz_dir = find_assets() + "/fv2/portraits";
		sega_portraits = fv2::save_portrait_sheets(board.set, board.vrom);
		if (cfg.toonz) fv2::replace_portraits_and_report(board.set, board.vrom, toonz_dir, stderr);
	}
	// Fighting Vipers 2's SURVIVAL and RANDOM (fv2_modes.h): what the two rows of the main page ask for,
	// and the machine that writes the game's own bytes once a game is running and puts them back at the end.
	Fv2Modes fv2_modes;
	// AND VERSUS ABOVE THOSE TWO (fv2_versus.h): the two-player match the board already has, the page of
	// fourteen arenas it opens on the way (fv2_stages.h), and the panel that stands at the end of it where
	// GAME OVER stood. The panel is a page of this port's own menu, which is where the mode was chosen and
	// which stops the game while it is up; the page of arenas is a surface of its own, because the game has
	// to go on running under it.
	Fv2Versus fv2_versus;
	fv2_stages versus_stages;
	// TRAINING's column of inputs and the sheet it writes its damage figures with (fv2_training.h,
	// fv2_text.h). Both are read from assets/fv2/ the first time the row is chosen.
	fv2_text fv2_font;
	fv2_training fv2_train;
	bool versus_panel_up = false;      // the panel is the menu's top page just now
	int versus_panel_want = -1;        // the line chosen, acted on once the menu has closed
	// AND THE TRAINING'S OWN PAGE, which Start puts up over a round being fought. It is kept apart from the
	// panel's two above on purpose: the panel's match is decided and its EXIT asks for GAME OVER, while this
	// one's round is still being FOUGHT and leaves by the game's own end of a round (fv2_versus.h).
	bool versus_train_up = false;
	int versus_train_want = -1;        // 0 is EXIT; -1 is RESUME, which is simply the page closing
	int versus_pick = -1;              // the arena chosen, acted on once the page's hold is over
	uint64_t versus_lock_ns = 0;       // when it was answered (the page keeps the blink, the host the clock)
	const uint64_t BOOT_FRAMES = uint64_t(board.profile->boot_frames);   // the boot, up to the SEGA logo (the PC way: unseen)
	// Online play (online.h): in a match the board holds the host's NVRAM, and this player's own is kept here
	static Online online(board);
	std::vector<uint8_t> own_backup;
	uint16_t own_eeprom[64] = {};
	bool nvram_away = false;
	// (the program's own folder under the data folder, if its profile has one: Revision D's is the data folder itself)
	const std::string nvram_dir = *board.profile->data_folder ? data + "/" + board.profile->data_folder : data;
	if (nvram_dir != data) { std::error_code ec; std::filesystem::create_directories(nvram_dir, ec); }
	// A profile with no folder of its own keeps its NVRAM beside Virtua Fighter 3's, told apart by name
	// ("backup-fvipers2", "eeprom-fvipers2"): what the Fighting Vipers 2 package has shipped from the first
	// version, so a player's free play and settings still load after this one.
	const std::string nv_suffix = *board.profile->data_folder || board.profile == &m3::VF3_REV_D
	                              ? std::string() : "-" + std::string(board.profile->set);
	const std::string backup_path = nvram_dir + "/backup" + nv_suffix, eeprom_path = nvram_dir + "/eeprom" + nv_suffix;
	load_blob(backup_path, board.backup.data(), board.backup.size());
	load_blob(eeprom_path, board.eeprom.regs, sizeof(board.eeprom.regs));
	auto nvram_hash = [&] { return fnv(board.eeprom.regs, sizeof(board.eeprom.regs), fnv(board.backup.data(), board.backup.size())); };
	uint64_t saved_hash = nvram_hash();
	bg_saver saver;
	// (in play: copied for the writer thread, bg_saver; at the quit: written here, the writer finished first)
	auto save_nvram = [&](bool now = false) {
		if (game.emu_thread.joinable()) game.job_wait();   // (not while a frame runs alongside)
		if (quit_after >= 0) return;   // test runs leave the saves alone
		if (nvram_away) return;        // (a netplay match: the host's NVRAM, not this player's)
		const uint64_t h = nvram_hash();
		if (h == saved_hash) return;
		std::filesystem::create_directories(data, ec);
		if (!now) {
			saver.put(backup_path, board.backup.data(), board.backup.size());
			saver.put(eeprom_path, board.eeprom.regs, sizeof(board.eeprom.regs));
			saved_hash = h;
		} else if (save_blob(backup_path, board.backup.data(), board.backup.size()) &&
				   save_blob(eeprom_path, board.eeprom.regs, sizeof(board.eeprom.regs)))
			saved_hash = h;
		else fprintf(stderr, "couldn't save the NVRAM in %s\n", data.c_str());
	};

	// Boot: the PC way runs it unseen up to the SEGA logo
	auto skip_boot = [&] { return g_pc_mode && !show_boot && !scripted; };
	uint64_t game_frame = 0;   // frames since the boot (the script's frame numbers)
	// The PC way: free play, and its FREE PLAY notices hidden where this port knows where they are (always free
	// play: nothing to say); the arcade way: the coin slot and the notices back.
	//
	// THE QUESTION IS WHETHER THE COIN BYTE IS KNOWN, not what the game is called. It used to ask for the name
	// "vf3", and that is why Fighting Vipers 2 took coins: its byte HAS been measured -- 0x17, by the console
	// build, driving the game's own test menu (model3.h) -- and it is written down in its profile, and this line
	// walked past it. Frederic's of the 2026-11-15, asking whether the game could come up free from the first
	// start. It could; it was one comparison.
	//
	// The NOTICES are a separate thing and are Virtua Fighter 3's alone: they are blanked in the fixed CROM at
	// addresses found in that program, and Fighting Vipers 2's were never looked for. So that game plays free and
	// says so on its own screens, which is no worse than true. The log says it once rather than calling it a
	// fault at every boot.
	const bool play_style_known = board.profile->coin.setting != 0;
	auto apply_play_style = [&] {
		if (!play_style_known) return;
		if (game.emu_thread.joinable()) game.job_wait();   // (not while a frame runs alongside)
		if (!g_pc_mode) board.show_free_play_text();
		else if (!board.profile->free_play_text.free_play) {
			static bool said = false;
			if (!said) { said = true; fprintf(stderr, "the PC way: this game's FREE PLAY notices were never looked for, so it says FREE PLAY on its own screens\n"); }
		} else if (board.hide_free_play_text() != 2)
			fprintf(stderr, "not the data known: the FREE PLAY notices stay\n");
		// Play as Dural's patches (her portrait, the dojo's model checked: the arcade froze there with her), for it only
		const bool dural = cfg.dural && board.profile->dural && !nvram_away;
		if (dural && board.set_dural(true, true) == 0) fprintf(stderr, "not the program known: no Dural on the select\n");   // (offline: her boss stages varied too)
		if (!dural) board.set_dural(false);
		game.dural_players = dural && board.dural_on() ? 3 : 0;
		game.program_changed();
	};
	auto boot = [&] {
		// (Arcade settings > Debug mode: never on in the boot's frames. It was on before a restart that turned it off,
		// and the boot ran with it: its bit set in the new RAM and switch 7 read, the game's debug text then shown until
		// a game began. The main loop turns it on again, offline, from the first frame after.)
		board.debug_mode = false;
		apply_play_style();
		game.reset();
		// The PC way plays free: the arcade's coin setting is kept (settings.ini's arcade_coins) before FREE PLAY
		// replaces it, and the arcade way gives it back (as VF1's and VF2's). A board that has never run writes its
		// settings in its first frames, so those run first. FREE PLAY the player chose in the test menu, with none
		// kept, stays.
		// (a game whose coin settings this port doesn't know has nothing to look for here, and its board is left
		// where it is rather than run 300 frames for nothing)
		if (play_style_known)
			for (int i = 0; i < 300 && board.coin_setting() < 0; i++) board.run_frame();
		if (const int coin = board.coin_setting(); coin >= 0) {
			int keep = cfg.arcade_coin;
			if (g_pc_mode) {
				if (coin != m3::Model3::COIN_FREE_PLAY) keep = coin;
				else if (keep == -2) keep = -1;
				board.set_coin_setting(m3::Model3::COIN_FREE_PLAY);
			} else {
				if (coin == m3::Model3::COIN_FREE_PLAY && keep >= 0) board.set_coin_setting(keep);
				keep = -1;
			}
			if (keep != cfg.arcade_coin) { cfg.arcade_coin = keep; cfg_dirty = true; }
			if (g_pc_mode && !board.free_play()) fprintf(stderr, "the PC way: couldn't set FREE PLAY in the game's settings (coin setting %d)\n", board.coin_setting());
			game.reset();
		} else if (!play_style_known && g_pc_mode) {
			static bool said = false;
			if (!said) { said = true; fprintf(stderr, "the PC way: where this game keeps its coin settings isn't known, so it takes coins as the arcade does\n"); }
		}
		game_frame = 0;
		if (!skip_boot()) return;
		const auto t0 = std::chrono::steady_clock::now();
		game.tiles_on = false;
		// up to the SEGA logo: its first frame + 12 (Revision D's Japan's 948 + 12, boot_frames), wherever the Country
		// setting's notices put it (profile.h's sega_logo; at most twice boot_frames); boot_frames if it isn't known
		const uint32_t logo = board.profile->sega_logo;
		uint64_t until = logo ? BOOT_FRAMES * 2 : BOOT_FRAMES;
		bool logo_seen = false;
		// WHY A BOOT RUNS ON THE INTERPRETER, SAID WHILE IT DOES.
		//
		// ONE compiled word RAM no longer agrees with turns the WHOLE recompiler off -- ppc_rec.h's enabled(),
		// which is `built && mismatched == 0` -- and Fighting Vipers 2's program is a GZIP ITS OWN BOOT STUB
		// INFLATES INTO RAM, so every word of it is written while this loop runs.
		//
		// Measured on Frederic's machine, the same 960 frames of boot:
		//
		//   Virtua Fighter 3     1.75 s     67,560,120 instructions through the interpreter
		//   Fighting Vipers 2   17.01 s  2,726,246,690           "            "       "
		//
		// Forty times the interpreted instructions, ten times the wait, and it is the port's doing and not the
		// board's -- the same emulation does Virtua Fighter 3's boot at nine times real time. The rebuild that
		// settles the mismatch is held back until the boot is OVER (rebuilt_after_boot, just below), and the
		// question this answers is whether it could be done the moment the program stops moving instead, which
		// would make this loop about as short as Virtua Fighter 3's. The port's own log said as much after the
		// boot without anyone reading it that way: "6 words the game had patched".
		//
		// So: the count at the first frame, the frames where it lets go and takes hold again (at most eight, or
		// the inflate alone would write a line a word), how many frames of the boot ran on native code, and
		// what still differs at the end and where. A counter read a frame and a dozen lines in all, which is
		// why it stays in rather than being taken out once read: a boot that is slow again later is exactly the
		// thing nobody can diagnose after the fact. Frederic's of the 2026-11-15.
		size_t mm_was = game.recompiled ? game.rec.mismatch_count() : 0;
		uint64_t native_frames = 0;
		int flips_said = 0;
		// AND THE REBUILD THAT TURNS THE NATIVE CODE BACK ON, which used to wait for the LAST frame of the boot.
		//
		// What the lines above measured, on Frederic's machine: the inflate finishes at frame 65 and the native
		// code comes on; at frame 80 the game writes THREE words -- 001000, 001100 and 001200, which are the
		// PowerPC 603e's three TLB-miss vectors (instruction, data load, data store) -- and one word is enough
		// to turn the whole recompiler off. IT NEVER CAME BACK: 15 of 960 frames ran on native code and the
		// other 945 were interpreted. Three words were costing fifteen seconds of every start, and the rebuild
		// that settles them in 100 ms was sitting eight hundred frames away.
		//
		// So it is done here. NOT at the first mismatch: a game may write a handful of words over a few frames,
		// and rebuilding into the middle of that would only mismatch again. It waits for the count to HOLD
		// STILL -- unchanged for REBUILD_STEADY frames -- and only after the program has been whole at least
		// once (settled), because until the inflate is done every word differs and there is nothing to build
		// from. At most REBUILD_MOST of them, so a program that patches itself all through its boot pays a
		// bounded number of rebuilds rather than one per steady window.
		//
		// The frames are the boot's own, which run as fast as the machine goes, so REBUILD_STEADY is not half a
		// second of anyone's time -- at the interpreted rate it is about half of one.
		constexpr uint64_t REBUILD_STEADY = 30;
		constexpr int REBUILD_MOST = 4;
		bool settled = false;        // the program has been whole once: there is something to rebuild from
		size_t steady_at = 0;        // the mismatch count as it was
		uint64_t steady_since = 0;   // and the frame it took that value
		int rebuilt_in_boot = 0;
		auto mismatch_where = [&] {
			std::string at;
			for (uint32_t a : game.rec.mismatch_addresses(8)) {
				char b[16];
				snprintf(b, sizeof b, " %06X", a);
				at += b;
			}
			return at;
		};
		fprintf(stderr, "the boot's native code: %s at the first frame, %zu compiled words differ from RAM%s\n",
		        game.recompiled ? (game.rec.enabled() ? "ON" : "off") : "never built", mm_was,
		        game.recompiled ? mismatch_where().c_str() : "");
		while (game_frame < until) {
			game.run_frame(false, false);
			game.audio.clear();
			game_frame++;
			if (game.recompiled) {
				const size_t mm = game.rec.mismatch_count();
				if (game.rec.enabled()) native_frames++;
				if ((mm == 0) != (mm_was == 0) && flips_said < 8) {
					flips_said++;
					fprintf(stderr, "the boot's native code: %s at frame %llu (%zu words differ%s)\n",
					        mm == 0 ? "ON" : "off again", (unsigned long long)game_frame, mm,
					        mismatch_where().c_str());
				}
				mm_was = mm;
				if (mm == 0) {
					settled = true;
				} else if (settled && rebuilt_in_boot < REBUILD_MOST) {
					if (mm != steady_at) {
						steady_at = mm;
						steady_since = game_frame;
					} else if (game_frame - steady_since >= REBUILD_STEADY) {
						rebuilt_in_boot++;
						char when[64];
						snprintf(when, sizeof when, "at frame %llu of the boot", (unsigned long long)game_frame);
						game.rebuild_from_ram_if_stale(when);
						steady_at = 0;       // (settled it: nothing differs. Didn't: counted again from here)
						steady_since = game_frame;
					}
				}
			}
			// the loading screen stays up and stays answering: this loop is most of the wait
			if (game_frame % 60 == 0) { splash(); if (quit_while_loading) return; }
			if (logo && !logo_seen && board.ram[logo ^ 3] == 16) { logo_seen = true; until = game_frame + 12; }
		}
		if (game.recompiled)
			fprintf(stderr, "the boot's native code: %llu of %llu frames ran on it, %zu words differ at the end%s\n",
			        (unsigned long long)native_frames, (unsigned long long)game_frame,
			        game.rec.mismatch_count(), mismatch_where().c_str());
		game.tiles_on = true;
		if (!scripted) vf3net::set_versus_count(board, vf3net::random_versus_count());   // (the profile's versus_count: the first match between two players' stage)
		else if (const char *vc = getenv("VF3_VERSUS_COUNT")) vf3net::set_versus_count(board, uint32_t(atoi(vc)));   // (tests: that stage)
		if (!scripted) vf3net::set_random_seed(board, std::random_device{}());   // (the CPU's opponents and their order: not the same every time)
		else if (const char *rs = getenv("VF3_SEED")) vf3net::set_random_seed(board, uint32_t(strtoul(rs, nullptr, 0)));   // (tests: that seed)
		game.hold_roster();   // (the hidden fighters, before the rebuild that makes the code from the patch)
		game.rebuilt_after_boot = true;
		game.rebuild_from_ram_if_stale();
		fprintf(stderr, "boot: %llu frames in %.2f s, unseen\n", (unsigned long long)game_frame,
				std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
	};
	boot();
	if (quit_while_loading) {
		fprintf(stderr, "closed while it was loading: nothing was started\n");
		return 0;
	}

	// The 3D on the GPU (Display > 3D renderer: Auto or GPU, or VF3_3D=cpu|gpu|auto): SDL's "gpu" renderer
	// (Vulkan, Direct3D 12 or Metal), whose device the 3D shares, its pictures the renderer's textures. Else, or if
	// it can't start here, SDL's usual one and the CPU's 3D.
	enum { R3D_CPU, R3D_GPU, R3D_AUTO };
	static const char *R3D_NAMES[] = { "CPU", "GPU", "Auto" };
	int r3d_mode = cfg.renderer3d;
	// Why the 3D is on the CPU when the setting isn't CPU: said on screen, not only in the log (a player whose GPU
	// couldn't be used just saw a slow game). cpu_why_new: not said yet.
	// (its words, tr: why, what to do, and the scale cut for the run said with it: cpu_notice)
	std::string cpu_why;          // (why, in English: empty none said)
	tr::line cpu_why_line, cpu_todo;
	bool cpu_why_new = false, cpu_why_cut = false;
	// (why: what happened, in a player's words; then what to do. None with a renderer chosen by hand, SDL_RENDER_DRIVER)
#ifdef __APPLE__
	static const tr::text UPDATE = tr::CPU_TODO_UPDATE_MAC;
#else
	static const tr::text UPDATE = tr::CPU_TODO_UPDATE;
#endif
	// (Auto, not GPU: any choice there clears what was remembered, and the GPU chosen by hand is checked more loosely,
	// a GPU drawing wrongly kept)
	static const tr::text RETRY = tr::CPU_TODO_RETRY;
	bool gpu_crashed = false;   // (the last start closed while starting the GPU: the menu's row says so until a choice there)
	bool gpu_rearmed = false;   // (a choice there since: the GPU tried from the next start)
	auto on_cpu_because = [&](tr::text why, tr::text what_to_do) {
		if (cpu_why.empty() && !getenv("SDL_RENDER_DRIVER")) { cpu_why_line = why; cpu_todo = what_to_do; cpu_why = cpu_why_line.en(); cpu_why_new = true; }
	};
	auto cpu_notice = [&] { return tr::line(cpu_why_cut ? tr::CPU_NOTICE_CUT : tr::CPU_NOTICE, { { "why", cpu_why_line }, { "todo", cpu_todo } }); };
	if (const char *e = getenv("VF3_3D")) r3d_mode = !strcmp(e, "gpu") ? R3D_GPU : !strcmp(e, "auto") ? R3D_AUTO : R3D_CPU;
	// THE SURFACE IS GIVEN BACK before the renderer takes the window: the two cannot both own it.
	if (splash_art) { SDL_DestroyWindowSurface(win); SDL_DestroySurface(splash_art); splash_art = nullptr; }
	SDL_Renderer *ren = nullptr;
	auto failed_before = [&](const char *d) { return (" " + cfg.gpu3d_failed + " ").find(std::string(" ") + d + " ") != std::string::npos; };
	// (the GPU start's marker kept through the first 15 s of play, its shaders, first pictures and checks too, a driver
	// that closes the game there caught as well as one in its start; taken away then, or on quitting)
	std::string marker_live;
	uint64_t marker_until = 0;
	auto marker_done = [&](bool now) {
		if (marker_live.empty() || (!now && SDL_GetTicks() < marker_until)) return;
		SDL_RemovePath(marker_live.c_str());
		marker_live.clear();
	};
	if (r3d_mode != R3D_CPU && !getenv("SDL_RENDER_DRIVER")) {
		// (as VF2's: a marker left while the renderer starts, there next time if it crashed then, so SDL's usual
		// renderer and the CPU's 3D, said so; deleting gpu-start.crashed tries again. CRT Emudriver, the modified
		// AMD driver arcade cabinets use, crashes there: not tried at all.)
		const std::string marker = data + "/gpu-start.crashed";
		const bool known_bad = sysinfo::gpu_names().find("CRT Emudriver") != std::string::npos;
		// (the marker holds the build that left it: another build's, a driver or a fix since, the GPU tried again)
		std::string marker_build;
		bool marker_there = false;
		if (SDL_GetPathInfo(marker.c_str(), nullptr)) {
			marker_there = true;
			size_t n = 0;
			if (void *d = SDL_LoadFile(marker.c_str(), &n)) { marker_build.assign(static_cast<const char *>(d), n); SDL_free(d); }
		}
		bool crashed = known_bad || (marker_there && marker_build == settings::BUILD);
#ifdef _WIN32
		// (Windows: the driver that start was on passed over for this build and the other tried now, not the CPU: a
		// Vulkan driver that closes the game goes to Direct3D 12 by itself, and the other way round. Both: the CPU.)
		if (crashed && !known_bad && !getenv("SDL_GPU_DRIVER")) {
			const std::string cards = sysinfo::gpu_names();
			const bool any_card = !cards.empty() && cards.find("Microsoft Basic Render") == std::string::npos;
			const bool was_vk = (failed_before("direct3d12") || (any_card && cfg.graphics == 0)) && !failed_before("vulkan");
			const char *drv = was_vk ? "vulkan" : "direct3d12", *other = was_vk ? "direct3d12" : "vulkan";
			if (!failed_before(other)) {
				fprintf(stderr, "SDL's gpu renderer: the last start closed while starting it on %s: %s this start\n", drv, other);
				if (!failed_before(drv)) cfg.gpu3d_failed += (cfg.gpu3d_failed.empty() ? "" : " ") + std::string(drv);
				cfg.save(settings_path);   // (now: should the other close the game too, the next start knows both did)
				crashed = false;
				marker_there = false;   // (said)
			}
		}
#endif
		if (known_bad) { fprintf(stderr, "SDL's gpu renderer: not tried with CRT Emudriver (its start crashes there): SDL's usual renderer, the CPU's 3D\n"); on_cpu_because(tr::CPU_WHY_EMUDRIVER, tr::CPU_TODO_CHOOSE_CPU); }
		else if (crashed) {
			fprintf(stderr, "SDL's gpu renderer: the last start closed while starting it (%s): SDL's usual renderer, the CPU's 3D (a new build tries it again)\n", marker.c_str());
			on_cpu_because(tr::CPU_WHY_CLOSED, RETRY);
			gpu_crashed = true;
		}
		else if (marker_there) fprintf(stderr, "SDL's gpu renderer: %s closed while starting it: this build tries it again\n", marker_build.empty() ? "an older build" : marker_build.c_str());
		if (!crashed) {
			write_marker(marker, settings::BUILD);   // (flushed to the disk: a crash that takes the machine down keeps it)
			// (a driver whose 3D failed its check here before is passed over: Direct3D 12's for Vulkan, SDL's other on
			// Windows: some older cards draw nothing on one and are fine on the other. SDL_GPU_DRIVER chooses over this.)
			// (as VF1's and VF2's: Vulkan first on Windows for every card, Direct3D 12 if Vulkan won't start or draws no
			// 3D, remembered. A Radeon's first (vf2-recomp #19: an RX 9070 on Direct3D 12 took ~29 ms a picture, 30 a
			// second at any scale), then NVIDIA's too: vf2-recomp #21 and #22 (an RTX 3060: ~100 ms a 3D picture on
			// Direct3D 12, 57 a second on Vulkan), vf1-recomp #28 (17 ms a 2D layer's upload), #29 and #16. The player's
			// Display > Graphics driver: Direct3D 12 first instead.)
#ifdef _WIN32
			const std::string cards = sysinfo::gpu_names();   // (the hardware's: software adapters left out)
			const bool any_card = !cards.empty() && cards.find("Microsoft Basic Render") == std::string::npos;
#else
			const bool any_card = false;
#endif
			const bool vk_first = any_card && cfg.graphics == 0 && !failed_before("vulkan") && !getenv("SDL_GPU_DRIVER");
			const bool try_vulkan = (failed_before("direct3d12") || vk_first) && !failed_before("vulkan") && !getenv("SDL_GPU_DRIVER");
			if (try_vulkan) {
				fprintf(stderr, "SDL's gpu renderer: Vulkan (%s)\n", failed_before("direct3d12") ? "the 3D failed on Direct3D 12 here before" : "Windows, first");
				SDL_SetHint(SDL_HINT_GPU_DRIVER, "vulkan");
			}
			ren = SDL_CreateRenderer(win, "gpu");
			if (!ren && try_vulkan) {   // (no Vulkan here: Direct3D 12 again)
				fprintf(stderr, "SDL's gpu renderer: Vulkan won't start (%s): Direct3D 12\n", SDL_GetError());
				cfg.gpu3d_failed += " vulkan";
				cfg_dirty = true;
				SDL_ResetHint(SDL_HINT_GPU_DRIVER);
				ren = SDL_CreateRenderer(win, "gpu");
			}
			// A first look, before anything is drawn (as VF2's: vf2-recomp #3, a GTX 970 drew no 3D on Direct3D 12 and
			// was fine on Vulkan): a made-up scene, one white quad over the screen, on the renderer's device and on the
			// CPU; the GPU's empty where the CPU's is drawn, the renderer made again on Vulkan at once, not from the next
			// start. Only that case: the full check, pixel for pixel, comes later on the game's own scene. 1 drawn, 0
			// empty, -1 not looked at. (VF3_GPU3D_NO_PROBE: not done; VF3_GPU3D_PROBE_ANY: on any driver, for tests.)
			auto draws_3d = [&](SDL_Renderer *r) -> int {
				SDL_GPUDevice *gd = r ? SDL_GetGPURendererDevice(r) : nullptr;
				if (!gd) return -1;
				R3dGpu dev;
				if (!dev.init(gd)) return -1;
				video::Scene sc;
				video::Viewport v;
				v.full_screen = true;
				v.left = -1; v.right = 1; v.bottom = -0.75f; v.top = 0.75f; v.cota = 1;
				video::Mesh m;
				const float q[6][2] = { { -20, -20 }, { 20, -20 }, { 20, 20 }, { -20, -20 }, { 20, 20 }, { -20, 20 } };
				for (auto &p : q) {
					video::Vertex x = {};
					x.pos[0] = p[0]; x.pos[1] = p[1]; x.pos[2] = -10;
					x.normal[2] = x.face_normal[2] = 1;
					x.colour[0] = x.colour[1] = x.colour[2] = x.colour[3] = 255;
					m.verts.push_back(x);
				}
				video::Model md;
				md.meshes = std::make_shared<std::vector<video::Mesh>>(1, m);
				md.matrix = video::Mat4::identity();
				v.models.push_back(md);
				sc.viewports.push_back(v);
				video::Raster cpu;
				cpu.resize(video::W, video::H);
				cpu.prepare(sc);
				if (!dev.render(sc, cpu, board)) return 0;
				std::vector<uint32_t> gp;
				if (!dev.read_output(gp)) return -1;
				cpu.render(sc, board.tex_ram.data());
				std::vector<uint32_t> cp(size_t(cpu.width()) * cpu.height());
				cpu.to_premultiplied(reinterpret_cast<uint8_t *>(cp.data()), size_t(cpu.width()) * 4);
				if (gp.size() != cp.size()) return -1;
				long long cpu_drawn = 0, gpu_drawn = 0;
				for (size_t i = 0; i < cp.size(); i++) { cpu_drawn += (cp[i] & 0xFFFFFF) != 0; gpu_drawn += (gp[i] & 0xFFFFFF) != 0; }
				const long long px = (long long)cp.size();
				if (getenv("VF3_GPU3D_PROBE_ANY")) fprintf(stderr, "SDL's gpu renderer: the probe: %lld of %lld pixels drawn on the CPU, %lld on the GPU\n", cpu_drawn, px, gpu_drawn);
				return cpu_drawn > px / 2 && gpu_drawn < px / 100 ? 0 : 1;
			};
			if (ren && !getenv("SDL_GPU_DRIVER") && !getenv("VF3_GPU3D_NO_PROBE") && !(failed_before("direct3d12") && failed_before("vulkan"))) {
				SDL_GPUDevice *gd = SDL_GetGPURendererDevice(ren);
				const char *drv = gd ? SDL_GetGPUDeviceDriver(gd) : nullptr;
				if (drv && !strcmp(drv, "vulkan") && vk_first && !failed_before("direct3d12") && draws_3d(ren) == 0) {
					// (Vulkan chosen first draws nothing: Direct3D 12, as before)
					fprintf(stderr, "SDL's gpu renderer: Vulkan draws no 3D here: Direct3D 12 instead\n");
					cfg.gpu3d_failed += (cfg.gpu3d_failed.empty() ? "" : " ") + std::string("vulkan");
					cfg_dirty = true;
					SDL_DestroyRenderer(ren);
					SDL_ResetHint(SDL_HINT_GPU_DRIVER);
					ren = SDL_CreateRenderer(win, "gpu");
				} else if (drv && (!strcmp(drv, "direct3d12") || getenv("VF3_GPU3D_PROBE_ANY")) && draws_3d(ren) == 0 && !strcmp(drv, "direct3d12")) {
					fprintf(stderr, "SDL's gpu renderer: Direct3D 12 draws no 3D here: Vulkan instead\n");
					if (!failed_before("direct3d12")) { cfg.gpu3d_failed += (cfg.gpu3d_failed.empty() ? "" : " ") + std::string("direct3d12"); cfg_dirty = true; }
					SDL_DestroyRenderer(ren);
					SDL_SetHint(SDL_HINT_GPU_DRIVER, "vulkan");
					ren = SDL_CreateRenderer(win, "gpu");
					const int vk = ren ? draws_3d(ren) : -1;
					if (!ren || vk == 0) {   // (no Vulkan, or no 3D on it either: Direct3D 12 for the 2D, the 3D on the CPU)
						fprintf(stderr, "SDL's gpu renderer: Vulkan %s: Direct3D 12, the 3D on the CPU\n", ren ? "draws no 3D either" : "won't start");
						if (ren) SDL_DestroyRenderer(ren);
						if (!failed_before("vulkan")) { cfg.gpu3d_failed += " vulkan"; cfg_dirty = true; }
						SDL_ResetHint(SDL_HINT_GPU_DRIVER);
						ren = SDL_CreateRenderer(win, "gpu");
					} else fprintf(stderr, "SDL's gpu renderer: Vulkan draws the 3D here\n");
				}
			}
			marker_live = marker; marker_until = SDL_GetTicks() + 15000;
			if (!ren) { fprintf(stderr, "SDL's gpu renderer: %s (SDL's usual renderer, the CPU's 3D)\n", SDL_GetError()); on_cpu_because(tr::CPU_WHY_RENDERER, UPDATE); }
		}
	}
	if (!ren) ren = SDL_CreateRenderer(win, nullptr);
	if (!ren) return fail(tr::line(tr::FAIL_GRAPHICS, { { "why", SDL_GetError() } }));
	// (Display > V-Sync: SDL sets it for whichever renderer this is, its gpu renderer's Vulkan, Direct3D 12 or Metal
	// swapchain, or Direct3D 11, OpenGL, Metal, the software one; a renderer without it says so)
	if (!SDL_SetRenderVSync(ren, cfg.vsync ? 1 : 0)) fprintf(stderr, "vsync %s: not taken (%s)\n", cfg.vsync ? "on" : "off", SDL_GetError());
	fprintf(stderr, "renderer: %s\n", SDL_GetRendererName(ren));

	// ---- the picture ----
	// Display > Window size (issue #20): while the window is the size it set (in a window, not resized since), a wider
	// shape's picture fills it exactly (its width the shape's rounded to even pixels)
	bool exact_px = false;
	// The picture's shape: the chosen one, or the window's (fit: between 4:3 and 80:9, five 16:9 screens side by side: a
	// safety limit for absurd shapes, a little past three 4K screens' 48:9, whose window, its frame or taskbar taking a few
	// lines, is wider than 48:9 itself)
	auto window_aspect = [&] {
		int w = 0, h = 0;
		SDL_GetWindowSizeInPixels(win, &w, &h);
		return h > 0 ? std::clamp(float(w) / float(h), 4.0f / 3.0f, 80.0f / 9.0f) : 16.0f / 9.0f;
	};
	// (a wider shape's window made by Window size: the window's own, its width the shape's rounded to even pixels, so
	// the picture fills its 384 x k lines exactly)
	auto picture_aspect = [&] { return ASPECTS[aspect_i] > 0 && !exact_px ? ASPECTS[aspect_i] : window_aspect(); };
	int scale = cfg.scale;       // in use (the governor may lower it for this run)
	if (!scale) {
		int pw = 0, ph = 0;
		SDL_GetWindowSizeInPixels(win, &pw, &ph);
		if (cfg.fullscreen)
			if (const SDL_DisplayMode *dm = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay())) {
				pw = int(dm->w * dm->pixel_density); ph = int(dm->h * dm->pixel_density);
			}
		const int cores = int(std::thread::hardware_concurrency());
		const int most = cores >= 8 ? 4 : cores >= 6 ? 3 : 2;   // (the first start's: 5x and 6x only when chosen)
		scale = std::clamp(int(std::ceil(ph / 384.0 - 0.1)), 2, most);   // (at least 2x, as VF1's and VF2's)
	}
	const int auto_scale = scale;   // the player's scale while settings.ini has none (0: worked out above)
	auto chosen_scale = [&] { return cfg.scale ? cfg.scale : auto_scale; };
	static video::Raster raster;
	// ---- the 3D on the GPU ----
	static R3dGpu gpu3d;
	struct { bool on = false, failed = false, checked = false; int misses = 0; uint64_t check_from = 0; SDL_Texture *tex = nullptr; int w = 0, h = 0, k = 1; double cpu_ms = 0, gpu_ms = 0; } g3;
	if (r3d_mode != R3D_CPU) {
		const char *rn = SDL_GetRendererName(ren);
		SDL_GPUDevice *gd = rn && !strcmp(rn, "gpu") ? SDL_GetGPURendererDevice(ren) : nullptr;
		// (a driver that failed here before is checked again, as VF1's and VF2's: a failure only sets Windows' order of
		// drivers, every start tries the GPU, so a passing problem never keeps it on the CPU)
		if (gd && failed_before(SDL_GetGPUDeviceDriver(gd))) fprintf(stderr, "the 3D on the GPU: failed on %s here before: checked again\n", SDL_GetGPUDeviceDriver(gd));
		if (gd) {
			const char *name = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(gd), SDL_PROP_GPU_DEVICE_NAME_STRING, nullptr);
			fprintf(stderr, "SDL_GPU: %s, %s\n", SDL_GetGPUDeviceDriver(gd), name ? name : "?");
			// (as VF1's: a "GPU" that is itself drawn by the CPU, a machine with no graphics driver, draws the 3D about 5
			// times slower than the CPU's own renderer, so Auto keeps the CPU there; the GPU chosen by hand still uses it)
			std::string lower = name ? name : "";
			for (char &c : lower) c = char(std::tolower((unsigned char)c));
			bool software = false;
			for (const char *k : { "llvmpipe", "lavapipe", "softpipe", "swiftshader", "software" }) software |= lower.find(k) != std::string::npos;
			const auto t0 = std::chrono::steady_clock::now();
			if (software && r3d_mode == R3D_AUTO)
				{ fprintf(stderr, "the 3D on the GPU: %s draws on the CPU, so Auto uses the CPU's 3D (faster here)\n", name); on_cpu_because(tr::CPU_WHY_NO_DRIVER, tr::CPU_TODO_INSTALL); }
			else if (gpu3d.init(gd)) {
				g3.on = true;
				fprintf(stderr, "the 3D on the GPU: started in %.0f ms (checked against the CPU's picture before it's trusted)\n",
						std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
			} else {
				g3.failed = true;
				fprintf(stderr, "the 3D on the GPU: %s (the CPU's 3D)\n", gpu3d.error().c_str());
				on_cpu_because(tr::CPU_WHY_3D_START, UPDATE);
			}
		} else { g3.failed = true; fprintf(stderr, "the 3D on the GPU: no GPU renderer here (the CPU's 3D)\n"); on_cpu_because(tr::CPU_WHY_NO_RENDERER, UPDATE); }   // (failed: the row says GPU chosen, on the CPU)
	}
	fprintf(stderr, "the 3D: %s%s\n", R3D_NAMES[r3d_mode], getenv("VF3_3D") ? " (VF3_3D)" : "");
	// remember: the driver kept as failed for the next start (its start-up check, its textures); a picture failing
	// in play (a command buffer refused around a sleep or a GPU reset, once) only for this run: kept, a Steam Deck's
	// one bad moment put the 3D on the CPU at every start after, until the player changed it back
	int gov_aa_cut = 0;   // the governor's: steps below the player's antialiasing (cut before the scale)
	// The 3D gone to the CPU in play: the scale the player chose for the GPU, 3x with 2x antialiasing, was 0.5 pictures
	// a second there (issue #26's device lost). 1x without antialiasing for this run, said with the notice; the
	// settings saved stay the player's (a graphics setting changed puts them back). Drawing only: the game's the same
	std::string cpu_cut_said;
	auto cpu_cut = [&] {
		if (scale <= 1 && std::clamp(cfg.aa - gov_aa_cut, 1, 3) <= 1) return;
		scale = 1;
		gov_aa_cut = cfg.aa - 1;
		cpu_cut_said = " Drawn at 1x without antialiasing for this run, as the CPU can keep up (Display's settings are kept).";
		fprintf(stderr, "the 3D on the CPU: drawn at 1x without antialiasing for this run (the settings kept)\n");
	};
	auto g3_fail_why = [&](const std::string &why, bool remember) {
		fprintf(stderr, "the 3D on the GPU: %s: on the CPU from now on%s\n", why.c_str(), remember ? "" : " (this run)");
		g3.on = false;
		g3.failed = true;
		// (its start's check or its textures: kept for this build, the menu tries again; a failure in play, a sleep or a
		// GPU reset: for this run only)
		if (!remember) { on_cpu_because(tr::CPU_WHY_STOPPED, tr::CPU_TODO_NEXT_START); return; }
		// the driver it failed on, kept: the next start tries SDL's other (Direct3D 12, then Vulkan)
		bool other_next = false;   // (Windows: the other driver not tried yet, so the next start tries it by itself)
		const char *rn = SDL_GetRendererName(ren);
		if (SDL_GPUDevice *gd = rn && !strcmp(rn, "gpu") ? SDL_GetGPURendererDevice(ren) : nullptr)
			if (const char *drv = SDL_GetGPUDeviceDriver(gd); drv && !failed_before(drv)) {
				cfg.gpu3d_failed += (cfg.gpu3d_failed.empty() ? "" : " ") + std::string(drv);
				cfg_dirty = true;
				if (!strcmp(drv, "direct3d12") && !failed_before("vulkan")) fprintf(stderr, "the 3D on the GPU: the next start tries Vulkan\n");
#ifdef _WIN32
				const char *other = !strcmp(drv, "vulkan") ? "direct3d12" : !strcmp(drv, "direct3d12") ? "vulkan" : nullptr;
				other_next = other && !failed_before(other) && !getenv("SDL_GPU_DRIVER");
#endif
			}
		on_cpu_because(why.find("aren't the CPU's") != std::string::npos ? tr::CPU_WHY_WRONG : tr::CPU_WHY_FAILED,
		               other_next ? tr::CPU_TODO_OTHER_DRIVER : UPDATE);
	};
	auto g3_fail = [&](const std::string &why, bool remember = true) {
		cpu_cut();
		g3_fail_why(why, remember);
		if (cpu_why_new && !cpu_cut_said.empty()) cpu_why_cut = true;   // (with the notice)
	};

	static video::Scene between;
	// The free camera (free_cam.h; Display > Free camera, F4, a pad's View + R3)
	freecam::Cam fc;
	bool fc_drawn = false;                  // (the picture on show is the free camera's)
	uint32_t fc_sky_colour = 0xFF000000u;   // the stage's sky's colour (the layer's top line, averaged): past what the layer holds
	// Its sky: the stage's whole backdrop from the game's map (TileGen::panorama), a texture made again when the
	// picture is; fc_base: the sky's move without the free camera's turn (the lead, smooth motion's in-between)
	SDL_Texture *tex_pano = nullptr;
	int pano_w = 0, pano_h = 0;
	uint64_t pano_version = 0;
	bool pano_shown = false;
	float fc_base_x = 0, fc_base_y = 0;
	// (tests: the hooks' clock, game frames and then a tick a pass while the game is stopped; the path flown,
	// VF3_TEST_FREECAM_PATH, at the clock of the picture being drawn)
	uint64_t fc_stopped_passes = 0;
	double fc_path_clock = 0;
	freecam::Path fc_path;
	if (const char *pf = getenv("VF3_TEST_FREECAM_PATH")) {
		if (!fc_path.load(pf)) fprintf(stderr, "(test) the free camera's path: %s\n", fc_path.error.c_str());
		else {
			fprintf(stderr, "(test) the free camera's path: %zu keys, %zu orbits, %zu events\n", fc_path.keys.size(), fc_path.orbits.size(), fc_path.events.size());
			fc.pilot = [&](freecam::Cam &c, const video::Scene &sc, const video::Mat4 &g) { fc_path.fly(c, sc, g, fc_path_clock); };
		}
	}
	SDL_Texture *tex3d = nullptr, *tex_below = nullptr, *tex_above = nullptr;
	bool g3_shown = false;   // the picture on show is the GPU's
	// ---- FIGHTING VIPERS 2'S HUD IN A WIDE PICTURE (Display > Picture > Widescreen HUD) ----
	//
	// The game draws its 2D for a 4:3 screen, so in a wider picture the life bars and the names stay huddled
	// in the middle while the fight fills the window. In a fight, then, the HUD's two bands are drawn in three
	// slices each: the outer two pushed out to the window's edges and the middle -- the timer's field -- left
	// exactly where it is. Everything else is one blit, as it always was.
	//
	// Carried from this port's console way, where every placement below was photographed and corrected one at
	// a time. The two cuts, in the layer's own columns (0 and 0 means "do not move"), and what each of the
	// three pieces ACTUALLY covers -- its first and last column with something on it. The cut is a gap and the
	// ink is not in the middle of it, so a block placed by its slice would not be placed by what is seen.
	struct HudCut {
		int left = 0, right = 0;
		int l0 = -1, l1 = -1, c0 = -1, c1 = -1, r0 = -1, r1 = -1;
	};
	HudCut hud_top, hud_foot;
	// THE ROUND'S ANNOUNCEMENT BELONGS TO THE PICTURE, NOT TO THE 4:3 FRAME. Spread to the window's edges, the
	// HUD left ROUND X the size it is on a 4:3 screen, sitting in the middle of a picture half as wide again.
	// So it is drawn across the picture the player is looking at, at the picture's own scale, on its own
	// middle. Only in the states that announce a round (GAME's 4 to 10), which is where that art lives.
	bool hud_wide_mid = false;
	// AND THE SAME FOR THE FOOT WHEN THE MATCH IS THE BONUS STAGE, where BONUS STAGE takes the place of
	// STAGE n: it is an announcement and not a block hanging off an edge, so it grows about its middle rather
	// than being cut in three. The game says when it is the bonus stage in a byte of its own.
	bool hud_wide_foot = false;
	// HOW DEEP THE TOP BAND GOES, and it is measured, not rounded. At 100 it cut a drawing in half: under the
	// right-hand bar there is a mark that comes and goes during a fight, and an audit of a fight has it at rows
	// 93..108. 120 takes the whole of it and still stops well short of the ROUND X announcement, which the same
	// audit puts at rows 125..254.
	static constexpr int HUD_TOP_ROWS = 120;      // the band the bars, the names and that mark live in
	static constexpr int HUD_FOOT_ROWS = 60;      // the band the stage and the time live in
	// How near an edge a block has to begin to count as hanging off it. Twenty-four columns, about a twentieth
	// of the picture, and the number is measured: the player icons begin at column 0, but the foot's STAGE 1
	// begins at 16 and its time ends at 476, so at eight the foot never moved at all.
	static constexpr int HUD_EDGE = 24;
	// THE TIMER'S FIELD, measured and FIXED. The cut cannot be a gap looked for in the picture frame by frame:
	// the timer's own two digits have a gap between them exactly as wide as the gaps that frame the field, so
	// at "0 1" the cut fell BETWEEN THE DIGITS and the clock read as two numbers on opposite sides of the
	// screen. What tells them apart is that the field does not move: over ninety frames of a fight the band
	// reads 0..28, 35..216, 222..269, 275..456, 463..491 and the middle run never budges, whatever the clock
	// says. So the field is written down once -- the two gaps 217..221 and 270..274 are the cuts -- and what
	// the timer draws inside it is no longer anyone's business.
	static constexpr int HUD_MID_L = 217, HUD_MID_R = 275;
	uint32_t side_colour[2] = { 0xFF000000u, 0xFF000000u };   // widescreen's bars beside the 2D (left, right)
	bool sky_wide = false;
	float bg_shift_x = 0, bg_shift_y = 0;   // the layers below the 3D moved back towards the frame before (draw_below)
	// the layers below the 3D across the picture's width (VF3_WIDE_SKY=0: never)
	const bool wide_sky = !getenv("VF3_WIDE_SKY") || atoi(getenv("VF3_WIDE_SKY")) != 0;
	// Widescreen's sides where the 2D over the 3D is opaque at the 4:3 edge (a close-up's frame, the title): that
	// layer's edge carried on across the side, over the 3D (the game draws its stage behind such screens, hidden in
	// 4:3); runs of rows of one colour
	struct SideRun { int y0, y1; uint32_t c; };
	std::vector<SideRun> side_cover[2];
	// what the pictures cost, for the log: a line every 10 s (2 s with VF3_PACE_LOG)
	struct { uint64_t t0 = 0; int pictures = 0, frames = 0; double draw_ms = 0, emu_ms = 0, upload_ms = 0, gpu_ms = 0, stopped_s = 0; int slow[4] = {}; double slow_work_ms = 0, prep_ms = 0, g3_wall_ms = 0, interp_ms = 0; } pace;   // (slow: passes over 1.5 refreshes, by what they ran: nothing but a picture, a frame's first half, its second, a whole frame)
	uint64_t between_n = 0, cut_n = 0;   // smooth motion's pictures between frames, and those shown as the frame (a cut)
	int tex_w = 0, tex_h = 0;
	auto make_2d = [&](SDL_Texture *&t, int w, int h = video::H) {
		t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, w, h);
		SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
		SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
	};
	make_2d(tex_below, video::WW, video::HT);
	SDL_SetTextureScaleMode(tex_below, cfg.smooth_bg ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
	video::Raster::arcade_lod = !cfg.sharp_textures;
	make_2d(tex_above, video::W);
	// A picture into a streaming texture: on Direct3D 11 into the texture itself, mapped (d3d11_map.h: SDL's
	// lock and update would make a new staging texture each time), else locked; write(pixels, pitch)
	auto send = [&](SDL_Texture *t, auto &&write) {
		void *p = nullptr;
		int pitch = 0;
		if (d3d11_map(t, &p, &pitch)) { write(static_cast<uint8_t *>(p), size_t(pitch)); d3d11_unmap(t); }
		else if (SDL_LockTexture(t, nullptr, &p, &pitch)) { write(static_cast<uint8_t *>(p), size_t(pitch)); SDL_UnlockTexture(t); }
	};
	auto send_2d = [&](SDL_Texture *t, const std::vector<uint32_t> &src, int w, int h = video::H) {
		send(t, [&](uint8_t *p, size_t pitch) {
			for (int y = 0; y < h; y++) memcpy(p + size_t(y) * pitch, src.data() + size_t(y) * w, size_t(w) * 4);
		});
	};
	// the 3D's size: 384 lines a scale, as wide as the picture's shape
	// antialiasing in use: the player's, less where the picture drawn would be over 8 times the arcade's each way
	auto aa_now = [&] {
		int k = std::clamp(cfg.aa - gov_aa_cut, 1, 3);
		// (and no wider than 16384, a GPU's usual largest texture: past 48:9 at 4x the GPU's 2x would fail and go
		// to the CPU's 3D; 48:9 and narrower never reach it)
		while (k > 1 && (scale * k > 8 || 384.0 * scale * k * picture_aspect() > 16384.5)) k--;
		return k;
	};
	// the picture's size as shown (the 3D's drawn aa_now() times that each way)
	auto size_3d = [&](int &w, int &h, int &gw) {
		h = 384 * scale;
		w = int(std::lround(h * picture_aspect())) & ~1;
		gw = int(std::lround(h * 4.0 / 3.0));
		w = std::max(w, gw);
	};
	auto ensure_3d = [&]() -> bool {
		int w, h, gw;
		size_3d(w, h, gw);
		raster.resize(w * aa_now(), h * aa_now(), gw * aa_now());
		if (tex3d && tex_w == w && tex_h == h) return true;
		if (tex3d) SDL_DestroyTexture(tex3d);
		for (;;) {
			size_3d(w, h, gw);
			tex3d = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, w, h);
			if (tex3d || scale <= 1) break;
			fprintf(stderr, "a %d x %d picture is too large here (%s): trying %dx\n", w, h, SDL_GetError(), scale - 1);
			scale--;
		}
		if (!tex3d) return false;
		raster.resize(w * aa_now(), h * aa_now(), gw * aa_now());
		SDL_SetTextureBlendMode(tex3d, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
		SDL_SetTextureScaleMode(tex3d, SDL_SCALEMODE_LINEAR);
		tex_w = w; tex_h = h;
		return true;
	};
	if (!ensure_3d()) { gpu3d.shutdown(); return fail(tr::line(tr::FAIL_TEXTURE)); }   // (the GPU's objects let go before the renderer)
	// a picture drawn: the 3D (smooth motion: between the last two frames, t from the older) and the 2D layers
	double test_load_ms = 0, test_load_s = 0;
	if (const char *tl = getenv("VF3_TEST_LOAD")) sscanf(tl, "%lf:%lf", &test_load_ms, &test_load_s);
	// the GPU's output, as a texture of the renderer's (made again at a new size)
	auto g3_texture = [&]() -> bool {
		const int k = aa_now(), ow = raster.width() / k, oh = raster.height() / k;
		if (g3.tex && g3.w == ow && g3.h == oh && g3.k == k) return true;
		if (g3.tex) { SDL_DestroyTexture(g3.tex); g3.tex = nullptr; }
		SDL_GPUTexture *gt = gpu3d.output(raster.width(), raster.height(), k);
		if (!gt) { g3_fail(gpu3d.error()); return false; }
		SDL_PropertiesID pr = SDL_CreateProperties();
		SDL_SetNumberProperty(pr, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_ABGR8888);
		SDL_SetNumberProperty(pr, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STATIC);
		SDL_SetNumberProperty(pr, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, ow);
		SDL_SetNumberProperty(pr, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, oh);
		SDL_SetPointerProperty(pr, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, gt);
		g3.tex = SDL_CreateTextureWithProperties(ren, pr);
		SDL_DestroyProperties(pr);
		if (!g3.tex) { g3_fail(std::string("the renderer won't show its pictures: ") + SDL_GetError()); return false; }
		SDL_SetTextureBlendMode(g3.tex, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
		SDL_SetTextureScaleMode(g3.tex, SDL_SCALEMODE_LINEAR);
		g3.w = ow; g3.h = oh; g3.k = k;
		return true;
	};
	// The start's check: the GPU's picture of the game's own scene against the CPU's. Judged by how wrong, not how
	// many (as VF2's): colours off by a little, or edges a hair apart, anywhere, are a driver's rounding (NVIDIA's on
	// Direct3D 12 puts pixels a hair off); only a picture plainly wrong goes to the CPU: over 1% of it with colours off
	// by more than GPU_ROUNDING_COLOUR, or over 5% drawn on one and not the other (a GPU drawing nothing). When the
	// player chose the GPU (not Auto): 10% and 25%. (A driver's rounding is a few pixels: well inside Auto's 1%;
	// looser, a GPU drawing the fighters' textures wrong would pass.)
	constexpr long long GPU_ROUNDING_PX = 64;
	constexpr int GPU_ROUNDING_COLOUR = 8;
	constexpr double GPU_WRONG_COLOUR = 0.01, GPU_WRONG_COVER = 0.05, GPU_WRONG_COLOUR_CHOSEN = 0.10, GPU_WRONG_COVER_CHOSEN = 0.25;
	auto g3_check = [&](const video::Scene &s) -> bool {
		std::vector<uint32_t> gp;
		if (!gpu3d.read_output(gp)) { g3_fail("its picture couldn't be read back"); return false; }
		raster.render(s, game.view.tex.data());
		const int k = aa_now(), cw = raster.width() / k, ch = raster.height() / k;
		std::vector<uint32_t> cp(size_t(cw) * ch);
		raster.to_premultiplied(reinterpret_cast<uint8_t *>(cp.data()), size_t(cw) * 4, k);
		long long n = 0, drawn = 0, cover = 0, big = 0;
		int most = 0;
		for (size_t i = 0; i < cp.size(); i++) {
			if (cp[i] >> 24) drawn++;
			if (cp[i] == gp[i]) continue;
			n++;
			if (((cp[i] >> 24) == 0) != ((gp[i] >> 24) == 0)) { cover++; continue; }
			int d = 0;
			for (int sh = 0; sh < 32; sh += 8) d = std::max(d, std::abs(int((cp[i] >> sh) & 255) - int((gp[i] >> sh) & 255)));
			if (d > GPU_ROUNDING_COLOUR) big++;
			most = std::max(most, d);
		}
		const long long px = (long long)cp.size();
		const bool chosen = r3d_mode == R3D_GPU;
		const long long ok = std::max(GPU_ROUNDING_PX, (long long)(px * (chosen ? GPU_WRONG_COLOUR_CHOSEN : GPU_WRONG_COLOUR)));
		const long long ok_cover = std::max(GPU_ROUNDING_PX, (long long)(px * (chosen ? GPU_WRONG_COVER_CHOSEN : GPU_WRONG_COVER)));
		static int forced_misses = getenv("VF3_GPU_CHECK_MISS") ? atoi(getenv("VF3_GPU_CHECK_MISS")) : 0;   // (tests: checks taken as missed)
		const bool keep = big <= ok && cover <= ok_cover && forced_misses-- <= 0;
		fprintf(stderr, "the 3D on the GPU: its picture (%d x %d, %lld pixels of 3D) against the CPU's: %lld pixels differ (%lld drawn on one only, %lld by more than %d, colours by %d at most; up to %lld and %lld kept): %s\n",
				cw, ch, drawn, n, cover, big, GPU_ROUNDING_COLOUR, most, ok_cover, ok, keep ? "the GPU's" : "the CPU's");
		if (getenv("VF3_GPU_CHECK_DIR")) {
			const std::string d = getenv("VF3_GPU_CHECK_DIR");
			write_png((d + "/gpu.png").c_str(), gp.data(), cw, ch);
			write_png((d + "/cpu.png").c_str(), cp.data(), cw, ch);
		}
		// (a scene can be off by more than rounding where a working GPU draws it: the title's Kage close-up, a few
		// texels filling the screen, its texels' edges a hair apart from the CPU's, 10920 pixels where 10490 kept,
		// an RX 9060 XT's; the demo's order at random since the seed is: it came first. Two more scenes, 5 s apart,
		// before the GPU's let go: a GPU drawing wrongly is wrong in all three)
		if (!keep && ++g3.misses < 3) {
			fprintf(stderr, "the 3D on the GPU: checked again on another scene in 5 s (%d of 3)\n", g3.misses + 1);
			g3.checked = false;
			g3.check_from = game_frame + 300;
			return false;   // (this picture the CPU's)
		}
		if (!keep) { g3_fail("its pictures aren't the CPU's"); return false; }
		return true;
	};
	double picture_fixed_ms = 0;   // the last picture's in-between and triangles prepared (the governor's)
	double picture_avg_ms = 0;     // the pictures' time, averaged: a slow machine's passes run the frames it takes (below)
	auto draw_picture = [&](double t, bool new_2d) {
		ensure_3d();
		const double fixed_before = pace.interp_ms + pace.prep_ms;
		picture_fixed_ms = 0;
		// the stage's sky where the 3D camera is now, not where it was 3 frames before (sky_lead.h)
		bg_shift_x = -game.view.sky.at_x(1);
		bg_shift_y = -game.view.sky.at_y(1);
		const video::Scene *s = &game.view.cur();
		// (at t = 1 too with smooth motion: the frame itself, but for a flipbook's step still fading in)
		if ((t < 1.0 || cfg.smooth) && game.view.have_prev) {
			const auto ti = std::chrono::steady_clock::now();
			const bool blended = video::interpolate(game.view.prev(), game.view.cur(), float(t), between);
			pace.interp_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - ti).count();
			picture_fixed_ms = pace.interp_ms - fixed_before;
			if (blended) {
				s = &between;
				between_n++;
				if (game.view.bg_moved) { bg_shift_x = float(1 - t) * game.view.bg_dx; bg_shift_y = float(1 - t) * game.view.bg_dy; }
				else bg_shift_x = bg_shift_y = 0;
				bg_shift_x -= game.view.sky.at_x(float(t));
				bg_shift_y -= game.view.sky.at_y(float(t));
			}
			else cut_n++;
		}
		// The free camera: the scene (after the in-between) seen from it, the sky moved by its turn from the game's
		// camera (as the sky's lead is: sky_lead.h)
		fc_drawn = false;
		if (fc.on) {
			static video::Scene seen;
			seen = *s;
			float kx = 0, ky = 0;
			if (fc.apply(seen, s == &between ? &game.view.prev() : nullptr, float(t), kx, ky)) {
				s = &seen;
				fc_drawn = true;
				fc_base_x = bg_shift_x;
				fc_base_y = bg_shift_y;
				bg_shift_x -= kx;
				bg_shift_y -= ky;
			}
		}
		pano_shown = false;
		if (const video::TileGen::Panorama &pn = game.view.pano; fc_drawn && pn.ok && pn.w > 0 && pn.w <= 8192 && pn.h > 0 && pn.px.size() == size_t(pn.w) * pn.h) {
			if (!tex_pano || pano_w != pn.w || pano_h != pn.h) {
				if (tex_pano) SDL_DestroyTexture(tex_pano);
				tex_pano = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, pn.w, pn.h);
				if (tex_pano) SDL_SetTextureBlendMode(tex_pano, SDL_BLENDMODE_BLEND);
				pano_w = pn.w; pano_h = pn.h;
				pano_version = 0;
			}
			if (tex_pano) {
				SDL_SetTextureScaleMode(tex_pano, cfg.smooth_bg ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
				if (pano_version != pn.version) { send_2d(tex_pano, pn.px, pn.w, pn.h); pano_version = pn.version; }
				pano_shown = true;
			}
		}
		// The 2D opaque over all of the picture (the grade's and the ranking's boards after a game, their name entry):
		// the 3D under it is never seen, not drawn. On Wolf's desert it was the stage's camera close to a dune, the
		// sand's big layered polygons filling the screen several times over (a picture 4 times a fight's on the CPU,
		// slow on an RX 570's Vulkan too: issue #7). Off the 4:3 the picture then has bars (not a stage, below), and
		// the GPU's texture memory is sent whole when it draws again.
		const bool hidden_3d = [&] {
			if (game.view.above.empty() || fc_drawn) return false;   // (the free camera's: the 2D over it hidden)
			for (const uint32_t px : game.view.above) if ((px >> 24) != 0xFF) return false;
			return true;
		}();
		if (hidden_3d) {
			if (g3.on) gpu3d.retexture();
			game.view.uploads.clear();
		}
		bool on_gpu = false;
		// (not before the first frame's copy: with no sound to wait on, the first picture can come before any frame,
		// and the GPU's first upload is the whole texture memory, read from that copy)
		// (a check missed: the GPU's pictures still, till the next check 5 s on; only the missed check's own picture is
		// the CPU's. The CPU's 3D in between, at 2x, was too slow for 60 frames a second: the title's first seconds
		// stuttered on an RX 9060 XT whose first check missed by a hair, issue #15)
		bool gpu_drew = false;   // (the GPU drew this picture, its texture memory up to date, whether or not it's shown)
		if (hidden_3d) on_gpu = g3_shown;   // (the picture shown before, all under the 2D)
		else if (g3.on && g3_texture() && !game.view.tex.empty()) {
			const auto tg = std::chrono::steady_clock::now();
			raster.prepare(*s);
			// THE TEXTURE PACK'S PLACE FOR EACH POLYGON, HERE TOO. The GPU renderer reads it out of `raster` exactly
			// as the CPU rasteriser does, and the CPU one works it out inside its own render(): without this line the
			// GPU draws the game's own textures while the CPU draws the pack's. That is not merely a colour missing on
			// the GPU -- the start-up check compares the two pictures, so they would disagree by every replaced texel.
			raster.resolve_hd(game.view.tex.data());
			const auto tp = std::chrono::steady_clock::now();
			pace.prep_ms += std::chrono::duration<double, std::milli>(tp - tg).count();
			picture_fixed_ms = pace.interp_ms + pace.prep_ms - fixed_before;
			const bool rendered = gpu3d.render(*s, raster, game.view.tex, game.view.uploads);
			pace.g3_wall_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tp).count();
			if (!rendered) g3_fail(gpu3d.error(), false);
			else {
				on_gpu = gpu_drew = true;
				g3.gpu_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tg).count();
				// checked once, on a scene with enough in it
				size_t polys = raster.tris.size();
				if (!g3.checked && polys > 500 && game_frame >= g3.check_from) { g3.checked = true; on_gpu = g3_check(*s); }
				// (checked: the CPU's drawing buffers let go, made again if it ever draws: at 2x with 3x antialiasing on
				// a Steam Deck they were near 500 MB of its shared memory, kept for nothing)
				if (on_gpu && g3.checked) raster.drop_buffers();
			}
		}
		if (!on_gpu && !hidden_3d) {
			if (g3.on && !gpu_drew) gpu3d.retexture();   // (the texture memory's changes dropped here: the GPU's sent whole when it draws again)
			game.view.uploads.clear();
			raster.render(*s, game.view.tex.data());
			const uint64_t tu = SDL_GetTicksNS();
			send(tex3d, [&](uint8_t *p, size_t pitch) { raster.to_premultiplied(p, pitch, aa_now()); });
			pace.upload_ms += double(SDL_GetTicksNS() - tu) / 1e6;
		} else if (!hidden_3d) pace.gpu_ms += gpu3d.last_cpu_ms;
		g3_shown = on_gpu;
		if (static const bool pic_log = getenv("VF3_PIC_LOG") != nullptr; pic_log) {   // (tests: each picture's makings)
			size_t models = 0;
			for (auto &v : s->viewports) models += v.models.size();
			fprintf(stderr, "pic f %llu t %.2f blended %d models %zu vps %zu full %d sky %d side %08x blank %d\n", (unsigned long long)game_frame, t,
			        int(s == &between), models, s->viewports.size(), int(game.view.full_3d), int(sky_wide), side_colour[0], int(s->blank));
		}
		if (new_2d) {
			// A stage: the 3D full width and the 2D over it clear of the 4:3 edges (a fight's HUD never reaches them)
			// covering under half of the rest (a fight's HUD and a replay's under 10%, the ranking's a third; the
			// close-ups' and the next match's pictures, 2D over a hidden stage, all of it). Rows opaque all the way
			// across are a replay's letterbox bands: they don't count.
			int edge_rows = 0, rows = 0;
			long covered = 0;
			bool band[video::H];
			for (int y = 0; y < video::H; y++) {
				const uint32_t *row = &game.view.above[size_t(y) * video::W];
				int c = 0;
				for (int x = 0; x < video::W; x++) c += (row[x] >> 24) != 0;
				band[y] = c == video::W;
				if (band[y]) continue;
				rows++;
				covered += c;
				edge_rows += (row[0] >> 24) != 0 || (row[video::W - 1] >> 24) != 0;
			}
			// The two cuts, read in the layer, band by band (see HudCut above for what they are for).
			{
				auto cuts = [&](int y0, int y1) {
					HudCut c;
					bool on[video::W];
					for (int x = 0; x < video::W; x++) {
						bool any = false;
						for (int y = y0; y < y1 && !any; y++) any = (game.view.above[size_t(y) * video::W + x] >> 24) != 0;
						on[x] = any;
					}
					// Something has to hang off each edge, or there is nothing to push out: that is what
					// leaves the select screen, a fade and the STAGE / VS banner exactly where they are.
					bool at_edge = false, at_far = false;
					for (int x = 0; x < HUD_EDGE; x++) at_edge = at_edge || on[x];
					for (int x = video::W - HUD_EDGE; x < video::W; x++) at_far = at_far || on[x];
					if (!at_edge || !at_far) return HudCut();
					// AND THE TWO CUTS HAVE TO BE EMPTY. Anything crossing them is one drawing spanning the
					// field, and cutting a drawing in three is exactly the fault this is here to prevent.
					for (int x = HUD_MID_L; x < HUD_MID_L + 5; x++) if (on[x]) return HudCut();
					for (int x = HUD_MID_R - 5; x < HUD_MID_R; x++) if (on[x]) return HudCut();
					c.left = HUD_MID_L;
					c.right = HUD_MID_R;
					// What each piece covers, which is what gets placed
					auto ink = [&](int x0, int x1, int &a, int &b) {
						a = b = -1;
						for (int x = x0; x < x1; x++) if (on[x]) { if (a < 0) a = x; b = x; }
					};
					ink(0, c.left, c.l0, c.l1);
					ink(c.left, c.right, c.c0, c.c1);
					ink(c.right, video::W, c.r0, c.r1);
					if (c.l0 < 0 || c.r0 < 0) return HudCut();   // nothing to move on one side
					return c;
				};
				// FIGHTING VIPERS 2 ONLY, and not because the rule is particular to it: nothing above names a
				// game, and Virtua Fighter 3 hangs its HUD off the edges too. It is that Virtua Fighter 3 is this
				// port's reference and its picture is not changed unasked.
				// AND ONLY DURING A FIGHT. The select screen reaches both edges too, and its top band is empty
				// exactly where the timer's field is, so it was being cut and spread as well -- its row of
				// portraits came out with a piece of itself repeated against the right edge. The HUD belongs to
				// GAME, Sega's modes 6 and 7, and to no other screen.
				const int gmode = board.fv2_mode();
				const bool mine = cfg.wide_hud && m3::is_fv2(board.profile) && (gmode == 6 || gmode == 7);
				hud_top = mine ? cuts(0, HUD_TOP_ROWS) : HudCut();
				hud_foot = mine ? cuts(video::H - HUD_FOOT_ROWS, video::H) : HudCut();
				// THE CLOCK BLINKS AT TEN SECONDS, AND THE BAND MUST NOT BLINK WITH IT. The top band is spread by
				// standing the two blocks evenly between the window's edge and WHAT IS DRAWN in the timer's field;
				// with nothing drawn there, the band below falls back to hard against the edges. Under ten seconds
				// the game flashes the digits, so the two blocks jumped between the two placements several times a
				// second. Measured over a match played out to the clock: the field's run 222..269 is there every
				// frame of the fight from 3108 to 5351, and from 5352 it comes and goes -- six frames on, six off,
				// then four and four as the clock speeds up. Nothing else in the band moves at all. So the field's
				// ink is REMEMBERED while the band is up: a flash takes the digits away, not the place they stand
				// in. It is forgotten as soon as there is no band to spread, which is the end of the fight, so
				// nothing is carried from one match into the next.
				static int kept_c0 = -1, kept_c1 = -1;
				if (!mine || !hud_top.left) kept_c0 = kept_c1 = -1;
				else if (hud_top.c0 >= 0) { kept_c0 = hud_top.c0; kept_c1 = hud_top.c1; }
				else if (kept_c0 >= 0) { hud_top.c0 = kept_c0; hud_top.c1 = kept_c1; }
				// The round's announcement is drawn across the picture only while a round is announced (GAME's
				// sub-states 4 to 10), which is where that art lives and nowhere else.
				const int gsub = board.fv2_submode();
				hud_wide_mid = mine && gsub >= 4 && gsub <= 10;
				// VF3_HUD_WIDE_FOOT=1 draws the foot wide on any stage, which is how the drawing was checked
				// without playing the ladder as far as the bonus stage (a run with no hands takes it slowly).
				static const bool foot_always = getenv("VF3_HUD_WIDE_FOOT") != nullptr;
				const bool bonus_now = mine && (foot_always || board.fv2_bonus_stage() == 1);
				hud_wide_foot = bonus_now;
				// AND THE BAND BETWEEN THE TWO AS WELL. BONUS STAGE is a blinking text, and a blink is not where
				// it is: the word is not in the foot's sixty rows but in the band above them -- the one ROUND X
				// lives in. On the bonus stage that band is drawn wide throughout, so the word is placed the way
				// ROUND X is wherever in it it sits.
				if (bonus_now) hud_wide_mid = true;
			}
			const bool seen = game.view.full_3d && !game.view.no_stage_screen && rows > 0 &&
			                  edge_rows * game.stage_edge_divisor < video::H && covered * 100 < long(rows) * video::W * 50;
			// VF3_STAGE_AUDIT=1: what the test above saw, for fitting it to a game whose HUD sits elsewhere
			if (getenv("VF3_STAGE_AUDIT"))
				fprintf(stderr, "stage %d: full_3d %d rows %d edge_rows %d (limit %d) covered %.1f%% (limit 50%%)\n",
				        int(seen), int(game.view.full_3d), rows, edge_rows, video::H / game.stage_edge_divisor,
				        rows ? 100.0 * double(covered) / (double(rows) * video::W) : 0.0);
			// a stage stays one through a round's opening wipe and the like (2D over part of it for under 20 frames);
			// a picture over all of it (the next match's, a close-up) or the 3D gone ends it at once. In a match a
			// stage shows from its second frame, and is held only once seen 8 frames running, more than a rollback
			// goes back: a frame guessed wrong (the character select's start, the other player not yet known to have
			// pressed Start) looked like a stage, the hold kept the sides on for 20 frames, and the select flashed
			// 16:9; waiting the 8 frames before showing it, a stage's sides came in visibly late
			static int stage_hold = 0, stage_seen = 0;
			stage_seen = seen ? stage_seen + 1 : 0;
			const bool match = online.playing();
			bool stage = seen && (stage_hold > 0 || stage_seen >= (match ? 2 : 1));
			if (stage && (!match || stage_seen >= 8)) stage_hold = 20;
			else if (stage_hold > 0 && game.view.full_3d && !game.view.no_stage_screen && covered * 100 < long(std::max(rows, 1)) * video::W * 50) { stage_hold--; stage = true; }
			else stage_hold = 0;
			// On a stage the sky is stretched across the picture and the letterbox bands carried across the sides;
			// elsewhere the picture is 4:3 with bars the full height over whatever is beside it: the 2D's edge colour
			// where that is one colour all the way down (the SEGA logo's white, a fade), else black
			sky_wide = stage && wide_sky;
			for (int s = 0; s < 2; s++) {
				const int x = s ? video::W - 1 : 0;
				auto at = [&](int y) {
					const uint32_t a = game.view.above[size_t(y) * video::W + x], b = game.view.below[size_t(y) * video::W + x];
					return (a >> 24) ? a : (b >> 24) ? b : 0xFF000000u;
				};
				side_colour[s] = 0xFF000000u;
				side_cover[s].clear();
				if (stage) {
					for (int y = 0; y < video::H; y++) {
						if (!band[y]) continue;
						const uint32_t c = game.view.above[size_t(y) * video::W + x];
						if (!side_cover[s].empty() && side_cover[s].back().y1 == y && side_cover[s].back().c == c) side_cover[s].back().y1++;
						else side_cover[s].push_back({ y, y + 1, c });
					}
				} else {
					const uint32_t c0 = at(0);
					bool one = true;
					for (int y = 1; y < video::H && one; y++) one = at(y) == c0;
					side_colour[s] = one ? c0 : 0xFF000000u;
					side_cover[s].push_back({ 0, video::H, side_colour[s] });
				}
			}
			const uint64_t tu = SDL_GetTicksNS();
			// Not a stage: the layer below as the game has it, the 4:3 alone (its edge columns carried a few pixels on,
			// for the smooth backgrounds' filter and smooth motion's fraction of a pixel to read), not the widened
			// layer: its middle is the screen moved 2 pixels as the 3D is, so the 4:3's last 2 columns were the right
			// side's first, what the sides make of a screen that isn't a stage (Team Battle's select: a black notch
			// and a pink bar at the sea panel's right edge)
			if (stage) {
				send_2d(tex_below, game.view.below_wide, video::WW, video::HT);
				// (the sky's colour, the free camera's past the layer: the screen's top line's opaque pixels, averaged)
				const uint32_t *row = &game.view.below_wide[size_t(video::EY) * video::WW];
				uint64_t sum[3] = {}, n = 0;
				for (int x = 0; x < video::WW; x++)
					if (row[x] >> 24) { for (int c = 0; c < 3; c++) sum[c] += (row[x] >> (8 * c)) & 255; n++; }
				if (n) fc_sky_colour = 0xFF000000u | uint32_t(sum[0] / n) | uint32_t(sum[1] / n) << 8 | uint32_t(sum[2] / n) << 16;
			}
			else {
				static std::vector<uint32_t> narrow;
				narrow.assign(size_t(video::WW) * video::HT, 0);
				for (int y = 0; y < video::H; y++) {
					const uint32_t *src = &game.view.below[size_t(y) * video::W];
					uint32_t *dst = &narrow[size_t(y + video::EY) * video::WW];
					std::copy(src, src + video::W, dst + video::EXT);
					for (int x = 1; x <= 8; x++) { dst[video::EXT - x] = src[0]; dst[video::EXT + video::W - 1 + x] = src[video::W - 1]; }
				}
				// (above and below it, the screen mirrored at its edges)
				for (int i = 0; i < video::EY; i++) {
					auto row = [&](int y) { return narrow.begin() + std::ptrdiff_t(y + video::EY) * video::WW; };
					std::copy(row(i), row(i) + video::WW, row(-1 - i));
					std::copy(row(video::H - 1 - i), row(video::H - 1 - i) + video::WW, row(video::H + i));
				}
				send_2d(tex_below, narrow, video::WW, video::HT);
			}
			send_2d(tex_above, game.view.above, video::W);
			pace.upload_ms += double(SDL_GetTicksNS() - tu) / 1e6;
		}
	};
	// Where the picture goes in the window: as large as fits, its shape kept
	auto picture_rect = [&](SDL_FRect &all, SDL_FRect &mid) {
		int pw = 0, ph = 0;
		SDL_GetRenderOutputSize(ren, &pw, &ph);
		const float a = picture_aspect();
		float w = float(pw), h = float(ph);
		if (w / h > a) w = h * a; else h = w / a;
		all = { (pw - w) / 2, (ph - h) / 2, w, h };
		const float mw = h * 4.0f / 3.0f;
		mid = { all.x + (w - mw) / 2, all.y, mw, h };
	};
	// The layers below the 3D (the sky, the city). Between frames (smooth motion) moved on from the frame before
	// as far as the picture is between them, to the fraction of a pixel, as the 3D is (bg_shift: in its pixels).
	// Widescreen, on a stage: across the whole picture, 1:1 (turning with the 3D), the panorama carried on past the
	// 4:3 screen's edges (tilegen.h); stretched only past the widened layer's own edges (wider than about 2.6:1).
	// Else 4:3.
	auto draw_below = [&](const SDL_FRect &all, const SDL_FRect &mid) {
		const float k = mid.w / video::W;
		// the picture's sides, in the layer's pixels from the 4:3 screen's left
		const float l = sky_wide ? (all.x - mid.x) / k : 0.0f, r = sky_wide ? (all.x + all.w - mid.x) / k : float(video::W);
		// The layer's place (u, v: in its pixels; v from the EY lines above the screen's) for each of the picture's,
		// 1:1: moved by bg_shift (the sky's lead on the game's backdrop, sky_lead.h, smooth motion's in-between), it
		// reaches past the screen's top (or bottom) when the camera tilts up fast (a round's start, a throw, a jump),
		// past the sides on the widest screens. Above and below, on a stage, the layer has the sky the game would draw
		// there, from its own map of the backdrop (TileGen::sky_past: issue #43, the mirrored sky seen as a
		// distortion at the top), else the screen mirrored at its edge. Further out than the layer reaches, the layer
		// mirrored at its edge, carrying the sky on smoothly. (Issue #35: they were its edge row and column stretched,
		// vertical streaks across the top of the sky and smears at the sides.)
		// The free camera's sky: the stage's whole backdrop (the game's map of it, TileGen::panorama) where the camera
		// looks: the screen's place in it, moved by the camera's turn from the game's as the game moves it with its own
		// (freecam::SKY_TURN: 3968 pixels a turn of the camera, across and up, whatever the view's angle). Across,
		// the game wraps its map: a stage's is 124 tiles, 992 pixels, a quarter of a turn (the game's own sky comes
		// round four times a turn), or 496 tiles, a whole one. So a map that goes a whole number of times into a turn
		// wraps here as the game's does; one that doesn't goes as far as it has and fades into the sky's colour over a
		// wide band. Above the map the game's own filler (its colour), below it the same; a tile whose bank isn't
		// loaded, the sky's colour.
		if (fc_drawn && pano_shown && tex_pano) {
			const video::TileGen::Panorama &pn = game.view.pano;
			const bool wraps = freecam::SKY_TURN % pn.w == 0;
			const float ppr = freecam::SKY_PX;
			const float x0 = float(pn.x) - fc_base_x + fc.turn_yaw * ppr + l, y0 = float(pn.y) - fc_base_y - fc.turn_pitch * ppr;
			const float n = r - l;   // (the picture's width in the layer's pixels; x0, y0: its top left's place in the map)
			auto set = [&](uint32_t c) { SDL_SetRenderDrawColor(ren, uint8_t(c), uint8_t(c >> 8), uint8_t(c >> 16), 255); };
			const uint32_t sky = pn.above ? pn.above : fc_sky_colour, ground = pn.below ? pn.below : sky;
			auto rect = [&](float u0, float v0, float u1, float v1) { return SDL_FRect{ mid.x + (l + u0) * k, mid.y + v0 * k, (u1 - u0) * k, (v1 - v0) * k }; };
			// the rows: above the map, the map's, below it (v: the picture's lines)
			const float va = std::clamp(-y0, 0.0f, float(video::H)), vb = std::clamp(float(pn.h) - y0, 0.0f, float(video::H));
			set(sky);
			const SDL_FRect top = rect(0, 0, n, vb);   // (under the map's rows too: a tile not loaded shows it)
			if (vb > 0) SDL_RenderFillRect(ren, &top);
			set(ground);
			const SDL_FRect bottom = rect(0, vb, n, float(video::H));
			if (vb < video::H) SDL_RenderFillRect(ren, &bottom);
			if (vb - va > 0.01f) {
				const float q0 = y0 + va, q1 = y0 + vb;
				if (wraps) {
					for (float u = 0; u < n;) {
						float p = std::fmod(x0 + u, float(pn.w));
						if (p < 0) p += float(pn.w);
						const float m = std::min(n - u, float(pn.w) - p);
						if (m < 0.01f) { u += 0.01f; continue; }
						const SDL_FRect src{ p, q0, m, q1 - q0 }, dst = rect(u, va, u + m, vb);
						SDL_RenderTexture(ren, tex_pano, &src, &dst);
						u += m;
					}
				} else {
					// (not a full turn: its part in view, its ends fading out over BAND pixels)
					constexpr float BAND = 192;
					const float a = std::max(x0, 0.0f), b = std::min(x0 + n, float(pn.w));
					if (b > a) {
						const float cuts[4] = { a, std::clamp(BAND, a, b), std::clamp(float(pn.w) - BAND, a, b), b };
						auto alpha = [&](float p) { return std::clamp(std::min(p, float(pn.w) - p) / BAND, 0.0f, 1.0f); };
						for (int i = 0; i < 3; i++) {
							const float p0 = cuts[i], p1 = cuts[i + 1];
							if (p1 - p0 < 0.01f) continue;
							const SDL_FRect d = rect(p0 - x0, va, p1 - x0, vb);
							const SDL_FColor c0{ 1, 1, 1, alpha(p0) }, c1{ 1, 1, 1, alpha(p1) };
							const SDL_Vertex vx[4] = {
								{ { d.x, d.y }, c0, { p0 / pn.w, q0 / pn.h } }, { { d.x + d.w, d.y }, c1, { p1 / pn.w, q0 / pn.h } },
								{ { d.x + d.w, d.y + d.h }, c1, { p1 / pn.w, q1 / pn.h } }, { { d.x, d.y + d.h }, c0, { p0 / pn.w, q1 / pn.h } } };
							static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
							SDL_RenderGeometry(ren, tex_pano, vx, 4, idx, 6);
						}
					}
				}
			}
			return;
		}
		const float sx = std::clamp(bg_shift_x, -float(video::WW) + 1, float(video::WW) - 1);
		const float sy = std::clamp(bg_shift_y, -float(video::H) + 1, float(video::H) - 1);
		// The free camera turned further than the layer reaches (on a stage): the sky faded to its colour, over half a
		// screen's turn past the layer's edge (mirrored there, it would be sky that isn't the stage's)
		float fade = 1;
		if (fc_drawn && sky_wide) {
			const float over_x = std::max({ 0.0f, -(video::EXT + l - bg_shift_x), video::EXT + r - bg_shift_x - float(video::WW) });
			const float over_y = std::max({ 0.0f, -(video::EY - bg_shift_y), float(video::EY + video::H) - bg_shift_y - float(video::HT) });
			fade = std::clamp(1.0f - std::max(over_x / (0.5f * video::W), over_y / (0.5f * video::H)), 0.0f, 1.0f);
			if (fade < 1) {
				SDL_SetRenderDrawColor(ren, uint8_t(fc_sky_colour), uint8_t(fc_sky_colour >> 8), uint8_t(fc_sky_colour >> 16), 255);
				SDL_RenderFillRect(ren, &all);
			}
			if (fade <= 0) return;
		}
		struct AlphaBack { SDL_Texture *t; bool on; ~AlphaBack() { if (on) SDL_SetTextureAlphaMod(t, 255); } } alpha_back{ tex_below, fade < 1 };
		if (fade < 1) SDL_SetTextureAlphaMod(tex_below, uint8_t(std::lround(fade * 255)));
		const float ua = video::EXT + l - sx, ub = video::EXT + r - sx, va = video::EY - sy, vb = float(video::EY + video::H) - sy;
		// one piece: [p0, p1) of the layer (within it) drawn to the picture's [d0, d1), flipped where mirrored
		auto piece = [&](float p0, float p1, float q0, float q1, float d0, float d1, float e0, float e1, bool fx, bool fy) {
			if (p1 - p0 < 0.01f || q1 - q0 < 0.01f) return;
			const SDL_FRect src = { p0, q0, p1 - p0, q1 - q0 };
			const SDL_FRect dst = { mid.x + d0 * k, mid.y + e0 * k, (d1 - d0) * k, (e1 - e0) * k };
			if (!fx && !fy) SDL_RenderTexture(ren, tex_below, &src, &dst);
			else if (fx && fy) SDL_RenderTextureRotated(ren, tex_below, &src, &dst, 180.0, nullptr, SDL_FLIP_NONE);
			else SDL_RenderTextureRotated(ren, tex_below, &src, &dst, 0.0, nullptr, fx ? SDL_FLIP_HORIZONTAL : SDL_FLIP_VERTICAL);
		};
		// a span [a, b) of the layer's coordinates (n wide) cut at its edges: before 0, within, past n (each mirrored
		// back into the layer)
		struct Span { float p0, p1, d0, d1; bool flip; };
		auto spans = [](float a, float b, float n, float off, Span out[3]) {
			int m = 0;
			if (a < 0) { const float e = std::min(b, 0.0f); out[m++] = { -e, std::min(-a, n), a + off, e + off, true }; }
			if (b > 0 && a < n) { const float s = std::max(a, 0.0f), e = std::min(b, n); out[m++] = { s, e, s + off, e + off, false }; }
			if (b > n) { const float s = std::max(a, n); out[m++] = { std::max(2 * n - b, 0.0f), 2 * n - s, s + off, b + off, true }; }
			return m;
		};
		Span hx[3], vy[3];
		const int nh = spans(ua, ub, float(video::WW), l - ua, hx), nv = spans(va, vb, float(video::HT), -va, vy);
		for (int i = 0; i < nh; i++)
			for (int j = 0; j < nv; j++) {
				// (a mirrored piece's source shorter than its place, past twice the layer: its edge stretched, as before)
				piece(hx[i].p0, hx[i].p1, vy[j].p0, vy[j].p1, hx[i].d0, hx[i].d1, vy[j].d0, vy[j].d1, hx[i].flip, vy[j].flip);
			}
	};
	// Screen filters (as VF2's): a picture of the monitor's glass multiplied over the game's, at the window's own
	// pixels (made again when the picture's size changes). Scanlines darkens between the arcade's 384 lines; CRT adds
	// an aperture grille (red, green and blue stripes) and slightly darker corners.
	SDL_Texture *glass = nullptr;
	int glass_w = 0, glass_h = 0, glass_kind = 0;
	auto draw_filter = [&](const SDL_FRect &picture) {
		if (!cfg.filter) return;
		// on whole pixels, one of the glass's to each: the picture's edges can fall between them (fullscreen_window's
		// 1920 x 1081, 4:3: 1441.33 wide from 239.33), and the glass stretched by a fraction, sampled to the nearest,
		// drew one column twice in the middle (issue #7: a vertical line there, on the GPU's renderers)
		const float x0 = std::round(picture.x), y0 = std::round(picture.y);
		const SDL_FRect r{ x0, y0, std::round(picture.x + picture.w) - x0, std::round(picture.y + picture.h) - y0 };
		const int w = int(r.w), h = int(r.h);
		if (w < 1 || h < 1) return;
		if (!glass || w != glass_w || h != glass_h || cfg.filter != glass_kind) {
			if (glass) SDL_DestroyTexture(glass);
			glass = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
			if (!glass) return;
			glass_w = w; glass_h = h; glass_kind = cfg.filter;
			const bool crt = cfg.filter == 2;
			// the lines want a couple of pixels each to show: they fade in from 1.5 to 3 per line
			const float per_line = h / 384.0f;
			const float depth = (crt ? 0.45f : 0.6f) * std::clamp((per_line - 1.5f) / 1.5f, 0.0f, 1.0f);
			// a whole number of screen pixels a line (the picture's lines to the nearest), so every line looks the
			// same: a fraction of a line apart (the Steam Deck's 800 lines: 2.08 a line) beats into uneven bands
			const int period = std::max(1, int(std::lround(per_line)));
			std::vector<float> row(static_cast<size_t>(h));
			for (int y = 0; y < h; y++) {
				const float f = period == 2 ? float(y % 2) * 0.5f : (float(y % period) + 0.5f) / float(period);
				row[size_t(y)] = 1 - depth * (1 - std::sin(f * 3.14159265f));   // 1 mid-line, darker at its edges
			}
			auto glass_at = [&](int x, int y, float rgb[3]) {
				rgb[0] = rgb[1] = rgb[2] = row[size_t(y)];
				if (!crt) return;
				for (int c = 0; c < 3; c++) if (c != x % 3) rgb[c] *= 0.78f;   // the grille: one colour per pixel column
				const float dx = (x + 0.5f) / w * 2 - 1, dy = (y + 0.5f) / h * 2 - 1;
				const float d = std::min(1.0f, (dx * dx + dy * dy) / 2);
				for (int c = 0; c < 3; c++) rgb[c] *= 1 - 0.22f * d * d;      // the corners
			};
			// Multiplying only darkens: drawn as twice the product (dst * glass * 2), the glass also brightens the
			// middle of each line, so the picture keeps about its brightness
			const SDL_BlendMode times2 = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_DST_COLOR, SDL_BLENDFACTOR_SRC_COLOR,
				SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
			const bool doubled = SDL_SetTextureBlendMode(glass, times2);
			if (!doubled) SDL_SetTextureBlendMode(glass, SDL_BLENDMODE_MOD);   // a renderer without it: darker
			float gain = 1;
			if (doubled) {
				double sum = 0;
				int n = 0;
				for (int y = 0; y < h; y += 3)
					for (int x = 0; x < w; x += 7) { float v[3]; glass_at(x, y, v); sum += v[0] + v[1] + v[2]; n += 3; }
				gain = std::min(1.4f, float(n / sum));
			}
			const float k = 255 * gain / (doubled ? 2 : 1);
			std::vector<uint32_t> px(size_t(w) * h);
			parallel_rows(h, [&](int y0, int y1) {
				for (int y = y0; y < y1; y++)
					for (int x = 0; x < w; x++) {
						float v[3];
						glass_at(x, y, v);
						uint32_t c[3];
						for (int i = 0; i < 3; i++) c[i] = uint32_t(std::min(255.0f, v[i] * k + 0.5f));
						px[size_t(y) * w + x] = 0xff000000u | c[0] << 16 | c[1] << 8 | c[2];
					}
			}, 4);
			SDL_UpdateTexture(glass, nullptr, px.data(), w * 4);
			SDL_SetTextureScaleMode(glass, SDL_SCALEMODE_NEAREST);
		}
		SDL_RenderTexture(ren, glass, nullptr, &r);   // over the picture, under the menu
	};
	// CRT colours, brightness and gamma (crt_colours.h, the same in all three games; as Supermodel's CRT colours,
	// issue #2): the picture is put together in a texture, then drawn into the window through r3d.hlsl's FS_COLOUR. On
	// SDL's GPU renderer only (its custom render state): not on SDL's other renderers.
	crt::Colours crt_paint;
	SDL_Texture *crt_tex = nullptr;
	int crt_tex_w = 0, crt_tex_h = 0;
	auto crt_on = [&] { return cfg.crt_colours || cfg.brightness != 100 || cfg.gamma != 100; };
	// the texture to put the picture together in, the colours on (null: straight into the window)
	auto crt_target = [&]() -> SDL_Texture * {
		if (!crt_on() || crt_paint.failed()) return nullptr;
		int pw = 0, ph = 0;
		SDL_GetRenderOutputSize(ren, &pw, &ph);
		if (pw < 1 || ph < 1) return nullptr;
		if (!crt_tex || pw != crt_tex_w || ph != crt_tex_h) {
			if (crt_tex) SDL_DestroyTexture(crt_tex);
			crt_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, pw, ph);
			if (!crt_tex) return nullptr;
			SDL_SetTextureScaleMode(crt_tex, SDL_SCALEMODE_NEAREST);
			SDL_SetTextureBlendMode(crt_tex, SDL_BLENDMODE_NONE);
			crt_tex_w = pw; crt_tex_h = ph;
		}
		return crt_tex;
	};
	// Online play's flags on the HUD, beside each player's name (video::hud_names leaves their place): the countries'
	// flags (assets/ui/flags.png, 48 x 36 each, as they are) drawn over the 2D there, 12 x 9 of the HUD's pixels in
	// the middle of the letters' rows, in a black edge as the letters are, on the window's own pixels (sharp at any
	// size); as VF1's and VF2's
	SDL_Surface *flag_atlas = nullptr;
	SDL_Texture *flag_tex[2] = { nullptr, nullptr };
	std::string hud_country[2], flag_made[2];   // (each player's, as the lobby has it: "" none; and the one each texture holds)
	auto hud_flag = [&](int p) -> SDL_Texture * {
		const int i = flags::index_of(hud_country[p]);
		if (i < 0) return nullptr;
		if (flag_tex[p] && flag_made[p] == hud_country[p]) return flag_tex[p];
		if (!flag_atlas)
			if (SDL_Surface *f = SDL_LoadSurface((find_assets() + "/ui/flags.png").c_str())) {
				flag_atlas = SDL_ConvertSurface(f, SDL_PIXELFORMAT_ABGR8888);
				SDL_DestroySurface(f);
			}
		if (!flag_atlas) return nullptr;
		const int x0 = i % flags::COLS * flags::CELL_W + 1, y0 = i / flags::COLS * flags::CELL_H + 1;
		if (x0 + flags::W > flag_atlas->w || y0 + flags::H > flag_atlas->h) return nullptr;
		if (flag_tex[p]) SDL_DestroyTexture(flag_tex[p]);
		flag_tex[p] = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, flags::W, flags::H);
		if (!flag_tex[p]) return nullptr;
		SDL_UpdateTexture(flag_tex[p], nullptr, static_cast<const uint8_t *>(flag_atlas->pixels) + size_t(y0) * size_t(flag_atlas->pitch) + size_t(x0) * 4, flag_atlas->pitch);
		SDL_SetTextureScaleMode(flag_tex[p], SDL_SCALEMODE_LINEAR);
		SDL_SetTextureBlendMode(flag_tex[p], SDL_BLENDMODE_BLEND);
		flag_made[p] = hud_country[p];
		return flag_tex[p];
	};
	// Dural on the select: her cell's part past the 4:3 picture's right edge (the 4:3 part is in the layers above),
	// where the picture is wider (dural_cell.h)
	SDL_Texture *dural_tex = nullptr;
	auto draw_dural_wide = [&](const SDL_FRect &all, const SDL_FRect &mid) {
		const video::DuralWide &dw = game.view.dural_wide;
		if (!dw.on || dw.px.size() != size_t(video::WIDE_W) * video::WIDE_H || all.x + all.w <= mid.x + mid.w + 0.5f) return;
		if (!dural_tex) {
			dural_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, video::WIDE_W, video::WIDE_H);
			if (!dural_tex) return;
			SDL_SetTextureBlendMode(dural_tex, SDL_BLENDMODE_BLEND);
			SDL_SetTextureScaleMode(dural_tex, SDL_SCALEMODE_NEAREST);
		}
		SDL_UpdateTexture(dural_tex, nullptr, dw.px.data(), video::WIDE_W * 4);
		const float k = mid.w / float(video::W), ky = mid.h / float(video::H);
		const float from = float(video::W - video::WIDE_X);   // (the texture's column at the 4:3 edge)
		const float right = std::min(all.x + all.w, mid.x + (video::WIDE_X + video::WIDE_W) * k);
		const float w = right - (mid.x + mid.w);
		if (w <= 0) return;
		const SDL_FRect src{ from, 0, w / k, float(video::WIDE_H) };
		const SDL_FRect dst{ mid.x + mid.w, mid.y + video::WIDE_Y * ky, w, video::WIDE_H * ky };
		SDL_RenderTexture(ren, dural_tex, &src, &dst);
	};
	// (mid: the 4:3 picture's place in the target's pixels)
	auto draw_hud_flags = [&](const SDL_FRect &mid) {
		const float kx = mid.w / float(video::W), ky = mid.h / float(video::H);
		auto snap_x = [&](float v) { return std::round(mid.x + v * kx); };
		auto snap_y = [&](float v) { return std::round(mid.y + v * ky); };
		for (int p = 0; p < 2; p++) {
			const int x = game.view.hud_flag_at[p][0], y = game.view.hud_flag_at[p][1];
			if (x < 0) continue;
			SDL_Texture *t = hud_flag(p);
			if (!t) continue;
			const float fy = float(y) + 0.5f;   // (9 high in the letters' 10)
			const float l = snap_x(float(x)), r = snap_x(float(x) + 12), top = snap_y(fy), bottom = snap_y(fy + 9);
			const float el = snap_x(float(x) - 1), er = snap_x(float(x) + 13), et = snap_y(fy - 1), eb = snap_y(fy + 10);
			const SDL_FRect edge{ el, et, er - el, eb - et }, dst{ l, top, r - l, bottom - top };
			SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
			SDL_RenderFillRect(ren, &edge);
			SDL_RenderTexture(ren, t, nullptr, &dst);
		}
	};
	auto compose = [&](bool filter = true) {
		SDL_Texture *crt = crt_target();
		if (crt) SDL_SetRenderTarget(ren, crt);
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		SDL_FRect all, mid;
		picture_rect(all, mid);
		for (int s = 0; s < 2; s++) {
			const uint32_t v = side_colour[s];
			SDL_SetRenderDrawColor(ren, uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), 255);
			const SDL_FRect bar = s ? SDL_FRect{ mid.x + mid.w, all.y, all.x + all.w - (mid.x + mid.w), all.h } : SDL_FRect{ all.x, all.y, mid.x - all.x, all.h };
			if (bar.w > 0) SDL_RenderFillRect(ren, &bar);
		}
		draw_below(all, mid);
		SDL_RenderTexture(ren, g3_shown && g3.tex ? g3.tex : tex3d, nullptr, &all);
		const float ky = mid.h / video::H;
		for (int s = 0; s < 2 && !fc_drawn; s++)   // (the free camera's: the 2D over the 3D hidden, the HUD and all)
			for (const SideRun &r : side_cover[s]) {
				SDL_SetRenderDrawColor(ren, uint8_t(r.c), uint8_t(r.c >> 8), uint8_t(r.c >> 16), 255);
				const float y0 = mid.y + r.y0 * ky, y1 = mid.y + r.y1 * ky;
				const SDL_FRect bar = s ? SDL_FRect{ mid.x + mid.w, y0, all.x + all.w - (mid.x + mid.w), y1 - y0 }
				                        : SDL_FRect{ all.x, y0, mid.x - all.x, y1 - y0 };
				if (bar.w > 0) SDL_RenderFillRect(ren, &bar);
			}
		// (Display > HUD Off: in a fight the 2D over the 3D isn't drawn, the energy bars, the timer, the names, the
		// rounds won, the round calls' text, and the flags beside the names; the 3D and the backdrop under it are, and
		// the game runs as ever: only this picture leaves it out)
		const bool hud = (cfg.hud || !game.view.fight_screen) && !fc_drawn;
		// The 2D over the 3D. In a picture wider than 4:3 the HUD's two bands are drawn in three slices each,
		// the outer two pushed out to the window's edges and the middle left exactly where it was (HudCut
		// above). Only when a cut was found in this very picture: everything else is one blit, as it was.
		if (hud) {
			const float ks = mid.w / video::W;
			const float dl = mid.x - all.x, dr = (all.x + all.w) - (mid.x + mid.w);
			auto slice = [&](int x0, int x1, int y0, int y1, float dx) {
				if (x1 <= x0 || y1 <= y0) return;
				const SDL_FRect src = { float(x0), float(y0), float(x1 - x0), float(y1 - y0) };
				const SDL_FRect dst = { mid.x + x0 * ks + dx, mid.y + y0 * ks, (x1 - x0) * ks, (y1 - y0) * ks };
				SDL_RenderTexture(ren, tex_above, &src, &dst);
			};
			// The rows between the two bands, drawn across the WHOLE picture and at its scale rather than the
			// 4:3 frame's: the round's announcement (hud_wide_mid above). Its middle stays where it is, so the
			// art grows about its own centre; what is transparent in those rows stays transparent, which is
			// everything but the announcement itself.
			auto band_wide = [&](int y0, int y1) {
				const float k2 = all.w / float(video::W);   // the window's own pixels to the layer's
				const SDL_FRect src = { 0, float(y0), float(video::W), float(y1 - y0) };
				const float h2 = float(y1 - y0) * k2;
				const float cy = mid.y + float(y0 + y1) * 0.5f * ks;
				const SDL_FRect dst = { all.x, cy - h2 * 0.5f, all.w, h2 };
				SDL_RenderTexture(ren, tex_above, &src, &dst);
			};
			// EVEN SPACE EITHER SIDE, for the band that has something standing still in the middle: the two
			// blocks of the top HUD go at an equal distance between the screen's edge and the timer. Hard
			// against the window's edge they left the whole of the widening on one side of each block, which
			// reads as two things that fell off. The foot has nothing in its middle to measure against, so it
			// still goes hard against the edges.
			auto band = [&](const HudCut &c, int y0, int y1, bool even) {
				if (!c.left) { slice(0, video::W, y0, y1, 0); return; }
				float dxl = -dl, dxr = dr;
				if (even && c.c0 >= 0 && c.l0 >= 0 && c.r0 >= 0) {
					// AND WHAT THE TWO BLOCKS STAND AGAINST IS THE FIELD, NOT THE INK IN IT. They used to be
					// stood against the drawn digits, and A DIGIT IS NOT ALWAYS THE SAME WIDTH: Frederic's of
					// the 2026-11-15 -- with a 1 in the units the whole top-right block slid a little to the
					// left. Of course it did. The 1's ink stops short of where a 4's does, so the gap between
					// it and the window's edge grew, and the block was stood evenly in a bigger gap.
					//
					// It is the same fault as the blink, which was caught first and patched where it showed:
					// there the ink went away entirely and the ink was REMEMBERED to cover it. The cause was
					// one layer further down, and this is it -- the ink was never the right thing to measure
					// from. THE FIELD IS, and the field is written down once and never moves, which is the
					// whole reason the cut is a constant and not something looked for (HUD_MID_L, HUD_MID_R).
					// So the clock may read anything at all, and nothing but the clock changes.
					//
					// The remembered ink above stays, and is now only asked WHETHER there is any: with the
					// field empty -- no fight, no clock -- the band still falls back hard against the edges.
					const float stand_l = mid.x + c.left * ks, stand_r = mid.x + c.right * ks;
					const float wl = (c.l1 + 1 - c.l0) * ks, wr = (c.r1 + 1 - c.r0) * ks;
					dxl = all.x + (stand_l - all.x - wl) * 0.5f - (mid.x + c.l0 * ks);
					dxr = stand_r + ((all.x + all.w) - stand_r - wr) * 0.5f - (mid.x + c.r0 * ks);
				}
				slice(0, c.left, y0, y1, dxl);
				slice(c.left, c.right, y0, y1, 0);
				slice(c.right, video::W, y0, y1, dxr);
			};
			if (dl > 0.5f && (hud_top.left || hud_foot.left)) {
				band(hud_top, 0, HUD_TOP_ROWS, true);
				if (hud_wide_mid) band_wide(HUD_TOP_ROWS, video::H - HUD_FOOT_ROWS);
				else slice(0, video::W, HUD_TOP_ROWS, video::H - HUD_FOOT_ROWS, 0);
				if (hud_wide_foot) band_wide(video::H - HUD_FOOT_ROWS, video::H);
				else band(hud_foot, video::H - HUD_FOOT_ROWS, video::H, false);
			} else SDL_RenderTexture(ren, tex_above, nullptr, &mid);
		}
		if (!fc_drawn) draw_dural_wide(all, mid);
		if (hud) draw_hud_flags(mid);
		if (crt) {
			SDL_SetRenderTarget(ren, nullptr);
			crt_paint.draw(ren, crt, nullptr, cfg.crt_colours, cfg.brightness, cfg.gamma);
		}
		// Fighting Vipers 2's VERSUS: the page of arenas over the picture the game made, and the veil over the
		// way out of a match (fv2_stages.h, fv2_versus.h). After the CRT pass, both being this port's own
		// surfaces and not part of the picture the board drew.
		// AND TRAINING's column of inputs, over the fight and under both of those: only while a round is
		// being fought, a column left up through the judgement and the replay being one that reads itself.
		if (fv2_versus.training_on && fv2_versus.train_fighting && fv2_train.ready)
			fv2_train.render(ren, all, mid);
		if (fv2_versus.veil) {
			SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
			SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
			SDL_RenderFillRect(ren, &all);
		} else versus_stages.render(ren, all, mid);
		if (filter) draw_filter(all);
	};
	auto read_window = [&](const std::string &path, const SDL_Rect *area = nullptr) {
		SDL_Surface *s = SDL_RenderReadPixels(ren, area);
		if (!s) return;
		SDL_Surface *c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_ABGR8888);
		SDL_DestroySurface(s);
		if (!c) return;
		std::vector<uint32_t> px(size_t(c->w) * c->h);
		for (int y = 0; y < c->h; y++) memcpy(&px[size_t(y) * c->w], static_cast<uint8_t *>(c->pixels) + size_t(y) * c->pitch, size_t(c->w) * 4);
		write_png(path.c_str(), px.data(), c->w, c->h);
		SDL_DestroySurface(c);
	};
	// the frame as the game made it (1x, 4:3): the 2D with the 3D between, for shots and tests
	auto write_frame = [&](const std::string &path) {
		static video::Raster one;
		one.resize(video::W, video::H);
		one.render(game.cur(), board.tex_ram.data());
		std::vector<uint32_t> pic(video::W * video::H);
		for (int i = 0; i < video::W * video::H; i++) pic[i] = (game.below[i] >> 24) ? game.below[i] : 0xFF000000u;
		one.compose(pic.data(), pic.data());
		for (int i = 0; i < video::W * video::H; i++) if (game.above[i] >> 24) pic[i] = game.above[i];
		write_png(path.c_str(), pic.data(), video::W, video::H);
	};

	// ---- sound ----
	SDL_AudioStream *audio = nullptr;
	SDL_AudioStream *chime_stream = nullptr;   // (the match found chime's: opened the first time)
	if (sound) {
		SDL_AudioSpec spec{ SDL_AUDIO_S16, 2, SOUND_RATE };
		audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
		if (audio) {
			if (hidden) SDL_SetAudioStreamGain(audio, 0.0f);
			SDL_ResumeAudioStreamDevice(audio);
		} else fprintf(stderr, "no audio: %s\n", SDL_GetError());
	}
	game.sound_wait();
	game.snd_gain(cfg.volume / 100.0);
	game.snd_volumes(cfg.music / 100.0f, cfg.effects / 100.0f);
	const int frame_bytes = int(SOUND_RATE / FRAME_HZ) * 4;
	constexpr double MATCH_QUEUED = 4.0;   // (a match's: the sound thread keeps it there, to the real clock)
	constexpr double QUEUED = 3.0;   // (3.5 when the sound was made in the frame's own time: it's a frame later now; 2.5 kept it near
	                                 // the frame and a half that runs an extra frame, two frames in a pass)

	// ---- pads ----
	SDL_Gamepad *pads[2] = { nullptr, nullptr };
	bool pads_swapped = false;
	auto guid_of = [](SDL_JoystickID id) { return joystick_guid(id); };
	auto open_pads = [&] {
		for (auto &p : pads) if (p) { SDL_CloseGamepad(p); p = nullptr; }
		give_unknown_sticks();   // (a joystick that came without its own event)
		int n = 0;
		SDL_JoystickID *ids = SDL_GetGamepads(&n);
		std::vector<bool> taken(size_t(std::max(n, 0)), false);
		for (int p = 0; p < 2; p++) {
			const std::string &c = cfg.ctl[p].pad_choice;
			if (c == "auto" || c == "none") continue;
			for (int i = 0; i < n; i++)
				if (!taken[i] && guid_of(ids[i]) == c) { pads[p] = SDL_OpenGamepad(ids[i]); taken[i] = true; break; }
		}
		// then "auto" players take the free ones in order, then a player whose chosen pad isn't there (or shows up
		// differently: a pad in another mode has another GUID) takes the next free one too (as VF1's and VF2's). The
		// pads SDL knows first, then the joysticks given a stick's layout here (one that isn't a pad at all, as a
		// keyboard's lights can be, doesn't take player 1 from a real pad)
		for (int pass = 0; pass < 2; pass++)
			for (int p = 0; p < 2; p++) {
				const std::string &c = cfg.ctl[p].pad_choice;
				if (pads[p] || c == "none" || (pass == 0 && c != "auto")) continue;
				for (int stick = 0; stick < 2 && !pads[p]; stick++)
					for (int i = 0; i < n; i++)
						if (!taken[i] && g_stick_guids.count(guid_of(ids[i])) == size_t(stick)) { pads[p] = SDL_OpenGamepad(ids[i]); taken[i] = true; break; }
			}
		SDL_free(ids);
		if (pads_swapped && pads[0] && pads[1]) std::swap(pads[0], pads[1]);
		for (int p = 0; p < 2; p++)
			if (pads[p]) fprintf(stderr, "player %d: %s\n", p + 1, SDL_GetGamepadName(pads[p]));
		if (!pads[0] && !pads[1]) {   // (said, for a log from a player whose pad does nothing: issue #17)
			int nj = 0;
			SDL_free(SDL_GetJoysticks(&nj));
			fprintf(stderr, "pads: none (%d gamepads, %d joysticks seen)\n", n, nj);
		}
	};
	open_pads();

	// ---- the menu ----
	auto menu_owner = std::make_unique<game_menu>();   // (let go before the renderer it draws with)
	game_menu &menu = *menu_owner;
	if (!menu.init(win, ren, find_assets()))
		fprintf(stderr, "no menu: its files (assets/ui) weren't found\n");
	menu.set_footer(std::string(board.profile->name) + " Recomp " + VF3_VERSION + (*VF3_DATE ? std::string(" \u00b7 ") + VF3_DATE : std::string()));
	bool running = true, paused = false;
	// P pressed with a frame's first half run (smooth motion: half, below): the pause taken once that frame is done, so a
	// paused game is always between two frames (the free camera builds the frame on show again from the board then)
	bool pause_pending = false;
	bool restart = false;   // (Game > Version: started again as it quits, the other program)
	// Game > Add Team Battle's file picker (it answers on its own thread: what it wrote is read once done is set)
	struct zip_pick { std::atomic<bool> done{ false }; bool failed = false; std::vector<std::string> files; };
	std::unique_ptr<zip_pick> add_pick;
	tr::line add_error;
	pad_state pstate[2];

	// ---- the governor (tests only: VF3_GOVERN) ----
	// The pictures' cost: if they leave too little of the screen's refresh (smooth motion) or of the game's
	// frame, the in-between pictures go first, then the scale a step at a time. Each cut lifts again once the
	// pictures have been well within their time for a while; the first seconds after a start or a change don't
	// count (the GPU's and caches' warm-up).
	struct governor {
		bool smooth_off = false;           // in-between pictures held to 60 a second (as VF1's and VF2's: off, a
		                                   // 60 Hz screen's pictures would be uneven, the game's 57.5 a second)
		int scale_cut = 0;                 // steps below the player's scale
		double avg_ms = 0;                 // a picture's time, averaged
		double fixed_ms = 0;               // the part of it no scale changes (the in-between, the triangles prepared), averaged
		// Refreshes missed: a picture each refresh, passes more than a refresh and a half apart, counted over 3 s. A
		// picture's own time leaves out the GPU's (it's submitted, not waited on) and the wait at the present: a GPU
		// that can't keep up misses refreshes with the pictures' time well in budget (VF2's governor judges by the
		// pictures shown, for the same reason). Over 10% of a window's: taken as pictures over their time.
		uint64_t win_t0 = 0;
		int win_passes = 0, win_missed = 0;
		int was_passes = 0, was_missed = 0;   // (the last window's, closed: what gov.missing was judged on, for the log)
		bool missing = false;
		int missed_cuts = 0;   // cuts made for refreshes missed this run: each waits longer to lift (10 s, 20, 40, then
		                       // 60), never kept for the run (as VF2's since its #3). Kept from the third, the character
		                       // select's and the intros' loads (a stage, a fighter) held a fast Mac at 60 for good by the
		                       // second match; kept at once, a first start's warm-up (the new exe scanned, the driver's
		                       // shaders built) held a fast PC at 60 all run
		uint64_t grace_until = 0, calm_since = 0;
		double emu_ms = 3.0;   // a game frame's cost, smoothed over frames (not the pace line's window, which restarts)
		int pictures = 0;
	} gov;
	auto gov_grace = [&](double s) { gov.grace_until = SDL_GetTicksNS() + uint64_t(s * 1e9); gov.calm_since = 0; gov.avg_ms = gov.fixed_ms = 0; gov.pictures = 0;
	                              gov.win_t0 = SDL_GetTicksNS(); gov.win_passes = gov.win_missed = 0; gov.missing = false; };
	gov_grace(10);   // (the start's first seconds don't count: the GPU warming up, the sound queue filling; as VF2's)
	const uint64_t start_ns = SDL_GetTicksNS();

	// A graphics setting changed by the player: every cut the governor made lifted, the pictures judged afresh. (Only
	// the setting's own cut was: smooth motion held to 60 by a slow moment stayed held while the player lowered the
	// scale, the cuts then lifted only after 10 calm seconds by a measure of the old settings, if ever.)
	auto gov_fresh = [&] {
		if (gov.smooth_off || gov.scale_cut || gov_aa_cut) fprintf(stderr, "governor: a setting changed: its cuts lifted\n");
		gov.smooth_off = false;
		gov.missed_cuts = 0;
		gov.scale_cut = 0;
		scale = chosen_scale();   // (not cfg.scale: 0 on a first start, and the picture's size loop never ended)
		gov_aa_cut = 0;
		gov_grace(3);
	};
	auto set_scale = [&](int s) {
		cfg.scale = std::clamp(s, 1, MAX_SCALE);
		cfg_dirty = true;
		gov_fresh();
		fprintf(stderr, "render scale %dx\n", scale);
	};
	std::function<void()> apply_window_scale_ref;   // (Window size's, below: a shape's own width)
	auto set_shape = [&](int a) { aspect_i = cfg.aspect = a; cfg_dirty = true; gov_fresh(); apply_window_scale_ref(); };
	// (fullscreen_window: a borderless window over the screen and a line past it, so no driver takes it for a game's
	// own fullscreen: AMD's Vulkan on Windows froze there, issue #7; the window's place and size kept for the way back)
	bool fs_win_on = false, fs_win_max = false;
	SDL_Rect fs_win_was{ 0, 0, 0, 0 };
	auto is_fullscreen = [&] { return fs_win_on || (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) != 0; };
	// Display > Window size (issue #20): the window k times the arcade's 384 lines high, in the window's own pixels (a
	// Mac's Retina window is sized in points: the pixel density's share of them), its width the picture shape's at
	// that height (4:3 and Fit: 512 x k, the 4:3 the picture always is; wider shapes 384 x k times theirs, even), so
	// each arcade line is k of the screen's; only the sizes that fit the screen's usable area. In fullscreen it waits
	// for the window. Resized by hand: Free again.
	int win_expect_w = 0, win_expect_h = 0;   // (the window's pixels as Window size made them)
	int win_set_w = 0, win_set_h = 0;         // (and its points)
	bool window_moved = false;                // (moved, resized, maximised: remembered after the pass's events)
	bool window_rescale = false;              // (made again after this pass's events: out of the OS's fullscreen, or
	                                          // moved to a screen of another pixel density)
	auto window_target = [&](int k, int &w, int &h) {
		h = video::H * k;
		w = (aspect_i == 0 || aspect_i == 1) ? 512 * k : int(std::lround(h * ASPECTS[aspect_i])) & ~1;
	};
	auto window_fits = [&](int k) {
		int w, h;
		window_target(k, w, h);
		const float d = std::max(SDL_GetWindowPixelDensity(win), 0.25f);
		SDL_Rect usable;
		if (!SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(win), &usable) || usable.w <= 0 || usable.h <= 0) return k == 1;
		int top = 0, left = 0, bottom = 0, right = 0;
		if (!SDL_GetWindowBordersSize(win, &top, &left, &bottom, &right)) top = left = bottom = right = 0;
		return w / d + left + right <= usable.w && h / d + top + bottom <= usable.h;
	};
	auto window_scale_most = [&] {
		int k = 0;
		while (k < 16 && window_fits(k + 1)) k++;
		return k;
	};
	auto apply_window_scale = [&] {
		exact_px = false;
		if (cfg.window_scale <= 0 || is_fullscreen()) return;
		const int most = window_scale_most();
		if (cfg.window_scale > most) {
			fprintf(stderr, "window size %dx: larger than the screen, %s\n", cfg.window_scale, most ? "the largest that fits" : "Free");
			cfg.window_scale = most;
			cfg_dirty = true;
			if (!most) return;
		}
		int w, h;
		window_target(cfg.window_scale, w, h);
		if (SDL_GetWindowFlags(win) & SDL_WINDOW_MAXIMIZED) { SDL_RestoreWindow(win); SDL_SyncWindow(win); }
		const float d = std::max(SDL_GetWindowPixelDensity(win), 0.25f);
		int pw = int(std::lround(w / d)), ph = int(std::lround(h / d));
		SDL_SetWindowSize(win, pw, ph);
		SDL_SyncWindow(win);
		int gw = 0, gh = 0;
		SDL_GetWindowSizeInPixels(win, &gw, &gh);
		if ((gw != w || gh != h) && gw > 0 && gh > 0) {   // (a fractional density's rounding: a point more or less)
			pw += gw < w ? 1 : gw > w ? -1 : 0;
			ph += gh < h ? 1 : gh > h ? -1 : 0;
			SDL_SetWindowSize(win, pw, ph);
			SDL_SyncWindow(win);
			SDL_GetWindowSizeInPixels(win, &gw, &gh);
		}
		win_expect_w = gw; win_expect_h = gh;
		win_set_w = pw; win_set_h = ph;
		exact_px = gw == w && gh == h;
		SDL_FlushEvent(SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED);   // (its own sizes on the way: not the player's resize)
		fprintf(stderr, "window size %dx: %d x %d pixels (%d x %d points, density %.2f)%s\n", cfg.window_scale, gw, gh, pw, ph, d,
		        exact_px ? "" : ": not the size asked, the picture as in a free window");
		gov_fresh();
	};
	apply_window_scale_ref = apply_window_scale;
	// (issue #21) the window's place and size kept in the settings as the player leaves them, in a window only (not
	// fullscreen; maximised: said so, the size under it kept); not for VF3_WINDOW's tests
	auto remember_window = [&] {
		if (fixed_window || is_fullscreen()) return;
		const SDL_WindowFlags fl = SDL_GetWindowFlags(win);
		if (fl & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_FULLSCREEN)) return;
		const bool mx = (fl & SDL_WINDOW_MAXIMIZED) != 0;
		int w = cfg.window_w, h = cfg.window_h, x = cfg.window_x, y = cfg.window_y;
		if (!mx || w <= 0) { SDL_GetWindowSize(win, &w, &h); SDL_GetWindowPosition(win, &x, &y); }   // (maximised from the first: its size then)
		if (w <= 0 || h <= 0) return;
		if (w == cfg.window_w && h == cfg.window_h && x == cfg.window_x && y == cfg.window_y && mx == cfg.window_max) return;
		cfg.window_w = w; cfg.window_h = h; cfg.window_x = x; cfg.window_y = y; cfg.window_max = mx;
		cfg_dirty = true;
	};
	auto set_window_scale = [&](int k) { cfg.window_scale = std::max(k, 0); cfg_dirty = true; apply_window_scale(); };
	auto set_fullscreen = [&](bool on) {
		if (on) exact_px = false;
		SDL_Rect b;
		if (on && !fs_win_on && fs_borderless() && SDL_GetDisplayBounds(SDL_GetDisplayForWindow(win), &b)) {
			if (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) { SDL_SetWindowFullscreen(win, false); SDL_SyncWindow(win); }
			fs_win_max = (SDL_GetWindowFlags(win) & SDL_WINDOW_MAXIMIZED) != 0;
			if (fs_win_max) { SDL_RestoreWindow(win); SDL_SyncWindow(win); }   // (the size under it, for the way back)
			SDL_GetWindowPosition(win, &fs_win_was.x, &fs_win_was.y);
			SDL_GetWindowSize(win, &fs_win_was.w, &fs_win_was.h);
			SDL_SetWindowBordered(win, false);
			SDL_SetWindowPosition(win, b.x, b.y);
			SDL_SetWindowSize(win, b.w, b.h + 1);
			fs_win_on = true;
			fprintf(stderr, "fullscreen: a borderless window, %d x %d%s\n", b.w, b.h + 1,
			        cfg.fs_window ? " (fullscreen_window)" : " (fullscreen_exclusive = 1 for the driver's own)");
		} else if (!on && fs_win_on) {
			SDL_SetWindowBordered(win, true);
			if (fs_win_was.w > 0) { SDL_SetWindowSize(win, fs_win_was.w, fs_win_was.h); SDL_SetWindowPosition(win, fs_win_was.x, fs_win_was.y); }
			if (fs_win_max) SDL_MaximizeWindow(win);
			fs_win_on = false;
		} else if (!fs_win_on) SDL_SetWindowFullscreen(win, on);
		SDL_SyncWindow(win); cfg.fullscreen = on; cfg_dirty = true; gov_fresh();
		if (!on) apply_window_scale();
	};
	if (cfg.fullscreen && fs_borderless()) { const bool d = cfg_dirty; set_fullscreen(true); cfg_dirty = d; }
	if (!fixed_window) apply_window_scale();   // (VF3_WINDOW's tests: the size they ask)
	int test_frames = 0;        // the test button held for these frames (the menu's Service menu; Start in the test menu)
	int service_frames = 0, test_mode_frames = 0;   // (Down in the test menu: the service button)
	bool test_pending = false, in_test = false, test_down_was = false, test_start_was = false;
	bool clock_reset = false;   // (the boot took its time: the frame clock starts again from now)
	// Reset (the menu, F3, leaving the test menu the PC way): the menu closes, a paused game unpauses, and the screen
	// goes black at once while the boot runs unseen, not the last picture held (as VF1's and VF2's)
	// a frame started, its first half run (smooth motion: Game::start_frame), with the inputs it was started with
	bool half = false;
	// (the started frame run on the game's own thread meanwhile, unless VF3_NO_EMU_THREAD: then its first half when
	// started, the rest when due)
	const bool emu_threaded = getenv("VF3_NO_EMU_THREAD") == nullptr;
	hotkey half_hk = hotkey::none;
	InputScript::Actions half_act;
	bool half_left = false;
	uint64_t half_ns = 0;   // (its first half's time, counted with the frame's)
	auto reset_game = [&] {
		// (never on a match's board, from its start: the host's settings booted, the same on both sides; a reset
		// there, or a setting changed, and the match goes out of step. end_match gives this player's back first.)
		if (nvram_away) { fprintf(stderr, "(no restart: an online match's board)\n"); return; }
		half = false;
		menu.close();   // (back to the game, as VF1's and VF2's)
		paused = pause_pending = false;
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		SDL_RenderPresent(ren);
		save_nvram();
		boot();
		test_frames = service_frames = test_mode_frames = 0;
		test_pending = in_test = false;
		fprintf(stderr, "the game restarted\n");
		clock_reset = true;
	};
	auto toggle_pause = [&] {
		if (paused) paused = false;
		else if (half) pause_pending = !pause_pending;
		else paused = true;
	};
	auto on_off = [](bool b) { return std::string(b ? tr::ON : tr::OFF); };
	auto wrap = [](int v, int n) { return (v % n + n) % n; };
	auto back_item = [&] { return menu_item{ tr::BACK, tr::BACK_HELP, {}, {}, [&] { menu.pop(); } }; };
	// Game > Language: the setting, and the menus made again in the language at once (the page it's on kept)
	std::function<void()> menus_relabelled;   // (set below, with the pages)
	auto language_choice = [&] { tr::choice c; tr::choice_from(cfg.language, c); return c; };
	auto set_language = [&](tr::choice c) {
		cfg.language = tr::choice_key(c);
		cfg_dirty = true;
		tr::set(tr::resolve(c));
		fprintf(stderr, "Game > Language: %s (the menus in %s)\n", cfg.language.c_str(), tr::code(tr::current()));
		menu.set_language();
		if (menus_relabelled) menus_relabelled();
	};
	// The free camera on or off (free_cam.h): never in a match of this player's own (watching one, yes), said once;
	// on, it starts at the game's camera, the 2D over the 3D hidden and the players' inputs held back from the game
	int fc_menu = -1;          // (Display > Free camera's choice, taken when the menu closes; -1: none)
	bool fc_grabbed = false;   // (the pointer captured for it)
	float fc_mouse[2] = {}, fc_wheel = 0;   // (the mouse's moves and the wheel's notches since the last pass)
	auto own_match = [&] { return online.playing() && !online.watching(); };
	auto set_freecam = [&](bool on, bool from_pad) {
		if (on == fc.on) return;
		if (on && own_match()) { menu.toast(tr::FREECAM_NOT_ONLINE); return; }
		fc.on = on;
		fc.anchored = false;
		game.builder.cull_off = on;
		fprintf(stderr, "the free camera: %s\n", on ? (from_pad ? "on (a pad)" : "on") : "off");
		if (on) {
			if (!fc_path.no_toast) menu.toast(from_pad ? tr::FREECAM_ON_PAD : tr::FREECAM_ON_KEYS);
			// (paused: the frame on show built again without the game's camera's culling, so all of the stage is there
			// to see; not while a frame's first half has run, the board then part way into the next)
			if (paused && !half && !online.playing()) {
				if (game.emu_thread.joinable()) game.job_wait();
				game.rebuild_view();
				fprintf(stderr, "the free camera: the paused frame built again, nothing culled\n");
			} else if (paused) fprintf(stderr, "the free camera: paused part way into a frame: the frame on show as culled for the game's camera\n");
		}
	};
	// Display's rows in three pages of their own, each a row of Display with what it's set to in a few words (a page
	// is 14 rows at most: menu.rcss): Picture, Quality, Screen filter and colours. Each row as it was.
	auto picture_page = [&] {
		menu_page p{ tr::D_PICTURE, "", {} };
		p.items.push_back({ tr::D_SHAPE, tr::D_SHAPE_HELP,
			[&] { return std::string(aspect_i ? ASPECT_NAMES[aspect_i] : tr::D_SHAPE_FIT.c_str()); },
			[&](int d) { set_shape(wrap(aspect_i + d, N_ASPECTS)); } });
		p.items.push_back({ tr::D_WINDOW_SIZE, tr::D_WINDOW_SIZE_HELP,
			[&] {
				if (cfg.window_scale <= 0) return std::string(tr::D_FREE);
				int w, h;
				window_target(cfg.window_scale, w, h);
				return tr::fill(is_fullscreen() ? tr::D_WINDOW_N_IN_WINDOW : tr::D_WINDOW_N, { { "n", std::to_string(cfg.window_scale) }, { "w", std::to_string(w) }, { "h", std::to_string(h) } });
			},
			[&](int d) { set_window_scale(wrap(cfg.window_scale + d, window_scale_most() + 1)); } });
		p.items.push_back({ tr::D_FULLSCREEN, tr::D_FULLSCREEN_HELP,
			[&] { return on_off(is_fullscreen()); },
			[&](int) { set_fullscreen(!is_fullscreen()); } });
#ifdef _WIN32
		p.items.push_back({ tr::D_FS_MODE, tr::D_FS_MODE_HELP,
			[&] { return std::string(fs_borderless() ? tr::D_BORDERLESS : tr::D_STANDARD); },
			[&](int) {
				const bool was = is_fullscreen();
				if (was) set_fullscreen(false);
				cfg.fs_exclusive = fs_borderless(); cfg_dirty = true;
				if (was) set_fullscreen(true);
				menu.refresh();
			} });
#endif
		p.items.push_back({ tr::D_HUD, tr::D_HUD_HELP,
			[&] { return on_off(cfg.hud); },
			[&](int) { cfg.hud = !cfg.hud; cfg_dirty = true; } });
		// Fighting Vipers 2's HUD spread to the edges of a picture wider than 4:3 (the drawing is in compose,
		// HudCut above). Either release: what was measured is the bands' depths and the timer's field on the
		// game's own 2D layer, and the two releases draw that layer the same (model3.cpp).
		if (m3::is_fv2(board.profile))
			p.items.push_back({ tr::D_WIDE_HUD, tr::D_WIDE_HUD_HELP,
				[&] { return on_off(cfg.wide_hud); },
				[&](int) { cfg.wide_hud = !cfg.wide_hud; cfg_dirty = true; },
				[&] { cfg.wide_hud = !cfg.wide_hud; cfg_dirty = true; } });
		p.items.push_back({ tr::D_SHOW_FPS, tr::D_SHOW_FPS_HELP,
			[&] { return on_off(cfg.show_fps); },
			[&](int) { cfg.show_fps = !cfg.show_fps; cfg_dirty = true; if (!cfg.show_fps) menu.set_fps(""); } });
		p.items.push_back(back_item());
		return p;
	};
	auto quality_page = [&] {
		menu_page p{ tr::D_QUALITY, "", {} };
		p.items.push_back({ tr::D_SCALE, tr::D_SCALE_HELP,
			[&] { return gov.scale_cut ? tr::fill(tr::D_SCALE_LOWERED, { { "n", std::to_string(chosen_scale()) }, { "now", std::to_string(scale) } }) : tr::fill(tr::N_X, { { "n", std::to_string(chosen_scale()) } }); },
			[&](int d) { set_scale(chosen_scale() + d); } });
		p.items.push_back({ tr::D_AA, tr::D_AA_HELP,
			[&] {
				const int k = aa_now();
				if (cfg.aa > 1 && k < cfg.aa) {   // (what it is for now, and why)
					const tr::text why = gov_aa_cut ? (cpu_cut_said.empty() ? tr::D_AA_NOW_BUSY : tr::D_AA_NOW_CPU) : tr::D_AA_NOW_SCALE;
					return tr::fill(why, { { "n", std::to_string(cfg.aa) }, { "now", k > 1 ? tr::fill(tr::N_X, { { "n", std::to_string(k) } }) : std::string(tr::OFF_LOWER) } });
				}
				return k > 1 ? tr::fill(tr::N_X, { { "n", std::to_string(k) } }) : std::string(tr::OFF);
			},
			[&](int d) { cfg.aa = std::clamp(cfg.aa + d, 1, 3); cfg_dirty = true; gov_fresh(); } });
		p.items.push_back({ tr::D_RENDERER, tr::D_RENDERER_HELP,
			[&] {
				const tr::text names[] = { tr::R3D_CPU, tr::R3D_GPU, tr::AUTO };
				if (gpu_crashed) return std::string(tr::D_R3D_CRASHED);
				if (cfg.renderer3d != r3d_mode || (gpu_rearmed && cfg.renderer3d != R3D_CPU)) return tr::fill(tr::D_R3D_NEXT_START, { { "what", names[cfg.renderer3d] } });
				if (r3d_mode == R3D_AUTO) return tr::fill(tr::AUTO_IS, { { "what", g3.on ? tr::R3D_GPU : tr::R3D_CPU } });
				if (r3d_mode == R3D_GPU && g3.failed) return std::string(tr::D_R3D_FAILED);
				return std::string(names[r3d_mode]);
			},
			[&](int d) {
				// (after a crashed start the first press only tries the GPU again, the setting kept: one press on to CPU
				// would have left it there)
				if (!gpu_crashed) {
					static const int ORDER[] = { R3D_AUTO, R3D_CPU, R3D_GPU };
					int i = 0;
					while (i < 2 && ORDER[i] != cfg.renderer3d) i++;
					cfg.renderer3d = ORDER[wrap(i + d, 3)];
				}
				cfg_dirty = true;
				gpu_rearmed = gpu_crashed || gpu_rearmed;
				gpu_crashed = false;
				cfg.gpu3d_failed.clear();   // (the player's choice: every GPU driver tried again from the next start, a crashed start too)
				SDL_RemovePath((data + "/gpu-start.crashed").c_str());
				menu.toast("");   // (its advice followed: the notice taken down)
			} });
#ifdef _WIN32
		p.items.push_back({ tr::D_DRIVER, tr::D_DRIVER_HELP,
			[&] { return std::string(cfg.graphics ? "Direct3D 12" : tr::D_DRIVER_AUTO.c_str()); },
			[&](int) {
				cfg.graphics = !cfg.graphics; cfg_dirty = true;
				SDL_RemovePath((data + "/gpu-start.crashed").c_str());   // (another driver: a crashed start tried again with it)
				gpu_rearmed = gpu_crashed || gpu_rearmed;
				gpu_crashed = false;
				cfg.gpu3d_failed.clear();   // (and the drivers' failures forgotten: they'd choose the order over this)
				menu.toast("");
			} });
#endif
		p.items.push_back({ tr::D_BG_FILTER, tr::D_BG_FILTER_HELP,
			[&] { return std::string(cfg.smooth_bg ? tr::D_SMOOTH : tr::OFF); },
			[&](int) { cfg.smooth_bg = !cfg.smooth_bg; cfg_dirty = true; SDL_SetTextureScaleMode(tex_below, cfg.smooth_bg ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST); } });
		p.items.push_back({ tr::D_TEXTURES, tr::D_TEXTURES_HELP,
			[&] { return std::string(cfg.sharp_textures ? tr::D_SHARP : tr::D_ARCADE); },
			[&](int) { cfg.sharp_textures = !cfg.sharp_textures; video::Raster::arcade_lod = !cfg.sharp_textures; cfg_dirty = true; } });
		p.items.push_back({ tr::D_SMOOTH_MOTION, tr::D_SMOOTH_MOTION_HELP,
			[&] { return cfg.smooth && gov.smooth_off ? std::string(tr::D_SMOOTH_BUSY) : on_off(cfg.smooth); },
			[&](int) { cfg.smooth = !cfg.smooth; cfg_dirty = true; gov_fresh(); } });
		p.items.push_back({ tr::D_VSYNC, tr::D_VSYNC_HELP,
			[&] { return on_off(cfg.vsync); },
			[&](int) {
				cfg.vsync = !cfg.vsync; cfg_dirty = true;
				const bool ok = SDL_SetRenderVSync(ren, cfg.vsync ? 1 : 0);
				fprintf(stderr, "Display > V-Sync: %s%s%s\n", cfg.vsync ? "on" : "off", ok ? "" : " (not taken: ", ok ? "" : (std::string(SDL_GetError()) + ")").c_str());
			} });
		p.items.push_back({ tr::D_FRAME_LIMIT, tr::D_FRAME_LIMIT_HELP,
			[&] {
				if (cfg.frame_limit == 0) return std::string(tr::OFF);
				if (cfg.frame_limit < 0) {
					const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
					return tr::fill(tr::D_FRAME_LIMIT_SCREEN, { { "n", std::to_string(int(std::lround(dm && dm->refresh_rate > 0 ? dm->refresh_rate : 60.0f))) } });
				}
				return std::to_string(cfg.frame_limit);
			},
			[&](int d) {
				static const int ORDER[] = { 0, 30, 60, 120, 144, -1 };
				int i = 0;
				while (i < 5 && ORDER[i] != cfg.frame_limit) i++;
				cfg.frame_limit = ORDER[wrap(i + d, 6)];
				cfg_dirty = true;
				fprintf(stderr, "Display > Frame limit: %d (0 none, -1 the screen's)\n", cfg.frame_limit);
			} });
		p.items.push_back(back_item());
		return p;
	};
	auto screen_page = [&] {
		menu_page p{ tr::D_SCREEN, "", {} };
		p.items.push_back({ tr::D_SCREEN_FILTER, tr::D_SCREEN_FILTER_HELP,
			[&] { const tr::text names[] = { tr::OFF, tr::D_SCANLINES, tr::D_CRT }; return std::string(names[cfg.filter]); },
			[&](int d) { cfg.filter = wrap(cfg.filter + d, 3); cfg_dirty = true; } });
		p.items.push_back({ tr::D_CRT_COLOURS, tr::D_CRT_COLOURS_HELP,
			[&] {
				const tr::text names[] = { tr::OFF, tr::CRT_SEGA, tr::CRT_SONY, tr::CRT_NTSC_JP, tr::CRT_NTSC_US, tr::CRT_PAL };
				static_assert(sizeof names / sizeof names[0] == crt::N_PRESETS, "a name for each of crt::PRESETS");
				return std::string(names[cfg.crt_colours]);
			},
			[&](int d) { cfg.crt_colours = wrap(cfg.crt_colours + d, crt::N_PRESETS); cfg_dirty = true; } });
		// (a renderer that can't do the CRT colours' pass: said in a line under each of its three rows, their values as set)
		auto not_with_renderer = [&] {
			static const bool test = getenv("VF3_TEST_CRT_FAILED") != nullptr;   // (tests: as a renderer that can't)
			return crt_on() && (crt_paint.failed() || test) ? std::string(tr::D_NOT_WITH_RENDERER) : std::string();
		};
		p.items.back().below = not_with_renderer;
		p.items.push_back({ tr::D_BRIGHTNESS, tr::D_BRIGHTNESS_HELP,
			[&] { return tr::fill(tr::N_PERCENT, { { "n", std::to_string(cfg.brightness) } }); },
			[&](int d) { cfg.brightness = std::clamp(cfg.brightness + 5 * d, crt::BRIGHT_MIN, crt::BRIGHT_MAX); cfg_dirty = true; } });
		p.items.back().below = not_with_renderer;
		p.items.push_back({ tr::D_GAMMA, tr::D_GAMMA_HELP,
			[&] { return tr::fill(tr::N_PERCENT, { { "n", std::to_string(cfg.gamma) } }); },
			[&](int d) { cfg.gamma = std::clamp(cfg.gamma + 5 * d, crt::GAMMA_MIN, crt::GAMMA_MAX); cfg_dirty = true; } });
		p.items.back().below = not_with_renderer;
		p.items.push_back(back_item());
		return p;
	};
	// (a list as a sentence has it, in the language: the pages' helps name their rows, the summaries their parts)
	auto listed = [](std::initializer_list<std::string> parts) {
		std::string out;
		for (const std::string &x : parts) if (!x.empty()) out = out.empty() ? x : tr::fill(tr::LIST_PAIR, { { "a", out }, { "b", x } });
		return out;
	};
	auto display_page = [&] {
		menu_page p{ tr::P_DISPLAY, "", {} };
		// Picture: its shape, and fullscreen or the window's size ("16:9, Fullscreen", "4:3, Window 2x")
		p.items.push_back({ tr::D_PICTURE,
#ifdef _WIN32
			listed({ tr::D_SHAPE, tr::D_WINDOW_SIZE, tr::D_FULLSCREEN, tr::D_FS_MODE, tr::D_HUD, tr::D_SHOW_FPS }),
#else
			listed({ tr::D_SHAPE, tr::D_WINDOW_SIZE, tr::D_FULLSCREEN, tr::D_HUD, tr::D_SHOW_FPS }),
#endif
			[&] {
				return listed({ std::string(aspect_i ? ASPECT_NAMES[aspect_i] : tr::D_SUM_FIT.c_str()),
				                is_fullscreen() ? std::string(tr::D_FULLSCREEN)
				                : cfg.window_scale > 0 ? tr::fill(tr::D_SUM_WINDOW_N, { { "n", std::to_string(cfg.window_scale) } }) : std::string(tr::D_SUM_WINDOW) });
			}, {}, [&] { menu.push(picture_page()); } });
		// Quality: the render scale, the antialiasing in use if any, and the 3D renderer drawing ("3x, AA 2x, GPU")
		p.items.push_back({ tr::D_QUALITY,
#ifdef _WIN32
			listed({ tr::D_SCALE, tr::D_AA, tr::D_RENDERER, tr::D_DRIVER, tr::D_BG_FILTER, tr::D_TEXTURES, tr::D_SMOOTH_MOTION, tr::D_VSYNC, tr::D_FRAME_LIMIT }),
#else
			listed({ tr::D_SCALE, tr::D_AA, tr::D_RENDERER, tr::D_BG_FILTER, tr::D_TEXTURES, tr::D_SMOOTH_MOTION, tr::D_VSYNC, tr::D_FRAME_LIMIT }),
#endif
			[&] {
				const int k = aa_now();
				return listed({ tr::fill(tr::N_X, { { "n", std::to_string(scale) } }),
				                k > 1 ? tr::fill(tr::D_SUM_AA, { { "n", tr::fill(tr::N_X, { { "n", std::to_string(k) } }) } }) : std::string(),
				                std::string(g3.on ? tr::R3D_GPU : tr::R3D_CPU) });
			}, {}, [&] { menu.push(quality_page()); } });
		// Screen filter and colours: the filter, and the CRT colours if on ("Scanlines", "Off, CRT colours")
		p.items.push_back({ tr::D_SCREEN, listed({ tr::D_SCREEN_FILTER, tr::D_CRT_COLOURS, tr::D_BRIGHTNESS, tr::D_GAMMA }),
			[&] {
				const tr::text names[] = { tr::OFF, tr::D_SCANLINES, tr::D_CRT };
				return listed({ std::string(names[cfg.filter]), cfg.crt_colours ? std::string(tr::D_CRT_COLOURS) : std::string() });
			}, {}, [&] { menu.push(screen_page()); } });
		p.items.push_back({ tr::D_FREECAM, tr::D_FREECAM_HELP,
			[&] { return own_match() ? std::string(tr::D_FREECAM_NOT_ONLINE) : on_off(fc_menu >= 0 ? fc_menu == 1 : fc.on); },
			[&](int) {
				if (own_match()) { menu.toast(tr::FREECAM_NOT_ONLINE); return; }   // (said, as F4 there)
				fc_menu = (fc_menu >= 0 ? fc_menu == 1 : fc.on) ? 0 : 1;
			} });
		// Imai Toonz Portraits. The swap is made in the VROM, and the game asks the hardware to upload those two
		// sheets from the VROM as it builds the select screen -- so a change is seen the next time it builds it,
		// not on a picture already standing in texture memory. No frame may be in flight while the bytes move,
		// which is what the wait is for; the menu has the game paused, but a thread can still be finishing one.
		auto toonz_flip = [&] {
			if (game.emu_thread.joinable()) game.job_wait();
			cfg.toonz = !cfg.toonz;
			cfg_dirty = true;
			if (cfg.toonz) fv2::replace_portraits_and_report(board.set, board.vrom, toonz_dir, stderr);
			else fv2::restore_portrait_sheets(board.set, board.vrom, sega_portraits);
			fprintf(stderr, "Display > Imai Toonz Portraits: %s\n", cfg.toonz ? "on" : "off");
		};
		if (m3::is_fv2(board.profile))   // (his game only, either release: the offsets are the shared VROM's)
			p.items.push_back({ tr::D_TOONZ, tr::D_TOONZ_HELP,
				[&] { return on_off(cfg.toonz); },
				[toonz_flip](int) { toonz_flip(); }, toonz_flip });
		p.items.push_back(back_item());
		return p;
	};
	auto sound_page = [&] {
		menu_page p{ tr::P_SOUND, "", {} };
		p.items.push_back({ tr::S_VOLUME, tr::S_VOLUME_HELP,
			[&] { return tr::fill(tr::N_PERCENT, { { "n", std::to_string(cfg.volume) } }); },
			[&](int d) {
				cfg.volume = std::clamp(cfg.volume + 10 * d, 0, 100); cfg_dirty = true;
				game.sound_do([&] { game.snd_gain(cfg.volume / 100.0); });
			} });
		p.items.push_back({ tr::S_MUSIC, tr::S_MUSIC_HELP,
			[&] { return tr::fill(tr::N_PERCENT, { { "n", std::to_string(cfg.music) } }); },
			[&](int d) {
				cfg.music = std::clamp(cfg.music + 10 * d, 0, 100); cfg_dirty = true;
				game.sound_do([&] { game.snd_volumes(cfg.music / 100.0f, cfg.effects / 100.0f); });
			} });
		p.items.push_back({ tr::S_EFFECTS, tr::S_EFFECTS_HELP,
			[&] { return tr::fill(tr::N_PERCENT, { { "n", std::to_string(cfg.effects) } }); },
			[&](int d) {
				cfg.effects = std::clamp(cfg.effects + 10 * d, 0, 100); cfg_dirty = true;
				game.sound_do([&] { game.snd_volumes(cfg.music / 100.0f, cfg.effects / 100.0f); });
			} });
		p.items.push_back(back_item());
		return p;
	};
	bool online_ready = false;   // (the identity for the handshake made: again after a cheat changes it)
	// Cheats (the main page's): Dural on the select (issue #12). With it on, the online version is the build's with "+dural":
	// such matches meet only each other (both sides then play her patches), and everyone else is unaffected
	auto cheats_page = [&] {
		menu_page p{ tr::P_CHEATS, "", {} };
		p.items.push_back({ tr::C_DURAL, tr::C_DURAL_HELP,
			[&] { return std::string(cfg.dural ? tr::ON : tr::OFF); },
			[&](int) {
				if (nvram_away || online.phase() != Online::Phase::off) return;
				cfg.dural = cfg.dural ? 0 : 1;
				cfg_dirty = true;
				online_ready = false;   // (the online version with it, or without)
				reset_game();
			} });
		// (inputs only, src/host/dural_stage.h: online it's what the other side plays too, so no version of its own)
		p.items.push_back({ tr::C_DURAL_STAGE, tr::C_DURAL_STAGE_HELP,
			[&] { return std::string(cfg.dural_stage ? tr::CTL_GUARD : tr::OFF); },
			[&](int) { cfg.dural_stage = cfg.dural_stage ? 0 : 1; cfg_dirty = true; } });
		p.items.push_back(back_item());
		return p;
	};
	// Game > Team Battle mode: online it's part of the version (1 vs 1 "+1v1"; 3 vs 3 the plain one, as v0.1.12's, which
	// starts 3 vs 3), so Random meets only the same mode and a room tells the other apart; not in an online match
	// The game's own byte (the profile's team_mode) kept as the player chose: written at once (a host's start blob,
	// sent with the menu open, carries it), and before each frame; changed by the game (the arcade's Service menu,
	// GAME ASSIGNMENTS), the choice follows it. Not on a match's board (the host's settings: online the same mode both sides)
	int team_written = -1;   // (the byte as written last: -1 none yet)
	auto team_mode_sync = [&] {
		const size_t o = size_t(board.profile->settings.team_mode), at = board.profile->settings.at + o;
		if (!o || nvram_away || board.backup.size() <= at) return;
		if (game.emu_thread.joinable()) game.job_wait();
		const int byte = board.backup[at], want = cfg.tb_one ? 1 : 0;
		if (team_written >= 0 && byte != team_written && (byte == 0 || byte == 1)) {   // (the game's change: taken)
			cfg.tb_one = byte == 1;
			cfg_dirty = true;
			online_ready = false;
			fprintf(stderr, "Team Battle mode: %s, as the arcade's settings have it\n", byte ? "1 vs 1" : "3 vs 3");
		} else if (byte != want) board.backup[at] = uint8_t(want);
		team_written = cfg.tb_one ? 1 : 0;
	};
	auto tb_mode_flip = [&] {
		if (nvram_away || online.phase() != Online::Phase::off) return;
		cfg.tb_one = !cfg.tb_one;
		cfg_dirty = true;
		online_ready = false;
		team_written = -1;   // (the player's choice: written over the byte, not taken from it)
		team_mode_sync();
	};
	auto game_page = [&] {
		menu_page p{ tr::P_GAME, "", {} };
		p.items.push_back({ tr::G_LANGUAGE, tr::G_LANGUAGE_HELP,
			[&] {
				const tr::choice c = language_choice();
				return c.automatic() ? tr::fill(tr::LANG_AUTO_IS, { { "lang", tr::info(tr::system()).name } }) : tr::choice_name(c);
			},
			[&](int d) { set_language(tr::step(language_choice(), d)); } });
		p.items.push_back({ tr::G_PLAY_STYLE, tr::G_PLAY_STYLE_HELP,
			[&] { return std::string(cfg.arcade ? tr::G_ARCADE : tr::G_PC); },
			[&](int) { if (nvram_away) return; cfg.arcade = !cfg.arcade; g_pc_mode = !cfg.arcade; cfg_dirty = true; reset_game(); } });
		p.items.push_back({ tr::G_RESET, tr::G_RESET_HELP,
			{}, {}, [&] { reset_game(); } });
		if (programs.size() > 1) {   // (the zips hold both: Revision D and Team Battle)
			// (Left, Right or Enter: the other version, asked first: the switch restarts the game)
			auto ask = [&] {
				if (nvram_away || online.phase() != Online::Phase::off) return;   // (not in an online match)
				const m3::Profile *other = nullptr;
				for (const auto &pr : programs) if (pr.first != board.profile) other = pr.first;
				if (!other) return;
				menu_page q{ tr::fill(tr::G_SWITCH_Q, { { "game", other->name } }), "", {} };
				q.items.push_back({ tr::G_SWITCH_RESTART, tr::fill(tr::G_SWITCH_RESTART_HELP, { { "game", other->name } }), {}, {},
					[&, other] {
						cfg.game = other->set;
						cfg_dirty = true;
						fprintf(stderr, "Game > Version: %s, the game starts again\n", other->title);
						restart = true;
						running = false;
					} });
				q.items.push_back({ tr::CANCEL, tr::fill(tr::G_STAY_IN, { { "game", board.profile->name } }), {}, {}, [&] { menu.pop(); } });
				q.start = 1;   // (Cancel: a press too many changes nothing)
				menu.push(q);
			};
			p.items.push_back({ tr::G_VERSION, tr::G_VERSION_HELP,
				[&] { return std::string(board.profile == &m3::VF3_TB ? "Team Battle" : board.profile->name); },   // (the games' names)
				[ask](int) { ask(); }, ask });
		}
		else if (board.profile == &m3::VF3_REV_D) {   // (Team Battle not found beside it: a way to add it)
			p.items.push_back({ tr::G_ADD_TB, tr::G_ADD_TB_HELP,
				[&] { return add_pick ? std::string(tr::G_CHOOSING) : std::string("vf3tb.zip"); },
				{},
				[&] {
					if (add_pick || nvram_away || online.phase() != Online::Phase::off) return;
					add_error.clear();
					add_pick = std::make_unique<zip_pick>();
					static std::string filter_name;   // (kept: the dialog reads it later)
					filter_name = tr::G_ZIP_FILTER;
					static SDL_DialogFileFilter filters[] = { { "", "zip" } };
					filters[0].name = filter_name.c_str();
					SDL_ShowOpenFileDialog([](void *ud, const char *const *list, int) {
						auto *c = static_cast<zip_pick *>(ud);
						if (!list) c->failed = true;
						else for (; *list; list++) c->files.push_back(*list);
						c->done.store(true, std::memory_order_release);
					}, add_pick.get(), win, filters, 1, nullptr, false);
				} });
			p.items.back().below = [&] { return add_error.str(); };   // (why the last try didn't add it: under the row, whole)
		}
		if (board.profile == &m3::VF3_TB)
			p.items.push_back({ tr::G_TB_MODE, tr::G_TB_MODE_HELP,
				[&] { return std::string(cfg.tb_one ? tr::G_1V1 : tr::G_3V3); },
				[&](int) { tb_mode_flip(); }, [&] { tb_mode_flip(); } });
		// (Fighting Vipers 2's hidden fighters were a row HERE until the 2026-11-14. They are a row of the
		// Versus page now, where the match they change is chosen -- Frederic's, and the page is reachable
		// without starting anything, so turning them off for an arcade game means opening Versus and backing
		// out of it again. One row in one place: two would be two states of one patch.)
		p.items.push_back({ tr::G_LOG, tr::G_LOG_HELP,
			[&] { return on_off(cfg.log); }, [&](int) { cfg.log = !cfg.log; cfg_dirty = true; }, [&] { cfg.log = !cfg.log; cfg_dirty = true; } });
		p.items.push_back(back_item());
		return p;
	};
	// The arcade's own settings (its test menu's GAME ASSIGNMENTS), read and written where the game keeps them in the
	// backup RAM: a byte each at 0x1E000 on (the profile's settings; found by changing each in the test menu), the
	// energies 32-bit. The game reads them as it starts: a change restarts it when the menu closes (as VF2's), if
	// they differ from when their page opened (a value stepped there and back, or at its limit, doesn't).
	std::vector<uint8_t> arcade_before;   // (empty: the page not opened since the menu last closed)
	auto arcade_bytes = [&] { if (game.emu_thread.joinable()) game.job_wait(); const size_t at = board.profile->settings.at; return std::vector<uint8_t>(board.backup.begin() + at, board.backup.begin() + at + 0x40); };
	auto arcade_page = [&] {
		menu_page p{ tr::P_ARCADE, "", {} };
		const m3::Profile::Settings &set = board.profile->settings;
		auto at = [&, base = set.at](int o) -> uint8_t & { return board.backup[base + size_t(o)]; };   // (kept by the page's items)
		auto choice = [&](tr::text label, const std::string &help, int o, int lo, int hi, std::function<std::string(int)> name) {
			p.items.push_back({ label, help,
				[at, o, lo, hi, name] { const int v = at(o); return v < lo || v > hi ? std::string("-") : name(v); },
				[&, at, o, lo, hi](int d) {
					const int v = at(o);
					if (v < lo || v > hi || nvram_away) return;   // (not the host's settings, a match's)
					at(o) = uint8_t(std::clamp(v + d, lo, hi));
				} });
		};
		auto energy = [&](tr::text label, tr::text help, int o, int lo, int hi) {
			auto get = [at, o] { return int(at(o)) << 24 | int(at(o + 1)) << 16 | int(at(o + 2)) << 8 | int(at(o + 3)); };
			p.items.push_back({ label, help,
				[get, lo, hi] { const int v = get(); return v < lo || v > hi ? std::string("-") : std::to_string(v); },
				[&, at, get, o, lo, hi](int d) {
					const int v = get();
					if (v < lo || v > hi || nvram_away) return;
					const int n = std::clamp(v + 10 * d, lo, hi);
					for (int i = 0; i < 4; i++) at(o + i) = uint8_t(n >> (24 - 8 * i));
				} });
		};
		static const tr::text DIFFICULTY[] = { tr::A_EASY, tr::A_NORMAL, tr::A_HARD, tr::A_HARDEST };
		static const tr::text COUNTRY[] = { tr::A_JAPAN, tr::A_USA, tr::A_EXPORT, tr::A_ASIA };
		choice(tr::A_DIFFICULTY, tr::A_DIFFICULTY_HELP, set.difficulty, 0, 3, [](int v) { return std::string(DIFFICULTY[v]); });
		choice(tr::A_ROUNDS_CPU, tr::A_ROUNDS_CPU_HELP, set.rounds_cpu, 2, 5, [](int v) { return std::to_string(v); });
		choice(tr::A_ROUNDS_VS, tr::A_ROUNDS_VS_HELP, set.rounds_vs, 2, 5, [](int v) { return std::to_string(v); });
		energy(tr::A_ENERGY_CPU, tr::A_ENERGY_CPU_HELP, set.energy_cpu, 160, 360);
		energy(tr::A_ENERGY_VS, tr::A_ENERGY_VS_HELP, set.energy_vs, 180, 400);
		// (the test menu's names: Team Battle's four, Revision D's first two; found setting the byte to each)
		static const tr::text STAGE_SELECT[] = { tr::A_CHALLENGER, tr::OFF, tr::A_VARIABLE, tr::A_FULL };
		const bool tb = board.profile == &m3::VF3_TB;
		choice(tr::A_STAGE_SELECT, tb ? tr::A_STAGE_SELECT_HELP_TB : tr::A_STAGE_SELECT_HELP,
		       set.stage_select, 0, tb ? 3 : 1, [](int v) { return std::string(STAGE_SELECT[v]); });
		if (board.profile == &m3::VF3_REV_D)
			p.items.push_back({ tr::A_CPU_ORDER, tr::A_CPU_ORDER_HELP,
				[&] { return std::string(cfg.random_order ? tr::A_RANDOM : tr::A_THE_GAMES); },
				[&](int) { cfg.random_order = !cfg.random_order; cfg_dirty = true; } });
		choice(tr::A_DEMO_SOUND, tr::A_DEMO_SOUND_HELP, set.demo_sound, 0, 1, [&](int v) { return on_off(v == 0); });
		choice(tr::A_COUNTRY, tr::A_COUNTRY_HELP, set.country, 0, 3,
			[](int v) { return std::string(COUNTRY[v]); });
		if (board.profile->debug_flags)   // (Model3::debug_mode: offline only, never in an online match; settings.ini keeps its cheat_debug_mode key)
			p.items.push_back({ tr::A_DEBUG, tr::A_DEBUG_HELP,
				[&] { return std::string(cfg.debug_mode ? tr::ON : tr::OFF); },
				[&](int) {
					if (nvram_away || online.phase() != Online::Phase::off) return;
					cfg.debug_mode = !cfg.debug_mode;
					cfg_dirty = true;
					// (off: the game as from a start, exactly: the board powered on, the PowerPC's registers too, which
					// a restart keeps, and the boot without it: boot)
					if (game.emu_thread.joinable()) game.job_wait();
					board.power_on();
					reset_game();
				} });
		p.items.push_back({ tr::A_SERVICE, tr::A_SERVICE_HELP,
			{}, {}, [&] { menu.close(); paused = pause_pending = false; test_pending = true; } });
		p.items.push_back(back_item());
		return p;
	};
	// The controls' names in the language on (CONTROL_NAMES: the log's and the settings' English), and a pad button's
	auto control_name = [](int a) -> std::string {
		static const tr::text names[C_COUNT] = { tr::CTL_UP, tr::CTL_DOWN, tr::CTL_LEFT, tr::CTL_RIGHT, tr::CTL_GUARD, tr::CTL_PUNCH, tr::CTL_KICK,
			tr::CTL_ESCAPE, tr::CTL_GUARD_PUNCH, tr::CTL_PUNCH_KICK, tr::CTL_GUARD_KICK, tr::CTL_ALL_THREE, tr::CTL_START, tr::CTL_COIN, tr::CTL_MENU };
		return a >= 0 && a < C_COUNT ? std::string(names[a]) : std::string();
	};
	auto pad_label = [](int code) -> std::string {   // (the buttons' printed names as they are: A, B, LB, Start, View)
		switch (code) {
		case SDL_GAMEPAD_BUTTON_LEFT_STICK: return tr::PAD_LEFT_STICK;
		case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return tr::PAD_RIGHT_STICK;
		case SDL_GAMEPAD_BUTTON_TOUCHPAD: return tr::PAD_TOUCHPAD;
		case SDL_GAMEPAD_BUTTON_DPAD_UP: return tr::PAD_DPAD_UP;
		case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return tr::PAD_DPAD_DOWN;
		case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return tr::PAD_DPAD_LEFT;
		case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return tr::PAD_DPAD_RIGHT;
		default: return player_controls::pad_label(code);
		}
	};
	auto key_name = [](SDL_Scancode k) {
		if (!k) return std::string("-");
		const char *n = SDL_GetScancodeName(k);   // (the keys' own names, as they're printed: not translated)
		return n && *n ? std::string(n) : tr::fill(tr::CTL_KEY_N, { { "n", std::to_string(int(k)) } });
	};
	auto pad_name = [&](int p) {
		const std::string &c = cfg.ctl[p].pad_choice;
		const char *nm = pads[p] ? SDL_GetGamepadName(pads[p]) : nullptr;
		std::string now = pads[p] ? (nm && *nm ? nm : tr::CTL_GAMEPAD.c_str()) : "";
		if (c == "none") return std::string(tr::CTL_NONE);
		if (c == "auto") return now.empty() ? std::string(tr::CTL_ANY_PAD_NONE) : tr::fill(tr::CTL_ANY_PAD, { { "pad", now } });
		return now.empty() ? std::string(tr::CTL_CHOSEN_PAD_GONE) : now;
	};
	auto cycle_pad = [&](int p, int d) {
		std::vector<std::string> opts = { "auto" };
		int n = 0;
		SDL_JoystickID *ids = SDL_GetGamepads(&n);
		for (int i = 0; i < n; i++) opts.push_back(guid_of(ids[i]));
		SDL_free(ids);
		opts.push_back("none");
		auto it = std::find(opts.begin(), opts.end(), cfg.ctl[p].pad_choice);
		int i = it == opts.end() ? 0 : int(it - opts.begin());
		cfg.ctl[p].pad_choice = opts[wrap(i + d, int(opts.size()))];
		if (cfg.ctl[p].pad_choice != "auto" && cfg.ctl[p].pad_choice != "none" && cfg.ctl[1 - p].pad_choice == cfg.ctl[p].pad_choice)
			cfg.ctl[1 - p].pad_choice = "auto";
		cfg_dirty = true;
		open_pads();
	};
	// (slot 0 a control's key or button, 1 its second: Controls > Second keys, Second pad buttons)
	auto key_of = [&](int p, int slot, int a) -> SDL_Scancode & { return slot ? cfg.ctl[p].key2[a] : cfg.ctl[p].key[a]; };
	auto pad_of = [&](int p, int slot, int a) -> int & { return slot ? cfg.ctl[p].pad2[a] : cfg.ctl[p].pad[a]; };
	// A player's keys: the directions, the buttons, Start, Coin and Menu; the four combinations (Guard + Punch and
	// the rest) on a page of their own from it, Button combinations (15 rows and Back were more than a page's 14)
	std::function<menu_page(int, int, bool)> keys_page = [&](int p, int slot, bool combos) {
		menu_page pg{ combos ? tr::CTL_COMBOS : slot ? (p ? tr::P_P2_KEYBOARD2 : tr::P_P1_KEYBOARD2) : (p ? tr::P_P2_KEYBOARD : tr::P_P1_KEYBOARD), "", {} };
		for (int a = 0; a < C_COUNT; a++) {
			const bool combo = a >= C_GUARD_PUNCH && a <= C_ALL_THREE;
			if (!combos && a == C_GUARD_PUNCH)
				pg.items.push_back({ tr::CTL_COMBOS, tr::fill(tr::CTL_COMBOS_HELP, { { "list", listed({ control_name(C_GUARD_PUNCH), control_name(C_PUNCH_KICK), control_name(C_GUARD_KICK), control_name(C_ALL_THREE) }) } }),
					{}, {}, [&, p, slot] { menu.push(keys_page(p, slot, true)); } });
			if (combo != combos) continue;
			pg.items.push_back({ control_name(a), a == C_COIN ? tr::CTL_KEY_HELP_COIN : a == C_MENU ? tr::CTL_KEY_HELP_MENU : tr::CTL_KEY_HELP,
				[&, p, slot, a] { return key_name(key_of(p, slot, a)); }, {},
				[&, p, slot, a] {
					menu.capture(tr::fill(p ? tr::CTL_PRESS_KEY_P2 : tr::CTL_PRESS_KEY_P1, { { "control", control_name(a) } }),
						[&, p, slot, a](const SDL_Event &e) {
							if (e.type != SDL_EVENT_KEY_DOWN) return false;
							const SDL_Scancode k = e.key.scancode == SDL_SCANCODE_BACKSPACE || e.key.scancode == SDL_SCANCODE_DELETE ? SDL_SCANCODE_UNKNOWN : e.key.scancode;
							static const SDL_Scancode RESERVED[] = { SDL_SCANCODE_P, SDL_SCANCODE_TAB, SDL_SCANCODE_F3, SDL_SCANCODE_F4,
								SDL_SCANCODE_F5, SDL_SCANCODE_F9, SDL_SCANCODE_F6, SDL_SCANCODE_F11, SDL_SCANCODE_F12 };
							for (SDL_Scancode r : RESERVED) if (k == r) return false;
							for (const auto &sk : SYS_KEYS) if (k == sk.key) return false;
							// (a key does one thing: taken from wherever else it was, either player's, first or second)
							if (k) for (auto &c : cfg.ctl) { for (auto &x : c.key) if (x == k) x = SDL_SCANCODE_UNKNOWN; for (auto &x : c.key2) if (x == k) x = SDL_SCANCODE_UNKNOWN; }
							key_of(p, slot, a) = k;
							cfg_dirty = true;
							return true;
						});
				}, false, [&, p, slot, a] { key_of(p, slot, a) = SDL_SCANCODE_UNKNOWN; cfg_dirty = true; } });
		}
		pg.items.push_back(back_item());
		return pg;
	};
	auto pad_buttons_page = [&](int p, int slot) {
		menu_page pg{ slot ? (p ? tr::P_P2_PAD2 : tr::P_P1_PAD2) : (p ? tr::P_P2_PAD : tr::P_P1_PAD), "", {} };
		for (int a = C_GUARD; a < C_COUNT; a++)
			pg.items.push_back({ control_name(a), a == C_COIN ? tr::CTL_PADB_HELP_COIN : a == C_MENU ? tr::CTL_PADB_HELP_MENU : tr::CTL_PADB_HELP,
				[&, p, slot, a] { return pad_label(pad_of(p, slot, a)); }, {},
				[&, p, slot, a] {
					// (View is the first Coin's or Menu's alone: a second button never takes it, it's the menu's hotkeys)
					const bool view_ok = a >= C_COIN && !slot;
					menu.capture(tr::fill(view_ok ? (p ? tr::CTL_PRESS_PAD_P2 : tr::CTL_PRESS_PAD_P1) : (p ? tr::CTL_PRESS_PAD_VIEW_P2 : tr::CTL_PRESS_PAD_VIEW_P1), { { "control", control_name(a) } }),
						[&, p, slot, a, view_ok](const SDL_Event &e) {
							int code = PAD_NONE;
							if (e.type == SDL_EVENT_KEY_DOWN) {
								if (e.key.scancode != SDL_SCANCODE_DELETE && e.key.scancode != SDL_SCANCODE_BACKSPACE) return false;
								pad_of(p, slot, a) = PAD_NONE;
								cfg_dirty = true;
								return true;
							}
							if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
								// View: keep it (View is for the menu's hotkeys, not moves), unless it's for Coin or Menu
								if (e.gbutton.button == SDL_GAMEPAD_BUTTON_BACK && !view_ok) return true;
								code = e.gbutton.button;
							} else if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && e.gaxis.value > 16000 &&
									   (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER))
								code = e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? PAD_LT : PAD_RT;
							else return false;
							// (a button does one thing for a player: taken from wherever else it was, first or second)
							for (int b = C_GUARD; b < C_COUNT; b++) {
								if (cfg.ctl[p].pad[b] == code) cfg.ctl[p].pad[b] = PAD_NONE;
								if (cfg.ctl[p].pad2[b] == code) cfg.ctl[p].pad2[b] = PAD_NONE;
							}
							pad_of(p, slot, a) = code;
							cfg_dirty = true;
							return true;
						});
				}, false, [&, p, slot, a] { pad_of(p, slot, a) = PAD_NONE; cfg_dirty = true; } });
		pg.items.push_back(back_item());
		return pg;
	};
	// Set up buttons: each of the game's controls asked for in turn, read from the pad's own joystick (its buttons,
	// hats and axes as they are, not through its mapping), and a mapping made of them for its GUID (as SDL's database's):
	// the directions the d-pad, Guard Punch Kick Escape X A B Y (the Pad buttons' defaults, set back to them) and Start,
	// Menu on View (the menu's own button, tapped), the buttons left over LB RB LT RT and the rest (for the combinations), a
// pad's left stick kept where it rests in the middle and wasn't pressed for something else. Kept in settings.ini (pad_mapping), so a
	// DirectInput stick's own layout, whatever it is, works from then on. Esc stops; Delete skips one (a stick
	// without it); 10 s with nothing pressed stops too.
	struct setup_step { const char *name, *target; int action; };
	static const setup_step SETUP_STEPS[] = {
		{ "Up", "dpup", -1 }, { "Down", "dpdown", -1 }, { "Left", "dpleft", -1 }, { "Right", "dpright", -1 },
		{ "Guard", "x", C_GUARD }, { "Punch", "a", C_PUNCH }, { "Kick", "b", C_KICK }, { "Escape", "y", C_ESCAPE },
		{ "Start", "start", C_START }, { "Menu (View or Select; Start again if it has none)", "back", -1 } };
	constexpr int N_SETUP = int(sizeof SETUP_STEPS / sizeof SETUP_STEPS[0]);
	constexpr int SETUP_START = N_SETUP - 2, SETUP_FIRST_BUTTON = 4;   // (Start's step, Menu after it; Guard's the first button's)
	static_assert(N_SETUP == 10, "SETUP_START, SETUP_FIRST_BUTTON and the Pad buttons' CODE follow SETUP_STEPS");
	struct {
		int player = -1;            // the player whose pad's being set up (-1: none)
		SDL_Joystick *joy = nullptr;
		int step = 0;
		bool wait_release = true;   // (the press before, or the button that chose Set up buttons, let go first)
		uint64_t since = 0;         // (SDL_GetTicks: the prompt's, for its time out)
		bool skip = false;          // (Delete: this one skipped)
		std::vector<std::string> got;   // each prompt's input, as a mapping has it ("b3", "h0.1", "-a1"; empty: skipped)
		std::vector<Sint16> rest;   // the axes as they were at the start (a trigger's rest is one end)
		std::string orig;           // the pad's mapping before (what of it isn't pressed for something else is kept)
	} setup;
	auto setup_end = [&] {
		if (setup.joy) SDL_CloseJoystick(setup.joy);
		setup.joy = nullptr;
		setup.player = -1;
	};
	auto setup_prompt = [&] {
		const int p = setup.player;
		static const tr::text SETUP_NAMES[] = { tr::CTL_UP, tr::CTL_DOWN, tr::CTL_LEFT, tr::CTL_RIGHT, tr::CTL_GUARD, tr::CTL_PUNCH, tr::CTL_KICK, tr::CTL_ESCAPE,
			tr::CTL_START, tr::SETUP_MENU_STEP };
		static_assert(sizeof SETUP_NAMES / sizeof SETUP_NAMES[0] == N_SETUP, "a name for each of SETUP_STEPS");
		menu.capture(tr::fill(tr::SETUP_PRESS, { { "button", SETUP_NAMES[setup.step] }, { "player", std::to_string(p + 1) }, { "n", std::to_string(setup.step + 1) }, { "of", std::to_string(N_SETUP) } }),
			[&](const SDL_Event &e) {   // (the pad's own events are swallowed meanwhile: what counts is read below)
				if (e.type == SDL_EVENT_KEY_DOWN && (e.key.scancode == SDL_SCANCODE_DELETE || e.key.scancode == SDL_SCANCODE_BACKSPACE)) setup.skip = true;
				return false;
			},
			[&] { setup_end(); fprintf(stderr, "set up buttons: stopped\n"); });
	};
	auto setup_start = [&](int p) {
		if (!pads[p]) { menu.toast(tr::SETUP_NO_PAD); return; }
		setup_end();
		setup.joy = SDL_OpenJoystick(SDL_GetGamepadID(pads[p]));   // (a reference of its own: pads are opened again as they come and go)
		if (!setup.joy) { menu.toast(tr::SETUP_UNREADABLE); return; }
		setup.player = p;
		setup.step = 0;
		setup.wait_release = true;
		setup.skip = false;
		setup.since = SDL_GetTicks();
		setup.got.clear();
		setup.rest.clear();
		if (char *om = SDL_GetGamepadMapping(pads[p])) { setup.orig = om; SDL_free(om); } else setup.orig.clear();
		for (int a = 0; a < SDL_GetNumJoystickAxes(setup.joy); a++) setup.rest.push_back(SDL_GetJoystickAxis(setup.joy, a));
		fprintf(stderr, "set up buttons: player %d, %s (%s): %d buttons, %d hats, %d axes\n", p + 1, SDL_GetJoystickName(setup.joy),
		        joystick_guid(SDL_GetJoystickID(setup.joy)).c_str(), SDL_GetNumJoystickButtons(setup.joy), SDL_GetNumJoystickHats(setup.joy),
		        SDL_GetNumJoystickAxes(setup.joy));
		setup_prompt();
	};
	auto forget_mapping = [&](const std::string &guid) {   // (settings.ini's pad_mapping for that GUID: true if there was one)
		auto &all = cfg.pad_mappings;
		const size_t was = all.size();
		all.erase(std::remove_if(all.begin(), all.end(), [&](const std::string &o) { return o.compare(0, o.find(','), guid) == 0; }), all.end());
		return all.size() != was;
	};
	auto setup_finish = [&] {
		SDL_Joystick *j = setup.joy;
		const int p = setup.player;
		const std::string guid = joystick_guid(SDL_GetJoystickID(j));
		std::string m = guid + "," + mapping_name(SDL_GetJoystickName(j)) + ",";
		std::set<std::string> targets, sources;   // (what's mapped, and from what: an axis without its sign)
		auto source = [](std::string v) {   // (an axis's sign and SDL's ~ for one turned round off)
			if (v.size() > 1 && (v[0] == '+' || v[0] == '-')) v.erase(0, 1);
			if (!v.empty() && v.back() == '~') v.pop_back();
			return v;
		};
		auto add = [&](const std::string &t, const std::string &v) { m += t + ":" + v + ","; targets.insert(t); sources.insert(source(v)); };
		for (size_t i = 0; i < setup.got.size(); i++)
			if (!setup.got[i].empty()) add(SETUP_STEPS[i].target, setup.got[i]);
		// the pad's own mapping where it doesn't clash: a pad's triggers, sticks and the rest kept as they were
		for (size_t at = setup.orig.find(',', setup.orig.find(',') + 1); at != std::string::npos && at + 1 < setup.orig.size();) {
			const size_t end = setup.orig.find(',', at + 1);
			const std::string f = setup.orig.substr(at + 1, end == std::string::npos ? std::string::npos : end - at - 1);
			at = end;
			const size_t colon = f.find(':');
			if (colon == std::string::npos || f.compare(0, colon, "platform") == 0 || f.compare(0, colon, "crc") == 0) continue;
			const std::string t = f.substr(0, colon), v = f.substr(colon + 1);
			if (!targets.count(t) && !sources.count(source(v))) add(t, v);
		}
		if (!targets.count("leftx") && !sources.count("a0") && !sources.count("a1") && setup.rest.size() >= 2 &&
		    std::abs(int(setup.rest[0])) < 8000 && std::abs(int(setup.rest[1])) < 8000) {
			add("leftx", "a0");
			add("lefty", "a1");
		}
		static const char *const EXTRA[] = { "leftshoulder", "rightshoulder", "lefttrigger", "righttrigger", "misc1", "paddle1", "paddle2", "paddle3", "paddle4" };
		size_t x = 0;
		for (int b = 0; b < SDL_GetNumJoystickButtons(j); b++) {
			if (sources.count("b" + std::to_string(b))) continue;
			while (x < std::size(EXTRA) && targets.count(EXTRA[x])) x++;
			if (x == std::size(EXTRA)) break;
			add(EXTRA[x], "b" + std::to_string(b));
		}
		setup_end();
		menu.end_capture();
		// (a mapping given before ours with more say, as Steam's SDL_GAMECONTROLLERCONFIG, keeps its place: not taken)
		const int added = SDL_AddGamepadMapping(m.c_str());
		char *now = added < 0 ? nullptr : SDL_GetGamepadMappingForGUID(SDL_StringToGUID(guid.c_str()));
		const std::string body = m.substr(guid.size() + 1, m.size() - guid.size() - 2);   // (the name and the fields, no last comma)
		const bool taken = now && std::string(now).find(body) != std::string::npos;
		if (now) SDL_free(now);
		if (!taken) {
			fprintf(stderr, "set up buttons: the mapping wasn't taken (%s): %s\n", added < 0 ? SDL_GetError() : "another, from Steam or SDL_GAMECONTROLLERCONFIG, decides", m.c_str());
			menu.toast(added < 0 ? tr::SETUP_FAILED : tr::SETUP_STEAM);
			return;
		}
		fprintf(stderr, "set up buttons: %s\n", m.c_str());
		g_stick_guids.erase(guid);   // (the player's own now: an Any pad like any other)
		forget_mapping(guid);
		cfg.pad_mappings.push_back(m);
		// the Pad buttons back on what was pressed for them (each code taken from whatever else had it), for this player
		// and the other if theirs is the same kind of pad (a mapping is a GUID's: two identical sticks share it)
		static const int CODE[] = { SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_START };
		for (int q = 0; q < 2; q++) {
			if (q != p && !(pads[q] && joystick_guid(SDL_GetGamepadID(pads[q])) == guid)) continue;
			for (int i = SETUP_FIRST_BUTTON; i <= SETUP_START && i < int(setup.got.size()); i++) {
				if (setup.got[i].empty()) continue;
				const int code = CODE[i - SETUP_FIRST_BUTTON];
				for (int b = C_GUARD; b < C_COUNT; b++) {
					if (cfg.ctl[q].pad[b] == code) cfg.ctl[q].pad[b] = PAD_NONE;
					if (cfg.ctl[q].pad2[b] == code) cfg.ctl[q].pad2[b] = PAD_NONE;
				}
				cfg.ctl[q].pad[SETUP_STEPS[i].action] = code;
			}
		}
		cfg_dirty = true;
		menu.refresh();
		menu.toast(pads[1 - p] && joystick_guid(SDL_GetGamepadID(pads[1 - p])) == guid
		           ? tr::fill(tr::SETUP_DONE_BOTH, { { "player", std::to_string(p + 1) }, { "other", std::to_string(2 - p) } })
		           : tr::fill(tr::SETUP_DONE, { { "player", std::to_string(p + 1) } }));
	};
	// each pass of the loop while it's on: the joystick's state read (SDL updates it as the events are polled)
	auto setup_poll = [&] {
		if (setup.player < 0) return;
		SDL_Joystick *j = setup.joy;
		if (!menu.capturing() || !SDL_JoystickConnected(j)) {
			const bool gone = menu.capturing();
			setup_end();
			if (gone) { menu.end_capture(); menu.toast(tr::SETUP_DISCONNECTED); }
			return;
		}
		const int nb = SDL_GetNumJoystickButtons(j), nh = SDL_GetNumJoystickHats(j), na = std::min(SDL_GetNumJoystickAxes(j), int(setup.rest.size()));
		std::string in;   // the first input pressed now, as a mapping has it
		bool any = false;
		for (int b = 0; b < nb; b++)
			if (SDL_GetJoystickButton(j, b)) { any = true; if (in.empty()) in = "b" + std::to_string(b); }
		for (int h = 0; h < nh; h++) {
			const Uint8 v = SDL_GetJoystickHat(j, h);
			if (v == SDL_HAT_CENTERED) continue;
			any = true;
			if (in.empty() && (v == SDL_HAT_UP || v == SDL_HAT_RIGHT || v == SDL_HAT_DOWN || v == SDL_HAT_LEFT))   // (not a diagonal)
				in = "h" + std::to_string(h) + "." + std::to_string(v);
		}
		for (int a = 0; a < na; a++) {
			const int v = SDL_GetJoystickAxis(j, a), d = v - setup.rest[a];
			if (std::abs(d) > 8000) any = true;
			if (in.empty() && std::abs(d) > 16000) in = (d < 0 ? "-a" : "+a") + std::to_string(a);
		}
		const uint64_t now = SDL_GetTicks();
		if (setup.wait_release) {
			if (!any) { setup.wait_release = false; setup.since = now; }
			else if (now - setup.since > 10000) {   // (a switch that reads as held, or an axis off its rest: never let go)
				setup_end();
				menu.end_capture();
				menu.toast(tr::SETUP_HELD);
				fprintf(stderr, "set up buttons: something held for 10 s\n");
			}
			return;
		}
		// (Start again on Menu, its last: skipped, for a pad without one and a player without a keyboard)
		const bool start_again = setup.step > SETUP_START && !in.empty() && in == setup.got[SETUP_START];
		if (setup.skip || start_again) { setup.skip = false; in.clear(); }
		else if (in.empty() || std::find(setup.got.begin(), setup.got.end(), in) != setup.got.end()) {   // (nothing new pressed)
			if (now - setup.since > 10000) {
				if (setup.step > SETUP_START) {   // (Start's had: what was pressed kept, Menu left as it was)
					fprintf(stderr, "set up buttons: Menu not pressed for 10 s: kept as it was\n");
					setup.got.push_back("");
					setup_finish();
					return;
				}
				setup_end();
				menu.end_capture();
				menu.toast(tr::SETUP_TIMEOUT);
				fprintf(stderr, "set up buttons: nothing pressed for 10 s\n");
			}
			return;
		}
		fprintf(stderr, "set up buttons: %s is %s\n", SETUP_STEPS[setup.step].name, in.empty() ? "skipped" : in.c_str());
		setup.got.push_back(in);
		setup.wait_release = true;
		setup.since = now;
		if (++setup.step == N_SETUP) setup_finish();
		else setup_prompt();
	};
	auto player_page = [&](int p) {
		menu_page pg{ p ? tr::P_PLAYER_2 : tr::P_PLAYER_1, "", {} };
		pg.items.push_back({ tr::CTL_PAD, tr::CTL_PAD_HELP,
							 [&, p] { return pad_name(p); }, [&, p](int d) { cycle_pad(p, d); } });
		pg.items.push_back({ tr::CTL_KEYBOARD, tr::CTL_KEYBOARD_HELP, {}, {}, [&, p] { menu.push(keys_page(p, 0, false)); } });
		pg.items.push_back({ tr::CTL_KEYBOARD2, tr::CTL_KEYBOARD2_HELP, {}, {}, [&, p] { menu.push(keys_page(p, 1, false)); } });
		pg.items.push_back({ tr::CTL_PAD_BUTTONS, tr::CTL_PAD_BUTTONS_HELP,
							 {}, {}, [&, p] { menu.push(pad_buttons_page(p, 0)); } });
		pg.items.push_back({ tr::CTL_PAD_BUTTONS2, tr::CTL_PAD_BUTTONS2_HELP,
							 {}, {}, [&, p] { menu.push(pad_buttons_page(p, 1)); } });
		pg.items.push_back({ tr::CTL_SETUP, tr::CTL_SETUP_HELP,
							 {}, {}, [&, p] { setup_start(p); } });
		pg.items.push_back({ tr::CTL_RESET, tr::CTL_RESET_HELP, {}, {},
							 [&, p] {
								 // (a pad's set-up buttons forgotten: SDL keeps a mapping for the run, so its own is back next start)
								 // (not while the other player's pad is the same kind: the mapping's theirs too)
								 if (pads[p]) {
									 const std::string g = joystick_guid(SDL_GetGamepadID(pads[p]));
									 if (pads[1 - p] && joystick_guid(SDL_GetGamepadID(pads[1 - p])) == g)
										 menu.toast(tr::CTL_RESET_SAME_KIND);
									 else if (forget_mapping(g))
										 menu.toast(tr::CTL_RESET_FORGOTTEN);
								 }
								 cfg.ctl[p] = player_controls::defaults(p);
								 for (auto k : cfg.ctl[p].key)
									 if (k) { for (auto &x : cfg.ctl[1 - p].key) if (x == k) x = SDL_SCANCODE_UNKNOWN; for (auto &x : cfg.ctl[1 - p].key2) if (x == k) x = SDL_SCANCODE_UNKNOWN; }
								 cfg_dirty = true;
								 open_pads();
							 } });
		pg.items.push_back(back_item());
		return pg;
	};
	auto controls_page = [&] {
		menu_page pg{ tr::P_CONTROLS, "", {} };
		pg.items.push_back({ tr::P_PLAYER_1, tr::CTL_P1_HELP, [&] { return pad_name(0); }, {},
							 [&] { menu.push(player_page(0)); } });
		pg.items.push_back({ tr::P_PLAYER_2, tr::CTL_P2_HELP, [&] { return pad_name(1); }, {},
							 [&] { menu.push(player_page(1)); } });
		pg.items.push_back({ tr::CTL_SWAP, tr::CTL_SWAP_HELP, {}, {},
							 [&] {
								 // A side with no pad swaps as "auto", never as "none": with one pad between them, a swap moved the pad to the
								 // other player AND shut the first one off for good -- its pad dead in the game, Set up buttons
								 // answering that it has none, and the settings keeping it that way at the next start. The pad
								 // still goes where the swap says (a GUID chosen is taken before any "auto"), and a second pad
								 // plugged in later finds the empty side waiting for it.
								 auto choice = [&](int p) { return pads[p] ? guid_of(SDL_GetGamepadID(pads[p])) : std::string("auto"); };
								 std::string a = choice(0), b = choice(1);
								 if (a == b) { pads_swapped = !pads_swapped; std::swap(pads[0], pads[1]); return; }
								 cfg.ctl[0].pad_choice = b;
								 cfg.ctl[1].pad_choice = a;
								 cfg_dirty = true;
								 open_pads();
							 } });
		pg.items.push_back(back_item());
		return pg;
	};
	// The identity for the handshake: the online version with what's added for the options that change a match, in
	// this order: Dural on the select "+dural3" (vf3_netplay.h's DURAL_FLAG, both games), Team Battle 1 vs 1
	// "+1v1", Online > Settings' stage select "+stage" (each off, the plain version, as the builds before it: they still meet)
	auto online_identity = [&] {
		if (online_ready) return;   // (the ROM's hash for the handshake, once; again after an option changed)
		if (game.emu_thread.joinable()) game.job_wait();
		const bool dural = cfg.dural && board.profile->dural;
		const bool one = board.profile == &m3::VF3_TB && cfg.tb_one;
		const bool stage = cfg.online.stage_select;
		online.identity = { board.profile->set, vf3net::online_version(VF3_VERSION) + (dural ? vf3net::DURAL_FLAG : "") + (one ? "+1v1" : "") + (stage ? "+stage" : ""), vf3net::content_hash(board), "" };   // (the online version, not the release's)
		online.game_name = board.profile->name;   // (the heading: the game being played)
		online.own_dural = online.adapter.dural = dural;
		online.own_stage = online.adapter.stage_select_on = stage;
		// (Random and rooms across settings: the pool, the host's settings; and the flags of an older build's version
		// this one plays its way: Dural's "+dural3", and v0.1.16-alpha's "+dural2" / Team Battle's "+dural" with that version's patches)
		online.tb = board.profile == &m3::VF3_TB;
		online.pool = vf3net::pool_version(vf3net::online_version(VF3_VERSION));
		online.accepts = { "stage" };
		if (online.tb) online.accepts.push_back("1v1");
		if (board.profile->dural) {   // (this one's flag first; then v0.1.16-alpha's, played with its patches: legacy_dural_flag)
			online.accepts.push_back(std::string(vf3net::DURAL_FLAG).substr(1));
			online.accepts.push_back(std::string(vf3net::legacy_dural_flag(online.tb)).substr(1));
		}
		online_ready = true;
	};
	auto online_page = [&] {
		online_identity();
		return online_menu::page(online, cfg.online, menu, [&] {
			cfg_dirty = true;
			if (cfg.online.stage_select != online.own_stage) { online_ready = false; online_identity(); }   // (Settings' stage select: at once)
		});
	};
	// THE MAIN PAGE'S ONLINE ROW: where the cursor goes when something online opens that page by itself -- a
	// link followed, --join on the command line, a match just ended -- so that backing out of the Online page
	// leaves the player on the row that got them there. The page WRITES DOWN where it put the row as it
	// builds it, because where that is depends on the game.
	//
	// It used to be counted from the top instead: the fifth row, or the sixth where a game has Arcade
	// settings. THAT COUNT WAS ALREADY WRONG FOR THIS GAME -- Fighting Vipers 2's five mode rows stand above
	// it and push it to the eleventh -- and it would have been wrong again at the next row added anywhere
	// above. A row written down by the hand that puts it there cannot drift.
	int online_at = -1;
	auto online_row = [&] { return online_at < 0 ? 0 : online_at; };
	// And the row itself, made here because the main page builds it in one of two places (main_page below).
	// Where a game has no online play of this port's at all, the row is still shown and says so: a menu that
	// drops the row leaves the player wondering whether they missed it.
	auto online_item = [&](std::string name) -> menu_item {
		if (board.profile->online)
			return { name, tr::M_ONLINE_HELP, {}, {}, [&] { menu.push(online_page()); } };
		return { name, tr::fill(tr::M_ONLINE_NOT_READY, { { "game", board.profile->name } }), {}, {}, {} };
	};
	// Fighting Vipers 2's VERSUS, and what a match is before it begins: the Versus row opens this instead of
	// starting the mode outright, which is Frederic's of the 2026-11-14. Three settings and the line that
	// starts it.
	//
	// TWO OF THE THREE ARE THE GAME'S OWN BYTES -- the test menu's ROUND TIME VS and MATCH COUNT VS, in the
	// LIVE copy the game reads as a match begins, with the test menu's own ranges and its own steps
	// (model3.cpp carries what was measured about each). So they take in the match this page starts and they
	// go back to the operator's own values at the next boot, which is what the console build's OPTIONS page
	// does too. The third is this port's roster patch, which used to be a row of the Game page.
	//
	// AND THEY ARE WRITTEN AS THEY ARE STEPPED, not gathered up and written by Start. They are bytes of the
	// running game: a page that held them would have to put them back if the player walked out of it, which
	// means keeping a second copy of the game's own state, and that is the one thing this port's levers never
	// do -- every one of them reads the game first and writes what the game reads.
	auto versus_mode_page = [&] {
		menu_page p{ "VERSUS", tr::V_NOTE, {} };
		p.items.push_back({ "START", tr::V_START_HELP, {}, {},
			[&] {
				if (game.emu_thread.joinable()) game.job_wait();
				fv2_modes.let_go_all(board, "Versus chosen");
				fv2_versus.start(board);
				menu.close();
			} });
		// THE ROUND'S LENGTH: 20 to 60 by fives, the cabinet's own range and the cabinet's own step. A byte
		// outside it is not ours to step -- it shows as a dash, which is the Arcade settings page's own rule
		// for a value it does not recognise.
		p.items.push_back({ "TIME", tr::V_TIME_HELP,
			[&] { const int v = board.fv2_round_time_vs(); return v < 20 || v > 60 ? std::string("-") : std::to_string(v); },
			[&](int d) {
				const int v = board.fv2_round_time_vs();
				if (v < 20 || v > 60) return;
				if (game.emu_thread.joinable()) game.job_wait();   // (a byte of the running game: no frame in flight)
				board.fv2_set_round_time_vs(std::clamp(v + 5 * d, 20, 60));
			} });
		// THE ROUNDS AS A PLAYER COUNTS THEM -- 1, 3, 5 -- over the byte the GAME counts in, which is the
		// rounds needed to WIN: 1, 2, 3. So the number shown is always two of the game's own less one, and a
		// byte of 4 or 5 left there by the test menu reads as the 7 or the 9 it honestly is.
		//
		// AND THE 1 IS BELOW THE CABINET'S OWN FLOOR, which is 2. A single-round match is this port asking
		// for something Sega's test menu does not offer; if the game will not have it, nothing about the
		// other two changes.
		static const int WIN[3] = { 1, 2, 3 };
		p.items.push_back({ "ROUNDS", tr::V_ROUNDS_HELP,
			[&] { const int v = board.fv2_rounds_vs(); return v < 1 || v > 5 ? std::string("-") : std::to_string(2 * v - 1); },
			[&](int d) {
				const int v = board.fv2_rounds_vs();
				if (v < 1 || v > 5) return;
				int i = 0;                                        // where the byte sits among the three
				for (int k = 0; k < 3; k++) if (WIN[k] <= v) i = k;   // (4 and 5 sit at the last of them)
				i = std::clamp(i + d, 0, 2);
				if (game.emu_thread.joinable()) game.job_wait();
				board.fv2_set_rounds_vs(WIN[i]);
			} });
		// The hidden fighters, which this port holds open from the first start: this is where they go off
		// again, and on. The patch is written into the game's own RAM, so no frame may be in flight while it
		// goes in (the menu has the game paused, the thread can still be finishing one), and the native code
		// is made again from RAM right after -- one word disagreeing turns the whole recompiler off.
		auto roster_flip = [&] {
			if (game.emu_thread.joinable()) game.job_wait();
			cfg.full_roster = !cfg.full_roster;
			cfg_dirty = true;
			game.full_roster = cfg.full_roster;
			game.write_roster(cfg.full_roster);
			fprintf(stderr, "Versus > HIDDEN CHARACTERS: %s\n", cfg.full_roster ? "yes" : "no");
		};
		p.items.push_back({ "HIDDEN CHARACTERS", tr::G_ROSTER_HELP,
			[&] { return std::string(cfg.full_roster ? tr::YES : tr::NO); },
			[roster_flip](int) { roster_flip(); }, roster_flip });
		p.items.push_back(back_item());
		return p;
	};
	auto main_page = [&] {
		menu_page p{ "", "", {} };
		if (online.playing() || nvram_away) {   // (the match goes on under the menu; or it's starting, on its board)
			p.items.push_back({ tr::M_RESUME, tr::M_RESUME_MATCH_HELP, {}, {}, [&] { menu.close(); } });
			online_menu::match_rows(online, cfg.online, menu, [&] { cfg_dirty = true; }, p.items);
			p.items.push_back({ tr::P_DISPLAY, tr::M_DISPLAY_HELP, {}, {}, [&] { menu.push(display_page()); } });
			p.items.push_back({ tr::P_SOUND, tr::M_SOUND_HELP, {}, {}, [&] { menu.push(sound_page()); } });
			p.items.push_back({ tr::P_CONTROLS, tr::M_CONTROLS_MATCH_HELP, {}, {}, [&] { menu.push(controls_page()); } });
			return p;
		}
		p.items.push_back({ tr::M_RESUME, tr::M_RESUME_HELP, {}, {}, [&] { menu.close(); } });
		// Fighting Vipers 2's own four modes: Arcade, Versus, Survival, Random. Arcade is the game its own
		// cabinet starts; the other three the cabinet keeps behind the operator's buttons. They are the game's,
		// not this port's: a row asks for one and hands the game a press of Start (fv2_modes.h, fv2_versus.h).
		// Their names are the game's own, as it prints them, so they are not translated. Either release -- the
		// bytes they pull are work RAM, which the two lay out identically, and the program's own addresses they
		// need are the sites table's (model3.cpp) -- and not while anything online is on.
		const bool fv2_mode_rows = m3::is_fv2(board.profile) && online.phase() == Online::Phase::off;
		if (fv2_mode_rows) {
			// A row starts a game in that mode: the menu closes and the game is handed a real press of Start, as
			// choosing a mode on a console does. It is not a setting, so it carries no yes and no no -- the mode
			// is over when that game is (fv2_modes.h). It may write the game's RAM, so the thread is let finish
			// its frame first.
			auto mode_start = [&](int m) {
				if (game.emu_thread.joinable()) game.job_wait();
				fv2_versus.let_go(board, "another mode chosen");   // (one mode at a time, as between these two)
				fv2_modes.start(m, board);
				menu.close();
			};
			// ARCADE AT THE TOP, which is the game as its own cabinet starts it: one player up the roster, and no
			// byte of its own at all. It is the row that undoes the other three -- a menu that can put the game
			// into three modes and not back out of them is a menu with a way in and no way out -- and it is the
			// console's own first entry, where Frederic asked for it (fv2_modes.h).
			p.items.push_back({ "ARCADE", tr::M_ARCADE_MODE_HELP, {}, {},
				[&] {
					if (game.emu_thread.joinable()) game.job_wait();
					fv2_versus.let_go(board, "Arcade chosen");
					fv2_modes.arcade(board);
					menu.close();
				} });
			// VERSUS next, because it is the one two players came for. ITS ROW OPENS A PAGE where the other
			// three start a game, because a versus has a shape before it starts that the others do not -- how
			// long a round is, how many of them, and who is on the select screen. Start is a line of that page
			// (versus_mode_page, above).
			p.items.push_back({ "VERSUS", tr::M_VERSUS_HELP, {}, {},
				[&] { menu.push(versus_mode_page()); } });
			// RANDOM BEFORE SURVIVAL, Frederic's of the 2026-11-15. The word MODE is gone from all five rows
			// with it: the page is a list of modes, so the word was on every line and said nothing on any of
			// them. The names the GAME writes on its own screens are untouched -- it says RANDOM MODE on the
			// select screen itself, and the log still names the modes as the game does.
			p.items.push_back({ "RANDOM", tr::M_RANDOM_HELP, {}, {},
				[mode_start] { mode_start(Fv2Modes::RANDOM); } });
			p.items.push_back({ "SURVIVAL", tr::M_SURVIVAL_HELP, {}, {},
				[mode_start] { mode_start(Fv2Modes::SURVIVAL); } });
			// AND ONLINE VERSUS AMONG THEM, Frederic's of the 2026-11-15, where it used to sit far down the
			// page between the Arcade settings and Controls. It belongs here: it is not a setting of the
			// program, it is one more way to START A FIGHT, and it is the same fight as the Versus row three
			// lines up -- two players, one match -- with the second player somewhere else. Hence the name, and
			// the help under it is the one it always had.
			//
			// Only its PLACE moves. The page it opens, what it does, and everything online under it are
			// untouched; and this row is not a mode of the game either, so it stands outside mode_start as
			// Versus does. It is here and not after TRAINING because the four above it are a fight the board
			// knows how to hold and training is the one built on top of them: online versus is a fight, so it
			// goes with the fights.
			online_at = int(p.items.size());
			p.items.push_back(online_item("ONLINE VERSUS"));
			// AND TRAINING LAST, which is a mode the board does not have at all: the other four are Sega's,
			// turned on with Sega's own bytes, and this one is built out of them (fv2_versus.h, TRAINING). Its
			// pictures are read here, the first time the row is chosen, because a column that cannot be drawn
			// must not stop the mode: the fight is the mode, the column is how it is read back.
			p.items.push_back({ "TRAINING", tr::M_TRAINING_HELP, {}, {},
				[&] {
					if (game.emu_thread.joinable()) game.job_wait();
					fv2_modes.let_go_all(board, "Training chosen");
					if (!fv2_font.tried) fv2_font.load(ren, find_assets(), stderr);
					if (!fv2_train.tried) fv2_train.load(ren, find_assets(), &fv2_font, stderr);
					fv2_train.clear();
					fv2_versus.start_training(board);
					menu.close();
				} });
		}
		p.items.push_back({ tr::P_DISPLAY, tr::M_DISPLAY_HELP, {}, {}, [&] { menu.push(display_page()); } });
		p.items.push_back({ tr::P_SOUND, tr::M_SOUND_HELP, {}, {}, [&] { menu.push(sound_page()); } });
		p.items.push_back({ tr::P_GAME, tr::M_GAME_HELP, {}, {}, [&] { menu.push(game_page()); } });
		if (board.profile->settings.at)   // (where the program keeps them known)
			p.items.push_back({ tr::M_ARCADE, tr::M_ARCADE_HELP, {}, {},
								[&] { if (arcade_before.empty()) arcade_before = arcade_bytes(); menu.push(arcade_page()); } });
		// Online's old place, which every other game keeps -- and this one too whenever the mode rows above
		// are not there (anything online already on, where the rows are held back).
		if (!fv2_mode_rows) {
			online_at = int(p.items.size());
			p.items.push_back(online_item(tr::P_ONLINE));
		}
		p.items.push_back({ tr::P_CONTROLS, tr::M_CONTROLS_HELP, {}, {}, [&] { menu.push(controls_page()); } });
		if (board.profile->dural)   // (issue #12; after Online and Controls, as VF1's and VF2's main page)
			p.items.push_back({ tr::P_CHEATS, cfg.dural ? tr::M_CHEATS_ON_HELP : tr::M_CHEATS_HELP, {}, {}, [&] { menu.push(cheats_page()); } });
		p.items.push_back({ tr::M_QUIT, tr::M_QUIT_HELP, {}, {}, [&] { running = false; } });
		return p;
	};
	bool sound_paused = false;
	int sound_veiled = -1;
	auto sync_menu_sound = [&] {
		if (!audio) return;
		// THE MENU STOPS THE GAME, so its sound is the device's own pause: nothing is being made and nothing
		// is to be heard, and a paused device is not asked for a byte it hasn't got.
		const bool pause = menu.is_open() && !online.playing();   // (a match goes on, its sound too)
		if (pause != sound_paused) {
			sound_paused = pause;
			if (sound_paused) SDL_PauseAudioStreamDevice(audio); else SDL_ResumeAudioStreamDevice(audio);
		}
		// AND THE VEIL IS NOT A PAUSE, WHICH IS THE WHOLE POINT OF IT: the game RUNS behind it, walking
		// itself through the end-of-game screens (fv2_versus.h, THE WAY OUT), and every frame it runs queues
		// its sound. A paused device drains none of it, and the pacing below stops the game dead when the
		// queue is full -- 0 frames a second with the pictures still going, so the veil never comes down
		// either. THAT WAS THE BLACK SCREEN Frederic got from CHANGE YOUR VIPER, and it is in his own log:
		// the way out announces the end screens, and the next line of the log reads "0.0 frames/s, 59.6
		// pictures/s ... sound queued 54776 b" where a running game queues five thousand.
		//
		// So it is TURNED DOWN and not switched off: the stream keeps being drained, the queue keeps its
		// normal size, the frames keep coming, and there is nothing to hear. (The gain is the host's own and
		// not the player's volume, which is mixed in game.sound.gain; a hidden run holds it at nought.)
		const bool quiet = fv2_versus.veil && !online.playing();
		if (int(quiet) != sound_veiled) {
			sound_veiled = int(quiet);
			SDL_SetAudioStreamGain(audio, quiet || hidden ? 0.0f : 1.0f);
		}
	};
	auto menu_title = [&] { return std::string(online.watching() ? tr::TITLE_WATCHING : online.playing() ? tr::TITLE_ONLINE_MATCH : tr::TITLE_PAUSED); };
	menus_relabelled = [&] {   // (Game > Language changed: the title, the main page and Game made again in it, Language selected)
		const int row = menu.selected();
		menu.set_title(menu_title());
		menu_page root = main_page();
		int game_row = 0;
		for (size_t i = 0; i < root.items.size(); i++) if (root.items[i].label == tr::P_GAME.c_str()) game_row = int(i);
		menu.open(std::move(root));
		menu.select_row(game_row);
		menu.push(game_page());
		menu.select_row(row);
	};
	// Fighting Vipers 2's END-OF-MATCH PANEL: the four lines the console build offers in place of GAME OVER,
	// as a page of this port's own menu. RESUME is not among them -- there is no fight to go back to, the
	// match being decided -- and backing out puts the panel straight back up (Fv2Versus::panel_dismissed).
	// The lines are the Dreamcast's own words and are left in them, as SURVIVAL MODE and RANDOM MODE are.
	// FIGHTING VIPERS 2'S TRAINING PAGE, put up by START while a round is being fought. A training has no end
	// of a match -- the lives are held, so the round never settles and the panel above is never reached -- so
	// without this there is no way out of the mode but the program's own. Frederic asked for the one line that
	// matters; RESUME is the other, because a page you cannot leave is a trap, and it is the console build's
	// own first pause line.
	auto training_page = [&] {
		menu_page p{ "TRAINING", tr::M_TRAINING_NOTE, {} };
		p.items.push_back({ "RESUME", "", {}, {}, [&] { versus_train_want = -1; menu.close(); } });
		p.items.push_back({ "EXIT", "", {}, {}, [&] { versus_train_want = 0; menu.close(); } });
		return p;
	};
	auto versus_page = [&] {
		menu_page p{ "MATCH OVER", tr::M_VS_NOTE, {} };
		for (int l = 0; l < Fv2Versus::L_COUNT; l++)
			p.items.push_back({ Fv2Versus::line_name(l), "", {}, {},
			                    [&, l] { versus_panel_want = l; menu.close(); } });
		return p;
	};
	auto open_menu = [&] {
		if (game.emu_thread.joinable()) game.job_wait();
		menu.set_title(menu_title());
		if (menu.ready() && !menu.is_open()) menu.open(main_page());
		sync_menu_sound();
	};

	// ---- test hooks ----
	std::vector<std::pair<SDL_Scancode, uint64_t>> test_keys;   // VF3_KEYS
	std::vector<uint64_t> window_shots;
	if (const char *k = getenv("VF3_KEYS"))
		for (std::string all = std::string(k) + ","; !all.empty(); all.erase(0, all.find(',') + 1)) {
			const std::string t = all.substr(0, all.find(','));
			const size_t at = t.find('@');
			if (t.empty() || at == std::string::npos) continue;
			test_keys.push_back({ SDL_GetScancodeFromName(t.substr(0, at).c_str()), strtoull(t.c_str() + at + 1, nullptr, 10) });
		}
	std::vector<uint64_t> shot_at;   // VF3_SHOT_AT: the window at these passes, to build/host_window_at_N.png
	if (const char *k = getenv("VF3_SHOT_AT"))
		for (const char *q = k; *q;) { shot_at.push_back(strtoull(q, nullptr, 10)); while (*q && *q != ',') q++; if (*q) q++; }
	std::vector<std::string> menu_keys;   // VF3_MENU_KEYS
	if (const char *k = getenv("VF3_MENU_KEYS"))
		for (std::string all = std::string(k) + ","; !all.empty(); all.erase(0, all.find(',') + 1))
			if (all.find(',') > 0) menu_keys.push_back(all.substr(0, all.find(',')));
	// VF3_TEST_VJOY=b3@200,h1@260,+0@300,q@900,...: the virtual stick's button 3, its hat up (1, 2 right, 4 down,
	// 8 left), axis 0 to its + end held from those passes of the loop (8 passes); q: quit then (a run that saves)
	struct vjoy_press { char what; int n; uint64_t at; };
	std::vector<vjoy_press> vjoy_presses;
	if (const char *k = getenv("VF3_TEST_VJOY"))
		for (std::string all = std::string(k) + ","; !all.empty(); all.erase(0, all.find(',') + 1)) {
			const std::string t = all.substr(0, all.find(','));
			const size_t at = t.find('@');
			if (t.size() < 2 || at == std::string::npos) continue;
			vjoy_presses.push_back({ t[0], atoi(t.c_str() + 1), strtoull(t.c_str() + at + 1, nullptr, 10) });
		}
	auto send_key = [&](SDL_Scancode sc) {
		SDL_Event e{};
		e.type = SDL_EVENT_KEY_DOWN;
		e.key.scancode = sc;
		e.key.key = SDL_GetKeyFromScancode(sc, SDL_KMOD_NONE, false);
		e.key.down = true;
		SDL_PushEvent(&e);
		e.type = SDL_EVENT_KEY_UP;
		e.key.down = false;
		SDL_PushEvent(&e);
	};

	// VF3_RECORD: the recording (see the top)
	struct {
		std::string dir;
		uint64_t stopped_n = 0;   // (of n: recorded while the game was stopped, a pause with the free camera flying: the game's clock stood still)
		uint64_t from = 0, to = UINT64_MAX, n = 0, base = 0;   // game frames; n: the pictures recorded; base: frames_run then
		bool on = false;
		FILE *video = nullptr, *wav = nullptr;
		uint32_t wav_bytes = 0;
		int w = 0, h = 0;
		int hz = 60;   // the pictures a second of the game's clock (VF3_RECORD_HZ)
	} rec;
	if (const char *d = getenv("VF3_RECORD")) {
		rec.dir = d;
		std::filesystem::create_directories(rec.dir, ec);
		if (const char *f = getenv("VF3_RECORD_FROM")) rec.from = strtoull(f, nullptr, 10);
		if (const char *f = getenv("VF3_RECORD_TO")) rec.to = strtoull(f, nullptr, 10);
		if (const char *f = getenv("VF3_RECORD_HZ")) rec.hz = std::clamp(atoi(f), 1, 240);
	}
	auto wav_header = [&] {
		const uint32_t rate = SOUND_RATE, br = rate * 4, sz = 36 + rec.wav_bytes;
		const uint16_t fmt = 1, ch = 2, align = 4, bits = 16;
		const uint32_t sixteen = 16;
		fseek(rec.wav, 0, SEEK_SET);
		fwrite("RIFF", 1, 4, rec.wav); fwrite(&sz, 4, 1, rec.wav); fwrite("WAVEfmt ", 1, 8, rec.wav);
		fwrite(&sixteen, 4, 1, rec.wav); fwrite(&fmt, 2, 1, rec.wav); fwrite(&ch, 2, 1, rec.wav);
		fwrite(&rate, 4, 1, rec.wav); fwrite(&br, 4, 1, rec.wav); fwrite(&align, 2, 1, rec.wav); fwrite(&bits, 2, 1, rec.wav);
		fwrite("data", 1, 4, rec.wav); fwrite(&rec.wav_bytes, 4, 1, rec.wav);
		fseek(rec.wav, 0, SEEK_END);
	};
	auto rec_stop = [&] {
		if (rec.video) pclose(rec.video);
		if (rec.wav) { wav_header(); fclose(rec.wav); }
		if (rec.on) fprintf(stderr, "record: %llu pictures, %.1f s, to %s\n", (unsigned long long)rec.n, rec.n / double(rec.hz), rec.dir.c_str());
		rec.video = rec.wav = nullptr;
		rec.on = false;
	};

	// ---- the loop ----
	// Pacing (as VF2's): the game's frames by the clock, one every 1/57.52 s; the sound card's clock is the one
	// that counts: the frame clock is nudged (1% at most) to keep about QUEUED frames of sound queued, and a queue
	// running low gets its frames at once. A picture for each pass (each refresh of the screen, by vsync): with
	// smooth motion, between the last two frames by the frame clock; else the newest frame's, once.
	double frame_clock = 0, queue_avg = 0;
	double screen_hz = 60;   // (looked at once a second, below)
	bool vsync_on = true;    // (the renderer's vsync as it reports it, looked at with the refresh rate)
	// A picture each refresh with smooth motion: the frame clock moves a refresh's time each pass, pulled a tenth of
	// the way to the real clock (a real hitch, more than 2 refreshes off: taken whole). By the real clock, each
	// picture showed the game where it was when that pass happened to draw, early or late in the refresh as the
	// game's frame took its time (on a Steam Deck 4-8 ms in some passes, none in others), and shown a refresh apart
	// the motion wobbled: 60 pictures a second that didn't feel smooth.
	double even_real = 0, even_shown = 0, pass_avg = 0;   // (pass_avg: the passes' time apart, averaged)
	uint64_t frames_run = 0, clock_t = SDL_GetTicksNS(), pass = 0;
	bool shown = false, first_shown = false;
	bool new_frame = true;
	auto restart_clock_real = [&] { frame_clock = double(frames_run); clock_t = SDL_GetTicksNS(); even_real = even_shown = 0; };
	pace.t0 = SDL_GetTicksNS();
	int shot_n = 0;
	m3::Controls script_ctl;
	// The renderer's device or its targets reset (Direct3D's after a driver update, a display change; Direct3D 9's
	// render targets): every texture let go of and made again, the menu's too, and the newest frame drawn again, as
	// VF1's and VF2's. The device lost for good: the game closes (the log says so).
	auto textures_lost = [&](bool device) {
		if (device) {
			crt_paint.lost();
			for (auto &t : flag_tex) if (t) { SDL_DestroyTexture(t); t = nullptr; }   // (made again when next drawn)
		}
		fprintf(stderr, "the renderer's %s reset: its textures made again\n", device ? "device" : "targets");
		if (tex3d) { SDL_DestroyTexture(tex3d); tex3d = nullptr; tex_w = tex_h = 0; }
		if (g3.tex) { SDL_DestroyTexture(g3.tex); g3.tex = nullptr; g3.w = g3.h = 0; }
		SDL_DestroyTexture(tex_below);
		SDL_DestroyTexture(tex_above);
		if (dural_tex) { SDL_DestroyTexture(dural_tex); dural_tex = nullptr; }   // (made again when next drawn)
		if (tex_pano) { SDL_DestroyTexture(tex_pano); tex_pano = nullptr; pano_w = pano_h = 0; }   // (the free camera's sky: made again when next drawn)
		make_2d(tex_below, video::WW, video::HT);
		SDL_SetTextureScaleMode(tex_below, cfg.smooth_bg ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
		make_2d(tex_above, video::W);
		if (glass) { SDL_DestroyTexture(glass); glass = nullptr; glass_w = glass_h = 0; }
		menu.textures_lost();
		if (versus_stages.tried) versus_stages.textures_lost(ren, find_assets());   // (the stage page's, if it has any)
		if (fv2_font.tried) fv2_font.textures_lost(ren, find_assets());             // (TRAINING's sheet and its column)
		if (fv2_train.tried) fv2_train.textures_lost(ren, find_assets());
		new_frame = true;   // (the next picture sends the 2D again)
	};
	// Started from a terminal, the window can open behind it or without the keyboard (the keys go to the terminal):
	// it asks for it over about 5 s, and the log says whether it got it (as VF1's and VF2's)
	int focus_checks = 300;
	// smooth motion's pictures between frames: at most 120 a second (as VF1's and VF2's: a 144 or 240 Hz screen
	// gets a picture at its refreshes up to that), none while the window can't be seen
	double smooth_budget = 0;
	uint64_t smooth_t = SDL_GetTicksNS();
	// Display > Frame limit: the pictures a second at most (120 as before: the default), the screen's refresh rate for
	// Screen's, none for Off (a very large number), 60 while the governor holds smooth motion there. Only the pictures:
	// the game's frames go by its clock (and online, the session's) whatever it is, so the game's speed never changes
	auto picture_cap = [&] {
		double cap = cfg.frame_limit < 0 ? screen_hz : cfg.frame_limit > 0 ? double(cfg.frame_limit) : 1e9;
		if (gov.smooth_off) cap = std::min(cap, 60.0);
		return cap;
	};
	// the window's title: the scale and the picture's shape; F9, the timings every 2 s instead (and in the log)
	std::string title_now;
	struct { uint64_t t0 = 0; int frames = 0, pictures = 0; double emu_ms = 0, draw_ms = 0; } t9;
	t9.t0 = SDL_GetTicksNS();
	uint64_t save_t = SDL_GetTicksNS();   // the settings saved every 3 s when changed (the NVRAM once a minute: nvram_t)

	// ---- online play (online.h): the match's frames through the session, its notices over the game ----
	online.adapter.settle = [&] { g_where = "a match's start: waiting for the game's thread"; if (game.emu_thread.joinable()) game.job_wait(); };
	online.adapter.program_changed = [&] { g_where = "a match's start: recompiling"; game.program_changed(); g_where = "a match's start: its boot"; };
	online.adapter.booting = [] { SDL_PumpEvents(); };   // (the boot's 2 s: the system doesn't take the game for hung)
	// (tests: VF3_TEST_FRAME_MS="ms[,every s,its ms]" makes each frame of a match cost that much at least, a Steam
	// Deck's, now and then more, its character select's; a frame run again 40% of it)
	static const std::array<double, 3> test_ms = [] {
		double v[3] = { 0, 0, 0 };
		if (const char *e = getenv("VF3_TEST_FRAME_MS")) sscanf(e, "%lf,%lf,%lf", &v[0], &v[1], &v[2]);
		return std::array<double, 3>{ v[0], v[1], v[2] };
	}();
	online.adapter.run = [&](bool resim) {
		const uint64_t t0 = SDL_GetTicksNS();
		if (!resim) game.run_frame(true, true);
		else {
			const bool tiles = game.tiles_on;   // (a frame run again after a rollback: the board alone, no picture or sound)
			game.tiles_on = false;
			board.run_frame();
			game.tiles_on = tiles;
		}
		if (test_ms[0] > 0) {
			double ms = test_ms[0];
			if (test_ms[1] > 0 && std::fmod(double(t0) / 1e9, test_ms[1]) < 2.0) ms = test_ms[2];   // (2 s of it)
			if (resim) ms *= 0.4;
			while (double(SDL_GetTicksNS() - t0) / 1e6 < ms) {}
		}
	};
	online.adapter.on_begin = [&] {
		g_where = "a match's start: the sound and the pictures reset";
		game.dural_players = online.adapter.dural ? 3 : 0;   // (Dural on the select: the match's, as both sides play it; her cell's picture)
		if (!nvram_away) {   // (this player's own, given back after the match)
			own_backup = board.backup;
			memcpy(own_eeprom, board.eeprom.regs, sizeof own_eeprom);
			nvram_away = true;
		}
		half = false;
		paused = pause_pending = false;
		game.reset_host();
		game.tiles_on = false;   // (the match's boot runs unseen)
		test_frames = service_frames = test_mode_frames = 0;
		test_pending = in_test = false;
	};
	std::vector<uint8_t> late_midi;   // (a frame run again that has sounds its first run hadn't: they go with the next frame's)
	online.adapter.midi_out = [&](const std::vector<uint8_t> &b) { late_midi.insert(late_midi.end(), b.begin(), b.end()); };
	online.adapter.midi_unheard = [&](const std::vector<uint8_t> &b) { game.put_unheard(b); };   // (a watcher's frames caught up: Game::unheard)
	online.adapter.midi_unheard_waiting = [&] { return game.unheard_waiting(); };
	bool match_on = false;
	Online::Phase online_was = Online::Phase::off;
	std::string online_code_was;   // (the room code: its page made again when the lobby gives it)
	uint64_t online_refresh_t = 0;
	bool menu_closed_elsewhere = false;   // (the menu closed by a match starting: its closing's bookkeeping still owed)
	// A step that couldn't run (the other side behind, or keeping in time) takes no input: what was pressed for it
	// goes with the next one tried, so a tap of Start or Coin then (read_inputs plays them out over a few frames,
	// each read once) isn't lost
	uint16_t step_carry = 0, match_job_bits = 0;
	constexpr uint16_t ONE_SHOT = vf3net::START_BUTTON | 512;   // (Start and Coin: the input word's, vf3net::pack)
	auto end_match = [&] {   // back to playing on its own, from the boot, with this player's NVRAM
		if (game.emu_thread.joinable()) game.job_wait();   // (nothing of a frame still running while it's all put back)
		half = false;
		const bool reopen = match_on || nvram_away;   // (a match, or one that started and never got going)
		if (match_on) fprintf(stderr, "online: the match ended at frame %llu; back to playing alone\n", (unsigned long long)game_frame);
		match_on = false;
		game.take_midi = nullptr;
		game.hud_names[0].clear();
		game.hud_flags[0] = game.hud_flags[1] = {};
		hud_country[0].clear();
		hud_country[1].clear();
		game.hud_names[1].clear();
		game.tiles_on = true;
		menu.set_notice("");
		menu.set_banner("");
		menu.hide_versus();
		step_carry = 0;   // (a press held over from this match's last step: not the next one's)
		menu.set_net("", 0);
		board.rtc_time = -1;
		if (nvram_away) {
			board.backup = own_backup;
			memcpy(board.eeprom.regs, own_eeprom, sizeof own_eeprom);
			nvram_away = false;
		}
		menu.set_title(tr::TITLE_PAUSED);
		reset_game();
		// back on the Online page: what ended the match, and the same again a press away
		if (reopen && menu.ready()) {
			if (menu.is_open()) menu.close();
			menu.open(main_page());
			menu.select_row(online_row());
			menu.push(online_page());
		}
		sync_menu_sound();
	};
	// The button this player presses for Start, as their pad or keyboard has it (online, Player 1's controls): a pad's
	// Start under its own name (OPTIONS on a PlayStation's, + on a Switch's, MENU on an Xbox One's and a Steam Deck),
	// a button it's set to otherwise, else the key
	auto start_button = [&]() -> std::string {
		const int b = cfg.ctl[0].pad[C_START];
		if (pads[0] && b != PAD_NONE) {
			if (b != SDL_GAMEPAD_BUTTON_START) {
				const char *bn = b == PAD_LT ? "LT" : b == PAD_RT ? "RT" : SDL_GetGamepadStringForButton(SDL_GamepadButton(b));
				std::string n = bn ? bn : "START";
				for (char &ch : n) ch = char(toupper(uint8_t(ch)));
				return n;
			}
			const char *nm = SDL_GetGamepadName(pads[0]);
			if (nm && strstr(nm, "Steam Deck")) return "MENU";
			switch (SDL_GetGamepadType(pads[0])) {
			case SDL_GAMEPAD_TYPE_PS3: case SDL_GAMEPAD_TYPE_PS4: case SDL_GAMEPAD_TYPE_PS5: return "OPTIONS";
			case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO: case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
			case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT: case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return "+";
			case SDL_GAMEPAD_TYPE_XBOXONE: return "MENU";
			default: return "START";
			}
		}
		std::string k = key_name(cfg.ctl[0].key[C_START]);
		for (char &ch : k) ch = char(toupper(uint8_t(ch)));
		return k;
	};
	auto online_pass = [&] {
		online.poll(double(SDL_GetTicksNS()) / 1e6);
		game.sound_held = online.watch_hushed();   // (a watcher catching up: its frames' sound unheard, none to the real clock)
		Online::Notice n;
		while (online.next_notice(n)) {
			if (n.kind == Online::Notice::joined || n.kind == Online::Notice::watching) {
				const bool watching = n.kind == Online::Notice::watching;
				if (cfg.online.chime && !watching) chime::play(chime_stream, win, audio && !hidden ? float(cfg.volume) / 100.0f : 0.0f, game.coin_pcm(), coin_sound::RATE);
				match_on = true;
				late_midi.clear();
				game.take_midi = [&](std::vector<uint8_t> &out) {
					online.adapter.take_midi(out);
					out.insert(out.begin(), late_midi.begin(), late_midi.end());
					late_midi.clear();
				};
				game.tiles_on = true;
				game_frame = BOOT_FRAMES;
				for (int p = 0; p < 2; p++) {   // (the names the two sides were sent; a watched match's, as its host sent them)
					game.hud_names[p] = online.player_name(p);
					hud_country[p] = online.player_country(p);
				}
				for (int p = 0; p < 2; p++)   // (their places only: the host draws them, draw_hud_flags)
					game.hud_flags[p] = flags::index_of(hud_country[p]) >= 0 ? video::HudFlag{ flags::W / 4, flags::H / 4, {} } : video::HudFlag{};
				arcade_before.clear();   // (the board's arcade settings are the host's now: no restart for them)
				if (menu.is_open()) { menu.close(); menu_closed_elsewhere = true; }
				clock_reset = true;
				sync_menu_sound();
				// who's playing who, over the title screen for a moment (the host is player 1)
				const std::string host = online.player_name(0), guest = online.player_name(1);
				const int ms = online.ping();
				if (watching)
					menu.show_versus({ tr::VS_PLAYER_1, host, tr::VS_PLAYER_2, guest, tr::WATCHING_BEHIND, tr::WATCHING_HOW_TO_STOP, false, online.player_country(0), online.player_country(1) });
				else
					menu.show_versus({ tr::VS_PLAYER_1_HOST, host, tr::VS_PLAYER_2, guest,
					                   ms > 0 ? tr::fill(online.via_relay() ? tr::VS_RELAY_MS : tr::VS_DIRECT_MS, { { "ms", std::to_string(ms) } }) : std::string(online.via_relay() ? tr::VS_RELAY : tr::VS_DIRECT),
					                   online.slow_local() ? tr::VS_MAC_LOCAL : tr::VS_BOTH_PRESS_START, online.via_relay(),
					                   online.player_country(0), online.player_country(1) });
			}
			// (nothing else said over the game: the Online screen says what came of it, when it's next opened)
			fprintf(stderr, "online: %s\n", Online::log_masked(n.text.en()).c_str());
		}
		game.hud_in = match_on ? online.players_in_game() : 3;   // (each player's name and flag on the HUD only while they're in the game)
		if ((match_on && !online.playing()) || (nvram_away && !online.playing() && !online.starting())) end_match();   // (ended, left, or never got going)
		// (quiet a second is often only both games restarting their boards at the match's start: said after two, and
		// never over the versus screen; and Connection back only after it was said)
		static bool said_interrupted = false;
		const bool interrupted = online.playing() && online.interrupted() && (said_interrupted || (online.hold_left() <= 6 && !menu.versus_showing()));
		said_interrupted = interrupted;
		// who's to press Start: at the match's start until both have (not over the versus screen, which says it), and
		// after a match the loser, for a rematch (the winner told for 8 s: they're playing on, against the computer)
		int wait = online.playing() && !menu.is_open() && !menu.versus_showing() && !interrupted ? online.start_wait() : 0;
		static uint64_t other_out_since = 0;
		if (wait != 4) other_out_since = 0;
		else if (!other_out_since) other_out_since = SDL_GetTicks();
		else if (SDL_GetTicks() - other_out_since > 8000) wait = 0;
		static int said_wait = 0;
		if (wait != said_wait && online.playing()) {   // (in the log: who's to press Start, and why)
			static const char *what[5] = { "no one", "this player (the match's start)", "the other (the match's start)", "this player (a rematch)", "the other (a rematch)" };
			fprintf(stderr, "online: to press Start: %s\n", what[wait]);
		}
		said_wait = wait;
		// (the 3D on the CPU with the setting not CPU: why, on screen once, as soon as the menu can say it)
		// (not over online play: after it; one up or waiting as a match is joined is taken down and said again after)
		if (online.phase() != Online::Phase::off && !cpu_why.empty() && menu.toast_showing()) { menu.toast(""); cpu_why_new = true; }
		if (cpu_why_new && online.phase() == Online::Phase::off) {
			cpu_why_new = false;
			menu.toast(cpu_notice().str(), 12);
			fprintf(stderr, "the notice: %s\n", cpu_notice().en().c_str());   // (in the log too: what the player was told)
		}
		const bool press = wait == 1 || wait == 3;
		// (a room's host, someone in its line: the guest about to make way for them, said for the moment before)
		if (online.making_way()) menu.set_banner(tr::BANNER_NEXT_IN_LINE, tr::fill(tr::BANNER_MAKES_WAY, { { "name", online.opponent() } }));
		else menu.set_banner(press ? std::string(tr::BANNER_PRESS) : wait ? tr::fill(tr::BANNER_WAITING_FOR, { { "name", online.opponent() } }) : "",
		                     wait == 2 ? std::string(tr::BANNER_TO_PRESS_START) : wait == 3 ? std::string(tr::BANNER_FOR_REMATCH) : wait == 4 ? std::string(tr::BANNER_TO_PRESS_REMATCH) : "", press ? start_button() : "");
		if (interrupted)
			menu.set_notice(tr::fill(tr::BANNER_WAITING_FOR, { { "name", online.opponent() } }), tr::fill(tr::NOTICE_DROPPED, { { "n", std::to_string(online.hold_left()) } }),
			                tr::NOTICE_CARRIES_ON);
		else if (online.starting()) menu.set_notice(tr::NOTICE_STARTING, online.status());
		else if (online.watch_between()) menu.set_notice(tr::MATCH_OVER, online.watch_status());   // (a watched match over: not its last picture, still)
		else menu.set_notice("");
		std::string line;
		if (cfg.online.show_connection && online.waiting() && !online.starting())   // (playing alone meanwhile: still waiting, and where)
			line = online.phase() == Online::Phase::hosting && online.by_code() && !online.is_random()   // (a random match's host: no room to say)
				? (online.room_code().empty() ? std::string(tr::LINE_HOSTING_A_ROOM) : tr::fill(tr::LINE_HOSTING_ROOM, { { "code", online.room_code() } })) + "   " + online.status()
				: online.phase() == Online::Phase::hosting && !online.by_code()
				? tr::fill(tr::LINE_HOSTING_AT, { { "address", online.local_address().empty() ? std::string(tr::LINE_NO_NETWORK) : online.local_address() } }) + "   " + online.status()
				: online.status();
		// (in a match: its figures, said 4 times a second, not laid out again each frame; the versus screen says who
		// and how, and the start's quiet isn't news)
		static game_menu::net_cells cells;
		static uint64_t cells_at = 0;
		static bool had_cells = false;
		if (!online.playing() || (!cfg.online.show_connection && !online.watching()) || menu.versus_showing()) {
			had_cells = false;
			menu.set_net(menu.versus_showing() ? std::string() : line, 0);
		} else if (!had_cells || SDL_GetTicks() - cells_at >= 250 || online.interrupted() != cells.interrupted) {
			had_cells = online.connection(cells, cfg.online.show_connection == 2 && !online.watching());
			cells_at = SDL_GetTicks();
			if (had_cells) menu.set_net(cells);
			else menu.set_net(std::string(), 0);
		}
		// the Online page as things change: its rows made again with the phase, its status lines a few times a second
		if (menu.is_open() && (online.phase() != online_was || online.room_code() != online_code_was) && menu.top_name() == tr::P_ONLINE.c_str() && !menu.capturing())
			menu.replace(online_page(), -1);
		else if (menu.is_open() && online.phase() != online_was && !menu.capturing())
			menu.refresh();   // (the Join page: its line under Connect, joining no longer, and why)
		else if (menu.is_open() && online.playing() && !menu.capturing() && SDL_GetTicks() - online_refresh_t > 500) {
			online_refresh_t = SDL_GetTicks();   // (the menu in a match: its Playing row's ping)
			menu.refresh();
		}
		else if (menu.is_open() && online.waiting() && SDL_GetTicks() - online_refresh_t > 250) {
			online_refresh_t = SDL_GetTicks();
			static std::string said;
			if (const std::string now = online.status(); now != said) { said = now; menu.refresh(); }
		}
		else if (menu.is_open() && online.phase() == Online::Phase::off && menu.top_name() == tr::P_ONLINE.c_str() && !menu.capturing())
			// (the Online screen, the room browser: the rooms asked for every 15 s and the page made again as they change,
			// the room selected kept; how many play at random, as the lobby says. Not a match's end, nor a try that failed)
			online_menu::keep_up(online, cfg.online, menu, online_page);
		online_was = online.phase();
		if (!menu.capturing()) online_code_was = online.room_code();
	};

	// A match's step on the game's thread: started after the pass's inputs, run while the picture's drawn and the
	// screen's waited for, taken at the next pass's start, before anything else looks at the game (in a match every
	// frame ran here before, and its rollback's frames with it, the picture waiting on all of it: on a Steam Deck
	// passes went past their refresh)
	dural_stage::Picker stage_pick;   // (Cheats > Dural's stage: the picker's inputs on the stage screen)
	struct { bool on = false, ok = false; double ms = 0; } match_job;
	bool match_job_taken = false;
	auto take_match_job = [&] {
		if (!match_job.on) return;
		game.job_wait();
		match_job.on = false;
		step_carry = match_job.ok ? 0 : uint16_t(match_job_bits & ONE_SHOT);
		if (!match_job.ok) {   // (it couldn't run: still due)
			frames_run -= 1;
			frame_clock = std::min(frame_clock, double(frames_run) + 1.0);
			return;
		}
		game.publish();
		game_frame++;
		pace.frames++;
		pace.emu_ms += match_job.ms;
		match_job_taken = true;
		if (audio && !game.audio.empty())
			SDL_PutAudioStreamData(audio, game.audio.data(), int(game.audio.size() * sizeof(int16_t)));
		game.audio.clear();
		if (quit_after >= 0 && int64_t(game_frame) >= quit_after) running = false;   // (tests)
	};

	start_watchdog();
	while (running) {
		pass++;
		g_passes++;
		g_where = "a pass's start";
		marker_done(false);
		// A match: the sound board runs to the real clock on its thread, keeping the queue topped up itself
		// (Game::set_sound_free): the frames come when the session lets them, and neither their waits nor a slow
		// frame touch the sound
		g_where = "the match's sound";
		game.set_sound_free(audio && online.playing() ? audio : nullptr, int(frame_bytes * MATCH_QUEUED));
		const uint64_t pass_t0 = SDL_GetTicksNS();
		int pass_kind = 0;   // (the pace line's: 0 a picture only, 1 a frame's first half, 2 its second, 3 a whole frame)
		g_where = "waiting for the match's step";
		take_match_job();
		g_where = "after the match's step";
		if (std::exchange(match_job_taken, false)) { pass_kind = 3; new_frame = true; }
		uint64_t pass_work_ns = 0;
		const bool menu_was_open = menu.is_open();
		// (tests: a room hosted, or joined with its code, as the menu would, once the game's past its start)
		if (add_pick && add_pick->done.load(std::memory_order_acquire)) {   // (Game > Add Team Battle: the zip chosen)
			tr::line why;
			if (add_pick->failed) why = tr::G_ADD_NO_PICKER;
			else if (!add_pick->files.empty()) {
				const std::string f = add_pick->files[0];
				const std::vector<const m3::Profile *> sets = romset::sets_in(f);
				const std::filesystem::path to = std::filesystem::path(zip).parent_path() / "vf3tb.zip";
				std::error_code ec;
				const bool whole = std::find(sets.begin(), sets.end(), &m3::VF3_TB) != sets.end();
				std::string copy_why;
				if (whole && std::filesystem::equivalent(f, to, ec)) {}   // (it's there already)
				else if (!whole && std::filesystem::exists(to, ec)) why = tr::G_ADD_NOT_TB;
				else if (!copy_whole(f, to, copy_why)) why = tr::line(tr::G_ADD_NO_COPY, { { "why", copy_why } });
				else if (!whole) {
					// (a split vf3tb.zip holds only Team Battle's own ROMs: it counts once beside vf3.zip, where it's now)
					const std::vector<const m3::Profile *> beside = romset::sets_in(to.string());
					if (std::find(beside.begin(), beside.end(), &m3::VF3_TB) == beside.end()) {
						std::filesystem::remove(to, ec);
						why = tr::G_ADD_NOT_TB;
					}
				}
				if (why.empty()) {
					fprintf(stderr, "Game > Add Team Battle: %s copied to %s; the game starts again in Team Battle\n", f.c_str(), to.string().c_str());
					cfg.game = m3::VF3_TB.set;
					cfg_dirty = true;
					restart = true;
					running = false;
				}
			}
			if (!why.empty()) fprintf(stderr, "Game > Add Team Battle: %s\n", why.en().c_str());
			add_error = why;
			add_pick.reset();
			menu.refresh();
		}
		if ((arg_host || !arg_join.empty()) && pass == 60) {   // (--host, --join: by address, the Online screen showing it)
			if (!board.profile->online) fprintf(stderr, "online: --host / --join: online play isn't ready for %s yet\n", board.profile->name);
			else {
				online_page();   // (the identity, as opening the Online page sets it)
				OnlineSettings os = cfg.online;
				if (os.name.empty()) os.name = "PLAYER";   // (no name asked for: the command line's)
				if (arg_port) os.port = arg_port;
				if (!arg_join.empty()) os.address = cfg.online.address = online_menu::clean_address(arg_join);   // (the Online screen says where)
				tr::line err;
				if (!(arg_host ? online.host(os, err) : online.join(os, err))) fprintf(stderr, "online: %s: %s\n", arg_host ? "--host" : "--join", err.en().c_str());
				else fprintf(stderr, "online: %s from the command line\n", arg_host ? "hosting by address" : ("joining " + os.address).c_str());
				if (menu.ready()) {
					if (menu.is_open()) menu.close();
					menu.open(main_page());
					menu.select_row(online_row());
					menu.push(online_page());
				}
			}
		}
		static const char *test_host_room = getenv("VF3_HOST_ROOM"), *test_join_code = getenv("VF3_JOIN_CODE"), *test_random = getenv("VF3_RANDOM");
		// a link (the command line, a Mac's open-URL event, or handed over by another copy): once the game's up, into
		// the room or the match, as Online > Enter code (only the link's own form: links::parse)
		if (pass % 60 == 0) { std::string handed; if (links::take(data, handed)) arg_link = handed; }
		if (!arg_link.empty() && pass >= 60 && menu.ready()) {
			links::Link l;
			const std::string url = arg_link;
			arg_link.clear();
			if (!links::parse(url, l)) fprintf(stderr, "links: not a link this game takes: %s\n", Online::log_masked(url.substr(0, 40)).c_str());
			else if (const tr::line no = online_menu::link_refused(online); !no.empty()) { menu.toast(no.str()); fprintf(stderr, "links: %s %s: not now (%s)\n", l.action.c_str(), l.code.c_str(), no.en().c_str()); }
			else if (l.game != board.profile->set) menu.toast(l.game == "vf3tb" ? tr::LINK_IS_TEAM_BATTLE : tr::LINK_IS_REVISION_D);
			else {
				online_page();   // (the identity, as opening the Online page sets it)
				tr::line err;
				const bool ok = online_menu::follow_link(online, cfg.online, menu, [&] { cfg_dirty = true; }, l.action, l.code, [&] {
					if (menu.is_open()) menu.close();
					menu.open(main_page());
					menu.select_row(online_row());
					menu.push(online_page());
				}, err);
				fprintf(stderr, "links: %s %s%s%s\n", l.action.c_str(), l.code.c_str(), ok ? "" : (": " + err.en()).c_str(), ok && cfg.online.name.empty() && l.action != "watch" ? " (a name asked for first)" : "");
				SDL_RaiseWindow(win);
			}
		}
		static const char *test_watch = getenv("VF3_WATCH_CODE");
		if ((test_host_room || test_join_code || test_random || test_watch) && pass == 60) {
			online_page();   // (the identity, as opening the Online page sets it)
			tr::line err;
			if (getenv("VF3_HOST_PUBLIC")) cfg.online.room_who = 2;
			if (!(test_watch ? online.watch(cfg.online, test_watch, err) : test_random ? online.find_random(cfg.online, err)
			      : test_join_code ? online.join_room(cfg.online, test_join_code, err) : online.host_room(cfg.online, err)))
				fprintf(stderr, "online: (test) %s\n", err.en().c_str());
		}
		if (!menu_keys.empty() && pass >= 30 && (pass - 30) % 6 == 0 && (pass - 30) / 6 < menu_keys.size()) {
			const std::string &k = menu_keys[(pass - 30) / 6];
			SDL_Scancode sc = k == "esc" ? SDL_SCANCODE_ESCAPE : k == "up" ? SDL_SCANCODE_UP : k == "down" ? SDL_SCANCODE_DOWN
				: k == "left" ? SDL_SCANCODE_LEFT : k == "right" ? SDL_SCANCODE_RIGHT : k == "enter" ? SDL_SCANCODE_RETURN
				: SDL_GetScancodeFromName(k.c_str());
			send_key(sc);
		}
		if (!vjoy_presses.empty())   // VF3_TEST_VJOY: each press held 8 passes
			for (const auto &t : vjoy_presses) {
				const bool on = pass >= t.at && pass < t.at + 8;
				if (pass != t.at && pass != t.at + 8) continue;
				if (!test_vjoy && t.what != 'p' && t.what != 'q') continue;
				if (t.what == 'b') SDL_SetJoystickVirtualButton(test_vjoy, t.n, on);
				else if (t.what == 'h') SDL_SetJoystickVirtualHat(test_vjoy, 0, on ? Uint8(t.n) : SDL_HAT_CENTERED);
				else if (t.what == '+' || t.what == '-') SDL_SetJoystickVirtualAxis(test_vjoy, t.n, on ? (t.what == '+' ? 32767 : -32768) : 0);
				else if (t.what == 'q' && on) { SDL_Event q{}; q.type = SDL_EVENT_QUIT; SDL_PushEvent(&q); }
				else if (t.what == 'p' && on && !test_vjoy) attach_vjoy();
				if (on) fprintf(stderr, "(test) the virtual stick: %c%d at pass %llu\n", t.what, t.n, (unsigned long long)pass);
			}
		if (window_rescale) { window_rescale = false; apply_window_scale(); menu.refresh(); }   // (the last pass's events asked)
		if (window_moved) { window_moved = false; remember_window(); }
		SDL_Event e;
		// WHAT THE VERSUS ASKS FOR, answered here because this is where the menu and the surfaces are: the
		// mode's own machine says WHAT it wants and never opens anything itself (fv2_versus.h).
		if (fv2_versus.wants == Fv2Versus::W_STAGE) {
			fv2_versus.wants = Fv2Versus::W_NONE;
			if (!versus_stages.tried) versus_stages.load(ren, find_assets(), stderr);
			if (versus_stages.ready) { versus_stages.show(); versus_pick = -1; versus_lock_ns = 0; }
			else {
				// No pictures, no page -- and the game is parked on this very tick, so it has to be let go of
				// again rather than left standing in Sega's empty sub-state for ever.
				if (game.emu_thread.joinable()) game.job_wait();
				fv2_versus.stage_cancelled(board);
			}
		} else if (fv2_versus.wants == Fv2Versus::W_TRAIN) {
			fv2_versus.wants = Fv2Versus::W_NONE;
			if (game.emu_thread.joinable()) game.job_wait();
			if (menu.ready()) {
				versus_train_up = true;
				versus_train_want = -1;
				// OPENED AS THE TOP PAGE and not pushed over the main one, which is where it parts from the
				// panel: this is a PAUSE. There IS a fight to go back to, so backing out of it has to put the
				// player back in the round, and that is what closing the menu does.
				menu.open(training_page());
				sync_menu_sound();
			}
		} else if (fv2_versus.wants == Fv2Versus::W_PANEL) {
			fv2_versus.wants = Fv2Versus::W_NONE;
			if (game.emu_thread.joinable()) game.job_wait();
			if (menu.ready()) {
				versus_panel_up = true;
				versus_panel_want = -1;
				// PUSHED OVER THE PORT'S OWN MAIN PAGE, not opened in its place. Backing out of the panel has to
				// lead somewhere: there is no fight to go back to, but there are the port's own settings and its
				// way out of the program, and a panel opened as the top page would have made those unreachable --
				// closing it only brings it straight back (fv2_versus.h). So Escape goes back to the main page,
				// and closing THAT is what puts the panel up again.
				menu.open(main_page());
				menu.push(versus_page());
				sync_menu_sound();
			} else fv2_versus.panel_chosen(board, Fv2Versus::L_REMATCH);   // (no menu to show it in: another match)
		}
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_EVENT_QUIT) running = false;
			// (a Mac's open-URL event, as SDL gives it: a link from the web, the game running or just started by it)
			if (e.type == SDL_EVENT_DROP_FILE && e.drop.data && links::is_link(e.drop.data)) arg_link = std::string(e.drop.data).substr(0, 64);
			if (e.type == SDL_EVENT_RENDER_DEVICE_RESET || e.type == SDL_EVENT_RENDER_TARGETS_RESET) textures_lost(e.type == SDL_EVENT_RENDER_DEVICE_RESET);
			if (e.type == SDL_EVENT_RENDER_DEVICE_LOST) { fprintf(stderr, "the graphics device was lost: closing\n"); running = false; }
			if (e.type == SDL_EVENT_GAMEPAD_ADDED || e.type == SDL_EVENT_GAMEPAD_REMOVED) { open_pads(); menu.refresh(); }
			if (e.type == SDL_EVENT_JOYSTICK_ADDED) give_unknown_sticks();   // (a gamepad's added event follows for one given a layout)
			if (e.type == SDL_EVENT_WINDOW_MOVED || e.type == SDL_EVENT_WINDOW_RESIZED || e.type == SDL_EVENT_WINDOW_MAXIMIZED ||
				e.type == SDL_EVENT_WINDOW_RESTORED)
				window_moved = true;
			if (e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN) exact_px = false;
			// (fullscreen by the system's own way, a Mac's green button: remembered as the menu's is)
			if ((e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN || e.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN) && !fs_win_on &&
				cfg.fullscreen != (e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN)) {
				cfg.fullscreen = e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN;
				cfg_dirty = true;
			}
			if (e.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN && cfg.window_scale > 0) window_rescale = true;
			// Window size: the window resized by hand (a corner dragged, maximised): Free again
			if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED && cfg.window_scale > 0 && !window_rescale && !is_fullscreen() &&
				(e.window.data1 != win_expect_w || e.window.data2 != win_expect_h)) {
				int pw = 0, ph = 0;
				SDL_GetWindowSize(win, &pw, &ph);
				if (pw == win_set_w && ph == win_set_h) window_rescale = true;   // (the same points: another density)
				else {
					fprintf(stderr, "window size: resized to %d x %d pixels: Free\n", e.window.data1, e.window.data2);
					cfg.window_scale = 0;
					exact_px = false;
					cfg_dirty = true;
					gov_fresh();
					menu.refresh();
				}
			}
			if (e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN || e.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN) {
				menu.refresh();
				if (!hidden && SDL_GetKeyboardFocus() != win) SDL_RaiseWindow(win);   // (the move to a new Space can lose it)
			}
			if (menu.handle_event(e)) continue;
			// THE STAGE PAGE'S OWN KEYS, before the game's: it stands over a game that is still running, parked
			// in Sega's empty sub-state, and it takes the keyboard and the pads for as long as it is up
			// (fv2_stages.h). Escape is left alone -- it belongs to this port's own menu.
			if (versus_stages.shown) {
				const int chose = versus_stages.handle_event(e, cfg.ctl);
				if (chose != -1) { versus_pick = chose; versus_stages.lock(); versus_lock_ns = SDL_GetTicksNS(); }
				const bool mine = e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP
				                  || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_UP
				                  || e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION;
				const bool escape = e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE;
				if (mine && !escape) continue;
			}
			if (fc.on && e.type == SDL_EVENT_MOUSE_MOTION && fc_grabbed) { fc_mouse[0] += e.motion.xrel; fc_mouse[1] += e.motion.yrel; }
			if (fc.on && e.type == SDL_EVENT_MOUSE_WHEEL) fc_wheel += e.wheel.y;
			// Fullscreen also with F and Alt+Enter, as VF1's and VF2's (after the menu's own events: typing in its
			// fields never does it; F not while a player has it as a control, nor with Ctrl, Alt or the command key)
			auto fullscreen_key = [&](const SDL_KeyboardEvent &k) {
				if (k.scancode == SDL_SCANCODE_RETURN && (k.mod & SDL_KMOD_ALT)) return true;
				if (k.scancode != SDL_SCANCODE_F || (k.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))) return false;
				for (const auto &c : cfg.ctl) for (int a = 0; a < C_COUNT; a++) if (c.key[a] == SDL_SCANCODE_F || c.key2[a] == SDL_SCANCODE_F) return false;
				return true;
			};
			if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && fullscreen_key(e.key)) {
				set_fullscreen(!is_fullscreen());
				continue;
			}
			if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
				switch (e.key.scancode) {
				case SDL_SCANCODE_ESCAPE: open_menu(); break;
				case SDL_SCANCODE_P: if (!online.playing() && !nvram_away) toggle_pause(); break;   // (a match can't pause)
				case SDL_SCANCODE_F3: if (!online.playing() && !nvram_away) reset_game(); break;
				case SDL_SCANCODE_F4: set_freecam(!fc.on, false); break;
				case SDL_SCANCODE_R: if (fc.on) fc.anchored = false; break;   // (the free camera back to the game's)
				case SDL_SCANCODE_F9:   // the timings in the title (and the log) every 2 s
					cfg.timings = !cfg.timings; cfg_dirty = true; title_now.clear();
					t9 = {}; t9.t0 = SDL_GetTicksNS();
					break;
				case SDL_SCANCODE_F5: set_scale(chosen_scale() % MAX_SCALE + 1); break;   // (the player's scale's next, not the governor's lowered one's: as the menu's row)
				case SDL_SCANCODE_F6: set_shape((aspect_i + 1) % N_ASPECTS); break;
				case SDL_SCANCODE_F11: set_fullscreen(!is_fullscreen()); break;
				case SDL_SCANCODE_F12: {
					// the picture as drawn (the render scale, antialiased, its shape), without the bars around it or
					// the screen filter, into Screenshots in the data folder, numbered, never overwritten (as VF2's)
					const std::string dir = data + "/Screenshots";
					std::filesystem::create_directories(dir, ec);
					char name[32];
					do snprintf(name, sizeof name, "/vf3_%04d.png", ++shot_n);
					while (std::filesystem::exists(dir + name, ec) && shot_n < 9999);
					SDL_FRect all, mid;
					picture_rect(all, mid);
					const SDL_Rect area = { int(std::lround(all.x)), int(std::lround(all.y)), int(std::lround(all.w)), int(std::lround(all.h)) };
					compose(false);
					read_window(dir + name, &area);
					fprintf(stderr, "screenshot %s\n", (dir + name).c_str());
					break;
				}
				default: break;
				}
			}
		}
		setup_poll();
		sync_menu_sound();
		if ((menu_was_open && !menu.is_open()) || std::exchange(menu_closed_elsewhere, false)) {
			// (not a match just left from the menu: Leave closes it before end_match has shown MATCH OVER, which it then didn't)
			if (online.phase() == Online::Phase::off && !match_on) { online.set_last_match({}); online.forget_failure(); }   // (MATCH OVER, COULDN'T CONNECT: just after, not for ever)
			if (fc_menu >= 0) { set_freecam(fc_menu == 1, false); fc_menu = -1; }   // (Display > Free camera)
			if (cfg_dirty && quit_after < 0 && cfg.save(settings_path)) cfg_dirty = false;
			if (!arcade_before.empty()) {
				const bool changed = arcade_before != arcade_bytes();
				arcade_before.clear();
				if (changed && !nvram_away) reset_game();   // (never in a match: that's a desync)
			}
			pstate[0] = pstate[1] = pad_state{};
			pstate[0].back_was = pstate[1].back_was = true;
			pstate[0].back_combo = pstate[1].back_combo = true;
			pstate[0].start_was = pstate[1].start_was = true;
			for (pad_state &s : pstate) s.menu_was = s.touch_was = s.sticks_was = true;
			restart_clock_real();
			gov_grace(2);
		}
		if (clock_reset) { clock_reset = false; frames_run = 0; restart_clock_real(); new_frame = true; }
		g_where = "online";
		online_pass();
		g_where = "the frames";
		// The free camera: off once a match of this player's own starts; on and off with a pad's View + R3; moved by
		// the real clock, the game running or not (keys, the mouse, any pad's sticks)
		{
			static uint64_t fc_t = 0;
			const uint64_t now = SDL_GetTicksNS();
			const float dt = fc_t ? float(std::min(0.1, double(now - fc_t) / 1e9)) : 0.0f;
			fc_t = now;
			if (fc.on && own_match()) set_freecam(false, false);
			static bool combo_was[2], lb_was[2], rb_was[2], y_was[2];
			for (int p = 0; p < 2; p++) {
				const bool c = pads[p] && SDL_GetGamepadButton(pads[p], SDL_GAMEPAD_BUTTON_BACK) && SDL_GetGamepadButton(pads[p], SDL_GAMEPAD_BUTTON_RIGHT_STICK);
				if (c && !combo_was[p] && !menu.is_open()) set_freecam(!fc.on, true);
				combo_was[p] = c;
			}
			// (the pointer captured while it's on, the menu closed and the window in front)
			const bool grab = fc.on && !menu.is_open() && !hidden && (SDL_GetWindowFlags(win) & SDL_WINDOW_INPUT_FOCUS);
			if (grab != fc_grabbed) { SDL_SetWindowRelativeMouseMode(win, grab); fc_grabbed = grab; }
			if (fc.on && !menu.is_open()) {
				freecam::Step st;
				const bool *ks = SDL_GetKeyboardState(nullptr);
				st.move[2] += float(ks[SDL_SCANCODE_W]) - float(ks[SDL_SCANCODE_S]);
				st.move[0] += float(ks[SDL_SCANCODE_D]) - float(ks[SDL_SCANCODE_A]);
				st.move[1] += float(ks[SDL_SCANCODE_E] || ks[SDL_SCANCODE_SPACE]) - float(ks[SDL_SCANCODE_Q] || ks[SDL_SCANCODE_LCTRL] || ks[SDL_SCANCODE_RCTRL]);
				if (ks[SDL_SCANCODE_LSHIFT] || ks[SDL_SCANCODE_RSHIFT]) st.speed *= 4;
				if (ks[SDL_SCANCODE_LALT] || ks[SDL_SCANCODE_RALT]) st.speed *= 0.25f;
				constexpr float TURN = 120;   // (degrees a second: the arrows, a stick all the way)
				st.yaw += TURN * dt * (float(ks[SDL_SCANCODE_RIGHT]) - float(ks[SDL_SCANCODE_LEFT]));
				st.pitch += TURN * dt * (float(ks[SDL_SCANCODE_UP]) - float(ks[SDL_SCANCODE_DOWN]));
				constexpr float SENS = 0.12f;   // (degrees a pixel)
				st.yaw += SENS * fc_mouse[0];
				st.pitch -= SENS * fc_mouse[1];
				bool boost = false;
				for (int p = 0; p < 2; p++) {
					SDL_Gamepad *gp = pads[p];
					if (!gp) continue;
					// (a stick's deadzone 0.15 round the middle, the rest squared)
					auto stick = [&](SDL_GamepadAxis ax, SDL_GamepadAxis ay, float &x, float &y) {
						x = SDL_GetGamepadAxis(gp, ax) / 32767.0f;
						y = SDL_GetGamepadAxis(gp, ay) / 32767.0f;
						const float m = std::min(1.0f, std::sqrt(x * x + y * y));
						if (m < 0.15f) { x = y = 0; return; }
						const float k = (m - 0.15f) / 0.85f;
						x = x / m * k * k;
						y = y / m * k * k;
					};
					auto trigger = [&](SDL_GamepadAxis a) { const float v = SDL_GetGamepadAxis(gp, a) / 32767.0f; return v < 0.15f ? 0.0f : std::pow((v - 0.15f) / 0.85f, 2.0f); };
					float lx, ly, rx, ry;
					stick(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, lx, ly);
					stick(SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, rx, ry);
					st.move[0] += lx;
					st.move[2] -= ly;
					st.move[1] += trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) - trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
					st.yaw += TURN * dt * rx;
					st.pitch -= TURN * dt * ry;
					boost |= SDL_GetGamepadButton(gp, SDL_GAMEPAD_BUTTON_LEFT_STICK);
					const bool lb = SDL_GetGamepadButton(gp, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER), rb = SDL_GetGamepadButton(gp, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
					const bool back = SDL_GetGamepadButton(gp, SDL_GAMEPAD_BUTTON_BACK);   // (View + LB, RB: the scale's and shape's)
					const bool y = SDL_GetGamepadButton(gp, SDL_GAMEPAD_BUTTON_NORTH);
					if (lb && !lb_was[p] && !back) fc.faster(-1);
					if (rb && !rb_was[p] && !back) fc.faster(1);
					if (y && !y_was[p]) fc.anchored = false;
					lb_was[p] = lb; rb_was[p] = rb; y_was[p] = y;
				}
				if (boost) st.speed *= 4;
				for (float &m : st.move) m = std::clamp(m, -1.0f, 1.0f);
				fc.step(st, dt);
				if (fc_wheel != 0) fc.faster(int(std::lround(fc_wheel)));
			}
			fc_mouse[0] = fc_mouse[1] = 0;
			fc_wheel = 0;
		}
		// THE PANEL ANSWERED, taken once the menu has closed, so the game is given back on the same pass the
		// line is acted on. Nothing was chosen means the player backed out, and there is nowhere to back out
		// to: the panel goes straight back up (fv2_versus.h).
		// The training page answered: EXIT leaves the round, and anything else is the round resumed.
		if (versus_train_up && !menu.is_open()) {
			versus_train_up = false;
			if (game.emu_thread.joinable()) game.job_wait();
			if (versus_train_want == 0) fv2_versus.train_pause_exit(board);
			versus_train_want = -1;
		}
		if (versus_panel_up && !menu.is_open()) {
			versus_panel_up = false;
			if (game.emu_thread.joinable()) game.job_wait();
			if (versus_panel_want >= 0) fv2_versus.panel_chosen(board, versus_panel_want);
			else fv2_versus.panel_dismissed();
			versus_panel_want = -1;
			menu.set_title(menu_title());
			sync_menu_sound();
		}
		// THE STAGE PAGE'S HOLD: the chosen picture blinks while the sound is heard, and only then is the
		// answer handed over -- the page used to vanish on the frame it was answered, so the sound that says
		// "chosen" began under the next screen (fv2_stages.h says how long, and why that long).
		if (versus_stages.shown && versus_stages.locked) {
			versus_stages.lock_t = double(SDL_GetTicksNS() - versus_lock_ns) / 1e9;
			if (versus_stages.lock_t >= fv2_stages::HOLD_S) {
				versus_stages.hide();
				if (game.emu_thread.joinable()) game.job_wait();
				if (versus_pick == fv2_stages::CANCELLED) fv2_versus.stage_cancelled(board);
				else fv2_versus.stage_chosen(board, versus_pick + 1);
				versus_pick = -1;
			}
		}
		// AND THE THREE SOUNDS, WHICH ARE THE GAME'S OWN, sent to its sound board as the console build sends
		// them: 0x26 moves, 0x23 decides, 0x27 backs out. The page says WHAT happened and this says what that
		// sounds like, so neither has to know the other's job. Drained once a pass and not where the events
		// are dispatched: that block `continue`s on every key, so a note handed over inside it would not
		// leave until the event after.
		if (versus_stages.want_sound) {
			const uint8_t fx = versus_stages.want_sound == fv2_stages::SND_MOVE ? 0x26
			                   : versus_stages.want_sound == fv2_stages::SND_VALIDATE ? 0x23 : 0x27;
			for (uint8_t b : { uint8_t(0xA0), uint8_t(0x2E), fx }) board.midi.push_back(b);
			versus_stages.want_sound = fv2_stages::SND_NONE;
		}
		// And the stage page opened from the end-of-match panel stops it too: the game is standing one frame
		// before the branch point that decides what a settled versus becomes (Fv2Versus::hold_game).
		const bool stopped = !online.playing() && (paused || menu.is_open() || online.starting()
		                                           || (versus_stages.shown && fv2_versus.hold_game()));
		const bool ff = !stopped && !online.playing() && SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_TAB];
		int due = 0;
		int pass_burst = 2;   // (the frames a pass may run, this pass: more when pictures take over a frame's time, below)
		if (stopped) {
			pace.stopped_s += double(SDL_GetTicksNS() - clock_t) / 1e9;   // (the menu's time isn't the game's)
			restart_clock_real();
		}
		else if (!rec.dir.empty()) {
			// the recording: before it starts, frames as fast as they go; then 60 pictures a second by the game's clock
			if (!rec.on && game_frame >= rec.from) {
				rec.on = true;
				rec.from = game_frame;
				rec.base = frames_run;
				int ww = 0, wh = 0;
				SDL_GetCurrentRenderOutputSize(ren, &ww, &wh);
				rec.w = ww & ~1; rec.h = wh & ~1;
				const std::string cmd = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s " + std::to_string(rec.w) + "x" + std::to_string(rec.h) +
				                        " -r " + std::to_string(rec.hz) + " -i - -c:v libx264 -preset slow -crf 12 -pix_fmt yuv420p '" + rec.dir + "/video.mp4'";
				rec.video = popen(cmd.c_str(), "w");
				rec.wav = fopen((rec.dir + "/sound.wav").c_str(), "wb");
				if (rec.wav) wav_header();
				fprintf(stderr, "record: from frame %llu, %dx%d\n", (unsigned long long)rec.from, rec.w, rec.h);
			}
			if (!rec.on) { due = 8; frame_clock = double(frames_run + due); }
			else {
				frame_clock = double(rec.base) + double(rec.n - rec.stopped_n + 1) * FRAME_HZ / double(rec.hz);
				due = std::max(0, int(int64_t(std::floor(frame_clock)) - int64_t(frames_run)));
			}
			frames_run += due;
		}
		else {
			const uint64_t now_ns = SDL_GetTicksNS();
			double dt = double(now_ns - clock_t) / 1e9;
			clock_t = now_ns;
			// (only while the passes keep to the screen's refreshes, a whole number of them apart on average: not with
			// vsync off or not honoured, a minimised or covered window, or a refresh rate that isn't the screen's; each
			// pass moves the clock by the whole refreshes it took, so a picture every other refresh steps evenly too,
			// and never back)
			static const bool no_even = getenv("VF3_NO_EVEN_PACE") != nullptr;   // (tests: by the real clock, as before)
			pass_avg += (dt - pass_avg) * 0.05;
			const double per = pass_avg * screen_hz, whole = std::round(per);
			const bool unseen_now = !hidden && (SDL_GetWindowFlags(win) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED));
			if (!no_even && cfg.smooth && !hidden && !unseen_now && screen_hz <= picture_cap() * 1.05 &&
				whole >= 1 && std::fabs(per - whole) < 0.12) {
				const double unit = 1.0 / screen_hz, step = std::max(1.0, std::round(dt * screen_hz)) * unit;
				even_real += dt;
				const double behind = even_real - even_shown;
				dt = std::fabs(behind - step) > 2 * unit ? behind : step + (behind - step) * 0.1;
				dt = std::max(0.0, dt);
				even_shown += dt;
				if (even_shown > 1e6) { even_real -= even_shown; even_shown = 0; }   // (kept small)
			} else even_real = even_shown = 0;
			double rate = FRAME_HZ;
			int low = 0;
			bool sound_full = false;
			// (a match's sound: its own thread's, to the real clock, set_sound_free above; alone: a frame's at a
			// time, the frames kept in step with the queue)
			if (audio && !online.playing()) {
				const int q = SDL_GetAudioStreamQueued(audio);
				if (q > frame_bytes * int(FRAME_HZ * 0.3)) sound_full = true;
				queue_avg += (q - queue_avg) * std::min(1.0, dt / 0.5);
				rate *= 1 - std::clamp((queue_avg / frame_bytes - QUEUED) * 0.005, -0.01, 0.01);
				if (q < frame_bytes) low = int(std::ceil(QUEUED - double(q) / frame_bytes));   // (under a frame's: extra frames)
			}
			rate *= 1 - online.slow_down();   // (a match: ahead of the other side, a little slower till it's caught up)
			frame_clock += dt * rate;
			due = int(int64_t(std::floor(frame_clock)) - int64_t(frames_run));
			if (due > 8) due = 1, frame_clock = double(frames_run + 1);
			due = std::max(due, low);
			if (due > 0) frame_clock = std::max(frame_clock, double(frames_run + due));
			due = std::max(due, 0);
			// (at most two frames a pass, the clock slipping the rest, unless pictures take over a frame's time: a
			// machine drawing the 3D on its CPU (no GPU renderer, an HD 4600) ran the game at 48-52 frames a second of
			// 57.5 with a picture every 40 ms; there a pass runs the frames due, up to 4 (6 past two frames' time), so
			// the game keeps its speed with fewer pictures: 57.4 frames a second here at 40 ms, 18 pictures)
			const int burst = picture_avg_ms > 2000.0 / FRAME_HZ ? 6 : picture_avg_ms > 1000.0 / FRAME_HZ ? 4 : 2;
			if (!ff && due > burst && due > low) { frame_clock -= due - std::max(burst, low); due = std::max(burst, low); }
			pass_burst = burst;
			if (ff) { due = 8; frame_clock = double(frames_run + due); }
			// (and never behind the veil: the game is walking itself out of a finished match there and nothing of
			// it is heard, so a full queue is no reason to hold it -- holding it is what left the way out standing
			// still behind a black screen for ever)
			else if (sound_full && !fv2_versus.veil) { due = 0; frame_clock = std::min(frame_clock, double(frames_run) + 1); }
			frames_run += due;
		}
		// Cheats > Dural's stage: what the pick does, said
		auto stage_pick_say = [&](dural_stage::Picker::Said said, int wait_s) {
			if (said) fprintf(stderr, "Dural's stage: %s\n", said == dural_stage::Picker::waiting ? ("the pick in " + std::to_string(wait_s) + " s").c_str() :
			                  said == dural_stage::Picker::no_version ? "the stage screen never gives this stage's Dural version" :
			                  said == dural_stage::Picker::vf3_version ? "the cave's VF3 version (Team Battle's: its Dural look)" : "not this time (online: no second left for it)");
			if (said == dural_stage::Picker::waiting && wait_s > 0)
				menu.toast(tr::fill(tr::DURAL_STAGE_WAIT, { { "n", std::to_string(wait_s) } }));
			else if (said == dural_stage::Picker::no_version) menu.toast(tr::DURAL_STAGE_NONE, 6);
			else if (said == dural_stage::Picker::vf3_version) menu.toast(tr::DURAL_STAGE_TB_CAVE, 6);
			else if (said == dural_stage::Picker::not_this_time)
				menu.toast(tr::DURAL_STAGE_NOT_NOW, 6);
		};
		// the inputs the game reads during a frame, set before it starts (or its first half)
		auto frame_inputs = [&](hotkey &hk, InputScript::Actions &act, bool &left_test) {
				// the inputs the game reads during the next frame: the script's, then the player's
				m3::Controls live;
				hk = read_inputs(live, pads, pstate, cfg.ctl);
				if (fc.on) live = m3::Controls();   // (the free camera: the keys and pads fly it, none reach the game)
				// (the stage page: it takes them, and the game is parked under it -- its own select cursor must not move)
				if (versus_stages.shown) live = m3::Controls();
				act = InputScript::Actions();
				if (scripted) act = script.step(script_ctl, game_frame);
				m3::Controls &c = board.controls;
				board.debug_mode = cfg.debug_mode && online.phase() == Online::Phase::off;   // (Arcade settings > Debug mode: offline only)
				auto mix = [](bool *a, const bool *b, const bool *d) { a[0] = b[0] || d[0]; a[1] = b[1] || d[1]; };
				mix(c.coin, script_ctl.coin, live.coin); mix(c.start, script_ctl.start, live.start);
				mix(c.test, script_ctl.test, live.test); mix(c.service, script_ctl.service, live.service);
				mix(c.up, script_ctl.up, live.up); mix(c.down, script_ctl.down, live.down);
				mix(c.left, script_ctl.left, live.left); mix(c.right, script_ctl.right, live.right);
				mix(c.punch, script_ctl.punch, live.punch); mix(c.kick, script_ctl.kick, live.kick);
				mix(c.guard, script_ctl.guard, live.guard); mix(c.escape, script_ctl.escape, live.escape);
				fv2_modes.controls(c);   // (Survival / Random: the press of Start the row hands the game)
				fv2_versus.controls(c);  // (Versus: the same, and then one for player 2 on the select screen)
				// TRAINING'S COLUMN, FED WITH THE PLAYER'S OWN CONTROLS and not with the game's memory, which
				// is the point of it: it has to show what was DONE, including what the game ignored -- a move
				// that did not come out because a direction was one frame short still shows. Player 1's, and
				// the damage it reads is what player 2 has just had taken off him.
				if (fv2_versus.training_on && fv2_versus.train_fighting && fv2_train.ready) {
					fv2_train.feed(c.up[0], c.down[0], c.left[0], c.right[0], c.punch[0], c.kick[0], c.guard[0]);
					if (fv2_versus.train_took[1] > 0) fv2_train.damage(fv2_versus.train_took[1]);
					fv2_versus.train_took[0] = fv2_versus.train_took[1] = 0;
				} else if (!fv2_versus.training_on && !fv2_train.lines.empty()) fv2_train.clear();
				// TRAINING: ONE PLAYER CHOOSES BOTH FIGHTERS, and the whole of how is fv2_versus.h's
				// (route_training). What belongs here is only that the controls exist here -- this is the one
				// place this port composes them -- and the ORDER: it comes AFTER the column, never before.
				// Routed first, it has already emptied player 1's controls by the time the column reads them,
				// and the column then shows nothing of what is being pressed.
				fv2_versus.route_training(board, c);
				// AND START IS THE TRAINING'S PAUSE, not the game's: the press is swallowed for the whole round
				// and the page is asked for on its edge (fv2_versus.h says why both). Here, because this is the
				// one place the frame's controls are composed.
				fv2_versus.train_pause_start(c);
				// and the announcer's two lines dropped across the frames the announcement is cut in
				game.mute_fight_voice = fv2_versus.training_on && fv2_versus.train_hush > 0;
				// Kuhn's colour wheel, turned by the same presses the game turns its own two with (Game::kuhn_tick):
				// Up forwards, Down backwards, because the game's own toggle answers to both.
				game.kuhn_tick(c.up[0] || c.up[1], c.down[0] || c.down[1]);
				// Honey's costume wheel, the same presses and the same rule (Game::honey_tick): positions 2 and 3
				// are her two Sega gated behind thirty straight wins.
				game.honey_tick(c.up[0] || c.up[1], c.down[0] || c.down[1]);
				stage_pick.trigger = cfg.dural_stage;
				for (int p = 0; p < 2; p++) {   // (Cheats > Dural's stage: the picker's inputs; offline, the byte set if need be)
					dural_stage::Picker::Said said;
					int wait_s;
					const uint16_t in = dural_stage::word(c, p), out = stage_pick.filter(board, p, in, 0, true, said, wait_s);
					if (out != in) dural_stage::set(c, p, out);
					stage_pick_say(said, wait_s);
				}
				team_mode_sync();
				// The arcade's test menu (RAM 0x102002, the profile's test_menu, is 4 while it's up; 0 at the attract, a fight, the boot): Down
				// moves (the service button) and Start selects (the test button), any pad or key, as VF1's and VF2's;
				// the menu's Service menu presses test once the game is past its boot; leaving it, the PC way restarts
				// at once past the boot (the game reboots through its own, about 7 s)
				const bool test_mode = board.profile->test_menu && board.ram.size() > board.profile->test_menu && board.ram[board.profile->test_menu ^ 3] == 4;
				test_mode_frames = test_mode ? test_mode_frames + 1 : 0;
				if (!in_test && test_mode_frames >= 30) in_test = true;
				left_test = false;
				if (in_test && !test_mode) { in_test = false; left_test = true; }
				if (in_test) {
					const bool down = c.down[0] || c.down[1], start = c.start[0] || c.start[1];
					if (down && !test_down_was) service_frames = 6;
					if (start && !test_start_was) test_frames = 6;
					test_down_was = down;
					test_start_was = start;
				}
				if (service_frames > 0) { c.service[0] = true; service_frames--; }
				if (test_pending && game_frame >= BOOT_FRAMES) { test_pending = false; test_frames = 10; }
				if (test_frames > 0) { c.test[0] = true; test_frames--; }
				game.builder.widen = std::max(1.0f, float(picture_aspect()) * 0.75f) * 1.05f;   // (a little more: smooth motion)
				game.builder.cull_off = fc.on;
		};
		if (online.playing()) {
			// A match: each frame through the session, with this player's input (whichever player's controls they
			// use; nothing while the menu's open); a frame that can't run yet (the other side behind, or keeping in
			// time) stays due, and the picture stays
			for (int i = 0; i < due && running && online.playing(); i++) {
				m3::Controls live;
				const hotkey hk = read_inputs(live, pads, pstate, cfg.ctl);
				if (scripted) {   // (tests: an input script's player 1 as this player's, in a match too)
					script.step(script_ctl, game_frame);
					const uint16_t sb = vf3net::pack(script_ctl, 0);
					vf3net::unpack(uint16_t(vf3net::pack(live, 0) | sb), 0, live);
				}
				uint16_t bits = menu.is_open() || fc.on ? 0 : uint16_t(vf3net::pack(live, 0) | vf3net::pack(live, 1) | step_carry);
				if (!online.watching()) {   // (Cheats > Dural's stage: this player's own input word, from the board as both sides have it; inputs only)
					stage_pick.trigger = cfg.dural_stage;
					dural_stage::Picker::Said said;
					int wait_s;
					bits = stage_pick.filter(board, online.local_player(), bits, online.delay_now(), false, said, wait_s);
					stage_pick_say(said, wait_s);
				}
				game.builder.widen = std::max(1.0f, float(picture_aspect()) * 0.75f) * 1.05f;
				game.builder.cull_off = fc.on;
				const uint64_t te = SDL_GetTicksNS();
				online.poll(double(te) / 1e6);
				if (hk == hotkey::menu) open_menu();
				if (emu_threaded && i + 1 == due) {   // (the pass's last: on the game's thread, taken next pass)
					match_job = { true, false, 0 };
					match_job_bits = bits;
					game.job_run([&, bits] {
						const uint64_t t0 = SDL_GetTicksNS();
						match_job.ok = online.step(bits);
						match_job.ms = double(SDL_GetTicksNS() - t0) / 1e6;
					});
					break;
				}
				if (!online.step(bits)) {
					step_carry = uint16_t(bits & ONE_SHOT);
					frames_run -= uint64_t(due - i);
					frame_clock = std::min(frame_clock, double(frames_run) + 1.0);
					break;
				}
				step_carry = 0;
				game.publish();
				game_frame++;
				pace.frames++;
				pace.emu_ms += double(SDL_GetTicksNS() - te) / 1e6;
				pass_kind = 3;
				new_frame = true;
				if (audio && !game.audio.empty())
					SDL_PutAudioStreamData(audio, game.audio.data(), int(game.audio.size() * sizeof(int16_t)));
				game.audio.clear();
				if (quit_after >= 0 && int64_t(game_frame) >= quit_after) running = false;   // (tests)
			}
			due = 0;
		}
		for (int i = 0; i < due && running; i++) {
			// A frame more than this pass's first (a slow pass let two fall due): started on the game's own thread, not
			// run here, and taken next pass (run here it made this pass slow too, and the next, one after another)
			// (with pictures over a frame's time (pass_burst over 2), the frames due run here but the last, as online's:
			// handed on from the second, the rest of the pass's were dropped, and a slow machine offline kept to a frame
			// or two a picture whatever the burst allowed)
			if (emu_threaded && i > 0 && !half && !pause_pending && !ff && cfg.smooth && (pass_burst <= 2 || i + 1 == due)) {
				frames_run -= uint64_t(due - i);
				frame_clock = std::min(frame_clock, double(frames_run) + 1.0);
				const uint64_t th = SDL_GetTicksNS();
				frame_inputs(half_hk, half_act, half_left);
				game.job_start(!ff);
				half = true;
				half_ns = SDL_GetTicksNS() - th;
				break;
			}
			uint64_t te = SDL_GetTicksNS();
			if (half) te -= half_ns;
			hotkey hk = hotkey::none;
			InputScript::Actions act;
			bool left_test = false;
			if (half) { hk = half_hk; act = half_act; left_test = half_left; half_hk = hotkey::none; half_act = InputScript::Actions(); }
			else frame_inputs(hk, act, left_test);
			if (half) {
				if (emu_threaded) game.job_wait();
				else game.finish_frame(!ff, true);
				half = false;
				pass_kind = std::max(pass_kind, 2);
			} else { game.run_frame(!ff, true); pass_kind = 3; }
			game.publish();
			game_frame++;
			if (game_frame == BOOT_FRAMES && !scripted && !skip_boot()) vf3net::set_versus_count(board, vf3net::random_versus_count());   // (the boot seen: as after an unseen one)
			if (game_frame == BOOT_FRAMES && scripted) if (const char *vc = getenv("VF3_VERSUS_COUNT")) vf3net::set_versus_count(board, uint32_t(atoi(vc)));   // (tests: that stage)
			if (game_frame == BOOT_FRAMES && !scripted && !skip_boot()) vf3net::set_random_seed(board, std::random_device{}());   // (as after an unseen boot)
			if (game_frame == BOOT_FRAMES && scripted) if (const char *rs = getenv("VF3_SEED")) vf3net::set_random_seed(board, uint32_t(strtoul(rs, nullptr, 0)));
			// (tests: the game's RAM hashed every 30 frames, VF3_TEST_RAM_LOG=file: the game the same whatever the display's
			// settings, Display > HUD's, V-Sync's, the frame limit's)
			if (static FILE *rl = getenv("VF3_TEST_RAM_LOG") ? fopen(getenv("VF3_TEST_RAM_LOG"), "w") : nullptr; rl && game_frame % 30 == 0) {
				fprintf(rl, "%llu %016llx\n", (unsigned long long)game_frame, (unsigned long long)fnv(board.ram.data(), board.ram.size()));
				fflush(rl);
			}
			// Arcade settings > CPU opponents' order: Random (issue #30; offline, Revision D). A Start that begins a game
			// seeds the game's random numbers from its frame clock (0x1ECC0: a word of the program at the clock's
			// 0x100000 low half), which stands still on the title screen, then marks the order to be shuffled (0x288E8:
			// bit 0x04000000 of 0x106008); the select's end shuffles it (0x2C028, 32 swaps from the seed 0x1060B0). So
			// when that mark appears the seed is set at random, before the shuffle uses it
			{
				static bool order_mark = false;
				const bool mark = board.profile == &m3::VF3_REV_D && board.ram.size() > 0x106008 && (board.ram[0x106008 ^ 3] & 4);
				if (mark && !order_mark && cfg.random_order && online.phase() == Online::Phase::off && !match_on && !nvram_away)
					vf3net::set_random_seed(board, scripted && getenv("VF3_SEED") ? uint32_t(strtoul(getenv("VF3_SEED"), nullptr, 0) * 0x9E3779B9u) : std::random_device{}());
				order_mark = mark;
			}
			game.hold_roster();   // the hidden fighters, put in as soon as the boot has unpacked the program
			game.settle_recompiler(game_frame);   // and the native code itself, for a program whose boot is not declared
			// Survival and Random: written the moment a game is running, put back when it is over (fv2_modes.h).
			// Not in an online match -- they write a byte of the running game, and both sides play the same game.
			fv2_modes.step(board, online.phase() == Online::Phase::off);
			// Versus: the same rule and the same reason -- every lever it pulls is a byte of the running game,
			// and the two sides of an online match play the same game (fv2_versus.h).
			fv2_versus.step(board, online.phase() == Online::Phase::off);
			// VF3_FV2_TRACE=1: the game's own state machine, printed WHENEVER IT CHANGES and not once a frame.
			// Everything the versus and its way out are built on is in one line -- the mode and sub-state, what
			// has been asked for, the scene index, the screen counter, the task register, and the three
			// questions this port asks of them. A transition log and not a dump: ten thousand identical lines
			// hide the one frame that matters, and every rule in fv2_versus.h and model3.cpp was settled by
			// reading a sequence like this one.
			if (m3::is_fv2(board.profile) && getenv("VF3_FV2_TRACE")) {
				static int was[6] = { -1, -1, -1, -1, -1, -1 };
				const int now[6] = { board.fv2_mode(), board.fv2_submode(), board.fv2_scene_index(),
				                     board.fv2_in_attract() ? 1 : 0, board.fv2_on_title() ? 1 : 0,
				                     board.fv2_players() };
				bool moved = false;
				for (int i = 0; i < 6; i++) if (now[i] != was[i]) moved = true;
				if (moved) {
					for (int i = 0; i < 6; i++) was[i] = now[i];
					fprintf(stderr, "fv2 %6llu  mode %2d sub %2d (asked %2d)  scene %3d  timer %6d  task %08X"
					                "  attract %d  title %d  players %d  match %s\n",
					        (unsigned long long)game_frame, now[0], now[1], board.fv2_submode_request(),
					        now[2], board.fv2_screen_timer(), unsigned(board.fv2_task_state()), now[3], now[4],
					        now[5], board.fv2_match_over() ? "decided" : "-");
				}
			}
			// VF3_FV2_GO_HOME=<frame>: the way out of a match asked for at that game frame, once, so a
			// scripted ONE-player run can measure it (fv2_versus.h says why it cannot be reached by playing).
			// VF3_FV2_GO_HOME_TITLE=1 for EXIT's road instead of CHANGE YOUR VIPER's.
			if (m3::is_fv2(board.profile)) {
				static const char *const go = getenv("VF3_FV2_GO_HOME");
				static bool went = false;
				if (go && !went && game_frame >= uint64_t(atoll(go))) {
					went = true;
					fv2_versus.measure_way_out(board, !getenv("VF3_FV2_GO_HOME_TITLE"));
				}
			}
			// and the select screen kept parked while the page of arenas is up: the one hold that page wants
			// renewed, the request being read and acted on by the game's dispatcher every tick.
			if (versus_stages.shown) board.fv2_park_stage_select();
			// a boot the player watches: the same check, once it is over
			if (!game.rebuilt_after_boot && game_frame >= BOOT_FRAMES) { game.rebuilt_after_boot = true; game.rebuild_from_ram_if_stale(); }
			pace.frames++;
			pace.emu_ms += double(SDL_GetTicksNS() - te) / 1e6;
			t9.frames++;
			t9.emu_ms += double(SDL_GetTicksNS() - te) / 1e6;
			gov.emu_ms += (std::min(double(SDL_GetTicksNS() - te) / 1e6, 4 * gov.emu_ms + 1) - gov.emu_ms) * 0.02;   // (a lone slow frame barely counts)
			new_frame = true;
			for (auto &s : act.shots) write_frame("build/host_" + s + ".png");
			if (act.quit) running = false;
			if (rec.wav && game_frame > rec.from) {
				fwrite(game.audio.data(), sizeof(int16_t), game.audio.size(), rec.wav);
				rec.wav_bytes += uint32_t(game.audio.size() * sizeof(int16_t));
			}
			if (audio && !game.audio.empty() && !ff && rec.dir.empty())   // (recording: to its file only, not queued for hours)
				SDL_PutAudioStreamData(audio, game.audio.data(), int(game.audio.size() * sizeof(int16_t)));
			game.audio.clear();
			for (auto &k : test_keys) if (k.second == game_frame) { send_key(k.first); window_shots.push_back(game_frame + 3); }
			if (quit_after >= 0 && int64_t(game_frame) >= quit_after) running = false;
			switch (hk) {
			case hotkey::menu: open_menu(); break;
			case hotkey::scale: set_scale(chosen_scale() % MAX_SCALE + 1); break;
			case hotkey::aspect: set_shape((aspect_i + 1) % N_ASPECTS); break;
			case hotkey::none: break;
			}
			if (left_test && g_pc_mode) { reset_game(); break; }
			if (menu.is_open() || pause_pending) break;
		}
		// The next frame's first half, when it's due within half a frame: smooth motion's pictures then each hold half
		// a frame's work at most (the pictures go between the last two frames finished: this one isn't yet)
		static const bool no_halves = getenv("VF3_NO_HALVES") != nullptr;   // (tests: whole frames, as before)
		if (!half && !pause_pending && !no_halves && rec.dir.empty() && running && !stopped && !ff && cfg.smooth && (due == 0 || emu_threaded) && !menu.is_open() && first_shown &&
			online.phase() == Online::Phase::off && !match_on && !nvram_away &&   // (online: whole frames, each through the session; none as one ends)
			frame_clock - double(frames_run) >= 0.5) {
			const uint64_t th = SDL_GetTicksNS();
			frame_inputs(half_hk, half_act, half_left);
			if (emu_threaded) game.job_start(!ff);
			else game.start_frame();
			half = true;
			pass_kind = std::max(pass_kind, 1);
			half_ns = SDL_GetTicksNS() - th;
		}
		if (pause_pending && !half) {   // (P: the frame it came in done)
			pause_pending = false;
			paused = true;
			// (the free camera turned on since that frame was started: built again as it sees it, nothing culled, its sky)
			if (fc.on && !online.playing()) {
				if (game.emu_thread.joinable()) game.job_wait();
				game.builder.cull_off = true;
				game.rebuild_view();
			}
		}
		// The picture: smooth motion's, between the last two frames, at every pass; else the newest frame's
		// (in a match, each frame as it is: a picture between two frames the rollback may yet change showed the
		// change as a ghost; and the in-between's time is better spent on the frames)
		const bool smooth = cfg.smooth && !ff && !online.playing();
		const uint64_t bt = SDL_GetTicksNS();
		const double cap = picture_cap();
		smooth_budget = std::min(2.0, smooth_budget + double(bt - smooth_t) * std::min(cap, 1e6) / 1e9);
		smooth_t = bt;
		const bool unseen = !hidden && (SDL_GetWindowFlags(win) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED));
		// (a screen no faster than the pictures' limit: a picture each refresh, its vsync the pace. By the budget alone a
		// refresh a hair early found it a hair short of one, and that refresh's picture was lost: 108-118 a second on a
		// 120 Hz screen. The budget only holds a faster screen to the limit.)
		static uint64_t screen_hz_t = 0;
		if (bt - screen_hz_t > 1000000000ull) {
			const bool first_look = !screen_hz_t;
			screen_hz_t = bt;
			const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
			const double hz_now = dm && dm->refresh_rate > 0 ? dm->refresh_rate : 60.0;
			if (hz_now != screen_hz || first_look) fprintf(stderr, "screen: %.2f Hz%s\n", hz_now, !hidden && hz_now <= 126 ? " (a picture each refresh)" : "");
			screen_hz = hz_now;
			int vs = 0;
			const bool vs_now = SDL_GetRenderVSync(ren, &vs) && vs != 0;
			if (vs_now != vsync_on || first_look) fprintf(stderr, "vsync: %s\n", vs_now ? "on" : "off (pictures by the budget, not a picture each refresh)");
			vsync_on = vs_now;
		}
		// (hidden, or vsync off: nothing paces the passes to the screen, a picture each pass was ~500 a second; as VF1's)
		const bool every_refresh = !hidden && vsync_on && screen_hz <= cap * 1.05;
		// (a limit under the game's own 57.5 a second, 30: its new frames' pictures by the budget too, every other one)
		const bool capped_low = cap < FRAME_HZ * 0.95;
		// (tests: VF3_TEST_NO_PICTURES, two games at once on a small machine, the frames' cost alone: a picture only now
		// and then)
		static const bool no_pictures = getenv("VF3_TEST_NO_PICTURES") != nullptr;
		// (a recording not yet started: the frames before it as fast as they go, a picture only now and then)
		const bool rec_wait = !rec.dir.empty() && !rec.on && first_shown;
		const bool draw = no_pictures || rec_wait ? first_shown ? (pass % 120 == 0) : true
		                              : rec.on || !first_shown || (fc.on && (every_refresh || smooth_budget >= 1)) ||   // (the free camera: moving, paused too)
		                                (smooth && !stopped && !unseen ? smooth_budget >= 1 || every_refresh   // (a new frame's in the in-between pictures: the limit holds)
		                                                               : new_frame && (!capped_low || smooth_budget >= 1 || stopped));
		// (tests: the free camera hooks' clock, and the path's events and this picture's time on it: between two frames
		// as far as the picture is)
		if (stopped) fc_stopped_passes++;
		if (fc_path.loaded) {
			const double tt = smooth && !stopped ? std::clamp(frame_clock - double(frames_run), 0.0, 1.0) : 1.0;
			fc_path_clock = double(game_frame + fc_stopped_passes) + (stopped ? 0.0 : tt - 1.0);
			for (freecam::Path::Event &e : fc_path.events) {
				if (e.done || double(game_frame + fc_stopped_passes) < e.t) continue;
				e.done = true;
				fprintf(stderr, "(test) the free camera's path: %s at %llu (frame %llu)\n", e.what.c_str(), (unsigned long long)(game_frame + fc_stopped_passes), (unsigned long long)game_frame);
				if (e.what == "on") set_freecam(true, false);
				else if (e.what == "off") set_freecam(false, false);
				else if (e.what == "pause") { if (!paused && !pause_pending) toggle_pause(); }
				else if (e.what == "unpause") { if (paused) toggle_pause(); else pause_pending = false; }
				else if (e.what == "quit") running = false;
			}
		}
		if (draw) {
			smooth_budget = std::max(0.0, smooth_budget - 1);
			t9.pictures++;
			const uint64_t td = SDL_GetTicksNS();
			double t = smooth && !stopped ? std::clamp(frame_clock - double(frames_run), 0.0, 1.0) : 1.0;
			if (stopped) t = 1.0;
			g_where = "drawing";
			draw_picture(t, new_frame);
			g_where = "drawn";
			if (test_load_ms > 0 && double(SDL_GetTicksNS() - start_ns) / 1e9 < test_load_s + 5)
				SDL_DelayNS(uint64_t(test_load_ms * scale * scale * 1e6));
			const double ms = double(SDL_GetTicksNS() - td) / 1e6;
			pace.draw_ms += ms;
			t9.draw_ms += ms;
			if (!stopped) picture_avg_ms += (std::min(ms, 200.0) - picture_avg_ms) * 0.1;
			pace.pictures++;
			new_frame = false;
			// the governor
			const uint64_t now = SDL_GetTicksNS();
			// (off for players, as VF1's and VF2's since its v0.1.10: the scale, the antialiasing and smooth motion
			// always the player's; its cuts held a fast Mac at 60 through the character select's loads. VF3_GOVERN:
			// on, for tests)
			static const bool governs = getenv("VF3_GOVERN") != nullptr;
			if (governs && now > gov.grace_until && !stopped && !ff && !unseen) {
				gov.fixed_ms = gov.pictures ? gov.fixed_ms + (std::min(picture_fixed_ms, ms) - gov.fixed_ms) * 0.05 : std::min(picture_fixed_ms, ms);
				gov.avg_ms = gov.pictures++ ? gov.avg_ms + (ms - gov.avg_ms) * 0.05 : ms;
				const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
				const double screen_hz = dm && dm->refresh_rate > 0 ? std::min(240.0f, dm->refresh_rate) : 60.0;
				const double hz = std::min(screen_hz, gov.smooth_off ? 60.0 : 120.0);   // (the pictures a second at most)
				const double frame_ms = 1000.0 / FRAME_HZ, emu = gov.emu_ms;
				// a picture each refresh (smooth) or each frame, with the game's frame: at 120 a second a game frame
				// comes with about every other picture, so each picture's share of it (it was taken whole from each,
				// and a 10 ms frame on an M4 Max left 120 a second no time at all: held to 60)
				const double budget = smooth ? 1000.0 / hz - emu * std::min(1.0, FRAME_HZ / hz) : frame_ms - emu;
				if (gov.pictures > 30) {
					if (gov.avg_ms > 0.9 * budget || gov.missing) {
						if (gov.missing) gov.missed_cuts++;
						if (gov.missing) fprintf(stderr, "governor: %d of %d refreshes missed (the GPU or the present, not the pictures' %.1f ms)\n", gov.was_missed, gov.was_passes, gov.avg_ms);
						if (smooth && !gov.smooth_off && hz > 65) {
							gov.smooth_off = true;
							fprintf(stderr, "governor: pictures take %.1f ms, over %.0f a second's time: smooth motion held to 60 pictures a second for now\n", gov.avg_ms, hz);
						} else if (!gov.missing && gov.avg_ms - gov.fixed_ms < 0.35 * budget) {
							// Most of a picture is the in-between and the triangles prepared, on the CPU at any scale: a lower
							// scale or less antialiasing would only make it look worse (a Steam Deck in Wolf's desert: 13 ms
							// pictures, the scale cut from 2x to 1x and still 13 ms). Said once.
							static bool said = false;
							if (!said) fprintf(stderr, "governor: pictures take %.1f ms, %.1f of it on the CPU at any scale: the scale and antialiasing kept\n", gov.avg_ms, gov.fixed_ms);
							said = true;
						} else if (aa_now() > 1) {
							gov_aa_cut = cfg.aa - (aa_now() - 1);
							fprintf(stderr, "governor: pictures take %.1f ms, over a frame's time: antialiasing lowered to %s for now\n", gov.avg_ms,
									aa_now() > 1 ? (std::to_string(aa_now()) + "x").c_str() : "off");
						} else if (scale > 1) {
							scale--;
							gov.scale_cut++;
							fprintf(stderr, "governor: pictures take %.1f ms, over a frame's time: the render scale lowered to %dx for now\n", gov.avg_ms, scale);
						}
						gov_grace(2);
						gov.calm_since = 0;
					} else if (gov.smooth_off || gov.scale_cut || gov_aa_cut) {
						// calm: the cut lifted after 10 s (longer for cuts again for refreshes missed: missed_cuts) well within the time the pictures would take then (the scale's
						// first, then the antialiasing's, then smooth motion)
						const int k = aa_now();
						const double want = gov.scale_cut ? gov.avg_ms * double((scale + 1) * (scale + 1)) / (scale * scale)
						                  : gov_aa_cut ? gov.avg_ms * double((k + 1) * (k + 1)) / (k * k) : gov.avg_ms;
						const double want_budget = gov.scale_cut || gov_aa_cut ? budget : 1000.0 / std::min(screen_hz, 120.0) - emu * std::min(1.0, FRAME_HZ / std::min(screen_hz, 120.0));
						if (want < 0.6 * want_budget) {
							if (!gov.calm_since) gov.calm_since = now;
							else if (now - gov.calm_since > (gov.missed_cuts > 3 ? 60 : 10ull << std::max(0, gov.missed_cuts - 1)) * 1000000000ull) {
								if (gov.scale_cut) { scale++; gov.scale_cut--; fprintf(stderr, "governor: calm again: the render scale back up to %dx\n", scale); }
								else if (gov_aa_cut) { gov_aa_cut--; fprintf(stderr, "governor: calm again: antialiasing back up to %dx\n", aa_now()); }
								else if (cfg.smooth) { gov.smooth_off = false; fprintf(stderr, "governor: calm again: smooth motion back to 120 pictures a second\n"); }
								gov_grace(2);
							}
						} else gov.calm_since = 0;
					}
				}
			}
		}
		compose();
		// the frame rate: the pictures shown a second, over the game (not the menu or a pause, where no new
		// pictures are made: hidden there, as VF1's and VF2's)
		const bool fps_shown = cfg.show_fps && !stopped;
		if (fps_shown) {
			static uint64_t fps_t = 0;
			static int fps_n = 0;
			if (draw) fps_n++;
			if (SDL_GetTicksNS() - fps_t > 500000000ull) {
				char b[32];
				snprintf(b, sizeof b, "%.0f FPS", fps_n * 1e9 / double(SDL_GetTicksNS() - fps_t));
				menu.set_fps(b);
				fps_t = SDL_GetTicksNS();
				fps_n = 0;
			}
		}
		menu.render(fps_shown);   // (the menu, or what's over the game: the FPS, a match's connection line, toasts, notices)
		for (auto it = window_shots.begin(); it != window_shots.end();)
			if (*it <= game_frame) { read_window("build/host_window_" + std::to_string(*it - 3) + ".png"); it = window_shots.erase(it); }
			else ++it;
		for (uint64_t s : shot_at) if (s == pass) read_window("build/host_window_at_" + std::to_string(pass) + ".png");
		if (static const char *ft = getenv("VF3_TEST_FREECAM"); ft) {   // (tests: the free camera at these frames)
			struct Ev { std::string what, arg; uint64_t at; bool done; };
			static std::vector<Ev> evs = [&] {
				std::vector<Ev> v;
				const std::string all = ft;
				size_t i = 0;
				while (i < all.size()) {
					// (what@F or what@F=arg, the arg itself may hold commas: move@F=x,y,z)
					const size_t at = all.find('@', i);
					if (at == std::string::npos) break;
					Ev e{ all.substr(i, at - i), "", strtoull(all.c_str() + at + 1, nullptr, 10), false };
					size_t j = at + 1;
					while (j < all.size() && isdigit((unsigned char)all[j])) j++;
					if (j < all.size() && all[j] == '=') {
						size_t k = j + 1;
						for (;;) {   // (up to the next comma followed by a name and an @)
							const size_t c = all.find(',', k);
							if (c == std::string::npos) { k = all.size(); break; }
							const size_t a = all.find('@', c);
							if (a != std::string::npos && all.find_first_of("=,", c + 1) > a) { k = c; break; }
							k = c + 1;
						}
						e.arg = all.substr(j + 1, k - j - 1);
						j = k;
					}
					v.push_back(e);
					i = j < all.size() ? j + 1 : j;
				}
				return v;
			}();
			// (trace@F: from then each frame's camera (its forward in the world, from the root matrix) and the game's own
			// place of the backdrop, in pixels: how the game turns its sky with its camera)
			static bool trace = false;
			static uint64_t traced = 0;
			if (trace && game_frame != traced) {
				traced = game_frame;
				const video::Scene &sc = game.view.cur();
				const int k = freecam::Cam::main_viewport(sc);
				if (k >= 0 && board.profile->backdrops.place) {
					const video::Mat4 &r = sc.viewports[size_t(k)].root;
					fprintf(stderr, "(trace) %llu fwd %.5f %.5f %.5f place %d %d fx %.2f\n", (unsigned long long)game_frame, -r.m[2], -r.m[6], -r.m[10],
					        int(int32_t(board.peek32(board.profile->backdrops.place + 4))), int(int32_t(board.peek32(board.profile->backdrops.place + 8))),
					        496.0f / (sc.viewports[size_t(k)].right - sc.viewports[size_t(k)].left));
				}
			}
			const uint64_t clock = game_frame + fc_stopped_passes;
			for (Ev &e : evs) {
				if (e.done || clock < e.at) continue;
				e.done = true;
				fprintf(stderr, "(test) the free camera: %s%s%s at %llu (frame %llu)\n", e.what.c_str(), e.arg.empty() ? "" : "=", e.arg.c_str(), (unsigned long long)clock, (unsigned long long)game_frame);
				// (anchored first if it isn't: the game's camera now)
				auto anchor = [&] {
					if (fc.anchored) return;
					const video::Scene &sc = game.view.cur();
					const int k = freecam::Cam::main_viewport(sc);
					fc.anchor(k >= 0 ? sc.viewports[size_t(k)].root : video::Mat4::identity());
				};
				// (log: the game's camera and its viewports; for the speed, where the models are in its view)
				auto info = [&] {
					const video::Scene &sc = game.view.cur();
					const int k = freecam::Cam::main_viewport(sc);
					{
						const video::TileGen::Panorama &pn = game.view.pano;
						fprintf(stderr, "(test) the free camera's sky: the map %s, %d x %d pixels, the screen at %d, %d; a turn %d pixels (%.3f of the map), the view's %.1f x %.1f pixels a radian; above %08x below %08x; turned %.1f, %.1f degrees\n%s",
						        pn.ok ? "found" : "not found", pn.w, pn.h, pn.x, pn.y, freecam::SKY_TURN, pn.w ? float(freecam::SKY_TURN) / pn.w : 0.0f, fc.fx, fc.fy, pn.above, pn.below,
						        fc.turn_yaw / freecam::DEG, fc.turn_pitch / freecam::DEG, game.tiles.backdrop_list(board).c_str());
						const video::TileGen::Panorama &gp = game.pano;
						fprintf(stderr, "(test) the free camera's sky's tiles: %d from the pattern RAM (%d of them in the ROM's picture too, %d the same pixels), %d from the ROM (the CROM's bank %d), %d neither\n",
						        gp.vram_tiles, gp.rom_compared, gp.rom_same, gp.rom_tiles, gp.rom_bank, gp.filled_tiles);
					}
					if (k < 0) { fprintf(stderr, "(test) the free camera: no game camera in this scene\n"); return; }
					const video::Viewport &vp = sc.viewports[size_t(k)];
					std::vector<float> d;
					float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
					for (const video::Model &m : vp.models) {
						d.push_back(std::sqrt(m.matrix.m[12] * m.matrix.m[12] + m.matrix.m[13] * m.matrix.m[13] + m.matrix.m[14] * m.matrix.m[14]));
						for (int c = 0; c < 3; c++) { lo[c] = std::min(lo[c], m.matrix.m[12 + c]); hi[c] = std::max(hi[c], m.matrix.m[12 + c]); }
					}
					std::sort(d.begin(), d.end());
					fprintf(stderr, "(test) the free camera: up (%.3f %.3f %.3f), pitch %.1f, %zu viewports, %zu models (distance: 10%% %.0f, median %.0f, 90%% %.0f; x %.0f to %.0f, y %.0f to %.0f, z %.0f to %.0f)\n",
					        fc.u[0], fc.u[1], fc.u[2], fc.pitch / freecam::DEG, sc.viewports.size(), vp.models.size(),
					        d.empty() ? 0.0f : d[d.size() / 10], d.empty() ? 0.0f : d[d.size() / 2], d.empty() ? 0.0f : d[d.size() * 9 / 10], lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]);
					for (size_t v = 0; v < sc.viewports.size(); v++)
						fprintf(stderr, "(test)   viewport %zu: full %d, root matrix %d, %zu models, priority %d\n", v, int(sc.viewports[v].full_screen), sc.viewports[v].root_matrix, sc.viewports[v].models.size(), sc.viewports[v].priority);
				};
				if (e.what == "on") set_freecam(true, false);
				else if (e.what == "off") set_freecam(false, false);
				else if (e.what == "pause") toggle_pause();
				else if (e.what == "reset") fc.anchored = false;
				else if (e.what == "log") info();
				else if (e.what == "trace") trace = !trace;
				else if (e.what == "quit") running = false;
				else if (e.what == "shot") { if (stopped) draw_picture(1.0, false); compose(); menu.render(false); read_window("build/host_freecam_" + (e.arg.empty() ? std::to_string(e.at) : e.arg) + ".png"); }
				else if (e.what == "yaw" || e.what == "pitch") {
					anchor();
					// (from the game's camera as it was when anchored: yaw@F=180 looks behind it, whatever came before)
					const float v = float(atof(e.arg.c_str())) * freecam::DEG;
					if (e.what == "yaw") fc.yaw = v;
					else fc.pitch = std::clamp(fc.pitch0 + v, -89 * freecam::DEG, 89 * freecam::DEG);
				}
				else if (e.what == "move") {
					anchor();
					float x = 0, y = 0, z = 0;
					sscanf(e.arg.c_str(), "%f,%f,%f", &x, &y, &z);
					fc.move_by(x, y, z);
				}
			}
		}
		if (static const char *rs = getenv("VF3_TEST_RESIZE"); rs) {   // (tests: the window resized as by hand, "WxH@pass")
			int rw = 0, rh = 0, rx = 0, ry = 0;
			unsigned long long at = 0;
			if (sscanf(rs, "%dx%d+%d+%d@%llu", &rw, &rh, &rx, &ry, &at) == 5 && pass == at) { SDL_SetWindowSize(win, rw, rh); SDL_SetWindowPosition(win, rx, ry); SDL_SyncWindow(win); }
			else if (sscanf(rs, "%dx%d@%llu", &rw, &rh, &at) == 3 && pass == at) { SDL_SetWindowSize(win, rw, rh); SDL_SyncWindow(win); }
		}
		if (static const char *ws = getenv("VF3_TEST_WINDOW_LOG"); ws && pass % 20 == 0) {   // (tests: the window's pixels and Window size)
			int pw = 0, ph = 0;
			SDL_GetWindowSizeInPixels(win, &pw, &ph);
			SDL_FRect all, mid;
			picture_rect(all, mid);
			fprintf(stderr, "(test) pass %llu: the window %d x %d pixels, window_scale %d, the picture %.1f x %.1f, its 4:3 %.1f x %.1f at %.1f\n",
			        (unsigned long long)pass, pw, ph, cfg.window_scale, all.w, all.h, mid.w, mid.h, mid.x);
		}
		if (!running && quit_after >= 0) {
			if (game.emu_thread.joinable()) game.job_wait();   // (a frame's half may still be running)
			write_frame("build/host_last.png");
			read_window("build/host_window.png");
		}
		if (rec.on && rec.video) {
			if (SDL_Surface *s = SDL_RenderReadPixels(ren, nullptr)) {
				if (SDL_Surface *c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_ABGR8888)) {
					for (int y = 0; y < rec.h && y < c->h; y++)
						fwrite(static_cast<uint8_t *>(c->pixels) + size_t(y) * c->pitch, 4, size_t(rec.w), rec.video);
					SDL_DestroySurface(c);
				}
				SDL_DestroySurface(s);
			}
			rec.n++;
			if (stopped) {   // (a paused picture: the game's clock stands still, the sound silent for its time, in step)
				rec.stopped_n++;
				if (rec.wav) {
					static uint64_t silent = 0;   // (samples written for them, to the whole sample over the pause)
					const uint64_t want = rec.stopped_n * uint64_t(SOUND_RATE) / uint64_t(rec.hz);
					const std::vector<int16_t> zero(size_t(want - silent) * 2, 0);
					fwrite(zero.data(), sizeof(int16_t), zero.size(), rec.wav);
					rec.wav_bytes += uint32_t(zero.size() * sizeof(int16_t));
					silent = want;
				}
			}
			if (rec.n % (uint64_t(rec.hz) * 10) == 0) fprintf(stderr, "record: %.0f s\n", rec.n / double(rec.hz));
			if (game_frame >= rec.to) running = false;
		}
		pass_work_ns = SDL_GetTicksNS() - pass_t0;
		g_where = "presenting";
		SDL_RenderPresent(ren);
		g_where = "presented";
		{   // the governor's count of refreshes missed (above)
			static uint64_t last_present = 0;
			const uint64_t now_p = SDL_GetTicksNS();
			// (only passes whose own work fit in a refresh: one that ran long on the CPU before its present, the game's
			// frame loading a stage or a fighter (the character select, the intros: 11 ms before the present), is no
			// sign of the GPU or the present falling behind, and fewer pictures wouldn't help it. Counted, those
			// loads alone held smooth motion at 60 on an M4 Max at 4x.)
			if (last_present && quit_after < 0 && rec.dir.empty() && every_refresh && draw && smooth && !stopped && !unseen && now_p > gov.grace_until &&
				double(pass_work_ns) < 1e9 / screen_hz) {
				gov.win_passes++;
				if (double(now_p - last_present) > 1.5e9 / screen_hz) gov.win_missed++;
			}
			last_present = now_p;
			if (now_p - gov.win_t0 > 3000000000ull) {
				gov.missing = gov.win_passes > 100 && gov.win_missed * 10 > gov.win_passes;
				gov.was_passes = gov.win_passes; gov.was_missed = gov.win_missed;
				gov.win_t0 = now_p;
				gov.win_passes = gov.win_missed = 0;
			}
		}
		if (!first_shown) {
			first_shown = true;
			if (!hidden) { SDL_ShowWindow(win); SDL_RaiseWindow(win); }
			fprintf(stderr, "first picture %.2f s after the start\n", double(SDL_GetTicksNS() - start_ns) / 1e9);
		}
		shown = true;
		if (focus_checks > 0 && !hidden && first_shown) {
			const bool ours = SDL_GetKeyboardFocus() == win;
			if (--focus_checks % 30 == 0 && !ours) SDL_RaiseWindow(win);
			if (focus_checks == 0 || ours) {
				fprintf(stderr, "keyboard: %s\n", ours ? "ours" : "not ours (click the window)");
				focus_checks = 0;
			}
		}
		if (hidden) SDL_DelayNS(1000000);   // (no vsync to wait for when hidden on some systems)
		else if (unseen) SDL_DelayNS(2000000);   // (a minimised window's present may not wait: not a core spun)
		{   // at most a pass every 2 ms, as VF1's and VF2's: with vsync off (forced so, or not taken) or a minimised
			// window, the present returns at once, and the passes ran flat out (a core and the GPU at full tilt)
			static uint64_t last_pass = SDL_GetTicksNS();
			const uint64_t tn = SDL_GetTicksNS();
			if (!hidden && tn - last_pass < 2000000) SDL_DelayNS(2000000 - (tn - last_pass));
			last_pass = SDL_GetTicksNS();
		}
		// the title: the scale and shape, or (F9) the timings
		if (cfg.timings && SDL_GetTicksNS() - t9.t0 >= 2000000000ull) {
			const double secs = double(SDL_GetTicksNS() - t9.t0) / 1e9;
			char t[200];
			snprintf(t, sizeof t, "%s  %dx  %.1f frames/s  %.1f pictures/s  game %.2f ms/frame  picture %.2f ms", board.profile->name, scale, t9.frames / secs,
					 t9.pictures / secs, t9.frames ? t9.emu_ms / t9.frames : 0.0, t9.pictures ? t9.draw_ms / t9.pictures : 0.0);
			SDL_SetWindowTitle(win, t);
			fprintf(stderr, "%s\n", t);
			t9 = {};
			t9.t0 = SDL_GetTicksNS();
		} else if (!cfg.timings) {
			char t[128];
			if (cfg.aspect) snprintf(t, sizeof t, "%s  %dx  %s", board.profile->name, scale, ASPECT_NAMES[cfg.aspect]);
			else snprintf(t, sizeof t, "%s  %dx  fit (%.2f:1)", board.profile->name, scale, picture_aspect());
			if (title_now != t) { title_now = t; SDL_SetWindowTitle(win, t); }
		}
		if (SDL_GetTicksNS() - pace.t0 > (pace_log ? 2000000000ull : 10000000000ull)) {
			const double all_s = double(SDL_GetTicksNS() - pace.t0) / 1e9, s = std::max(0.001, all_s - pace.stopped_s);
			const double pics = std::max(1, pace.pictures);
			char stopped_note[64] = "";
			if (pace.stopped_s >= 0.05) snprintf(stopped_note, sizeof(stopped_note), " (of %.1f s: %.1f s in the menu or paused)", all_s, pace.stopped_s);
			fprintf(stderr, "pace: %.1f frames/s, %.1f pictures/s%s (%llu between frames, %llu at a cut); a frame %.2f ms; a picture %.2f ms (%s %.2f, uploads %.2f), %dx (%d x %d)%s%s; sound queued %d bytes\n",
					pace.frames / s, pace.pictures / all_s, stopped_note, (unsigned long long)between_n, (unsigned long long)cut_n, pace.frames ? pace.emu_ms / pace.frames : 0.0,
					pace.draw_ms / pics, g3_shown ? "the GPU's set-up" : "the CPU's 3D", g3_shown ? pace.gpu_ms / pics : (pace.draw_ms - pace.upload_ms) / pics,
					pace.upload_ms / pics, scale, tex_w, tex_h, aa_now() > 1 ? (", antialiasing " + std::to_string(aa_now()) + "x").c_str() : ", antialiasing off", gov.smooth_off ? ", smooth motion held to 60 a second" : "", audio ? SDL_GetAudioStreamQueued(audio) : -1);
			if (game.free_stream) fprintf(stderr, "  a match's sound, to the real clock: ran dry %d times\n", game.sound_dry.exchange(0));
			if (const std::string pl = sysinfo::placement(); !pl.empty()) fprintf(stderr, "  %s\n", pl.c_str());
			if (g3_shown && pics > 0)
				fprintf(stderr, "  a picture's 3D: the in-between %.2f ms, the triangles prepared %.2f ms, the GPU's renderer %.2f ms (its set-up %.2f, the rest waiting on the GPU)\n",
						pace.interp_ms / pics, pace.prep_ms / pics, pace.g3_wall_ms / pics, pace.gpu_ms / pics);
			if (const int ns = pace.slow[0] + pace.slow[1] + pace.slow[2] + pace.slow[3])
				fprintf(stderr, "  passes over a refresh and a half: %d (pictures only %d, first halves %d, second halves %d, whole frames %d), their work before the present %.2f ms\n",
						ns, pace.slow[0], pace.slow[1], pace.slow[2], pace.slow[3], pace.slow_work_ms / ns);
			if (game.emu_thread.joinable()) game.job_wait();   // (its counts: not while a frame's adding to them)
			if (game.part_n) {
				const double n = double(game.part_n);
				fprintf(stderr, "  a frame's parts: the board %.2f ms, waiting for the sound %.2f, the scene %.2f, the 2D layers %.2f, the sky %.2f\n",
						game.part_ms[0] / n, game.part_ms[1] / n, game.part_ms[2] / n, game.part_ms[3] / n, game.part_ms[4] / n);
			}
			for (double &v : game.part_ms) v = 0;
			game.part_n = 0;
			pace = {};
			pace.t0 = SDL_GetTicksNS();
			between_n = cut_n = 0;
		}
		// the settings (a hotkey's change: Steam can end the game without a quit) saved every 3 s when changed, and the
		// NVRAM (the game writes its rankings and settings as it goes: the arcade's bookkeeping changes it all through
		// play) once a minute, as VF1's and VF2's; at the quit, whatever's changed
		static uint64_t nvram_t = SDL_GetTicksNS();
		if (SDL_GetTicksNS() - nvram_t > 60000000000ull) {
			nvram_t = SDL_GetTicksNS();
			save_nvram();
		}
		if (SDL_GetTicksNS() - save_t > 3000000000ull) {
			save_t = SDL_GetTicksNS();
			if (cfg_dirty && !menu.is_open() && quit_after < 0 && cfg.save(settings_path)) cfg_dirty = false;
		}
		// (a refresh and a half of this screen's: at 60 Hz every pass waiting on vsync was over the 120 Hz one's)
		if (!stopped && double(SDL_GetTicksNS() - pass_t0) > 1.5e9 / std::max(60.0, screen_hz)) { pace.slow[pass_kind]++; pace.slow_work_ms += double(pass_work_ns) / 1e6; }
		(void)shown;
	}
	g_where = "quitting";   // (the watchdog's: passes stop here for good)
	if (game.emu_thread.joinable()) game.job_wait();   // (a match's step still running)
	if (flag_atlas) SDL_DestroySurface(flag_atlas);
	flag_atlas = nullptr;
	online.stop();   // (closed in a match: the other side is told at once, not after a silence)
	Online::flush(1500);   // (and the lobby told: a room closed, a search left)
	links::stopped(data);
	if (nvram_away) {   // (closed in a match: this player's own NVRAM back, to be saved, not the host's)
		if (game.emu_thread.joinable()) game.job_wait();
		board.backup = own_backup;
		memcpy(board.eeprom.regs, own_eeprom, sizeof own_eeprom);
		nvram_away = false;
	}
	saver.finish();
	saved_hash = ~nvram_hash();   // (the last copies written here whatever the writer did)
	save_nvram(true);
	rec_stop();
	remember_window();
	if (cfg_dirty && quit_after < 0) cfg.save(settings_path);
#ifdef _WIN32
	// (Game > Version: the new process may bring its window to the front; Windows lets a process do that only if
	// the one in front allows it, and this window goes before the new one opens: a window not in front gets no
	// pad input, issue #17)
	if (restart) AllowSetForegroundWindow(ASFW_ANY);
#endif
	game.set_sound_free(nullptr, 0);   // (the sound thread off the stream first)
	if (audio) SDL_DestroyAudioStream(audio);
	if (chime_stream) SDL_DestroyAudioStream(chime_stream);
	for (auto &p : pads) if (p) SDL_CloseGamepad(p);
	menu_owner.reset();
	if (g3.tex) SDL_DestroyTexture(g3.tex);
	gpu3d.shutdown();
	SDL_DestroyTexture(tex3d);
	if (glass) SDL_DestroyTexture(glass);
	if (crt_tex) SDL_DestroyTexture(crt_tex);
	crt_paint.release();
	if (tex_pano) SDL_DestroyTexture(tex_pano);
	SDL_DestroyTexture(tex_below);
	SDL_DestroyTexture(tex_above);
	if (dural_tex) SDL_DestroyTexture(dural_tex);
	SDL_DestroyRenderer(ren);
	SDL_DestroyWindow(win);
	marker_done(true);
	SDL_Quit();
	fprintf(stderr, "quit after %llu frames\n", (unsigned long long)game_frame);
	if (restart) {
		fprintf(stderr, "starting again (Game > Version)\n");
		fflush(stderr);
		if (!relaunch(argc, argv)) fprintf(stderr, "couldn't start the game again: start it yourself\n");
	}
	return 0;
}
