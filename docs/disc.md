# Disc

PAL release, serial SCES-03037. Mixed-mode CD with 23 tracks:

| Track | Type          | Contents                                          |
|-------|---------------|---------------------------------------------------|
| 01    | MODE2/2352    | Data (ISO9660, 45274 sectors)                      |
| 02–23 | CD-DA audio   | Music (22 tracks). Each has a 2-second pregap.     |

A Redump-style cue sheet for the BIN files:

```
FILE "... (Track 01) [SCES-03037].bin" BINARY
  TRACK 01 MODE2/2352
    INDEX 01 00:00:00
FILE "... (Track 02) [SCES-03037].bin" BINARY
  TRACK 02 AUDIO
    INDEX 00 00:00:00
    INDEX 01 00:02:00
...
```

## File system

Extract with `tools/extract_iso.py`. The volume ID is empty.

| Path             | LBA   | Size     | XA attr | Contents                                    |
|------------------|-------|----------|---------|---------------------------------------------|
| `SYSTEM.CNF`     | 23    | 60       | Form 1  | Boot configuration                          |
| `SCES_030.37`    | 24    | 581632   | Form 1  | Boot executable ([executables.md](executables.md)) |
| `CINE/LOGODSI.DPS` | 309 | 8024064  | Form 2, interleaved | Delphine logo FMV                |
| `CINE/INTRO.DPS` | 4227  | 10678272 | Form 2, interleaved | Intro FMV                          |
| `MR3.DAT`        | 9441  | 39790323 | Form 1  | Main data archive ([formats/mr3dat.md](formats/mr3dat.md)) |
| `CINE/MR3GEN.DPS`| 28870 | 33288192 | Form 2, interleaved | End credits FMV                     |

`SYSTEM.CNF`:

```
BOOT=cdrom:\SCES_030.37;1
TCB=4
EVENT=10
STACK=801ffff0
```

The `.DPS` files are XA-interleaved (video plus XA audio), so the extractor
writes them as raw 2352-byte sectors to keep the subheaders and Form 2
payloads. They're STR movies with a header sector, see
[formats/dps.md](formats/dps.md). The boot executable also names `podium.dps`, `Final.dps` and
`logoea.dps`, which aren't on this disc.

## Rebuilding the data track

`tools/disc.py replace` writes new contents for Form 1 files:

- Sectors get the Mode 2 header (MSF address = LBA + 150, BCD), the data
  subheader (`00 00 08 00` twice; `00 00 89 00` on a file's last sector, as
  on the original disc) and freshly computed EDC (CRC-32, polynomial
  0xD8018001 reflected, over bytes 16–2071) and ECC (Reed–Solomon P and Q
  parity over bytes 12–2075 with the header zeroed, ECMA-130).
  `disc.py verify` recomputes them for all 43689 Form 1 sectors of the
  original track and matches every one.
- A file that still fits in its sectors is rewritten in place. A bigger one
  is placed after the last used sector (the 150-sector trailing gap moves
  after it), and its directory record and the volume size in the PVD are
  updated.
- The game opens `\MR3.DAT;1` and the movies with `CdSearchFile`, i.e.
  through the directory, so a moved file is found at its new position.
  (Not tested on hardware or in an emulator yet.)

## Building the disc

`make disc` builds the whole disc image around the two executables built
from this repository, and checks it against the original:

```sh
make disc                        # your copy of the game in iso/ (its .cue and .bin files)
make disc DISC=path/to/game.cue  # or anywhere else (a .cue, or a directory holding one)
```

It runs `make` first, then `tools/build_disc.py`, which writes
`build/disc/disc.cue` and `build/disc/track01.bin` … `track23.bin` (and the
`MR3.DAT` that went in), and compares every track with
`config/disc.sha1`, one `OK` per track. Nothing of the game is in the
repository: everything that isn't built here is read from your disc at
build time, and only the tracks' SHA-1s are committed. `make` and CI don't
need the disc; `make disc` stops with a message if it isn't there.

| Part of the image | Where it comes from |
|-------------------|---------------------|
| `SCES_030.37` | `build/sces.bin` |
| `MR3.DAT` | your disc's, with its `data\LANGIMG.DAT` entry replaced by `build/langimg.bin`, LZSS-compressed as the original (`mr3dat.py replace`; the encoder reproduces the original entry byte for byte, [formats/mr3dat.md](formats/mr3dat.md#the-original-encoder)) |
| `SYSTEM.CNF`, `CINE/*.DPS`, the other 149 `MR3.DAT` entries | your disc's |
| Sectors of every file | written again from the file's contents (`disc.py`): headers, subheaders, EDC/ECC |
| System area (sectors 0–15, licence data), volume descriptors, path tables, directories, the 150-sector gap at the end | your disc's, as they are (directory records and the volume size are updated only if a file moves) |
| Audio tracks 02–23 | copies of yours |
| `disc.cue` | yours, with the new file names |

Everything is written in place at the original's addresses while it fits;
a file that grows past its sectors (`MR3.DAT`, when the game's code
compresses to more sectors than the original's) moves to the end of the
data track, as with `disc.py replace` above. With unchanged sources all 23
tracks are identical to the original's; `tools/build_disc.py` also says
whether Track 01 is identical to your disc's own, which tells a change in
the build apart from a different dump. `config/disc.sha1` has the SHA-1s
of the original's tracks as dumped with the cue sheet above (Track 01:
`aee54c028803d97460814d3fe6d43cb795d00829`).

The other `MR3.DAT` entries and the movies come from your disc as they are,
even though tools here can rebuild them (`tools/workspace.py`): building
them from the extracted assets is a later step.
