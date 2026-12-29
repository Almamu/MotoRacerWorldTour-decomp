#!/usr/bin/env python3
"""Compile one source file and compare one function with the original's,
without building or linking anything else.

  tools/try_func.py NAME                   the function's chunk source, as make builds it
  tools/try_func.py NAME FILE              another source (a scratch copy of the chunk)
  tools/try_func.py NAME -D X              with extra defines
  tools/try_func.py NAME -v                every instruction, not just the differences
  tools/try_func.py NAME --gcc 2.91.66     another compiler (tools/gcc-VERSION-psx)
  tools/try_func.py NAME --cflags='-fX'    extra compiler flags
  tools/try_func.py NAME --aligned         also count the differences with the two aligned
  tools/try_func.py NAME --fields          also list the field offsets read or written a
                                           different number of times
  tools/try_func.py NAME --target sces     the boot executable's, for a library
                                           function both have (langimg's otherwise)

NAME is the function as the build's ELF names it: its address, size and
chunk come from the last make (build/<target>.elf and .map), which has to
have matched, and the original's bytes from your copy of the game
(extracted/) or else from build/<target>.bin while it matches. So it's for
rewriting a function that matches today: try the new C (FILE, a scratch
copy of the chunk) before building everything. The source is compiled
with the Makefile's own command for that chunk (taken from `make -n`), so
the compiler, flags and -G match. Instructions are compared as words; where
the compiled code has a relocation (%hi/%lo, jal) only the opcode and
registers are compared, since addresses differ before linking.

The last line is a summary: how many instructions differ, and a "shape"
diff of the opcodes alone, which tells instruction order and count
problems (statement order, missing or extra instructions) apart from
register choices. With --aligned it ends in "(M aligned)": the
instructions that differ once the two lists are aligned (difflib), with
branch offsets ignored too, so one extra or missing instruction costs one
instead of everything after it. Exit status 0 when every instruction
matches.
"""
import argparse
import difflib
import functools
import os
import re
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

import rabbitizer

import paths

ROOT = Path(__file__).resolve().parent.parent


def find(name, target=None):
    """(target, chunk, address, size) of a function of the build."""
    return paths.find_function(name, target)


def target_words(target, vram, size):
    """(word, relocated, text) for each instruction of the original's
    function at vram: no relocations (the original is linked), so where the
    compiled code has one only its opcode and registers count (same)."""
    data = paths.original(target, vram, size)
    out = []
    for i in range(0, len(data) - 3, 4):
        word = int.from_bytes(data[i:i + 4], "little")
        out.append((word, False, rabbitizer.Instruction(word, vram + i).disassemble()))
    return out


def target_asm(name, target, vram, size):
    """The original's function as an assembly source (macro.inc's glabel),
    its instructions as words: what decomp-permuter assembles its target
    from. Without the relocations, an address operand differs from the
    compiled one's (0 with its relocation) in both the base and every
    candidate."""
    lines = [f"glabel {name}"]
    for word, _, text in target_words(target, vram, size):
        lines.append(f"    .word 0x{word:08X} /* {text} */")
    return "\n".join(lines + [f"endlabel {name}", ""])


@functools.cache
def make_line(obj):
    """The Makefile's compile command for obj (from make -n), once per run."""
    cmd = subprocess.run(["make", "-n", "-B", obj], cwd=ROOT, capture_output=True,
                         text=True).stdout
    line = next((l for l in cmd.splitlines() if "cc1" in l), None)
    if line is None:
        sys.exit(f"make -n {obj} printed no compile command")
    return re.sub(r"-MD \S+", "", line)


