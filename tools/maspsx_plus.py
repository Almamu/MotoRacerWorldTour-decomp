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
  defined, while its data isn't split from the rest (#101). A listed
  extern is small whatever its size: ASPSX reached a common's words
  through $gp whatever its size (below), and a file split from the
  original's reads that file's commons as externs (worldview_cam.cpp, the
  camera's vectors, 12 bytes each, commons of worldview_end.cpp).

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

- --data-as-sdata: each file's data in one section, .sdata, in source
  order, as the original has it (docs/decomp.md, "Data" and "Linking").
  With -G8 GCC puts a literal or a variable of 8 bytes or less in .sdata
  and the rest in .data (chunk_14's two short literals among the longer
  ones). maspsx works on the file with both in .data, then .data is
  written as .sdata. The named small variables stay small data for the
  $gp test, within --small-externs if given; GCC's literals ($LC) don't:
  the original reaches them with lui/addiu. The game's objects all take
  it (the Makefile's langimg_MASPSXFLAGS) but those whose data is before
  the small data, the CD audio library (cdaudio.cpp) and the -G0 files (--space-to-bss).

- Vtables in the data (with --data-as-sdata). GCC writes a vtable
  (`_vt.<class>`) at the end of the file in .rdata, as it does a jump
  table; the original's -G8 objects have theirs in their data, after the
  file's other data, aligned to 4 (GCC aligns them to 8, the original's
  are 4 off 8 from `_vt.8MotoBase`, 0x800C766C), and only the -G0
  display's in .rodata. So a vtable GCC puts in .rdata is written in .data
  (then .sdata), aligned to 4; the jump tables stay (docs/decomp.md,
  "Vtables").

- Uninitialized globals in .sbss (with --data-as-sdata). GCC writes a
  C++ global without an initializer (`int x;`) as data, `.space` and no
  value, at the end of the file in definition order; `int x = 0;` is a
  `.word 0` where it's defined. The original has the first kind in the
  `.sbss` of the file that defines it, whatever its size (the matrix stack
  is 0x400 bytes), each object's after the one before in link order, then
  the libraries' (docs/data_map.md, ".bss"). So a definition that is only
  `.space` is written in .sbss: still small data for the $gp test where
  it's 8 bytes or less (within --small-externs if given). With -G0,
  in .bss; and in .bss too over SBSS_MAX bytes: the original's .sbss holds
  every uninitialized global up to 0x420 bytes, its .bss the two larger
  ones, gParticles (0x4B10) and gSndWorld (0x1D00), each defined by the
  file whose .sbss has its users count (docs/data_map.md, ".bss"). One of
  8 bytes or more is aligned to 8 (`.align 3`), as ASPSX aligned them.

- Commons (C++ only, always on). With -fconserve-space (the Makefile's
  files that have it) GCC writes a global without an initializer as a
  common symbol (`.comm`), and the sentry it builds an object of a class
  with a constructor under (`__sn<name>`) too. psylink allocated the
  original's after the object's own, in its symbol table's order: by the
  low 9 bits of the sum of the name's bytes and its length, newest first in
  a bucket (the libraries' commons are in that order: psylink_comm_order).
  Here they're
  written as the file's own uninitialized globals (then placed as below),
  at its end, in that order. The order comes from the original's names,
  which the game's aren't (only a sentry's `__sn` is known: its bucket is
  its object's less 93), so a file whose names don't give the original's
  order lists it: --comm-order=a,b,... (the Makefile's
  langimg.<file>_COMMS, the original's .sbss order).

- --space-to-bss: the same for a -G0 object of the game whose data is
  .data (not --data-as-sdata): its uninitialized globals in .bss. The
  game's -G0 files (the rumble's, the frame's, the game state's, the
  memory card's, the timer's) have their initialized data in .data, before
  the libraries', and the rest in .bss (docs/data_map.md, ".bss").

- --no-frame-info: the frame info a -fexceptions build adds to .data is
  dropped; the game was linked without it (chunk_52's DisplayInit, its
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
COMM_ORDER = None
for arg in list(sys.argv):
    if arg.startswith("--comm-order="):
        sys.argv.remove(arg)
        COMM_ORDER = list(filter(None, arg.split("=", 1)[1].split(",")))


SDATA_DEFINED = set()


def sdata_to_data(text):
    """--data-as-sdata: the variables GCC puts in .sdata (named ones, not its
    $LC literals), still small for the $gp test while in .data."""
    section = None
    for line in text.splitlines():
        s = line.strip()
        if re.match(r"^\.(text|data|rdata|sdata|bss|sbss|section)\b", s):
            section = s.split()[0] if not s.startswith(".section") else s.split()[1].rstrip(",")
            continue
        m = re.match(r"^([A-Za-z_.$][\w.$]*):", s)
        if m and section == ".sdata" and not m.group(1).startswith("$LC"):
            SDATA_DEFINED.add(m.group(1))


DATA_LABEL = re.compile(r"^([A-Za-z_][\w.$]*):\s*$")
DATA_DIRECTIVE = re.compile(r"^\.(space|word|half|short|byte|ascii|asciz|float|double|dword)\b")


# The largest uninitialized global written in .sbss (any limit from 0x420 to
# 0x1D00 bytes fits the original).
SBSS_MAX = 0x1000


def space_to_sbss(text, bss=".sbss"):
    """The definitions that are only `.space` (uninitialized globals) in .sbss
    (.bss over SBSS_MAX bytes): their `.align` moved after the section
    change, the section put back after them."""
    lines = text.split("\n")
    out, section = [], None
    i = 0
    while i < len(lines):
        line = lines[i]
        s = line.strip()
        if re.match(r"^\.(text|data|rdata|sdata|bss|sbss|section)\b", s):
            section = s.split()[0] if not s.startswith(".section") else s.split()[1].rstrip(",")
        m = DATA_LABEL.match(s)
        if m and section in (".data", ".sdata"):
            j, body = i + 1, []
            while j < len(lines):
                t = lines[j].strip()
                if not t or t.startswith("#"):
                    j += 1
                    continue
                if DATA_LABEL.match(t) or (t.startswith(".") and not DATA_DIRECTIVE.match(t)):
                    break
                body.append(t)
                j += 1
            if body and all(re.match(r"^\.space\s+\d+$", b) for b in body):
                aligns = []
                while out and re.match(r"^\s*\.align\b", out[-1]):
                    aligns.insert(0, out.pop())
                size = sum(int(b.split()[1]) for b in body)
                if size >= 8 and not any(int(a.split()[1]) >= 3 for a in aligns):
                    aligns = ["\t.align\t3"]  # ASPSX's: 8 bytes or more, aligned to 8
                out += ["\t.section\t" + (".bss" if size > SBSS_MAX else bss)] + aligns + lines[i:j] + ["\t" + section]
                i = j
                continue
        out.append(line)
        i += 1
    return "\n".join(out)


COMM = re.compile(r"^\s*\.comm\s+([A-Za-z_.$][\w.$]*),(\d+)\s*$")
LCOMM = re.compile(r"^\s*\.lcomm\s+([A-Za-z_.$][\w.$]*),(\d+)\s*$")


def psylink_comm_order(comms):
    """psylink's allocation order of an object's commons (XBSS): by its
    symbol table's bucket, the low 9 bits of the sum of the name's bytes as
    the object file has it (its length byte, then its characters), lowest
    first, and in one bucket the newest first (the reverse of the records').
    Every library module's commons in both executables are in that order
    (CDROM's 18, VM_F's 15, VM_G's 19, SSINIT's 8, WAITRC2's 2, C_005's 2:
    lib/psyq/src/*/<module>_comm.s against the SDK objects' records; the
    characters' sum alone modulo 507 to 509 fits them too). Each aligned
    to its size (a byte's next to a word: modulerunner.cpp's D_800CAE84;
    two shorts' in one word: worldview_end.cpp's lenses)."""
    out = list(reversed(comms))
    out.sort(key=lambda c: (len(c[0]) + sum(c[0].encode())) & 0x1FF)  # stable
    return out


def comm_to_space(text):
    """-fconserve-space's common symbols (`.comm x,SIZE`: a global without an
    initializer, and the sentry GCC builds an object of a class with a
    constructor under, `__sn<name>`) written as the `.space` definitions
    space_to_sbss places, at the end of the file, in psylink's order, or
    --comm-order's (the timer's __sngTimer then gTimer, and the display
    table's D_800CB890, __sngDisplayTable, gDisplayTable, are psylink's
    with this game's names). Only
    in C++: a C file's commons (the libraries') stay maspsx's. One of 8
    bytes or less goes in .sdata with -G8 (GCC's small data: a sentry is
    then reached through $gp, cobjet.cpp's __sngCobjetAngles). A static
    one (`.lcomm`) is written where GCC writes it, before the commons
    (cobjet.cpp's matrix stack, first in its .sbss), only in a file that
    has commons (built with -fconserve-space): the others' stay in .bss.
    A larger one named in --small-externs is small data too: ASPSX reached
    a common's words through $gp whatever its size (raceslots.cpp's
    gRaceSlots, 0x14 bytes, its fields stored through $gp)."""
    small = "-G0" not in sys.argv
    has_comms = any(COMM.match(l) for l in text.split("\n"))
    lines, comms = [], []
    for line in text.split("\n"):
        m = COMM.match(line)
        lm = LCOMM.match(line) if has_comms else None
        if m:
            comms.append((m.group(1), int(m.group(2))))
        elif lm:
            lines += ["\t.data", lm.group(1) + ":", "\t.space\t" + lm.group(2), "\t.text"]
        else:
            lines.append(line)
    if comms:
        if COMM_ORDER is not None:
            names = [sym for sym, _ in comms]
            if sorted(names) != sorted(COMM_ORDER):
                sys.exit("--comm-order=%s: the file's commons are %s" % (",".join(COMM_ORDER), ",".join(names)))
            comms.sort(key=lambda c: COMM_ORDER.index(c[0]))
        else:
            comms = psylink_comm_order(comms)
        for sym, size in comms:
            listed = ONLY_EXTERNS is not None and sym in ONLY_EXTERNS
            lines += ["\t.sdata" if small and (size <= 8 or listed) else "\t.data"]
            align = 2 if size % 4 == 0 else 1 if size % 2 == 0 else 0
            lines += ["\t.globl\t" + sym, "\t.align\t%d" % align, sym + ":", "\t.space\t%d" % size]
    return "\n".join(lines)


def vtables_to_data(text):
    """--data-as-sdata: GCC's vtables (`_vt.` labels in .rdata) written in
    .data, the section put back after them for anything else in .rdata."""
    lines = text.split("\n")
    out, section, moved = [], None, False
    for line in lines:
        s = line.strip()
        if re.match(r"^\.(text|data|rdata|sdata|bss|sbss|section)\b", s):
            section = s.split()[0] if not s.startswith(".section") else s.split()[1].rstrip(",")
            moved = False
        m = DATA_LABEL.match(s)
        if m and section == ".rdata":
            vt = m.group(1).startswith("_vt.")
            if vt != moved:
                # the section changes before the label's .globl and .align
                k = len(out)
                while k and re.match(r"^\s*\.(align|globl)\b", out[k - 1]):
                    k -= 1
                out.insert(k, "\t.data" if vt else "\t.rdata")
                moved = vt
        if m and m.group(1).startswith("_vt.") and section in (".rdata", ".sdata"):
            # aligned to 4, not GCC's 8: the original's are 4 apart from 8
            # where their file's data is (_vt.8MotoBase at 0x800C766C); a
            # file built with a larger -G for cc1 (bikesound) has GCC write
            # them in .sdata already
            k = len(out)
            while k and re.match(r"^\s*\.(align|globl)\b", out[k - 1]):
                k -= 1
                out[k] = re.sub(r"^(\s*\.align\s+)3$", r"\g<1>2", out[k])
        out.append(line)
    return "\n".join(out)


def preprocess_lines(self):
    preprocess(self)
    externs = {s for s in SDATA_DEFINED if ONLY_EXTERNS is None or s in ONLY_EXTERNS}
    for line in self.lines:
        if line.startswith(".extern"):
            symbol, _, size = line.split(None, 1)[1].partition(",")
            symbol, size = symbol.strip(), int(size.strip() or 0)
            if ONLY_EXTERNS is not None and symbol not in ONLY_EXTERNS:
                continue
            if 0 < size <= self.sdata_limit or (ONLY_EXTERNS is not None and self.sdata_limit > 0):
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
if "__gnu_compiled_cplusplus:" in text:  # C's commons stay maspsx's
    text = comm_to_space(text)
if "--div-no-checks" in sys.argv:
    sys.argv.remove("--div-no-checks")
    text = "".join(div_no_checks(l) for l in text.splitlines(keepends=True))
    text = "".join(mflo_delay(text.splitlines(keepends=True)))
if "--no-frame-info" in sys.argv:
    sys.argv.remove("--no-frame-info")
    text = FRAME_INFO.sub("", text)
DATA_AS_SDATA = "--data-as-sdata" in sys.argv
if DATA_AS_SDATA:
    sys.argv.remove("--data-as-sdata")
    text = vtables_to_data(text)
    sdata_to_data(text)
    text = space_to_sbss(text, ".bss" if "-G0" in sys.argv else ".sbss")
    text = re.sub(r"^(\s*)\.sdata\s*$", r"\1.data", text, flags=re.M)
elif "--space-to-bss" in sys.argv:
    text = space_to_sbss(text, ".bss")
if "--space-to-bss" in sys.argv:
    sys.argv.remove("--space-to-bss")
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
stdout, sys.stdout = sys.stdout, io.StringIO()
try:
    runpy.run_path(sys.argv[0], run_name="__main__")
finally:
    out, sys.stdout = sys.stdout.getvalue(), stdout
if DATA_AS_SDATA:
    out = re.sub(r"^(\s*(?:\.section\s+)?)\.data(?=[\s,]|$)", r"\1.sdata", out, flags=re.M)
sys.stdout.write(out)
