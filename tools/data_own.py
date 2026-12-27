#!/usr/bin/env python3
"""Give a langimg chunk its own .data: the steps of docs/data_map.md, "Converting a chunk".

  tools/data_own.py segment CHUNK START END
        config/langimg.yaml: a `[offset, .data, CHUNK]` subsegment for the
        addresses START..END, cutting the disassembled block(s) around it (the
        rest of a block becomes `sdata_<address>`); a segment the chunk
        already has inside or next to the range is merged into it. The
        Makefile: -fwritable-strings in the chunk's _CFLAGS, --sdata-as-data in
        its _MASPSXFLAGS.
  tools/data_own.py literals SRC SYM...
        in SRC, each SYM (a string in splat's disassembly, asm/langimg/data/)
        replaced by its literal, and its extern declaration dropped. Check the
        diff: a cast or `&` in front of the symbol goes with it.
  tools/data_own.py dump START END
        a first draft of the C for the data at START..END from splat's
        disassembly: each string a named array, each table an int, short or
        byte array of its values (pointers by name), to retype by hand.

Then `make` (it re-runs splat for the new config) must print OK for both.
"""

import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
YAML = f'{ROOT}/config/langimg.yaml'
MAKEFILE = f'{ROOT}/Makefile'
# langimg's file offset of an address in .data: the segment's vram and rom (config/langimg.yaml)
V2R = lambda v: v - 0x800C46F0 + 0xB2F00
ENTRY = re.compile(r'(\s+)- \[0x([0-9A-F]+), (\.?\w+), (\w+)\]')


def segment(chunk, start, end):
    lines = open(YAML).read().split('\n')
    ent = [(i, int(m.group(2), 16), m.group(3), m.group(4), m.group(1))
           for i, m in ((i, ENTRY.match(l)) for i, l in enumerate(lines)) if m]
    rs, re_ = V2R(start), V2R(end)
    # the entries from the one holding START to the last one starting before END
    first = max(k for k, e in enumerate(ent) if e[1] <= rs)
    last = max(k for k, e in enumerate(ent) if e[1] < re_)
    for k in range(first, last + 1):
        i, rom, t, n, _ = ent[k]
        if not (t == 'data' or (t == '.data' and n == chunk)):
            sys.exit(f'{start:08X}-{end:08X} crosses {t} {n} at 0x{rom:X}')
    nxt = ent[last + 1][1] if last + 1 < len(ent) else None
    if nxt is not None and re_ > nxt:
        sys.exit(f'{end:08X} is past the next entry ({ent[last + 1][3]})')
    if ent[first][1] == rs and first > 0 and ent[first - 1][2:4] == ('.data', chunk):
        first -= 1  # the chunk's segment ends where the range starts: grow it
    if ent[first][2] == '.data' and ent[first][1] < rs:
        rs = ent[first][1]  # extending the chunk's segment forward
    tail_type = ent[last][2]
    ind = ent[first][4]
    new = []
    i0 = ent[first][0]
    if ent[first][1] < rs:
        new.append(lines[i0])  # the block before keeps its start
    new.append(f'{ind}- [0x{rs:X}, .data, {chunk}] # {rs - 0xB2F00 + 0x800C46F0:08X}')
    if re_ != nxt:
        if tail_type != 'data':
            sys.exit(f'{end:08X} ends inside {chunk}\'s own segment: give its end')
        new.append(f'{ind}- [0x{re_:X}, data, sdata_{end:08X}] # {end:08X}')
    # drop the old entries (and comment lines between them), put the new ones in
    lines[i0:ent[last][0] + 1] = new
    open(YAML, 'w').write('\n'.join(lines))
    print('\n'.join(new))

    mk = open(MAKEFILE).read()
    m = re.search(rf'^langimg\.{chunk}_CFLAGS :=(.*)$', mk, re.M)
    if not m:
        print(f'no langimg.{chunk}_CFLAGS line: add one with -fwritable-strings')
    elif '-fwritable-strings' not in m.group(1):
        mk = mk[:m.end()] + ' -fwritable-strings' + mk[m.end():]
    m = re.search(rf'^langimg\.{chunk}_MASPSXFLAGS =(.*)$', mk, re.M)
    if not m:
        print(f'no langimg.{chunk}_MASPSXFLAGS line: add one with --sdata-as-data')
    elif '--sdata-as-data' not in m.group(1):
        mk = mk[:m.end()] + ' --sdata-as-data' + mk[m.end():]
    open(MAKEFILE, 'w').write(mk)


