// The player's own ROM set, read straight from the zip: every ROM checked by CRC and laid out as the Model 3
// sees it. Which programs this build knows is the profiles' business (src/machine/profile.h) -- Virtua Fighter 3
// Revision D ("vf3", Step 1.0), Team Battle ("vf3tb") and Fighting Vipers 2 ("fvipers2", Step 2.0) -- and which
// one a zip holds is found from the CRCs in it, so the same binary runs any of them.
#pragma once
#include "profile.h"
#include <cstdint>
#include <string>
#include <vector>

namespace romset {

struct result
{
	bool ok = false;
	std::string error;               // what's missing or wrong, for the player
	std::string set;                 // MAME's name for the set that was found ("vf3", "fvipers2")
	std::string title;               // the game's title, for the player
	int stepping = 0x10;             // the board: 0x10 Step 1.0, 0x20 Step 2.0
	uint32_t crypto_key = 0;         // the 315-5881 security chip's key, 0 for a set with no security board
	std::vector<uint8_t> crom;       // fixed CROM, 8 MB at 0xFF800000: the program ROMs at the top, banked CROM 0 below
	std::vector<uint8_t> banked;     // banked CROM, 128 MB (the ROMs, mirrored to fill it)
	std::vector<uint8_t> vrom;       // the Real3D's texture ROMs, 64 MB (the ROMs, mirrored to fill it)
	std::vector<uint8_t> sound;      // the sound board's 68000 program, 512 KB
	std::vector<uint8_t> samples;    // the SCSPs' samples, 16 MB (the ROMs, mirrored to fill it)
	// Whether the sound board's two ROMs were there to read. A zip set that loads always has them -- they are
	// part of what makes it that set. The Yakuza package has NEITHER of them (that version plays recorded
	// streams instead), so a set read from fv2.par comes with both regions at zero WHATEVER ELSE IS IN THAT
	// FOLDER -- load_par borrows nothing from a MAME set to fill them. The 68000 and the SCSPs would run on
	// nothing, and the host is to leave the sound board alone and say so.
	bool sound_roms = true;
	// The program the boot puts in RAM at 0, host-order words, for sets whose program is compressed in the CROM
	// (Fighting Vipers 2: a gzip at the fixed CROM's offset 0, decompressed by the game's own boot stub). Empty
	// for a set whose program the boot copies from the CROM as it stands (Virtua Fighter 3): Model3 reads it from
	// the CROM itself.
	std::vector<uint32_t> program;

	bool is_vf3() const { return set == "vf3"; }
	// Either release of Fighting Vipers 2: Revision A, and the first release the Yakuza package carries
	bool is_fvipers2() const { return set == "fvipers2" || set == "fvipers2o"; }
};

// The sets this build knows, as the file names they are usually kept under ("vf3.zip", ...), the one this
// port was written for first. A program looking for a player's ROMs tries them in this order.
std::vector<std::string> known_zip_names();

// The same, with the Yakuza package's own file name after them ("fv2.par"): what a ROM folder is looked at
// for, and what is kept beside the port when a player picks their file.
std::vector<std::string> known_set_names();

// The CROM regions come back as host-order 32-bit words (as the CPU core reads them); the others as the bytes
// of the big-endian words.
result load(const std::string &zip, const m3::Profile &profile = m3::VF3_REV_D);
// Which program a Yakuza package holds, read from its program ROMs alone (Fighting Vipers 2 in Yakuza Kiwami 2:
// one PARC archive whose files are the board's own regions, yakuza/README.md). It is the game's FIRST RELEASE
// there, "fvipers2o", not Revision A. nullptr for a file that is no package this build knows.
const m3::Profile *set_in_par(const std::string &par);
// The set from that archive instead of a zip. Its ROM data is checked region by region against the hashes
// yakuza/src/machine/par.h keeps, and the sound board's two ROMs are not in the archive at all. They are NOT
// fetched from a zip beside it: the two ways of playing this game are kept apart, and result::sound_roms comes
// back false so that the host plays the package's own bank instead.
result load_par(const std::string &par, const m3::Profile &profile = m3::FV2O_REV);
// The programs a zip holds whole (every ROM's CRC in its directory, or a clone's in its parent's zip beside it),
// from the zips' directories only: load() still checks each ROM's data
std::vector<const m3::Profile *> sets_in(const std::string &zip);

} // namespace romset
