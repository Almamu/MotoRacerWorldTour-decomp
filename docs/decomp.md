# Matching decompilation

Goal: source that compiles to the exact bytes of the game code
(`data\LANGIMG.DAT`) and the boot executable (`SCES_030.37`). Both rebuild
byte for byte, and every function is source: C++ or C, or assembly where
the original was written in assembly. Nothing is disassembled any more:
the project started from splat's disassembly, and each function moved to C
as it was matched, until none was left (splat and its configuration were
removed then).

What git holds and what it doesn't:

- **Tracked:** everything the build needs, all of it source (`src/`: the
  C and C++, and the code the original wrote in assembly,
  `src/<target>/*.s`, "Hand-written assembly"; `lib/`: the libraries).
  Neither executable links with a linker script ("Linking"). `make` builds
  both from the repository alone and checks them against
  `config/checksums.sha1`.
- **Not tracked:** the disc (`iso/`) and the files extracted from it
  (`extracted/`), the compilers (`tools/gcc-*/`) and the build. Nothing
  of Sony's SDK is needed or used.
- **Symbols.** The original executables are stripped; the names are the
  sources'. Since the build is the original byte for byte, its symbols are
  the original's addresses, as a map file gives them for a program built
  today: `build/<target>.sym` (`<address> <name>`, every function and
  variable), the ELF (`build/<target>.elf`) and ld's link map
  (`build/<target>.map`, which object, so which source, each is in).
  `make debug` adds line numbers (README.md, "Symbols").

## Compilers

| Code                          | Compiler                           | Language |
|-------------------------------|------------------------------------|----------|
| `LANGIMG.DAT` (`src/langimg`) | GCC 2.91.66, PlayStation build | C++ |
| `LANGIMG.DAT`'s sound engine (`src/langimg/snd*.cpp`) | GCC 2.91.66, PlayStation build | C++ (or C) |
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

It's C++ too: a global object (`gPictureBuf`, placeholder class `WorkBuf`)
is built and destroyed by the initialiser and finaliser GCC writes for
static objects, and its destructor takes the in-charge flag. GCC 2.91.66
writes the finaliser first, the original has the initialiser first
(`PictureBufStaticInit`, then `PictureBufStaticFini`, the end of `chunk_01`), so the two
are spelled out and the object is defined as plain storage. Its free
functions have C++ linkage like the game's ("C++ names", "Linkage"):
only the libraries' and `vlc.s`'s functions are declared `extern "C"`.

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
[libraries.md](libraries.md), which also covers PsyQ's names.

## Setup

Tools come from the Nix devshell in `flake.nix` (`nix/devshell.nix`):
mipsel binutils, rabbitizer, m2c and objdiff. Enter it
with `nix develop`, or put `use flake` in a local `.envrc` (git-ignored)
and run commands through `direnv exec .`. Then:

```sh
make setup   # tools/gcc-2.95.2-psx, tools/gcc-2.91.66-psx and tools/gcc-psyq-gnu (checksummed downloads), the maspsx submodule
make         # build, compare with config/checksums.sha1, write build/<target>.sym
make debug   # the same with line numbers in the ELFs (-g), the same bytes
make disc    # optional: the whole disc image, with your copy of the game in iso/ (disc.md, "Building the disc")
```

`make objects` only compiles `src/`. Without the Nix devshell,
`pip install -r requirements.txt` gives the Python tools (and
clang-format), and the Makefile also finds Debian/Ubuntu's
`binutils-mipsel-linux-gnu` (or set `CROSS`). CI runs the same build on
every PR (CONTRIBUTING.md, "Continuous integration").

Objects are rebuilt when their source, a header, an included `.s` file
(`as --MD` lists those) or the compile flags change. `make NON_MATCHING=1
build` still works (CI runs it), but no source has an `#ifdef NON_MATCHING`
any more: every function matches.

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
  engine's and the CD audio's sources (sndengine.cpp ... cdaudio.cpp,
  "Built apart" there) are named the same way.
- The library code after it is Sony's modules, each its own object and
  chunk (`libspu/s_ini`: `lib/psyq/<target>/libspu/s_ini.c`, or
  `lib/psyq/src/...` for one the executable links as it is), listed in the
  original's order (docs/libraries.md). The old `lib_NN` chunks (lib_00 to
  lib_07 in the game, lib_00 to lib_10 in the boot executable) were runs of
  them.
- A chunk today is one object of the Makefile's `<target>_OBJECTS`, one
  source file, and owns its `.rodata` (strings, jump tables) and its data.
  Its addresses are its object's sections in the link map
  (`build/<target>.map`).

Each chunk had a GitHub issue (label `decomp-chunk`) listing its
functions, all closed now, and a cleanup follow-up (label `cleanup`).
`tools/chunks.py` reports progress from the build (the Makefile's object
lists, the link map and the ELF):

```sh
tools/chunks.py status            # functions and bytes done, per chunk with any done
tools/chunks.py status --all      # every chunk
tools/chunks.py check             # every source linked once, no INCLUDE_ASM (needs no build)
```

### Progress

The README's two badges count bytes of code, over both executables:

- **matching**: functions that rebuild byte for byte from source (C, or
  the hand-written assembly in `src/<target>/*.s` and `lib/`);
- **non-matching**: those plus the functions whose C built with
  `NON_MATCHING=1` but didn't match yet. None is left, so both badges show
  the same.

`tools/chunks.py badges DIR` draws them. CI draws them on every run and,
on `main` once every check passed, replaces the single commit of the
`badges` branch with them.