def strings():
    out = {}
    for f in glob.glob(f'{ROOT}/asm/langimg/data/*.data.s'):
        cur = None
        for line in open(f):
            m = re.match(r'dlabel (\S+)', line)
            if m:
                cur = m.group(1)
                continue
            m = re.search(r'\*/ \.asciz (".*")\s*$', line)
            if m and cur and cur not in out:
                out[cur] = m.group(1)
    return out


def labels():
    """Every label of splat's data disassembly, in address order: (address, name, [(kind, value)])."""
    out = []
    for f in sorted(glob.glob(f'{ROOT}/asm/langimg/data/*.data.s')):
        cur = None
        for line in open(f):
            m = re.match(r'dlabel (\S+)', line)
            if m:
                cur = [None, m.group(1), []]
                out.append(cur)
                continue
            m = re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) [^*]*\*/ \.(asciz|word|short|half|byte) (.*?)\s*$', line) or \
                re.search(r'()^\s+\.(word|short|half|byte) (\S+)', line)
            if m and cur:
                if cur[0] is None and m.group(1):
                    cur[0] = int(m.group(1), 16)
                cur[2].append((m.group(2), m.group(3)))
    return out


def dump(start, end):
    """A first draft of the C for the data START..END: strings as named arrays, the rest as
    word, short or byte arrays (pointers by name). Retype the tables by hand."""
    ok = False
    for a, name, vals in labels():
        if a is not None:
            ok = start <= a < end
        if not ok or not vals:
            continue
        kinds = {k for k, _ in vals}
        if kinds == {'asciz'}:
            # strings after the first are unlabelled ones nothing reads: separate arrays, not one
            # string ("a" "" would join them)
            addr = a
            for k, (_, v) in enumerate(vals):
                n = name if k == 0 else f'D_{addr:08X}'
                print(f'char {n}[] = {v};' + ('' if k == 0 else ' // unlabelled: nothing reads it'))
                size = len(v[1:-1].encode().decode('unicode_escape').encode('latin-1')) + 1
                addr += (size + 3) & ~3
            continue
        if len(kinds) > 1:
            print(f'// {name}: ' + ', '.join(f'.{k} {v}' for k, v in vals))
            continue
        ty = {'word': 'int', 'short': 'short', 'half': 'short', 'byte': 'u8'}[vals[0][0]]
        # splat names a small number that some code loads as an address (D_13): a number here
        num = lambda v: f'0x{int(v[2:], 16):X}' if re.fullmatch(r'D_[0-9A-F]{1,7}', v) else v
        items = ', '.join(num(v) for _, v in vals)
        print(f'{ty} {name}[{len(vals)}] = {{{items}}};')


def literals(src, syms):
    strs = strings()
    s = open(src).read()
    for sym in syms:
        if sym not in strs:
            print('no string for', sym)
            continue
        lit = strs[sym]
        out = []
        for line in s.split('\n'):
            code, _, comment = line.partition('//')
            if re.match(r'\s*extern\b', code) and re.search(rf'\b{sym}\b', code) and '(' not in code:
                m = re.match(r'(\s*extern\s+[\w\s]+?)\s*((?:\*?\s*\w+(?:\[\w*\])*\s*,\s*)*\*?\s*\w+(?:\[\w*\])*)\s*;\s*$',
                             code)
                if not m:
                    sys.exit(f'cannot parse {line.strip()!r} (a declaration over several lines?): '
                             'nothing written, edit it by hand')
                names = [n.strip() for n in m.group(2).split(',')]
                rest = [n for n in names if re.sub(r'\[\w*\]|\*|\s', '', n) != sym]
                if rest:
                    out.append(m.group(1) + ' ' + ', '.join(rest) + ';' + (' //' + comment if comment else ''))
                continue
            out.append(line)
        s = '\n'.join(out)
        n = len(re.findall(rf'\b{sym}\b', s))
        s = re.sub(rf'(\([^()]*\*\)\s*)?&?\b{sym}\b', lambda m: lit, s)
        print(f'{sym}: {n} use(s) -> {lit}')
    open(src, 'w').write(s)


def main():
    if len(sys.argv) >= 5 and sys.argv[1] == 'segment':
        segment(sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4], 16))
    elif len(sys.argv) == 4 and sys.argv[1] == 'dump':
        dump(int(sys.argv[2], 16), int(sys.argv[3], 16))
    elif len(sys.argv) >= 4 and sys.argv[1] == 'literals':
        literals(sys.argv[2], sys.argv[3:])
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
