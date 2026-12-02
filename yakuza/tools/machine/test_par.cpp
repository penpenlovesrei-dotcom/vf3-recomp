// The block tests of the Yakuza package's reader: SLLZ, its bit timing, its guards, and -- when it is handed a
// real fv2.par -- that archive's directory and what its seven files unpack to.
//
//     test_par            the block tests, which need no file at all
//     test_par <fv2.par>  the block tests, then the archive itself
//
// Not one byte of ROM data is in this file. The streams below are written here by hand, or packed by the
// encoder in par.cpp: what they prove is the format, not the game.
#include "par.h"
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

// An SLLZ stream from its body: the 16-byte header, then the bytes as written below
static std::vector<uint8_t> stream(std::initializer_list<uint8_t> body, uint32_t size)
{
	std::vector<uint8_t> s(16, 0);
	memcpy(s.data(), "SLLZ", 4);
	s[5] = 1;
	s[6] = 16;
	for (int i = 0; i < 4; i++) s[8 + i] = uint8_t(size >> (8 * i));
	for (uint8_t b : body) s.push_back(b);
	const uint32_t packed = uint32_t(s.size());
	for (int i = 0; i < 4; i++) s[12 + i] = uint8_t(packed >> (8 * i));
	return s;
}

static bool unpacks_to(const std::vector<uint8_t> &s, const std::vector<uint8_t> &want, const char *what)
{
	std::vector<uint8_t> got;
	std::string error;
	if (!par::sllz_unpack(s.data(), s.size(), got, error)) {
		printf("FAIL  %s: %s\n", what, error.c_str());
		failed++;
		return false;
	}
	ok(got == want, what);
	return got == want;
}

// 1. The flag byte's timing. Seven elements come out of the first flag byte and eight out of every one after
// it, because the byte is read when a single bit is left -- so the eighth element's bit is spent only once the
// next flag byte has been read, and that is why a flag byte sits where it does in the file.
static void test_bit_timing()
{
	std::vector<uint8_t> want;
	for (char c = 'A'; c <= 'H'; c++) want.push_back(uint8_t(c));
	//            flag  A     B     C     D     E     F     G    flag  H
	unpacks_to(stream({ 0x00, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x00, 0x48 }, 8), want,
	           "eight literals: seven under the first flag byte, the eighth under the second");
}

// 2. A copy: two literals, then six bytes from two back
static void test_copy()
{
	std::vector<uint8_t> want;
	for (int i = 0; i < 4; i++) { want.push_back('A'); want.push_back('B'); }
	// flag 0x20: literal, literal, copy. The token is little-endian: (distance - 1) << 4 | (length - 3)
	unpacks_to(stream({ 0x20, 0x41, 0x42, 0x13, 0x00 }, 8), want, "a copy of six bytes from two back");
}

// 3. A copy that reaches back before the start of the output reads zeros there. The game's own archive leans on
// it: a run of zeros is three literals and copies that double it, and 16 MB of empty CROM pack to nothing else.
static void test_copy_before_the_start()
{
	unpacks_to(stream({ 0x80, 0x05, 0x00 }, 8), std::vector<uint8_t>(8, 0),
	           "a copy from one back, with nothing written yet: eight zeros");
	unpacks_to(stream({ 0x80, 0xFF, 0xFF }, 18), std::vector<uint8_t>(18, 0),
	           "the longest copy, 18 bytes from 4096 back, before the start: eighteen zeros");
}

// 4. Packed and unpacked again, on the shapes that make a compressor choose: empty stretches, repeats, text,
// and bytes that repeat nothing. Every length from 1 to 200 crosses the flag bytes at every offset.
static void test_round_trip()
{
	bool good = true;
	std::vector<uint8_t> kinds[4];
	kinds[0].assign(600, 0);
	for (int i = 0; i < 600; i++) kinds[1].push_back(uint8_t("Fighting Vipers 2 "[i % 18]));
	for (int i = 0; i < 600; i++) kinds[2].push_back(uint8_t(i % 7 ? i * 31 + 7 : 0));
	uint32_t seed = 1;
	for (int i = 0; i < 600; i++) { seed = seed * 1103515245u + 12345u; kinds[3].push_back(uint8_t(seed >> 16)); }

	for (const std::vector<uint8_t> &whole : kinds)
		for (size_t n = 1; n <= 200 && good; n++) {
			const std::vector<uint8_t> src(whole.begin(), whole.begin() + n);
			const std::vector<uint8_t> packed = par::sllz_pack(src.data(), src.size());
			std::vector<uint8_t> got;
			std::string error;
			if (!par::sllz_unpack(packed.data(), packed.size(), got, error)) {
				printf("      %zu bytes: %s\n", n, error.c_str());
				good = false;
			} else if (got != src) {
				printf("      %zu bytes came back wrong\n", n);
				good = false;
			}
		}
	ok(good, "packed and unpacked again: 800 streams, every length from 1 to 200");

	// and the long ones, where the window fills and the distances grow
	bool big = true;
	for (const std::vector<uint8_t> &src : kinds) {
		const std::vector<uint8_t> packed = par::sllz_pack(src.data(), src.size());
		std::vector<uint8_t> got;
		std::string error;
		big = big && par::sllz_unpack(packed.data(), packed.size(), got, error) && got == src;
	}
	ok(big, "packed and unpacked again: 600 bytes of each shape");
}