def compile_cmd(target, src, out, defines, gcc=None, cflags=""):
    """The Makefile's command for this chunk, pointed at src and out."""
    rel = src.relative_to(ROOT) if src.is_relative_to(ROOT) else src
    if src.is_relative_to(ROOT / "lib") and src.parent.parent.name == target:
        # A library module written in C (lib/<name>/<target>/<library>/<module>.c),
        # with its own object and command
        chunk_src = rel
        line = make_line(f"build/{target}/{rel.with_suffix('.o').as_posix()}")
    else:
        chunk_src = paths.chunk_source(target, src.stem)
        if not chunk_src.exists():
            sys.exit(f"{src}: name it after a chunk of {target} (it picks the chunk's compile command)")
        chunk_src = chunk_src.relative_to(ROOT)
        line = make_line(paths.chunk_object(target, src.stem))
    line = line.replace(f" {chunk_src} ", f" {shlex.quote(str(rel))} " + " ".join(f"-D{d}" for d in defines) + " ", 1)
    if gcc:
        line = re.sub(r"tools/gcc-[0-9.]+-psx", f"tools/gcc-{gcc}-psx", line)
        line = re.sub(r"-D__GNUC_MINOR__=\d+", f"-D__GNUC_MINOR__={gcc.split('.')[1]}", line)
    if cflags:
        # last on cc1's command line, so they win over the Makefile's (-O1 after -O2)
        line = re.sub(r"(/cc1(?:plus)? [^|]*?)\s*\|", rf"\1 {cflags} |", line, count=1)
    return re.sub(r"-o \S+$", f"-o {shlex.quote(str(out))}", line)


def cross(tool):
    prefix = os.environ.get("CROSS") or ("mipsel-unknown-linux-gnu-" if subprocess.run(
        ["which", "mipsel-unknown-linux-gnu-" + tool], capture_output=True).returncode == 0
        else "mipsel-linux-gnu-")
    return prefix + tool


def readelf(*args):
    """readelf's output in the C locale: its headings ("Relocation section")
    are translated in others, and parsed here."""
    return subprocess.run([cross("readelf"), *args], capture_output=True, text=True, check=True,
                          env={**os.environ, "LC_ALL": "C"}).stdout


