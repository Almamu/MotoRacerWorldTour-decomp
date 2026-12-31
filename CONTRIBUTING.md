# Contributing

Both executables rebuild byte for byte from source, and every function is
C or C++ (or assembly where the original was written in assembly): the
matching decompilation is done. What's left is making the source read
well without changing a byte: names, classes and headers, fields for raw
offsets, plainer code where it still matches. Anyone, human or AI agent,
can pick something up. This is the short version;
[docs/decomp.md](docs/decomp.md) has the detail.

## Finding something to work on

- `cleanup` issues are the open work: #98 to #102 cover naming, headers,
  source files, data and code style across the whole tree. The per-chunk
  issues (`decomp-chunk`) and their follow-ups are closed.
- `langimg` is the game, `sces` the boot executable (both C++, GCC
  2.91.66). `lib/` is Sony's PsyQ libraries (adapted from open-source
  decompilations or Sony's own objects; don't rewrite them by hand,
  docs/libraries.md). The game's parts built apart (the sound engine, the
  CD audio, the pad layer) are game code in `src/` like the rest
  (docs/source_files.md, "Built apart").
- Comment on the issue before you start, saying what you're taking, and
  if you stop partway, what's done and what's left. Two people picking the
  same thing is a minor, self-correcting race: whoever's PR lands first
  wins, and the other rebases.

## Doing the work

- **Every change must keep both executables byte-identical.** `make` must
  print `OK` for both. While you iterate, `tools/try_func.py <function>
  [FILE]` compiles one source (or a scratch copy of it) and compares one
  function with the original's, without linking; the loop is in
  [docs/workflow.md](docs/workflow.md).
- **Addresses:** the build is the original byte for byte, so a symbol's
  address in the build is the original's: `build/<target>.sym` (`make`
  writes it: `<address> <name>` per line), the ELF's symbol table or the
  link map (`build/<target>.map`) give it (README.md, "Symbols").
- **Techniques:** [docs/matching_techniques.md](docs/matching_techniques.md)
  is what made the trickier functions match (build settings, source
  shapes, workarounds), each with its case. A workaround is spelled with
  its `include/match.h` macro and a comment saying what it fixes, and
  stays unless the plainer code gives the same bytes.
- **Write it up** (docs/workflow.md, step 8), in the same PR: a new
  technique goes in docs/matching_techniques.md, library findings in
  docs/libraries.md, and a pass that found something gets a file in
  [docs/matching/](docs/matching/README.md).
- **Libraries** (`lib/psyq/`) have their own build settings (docs/libraries.md).
- **Hand-written assembly** isn't C: it's a source of its own,
  `src/<target>/<name>.s` (docs/decomp.md, "Hand-written assembly"), and
  Sony's in `lib/psyq/src/<library>/*.s`.
- **Names:** `tools/rename.py TARGET OLD NEW` renames a symbol everywhere,
  `tools/rename.py field FILE STRUCT OLD NEW` a field (docs/decomp.md,
  "Renaming"). The names are the sources' own; C++ functions get GCC
  2.9x's mangled names from their class (docs/decomp.md, "C++ names").
  Rename only what you understand. An honest placeholder (`TrackReset`,
  `D_800C4A10`, `m_04`) is better than a wrong name.
- **Headers:** classes and declarations shared by several files go in
  `include/<target>/`, one header per class or subsystem (e.g.
  `include/langimg/cobjet.h`), not in a source file; Sony's in
  `lib/psyq/include/`.

### Verification

Work on a branch and open a PR; nothing goes to `main` directly. Before
every PR, from clean:

```sh
make clean && make
make NON_MATCHING=1 build    # CI still runs it: it has to build and link
tools/format.py --check      # clang-format (tools/format.py fixes it); `make check` runs it and a build from clean
tools/chunks.py check        # every source linked once, no INCLUDE_ASM
tools/chunks.py status
```

