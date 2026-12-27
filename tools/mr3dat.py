#!/usr/bin/env python3
"""Extract and rebuild MR3.DAT, the game's main data archive.

  mr3dat.py extract <MR3.DAT> <dir>   unpack every entry (LZSS undone) and
                                      write <dir>/manifest.json
  mr3dat.py pack <dir> <MR3.DAT>      rebuild the archive from <dir>
  mr3dat.py replace <MR3.DAT> <out> <name> <file> [<name> <file> ...]
                                      replace entries by name (e.g.
                                      'data\\LANGIMG.DAT'), compressed as
                                      the originals were; the rest is kept

Archive layout (little-endian), see docs/formats/mr3dat.md:
  0x00  u32  entry count
  0x04  u16  flags (0x000F; bit 3: entries sorted by name hash)
  0x06  u16  entry size (0x10)
  0x08  u32  0, 0
  0x10  entry[count], sorted by name_hash: u32 crc, u32 size, u32 offset,
        u32 name_hash
  data: entries 2048-byte aligned, first at 0x1000

name_hash and crc use CRC-32 (reflected, poly 0xEDB88320, init 0, no final
xor); name_hash is taken over the upper-cased path without a leading
backslash, crc over the stored (possibly compressed) bytes.

LZSS entries: "LZSS", u32 unpacked size, then groups of a flag byte (LSB
first; 1 = literal byte, 0 = u16 reference: low 12 bits distance back in the
output, top 4 bits length - 3) ending with a 0x0000 reference.

The manifest keeps the original entry order on disc and whether each entry
was compressed. With the original archive given, `pack` stores an unchanged
entry exactly as it was (byte-identical rebuild) and recompresses edited
ones with the LZSS encoder below; an entry is stored raw instead (which the
loader also accepts) when compressing it doesn't help or wouldn't survive
the game's in-place decompression. New files can be added by appending an
entry with "name", "file" and "lzss" to the manifest. Entries without a known name live
in _unknown/<hash>.<ext> and are packed under their hash.
"""

import hashlib
import json
import re
import struct
import sys
import zlib
from pathlib import Path

NAMES_FILE = Path(__file__).with_name("mr3dat_names.txt")
SECTOR = 0x800
DATA_START = 0x1000
HEADER_FLAGS = 0x000F
ENTRY_SIZE = 0x10


def crc32(data):
    """Reflected CRC-32 (poly 0xEDB88320) with init 0 and no final xor."""
    return zlib.crc32(data, 0xFFFFFFFF) ^ 0xFFFFFFFF


def name_hash(name):
    return crc32(name.lstrip("\\").upper().encode("ascii"))


def load_names():
    names = {}
    for line in NAMES_FILE.read_text().splitlines():
        line = line.strip()
        if line and not line.startswith("#"):
            names[name_hash(line)] = line
    return names


# --- LZSS -----------------------------------------------------------------

def lzss_decompress(src, size):
    out = bytearray()
    i = 0
    while len(out) < size:
        flags = src[i]
        i += 1
        for bit in range(8):
            if len(out) >= size:
                break
            if flags >> bit & 1:
                out.append(src[i])
                i += 1
            else:
                word = src[i] | src[i + 1] << 8
                i += 2
                dist = word & 0xFFF
                for _ in range((word >> 12) + 3):
                    out.append(out[-dist])
    return bytes(out)


MIN_MATCH, MAX_MATCH, WINDOW = 3, 18, 4096 - 18


