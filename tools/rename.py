#!/usr/bin/env python3
"""Rename symbols, or struct and class fields, everywhere they're spelled.

Symbols (functions and globals):

  tools/rename.py TARGET OLD NEW [ADDRESS] [--section TEXT]
  tools/rename.py TARGET --map FILE [--section TEXT]

TARGET is langimg or sces. FILE has one `OLD NEW [ADDRESS]` per line (#
starts a comment). For each symbol it:

- renames OLD's line in config/<target>/symbol_addrs.txt, or adds one for
  ADDRESS (OLD's own address when OLD is a func_XXXXXXXX/D_XXXXXXXX
  placeholder) in address order, in the hand-written section whose heading
  comment contains TEXT (a new section if none does), or by default in the
  section of the symbol nearest below it;
- replaces the word OLD (and OLD_far, a second linker name: docs/decomp.md)
  in the target's sources and headers (src/, include/, lib/; INCLUDE_ASM
  lines included), in config/<target>/handwritten.txt, in the Makefile (the `--small-externs` lists: a small
  global missing from its chunk's list is reached with lui, not $gp, and the
  build is off by bytes), in asm/<target>/ and linker/<target>* (what the
  next split regenerates, so the build links without one), and in docs/;
- moves a function's .s file under asm/<target>/nonmatchings/.

Then run `make`: with the original in extracted/, it re-splits (the
symbols changed); commit asm/, linker/ and linker/<target>.stamp. A
re-split that changes more than the textual rename did means something the
rename missed. Without the game, tools/chunks.py check reports the stamp as
out of date until someone re-splits.

Fields (through clangd, so only the real uses change, not every m_04):

  tools/rename.py field FILE STRUCT OLD NEW
  tools/rename.py field --map MAPFILE

MAPFILE has one `FILE STRUCT OLD NEW` per line. FILE is where STRUCT is
declared (a chunk or a header); its member OLD becomes NEW in every source
that uses it, parked NON_MATCHING code included. A member of an anonymous
union or struct in STRUCT counts as STRUCT's. Only FILE and the files that
include it (when it's a header) are edited: clangd's index takes another
chunk's struct of the same name for STRUCT, and those are left. It writes
compile_commands.json (git-ignored) for every chunk of both targets, and
clangd's index goes to .cache/ (git-ignored). Code in #else branches of
NON_MATCHING and in #if 0 isn't parsed, so isn't renamed: check those by
hand. clangd's errors in a file (it isn't GCC 2.95) can hide a use too, so
build both ways afterwards (`make`, `make NON_MATCHING=1 build`).

  tools/rename.py compdb

only writes compile_commands.json (for an editor).

  tools/rename.py selftest

checks which spellings count as the symbol (a member access, a cast, an asm
string, ... but not a longer name or a piece of a mangled one), and renames
fields in a few files of its own through clangd: a header's struct's, one in
an anonymous union, and two chunks' structs of the same name (only the one
asked for changes), one of them changed since clangd indexed it.
"""
import argparse
import json
import os
import re
import select
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paths  # noqa: E402

ROOT = paths.ROOT
TARGETS = ("langimg", "sces")
GCC_MINOR = {"langimg": "95", "sces": "91"}
PLACEHOLDER = re.compile(r"(?:func|D)_([0-9A-F]{8})")
SYM_LINE = re.compile(r"^(\S+) = 0x([0-9A-Fa-f]+);")
PSYQ_HEADING = "// PsyQ library functions"


# ---- symbols ----------------------------------------------------------------


def word_re(names):
    """OLD (or OLD_far) as a whole symbol: not part of a longer name or a `$`
    label, nor a piece of a mangled name (`_vt.6Cobjet`, `_._6Cobjet`: a `.`
    joined to a name before it, or one followed by a digit). A `.` after it is
    otherwise a member (`D_800D6124.m_t`) or the end of a sentence, and `..`
    before it a range (`D_800CBCD8..D_800CBCE0`)."""
    alt = "|".join(re.escape(n) for n in sorted(names, key=len, reverse=True))
    return re.compile(rf"(?<![\w$])(?<![\w$]\.)({alt})(_far)?(?![\w$]|\.[\d$])")


