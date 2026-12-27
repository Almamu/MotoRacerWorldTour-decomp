#!/usr/bin/env python3
"""maspsx (tools/maspsx, unmodified), plus what this project needs on top.

Takes maspsx's arguments, and these:

- Small externs (always on). A variable a file only declares (`extern int
  x;`) is reached through $gp when GCC's `.extern x, SIZE` puts it in the
  small data (SIZE <= -G). The game reads and writes its small globals
  with %gp_rel from every file, not only from the one that defines them.
  GCC emits the `.extern` lines at the end of the file, after the uses,
  and maspsx only makes symbols the file defines $gp-relative; ASPSX
  evidently used the sizes. The externs only answer maspsx's "is this
  small data?" test; maspsx doesn't define them (the data disassembly
  does). With -G0 nothing changes.

- --small-externs=SYM,...: only these externs are small. The rest are
  reached with lui, as ASPSX does for a variable it has no size for. The
  game's C helpers (chunk_02b) reach most of the game's small globals
  with lui, and two (D_800C493C, D_800C4944) with $gp: the ones the file
  defined, while its data isn't split from the rest (#101).

- --div-no-checks: a division GCC leaves to the assembler (`div $d,$a,$b`,
  also divu, rem and remu) becomes the bare instruction and a move from
  LO (or HI), without the divide-by-zero and overflow checks ASPSX 2.79
  adds (what --expand-div emulates), and a nop before the next
  instruction that reads the result, even past a label: that assembler
  gave mflo a delay slot like a load's; two before a mult or div that
  follows it directly (the HI/LO hazard; func_80023788). The game's sound engine was
  assembled that way (docs/libraries.md).

- --jtbl-align=N: GCC puts a jump table in .rdata with `.align 3`, which
  the assembler takes from the start of the object's section. A chunk whose
  .rodata starts 4 bytes into the original file's (chunk_73: its first
  string at 0x800B7B9C) gets its tables 4 bytes late; `--jtbl-align=2`
  aligns them as the original's were (func_800A3614).

- --jtbl-bias=N: the jump tables aligned to 8 as in the original file, whose
  .rodata started N bytes before this object's (chunk_73: 4). Each `.align
  3` becomes `.align 2` and a `.space` of the 4 bytes that line the table
  up, counted from a label at the start of the object's .rodata. With
  --jtbl-align=2 alone, func_800A4614's three tables came out 4 bytes off,
  one each way.

- --sdata-as-data: GCC's .sdata is written as .data. With -G8 GCC puts a
  literal or a variable of 8 bytes or less in .sdata, but the original
  has each file's data in one section, in source order (chunk_14's two
  short literals among the longer ones; docs/decomp.md, "Data"). The named
  variables stay small data for the $gp test, within --small-externs if
  given; GCC's literals ($LC) don't: the original reaches them with
  lui/addiu.

- --no-frame-info: the frame info a -fexceptions build adds to .data is
  dropped; the game was linked without it (chunk_51's func_80079078, its
  one function with an exception cleanup). The exception table, in its own
  section, is removed from the object (the Makefile's OBJ_REMOVE).

docs/matching_techniques.md, "Small globals", "Divisions" and "Data".
"""
import io
import re
import runpy
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "maspsx"))
import maspsx  # noqa: E402


class SmallData(dict):
    """maspsx's sdata table, also claiming the small externs as members."""

    def __init__(self, entries, externs):
        super().__init__(entries)
        self.externs = externs

    def __contains__(self, symbol):
        return super().__contains__(symbol) or symbol in self.externs


preprocess = maspsx.MaspsxProcessor.preprocess_lines


ONLY_EXTERNS = None
for arg in list(sys.argv):
    if arg.startswith("--small-externs="):
        sys.argv.remove(arg)
        ONLY_EXTERNS = set(filter(None, arg.split("=", 1)[1].split(",")))


SDATA_DEFINED = set()


def sdata_to_data(text):
    """--sdata-as-data: the variables GCC puts in .sdata (named ones, not its
    $LC literals), still small for the $gp test once in .data."""
    section = None
    for line in text.splitlines():
        s = line.strip()
        if re.match(r"^\.(text|data|rdata|sdata|bss|sbss|section)\b", s):
            section = s.split()[0] if not s.startswith(".section") else s.split()[1].rstrip(",")
            continue
        m = re.match(r"^([A-Za-z_.$][\w.$]*):", s)
        if m and section == ".sdata" and not m.group(1).startswith("$LC"):
            SDATA_DEFINED.add(m.group(1))


def preprocess_lines(self):
    preprocess(self)
    externs = {s for s in SDATA_DEFINED if ONLY_EXTERNS is None or s in ONLY_EXTERNS}
    for line in self.lines:
        if line.startswith(".extern"):
            symbol, _, size = line.split(None, 1)[1].partition(",")
            symbol, size = symbol.strip(), int(size.strip() or 0)
            if ONLY_EXTERNS is not None and symbol not in ONLY_EXTERNS:
                continue
            if 0 < size <= self.sdata_limit:
                externs.add(symbol)
    self.sdata_entries = SmallData(self.sdata_entries, externs)


maspsx.MaspsxProcessor.preprocess_lines = preprocess_lines

