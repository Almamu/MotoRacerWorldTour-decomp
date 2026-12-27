#!/usr/bin/env python3
"""xref.py START END [--funcs]: data addresses in [START,END) referenced by code in
the linked build/langimg.elf (lui pairs and $gp), each with the referring function
and its object. --byfunc lists per function instead."""
import bisect, re, subprocess, sys, collections, json
from pathlib import Path
S = Path(__file__).resolve().parent
GP = 0x800C46F0
start, end = int(sys.argv[1], 16), int(sys.argv[2], 16)
byfunc = "--byfunc" in sys.argv
textlo = int(sys.argv[sys.argv.index("--text") + 1], 16) if "--text" in sys.argv else 0
texthi = int(sys.argv[sys.argv.index("--text") + 2], 16) if "--text" in sys.argv else 1 << 32
cache = Path("build/data_xref_cache.json")
if cache.exists() and cache.stat().st_mtime > Path("build/langimg.elf").stat().st_mtime:
    refs = json.load(open(cache))
else:
    nm = subprocess.run(["mipsel-unknown-linux-gnu-nm", "-n", "build/langimg.elf"], capture_output=True, text=True).stdout
    funcs = []
    for l in nm.splitlines():
        p = l.split()
        if len(p) == 3 and p[1] in "Tt" and not p[2].startswith(("gcc2_", "__gnu_compiled")):
            funcs.append((int(p[0], 16), p[2]))
    funcs.sort()
    fa = [a for a, _ in funcs]
    # objects from the map
    mp = Path("build/langimg.map").read_text()
    objs = [(int(m.group(1), 16), int(m.group(2), 16), Path(m.group(3)).stem) for m in
            re.finditer(r"^ \.text\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (build/\S+\.o)$", mp, re.M)]
    def obj_of(a):
        for s, z, n in objs:
            if s <= a < s + z:
                return n
        return "?"
    dis = subprocess.run(["mipsel-unknown-linux-gnu-objdump", "-d", "--no-show-raw-insn", "-j", ".text", "build/langimg.elf"],
                         capture_output=True, text=True).stdout
    refs = []
    lui = {}
    cur = None
    for l in dis.splitlines():
        m = re.match(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$", l)
        if not m:
            continue
        a = int(m.group(1), 16)
        i = bisect.bisect_right(fa, a) - 1
        f = funcs[i][1] if i >= 0 else "?"
        if f != cur:
            cur, lui = f, {}
        op, args = m.group(2), m.group(3)
        ar = [x.strip() for x in args.split(",")]
        if op == "lui" and len(ar) == 2:
            lui[ar[0]] = int(ar[1], 16) << 16 if ar[1].startswith("0x") else int(ar[1]) << 16
            continue
        mm = re.match(r"(-?(?:0x)?[0-9a-f]+)\((\w+)\)", ar[-1]) if ar else None
        target = None
        if mm:
            off = int(mm.group(1), 0); base = mm.group(2)
            if base == "gp":
                target = GP + off
            elif lui.get(base) is not None:
                target = (lui[base] + off) & 0xFFFFFFFF
        elif op in ("addiu", "ori") and len(ar) == 3 and ar[1] in lui:
            imm = int(ar[2], 0)
            target = (lui[ar[1]] + (imm if op == "addiu" else imm)) & 0xFFFFFFFF
            lui.pop(ar[0], None)
        elif op == "addiu" and len(ar) == 3 and ar[1] == "gp":
            target = GP + int(ar[2], 0)
        if target is not None:
            refs.append((target, f, obj_of(a), a))
    json.dump(refs, open(cache, "w"))
rows = [r for r in refs if start <= r[0] < end and textlo <= r[3] < texthi]
if byfunc:
    d = collections.OrderedDict()
    for t, f, o, a in sorted(rows, key=lambda r: r[3]):
        d.setdefault((f, o), set()).add(t)
    for (f, o), ts in d.items():
        print(f"{o:10} {f:32} " + " ".join(f"{t:08X}" for t in sorted(ts)))
else:
    d = collections.OrderedDict()
    for t, f, o, a in sorted(rows):
        d.setdefault(t, [])
        if (f, o) not in d[t]:
            d[t].append((f, o))
    for t, fs in d.items():
        print(f"{t:08X} " + " ".join(f"{o}:{f}" for f, o in fs))
