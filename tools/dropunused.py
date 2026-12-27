#!/usr/bin/env python3
"""Drop the declarations a source file makes but never uses.

  tools/dropunused.py FILE...

A top-level declaration (an extern or a prototype, also inside an extern "C"
block) or a struct whose name appears nowhere else in the file is removed,
with the comment lines just above it; repeated until nothing changes, then
empty extern "C" blocks go. It reads only the file itself: a name used
through another file's macro, or a declaration a header needs, is the
build's to catch. Rebuild (make, make NON_MATCHING=1 build) after it and
read the diff: it is a text pass, not a parser.
"""
import re, sys

DECL = re.compile(
    r'^\s*(extern\s+("C"\s+)?)?(static\s+)?(const\s+|volatile\s+|unsigned\s+|signed\s+|struct\s+|class\s+)*'
    r'[A-Za-z_]\w*[\s\*&]+(const\s+)?\(?\*?\s*([A-Za-z_]\w*)\s*\)?\s*(\(.*\))?\s*(\[[^\]]*\])*\s*(\(.*\))?\s*'
    r'((asm|__asm__)\s*\(\s*"[^"]*"\s*\))?\s*;\s*(//.*)?$')
STRUCT = re.compile(r'^(typedef\s+)?(struct|class|union)\s+([A-Za-z_]\w*)?\s*(:[^{]*)?\{')


def words(text):
    text = re.sub(r'//[^\n]*', '', text)
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    return re.findall(r'[A-Za-z_]\w*', text)


def once(name, lines, skip):
    rest = '\n'.join(l for i, l in enumerate(lines) if i not in skip)
    return name not in set(words(rest))


def pass_(lines):
    depth = 0
    extc = []
    for i, l in enumerate(lines):
        s = l.strip()
        top = depth == 0 or (depth == 1 and extc)
        if top:
            if s.startswith('extern "C"') and s.endswith('{'):
                extc.append(depth)
                depth += 1
                continue
            m = DECL.match(l)
            if m and '=' not in l and not s.startswith('return') and not s.startswith('#'):
                name = m.group(6)
                isdecl = m.group(1) or m.group(7) or m.group(9)
                if name and isdecl and once(name, lines, {i}):
                    return drop(lines, i, i)
            m = STRUCT.match(l)
            if m:
                d = 0
                for j in range(i, len(lines)):
                    d += lines[j].count('{') - lines[j].count('}')
                    if d == 0:
                        break
                end = lines[j].strip()
                tm = re.match(r'\}\s*([A-Za-z_]\w*)?\s*;', end)
                names = [n for n in (m.group(3), tm.group(1) if tm else None) if n]
                if names and end.endswith(';') and all(once(n, lines, set(range(i, j + 1))) for n in names):
                    return drop(lines, i, j, True)
        depth += l.count('{') - l.count('}')
        if extc and depth == extc[-1]:
            extc.pop()
    return None


def drop(lines, i, j, struct=False):
    k = i
    while k > 0 and lines[k - 1].strip().startswith('//'):
        k -= 1
    if k < i and not struct:
        nxt = lines[j + 1].strip() if j + 1 < len(lines) else ''
        if nxt != '' and nxt != '}':
            k = i
    out = lines[:k] + lines[j + 1:]
    if 0 < k < len(out) and out[k].strip() == '' and out[k - 1].strip() == '':
        del out[k]
    return out


for f in sys.argv[1:]:
    lines = open(f).read().split('\n')
    dropped = 0
    while True:
        r = pass_(lines)
        if r is None:
            break
        lines = r
        dropped += 1
    txt = '\n'.join(lines)
    txt = re.sub(r'extern "C" \{\n(\s*\n)*\}\n\n?', '', txt)
    open(f, 'w').write(txt)
    print(f, dropped)
