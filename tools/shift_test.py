#!/usr/bin/env python3
"""The shift test: does everything follow when code or data moves?

Links each executable again with padding inserted early in .text, early in
.data and early in .bss, then compares the shifted image with the normal one
(build/<target>.elf, so run make first; `make shift` does both). Nothing is
compiled again and the shifted builds don't boot: it's only about the link.

A target linked without a linker script (the Makefile's <target>_OBJECTS,
docs/decomp.md "Linking") is linked as the Makefile does with a padding
object in the list: after the first object with .text, before the first
with .data, before the first with .bss. One still linked with splat's
script gets a copy of linker/<target>.ld with `. += PAD;` after
main_TEXT_START's first object, after main_DATA_START and after
main_BSS_START.

An address at or after the padding should move by PAD in the shifted build.
What it reports is what didn't:

  symbol   a symbol whose value stayed put (a fixed address: --defsym, a
           linker script's undefined_syms_*.txt or _gp, a second name)
  word     a word of data equal to a symbol's address that should have
           moved but didn't (a pointer splat left as a number, a header field)
  word?    the same, for a value inside an object: a pointer into a table or
           string splat has no label for, or bytes that only look like one
  hi/lo    a lui and its addiu/load/store whose address didn't move
           (hand-written asm with a literal address, a reference to a
           pinned symbol)
  jal/j    a jump to a fixed address
  gp       a $gp-relative access that doesn't reach the moved address
  differs  a word that changed otherwise ($gp-relative offsets when $gp
           doesn't move with the small data, say)

Addresses below the padding, and outside the image (the scratchpad,
hardware registers, KSEG1), are expected to stay and aren't reported.

  tools/shift_test.py [TARGET...] [--only text|data|bss] [--limit N]
  tools/shift_test.py --pad-text 0x10000 --pad-data 0x10000 --pad-bss 0x100

The .text and .data pads default to 0x10000, so every moved address gets a
new %hi; the .bss pad is small (0x100), as the first .bss is in reach of
$gp. Exits 1 if anything is reported.
"""

import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
from bisect import bisect_right

import paths

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGETS = ["langimg", "sces"]

# Data that only looks like an address where it's read as a word (checked by
# hand): where the word is, not what it holds, as [start, end).
NOT_POINTERS = {
    "langimg": [
        # D_800BCF54[1]: storage next to the saved $sp of the scratchpad's stack
        # (include/langimg/spadstack.h), its initial value an address inside
        # func_800A6FA0 that nothing reads.
        (0x800BCF58, 0x800BCF5C),
    ],
    "sces": [
        # Packed tables (D_801A0AC0 to D_801BA7F0): no symbol refers into them,
        # and their bytes read as words land on odd addresses.
        (0x801A0AC0, 0x801BD884),
    ],
}


def binutil(tool):
    """A binutils tool: $CROSS, else Nix's or Debian/Ubuntu's prefix."""
    prefix = os.environ.get("CROSS")
    if not prefix:
        prefix = "mipsel-unknown-linux-gnu-" if shutil.which("mipsel-unknown-linux-gnu-" + tool) else "mipsel-linux-gnu-"
    return prefix + tool