// 5. A bad stream is refused, and nothing else happens
static void test_guards()
{
	std::vector<uint8_t> got;
	std::string error;
	const std::vector<uint8_t> good = stream({ 0x00, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x00, 0x48 }, 8);

	ok(!par::sllz_unpack(good.data(), 8, got, error), "a header cut in half is refused");
	std::vector<uint8_t> wrong = good;
	wrong[1] = 'X';
	ok(!par::sllz_unpack(wrong.data(), wrong.size(), got, error), "a stream that is not SLLZ is refused");
	wrong = good;
	wrong[5] = 2;
	ok(!par::sllz_unpack(wrong.data(), wrong.size(), got, error), "SLLZ version 2 is refused, and says so");
	wrong = good;
	wrong.resize(wrong.size() - 3);
	for (int i = 0; i < 4; i++) wrong[12 + i] = uint8_t(uint32_t(wrong.size()) >> (8 * i));
	ok(!par::sllz_unpack(wrong.data(), wrong.size(), got, error), "a stream that ends early is refused");
	wrong = good;
	wrong[8] = 0xFF;
	wrong[9] = 0xFF;
	wrong[10] = 0xFF;
	wrong[11] = 0x7F;
	ok(!par::sllz_unpack(wrong.data(), wrong.size(), got, error), "a stream that claims two gigabytes is refused");
}

// 6. The archive itself, when there is one to read: its directory, then every file unpacked
static int test_archive(const char *path)
{
	printf("\n%s\n", path);
	std::vector<par::Entry> entries;
	std::string error;
	if (!par::directory(path, entries, error)) {
		printf("FAIL  %s\n", error.c_str());
		return 1;
	}
	printf("      %zu files\n", entries.size());
	for (const par::Entry &e : entries) {
		std::vector<uint8_t> d;
		if (!par::read(path, e, d, error)) {
			printf("FAIL  %-14s %s\n", e.name.c_str(), error.c_str());
			failed++;
			continue;
		}
		printf("ok    %-14s %9llu bytes %s, CRC32 %08X\n", e.name.c_str(), (unsigned long long)d.size(),
		       e.compressed ? "packed  " : "as it is", par::crc32_of(d.data(), d.size()));
	}

	par::Fv2Set set;
	if (!par::load_fv2(path, set, error)) {
		printf("FAIL  as Fighting Vipers 2's regions: %s\n", error.c_str());
		failed++;
	} else {
		ok(true, "read as Fighting Vipers 2's three regions, each one's CRC32 that set's");
	}
	// what the regions hash to, whether or not the hashes above are filled in yet
	if (!set.crom.empty())
		printf("      program %08X  CROM %08X  textures %08X\n",
		       par::crc32_of(set.crom.data(), set.crom.size()),
		       par::crc32_of(set.banked.data(), set.banked.size()),
		       par::crc32_of(set.vrom.data(), set.vrom.size()));
	if (!set.crom.empty())
		ok(set.crom[0] == 0x1F && set.crom[1] == 0x8B && set.crom[2] == 8,
		   "the program ROMs start with the gzip the game's boot stub inflates");
	return 0;
}

int main(int argc, char **argv)
{
	test_bit_timing();
	test_copy();
	test_copy_before_the_start();
	test_round_trip();
	test_guards();
	for (int i = 1; i < argc; i++) test_archive(argv[i]);
	printf("\n%s\n", failed ? "FAILED" : "all good");
	return failed ? 1 : 0;
}
