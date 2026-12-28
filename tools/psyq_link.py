#!/usr/bin/env python3
"""Link Sony's own PsyQ objects in place of the library asm (make sdk).

  tools/psyq_link.py TARGET MATCH_JSON OUTDIR

The normal build assembles the library chunks (lib/psyq/<target>/lib_NN.c) from
the tracked asm. This writes an alternative build of them: every function
of a lib chunk becomes its own small asm object, except the runs of
functions that an SDK object found by tools/psyq_match.py covers exactly,
which are replaced by that object's .text. A module written in C that a
chunk includes (lib/psyq/<target>/<library>/<module>.c) is linked from its
own object, which make compiles (make sdk).

An object with data of its own (.data, .rdata, .bss, ...) is used too when
each of those sections is found whole in the original: where its .text
refers to it, every byte equal but what its relocations fill in, and
nothing else referring into it. Its .rdata replaces the read-only data
of the functions it replaces (splat puts it with them), its .data and
.bss are carved out of the data disassembly (asm/<target>/data/), which
this build cuts into pieces around them; the labels cut out get their
addresses in <target>_syms.ld.

An object whose data isn't found so (laid out otherwise than the
original's, or mixed with other modules') is linked without it: a copy
with only its code (code_copy), what that refers to in its data by the
address the original has, the data staying in the disassembly. So are the
functions of objects not found whole that are found alone
(psyq_match.function_matches), each run of them cut out of its object.

Both targets link without a linker script (the Makefile's <target>_OBJECTS,
docs/decomp.md "Linking"): each is worked on as the script splat would
write for its objects (script_of), and the result put back in command-line
order.

Writes, under OUTDIR:
  <target>.ld          that script, with the SDK objects in
  <target>.objects     the objects in link order, for ld's own script
                       (command_line)
  <target>_syms.ld     the addresses of symbols the SDK objects refer to by
                       names this build doesn't define, read back from the
                       original executable at their relocations, and of
                       the data labels cut out
  wrap/<chunk>/<name>.s, wrap/data/*.s, objects.txt (the objects to
                       assemble and link)
  replaced.txt         the functions Sony's objects replace
and prints a summary. tools/sdk_build.sh assembles and links them.
"""
import json
import re
import struct
import sys

import paths
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import psyq_match  # noqa: E402

ASM_RE = re.compile(r'^\s*INCLUDE_(ASM|RODATA)\(\s*"([^"]*)"\s*,\s*([^\s)]+)\s*\)', re.M)
DATA_SECTIONS = (".data", ".rdata", ".rodata", ".sdata", ".bss", ".sbss")
RODATA = (".rdata", ".rodata")
BSS = (".bss", ".sbss")
# A line of splat's data disassembly: /* [rom] vram [bytes] */ .directive args
ITEM_RE = re.compile(r"^\s*/\* (?:[0-9A-F]+ )?([0-9A-F]{8})(?: [0-9A-F]+)? \*/ \.(\w+)\s*(.*)$")
# Lines that belong to the data after them
HEX_RE = re.compile(r"^\s*/\* ([0-9A-F]+) \*/$")
LEAD_RE = re.compile(r"^\s*(nonmatching|dlabel|glabel|alabel|jlabel)\s+([\w.$]+)")
NAME_RE = re.compile(r"[A-Za-z_.$][\w.$]*")


def elf(path):
    """Sections {name: (offset, size, index)}, symbols [(name, value, shndx,
    bind)], .text relocations [(offset, type, symbol index)]."""
    d = path.read_bytes()
    shoff, = struct.unpack_from("<I", d, 0x20)
    es, n, si = struct.unpack_from("<HHH", d, 0x2E)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * es) for i in range(n)]
    st = secs[si]
    sname = lambda off: d[st[4] + off:d.index(b"\0", st[4] + off)].decode()
    sections = {sname(s[0]): (s[4], s[5], i) for i, s in enumerate(secs)}
    symbols = []
    text_idx = sections.get(".text", (0, 0, -1))[2]
    for s in secs:
        if s[1] == 2:  # SHT_SYMTAB
            strt = secs[s[6]]
            for off in range(s[4], s[4] + s[5], 16):
                nm, val, size, info, other, shndx = struct.unpack_from("<IIIBBH", d, off)
                name = d[strt[4] + nm:d.index(b"\0", strt[4] + nm)].decode()
                symbols.append((name, val, shndx, info >> 4))
    return d, sections, symbols, relocations(d).get(text_idx, [])


def relocations(d):
    """{section index: [(offset, type, symbol index)]} of an ELF object."""
    shoff, = struct.unpack_from("<I", d, 0x20)
    es, n, _ = struct.unpack_from("<HHH", d, 0x2E)
    out = defaultdict(list)
    for i in range(n):
        s = struct.unpack_from("<IIIIIIIIII", d, shoff + i * es)
        if s[1] == 9:  # SHT_REL
            for off in range(s[4], s[4] + s[5], 8):
                r_off, info = struct.unpack_from("<II", d, off)
                out[s[7]].append((r_off, info & 0xFF, info >> 8))
    return out


def sext16(v):
    return v - 0x10000 if v & 0x8000 else v


def text_references(obj, base, original, delta, gp=None, window=None):
    """[(symbol index, address)]: what each of the object's .text relocations
    refers to in the original, from the instructions there (the address of
    the symbol itself, the object's addend taken off); with window, only
    those in that range [lo, hi) of its .text."""
    d, sections, symbols, relocs = elf(obj)
    toff = sections[".text"][0]
    word = lambda buf, off: struct.unpack_from("<I", buf, off)[0]
    out, pending_hi = [], {}
    for r_off, rtype, si in relocs:
        if window and not window[0] <= r_off < window[1]:
            continue
        ow = word(d, toff + r_off)
        gw = word(original, base + r_off + delta)
        if rtype == 4:  # R_MIPS_26
            out.append((si, (((base + r_off) & 0xF0000000) | ((gw & 0x3FFFFFF) << 2))
                        - ((ow & 0x3FFFFFF) << 2)))
        elif rtype == 2:  # R_MIPS_32
            out.append((si, (gw - ow) & 0xFFFFFFFF))
        elif rtype == 5:  # R_MIPS_HI16: wait for its LO16
            pending_hi[si] = (ow, gw)
        elif rtype == 6 and si in pending_hi:  # R_MIPS_LO16
            oh, gh = pending_hi[si]
            got = ((gh & 0xFFFF) << 16) + sext16(gw & 0xFFFF)
            add = ((oh & 0xFFFF) << 16) + sext16(ow & 0xFFFF)
            out.append((si, (got - add) & 0xFFFFFFFF))
        elif rtype == 7 and gp is not None:  # R_MIPS_GPREL16
            out.append((si, (gp + sext16(gw & 0xFFFF) - sext16(ow & 0xFFFF)) & 0xFFFFFFFF))
    return out


