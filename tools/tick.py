#!/usr/bin/env python3
"""Tick a cleanup follow-up's functions that have a real name now.

  tools/tick.py [--target langimg|sces] [--dry] ISSUE...

Each cleanup follow-up issue lists its chunk's functions as
`- [ ] `func_XXXXXXXX``. For each unticked one whose address has a name in
the build's symbols (build/<target>.sym: run make on an up-to-date main
first) that isn't a func_/D_ placeholder, the box
is ticked and the issue's body edited with `gh issue edit`. --dry only prints
the counts. The names in the list stay as they were (a snapshot).
"""
import argparse
import json
import os
import re
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PLACEHOLDER = re.compile(r'(func|D)_([0-9A-F]{8})$')


def symbols(target):
    path = os.path.join(ROOT, 'build', target + '.sym')
    if not os.path.exists(path):
        raise SystemExit('%s is missing: run make first' % os.path.relpath(path, ROOT))
    byaddr, byname = {}, {}
    for line in open(path):
        a, name = line.split()
        a = int(a, 16)
        # a placeholder doesn't hide a real name at the same address
        if a not in byaddr or PLACEHOLDER.match(byaddr[a]):
            byaddr[a] = name
        byname.setdefault(name, a)
    return byaddr, byname


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--target', default='langimg')
    ap.add_argument('--dry', action='store_true')
    ap.add_argument('issues', nargs='+')
    args = ap.parse_args()
    byaddr, byname = symbols(args.target)
    for n in args.issues:
        body = json.loads(subprocess.check_output(['gh', 'issue', 'view', n, '--json', 'body']))['body']
        ticked = []

        def sub(m):
            name = m.group(1)
            p = PLACEHOLDER.match(name)
            a = int(p.group(2), 16) if p else byname.get(name)
            cur = byaddr.get(a, name) if a is not None else name
            if PLACEHOLDER.match(cur):
                return m.group(0)
            ticked.append(name)
            return '- [x] `%s`' % name

        new = re.sub(r'- \[ \] `([^`]+)`', sub, body)
        left = len(re.findall(r'- \[ \] `', new))
        print('#%s: ticked %d, left %d' % (n, len(ticked), left))
        if not args.dry and ticked:
            with tempfile.NamedTemporaryFile('w', suffix='.md', delete=False) as f:
                f.write(new)
            try:
                subprocess.check_call(['gh', 'issue', 'edit', n, '--body-file', f.name],
                                      stdout=subprocess.DEVNULL)
            finally:
                os.unlink(f.name)


if __name__ == '__main__':
    main()