def self_test():
    """`tools/rename.py selftest`: word_re's boundaries."""
    word = word_re({"D_800D6124": 0, "func_8001DA44": 0, "Foo": 0})
    hits = [
        "D_800D6124.m_t = 0;", "p->x = D_800D6124.m_t;", "&D_800D6124[2]", "(u32)D_800D6124",
        "*(int *)&D_800D6124", "f(D_800D6124)", "D_800D6124->m_04", "__asm__(\"D_800D6124\");",
        "%hi(D_800D6124)", "D_800D6124+0x4", "--small-externs=D_800C0000,D_800D6124,D_800D6128",
        "glabel D_800D6124", "D_800D6124 = 0x800D6124;", "passed to func_8001DA44.",
        "func_8001DA44_far", "D_800CBCD8..D_800D6124", "`D_800D6124`", "D_800D6124:",
        "x.~CPair(); D_800D6124.~Foo();", "Foo::Foo()", "INCLUDE_ASM(\"asm/x\", func_8001DA44);",
    ]
    misses = [
        "D_800D61240", "xD_800D6124", "D_800D6124_x", "$D_800D6124", "D_800D6124$1",
        "_vt.Foo", "_._Foo", "Foo.6Cobjet", "Foo.12", "a.Foo", "FooBar", "func_8001DA44_far_x",
    ]
    bad = [t for t in hits if not word.search(t)] + [t for t in misses if word.search(t)]
    for t in bad:
        print(f"wrong: {t!r}")
    m = word.search("func_8001DA44_far(1)")
    if not m or m.group(2) != "_far":
        bad.append("_far")
        print("wrong: _far isn't kept apart")
    bad += field_test()
    sys.exit(1 if bad else print("ok"))


# The field test's files and what each holds after its renames.
FIELD_FILES = {
    # A header's struct, with an anonymous union (`m_08` is H's own field).
    "h.h": ("struct H {\n    int m_04;\n    union {\n        int m_08;\n        short m_08b[2];\n    };\n};\n",
            "struct H {\n    int m_first;\n    union {\n        int m_word;\n        short m_08b[2];\n    };\n};\n"),
    "a.cpp": ('#include "h.h"\nint fa(H *h) { return h->m_04 + h->m_08; }\n',
              '#include "h.h"\nint fa(H *h) { return h->m_first + h->m_word; }\n'),
    # A chunk's own H, which doesn't include h.h: not the header's.
    "d.cpp": ("struct H {\n    int m_04;\n};\nint fd(H *h) { return h->m_04; }\n", None),
    # Two chunks' own L: only b.cpp's is renamed.
    "b.cpp": ("struct L {\n    int m_04;\n};\nint fb(L *l) { return l->m_04; }\n",
              "struct L {\n    int m_x;\n};\nint fb(L *l) { return l->m_x; }\n"),
    # c.cpp changes after the index is built (as an earlier rename leaves a
    # file), so clangd refuses the rename until it's opened again.
    "c.cpp": ("struct L {\n    int m_04;\n};\nint fc(L *l) { return l->m_04; }\n",
              "struct L {\n    int m_04;\n};\nint fc(L *l) { return 0; }\n"),
}
FIELD_ROWS = [("h.h", "H", "m_04", "m_first"), ("h.h", "H", "m_08", "m_word"), ("b.cpp", "L", "m_04", "m_x")]


def field_test():
    """The field renames, on FIELD_FILES in a directory of their own."""
    if not shutil.which("clangd"):
        print("no clangd: the field renames aren't tested")
        return []
    with tempfile.TemporaryDirectory() as d:
        root = Path(d).resolve()
        for name, (text, _) in FIELD_FILES.items():
            (root / name).write_text(text)
        sources = [(root / n, "95") for n in FIELD_FILES if n.endswith(".cpp")]
        write_compdb_at(root, sources, ["-I."])
        clangd = Clangd(root)
        rows = [(str(root / f), s, o, n) for f, s, o, n in FIELD_ROWS]
        failed = rename_fields(clangd, rows[:2], root, root / "a.cpp", [root])
        (root / "c.cpp").write_text(FIELD_FILES["c.cpp"][1])
        failed |= rename_fields(clangd, rows[2:], root, root / "a.cpp", [root])
        clangd.close()
        bad = ["a field rename"] if failed else []
        for name, (text, want) in FIELD_FILES.items():
            got = (root / name).read_text()
            if got != (want or text):
                print(f"wrong: {name} is\n{got}")
                bad.append(name)
        return bad


