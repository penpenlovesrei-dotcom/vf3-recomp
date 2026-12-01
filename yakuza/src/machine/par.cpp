// The Yakuza package's archive, read: PARC's directory, SLLZ's compression, and Fighting Vipers 2's three
// regions out of the seven files. The format and the evidence for it are in docs/par_format.md.
#include "par.h"
#include <cstdio>
#include <cstring>

namespace par {
namespace {

uint32_t be32(const uint8_t *p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
uint32_t le32(const uint8_t *p) { return uint32_t(p[3]) << 24 | uint32_t(p[2]) << 16 | uint32_t(p[1]) << 8 | p[0]; }
uint16_t le16(const uint8_t *p) { return uint16_t(uint16_t(p[1]) << 8 | p[0]); }

constexpr size_t NAME_LEN = 0x40;      // a name's room in the name tables
constexpr size_t ENTRY_LEN = 0x20;     // a file's entry in the file table
constexpr uint32_t PACKED = 0x80000000u;
constexpr size_t SLLZ_HEADER = 16;
constexpr uint64_t LIMIT = 256ull << 20;   // no region of this board is anywhere near that: a cap for a bad file

bool slurp(const std::string &path, uint64_t from, uint64_t count, std::vector<uint8_t> &out, std::string &error)
{
	FILE *f = fopen(path.c_str(), "rb");
	if (!f) { error = "couldn't open " + path + "."; return false; }
	if (count > LIMIT) { fclose(f); error = path + " asks for more at once than this board has room for."; return false; }
	if (fseek(f, long(from), SEEK_SET) != 0) { fclose(f); error = path + " is cut short."; return false; }
	out.assign(size_t(count), 0);
	const bool got = count == 0 || fread(out.data(), 1, size_t(count), f) == size_t(count);
	fclose(f);
	if (!got) { error = path + " is cut short."; return false; }
	return true;
}

// A name as a name table holds it: at most NAME_LEN bytes, NUL-terminated
std::string name_at(const std::vector<uint8_t> &head, size_t at)
{
	if (at + NAME_LEN > head.size()) return {};
	size_t n = 0;
	while (n < NAME_LEN && head[at + n]) n++;
	return std::string(reinterpret_cast<const char *>(&head[at]), n);
}

const uint32_t *crc_table()
{
	static uint32_t t[256];
	static bool made = false;
	if (!made) {
		for (uint32_t i = 0; i < 256; i++) {
			uint32_t c = i;
			for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			t[i] = c;
		}
		made = true;
	}
	return t;
}

} // namespace

uint32_t crc32_of(const uint8_t *data, size_t size)
{
	const uint32_t *t = crc_table();
	uint32_t c = 0xFFFFFFFFu;
	for (size_t i = 0; i < size; i++) c = t[(c ^ data[i]) & 0xFF] ^ (c >> 8);
	return c ^ 0xFFFFFFFFu;
}

bool sllz_unpack(const uint8_t *src, size_t src_size, std::vector<uint8_t> &out, std::string &error)
{
	if (src_size < SLLZ_HEADER || memcmp(src, "SLLZ", 4) != 0) { error = "not an SLLZ stream."; return false; }
	if (src[5] != 1) {
		char why[64];
		snprintf(why, sizeof why, "SLLZ version %u, and only version 1 is known here.", unsigned(src[5]));
		error = why;
		return false;
	}
	const size_t header = le16(src + 6);
	const uint64_t size = le32(src + 8), packed = le32(src + 12);
	if (header < SLLZ_HEADER || header > src_size || size > LIMIT || packed > src_size) {
		error = "the SLLZ header doesn't fit its stream.";
		return false;
	}
	const uint8_t *in = src + header;
	const uint8_t *end = src + packed;
	out.clear();
	out.reserve(size_t(size));

	// One bit per element, taken from the top of a flag byte read from the stream itself. The byte is read when
	// a single bit is left, so its last bit is spent on the element AFTER the next byte was read: that is the
	// format, not a slip, and it is what puts a flag byte where it sits in the file.
	uint32_t pool = 0;
	int bits = 0;
	while (out.size() < size) {
		if (bits <= 1) {
			if (in >= end) { error = "the SLLZ stream ends in the middle of a flag."; return false; }
			pool = ((pool << 8) | *in++) & 0xFFFF;
			bits += 8;
		}
		bits--;
		if (!((pool >> bits) & 1)) {
			if (in >= end) { error = "the SLLZ stream ends in the middle of a byte."; return false; }
			out.push_back(*in++);
			continue;
		}
		if (in + 2 > end) { error = "the SLLZ stream ends in the middle of a copy."; return false; }
		const uint32_t token = uint32_t(in[0]) | uint32_t(in[1]) << 8;
		in += 2;
		const size_t distance = (token >> 4) + 1, length = (token & 0xF) + 3;
		for (size_t i = 0; i < length && out.size() < size; i++) {
			// a copy may reach back past the start of the output, where the bytes read as zero (how a run of
			// zeros is written: three literals, then copies that double it)
			const size_t at = out.size();
			out.push_back(at >= distance ? out[at - distance] : uint8_t(0));
		}
	}
	return true;
}

std::vector<uint8_t> sllz_pack(const uint8_t *src, size_t size)
{
	std::vector<uint8_t> out(SLLZ_HEADER, 0);
	memcpy(out.data(), "SLLZ", 4);
	out[5] = 1;
	out[6] = uint8_t(SLLZ_HEADER);
	for (int i = 0; i < 4; i++) out[8 + i] = uint8_t(size >> (8 * i));

	// The elements first: a copy where there is one to make, a byte of its own where there is not. The longest
	// copy within reach -- 18 bytes at most, 4096 back at most, and the zeros before the start count.
	struct Element { bool copy; uint8_t a, b; };
	std::vector<Element> elements;
	for (size_t at = 0; at < size;) {
		size_t best_len = 0, best_dist = 0;
		for (size_t dist = 1; dist <= 4096; dist++) {
			size_t len = 0;
			while (len < 18 && at + len < size) {
				const size_t from = at + len;
				const uint8_t had = from >= dist ? src[from - dist] : uint8_t(0);
				if (had != src[from]) break;
				len++;
			}
			if (len > best_len) { best_len = len; best_dist = dist; }
			if (best_len == 18) break;
		}
		if (best_len >= 3) {
			const uint32_t token = uint32_t((best_dist - 1) << 4 | (best_len - 3));
			elements.push_back({ true, uint8_t(token & 0xFF), uint8_t(token >> 8) });
			at += best_len;
		} else {
			elements.push_back({ false, src[at++], 0 });
		}
	}

	// Then their flag bytes, each one eight elements' kinds from the top down -- but NOT where the eight
	// elements are: the decoder reads a flag byte when one bit is left, so the byte that speaks for elements
	// 1 to 8 comes before the first element's bytes, the one for 9 to 16 before the eighth's, the one for 17
	// to 24 before the sixteenth's, and so on.
	auto flag_for = [&](size_t from) {
		uint32_t flag = 0;
		for (size_t k = 0; k < 8; k++)
			flag = flag << 1 | (from + k < elements.size() && elements[from + k].copy ? 1u : 0u);
		out.push_back(uint8_t(flag & 0xFF));
	};
	for (size_t i = 0; i < elements.size(); i++) {
		if (i == 0) flag_for(0);
		else if (i % 8 == 7) flag_for(i + 1);
		out.push_back(elements[i].a);
		if (elements[i].copy) out.push_back(elements[i].b);
	}
	const uint32_t packed = uint32_t(out.size());
	for (int i = 0; i < 4; i++) out[12 + i] = uint8_t(packed >> (8 * i));
	return out;
}

bool directory(const std::string &path, std::vector<Entry> &out, std::string &error)
{
	std::vector<uint8_t> head;
	if (!slurp(path, 0, 0x20, head, error)) return false;
	if (memcmp(head.data(), "PARC", 4) != 0) { error = path + " is not a PARC archive."; return false; }
	const uint32_t dirs = be32(&head[0x10]), files = be32(&head[0x18]);
	const uint32_t file_table = be32(&head[0x1C]);
	if (dirs > 0x1000 || files == 0 || files > 0x1000) { error = path + " has a directory that makes no sense."; return false; }
	const uint64_t names_at = 0x20 + uint64_t(dirs) * NAME_LEN;
	const uint64_t need = uint64_t(file_table) + uint64_t(files) * ENTRY_LEN;
	if (names_at + uint64_t(files) * NAME_LEN > need) { error = path + " has name tables that overrun its file table."; return false; }
	if (!slurp(path, 0, need, head, error)) return false;

	out.clear();
	for (uint32_t i = 0; i < files; i++) {
		const uint8_t *e = &head[size_t(file_table) + size_t(i) * ENTRY_LEN];
		Entry entry;
		entry.name = name_at(head, size_t(names_at + uint64_t(i) * NAME_LEN));
		entry.compressed = (be32(e) & PACKED) != 0;
		entry.size = be32(e + 4);
		entry.packed = be32(e + 8);
		entry.offset = be32(e + 12);
		if (entry.size > LIMIT || entry.packed > LIMIT) {
			error = path + " claims a file bigger than this board has room for.";
			return false;
		}
		out.push_back(entry);
	}
	return true;
}

bool read(const std::string &path, const Entry &entry, std::vector<uint8_t> &out, std::string &error)
{
	std::vector<uint8_t> raw;
	if (!slurp(path, entry.offset, entry.compressed ? entry.packed : entry.size, raw, error)) return false;
	if (!entry.compressed) { out = std::move(raw); return true; }
	if (!sllz_unpack(raw.data(), raw.size(), out, error)) { error = entry.name + ": " + error; return false; }
	if (out.size() != entry.size) { error = entry.name + " unpacked to the wrong size."; return false; }
	return true;
}

namespace {

// The archive holds the CROM regions as 32-bit words written the other way round (the words a little-endian
// machine keeps in memory); the board's bytes are the big-endian ones, so each group of four goes back over.
void to_big_endian_words(std::vector<uint8_t> &v)
{
	for (size_t i = 0; i + 3 < v.size(); i += 4) {
		const uint8_t w[4] = { v[i + 3], v[i + 2], v[i + 1], v[i] };
		memcpy(&v[i], w, 4);
	}
}

const Entry *find(const std::vector<Entry> &entries, const char *name)
{
	for (const Entry &e : entries) if (e.name == name) return &e;
	return nullptr;
}

bool take(const std::string &path, const std::vector<Entry> &entries, const char *name, uint64_t size,
          std::vector<uint8_t> &out, std::string &error)
{
	const Entry *e = find(entries, name);
	if (!e) { error = std::string("this archive has no ") + name + ": it is not Fighting Vipers 2's."; return false; }
	if (e->size != size) { error = std::string(name) + " is not the size Fighting Vipers 2's is."; return false; }
	return read(path, *e, out, error);
}

} // namespace

bool load_fv2(const std::string &path, Fv2Set &out, std::string &error)
{
	std::vector<Entry> entries;
	if (!directory(path, entries, error)) return false;

	if (!take(path, entries, "eprom.bin", 0x800000, out.crom, error)) return false;
	to_big_endian_words(out.crom);

	out.banked.clear();
	out.banked.reserve(0x4000000);
	for (int bank = 0; bank < 4; bank++) {
		char name[16];
		snprintf(name, sizeof name, "crom%dx.bin", bank);
		std::vector<uint8_t> d;
		if (!take(path, entries, name, 0x1000000, d, error)) return false;
		to_big_endian_words(d);
		out.banked.insert(out.banked.end(), d.begin(), d.end());
	}

	// the texture ROMs are already the board's bytes in the archive: nothing to turn over
	if (!take(path, entries, "vrom.bin", 0x4000000, out.vrom, error)) return false;

	const uint32_t crom = crc32_of(out.crom.data(), out.crom.size());
	const uint32_t banked = crc32_of(out.banked.data(), out.banked.size());
	const uint32_t vrom = crc32_of(out.vrom.data(), out.vrom.size());
	for (const Known *k = KNOWN_SETS; k->set; k++)
		if (k->crom == crom && k->banked == banked && k->vrom == vrom) {
			out.set = k->set;
			return true;
		}
	char why[256];
	snprintf(why, sizeof why,
	         "the ROM data in this archive is no Fighting Vipers 2 this build knows (program %08X, CROM %08X, "
	         "textures %08X).", crom, banked, vrom);
	error = why;
	return false;
}

std::string set_in(const std::string &path, std::string &error)
{
	std::vector<Entry> entries;
	if (!directory(path, entries, error)) return {};
	std::vector<uint8_t> crom;
	if (!take(path, entries, "eprom.bin", 0x800000, crom, error)) return {};
	to_big_endian_words(crom);
	const uint32_t crc = crc32_of(crom.data(), crom.size());
	for (const Known *k = KNOWN_SETS; k->set; k++)
		if (k->crom == crc) return k->set;
	char why[128];
	snprintf(why, sizeof why, "the program ROMs in this archive are no Fighting Vipers 2 this build knows (%08X).", crc);
	error = why;
	return {};
}

// Yakuza Kiwami 2's archive, measured by tools/machine/test_fv2_par.cpp in the port against the MAME sets.
// Its data ROMs are byte for byte the ones in "fvipers2" -- the two releases share them -- and its four
// program ROMs are the FIRST RELEASE's: epr-20596 to epr-20599, each one's CRC32 that set's, where Revision
// A's are epr-20596a to epr-20599a. So this archive is MAME's "fvipers2o", and not the revision this port
// was written on.
const Known KNOWN_SETS[] = {
	{ "fvipers2o", 0x9DBF8F5B, 0xC6437C4A, 0x6A409A77 },
	{ nullptr, 0, 0, 0 },
};

} // namespace par