# A move from the GTE has a load's delay: ASPSX puts a nop before an
# instruction that reads its register (func_80016C3C's mfc2 and blez).
maspsx.load_mnemonics.update({"mfc2", "cfc2"})

# swc2's first operand is a GTE register, not a CPU one: `mfc2 $12, $24`
# followed by `swc2 $12, 8($4)` (GTE register 12, SXY0) needs no nop
# (chunk_52's func_8007AED0). maspsx counts it as a store of $12.
_loads_from_reg = maspsx.line_loads_from_reg


def line_loads_from_reg(line, r_source, loads_to_reg=False):
    if maspsx.strip_comments(line).startswith("swc2"):
        rest = maspsx.strip_comments(line).split(None, 1)[1]
        return bool(re.match(rf"^.*\(\s*{re.escape(r_source)}\s*\)$", rest))
    return _loads_from_reg(line, r_source, loads_to_reg)


maspsx.line_loads_from_reg = line_loads_from_reg

DIV = re.compile(r"^(\s*)(div|divu|rem|remu)\s+(\$\w+),\s*(\$\w+),\s*(\$\w+)\s*$")


def div_no_checks(line):
    m = DIV.match(line)
    if not m or m.group(3) in ("$0", "$zero"):
        return line
    ind, op, d, a, b = m.groups()
    move = "mfhi" if op.startswith("rem") else "mflo"
    return f"{ind}{op.replace('rem', 'div')}\t$0,{a},{b}\n{ind}{move}\t{d}\t# DIV_NO_CHECKS\n"


def reads(line, reg):
    """Whether an instruction line reads reg (any operand but the first,
    or a branch's or store's first)."""
    parts = line.split(None, 1)
    if len(parts) < 2:
        return False
    op, args = parts[0], [a.strip() for a in parts[1].split("#")[0].split(",")]
    sources = args if op.startswith(("b", "s", "j")) else args[1:]
    return any(re.search(rf"(^|[(,]){re.escape(reg)}($|[),])", a) for a in sources)


MULDIV = ("mult", "multu", "div", "divu")


def mflo_delay(lines):
    """A nop before the first instruction after an inserted mflo/mfhi that
    reads its register, labels and directives in between notwithstanding;
    two before a mult or div there (the hazard on HI/LO), as ASPSX does."""
    out, pending = [], None
    for line in lines:
        st = line.strip()
        if pending and st and not st.endswith(":") and not st.startswith((".", "#")):
            if st.split(None, 1)[0] in MULDIV:
                out.append("\tnop\n\tnop\n")
            elif reads(st, pending):
                out.append("\tnop\n")
            pending = None
        out.append(line)
        m = re.match(r"\s*(mflo|mfhi)\t(\$\w+)\s*# DIV_NO_CHECKS", line)
        if m:
            pending = m.group(2)
    return out


# The DWARF frame info -fexceptions makes GCC write at the end of .data
# (_GLOBAL_.F.<first function>: a CIE and an FDE per function), up to the
# .extern lines or the end. The game has none; its one exception table is
# kept apart (text_table).
FRAME_INFO = re.compile(
    r"^\s*\.data\n\s*\.align\s+2\n\s*\.globl\s+_GLOBAL_\.F\.\S+\n.*?(?=^\s*\.extern\s|\Z)",
    re.M | re.S,
)

JTBL_ALIGN = None
JTBL_BIAS = None
for arg in list(sys.argv):
    if arg.startswith("--jtbl-align="):
        sys.argv.remove(arg)
        JTBL_ALIGN = int(arg.split("=", 1)[1])
    elif arg.startswith("--jtbl-bias="):
        sys.argv.remove(arg)
        JTBL_BIAS = int(arg.split("=", 1)[1])

text = sys.stdin.read()
if "--div-no-checks" in sys.argv:
    sys.argv.remove("--div-no-checks")
    text = "".join(div_no_checks(l) for l in text.splitlines(keepends=True))
    text = "".join(mflo_delay(text.splitlines(keepends=True)))
if "--no-frame-info" in sys.argv:
    sys.argv.remove("--no-frame-info")
    text = FRAME_INFO.sub("", text)
if "--sdata-as-data" in sys.argv:
    sys.argv.remove("--sdata-as-data")
    sdata_to_data(text)
    text = re.sub(r"^(\s*)\.sdata\s*$", r"\1.data", text, flags=re.M)
if JTBL_ALIGN is not None:
    text = re.sub(r"^(\s*\.rdata\n\s*\.align\s+)3$", rf"\g<1>{JTBL_ALIGN}", text, flags=re.M)
if JTBL_BIAS is not None:
    count = iter(range(1 << 30))

    def jtbl_pad(m):
        n = next(count)
        return f"{m.group(1)}2\n.Ljtbl_pad{n}:\n\t.space ((.Ljtbl_pad{n} - .Ljtbl_base + {JTBL_BIAS}) & 4)"

    text = re.sub(r"^(\s*\.rdata\n\s*\.align\s+)3$", jtbl_pad, text, flags=re.M)
    text = "\t.section .rodata\n.Ljtbl_base:\n\t.text\n" + text
sys.stdin = io.StringIO(text)

sys.argv[0] = str(Path(__file__).resolve().parent / "maspsx" / "maspsx.py")
runpy.run_path(sys.argv[0], run_name="__main__")