def lzss_compress(data):
    """LZSS the way the original archive's tool wrote it.

    It looks like Okumura's LZSS.C (a binary search tree of the positions in
    a 4096-byte ring buffer, 18-byte lookahead), as far as the streams show:
    one tree for all positions (not one per first byte), compared over 18
    bytes; of the nodes on the search path with the longest match, the last
    (deepest) one is taken; deleting a node with two children puts its
    predecessor in its place; distances go up to 4096 - 18; and a position
    at offset 0xFFF of a 4 KB block (ring buffer slot 4095) is never looked
    up nor put in the tree: a literal is written there and nothing refers
    back to it. Near the end, comparisons run into what the ring buffer
    still holds, the data 4096 bytes back. Greedy: the longest match, or a
    literal if it's shorter than 3.

    This reproduces the game's code (LANGIMG.DAT) and 70 of the 110
    compressed entries byte for byte; the others come out a few bytes
    smaller (the original misses some matches there, it isn't known why)."""
    n = len(data)
    # What the comparisons see past the end (see above); zeros for files
    # smaller than the ring buffer (what it was filled with isn't known).
    buf = data + (data[n - 4096:n - 4096 + MAX_MATCH] if n >= 4096 else bytes(MAX_MATCH))
    NIL = -1
    ROOT = n  # the tree's root slot: its right child is the top node
    lson = [NIL] * (n + 1)
    rson = [NIL] * (n + 1)
    dad = [NIL] * (n + 1)

    def insert(r):
        """Put position r in the tree; return (length, position) of its best match."""
        if r & 0xFFF == 0xFFF:
            return 0, 0
        lson[r] = rson[r] = NIL
        p, cmp, best, at = ROOT, 1, 0, 0
        while True:
            child = rson if cmp >= 0 else lson
            if child[p] == NIL:
                child[p] = r
                dad[r] = p
                return best, at
            p = child[p]
            i = 0
            while i < MAX_MATCH:
                cmp = buf[r + i] - buf[p + i]
                if cmp:
                    break
                i += 1
            if i >= best:
                best, at = i, p
                if i == MAX_MATCH:
                    break
        # Same 18 bytes: r takes p's place.
        dad[r], lson[r], rson[r] = dad[p], lson[p], rson[p]
        if lson[p] != NIL:
            dad[lson[p]] = r
        if rson[p] != NIL:
            dad[rson[p]] = r
        if rson[dad[p]] == p:
            rson[dad[p]] = r
        else:
            lson[dad[p]] = r
        dad[p] = NIL
        return best, at

    def delete(p):
        if dad[p] == NIL:
            return
        if rson[p] == NIL:
            q = lson[p]
        elif lson[p] == NIL:
            q = rson[p]
        else:
            q = lson[p]
            if rson[q] != NIL:
                while rson[q] != NIL:
                    q = rson[q]
                rson[dad[q]] = lson[q]
                if lson[q] != NIL:
                    dad[lson[q]] = dad[q]
                lson[q] = lson[p]
                dad[lson[p]] = q
            rson[q] = rson[p]
            dad[rson[p]] = q
        if q != NIL:
            dad[q] = dad[p]
        if rson[dad[p]] == p:
            rson[dad[p]] = q
        else:
            lson[dad[p]] = q
        dad[p] = NIL

    out = bytearray(b"LZSS" + struct.pack("<I", n))
    group = bytearray(1)
    bit = 0
    pos = 0
    length, at = insert(0) if n else (0, 0)
    while pos < n:
        length = min(length, n - pos)
        if length < MIN_MATCH:
            length = 1
            group[0] |= 1 << bit
            group.append(data[pos])
        else:
            group += struct.pack("<H", (length - 3) << 12 | (pos - at))
        bit += 1
        if bit == 8:
            out += group
            group, bit = bytearray(1), 0
        for _ in range(length):
            pos += 1
            if pos - WINDOW - 1 >= 0:
                delete(pos - WINDOW - 1)
            if pos < n:
                found = insert(pos)
        length, at = found if pos < n else (0, 0)
    group += b"\x00\x00"  # end marker: a reference with distance 0
    out += group
    return bytes(out)


IN_PLACE_SLACK = 0x1400


def in_place_margin(stored):
    """How far the decompressor's write position stays behind its read position.

    The game (0x80135610 in SCES_030.37) copies the packed entry to
    dest + unpacked - packed + 0x1400 and decompresses it from there into
    dest, so writing must never catch up with reading. Returns the smallest
    gap in bytes (must be > 0)."""
    size = struct.unpack_from("<I", stored, 4)[0]
    src = stored[8:]
    base = size - len(stored) + IN_PLACE_SLACK + 8
    i = o = 0
    gap = None
    while o < size:
        flags = src[i]
        i += 1
        for bit in range(8):
            if o >= size:
                break
            g = base + i - o
            gap = g if gap is None else min(gap, g)
            if flags >> bit & 1:
                i += 1
                o += 1
            else:
                word = src[i] | src[i + 1] << 8
                i += 2
                o += (word >> 12) + 3
    return gap if gap is not None else base


# --- extract / pack --------------------------------------------------------

def guess_ext(data):
    magic = data[:4]
    if magic.isalnum() and magic.isascii():
        return magic.decode().lower()
    return "bin"


def content_hint(data):
    m = re.search(rb"(?i)data\\[A-Za-z0-9_\\. ]+", data)
    return m.group().decode() if m else ""


def entry_path(name, nhash, ext):
    if name:
        # The game ignores case; lower-case directories so they merge on disk.
        *dirs, base = name.split("\\")
        return Path(*(d.lower() for d in dirs), base)
    return Path("_unknown", f"{nhash:08x}.{ext}")


def extract(archive, out):
    data = archive.read_bytes()
    out.mkdir(parents=True, exist_ok=True)
    names = load_names()
    count = struct.unpack_from("<I", data, 0)[0]
    entries = []
    for idx in range(count):
        crc, size, offset, nhash = struct.unpack_from("<4I", data, 0x10 + idx * 16)
        stored = data[offset:offset + size]
        if crc32(stored) != crc:
            print(f"warning: CRC mismatch for entry {idx} ({nhash:08x})")
        packed = stored[:4] == b"LZSS"
        blob = lzss_decompress(stored[8:], struct.unpack_from("<I", stored, 4)[0]) if packed else stored
        name = names.get(nhash)
        rel = entry_path(name, nhash, guess_ext(blob))
        (out / rel).parent.mkdir(parents=True, exist_ok=True)
        (out / rel).write_bytes(blob)
        entries.append({
            "name": name, "hash": f"{nhash:08x}", "file": rel.as_posix(),
            "offset": offset, "lzss": packed,
            "sha1": hashlib.sha1(blob).hexdigest(),
            "stored_sha1": hashlib.sha1(stored).hexdigest(),
            "hint": None if name else (content_hint(blob) or None),
        })
    manifest = {"archive": archive.name, "size": len(data), "entries": entries}
    (out / "manifest.json").write_text(json.dumps(manifest, indent=1))
    print(f"{count} entries, {sum(1 for e in entries if e['name'])} named -> {out}")


