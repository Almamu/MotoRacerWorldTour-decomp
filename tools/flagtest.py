#!/usr/bin/env python3
"""flagtest.py CHUNK " CFLAGS" [--src FILE] [--msp "maspsx flags"] [--gcc 2.91.66|2.95.2] [--G N]
(the flags with a leading space, so argparse takes them as an argument)
Compile a chunk with other cc1 flags and list the functions whose code differs
from the normal build's object. Run from the repo root inside the devshell."""
import argparse, re, subprocess, sys, os
from pathlib import Path

S = Path(__file__).resolve().parent
ap = argparse.ArgumentParser()
ap.add_argument("chunk")
ap.add_argument("cflags")
ap.add_argument("--src")
ap.add_argument("--msp", default=None, help="replace small-externs etc: full maspsx chunk flags")
ap.add_argument("--G", default=None)
ap.add_argument("--gcc", default=None, help="another compiler: 2.91.66 or 2.95.2")
a = ap.parse_args()

def objpath(chunk):
    for p in Path("lib").glob(f"*/langimg/{chunk}.cpp"):
        return f"build/langimg/{p.with_suffix('.o')}", str(p)
    return f"build/langimg/src/langimg/{chunk}.o", f"src/langimg/{chunk}.cpp"

obj, src = objpath(a.chunk)
cmd = subprocess.run(["make", "-n", "-B", obj], capture_output=True, text=True).stdout
line = [l for l in cmd.splitlines() if "cc1plus" in l][0]
out = Path("build") / f"flagtest_{a.chunk}.o"
line = re.sub(r"-MD \S+", "", line)
line = re.sub(r"--MD \S+", "", line)
line = re.sub(r"-o \S+$", f"-o {out}", line)
line = re.sub(r"(-fno-rtti)([^|]*)\|", lambda m: f"{m.group(1)} {a.cflags} |", line, count=1)
if a.src:
    line = line.replace(f" {src} ", f" {a.src} ")
if a.gcc:
    line = re.sub(r"tools/gcc-[0-9.]+-psx/", f"tools/gcc-{a.gcc}-psx/", line)
    line = re.sub(r"-D__GNUC_MINOR__=\d+", f"-D__GNUC_MINOR__={a.gcc.split('.')[1]}", line)
if a.G:
    line = re.sub(r"-G\d+", f"-G{a.G}", line)
if a.msp is not None:
    line = re.sub(r"(maspsx_plus\.py)(.*?)(--data-as-sdata|--space-to-bss)", lambda m: f"{m.group(1)} --aspsx-version=2.79 --expand-div {a.msp} {m.group(3)}", line)
r = subprocess.run(line, shell=True, executable="bash", capture_output=True, text=True)
if r.returncode:
    print(line); print(r.stderr[-3000:]); sys.exit(1)

def funcs(o):
    t = subprocess.run(["mipsel-unknown-linux-gnu-objdump", "-dr", "-j", ".text", o], capture_output=True, text=True).stdout
    res, cur = {}, None
    for l in t.splitlines():
        m = re.match(r"^[0-9a-f]+ <(.+)>:$", l)
        if m:
            cur = m.group(1); res[cur] = []; continue
        if cur and l.strip():
            res[cur].append(re.sub(r"^\s*[0-9a-f]+:", "", l))
    return res

A, B = funcs(obj), funcs(str(out))
diff = [f for f in A if A[f] != B.get(f)]
extra = [f for f in B if f not in A]
def secs(o):
    t = subprocess.run(["mipsel-unknown-linux-gnu-objdump", "-s", "-j", ".sdata", "-j", ".rodata", "-j", ".sbss", "-j", ".bss", o], capture_output=True, text=True).stdout
    return t.split("\n", 2)[2] if t.count("\n") > 2 else ""
print(f"{a.chunk} [{a.cflags}]: {len(diff)} of {len(A)} differ" + (f": {' '.join(diff)}" if diff else "") +
      (f"; extra {extra}" if extra else "") + ("" if secs(obj) == secs(str(out)) else "; DATA DIFFERS"))
