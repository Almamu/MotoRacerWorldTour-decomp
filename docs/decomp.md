# Matching decompilation

Goal: source that compiles to the exact bytes of the game code
(`data\LANGIMG.DAT`) and the boot executable (`SCES_030.37`). Both rebuild
byte for byte today; each function starts as disassembly and moves to C++
or C as it is decompiled.

What git holds and what it doesn't:

- **Tracked:** everything the build needs. The source (`src/`: the C and
  C++, and the code the original wrote in assembly, `src/<target>/*.s`,
  "Hand-written assembly"); the disassembly of every function not
  decompiled yet (`asm/<target>/nonmatchings/<chunk>/<function>.s`), so
  what's left is visible in the tree (a function is done when its `.s`
  file is gone and its chunk's source has C for it); splat's disassembly
  of the libraries' data (`asm/*/data/`). Neither executable links with a
  linker script ("Linking"). `make` builds both executables
  from the repository alone and checks them against
  `config/checksums.sha1`.
- **Not tracked:** the disc (`iso/`) and the files extracted from it
  (`extracted/`), the compilers (`tools/gcc-*/`), Sony's libraries
  (`tools/psyq/`) and the build.
- **Re-splitting** (after changing `config/<target>.yaml` or
  `config/<target>/symbol_addrs.txt`) needs your copy of the game in
  `extracted/`: `make split` (or `make`) runs splat then, rewrites `asm/`
  and stamps `asm/<target>.stamp`; commit what changed.
  Without the originals the tracked outputs are used as they are, and
  `tools/chunks.py check` fails until someone re-splits.

## Compilers

| Code                          | Compiler                           | Language |
|-------------------------------|------------------------------------|----------|
| `LANGIMG.DAT` (`src/langimg`) | GCC 2.91.66, PlayStation build | C++ |
| `LANGIMG.DAT`'s sound engine (`lib/sound`) | GCC 2.91.66, PlayStation build | C++ (or C) |
| `SCES_030.37` (`src/sces`)    | GCC 2.91.66 (egcs 1.1.2), PlayStation build | C++      |
| Sony's libraries in both (`lib/psyq`) | not identified yet ([libraries.md](libraries.md)) | C |

