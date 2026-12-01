# PARC and SLLZ, as this reader has them

Written from `fv2.par` itself. Nothing here comes from a specification: each field below is what that file's
bytes do, and the last section says how it was checked.

## PARC

Big-endian throughout, numbers 32-bit.

| at | what |
| --- | --- |
| 0x00 | `PARC` |
| 0x10 | how many directories (1 in this archive: the root, unnamed) |
| 0x14 | where the directory table is (0x220) |
| 0x18 | how many files (7) |
| 0x1C | where the file table is (0x240) |
| 0x20 | the directory names, 0x40 bytes each, NUL-terminated |
| 0x20 + 0x40 × directories | the file names, the same way (0x60 here) |

A file's entry is 0x20 bytes:

| at | what |
| --- | --- |
| 0x00 | flags; 0x80000000 means packed |
| 0x04 | its size unpacked |
| 0x08 | what it takes in the archive, the SLLZ header included (= the size when it is not packed) |
| 0x0C | where its bytes start, from the head of the file |
| 0x10 | sixteen bytes this reader does not use (zeros, and a timestamp) |

The entries' offsets are plain byte offsets, and each one lands on a 0x800 boundary in this archive. One of the
seven (`crom2x.bin`) is not packed at all, which is where the reading of SLLZ below started: 16 MB of a known
region, in the clear, beside the same region's packed neighbours.

## SLLZ, version 1

The 16-byte header, little-endian here where PARC is big-endian:

| at | what |
| --- | --- |
| 0x00 | `SLLZ` |
| 0x04 | a byte this reader does not use (0) |
| 0x05 | the version: 1 |
| 0x06 | how long this header is (16) |
| 0x08 | the size unpacked |
| 0x0C | the size packed, this header included |

Then one stream of elements. Each element is a bit:

* **0**: one byte, as it is.
* **1**: two bytes, a little-endian 16-bit token. `distance = (token >> 4) + 1`, `length = (token & 0xF) + 3`
  -- so 1 to 4096 back, 3 to 18 bytes. The bytes are copied one at a time, so a copy may overlap what it is
  writing.

**A copy may reach back past the start of the output, and reads zeros there.** The archive leans on it: a run
of zeros is written as three bytes of nothing and then copies that double it (3 back 3, 6 back 6, 12 back 12,
18 back 18, …), which is how 16 MB of empty CROM packs to almost nothing.

### Where the flag bytes sit, which is the whole trick

The bits come from flag bytes taken from this same stream, top bit first. **A flag byte is read when one bit is
left**, not when none is: its last bit is spent on the element after the next flag byte has been read. So a
flag byte speaks for eight elements, and in the file it sits one element before the last of them:

    B0 d1 d2 d3 d4 d5 d6 d7 B1 d8 d9 ... d15 B2 d16 ...
    B0: the kinds of d1..d8      B1: d9..d16      B2: d17..d24

Read it as "eight bits per flag byte, the byte fetched one element early" and everything lines up; read it as
"a flag byte then its eight elements" and the stream comes apart at the first one, which is how this was first
got wrong. `test_par.cpp`'s first block test is that timing and nothing else, on a stream written by hand.

## How all of this was checked

1. `crom2x.bin`, the one file that is not packed, is **byte for byte** `mpr-20568`…`20571` interleaved as MAME
   loads them. So the archive holds the board's own regions, and the layout was known before a single bit of
   SLLZ was.
2. With the decoder above, `eprom.bin` unpacks to 8 MB whose first bytes are a gzip once the 32-bit words are
   turned over -- and that gzip inflates whole, 2,701,982 bytes, matching the CRC32 and the size in its own
   footer. A single wrong byte anywhere in those 8 MB would have broken it.
3. Every other file unpacks to its declared size, and the regions they make hash to what
   `tools/machine/test_fv2_par.cpp` measured against the player's MAME sets: the data ROMs identical to
   `fvipers2.zip`'s, the program ROMs the first release's, each by its own CRC32.
4. `par::sllz_pack` writes the format back, and the block tests pack and unpack 800 streams of their own
   making -- zeros, text, repeats, bytes that repeat nothing -- at every length from 1 to 200, so the bit
   timing is exercised at every offset.
