#!/usr/bin/env python3
"""Convert a PsyQ object (LNK) to ELF where psyq-obj-parser can't.

  tools/psyq_obj.py OBJ OUT.o

psyq-obj-parser (tools/fetch_psyq.sh) converts the libraries' objects, but
not the relocations whose expression is more than a symbol or a section
plus a constant: libsn's SNMAIN (__SN_ENTRY_POINT) loads the start and end
of the program's sections and their sizes ((.ctors end - .ctors start) /
4), which psylink computes over the whole program, and CACHE an address
combined by an operator it doesn't know (expression type 54). ELF can't
express those, and the linker needn't: each becomes an undefined symbol
named after the expression (__psyq_<expression>), which tools/psyq_link.py
gives the value the original executable's instructions have, like any
other symbol an SDK object refers to. The rest is converted as
psyq-obj-parser does: the sections, their relocations (the addend in the
instruction), the exported, imported and local symbols, and the
uninitialized ones in the .bss as weak symbols.

The format is psyq-obj-parser's (pcsx-redux, src/supportpsx/psyq-obj.cc).
"""
import re
import struct
import sys
from pathlib import Path

# Relocation types: PsyQ -> R_MIPS_*
RELOC = {16: 2, 74: 4, 82: 5, 84: 6, 100: 7, 30: 7}
OPS = {44: "plus", 46: "minus", 50: "div"}
BSS = (".bss", ".sbss")


class Reader:
    def __init__(self, data):
        self.d, self.p = data, 0

    def u(self, fmt):
        v = struct.unpack_from("<" + fmt, self.d, self.p)
        self.p += struct.calcsize("<" + fmt)
        return v[0] if len(v) == 1 else v

    def pstr(self):
        n = self.u("B")
        s = self.d[self.p:self.p + n].decode("latin-1")
        self.p += n
        return s


def expression(r):
    """A relocation's expression: (op, ...) as the file has it."""
    op = r.u("B")
    if op == 0:
        return ("value", r.u("I"))
    if op == 2:
        return ("symbol", r.u("H"))
    if op in (4, 12, 22):
        return ({4: "base", 12: "start", 22: "end"}[op], r.u("H"))
    if op >= 32:  # a binary operator: its right operand first
        right = expression(r)
        left = expression(r)
        return (op, left, right)
    raise ValueError(f"unknown expression type {op}")


def parse(data):
    if data[:4] != b"LNK\x02":
        raise ValueError("not a PsyQ object")
    r = Reader(data)
    r.p = 4
    sections = {}  # id -> {name, data, zeroes, pointer, relocs, align}
    order = []
    symbols = {}  # id -> (kind, name, section, offset, size)
    locals_ = []
    cur = None
    while True:
        op = r.u("B")
        if op == 0:
            break
        elif op == 2:  # bytes
            n = r.u("H")
            s = sections[cur]
            s["data"] += bytes(s["zeroes"])
            s["zeroes"] = 0
            s["pointer"] = len(s["data"])
            s["data"] += r.d[r.p:r.p + n]
            r.p += n
        elif op == 6:
            cur = r.u("H")
        elif op == 8:
            sections[cur]["zeroes"] += r.u("I")
        elif op == 10:
            typ, off = r.u("B"), r.u("H")
            s = sections[cur]
            s["relocs"].append((typ, off + s["pointer"], expression(r)))
        elif op == 12:
            sid, sec, off = r.u("H"), r.u("H"), r.u("I")
            symbols[sid] = ("export", r.pstr(), sec, off, 0)
        elif op == 14:
            sid = r.u("H")
            symbols[sid] = ("import", r.pstr(), 0, 0, 0)
        elif op == 16:
            sid, group, align = r.u("H"), r.u("H"), r.u("B")
            sections[sid] = {"name": r.pstr(), "data": b"", "zeroes": 0, "pointer": 0,
                             "relocs": [], "align": align}
            order.append(sid)
        elif op == 18:
            sec, off = r.u("H"), r.u("I")
            locals_.append((r.pstr(), sec, off))
        elif op == 28:
            r.u("H")
            r.pstr()
        elif op == 46:
            r.u("B")
        elif op == 48:  # uninitialized (XBSS)
            sid, sec, size = r.u("H"), r.u("H"), r.u("I")
            symbols[sid] = ("common", r.pstr(), sec, 0, size)
        elif op == 50:
            r.u("H")
        elif op == 52:
            r.u("HB")
        elif op == 54:
            r.u("HH")
        elif op == 56:
            r.u("HI")
        elif op == 58:
            r.u("HIH")
        elif op == 60:
            r.u("H")
        elif op == 74:
            r.u("HIHIHIHII")
            r.pstr()
        elif op == 76:
            r.u("HII")
        elif op in (78, 80):
            r.u("HII")
        elif op == 82:
            r.u("HIHHI")
            r.pstr()
        elif op == 84:
            r.u("HIHHI")
            dims = r.u("H")
            r.p += 2 * dims
            r.pstr()
            r.pstr()
        elif op == 86:
            r.u("HIHIHIHIIII")
            r.pstr()
        else:
            raise ValueError(f"unknown opcode {op} at {r.p - 1:#x}")
    return sections, order, symbols, locals_


