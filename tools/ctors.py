#!/usr/bin/env python3
"""Write an executable's constructor lists from its objects.

  tools/ctors.py OUT.s OBJECT...

The OBJECTs are the executable's, in link order. psylink built the lists
from each file's static initializer (_GLOBAL_.I.*) and finalizer
(_GLOBAL_.D.*), in link order: __CTOR_LIST__, the initializers, then
__DTOR_LIST__, the finalizers, a word per function, no count word and no
terminator, at the start of .rodata (docs/decomp.md, "The constructor
lists"). GCC 2.91.66 for the PlayStation writes no .ctors section: it marks
the two functions with collect2's set-vector stabs,

    .stabs "___CTOR_LIST__",22,0,0,_GLOBAL_.I.<name>
    .stabs "___DTOR_LIST__",22,0,0,_GLOBAL_.D.<name>

(N_SETT, 22), which GNU as keeps in each object's .stab and GNU ld doesn't
gather for ELF. This reads them from the objects and writes the lists as
assembly (OUT.s), for the Makefile to assemble and link first in .rodata.

A static initializer the source spells out as a plain function, because
GCC's own differs (docs/decomp.md, "The constructor lists": the boot
executable's, whose finalizer GCC writes first), is named <Name>StaticInit,
its finalizer <Name>StaticFini; they are listed the same way, in their
object's place, in the order of their addresses in it.
"""
import re
import struct
import sys

N_SETT = 22
LISTS = {"___CTOR_LIST__": "__CTOR_LIST__", "___DTOR_LIST__": "__DTOR_LIST__"}
# A plain function standing for one (C or C++ linkage, no parameters)
SPELLED_OUT = re.compile(r"^\w+Static(Init|Fini)(__Fv)?$")
R_MIPS_32 = 2


class Elf:
    def __init__(self, path):
        self.path = path
        self.data = d = open(path, "rb").read()
        if d[:4] != b"\x7fELF" or d[4] != 1 or d[5] != 1:
            sys.exit(f"{path}: not a 32-bit little-endian ELF")
        shoff, = struct.unpack_from("<I", d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 0x2E)
        # name, type, flags, addr, offset, size, link, info
        self.sections = [struct.unpack_from("<8I", d, shoff + i * shentsize) for i in range(shnum)]
        names = self.sections[shstrndx]
        self.names = [self.cstr(names[4] + s[0]) for s in self.sections]

    def cstr(self, off):
        return self.data[off:self.data.index(b"\0", off)].decode("latin-1")

    def section(self, name):
        return self.names.index(name) if name in self.names else None

    def contents(self, index):
        s = self.sections[index]
        return self.data[s[4]:s[4] + s[5]]

    def symbols(self):
        """(name, value, info, section index) of each symbol."""
        index = self.section(".symtab")
        if index is None:
            return []
        strtab = self.sections[self.sections[index][6]][4]
        raw = self.contents(index)
        out = []
        for off in range(0, len(raw), 16):
            name, value, _size, info, _other, shndx = struct.unpack_from("<IIIBBH", raw, off)
            out.append((self.cstr(strtab + name), value, info, shndx))
        return out


def entries(path):
    """The object's initializers and finalizers: (list, address, function)."""
    elf = Elf(path)
    symbols = elf.symbols()
    found = []

    # GCC's: the set-vector stabs, each function the relocation on its value
    stab = elf.section(".stab")
    if stab is not None:
        strings = elf.sections[elf.section(".stabstr")][4]
        relocs = {}
        rel = elf.section(".rel.stab")
        if rel is not None:
            raw = elf.contents(rel)
            for off in range(0, len(raw), 8):
                where, info = struct.unpack_from("<II", raw, off)
                relocs[where] = info
        raw = elf.contents(stab)
        for off in range(12, len(raw), 12):  # the first is the header
            strx, kind, _other, _desc, _value = struct.unpack_from("<IBBHI", raw, off)
            if kind != N_SETT:
                continue
            name = elf.cstr(strings + strx)
            if name not in LISTS:
                sys.exit(f"{path}: set-vector stab for {name}, which isn't a constructor list")
            info = relocs.get(off + 8)
            if info is None or info & 0xFF != R_MIPS_32:
                sys.exit(f"{path}: {name} stab without a relocation to its function")
            function, address, _info, _shndx = symbols[info >> 8]
            found.append((LISTS[name], address, function))

    # The ones spelled out: global functions by their names
    for name, value, info, shndx in symbols:
        if info >> 4 == 1 and info & 0xF == 2 and shndx and SPELLED_OUT.match(name):
            which = "__CTOR_LIST__" if name.split("__")[0].endswith("Init") else "__DTOR_LIST__"
            found.append((which, value, name))

    found.sort(key=lambda e: e[1])
    return found


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    out, objects = sys.argv[1], sys.argv[2:]
    lists = {"__CTOR_LIST__": [], "__DTOR_LIST__": []}
    for obj in objects:
        for which, _address, function in entries(obj):
            lists[which].append(function)

    text = [
        "/* Generated by tools/ctors.py from the objects' static initializers",
        " * and finalizers, in link order (docs/decomp.md, \"The constructor lists\"). */",
        "",
        ".include \"macro.inc\"",
        "",
        ".section .rodata, \"a\"",
    ]
    for which, functions in lists.items():
        text += ["", f"dlabel {which}"]
        text += [f"    .word {f}" for f in functions]
        text += [f"enddlabel {which}"]
    with open(out, "w") as f:
        f.write("\n".join(text) + "\n")


if __name__ == "__main__":
    main()
