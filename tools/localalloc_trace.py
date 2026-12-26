#!/usr/bin/env python3
"""Trace local alloc's choices for one function: each quantity in the order
block_alloc takes it, with its first pseudo, weighted references, real and
tried lifetimes, and the hard register it got.

  tools/localalloc_trace.py NAME [FILE] [-D NON_MATCHING] [--gcc V] [--cflags F]

NAME is compiled as tools/try_func.py does, but cc1 runs under gdb (from
PATH, else `nix shell nixpkgs#gdb`) with breakpoints on local-alloc.c's
find_free_reg and post_mark_life: the compilers in tools/gcc-*-psx are
static i386 binaries with their symbols. Each line is one find_free_reg
call:

  q=5 reg=115 refs=4 life=[12,13) tried=[9,16) -> $a0

`q` is the quantity's number in its block (the tie-break: lower first),
`reg` its first pseudo (the .lreg dump's numbers), `refs` its references
weighted by loop depth (summed over tied pseudos), `life` its birth and
death (two per insn, block_alloc's numbering), and `tried` the range
find_free_reg was asked about: with sched2 on, block_alloc first tries a
lifetime stretched over the neighbouring insns (`fake_birth`/`fake_death`
in local-alloc.c), so a register free for the real life can still be
skipped because a neighbour holds it. The quantities come in priority
order (`floor_log2(refs) * refs / (death - birth)`); calls for hard
registers (HI, LO and the like: reg=-1) are left out unless --all. A call
that finds nothing is followed by another (the real lifetime, then the
alternate class).
"""

import argparse
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import paths
import try_func

ROOT = paths.ROOT
NAMES = ["$zero", "$at", "$v0", "$v1", "$a0", "$a1", "$a2", "$a3",
         "$t0", "$t1", "$t2", "$t3", "$t4", "$t5", "$t6", "$t7",
         "$s0", "$s1", "$s2", "$s3", "$s4", "$s5", "$s6", "$s7",
         "$t8", "$t9", "$k0", "$k1", "$gp", "$sp", "$fp", "$ra"]


def symbols(cc1):
    """The addresses gdb needs (local-alloc.c's statics have twins elsewhere)."""
    out = subprocess.run(["nm", "-n", str(cc1)], capture_output=True, text=True).stdout
    syms = [(int(a, 16), n) for a, t, n in (l.split() for l in out.splitlines() if len(l.split()) == 3)]
    phys = next(a for a, n in syms if n == "qty_phys_reg")

    def near(name):
        # the copy in local-alloc.c's block of statics, just after qty_phys_reg
        return min((a for a, n in syms if n == name and a > phys), key=lambda a: a - phys)

    s = {n: near(n) for n in ("qty_first_reg", "qty_n_refs", "qty_birth", "qty_death")}
    s["current_function_name"] = next(a for a, n in syms if n == "current_function_name")
    return s


GDB = """set pagination off
set confirm off
break find_free_reg
commands
silent
set $a = (int*)($ebp+8)
set $q = $a[2]
printf "FFR %s\\t%d %d %d %d %d %d\\n", *(char**){current_function_name}, $q, (*(int**){qty_first_reg})[$q], (*(int**){qty_n_refs})[$q], (*(int**){qty_birth})[$q], (*(int**){qty_death})[$q], $a[5]*1000+$a[6]
continue
end
break post_mark_life
commands
silent
printf "PML %d\\n", *(int*)($ebp+8)
continue
end
run
"""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name")
    ap.add_argument("source", nargs="?")
    ap.add_argument("-D", dest="defines", action="append", default=[])
    ap.add_argument("--gcc")
    ap.add_argument("--cflags", default="")
    ap.add_argument("--all", action="store_true", help="also the hard-register quantities")
    args = ap.parse_args()

    _, target, chunk = try_func.find_asm(args.name)
    src = Path(args.source).resolve() if args.source else paths.chunk_source(target, chunk)
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        cmd = try_func.compile_cmd(target, src, d / "f.o", args.defines, args.gcc, args.cflags).split(" | ")
        cc = next(i for i, c in enumerate(cmd) if "/cc1" in c)
        pre = " | ".join(cmd[:cc])
        r = subprocess.run(["bash", "-o", "pipefail", "-c", f"{pre} > {d / 'f.ii'}"], cwd=ROOT)
        if r.returncode:
            sys.exit("preprocessing failed")
        cc1 = shlex.split(cmd[cc])
        (d / "f.gdb").write_text(GDB.format(**symbols(ROOT / cc1[0])))
        gdb = ["gdb"] if shutil.which("gdb") else ["nix", "shell", "nixpkgs#gdb", "-c", "gdb"]
        r = subprocess.run(gdb + ["-batch", "-x", str(d / "f.gdb"), "--args", *cc1, str(d / "f.ii"),
                                  "-o", "/dev/null"], cwd=ROOT, capture_output=True, text=True)
    pending = None
    found = False
    for line in r.stdout.splitlines():
        if line.startswith("FFR "):
            if pending:
                print(pending + "-> (none)")
                pending = None
            fn, nums = line[4:].split("\t")
            if not re.search(rf"\b{re.escape(args.name)}\b", fn):
                continue
            found = True
            q, reg, refs, qb, qd, tried = map(int, nums.split())
            if reg < 0 and not args.all:
                continue
            pending = (f"q={q} reg={reg} refs={refs} life=[{qb},{qd}) "
                       f"tried=[{tried // 1000},{tried % 1000}) ")
        elif line.startswith("PML ") and pending:
            hard = int(line.split()[1])
            print(pending + "-> " + (NAMES[hard] if hard < 32 else str(hard)))
            pending = None
    if pending:
        print(pending + "-> (none)")
    if not found:
        sys.exit(f"no local alloc calls for {args.name} (gdb said: {r.stderr.strip()[-300:]})")


if __name__ == "__main__":
    main()
