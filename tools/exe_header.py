#!/usr/bin/env python3
"""Write an executable's file: its header, from the linked ELF, and the image.

  tools/exe_header.py psx-exe ELF IMAGE OUT --stack ADDR --marker TEXT
  tools/exe_header.py dat ELF IMAGE OUT --word ADDR

IMAGE is the loaded part of ELF (objcopy -O binary). The header isn't linked:
it is written here from what ld put in the ELF, the entry point (ld -e) and
the load address (the lowest of its loaded sections, .text with ld -Ttext),
so it follows the code (docs/decomp.md, "Shifting"). The image is padded to whole 2 KB sectors, the
size the header gives.

psx-exe  SCES_030.37: the 2 KB PS-X EXE header (magic, entry, load address,
         size, initial $sp, and the region marker the BIOS checks), then the
         image.
dat      LANGIMG.DAT: a 16-byte header (entry, load address, size and a
         fourth word, --word, whose meaning isn't known), then the image.
"""
import argparse
import struct

SECTOR = 0x800


def elf_entry_and_load(path):
    """The ELF's entry point and load address: the lowest address of the
    sections with contents that are loaded (SHF_ALLOC, SHT_PROGBITS)."""
    d = open(path, "rb").read()
    entry, = struct.unpack_from("<I", d, 0x18)
    shoff, = struct.unpack_from("<I", d, 0x20)
    shentsize, shnum = struct.unpack_from("<HH", d, 0x2E)
    sections = [struct.unpack_from("<IIIIII", d, shoff + i * shentsize) for i in range(shnum)]
    loaded = [s[3] for s in sections if s[1] == 1 and s[2] & 2 and s[5]]
    if not loaded:
        raise SystemExit(f"{path}: nothing loaded")
    return entry, min(loaded)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("format", choices=["psx-exe", "dat"])
    ap.add_argument("elf")
    ap.add_argument("image")
    ap.add_argument("out")
    num = lambda s: int(s, 0)
    ap.add_argument("--stack", type=num, help="psx-exe: the initial $sp")
    ap.add_argument("--marker", help="psx-exe: the region marker")
    ap.add_argument("--word", type=num, help="dat: the header's fourth word")
    args = ap.parse_args()

    entry, load = elf_entry_and_load(args.elf)
    image = open(args.image, "rb").read()
    image += bytes(-len(image) % SECTOR)
    if args.format == "psx-exe":
        if args.stack is None or args.marker is None:
            ap.error("psx-exe needs --stack and --marker")
        header = b"PS-X EXE" + struct.pack("<17I", 0, 0, entry, 0, load, len(image), 0, 0, 0, 0,
                                           args.stack, 0, 0, 0, 0, 0, 0)
        header += args.marker.encode("ascii")
        header += bytes(SECTOR - len(header))
    else:
        if args.word is None:
            ap.error("dat needs --word")
        header = struct.pack("<4I", entry, load, len(image), args.word)
    open(args.out, "wb").write(header + image)


if __name__ == "__main__":
    main()