`tools/verify.sh` runs all of it from clean (with `make shift`), one line
per check. For cleanup work, `tools/dropunused.py FILE`
drops the declarations a file makes and never uses, and `tools/tick.py
ISSUE` ticks a cleanup follow-up's functions that have names on `main`.

`make` must end with `build/langimg.bin: OK` and `build/sces.bin: OK`
(`sha1sum` translates the "OK" in other locales). With your copy of the game in `iso/`, `make disc` rebuilds the disc and
compares every track (docs/disc.md).

### No new inline asm

The code is what the game's developers would have written: C++ classes,
methods, operators and plain C, no inline asm. `tools/asm_count.py --check`
(in `make check` and `tools/verify.sh`) counts every `__asm__` and `asm(` in
`src/`, `include/` and `lib/psyq/include/` (statements, register variables, asm-labelled second
declarations) and fails when the count is above `config/asm_count.txt`. The
count only goes down: when a change removes some, run `tools/asm_count.py
--update` and commit the lower number. A method is called as a method, not
through a C declaration labelled with its mangled name; moving asm into a
macro or a header is still asm.

### Code style

The C and C++ in `src/`, `include/` and `lib/` are formatted by
clang-format with LLVM's style as it is: `.clang-format` is `BasedOnStyle:
LLVM` and nothing else. `.clang-format-ignore` lists what's left
as it is: the third-party code, Sony's libraries' modules adapted from
psy-q-decomp and dcb_decomp (`lib/psyq/src/`), kept as their authors wrote
them. clang-format's output changes from one version to the next, so the
project pins one, **21.1.8** (the devshell's; elsewhere `pip install -r
requirements.txt`, or set `CLANG_FORMAT` to that version's path):

```sh
tools/format.py                  # formats src/, include/ and lib/ in place
tools/format.py src/sces         # or only the files or folders given
tools/format.py --check          # what CI runs: fails on a file that isn't formatted
tools/format.py --check --base origin/main   # only the files changed since main
```

`git config core.hooksPath tools/hooks` makes git refuse commits with
unformatted code. Where a layout matters (a table aligned in columns),
wrap it in `// clang-format off` / `// clang-format on`.

clang-format sorts the `#include`s of each block, a block being the lines
between blank lines or comments, and that can change the build: GCC
writes a file's uninitialised globals in the order they were first
declared (chunk_46's .sbss), and a wrapper in `lib/psyq/<target>/` that
includes two modules in the object's order needs that order. Where the order matters, give those
includes a block of their own, with a comment saying why, rather than
turning the sort off. Otherwise formatting only moves whitespace and line
breaks; `make` still shows whether the bytes changed.

The reformat to LLVM's style (#102) is one commit, listed in
`.git-blame-ignore-revs`: `git config blame.ignoreRevsFile
.git-blame-ignore-revs` makes `git blame` look past it, and GitHub's
blame view does so by itself. To bring a branch from before the reformat
across it:

```sh
git merge <reformat>~1                      # main as it was just before the reformat
tools/format.py && git commit -am "format"
git merge -X ours <reformat>                # the reformat's lines are now the branch's own, formatted
git merge origin/main
```

### Named constants

Don't leave magic numbers where the value has a meaning: an opcode, a
state, a mode, a flag bit, an error code, a table's size. Name it.

- An `enum` is only for a set of related alternatives of one value
  (states, kinds, modes, commands, opcodes, results) or the bits of one
  flags field, in the class it belongs to, with `UPPER_CASE` names sharing
  a prefix: `ScriptOp::OP_ADD`, `ScriptOp::KIND_VARIABLE`,
  `Script::ERROR_UNSET`. Use a free `enum` only when no class owns it.
- Flag bits are enum values (`FLAG_X = 0x10`), tested as
  `m_flags & FLAG_X`.
- Everything else is a `#define` in the owner's header, the way the SDK
  writes its constants: a lone size, limit or count (`RACE_MAX_ENTRIES`),
  a magic word or file signature (`LZSS_MAGIC`), a hardware or GPU code
  (`GPU_POLY_FT4`), a mask or shift picking a part of a field, a scale, an
  address, a default value, the "none" of a field that holds a number or
  an index (a "none" among a set of alternatives stays in their enum). A
  count of an enum's alternatives is a `#define` too (`CAMERA_VIEW_COUNT`).
  A one-member `enum`, or one grouping unrelated values, is a set of
  `#define`s instead. A value that is an expression is in parentheses.
- A `#define`'s prefix is its owner's name in `UPPER_CASE`, with an
  underscore between the name's words and without a class-marking leading
  `C` before a capital: `COLL_FACE_EDGE_COUNT` (`CollFace`),
  `WORLD_VIEW_POOL_MAX_ITEMS` (`WorldView`), `MODULE_NAME_LENGTH`
  (`CModule`), `COBJET_NO_SLOT` (`Cobjet`). A free one takes its
  subsystem's (`GPU_`, `LZSS_`).
- Keep a field's type as it is: an enum constant is compared with or
  stored in the field (a `u16 m_op` stays `u16`), so the layout and the
  loads don't change.
- A value in an internal scale is written in the unit a person thinks in,
  through include/langimg/units.h's conversions: `FIXED(0.7)` (4.12 fixed
  point), `DEGREES(90)`, `REVS(1.0)`, `KMH(72)`, `SECONDS(4)`. Each folds
  to the same constant; use one only where it gives the value exactly, and
  add a new scale there (one header), with a comment on where in the code
  its scale comes from.