def resolve_externals(obj, base, original, delta, gp=None, layout=None, window=None):
    """{symbol: {address}} of the undefined symbols an object refers to,
    from the original at its relocations: its .text's, and its data
    sections' where layout ({section: address}) places them."""
    d, sections, symbols, _ = elf(obj)
    out = defaultdict(set)
    for si, addr in text_references(obj, base, original, delta, gp, window):
        name, val, shndx, bind = symbols[si]
        if shndx == 0 and name:
            out[name].add(addr)
    by_index = {idx: name for name, (_, _, idx) in sections.items()}
    for idx, relocs in relocations(d).items():
        sec = by_index.get(idx)
        if not layout or sec not in layout:
            continue
        for r_off, rtype, si in relocs:
            name, val, shndx, bind = symbols[si]
            if shndx == 0 and name and rtype == 2:
                ow, = struct.unpack_from("<I", d, sections[sec][0] + r_off)
                gw, = struct.unpack_from("<I", original, layout[sec] + r_off + delta)
                out[name].add((gw - ow) & 0xFFFFFFFF)
    return out


def data_layout(obj, base, original, delta, gp):
    """({section: address}, why not) of an object's data sections in the
    original: where its .text refers to each, its bytes equal there but for
    its relocations; None for data nothing refers to and without
    relocations, which main() looks for by its bytes. None and the reason
    if one isn't found."""
    d, sections, symbols, _ = elf(obj)
    wanted = {s: sections[s] for s in DATA_SECTIONS if sections.get(s, (0, 0))[1]}
    by_index = {idx: name for name, (_, _, idx) in wanted.items()}
    seen = defaultdict(set)
    for si, addr in text_references(obj, base, original, delta, gp):
        name, val, shndx, bind = symbols[si]
        if shndx in by_index:
            seen[by_index[shndx]].add((addr - val) & 0xFFFFFFFF)
    rel = relocations(d)
    layout = {}
    for sec, (off, size, idx) in wanted.items():
        if not seen[sec] and sec not in BSS and not rel.get(idx):
            layout[sec] = None
            continue
        if len(seen[sec]) != 1:
            return None, f"{sec} at {len(seen[sec])} places"
        addr = next(iter(seen[sec]))
        if sec not in BSS:
            mine = bytearray(d[off:off + size])
            theirs = bytearray(original[addr + delta:addr + delta + size])
            for r_off, rtype, _ in rel.get(idx, []):
                mask = psyq_match.MASKS.get(rtype, 0xFFFFFFFF)
                for i in range(4):
                    if (mask >> (8 * i)) & 0xFF:
                        mine[r_off + i] = theirs[r_off + i] = 0
            if mine != theirs:
                return None, f"{sec} differs"
        layout[sec] = addr
    return layout, None


def symtab(d):
    """[(name, value, size, shndx, bind, entry offset, type)] of an ELF
    object's symbols."""
    shoff, = struct.unpack_from("<I", d, 0x20)
    es, n, _ = struct.unpack_from("<HHH", d, 0x2E)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * es) for i in range(n)]
    out = []
    for s in secs:
        if s[1] == 2:
            strt = secs[s[6]]
            for off in range(s[4], s[4] + s[5], 16):
                nm, val, size, info, other, shndx = struct.unpack_from("<IIIBBH", d, off)
                name = d[strt[4] + nm:d.index(b"\0", strt[4] + nm)].decode()
                out.append((name, val, size, shndx, info >> 4, off, info & 0xF))
    return out


def symbol_offsets(obj):
    """{section: [offset]} of the symbols an object defines in each section."""
    d, sections, _, _ = elf(obj)
    by_index = {idx: name for name, (_, _, idx) in sections.items()}
    out = defaultdict(list)
    for name, val, size, shndx, *_ in symtab(d):
        if shndx in by_index and name and name != by_index[shndx]:
            out[by_index[shndx]].append(val)
    return out


def link_copy(obj, out, text_size=None):
    """Write the copy of an object that this build links to out, and return
    it: its sections 4-byte aligned (psyq-obj-parser makes them 8; the
    linker script's SUBALIGN(4) doesn't override that in every version of
    ld). And psyq-obj-parser puts an object's common symbols (PsyQ's XBSS,
    which psylink allocates itself, apart from the object) in its .bss as
    weak ones: where that's all its .bss has, they're undefined in the
    copy and the .bss is empty, so they're linked where the original has
    them. With text_size, its .text is cut to that (its code without the
    nop that pads it to 8 bytes, which the original lacks)."""
    d, sections, _, _ = elf(obj)
    b = bytearray(d)
    shoff, = struct.unpack_from("<I", d, 0x20)
    es, n, _ = struct.unpack_from("<HHH", d, 0x2E)
    if text_size is not None:
        struct.pack_into("<I", b, shoff + sections[".text"][2] * es + 20, text_size)
    # Sections 4-byte aligned, as the asm's (the executables have them so)
    for i in range(n):
        if struct.unpack_from("<I", d, shoff + i * es + 32)[0] > 4:
            struct.pack_into("<I", b, shoff + i * es + 32, 4)
    bss = sections.get(".bss", (0, 0, None))[2]
    syms = symtab(d)
    mine = [e for e in syms if e[3] == bss and e[0] and e[0] != ".bss"]
    section_sym = {i for i, e in enumerate(syms) if e[3] == bss and e not in mine}
    if (bss is not None and mine and all(e[4] == 2 for e in mine)
            and not any(si in section_sym for rel in relocations(d).values() for _, _, si in rel)):
        for name, val, size, shndx, bind, off, typ in mine:
            struct.pack_into("<IIBBH", b, off + 4, 0, 0, (1 << 4) | typ, 0, 0)
        struct.pack_into("<I", b, shoff + bss * es + 20, 0)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(bytes(b))
    return out


