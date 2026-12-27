#!/usr/bin/env python3
"""Who uses the game's initialized data: the map behind docs/data_map.md.

Reads a linked build (make first): the ELF's symbols, the link map
(build/<target>.map, for each object's section addresses) and every
object's relocations. A data label's referrers are the objects whose code
refers to it; a label only reached from other data (a string in a pointer
table) inherits the referrers of the label that points at it, marked `*`.

  tools/data_map.py labels [--start A] [--end A]
        each label: address, size, kind (from splat's disassembly in
        asm/<target>/data/, `-` once a chunk owns it), referrers
  tools/data_map.py runs [--start A] [--end A]
        the labels grouped in runs by owning chunk (the referrer first in
        link order; unreferenced labels join the run before them), with
        OUT OF ORDER where a run belongs to a chunk linked before the one
        before it: data that doesn't follow the chunks (interleaved files)
  tools/data_map.py uses START END
        the labels in [START, END) with the number of times each source
        file names them (2 or more in one chunk: a string stored once and
        read twice, see docs/data_map.md)

The range is langimg's data, 0x800B8734 (the start of .data) to
0x800DE7B0 (the end of .bss, which starts at 0x800C9F48); `--start
0x800C46F0 --end 0x800C9F48` lists the game's per-file data alone,
`--start 0x800C9F48` the .bss. `--target sces` maps the boot executable's,
0x8014D0C0 to the end of its .bss (0x801CFDD8).
"""

import argparse
import bisect
import collections
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NM = 'mipsel-unknown-linux-gnu-nm'
OBJDUMP = 'mipsel-unknown-linux-gnu-objdump'
RANGES = {'langimg': (0x800B8734, 0x800DE7B0), 'sces': (0x8014D0C0, 0x801CFDD8)}
SKIP = re.compile(r'_(START|END|SIZE|VRAM|ROM_START|ROM_END)$')


def objects(target):
    """Each linked object with its sections' addresses, from the link map."""
    out = collections.OrderedDict()
    text = open(f'{ROOT}/build/{target}.map').read()
    for m in re.finditer(r'^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (build/\S+\.o)$', text, re.M):
        sec, addr, size, obj = m.group(1), int(m.group(2), 16), int(m.group(3), 16), m.group(4)
        if size and addr:
            out.setdefault(obj, {})[sec] = addr
    return out


def short(obj):
    """chunk_70 for build/langimg/src/langimg/chunk_70.o; DATA for splat's disassembled data."""
    if '/asm/' in obj and '/data/' in obj:
        return 'DATA'
    return os.path.basename(obj)[:-2]


class Map:
    def __init__(self, target, start, end):
        self.target, self.start, self.end = target, start, end
        nm = subprocess.run([NM, '-n', f'{ROOT}/build/{target}.elf'], capture_output=True, text=True,
                            check=True).stdout
        self.addr = {}
        labels = []
        for line in nm.splitlines():
            p = line.split()
            if len(p) != 3:
                continue
            a, kind, name = int(p[0], 16), p[1], p[2]
            self.addr[name] = a
            if start <= a < end and kind not in 'aA' and not SKIP.search(name) and '.NON_MATCHING' not in name:
                labels.append((a, name))
        labels.sort()
        # several labels at one address: keep the first (splat's) and drop aliases
        self.labels = []
        for a, n in labels:
            if not self.labels or self.labels[-1][0] != a:
                self.labels.append((a, n))
        self.starts = [a for a, _ in self.labels]
        self.canon = dict(self.labels)  # address -> the label kept there
        self.refs = collections.defaultdict(set)
        self.objs = objects(target)
        for obj, secs in self.objs.items():
            self._relocs(obj, secs)

    def owner_label(self, a):
        i = bisect.bisect_right(self.starts, a) - 1
        return self.labels[i][1] if i >= 0 else '?'

    def _relocs(self, obj, secs):
        dump = subprocess.run([OBJDUMP, '-r', f'{ROOT}/{obj}'], capture_output=True, text=True).stdout
        name, sec = short(obj), None
        for line in dump.splitlines():
            m = re.match(r'RELOCATION RECORDS FOR \[(.*)\]', line)
            if m:
                sec = m.group(1)
                continue
            p = line.split()
            if len(p) != 3 or not re.match(r'[0-9a-f]{8}$', p[0]):
                continue
            sym = p[2].split('+')[0]
            a = self.addr.get(sym)
            if a is None or not (self.start <= a < self.end):
                continue
            sym = self.canon.get(a, sym)
            if sec.startswith('.text'):
                self.refs[sym].add(name)
            elif sec in secs:
                # a pointer in data: the label it sits in refers to sym
                self.refs[sym].add('@' + self.owner_label(secs[sec] + int(p[0], 16)))
            else:
                self.refs[sym].add(name + sec)

    def owners(self, sym, seen=None):
        """The code objects that reach sym, through pointer tables (marked *)."""
        seen = seen if seen is not None else set()
        if sym in seen:
            return set()
        seen.add(sym)
        out = set()
        for r in self.refs.get(sym, ()):
            if r.startswith('@'):
                via = self.owners(r[1:], seen)
                out |= {x if x.endswith('*') else x + '*' for x in via} if via else {r}
            else:
                out.add(r)
        return out

    def kinds(self):
        kind = {}
        for f in glob.glob(f'{ROOT}/asm/{self.target}/data/*.s'):
            cur = None
            for line in open(f):
                m = re.match(r'dlabel (\S+)', line)
                if m:
                    cur = m.group(1)
                    kind.setdefault(cur, set())
                    continue
                m = re.search(r'\*/ \.(\w+)', line) or re.match(r'\s+\.(word|half|byte)\b', line)
                if m and cur:
                    k = m.group(1)
                    if k == 'word' and re.search(r'\.word [A-Za-z_]', line):
                        k = 'ptr'
                    kind[cur].add(k)
        return kind

    def rows(self):
        kind = self.kinds()
        for i, (a, s) in enumerate(self.labels):
            nxt = self.labels[i + 1][0] if i + 1 < len(self.labels) else self.end
            if not (self.lo <= a < self.hi):
                continue
            yield a, nxt - a, s, ','.join(sorted(kind.get(s, ()))) or '-', sorted(self.owners(s))


