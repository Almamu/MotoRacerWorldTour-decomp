#!/usr/bin/env python3
"""Show how GCC allocated one function's registers: the pseudos in the
order global alloc took them, with their weighted references, live
lengths and priorities, and the hard register each got.

  tools/regprio.py NAME                  the function's chunk source
  tools/regprio.py NAME FILE             a scratch copy of the chunk
  tools/regprio.py NAME --local          also the pseudos local to one basic
                                         block (local alloc's, by block)
  tools/regprio.py NAME --keep DIR       keep the dumps (DIR/f.lreg, DIR/f.greg)
      [-D DEFINE] [--gcc VERSION] [--cflags FLAGS]

NAME is compiled as tools/try_func.py does (-D NON_MATCHING for parked C),
with -dg -dl added: gccdump's .lreg gives each pseudo's "used N times
across L insns" (references weighted by loop depth), .greg the order
global alloc takes them in (";; N regs to allocate:", highest priority
first) and where each went ("Register dispositions").

The priority is GCC 2's floor_log2(refs) * refs / live_length (x 10000);
the highest takes the first free hard register ($v0 first among the
call-clobbered, $s0 first among the saved). To give a value another
register, change its references (a do { } while (0) around its uses
weighs them as a loop's) or its live range (set it later, last use
earlier), or the other values' (docs/matching_techniques.md, "Register
allocation"). Local alloc (pseudos live in one block) runs first and uses
the same formula with its own lengths; its pseudos' hard registers are
conflicts for the global ones live across them.
"""
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

import paths
import try_func

ROOT = paths.ROOT
NAMES = ["zero", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2",
         "t3", "t4", "t5", "t6", "t7", "s0", "s1", "s2", "s3", "s4", "s5",
         "s6", "s7", "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"]


def section(path, func):
    """The lines of one function's part of a dump."""
    out, on = [], False
    for line in open(path):
        if line.startswith(";; Function"):
            if on:
                break
            on = re.search(r"\b%s\b" % re.escape(func), line) is not None
        if on:
            out.append(line)
    return out


def priority(refs, live):
    return (refs.bit_length() - 1) * refs / live * 10000 if live > 0 and refs > 0 else 0


def regname(r):
    if r is None:
        return "stack"
    return NAMES[r] if r < len(NAMES) else str(r)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name")
    ap.add_argument("source", nargs="?")
    ap.add_argument("-D", dest="defines", action="append", default=[])
    ap.add_argument("--gcc")
    ap.add_argument("--cflags", default="")
    ap.add_argument("--local", action="store_true", help="also list the block-local pseudos")
    ap.add_argument("--keep", help="directory to keep the dumps in")
    args = ap.parse_args()

    _, target, chunk = try_func.find_asm(args.name)
    src = Path(args.source).resolve() if args.source else paths.chunk_source(target, chunk)
    with tempfile.TemporaryDirectory() as tmp:
        d = Path(args.keep).resolve() if args.keep else Path(tmp)
        d.mkdir(parents=True, exist_ok=True)
        base = d / "f"
        cflags = f"{args.cflags} -dg -dl -dumpbase {base}".strip()
        have, err = try_func.build(args.name, target, src, args.defines, args.gcc, cflags)
        if err:
            sys.exit(err)
        lreg, greg = Path(f"{base}.lreg"), Path(f"{base}.greg")
        if not lreg.exists() or not greg.exists():
            sys.exit("no dumps written")
        info = {}
        for l in section(lreg, args.name):
            m = re.match(r"Register (\d+) used (\d+) times across (\d+) insns(.*)", l)
            if m:
                block = re.search(r"in block (\d+)", m[4])
                info[int(m[1])] = (int(m[2]), int(m[3]), m[4], int(block[1]) if block else None)
        order, disp, in_disp = [], {}, False
        for l in section(greg, args.name):
            m = re.match(r";; \d+ regs to allocate: (.*)", l)
            if m:
                order = [int(x.rstrip("+")) for x in m[1].split() if x[0].isdigit()]
            if "Register dispositions" in l:
                in_disp = True
                continue
            if in_disp:
                if not l.strip():
                    in_disp = False
                    continue
                for p, r in re.findall(r"(\d+) in (\d+)", l):
                    disp[int(p)] = int(r)

    def row(p):
        refs, live, rest, _ = info.get(p, (0, 0, "", None))
        flags = []
        if "crosses" in rest:
            flags.append("calls")
        if "user var" in rest:
            flags.append("var")
        print(f"  {p:5d}  refs {refs:3d}  live {live:4d}  prio {priority(refs, live):8.0f}  "
              f"{regname(disp.get(p)):5s} {' '.join(flags)}")

    print(f"{args.name}: global alloc, in order")
    for p in order:
        row(p)
    if args.local:
        blocks = {}
        for p, (refs, live, rest, b) in info.items():
            if b is not None:
                blocks.setdefault(b, []).append(p)
        for b in sorted(blocks):
            print(f"block {b}, local alloc, highest priority first")
            ps = sorted(blocks[b], key=lambda p: (-priority(*info[p][:2]), p))
            for p in ps:
                row(p)


if __name__ == "__main__":
    main()
