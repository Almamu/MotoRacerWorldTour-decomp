#!/usr/bin/env python3
"""Build the disc image: the built executables in, everything else from your disc.

  tools/build_disc.py DISC OUT_DIR SCES LANGIMG

DISC is your copy of the game: its .cue (the BIN files next to it), or a
directory holding one .cue. OUT_DIR gets disc.cue and track01.bin ...
track23.bin, and the MR3.DAT that went into the data track.

The data track (Track 01, MODE2/2352) is written from your disc's, with
every file's sectors generated again from the file's contents (Mode 2
header, subheaders, EDC/ECC; tools/disc.py):

  SCES_030.37         SCES (build/sces.bin)
  MR3.DAT             your disc's, with its data\\LANGIMG.DAT entry replaced
                      by LANGIMG (build/langimg.bin), LZSS-compressed as the
                      original is (tools/mr3dat.py)
  SYSTEM.CNF          your disc's
  CINE/*.DPS          your disc's (raw XA sectors, subheaders kept)

What isn't a file is your disc's as it is: the system area (sectors 0-15,
the licence data), the volume descriptors, the path tables, the directories
and the gap at the end. A file that has grown past its sectors moves to the
end of the track and its directory record follows (tools/disc.py replace).
The audio tracks are copied, and the cue sheet is yours with the new file
names. docs/disc.md, "Building the disc".
"""
import re
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import disc  # noqa: E402
import mr3dat  # noqa: E402

LANGIMG_ENTRY = "data\\LANGIMG.DAT"


def find_cue(path):
    path = Path(path)
    if path.is_dir():
        cues = sorted(path.glob("*.cue"))
        if len(cues) != 1:
            sys.exit(f"{path}/: {'no' if not cues else 'more than one'} .cue there; give the disc's "
                     "cue sheet with DISC=path/to/game.cue (docs/disc.md, \"Building the disc\")")
        return cues[0]
    if not path.is_file():
        sys.exit(f"{path}: not found; put your copy of the game (.cue and .bin files) in iso/ or "
                 "give its cue sheet with DISC=path/to/game.cue (docs/disc.md, \"Building the disc\")")
    return path


def parse_cue(cue):
    """[(file name, track number, track type)], one per FILE line."""
    files = []
    for line in cue.read_text().splitlines():
        if m := re.match(r'\s*FILE\s+"(.*)"\s+BINARY\s*$', line):
            files.append([m.group(1), None, None])
        elif (m := re.match(r"\s*TRACK\s+(\d+)\s+(\S+)", line)) and files and files[-1][1] is None:
            files[-1][1:] = int(m.group(1)), m.group(2)
    if not files or files[0][2] != "MODE2/2352" or any(t is None for _, t, _ in files):
        sys.exit(f"{cue}: expected one BIN file per track, the first MODE2/2352")
    return files


def build_track(track, sces, langimg):
    """The data track with every file written again; returns (track, MR3.DAT)."""
    files = [r for r in track.records(*track.root()) if not r[5]]
    contents = {}
    for path, rec_lba, rec_off, lba, size, _ in files:
        if track.is_raw(rec_lba, rec_off):
            contents[path] = bytes(track.data[lba * disc.SECTOR:(lba + -(-size // disc.USER)) * disc.SECTOR])
        else:
            contents[path] = track.read(lba, size)
    contents["SCES_030.37"] = sces
    contents["MR3.DAT"] = mr3dat.replace(contents["MR3.DAT"], {LANGIMG_ENTRY: langimg})
    for path, *_ in sorted(files, key=lambda r: r[3]):
        name, lba, count, moved = track.replace(path, contents[path])
        print(f"  {name}: {count} sectors at {lba}{' (moved to the end)' if moved else ''}")
    return track, contents["MR3.DAT"]


def copy_if_changed(src, dst):
    if not dst.exists() or dst.stat().st_size != src.stat().st_size or dst.stat().st_mtime < src.stat().st_mtime:
        shutil.copyfile(src, dst)


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    cue = find_cue(sys.argv[1])
    out = Path(sys.argv[2])
    sces, langimg = (Path(p).read_bytes() for p in sys.argv[3:5])
    tracks = parse_cue(cue)
    for name, _, _ in tracks:
        if not (cue.parent / name).is_file():
            sys.exit(f"{cue}: {name} isn't there")
    out.mkdir(parents=True, exist_ok=True)

    original = (cue.parent / tracks[0][0]).read_bytes()
    print(f"{cue.parent / tracks[0][0]} -> {out}/track01.bin")
    track, archive = build_track(disc.Track(original), sces, langimg)
    (out / "MR3.DAT").write_bytes(archive)
    data = bytes(track.data)
    (out / "track01.bin").write_bytes(data)
    same = data == original
    print(f"track01.bin: {track.sectors} sectors, {'identical to' if same else 'different from'} your disc's")

    names = {}
    for name, number, _ in tracks[1:]:
        names[name] = f"track{number:02d}.bin"
        copy_if_changed(cue.parent / name, out / names[name])
    names[tracks[0][0]] = "track01.bin"
    sheet = re.sub(r'(FILE\s+")(.*)(")', lambda m: m.group(1) + names[m.group(2)] + m.group(3), cue.read_text())
    (out / "disc.cue").write_text(sheet)
    print(f"{len(tracks) - 1} audio tracks copied, {out}/disc.cue")


if __name__ == "__main__":
    main()
