# Contributing

The matching decompilation has just started: both executables rebuild byte
for byte, but almost every function is still assembly. The code is split
into chunks of about 8 KB, and each chunk is a GitHub issue listing its
functions. Anyone, human or AI agent, can pick one up. This is the short
version; [docs/decomp.md](docs/decomp.md) has the detail.

## Finding something to work on

- Start from **[the open chunks](https://github.com/Almamu/MotoRacerWorldTour-decomp/issues?q=is%3Aopen%20is%3Aissue%20label%3Adecomp-chunk%20sort%3Acreated-asc)**
  (label `decomp-chunk`), oldest first.
- `langimg` is the game, `sces` the boot executable (both C++, GCC
  2.91.66).
- `library` marks the PsyQ library code at the end of each executable.
  Don't decompile it by hand: where Sony's own object is what's linked,
  `make sdk` links it (`tools/fetch_psyq.sh` first; docs/decomp.md,
  "Libraries"), and those functions count as done. What it can't link is
  adapted from open-source decompilations of PsyQ
  (docs/libraries.md, "Modules in C"). #97 tracks the rest.
- `cleanup` issues are for code that's already decompiled. Each game
  chunk has a follow-up (labelled `blocked` until its chunk issue
  closes), and #98 to #102 cover naming, headers, source files, data and
  code style across the whole tree.
- An issue already claimed in its comments is taken, unless the claim is
  old and nothing came of it; ask in the issue.

## Claiming work

- **Comment on the issue before you start**, saying what you're taking.
  Taking the whole chunk is preferred: its functions often belong to the
  same classes and share data, and one person sees them together.
- Taking a few functions is fine too. Name them in the comment so others
  can take the rest in parallel.
- If you stop partway, say so in a comment, with what's done and what's
  left.
- The checkboxes are ticked by `tools/chunks.py sync` once a function is
  decompiled on `main`; don't tick them by hand to claim.
- Two people picking the same function is a minor, self-correcting race:
  whoever's PR lands first wins, and the other rebases and drops it.

## Doing the work

Follow the per-function loop in [docs/workflow.md](docs/workflow.md),
every step, every function. In short:

- Replace the function's `INCLUDE_ASM` line in its chunk's source file
  (`src/<target>/`, or `lib/<library>/<target>/` for a library) with the
  code, where the line was, and delete its `.s` file under
  `asm/<target>/nonmatchings/<chunk>/` once it matches.
- **Every change must keep both executables byte-identical.** `make` must
  print `OK` for both. While you iterate, `tools/try_func.py <function>`
  compiles the chunk alone and shows what differs, without linking.
- **Check the compiler** when a function resists in ways that look
  structural: `tools/try_func.py <function> --gcc 2.91.66` (and
  `2.95.2`). Code that only matches with another compiler or flags than
  its executable's belongs in a library ([docs/libraries.md](docs/libraries.md)).
- **Parking:** a function you understand but can't match goes under
  `#ifdef NON_MATCHING`, with a comment saying what differs, and keeps its
  `INCLUDE_ASM` under `#else` and its `.s` file. A function you don't
  understand stays as it is: say so in the PR rather than guessing.
- **Stay in your chunk.** Each chunk is its own source file so parallel
  work doesn't conflict. The shared files are the headers in `include/`
  and `config/<target>/symbol_addrs.txt`: keep `symbol_addrs.txt` in
  address order and change only the lines you need.
- **Techniques:** [docs/matching_techniques.md](docs/matching_techniques.md)
  is what made the trickier functions match (build settings, source
  shapes, workarounds), each with its case. Read it before parking
  anything. Workarounds are spelled with their `include/match.h` macro and
  a comment saying what they fix.
- **Write it up** (docs/workflow.md, step 8), in the same PR: a new
  technique goes in docs/matching_techniques.md, your pass gets a file in
  [docs/matching/](docs/matching/README.md) (`issue-<N>-<slug>.md`: each
  function, what matched it or what's left, what you tried), and library
  findings go in docs/libraries.md.
- **Libraries** (`lib/`) have their own build settings; moving a chunk
  there is in docs/libraries.md.
- **Hand-written assembly** isn't decompiled: it becomes a source of its
  own, `src/<target>/<name>.s` (docs/decomp.md, "Hand-written assembly").
  Sony's (in the libraries' disassembly) is listed in
  `config/<target>/handwritten.txt` with a word on what it is.
- **Addresses:** the build is the original byte for byte, so a symbol's
  address in the build is the original's: `build/<target>.sym` (`make`
  writes it: `<address> <name>` per line), the ELF's symbol table or the
  link map (`build/<target>.map`) give it (README.md, "Symbols").