The matching count also goes out as a progress report in
[objdiff](https://github.com/encounter/objdiff)'s `report.json` format,
which progress sites read. `tools/chunks.py report FILE` writes it. It
has one unit per chunk, with its functions and its source file, and the
categories `langimg` and `sces`, each split into `_game` and `_lib`. A
chunk is complete when all its functions match.

CI writes the report on every run and uploads it as the `eu_report`
artifact (objdiff's `<version>_report`, for the European version). The
sites read it from the successful runs on `main`:
[decompilati.onl](https://decompilati.onl) through its GitHub App
(https://github.com/apps/decompilati-onl), and any other site that reads
decomp.dev-style `<version>_report` artifacts the same way. No secret is
needed.

## Changing the code

Every function matches, so a change is a rewrite that keeps the bytes:
a clearer name, a field for a raw offset, a declaration moved to a header,
C written more plainly. `make` (both lines `OK`) is the check, and
`tools/try_func.py NAME [FILE]` compiles one source (or a scratch copy of
it) and compares one function with the original's bytes without linking
anything. The loop the functions were matched with (read, write, compare,
shape, permute, match or park, write up) is in [workflow.md](workflow.md);
what made code match, technique by technique, is
[matching_techniques.md](matching_techniques.md), with the passes behind
them in [docs/matching/](matching/README.md). Those techniques are why
much of the code looks the way it does: a workaround stays unless the
rebuild shows the same bytes without it. `tools/rename.py` renames a
symbol or a field everywhere once its name is known ("Renaming" below).

**A function's address.** `grep -w Init__6Cobjet build/langimg.sym` (or
`nm build/langimg.elf`), after `make`: the build is the original, so the
address is the original's. The link map (`build/<target>.map`) says which
object, so which source file, holds an address. A global's placeholder
name (`D_800C4A10`, `func_8001DA44`) is the address the disassembly first
gave it.

The data is C too: each file defines its own, where the original has it.
langimg's game code was built with `-fwritable-strings` (its strings are
`.data`, and identical ones within a file aren't merged), so each file's
literals are in its own data, in source order. The per-file data is the
small data, `.sdata`, from 0x800C46F0 ($gp; "Linking"); what comes before
it (chunk_01b, the game's `-G0` files', the PsyQ libraries') is `.data`.
Each file's data has to be exactly the original's bytes there, in order.

- **Flags.** The game's files have `-fwritable-strings` (`langimg_CFLAGS`).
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
  function after it in the data (chunk_56's `gTrackSpeedLimits`).
  A chunk with no literals of its own in the run defines its tables at the
  end of the file, after the functions, which keep reading them through
  their declarations. An unsized `extern int x[];` can simply be completed
  (chunk_65's `gSubdiv*`). Built with a large `-G` (traffic.cpp's -G1024),
  a table's address is one `la` without a smaller second declaration
  (`Traffic::s_patternCars`, `const` as it's only read, #1731): the tables
  once defined under second names and read through a scalar's declaration
  (racebikes' `gRiderPartIds`, draw's `gModelDrawByKind`, motobase's
  `gRevsSpeedTables`, raceslots' `gTrackMemBudgets`) are declared with their
  sizes, small data to their files' -G1024 or -G5956 (#1816).
- **Who defines a global** is told by where it sits, not by who reads it:
  the data between two of a chunk's own is that file's too. the sound engine's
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
  (the `"n_curmotoX"` a local of `CModuleMr3::Start` is initialized
  from, a writable string, ends chunk_37b's); each defines `static int
  sColours[4]` first. The others say the same for files not yet split
  so: chunk_46's run starts at 0x800C7F90 with `SceneSounds::s_player`, which
  by the colours at 0x800C7F94 is the last global of the file before
  (chunk_45c's, whose run ends there); chunk_60b's `gUnreadColours` (chunk_60's then) is the
  colours, so the next file starts there; `gRace` (0x800C5E14) is the last global of
  its file; one starts at 0x800C675C (chunk_32's word after it); and
  0x800C8D44 starts a file that holds `gRndSplitLength`,
  chunk_65's tables and `gScreen` and `gVrm`: chunk_65 and the old chunk_66 are
  one file, one source now (chunk_66 matches with chunk_65's flags).
- **A name inside a global** (an old splat label for one byte or field of
  an object, read through $gp) is the object's element or field read
  plainly. Most were the reading file's -G: a field of an object as big as its -G or
  smaller is one `lw $x, sym+off` to cc1, which ASPSX expands with its own
  `lui` into $x (render_world's `gFrustum.m_far`, #1617). The last two,
  racebikes' `D_800C75F6` and `D_800C75F7` (`gCrashFallTrack[2]` and `[3]`),
  were a declaration's size: racebikes declares the array `s8
  gCrashFallTrack[8]` ahead of crashbody.h's unsized one, so to its cc1 the
  array is small data, while crashbody sees it unsized (sized in the header,
  `CrashBody::Start` is 141 off). The original's two files declared it
  differently, so racebikes keeps that one local declaration.
- **A table of function pointers** (chunk_53's drawers) is `void *x[] =
  {(void *)Model::DrawF3, ...}`, the functions declared with their own
  parameters (mesh.h has the Env set's).
- **A string read twice but stored once** is one object, not two literals:
  a named `char x[] = "...";` (chunk_22's `gPageListName`, chunk_69's
  `gMenuBdVitesseName`), or a block-scope `static char` for the function that
  reads it. A literal in an inline function is one object for all its
  inlined copies, written out at the first (chunk_69's `Time69`, four
  calls, its two formats once each).
- **Strings in tables.** A table's literals are written out just before
  it, but a string in a table twice, or in two tables, is one object there:
  that table's strings are named arrays defined before it (chunk_70's
  `gMenuHooks`; chunk_45c's sound names were, until scenesound was built
  without -fwritable-strings, which merges them). Vtables are data too, written at
  the end of the file: a table of `{0, 0, fn}` entries in C (chunk_58,
  chunk_46).
- **The map**, and the tool that lists who uses each label
  (`tools/data_map.py`): [data_map.md](data_map.md).
- **One run per object.** An object's `.data` is one run, so a
  chunk owns one contiguous range. Where the original files don't follow the
  chunks (chunk_26 and chunk_27 interleave, and so did chunk_38 and chunk_39,
  one file now), the chunk whose range it is defines the other's data at its
  place (chunk_26 holds chunk_27's tables).
- **The data before the libraries'** (0x800B8734-0x800BCF5C) isn't the
  chunks' per-file data: it's the `.data` of the files built with `-G0`
  (no `$gp` in their code, their strings in `.rodata`), in link order: the
  CD audio library's (the CD audio's cdaudio.cpp), then the game's rumble
  (chunk_44b), display frame (chunk_52), game state (chunk_71b), memory
  card (chunk_73), timer (chunk_74b) and what follows it (chunk_74c). Each is built with `-G0` and
  maspsx_plus.py's `--space-to-bss`
  (docs/data_map.md, ".bss", has how the files were found). The CD audio
  library's starts with four words nothing reads (0x800B8734-0x800B8744).

A chunk is an 8 KB split, so one chunk can hold the code of several
original files, which didn't always declare a global the same way: one
read it through `$gp`, another as a plain global. When one chunk needs the
same global both ways (it's one of the chunk's `--small-externs` for most
functions, but one reads it with `lui`/`lw`), the functions that read it the
other way are another file: trackmap.cpp (`TrackMap::Draw` reads `gPacketNext`
with `lui`, otbufferbase.cpp's ordering tables with `$gp`), split from
screenlist.cpp in #1617, where it was a second name, `gPacketNext_far`.
raceslots' `gBikeSuffix_far` was the only way that file read `gBikeSuffix`:
it is plain `gBikeSuffix`, out of the file's small externs (#1617).
No second names (the assembler's `.set`) are left: `__throw` and
`terminate` are real functions (strutil.cpp), and match.h's `SECOND_NAME`
is gone (#1727).
No symbol is given an address by hand: every name is an object's, a second
name's or ld's.

### C++ names

The game is C++, built with GCC 2.91.66's g++, and its methods have GCC 2's
mangled names in the build's symbols: `__6Cobjet` (constructor),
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
- **Linkage.** A free function has C++ linkage (`SoundInit__Fv`): `extern
  "C"` is only where C linkage is needed, for a function defined outside
  C++ (the SDK's, whose headers in `lib/psyq/include/` wrap their own
  declarations; the `.s` files' and the C libraries') or one that a C or
  `.s` object names (`printf`; libgcc's `__throw`; the static initializers
  spelled out need none, "The constructor lists"). Variables
  aren't mangled by g++ 2.x, so their declarations don't need it either. A
  function's declarations must agree on its parameters' types, as its
  mangled name has them (#1727).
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
  them by their symbols (`MotoHumainInit`). A constructor's member initializer gives a store
  before the members' constructors (`DisplayBase() : m_2C(0x800)`). An inline
  constructor is inlined into `new` (`Screen`'s, its lens set up, then
  `Init`), as a stand-in class's was.
  **Declare classes outside `extern "C"`**: inside it GCC 2.91 drops a
  destructor's calls to the members' and base's destructors (and an empty
  one's delete flag test).
  A static object built by its file's users' counter (`if (++users == 1)`:
  `gTimer`, `gMr3ModuleRunner`, `gWorldViews`) is a plain definition (`Timer
  gTimer;`) in a file built with `-fconserve-space`: GCC makes it a common
  symbol and writes that counter itself, its sentry `__sn<name>` in the
  file's static initializer and finalizer (`_GLOBAL_.I.__5Timer`), as the
  original's (docs/data_map.md, "The users counts"). The timer's is; the
  files not moved to the flag yet keep storage only (an `_def` array
  labelled with the object's name) and the counter written by hand.
- **Singletons.** The one instance of a class (the level's skid mark pool,
  bound from its SDF variables) is the class's private static member
  `s_instance`, a pointer, reached through include/langimg/singleton.h's
  `Singleton<T>::Get()` (`static T *Get() { return T::s_instance; }`):
  callers write `Singleton<SkidMarks>::Get()->...` (#1887). The class makes
  the template its friend (`friend struct Singleton<SkidMarks>;`) and keeps
  no getter of its own. The getter compiles to the load the global gave;
  the member is defined where the global was (same section and order,
  docs/data_map.md), and code that takes its address (raceslots' SDF table,
  `&SkidMarks::s_instance`) is the class's friend too. `Singleton` isn't a
  base class: GCC 2.91 has no empty-base optimisation (without -fnew-abi,
  a whole-ABI switch 2.8.1 doesn't have), so an empty base takes the first
  word of the class (`struct A : Singleton<A> { int x; }`: 8 bytes, `x` at
  4) and these classes are laid over the game's data. Nor does the template
  hold the member: `template <class T> T *Singleton<T>::s_instance;` is
  written as a common in every object (`_t9Singleton1Z9SkidMarks.s_instance`,
  out of its section and renamed). A function-local static (`static T t;
  return t;`) isn't it either: it would test a guard and construct at every
  access, and the game has none.
  Two kinds stay globals. An object (not a pointer: `gDashboard`,
  `gHudContext`, `gStartLights`, `gGameState`, ...): its getter's
  `&s_instance` is one value GCC keeps in a register, where the global's
  address is formed again at each use, so the code changes (HudLayout::Draw
  241 instructions to 244, Dashboard::Show 143 to 142, CModuleMr3::Frame 3
  fewer, with a reference getter too). And a pointer without an initializer
  that isn't the first of its file's `.sbss`: GCC 2.91 writes a class's
  uninitialised static members before the file's other uninitialised
  globals (`gHudLayouts`, racehud.cpp's fourth, would move to the front).
- **Virtual functions.** A class whose vtable entries are its methods has
  them as `virtual` methods, overrides in its subclasses, and GCC writes its
  vtable ("Vtables", below): no `VtEntry` table, no method named by its
  symbol, no cast at a call. Callers make ordinary virtual calls
  (`delete b->m_bike`, `m->Bounce(n, 0x666)`). A table, method or call
  written by hand stays only with a reason in "What stays" (#1561).

What stays free functions, each with its reason in its header (#1471):
the math library's operations (none on the SDK's `SVECTOR`: they are
`SVector`'s members, svector.h) (vecmath.h; its "To" functions are Vector3's by-value operators, `a - b`,
`v * k`, `v >> k`, ..., and `d.SetCrossFix(a, b)`, a function returning its
destination as CrashBody::Contact needs (#1517). A result built into a vector
declared earlier was a new vector declared at its use (`Vector3 d = a - b;`,
its slot a freed one of the same size) or an operand (`v.Set(a - b)`, `v +=
s * k`, the temporary's slot reused statement after statement); `v = a - b`
is never it: g++ 2.91 builds a by-value result assigned to an existing object
in a temporary and copies it, whatever the class declares (tested: implicit
or user operator=, user constructors, -felide-constructors). Vector3's
`SetDiff`, `SetNeg`, ... (placement new of the result) stay only where
neither form gives the bytes (#1561); the operations on one vector, matrix or quaternion are
members: `v.Length()`, `a.Dot(b)`, `m->Mul(n, out)`, `m->Rotate(v, out)`,
`q->ToMatrix(m)`); functions taken by address into tables (the script's
and the menu pages' handlers bound by name, the face drawers of
`gModelDrawByKind`, the scene's key handlers): the tables hold plain function
pointers called with their context first (a `ScriptFn`'s `m_ctx`, the
`Scene` a page's hooks and callbacks get, a key handler's `ScenePlayer`), not
pointers to members, and nothing ties them to a class, so they stay plain
functions with the tables' own types (`ScriptFn::m_fn`, `SceneHook`,
`SceneAction`, `SceneCallback`, `SceneKeyFn`); functions over an array or a
global rather than one object (the angle cache,
`SceneSoundsSetup`, the HUD's context and progress gauge: `HudContext::Set`,
`Display::PlaceProgressGauge`, `CModuleMr3::ProgressGaugeDraw`, each on a global of words read
through `$gp`); functions whose object isn't the first argument
(`Cobjet::ScreenPosition`, `TrackPathPoint::Between`). Constructors that stay plain
`Init` methods or plain functions: where the original stores a vtable field
before a member's set-up (`Rumble`, `ModelMesh`), where a
destructor doesn't store the vtable pointer as GCC's would (the ones that
were CanimMoveCamera's, CobjetCameraMotion's, CobjetLightMotion's and
OtBuffer's are GCC's synthesized ones: "Vtables"),
where a static object is built by its file's users counter and its file isn't built with `-fconserve-space` yet (plain storage,
the constructor called by its symbol: the world views). (The modules' and the HUD items' vtable pointers, at 0x68 and 0x0C, are
where GCC puts one: "Vtables".) `gGameState` is built by GCC's static initializer
(gamestate.cpp, `-fconserve-space`): `Seat()`, `GameSettings()`,
`ChampProgress()`, `Record()` and `RecordTable()` are real constructors.
`Frustum()` is a real
constructor: its body's three empty loops (5, 3 and 3) are its member
arrays' (`FrustumVector`s') empty element constructors, and CModuleMr3's
constructor builds its members (the rumble, the gaps, the frustums, the
mesh) as GCC's, with `Rumble()` and `ModelMesh()`/`~ModelMesh()` real too
(they were `Rumble::Init`, `ModelMesh::Init` and `ModelMesh::Delete`). bikesound.cpp's
static initializer and finalizer are GCC's (`-fconserve-space`, the old
`SfxStaticInit`/`SfxStaticFini`): `gSndWorld` (`SndWorld() { Init(); }`,
`~SndWorld() { Quit(); }`, inline, with empty inline constructors for
`SndEmitter` and `SndListener`: the two empty array loops, 63 and 1 down
to -1), then `gSfxMotoSounds`, five `BikeSounds`, each built under its sentry
(`__sngSndWorld`, `__sngSfxMotoSounds`), in the order the file defines them.
`SndWorld::Init` stays a plain method the constructor calls: its stores
come before the listeners' `Init` calls, so it can't be that
constructor's body.

The counter-built statics GCC builds itself (-fconserve-space, the sentry
`__sn<name>`, `_GLOBAL_.I/.D.<first global>` in the constructor lists): the frustum
(`gFrustum`), the random fractions (`RandomFractions`, its constructor the
table's loop), the menus' settings table (`gMenuData`: an aggregate of
variables, so built at start-up, each entry a cleared temporary copied in),
the bikes' sorted lists (an empty `AnimListsSort` whose constructor sorts
them), the game state, the environment map (`gEnvMap`, draw_colour.cpp: `EnvMap`'s
constructor is empty, so its initializer is the sentry's count alone, the old
`DrawStaticInit`; racebikes.cpp and anim.cpp, at -G8, read its fields by
second names: as fields GCC shares their address with racebikes' pointer to
the whole, and anim's loads change order, also at -G1024) and the particles (`gParticles`, defined in
raceplaces.cpp: `Particle`'s empty constructor gives the two loops of 100 of
the old `Mr3StaticInit`, and particle.cpp's static initializer, which builds
none, shows the object isn't defined there), the bike sounds' world and
entries (`gSndWorld`, `gSfxMotoSounds`, above) and the track camera's vectors
(worldview_end.cpp: seven `TrackCamVector`s, Vector3 with an empty
constructor, so its initializer is the seven sentries' counts, the old
`WorldViewStaticInit`; their commons are 12 bytes aligned to 8, which is
what the four-word "vectors" of the old .sbss were, and worldview_cam.cpp,
at -G1024, reads their fields through $gp as the same file's commons).
Those still hand-written, and what was tried:
- anim.cpp's `PoseStaticInit`: `Pose::s_defaultPosition` and
  `Pose::s_defaultAngles`, each built from a zero vector under its own count. A
  constructor on `PosePosition`/`PoseAngles` would run on every local of
  them (anim.cpp, crashbody.cpp), and an empty default one leaves an empty
  loop on a local array (`PoseAngles z[2]`). Tried with -fconserve-space
  (a dynamically initialized object gets a sentry too): `PosePosition
  Pose::s_defaultPosition(Vector3::Make(0, 0, 0))` with a converting
  constructor gives the code but one store of the zero vector through $sp
  where the original's goes through the argument's register (also with a
  by-value or NRV-function form, which adds a copy); the angles from a
  function returning by value fold the zero x the original reads back. The
  original likely had Vector3 and SVECTOR-like constructors. Also tried
  (#1968), with -fconserve-space: the function's two blocks as the inline
  constructors of two empty objects (`gPoseDefaultPosition`, ...) give its
  sentries and its order, but GCC inlines the vector's `Zero` into the
  inlined constructor and stores all three zeros through `$sp` (the
  original's second and third go through the argument's register, as the
  plain function's do), and folds the angles' x as well; `= Vector3()` and
  `= SVector()` temporaries are cleared with `memset` calls.
- (#1617) modulerunner.cpp's `gModuleList`, `gModuleNextId` and
  `gModuleTime` are gone: `ModuleRunner::Frame` reads `gMr3ModuleRunner.m_list`
  through `$gp` with the runner in modulerunner's `_SMALL` (ASPSX reached a
  common's words through `$gp` whatever its size, maspsx_plus.py; its `la`
  stays lui/addiu, as ASPSX never wrote an `la` from `$gp`), and scene_module
  at -G1024 reads `gMr3ModuleRunner.m_time` and `m_nextId` as unsplit
  accesses (lui), the original's.
- mr3pic.cpp's `DashboardStaticInit` (the static initializer of racehud.cpp to mr3pic.cpp) (no sentry: the file has no
  -fconserve-space) clears gHudContext and calls `Dashboard::Init` on
  gDashboard. Tried: `HudContext()` and `Dashboard()` (Init from
  gDashboardDef) as real constructors give its code, but GCC builds the
  objects in the order they are defined, which is also their .sbss order
  without -fconserve-space: the original builds gHudContext first with
  gDashboard first in .sbss (as commons, -fconserve-space, each would get a
  sentry the original's initializer hasn't).
- gamestate.cpp's `gTextWork` is font.h's `char gTextWork[0x100]`: its
  readers are all built at -G5956, where the sized buffer is small data (one
  `la`), as the `char` it was declared as before (#1816).

The mangled names come from the build: `build/langimg.sym` (or `nm
build/langimg.elf`) after `make`, at the function's address. For
reference: `Name__<length><Class><arguments>`, the arguments `i` int, `Pi`
int *, `PUc` unsigned char *, `P5Track` Track *, `G7Vector3` a Vector3 by
value, `T1` the first argument's type again; a static method's are its
explicit ones; `__<length><Class>` the constructor, `_._<length><Class>`
the destructor.

### Vtables

GCC writes the vtables (#1561). Checked with g++ 2.91.66 on test files and on
the game's own classes (MotoBase, MotoAi):

- **The layout.** A vtable is GCC 2's without thunks (`-fvtable-thunks` is
  off by default): a null entry, then per virtual function `{short delta,
  short index, void *pfn}`, delta and index 0 outside multiple inheritance.
  That is `VtEntry` (vtable.h) exactly, and a virtual call is GCC's: the
  vtable pointer loaded, the entry's delta (`lh`) added to `this` in the
  call's delay slot and its function (`lw`) called.
- **The vtable pointer** (`_vptr$Class`) is placed after all of the data of
  the class that first declares a virtual function, wherever in the class
  the virtuals are declared (`struct H { int a, b, c; virtual void f(); int
  d; }`: d at 0x0C, the pointer at 0x10); a subclass's fields follow it.
  So a vtable pointer at 0x0C (the HUD items: hud.h's HudObject, its virtuals
  pure, so GCC writes no vtable and no store of its own) is a root class with 12 bytes
  of data whose subclasses add the rest, and 0x50 (Cobjet) or 0x68 (the
  modules) the root class's size.
- **Which file.** Without `#pragma interface`, GCC writes a class's vtable
  in the file that defines its first non-inline virtual function (its key
  function), and for a class with none (its virtuals all inherited or
  inline: the class table's texts and HUD objects) in every file that
  needs it, with its synthesized destructor: the game's copies in
  modulemenu.cpp and raceslots.cpp. `#pragma interface` in a header plus
  `#pragma implementation "header.h"` in one file puts every vtable of the
  header's classes in that file. The flags (`+e0/1/2`, `-fweak`,
  `-fno-default-inline`, `-fall-virtual`) don't change where or in what
  order.
- **The section.** GCC writes vtables to `.rdata`, after the file's other
  data, in the reverse order the classes were defined. The game's `-G8`
  objects have them in their data (`.sdata`), after the other data, 4-byte
  aligned (`_vt.8MotoBase` at 0x800C766C), and the `-G0` display's in
  `.rodata`. No compiler flag gives that without changing code: `-fpic`
  puts them in `.data` but changes jump tables and addressing everywhere;
  a larger `-G` (16 and up) puts them in `.sdata` but changes the address
  costs of 6 to 9 files. So maspsx_plus.py's `--data-as-sdata` (the game's
  `-G8` files) writes GCC's vtables in the file's data, aligned to 4, the
  jump tables staying in `.rodata` (as it writes the file's `.data` as
  `.sdata`).
- **Small data.** A file whose addresses of tables are each one `la` (an
  unsplit `lui`/`addiu` into the register that keeps it, where GCC's split
  address would put the `lui` in another) had the tables as small data for
  cc1: the bike sounds' file (bikesound) is built with `-G1024`, as the
  sound library, and its vtables' addresses in its static initializer (the kinds'
  inline constructors) and its tables' come out as the original's with no
  table "declared small". GCC then writes the vtables in `.sdata` itself;
  maspsx_plus aligns them to 4 there too. So are frustum, raceframe,
  racecamera and racestep (-G1024: `gFrustum`, the replay paths, their
  tables) and raceclock (-G8192: `gGameState`'s fields): their aliases and
  second-name tables gone, the same bytes. Not every file: -G1024 for the
  whole game changes 9 of the 71 objects (scene, gamemenu, modulemenu,
  raceplaces, racebikes, racesetup, racepanel, menupages, render), whose
  medium tables (12 bytes up) the original splits; those keep -G8 and
  their aliases (none of the 7 game files now, render still: "Fields of
  big objects", below). Swept per file (-G8 to -G8192, each object compared
  section by section with the aliases gone): cobjet, draw_env, scene,
  scenesound and uilist match from -G1024 (cobjet's matrix stack, 1024
  bytes; draw_env, scene from 12: `gEnvMapLight`; scenesound from 1024:
  `Sfx::s_raceNames`; uilist from 56: `gFaceTextures`) and take it. So does
  anim (#1617): from -G56 `Anim::DrawKind1Lit` reads `gEnvMap`'s fields
  (`gEnvMap.m_uv.t[0]`, ...) each with its own `lui`, in the source's
  order, where at -G8 GCC shares `gEnvMap`'s address and second names
  (`gEnvMapUV00` to `gEnvMapUVTy`) and a reordering stood in. racebikes'
  `BikeDraw` stores `gEnvMap.m_index`, `m_texture` and `m_model` as fields
  too (#1617): its colour's switch written in place, with the surface's
  variable `k` then holding the texture's index (`k = 0x9E;
  gEnvMap.m_index = k; gEnvMap.m_texture = Vrm::s_table[k];`), gives the
  original's $a0/$v1 (one pseudo for both: local alloc then takes the
  texture first). The permuter found it on a reduced copy (2 h 48 min, -j2);
  the two nested do-whiles around the colour (the clut's loop weight) are
  gone with the second names. scene's
  `gPageListName` (9 bytes) is defined after its two readers, so they don't
  see it small. menupages (`StartPage::CheatKey` reads the 352-byte
  `gCheatSeqs` as one `la`) is -G5956 since #1617, its 10-byte strings and
  `gMenuData` declared `[]` ("Fields of big objects", below).
- **Fields of big objects through second names (#1561).** Once `$gp`
  relocations were worked out against the real base (`src/langimg/gp.ld`,
  "Linking"), a `$gp` field access at any offset assembles, and the second
  names into `gGameState`, `gTimer`, `gFrustum`, `gDashboard`, `gHudContext`
  and `gStartLights` turned out to be a reader's cc1 `-G`: built at -G5956
  (`sizeof(GameState)`), raceclock, racecamera, racestep, racedraw,
  raceframe, raceslots, modulemr3, bike, raceentry, motoai, main, cockpit,
  frustum, dashboard, scenesound, cardpages and bikesound read
  `gGameState.m_mode`, `gTimer.m_frameMs`, ... with the original's bytes, and
  at -G1024 rider, particle, draw, scenelayer, vecmath, crashbody and motobase
  read `gTimer`'s and `gFrustum`'s fields. The same object is also what the
  original's aliasing shows: raceslots' seats loop reloads `m_bike` after
  each byte store into `m_seats` (a volatile stood in), traffic's time read
  stays above the car's stores. Two declarations mattered: `Vrm::s_table` is
  declared `[]` (as 292 words it is small at -G5956 and racedraw's la
  differs), and `gRaceFont0` is a `Font *[4]` defined in racehud.cpp
  (declared in racepanel.h, #1617: racepanel and racesetup at -G5956 read it
  as the table, `RacePanel::InitFonts`'s four `$gp` stores `gRaceFont0[0]` to
  `[3]`; `gRaceFont1` to `gRaceFont3`, second names, are gone). racesetup, racepanel and raceplaces are -G5956 too (#1617): what
  looked like medium tables the original splits were a pointer and local
  initializers. racesetup matches as it is. racepanel's `RacePanel::UpdateRow`
  takes `HudContext *h = &gHudContext` after its early return (the split la
  and two offsets), as racehud.cpp's functions do. raceplaces' music tables
  are `RaceReset`'s locals initialized from constants: GCC writes such a
  constant once (the replay's, read twice, is one copy) in the file's data
  where the function is compiled. Its address is a constant's label, which
  is never small, so it's split at any -G. Its strings are defined before the
  functions, so the constants follow them as in the original's data.
  racebikes too: the players' pad handlers are one table, `PadHandlers
  gMr3PadHandlers[2]`, declared `[]` in controls.h, so its halves'
  addresses stay split (they were four objects before). gamemenu too: its
  strings are all declared `[]` before their definitions, as it did for its
  short ones, so they stay split. menupages the same way (its two strings
  read before their definitions, and `gSetupBankByClass` declared `[]` as
  `gChampSetupBankByClass` already was), and `gMenuData` is declared `[]` in
  menupages.h. modulemenu is -G5956 **without** `-fwritable-strings`. Its
  data is literals and constants in the order of their first use. GCC
  shares identical literals only without that flag, and two strings the
  original reads twice but stores once show it: "erreur" (twice in
  `ShowRaceResult`'s first table) and "sc.quick" (its third table's first
  entry, and the page opened after a race of flag 4). `ShowRaceResult`'s
  four tables and `Start`'s two setup tables are locals initialized from
  constants. The world map's four id tables are `Start`'s statics (small,
  one la each). The SDF names, the end movie's message and path and the
  memory message are literals at their calls. The table copied and never
  read (`c`, the original's copy) needs `-Wno-unused` (the original wasn't
  built with `-Wall`). raceplaces, gamemenu, screenlist and scenesound are built the
  same way: their strings, named before only so that one read twice is one
  object or to keep their order, are plain literals. With that, no second
  name into gGameState is left:
  gamestate.cpp's 57 are gone (#1617). render_world
  (-G1024) reads `gFrustum.m_far` as a field too: the CD volume, the bit
  streams and the planes, chunk_66's end, are files of their own (cd.cpp,
  bitstream.cpp, plane.cpp at -G8), so the 131-byte `gCdPath` stays big data
  (#1617); worldview_cam (-G1024) and raceplaces (-G5956) read `gFrustum.m_far`,
  `m_farMax` and `m_baseHalfFov` as fields (#1617); every file
  reads `gTimer`'s fields as fields (#1617: timer.cpp's six second names
  gone): racecamera's `CameraTrack` reads `gTimer.m_runTime` into a local
  before the call, racebikes' replay record `gTimer.m_frameMs` likewise (as
  the arguments themselves one register differs), raceplaces the bit-field
  `gTimer.m_now.m_t >> 9` (was the word `gTimerNowWord`, shifted).
  racecamera's probe offsets are one table of 3-byte `ProbeOffset`s read as
  `gCamProbeOffsets[i].x`, `.y`, `.z` (#1617: the second names `D_800C66ED`,
  `D_800C66EE`, the const asm-label aliases and CamCollider::ProbeFloor's four
  `KEEP_LIVE_G`s gone). The original defined the table, and the race kinds'
  flags `gTrackWallProbes` after it, `const`: the reads are unchanging, so sched2
  moves the second loop's byte loads over the stores, and at the file's
  -G5956 a const table is small data like any other, so it stays in the
  file's data. racebikes' `gAnimSortLists` is an `AnimChannelList[4]` read
  as `[i].m_list` and `[i].m_n`, and the crash shapes are
  `gFallRows[6][2][5]`, which crashbody reads as `[c][0]` and `[c][1]`
  (#1617: `D_800C75D8` and `D_800C7601` gone). worldview_cam calls
  `gFrustum.SetView` (`gFrustumSmall` gone). racebikes' `D_800C75F6`
  and `D_800C75F7` (`gCrashFallTrack`'s bytes 2 and 3, which the original
  reads through $gp) are gone too: crashbody.h's declaration is unsized, so
  racebikes declares `s8 gCrashFallTrack[8]` before its includes, with
  `gCrashFallTrack` among its small externs, and `RaceEntry::Animate` reads
  `gCrashFallTrack[2]`, `[3]` and `[m_crash.m_fall]` plainly. Declared `[8]`
  in crashbody.h instead, crashbody (-G1024) sees it small too and
  `CrashBody::Start` is 141 off (its `la` scheduled as one instruction). So
  the two files declared it differently: racebikes, which defines it, sized;
  crashbody not. This is the one declaration kept out of a header, by
  decision.
- **The entries.** A class that declares no destructor gets GCC's
  synthesized one, which doesn't store the vtable pointer, only calls the
  base's: `_._15CanimMoveCamera`, `_._18CobjetCameraMotion`. GCC writes it
  after the file's other functions, with the deferred inlines.
- **The order at the end of a file.** finish_file writes the deferred
  inlines from a list kept newest first: a class's implicit destructor joins
  it when the class is defined, an inline function when its body is
  compiled. So the synthesized destructors come before an inline's copy
  only when their classes are defined after the inline's body: cobjet.cpp
  includes vecmath_late.h (Matrix::Rotation's body) after its callers and
  then cobjetmotion.h (CobjetLightMotion, CobjetCameraMotion,
  CobjetInterface), and gets the original's `_._18CobjetCameraMotion`,
  `_._17CobjetLightMotion`, `Rotation__6MatrixP7SVector`. Among
  themselves the destructors (and the vtables) come newest class first.
- **Mid-file is a file's end.** GCC writes a synthesized destructor only at
  the end of a file (finish_file), whatever uses it (a direct call, a local
  object, `delete`, `new`: tried). So the original's `_._15CanimMoveCamera`
  after `CanimMove::AngleNear`, and a vtable order no single file gives (CanimBase,
  CanimMoveCamera, CanimMove, CanimSide, CanimVertex), are four files, each
  with its vtables at its data's end: canim.cpp, canimmove.cpp,
  canimside.cpp, canimvertex.cpp.
- **An inline constructor of a class with a key function** is written out
  in the key function's file (its members are "implemented" there, and
  public). CanimMove's would be (`__9CanimMove`, not in the original), so its
  one constructed field is a member with its own inline constructor
  (CanimMovePath) and CanimMove has GCC's implicit one, which is written only
  where it's not inlined.
- **A vtable's address.** GCC splits it into `%hi`/`%lo`, which the scheduler
  can move apart; the original's are one `la` each (a small-data symbol to
  cc1): canim's files build with `-G1024` for cc1 (as the sound engine does).
  cobjet.cpp is built so too: its angle cache's tables and matrix stack
  are plain arrays (defined before their readers, the stack static), each
  address one `la`.

The modules (module.h, mr3.h: CModule, CModuleKeep, CModuleGameMenu,
CModuleMenu, CModuleMr3) are GCC's in full (#1561): CModule's 24 virtual
functions after its destructor, the subclasses' overrides, and the three
classes' own (CModuleGameMenu::InitScene, CModuleMr3::SetupRace and
FreeBikes); their callers (ModuleRunner, the race's files) make plain
virtual calls. What it took and what stays:

- **Two files cut where the vtables say.** GCC writes a file's vtables
  together at its end, so the game menu's vtable, its pad handlers' zero
  table and CModuleKeep's vtable (in that order in the original's data) are
  two files: gamemenu.cpp ends with CModuleGameMenu's, and CModuleKeep's
  methods are a file of their own (modulekeep.cpp), whose data is the pad
  handlers then its vtable, and whose code ends with GCC's destructor (it
  declares none: the synthesized one, which doesn't store the vtable
  pointer, is the original's). Likewise the menu's pad handlers and the two
  bytes after them begin modulemr3.cpp's data, after CModuleMenu's vtable.
- **modulekeep.cpp takes cc1 `-G1024`** (the sound engine's: maspsx keeps
  `-G8`). With `-G8` GCC splits the vtable's address in CModuleKeep's
  constructor and schedules `lw $ra` after its `lui`; the original has the
  address as one `la` (what the hand-written version got by declaring the
  table an `int`). Field orders, member initializers, an inline constructor
  and `-fno-schedule-insns`/`-fno-schedule-insns2` don't give it; `-G1024`
  does, and the rest of the file is the same with it.
- **The never-called entries.** CModule's entries 8 to 17 aren't called
  anywhere in the game, and only two are overridden, so they're named from
  their bodies: `Ready`, `Allowed`, `Accepted`, `Valid`, `Enabled` (1 in
  every class), `IsGameMenu` (0, 1 in CModuleGameMenu: the only kind that
  answers it), `Busy` (0 in every class), `Ignore`, `Skip`, `Pass` (empty;
  CModuleMr3's `Ignore` is empty too, in raceframe.cpp between
  `CModuleMr3::Message` and `CModuleMr3::DrawCrouch`, which says nothing of
  its use). The names are honest about what's known, nothing more.
- **Create and Start take `int *args`**, the message's argument (its first
  word the display; Mr3RaceArgs for the race), as ModuleRunner passes it to
  every kind; CModuleMr3::Start reads it as its Mr3RaceArgs.
- **The class table's copies.** `_vt.12CobjetEnvMap` and CobjetVFonts'
  copy, which follow CModuleMenu's vtable, are GCC's: CobjetEnvMap is a
  class (envmap.h), cobjettext.h has no `#pragma interface`, and both are
  defined before mr3.h, so GCC writes them after CModuleMenu's (last class
  first) and their destructors at the file's end (EnvMap's synthesized one,
  then VFonts' inline `~CobjetVFonts() {}`, which stores the vtable pointer).
  CModuleMenu::Start's CanimMove is a plain `new CanimMove`: built by hand
  before (CanimBase's constructor, `_vt.9CanimMove` through an asm-labelled
  `int`, the field), as with -G8 GCC split the vtable's address and
  CanimVertex's and CanimMoveCamera's registers swapped (#1561); at the
  file's -G5956 the 64-byte vtable is small data, one insn, and the
  registers come right (#1816).

The race's slots (raceslots.cpp, module.h) are GCC's too (#1561):

- **ModuleSlotsOwner** has 16 bytes of data and four inline virtual
  functions (`Load`, `Start`, `Stop`, `End`, each returning 1), so its
  vtable pointer is at 0x10 and, with no key function, GCC writes its
  vtable and the four functions where it is constructed. **RaceSlots**
  overrides them (its `Load` the key function). The callers in
  ModuleRunner::RunMessages make virtual calls, `m_slots.m_owner->Start()`
  (no workaround: the count of the slots' modules added after `Load` is a
  variable of its own, `n`, not the messages' `made` reused, which gives the
  registers and the call's `$a0`).
- **The class table's copies** in raceslots.cpp (CobjetVFonts, CobjetHud,
  Cobjet2dVFonts and its base) are GCC's: cobjettext.h defines Cobjet2d
  (Cobjet2dVFonts' base, a name by analogy: a CName with flags, its own
  root class, its vtable pointer at 0x08, its destructor clearing the
  flags' low bits), Cobjet2dVFonts, CobjetHud, CobjetVFonts, in the reverse
  of the data's order.
- **The end of the file** is finish_file's: GCC's static initializer, then
  the deferred inlines newest first: TrackMemBudget::Scale and Size (inline
  methods defined after their callers, so not inlined into them),
  ModuleSlotsOwner's four (End to Load), the class table's destructors.
- **gMr3ModuleSlots** is a plain definition under `-fconserve-space` (#1568's
  pattern; its sentry `__sngMr3ModuleSlots`), built with cc1 `-G1024` (each
  vtable address one `la`, the object's words stored through `$gp`).
  maspsx_plus writes a common named in `--small-externs` as small data
  whatever its size (ASPSX's: the original stores gMr3ModuleSlots' words through
  `$gp`). The file's other uninitialized globals become commons too, which
  GCC writes in the order they're first declared and maspsx_plus in the
  reverse: the race's four argument words are plain definitions, declared
  in mr3.h last word first (`gRaceArgsCourseKind, gRaceArgsLaps, gRaceArgsMode,
  gMr3RaceArgs`) and CModuleMr3::LevelFileName's buffer after them, for the original's
  order. As one Mr3RaceArgs (what the module is posted) the order comes out
  right too, but modulemenu.cpp, which posts its address, then takes it for
  a 16-byte object and splits the `la` (and `-G16` there changes
  ShowRaceResult).

A class whose vtable is still a `VtEntry` table (a table of its own in its
file, or kept by a `#pragma interface` in its header) is one not converted
yet, or one listed under "What stays" with its reason: the order GCC writes
a file's vtables in doesn't give the original's.

### Renaming

`tools/rename.py` gives a placeholder its name everywhere at once. Names
are byte-neutral, but a missed spelling breaks the link or, worse, the
match, so don't rename by hand:

```sh
tools/rename.py langimg D_800C4A10 gRaceClock
tools/rename.py langimg --map names.txt
tools/rename.py field src/langimg/anim.cpp Anim62 m_04 m_model
tools/rename.py field --map fields.txt
```

A **symbol** rename (lines of `OLD NEW` in a `--map`) replaces the word (a
member access `gTimer.m_now`, a cast or an asm string included, but not a
piece of a mangled name like `_vt.6Cobjet`; `tools/rename.py selftest`
checks these) in the target's sources and headers (the hand-written `.s`
files among them), in `docs/` and in the Makefile. The names are the
sources' own: nothing else lists them, the build's symbols come from the
ELF. With a build there, `OLD` has to be one of `build/<target>.sym`'s and
`NEW` not yet one. A C++ method is renamed in its class (its mangled name
follows). The Makefile matters: each chunk's `--small-externs` list names
the globals it reaches through `$gp`, and a renamed global missing from
its list is reached with `lui` instead, which changes the size of the code
(#767 was 0x18 bytes off). Then `make`: both lines `OK`.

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
side in both: a rotation matrix from an `SVector`'s angles and an
three shorts from a `Vector3`.

Such a function is defined once, in its header, and GCC writes the copies
itself (#1517): `MatRotationSV` and `SVector::FromVector` are declared `inline` in
`vecmath.h` and get their bodies in `vecmath_late.h`, which each file that
calls them includes after its code. A call made before an inline's body stays
a call, and GCC then writes the function out once per file, local, after
every other function (in the reverse order of their bodies): the original's
copies, at their addresses. The copies keep the function's name (local
symbols, one per file). One file of the original is two objects here
(racestep.cpp's calls reach the copy at the end of raceplaces.cpp):
`race_rotation.h` defines `Matrix::Rotation` under `#pragma interface`, and
raceplaces.cpp's `#pragma implementation` makes GCC write it there as one
global function, after the static initializer as the original's.

Copies also show where one original file ends and the next begins. A
function with the same code but another meaning isn't a copy: the class
table's trivial destructors, or two classes' constructors that both just
return `this`. To find copies, compare the functions' code with the
relocated fields masked.

### Headers

The SDK's functions and types are declared by `lib/psyq/include/`'s headers,
split as the SDK's are: `libapi.h`, `libcard.h`, `libetc.h`, `libgpu.h` (with the GPU's
packet codes), `libgte.h`, `libcd.h`, `libsnd.h`, `libspu.h`, `libpress.h`,
the libc's `stdio.h`, `stdlib.h`, `string.h`, `memory.h`, `stddef.h`,
`stdarg.h`, `sys/types.h`, and `inline_c.h` (the GTE's instructions as the
game's code drives it). Each wraps its functions in `extern "C"` itself, as
Sony's do; they're written from their use (no Sony header is copied in), and
a file includes the ones it uses (`#include <libgpu.h>`).

A class, struct, function or global is declared once, in its subsystem's
header under `include/<target>/` (#99), and the chunks include it:
`cobjet.h` (chunks 02-03's `Cobjet`, the scene's objects, its subclasses and the lists of them, `CobjetList`), `vector.h` (`Vector3`), `svector.h` (`SVector`, libgte's `SVECTOR` with the game's helpers as members, as `Matrix` derives `MATRIX`), `camera.h` (the camera and its lens,
`gCamera`, `CameraLens::Update`), `anim.h` (the animated models of chunks 62-64:
their models, channels, poses and tracks, and every function of the
subsystem), `backdrop.h` (chunks 64-65's backdrop, its models' faces) and
`render.h` (the world's renderer of chunks 65-66: its vertex and its state
in `$t9`), `frame.h` (the frame's packets and ordering tables, `OtBuffer`,
and the globals every drawing chunk shares) and `screen.h` (`Screen`, a view
drawn to, with its lens, its set-up and deletion, and chunk_65's layout of its rectangle and depth) and `display.h` (chunks 51-52's display: its
environments, packets, list of screens, flip and callbacks, and the holder
that makes it, kept in `gDisplayTable`), `script.h` (chunk_67's script evaluator and the expressions it runs), `module.h` (the modules of chunks
23-27: `CModule`, their base, chunk_24's `CModuleKeep` on it and its methods, the game menu's and the menu's modules, `CModuleGameMenu` (with its keys, `GameMenuKeys`) and `CModuleMenu`, their virtual functions as methods named by entry (`CModuleMenu::Frame`), and chunks 25-26's runner, `gMr3ModuleRunner`), `mr3.h` (`CModuleMr3`, the race's module, which `race.h`'s sorting takes, and `gRace`, the one running), `scene.h` (the scene the modules show, the menus' "UI manager" of docs/formats/sdf.md: `Scene`, its pages, their rules, events and named lists, the code bound to it by name, and chunks 20-23's functions on them) and `menu.h` (chunks 18-21's widgets: `Widget` and its actions' subclasses, their controls, lists and groups) and `menupages.h` (chunks 69-71's menus' pages: the tables of code bound to the scene by name, and the card pages' task, `CardTask`) and `vecmath.h`
(chunks 67-68's math library: division and square roots, matrices,
quaternions, random numbers and the vectors' operators on `Vector3`,
`Matrix` and `SVector`; a matrix's translation is passed as
`(Vector3 *)m->t`) and `strutil.h` (chunk_74's small library: strings
through a case-folding table, numbers and times as text, CRC-32, the speeds
in the units chosen) and `keyseq.h` (the cheats' button sequences) and
`archive.h` (chunks 71-72's CD reader and MR3.DAT: `Archive`, its entries,
`Archive::LoadFile`; chunk_65's direct reads of sectors, `Cd::ReadRaw`, and the volume descriptor) and `memcard.h` (chunks 72b-73's memory card: its events, files,
saves, directory and slot) and `timer.h` (chunk_74's frame timer, `gTimer`,
and the clock) and `sdf.h` (chunk_74's SDF and DXR loaders) and `loading.h` (chunk_72's
start-up and loading screens, and `Vrm::s_table`, the VRAM bank's chunks the game uses by index: textures, fonts, palettes) and `dashboard.h` (chunk_04's dashboard: the rev counter's needle, the gear and the lights, which chunks 57-58 fill in) and `skidmark.h` (chunk_07's skid marks: a pool of nodes linked into marks, the level's one behind `Singleton<SkidMarks>::Get()`) and `particle.h` (chunks 06-07's particles: their kinds, `gParticles`, emitted, moved and drawn, and the random fractions they're spread by) and `collision.h` (chunk_04's collision surface: its faces, their lookup, heights and walls, and `CollPos`, where a position is) and `race.h` (chunks 04-05's track: its gates, gate lists and racing lines, and
the race's places on it, `RacePos`; its entries, `RaceEntry`, whose drawn model and the
player of its tracks are anim.h's, its two shadows shadow.h's) and `gamestate.h` (chunks 71-72's game state,
`gGameState`: the settings and progress the menus edit, the player's bike setups, the
tracks' records, the race's seats, mode, points and ranks) and `vrm.h` (chunk_65's texture bank, the .Vrm loaded: `Vrm::Load`, its chunks, `Vrm::FindChunk`) and `plane.h` (chunk_65's planes, `Plane`, and a point's distance from them) and `world.h` (the level's ground, SDF root 6: `World`, the race module's `m_world`, its grid's cells, sectors, blocks and mesh; chunks 60b-61's `WorldView`, each player's view of its sectors, `gWorldViews`, and the pools it keeps them in, `NodePool`, `PiecePool`, `IdTable`) and `frustum.h` (chunks 05-06's view frustum: its
planes on a camera's lens, culling and ground cells, and `gFrustum`) and `hud.h` (chunks
44-45's HUD: its items, texts and sprites, placed on a screen and moved, the
list of those shown, `gHudVisibleList`, and the players' feeds of texts) and `sfx.h` (chunks
45c-47's sounds on the sound engine: its world, `gSndWorld`, the banks loaded, sounds
played and stopped, the volumes; and the engine's functions as the game calls
them, `sound.h`'s own declarations clashing with vecmath.h's) and `replay.h` (chunks
45c and 47's recorders of a bike's controls and of its path, `ReplayInput` and
`ReplayPath`, each on `bitstream.h`'s `BitStream`, chunk_65's bit stream: values of a
few bits packed into words) and `scenesound.h` (chunks 45c-46's scene's sounds: `SceneSounds::s_sounds`,
its players' sets, the sounds playing and their voices) and `bikesound.h` (chunks
46-47's bikes' sounds: `BikeSound` and its two kinds, `gSfxMotoSounds`) and `track.h` (the track's sections' points, race.h's `TrackPathPoint`: their edges and directions, a section's points, `TrackSection::Walk`) and `ease.h` (chunk_45b's eased value: `Ease`, a value moved towards its target, `Ease::Step`) and `rumble.h`
(chunk_44's pad vibration: `Rumble`, the pads' patterns and strengths, `Rumble::Update`) and
`racepanel.h` (chunk_56's race panel: `RacePanel`, the texts the race's HUD shows, the level's behind `Singleton<RacePanel>::Get()`) and `cockpit.h` (chunk_17's cockpit view: `Cockpit`, a racer's first-person view, its model's needles, digits, gauge and poses, and the camera at its eye) and `trackvis.h` (chunk_17's track visibility: `TrackVis`, each player's sections by the track's progress, their grids of cells, `TrackVis::s_instance`) and `crashbody.h` (chunk_17b's crash body: `CrashBody`, the rider flying off as a rigid body of a few points, `CrashPoint`s, on its `RaceEntry`) and `canim.h` (canim.cpp's scene animations, what `gCobjetAnims` holds: `CanimBase`, their placeholder base, and the class table's `CanimMove`, `CanimMoveCamera`, `CanimSide` and `CanimVertex` on it, their rings of keys and clocks; cobjet.h includes it) and `font.h` (chunk_55's fonts: `Font`, its texts measured and drawn with their kerning, the colour and alignment the `gFont` globals set, chunk_56's kerning tables of the language's file, `KernTables::s_instance`, and the table of keys and values the fonts are kept in, `KeyTable`, `gFontTable`) and `picture.h` (chunk_58's pictures: `WorkBuf`, the work buffer they are decoded in, `WorkBuf::DecodePicture`, a BS picture through the MDEC into VRAM, and the texts in the language played, `gTexts`, `Texts::Get`) and `music.h` (chunks 72d and 74c's music: the CD audio's player wrapped, `Cd::MusicPlay`, `Cd::MusicStop`, `Cd::MusicUpdate`, and one track played, stopped and ended, `Music::Play`, `Music::Stop`, `Music::Ended`) and `motobase.h` (chunk_41's bikes' base class, `MotoBase`, a placeholder name, a `Cobjet`: the fields bike.h's `CobjetMotoHumain` and chunk_42's AI bike share, and that bike, `MotoAi`; their methods) and `envmap.h` (chunk_54c's environment map: `EnvMap`, a texture laid over a model, its UVs from the normals as seen from a light; the one drawn with, and `EnvMap::SetMatrix`) and `rider.h` (chunk_08's rider: `RiderState`, the pose on the bike, `RiderState::AnimRide`, `RiderState::Reset`; the state is the race entry's from `m_3EC`) and `sprite.h` (chunk_51's sprites: a texture drawn aligned at a place, `SpriteDraw`, `SpriteDrawScaled`, in the mode, level and colour the `gSprite` globals set) and `faceanim.h` (chunk_38's texture animation of a model's faces: `FaceAnim`, frames in rows on the texture, `FaceAnimSetFrame`; the cockpit's digits and gauges) and `trackcam.h` (chunks 61-61b's track cameras: `TrackCam`, a camera set along the track with the zone it applies in, and `TrackCamSet`, CModuleMr3's list of them) and `mesh.h` (the models: `Model`, what gModels holds, its `ModelMesh` of points and faces and their `ModelCells`, made, freed and given their arrays by chunk_56's `ModelMesh::Init` to `ModelMesh::Part`, and the faces the drawers of chunks 52, 52a and 54c take) and `traffic.h` (chunk_48's Traffic mode: `Traffic`, the race module's pool of `TrafficCar`s, each on a script of steps along the lanes, spawned in patterns near the racers) and `shadow.h` (chunk_56's shadows: `Shadow`, a patch of four textured quads, a `ModelMesh` of `ShadowQuad`s, mesh.h's `MeshFace`, laid on the ground under a racer) and `controls.h` (chunk_38's players' controls: `BikeControls`, the buttons and axes the pad's handlers set and the ring of keys the button sequences follow, the handlers themselves, and the tables of them, `PadHandlers`, the options copy into the players' with `CModuleMr3::ApplyOptions`) and `racehud.h` (chunk_57's parts of the race HUD: `RaceGap`, the time gap to the next racer, `TrickMsg`, the tricks' messages, `HudLayout`, the layouts of `HudLabel`s picked by chunk_56's `HudLayoutFind` from `gHudLayouts`, and `HudContext`, what the HUD is drawn for). A caller
whose own struct embeds one of these uses the header's type (chunk_17's view
holds an `Anim`, chunk_38's bike an `AnimTrackPlayer`); one that only passes
a pointer casts it at the call.

The types still defined in a source file are its own, each with a comment
saying why it stays (#99): the layout of data only that file defines and
reads (raceslots.cpp's `TrackMemBudget`, main.cpp's `PadLayout`,
bikesound.cpp's `SampleList`/`BikeSoundSet`, database.cpp's `GameModeName`,
racebikes.cpp's `AnimChannelList`, mapmarker.cpp's `MapMarker`, raceplaces.cpp's
`MusicTable`), a function's own state passed between that file's functions
(frustum.cpp's `TriSpan`, `RunCursor`, collision.cpp's `FacePair`; traffic.cpp's `LaneCandidate`), or a
codegen helper: a wrapper copied as one block (`SdfClassList`, `Chars`,
`PageNames`, `ItemNameCopy`, `Name38`, `Root66`, `CdSector`, `Str4`), a word stored
unaligned (`PackedUInt`, `PackedInt`, `PackedWord`), a scalar read as a struct's field
so GCC doesn't keep its value (`IntWord`, `GameTimeBox`, `Area58`, `PN58`), a header
type read as words or bitfields the way the original loads it (`SkidSprite`,
`Line72`, `GtePoint`, `Flags45`),
a local whose type gives the original's stack layout (`ShadowColour`, `Vec4Padded`),
the word past skidmark.h's pool that one function counts into
(`SkidMarksDrawn`), or a C++ wrapper whose constructor and destructor give the
original's calls (`P31`, `ZeroInt`,
`Pod12`, `Ctor12`, `Ctor16`).

A few globals no header declares yet are read by two or more files, each with
the type its code matches with (an `int` where another reads an array, so
`-G8` takes it for small data; a `u16` table another reads as `short`, which
picks `lhu` or `lh`): `gProgressGauge`,
`gAcosTable`, `gGameStateBits`, `gRndSplitLength`,
`gSeriesTable`, `gTrackTypes`, `gTrackShortNames`, `gGameChamps` and the
menu pages' `gMotosPage`, `gMotos2Page`, `gLoadPage`, `gSavePage`. Each file's
declaration is its view; one header type for each needs the readers' codegen
checked, as for the second names above.

A declaration under a second name, with `__asm__("realname")`, is kept only
where it's needed, with a comment, and listed here as each subsystem gets its
header (the older chunks still have many, each with its comment):

| Where | Name | For |
|---|---|---|
| chunk_30 | `CollFaceHeight30` | collision.h's `CollFace::Height` on a face read as a `char *` |
| raceslots.cpp | `CobjetCameraMotionInit_28`, `CobjetLightMotionInit_28` | cobjet.h's constructors declared untyped (`void *`) |
| chunk_20, chunk_19 | `ScenePage::Bits` (scene.h; not an alias) | `ScenePage`'s word at 0x2C read and shifted, not its bit-fields: a test of `m_flat` compiles to a mask |
| scene.cpp | `gSceneKeyTakenUnsized` | `gSceneKeyTaken` (8 bytes, small) unsized for `Scene::KeyClear`, which builds its address with `lui`; declared unsized for the whole file, the other functions' stores to it lose `$gp` |
| chunk_74 | `gDisplayArr` | `gDisplay` read as an array, as chunk_52 reads it: `Timer::UpdateClock` and `Dxr::Run` don't match with the pointer |
| `timer.h` | `gTimerSmall` | `gTimer` declared small (an `int`), so its address is one `la` (chunks 25, 33) |
| `display.h` | `DISPLAY_VT` | a display's vtable pointer, for the one virtual call still written by hand (cardpages.cpp's `CardTask::DrawGaugeAt`, its function pinned to `$v0`). `gDisplay->SelectScreen(0)` (through a local, a `DisplayBase *`, an argument variable, its result tested, a pointer to member) keeps the display in `$v0` and puts the `this` adjustment before the function's load: 11 instructions off |
| otbuffer.cpp | `OtBuffer::Clear`'s register variable `r`, pinned to `$3` | the original loads `gPacketNext` into `$v1` for the test, GCC into `$v0`: a test, a bool, `?:`, an if, a variable (reused or not), `-G1024` and the permuter don't give it (moved from screenlist.cpp with the file split) |
| motobase.cpp, motoai.cpp, bike.cpp | `MotoBaseDtorVt`, `MotoBaseBounceVt`, ... | the bikes' vtables' entries, their methods by their symbols |
| `canim.h` | `CanimMoveCameraInit`, `CanimMoveCameraDelete` | CanimMoveCamera's constructor and destructor, plain functions under their mangled names (`__15CanimMoveCamera`, `_._15CanimMoveCamera`): GCC's constructor schedules its second vtable address before the return address's load (the vtables declared as `int`s, their addresses taken, don't), and the destructor doesn't store its vtable. The other animations' constructors, destructors and virtual functions are real; their vtables are `VtEntry` tables naming them by their symbols |
| scenesound.cpp | `gDebugBitsView` | gamestate.h's `D_800D5FD8` (the game state's word at 0x1740) as its bit-fields |
| chunk_46 | `gSndWorldB` | `gSndWorld` under a second name in `BikeSound::Update`, so CSE doesn't keep its address's high half across the calls |
| chunk_44 | `gRumbleOnArr`, `gRumbleStepArr` | rumble.h's `Rumble::s_motorsOn` and `Rumble::s_step` read as arrays (their addresses built apart); as words, the functions' registers change |
| `gamestate.h` | `gGameStatePtr` (`void *`) | not an alias: the pointer to `gGameState` is declared `void *`, as chunks 69-70's `memcpy` through it is expanded inline when it's typed |
| chunks 28, 71; chunk_71; chunk_29 | `gGameSettingsSmall`; `gGameSoundSmall`; `gGameRecordsSmall` | the game state's fields `gGameSettings`, `gGameSound` and `gGameRecords` declared small (an `int`), so each address is one `la` |
| chunk_74 | `gSpeedUnitsArr` | `gSpeedUnits` read as an array (its address's high half built apart) by `SpeedInUnits` |
| chunks 30, 42 | `VecShrI`, `VecAddI` | `VecShr` and `VecAdd` declared returning `int`, for the functions whose comments say why |
| chunks 09, 38 | `VecPerpYV` | bike.h's `VecPerpY` declared `void` (it returns `out`): these callers match only with the call declared so |
| chunk_68b | `ModuleRunnerFrame68` | module.h's `ModuleRunner::Frame`, which `main` calls with its frame count too: the call sets `$a1` |
| `gamestate.h` readers | chunk_29's `gSettingsGameMode_arr`, `gGameP2Bike_arr`, `gGameP1Bike_u8`, `gGameEntryOrderSmall`, `gGameRecords_29`, `D_800D53E0_29`; chunk_36c's `gGameEntryOrder_arr`; chunk_45c's `D_800D5FD8_45`; chunk_71b's `gRaceVarBonusTrackArr`, `gGameCurChamp_arr`; modulemenu.cpp's `gGameShowRecords_arr` | a game-state word gamestate.h declares as an int, read by that chunk as an array (its address built with `lui`/`addiu`, not `$gp`, or the two words of `gGameShowRecords_arr` stored through one symbol) or as its own view (chunk_29's records as `Best29`, the seats' colours as bytes, chunk_45c's flags as bitfields) |

`tools/unused_decls.py FILE...` lists the declarations a file no longer uses once its
declarations have moved to headers: one-line prototypes and externs whose name the file doesn't
use anywhere else, and struct definitions only they name (`--fix` deletes them). It matches
words, not C, so build afterwards and read the "implicit declaration" warnings: a call left
undeclared returns `int`, which can change its caller's registers (chunk_38's
`CrashBody::Matrix`, #1307).

## Linking

Both executables link as the originals were linked: the objects in link
order on `ld`'s command line, with `ld`'s own default script (only options
such as `-Ttext`, `-e`, and for the game the one-line `src/langimg/gp.ld`
inserted into it, `$gp` below), no layout of ours and no symbol given an
address by hand. The Makefile lists each one's objects in link order
(`langimg_OBJECTS`, `sces_OBJECTS`: the order is the original's, the
comparison checks it; `tools/chunks.py check` that every source is in its
list once) and links them with

```sh
# LANGIMG.DAT
mipsel-unknown-linux-gnu-ld -EL -N -Ttext=0x80011800 -e __SN_ENTRY_POINT --no-warn-rwx-segments \
    -Map build/langimg.map -o build/langimg.elf <langimg_OBJECTS> src/langimg/gp.ld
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
  objects in `.text` order (after display.o's exception table, below), each
  data-only object right after the one whose data comes before it in its
  section (`ctors.o`, the constructor lists, before chunk_01b, the first other `.rodata`; the
  libraries' data in their lib chunks, docs/libraries.md, "Modules in C").
  The boot executable's has `ctors.o` first (`__CTOR_LIST__` starts
  `.rodata`) and its resources (`resources.o`, data only) after the VLC
  decoder. `-N` keeps `.data` right after `.rodata` (no page alignment).
- `objcopy -j` keeps what's loaded: the ELF also has `.MIPS.abiflags`,
  `.reginfo`, `.pdr` and `.gnu.attributes`, which aren't.
- The headers aren't linked: `tools/exe_header.py` writes them from the
  ELF (the entry point, the address of `.text`, the size in whole 2 KB
  sectors; the game's 16-byte header ends with a word whose meaning isn't
  known).
- Every name the code uses is defined by an object: the end of `.bss` the
  startup code clears up to is `ld`'s `_end`; the BIOS's low memory (`0x80000004`) is a number in the
  startup code (`__main`'s constructor count is `ld`'s, `<target>_LDSYMS`).
  display.o's `.gcc_except_table` (chunk_52's exception regions, the 8 words
  at the start of `.text`) is renamed `.text.startup` (the Makefile's
  `OBJ_OBJCOPY`), which `ld`'s own script puts first in `.text`: as it is,
  it would go between `.rodata` and `.data`.
- `ld` writes the link map (`-Map build/<target>.map`), and `make` the
  symbol list from the ELF (`build/<target>.sym`, `nm`), the original's
  addresses since the bytes are.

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
  relocations are worked out against that `_gp`, 0x7FF0 above the start of
  `.sdata` (0x800CC6E0 with the psylink layout). Neither a `--defsym _gp=`,
  nor a `_gp` defined in an object overrides it: the default script's
  assignment comes after both. `-G`/`--gpsize` change only `.scommon`.
- So the game's link moves `_gp` to the start of `.sdata`: `src/langimg/gp.ld`,
  `SECTIONS { _gp = ADDR(.sdata); } INSERT AFTER .sdata;`, given to `ld`
  after the objects, is inserted into `ld`'s own script after `.sdata`, so
  its assignment comes after the default one and is `_gp`'s value; the
  default script is still the one that lays everything out. The startup
  (libsn's SNMAIN, `__SN_ENTRY_POINT`, `lib/psyq/src/libsn/snmain.s`) loads
  `la $gp, __psyq_sdata_start`, which the link defines as the same
  `ADDR(.sdata)` (`PSYQ_LDSYMS`), and every `%gp_rel(sym)` maspsx writes is
  the original's offset, the base following the data in a shifted link
  too. (Until #1561 the objects were assembled 0x7FF0 above `ld`'s `_gp`
  instead, maspsx_plus.py writing `%gp_rel(sym+0x7FF0)`: the addend is in
  the instruction, REL relocations, so it had to stay under 0x8000, and a
  `$gp` access more than 0xF bytes into an object (`gHudContext.m_frame`)
  or to a static didn't assemble. That's what kept many second names into
  big objects.) Making `ld`'s own rule land on 0x800C46F0 instead would
  need `.data` to end at 0x800BC700, inside `gTanTable` (0x800BA884 to
  0x800BC884, chunk_71b): the table cut in two, a sign the original wasn't
  laid out that way.
- The per-file data is `.sdata`: maspsx_plus.py's `--data-as-sdata` (in
  `langimg_MASPSXFLAGS` too, but for chunk_01b and the `-G0` files, whose data
  comes before `$gp`) writes each file's data, GCC's `.sdata` and `.data`,
  as one `.sdata` section.
- `.sbss` (0x800C9F48-0x800CC4C8) and `.bss` (0x800CC4C8-0x800DE7B0) are
  both in link order, the game's objects then the libraries' (SNMAIN's
  `.sbss`, then lib_07's; the CD audio library's `.bss` first, as it's linked
  early). A C++ file's uninitialized globals are its `.sbss` up to 0x1000
  bytes, in the order the file first declares them; a `-G0` file's, the
  larger ones and file statics over 8 bytes are its `.bss` (maspsx_plus.py;
  docs/data_map.md, ".bss").

### The constructor lists

`__CTOR_LIST__` and `__DTOR_LIST__` (19 static initializers, then 8
finalizers in the game; one each in the boot executable) are at the start
of `.rodata` (0x800B716C, 0x8014C224), each a word per function, no count
and no terminator. psylink built them in the original from each file's
static initializer and finalizer, in link order, and SNMAIN's `__main` calls
the first list: its start is `__CTOR_LIST__`, its count psylink's `(.ctors
end - .ctors start) / 4`, a number in `__main`'s code (0x13, 1), here `ld`'s
(`<target>_LDSYMS`, Makefile). Nothing calls the second.

Here the build writes them from the objects: `tools/ctors.py` reads each
object of the executable, in link order, and writes `build/<target>/ctors.s`,
which is assembled and linked first in `.rodata` (`ctors.o`, the Makefile's
`<target>_OBJECTS`). A static initializer added or removed, or an object
moved, changes the lists (and `__main`'s count) by itself.

- GCC 2.91.66 for the PlayStation writes no `.ctors` section for them (its
  configuration has no `ASM_OUTPUT_CONSTRUCTOR`, and no option changes
  that): it marks each file's `_GLOBAL_.I.*` and `_GLOBAL_.D.*` with
  collect2's set-vector stabs, `.stabs "___CTOR_LIST__",22,0,0,_GLOBAL_.I.<name>`
  (`N_SETT`), which GNU `as` keeps in the object's `.stab`, its function a
  relocation. `ld` doesn't gather them for ELF; `tools/ctors.py` does.
- The static initializers GCC can't write as the original's are plain
  functions named `<Name>StaticInit` (and `<Name>StaticFini`), which
  `tools/ctors.py` lists in their object's place, in address order:
  mr3pic.cpp's `DashboardStaticInit` and anim.cpp's `PoseStaticInit` (their
  objects built in another order, or their code different, "C++ names",
  the counter-built statics), and the boot executable's
  `PictureBufStaticInit` and `PictureBufStaticFini` (GCC 2.91.66 and 2.8.1
  write the finalizer first, the original has the initializer first, "The
  boot executable"; 2.95.2 has that order, but through a
  `__static_initialization_and_destruction_0` the original hasn't). They
  have C++ linkage: nothing else names them.
- `ld`'s own `.ctors` handling wouldn't do either: its script (binutils
  2.46) puts an object's `.ctors` and `.dtors` in `.init_array` and
  `.fini_array`, after `.rodata`, `.eh_frame` and `.gcc_except_table`,
  between the read-only data and `.data`, not at the start of `.rodata`.

## Hand-written assembly

The code the original wrote in assembly is source too, not disassembly:
`src/<target>/<name>.s`, one file per hand-written object, with named
labels, symbols for every address and a header saying what each routine
does, its data with it, and an object in the Makefile's list in link
order:

| File | What | Where |
|------|------|-------|
| `src/langimg/worldview_draw.s` | `WorldView::DrawGT3`, `DrawGT4`, `DrawFT3`, `DrawFT4`: the world views' strip drawers (GTE) | between chunk_60b and chunk_61 (in the views' file) |
| `src/langimg/vlc.s`, `src/sces/vlc.s` | the VLC decoder (`VlcTableLoad`/`VlcInit`, `VlcDecode` and its parts), with its table and state | after chunk_74c; after chunk_01b |
| `src/langimg/helpers.s` | `MulDiv64`, `SpadStackCall`, and `gSpadStackSave` | after the VLC decoder |

They're assembled by GNU `as` alone (no maspsx), with `.set noreorder` and
`.set noat`: every delay slot and load delay `nop` is written out, and the
instructions GCC never emits (`addi`, `add`, `sub`, `neg`) are what make
them hand-written. `tools/chunks.py check` makes sure every `.s` in `src/`
is linked or included by a source. `ClipPolygonPlane` (render.cpp), listed
here until #1968, is C: its `div` and `mflo` six GTE moves apart are
mulshift.h's `DIV` and `MFLO` in that order, its GTE commands libgte's `_b`
forms and one `gte_nop`, the loads before each filling the GTE's wait.

Sony's libraries' hand-written code (SNMAIN, the BIOS call stubs, ...) is
source too, `lib/psyq/src/<library>/*.s` (docs/libraries.md, "Modules in C").

## Inline asm left

#1517 took the inline asm out of the game's C and C++ wherever plain code
gives the same bytes. What's left is listed here. Each site has a comment
saying what changes without it. `tools/asm_count.py` (CI) keeps the count
from growing; config/asm_count.txt holds main's.

| kind (tools' count) | before (ccec4100) | after |
|---|---:|---:|
| `tools/asm_count.py` (every `asm`/`__asm__`) | 1071 | 406 |
| asm labels on data (`_def`, views) | 351 | 149 |
| asm labels on functions: plain / mangled / destructors / vtables | 63 / 210 / 29 / 37 | 1 / 2 / 1 / 1 |
| `SECOND_NAME` (`.set`) | 153 | 124 |
| register variables pinned | 156 | 139 |
| asm statements in code | 29 | 21 |
| asm macros defined (gte.h, now inline_c.h, match.h, mulshift.h, ui.h, per file) | 179 | 72 |
| `OPAQUE` / `KEEP_LIVE` (+`_G`) / `DELAY_SLOT_BARRIER` / `CLOBBER_REG` / `RETURN_V0` | 48 / 35 / 21 / 5 / 3 | 46 / 33 / 20 / 5 / 3 |
| `#define`s in src/ | 225 | 31 |
| `#define`s in include/ (not counting guards; gte.h gained the per-file GTE copies) | 75 | 113 |
| `static inline` helpers in src/ | 483 | 264 |

### What stays, by reason

- **The GTE, through `lib/psyq/include/inline_c.h`.** These macros have the
  role of Sony's `inline_c.h`/`gtemac.h` (the SDK header the file is named
  after), as the game's code drives the GTE: commands by mnemonic (no
  `.word` encodings), and register moves. Each is defined once and used by
  every file. They stay by design.
- **Asm the original wrote by hand inside C:**
  - `mulshift.h`'s `MULSHIFT` (an `ori`/`sub` pair: GCC never emits `sub`).
  - `SQR64`/`SQRU64`: two `nop`s between `mult` and `mflo`, where there is
    no hazard.
  - The `mult`/`mflo` pairs MatRotation(V) keeps between its GTE
    statements.
  - `SPAD_STACK` (spadstack.h), which sets `$sp`.
  - render.cpp's `$t9` RenderState (`lui $25`): GCC never gives `$t9` to a
    local.
- **Divides whose moves the original schedules apart:**
  - match.h's `DIVU_START`/`QUOTIENT_TO`/`REMAINDER_TO` (timer.cpp's
    TimeSplit) and mulshift.h's `DIV`/`DIVU`/`MULTU`/`MFLO`/`MFHI`
    (strutil.cpp's IntToStr, racebikes.cpp, MathDiv64).
  - A constant divisor in C becomes a reciprocal multiply.
  - A variable divisor gives a real `divu`, but GCC 2.91's cc1plus emits the
    `divu` and both `mflo`/`mfhi` as one insn. The original puts loads or a
    store between them.
- **lwl/swl on three bytes:** ui.h's `ADD_PRIM`/`ADD_PRIM_X`, an ordering
  table's 24-bit link. C gives an `lwl`/`lwr` pair, and the SDK's masks give
  more instructions.
- **Register pins, `OPAQUE`, `KEEP_LIVE`, `DELAY_SLOT_BARRIER`,
  `CLOBBER_REG`, `RETURN_V0`:**
  - Each one, removed alone, changes its function by 4 to 560 lines.
  - Every helper swept all of them.
  - The permuter ran 30-45 min on the C functions with the fewest
    differences (StandPage::CurveDraw, CModuleMr3::ProgressGaugeDraw, MapMarker::Sort,
    RenderState::FaceIsFront, World::Draw, Card::DirRead, CModuleMr3::CameraChase, the frustum's
    six, motoai's PickLane/Lean/Ground/Wheels, MathDiv64). That freed 9 sites
    (AvoidBikes, Steer, Wheels, CanimMove::Update, DrawArea, three in
    frustum.cpp, one in anim.cpp); the rest got no closer than 25-1140.
  - Many are in C++ methods, which the permuter takes only through a C
    rewrite (docs/workflow.md).
- **Second names into objects** (`SECOND_NAME`, `.globl`, `*Small` views):
  all gone. They were the reading files' -G and declarations' sizes, not
  aliases (#1617, #1685), and `SECOND_NAME` itself was removed (#1727).
- **Data under a second name for order or storage** (`_def`, `_tab`):
  - .bss is written in the order of first declaration. Where a header
    declares the globals out of the file's order, or another file's header
    comes first, the definition takes a fresh name.
  - Storage for an object whose class has a constructor (gTimer,
    gMr3ModuleRunner, gFrustum, gDisplayTable, the HUD's pools) is raw bytes
    under its name. Defined as the class, GCC would write a static
    initializer the original doesn't have.
- **Vtables** (`_vt.*`):
  - Hand-laid tables stay where GCC's own would differ: section, order (GCC
    writes a file's tables in the reverse of the classes' order), or
    entries.
  - Entries for destructors stay by symbol: C++ can't take a destructor's
    address.
  - Entries for virtual methods stay by symbol: `&Class::Virtual` in a
    table isn't a constant.
  - Non-virtual entries are `&Class::Method` (`-Wno-pmf-conversions`).
- **Prototypes under a mangled or second name** (the "To" vector
  functions aren't among them any more: they are Vector3's by-value
  operators, whose hidden return pointer is the old destination in `$a0`,
  #1572 and #1586):
  - A destructor called with the caller's flags (`_._5CName`,
    `_._7CModule`: `p->~T()` passes 2).
  - `memset` declared void (raceslots.cpp).
- **A by-value function called through its pointer form:** `Matrix::RotationY`
  and `Matrix::LookAlong` return their matrix by value (#1561). Their
  callers write `r = Matrix::RotationY(s)` (a temporary, then copied) or
  `Matrix t = Matrix::RotationY(s)` (built in place), which gives the original's
  frames. CrashBody::Start's falls 4 and 5 still call it as
  `(Matrix *, Matrix *)` on a named n and then copy n. Every by-value form
  there swaps `$s2`/`$s3` through the function: assigning m, building n from
  it (in or out of a block), assigning `*pn`, and passing LookAt's result on.

### Loop-note workarounds (do-while (0))

An empty `do { } while (0)`, or one around real statements outside a macro,
is not the original's source: its loop notes stop haifa-sched (the
scheduler doesn't move insns across them) and add a loop level to the
references inside (global alloc's weights). Each that stays was tried
without, then as real shapes (statement order, its own block, temporaries,
declaration order, other loop forms, an `else` for a default), and the
file's flags. Ones that changed no byte are gone. `-fexceptions` gives
the same code (exception-region notes would be barriers too, but a local
with a destructor and no call in its scope gets no region: the frame only
grows).

#### render.cpp, render_world.cpp, frustum.cpp (#1561)

Gone (no byte changed): CollEdgeDistances' two, CollFace::Height's,
Frustum::ScanSpan's, Backdrop::DrawFace's.

RenderVertex::DrawQuad's is gone too (#1617): each branch stores its new
packet pointer (`rs->m_packet = q + 0x34;`, `+ 0x28`), and cross-jumping
merges the two stores into the join block, where the store stays before the
epilogue's loads as the original's (one store after the if/else is
scheduled after them: 7 off).

Frustum::ScanTriangles' is gone too (#1617), and with it the empty asm that
gave z2 one more reference: the second half's `xb = x1;` comes before its
`z = z1;`, which gives z0, z1 and z2 the original's `$s3`, `$s4` and `$s2`,
and `d0` is a plain declaration in the `if`. Found by the permuter (fake
structure off, 30 min from the base without the do-while and the asm: 190 to
20, the order as one of its changes; the rest was noise). Without the order
it is 28 off, and swapping the loads of x1 and z1 instead gets to 2.

RenderVertex::DrawQuad's two `DELAY_SLOT_BARRIER()`s (the colour word's
`sll` after its store, and the FT4's after the `or`) stay with its pins:
alone they are 47 and 10 off, both 40. With the ordering table's entry as
`&rs->m_ot[z]` (no `$a0` pin and no byte offset) the barriers, the `hold`
pin and its KEEP_LIVE make no difference: 19 off, the entry's `sll` in `$v0`
and ADD_PRIM's temporaries one register over. Permuter (#1617), fake
structure off: about 4 h over four bases (all three removed 645 to 515;
the barriers removed 585 to 245; `&rs->m_ot[z]` 480 to 340, twice), every
best a dead store of `q` or of the packet pointer.

SubdivTri, SubdivQuad, SplitEdge, MidVertex, CollPos::Move and
InsideLocal's second are `DELAY_SLOT_BARRIER()` again since #1604 (the
same barrier, not a loop); what was tried without it is in their rows.

| function | what it steers | removed alone | tried |
|---|---|---:|---|
| RenderVertex::SubdivTri | `k = 0` after the prologue's saves (else sched2 moves `$s0`'s save and the set up) | 7 | `int k = 0`, the file's `-fno-*` flags (`-fno-schedule-insns`/`2`, `-fno-gcse`, `-fno-regmove`, `-fno-caller-saves`, ...), `-fexceptions` with a scoped object |
| RenderVertex::SubdivQuad | the last stores before the epilogue's loads | 13 | `return;` at the end, `x = x + 1` for the `++` |
| RenderVertex::SplitEdge | `d = 0x400` after the prologue (a `nop` in the load's delay slot, as the original) | 13 | the default in an `else` (54 off) |
| RenderVertex::MidVertex | m's copy out of `$a2` first | 18 | the permuter on the 2.91 build without either barrier (#1617): 4.1 h from 535, best 190 with the `GTE_SWC2` moved after the flags (a store after them keeps the `j` to `jr ra; nop`, but the `swc2` is then last: 15 off with the top barrier, 33 without); 1.6 h from the flags as a 0 store and an `if` (300), best 255, noise. By hand: the flags as `0` then `if`, `g >> 13` at the test, `x` read in two steps, a pointer to the flag bytes, `?:`, `switch`, early returns (4-30 off) |
| Backdrop::Draw | the faces' loop one level deeper: the list's address, the view, the model and the planes' 1 in the original's registers | 16 | the end test in the `for`'s condition, the model without its copy (158); a `while`, `j = 0` in the `for`, `f` in its init (24), a copy of `this` for the calls, the codes through a `u16 *` (indexed or `*codes++`), the model's copy earlier, the switch on `(c & 0x3F) - 5`: all 16 (`this` and the codes' pointer swap `$s4`/`$s5`). Permuter (#1617), 3 h from the base without the do-while: 350, nothing better |
| CollFace::InsideLocal (two) | the third colour's pinned set after the other two; the third word's load after the second word's and/or | 34 / 30 | the empty do-while: permuter (#1617) 2.5 h from the base without it, 255 to 90 (taking `s`'s address: noise) |
| CollFace::PushOut (two) | `i = tries` and `n->vy = y` weighed: i and y in `$t1`/`$t2` | 13 / 12 | every declaration order, the normal's words without x/y/z (43-50), the permuter (25 min, C base: best 15, noise). On main both removed is 13 (the first alone, 13; the second alone, 12): `this` and `tries` swap `$t6`/`$t7`. `i = tries` before or after x/z, `tries = 2` as an initializer, `tries` from a `?:` (13-24). Permuter (#1617) 3 h from both removed: 75 to 65 (`tries` reused for `m_y >> 8`: noise) |
| CollPos::Move | memset's arguments after the saves | 15 | |

Whether the RenderVertex functions were hand-written assembly (#1561,
h-last). They use `$t9` as the RenderState across calls, have
CLOBBER_REG's reloaded argument registers, DELAY_SLOT_BARRIER's empty
delay slots and these prologue/epilogue orders. The checks:
- SubdivTri, SubdivQuad, SplitEdge and FaceOnScreen are GCC's: the
  switch's `slti` tree and `j` to `.text`, the `s8`'s `sll`/`sra` pair,
  and FaceOnScreen's three `jr ra` return insns with filled slots. They
  stay C.
- ProjectVertex is C in a file of its own, render_vertex.cpp, built with
  `-fno-delayed-branch` (#1617): it ends `sb; jr ra; nop` in straight-line
  code, a slot GCC fills with the `sb` whenever delayed branches are on
  (2.91.66 with every other flag tried, 2.8.1, 2.95.2, PsyQ's 2.7.2), and it
  has no other delay slot to tell. render.cpp was split around it:
  render.cpp to MidVertex, render_vertex.cpp, then render_world.cpp (the
  two C objects' data, in link order, is the one file's). Its barrier went.
  A byte scan of both executables finds no other GCC function of the game
  that leaves a plain store out of a straight-line return's slot
  (CdAudio::SetEnded's is a `%lo` store, CrashBody::GetMatrix's the end of a
  block copy).
- MidVertex's second flag jumps to a `jr ra; nop` at its end; no other GCC
  function of the game has a `j` to its own `jr ra; nop` (by the bytes).
  GCC 2.91.66 makes a jump to the return a return (jump2's `return` insns,
  `mips_can_use_return_insn`) unless `$31` is live, which costs a frame. No
  flag changes that (`-fno-thread-jumps`, `-fno-cse-follow-jumps`,
  `-fno-cse-skip-blocks`, `-fno-rerun-cse-after-loop`, `-fno-peephole`,
  `-g`, `-fpic`: the same 5 off; `-fno-expensive-optimizations`, `-O1`,
  `-fno-schedule-insns`/`2`, `-p`: 23-38), nor does a `return` anywhere,
  an early return, `s8` stores or `?:`. `-fno-delayed-branch` can't: its
  second `blez $v0` has `addiu $v0, $zero, 2` in the slot, which only
  reorg's fill from the fall-through writes. 2.8.1 and 2.95.2 return too;
  PsyQ's 2.7.2 (C) keeps the `j`, with other registers and the first
  `blez`'s slot filled otherwise; the permuter on that build (3 hours) got
  no closer than 195 from 760. It stays C here, with its barriers.
- The `$t9` state as a file-scope global register variable
  (`register RenderState *rs asm("$25")`): g++ 2.91.66 refuses one in any
  C++ file ("global register variable follows a function definition", even
  as a file's first declaration). `-ffixed-25` for render.cpp changes no
  byte, with or without the barriers. So the per-function register
  variables stay.
- SubdivTri's `k = 0` in each of the eight places among the first block's
  statements: the same 4 lines off without the barrier.

Every DELAY_SLOT_BARRIER() left in the game, removed alone (lines of the
object's disassembly that differ, against main at #1615): render.cpp
SubdivTri 4, SubdivQuad 6, FaceOnScreen 6, SplitEdge 26, MidVertex 36
(top) / 6 (end), DrawQuad 84 / 6 (ProjectVertex's went, #1617); cobjettext.cpp
Cobjet::ScreenPosition 4, the other two 54 / 14; font.cpp 14; anim.cpp 46 /
76; mapmarker.cpp 2; racepanel.cpp 2; cardpages.cpp 8; particle.cpp 36.
Each sits in a cluster of pins, OPAQUEs and KEEP_LIVEs tuned together
(the comments at each site), so no single statement order replaces one.
In the two 2-line cases, one instruction moves by one place. In
mapmarker.cpp's arrow it's the colour word's `or`, against the pinned
`$a1` set. In racepanel.cpp's gauge rectangle it's the left's load,
against the pinned bottom and right. With those three unpinned, every
order of the loads, with the stores as now or `d[2] = d[3] = b - 1`, is
10 off. With the stores straight from the fields, 355-357. Through the
file's SetRect inline (as the other arm), with no pins and no barrier: 5
off, only the right's and the height's registers (#1617; every order of
the arguments and temporaries, Screen's getters for the reads: 5 or
48-52; the permuter on it, 45 min, nothing below the base).

Other steering in the two files, kept: Vrm::Load's two volatile stores (the
count's and the entries' after `h[1]`'s load; plain stores: 21 off, also
with the bank stored to `gVrm` first and `h` read back from it), and the
unused frame locals of Frustum::SetView (`int u[2]`: without it the frame is
8 bytes smaller, 15 off) and Frustum::Transform (`volatile int u`, before the
spill slot).

Tried in #1617, without each construct, and none of it matched:
- **Hand variants (aligned counts):**
  - FaceOnScreen's tail as `>=` with `return 1`, one `&&`, nested ifs, a `goto one`, a `?:` and two plain `return 0`s: 3-13 off. The original's fall-through is the `return 1` with its own `return 0` after it, and GCC lays them out the other way.
  - SubdivQuad's end with the two stores swapped or `++rs->m_subdivLeft`: 13 off, as before.
  - Vrm::Load's plain stores in every order: the count from `h[0]`, the entries as `h + 2` at the store, `gVrm` last, `*(h + 1)`. All 21-22 off.
  - SetView's frame with `t` as `int[4]` or `int[5]`, a second Vector3, or `Vector3::Make` at its use: 36-71.
- **Transform:** without its local, only the spill slot moves (0xC4 to 0xC0, 2 off). No local of the code's would take its place.
- **The permuter:** about 3 hours each, the fake-structure passes off (`perm_ins_block`, `perm_empty_stmt`, `perm_pad_var_decl`, `perm_var_cond_block`, masks, zero tricks, dummy commas, self-assignments, `perm_sameline`, `perm_remove_ast`), the reorders raised. Methods ran as extern "C" copies under their mangled names. Base score to best:
  - FaceOnScreen 360 to 120 (its `none:` label moved inside the `hi2` block);
  - SplitEdge 320 to 160 (a copy of `rs`);
  - SubdivTri 530 to 85 (`CLOBBER_REG` moved);
  - SubdivQuad 315, nothing better;
  - Cobjet::ScreenPosition 95 to 40 (`&m` for `q`);
  - CollPos::Move 3005 to 770;
  - InsideLocal 710 to 315;
  - Vrm::Load 735 to 75 (a pointer to `h[1]` for its load);
  - MidVertex built as C by PsyQ's 2.7.2: 760 to 195, noise.

  None of the bests is plain code that gives the bytes.

#### The race, the modules and the menus (#1561)

These became plain C:

- No longer needed (taken out, same bytes): FillResultPages, StandPage::BdVitesseDraw,
  PadHandlers::Start, RacePanel::SetLapTime, CModuleMr3::RaceReset, Race::PostModules'
  first loop, and Race::SettingsFromMenu's ChampChoose call once its stores
  went through gGameState.
- `BikeControls::FindKey`, `Mr3Script::Update` (case 9): a `goto` into a
  do-while (0) was a search loop, `if (n) do { ... } while (n)` with a
  `break` when found. A `for` or `while` gives GCC's other loop layout.
- `Track::DrawRecords`: the record through a pointer, `Record *e =
  &b->m_a.m_best[i]`, instead of the name read in a do-while (0).
- `CModuleMr3::BikeDraw`: the ghost's entry through `Race::EntryAt`
  (`e = 0; if (i >= 0) e = ...`), not a local if/else copy of it; with that,
  `on = 0` goes into the race pointer's load delay as in the original, and
  `r = m_race` needs no do-while (0) (#1617).
- `CModuleMr3::RaceEntryControls`: the original loads the race's kind and
  never uses it. That was a volatile read. It is two arms on the kind that
  compile alike: cross-jumping merges them after flow and leaves the load.
  Settled in #1617 (racebikes at -G5956): the test is on the kind being
  non-zero (`== 3` leaves its constant's `li`, 2 off), and the call with its
  arguments is made in each arm (after the join, the frame time's `lui`
  takes `$v0` for `$a1`: 2 off, as a `?:` choosing the bike, or the time or
  the bike chosen into a local first). One call alone, or a `?:` on the
  time (folded), loses the load (78 off). As a switch with a `case 0` and a
  `default`, `if (...) { ...; return; }`, or the test negated, the bytes are
  the same. Since the arms are identical in the original's code, what made
  them differ in its source (a debug-only line, a constant that was 0 in
  this build) can't be told from the bytes; the if/else as written is the
  plainest form that gives them.

These stay (instructions off without the workaround; what was tried):

| function | the workaround | tried |
|---|---|---|
| MotosPage::Open | `y = d->m_bike[1]` and the image's read in do-whiles (7, 67 off; both 73) | the plain forms, the index by `m_twoPlayers`, the image read at its use or through `pic->m_image`; swap/split/ret sweeps; the permuter, 25 min; #1617 resume (rebuilt on -G5956 main: 6 / 68 / 74 off; the image read needs a nop between the picture's and the image's loads): permuter 25 min more, 720 to 530, noise (a volatile) |
| ConfigPage::Show | the vibration call in a do-while (9 off), with `dead` and the 8 dead `found++` (GCSE's buckets) | the permuter, 25 min; #1617: 9 off on the -G5956 main; earlier permuter 1 h, 145 to 145 |
| CModuleMenu::Frame | the demo index's shift in two nested do-whiles (14 off) | `gDemoTracks[r]`, by `gGameDemoIndex`, the other order (5-8 off); #1617: 5 off on the -G5956 main with the tables indexed plainly (`gDemoTracks[r]`, CLAMP); the `la` of gDemoTracks then schedules above the index store; per-arm stores (162-166), a clamp on the field (165), gDemoTimes for its second name (17-18); permuter 2 h + 63 min, 700 to 360 (splitting `c`'s declaration from its init, still 5 off) |
| CModuleMr3::CameraChooseMode | the last test in a do-while (10 off) | as an `else if`, reversed, `return 0`, `rc` for `m_race`, r set late; #1617: r declared last or late (97), early returns (87), the entry inline at the call (85), the test inverted (25), `r = test; if (r)` (32), without k and rc (10); permuter 2 h, 70 to 70 |
| CModuleMr3::InitShadows | the position copied and the shadows set up in a do-while: GCC otherwise hoists `&v` out of the loop (128 off) | v declared in the body or a block, a pointer to it, the flag first; #1617: `v.Set(...)` (97), a reference local (128), GetPosition (90); permuter 45 min, 800 to 445 (noise: Init calls moved or removed) |
| CModuleMr3::Start | the record's choice (28 off) and the ghost bike's add (84 off) | `m_race` for `run`, `run` reloaded in the arm or after it; an inline add for both bikes or the ghost alone, a temporary; #1617: permuter 67 min with both do-whiles out, 1060 to 1025 |
| CModuleMr3::BikeEffects | the skid's test in a do-while (16 off) | as written, reversed with a `break`, `dr + 0x800 < 0`, `-dr`; dr after the negation (9 off); #1617: 16 off on the -G5956 main; earlier permuter 1 h, 300 to 300 |

#### draw, draw_env, anim, particle, scene, screenlist (#1561)

Gone, as what they stood for:

- **Duplicated tails.** `Scene::PlaySound` plays its sound in each arm
  (`if (s != -1) Sfx::Play(s, 0x7F);` twice) and `ModelTable::SetZScales`
  divides in each arm (`0x8000000 / (k * 3)`, `0x8000000 / (k * 4)`): GCC's
  cross-jumping makes one tail of the two, and the references counted in
  both arms give the original's registers. SetZScales' two nested
  do-whiles, its `k = p; k *= b;` and its `$a0` pin are gone with them.
- **The depth bias as one expression.** `Model::DrawG4`'s link was in a
  do-while (0), or p and the flags swapped registers. Its bias written as
  the file's later functions write theirs, `(int)((flags << 19) &
  0xC0000000) >> 25` and not three steps on `bias`, gives the original's
  registers with a plain `ADD_PRIM` (#1617). The five other quads and
  triangles that had the three steps take the same expression (no byte
  changes).
- **Not needed:** the first in `Scene::DrawButtons` (around `q[5]`), and
  `Camera::SetGteMatrix`'s `GTE_SET_ROT_V_DO` (plain `GTE_SET_ROT_V`).

The draw, scene and particle files' others stay. Each was taken out alone
and its function compared; then tried: the statements and declarations
reordered, extra or fewer temporaries, the code as an inline function
(with or without a return value), the arms' code duplicated, and the
permuter (25 min each on the C functions, its block-, empty-statement- and
padding-inserting mutations off):

| function | the do-while around | objdump lines off without it | also tried |
|---|---|---:|---|
| Anim::DrawKind0 (3) | `cnt++` twice, `z1`'s load | 130, 12 (the first two) | among KEEP_LIVEs, which stay; #1617: not on the permuter (as a free function its base is 29 off, not 12) |
| Model::DrawSprite | `GTE_SET_ROT_V` (`GTE_SET_ROT_V_DO`) | 22 | the camera in a local or `c`, the rotation's address in a variable; #1617: the Z scales as `h * 3`/`h * 4`, `(h << 1) + h`, the far plane in a local, without `h` (20), as one product `far * 0x1800` (3: the original's registers, but GCC builds the product as `((far << 1) + far) << 11`), the lens again for ScaleRowByLens (91) |
| Model::EnvMapUVs | `e->MulGte(rp)` | 20 ($s0/$s1) | draw.cpp's CompView inline, the pointers' order, `&r`, permuter; #1617: `tp` or `rp` set first (173-175), `rp` just before the call (23), `rp = e->MulGte(rp)` (111), `tp` through `rp->t` (10), the products read through `rp` (107-113), the six stores through `rp` (5; any one alone: 1, that store then through `$s0`, not `$sp`) |
| Particles::Draw (2) | `last`'s store; `fg`/`fr` | 479, 10 | (pins around them stay); #1617: `last` stored before `s`'s read or in its index (66), plainly (220); `fg`/`fr` each one expression, either order (6-8); the barrier's `m_drawn` and `gPacketNext` stores either order (18) |
| Particles::DrawStreaks, DrawLines, SkidMarks::DrawSeen | `lens = cam->m_lens` | 24 each ($v0/$v1) | the lens first, its fields in locals, an inline (getter or ZSF setter), the split GTE macros in do-whiles; #1617 (DrawStreaks): the Z scales as `h * 3`/`h * 4` or `(h << 1) + h`, the far plane in a local, `k` in the block, the ZSF as an inline taking the lens or the camera, no lens variable: 12 each, the same code. The five copies of this lens code, with Particles::Draw's and Model::DrawSprite's, look like one inline of the original's, but no form of one moves the lens to `$v0` |
| Particles::DrawStreaks, DrawLines | the first point's shifts | 42 each | the shifts in the initializers (each or all), interleaved; #1617: `XY(ax, ay)` in `xy` first (30), the first point in a block of its own (28), its MTC2s before the second point's shifts (17) |
| Scene::DrawButtons | the mode packet's `p += 2` | 38 | `gPacketNext = p + 2` (three forms), one pointer for both packets, the add through the global, an inline; #1617: the do-while (0) around any other stretch of the eight statements (15-35: a macro over the whole mode packet doesn't match), `*p++` stores (18), `p += 6` first (19), the first link through `q` (24-37), `p++` twice, `gPacketNext += 8` (19). The same code is HudFeed::Draw's and RaceGap::Draw's, whose shared shape is being tried there |
| Scene::KeyClear | (empty) before the store | 4 (lui first) | no temporary, `i--`, a pointer to the table or the entry, u32, permuter; #1617: `p->m_bit - 1` in its own temporary, a copy of `p`, the zero in a variable (2 each), pointer forms (7-8). The plain C matches built without both scheduling passes (`-fno-schedule-insns -fno-schedule-insns2`): sched2 moves the `lui` above the load. The scene's other functions need sched2 |

The permuter in #1617 (fake-structure passes off, `-j1` on a loaded machine;
best score, base the function without its construct): Model::DrawSprite
117 min (and #1561's 50), 105 to 40; Model::EnvMapUVs 117 min (and 50), 105
to 55; Scene::KeyClear 117 min (and 19), 70 to 10, by putting the store in a
dead `if`, which doesn't count; Scene::DrawButtons 101 min, 360, nothing
better; Particles::DrawStreaks, DrawLines and SkidMarks::DrawSeen 34 min
each (130, 130, 140), nothing better. Every candidate below the base was a
fake construct (an inserted inline call, a dead branch, a pointer to a
field). After the pause, re-measured on main (the same counts) and run
again at `-j1`: Scene::DrawButtons 177 + 80 min more, 360 to 340;
Particles::DrawStreaks' lens 118 + 80 min, 130 to 115; DrawLines' lens 118
min, 130 to 60, by `k / (k = lens->m_curFar << 13)` (k reused as the
divisor, which changes the value: it doesn't count, and no plain reuse of
`k` for the divisor, the second quotient or `code`/`tag`/`len`/`cx` gets
under 11); SkidMarks::DrawSeen's lens 120 min, 140 to 120; DrawStreaks' first
point's shifts 120 min, 300 to 110; Particles::Draw's `fg`/`fr` 141 min, 170
to 70; Anim::DrawKind0's `z1` 115 min, 115, nothing better (its base is now
the method's 6 off: as a free function the method's `this` needs `Anim
*const self`, without the const it built 29 off). None reached 0.

`ScreenList::Place`'s count read through a volatile cast is gone (#1617):
the update loops read the count before clearing `m_ots`, not after (after
the store, GCSE's PRE made it one pseudo with the search loops' count, 96
instructions off).

### Steering that stays

Statements that exist only to steer GCC (a `do { } while (0)` around code
for its loop notes, as above; a volatile access; an unused local for the
frame's size; a dead store) are workarounds like the asm ones. Each was
taken out alone and the real source shape looked for (#1561).

The bikes, objects and sound files' (motobase, motoai, bike, rider,
crashbody, cockpit, cobjet, dashboard, hud, bikesound, sndengine, movie):

- **Gone, the same bytes without them:** CobjetMotoHumain::Drift, one of
  Cockpit::Draw's two, CrashBody::Contact, StartLights::Draw, MotoAi::Lean,
  Ground and Wheels.
- **Gone, the real shape found:**
  - CobjetList::FreeSlot: a `for (;;)` loop (test, `continue` while none is
    found, `break`), not a goto loop with an empty loop and the -1 in a
    local; loop.c hoists the -1, the loop isn't rotated.
  - CobjetMotoHumain::Springs: the force added in each arm, not a product
    set in both and added after (GCC's cross-jumping merges the two tails).
  - RiderState::AnimHold: the current pose set in each arm, the same way.
  - DecodePicture (movie.cpp): its column loop a `while`, stepping i through
    j; as a `for` or with `i++` the loop pass hoists and strength-reduces
    what the original doesn't.
  - CobjetList::ResolveTextures: the constant 2 isn't in a local.
  - Cobjet::Init and CobjetMotoHumain::SpeedTimers (#1617): the first of
    two stores to a field, kept without a volatile. GCC 2.91's flow pass
    drops a store as dead only when the next store in the block is to the
    same place (it remembers the last one, not a list): Init's two pairs
    have other fields' stores between them; SpeedTimers' frame time is
    added, `m_done100` set, then the excess taken off.
  - TrickMsg::Place and RaceGap::Place (#1617): the box read with Screen's
    inline getters (Left, Top, CentreX, ...), not a volatile pointer or a
    PutShort helper. A field read stored straight into a short narrows to
    lhu when it's expanded; a getter's int comes back in a register, and
    its lw stays.
  - Motor::SetUpshifts (#1617): `prev = x` in the `for`'s step and the
    upshift stored as `m_upshift[g]`, not through a pointer set before the
    loop (with an explicit first test) and a do-while around the clamp. The
    giv loop.c makes for `m_upshift[g]` is set after the loop's first test,
    where the original spills it.
  - BikeSoundB::Update (#1617): the rumble's range in a variable set in
    each arm (`n = 500; d = rand() % n;`), not a RandomBelow inline with a
    do-while. A variable set twice gets no equivalence in local alloc, so
    its constant is loaded before rand() into a saved register, as the
    original's.
  - Cockpit::Draw (#1617): the model's colour stored in each arm of the
    surface test, not through `c` after it. Jump2 merges the three stores
    at the join, ahead of the draw table's address, so the table's store
    needs no do-while.
- **Staying:**

| function | what it steers | tried |
|---|---|---|
| CobjetMotoHumain::GroundContacts | `sign = 0` kept after a's copy (with its `OPAQUE`) | goes with the `OPAQUE`; written plainly 1178-1214 of 1390 off (#1617; this row named SuspensionTravel before) |
| BikeSoundA::Update | `smp = -1` outranks the table's address for `$s1` (9 off without) | `smp = -1` in an else, at its declaration, before the test; the file's NextSample inline for the pick (245 off: the -1 is set before the list's choice in the original); #1617: the locals in every declaration order, `m_voices[1] = h = Play(...)`; the permuter (fake-structure passes off), 30 min, nothing below the base; #1617 resume: permuter 70 min (-j2 then -j1) on the plain base, 320 to 285 (noise: `smp = rpm < 0x4CC`) |
| CobjetList::ResolveTextures | a do-while around the body (its `continue`s the for's): its loop weight (17 off without) | an inline function per object (`return` for `continue`), the constants outside the loop or as literals, the do-while alone; #1617: the body without it as a block (17), the loop as a `while` with `i++` in the read (18); the permuter on the plain base, 45 min (nothing below the base score); #1617 resume: a row pointer, counting down, the constants outside the loop, `if (o)`, n in a local (17-109 off); the original's priority is magic > i > done > this |
| CrashBody::Move | pn's weight in the else (with a pinned -1) | goes with the pin |
| RaceGap::Draw, HudFeed::Draw | the packet pointer's step: the pointer `$v0` (19 off without) | `gPacketNext = q + 2` / `+= 8`, the step folded into the store, a pointer of its own, p reused; RaceGap's dead `v = 0` too (4 lines without); #1617: a shared inline for the mode packet (by pointer, returning the next, 17), `q[9]`/`&q[11]` indexing (13), q taken before the first ADD_PRIM (32), gPacketNext stepped itself (29-33). RaceGap's width as `sum = r[2] + m * 2; w = r[2]; if (w < sum) ...` needs neither the dead store nor its OPAQUE once the step is in its do-while (14 off, w `$t2` for `$t1`); the permuter on that (no do-while, 30 off), 35 min (best 315 of 390: a reused variable, noise) |
| MapMarker::Sort | the store before the pinned comparison | goes with the pin |
| MotoBase::AvoidBikes | four levels weigh t's set: t `$s1`, o `$s2` (22 off without) | one track pointer for all three (t, ta, track), without the levels; #1617: the two loops written plainly through t (77 off: the original's `a0 = t` copies sit in the branches' delay slots, which only the separate ta/track copies give), the loops in an inline taking the track (77), `Kind()` for the test, t's declaration first or initialised; the permuter on the plain base, 55 min (best 35 of 140, a changed call: noise); #1617 resume: t inside the condition, o as a copy of the parameter, `for (;;)` with a break, t at the top, a goto for the far test, the entry in a local, t for the look-ahead/Gap reads (77), `track = ta` (22-95 off; o and t swap $s1/$s2); permuter 70 min at -j2 (30k iterations), 140 to 35 (noise: `p = o` and Avoid on p changes the behaviour) |
| RiderState::AnimRide | st5's 0 after dy's sum (3 off without); the x clamp's weight (457 off without: the twist's `?:` clamp above then takes another layout) | `st5` as if/else either way, as `?:`, set before the sum; #1617: st5's 0 set in x9's arms (545), before x9 (550), `flag == 0`, `-(steer / 3)`; the twist clamp as if/else chains (7-9 off with the x clamp's do-while kept, 19-21 without: then px/py swap `$a1`/`$a2`), as `>= -0x555` first (454); #1617 resume: the joints stored as m_18, m_1C, m_1A make the x clamp 2 off without its do-while (the last two stores swapped), `dy2 = x9 >> 4; dy2 += dy;` makes st5 2 off; the ternary clamp `x10 > 0x555 ? 0x555 : x10 < -0x555 ? -0x555 : x10` 18; permuter 35 min (390 to 190; 310 to 205), noise |
| SndEngine::Start (sndengine.cpp) | two empty ones, with the pinned serial and flags | go with the pins and `OPAQUE` |
| CobjetMotoHumain::DriveStep, Cobjet::ApplyAnim, RaceGap::Slide | unused locals for the frame's size | DriveStep's plain, as int[2], without; #1617: without, only the frame differs (DriveStep 18 lines: the saves' offsets; the old note that registers differ was wrong). An unused array or struct in a nested block gets no slot (DriveStep's needs the last 8 bytes, so a late block's), one at the function's top does (lowest offsets); a volatile always does. ApplyAnim's matches with `Matrix m` as well (0x20 bytes), but nothing reads it either. Slide is a leaf with a 16-byte frame and no saves: an inline passing a local by address, a reference parameter, an interpolation inline don't give it (26 off); #1617 resume: Slide's 16 bytes are the outgoing-argument area of a call GCC deletes as dead (a dead `if (n < 0) Clear(i); else if (n >= 2800) ...` after the early return matches with no pad, but is itself dead code); a dead call with 5-6 arguments does not give DriveStep's 8 bytes (36-54 off), so its slot is a real local's |

**font.cpp** (15 before, 2 stay). Converted: Font::SetColour's two (the
colour as one expression, `0x66000000 | g << 16 | g << 8 | g` on
Font::s_grey), DrawKerned's packet pointer (read after the line's height:
`x0 = cx; y0 = cy; lh = ...; p = gPacketNext;`), Font::Draw's icon end
packet's two (its mode word set before its tag, no temporaries). In #1617:
Font::Draw's other five and Font::TextWidth's one, the goto loops as real
loops entered at their test (`goto next; for (;;) { ... next: c = *s++; if
(c == 0) break; }`: the jump into the loop makes loop.c leave it alone, so
nothing is hoisted, and flow still gives its references the loop's depth);
DrawKerned's line width's two, each case advancing the pen and the line
width itself (`cx += adv; lw += adv;`, as TextSizeKerned's cases add to the
width: the three copies' references count, and the jump pass merges them
after allocation).

| function | what it steers | tried |
|---|---|---|
| Font::Draw (code 1's colour) | sched: without the `do`'s notes haifa moves the skip's `s += 3` into the colour load's delay slot and the `lui` before the load (4 off; the original has the add last, in the `j`'s slot) | every order of the load, the skip and the two halves of the colour (one expression, a `u32`/`int`/`u_long` temporary, the shift in the load or the `or`, `s - 4` after the skip), an inline function for the colour (with and without the skip), `continue`, a byte-wise read (4-127 off); permuter with the fake-structure passes off (blocks, empty statements, padding, masks, dummy expressions), 3 h -j4 (62k iterations): nothing under the base (190) |
| Font::DrawKerned (the kerning's add) | global alloc's order: the add's loop weight raises the glyph index (out: 46 off, $s1/$s2/$s5/$s7 rotated) | the kerning as an inline method (int, u8 or s8, 328 off), without the table temporary (329), the index in a temporary, `c - first` for the index (239), the row pointer first (331), the kerning in a temporary, `cx = cx + ...`, the glyph pointer first (187) or from the table's base (212), the code duplicated per arm (195), the table pointer at the `if`'s or the block's head (46-338 off); permuter with the fake-structure passes off, 3 h 15 min -j4 in all: 25 min on the three `do`s (noise), 15 on this one (590 to 170 only by moving the DELAY_SLOT_BARRIER), then 2 h 40 min (42k iterations) on this one and the last packet together without any asm (910 to 310: the last packet added through a copy of p taken after the first, 89 off in the C++; the rest declaration swaps, a u8 advance, p read in one branch only) |

DrawKerned's `DELAY_SLOT_BARRIER()` (and the `OPAQUE`/`KEEP_LIVE` with it) at
the last packet stays: without it the asm's temporaries take `$a1`/`$a0` (7
off); written plainly (`p[0] = ...; p[1] = ...; gPacketNext = p; ADD_PRIM;
gPacketNext = p + 2`) 12 off (p + 2 folded, the temporaries one register
lower); the last packet as an inline function that reads gPacketNext 34-40
off.

### Macros that stay (no asm)

`ABS`/`CLAMP` (common.h) and racebikes'/crashbody's `ABS_LESS` stay
macros: an inline function reads its argument once, and the code differs.
Likewise ui.h's `XY` (like the SDK's `setXY0`), screenlist's and movie.cpp's
`DITHER_*` loop bodies, inline_c.h's `SPLIT_HALVES` (anim's LightTranslation and
Vector3::RotateGteSplit (worldview.cpp), one shared copy since #1617) and `NORMALIZE_15`
(they change their arguments in place), `LANGUAGE_SPRINTF`, `SET_BIKE_NAME`,
`VEC_COPY` and the vtable-shape macros `CANIM_VTABLE`/`COBJET_VTABLE`. Each
is commented at its definition.

### Pointer arithmetic that stays (#1617)

Fields, entries and sub-objects are reached through their types (struct
fields, arrays, rows). Where a typed access gives other code and no shape was
found yet, the byte offset stays, commented at the site:

| Site | What differs as a typed access | Tried |
|---|---|---|
| ModuleRunner::Post (modulerunner.cpp), the slot kinds' store | `q[t->m_slotCount++] = x`: the sum's operands swap (1 instruction) | `*(q + n)`, `n[q]`, a reference or pointer to the entry (6), the count in a local (14), `t->m_slotKinds[...]` without `q` (19), a while or for loop for the goto (21), `q` declared in the loop (19); a reference or pointer to the array (`int (&q)[8]`, `(*q)[n]`) and an unsigned index (1, the same swap), inline helpers storing through `&q[n]` (6), `q[i]` (14) or `t->m_slotKinds[...]` (19), and one taking `q` (1); the permuter 3.4 hours in all (0.7 + 2.7, score 30, not lowered). In the original the sum is the pointer plus an already shifted offset. `q[n]` reaches expand as the shift first (`(plus (ashift n 2) q)`), so every indexed form swaps |
| CobjetMotoHumain::EngineSpeedStep (bike.cpp), the gear's ratio | `rp[m_gear]`: the ratios' base and the index swap $v0 and $v1 (3 instructions) | `d = m_gear; rp[d]` (3), a reference (3-4), `m->m_ratio[m_gear]` (9); nested ifs for the comma (3), the gear in a local at the top (229) or in the block (3), `rp` set at the top (40), `rp` and the load in the block (9, the offset folds), `&m->m_ratio[m_gear]` taken in the test (195), inline helpers returning `rp[g]` (3) or `&rp[g]` (4); the permuter 3.3 hours in all (0.6 + 2.7, best 30: `d = m_gear; r = rp[d]`, the clamp's `d` reused, so not taken). `rp[m_gear]` alone is 3 off because the offset is local to the block: local-alloc ties the sum to it and gives it `$v0`, and `rp`, a global pseudo, gets `$v1`. The original's offset is a pseudo that global alloc places |
| Particles::Emit (particle.cpp), the slot | `p = (Particle *)(k * 96 + (int)this)`, then `+ 0x2584` in place: the original sums the index and `this` (index first), then adds m_items' offset, and stores through that register. `&m_items[k]` lets CSE fold 0x2584 into the stores, and every register after it shifts | `&m_items[k]` early or late (130 / 268 off), `m_items + k`, `&m_items[0] + k` (130), `&m_lines[k]` then `p += 101` (2 off: the sum's operands swap, and m_items isn't a whole number of particles past m_lines, because m_nlines sits between them); permuter from `&m_items[k]` (fake-structure passes off), 0.7 h at -j3 + 1.9 h at -j2: base 1435, best 1405 |
| CobjetText::DrawLetters and CobjetText::DrawItem (cobjettext.cpp), the colour halved | `u8 *c = (u8 *)&page; c[0] >>= 1; ...`: the colour word's four bytes halved in memory | `(PacketColour *)&page` and its `b.r`..`b.code` (same code, the same cast), `page = (page >> 1) & 0x7F7F7F7F` (378 off), a local PacketColour copy (393 off); a PacketColour parameter would change both callers. Permuter not run |
| Anim::DrawKind0 (anim.cpp), the first channel: `(AnimChannel *)((*order << 7) + (u32)chans)` | the D80c integer sum puts the scaled index first in the `addu`, as the original's; `&chans[*order]` adds the other way (1 off) | `&chans[*order]`, `chans + *order`, `*order + chans`, `(*order)[chans]`, the index in a local first, `&chans[order[0]]` (all 1 off: the C++ front end builds the pointer sum base first); permuter from `&chans[*order]`, 2.1 h at -j1: base 95, nothing better |
| RenderVertex::DrawQuad (render_world.cpp): `((u8 *)p)[3]` and `((u16 *)p)[18]` and the like | the packets (POLY_GT4, POLY_FT4) written as words through the pinned `register u_long *p asm("$2")`. A typed packet pointer of its own is a new pseudo that loses the pin's $v0 (25-66 off), and retyping the pin adds an asm line | game packet structs with word fields (len, c0, xy0, uv0 ..., as backdrop.h's BackdropPoly*) through a typed local (25 off for the GT4 branch alone, 66 for both); the UV halves alone through frame.h's PacketGT4/PacketFT4 `uvN.h.uv` (same code, but still a cast of p); permuter from the typed form, 1.9 h at -j1: base 605, best 180 (every store cast through p itself). Revisit when the pins go (helper A2) |

The graphics code's buffer walks keep their pointer steps, on pointers of the
buffer's type: the packet stream (a packet of one kind followed by another,
`(PacketF3 *)(p + 1)` in draw_env.cpp, the steps by a packet's size in
particle.cpp and anim.cpp, `gPacketNext = (u8 *)p` at the end of each
drawer), Frustum::SpheresVisible's stride, and the models' faces that hold
their points' byte offsets (Anim::DrawKind1's `sp + a1`).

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
  pointer written as a number (`word?` when it points inside an object,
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

For it to pass, the game's `$gp` follows its small data (`_gp`,
`ADDR(.sdata)`: "Linking"), every name
is an object's or `ld`'s (above), and a pointer in
data has to be a symbol (in C, a pointer initializer; in a hand-written
`.s`, a label). The game's exception regions at the start of `.text`
are GCC's own table (relocated against display.cpp's labels), and the
hand-written assembly is written from symbols ("Hand-written assembly"); the headers are written from the ELF ("Linking"). Words that only look like addresses (packed
tables, storage whose initial value happens to be one) are listed, with
why, in the tool's `NOT_POINTERS`. Both executables pass, with any
padding.

## Layout

| Path                           | What                                                  |
|--------------------------------|-------------------------------------------------------|
| `config/checksums.sha1`        | SHA-1 of the originals, checked against `build/*.bin` |
| `config/disc.sha1`             | SHA-1 of the original disc's tracks (`make disc`)     |
| `src/<target>/`                | one source file per chunk of the executable's own code, and its hand-written assembly (`*.s`) |
| `lib/<library>/`               | libraries built apart: their chunks (`<target>/`) and headers (`include/`); [libraries.md](libraries.md) |
| `include/`                     | the game's headers; `common.h` (its types), `asm_macros.h` and the `.inc` files (the assembler macros: `glabel`, the GTE instructions); `match.h`, the named workarounds |
| `lib/psyq/include/`            | the SDK's headers as the game uses them, one per library as the SDK has them (`libgte.h`, `libgpu.h`, `libcd.h`, ..., `string.h`, `stdarg.h`, `inline_c.h`'s GTE macros), written from use; [libraries.md](libraries.md) |
| `build/<target>.elf`, `.map`, `.sym` | the linked executable, ld's link map and the symbol list (`make`): the original's addresses |
| `tools/chunks.py`              | progress from the build: status, the badges, the report; `check` |
| `tools/diff_func.py`           | one function of the build against the original (needs `extracted/`) |
| `tools/shift_test.py`          | the shift test: relinks with padding and lists the addresses that didn't move (`make shift`) |
| `tools/exe_header.py`          | writes an executable's header from the linked ELF, then its image ("Linking") |
| `tools/format.py`              | clang-format over `src/`, `include/` and `lib/` (`--check` in CI) |
| `tools/try_func.py`            | compiles one source and compares one function with the original's bytes (no linking) |
| `tools/rename.py`              | renames a symbol or a field everywhere ("Renaming")   |
| `tools/permuter_setup.py`      | a decomp-permuter directory for one function          |
| `tools/maspsx_plus.py`         | maspsx, plus `$gp` for small externs and `--div-no-checks` |
| `tools/paths.py`               | where a chunk's source and object are (`src/` or `lib/`), and what the build's map and ELF say of them |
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
| 0x800B716C–0x800B71D8 | 0xA597C     | constructor list (19 static initialisers) and destructor list (8), `build/langimg/ctors.s` (tools/ctors.py) |
| 0x800B71D8–0x800B8734 | 0xA59E8     | `.rodata`: strings and jump tables, by file           |
| 0x800B8734–0x800BCF5C | 0xA6F44     | data: the CD audio's cdaudio.cpp, then the game's `-G0` files' (chunk_44b, 52, 71b, 73, 74b, 74c) |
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
| 0x8014C224–0x8014C22C | 0x196F0     | `__CTOR_LIST__`, `__DTOR_LIST__` (`build/sces/ctors.s`, tools/ctors.py: one constructor, one destructor) |
| 0x8014C22C–0x8014D0C0 | 0x196F8     | `.rodata`, by file                          |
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
- **Translation-unit boundaries.** Settled by the build (#100,
  docs/source_files.md): the static initialisers, the data's colours and
  the jump tables' alignment gave them.
- **Class names.** `Cobjet` and its subclasses (`CobjetCameraMotion`,
  `CobjetLightMotion`, `CobjetInterface`, `CobjetVFonts`, ...) come from the
  game's class table, and so do the animations' (`CanimVertex`, `CanimSide`,
  `CanimMove`, `CanimMoveCamera`). `CName`, `CNamed`, `CobjetLink`,
  `CobjetModel`, the animations' base `CanimBase` and their keys
  (`CanimKey`...) are placeholders.