def code_copy(obj, base, original, delta, gp, out, lo=0, hi=None):
    """Write a copy of an object with only its code, [lo, hi) of its .text
    (all of it by default), to out: for an object whose code is found at
    base but not its data, as the original has it (its data laid out
    otherwise, or mixed with other modules'), or for some of its functions.
    Its data stays in the disassembly, and what its code refers to there
    (its own data, its functions outside [lo, hi)) is referred to by
    address: by the symbol's name if it's a global one, else by
    __sdk_<address>, at the addresses the original's instructions have.
    The copy's relocations are applied to its bytes as ld does and
    checked against the original, every word.

    Returns ({name: address} of those symbols, None) or (None, why)."""
    d = obj.read_bytes()
    shoff, = struct.unpack_from("<I", d, 0x20)
    es, n, si_ = struct.unpack_from("<HHH", d, 0x2E)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * es) for i in range(n)]
    st = secs[si_]
    sname = lambda off: d[st[4] + off:d.index(b"\0", st[4] + off)].decode()
    tidx = next(i for i, s in enumerate(secs) if sname(s[0]) == ".text")
    toff, tsize = secs[tidx][4], secs[tidx][5]
    hi = tsize if hi is None else hi
    text = d[toff + lo:toff + hi]
    syms = symtab(d)  # (name, value, size, shndx, bind, entry offset, type)
    relocs = relocations(d).get(tidx, [])  # in their order, which ld pairs HI16s by
    word = lambda buf, off: struct.unpack_from("<I", buf, off)[0]
    orig = lambda off: word(original, base + off + delta)  # off in the object's .text

    def keep(e):  # a symbol the copy defines: a .text one within [lo, hi)
        return e[3] == tidx and e[6] != 3 and e[0] and lo <= e[1] < hi

    # The address each relocation's symbol has in the original, from the
    # instructions there (as text_references reads them).
    target = {}
    rel = [r for r in relocs if lo <= r[0] < hi]
    for i, (r_off, rtype, si) in enumerate(rel):
        ow, gw = word(d, toff + r_off), orig(r_off)
        if rtype == 4:
            target[i] = ((((base + r_off) & 0xF0000000) | ((gw & 0x3FFFFFF) << 2))
                         - ((ow & 0x3FFFFFF) << 2)) & 0xFFFFFFFF
        elif rtype == 2:
            target[i] = (gw - ow) & 0xFFFFFFFF
        elif rtype == 7:
            if gp is None:
                return None, "no _gp"
            target[i] = (gp + sext16(gw & 0xFFFF) - sext16(ow & 0xFFFF)) & 0xFFFFFFFF
        elif rtype in (5, 6):
            # A HI16 with the next LO16 of its symbol (as ld pairs them), a
            # LO16 with the HI16 before it.
            if rtype == 5:
                j = next((j for j in range(i + 1, len(rel)) if rel[j][1] == 6
                          and rel[j][2] == si), None)
                h, l_ = i, j
            else:
                h = next((j for j in range(i - 1, -1, -1) if rel[j][1] == 5
                          and rel[j][2] == si), None)
                l_ = i
            if h is None or l_ is None:
                return None, f"an unpaired HI16/LO16 at {r_off:#x}"
            oh, gh = word(d, toff + rel[h][0]), orig(rel[h][0])
            ol, gl = word(d, toff + rel[l_][0]), orig(rel[l_][0])
            got = ((gh & 0xFFFF) << 16) + sext16(gl & 0xFFFF)
            add = ((oh & 0xFFFF) << 16) + sext16(ol & 0xFFFF)
            target[i] = (got - add) & 0xFFFFFFFF
        else:
            return None, f"relocation type {rtype}"

    # The copy's symbols: null, the kept locals, then the globals (kept,
    # undefined ones referred to, and the ones by address).
    new_syms = [("", 0, 0, 0, 0)]  # (name, value, size, info, shndx)
    index = {}  # old symbol index -> new
    for k, e in enumerate(syms):
        if keep(e) and e[4] == 0:
            index[k] = len(new_syms)
            new_syms.append((e[0], e[1] - lo, e[2], e[6], 2))
    first_global = len(new_syms)
    for k, e in enumerate(syms):
        if keep(e) and e[4] != 0:
            index[k] = len(new_syms)
            new_syms.append((e[0], e[1] - lo, e[2], (e[4] << 4) | e[6], 2))
    values = {}
    by_name = {}
    new_rel = []
    for i, (r_off, rtype, si) in enumerate(rel):
        e = syms[si]
        if si in index:
            ns = index[si]
        else:
            if e[3] == 0 and e[0]:  # undefined: an external, as it is
                name = e[0]
            elif e[4] != 0 and e[0] and e[6] != 3:  # a global of the object's
                name = e[0]
                values.setdefault(name, set()).add(target[i])
            else:  # a local or a section: by address
                name = f"__sdk_{target[i]:08X}"
                values.setdefault(name, set()).add(target[i])
            if name not in by_name:
                by_name[name] = len(new_syms)
                new_syms.append((name, 0, 0, 1 << 4, 0))
            ns = by_name[name]
        new_rel.append((r_off - lo, rtype, ns))
    for name, v in values.items():
        if len(v) != 1:
            return None, f"{name} at {len(v)} places"
    values = {k: v.pop() for k, v in values.items()}

    # What ld makes of it, against the original.
    sym_val = {i: (base + lo + v if sh == 2 else values.get(nm)) for i, (nm, v, _, _, sh)
               in enumerate(new_syms)}
    out_text = bytearray(text)
    for i, (r_off, rtype, ns) in enumerate(new_rel):
        s = sym_val[ns]
        if s is None:  # an external: what the original has there
            struct.pack_into("<I", out_text, r_off, orig(r_off + lo))
            continue
        w = word(text, r_off)
        p = base + lo + r_off
        if rtype == 4:
            v = (w & ~0x3FFFFFF) | ((((w & 0x3FFFFFF) << 2 | (p & 0xF0000000)) + s) >> 2
                                    & 0x3FFFFFF)
        elif rtype == 2:
            v = (w + s) & 0xFFFFFFFF
        elif rtype == 7:
            v = (w & ~0xFFFF) | ((s + sext16(w & 0xFFFF) - gp) & 0xFFFF)
        elif rtype == 6:
            v = (w & ~0xFFFF) | ((s + sext16(w & 0xFFFF)) & 0xFFFF)
        else:  # HI16 with its LO16: the next one of the same symbol
            j = next((j for j in range(i + 1, len(new_rel)) if new_rel[j][1] == 6
                      and new_rel[j][2] == ns), None)
            if j is None:
                return None, f"a HI16 at {r_off + lo:#x} without its LO16"
            ahl = ((w & 0xFFFF) << 16) + sext16(word(text, new_rel[j][0]) & 0xFFFF)
            v = (w & ~0xFFFF) | (((s + ahl + 0x8000) >> 16) & 0xFFFF)
        struct.pack_into("<I", out_text, r_off, v & 0xFFFFFFFF)
    for off in range(0, len(text), 4):
        if word(out_text, off) != orig(off + lo):
            return None, f"word {off + lo:#x} differs"

    # The ELF: null, .shstrtab, .text, .strtab, .symtab, .rel.text
    shstr = b"\0.shstrtab\0.text\0.strtab\0.symtab\0.rel.text\0"
    strtab, name_off = bytearray(b"\0"), {}
    for nm, *_ in new_syms:
        if nm and nm not in name_off:
            name_off[nm] = len(strtab)
            strtab += nm.encode() + b"\0"
    symtab_b = b"".join(struct.pack("<IIIBBH", name_off.get(nm, 0), v, sz, info, 0, sh)
                        for nm, v, sz, info, sh in new_syms)
    rel_b = b"".join(struct.pack("<II", o, (s << 8) | t) for o, t, s in new_rel)
    body = bytearray(52)
    parts = {}
    for key, blob, align in (("shstr", shstr, 1), ("text", text, 4), ("str", bytes(strtab), 1),
                             ("sym", symtab_b, 4), ("rel", rel_b, 4)):
        body += bytes(-len(body) % align)
        parts[key] = (len(body), len(blob))
        body += blob
    body += bytes(-len(body) % 4)
    sh_at = len(body)
    flags, = struct.unpack_from("<I", d, 0x24)
    struct.pack_into("<16sHHIIIIIHHHHHH", body, 0, d[:16], 1, 8, 1, 0, 0, sh_at, flags,
                     52, 0, 0, 40, 6, 1)
    sh = lambda name, typ, fl, part, link=0, info=0, align=1, ent=0: struct.pack(
        "<IIIIIIIIII", shstr.index(name.encode() + b"\0"), typ, fl, 0, *parts[part], link,
        info, align, ent)
    body += bytes(40)
    body += sh(".shstrtab", 3, 0, "shstr")
    body += sh(".text", 1, 6, "text", align=4)
    body += sh(".strtab", 3, 0, "str")
    body += sh(".symtab", 2, 0, "sym", link=3, info=first_global, align=4, ent=16)
    body += sh(".rel.text", 9, 0, "rel", link=4, info=2, align=4, ent=8)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(bytes(body))
    return values, None


