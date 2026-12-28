#!/usr/bin/env python3
"""Compare a PsyQ module's object (lib/psyq/<target>/<library>/<module>.o, as
make builds it) with the original executable, word for word from the address
where the module starts, and print the first differences by function.

  tools/psyq_cmp.py TARGET OBJECT ADDRESS

TARGET is langimg or sces, ADDRESS the module's first function's address in
hex. A word with a relocation is compared without what the relocation fills
in (the low 16 bits of a %hi/%lo, the 26 bits of a jal), so a module can be
checked before its data and names are in place. Needs the original in
extracted/ and the devshell's binutils.
"""
import re
import subprocess
import sys
import tempfile

ORIGINAL = {
    "langimg": ("extracted/mr3dat/data/LANGIMG.DAT", 0x80011800 - 0x10),
    "sces": ("extracted/disc/SCES_030.37", 0x80133334 - 0x800),
}


def main():
    target, obj, va = sys.argv[1], sys.argv[2], int(sys.argv[3], 16)
    path, base = ORIGINAL[target]
    orig = open(path, "rb").read()
    dis = subprocess.run(["mipsel-unknown-linux-gnu-objdump", "-d", "-r", "-j", ".text", obj],
                         capture_output=True, text=True, check=True).stdout
    with tempfile.NamedTemporaryFile() as f:
        subprocess.run(["mipsel-unknown-linux-gnu-objcopy", "-O", "binary", "-j", ".text", obj, f.name],
                       check=True)
        code = open(f.name, "rb").read()
    rel, syms = {}, {}
    for line in dis.splitlines():
        m = re.match(r"\s*([0-9a-f]+): (R_MIPS_\w+)", line)
        if m:
            rel[int(m.group(1), 16)] = m.group(2)
        m = re.match(r"([0-9a-f]{8}) <([\w.$]+)>:", line)
        if m:
            syms[int(m.group(1), 16)] = m.group(2)
    shown = 0
    for i in range(0, len(code), 4):
        ours = int.from_bytes(code[i:i + 4], "little")
        o = va - base + i
        theirs = int.from_bytes(orig[o:o + 4], "little")
        mask = {"R_MIPS_HI16": 0xFFFF0000, "R_MIPS_LO16": 0xFFFF0000, "R_MIPS_26": 0xFC000000}.get(rel.get(i), ~0)
        if (ours ^ theirs) & mask:
            start = max((k for k in syms if k <= i), default=0)
            print(f"{syms.get(start, '?')}+{i - start:#x} ({va + i:#x}): ours {ours:08x}, the original's {theirs:08x}")
            shown += 1
            if shown > 12:
                break
    print(f"{len(code) // 4} words, {'no differences' if not shown else 'differences above'}")


if __name__ == "__main__":
    main()
