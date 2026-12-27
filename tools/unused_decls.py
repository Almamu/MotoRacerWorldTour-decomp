#!/usr/bin/env python3
"""Find a source file's declarations that nothing in the file uses (docs/decomp.md, "Headers").

    tools/unused_decls.py FILE...            # list them
    tools/unused_decls.py --fix FILE...      # and delete them

It lists two kinds:
- one-line top-level declarations (prototypes, externs) whose name appears nowhere else in the
  file. A definition under a second name (an asm label with no `extern` and no parameters) is
  kept.
- top-level `struct NAME {` ... `};` definitions whose name appears only inside the struct,
  with the // comment lines right above them. This repeats until none is left, since deleting
  one struct can leave another unused.

It matches names as words in the file's text, so it doesn't parse C. Check the list, then build:
a name used only by a macro of another file, or under `#if 0`, still counts as unused. Deleting
a declaration doesn't change the bytes, except for a call it declared: undeclared, the call
returns `int`, which can change the caller's registers. The build's "implicit declaration"
warnings show those.
"""
import argparse
import re

PROTO = re.compile(r'^(?:extern\s+)?(?:const\s+)?(?:unsigned\s+|signed\s+|struct\s+)?[A-Za-z_][\w]*'
                   r'[\s\*]+\**\s*([A-Za-z_]\w*)\s*(\(|\[|;|,| asm| __asm__)')


def unused_lines(lines):
    """Indices of the one-line declarations nothing else names."""
    text = '\n'.join(lines)
    depth = 0
    drop = []
    for i, l in enumerate(lines):
        st = l.strip()
        if depth == 0 and st.endswith(';') and not l.startswith(' ') and '{' not in l and '=' not in l \
                and not st.startswith(('return', 'typedef', '#', '//', '/*', '__asm__', 'SECOND_NAME')):
            m = PROTO.match(st)
            # a definition under a second name (no extern, no parameters) is kept
            if m and not st.startswith('extern') and '(' not in st.split('asm')[0]:
                m = None
            if m:
                names = [m.group(1)]
                if m.group(2) == ',':
                    rest = st.split(None, 1)[1] if st.startswith('extern') else st
                    names = re.findall(r'\b([A-Za-z_]\w*)\s*(?=[,;\[])', rest)
                if all(len(re.findall(r'\b%s\b' % re.escape(n), text)) == 1 for n in names):
                    drop.append(i)
        # crude brace depth outside extern "C" blocks
        if not st.startswith('extern "C"'):
            depth += l.count('{') - l.count('}')
        depth = max(depth, 0)
    return drop


def unused_struct(lines):
    """The first unused struct definition as (first line, last line, name), or None."""
    text = '\n'.join(lines)
    for i, l in enumerate(lines):
        m = re.match(r'^struct (\w+) \{$', l)
        if not m:
            continue
        name = m.group(1)
        j = i
        while lines[j] != '};':
            j += 1
        inside = '\n'.join(lines[i:j + 1])
        if len(re.findall(r'\b%s\b' % name, text)) != len(re.findall(r'\b%s\b' % name, inside)):
            continue
        k = i
        while k > 0 and lines[k - 1].startswith('//'):
            k -= 1
        return k, j, name
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--fix', action='store_true', help='delete what it finds')
    ap.add_argument('files', nargs='+')
    args = ap.parse_args()
    for f in args.files:
        lines = open(f).read().split('\n')
        drop = unused_lines(lines)
        for i in drop:
            print('%s:%d: %s' % (f, i + 1, lines[i].strip()))
        lines = [l for i, l in enumerate(lines) if i not in drop]
        while True:
            s = unused_struct(lines)
            if not s:
                break
            k, j, name = s
            print('%s: struct %s (%d lines)' % (f, name, j + 1 - k))
            del lines[k:j + 1]
        if args.fix:
            open(f, 'w').write('\n'.join(lines))


if __name__ == '__main__':
    main()