def target_files(target):
    """Every file a symbol of target can be spelled in, but symbol_addrs.txt."""
    src = [ROOT / "src" / target, ROOT / "include" / target]
    src += sorted((ROOT / "lib").glob(f"*/{target}")) + sorted((ROOT / "lib").glob("*/include"))
    for d in src:
        yield from (p for p in d.rglob("*") if p.suffix in (".c", ".cpp", ".h") and p.is_file())
    yield from (p for p in (ROOT / "include").glob("*.h"))
    yield ROOT / "Makefile"
    yield ROOT / "config" / target / "handwritten.txt"
    yield from (p for p in (ROOT / "asm" / target).rglob("*.s"))
    yield from (p for p in (ROOT / "linker").glob(f"{target}*") if p.is_file())
    yield from (p for p in (ROOT / "linker" / target).glob("*") if p.is_file())
    yield from (p for p in (ROOT / "docs").rglob("*.md"))
    yield ROOT / "CONTRIBUTING.md"
    yield ROOT / "README.md"


def sections(lines):
    """[(start, end)] of the hand-written sections: runs of lines between
    blank lines, ending at the generated PsyQ block."""
    out, start = [], None
    for i, line in enumerate(lines + [""]):
        if line.startswith(PSYQ_HEADING):
            break
        if line.strip():
            if start is None:
                start = i
        elif start is not None:
            out.append((start, i))
            start = None
    return out


def add_line(lines, line, addr, section):
    """Insert line (a new symbol at addr) in address order."""
    secs = sections(lines)
    psyq = next((i for i, l in enumerate(lines) if l.startswith(PSYQ_HEADING)), len(lines))
    chosen = None
    if section:
        for a, b in secs:
            heading = " ".join(l[2:].strip() for l in lines[a:b] if l.startswith("//"))
            if section in heading:
                chosen = (a, b)
                break
        if chosen is None:
            new = [f"// {section}", line, ""]
            lines[psyq:psyq] = new if psyq == len(lines) or not lines[psyq - 1].strip() else [""] + new
            return
    else:
        best = None
        for a, b in secs:
            for i in range(a, b):
                m = SYM_LINE.match(lines[i])
                if m and int(m.group(2), 16) <= addr and (best is None or int(m.group(2), 16) > best[0]):
                    best = (int(m.group(2), 16), (a, b))
        chosen = best[1] if best else (secs[-1] if secs else None)
    if chosen is None:
        lines[psyq:psyq] = [line, ""]
        return
    a, b = chosen
    at = b
    for i in range(a, b):
        m = SYM_LINE.match(lines[i])
        if m and int(m.group(2), 16) > addr:
            at = i
            break
    lines.insert(at, line)


def rename_symbols(target, renames, section):
    syms = ROOT / "config" / target / "symbol_addrs.txt"
    lines = syms.read_text().split("\n")
    defined = {m.group(1): i for i, l in enumerate(lines) if (m := SYM_LINE.match(l))}
    for old, new, addr in renames:
        if new in defined:
            sys.exit(f"{new} is already in {syms.relative_to(ROOT)}")
        if old in defined:
            i = defined.pop(old)
            lines[i] = new + lines[i][len(old):]
            defined[new] = i
            continue
        m = PLACEHOLDER.fullmatch(old)
        if addr is None and m:
            addr = int(m.group(1), 16)
        if addr is None:
            sys.exit(f"{old} isn't in {syms.relative_to(ROOT)}: give its address")
        line = f"{new} = 0x{addr:08X};" + (" // type:func" if old.startswith("func_") else "")
        add_line(lines, line, addr, section)
        defined = {m.group(1): i for i, l in enumerate(lines) if (m := SYM_LINE.match(l))}
    syms.write_text("\n".join(lines))

    table = {old: new for old, new, _ in renames}
    word = word_re(table)
    for p in target_files(target):
        if not p.is_file():
            continue
        t = p.read_text(errors="surrogateescape")
        if not word.search(t):
            continue
        p.write_text(word.sub(lambda m: table[m.group(1)] + (m.group(2) or ""), t),
                     errors="surrogateescape")
        if p.suffix != ".s":
            print(f"updated {p.relative_to(ROOT)}")

    for old, new in table.items():
        for p in (ROOT / "asm" / target / "nonmatchings").glob(f"*/{old}.s"):
            dest = p.with_name(f"{new}.s")
            subprocess.run(["git", "mv", str(p), str(dest)], cwd=ROOT, check=True)
            print(f"moved {p.relative_to(ROOT)} -> {dest.name}")

    # docs/ is shared: a placeholder can name an address in both targets.
    for old in table:
        for t in TARGETS:
            if t != target and any((ROOT / "asm" / t).rglob(f"{old}.s")):
                print(f"warning: {t} has a {old} too: check the docs/ changes")
    print("now run `make` (it re-splits with the game in extracted/) and commit asm/ and linker/")


