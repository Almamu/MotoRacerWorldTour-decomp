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

The name column: the RTL dumps don't name pseudos, so NAME is compiled
once more with -g, and the debug info's variables (in declaration order,
each with its register or stack slot) are lined up with the user-variable
pseudos (in number order, the order they were declared in) where their
locations agree. Inlined functions' variables count too. A pseudo that
lines up with nothing has no name; when the -g build allocates
differently, it says so.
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


def read_dumps(lreg, greg, func):
    """({pseudo: (refs, live, the rest of its line, block or None)},
    {pseudo: hard register}, global alloc's order) from the dumps."""
    info = {}
    for l in section(lreg, func):
        m = re.match(r"Register (\d+) used (\d+) times across (\d+) insns(.*)", l)
        if m:
            block = re.search(r"in block (\d+)", m[4])
            info[int(m[1])] = (int(m[2]), int(m[3]), m[4], int(block[1]) if block else None)
    order, disp, in_disp = [], {}, False
    for l in section(greg, func):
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
    return info, disp, order


def debug_vars(asm, func):
    """(name, hard register or None for the stack) of each of func's
    variables, in the order the -g assembly declares them (.def with .scl
    4 register, 17 register parameter, 1 auto, 9 parameter)."""
    out, on = [], False
    for line in asm.splitlines():
        if re.match(r"\s*\.ent\s+%s\b" % re.escape(func), line):
            on = True
        elif re.match(r"\s*\.end\s+%s\b" % re.escape(func), line):
            break
        elif on:
            m = re.match(r"\s*\.def\s+([^;]+);\s*\.val\s+(-?\d+);\s*\.scl\s+(\d+);", line)
            if m and m[3] in ("1", "4", "9", "17"):
                out.append((m[1], int(m[2]) if m[3] in ("4", "17") else None))
    return out


def align(pseudos, where, defs):
    """{pseudo: name}: the longest lining-up of pseudos (in order) with
    defs (in order) where a pseudo's register (where) is the def's."""
    n, m = len(pseudos), len(defs)
    hit = [[where.get(p) == r for _, r in defs] for p in pseudos]
    best = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1], best[i + 1][j + 1] + 1 if hit[i][j] else 0)
    names, i, j = {}, 0, 0
    while i < n and j < m:
        if hit[i][j] and best[i][j] == best[i + 1][j + 1] + 1:
            names[pseudos[i]] = defs[j][0]
            i, j = i + 1, j + 1
        elif best[i][j] == best[i + 1][j]:
            i += 1
        else:
            j += 1
    return names


def names_from_g(args, target, src, d, disp):
    """{pseudo: variable name}, from a -g build's debug info."""
    base = d / "g"
    cmd = try_func.compile_cmd(target, src, d / "g.o", list(args.defines), args.gcc,
                               f"{args.cflags} -g -dg -dl -dumpbase {base}".strip()).split(" | ")
    # up to the compiler: its assembly, with the .def lines
    cmd = " | ".join(cmd[:next(i for i, c in enumerate(cmd) if "/cc1" in c) + 1])
    r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], cwd=ROOT, capture_output=True, text=True)
    if r.returncode or not Path(f"{base}.greg").exists():
        print("(the -g build failed: no names)")
        return {}
    info, gdisp, _ = read_dumps(Path(f"{base}.lreg"), Path(f"{base}.greg"), args.name)
    if gdisp != disp:
        print("(the -g build allocates differently: the names may be off)")
    pseudos = sorted(p for p, v in info.items() if "user var" in v[2])
    return align(pseudos, gdisp, debug_vars(r.stdout, args.name))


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
        info, disp, order = read_dumps(lreg, greg, args.name)
        names = names_from_g(args, target, src, d, disp)

    def row(p):
        refs, live, rest, _ = info.get(p, (0, 0, "", None))
        flags = []
        if "crosses" in rest:
            flags.append("calls")
        if "user var" in rest:
            flags.append("var")
        print(f"  {p:5d}  refs {refs:3d}  live {live:4d}  prio {priority(refs, live):8.0f}  "
              f"{regname(disp.get(p)):5s} {names.get(p, ''):10s} {' '.join(flags)}")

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