class AsmData:
    """A file of splat's data disassembly (or the part of a .s file in one
    section) as items: one addressed line each, with the label lines before
    it and the lines after it that go with it."""

    def __init__(self, path, section=None, end=None):
        self.path = path
        self.head, self.items = [], []
        pending = []
        cur = None
        for line in path.read_text().splitlines():
            if section:
                if line.startswith(".section"):
                    cur = line.split()[1].rstrip(",")
                    continue
                if cur != section:
                    continue
            m = ITEM_RE.match(line)
            if m:
                self.items.append({"addr": int(m.group(1), 16), "dir": m.group(2),
                                   "arg": m.group(3), "lines": pending + [line]})
                pending = []
            elif LEAD_RE.match(line) or (pending and not line.strip().startswith("enddlabel")):
                pending.append(line)
            elif self.items:
                self.items[-1]["lines"].append(line)
            else:
                self.head.append(line)
        if section:
            self.head = ['.include "macro.inc"', f".section {section}"] + self.head
        if self.items:
            self.items[-1]["lines"] += pending
        for a, b in zip(self.items, self.items[1:]):
            a["end"] = b["addr"]
        if self.items:
            last = self.items[-1]
            last["end"] = end if end is not None else last["addr"] + item_size(last)
        for it in self.items:
            it["labels"] = [m.group(2) for m in map(LEAD_RE.match, it["lines"])
                            if m and m.group(1) == "dlabel"]
        self.lo = self.items[0]["addr"] if self.items else 0
        self.hi = self.items[-1]["end"] if self.items else 0

    def cut_ok(self, addr):
        """Whether the data can be cut at addr: an item starts there, or it's
        inside a .space."""
        if addr == self.hi:
            return True
        for it in self.items:
            if it["addr"] == addr:
                return True
            if it["addr"] < addr < it["end"]:
                return it["dir"] == "space"
        return False

    def inside(self, lo, hi):
        return [it for it in self.items if lo <= it["addr"] < hi]

    def overlaps(self, lo, hi):
        return bool(self.items) and self.lo < hi and lo < self.hi


def item_size(it):
    n = len(it["arg"].split(",")) if it["arg"] else 0
    size = {"word": 4, "short": 2, "half": 2, "byte": 1}.get(it["dir"])
    if size:
        return n * size
    if it["dir"] == "space":
        return int(it["arg"], 0)
    if it["dir"] in ("asciz", "ascii"):  # its bytes, padding included, in the comment after it
        for ln in it["lines"]:
            m = HEX_RE.match(ln)
            if m:
                return len(m.group(1)) // 2
    return 0  # unknown (a string at the very end): nothing can be cut there


def split_space(it, addr):
    """An item of .space cut in two at addr."""
    first = dict(it, end=addr, lines=[ln.replace(it["arg"], f"0x{addr - it['addr']:X}")
                                      if ITEM_RE.match(ln) else ln for ln in it["lines"]
                                      if not ln.strip().startswith("enddlabel")])
    second = dict(it, addr=addr, labels=[],
                  lines=[f"    /* {addr:08X} */ .space 0x{it['end'] - addr:X}"])
    return first, second


def carve(asm, cuts):
    """[('asm', [items]) or ('obj', linker line)]: the data with each cut
    (lo, hi, linker line) replaced by the line."""
    items = list(asm.items)
    for lo, hi, _ in cuts:
        for a in (lo, hi):
            for i, it in enumerate(items):
                if it["addr"] < a < it["end"]:
                    items[i:i + 1] = split_space(it, a)
                    break
    out, cur = [], []
    for it in items:
        cut = next((c for c in cuts if c[0] <= it["addr"] < c[1]), None)
        if cut is None:
            cur.append(it)
            continue
        if cur:
            out.append(("asm", cur))
            cur = []
        if not out or out[-1] != ("obj", cut[2]):
            out.append(("obj", cut[2]))
    if cur:
        out.append(("asm", cur))
    return out