def name_of(e, sections, symbols):
    """A name for an expression ELF can't express."""
    kind = e[0]
    if kind == "value":
        return f"{e[1]:X}"
    if kind == "symbol":
        return symbols[e[1]][1]
    if kind in ("base", "start", "end"):
        return f"{sections[e[1]]['name'].lstrip('.')}.{kind}"
    left = name_of(e[1], sections, symbols)
    right = name_of(e[2], sections, symbols)
    return f"{left}_{OPS.get(kind, f'op{kind}')}_{right}"


def simple(e, symbols):
    """(symbol or section ("symbol"/"base", id), addend) of an expression
    that is one plus or minus a constant, else None. A symbol the object
    defines is its section plus its offset (as psyq-obj-parser has it)."""
    if e[0] == "symbol" and symbols[e[1]][0] == "export":
        return ("base", symbols[e[1]][2]), symbols[e[1]][3]
    if e[0] in ("symbol", "base"):
        return e, 0
    if e[0] in (44, 46):
        for a, b in ((e[1], e[2]), (e[2], e[1])) if e[0] == 44 else ((e[1], e[2]),):
            if b[0] == "value":
                s = simple(a, symbols)
                if s:
                    v = b[1] if e[0] == 44 else -b[1]
                    return s[0], (s[1] + v) & 0xFFFFFFFF
    return None