- **Names:** `tools/rename.py TARGET OLD NEW` renames a symbol everywhere,
  `tools/rename.py field FILE STRUCT OLD NEW` a field (docs/decomp.md,
  "Renaming"). C++ functions take their GCC 2.95 mangled names
  (docs/decomp.md, "C++ names"). Rename only what you understand. An
  honest placeholder (`TrackReset`, `D_800C4A10`, `m_04`) is better
  than a wrong name.
- **Headers:** classes and declarations shared by several chunks go in
  `include/<target>/`, one header per class or subsystem (e.g.
  `include/langimg/cobjet.h`), not in the chunk file; a library's in
  `lib/<library>/include/`.

### Verification

Work on a branch and open a PR; nothing goes to `main` directly. Before
every PR, from clean:

```sh
make clean && make
make NON_MATCHING=1 build    # parked C has to keep building and linking
tools/format.py --check      # clang-format (tools/format.py fixes it); `make check` runs it and a build from clean
tools/chunks.py check        # every INCLUDE_ASM has its .s, no stale .s, asm/ up to date
tools/chunks.py status
```

`tools/verify.sh` runs all of it from clean (with `make sdk` and `make
shift`), one line per check. For cleanup work, `tools/dropunused.py FILE`
drops the declarations a file makes and never uses, and `tools/tick.py
ISSUE` ticks a cleanup follow-up's functions that have names on `main`.

`make` must end with `build/langimg.bin: OK` and `build/sces.bin: OK`
(`sha1sum` translates the "OK" in other locales). `status` should show
your functions as done. If you touched the library code or its names,
`make sdk` too (after `tools/fetch_psyq.sh`).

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
renames a module's functions (`names.h`) or includes two modules in the
object's order needs that order. Where the order matters, give those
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

### Warnings

Every compiler builds with `-Wall -Wno-uninitialized -Werror` (the
Makefile's `WARNFLAGS`), so the build has no warnings and a new one fails
it. `-Wuninitialized` is left out: these GCCs flag a variable set and read
under the same test, and only an initialiser the original doesn't have
would silence it. Fix a warning without changing a byte: the implicit
conversion written as a cast, the real type of a local, a prototype,
`UNUSED` (common.h) on padding or data the match needs, `RETURN_V0()`
(match.h) where the original returns whatever `$v0` holds. Where every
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
  summary shows `tools/chunks.py status`.
- **Build with Sony's libraries:** `make sdk` (it downloads them; cached).

Don't merge a PR with a red check (GitHub can't enforce it on this
private repository's plan, so it's on the reviewer). Changes to `config/<target>.yaml` or the
symbols need a re-split with your copy of the game (docs/decomp.md);
`tools/chunks.py check` fails until the regenerated `asm/` and its stamp
are committed.

## Opening the PR

Say which functions you decompiled, which you parked and why, and which
you left alone, and that `make` passed from clean. Link the write-up in
docs/matching/. Wait for CI to pass. Reference the issue
with `Refs #N`. Use `Closes #N` only in the PR that decompiles every
function of the chunk; parked functions keep the issue open.

**Never write `close #N` / `closes #N` / `fixes #N` anywhere in a PR
description when you mean the opposite,** not even in "this does not
close #N". GitHub matches the phrase regardless of the negation and
closes the issue when the PR merges. Write "#N stays open" instead.

## If you're an AI agent

The process above applies to you exactly as written, and
[README.md](README.md#ai-assisted-decompilation) has the project's stance
on AI-assisted work. Claude Code sessions can use the
[`match-chunk` skill](.claude/skills/match-chunk/SKILL.md): it takes an
issue number, claims it, works through its functions, verifies and
prepares the PR.