Both compilers are the `-psx` builds from
[decompals/old-gcc](https://github.com/decompals/old-gcc), run at `-O2`,
and PsyQ's assembler behaviour is emulated by
[maspsx](https://github.com/mkst/maspsx) (through `tools/maspsx_plus.py`).
Both use GCC's default split addresses. The game uses `-G8` and
`-fmove-all-movables -fwritable-strings` (its `-G0` files
`-fmove-all-movables`), with a few exceptions
([source_files.md](source_files.md), "One command line"); the boot
executable `-G0` and `-fsigned-char`: it never addresses anything through
`$gp`, and with `-G8` its global loads come out as single assembler
macros instead of the split `%hi`/`%lo` pairs it has. The full table of
settings, and the evidence for each, is in
[matching_techniques.md](matching_techniques.md), "Compilers and flags";
the libraries' own settings in [libraries.md](libraries.md).

### The game: GCC 2.91.66

- **GCC 2.x C++.** Vtables use GCC 2.x's layout without thunks: 8-byte
  entries `{s16 delta, s16 index, void *pfn}`, with a null first entry
  because there is no RTTI. The vtable pointer is the last field of the
  class (`Cobjet` + 0x50). A destructor takes GCC 2.x's hidden "in charge"
  argument and calls `__builtin_delete` when bit 0 is set.
- **No exceptions, no RTTI.** Constructors have no exception-region cleanup
  code and vtables have no type_info entry (but chunk_52's `Display::Display`).
- **2.91.66.** `Cobjet`'s constructor and destructor were first matched with
  2.95.2 (2.7.2 and 2.8.x restore `$ra` after the body's last instructions,
  the game schedules the `lw $ra` first), which led to the game being taken
  for 2.95.2's, its plain functions for 2.91.66's. Every source of the game
  now matches with 2.91.66, the classes included; 2.95.2 changes chunk_02,
  02a and 02d throughout
  (docs/source_files.md, "One command line").
- **Small data.** Small globals are `$gp`-relative (`$gp` = 0x800C46F0, set
  by the entry point), so the default `-G8` is used.

### The boot executable: GCC 2.91.66

`Crc32` (`src/sces/system.cpp`) compiles to the original instructions,
registers included, only with 2.91.66. With the same source, 2.95.2 adds
two instructions and picks other registers, and 2.7.2 and 2.8.x differ
throughout. (`StrUpper`, tried first, compiles the same way
under every candidate, so it couldn't tell them apart.) The game's copy
of the same routine (`Crc32`) is slightly different code, so the
boot executable wasn't simply linked from the game's objects.

It's C++ too: a global object (`gPictureBuf`, placeholder class `CPair`)
is built and destroyed by the initialiser and finaliser GCC writes for
static objects, and its destructor takes the in-charge flag. GCC 2.91.66
writes the finaliser first, the original has the initialiser first
(`PictureBufStaticInit`, then `PictureBufStaticFini`, the end of `chunk_01`), so the two
are spelled out and the object is defined as plain storage. The free
functions are declared `extern "C"` in `include/sces/*.h` only to keep
their placeholder names plain.

The VLC decoder at 0x801365F8-0x80136B4C is hand-written assembly (it
counts leading zeros with the GTE, the game has the same code), so it's
assembly source, an object of its own (`src/sces/vlc.s`, with its data;
"Hand-written assembly").

The movie player is Sony's `cd/MOVIE` sample (in the runtime library
releases, `psx/sample/cd/MOVIE/TUTO*.C`) adapted, and its functions keep
the sample's names (`strSync`, `strNextVlc`, `strKickCD`, ...).

### Libraries

Code built apart from the executable it's in (Sony's PsyQ libraries, the
game's sound engine) lives in `lib/`, with its own build settings: see
[libraries.md](libraries.md), which also covers PsyQ's names and
`make sdk`.

## Setup

Tools come from the Nix devshell in `flake.nix` (`nix/devshell.nix`):
mipsel binutils, splat, spimdisasm, rabbitizer, m2c and objdiff. Enter it
with `nix develop`, or put `use flake` in a local `.envrc` (git-ignored)
and run commands through `direnv exec .`. Then:

```sh
make setup   # tools/gcc-2.95.2-psx, tools/gcc-2.91.66-psx and tools/gcc-psyq-gnu (checksummed downloads), the maspsx submodule
make         # split with splat, build, compare with config/checksums.sha1
make NON_MATCHING=1 build   # use the C of parked functions instead of their asm
tools/fetch_psyq.sh && make sdk   # optional: Sony's own library objects, see "Libraries"
make disc    # optional: the whole disc image, with your copy of the game in iso/ (disc.md, "Building the disc")
```

`make objects` only compiles `src/`. Without the Nix devshell,
`pip install -r requirements.txt` gives the Python tools (and
clang-format), and the Makefile also finds Debian/Ubuntu's
`binutils-mipsel-linux-gnu` (or set `CROSS`). CI runs the same build on
every PR (CONTRIBUTING.md, "Continuous integration").

With the game in `extracted/`, `make` reruns splat when `config/*.yaml` or
`config/*/symbol_addrs.txt` change. Objects are rebuilt when their source,
a header, an included `.s` file (`as --MD` lists those) or the compile
flags change.

## Chunks

Each executable's code was split into chunks of about 8 KB, cut at
function boundaries, so several people (or agents) could work at once
without touching the same file. The chunks were not the original source
files: once the code was decompiled, they were re-cut into them (#100).

- The executable's own code was `chunk_NN`: `src/langimg/chunk_00.cpp` to
  `chunk_74.cpp`, `src/sces/chunk_00.cpp`, `chunk_01.cpp` and `chunk_01b.cpp`
  (all C++). Each source is now one original file (or one object of one, where
  its parts need other flags), named after what it holds:
  [source_files.md](source_files.md) has the table, the evidence, and ("The
  files' names") where each old chunk went. The issues, the matching
  write-ups (docs/matching/) and older comments use the old names. The sound
  and CD audio libraries' sources (lib/, docs/libraries.md) keep their
  chunks' names.
- `lib_NN` is the library code after it: `src/langimg/lib_00.c` to
  `lib_07.c`, `src/sces/lib_00.c` to `lib_10.c`.
- The chunk list is the subsegment list in `config/<target>.yaml`. Each
  chunk also owns the `.rodata` its functions use (strings, jump tables),
  so a function's strings and jump tables move with it when it is
  decompiled. They are in the function's `.s` file, or in an
  `INCLUDE_RODATA` when several functions share them.

Each chunk has a GitHub issue (label `decomp-chunk`) listing its
functions; see [CONTRIBUTING.md](../CONTRIBUTING.md). `tools/chunks.py`
reports progress and maintains those issues:

```sh
tools/chunks.py status            # functions and bytes done, per chunk with any done
tools/chunks.py status --all      # every chunk
tools/chunks.py issues /tmp/i     # each chunk's issue title and body, as files
tools/chunks.py sync              # tick the functions done since, in the open issues
tools/chunks.py cleanup-issues /tmp/c --naming 98 --headers 99   # the per-chunk cleanup follow-ups
```

### Progress

The README's two badges count bytes of code, over both executables:

- **matching**: functions that rebuild byte for byte from source (C, or
  the hand-written assembly in `src/<target>/*.s`), plus the library
  functions matched by Sony's own objects (`make sdk`) and Sony's
  hand-written asm (`config/<target>/handwritten.txt`);
- **non-matching**: those plus the parked functions, whose C builds with
  `NON_MATCHING=1` but doesn't match yet.

`tools/chunks.py badges DIR` draws them (after `make sdk`, or the Sony
functions count as not done). CI draws them on every run and, on `main`
once every check passed, replaces the single commit of the `badges`
branch with them.

The matching count also goes out as a progress report in
[objdiff](https://github.com/encounter/objdiff)'s `report.json` format,
which progress sites read. `tools/chunks.py report FILE` writes it
(after `make sdk`, as for the badges). It has one unit per chunk, with
its functions (matched, or not) and its source file, and the categories
`langimg` and `sces`, each split into `_game` and `_lib`. A chunk is
complete when all its functions match.

The parked functions go in the fuzzy match, at how close their C comes.
Each chunk with any is compiled with `-DNON_MATCHING` (the Makefile's own
command, as `tools/try_func.py` does). Each parked function is compared
with its `.s` file, the two aligned first so that one extra or missing
instruction costs one, not everything after it. Relocated operands are
ignored, as in `tools/try_func.py`. A function scores the instructions
in common over the longer side, and the report's fuzzy match weighs those
scores by size. It sits between the matching badge and the non-matching
one, which counts the parked functions whole.

CI writes the report on every run and uploads it as the `eu_report`
artifact (objdiff's `<version>_report`, for the European version). The
sites read it from the successful runs on `main`:
[decompilati.onl](https://decompilati.onl) through its GitHub App
(https://github.com/apps/decompilati-onl), and any other site that reads
decomp.dev-style `<version>_report` artifacts the same way. No secret is
needed.

## Decompiling a function

The loop for one function (read, write, compare with
`tools/try_func.py`, shape, permute, match or park, write up) is
[workflow.md](workflow.md); what makes code match, technique by
technique, is [matching_techniques.md](matching_techniques.md), with the
passes behind them in [docs/matching/](matching/README.md).

In short: replace the function's `INCLUDE_ASM(...)` in its chunk with the
code, where the line was (functions stay in address order), compare
until it matches, delete its `.s` file, and `make` (both lines `OK`). A
function that's understood but doesn't match after a real effort is
**parked**: its C goes under `#ifdef NON_MATCHING` with a comment saying
what differs, its `INCLUDE_ASM` under `#else`, and its `.s` file stays.
`make NON_MATCHING=1` builds the C instead; the result differs from the
original only in those functions. `tools/rename.py` renames a symbol
or a field everywhere once its name is known ("Renaming" below).

Most data is still in splat's disassembly. A decompiled function refers to
a global by the symbol splat gave it (`extern u32 D_800C4A10;`, or a name
from `symbol_addrs.txt`), declared in a header with its real type (a small
one is then reached through `$gp`).

Chunks are taking their data over, literals first. langimg's game code was
built with `-fwritable-strings` (its strings are `.data`, and identical
ones within a file aren't merged), so a chunk built with that flag emits
its literals into its own data, in source order, and an `.sdata`
subsegment in `config/<target>.yaml` (`[offset, .sdata, chunk_27]`, between
the disassembled blocks, which are named `sdata_<address>` after where
they start, segment type `sdata`) links them at the original's address.
The per-file data is the small data, `.sdata`, from 0x800C46F0 ($gp;
"Linking"); what comes before it (chunk_01b, the game's `-G0` files', the
PsyQ libraries') is `.data`. The chunk's data then has to be exactly the
original's bytes there, in order. The first was chunk_27's
(`CModuleMenuStart`'s fourteen strings at 0x800C5994).

- **Flags.** Such a chunk gets `-fwritable-strings` in its `_CFLAGS`.
  With `-G8` GCC puts a literal or a variable of 8 bytes or less in
  `.sdata` and the rest in `.data`, but the original has each file's data
  in one section, small and large in source order (chunk_14's `"%d KMH"`
  among the longer strings): maspsx_plus.py's `--data-as-sdata`, which
  every game object takes (the Makefile's `langimg_MASPSXFLAGS`; not
  chunk_01b and the `-G0` files), writes GCC's `.data` as `.sdata`. A named
  small variable stays small data for the `$gp` test (subject to
  `--small-externs`), a literal doesn't (the original reaches them with
  `lui`/`addiu`). Not every chunk: chunk_72c
  and chunk_73 (the memory card) have their strings in `.rodata`, and so
  do the last functions of chunk_71 (`"\\MR3.DAT;1"`) and chunk_72, which
  come from such a file: the flag moves those into the data too (`make`
  fails, the chunk's data comes out longer than its range).
- **Initialized globals** are emitted where they're defined, between the
  literals of the functions around them, so a table goes before the first
  function after it in the data (chunk_56's `D_800C8AC4`).
  A chunk with no literals of its own in the run defines its tables at the
  end of the file, after the functions, which keep reading them through
  their declarations. Where a function reads a table through a smaller
  declaration (`extern int gTrafficPatternCars;`, for an unsplit `la`), the table
  is defined under a second name, `int gTrafficPatternCars_tab[5]
  __asm__("gTrafficPatternCars") = {...};` (chunks 48, 53, 58, 67); an unsized
  `extern int x[];` can simply be completed (chunk_65's `gSubdiv*`).
- **Who defines a global** is told by where it sits, not by who reads it:
  the data between two of a chunk's own is that file's too. lib/sound's
  engine globals (0x800C46F0-0x800C48D0, read by chunks 00, 00b and 01 in
  no order) are chunk_00's; chunk_02b's and chunk_02d's words are chunk_02d's
  (one file, docs/matching/issue-3-langimg-chunk02.md); the fonts' table
  `gFontTable`, between chunk_55's font settings, is chunk_55's.
- **Four colours mark where a file's data starts.** The words `0xFF4040,
  0x4040FF, 0x40FF40, 0xA0A0A0` appear eight times in the small data
  (0x800C48D0, 0x800C5E18, 0x800C675C, 0x800C6AB8, 0x800C6AE0,
  0x800C7F94, 0x800C8D0C, 0x800C8D44) and nothing reads them: a header's
  `static` table, which GCC 2.91 writes out even unused, where it's
  defined, so before anything of the file's own (chunk_62's test: an
  unused static emitted in place). Each copy is the start of an object:
  what precedes it is the previous file's (its last globals, then its
  vtables, as GCC writes those at the end). So chunk_01's data starts at
  0x800C48D0 (the colours, then its strings), chunk_38's at 0x800C6AE0
  (its name, `gMr3CurMotoXItem`, ends chunk_37b's); each defines `static int
  sColours[4]` first. The others say the same for files not yet split
  so: chunk_46's run starts at 0x800C7F90 with `gSceneSoundPlayer`, which
  by the colours at 0x800C7F94 is the last global of the file before
  (chunk_45c's, whose run ends there); chunk_60b's `D_800C8D0C` (chunk_60's then) is the
  colours, so the next file starts there; `gRace` (0x800C5E14) is the last global of
  its file; one starts at 0x800C675C (chunk_32's word after it); and
  0x800C8D44 starts a file that holds `gRndSplitLength`,
  chunk_65's tables and `gScreen` and `gVrm`: chunk_65 and the old chunk_66 are
  one file, one source now (chunk_66 matches with chunk_65's flags).
- **A name inside a global** (`gFontColourG`, `gFontColour`'s second byte,
  read alone through `$gp`) can't be defined in C beside the word: it's a
  second name, `SECOND_NAME("gFontColourG", "gFontColour + 1")` (match.h).
- **A table of function pointers** (chunk_53's drawers) is `void *x[] =
  {(void *)ModelDrawF3, ...}`, the functions declared `extern "C"` where
  the file doesn't already.
- **A string read twice but stored once** is one object, not two literals:
  a named `char x[] = "...";` (chunk_22's `gPageListName`, chunk_69's
  `gMenuBdVitesseName`), or a block-scope `static char` for the function that
  reads it. A literal in an inline function is one object for all its
  inlined copies, written out at the first (chunk_69's `Time69`, four
  calls, its two formats once each).
- **Strings in tables.** A table's literals are written out just before
  it, but a string in a table twice, or in two tables, is one object there:
  that table's strings are named arrays defined before it (chunk_70's
  `gMenuHooks`, chunk_45c's sound names). Vtables are data too, written at
  the end of the file: a table of `{0, 0, fn}` entries in C (chunk_58,
  chunk_46).
- **The map**, what's converted and what's left, and the tools that list
  who uses each label (`tools/data_map.py`) and draft and place a chunk's
  data (`tools/data_own.py`): [data_map.md](data_map.md).
- **What a segment can't cover.** An object's `.data` is one run, so a
  chunk owns one contiguous range. Where the original files don't follow the
  chunks (chunk_26 and chunk_27 interleave, and so did chunk_38 and chunk_39,
  one file now), the chunk whose range it is defines the other's data at its
  place (chunk_26 holds chunk_27's tables).
- **The data before the libraries'** (0x800B8734-0x800BCF5C) isn't the
  chunks' per-file data: it's the `.data` of the files built with `-G0`
  (no `$gp` in their code, their strings in `.rodata`), in link order: the
  CD audio library's (lib/cdaudio's cdaudio.cpp), then the game's rumble
  (chunk_44b), display frame (chunk_52), game state (chunk_71b), memory
  card (chunk_73), timer (chunk_74b) and what follows it (chunk_74c). Each is built with `-G0` and
  maspsx_plus.py's `--space-to-bss`, its `.data` a segment of its own
  (docs/data_map.md, ".bss", has how the files were found). The CD audio
  library's starts with four words nothing reads (0x800B8734-0x800B8744).

A chunk is an 8 KB split, so one chunk can hold the code of several
original files, which didn't always declare a global the same way: one
read it through `$gp`, another as a plain global. When one chunk needs the
same global both ways (it's one of the chunk's `--small-externs` for most
functions, but one reads it with `lui`/`lw`), the second form goes through
a second name for the same address, given in the chunk's source with
`include/match.h`'s `SECOND_NAME` (the assembler's `.set`, so references
to it are relocations against the real symbol and the link needs no
script for it): `extern int gBikeSuffix_far;` and
`SECOND_NAME("gBikeSuffix_far", "gBikeSuffix");` in chunk_27a (the old chunk_28) for the
functions that need it. The same gives the names GCC calls a function by
where it has another (chunk_51's `__throw`) and a
byte inside a word (chunk_55's `gFontColourG`, `"gFontColour + 1"`).
splat's own lists of the names it saw referenced but not defined
(`undefined_syms_auto.txt`, `undefined_funcs_auto.txt`) are turned off
(`create_undefined_*_auto: False`): they pinned at fixed addresses symbols
the objects define, overriding them. A number splat would take for an
address (a count, the BIOS's low memory) is `ignore:true` in
`symbol_addrs.txt`, and a number in the asm kept by hand.

### C++ names

The game is C++, built with GCC 2.91.66's g++, and its methods have GCC 2's
mangled names in `symbol_addrs.txt`: `__6Cobjet` (constructor),
`_._6Cobjet` (destructor), `Set__5CNamePCc` (`CName::Set(const char *)`),
`_vt.6Cobjet` (vtable). The executable is stripped, so these names are
labels we choose, like a function's name: an invented class name changes no
byte. So a class's functions are written as its methods whatever its name
(#1471):

- **Class names.** The game's own where it shows them (its class table,
  chunks 27-28: `Cobjet`, `CobjetMotoHumain`, `CanimMove`, ...), otherwise a
  name from what the class does (`MotoBase`, `MotoAi`, `Motor`, `Ease`,
  `CollPos`), which its header says is a placeholder. An honest placeholder
  still beats a wrong name.
- **Methods.** A function on a struct, `MotoBaseReset(MotoBase *o)`, is the
  method `void MotoBase::Reset()` (`Reset__8MotoBase`), called as
  `o->Reset()`: GCC compiles it as it did the function, with `this` in `$a0`.
  The object must be the first argument, as argument order is register order:
  `MotorApplySetup(MotorConfig *c, int i, Motor *m)` is the config's
  `MotorConfig::ApplySetup(int i, Motor *m)`. A function that steps its
  object (the passes over the ring of AI bikes, `m = m->m_next`) is a static
  method taking it (`static void MotoAi::Speeds(MotoAi *m, ...)`): `this`
  can't be assigned, and a copy of it (`MotoAi *m = this;`) can change the
  register allocation (Speeds's `$s0` and `$s1` swap). A method that doesn't
  give the function's code stays a plain or static function with a comment
  (`MotoBase::ResetDrive`, whose workaround steps its pointer). A name that
  another class in the chain also has is called qualified
  (`MotoBase::Reset()` from MotoAi's).
- **Inheritance.** A class whose layout starts with another's derives from it:
  `MotoBase` from `Cobjet`, `MotoAi` and `CobjetMotoHumain` from `MotoBase`.
  The base's fields keep its names (`Cobjet::m_pos` where the bike has its own
  `m_pos`).
- **Constructors and destructors.** GCC 2.91's are the game's: a constructor
  calls the bases' and the members' constructors, stores the vtable pointer
  and runs its body, returning `this`; it allocates nothing (`new X` calls
  `__builtin_new`, then the constructor). A destructor stores the vtable
  pointer, runs its body, then calls the members' destructors (with 2) and
  the base's with the flags it was given, and the root class's deletes
  (`if (f & 1) __builtin_delete(this)`; `CollPos`'s empty destructor is just
  that). So a plain `XInit(X *o)` and `XDelete(X *o, int f)` of that shape
  are a real constructor and destructor (`MotoBase`, `MotoAi`,
  `CobjetMotoHumain`, `CollPos`, `Ease`); a caller not converted yet calls
  them by their symbols (`DisplayTable *DisplayTableCtor51(DisplayTable *t)
  asm("__12DisplayTable")`). A constructor's member initializer gives a store
  before the members' constructors (`DisplayBase() : m_2C(0x800)`). An inline
  constructor is inlined into `new` (`Screen`'s, its lens set up, then
  `Init`), as a stand-in class's was.
  **Declare classes outside `extern "C"`**: inside it GCC 2.91 drops a
  destructor's calls to the members' and base's destructors (and an empty
  one's delete flag test).
  A static object built by its file's users' counter (`if (++users == 1)`:
  `gTimer`, `gModuleRunner`, `gWorldViews`) keeps a real constructor and
  destructor: its definition is storage only (`int gTimer_def[sizeof(Timer) /
  4]`, so GCC writes no static constructor of its own), the counter calls the
  constructor by its symbol and the destructor explicitly (`gTimer.~Timer()`,
  which passes 2).
- **Virtual functions.** Real `virtual` methods where the vtable's entries
  are the class's (`MotoBase`'s destructor and `Bounce`), so the calls
  through it are C++ (`delete b->m_bike`, `m->Bounce(n, 0x666)`). The
  vtables stay `VtEntry` tables (below): the class's header has `#pragma
  interface`, and the table names its entries by their symbols
  (`void MotoBaseBounceVt(MotoBase *o, Vector3 n, int k)
  asm("Bounce__8MotoBaseG7Vector3i")`), a method's address not being a
  function's.

What stays free functions, each with its reason in its header (#1471):
the math library on `Vector3`, `Quaternion` and the SDK's `MATRIX` and
`SVECTOR` (vecmath.h); functions taken by address into tables (the script's
and the menu pages' handlers bound by name, the face drawers of
`gModelDrawByKind`, the scene's key handlers); functions over an array or a
global rather than one object (`HudTextFirstUnused`, the angle cache,
`SceneSoundsSetup`); functions whose object isn't the first argument
(`CobjetScreenPosition`, `TrackPointsAround`). Constructors that stay plain
`Init` methods or plain functions: where the original stores a vtable field
before a member's set-up (`Rumble`, `ModelMesh`, the bike sounds), where a
destructor doesn't store the vtable pointer as GCC's would
(`CanimMoveCamera`, `CobjetCameraMotion`, `CobjetLightMotion`, `OtBuffer`),
where a static object is built by its file's users counter (plain storage,
the constructor called by its symbol: `gDisplayTable`, `gHudTexts`, the world
views, the module runner), and the modules' and the HUD items' virtual
functions, whose vtable pointer is an ordinary field (the HUD items' at 0x0C,
where GCC can't put one; the modules' read as data and stored as a small
address).

The mangled names come from the build: `nm build/langimg.elf` after `make`,
each at the address of the old name in `symbol_addrs.txt` (which stays in
address order). For reference: `Name__<length><Class><arguments>`, the
arguments `i` int, `Pi` int *, `PUc` unsigned char *, `P5Track` Track *,
`G7Vector3` a Vector3 by value, `T1` the first argument's type again; a
static method's are its explicit ones; `__<length><Class>` the constructor,
`_._<length><Class>` the destructor. `INCLUDE_ASM` takes any of these names,
dots included.

### Vtables

The vtables are data: each is a `VtEntry` table (`include/langimg/vtable.h`,
`{0, 0, 0}` then `{0, 0, fn}` per entry) at the end of the file that owns it,
under its mangled name (`_vt.6Cobjet` in chunk_02a, canim.cpp's five), and
`cobjet.h` and `canim.h` keep `#pragma interface`, so GCC doesn't emit them
from the classes. GCC can't write them with the game's bytes:

- **The section.** GCC 2.91.66 writes a vtable to `.rdata` (checked: without
  the pragma chunk_02a, which defines `Cobjet::~Cobjet`, emits `_vt.6Cobjet`
  in its `.rodata`, and langimg no longer matches). The game's `-G8` files have
  theirs in their per-file data, among their strings and globals
  (`_vt.6Cobjet` at 0x800C4978, after chunk_03's three). Only the display's
  (chunk_52, a `-G0` file) is `.rodata`, and it is a table too.
- **The order.** GCC writes a file's vtables at its end in the reverse order
  of the classes' definitions (checked with five classes shaped like
  canim.h's: `V, S, MC, M, B`); canim.cpp's are CanimBase, CanimMoveCamera,
  CanimMove, CanimSide, CanimVertex, which no definition order gives.
- **The entries.** Some destructors are plain functions under their mangled
  names (CanimMoveCamera's, CobjetCameraMotion's and CobjetLightMotion's
  don't store their vtable pointer, which GCC's destructors do), so GCC's
  tables would name other entries.

The code reads every vtable through the same type: `VtEntry`'s function is
typed for the commonest call, on the object alone, and every other call casts
it to the type it was matched with (the result's type changes the registers
even when it's ignored): the display's entries `int (*)(void *, int)`, the
ordering tables' `u_long *(*)(void *)`, the bike sounds' `void (*)(void *)`.

Without the pragma GCC also writes, in every file including the header, the
vtables and synthesized destructors of the subclasses that declare no
destructor (`_vt.9CanimMove`, `_._9CanimMove`, ...), which the tables
already define.

### Renaming

`tools/rename.py` gives a placeholder its name everywhere at once. Names
are byte-neutral, but a missed spelling breaks the link or, worse, the
match, so don't rename by hand:

```sh
tools/rename.py langimg func_8008D168 AnimChannel::TreePositions
tools/rename.py langimg --map names.txt --section "The animated models"
tools/rename.py field src/langimg/anim.cpp Anim62 m_04 m_model
tools/rename.py field --map fields.txt
```

A **symbol** rename (lines of `OLD NEW [ADDRESS]` in a `--map`) changes
its line in `config/<target>/symbol_addrs.txt`, or adds one in address
order in the section whose heading has the `--section` text (without it,
the section of the nearest symbol below, which is often the wrong one).
It replaces the word (a member access `gTimerNow.m_t`, a cast or an asm
string included, but not a piece of a mangled name like `_vt.6Cobjet`;
`tools/rename.py selftest` checks these) in the target's sources and headers (the
hand-written `.s` files among them), in `handwritten.txt`, in `docs/`, in `asm/` (what splat
regenerates), and in the Makefile, and moves a function's `.s` file. The Makefile matters: each chunk's
`--small-externs` list names the globals it reaches through `$gp`, and a
renamed global missing from its list is reached with `lui` instead, which
changes the size of the code (#767 was 0x18 bytes off). Then `make`: with
the game in `extracted/` it re-splits, which should change nothing but
`asm/<target>.stamp`; commit that too.

A **field** rename (lines of `FILE STRUCT OLD NEW`) goes through clangd,
so only `STRUCT`'s member changes, not every other `m_04`. `FILE` is
where the struct is declared; a header's struct is renamed in every chunk
that uses it (clangd indexes the tree first, into `.cache/`). A member of
an anonymous union in the struct is renamed like any other. clangd's index
knows a field by its struct's name, so it takes two chunks' own `struct
Run36`s for one: the tool edits only `FILE` and, for a header, the files
that include it, and says which it left. A file changed since the index was
built (an earlier rename's) makes clangd refuse the rename; the tool opens it, so
clangd indexes it again, and retries. The tool
writes the `compile_commands.json` clangd reads (both git-ignored;
`tools/rename.py compdb` writes just that, for an editor). clangd parses
the chunks with `NON_MATCHING` defined, so parked C is renamed, but code
under `#else` or `#if 0` isn't: check those, and build both ways. A long
`--map` can still leave a few uses behind. In #877, `m_14F` was missed in
chunks 14-15, and `m_DC`/`m_E0` in parked C. The build's "has no member
named" errors list what's left.

**A chunk's copy of a function.** A function defined in a header (inline,
or static) is compiled into each of the original files that use it. So the
same code turns up at several addresses, one per original file, and a
chunk can hold its own copy of another chunk's function. For example,
chunk_08's two small functions are the same as chunk_64's two, side by
side in both: a rotation matrix from an `SVECTOR`'s angles and an
three shorts from a `Vector3`.

These copies are named after the function, with the chunk's number added,
`<Name>_<chunk>` (`MatRotationSV_08`, `PosFromVec_07`):
- **One copy keeps the plain name:** the one named first. Where copies were
  already named apart, the lowest address's name wins (chunk_03's
  `MatRotationSV` over chunk_64's `RotMatrixFromAngles`, now
  `MatRotationSV_64`).
- **A second copy in one chunk adds a letter.** chunk_17 holds two copies,
  one for each original file in it: `_17` and `_17b`.
- **A copy is declared in the chunk that calls it,** not in a header, since
  it's local to its original file.
- **The number is the chunk that holds the copy,** not its callers'. An
  original file can span several chunks, so chunks 29 and 30 call chunk_31's
  `MatRotationSV_31`.

Copies also show where one original file ends and the next begins. A
function with the same code but another meaning isn't a copy: the class
table's trivial destructors, or two classes' constructors that both just
return `this`. To find copies, compare the functions' code with the
relocated fields masked.

### Headers

A class, struct, function or global is declared once, in its subsystem's
header under `include/<target>/` (#99), and the chunks include it:
`cobjet.h` (chunks 02-03's `Cobjet`, the scene's objects, its subclasses and the lists of them, `CobjetList`), `vector.h` (`Vector3`), `camera.h` (the camera and its lens,
`gCamera`, `LensUpdate`), `anim.h` (the animated models of chunks 62-64:
their models, channels, poses and tracks, and every function of the
subsystem), `backdrop.h` (chunks 64-65's backdrop, its models' faces) and
`render.h` (the world's renderer of chunks 65-66: its vertex and its state
in `$t9`), `frame.h` (the frame's packets and ordering tables, `OtBuffer`,
and the globals every drawing chunk shares) and `screen.h` (`Screen`, a view
drawn to, with its lens, its set-up and deletion, and chunk_65's layout of its rectangle and depth) and `display.h` (chunks 51-52's display: its
environments, packets, list of screens, flip and callbacks, and the holder
that makes it, kept in `gDisplayTable`), `script.h` (chunk_67's script evaluator and the expressions it runs), `module.h` (the modules of chunks
23-27: `CModule`, their base, chunk_24's `CModuleKeep` on it and its methods, the game menu's and the menu's modules, `CModuleGameMenu` (with its keys, `GameMenuKeys`) and `CModuleMenu`, their virtual functions as methods named by entry (`CModuleMenu::Frame`), and chunks 25-26's runner, `gModuleRunner`), `mr3.h` (`CModuleMr3`, the race's module, which `race.h`'s sorting takes, and `gRace`, the one running), `scene.h` (the scene the modules show, the menus' "UI manager" of docs/formats/sdf.md: `Scene`, its pages, their rules, events and named lists, the code bound to it by name, and chunks 20-23's functions on them) and `menu.h` (chunks 18-21's widgets: `Widget` and its actions' subclasses, their controls, lists and groups) and `menupages.h` (chunks 69-71's menus' pages: the tables of code bound to the scene by name, and the card pages' task, `CardTask`) and `vecmath.h`
(chunks 67-68's math library: division and square roots, matrices,
quaternions, random numbers and the vectors' operators on `Vector3`,
`MATRIX` and `SVECTOR`; a matrix's translation is passed as
`(Vector3 *)m->t`) and `strutil.h` (chunk_74's small library: strings
through a case-folding table, numbers and times as text, CRC-32, the speeds
in the units chosen) and `keyseq.h` (the cheats' button sequences) and
`archive.h` (chunks 71-72's CD reader and MR3.DAT: `Archive`, its entries,
`LoadFile`; chunk_65's direct reads of sectors, `CdReadRaw`, and the volume descriptor) and `memcard.h` (chunks 72b-73's memory card: its events, files,
saves, directory and slot) and `timer.h` (chunk_74's frame timer, `gTimer`,
and the clock) and `sdf.h` (chunk_74's SDF and DXR loaders) and `loading.h` (chunk_72's
start-up and loading screens, and `gVrmTable`, the VRAM bank's chunks the game uses by index: textures, fonts, palettes) and `dashboard.h` (chunk_04's dashboard: the rev counter's needle, the gear and the lights, which chunks 57-58 fill in) and `skidmark.h` (chunk_07's skid marks: a pool of nodes linked into marks, `gSkidMarks`) and `particle.h` (chunks 06-07's particles: their kinds, `gParticles`, emitted, moved and drawn, and the random fractions they're spread by) and `collision.h` (chunk_04's collision surface: its faces, their lookup, heights and walls, and `CollPos`, where a position is) and `race.h` (chunks 04-05's track: its gates, gate lists and racing lines, and
the race's places on it, `RacePos`; its entries, `RaceEntry`, whose drawn model and the
player of its tracks are anim.h's, its two shadows shadow.h's) and `gamestate.h` (chunks 71-72's game state,
`gGameState`: the settings and progress the menus edit, the player's bike setups, the
tracks' records, the race's seats, mode, points and ranks) and `vrm.h` (chunk_65's texture bank, the .Vrm loaded: `VrmLoad`, its chunks, `VrmFindChunk`) and `plane.h` (chunk_65's planes, `Plane`, and a point's distance from them) and `world.h` (the level's ground, SDF root 6: `World`, the race module's `m_world`, its grid's cells, sectors, blocks and mesh; chunks 60b-61's `WorldView`, each player's view of its sectors, `gWorldViews`, and the pools it keeps them in, `NodePool`, `PiecePool`, `IdTable`) and `frustum.h` (chunks 05-06's view frustum: its
planes on a camera's lens, culling and ground cells, and `gFrustum`) and `hud.h` (chunks
44-45's HUD: its items, texts and sprites, placed on a screen and moved, the
list of those shown, `gHud`, and the players' feeds of texts) and `sfx.h` (chunks
45c-47's sounds on lib/sound: its world, `gSndWorld`, the banks loaded, sounds
played and stopped, the volumes; and the engine's functions as the game calls
them, `sound.h`'s own declarations clashing with vecmath.h's) and `replay.h` (chunks
45c and 47's recorders of a bike's controls and of its path, `ReplayInput` and
`ReplayPath`, each on `bitstream.h`'s `BitStream`, chunk_65's bit stream: values of a
few bits packed into words) and `scenesound.h` (chunks 45c-46's scene's sounds: `gSceneSounds`,
its players' sets, the sounds playing and their voices) and `bikesound.h` (chunks
46-47's bikes' sounds: `BikeSound` and its two kinds, `gBikeSounds`) and `track.h` (the track's sections' points, race.h's `TrackPathPoint`: their edges and directions, a section's points, `TrackSection::Walk`) and `ease.h` (chunk_45b's eased value: `Ease`, a value moved towards its target, `Ease::Step`) and `rumble.h`
(chunk_44's pad vibration: `Rumble`, the pads' patterns and strengths, `Rumble::Update`) and
`racepanel.h` (chunk_56's race panel: `RacePanel`, the texts the race's HUD shows, `gRacePanel`) and `cockpit.h` (chunk_17's cockpit view: `Cockpit`, a racer's first-person view, its model's needles, digits, gauge and poses, and the camera at its eye) and `trackvis.h` (chunk_17's track visibility: `TrackVis`, each player's sections by the track's progress, their grids of cells, `gTrackVis`) and `crashbody.h` (chunk_17b's crash body: `CrashBody`, the rider flying off as a rigid body of a few points, `CrashPoint`s, on its `RaceEntry`) and `canim.h` (canim.cpp's scene animations, what `gCobjetAnims` holds: `CanimBase`, their placeholder base, and the class table's `CanimMove`, `CanimMoveCamera`, `CanimSide` and `CanimVertex` on it, their rings of keys and clocks; cobjet.h includes it) and `font.h` (chunk_55's fonts: `Font`, its texts measured and drawn with their kerning, the colour and alignment the `gFont` globals set, chunk_56's kerning tables of the language's file, `gKernTables`, and the table of keys and values the fonts are kept in, `KeyTable`, `gFontTable`) and `picture.h` (chunk_58's pictures: `WorkBuf`, the work buffer they are decoded in, `PictureShow`, a BS picture through the MDEC into VRAM, and the texts in the language played, `gTexts`, `TextsGet`) and `music.h` (chunks 72d and 74c's music: lib/cdaudio's player wrapped, `CdMusicPlay`, `CdMusicStop`, `CdMusicUpdate`, and one track played, stopped and ended, `MusicPlay`, `MusicStop`, `MusicEnded`) and `motobase.h` (chunk_41's bikes' base class, `MotoBase`, a placeholder name, a `Cobjet`: the fields bike.h's `CobjetMotoHumain` and chunk_42's AI bike share, and that bike, `MotoAi`; their methods) and `envmap.h` (chunk_54c's environment map: `EnvMap`, a texture laid over a model, its UVs from the normals as seen from a light; the one drawn with, `gEnvMapIndex` to `gEnvMapModel`, its fields by names of their own, and `EnvMapSetMatrix`) and `rider.h` (chunk_08's rider: `RiderState`, the pose on the bike, `RiderState::AnimRide`, `RiderState::Reset`; the state is the race entry's from `m_3EC`) and `sprite.h` (chunk_51's sprites: a texture drawn aligned at a place, `SpriteDraw`, `SpriteDrawScaled`, in the mode, level and colour the `gSprite` globals set) and `faceanim.h` (chunk_38's texture animation of a model's faces: `FaceAnim`, frames in rows on the texture, `FaceAnimSetFrame`; the cockpit's digits and gauges) and `trackcam.h` (chunks 61-61b's track cameras: `TrackCam`, a camera set along the track with the zone it applies in, and `TrackCamSet`, CModuleMr3's list of them) and `mesh.h` (the models: `Model`, what gModels holds, its `ModelMesh` of points and faces and their `ModelCells`, made, freed and given their arrays by chunk_56's `ModelMesh::Init` to `ModelMesh::Part`, and the faces the drawers of chunks 52, 52a and 54c take) and `traffic.h` (chunk_48's Traffic mode: `Traffic`, the race module's pool of `TrafficCar`s, each on a script of steps along the lanes, spawned in patterns near the racers) and `shadow.h` (chunk_56's shadows: `Shadow`, a patch of four textured quads, a `ModelMesh` of `ShadowQuad`s, mesh.h's `MeshFace`, laid on the ground under a racer) and `controls.h` (chunk_38's players' controls: `BikeControls`, the buttons and axes the pad's handlers set and the ring of keys the button sequences follow, the handlers themselves, and the tables of them, `PadHandlers`, the options copy into the players' with `RaceApplyOptions`) and `racehud.h` (chunk_57's parts of the race HUD: `RaceGap`, the time gap to the next racer, `TrickMsg`, the tricks' messages, `HudLayout`, the layouts of `HudLabel`s picked by chunk_56's `HudLayoutFind` from `gHudLayouts`, and `HudContext`, what the HUD is drawn for). A caller
whose own struct embeds one of these uses the header's type (chunk_17's view
holds an `Anim`, chunk_38's bike an `AnimTrackPlayer`); one that only passes
a pointer casts it at the call.

The types still defined in a source file are its own, each with a comment
saying why it stays (#99): the layout of data only that file defines and
reads (raceslots.cpp's `TrackMemBudget`, main.cpp's `PadLayout`,
bikesound.cpp's `Smp46`/`Set46`, cardpages.cpp's `GameModeName`,
racebikes.cpp's `AnimChannelList`, dashboard.cpp's `MapMarker`, raceplaces.cpp's
`Tab36_5`), a function's own state passed between that file's functions
(frustum.cpp's `Span06`, `Cursor06`, `Hist04`; traffic.cpp's `Cand48`), or a
codegen helper: a wrapper copied as one block (`SdfClasses28`, `Str28`,
`Names26`, `Name37`, `Name38`, `Root66`, `CdSector`, `Str4`), a word stored
unaligned (`UInt55`, `UInt57`, `Packed56`), a scalar read as a struct's field
so GCC doesn't keep its value (`Word26`, `Box48`, `Area58`, `PN58`), a header
type read as words or bitfields the way the original loads it (`SkidSprite`,
`Line72`, `Pt62`, `Flags45`, rider.cpp's `Joint08`, `JointPos08`, `SVec08`),
a local whose type gives the original's stack layout (`Col56`, `Vec4_48`),
the word past skidmark.h's pool that one function counts into
(`SkidMarksDrawn`), or a C++ wrapper whose constructor and destructor give the
original's calls (`P31`, `Zero26`,
`Pod12`, `Ctor12`, `Ctor16`).

A few globals no header declares yet are read by two or more files, each with
the type its code matches with (an `int` where another reads an array, so
`-G8` takes it for small data; a `u16` table another reads as `short`, which
picks `lhu` or `lh`): `gRaceFont0`-`gRaceFont3`, `gProgressGauge`,
`gAcosTable`, `gGameStateBits`, `gDefaultLanguage`, `gHudUnits`, `gRndSplitLength`,
`gSeriesTable`, `gTrackTypes`, `gTrackShortNames`, `gGameChamps` and the
menu pages' `gMotosPage`, `gMotos2Page`, `gLoadPage`, `gSavePage`. Each file's
declaration is its view; one header type for each needs the readers' codegen
checked, as for the second names above.

A declaration under a second name, with `__asm__("realname")`, is kept only
where it's needed, with a comment, and listed here as each subsystem gets its
header (the older chunks still have many, each with its comment):

| Where | Name | For |
|---|---|---|
| `cobjet.h` | `CobjetInit`, `CobjetDelete`; `CobjetCameraMotionDelete`, `CobjetLightMotionDelete` | `Cobjet`'s constructor and destructor by their symbols (`__6Cobjet`, `_._6Cobjet`), for the plain constructors the class table's texts and HUD objects had inlined (each file making one has its own copy of their vtable and destructor); CobjetCameraMotion's and CobjetLightMotion's destructors, plain functions under their mangled names (`_._18CobjetCameraMotion`, `_._17CobjetLightMotion`) as they don't store their vtables, which GCC's would |
| chunk_30 | `CollFaceHeight30` | collision.h's `CollFace::Height` on a face read as a `char *` |
| raceslots.cpp | `CobjetCameraMotionInit_28`, `CobjetLightMotionInit_28` | cobjet.h's constructors declared untyped (`void *`) |
| gamemenu.cpp | `CModuleDtor24` | `CModule`'s destructor by its symbol, for `CModuleKeepDelete`, the out-of-line copy of `CModuleKeep`'s inline destructor its vtable names |
| scene_module.cpp, gamemenu.cpp, modulemenu.cpp, modulemr3.cpp | `CModuleDeleteVt`, `CModuleKeepStartVt`, ... | the modules' vtables' entries, their methods by their symbols |
| chunk_24 | `CModuleKeepStartI` | module.h's `CModuleKeepStart` (CModuleKeep's entry 3) declared returning `int`: with `void`, `CModuleGameMenuStart`'s first loads take other registers |
| chunk_24 | `gCModuleKeepVtableS` | `gCModuleKeepVtable` declared small (an `int`): its address is one `la` where `CModuleKeepInit` stores it |
| chunk_26 | `SceneOpenPageI` | scene.h's `Scene::OpenPage` declared returning `int`: `$v1` for the 1 after it |
| chunk_34 | `Mr3ShowFinish34` | mr3.h's `Mr3ShowFinish` declared with a third argument, the entry's index, which chunk_34's calls pass in `$a2` |
| chunk_20, chunk_19 | `PAGE_WORD_2C` (scene.h) | `ScenePage`'s word at 0x2C read and shifted, not its bit-fields: a test of `m_flat` compiles to a mask |
| chunk_26, modulemenu.cpp, chunk_29 | `gModuleRunnerS` | module.h's `gModuleRunner` declared small (an `int`): its address is one `la`, which maspsx expands after the scheduler; the struct's `lui` fills a delay slot (`ModuleRunnerRelease`, `ModuleRunner::RunMessages`) |
| chunk_52 | `gPacketStartArr`, `gPacketNextArr`, `gOtArr`, `gOtBufferArr`, `gDrawBufferArr`, `gDisplayArr` | the globals read as arrays: their high halves built apart (`lui`, `lui`, `lw`, `lw`) |
| chunk_74 | `gDisplayArr` | `gDisplay` read as an array, as chunk_52 reads it: `ClockUpdate` and `DxrRun` don't match with the pointer |
| chunk_27 | `gCardSlotsPtr` | memcard.h's `gCardSlots` (an array, as chunks 72c and 73 read it) as the pointer chunk_27 allocates and frees |
| `timer.h` | `gTimerSmall` | `gTimer` declared small (an `int`), so its address is one `la` (chunks 25, 33) |
| `timer.h` | `gTimerNowWord` | `gTimerNow` read as the word, its time and flag together (chunks 28, 36c) |
| chunk_48 | `gTimerGameTimeBox` | `gTimerGameTime` read as a struct's field, so `TrafficCar::Start`'s load stays above the object's stores |
| `cobjet.h` | `CobjetVFontsDelete`, `CobjetHudDelete`, `Cobjet2dVFontsDelete`, `gCobjetVFontsVtable`, `gCobjetHudVtable`, `gCobjet2dVFontsVtable` | the class table's texts' and HUD objects' destructors and vtables, plain functions under their mangled names (`_._12CobjetVFonts`, `_._9CobjetHud`, `_._14Cobjet2dVFonts`, `_vt.12CobjetVFonts`...) |
| raceslots.cpp | `MotoHumainInit` | `CobjetMotoHumain`'s constructor by its symbol (`__16CobjetMotoHumain`), as the file can't include bike.h |
| displaytable.cpp | `DisplayTableCtor51`, `DisplayTableDtor51` | `DisplayTable`'s constructor and destructor by their symbols, for its static initializer and finalizer (`gDisplayTable` is plain storage, so GCC writes no initializer of its own) |
| display.cpp, displaytable.cpp, screenlist.cpp | `DtorVt52`, `SetupVt52`, ..., `DtorVt51`, ..., `DtorVt60`, ... | the displays' and ordering tables' vtables' entries, their methods by their symbols |
| screenlist.cpp | `OtBufferDtor60` | `OtBuffer`'s destructor (`_._8OtBuffer`), a plain function: the original stores no vtable pointer before the base's destructor, which GCC's does |
| modulemenu.cpp | `WorkBufCtor27`, `WorkBufDtor27` | `WorkBuf`'s constructor and destructor by their symbols, for the world page made and freed by hand |
| hud.cpp, modulemr3.cpp | `HudTextPoolCtor45`, `HudTextPoolDtor45`, `HudSpriteCtor45`, `HudSpriteCtor28`; `ItemResetVt45`, ... | the HUD's constructors by their symbols, for its static initializer (`gHudTexts`, `gHudSprites` are plain storage) and the race module's signs made in place; the items' vtables' entries by their symbols. The items' vtable pointer is at 0x0C, among their fields, where GCC can't put one, so they keep it as a field (`m_vt`) and their calls through it stay `HUD_VCALL`s |
| `display.h` | `DISPLAY_VT` | a display's vtable pointer, for the one virtual call still written by hand (cardpages.cpp's `CardTask::DrawGaugeAt`, whose pinned registers a C++ call doesn't give) |
| motobase.cpp, motoai.cpp, bike.cpp | `MotoBaseDtorVt`, `MotoBaseBounceVt`, ... | the bikes' vtables' entries, their methods by their symbols |
| chunk_28 | `gCobjetVFontsVtable`, `gCobjetHudVtable`, `gCobjet2dVFontsVtable` | cobjet.h's, declared again: the chunk's own declarations of cobjet.h's globals clash with the header |
| chunks 28, 31 | `MotoHumainInit` | the constructor declared on the chunk's own type (`void *`, `Def31 *`) |
| `canim.h` | `CanimMoveCameraInit`, `CanimMoveCameraDelete` | CanimMoveCamera's constructor and destructor, plain functions under their mangled names (`__15CanimMoveCamera`, `_._15CanimMoveCamera`): GCC's constructor schedules its second vtable address before the return address's load (the vtables declared as `int`s, their addresses taken, don't), and the destructor doesn't store its vtable. The other animations' constructors, destructors and virtual functions are real; their vtables are `VtEntry` tables naming them by their symbols |
| modulemenu.cpp | `CanimBaseCtor27`, `gCanimMoveVtable27` | CanimMove's inline constructor written out (`Move27`): as `new CanimMove` two of `CModuleMenuStart`'s objects swap registers |
| `dashboard.h` | `gDashboardSmall`, `gDashboardDefSmall` | `gDashboard` and `gDashboardDef` declared small (an `int`), so each address is one `la` (chunks 57, 58) |
| `hud.h` | `gHudTextsSmall`, `gHudSpritesSmall` | `gHudTexts` and `gHudSprites` declared small (an `int`), so each address is one `la` (chunks 44, 45) |
| `replay.h` | `gReplayPathPlayedSmall`, `gReplayPathRecordedSmall` | `gReplayPathPlayed` and `gReplayPathRecorded` declared small (an `int`), so each address is one `la` (chunks 36c, 37b, 38; as `ReplayPath`s, chunk_36c's `Mr3KeepGhost` keeps an address in a register) |
| cockpit.cpp | `gEnvMap17` | envmap.h's `gEnvMapIndex` (an `int`) as the `EnvMap` it starts, which `Cockpit::Draw` fills |
| chunk_45c | `gSfxMenuNamesSmall`, `gSfxBanksSmall`, `gSfxRaceNamesSmall`, `gSfxReverbsSmall` | sfx.h's tables declared small (an `int`), so each address is one `la` |
| chunk_46 | `gSndWorldB` | `gSndWorld` under a second name in the parked `BikeSound::Update`, so CSE doesn't keep its address's high half across the calls |
| `bikesound.h` | `gBikeSoundsSmall`, `gBikeSoundAVtableSmall`, `gBikeSoundBVtableSmall` | `gBikeSounds` and the two kinds' vtables declared small (an `int`), so each address is one `la` (chunk_47) |
| chunk_44 | `gRumbleOnArr`, `gRumbleStepArr` | rumble.h's `gRumbleOn` and `gRumbleStep` read as arrays (their addresses built apart); as words, the functions' registers change |
| chunk_38 | `gRumbleEnabled0`, `gRumbleEnabled1` | rumble.h's `gRumbleEnabled[0]` and `[1]` (`D_800D11BC`) as two words, for `RaceApplyOptions`'s registers |
| `frustum.h` | `gFrustumSmall` | `gFrustum` declared small (an `int`), so its address is one `la` (chunks 06, 28, 30, 33, 36c, 52b, 53, 61) |
| `gamestate.h` | `gGameStateSmall` | `gGameState` declared small (an `int`), so its address is one `la` (chunks 27, 28, 29, 34, 37, 38, 69, 71, 72) |
| `gamestate.h` | `gGameStatePtr` (`void *`) | not an alias: the pointer to `gGameState` is declared `void *`, as chunks 69-70's `memcpy` through it is expanded inline when it's typed |
| chunks 28, 71; chunk_71; chunk_29 | `gGameSettingsSmall`; `gGameSoundSmall`; `gGameRecordsSmall` | the game state's fields `gGameSettings`, `gGameSound` and `gGameRecords` declared small (an `int`), so each address is one `la` |
| chunk_24 | `gGameStateBySeat` | `gGameState` as an array of one 8-byte `Seat` (-G8 small data), so `GameMenuFillResultPages`'s seats are read 8 bytes on per index |
| chunk_74 | `gSpeedUnitsArr` | `gSpeedUnits` read as an array (its address's high half built apart) by `SpeedInUnits` |
| chunks 02d, 06, 07, 09, 10, 12, 12b, 12c, 14, 15, 16, 17, 18, 29, 30, 33, 35, 38, 40, 41, 42, 47, 48, 49, 51, 67 | `VecAddToV`, `VecSubToV`, `VecDivToV`, `VecNegToV`, `VecMulToV`, `VecShlToV`, `VecShrToV`, `VecCrossV`, `VecCrossShiftCallV`, `VecMulFix32V`, `SVecAddToV`, `SVecSubToV`, `MatRotationYV` | a math function declared `void` (vecmath.h's returns its first argument): these callers match only with the call declared so |
| chunks 30, 42 | `VecShrI`, `VecAddI` | `VecShr` and `VecAdd` declared returning `int`, for the functions whose comments say why |
| chunks 09, 38 | `VecPerpYV` | bike.h's `VecPerpY` declared `void` (it returns `out`): these callers match only with the call declared so |
| chunk_68b | `ModuleRunnerFrame68` | module.h's `ModuleRunner::Frame`, which `main` calls with its frame count too: the call sets `$a1` |
| `gamestate.h` readers | chunk_29's `gSettingsGameMode_arr`, `gGameP2Bike_arr`, `gGameP1Bike_u8`, `gGameEntryOrder_29`, `gGameRecords_29`, `D_800D53E0_29`; chunk_36c's `gGameEntryOrder_arr`; chunk_45c's `D_800D5FD8_45`; chunk_71b's `gRaceVarBonusTrackArr`, `gGameCurChamp_arr`; modulemenu.cpp's `gGameShowRecords_arr` | a game-state word gamestate.h declares as an int, read by that chunk as an array (its address built with `lui`/`addiu`, not `$gp`, or the two words of `gGameShowRecords_arr` stored through one symbol) or as its own view (chunk_29's records as `Best29`, the seats' colours as bytes, chunk_45c's flags as bitfields) |

`tools/unused_decls.py FILE...` lists the declarations a file no longer uses once its
declarations have moved to headers: one-line prototypes and externs whose name the file doesn't
use anywhere else, and struct definitions only they name (`--fix` deletes them). It matches
words, not C, so build afterwards and read the "implicit declaration" warnings: a call left
undeclared returns `int`, which can change its caller's registers (chunk_38's
`CrashBody::Matrix`, #1307).

## Linking

Both executables link as the originals were linked: the objects in link
order on `ld`'s command line, with `ld`'s own default script (only options
such as `-Ttext`, `-e`), no linker script of ours and no symbol given an
address by hand. The Makefile lists each one's objects in link order
(`langimg_OBJECTS`, `sces_OBJECTS`; `tools/chunks.py check` checks each
list has every chunk, in `config/<target>.yaml`'s order) and links them with

```sh
# LANGIMG.DAT
mipsel-unknown-linux-gnu-ld -EL -N -Ttext=0x80011800 -e __SN_ENTRY_POINT --no-warn-rwx-segments \
    -Map build/langimg.map -o build/langimg.elf <langimg_OBJECTS>
mipsel-unknown-linux-gnu-objcopy -O binary -j .text -j .rodata -j .data -j .sdata build/langimg.elf build/langimg.img
tools/exe_header.py dat build/langimg.elf build/langimg.img build/langimg.bin --word 0x0009F720

# SCES_030.37
mipsel-unknown-linux-gnu-ld -EL -N -Ttext=0x80133334 -e __SN_ENTRY_POINT --no-warn-rwx-segments \
    -Map build/sces.map -o build/sces.elf <sces_OBJECTS>
mipsel-unknown-linux-gnu-objcopy -O binary -j .text -j .rodata -j .data build/sces.elf build/sces.img
tools/exe_header.py psx-exe build/sces.elf build/sces.img build/sces.bin \
    --stack 0x801FFFF0 --marker 'Sony Computer Entertainment Inc. for Europe area'
```

- `ld` lays out each output section (`.text`, `.rodata`, `.data`, `.sdata`,
  `.bss`) from the objects in command-line order, so the objects with more
  than one non-empty section are in the same order in each, and an object
  with only data goes where its data belongs. The game's list is its
  objects in `.text` order (`src/langimg/text_table.o` first), each
  data-only object right after the one whose data comes before it in its
  section (`ctors.o` before chunk_01b, the first other `.rodata`;
  `sdata_<address>.sdata.o`, `sbss_<address>.sbss.o` and
  `bss_<address>.bss.o` after the chunk before it; the libraries' `.data`
  and `.bss` disassembly around the lib chunks that define data of their
  own, lib_03 and lib_04's pad layer, lib_07's heap, libapi's and libc2's, the last;
  docs/libraries.md, "Modules in C").
  The boot executable's has `ctors.o` first (`__CTOR_LIST__` starts
  `.rodata`), its resources (`resources.o`, data only) after the VLC
  decoder, and the libraries' data, `.sbss` and `.bss` disassembly around
  the lib chunks that define data of their own (lib_04's pad layer, lib_10's
  heap; docs/libraries.md, "Modules in C"). `-N` keeps `.data` right
  after `.rodata` (no page alignment).
- `objcopy -j` keeps what's loaded: the ELF also has `.MIPS.abiflags`,
  `.reginfo`, `.pdr` and `.gnu.attributes`, which aren't.
- The headers aren't linked: `tools/exe_header.py` writes them from the
  ELF (the entry point, the address of `.text`, the size in whole 2 KB
  sectors; the game's 16-byte header ends with a word whose meaning isn't
  known). splat's configs have `[0x0, pad, header]` for them.
- Every name the code uses is defined by an object: the end of `.bss` the
  startup code clears up to is `ld`'s `_end`; second names come from
  `SECOND_NAME`; the BIOS's low memory (`0x80000004`) is a number in the
  startup code (`__main`'s constructor count is `ld`'s, `<target>_LDSYMS`), and 0x1 is `ignore:true` in the boot
  executable's `symbol_addrs.txt` so splat doesn't make it a symbol in the
  data either. The game's INCLUDE_ASM dependencies come from `as`, and
  chunk_52's `.gcc_except_table` is removed from its object (the
  Makefile's `OBJ_REMOVE`): `ld`'s own script would put it between
  `.rodata` and `.data`, and the original's copy is in `src/langimg/text_table.s`.
- splat still writes its linker scripts on `make split`, to
  `build/<target>.splat.ld`, where nothing uses them; `make split` stamps
  `asm/<target>.stamp`.

**`$gp`.** The boot executable sets `$gp` but never uses it
(`D_801C0A58 - 4` in its startup asm; `ld`'s own `_gp` is elsewhere). The
game does, and the two linkers put it in different places:

- **psylink**: `$gp` is the start of the small data. LIBSN's startup
  (`SNMAIN.OBJ`, `__SN_ENTRY_POINT`) loads it with `la $gp,
  __psyq_sdata.start` and clears from `__psyq_sbss.start` to
  `__psyq_bss.end`. That gives the original's groups: `.data` 0x800B8734
  to 0x800C46F0 (chunk_01b's, the `-G0` files' and the PsyQ
  libraries' data), `.sdata` 0x800C46F0 to 0x800C9F48 (the per-file data),
  `.sbss` from 0x800C9F48, then `.bss`. Every `$gp`-relative access in the
  game's code has an offset from 0 to 0x7830, never a negative one.
- **`ld`**: every MIPS emulation of binutils 2.46 (`ld -V`: `elf32ltsmip`,
  `elf32btsmip`, the n32 and 64-bit ones) sets `HIDDEN(_gp = ALIGN(16) +
  0x7FF0)` after `.data` and `.data1`, before `.got` and `.sdata`. GPREL
  relocations are worked out against that `_gp`. Neither a `--defsym
  _gp=`, nor a `_gp` defined in an object, nor an implicit script given as
  an input file overrides it: the default script's assignment comes last.
  `-G`/`--gpsize` change only `.scommon`. With the psylink layout, `ld`'s
  `_gp` is 0x800CC6E0, the original's `$gp` plus 0x7FF0.
- So the build translates psylink's convention to `ld`'s: the small data
  is addressed from `_gp - 0x7FF0`. The Makefile's `langimg_MASPSXFLAGS`
  give every game object maspsx_plus.py's `--gp-bias=0x7FF0`, which writes
  `%gp_rel(sym+0x7FF0)` where maspsx writes `%gp_rel(sym)`; the startup
  (`asm/langimg/nonmatchings/lib_00/__SN_ENTRY_POINT.s`, `extract:False` in
  `symbol_addrs.txt` so splat leaves the edit alone) loads `la $gp, _gp -
  0x7FF0`. No `.s` file in `asm/` or `lib/` has a `$gp`-relative access, so
  those are the only places. The addend is in the instruction (REL
  relocations), so it has to stay under 0x8000: every access is to a global
  symbol plus at most 8, and a static small variable (relocated against its
  section) would be a relocation overflow from `as`. The base follows the
  data in a shifted link too. (The other way, making `ld`'s rule land on
  0x800C46F0, needs `.data` to end at 0x800BC700, inside `gTanTable`
  (0x800BA884 to 0x800BC884, chunk_71b): the table cut in
  two, a sign the original wasn't laid out that way.)
- The per-file data is `.sdata`: maspsx_plus.py's `--data-as-sdata` (in
  `langimg_MASPSXFLAGS` too, but for chunk_01b and the `-G0` files, whose data
  comes before `$gp`) writes each file's data, GCC's `.sdata` and `.data`,
  as one `.sdata` section, and splat's segments from 0x800C46F0 are
  `.sdata` (a chunk's) and `sdata` (the disassembly).
- `.sbss` (0x800C9F48-0x800CC4C8) and `.bss` (0x800CC4C8-0x800DE7B0) are
  both in link order, the game's objects then the libraries' (SNMAIN's
  `.sbss`, then lib_07's; the CD audio library's `.bss` first, as it's linked
  early). A C++ file's uninitialized globals are its `.sbss` up to 0x1000
  bytes, in the order the file first declares them; a `-G0` file's, the
  larger ones and file statics over 8 bytes are its `.bss` (maspsx_plus.py;
  docs/data_map.md, ".bss"). splat's segments there are `.sbss` and `.bss`
  (a chunk's) and `sbss`/`bss` (the disassembly).

### The constructor lists

`__CTOR_LIST__` and `__DTOR_LIST__` are hand-written: `src/langimg/ctors.s`
(19 static initializers, then 8 finalizers) and `src/sces/ctors.s` (one
each), at the start of `.rodata` (0x800B716C, 0x8014C224), each a word per
function, no count and no terminator. psylink built them in the original
from each file's `.ctors` and `.dtors`, in link order, and SNMAIN's
`__main` calls the first list: its start is `__CTOR_LIST__`, its count
psylink's `(.ctors end - .ctors start) / 4`, a number in `__main`'s code
(0x13, 1), here `ld`'s (`<target>_LDSYMS`, Makefile). Nothing calls the second. The toolchain can't make them here:

- GCC 2.91.66 for the PlayStation writes no `.ctors` section: it marks each
  file's `_GLOBAL_.I.*` and `_GLOBAL_.D.*` with collect2's set-vector stabs
  (`.stabs "___CTOR_LIST__",22,...`), which `ld` doesn't gather for ELF.
  And the sources spell their static initializers as plain functions
  (`CobjetStaticInit`, ...), as GCC writes the finalizer first and the
  original has the initializer first ("The boot executable" above).
- `ld`'s own script (binutils 2.46) puts an object's `.ctors` and `.dtors`
  in `.init_array` and `.fini_array` (only `crtbegin.o`'s and `crtend.o`'s,
  the -1 and 0 around a GNU list, go in `.ctors` and `.dtors`), all of them
  after `.rodata`, `.eh_frame` and `.gcc_except_table`, between the
  read-only data and `.data`: not at the start of `.rodata`, where the
  original has them. Only a linker script of ours could put them there.

So each list is one hand-written `.rodata` object, linked first in
`.rodata` (`ctors.o`), its entries named. A static initializer added or
removed is a line here (`__main`'s count follows, `<target>_LDSYMS`).

## Hand-written assembly

The code the original wrote in assembly is source too, not disassembly:
`src/<target>/<name>.s`, one file per hand-written object, with named
labels, symbols for every address and a header saying what each routine
does. Each is a `hasm` segment in `config/<target>.yaml` (with
`hasm_in_src_path`, splat would write a new one to `src/` but never
touches one that's there), its data a `.data` segment of the same name,
and an object in the Makefile's list in link order:

| File | What | Where |
|------|------|-------|
| `src/langimg/text_table.s` | chunk_52's exception regions, the 8 words at the start of `.text` | first |
| `src/langimg/ctors.s`, `src/sces/ctors.s` | the constructor lists ("The constructor lists") | first in `.rodata` |
| `src/langimg/worldview_draw.s` | `WorldViewDrawGT3`, `GT4`, `FT3`, `FT4`: the world views' strip drawers (GTE) | between chunk_60b and chunk_61 (in the views' file) |
| `src/langimg/clip_polygon_plane.s` | `ClipPolygonPlane`: a polygon clipped against a plane (GTE `intpl`, `dpcs`) | inside chunk_65 (below) |
| `src/langimg/vlc.s`, `src/sces/vlc.s` | the VLC decoder (`VlcTableLoad`/`VlcInit`, `VlcDecode` and its parts), with its table and state | after chunk_74c; after chunk_01b |
| `src/langimg/helpers.s` | `MulDiv64`, `SpadStackCall`, and `gSpadStackSave` | after the VLC decoder |

They're assembled by GNU `as` alone (no maspsx), with `.set noreorder` and
`.set noat`: every delay slot and load delay `nop` is written out, and the
instructions GCC never emits (`addi`, `add`, `sub`, `neg`) are what make
them hand-written. `ClipPolygonPlane` sits between two of chunk_65's C
functions (`Backdrop::Matrix` and `BackdropDrawFace`, one file with the data
after them), where no object of its own can go; chunk_65.cpp assembles it
in its place with a top-level `__asm__(".include ...")`. `tools/chunks.py`
counts the functions of a `hasm` segment as done, and `check` makes sure
every `.s` in `src/` is a segment's or included by a source.

Sony's libraries' hand-written code (SNMAIN, the BIOS call stubs, ...) is
source too, `lib/psyq/src/<library>/*.s` (docs/libraries.md, "Modules in C").

`make sdk` links both the same way: `tools/psyq_link.py` works on the
script splat would write for the Makefile's objects (each in `.text`,
`.rodata` and the data sections it has) and puts the result back in
command-line order (`build/sdk/<target>/<target>.objects`), the SDK
objects' `.rdata` renamed `.rodata` and the addresses read back from the
original given with `--defsym`, and SNMAIN's section bounds as the
Makefile's link has them (`<target>_LDSYMS`).

## Shifting

The build matches only where everything sits at the original's address, but
it should still link when something moves: a function that grows, data
added to a chunk. Every reference then has to be to a symbol, not to a
number, so that it follows. `make shift` (`tools/shift_test.py`, after a
build) checks it: it links each executable again, with padding inserted
early in `.text` (after its first object), at the start of `.data`, at the
start of `.sbss` and at the
start of `.bss`, and compares each with the normal build. Each is linked as
the Makefile does with a padding object in the list (after the first object
with `.text`, before the first with `.data`, `.sbss` or `.bss`). An address at or past the padding should move by its size;
it lists every one that didn't:

- `symbol`: a symbol that stayed put (a `--defsym`, a second name);
- `word` / `word?`: a word of data equal to an address that didn't move, a
  pointer splat left as a number (`word?` when it points inside an object,
  which may be bytes that only look like an address);
- `hi/lo`: a `lui` and its `addiu`, load or store building an address
  that didn't move (a reference to a pinned symbol, or hand-written asm with
  a literal);
- `jal/j`: a jump to a fixed address;
- `gp`: a `$gp`-relative access that misses (`$gp` not moving with the small
  data); `differs`: any other word that changed.

The scratchpad, hardware registers and KSEG1 addresses are fixed and aren't
reported, nor is anything below the padding. It doesn't compile anything
again, takes about a second, and the shifted ELFs (`build/shift/`) don't
boot. `tools/shift_test.py langimg --only text --limit 0` narrows it to one
target and shift and lists everything; `--pad-text`, `--pad-data`,
`--pad-sbss` and `--pad-bss` change the padding (0x10000, 0x10000, 0x100
and 0x100 by default: the first two change every moved address's `%hi`,
the last two stay within `$gp`'s reach of the small `.bss`). It exits 1 while anything is reported;
CI doesn't run it.

For it to pass, the game's `$gp` follows its small data (`_gp - 0x7FF0`,
"Linking"; the tool takes the bias from `langimg_MASPSXFLAGS`), every name
is an object's or `ld`'s (above), and a pointer in
data has to be a symbol: where splat left one as a number (a table of
pointers into strings it has no labels for, a word at an odd offset), a
`symbol_addrs.txt` entry for the address it points at gives it one. A
pointer into a library's `.rodata` needs a `dlabel` in that function's
`.s` as well: splat doesn't rewrite the `.s` files of the chunks in `lib/`
(it looks for their source in `src/`), so those files are kept by hand.
The game's exception regions at the start of `.text`
(`src/langimg/text_table.s`) are hand-written from symbols, and so is the
hand-written assembly ("Hand-written assembly"); the headers are written from the ELF ("Linking"). Words that only look like addresses (packed
tables, storage whose initial value happens to be one) are listed, with
why, in the tool's `NOT_POINTERS`. Both executables pass, with any
padding.

## Layout

| Path                           | What                                                  |
|--------------------------------|-------------------------------------------------------|
| `config/<target>.yaml`         | splat config: the chunks, the `.rodata` split, the data |
| `asm/<target>.stamp`           | the config (yaml and `symbol_addrs.txt`) the tracked `asm/` came from |
| `config/<target>/symbol_addrs.txt` | known symbols                                     |
| `config/checksums.sha1`        | SHA-1 of the originals, checked against `build/*.bin` |
| `src/<target>/`                | one source file per chunk of the executable's own code, and its hand-written assembly (`*.s`) |
| `lib/<library>/`               | libraries built apart: their chunks (`<target>/`) and headers (`include/`); [libraries.md](libraries.md) |
| `asm/<target>/data/`           | splat's disassembly of the libraries' data          |
| `asm/<target>/nonmatchings/`   | the functions not decompiled yet, one `.s` each       |
| `include/`                     | headers; `include_asm.h` and the `.inc` files came from splat (`include_asm.h` is ours now); `match.h`, the named workarounds |
| `tools/chunks.py`              | progress and the chunk issues                         |
| `tools/diff_func.py`           | one function of the build against the original (needs `extracted/`) |
| `tools/shift_test.py`          | the shift test: relinks with padding and lists the addresses that didn't move (`make shift`) |
| `tools/exe_header.py`          | writes an executable's header from the linked ELF, then its image ("Linking") |
| `tools/format.py`              | clang-format over `src/`, `include/` and `lib/` (`--check` in CI) |
| `tools/try_func.py`            | compiles one source and compares one function with its `.s` (no linking) |
| `tools/rename.py`              | renames a symbol or a field everywhere ("Renaming")   |
| `tools/permuter_setup.py`      | a decomp-permuter directory for one function          |
| `tools/maspsx_plus.py`         | maspsx, plus `$gp` for small externs and `--div-no-checks` |
| `tools/paths.py`               | where a chunk's source and object are (`src/` or `lib/`) |
| `tools/get_compiler.sh`        | downloads a compiler, checked against `tools/compilers.sha256` |
| `tools/maspsx`                 | git submodule                                         |

The C++ pipeline is GCC's own `cpp` (`-lang-c++ -D__cplusplus`), then
`cc1plus -O2 -G<n> -fno-exceptions -fno-rtti` plus the target's or
library's flags (after them, so a chunk's `-fexceptions` wins), then `tools/maspsx_plus.py`, then GNU `as`; C is the
same with `cc1`. Each object's compiler and flags can differ
(`OBJ_GCC`, `OBJ_CFLAGS`, `OBJ_MASPSXFLAGS` in the Makefile).

## LANGIMG.DAT memory map

| Address               | File offset | Contents                                              |
|-----------------------|-------------|-------------------------------------------------------|
| –                     | 0x0         | 16-byte header (`tools/exe_header.py`, from the ELF) |
| 0x80011800–0x80011820 | 0x10        | 8 words of data at the start of `.text`               |
| 0x80011820–0x800A7084 | 0x30        | game code (`chunk_00`–`chunk_74`)                     |
| 0x800A7084–0x800B716C | 0x95894     | PsyQ startup code and libraries (`lib_00`–`lib_07`)   |
| 0x800B716C–0x800B71D8 | 0xA597C     | constructor list (19 static initialisers) and destructor list (8), `src/langimg/ctors.s` |
| 0x800B71D8–0x800B8734 | 0xA59E8     | `.rodata`: strings and jump tables, split by chunk    |
| 0x800B8734–0x800BCF5C | 0xA6F44     | data: lib/cdaudio's cdaudio.cpp, then the game's `-G0` files' (chunk_44b, 52, 71b, 73, 74b, 74c) |
| 0x800BCF5C–0x800C46F0 | 0xAB76C     | the PsyQ libraries' data                              |
| 0x800C46F0–0x800C9F48 | 0xB2F00     | small data (`$gp` = 0x800C46F0)                       |
| 0x800C9F48–0x800CC4C8 | –           | small bss (`.sbss`, cleared by the entry point)       |
| 0x800CC4C8–0x800DE7B0 | –           | bss (cleared by the entry point)                      |
| –                     | 0xB8758     | zeros to the end of the 2 KB sector (added by `tools/exe_header.py`) |

Each constructor-list entry is a `_GLOBAL_.I.*` static initialiser. GCC
emits it at the end of its source file, so each one marks the end of an
original translation unit.

## SCES_030.37 memory map

| Address               | File offset | Contents                                    |
|-----------------------|-------------|---------------------------------------------|
| –                     | 0x0         | PS-X EXE header (`tools/exe_header.py`, from the ELF) |
| 0x80133334–0x80136B4C | 0x800       | boot code (`chunk_00`, `chunk_01`, `chunk_01b`, `vlc`) |
| 0x80136B4C–0x8014C224 | 0x4018      | startup code and libraries (`lib_00`–`lib_10`) |
| 0x8014C224–0x8014C22C | 0x196F0     | `__CTOR_LIST__`, `__DTOR_LIST__` (`src/sces/ctors.s`: one constructor, one destructor) |
| 0x8014C22C–0x8014D0C0 | 0x196F8     | `.rodata`, split by chunk                   |
| 0x8014D0C0–0x8019DB74 | 0x1A58C     | data of `chunk_00`, `chunk_01`, `chunk_01b` (from C, [data_map.md](data_map.md)) |
| 0x8019DB74–0x8019DC88 | 0x6B040     | the VLC decoder's data (`src/sces/vlc.s`)   |
| 0x8019DC88–0x801BD884 | 0x6B154     | the sound bank and three pictures (`src/sces/resources.c`) |
| 0x801BD884–0x801C0A58 | 0x8AD50     | the libraries' data                         |
| 0x801C0A58–0x801CFDD8 | –           | `.sbss` (SNMAIN's), `.bss` (`chunk_00`'s, then the libraries'), cleared by the startup |
| –                     | 0x8DF24     | zeros to the end of the 2 KB sector (added by `tools/exe_header.py`) |

## Open questions

- **Library compiler.** See "Libraries".
- **maspsx options.** `--aspsx-version=2.79 --expand-div` haven't been
  checked against code that divides.
- **Translation-unit boundaries.** Only the static initialisers and
  splat's jump-table alignment hints are known so far.
- **Class names.** `Cobjet` and its subclasses (`CobjetCameraMotion`,
  `CobjetLightMotion`, `CobjetInterface`, `CobjetVFonts`, ...) come from the
  game's class table, and so do the animations' (`CanimVertex`, `CanimSide`,
  `CanimMove`, `CanimMoveCamera`). `CName`, `CNamed`, `CobjetLink`,
  `CobjetModel`, the animations' base `CanimBase` and their keys
  (`CanimKey`...) are placeholders.