class Elf:
    """Just enough of a 32-bit little-endian ELF: sections and symbols."""

    def __init__(self, path):
        self.data = open(path, "rb").read()
        d = self.data
        shoff, = struct.unpack_from("<I", d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 0x2E)
        raw = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
        strtab = raw[shstrndx]
        self.sections = []
        for s in raw:
            name = self._str(strtab[4], s[0])
            self.sections.append(dict(name=name, type=s[1], flags=s[2], addr=s[3], offset=s[4], size=s[5],
                                      link=s[6], entsize=s[9]))
        self.symbols = []  # (name, value, shndx)
        for s in self.sections:
            if s["type"] != 2:  # SHT_SYMTAB
                continue
            names = self.sections[s["link"]]["offset"]
            for i in range(s["size"] // 16):
                st_name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", d, s["offset"] + i * 16)
                if st_name == 0 or (info & 0xF) in (3, 4):  # sections, files
                    continue
                self.symbols.append((self._str(names, st_name), value, shndx))

    def _str(self, base, off):
        end = self.data.index(b"\0", base + off)
        return self.data[base + off:end].decode("latin-1")

    def progbits(self):
        """The loaded sections with contents: name -> (addr, bytes)."""
        out = {}
        for s in self.sections:
            if s["flags"] & 2 and s["type"] == 1 and s["size"]:  # SHF_ALLOC, SHT_PROGBITS
                out[s["name"]] = (s["addr"], self.data[s["offset"]:s["offset"] + s["size"]])
        return out

    def section(self, name):
        return next((s for s in self.sections if s["name"] == name), None)


def shifted_script(src, kind, pad):
    """linker/<target>.ld with `. += pad;` at the start of .text (after its
    first object), .data or .bss."""
    lines = open(src).read().split("\n")
    marker = {"text": "main_TEXT_START = .;", "data": "main_DATA_START = .;", "bss": "main_BSS_START = .;"}[kind]
    i = next(i for i, l in enumerate(lines) if l.strip() == marker)
    if kind == "text":
        i += 1  # the first object stays where it is
    lines.insert(i + 1, "        . += 0x%X; /* shift test */" % pad)
    return "\n".join(lines)


def link(target, script, out):
    t = os.path.join("linker", target)
    cmd = [binutil("ld"), "-EL", "--no-check-sections", "--no-warn-rwx-segments", "-Map", out[:-4] + ".map",
           "-T", script]
    if os.path.exists(f"{t}/undefined_syms_manual.txt"):
        cmd += ["-T", f"{t}/undefined_syms_manual.txt"]
    r = subprocess.run(cmd + ["-o", out], cwd=ROOT, capture_output=True, text=True)
    return r.returncode == 0, r.stderr


SECTION_OF = {"text": ".text", "data": ".data", "bss": ".bss"}


def pad_object(kind, pad):
    """build/shift/pad.<kind>.o: PAD bytes of .text, .data or .bss, its
    sections aligned to 4 as the Makefile aligns every object's (as's 16
    would move what follows by more than PAD)."""
    src = os.path.join(ROOT, "build", "shift", f"pad.{kind}.s")
    obj = src[:-2] + ".o"
    open(src, "w").write(f".section {SECTION_OF[kind]}\n.space 0x{pad:X}\n")
    subprocess.run([binutil("as"), "-EL", "-march=r3000", "-mabi=32", "-no-pad-sections", "-o", obj, src], check=True)
    subprocess.run([binutil("objcopy")] + [f"--set-section-alignment={s}=4" for s in SECTION_OF.values()] + [obj],
                   check=True)
    return os.path.relpath(obj, ROOT)


def has_section(obj, name):
    s = Elf(os.path.join(ROOT, obj)).section(name)
    return s is not None and s["size"] > 0


def link_objects(target, objects, kind, pad, out):
    """The Makefile's link (ld's own script) with a padding object in the
    list: after the first object with .text, or before the first with .data
    or .bss."""
    sec = SECTION_OF[kind]
    i = next(i for i, o in enumerate(objects) if has_section(o, sec))
    objects = list(objects)
    objects.insert(i + 1 if kind == "text" else i, pad_object(kind, pad))
    cmd = [binutil("ld"), "-EL", "-N", "-Ttext=" + paths.make_var(f"{target}_LOAD"),
           "-e", paths.make_var(f"{target}_ENTRY"), "--no-warn-rwx-segments", "-Map", out[:-4] + ".map",
           "-o", out] + objects
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    return r.returncode == 0, r.stderr


def unique(symbols):
    """name -> (value, section index), for the names defined once (not the
    gcc2_compiled. labels every object has)."""
    seen, out = set(), {}
    for n, v, x in symbols:
        if n in seen:
            out.pop(n, None)
        else:
            seen.add(n)
            out[n] = (v, x)
    return out


# The bounds ld's own script defines where a section starts.
LD_MARKERS = {"_ftext", "_fdata", "_edata", "edata", "_fbss", "__bss_start"}


def marker_name(n):
    """splat's segment and section bounds and ld's, which stay before the
    padding."""
    return n.startswith("__romPos") or n in LD_MARKERS or (n.startswith(("main_", "header_")) and
                                                           n.endswith(("_START", "_END", "_VRAM", "_SIZE")))


def layout(elf):
    """(image start, image end, .text start, .text end, {kind: section
    start}): from splat's .main and markers, or ld's own sections."""
    syms = unique(elf.symbols)
    s_main = elf.section(".main")
    if s_main:
        s_bss = elf.section(".main_bss")
        hi = (s_bss["addr"] + s_bss["size"]) if s_bss else s_main["addr"] + s_main["size"]
        return (s_main["addr"], hi, syms["main_TEXT_START"][0], syms["main_TEXT_END"][0],
                {"data": syms["main_DATA_START"][0], "bss": syms["main_BSS_START"][0]})
    text, bss = elf.section(".text"), elf.section(".bss")
    return (text["addr"], bss["addr"] + bss["size"], text["addr"], text["addr"] + text["size"],
            {"data": elf.section(".data")["addr"], "bss": bss["addr"]})


LO_OPS = {0x09, 0x0D, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x32, 0x3A}


def sext16(v):
    return v - 0x10000 if v & 0x8000 else v


def lo_of(u):
    return u & 0xFFFF if (u >> 26) == 0x0D else sext16(u & 0xFFFF)


def hi_lo(words, i):
    """The address a lui at words[i] builds with the first addiu/ori/load/store
    based on it within 32 instructions (through an addu of an index), and the
    indices of every such partner up to the register's next lui (none: the
    lui alone)."""
    w = words[i]
    regs = {(w >> 16) & 31}
    addr, partners = None, []
    for k in range(i + 1, min(i + 33, len(words))):
        u = words[k]
        op = u >> 26
        if op in LO_OPS and ((u >> 21) & 31) in regs:
            if addr is None:
                addr = (((w & 0xFFFF) << 16) + lo_of(u)) & 0xFFFFFFFF
            partners.append(k)
        elif op == 0 and (u & 0x3F) in (0x20, 0x21) and ({(u >> 21) & 31, (u >> 16) & 31} & regs):
            regs.add((u >> 11) & 31)  # addu rd, base, index
        else:
            written = (u >> 11) & 31 if op == 0 else (u >> 16) & 31 if 0x08 <= op <= 0x26 else None
            regs.discard(written)
        if op in LO_OPS and op < 0x28 and op != 0x0D:
            regs.discard((u >> 16) & 31)  # a load (or addiu) into a base
        if not regs:
            break
    return addr, partners


def compare(target, old, new, kind, pad, limit):
    """What didn't move: a list of (category, text)."""
    found = []
    lo_img, hi_img, text_lo, text_hi, starts = layout(old)
    syms = unique(old.symbols)
    if kind in starts:
        P = starts[kind]
    else:
        # The second object of .text: the first address that moved.
        newsyms = unique(new.symbols)
        P = min(v for n, (v, x) in syms.items() if lo_img <= v <= hi_img and n in newsyms and newsyms[n][0] == v + pad)

    def moves(a):
        return P <= a <= hi_img

    def exp(a):
        return a + pad if moves(a) else a

    # Names for addresses: the nearest symbol at or before.
    named = sorted((v, n) for n, (v, x) in syms.items() if lo_img <= v <= hi_img and not marker_name(n)
                   and not n.endswith(".NON_MATCHING"))
    keys = [v for v, n in named]
    symvals = set(keys)

    def where(a):
        i = bisect_right(keys, a) - 1
        if i < 0:
            return "%08X" % a
        v, n = named[i]
        return n if v == a else "%s+0x%X" % (n, a - v)

    # 1. Symbols that should have moved but didn't.
    newsyms = unique(new.symbols)
    for n, (v, x) in sorted(syms.items(), key=lambda t: t[1][0]):
        if not moves(v) or n not in newsyms or (v == P and marker_name(n)):
            continue
        if n == "_gp":
            continue  # the small data's start + 0x7FF0, past .bss's start (what counts is the gp check)
        nv, nx = newsyms[n]
        if nv == v:
            found.append(("symbol", "%-28s = 0x%08X%s" % (n, v, " (absolute)" if nx == 0xFFF1 else "")))
        elif nv != v + pad:
            found.append(("symbol", "%-28s 0x%08X -> 0x%08X (expected 0x%08X)" % (n, v, nv, v + pad)))

    # 2. The contents, word by word. $gp is _gp less maspsx's --gp-bias, if
    # the target's objects take one (the Makefile's <target>_MASPSXFLAGS).
    bias = re.search(r"--gp-bias=(\S+)", paths.make_var(f"{target}_MASPSXFLAGS") or "")
    bias = int(bias.group(1), 0) if bias else 0
    gp_old, gp_new = syms["_gp"][0] - bias, newsyms["_gp"][0] - bias
    newbits = new.progbits()
    for name, (base, blob) in old.progbits().items():
        if name not in newbits:
            continue
        nbase, nblob = newbits[name]
        n = len(blob) // 4
        words = struct.unpack_from("<%dI" % n, blob)
        nwords = struct.unpack_from("<%dI" % (len(nblob) // 4), nblob)

        def nword(a):
            j = (exp(a) - nbase) // 4
            return nwords[j] if 0 <= j < len(nwords) else None

        skip = set()
        for i, w in enumerate(words):
            a = base + i * 4
            nw = nword(a)
            if nw is None or i in skip:
                continue
            op = w >> 26
            code = text_lo <= a < text_hi and not (lo_img <= w <= hi_img)
            if code and op == 0x0F:  # lui
                addr, ks = hi_lo(words, i)
                skip.update(ks)
                if addr is None:
                    # A %hi alone: judged only when every address it can
                    # start (-0x8000 to +0x7FFF) moves, and the pad changes it.
                    hi = (w & 0xFFFF) << 16
                    if pad & 0xFFFF or not (moves(hi - 0x8000) and moves(hi + 0x7FFF)):
                        continue
                    if nw != w + (pad >> 16):
                        found.append(("hi/lo", "%s: lui 0x%04X %s [lui alone]" % (
                            where(a), w & 0xFFFF, "stays" if nw == w else "-> 0x%04X" % (nw & 0xFFFF))))
                    continue
                if not (lo_img <= addr <= hi_img + 0x8000) or not moves(addr):
                    if nw != w:
                        found.append(("differs", "%s: lui %08X -> %08X" % (where(a), w, nw)))
                    continue
                naddr = (((nw & 0xFFFF) << 16) + lo_of(nword(base + ks[0] * 4))) & 0xFFFFFFFF
                if naddr != exp(addr):
                    found.append(("hi/lo", "%s: %s 0x%08X (%s)" % (
                        where(a), "stays at" if naddr == addr else "moves to 0x%08X, not" % naddr, addr, where(addr))))
            elif code and op in LO_OPS and ((w >> 21) & 31) == 28:  # $gp-relative
                addr = (gp_old + sext16(w & 0xFFFF)) & 0xFFFFFFFF
                naddr = (gp_new + lo_of(nw)) & 0xFFFFFFFF
                if naddr != exp(addr):
                    found.append(("gp", "%s: 0x%08X (%s) %s" % (
                        where(a), addr, where(addr), "stays" if naddr == addr else "-> 0x%08X" % naddr)))
            elif code and op in (2, 3):  # j, jal
                t = (a & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
                nt = (exp(a) & 0xF0000000) | ((nw & 0x3FFFFFF) << 2)
                if nt != exp(t):
                    found.append(("jal/j", "%s: %s 0x%08X (%s)%s" % (
                        where(a), "jal" if op == 3 else "j", t, where(t), "" if nt == t else " -> 0x%08X" % nt)))
            elif (lo_img <= w <= hi_img and moves(w) and not (w & 3 and text_lo <= w < text_hi)
                  and not any(lo <= a < hi for lo, hi in NOT_POINTERS.get(target, []))):
                # (an unaligned address in .text is no pointer: gTanTable's 0x80018001)
                if nw != exp(w):
                    exact = w in symvals
                    found.append(("word" if exact else "word?", "%s: .word 0x%08X (%s)%s" % (
                        where(a) if a >= lo_img else "%s+0x%X" % (name, a - base), w, where(w),
                        "" if nw == w else " -> 0x%08X" % nw)))
            elif code and op in LO_OPS and (nw ^ w) >> 16 == 0 and (nw - w) & 0xFFFF == pad & 0xFFFF:
                pass  # the %lo of a moved address whose %hi is out of sight
            elif (nw != w and not (lo_img <= w <= hi_img)
                  and not (name == ".header" and 0 < nw - w <= pad + 0x800)):  # a size, rounded to 2 KB
                found.append(("differs", "%s: %08X -> %08X" % (where(a) if a >= lo_img else "%s+0x%X" % (name, a - base), w, nw)))
    return P, found


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("targets", nargs="*", default=TARGETS)
    ap.add_argument("--only", choices=["text", "data", "bss"], action="append")
    ap.add_argument("--pad-text", type=lambda s: int(s, 0), default=0x10000)
    ap.add_argument("--pad-data", type=lambda s: int(s, 0), default=0x10000)
    ap.add_argument("--pad-bss", type=lambda s: int(s, 0), default=0x100)
    ap.add_argument("--limit", type=int, default=40, help="lines per category and shift (0: all)")
    args = ap.parse_args()
    kinds = args.only or ["text", "data", "bss"]
    pads = {"text": args.pad_text, "data": args.pad_data, "bss": args.pad_bss}

    total = 0
    os.makedirs(os.path.join(ROOT, "build", "shift"), exist_ok=True)
    for t in args.targets:
        elf = os.path.join(ROOT, "build", t + ".elf")
        if not os.path.exists(elf):
            sys.exit(f"{elf}: missing, run make first")
        old = Elf(elf)
        objects = paths.link_objects(t)
        for kind in kinds:
            pad = pads[kind]
            out = os.path.join("build", "shift", f"{t}.{kind}.elf")
            if objects is not None:
                ok, err = link_objects(t, objects, kind, pad, out)
            else:
                script = os.path.join("build", "shift", f"{t}.{kind}.ld")
                open(os.path.join(ROOT, script), "w").write(
                    shifted_script(os.path.join(ROOT, "linker", t + ".ld"), kind, pad))
                ok, err = link(t, script, out)
            if not ok:
                lines = err.strip().split("\n")
                print(f"{t}, .{kind} + 0x{pad:X}: the link fails ({len(lines)} lines)")
                for l in lines[:args.limit or None]:
                    print("    " + l)
                total += 1
                continue
            P, found = compare(t, old, Elf(os.path.join(ROOT, out)), kind, pad, args.limit)
            print(f"{t}, .{kind} + 0x{pad:X} at 0x{P:08X}: {len(found) or 'nothing'} reported")
            cats = {}
            for c, s in found:
                cats.setdefault(c, []).append(s)
            for c, items in cats.items():
                print(f"  {c} ({len(items)})")
                for s in items[:args.limit or None]:
                    print("    " + s)
                if args.limit and len(items) > args.limit:
                    print(f"    ... {len(items) - args.limit} more")
            total += len(found)
    sys.exit(1 if total else 0)


if __name__ == "__main__":
    main()