def write_piece(asm, items, w):
    """Write the items of a data file as an assembly file of their own."""
    defined = {n for it in items for n in it["labels"]}
    body = [ln for it in items for ln in it["lines"]
            if not (ln.strip().startswith("enddlabel") and ln.split()[1] not in defined)]
    w.parent.mkdir(parents=True, exist_ok=True)
    w.write_text("\n".join(asm.head + body) + "\n")


def text_only(path, w):
    """Write a function's .s file without its read-only data."""
    out, cur = [], None
    for line in path.read_text().splitlines():
        if line.startswith(".section"):
            cur = line.split()[1].rstrip(",")
        if cur != ".rodata":
            out.append(line)
    w.parent.mkdir(parents=True, exist_ok=True)
    w.write_text('.include "macro.inc"\n.set noat\n.set noreorder\n.text\n.align 2\n'
                 + "\n".join(out) + "\n")


def chunk_entries(target, chunk):
    """[(kind, folder, name)] of a lib chunk's source, in order. A PsyQ
    module written in C that the chunk includes (paths.module_includes) is
    ("C", its object, its path)."""
    path = paths.chunk_source(target, chunk)
    src = path.read_text()
    out = [(m.start(), (m.group(1), m.group(2), m.group(3))) for m in ASM_RE.finditer(src)]
    for m, mod in paths.module_includes(path):
        obj = f"build/{target}/{mod.relative_to(ROOT).with_suffix('.o').as_posix()}"
        out.append((m.start(), ("C", obj, mod)))
    return [e for _, e in sorted(out, key=lambda x: x[0])]


def module_start(target, obj):
    """(address, size) of a module's .text in the normal build: where its
    first global symbol in .text is in build/<target>.elf, less its offset
    (an assembly module can start with words before it: a version stamp).
    A module whose functions are all static (libpad's PADIF) is found by
    one of them, whose name no other symbol of the executable has. A module
    with only data (libspu's S_M, ZEROBUF, libgte's CSTBL) has none: (None, 0)."""
    d = (ROOT / obj).read_bytes()
    _, sections, _, _ = elf(ROOT / obj)
    toff, tsize, tidx = sections[".text"]
    if tsize == 0:
        return None, 0
    exe = symtab((ROOT / "build" / f"{target}.elf").read_bytes())
    syms = sorted((v, n) for n, v, sz, sh, bind, _, typ in symtab(d) if sh == tidx and bind == 1)
    addrs = {n: v for n, v, sz, sh, bind, _, typ in exe if bind == 1}
    if not syms:
        count = defaultdict(int)
        for n, *_ in exe:
            count[n] += 1
        syms = sorted((v, n) for n, v, sz, sh, bind, _, typ in symtab(d)
                      if sh == tidx and bind == 0 and typ == 2 and count[n] == 1)
        addrs = {n: v for n, v, sz, sh, bind, _, typ in exe if typ == 2 and count[n] == 1}
    if not syms:
        sys.exit(f"{obj}: no global symbol in its .text")
    v, n = syms[0]
    return addrs[n] - v, tsize


def func_addr(path):
    """Address of the first instruction of a function's .s file, or of the
    words splat takes for data in the code (a module's version stamp, as
    libgte's MSC00 starts with)."""
    text = path.read_text()
    m = re.search(r"^glabel \S+\n\s*/\* [0-9A-F]+ ([0-9A-F]{8}) ", text, re.M)
    if not m and ".section" not in text:
        m = next(filter(None, map(ITEM_RE.match, text.splitlines())), None)
    return int(m.group(1), 16) if m else None


def code_labels(path):
    """{name: address} of the labels inside a function's .s file (the
    branch targets, .L<address>, and alabel/jlabel ones), at the
    instruction after each."""
    out, pending, text = {}, [], True
    for line in path.read_text().splitlines():
        if line.startswith(".section"):
            text = ".text" in line
        if not text:
            continue
        m = re.match(r"\s*(\.L[0-9A-F]{8}):\s*$", line) or re.match(
            r"\s*(?:alabel|jlabel)\s+([\w.$]+)", line)
        if m:
            pending.append(m.group(1))
            continue
        m = re.match(r"\s*/\* [0-9A-F]+ ([0-9A-F]{8}) ", line)
        if m and pending:
            out.update((n, int(m.group(1), 16)) for n in pending)
            pending = []
    return out


SECTIONS = (".text", ".rodata", ".data", ".sdata", ".sbss", ".bss")


def script_of(target):
    """The lines splat's linker script would have for the Makefile's
    objects: each in .text and .rodata and in the data sections it has
    (an empty one would tie its order to the others' for nothing: the game's
    per-file data is .sdata, after the libraries' .data), but the data
    disassembly (asm/<target>/data/<name>.<section>.o) in its own."""
    objects = paths.link_objects(target)
    lines = []
    for sec in SECTIONS:
        for o in objects:
            own = re.search(r"/asm/[^/]+/data/.*(\.\w+)\.o$", o)
            if own:
                keep = own.group(1) == sec
            else:
                keep = sec in (".text", ".rodata") or elf(ROOT / o)[1].get(sec, (0, 0))[1] > 0
            if keep:
                lines.append(f"        {o}({sec});")
    return "\n".join(lines) + "\n"


def command_line(script):
    """The objects of a script of `object(section);` lines in one order that
    puts each section's in the script's order, as ld's own script lays them
    out from the command line (.rdata is renamed .rodata, tools/sdk_build.sh)."""
    seqs = defaultdict(list)
    for o, sec in re.findall(r"^\s*(\S+\.o)\((\.\w+)\);", script, re.M):
        sec = ".rodata" if sec == ".rdata" else sec
        if o not in seqs[sec]:
            seqs[sec].append(o)
    after = defaultdict(set)  # object: the objects that have to come before it
    first = []
    for sec in SECTIONS:
        for a, b in zip(seqs[sec], seqs[sec][1:]):
            after[b].add(a)
        first += [o for o in seqs[sec] if o not in first]
    order, done = [], set()
    while len(order) < len(first):
        o = next((o for o in first if o not in done and after[o] <= done), None)
        if o is None:
            sys.exit("no command-line order puts every section's objects in order")
        order.append(o)
        done.add(o)
    return order


