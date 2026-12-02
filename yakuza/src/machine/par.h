// Fighting Vipers 2 as the Yakuza package holds it: one PARC archive (fv2.par) with the board's ROM data in it,
// and the SLLZ compression it is packed with. Nothing here knows anything about this port: it hands back the
// regions' bytes, big-endian, exactly as a MAME set would have filled them, and src/machine/romset.cpp lays
// them out from there.
//
// What the package holds, and what it does not: the program ROMs (8 MB, a gzip from offset 0), the four banks of
// CROM (4 x 16 MB) and the texture ROMs (64 MB) -- and NOT ONE BYTE of the sound board (no 68000 program, no
// samples). The music of that version is a set of CRI streams beside the archive, not ROM data.
//
// WHICH PROGRAM it holds is the thing to know: the four program ROMs in Yakuza Kiwami 2's archive are the FIRST
// RELEASE's (MAME's "fvipers2o"), not Revision A's, and its data ROMs are the ones the two releases share.
// See docs/yakuza_set.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace par {

// One file in the archive, as its directory gives it
struct Entry
{
	std::string name;
	uint64_t offset = 0;    // where its bytes start in the archive
	uint64_t size = 0;      // unpacked
	uint64_t packed = 0;    // what it takes in the archive (SLLZ header included), = size when it is not packed
	bool compressed = false;
};

// The archive's directory. False with a reason in error: not a PARC, or cut short.
bool directory(const std::string &path, std::vector<Entry> &out, std::string &error);

// One entry's bytes, unpacked if it is packed.
bool read(const std::string &path, const Entry &entry, std::vector<uint8_t> &out, std::string &error);

// SLLZ version 1, on a buffer that starts with its 16-byte header. The format is in docs/par_format.md; the one
// thing to know when reading the code is that a flag byte is fetched from the stream when ONE bit is left, so
// its last bit belongs to the element after the fetch.
bool sllz_unpack(const uint8_t *src, size_t src_size, std::vector<uint8_t> &out, std::string &error);

// The same format, written: what the block tests pack to unpack again. Not what the game needs, and no match
// finder worth the name -- it exists so that the decoder is tested against something other than itself.
std::vector<uint8_t> sllz_pack(const uint8_t *src, size_t size);

// Fighting Vipers 2's ROM regions, the bytes of the big-endian words, out of fv2.par
struct Fv2Set
{
	std::vector<uint8_t> crom;     // 8 MB: the program ROMs (epr-20596..20599), one gzip from offset 0
	std::vector<uint8_t> banked;   // 64 MB: the four banks (mpr-20560..20575)
	std::vector<uint8_t> vrom;     // 64 MB: the texture ROMs (mpr-20580..20595)
	std::string set;               // MAME's name for the program in it ("fvipers2o")
};

// Reads the three regions out of the archive, and says which program it found. False with a reason in error: not
// Fighting Vipers 2's archive, an entry missing or the wrong size, or ROM data no known set hashes to.
bool load_fv2(const std::string &path, Fv2Set &out, std::string &error);

// Which program the archive holds, without reading the 128 MB of data ROMs: MAME's name for the set
// ("fvipers2o"), empty with a reason in error when it is no archive this build knows. The program ROMs are
// the one region that tells the releases apart, so this reads that one file and nothing else.
std::string set_in(const std::string &path, std::string &error);

// The archives this build knows, by what their three regions hash to, laid out as the board holds them.
// Yakuza Kiwami 2's carries the first release's program with the data ROMs the two releases share; every
// number here was measured against the MAME sets by tools/machine/test_fv2_par.cpp in the port.
struct Known { const char *set; uint32_t crom, banked, vrom; };
extern const Known KNOWN_SETS[];   // a null set after the last

uint32_t crc32_of(const uint8_t *data, size_t size);

} // namespace par