def cmd_labels(m, args):
    for a, size, s, k, o in m.rows():
        print(f'{a:08X} {size:6X} {s:40} {k:18} {" ".join(o)}')


def cmd_runs(m, args):
    order = [short(o) for o in m.objs if {'.data', '.sdata', '.text'} & m.objs[o].keys()]
    pos = {n: i for i, n in enumerate(order)}
    key = lambda o: pos.get(o.rstrip('*'), 9999)
    runs = []
    for a, size, s, k, o in m.rows():
        cand = sorted({x.rstrip('*') for x in o if not x.startswith('@')}, key=key)
        cur = key(runs[-1]['own']) if runs else -1
        later = [x for x in cand if key(x) >= cur]
        own = (later or cand)[0] if cand else None
        unref = own is None
        if unref:
            own = runs[-1]['own'] if runs else '?'
        if not runs or runs[-1]['own'] != own:
            runs.append({'own': own, 'start': a, 'n': 0, 'unref': 0, 'kinds': set(), 'also': set()})
        r = runs[-1]
        r['end'] = a + size
        r['n'] += 1
        r['unref'] += unref
        r['kinds'] |= set(k.split(',')) - {'-'}
        r['also'] |= {x.rstrip('*') for x in o} - {own}
    prev = -1
    for r in runs:
        i = key(r['own'])
        flag = '' if i > prev else '  <-- OUT OF ORDER'
        prev = max(prev, i)
        print(f"{r['own']:10} {r['start']:08X}-{r['end']:08X} {r['end'] - r['start']:5X} n={r['n']:3} "
              f"unref={r['unref']:2} {','.join(sorted(r['kinds'])):24} also:{','.join(sorted(r['also']))}{flag}")


def cmd_uses(m, args):
    t = m.target
    srcs = {os.path.basename(p).rsplit('.', 1)[0]: open(p).read()
            for p in glob.glob(f'{ROOT}/src/{t}/*.c*') + glob.glob(f'{ROOT}/lib/*/{t}/*.c*')}
    hdrs = {os.path.basename(p): open(p).read()
            for p in glob.glob(f'{ROOT}/include/{t}/*.h') + glob.glob(f'{ROOT}/lib/*/include/*.h')}
    for a, size, s, k, o in m.rows():
        uses = []
        word = re.compile(r'\b' + re.escape(s) + r'\b')
        for name, text in sorted(srcs.items()):
            n = len(word.findall(text))
            if n:
                decl = len(re.findall(r'extern[^;(]*\b' + re.escape(s) + r'\b', text))
                uses.append(f'{name}:{n - decl}')
        uses += [f'H:{name}' for name, text in sorted(hdrs.items()) if word.search(text)]
        print(f'{a:08X} {size:4X} {s:28} {k:8} {" ".join(o):24} {" ".join(uses)}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cmd', choices=['labels', 'runs', 'uses'])
    ap.add_argument('range', nargs='*', help='START END (uses)')
    ap.add_argument('--target', default='langimg')
    ap.add_argument('--start', type=lambda x: int(x, 16))
    ap.add_argument('--end', type=lambda x: int(x, 16))
    args = ap.parse_args()
    if args.target not in RANGES:
        sys.exit(f'no data range known for {args.target}: add it to RANGES')
    start, end = RANGES[args.target]
    m = Map(args.target, start, end)
    # the whole range is read (a table outside the listed range may be what reaches a string)
    m.lo, m.hi = start, end
    if args.range:
        m.lo, m.hi = (int(x, 16) for x in args.range)
    if args.start is not None:
        m.lo = args.start
    if args.end is not None:
        m.hi = args.end
    {'labels': cmd_labels, 'runs': cmd_runs, 'uses': cmd_uses}[args.cmd](m, args)


if __name__ == '__main__':
    main()