def references(target, names):
    """{name: {(file, item address or None)}}: where the names are used, but
    as a label's own definition, a source's INCLUDE_ASM or INCLUDE_RODATA,
    or a data word with an odd address in it (a number, not a pointer)."""
    out = defaultdict(set)
    if not names:
        return out
    pat = re.compile(r"\b(" + "|".join(map(re.escape, sorted(names))) + r")\b")
    files = list((ROOT / "asm" / target).rglob("*.s"))
    for d in paths.SOURCE_DIRS:
        files += [p for p in (ROOT / d).rglob("*") if p.suffix in (".c", ".cpp", ".h", ".hpp")]
    for f in files:
        text = f.read_text(errors="replace")
        if not pat.search(text):
            continue
        addr = None
        for line in text.splitlines():
            m = ITEM_RE.match(line)
            if m:
                addr = int(m.group(1), 16)
            elif line.startswith(".section") and ".text" in line:
                addr = None  # code: its references aren't data's
            if LEAD_RE.match(line) or re.match(r"\s*(enddlabel|INCLUDE_)", line):
                continue
            for n in pat.findall(line):
                if m and m.group(2) == "word" and re.fullmatch(r"D_[0-9A-F]{7}[13579BDF]", n):
                    continue
                out[n].add((f, addr))
    return out


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    target, match_json, outdir = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
    path, delta, lo, hi = psyq_match.TARGETS[target]
    original = psyq_match.image(target, path)
    gp = None  # $gp-relative references in an SDK object: none has any (-G0)
    found = json.loads(match_json.read_text())[target]
    psyq = ROOT / "tools" / "psyq" / "elf"

    ld = script_of(target)
    chunks = sorted(set(re.findall(rf"build/{target}/\S*/(lib_\d+)\.o\(\.text\)", ld)))
    wrap = outdir / "wrap"
    entries = {c: chunk_entries(target, c) for c in chunks}
    fpath = {n: ROOT / f / f"{n}.s" for c in chunks for k, f, n in entries[c] if k != "C"}
    faddr = {n: func_addr(fpath[n]) for c in chunks for k, f, n in entries[c] if k == "ASM"}
    # The C modules: {object: (address, size)}
    modules = {f: module_start(target, f) for c in chunks for k, f, n in entries[c] if k == "C"}
    # Every function start, over all lib chunks (an object can straddle two).
    starts = set(faddr.values()) | {a for a, _ in modules.values()}
    starts.discard(None)
    # The data disassembly, by linker script line.
    data_lines = re.findall(rf"^\s*(build/{target}/(asm/{target}/data/\S+)\.o\((\.\w+)\);)$",
                            ld, re.M)
    data_files = {line: AsmData(ROOT / f"{src}.s") for line, src, _ in data_lines}
    # The lib chunks' read-only data, in link order: each function's (splat
    # puts it with the function that uses it first) and each INCLUDE_RODATA's.
    ro = [(n, AsmData(fpath[n], ".rodata")) for c in chunks for k, f, n in entries[c] if k != "C"]
    ro = [(n, a) for n, a in ro if a.items]
    # Those a C module's read-only data comes after: they end with their own
    # last item.
    has_ro, before_c, last = {n for n, _ in ro}, set(), None
    for c in chunks:
        for k, f, n in entries[c]:
            if k != "C":
                last = n if n in has_ro else last
            elif last and elf(ROOT / f)[1].get(".rodata", (0, 0))[1] > 0:
                before_c.add(last)
                last = None
    after = [f.lo for f in data_files.values() if ro and f.lo >= ro[-1][1].lo]
    for i, (n, a) in enumerate(ro):  # each ends where the next starts
        end = ro[i + 1][1].lo if i + 1 < len(ro) else min(after, default=a.hi)
        if n in before_c and item_size(a.items[-1]):
            end = a.items[-1]["addr"] + item_size(a.items[-1])
        ro[i] = (n, AsmData(a.path, ".rodata", end))
    rodata = dict(ro)

    # Code that's C (a module the chunk includes) is linked from its own
    # object: an SDK object or run found for the same code isn't used.
    def in_c(o):
        return any(ma < o["address"] + o["size"] and o["address"] < ma + ms
                   for ma, ms in modules.values() if ma is not None)

    # The objects that replace whole functions: they have to end where one starts.
    sdk, rejected = {}, {}
    for o in found:
        a = o["address"]
        if in_c(o):
            continue
        if "slice" in o or a not in starts or not (a + o["size"] in starts
                                                  or a + o["size"] == hi):
            continue
        # The releases whose .text is this one's can differ in their data
        # (their version stamps): each that has the original's.
        alts, why = [], None
        for v in o["versions"]:
            obj = psyq / v / o["lib"] / f"{o['module']}.o"
            obj = link_copy(obj, outdir / "sdk" / v / o["lib"] / f"{o['module']}.o", o["size"])
            layout, why_ = data_layout(obj, a, original, delta, gp)
            if layout is None:
                why = why or why_
            else:
                alts.append((obj, layout))
        if not alts:
            rejected[f"{o['lib']}/{o['module']}"] = why
            continue
        funcs = {n for n, fa in faddr.items() if fa is not None and a <= fa < a + o["size"]}
        sdk[a] = dict(o, path=alts[0][0], layout=alts[0][1], alts=alts, funcs=funcs)

    # Data nothing refers to (a module's own copy of a table it doesn't
    # use): where its bytes are, after the data of the objects linked before
    # it and before that of the ones after it, in link order.
    def span(o, sec):
        return o["layout"][sec], o["layout"][sec] + elf(o["path"])[1][sec][1]

    def look_for(a, obj, sec):
        d, sections, _, _ = elf(obj)
        off, size, _ = sections[sec]
        blob = d[off:off + size]
        near = [b for b in order if b in sdk and sdk[b]["layout"].get(sec)]
        lo_b = max((span(sdk[b], sec)[1] for b in near if b < a), default=0)
        hi_b = min((span(sdk[b], sec)[0] for b in near if b > a), default=1 << 32)
        spots = []
        for ln, f in data_files.items():
            if not ln.endswith("(.data);"):
                continue
            buf = original[f.lo + delta:f.hi + delta]
            at = buf.find(blob)
            while at >= 0:
                if at % 4 == 0 and lo_b <= f.lo + at and f.lo + at + size <= hi_b:
                    spots.append(f.lo + at)
                at = buf.find(blob, at + 1)
        return min(spots, default=None)

    order = sorted(sdk)
    for a in order:
        o = sdk[a]
        missing = [s for s, v in o["layout"].items() if v is None]
        for obj, layout in o["alts"] if missing else ():
            layout = dict(layout)
            for sec in missing:
                layout[sec] = look_for(a, obj, sec)
            if None not in layout.values():
                o["path"], o["layout"] = obj, layout
                break
        else:
            if missing:
                rejected[f"{o['lib']}/{o['module']}"] = f"{missing[0]} isn't found"
                del sdk[a]

    def rel(p):
        return p.relative_to(ROOT) if p.is_relative_to(ROOT) else p

    # Where each object's data goes: (file, lo, hi, linker line, section)
    # cut out of the data disassembly or the functions' read-only data.
    def place(o):
        cuts = []
        for sec, addr in o["layout"].items():
            size = elf(o["path"])[1][sec][1]
            end = addr + size
            repl = f"        {rel(o['path'])}({sec});"
            if sec in RODATA:
                files = [(n, a) for n, a in ro if a.overlaps(addr, end)]
                if not files:
                    return None, f"{sec} at {addr:08X} isn't in the read-only data"
                if not (files[0][1].cut_ok(addr) and files[-1][1].cut_ok(end)):
                    return None, f"{sec} at {addr:08X} can't be cut out"
                if files[0][1].lo > addr or files[-1][1].hi < end:
                    return None, f"{sec} at {addr:08X} isn't all in the read-only data"
                cuts += [(n, addr, end, repl, sec) for n, _ in files]
                continue
            kind = ".bss" if sec in BSS else ".data"
            line = next((ln for ln, f in data_files.items()
                         if ln.endswith(f"({kind});") and f.lo <= addr and end <= f.hi), None)
            if line is None:
                return None, f"{sec} at {addr:08X} isn't in the data disassembly"
            f = data_files[line]
            if not (f.cut_ok(addr) and f.cut_ok(end)):
                return None, f"{sec} at {addr:08X} can't be cut out"
            cuts.append((line, addr, end, repl, sec))
        # Read-only data of its functions that isn't its own stays, cut
        # around its: but it can't have none and its functions some.
        if not any(s in o["layout"] for s in RODATA) and any(n in rodata for n in o["funcs"]):
            return None, "its functions have read-only data it hasn't"
        return cuts, None

    placed = {}
    for a, o in list(sdk.items()):
        p, why = place(o)
        if p is None:
            rejected[f"{o['lib']}/{o['module']}"] = why
            del sdk[a]
        else:
            placed[a] = p

    def asm_of(key):
        return data_files[key] if key in data_files else rodata[key]

    # Nothing else may refer into what's cut: each label there is at or in
    # one of the object's symbols, or only its own code and data use it.
    labels = {}  # name: (object, offset in its section, section, address)
    for a, cuts in placed.items():
        for key, clo, chi, _, sec in cuts:
            for it in asm_of(key).inside(clo, chi):
                for n in it["labels"]:
                    labels[n] = (a, it["addr"] - clo, sec, it["addr"])
    refs = references(target, set(labels))
    bad = set()
    offsets = {a: symbol_offsets(sdk[a]["path"]) for a in placed}
    for n, (a, off, sec, _) in labels.items():
        # At or after one of its symbols: in it (a field), or the padding
        # after the last, which is the object's too (its bytes are equal).
        if any(v <= off for v in offsets[a][sec]):
            continue
        own = {fpath[f] for f in sdk[a]["funcs"]}
        ranges_ = [(c[1], c[2]) for c in placed[a]]
        for f, at in refs[n]:
            if f in own or (at is not None and any(x <= at < y for x, y in ranges_)):
                continue
            bad.add(a)
            rejected[f"{sdk[a]['lib']}/{sdk[a]['module']}"] = f"{n} is used in {f.name}"
    for a in bad:
        del sdk[a], placed[a]
    labels = {n: v for n, v in labels.items() if v[0] not in bad}

    # The others, and the runs of functions of objects not found whole
    # (psyq_match.function_matches; they have to start and end where asm
    # functions do): their code alone (code_copy), their data staying in
    # the disassembly.
    code_syms = {}
    whole, runs = {}, 0
    for o in found:
        a, key = o["address"], f"{o['lib']}/{o['module']}"
        lo_, hi_ = o.get("slice", (0, o["size"]))
        if in_c(o):
            continue
        if "slice" in o:
            key += f"+{lo_:X}"
            if a not in starts or not (a + o["size"] in starts or a + o["size"] == hi):
                rejected[key] = "not at a function's boundaries"
                continue
            why_data = None
        elif a in sdk or key not in rejected:
            continue
        else:
            why_data = rejected.pop(key)
        for v in o["versions"]:
            obj = psyq / v / o["lib"] / f"{o['module']}.o"
            copy = outdir / "sdk" / v / o["lib"] / f"{o['module']}+{lo_:X}.code.o"
            vals, why = code_copy(obj, a - lo_, original, delta, gp, copy, lo_, hi_)
            if vals is not None:
                break
        if vals is None:
            rejected[key] = (f"{why_data}; " if why_data else "") + f"its code alone: {why}"
            continue
        if why_data:
            whole[key] = why_data
        else:
            runs += 1
        funcs = {n for n, fa in faddr.items() if fa is not None and a <= fa < a + o["size"]}
        sdk[a] = dict(o, path=copy, layout={}, alts=[], funcs=funcs)
        for name, val in vals.items():
            code_syms.setdefault(name, set()).add(val)
    print(f"{target}: not linked:", ", ".join(f"{k} ({v})" for k, v in sorted(rejected.items()))
          or "none")
    print(f"{target}: linked without their data:",
          ", ".join(f"{k} ({v})" for k, v in sorted(whole.items())) or "none")
    print(f"{target}: {runs} runs of functions of objects not found whole (build/sdk/match.txt)")

    ranges = sorted((a, a + o["size"], o) for a, o in sdk.items())

    def owner(addr):
        for lo_, hi_, o in ranges:
            if lo_ <= addr < hi_:
                return o
        return None

    cuts_by = defaultdict(list)
    for a, cuts in placed.items():
        for key, clo, chi, repl, _ in cuts:
            cuts_by[key].append((clo, chi, repl))
    objects = []  # (.s wrapper, object) to assemble
    emitted = set()

    def pieces(key, sec, name):
        """Linker lines of a file's data, cut around the objects' data."""
        f = asm_of(key)
        out = []
        for i, (kind, val) in enumerate(carve(f, cuts_by[key])):
            if kind == "obj":
                if val not in emitted:
                    emitted.add(val)
                    out.append(val)
                continue
            w = wrap / name.parent / f"{name.name}_{i}.s"
            o = f"{outdir}/obj/{name.parent}/{name.name}_{i}.o"
            write_piece(f, val, w)
            objects.append((w, o))
            out.append(f"        {o}({sec});")
        return out

    text_lines, rodata_lines, data_of = {}, {}, {}
    used, skipped = [], {}
    for chunk in chunks:
        text, ro_lines = [], []
        data_of[chunk] = {".data": [], ".sdata": [], ".sbss": [], ".bss": []}
        for kind, folder, name in entries[chunk]:
            w = wrap / chunk / f"{name}.s"
            o = f"{outdir}/obj/{chunk}/{name}.o"
            if kind == "C":
                # A module written here: its own object, as make built it
                # (it's what the chunk includes there).
                text.append(f"        {folder}(.text);")
                ro_lines.append(f"        {folder}(.rodata);")
                for sec in data_of[chunk]:  # the data it defines (the pad layer's, the heap's, SNMAIN's .sbss, libsn _NEW_HAN's .sdata)
                    if elf(ROOT / folder)[1].get(sec, (0, 0))[1] > 0:
                        data_of[chunk][sec].append(f"        {folder}({sec});")
                continue
            if kind == "RODATA":
                if name in cuts_by:
                    ro_lines += pieces(name, ".rodata", Path(chunk) / name)
                    continue
                w.parent.mkdir(parents=True, exist_ok=True)
                w.write_text(f'.include "macro.inc"\n.section .rodata\n.include "{folder}/{name}.s"\n')
                objects.append((w, o))
                ro_lines.append(f"        {o}(.rodata);")
                continue
            addr = faddr[name]
            sdk_obj = owner(addr) if addr is not None else None
            if sdk_obj:
                skipped[name] = addr
                if addr == sdk_obj["address"]:
                    text.append(f"        {rel(sdk_obj['path'])}(.text);")
                    used.append(sdk_obj)
                if name in rodata:  # what of its read-only data isn't the object's
                    ro_lines += pieces(name, ".rodata", Path(chunk) / f"{name}.rodata")
                continue
            if name in cuts_by:
                text_only(fpath[name], w)
                objects.append((w, o))
                text.append(f"        {o}(.text);")
                ro_lines += pieces(name, ".rodata", Path(chunk) / f"{name}.rodata")
                continue
            w.parent.mkdir(parents=True, exist_ok=True)
            w.write_text('.include "macro.inc"\n.set noat\n.set noreorder\n.text\n.align 2\n'
                         f'.include "{folder}/{name}.s"\n')
            objects.append((w, o))
            text.append(f"        {o}(.text);")
            ro_lines.append(f"        {o}(.rodata);")
        text_lines[chunk], rodata_lines[chunk] = text, ro_lines

    # Rewrite the linker script: each lib chunk's .text and .rodata become
    # its pieces, its .data and .bss its C modules' (the rest is the data
    # disassembly's).
    for chunk in chunks:
        base = paths.chunk_object(target, chunk)
        ld = ld.replace(f"        {base}(.text);", "\n".join(text_lines[chunk]))
        ld = ld.replace(f"        {base}(.rodata);", "\n".join(rodata_lines[chunk]))
        for sec, lines in data_of[chunk].items():
            ld = ld.replace(f"        {base}({sec});", "\n".join(lines))
        ld = re.sub(r"\n\s*\n", "\n", ld)
    # The data disassembly, cut around the objects' data.
    for line, src, sec in data_lines:
        if line in cuts_by:
            out = pieces(line, sec, Path("data") / Path(src).name)
            ld = ld.replace(line, "\n".join(out).lstrip())
    outdir.mkdir(parents=True, exist_ok=True)
    (outdir / f"{target}.ld").write_text(ld)
    (outdir / f"{target}.objects").write_text("".join(f"{o}\n" for o in command_line(ld)))

    # Symbols: the skipped functions' and cut labels' names at their
    # addresses (other code refers to them by those: the jump tables left
    # in the read-only data of an object linked without its data, its
    # functions' branch labels), and the SDK objects' external references.
    sdk_defined = set()
    for o in used:
        _, _, symbols, _ = elf(o["path"])
        sdk_defined |= {n for n, v, shndx, bind in symbols if shndx and bind == 1}
    cut_labels = {n: v[3] for n, v in labels.items() if v[0] in sdk}
    branch_labels = {n: a for f in skipped for n, a in code_labels(fpath[f]).items()}
    syms, problems = {}, []
    for name, addr in (list(skipped.items()) + list(cut_labels.items())
                       + list(branch_labels.items())):
        if name not in sdk_defined:
            syms.setdefault(name, set()).add(addr)
    for o in used:
        for name, vals in resolve_externals(o["path"], o["address"], original, delta, gp,
                                            o["layout"]).items():
            if name not in sdk_defined:
                syms.setdefault(name, set()).update(vals)
    for name, vals in code_syms.items():
        if name not in sdk_defined:
            syms.setdefault(name, set()).update(vals)
    lines = []
    for name in sorted(syms):
        vals = syms[name]
        if len(vals) != 1:
            problems.append(f"{name}: {', '.join(hex(v) for v in sorted(vals))}")
            continue
        lines.append(f"{name} = 0x{vals.pop():08X};")
    (outdir / f"{target}_syms.ld").write_text("\n".join(lines) + "\n")
    (outdir / "objects.txt").write_text("".join(f"{w} {o}\n" for w, o in objects))
    (outdir / "replaced.txt").write_text("".join(f"{n}\n" for n in sorted(skipped)))
    nbytes = sum(o["size"] for o in used)
    ndata = sum(1 for o in used if o["layout"])
    print(f"{target}: {len(used)} SDK objects ({nbytes:,} bytes, {ndata} with data) replace "
          f"{len(skipped)} asm functions; {len(objects)} asm pieces")
    for p in problems:
        print(f"  inconsistent address for {p}", file=sys.stderr)
    if problems:
        sys.exit(1)


if __name__ == "__main__":
    main()