- Names come from what the code does with the value. If its meaning
  isn't clear, leave the number and say what's known in a comment.

### Warnings

Every compiler builds with `-Wall -Wno-uninitialized -Werror` (the
Makefile's `WARNFLAGS`), so the build has no warnings and a new one fails
it. `-Wuninitialized` is left out: these GCCs flag a variable set and read
under the same test, and only an initialiser the original doesn't have
would silence it. Fix a warning without changing a byte: the implicit
conversion written as a cast, the real type of a local, a prototype,
`UNUSED` (common.h) on padding or data the match needs. Where the original
returns whatever `$v0` holds (a function declared to return a value with no
return statement: the original wasn't built with `-Werror`), its object gets
`-Wno-return-type` in the Makefile. Where every
honest fix changes the code, silence that one site and say why in a
comment (a per-object `-Wno-...` in the Makefile is the last resort).

`make check` runs the formatting check, then a build from clean (with
its warnings as errors) and the comparison.

### Continuous integration

CI (`.github/workflows/build.yml`) runs on every PR, forks included, and
on `main`. The repository holds everything the build needs, so it needs
no secrets and no copy of the game:

- **Format and bookkeeping:** `tools/format.py --check` and
  `tools/chunks.py check`.
- **Build and compare:** `make compare` rebuilds both executables and
  checks them byte for byte, then `make NON_MATCHING=1 build`; the run
  summary shows `tools/chunks.py status`, and it draws the progress badges
  and report.

Don't merge a PR with a red check (GitHub can't enforce it on this
private repository's plan, so it's on the reviewer).

## Opening the PR

Say what you changed and what you left alone (and why), and that `make`
passed from clean. Link a write-up in docs/matching/ if there is one. Wait
for CI to pass. Reference the issue with `Refs #N`; use `Closes #N` only
in the PR that finishes it.

**Never write `close #N` / `closes #N` / `fixes #N` anywhere in a PR
description when you mean the opposite,** not even in "this does not
close #N". GitHub matches the phrase regardless of the negation and
closes the issue when the PR merges. Write "#N stays open" instead.

## If you're an AI agent

The process above applies to you exactly as written, and
[README.md](README.md#ai-assisted-decompilation) has the project's stance
on AI-assisted work.
