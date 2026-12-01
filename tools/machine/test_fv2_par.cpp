// The Yakuza package against the MAME sets: the same loader, region by region, and every program ROM in the
// archive named by its own CRC32.
//
//     test_fv2_par <fv2.par> [a zip of either release]
//
// What it says with the archive alone: which release is in it, what its three regions hash to (the numbers
// yakuza/src/machine/par.h keeps), and what each of its four program ROMs would be as a file -- which is what
// tells the first release from Revision A. With a zip as well, the regions are compared byte for byte: the data
// ROMs must be the same whichever release the zip is, since the two releases share them, and the program ROMs
// must be the same only when the zip is the same release.
//
// Neither the archive nor a set is in this repository: this is a test the player runs on their own files, like
// the rest of what reads a ROM here.
#include "par.h"
#include "../../src/machine/profile.h"
#include "../../src/machine/romset.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failed = 0;

static void ok(bool good, const char *what)
{
	printf("%s  %s\n", good ? "ok  " : "FAIL", what);
	if (!good) failed++;
}

template <class T>
static bool same(const std::vector<T> &a, const std::vector<T> &b, const char *what, bool want_same = true)
{
	size_t at = a.size() == b.size() ? a.size() : 0;
	if (a.size() == b.size())
		for (size_t i = 0; i < a.size(); i++)
			if (a[i] != b[i]) { at = i; break; }
	const bool identical = a.size() == b.size() && at == a.size();
	if (want_same && !identical) {
		if (a.size() != b.size()) printf("FAIL  %s: %zu bytes against %zu\n", what, a.size() * sizeof(T), b.size() * sizeof(T));
		else printf("FAIL  %s: the first difference at %zu of %zu\n", what, at, a.size());
		failed++;
	} else {
		ok(want_same == identical, what);
	}
	return identical;
}

// A ROM as a file, out of the region it was laid into: place() in romset.cpp, the other way round
static std::vector<uint8_t> as_a_file(const std::vector<uint8_t> &region, const m3::RomFile &ro, size_t region_size)
{
	const size_t chips = region_size / ro.stride;
	std::vector<uint8_t> out(chips * ro.chunk, 0);
	for (size_t i = 0; i < chips; i++)
		for (uint32_t j = 0; j < ro.chunk; j++)
			out[i * ro.chunk + j] = region[ro.offset + i * ro.stride + (ro.swap ? ro.chunk - 1 - j : j)];
	return out;
}

// The fixed CROM comes back as host-order words; the ROMs went in as the bytes of the big-endian ones
static std::vector<uint8_t> big_endian_words(std::vector<uint8_t> v)
{
	for (size_t i = 0; i + 3 < v.size(); i += 4) {
		const uint8_t w[4] = { v[i + 3], v[i + 2], v[i + 1], v[i] };
		memcpy(&v[i], w, 4);
	}
	return v;
}

int main(int argc, char **argv)
{
	if (argc < 2) {
		fprintf(stderr, "test_fv2_par <fv2.par> [a zip of either release]\n");
		return 2;
	}
	const m3::Profile *in_par = romset::set_in_par(argv[1]);
	if (!in_par) {
		printf("FAIL  %s is no Fighting Vipers 2 package this build knows\n", argv[1]);
		return 1;
	}
	printf("ok    the archive holds \"%s\" -- %s\n", in_par->set, in_par->title);
	const romset::result par_set = romset::load_par(argv[1], *in_par);
	if (!par_set.ok) {
		printf("FAIL  %s\n", par_set.error.c_str());
		return 1;
	}
	ok(true, "read whole: the program ROMs, the four banks of CROM and the textures");
	printf("      the sound board's ROMs: %s\n",
	       par_set.sound_roms ? "from a MAME set beside the archive" : "not there (the board would run on zeros)");

	par::Fv2Set raw;
	std::string why;
	if (par::load_fv2(argv[1], raw, why))
		printf("      par::KNOWN_SETS: { \"%s\", 0x%08X, 0x%08X, 0x%08X }\n", raw.set.c_str(),
		       par::crc32_of(raw.crom.data(), raw.crom.size()),
		       par::crc32_of(raw.banked.data(), raw.banked.size()),
		       par::crc32_of(raw.vrom.data(), raw.vrom.size()));

	// Every program ROM in the archive, as the file it would be, against the CRC32 its profile lists: this is
	// what names the release, since the two releases differ in these four ROMs and nowhere else.
	const std::vector<uint8_t> crom_be = big_endian_words(par_set.crom);
	bool named = true;
	for (size_t i = 0; i < in_par->rom_count; i++) {
		const m3::RomFile &ro = in_par->roms[i];
		if (ro.region != m3::ROM_CROM) continue;
		const std::vector<uint8_t> file = as_a_file(crom_be, ro, in_par->board.region[m3::ROM_CROM]);
		const uint32_t crc = par::crc32_of(file.data(), file.size());
		printf("%s  %-14s %7zu bytes, CRC32 %08X%s\n", crc == ro.crc ? "ok  " : "FAIL", ro.name, file.size(), crc,
		       crc == ro.crc ? "" : " -- the table says another number");
		named = named && crc == ro.crc;
		if (crc != ro.crc) failed++;
	}
	ok(named, "the four program ROMs in the archive are that set's, each by its own CRC32");

	if (argc < 3) {
		printf("\n%s (no zip given: nothing was compared)\n", failed ? "FAILED" : "read, and nothing to compare");
		return failed ? 1 : 0;
	}

	const std::vector<const m3::Profile *> in_zip = romset::sets_in(argv[2]);
	if (in_zip.empty()) {
		printf("FAIL  %s is no set this build knows\n", argv[2]);
		return 1;
	}
	const m3::Profile &zp = *in_zip.front();
	printf("\nok    the zip holds \"%s\" -- %s\n", zp.set, zp.title);
	const romset::result zip_set = romset::load(argv[2], zp);
	if (!zip_set.ok) {
		printf("FAIL  %s\n", zip_set.error.c_str());
		return 1;
	}
	const bool same_release = par_set.set == zip_set.set;
	// the data ROMs: the same in both releases, so these must match whichever zip this is
	same(par_set.banked, zip_set.banked, "the banked CROM is the zip's, byte for byte (128 MB)");
	same(par_set.vrom, zip_set.vrom, "the textures are the zip's, byte for byte (64 MB)");
	// the program ROMs: the same only when it is the same release
	same(par_set.crom, zip_set.crom,
	     same_release ? "the fixed CROM is the zip's, byte for byte (8 MB)"
	                  : "the fixed CROM is NOT the zip's, as two releases of the program should not be",
	     same_release);
	same(par_set.program, zip_set.program,
	     same_release ? "the program the boot stub unpacks is the same"
	                  : "the program the boot stub unpacks is NOT the same, as two releases should not be",
	     same_release);
	ok(par_set.stepping == zip_set.stepping && par_set.crypto_key == zip_set.crypto_key,
	   "the same board, the same security key");
	ok(zip_set.sound_roms, "the zip brings the sound board's ROMs, which the archive has not");

	printf("\n%s\n", failed ? "FAILED" : "all good");
	return failed ? 1 : 0;
}