def to_elf(data):
    sections, order, symbols, locals_ = parse(data)
    # The uninitialized symbols in their section, as psyq-obj-parser puts them
    for sid, (kind, name, sec, off, size) in symbols.items():
        if kind == "common":
            s = sections[sec]
            s.setdefault("uninit", len(s["data"]) + s["zeroes"])  # after its own
            align = min(s["align"], size) - 1
            s["uninit"] = (s["uninit"] + align) & ~align
            symbols[sid] = (kind, name, sec, s["uninit"], size)
            s["uninit"] += size
    secs = [sid for sid in order
            if sections[sid]["data"] or sections[sid]["zeroes"] or sections[sid].get("uninit")
            or sections[sid]["relocs"]]
    elf_index = {sid: 2 + i for i, sid in enumerate(secs)}  # 0 null, 1 .shstrtab

    # Symbols: null, sections, locals, then the globals
    syms = [("", 0, 0, 0, 0)]  # (name, value, size, info, shndx)
    sym_index = {}
    for sid in secs:
        sym_index[("base", sid)] = len(syms)
        syms.append((sections[sid]["name"], 0, 0, 3, elf_index[sid]))
    for name, sec, off in locals_:
        if sec in elf_index:
            syms.append((name, off, 0, 0, elf_index[sec]))
    first_global = len(syms)
    for sid, (kind, name, sec, off, size) in symbols.items():
        sym_index[("symbol", sid)] = len(syms)
        if kind == "import":
            syms.append((name, 0, 0, 1 << 4, 0))
        elif kind == "common":
            syms.append((name, off, size, (2 << 4) | 1, elf_index[sec]))
        else:
            func = sections[sec]["name"] == ".text"
            syms.append((name, off, 0, (1 << 4) | (2 if func else 0), elf_index[sec]))

    # Relocations, their addends in the code
    rels = {}
    for sid in secs:
        s = sections[sid]
        buf = bytearray(s["data"])
        out = []
        for typ, off, e in s["relocs"]:
            if typ not in RELOC:
                raise ValueError(f"relocation type {typ}")
            rtype = RELOC[typ]
            ref = simple(e, symbols)
            if ref:
                target, addend = ref
                si = sym_index[target]
            else:
                name = "__psyq_" + re.sub(r"[^\w.]", "_", name_of(e, sections, symbols))
                if ("name", name) not in sym_index:
                    sym_index[("name", name)] = len(syms)
                    syms.append((name, 0, 0, 1 << 4, 0))
                si, addend = sym_index[("name", name)], 0
            # The field is the addend (the object has its own value there)
            w, = struct.unpack_from("<I", buf, off)
            if rtype == 2:
                w = addend
            elif rtype == 4:
                w = (w & ~0x3FFFFFF) | ((addend >> 2) & 0x3FFFFFF)
            elif rtype == 5:
                w = (w & ~0xFFFF) | (((addend + 0x8000) >> 16) & 0xFFFF)
            else:
                w = (w & ~0xFFFF) | (addend & 0xFFFF)
            struct.pack_into("<I", buf, off, w)
            out.append((off, rtype, si))
        s["data"] = bytes(buf)
        if out:
            rels[sid] = out

    # The file
    names = [".shstrtab"] + [sections[sid]["name"] for sid in secs] + [".strtab", ".symtab"]
    names += [".rel" + sections[sid]["name"] for sid in rels]
    shstr = bytearray(b"\0")
    name_off = []
    for n in names:
        name_off.append(len(shstr))
        shstr += n.encode() + b"\0"
    strtab, str_off = bytearray(b"\0"), {}
    for n, *_ in syms:
        if n and n not in str_off:
            str_off[n] = len(strtab)
            strtab += n.encode() + b"\0"
    body = bytearray(52)
    headers = [bytes(40)]

    def add(blob, align):
        body.extend(bytes(-len(body) % align))
        at = len(body)
        body.extend(blob)
        return at

    def header(i, typ, flags, off, size, link=0, info=0, align=1, ent=0):
        headers.append(struct.pack("<IIIIIIIIII", name_off[i], typ, flags, 0, off, size, link,
                                   info, align, ent))

    header(0, 3, 0, add(bytes(shstr), 1), len(shstr))
    for i, sid in enumerate(secs, 1):
        s = sections[sid]
        size = max(len(s["data"]) + s["zeroes"], s.get("uninit", 0))
        flags = {".text": 6, ".rdata": 2}.get(s["name"], 3)
        if s["name"] in BSS and not s["data"]:
            header(i, 8, flags, len(body), size, align=4)
        else:
            header(i, 1, flags, add(s["data"] + bytes(size - len(s["data"])), 4), size,
                   align=4)
    n = 1 + len(secs)
    header(n, 3, 0, add(bytes(strtab), 1), len(strtab))
    symtab = b"".join(struct.pack("<IIIBBH", str_off.get(nm, 0), v, sz, info, 0, sh)
                      for nm, v, sz, info, sh in syms)
    header(n + 1, 2, 0, add(symtab, 4), len(symtab), link=n + 1, info=first_global, align=4,
           ent=16)
    for k, sid in enumerate(rels):
        blob = b"".join(struct.pack("<II", o, (si << 8) | t) for o, t, si in rels[sid])
        header(n + 2 + k, 9, 0, add(blob, 4), len(blob), link=n + 2, info=elf_index[sid],
               align=4, ent=8)
    body.extend(bytes(-len(body) % 4))
    shoff = len(body)
    body.extend(b"".join(headers))
    ident = b"\x7fELF\x01\x01\x01" + bytes(9)
    struct.pack_into("<16sHHIIIIIHHHHHH", body, 0, ident, 1, 8, 1, 0, 0, shoff, 0x1000,
                     52, 0, 0, 40, len(headers), 1)
    return bytes(body)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    Path(sys.argv[2]).write_bytes(to_elf(Path(sys.argv[1]).read_bytes()))


if __name__ == "__main__":
    main()
