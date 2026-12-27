#!/usr/bin/env python3
"""Functions of build/langimg.elf whose bytes are identical (local copies of
one inline: each copy ends a file). Prints groups within [lo, hi)."""
import subprocess, sys, collections
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
nm = subprocess.run(["mipsel-unknown-linux-gnu-nm", "-n", "-S", "build/langimg.elf"], capture_output=True, text=True).stdout
funcs = []
for l in nm.splitlines():
    p = l.split()
    if len(p) == 4 and p[2] in "Tt":
        funcs.append((int(p[0], 16), int(p[1], 16), p[3]))
img = open("build/langimg.elf", "rb").read()
# .text file offset
hdr = subprocess.run(["mipsel-unknown-linux-gnu-objdump", "-h", "build/langimg.elf"], capture_output=True, text=True).stdout
for l in hdr.splitlines():
    p = l.split()
    if len(p) > 5 and p[1] == ".text":
        tva, toff = int(p[3], 16), int(p[5], 16)
groups = collections.defaultdict(list)
for a, s, n in funcs:
    if s < 8:
        continue
    b = img[toff + a - tva: toff + a - tva + s]
    groups[b].append((a, n))
for b, fs in groups.items():
    if len(fs) > 1 and any(lo <= a < hi for a, _ in fs):
        print(len(b), " ".join(f"{n}@{a:08X}" for a, n in fs))