def pack(src, archive, original=None):
    """Rebuild the archive. Unchanged entries are copied from the original
    archive (if given, else re-read from the manifest's source) byte for byte."""
    manifest = json.loads((src / "manifest.json").read_text())
    entries = manifest["entries"]
    orig = original.read_bytes() if original else None
    orig_table = {}
    if orig:
        for idx in range(struct.unpack_from("<I", orig, 0)[0]):
            crc, size, offset, nhash = struct.unpack_from("<4I", orig, 0x10 + idx * 16)
            orig_table[nhash] = orig[offset:offset + size]

    # Data in the original on-disc order; the table is sorted by hash.
    order = sorted(entries, key=lambda e: e.get("offset", 1 << 62))
    stored_entries = []
    changed = 0
    for e in order:
        nhash = int(e["hash"], 16) if not e["name"] else name_hash(e["name"])
        blob = (src / e["file"]).read_bytes()
        prev = orig_table.get(nhash)
        if prev is not None and hashlib.sha1(blob).hexdigest() == e.get("sha1") \
                and hashlib.sha1(prev).hexdigest() == e.get("stored_sha1"):
            stored = prev
        else:
            stored = store(blob, e.get("lzss") and blob[:4] != b"LZSS")
            changed += 1
        stored_entries.append((nhash, stored))
    data = build(stored_entries)
    archive.write_bytes(data)
    print(f"{len(stored_entries)} entries ({changed} rebuilt) -> {archive}, {len(data)} bytes")


def store(blob, compress):
    """An entry's stored bytes: LZSS-compressed if asked to, unless the
    result isn't smaller or wouldn't survive the game's in-place
    decompression; the loader takes uncompressed entries as well."""
    if compress:
        packed = lzss_compress(blob)
        if len(packed) < len(blob) and in_place_margin(packed) > 0:
            return packed
    return blob


def build(stored_entries):
    """The archive from (name hash, stored bytes) in on-disc order."""
    body = bytearray()
    table = []
    for nhash, stored in stored_entries:
        body.extend(b"\0" * (-len(body) % SECTOR))
        table.append((nhash, crc32(stored), len(stored), DATA_START + len(body)))
        body.extend(stored)
    # The original archive isn't padded after the last entry.
    table.sort()
    header = bytearray(DATA_START)
    struct.pack_into("<IHHII", header, 0, len(table), HEADER_FLAGS, ENTRY_SIZE, 0, 0)
    for i, (nhash, crc, size, offset) in enumerate(table):
        struct.pack_into("<4I", header, 0x10 + i * 16, crc, size, offset, nhash)
    return bytes(header) + bytes(body)


def entries_on_disc(data):
    """(name hash, stored bytes) of each entry, in on-disc order."""
    table = [struct.unpack_from("<4I", data, 0x10 + i * 16) for i in range(struct.unpack_from("<I", data, 0)[0])]
    return [(nhash, data[offset:offset + size]) for crc, size, offset, nhash in sorted(table, key=lambda t: t[2])]


def replace(data, files):
    """The archive `data` with the entries named in `files` ({name: contents})
    replaced: each compressed as its original was (lzss_compress), every
    other entry kept byte for byte."""
    want = {name_hash(name): (name, blob) for name, blob in files.items()}
    out = []
    for nhash, stored in entries_on_disc(data):
        if nhash in want:
            name, blob = want.pop(nhash)
            stored = store(blob, stored[:4] == b"LZSS")
        out.append((nhash, stored))
    if want:
        raise KeyError(f"not in the archive: {', '.join(n for n, _ in want.values())}")
    return build(out)

def main():
    args = sys.argv[1:]
    if len(args) == 3 and args[0] == "extract":
        extract(Path(args[1]), Path(args[2]))
    elif len(args) in (3, 4) and args[0] == "pack":
        pack(Path(args[1]), Path(args[2]), Path(args[3]) if len(args) == 4 else None)
    elif len(args) >= 5 and args[0] == "replace" and len(args) % 2 == 1:
        files = {name: Path(f).read_bytes() for name, f in zip(args[3::2], args[4::2])}
        Path(args[2]).write_bytes(replace(Path(args[1]).read_bytes(), files))
    else:
        sys.exit(__doc__ + "\n  mr3dat.py pack <dir> <out.DAT> [original MR3.DAT]  (reuse unchanged entries)\n")


if __name__ == "__main__":
    main()