def read_map(path, width):
    out = []
    for n, line in enumerate(Path(path).read_text().split("\n"), 1):
        line = line.split("#")[0].split()
        if not line:
            continue
        if len(line) not in width:
            sys.exit(f"{path}:{n}: expected {' or '.join(map(str, width))} words")
        out.append(line)
    return out


def main_symbols(argv):
    ap = argparse.ArgumentParser(prog="tools/rename.py", usage=__doc__)
    ap.add_argument("target", choices=TARGETS)
    ap.add_argument("names", nargs="*", help="OLD NEW [ADDRESS]")
    ap.add_argument("--map", help="a file of OLD NEW [ADDRESS] lines")
    ap.add_argument("--section", help="the symbol_addrs.txt section new lines go in")
    a = ap.parse_args(argv)
    if a.map:
        if a.names:
            ap.error("--map or OLD NEW, not both")
        rows = read_map(a.map, (2, 3))
    elif len(a.names) in (2, 3):
        rows = [a.names]
    else:
        ap.error("give OLD NEW [ADDRESS] or --map")
    renames = [(r[0], r[1], int(r[2], 16) if len(r) == 3 else None) for r in rows]
    if len({r[0] for r in renames}) != len(renames) or len({r[1] for r in renames}) != len(renames):
        sys.exit("a name appears twice")
    rename_symbols(a.target, renames, a.section)


# ---- fields -----------------------------------------------------------------


def write_compdb():
    inc = ["-Iinclude", "-Isrc"] + [f"-I{d.relative_to(ROOT)}" for d in sorted((ROOT / "lib").glob("*/include"))]
    sources = []
    for target in TARGETS:
        sources += [(src, GCC_MINOR[target]) for src in paths.chunk_sources(target)]
    return write_compdb_at(ROOT, sources, inc)


def write_compdb_at(root, sources, inc):
    cmds = []
    for src, minor in sources:
        lang = ["-xc++", "-std=gnu++98"] if src.suffix == ".cpp" else ["-xc", "-std=gnu89"]
        cmds.append({"directory": str(root), "file": str(src),
                     "arguments": ["clang", "-fsyntax-only", "-m32", "-nostdinc", "-D__GNUC__=2",
                                   f"-D__GNUC_MINOR__={minor}", "-Dmips", "-D__mips__",
                                   "-DNON_MATCHING", "-Wno-everything"] + lang + inc + [str(src)]})
    out = root / "compile_commands.json"
    out.write_text(json.dumps(cmds, indent=1) + "\n")
    return out


