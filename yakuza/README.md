# The Yakuza package

Fighting Vipers 2 as *Yakuza Kiwami 2* carries it: one archive, `fv2.par`, read here into the Model 3's own
ROM regions so that this repository's port runs from it instead of a MAME set.

    make test              the block tests, which need no file at all
    make check PAR=<path>  the same, then a real fv2.par

## What is in that archive, and what is not

Seven files, six of them packed with SLLZ:

| file | unpacked | what it is |
| --- | --- | --- |
| `eprom.bin` | 8 MB | the program ROMs, one gzip from offset 0 (the game's boot stub inflates it) |
| `crom0x.bin` … `crom3x.bin` | 4 × 16 MB | the four banks of CROM |
| `vrom.bin` | 64 MB | the Real3D's texture ROMs |
| `vs_start.bin` | 30.6 MB | an emulator state of theirs, nearly all zeros. Nothing the board needs |

The CROM regions are held as 32-bit words written the other way round (the words a little-endian machine keeps
in memory); the texture ROMs are the board's bytes as they are. `par::load_fv2` hands all three back as the
bytes of the big-endian words, which is what `romset.cpp` lays out.

**The sound board is not in the archive.** Neither its 68000 program (`epr-20600a`, 512 KB) nor its samples
(`mpr-20576`…`20579`, 16 MB). That version does not need them: it carries the game's sound as a CRI bank
instead, `sound/fv2.acb` and `sound/fv2.awb` beside the archive -- 595 cues by name, the 340 effects and voices
in an archive inside the `.acb`, and the 20 pieces of music as HCA streams in the `.awb`.

So there are two ways to play this game, and **nothing is borrowed between them**: from `fvipers2.zip` alone,
where the arcade's sound board runs as it always does, or from this package alone, where the package's own
sound plays. `romset.cpp` reads no zip beside the archive -- an earlier version of it did, for those two ROMs,
and that is gone deliberately.

What makes the package's sound playable rather than a guessing game is that **every cue's `CueId` is the
command the game sends**: the three bytes `A<channel> <bank> <index>` that the main board hands its sound
board are 0xA0_<bank>_<index>, and that is the id on all 595 cues, over the same banks 0x10 to 0x30 the
arcade's driver accepts. The trigger table therefore ships inside the package. `src/sound/cri.cpp` reads the
bank, `src/sound/hca.cpp` decodes a waveform (vgmstream's clHCA, `third_party/`), and `src/sound/fv2_cri.cpp`
plays it where the sound board would, taking and giving exactly what `SoundBoard` does. Measured over a real fight (`tools/sound/play_midi` replaying what the game sent): 884 commands, 81
distinct, over eleven banks, and none of them left without a cue. The seven bytes that resolve to nothing are
the two the arcade's own driver refuses as well, their bank being outside the range it accepts.

With neither the package's bank nor a MAME set, `romset::result::sound_roms` is false and the game plays
silent rather than running a 68000 on 512 KB of zeros.

## Which release it is, and why that matters

**The same archive is in more than one of SEGA's games.** `fv2.par` and its two sound files are
carried by *Yakuza Kiwami 2*, *Like a Dragon Gaiden: The Man Who Erased His Name* and *Like a Dragon:
Pirate Yakuza in Hawaii* -- in the two *Like a Dragon* games at `pre3/image/fv2.par`, with
`pre3/image/SOUND/fv2.acb` and `fv2.awb`. `par::load_fv2` hashes the three ROM regions and matches
them against `KNOWN_SETS`, so what is recognised is the DATA and not the game it was taken from, and
an archive this build does not know is refused with a reason rather than played as something else.

**The archive is the game's FIRST RELEASE, not Revision A** -- MAME's `fvipers2o`. The four program ROMs in it
are `epr-20596` to `epr-20599`, each one's CRC32 that set's; `epr-20596a` to `epr-20599a` are Revision A's and
are not here. Its data ROMs *are* Revision A's, byte for byte, which is what the two releases share.

That is what `tools/machine/test_fv2_par.cpp` in the port shows, on the player's own files: the 128 MB of
banked CROM and the 64 MB of textures identical to `fvipers2.zip`'s, the 8 MB of program ROMs not, and every
program ROM named by its own CRC32.

It mattered because almost every address this port measured for Fighting Vipers 2 -- the console way, the
portraits, the online fields -- was measured on Revision A, and an address of one program means nothing in
another. **The first release has since been measured for itself**, and it now gets all of it: the port's
profile for it carries its own recompiler map (`src/rec/fv2o_map.cpp`, without which the interpreter ran the
game with no map at all, at about half the speed), its own boot length, and the backup RAM's offsets, which it
can carry because the two releases' backup RAM came out identical to the byte. What differs is the program
itself: Revision A has 0x328 bytes more in the stretch this port patches, so the hidden fighters' three
instructions, Honey's two, the select's two model entries and the fighters' pointer table all sit 0x328 lower,
and `m3::Model3::fv2_sites` in the port carries both sets of addresses with the measurement written beside
them. Nothing is borrowed in either direction.

## What is here

`src/machine/par.h` and `par.cpp`: the PARC directory, SLLZ version 1 both ways, and the three regions.
Nothing but the standard library -- no file of the port, no zlib. `src/sound/`: the CRI bank (`cri.cpp`), the
HCA decoder's wrapper (`hca.cpp`) and the sound board's stand-in (`fv2_cri.cpp`). `third_party/`: vgmstream's
clHCA and @UTF reader, verbatim, with their notice. `tools/machine/test_par.cpp`: the block tests.
`tools/sound/dump_cri.cpp`: what the bank holds, and any cue written out as a WAV. `tools/sound/play_midi.cpp`:
a capture of the game's own commands (`VF3_MIDI_LOG`) replayed through `fv2_cri.cpp`, which is how the cue map
was checked. `docs/par_format.md`: the archive format, written down with the evidence for it.

## Where it comes from, and how it gets back

This folder is a `git subtree` of `fv2-recomp`, under the prefix `yakuza/`, as `scsp/` is. The paths are the
same on both sides: `src/machine/par.cpp` here is `yakuza/src/machine/par.cpp` there, so a `diff` between the
two reads without translation. From the port, in both directions:

    git subtree push --prefix=yakuza yakuza main      what changed here goes there
    git subtree pull --prefix=yakuza yakuza main      what changed there comes here

## What this folder cannot prove on its own

That the regions are the game's. The block tests here pin the format -- the bit timing, the copies, the
guards -- and they pack and unpack 800 streams of their own making; they read no ROM. Everything about *which*
ROMs these are was measured in the port, against the player's MAME sets, by `tools/machine/test_fv2_par.cpp`.
No ROM data, and nothing made from it, is in either repository.