def object_words(obj, name, missing_ok=False):
    """(word, relocated) for each instruction of name in an object file
    (None when it isn't there and missing_ok)."""
    syms = readelf("-sW", str(obj))
    sym = None
    for l in syms.splitlines():
        p = l.split()
        if len(p) >= 8 and p[3] == "FUNC" and p[7] == name:
            sym = (int(p[1], 16), int(p[2]), p[6])
    if sym is None:
        if missing_ok:
            return None
        sys.exit(f"{name}: not defined in the compiled source")
    value, size, shndx = sym
    secs = readelf("-SW", str(obj))
    secname = None
    for l in secs.splitlines():
        m = re.match(r"\s*\[\s*(\d+)\]\s+(\S+)", l)
        if m and m.group(1) == shndx:
            secname = m.group(2)
    with tempfile.NamedTemporaryFile(suffix=".bin") as t:
        subprocess.run([cross("objcopy"), "-O", "binary", "-j", secname, str(obj), t.name], check=True)
        data = Path(t.name).read_bytes()[value:value + size]
    relocs = set()
    rel = readelf("-rW", str(obj))
    cur = None
    for l in rel.splitlines():
        m = re.match(r"Relocation section '\.rel\.?(\S+)'", l)
        if m:
            cur = "." + m.group(1).lstrip(".")
            continue
        p = l.split()
        if cur == secname and p and re.fullmatch(r"[0-9a-f]{8}", p[0]):
            off = int(p[0], 16) - value
            if 0 <= off < size:
                relocs.add(off // 4)
    return [(int.from_bytes(data[i:i + 4], "little"), i // 4 in relocs) for i in range(0, size, 4)]


def same(a, b):
    (wa, ra), (wb, rb) = a, b
    if wa == wb:
        return True
    if not (ra or rb):
        return False
    ia, ib = rabbitizer.Instruction(wa), rabbitizer.Instruction(wb)
    if ia.uniqueId != ib.uniqueId:
        return False
    mask = 0xFC000000 if ia.isJType() else 0xFFFF0000
    return (wa & mask) == (wb & mask)


def build(name, target, src, defines=(), gcc=None, cflags=""):
    """Compile src with its chunk's command: (name's words, None), or
    (None, the compiler's errors)."""
    with tempfile.TemporaryDirectory() as d:
        obj = Path(d) / "out.o"
        cmd = compile_cmd(target, src, obj, list(defines), gcc, cflags)
        # pipefail: the compiler's errors fail the pipeline, which otherwise
        # has the assembler's status and an object without the broken code
        r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], cwd=ROOT, capture_output=True, text=True)
        errors = [l for l in r.stderr.splitlines() if "warning" not in l]
        if r.returncode or not obj.exists():
            return None, "\n".join(errors) or "compile failed"
        have = object_words(obj, name, missing_ok=True)
        if have is None:
            return None, f"{name}: not defined in the compiled source"
        return have, None


def score(have, want):
    """(instructions that differ, opcode runs out of place): have, an
    object's words (object_words), against want, the original's
    (target_words)."""
    diffs = sum(1 for i in range(max(len(have), len(want)))
                if i >= len(have) or i >= len(want) or not same(have[i], want[i][:2]))
    ops_h = [rabbitizer.Instruction(w).getOpcodeName() for w, _ in have]
    ops_w = [rabbitizer.Instruction(w).getOpcodeName() for w, _, _ in want]
    shape = sum(1 for t in difflib.SequenceMatcher(None, ops_h, ops_w, autojunk=False).get_opcodes()
                if t[0] != "equal")
    return diffs, shape


def aligned(have, want):
    """Instructions that differ once have and want are aligned (difflib):
    the longer side's count less the instructions in common. Relocated
    operands and branch offsets are ignored, so a build one instruction
    longer or shorter isn't counted wrong from there on."""
    def key(word, reloc):
        i = rabbitizer.Instruction(word)
        if i.isJType():
            return word & 0xFC000000 if reloc else word
        if reloc or i.isBranch():
            return word & 0xFFFF0000
        return word

    a = [key(w, r) for w, r in have]
    b = [key(*w[:2]) for w in want]
    common = sum(m.size for m in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks())
    return max(len(a), len(b)) - common


def fields(have, want):
    """{(opcode, offset): (built, original)} for the loads and stores off a
    register other than $sp, without a relocation, whose counts differ: a
    field the C reads where the original reads another (a wrong member), or
    a value kept in a register where the original reads it again."""
    from collections import Counter

    def count(words):
        c = Counter()
        for w, r in words:
            i = rabbitizer.Instruction(w)
            if r or not (i.doesLoad() or i.doesStore()) or (w >> 21) & 31 == 29:
                continue
            c[(i.getOpcodeName(), (w & 0xFFFF) - ((w & 0x8000) << 1))] += 1
        return c

    a, b = count(have), count([w[:2] for w in want])
    return {k: (a[k], b[k]) for k in sorted(set(a) | set(b), key=lambda k: (k[1], k[0])) if a[k] != b[k]}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name")
    ap.add_argument("source", nargs="?")
    ap.add_argument("-D", dest="defines", action="append", default=[])
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--gcc", help="compiler version, e.g. 2.91.66")
    ap.add_argument("--cflags", default="", help="extra compiler flags")
    ap.add_argument("--aligned", action="store_true",
                    help="also print the differences counted with the two aligned")
    ap.add_argument("--fields", action="store_true",
                    help="also list the field offsets accessed a different number of times")
    ap.add_argument("--target", choices=sorted(paths.ORIGINALS))
    args = ap.parse_args()

    target, chunk, vram, size = find(args.name, args.target)
    if args.source:
        src = Path(args.source).resolve()
    else:
        src = paths.chunk_source(target, chunk)
        # A function of a module the chunk includes (defined there, or named
        # by a #define of a shared module's): that module's source
        for _, mod in paths.module_includes(src):
            if re.search(rf"\b{re.escape(args.name)}\b", paths.source_text(mod)):
                src = mod
    want = target_words(target, vram, size)
    have, errors = build(args.name, target, src, args.defines, args.gcc, args.cflags)
    if have is None:
        sys.exit(errors)

    def dis(w):
        return rabbitizer.Instruction(w[0]).disassemble()

    for i in range(max(len(have), len(want))):
        h = have[i] if i < len(have) else None
        w = want[i][:2] if i < len(want) else None
        ok = h is not None and w is not None and same(h, w)
        if args.v or not ok:
            print(f"{4 * i:5X} {'  ' if ok else '! '}{dis(h) if h else '':<40} "
                  f"{want[i][2] if w else ''}")
    if args.fields:
        f = fields(have, want)
        print("fields (built/original): " + (", ".join(
            f"{op} {off:#x} {x}/{y}" for (op, off), (x, y) in f.items()) or "the same"))
    diffs, shape = score(have, want)
    print(f"{args.name}: {diffs} of {len(want)} instructions differ "
          f"({len(have)} built), {shape} opcode run(s) out of place"
          + (f" ({aligned(have, want)} aligned)" if args.aligned else ""))
    sys.exit(diffs != 0)


if __name__ == "__main__":
    main()