class Clangd:
    def __init__(self, root=ROOT):
        self.p = subprocess.Popen(
            ["clangd", f"--compile-commands-dir={root}", "--log=error", "--background-index",
             "--rename-file-limit=0", "-j=8"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, cwd=root)
        self.nid = 0
        self.versions = {}
        self.indexing = None  # None: not started, True: running, False: done
        self.request("initialize", {"processId": os.getpid(), "rootUri": root.as_uri(),
                                    "capabilities": {"window": {"workDoneProgress": True}}})
        self.notify("initialized", {})

    def send(self, msg):
        b = json.dumps(msg).encode()
        self.p.stdin.write(b"Content-Length: %d\r\n\r\n" % len(b) + b)
        self.p.stdin.flush()

    def recv(self, timeout=None):
        if timeout is not None and not select.select([self.p.stdout], [], [], timeout)[0]:
            return None
        hdr = b""
        while not hdr.endswith(b"\r\n\r\n"):
            c = self.p.stdout.read(1)
            if not c:
                sys.exit("clangd exited")
            hdr += c
        n = int(re.search(rb"Content-Length: (\d+)", hdr).group(1))
        m = json.loads(self.p.stdout.read(n))
        if m.get("method") == "$/progress" and m["params"].get("token") == "backgroundIndexProgress":
            kind = m["params"]["value"].get("kind")
            self.indexing = kind != "end"
        if "method" in m and "id" in m:  # a request from the server
            self.send({"jsonrpc": "2.0", "id": m["id"], "result": None})
        return m

    def request(self, method, params):
        self.nid += 1
        self.send({"jsonrpc": "2.0", "id": self.nid, "method": method, "params": params})
        while True:
            m = self.recv()
            if m.get("id") == self.nid and "method" not in m:
                return m

    def notify(self, method, params):
        self.send({"jsonrpc": "2.0", "method": method, "params": params})

    def open(self, path):
        uri, text = path.as_uri(), path.read_text()
        lang = "cpp" if path.suffix in (".cpp", ".h") else "c"
        if path in self.versions:
            self.versions[path] += 1
            self.notify("textDocument/didChange", {"textDocument": {"uri": uri, "version": self.versions[path]},
                                                   "contentChanges": [{"text": text}]})
        else:
            self.versions[path] = 1
            self.notify("textDocument/didOpen", {"textDocument": {"uri": uri, "languageId": lang, "version": 1,
                                                                  "text": text}})
        return uri, text

    def wait_index(self):
        """Until the background index is built (a header's fields are used
        in other files: the rename finds them through it)."""
        start = time.time()
        while self.indexing is None and time.time() - start < 10:
            self.recv(timeout=1)
        while self.indexing:
            self.recv()

    def close(self):
        self.request("shutdown", None)
        self.notify("exit", None)
        try:
            self.p.wait(timeout=10)
        except subprocess.TimeoutExpired:
            self.p.kill()


def find_decl(text, struct, field):
    """(line, column) of field's declaration inside struct/class/union struct,
    or inside an anonymous union or struct in it (`union { u32 m_00; u8
    m_00b[4]; };`), whose members are the struct's own."""
    m = re.search(rf"\b(?:struct|class|union)\s+{re.escape(struct)}\b[^;{{()]*\{{", text)
    if not m:
        return None
    # Comments blanked (same length), so offsets stay the text's.
    body = re.sub(r"//[^\n]*|/\*.*?\*/", lambda c: re.sub(r"[^\n]", " ", c.group()), text[m.end():],
                  flags=re.S)
    anon = [True]  # one per open brace: are its members the struct's?
    last = 0  # where the declaration before a `{` starts
    for t in re.finditer(r"[{};]|\b\w+\b", body):
        tok = t.group()
        if tok == "{":
            anon.append(anon[-1] and re.fullmatch(r"\s*(?:union|struct)\s*", body[last:t.start()]) is not None)
        elif tok == "}":
            anon.pop()
            if not anon:
                return None
        elif tok == field and anon[-1]:
            i = m.end() + t.start()
            return text.count("\n", 0, i), i - (text.rfind("\n", 0, i) + 1)
        if tok in "{};":
            last = t.end()
    return None


def apply_edits(path, edits):
    text = path.read_text()
    offs = [0]
    for line in text.split("\n"):
        offs.append(offs[-1] + len(line) + 1)

    def pos(q):
        return offs[q["line"]] + q["character"]

    for e in sorted(edits, key=lambda e: pos(e["range"]["start"]), reverse=True):
        a, b = pos(e["range"]["start"]), pos(e["range"]["end"])
        text = text[:a] + e["newText"] + text[b:]
    path.write_text(text)


INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
STALE = re.compile(r"Index results don.t match the content of file (\S+) ")


def includes(f, header, dirs, seen=None):
    """Whether f includes header, itself or through another header (looked
    for in f's directory, then in dirs, as the compiler's -I)."""
    seen = set() if seen is None else seen
    if f in seen:
        return False
    seen.add(f)
    for name in INCLUDE.findall(f.read_text(errors="replace")):
        for d in [f.parent] + dirs:
            g = (d / name).resolve()
            if g.is_file():
                if g == header or includes(g, header, dirs, seen):
                    return True
                break
    return False


def rename_fields(clangd, rows, root, index_source, dirs):
    """Renames each row's field; returns whether any failed. clangd's index
    knows a field by its struct's name only, so it takes a chunk's own
    `struct Run36` for another chunk's of that name, and edits both: only the
    files that see the declaration (FILE, and those including it, when it's
    a header) are edited."""
    indexed = False
    failed = False
    for file, struct, old, new in rows:
        path = Path(file).resolve()
        if not path.is_file():
            sys.exit(f"no {file}")
        if path.suffix == ".h" and not indexed:
            # Open one source so clangd loads the database and indexes it.
            clangd.open(index_source)
            print("waiting for clangd's index...", flush=True)
            clangd.wait_index()
            indexed = True
        uri, text = clangd.open(path)
        at = find_decl(text, struct, old)
        if at is None:
            print(f"{file}: no {struct}::{old}")
            failed = True
            continue
        stale = set()
        while True:
            r = clangd.request("textDocument/rename", {"textDocument": {"uri": uri},
                                                       "position": {"line": at[0], "character": at[1]},
                                                       "newName": new})
            # A file changed since the index was built (an earlier rename's,
            # or one left as another struct's): clangd refuses until it's
            # opened, which indexes it again.
            m = STALE.search(r.get("error", {}).get("message", ""))
            if not m or Path(m.group(1)) in stale:
                break
            stale.add(Path(m.group(1)))
            u, _ = clangd.open(Path(m.group(1)))
            clangd.request("textDocument/documentSymbol", {"textDocument": {"uri": u}})  # once it's parsed
        result = r.get("result")
        if "error" in r or not result:
            print(f"{file}: {struct}::{old}: {r.get('error', 'no edits')}")
            failed = True
            continue
        changes = dict(result.get("changes", {}))
        for dc in result.get("documentChanges", []):
            changes.setdefault(dc["textDocument"]["uri"], []).extend(dc["edits"])
        kept = {}
        skipped = []
        for u, edits in changes.items():
            f = Path(u[len("file://"):])
            if root not in f.parents:
                sys.exit(f"{struct}::{old}: an edit outside the tree: {f}")
            if f == path or (path.suffix == ".h" and includes(f, path, dirs)):
                kept[f] = edits
            else:
                skipped.append(f)
        n = 0
        for f, edits in kept.items():
            apply_edits(f, edits)
            if f != path:
                clangd.open(f)
            n += len(edits)
        clangd.open(path)
        print(f"{path.relative_to(root)} {struct}::{old} -> {new}: {n} in {len(kept)} file(s)")
        for f in skipped:
            print(f"  not in {f.relative_to(root)}: another {struct}, of the same name")
    return failed


def main_fields(argv):
    ap = argparse.ArgumentParser(prog="tools/rename.py field")
    ap.add_argument("names", nargs="*", help="FILE STRUCT OLD NEW")
    ap.add_argument("--map", help="a file of FILE STRUCT OLD NEW lines")
    a = ap.parse_args(argv)
    if a.map:
        rows = read_map(a.map, (4,))
    elif len(a.names) == 4:
        rows = [a.names]
    else:
        ap.error("give FILE STRUCT OLD NEW or --map")
    write_compdb()
    clangd = Clangd()
    dirs = [ROOT / "include", ROOT / "src"] + sorted((ROOT / "lib").glob("*/include"))
    failed = rename_fields(clangd, rows, ROOT, paths.chunk_sources("langimg")[0], dirs)
    clangd.close()
    if failed:
        sys.exit(1)


def main():
    if len(sys.argv) < 2 or sys.argv[1] in ("-h", "--help"):
        sys.exit(__doc__)
    if sys.argv[1] == "field":
        main_fields(sys.argv[2:])
    elif sys.argv[1] == "selftest":
        self_test()
    elif sys.argv[1] == "compdb":
        print(write_compdb().relative_to(ROOT))
    else:
        main_symbols(sys.argv[1:])


if __name__ == "__main__":
    main()
