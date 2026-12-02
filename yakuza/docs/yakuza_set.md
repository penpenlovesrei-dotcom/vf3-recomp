# What the package holds, and what playing from it means

The files, as *Yakuza Kiwami 2* keeps Fighting Vipers 2:

    fv2.par          103,258,112 bytes   the ROM data (yakuza/docs/par_format.md)
    sound/fv2.acb      2,245,280 bytes   CRI's cue sheet
    sound/fv2.awb     44,197,162 bytes   20 CRI streams: the music, recorded

## The ROM data

Three of the board's five regions, and all three are the game's own, not a conversion:

| region | from the archive | against the MAME sets |
| --- | --- | --- |
| program ROMs, 8 MB | `eprom.bin` | the FIRST RELEASE's four ROMs, `epr-20596`…`20599`, each by its CRC32 |
| banked CROM, 64 MB | `crom0x.bin`…`crom3x.bin` | `mpr-20560`…`20575`, byte for byte `fvipers2.zip`'s |
| textures, 64 MB | `vrom.bin` | `mpr-20580`…`20595`, byte for byte `fvipers2.zip`'s |
| the sound board's 68000 program | **not there** | `epr-20600a`, 512 KB |
| the sound board's samples | **not there** | `mpr-20576`…`20579`, 16 MB |

So the archive is MAME's `fvipers2o` without its sound ROMs. The two releases share every data ROM, which is
why 192 MB of the 200 are identical to Revision A's and the 8 MB of program are not.

## The sound

The sound board's two ROMs are nowhere in the package, and the port borrows nothing to fill them. The two ways
of playing this game stand apart, which is the whole point: from `fvipers2.zip` alone, where the arcade's own
sound board runs -- the project's SCSP (`scsp/`), the 68000, the lot -- or from this package alone, where the
sound is the package's own. Never one with the other.

What the package carries is a CRI bank, read by `yakuza/src/sound/cri.cpp`:

| | |
| --- | --- |
| `sound/fv2.acb` | an @UTF cue sheet: 595 cues by name, and an AFS2 archive of its own (2.1 MB) holding the 340 effects and voices |
| `sound/fv2.awb` | an AFS2 archive of 20 HCA streams: the music |

And the reason this works at all, measured on the 2026-12-01: **every cue's `CueId` IS the command the game
sends.** The main board asks its sound board for a sound with three bytes, `A<channel> <bank> <index>`
(read out of the arcade sound program itself); `07_Beginning` carries CueId 0xA01007, which is the `A0 10 07` the
attract loop sends, and `SEGAlogo_22` carries 0xA03000, which is its `A0 30 00`. All 595, all distinct, over
banks 0x10 to 0x30 -- the very range the arcade's driver accepts. So the map from what the game asks for to
what the package holds is in the package: nothing is deduced, and nothing is matched by ear.

`yakuza/src/sound/fv2_cri.cpp` plays it, taking exactly what `SoundBoard` takes and giving exactly what it
gives, so the host picks one or the other at load time and changes nothing else. A cue resolves through
Cue(ReferenceType 3) -> Sequence -> TrackIndex -> Synth -> Waveform; a waveform that lives in `fv2.awb` is a
piece of music (one at a time, looping where its own HCA header says, decoded on a thread of its own), and one
that lives in the `.acb`'s own archive is a sound, laid over the others in a voice and left to finish. The
twelve cues named `<sound>_off` carry no waveform at all: they stop a looping ambience, and which one is read
off the name -- the one inference here that the tables do not make.

Checked over a real fight rather than the attract loop alone, the 2026-12-02: 884 commands, 81 distinct,
eleven banks, **no command without a cue**. Seven bytes answer to nothing, and they are the two whose bank
`0x6025F2` refuses before any lookup -- six `A1 0B 02` and one `A0 03 60` -- so the board would do nothing
with them either.

With no package sound and no MAME set, `romset::result::sound_roms` is false, the host attaches no sound board,
says so once on stderr, and the game plays silent. Running a 68000 on 512 KB of zeros is the thing to avoid
there, not the silence.

## What the game is, played from the package

The first release, plain. Everything this port had measured for Fighting Vipers 2 was measured on Revision A --
the recompiler's map (`src/rec/fv2_map.cpp`), the console way, the portraits, the hidden fighters, the online
fields -- and none of that is claimed for the other program. The one thing since measured on the first release
itself is its recompiler map: `src/rec/fv2o_map.cpp`, 7141 entry points from a 20000-frame run of the attract
loop played from this archive, which `m3::FV2O_REV` now carries. Without it the interpreter was running some
690 million cycles of code it had no map for, and the headless benchmark went 38 to 71 fps when it got one.
The rest of the profile stays empty, and the port runs this program as a plain Model 3 board does.

The security chip's key is the same (0x29260E96) and the board is the same Step 2.0.

## `vs_start.bin`

30,673,542 bytes, nearly all zeros, with a few bytes set around offset 0x80. It is a state of their own
emulator -- what lets that game drop you into a versus match -- and this port has no use for it. It is read
and checked like the rest, and then left alone.
