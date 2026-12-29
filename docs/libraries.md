# Libraries (`lib/`)

Code that was built separately from the executable it's linked into (a
library, with its own compiler or flags) lives under `lib/`, one directory
per library, so it can have its own build settings. The executables' own
code stays in `src/`.

| Library | What | Where | Compiler and flags |
|---|---|---|---|
| [`lib/sound/`](../lib/sound) | The game's sound engine: SPU voices, VAB banks, reverb, sound slots; and the 3D sounds' emitters and listeners | `LANGIMG.DAT` 0x80011820-0x80014CB8 (sndengine.cpp, sndlistener.cpp, sndworld.cpp; once chunk_00 to chunk_01) | GCC 2.91.66, the game's flags (`-fmove-all-movables -fwritable-strings`, split addresses), cc1 with `-G1024` (maspsx `-G8`), divisions without checks; chunk_01 with `-G0` |
| [`lib/cdaudio/`](../lib/cdaudio) | The game's CD audio: music tracks from the disc, fades, the drive's callback | `LANGIMG.DAT` 0x80014CB8-0x80015798 (cdaudio.cpp; once chunk_01b) | GCC 2.91.66, `-G0`, split addresses, divisions with checks |
| [`lib/psyq/`](../lib/psyq) | Sony's PsyQ runtime libraries, from the startup code on | `LANGIMG.DAT` 0x800A7084-0x800B71D8 (lib_00-lib_07), `SCES_030.37` 0x80136B4C-0x8014C224 (lib_00-lib_10) | Sony's objects where a release has them (`make sdk`); the rest is asm, or C built with Sony's GNU toolchain (cygnus-2.7.2-970404 and binutils 2.8's as, "Modules in C" below); the developers' pad layer among them with GCC 2.91.66 in the game and GCC 2.8.1 in the boot executable ("input" below), the heap with GCC 2.8.1's cc1 (its largest free block with 2.95.2's) |

## Layout

```
lib/<name>/include/          the library's headers, on every file's include path
lib/<name>/<target>/<chunk>  its chunks, as src/<target>/ has the executable's
```

A library's code is still split into chunks like the rest (docs/decomp.md,
"Chunks"): a chunk of `lib/sound/langimg/` is the same splat segment it
was in `src/langimg/`, with the same issue, asm folder
(`asm/langimg/nonmatchings/chunk_00/`) and `INCLUDE_ASM` paths. Only its
source moved. Every tool finds it there (`tools/paths.py`).

Both executables' objects are listed in the Makefile (`langimg_OBJECTS`,
`sces_OBJECTS`, docs/decomp.md "Linking"), with the `lib/` paths
(`build/langimg/lib/sound/langimg/sndengine.o`); `tools/chunks.py check`
fails if the list doesn't link a chunk's object. splat never writes C files
(`create_c_files: False`), so a re-split doesn't bring a moved chunk back
as a stub in `src/`.

## Build settings

The Makefile gives a library its own settings with four variables, each
optional (the executable's apply otherwise):

```make
LIB_cdaudio_GCC       := 2.91.66-psx                           # tools/gcc-<this>
LIB_sound_CFLAGS      := $(langimg_CFLAGS) -G1024              # cc1/cc1plus flags
LIB_sound_MASPSXFLAGS  = $(MASPSXFLAGS) --div-no-checks        # maspsx's
LIB_cdaudio_G         := 0                                     # -G, for cc1 and maspsx
```

A setting that's set, even to nothing (`LIB_x_CFLAGS :=`), replaces the
target's; one that isn't set leaves the target's.

A chunk built unlike the rest of its library (another source file of it,
with other options) has its own, which replace its library's the same
way: `<target>.<chunk>_GCC`, `_CFLAGS`, `_G` and `_MASPSXFLAGS`, the chunk
listed in `CHUNK_SETTINGS`:

```make
langimg.chunk_01_G := 0
CHUNK_SETTINGS := langimg.chunk_01
```

`-G` tells where small data is: the game's own code and the sound
engine's chunk_00 reach the small globals through `$gp` (`-G8`), the
sound engine's chunk_01 and the CD audio with `lui` (`-G0`). Every setting
needs evidence, written here: code of the library that only matches with
it, and no matched function that stops matching.

## Moving a chunk into a library

```sh
mkdir -p lib/<name>/<target>
git mv src/<target>/<chunk>.cpp lib/<name>/<target>/
# in the Makefile's <target>_OBJECTS: build/<target>/src/... -> build/<target>/lib/<name>/...
make                                # still OK
tools/chunks.py check
```

Its headers go to `lib/<name>/include/` (`#include "<header>.h"`; the
directory is on the include path). If the library starts or ends inside
a chunk, that chunk has to be re-cut first (`config/<target>.yaml`, which
needs the game to re-split; docs/decomp.md, "What git holds"). As chunk_01
was cut at 0x80014CB8:

1. Add the new segment to `config/<target>.yaml` (`- [0x34C8, cpp,
   chunk_01b]`, its file offset), and move the `.rodata` piece to it if its
   functions use it.
2. Move the functions from the address on to a new source file,
   `src/<target>/<new>.cpp`, their `INCLUDE_ASM` paths pointing at
   `asm/<target>/nonmatchings/<new>/`. splat only writes the `.s` files a
   source's `INCLUDE_ASM`s name, so the file has to exist first.
3. `make split`, then `git rm` the old copies of the moved `.s` files.
4. Move the sources into `lib/` as above, settings included.

## sound: the game's sound engine

The first chunk of the game, 43 functions: voices (24), sound slots (30,
20 bytes each, handles of slot number and serial), the VAB tone table,
reverb, CD audio volume, the volume curve by distance and 3D placement.
35 match and 8 are parked
(docs/matching/issue-1-langimg-sound.md).

**Compiler: GCC 2.91.66**, the boot executable's, not the game's 2.95.2:

- `SndSlotOf` (a handle to its slot) compiles to the original only
  with 2.91.66; with 2.95.2 the registers come out differently throughout.
  `SndNoteRate` (a VAB tone's field) too: 2.95.2 gets within two
  instructions in every form tried.
- Every other function of the chunk matched so far matches with either.
- Loops in it (`SndVoicesReset`, `SndSlotsFree`) keep their counter and
  walk the fields with separate pointers, the way 2.91.66 compiles them;
  2.95.2 reduces them to one count-down pointer.

**Divisions without checks.** The game's own code divides with ASPSX
2.79's divide-by-zero and overflow checks (`--expand-div`); the sound
engine's divisions (`SndVolumeAt`, `SndNoteChainLength`) are a bare `div`
and `mflo`, with a `nop` before the next instruction that reads the
result. `tools/maspsx_plus.py --div-no-checks` assembles them that way.
So its assembler was another one, or ASPSX with other options.

**Addresses unsplit** (`-mno-split-addresses`), as in the rest of the game
(docs/matching_techniques.md, "Unsplit addresses"): with split ones,
`SndSetOutput` gets a `lui` in a branch delay slot the original doesn't
have. But `SndVolumeAt` only matches with split addresses, and
`SndSlotsFree` only with `-fno-rerun-cse-after-loop`, which breaks
`SndDirFind`, `SndVoicesStop`, `SndVoicesUpdate` and `SndEmitterFacingVolume`: the
library may be several files built with different flags
(matching_techniques.md, "When a flag fixes one function and breaks
another"). Compiling every function both ways puts the conflicts in
ranges: the voice code (to `SndSetOutput`) needs unsplit addresses and
the second CSE pass, the note code from `SndNoteFindVoice` wants split
addresses, the slot code around `SndSlotsFree` no second pass, the 3D
code the second pass (the table is in issue-1-langimg-sound.md, "The
flags, function by function"). So chunk_00 is cut into one chunk per
supposed file (group D1), each with its own flags:

| Chunk | From | What | Flags (besides the library's) |
|---|---|---|---|
| chunk_00 | 0x80011820 | voices, banks | the library's |
| chunk_00b | 0x800121F4 | notes: voices found and started, the volume by distance | split addresses |
| chunk_00c | 0x80012F40 | sound slots | the library's (was `-fno-rerun-cse-after-loop`, below) |
| chunk_00d | 0x80013440 | the listener (3D) | the library's |

Today's files: chunk_00 (with 00b and 00c) is `sndengine.cpp`, chunk_00d `sndlistener.cpp`, chunk_01 `sndworld.cpp`, and lib/cdaudio's chunk_01b `cdaudio.cpp` (#100). The tables here keep the old chunk names as history.

(chunk_00, 00b and 00c are one object now, chunk_00, built with split
addresses (`langimg.chunk_00_CFLAGS`): their `.sbss` words interleave, so they
are one file (docs/source_files.md). The one function of chunk_00 that
changed with split addresses, `SndSetOutput`, takes its two tables through
small aliases (`extern int D_800C4750s asm("gSndPanMono")`), so each address
is one `la` again. chunk_00d still builds with the library's flags.)

With that `SndVolumeAt` and `SndSlotsFree` match as they were parked,
and every matched function still matches. The cuts are at the first
function that needs a flag and the last before one that can't have it,
except chunk_00b/chunk_00c: `SndSlotKeyOff` and `SndStop` match
either way, and the cut is put before `SndStop`, the first that
takes a slot's handle. chunk_00c ends before the empty `SndWorldPreInit`,
where the listener's code starts (`SndEmitterFacingVolume` needs the second CSE
pass).

**The arrays are small data to cc1** (group D1b): the sound engine's
loops load each field's address with its own `la` (`la D_800CA0FE` for
`&gSndSlots[0].unk6`), where CSE derives them from one (`addiu $a0, $v0,
6`). It does that only when the `addiu` is cheaper, and mips.h costs an
`la` one instruction when the symbol is small data to cc1 (its size up to
cc1's `-G`), two otherwise. With `-G1024` given to cc1 only (maspsx keeps
`-G8`, so the arrays are still reached with `lui`/`addiu`; `-G600`, the
slot array's size, is the least that works) `SndFreeAll` matches, and
no function of the library changes. chunk_00c's `-fno-rerun-cse-after-loop`
was doing the same for `SndSlotsFree` (CSE's second pass is the one that
merged its `la`s) and is gone: with the `-G`, everything in chunk_00c
matches with the library's flags. So chunk_00c may well be one file with
chunk_00 or chunk_00d; it stays cut until something says where.

**Every loop invariant hoisted** (group D1c): `SndVoicesCollect` compares
its slots' voices with -1 and clears the kept flag with an `and` of -2,
both loaded into `$a3` where they're used: loop.c hoisted them out of the
slot loop, the pseudos got no saved register (all nine are taken through
the call in the loop) and reload rematerialised them. GCC judges a
one-insn constant in that loop not worth moving; with
`-fmove-all-movables` (as many of the game's chunks have it) it matches,
and no matched function of the library changes, so the library has it.

That it was built apart, with the compiler the boot executable uses,
suggests a library Delphine kept and reused rather than code written for
this game.

**Its 3D part belongs to it.** `SndPlaceFrom`, `SndListenerPlace` and
`SndEmitterFacingVolume` place sounds around a listener with the game's vector
functions and libgte's `ratan2`; their divisions have no checks either,
so they were assembled with the rest of the library, not with the game.

**chunk_01 belongs to it**, built with `-G0`: the 3D sounds' emitters and
listeners (a `SndWorld`), the note map and the emitters' frame. It only
matches with 2.91.66, reaches the engine's small globals with `lui`, and
ends at 0x80014CB8, where the CD audio starts (docs/matching/issue-2-langimg-chunk01.md).

## cdaudio: the game's CD audio

The second part of the old chunk_01 (now chunk_01b): playing the music
tracks from the disc through libcd, fading them, and the drive's ready
callback. GCC 2.91.66 as the sound engine, but with split addresses (`lui`
in branch delay slots, `CdDaSetFadeSteps`), no `$gp`, and ASPSX's checks on
its divisions (`CdDaUpdate`): the boot executable's settings.
`CdDaEnded`, `CdDaSetVolume`, `CdDaSetFadeSteps` and `CdDaSetWaitCallback` only
match with split addresses. It declares the sound engine's `SndSetCdVolume`
with `short` parameters where the engine has `s8` ones, so it had its own
headers.

## psyq: Sony's libraries

Both executables link Sony's PsyQ libraries after their own code, starting
with PsyQ's startup code (`__SN_ENTRY_POINT`: 0x800A7084 in the game,
0x80136B4C in the boot executable). They aren't to be decompiled by hand
(issue #97): where Sony's own object is what's linked, `make sdk` links it.

**Names.** `config/<target>/symbol_addrs.txt` has a generated block of
library names. Lines marked `exact` are functions of an SDK object found
whole in the executable (`tools/psyq_match.py`); "referred to by an SDK
object" ones (functions and data) are what Sony's objects call the
symbols they use, at the addresses their relocations have in the
original; the rest come from the
[psx_psyq_signatures](https://github.com/lab313ru/psx_psyq_signatures)
database (`tools/psyq_sigs.py`), which matches function by function and
places each object where most of it matches over every SDK version.
Which object of which library, and which SDK versions, each run of library
code matches is what `make sdk` writes to `build/sdk/match.txt` (by
address):

```sh
make sdk                                             # writes build/sdk/match.json
tools/psyq_sigs.py ../psx_psyq_signatures symbols build/sdk   # the block to paste in
```

**Sony's objects.** `tools/fetch_psyq.sh` downloads the runtime libraries
4.3, 4.4 (with Sony's `patches/`), 4.6 and 4.7 from archive.org's `ps1_sdks`
collection, and decomp.me's `psyq-obj-parser`, into `tools/psyq/` (ignored;
nothing of it is committed), checking everything against
`tools/psyq.sha256`. Then `make sdk`:

1. `tools/psyq_match.py` converts every object to ELF and looks for its
   whole `.text` in the library code, every byte equal except what its
   relocations fill in, and where its calls and address loads of a known
   symbol land on that symbol. An object whose code ends with the nop
   that pads it to 8 bytes is also looked for without it (the
   executables can lack it: libsnd's `UT_REV`, libc2's `ATOI_0`, ...).
   libds, libgs, libhmd, libmcx and libcomb are skipped: they carry
   copies of other libraries' code, and the executables use libcd (its
   strings are there). Then, outside the objects found whole, each
   function of the others alone (from its symbol to the next), in one
   place only, or in the one that has its name; runs of them from one
   object are put together.
   psyq-obj-parser can't convert two objects, libsn's `SNMAIN`
   (`__SN_ENTRY_POINT`) and `CACHE`: their relocations have expressions
   ELF can't express (the program's section bounds and sizes, `(.ctors
   end - .ctors start) / 4`, which psylink computes; an address combined
   with `0xA0000000` by operator 54). `tools/psyq_obj.py` converts those,
   each such expression an undefined symbol named after it
   (`__psyq_ctors.end_minus_ctors.start_div_4`), given the original's
   value like any other.
2. `tools/psyq_link.py` rewrites the linker script splat would write for
   the Makefile's objects, then puts it back in command-line order for
   `ld`'s own script: each library chunk
   becomes one object per function, and the functions that a matched
   object covers are replaced by that object's `.text`. Symbols the
   objects need that this build doesn't define get their addresses from
   the original executable's relocated instructions.
   An object with data of its own is linked whole: each of its sections
   (`.data`, `.rdata`, `.bss`) is found where its code refers to it, every
   byte equal but its relocations (data nothing refers to, a module's own
   unused copy of a table, by its bytes, in link order), and cut out of
   the disassembly there: `.rdata` out of its functions' read-only data
   (splat puts some of the next module's with it; that stays asm), the
   rest out of `asm/<target>/data/`, which this build assembles in pieces
   around it. The labels cut out get their addresses. Its commons (PsyQ's
   `XBSS`, which psylink allocates apart from the object, and
   psyq-obj-parser puts in its `.bss`) are linked where the original has
   them. Releases whose `.text` is the same can differ in their data
   (each module's version stamp, `Ps`, the version and a date): the first
   whose data is the original's is linked.
   An object whose data isn't found so is linked without it: a copy of
   it with only its code (`code_copy`), its references to its own data
   (and to its functions left out) by the addresses the original's
   instructions have, its data staying in the disassembly. That's libpad's
   `PDMAIINI` (its `.data` is one word in the executables, 16 bytes in the
   object), `PADPORTD` (libspu's `_SpuSetAnyVoice` uses a buffer inside
   its `.bss`), libcd's `BIOS_2` and `BIOS_3` (4.6's modules of the one
   `BIOS.OBJ` the executables have: their `.data` is spread over its).
   (The boot executable's libsnd `VM_F` was one too, its `.bss` its
   commons; it's C now.) The runs of functions are linked the
   same way, each cut out of its object. Every copy's relocations are
   applied as ld does and checked against the original, word for word,
   before it's used.
3. `tools/sdk_build.sh` assembles, links and compares the result
   (`build/sdk/*.bin`), and records the replaced functions, which
   `tools/chunks.py` then counts as done.

The normal build stays on the tracked asm, so it needs none of this.

| | Game | Boot executable |
|---|---|---|
| SDK objects found whole | 118 (25 KB of 66 KB) | 134 (46 KB of 88 KB) |
| Functions of the others found alone | 83, in 45 runs (29 KB) | 83, in 52 runs (32 KB) |
| Linked by `make sdk` | 163 objects and runs (20 objects with data), 54 KB, 283 of 327 functions | 186 objects and runs (28 with data), 78 KB, 299 of 340 functions |
| SDK release | 4.3 (several objects are only in 4.3); one libpad object only in 4.7; libcd's smallest modules (`S_0xx`, `SYS`, `BIOS_2`, `BIOS_3`) and libc2's `ATOI_0`, `CTYPE_2` only in 4.6 | 4.4 (several only in 4.4); a libpad object only in 4.7; libcd's smallest modules and libsnd's `UT_REV` only in 4.6 (and 4.7) |

Most modules that no release has whole are a release's but for a
function or two: libpad's `PADCMD` is 4.3's (4.4's in the boot
executable) without `_padSetCmd`; libsn's `SNMAIN` has its
`__SN_ENTRY_POINT` but not `__do_global_dtors`, and its `__main` has
`addiu $t0, $zero, 1` where the releases' has `ori` (SNMAIN is Sony's
assembly, hand-written here: "Modules in C"; both executables' `main` call
`__main` as g++ does, first); libgpu's `SYS`,
libetc's `INTR`, libspu's `SPU`, libcd's `BIOS` and `SYS` and libpress
are releases' function by function (but for a few of libcd's). `make
sdk` lists the runs in `build/sdk/match.txt`.

What's left: nothing (0 of 327 functions in the game, 0 of 340 in the boot
executable). Every `INCLUDE_ASM` in `lib/psyq/<target>/lib_*.c` is linked
by `make sdk` (`build/sdk/<target>.sdk_functions.txt`); what it can't link (libcd's, the developers' pad
layer, the heap) is C, "Modules in C" below.

The runtime libraries 4.0 and 4.1 of the same collection add nothing
(every object of theirs found here is 4.3's too), and it has no 4.2 or
4.5. That code isn't decompiled by hand: it's adapted from the open-source
decompilations of PsyQ, module by module ("Modules in C" below), and stays
asm until then; the releases' objects are a close reference for what it
does.

### Modules in C

Library code `make sdk` can't link is written in C from an existing
decompilation of PsyQ, adapted to the executables' build of it, in
`lib/psyq/<target>/<library>/<module>.c` (`libcd/cdread.c`), which the
chunk includes where its functions' `INCLUDE_ASM`s were:

```c
INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CdSearchFile);

#include "libcd/cdread.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800AA09C);
```

The modules `make sdk` can't link came first. Sony's code it does link is
being written in C too (issue #97: no disassembled Sony code left in `asm/`),
module by module from psy-q-decomp, its data included ("Whole modules"
below): where a module is C, `tools/psyq_link.py` links that object and not
the SDK's for the same code. A module both executables have is written
once, in `lib/psyq/src/<library>/<file>.c`, with the data and functions it
uses under names that each executable's module `#define`s before it
includes it (`lib/psyq/langimg/libcd/cdread.c`). One that needs none of
the executable's names the chunk includes from there directly (`#include
"../src/libapi/a07.s"`); its object is
`build/<target>/lib/psyq/src/<library>/<module>.o`.

**Hand-written modules.** Sony wrote some modules in assembly (the BIOS call
stubs, libsn's startup, libgte's register functions): they're `.s` files,
the same way (`lib/psyq/src/<library>/<module>.s`, included by the chunk),
from psy-q-decomp's where it has them. Each goes through Sony's `cpp`
(`-lang-asm`, with `VERSION` the release's: 43 in the game, 44 in the boot
executable, `PSYQ_VERSION` in the Makefile) and binutils 2.8's `as`, as
psy-q-decomp assembles them, so registers are numbers (`$10`). Each ends
with `.align 4`: the executables have every such object's `.text` padded to
16 bytes (libapi's C114, its 8-byte version stamp and 12 bytes of code, takes
32).
A C module's object is padded the same way with `MODULE_PAD16` (below): libc2's
and libc's in `lib/psyq/src/` (`PSYQ_PAD16_SRC`). Some modules of the later
releases (libc2's `ATOI_0` and `CTYPE_2`, 4.6's) are in the executables
without their last word of padding: `ATOI_0` has none, `CTYPE_2` two words
of its own (`.word 0, 0`). Where a label ends the module (libcard END's `_c_vend`, the end of
the code it copies), the padding is a `.space`: MIPS `as` moves a label
right before an `.align` to the aligned address.

**The toolchain** is the one psy-q-decomp found the 4.x libraries were
built with, not the executables': cygnus-2.7.2-970404's `cpp` and `cc1`
(`-O2 -G0 -fsigned-char`) and binutils 2.8's `as`, without maspsx. That
`as` filled the delay slots itself, so the code differs from what
ASPSX-style assembly (maspsx) gives: libc2's `_putchar` (which `make sdk`
links now; it was the test) has its `sw $zero` in a `j`'s delay slot, its
epilogue's `addiu $sp` in the `jr $ra`'s but `_putchar_flash` not, where
the `lw $ra` before would then be right before the `jr`. With decompals'
GCC 2.7.2 and maspsx, libapi's `SetRCnt` matches but `_putchar` doesn't;
with this toolchain both do, and everything below matched as written. Builds from the GNU sources by
[sozud/psy-q-compilers](https://github.com/sozud/psy-q-compilers)
(`make setup`: `tools/get_compiler.sh psyq-gnu tools/gcc-psyq-gnu`,
checked against `tools/compilers.sha256`). A module needing other flags
gets them on its object (`MODULE_CFLAGS`, Makefile). One built with the
other cc1 in that tarball, cygnus-2.7.2-pre970318's (`PSYQ_CC1_PRE`), names
it in `MODULE_CC1` on its object. psy-q-decomp's `config/gnu.txt` builds
several of 4.3's libcd modules with it (BIOS, SYS, EVENT, CDREAD2). Here it
builds CDREAD (and ISO9660, BIOS, C_011), whose `cd_read_retry` passes `CdControl(CdlPause, NULL,
NULL)` two separate zeros; 970404's cc1 copies the first zero into the
second (`move $a2, $a1`). CDREAD's other functions come out the same with
either cc1.

That `as` can't assemble splat's asm (it has no register names), so a
module is its own object (`build/<target>/lib/psyq/<target>/<library>/<module>.o`),
and `tools/lib_chunk.py` builds a chunk that includes modules from the
asm between them (compiled as any chunk) and the modules' objects, joined
in order with `ld -r`: the chunk is still one object, as the Makefile's
list has it. A module is all C (a function that doesn't match stays an
`INCLUDE_ASM` in the chunk, between two modules' files). A Sony module of
which only some functions are C leaves its
data in the data disassembly (`extern`s to its labels: `make sdk`
links Sony's); its read-only data (strings, jump tables) is its own, where
the functions' `.s` files had theirs. `make sdk` links the module's object
where the chunk has it (`tools/psyq_link.py`), its `.data` and `.bss` too.

The modules that aren't Sony's define their data in C too: the developers'
pad layer (below) and the heap. The chunk's object then has `.data` or
`.bss`, which `ld` lays out where the chunk is in the Makefile's list, so the
libraries' data disassembly is cut around it in `config/<target>.yaml` (a
`[.data, lib_NN]` or `{type: .bss, name: lib_NN}` segment between two
disassembled ones), and the piece before it is linked before the chunk, the
rest after: the boot executable's lib_00 first (libsn SNMAIN's `.data` and
`.sbss`, then libcd CDROM's, EVENT's, SYS's and BIOS's `.data`; CDROM's commons,
then BIOS's `.bss`), lib_01 (libcd ISO9660's and CDREAD's `.data`, then the streaming
modules'; ISO9660's, C_004's, C_005's and C_011's `.bss`), lib_02 right after it (libpress's
`.data`, then libetc's and libgpu FONT's; FONT's `.bss`), lib_03 right after it (libgpu SYS's `.data`
and `.bss`, then libgte MSC00's `.data`), lib_04 (libgte PATCHGTE's `.bss`, then the
pad layer's `.data` and `.bss`, then libpad PADMAIN's), lib_05 right after it
(libpad PADIF's and PADPORTD's `.data`, PADCMD's and PADPORTD's `.bss`), lib_06's
`.bss` after it (the libraries' commons, below: WAITRC2's, libspu's, SSINIT's),
lib_10 (libapi COUNTER's, libc2 CTYPE_0's, PUTCHAR's, SPRINTF's and PUTS's `.data`; the heap's and PUTCHAR's `.bss`: the last); the game's lib_00 first (SNMAIN's
`.data` and `.sbss`, then libcd EVENT's, SYS's and BIOS's `.data`; BIOS's `.bss`), lib_01
right after that (libcd ISO9660's, CDREAD's and libpress's `.data`; ISO9660's
`.bss`, after BIOS's), lib_02 right after it (libetc's, then libgpu FONT's and SYS's, their `.bss` after ISO9660's), then lib_03 (libgte MSC00's, CSTBL's and RATAN's `.data` and PATCHGTE's `.bss`,
then the pad layer's first object's `.data` and `.bss`, in `pad.c`,
then libcard's, INIT's `.data`, PATCH's and END's `.bss`: lib_03's last
modules), lib_04 right after it (the second object's, in its first module,
`padana.c`, then libpad PADMAIN's), lib_05 right after it (libpad PADIF's,
PADPORTD's and libspu S_INI's `.data`, libpad PADCMD's and PADPORTD's `.bss`),
WAITRC2's commons after them, lib_06 (libspu SPU's, S_M's, ZEROBUF's and S_N2P's `.data`;
libspu's commons) right after,
and lib_07 (libspu S_RMP0's and S_RMP2's, libapi PAD's and libc2 CTYPE_0's, SPRINTF's, PUTS's and PUTCHAR's
`.data`; the heap's, libapi FIRST's, PAD's, CHCLRPAD's and PATCH's, libc2
RAND's and PUTCHAR's `.bss`, the last); in the boot executable lib_06 (SPU's,
S_INI's, S_M's, ZEROBUF's, S_RMP0's, then libsnd SSINIT's and SSSTART's),
lib_07 (S_RMP2's) after it and lib_08 (S_N2P's and
libsnd VM_N2P's), and in `.bss` lib_08's (libsnd VM_F's and VM_G's commons,
then VM_INIT's own `_ss_spu_vm_rec`) between lib_06's and lib_10's. The heap's globals are in
`.bss` by a section attribute (`HEAP_DATA`, `lib/psyq/src/heap/heap.h`):
GCC 2.8.1 writes a global without an initializer as a common symbol, which
`ld` allocates in `.sbss` (up to 8 bytes) or after every object's `.bss`, and
the pad layer's (built with maspsx, which writes a common symbol as `.bss`
where the file ends) don't need one.

`tools/psyq_cmp.py TARGET OBJECT ADDRESS` compares a module's object with the
original executable from where the module starts, but for what its relocations
fill in, before its data and names are in place (`tools/psyq_cmp.py sces
build/sces/lib/psyq/sces/libsnd/vm_init.o 80147D94`).

`tools/try_func.py NAME` compiles the module a function is in, with its
own command, while its `.s` file is still there (with a name both
executables have, the one whose chunk has C for it).

**Sources**, and their licences (only code whose licence allows it is
used, with its copyright and licence, `lib/psyq/LICENSES/`):

| Source | Licence | Has | Used for |
|---|---|---|---|
| [sozud/psy-q-decomp](https://github.com/sozud/psy-q-decomp) | MIT | matching C for PsyQ 3.3-4.3: libapi, libc, libcard, libcd (`bios.c`, `sys.c`, `cdrom.c`, `c_0xx.c`, ...), libetc (`intr.c`, ...), libgpu (`sys.c`, `font.c`, `ext.c`, `prim.c`), libgs, libgte, libpress, libsnd (most modules), libspu (most modules); and the toolchain above (`config/gnu.txt`) | libcd (below) |
| [ReGame-Labs/dcb_decomp](https://github.com/ReGame-Labs/dcb_decomp) (was juandav/dcb_decomp) | MIT | matching C for the PsyQ 4.7 of Digimon Digital Card Battle: libapi, libc2 (`putchar`, `printf`, ...), libcard, libcd, libetc, libgpu, libgs, libgte, libmcrd, libpad (`PDENT2`, `PDDIRINI`, ...), libsnd, libspu; built with GCC 2.7.2 (a patched cc1) and maspsx | libc2's string functions (with Sony's GNU toolchain here, as they are) |
| [Fancy2209/psyz](https://github.com/Fancy2209/psyz) | MIT for `nugget/`, `psyq2elf/`, `samples/`; AGPLv3 for `psyz/src/platform/`, `psyz/src/psyz/`; **no licence** for `psyz/include` and `psyz/src/psyq` (its PsyQ C, from sotn-decomp and psy-q-decomp) | | not used: its PsyQ code has no licence (the same code is in psy-q-decomp) |
| [Xeeynamo/sotn-decomp](https://github.com/Xeeynamo/sotn-decomp) | AGPLv3 | `src/main/psxsdk/`: C for the PsyQ of Symphony of the Night (libapi, libc, libcard, libcd, libetc, libgpu, libgs, libgte, libsnd, libspu) | not used so far: the MIT sources cover the same modules, and AGPL code here would need the project's say |
| [dpchamps-vibe-city/psyq-decompilation](https://github.com/dpchamps-vibe-city/psyq-decompilation) | **none** | a tooling scaffold, no PsyQ C | not used |

| Module | Boot | Game | From |
|---|---|---|---|
| libapi's BIOS call stubs: `A07`-`A13` (events), `A23`-`A25`, `A50`-`A54` (files), `A65`-`A69`, `A91`, `C58`, `C68`, `C73`, `C112`, `C114` (its version stamp), `L02`, `L03`, `L10`; `A36`, `A37` (the critical section's syscalls); `A39` (SetSp) | 21 (no `A39`, `A50`-`A52`, `A54`, `A65`-`A69`, `C112`) | 31 | psy-q-decomp `src/api/mips/*.s` and `src/api/gnu/{a66,c114}.s` as they are, with C114's 4.4 stamp in the boot executable; `C58` (`_exit`) and `A39` (SetSp) written here; `lib/psyq/src/libapi/` |
| libc2's string functions: `BZERO`, `MEMCPY`, `MEMSET`, `STRCAT`, `STRCMP`, `STRCPY`, `STRLEN`, `STRNCMP`, `MEMCHR`, `PUTS`; libc's `MEMMOVE` | all but `MEMSET` | all | dcb_decomp's `src/main/psyq/libc2_*.c` (4.7) as they are, `MEMMOVE` psy-q-decomp's `src/c/memmove.c`; `STRLEN` with the pre970318 cc1 (970404's sets the NULL case's 0 from the count's register); `lib/psyq/src/libc2/`, `lib/psyq/src/libc/` |
| libc2's `STRNCPY`, `ATOI_0` (`atoi`), `CTYPE_2` (`tolower`), `TODIGIT`; libc's `BCMP` | `BCMP` | all | no source has them: written here from the SDK objects; `ATOI_0` with the pre970318 cc1 (970404's sets the NULL case's 0 from the count's and schedules the multiply otherwise); `BCMP` compares before it steps (`while (*s1 == *s2) { s1++; s2++; ... }`) |
| libapi's `FIRST` (`firstfile`; its statics, `.bss`) | | all | psy-q-decomp `src/api/gnu/first.c` as it is, `-O3` with the pre970318 cc1 as psy-q-decomp builds it; `lib/psyq/src/libapi/first.c` |
| libapi's `PAD` (`ReadInitPadFlag` only; its `.data` and `.bss`), `CHCLRPAD` and `PATCH` (their `.bss` only) | | all | psy-q-decomp `src/api/pad.c` (VERSION 43) without what the game lacks (`PAD_LINKED_ONLY`), `src/api/gnu/chclrpad.s` and `patch.s`'s `.lcomm`s: the linker that made the executables left out the code nothing calls (PAD's but `ReadInitPadFlag`, all of CHCLRPAD's and PATCH's, which PAD's `PAD_init` and `InitPAD` call) but kept each module's data, the 0x30 bytes after FIRST's `.bss`; `lib/psyq/src/libapi/`, `lib/psyq/langimg/libapi/pad.c` |
| libapi's `COUNTER` (`SetRCnt`, `ResetRCnt`; the addresses and masks, `.data`) | all | | psy-q-decomp `src/api/counter.c` without `GetRCnt`, `StartRCnt`, `StopRCnt` (`COUNTER_LINKED_ONLY`, padded with `MODULE_PAD16_SKEW` 0x9C), its counter's padding as named fields (970404's cc1 makes the unnamed bit-fields' struct 14 bytes, not 16); `lib/psyq/src/libapi/counter.c`, `lib/psyq/sces/libapi/counter.c` |
| libc2's `CTYPE_0` (`_ctype_`, data only: 4.6's), `RAND` (`rand`; its seed, `.bss`), `PUTCHAR` (`_putchar`, `_putchar_flash`; the column and count, `.data`, the buffer, `.bss`) | `CTYPE_0`, `PUTCHAR` | all | `CTYPE_0`'s table and `RAND` written here from the SDK objects (the executables' have no `srand`); `PUTCHAR` dcb_decomp's `src/main/psyq/libc2_putchar.c` (4.7) without `putchar`.; `lib/psyq/src/libc2/` |
| libc2's `SPRINTF` (`sprintf`; its default format, `.data`, its digits and jump table, `.rdata`), `PUTS`'s version stamp (`.data`) | all | all | psy-q-decomp `src/c/sprintf.c` (libc's) in libc2's 4.3 form, with the pre970318 cc1: `va_arg` reads the argument, then steps (`*((t *)ap)++`, the release's stdarg), `%#s`'s length an unsigned char, and two of decomp-permuter's: the `0` flag compared with a variable set right there, `%L`'s flag set from one (each changes which constants the loop optimizer keeps in saved registers, and their order); PUTS's stamp from `lib/psyq/<target>/libc2/puts.c` (`PUTS_LIBINFO`); `lib/psyq/src/libc2/sprintf.c` |
| libc's `QSORT` (`qsort`, its swap a static) | | all | no source has it: written here from the SDK object, with the pre970318 cc1 (970404's swaps the registers of the partition's index and last element; decomp-permuter found nothing closer with it); `lib/psyq/src/libc/qsort.c` |
| libc2's `SETJMP` (`setjmp`, no `longjmp`) | `setjmp` | `setjmp` | Sony's assembly: `lib/psyq/src/libc2/setjmp.s`, written here |
| libsn's `_OP_DELE`, `_OP_NEW`, `_OP_VDEL`, `_OP_VNEW` (`__builtin_delete`, `__builtin_new`, `__builtin_vec_delete`, `__builtin_vec_new`), `_NEW_HAN` (`__default_new_handler`; `__new_handler`, `.sdata`) | `_OP_DELE`, `_NEW_HAN` | all | no source has them: written here from the SDK objects (libgcc's); they come out the same with Sony's GNU toolchain, but `_OP_NEW`, which Sony assembled with ASPSX (one before 2.50: its `li` an `ori`, its epilogue's loads not in the `jr`'s delay slot): Sony's cc1, then maspsx (`--aspsx-version=2.34`) and GNU `as` (`MODULE_MASPSX`, Makefile). `_NEW_HAN` is built with `-G8`, its `__new_handler` small data as in Sony's object: lib_00's `.sdata`, which `ld` puts after every other object's, as psylink did (the end of the game's small data; in the boot executable, which has no other, right after `.data`, and its `.bin` takes `.sdata` too); `lib/psyq/src/libsn/` |
| libgte's `REG13` (`SetGeomScreen`) | all | all | psy-q-decomp `src/gte/mips/reg13.s` as it is; `lib/psyq/src/libgte/reg13.s` |
| libsn's `SNMAIN` (`__SN_ENTRY_POINT`, `__main`; the heap's bounds and psylink's table of the sections, `.data`; the saved return address, `.sbss`) | all | all | Sony's assembly, no source has it: `lib/psyq/src/libsn/snmain.s`, written here from the SDK object and the executables (`__main`'s `addiu` where the releases' have `ori`; no `__do_global_dtors`). The section bounds and sizes psylink computed (and the constructors' count) are `--defsym`s of each executable's link (`<target>_LDSYMS`, Makefile) from `ld`'s symbols: the game's `.text` from after its exception regions, its `.bss` from `D_800CC4C8` (the CD audio library's first word), the boot executable's small data from libsn `_NEW_HAN`'s `__new_handler` (its only `.sdata`); `tools/shift_test.py` takes them as section bounds |
| libetc's `VSYNC`, `INTR`, `INTR_VB`, `INTR_DMA`, `VMODE` (VSync, the interrupt callbacks, startIntrVSync, startIntrDMA, Set/GetVideoMode; their data) | all | all | psy-q-decomp `src/etc/*.c` (VERSION 44 in the boot executable, 43 in the game): `VSYNC` with 4.4's stamp in the boot executable, `INTR` without VSyncCallbacks, RestartCallback and GetIntrMask (the executables lack them; its `.text` unpadded, `SDK_PAD` on its `.data` and `.rodata`); `VSYNC` and `INTR` with the pre970318 cc1, as psy-q-decomp builds them; `lib/psyq/src/libetc/`. The game's lib_02 starts at VSync (it started in `INTR`, 0x800AB0A4, before), so the modules are in one chunk |
| libc2's `PRINTF` (`printf`), `PRNT` (`prnt`, its formatter, with its strings and jump table) | all | | dcb_decomp's `src/main/psyq/libc2_printf.c`, `libc2_prnt.c` (4.7) with the character table by its name (`_ctype_`); `PRNT` with the pre970318 cc1 (970404's sets a zero from another register); `lib/psyq/src/libc2/` |
| libgte's `MTX_01` (`ApplyRotMatrixLV`) | | all | Sony's assembly, no source has it: `lib/psyq/src/libgte/mtx_01.s`, written here (the GTE's MVMVA as `.word`s) |
| libgte's `MSC00` (InitGeom; SAVERA, `.data`), `PATCHGTE` (`_patch_gte`; its saved return address, `.bss`) | all | all | psy-q-decomp `src/gte/gnu/msc00.s` (with 4.4's stamp added) and `patchgte.s` as they are; `lib/psyq/src/libgte/` |
| libgte's `RATAN` (`ratan2`, `ratan_tbl`), `CSTBL` (`rcossin_tbl`, the game's `gSinCosTable`: data only) | | all | psy-q-decomp `src/gte/ratan.c` as it is, with the pre970318 cc1 (970404's sets the second flag's 0 from the first's register), and `rcossin.c`'s table with 4.3's values (psy-q-decomp's are one less in 3888 entries); `lib/psyq/src/libgte/ratan.c`, `cstbl.c` |
| the heap's InitHeap, `malloc`, `free`, its copy and `realloc` | `InitHeap`, `malloc`, `free`, `HeapCopyBlock`, `realloc` | `InitHeap`, `malloc`, `free`, `HeapCopyBlock`, `realloc` | no source: written here, `lib/psyq/src/heap/heap.c`, with GCC 2.8.1's cc1 (below) |
| the heap's `calloc` | | `calloc` | the same, `lib/psyq/src/heap/calloc.c` |
| the heap's largest free block | `HeapLargestFree` | `HeapLargestFree` | the same, `lib/psyq/src/heap/largest.c`, with GCC 2.95.2's cc1 and `-fno-schedule-insns2` (below) |

CDREAD's last static, `cd_read_retry` (`func_800AA09C`, `func_80139808`),
needed three changes to match:

- The mode goes through an `int`, as in psy-q-decomp's form for the
  versions before 4.0 (`m = ReadAttr.mode; param = m; if ((u_char)m !=
  CdMode() || mode)`).
- The Setmode failure is written `return ReadAttr.remaining = -1;`. Its
  code is then the same as the Setloc failure's, and jump optimization
  merges the two blocks after register allocation. This is probably why
  `&ReadAttr.mode` stays in `$s1` across `CdMode()`. A `goto` to one
  shared block, which merges them before register allocation, gives two
  saved registers instead of three.
- The module is built with the pre970318 cc1 (above).

CDREAD is a whole module now (its "Whole modules" row below), padded as
Sony's: its `.rdata`'s last 12 bytes, which were an `INCLUDE_RODATA` after it
while only its statics were C, come from the padding.

**The heap** (InitHeap, `malloc`, `free`, a static word copy, `realloc`,
`calloc` in the game only, and the largest free block's size) is no
release's: SNMAIN's `__SN_ENTRY_POINT` calls its InitHeap, which reads
libsn's `__heapbase`/`__heapsize` itself, and libsnd's and libspu's objects
call its `malloc` and `free` (no signature, no open-source decompilation
has it: khasinski/crash-bandicoot-decomp's MIT `malloc.c` is another
allocator, libapi/libc2's `malloc2`/`InitHeap2` too). A block is an 8-byte
header, the block before it and its size with two flags (1 used, 2 the
last), and the heap keeps statistics and their peaks. The two executables'
code is byte for byte the same, so it was built once; all but the largest
free block (below) with neither executable's compiler nor Sony's: GCC 2.8.1 (decompals/old-gcc's
`gcc-2.8.1-psx`, `MODULE_CC1 := $(PSYQ_CC1_281)` on its objects; `make
setup` fetches it). That cc1 splits `%hi`/`%lo` addresses itself, which
cygnus-2.7.2's can't, and loop-optimizes like 2.7.2 (a pointer per offset,
`p+12`, in an unrolled loop), which 2.9x doesn't; with it InitHeap matched
as first written, where 2.91.66, 2.95.2 and cygnus-2.7.2 were 20 to 90
instructions off in `malloc` (aligned). Two things made the rest match:

- the peaks are updated in a plain `{ }` block, `peak = peak > now ? peak :
  now`: in `do { } while (0)` (a loop to GCC 2.8.1) the registers are
  allocated otherwise, and the other forms of the maximum load the two
  words the other way round;
- `free` and `realloc` step their argument back to the header in place
  (`b = p; if (b != 0) { b--;`), which keeps it in its register; `malloc`'s
  split from the end names the new block's flags first (`bits = (flags &
  HEAP_LAST) | HEAP_USED`), else loop optimization hoists `n | 1` out of the
  search.

The copy and `realloc` needed more:

- the copy counts the words in separate statements (`size -= 8; size
  >>= 2; rest = size & 3; size >>= 2;`, the count shifted in place: from
  `(size - 8) >> 2` the two shifts make one `srl 4`), and does it in both
  arms of `if (dst != 0) { ... } else { ... }` (dst is never null): the
  arms are merged only after register allocation, which leaves the
  pointers in `$a0`/`$a1` (written once, each is copied and its `+12`
  pointer takes the argument register). The words go through two locals,
  two loads then two stores. The permuter found the arms;
- `realloc` copies the request after the pointer (`b = p; len = n;`, the
  other way round the copy isn't in `$a0` from the prologue on), puts the
  grown block's size back into its argument (`if ((n = nsize + size) >=
  need)`, the next block moved on inside that `if`, and `n == need` then):
  with a variable of its own that size and the needed size swap `$a2` and
  `$a3`, found by the permuter. The block returned when it moves is `nb`,
  the variable of the split blocks, which keeps those in `$s0` too.

**The largest free block is another object, built otherwise.** It
matches with GCC 2.95.2's cc1 (the game's own compiler; the boot
executable's copy is the same) and `-fno-schedule-insns2` (on the same GNU
path, `largest.o`'s `MODULE_CC1` and `MODULE_CFLAGS`), and with nothing
else: GCC 2.8.1 is one word off whatever the form (`_ramsize +
0x80000000` folded into a `subu`, with `-fno-schedule-insns2` too),
2.95.2 with scheduling 9 instructions off, 2.91.66 7, cygnus-2.7.2 5. The rest
of the heap goes the other way: `heap.c` with 2.95.2 or 2.91.66 and
`-fno-schedule-insns2` is about 80 instructions off, `calloc` 15. And the
layout has it as an object of its own: the game has `calloc` between
`realloc` and it, the boot executable (no `calloc`) has it right after
`realloc`, which is what linking `heap.o`, `calloc.o` (the game only) and
`largest.o` in that order gives. Its object has no data, and the objects
are 4-byte aligned, so there's no padding to tell either way.

**Whole modules.** A module that's all of a Sony object (libspu's `S_I`,
`S_INI`, ...) is written once in `lib/psyq/src/<library>/<module>.c`, from
psy-q-decomp's file with its `VERSION` switches, which each executable's
`lib/psyq/<target>/<library>/<module>.c` sets (43 in the game, 44 in the
boot executable: their version stamps differ, `Ps` and the release) before
including it, and defines its data:

- **Flags**: as psy-q-decomp's `config/gnu.txt` builds 4.3's: libspu and
  libsnd with `-O3` (`PSYQ_O3_MODULES`, Makefile), the modules it lists
  with cygnus-2.7.2-pre970318's cc1 in `PSYQ_PRE` (`S_INI`, `S_SAV`, ...),
  and `S_M_M`, which isn't listed there: with 970404's its loads come in
  the other order.
- **Headers**: psy-q-decomp's, under their names (`libspu_i.h`,
  `libspu_40.h`, `spu_old.h`, `s_sv.h`), in `lib/psyq/src/libspu/`;
  libspu's interface part of `libspu_40.h` is `libspu.h`, which libsnd's
  modules include. libsnd's (`libsnd_i.h`, `libsnd40.h`, ...) in
  `lib/psyq/src/libsnd/`, and `lib/psyq/src/types.h`. psy-q-decomp's
  `libsnd40.h` includes Sony's `LIBSND.H` and `LIBSPU.H` from the SDK,
  which aren't part of this repository: `lib/psyq/src/libsnd/libsnd.h`
  (the VAB headers, the volume, the tick modes, written here) and
  `libspu.h` stand in for them.
- **Padding**: Sony's objects have every section padded with zeros to a
  multiple of 16 bytes (`S_INI`'s `.text` 0x158 bytes of code, 0x160 with
  the padding; its `.data` 0x74, 0x80), and the executables have it
  between modules. `lib/psyq/pad16_head.s` and `pad16_tail.s` around the
  module's assembly add it (`MODULE_PAD16`, Makefile). The objects aren't
  aligned (S_INI starts at 0x800B2EBC), only their sizes are rounded.
  A module the executables have without some of its functions (libpress:
  no DecDCTGetEnv, DecDCTPutEnv, DecDCTinSync, DecDCTinCallback, 0x184
  bytes) still has the padding the release's offsets gave, which rounding
  its own size doesn't give: `SDK_PAD(".text", 8)` at the end of its C
  (`lib/psyq/include/sdkpad.h`) adds a count of bytes instead.
- **Data**: the module's `.data` comes from its C, at the chunk's place in
  the link: `config/<target>.yaml` cuts the data disassembly around it, as
  for the pad layer above. A chunk's modules with data have to be one run
  of the data's order (no module whose data is still asm between two
  whose data is C); the objects' data is in the same order as their code.
  The disassembly of other modules still in asm refers to fields of the
  module's data by labels of their own (`D_800C3D54`, `_spu_rev_attr`'s
  mode): the executable's module defines those as `name = symbol +
  offset` in a top-level `asm` (binutils 2.8's `as` doesn't take `.set`
  with an offset), until that code is C.
- **Functions the linker left out**: the executables lack the functions of
  some modules that nothing calls (libspu `S_M_UTIL`'s
  `_SpuIsInAllocateArea`, `SR_GAKS`'s `SpuRGetAllKeysStatus` in the game,
  `SPU`'s `_spu_Fr`): the module before ends where the next function starts.
  The shared file makes such a function `static` when the executable's
  module `#define`s so (`S_M_UTIL_SECOND_ONLY`): GCC then inlines it where
  it's used, or leaves it out. The padding is the whole object's: where a
  module's code started in Sony's object goes in `MODULE_PAD16_SKEW`
  (`SR_GAKS`: 0xD4, so 4 bytes of padding after `SpuGetAllKeysStatus`).
- **Commons**: a module's tentative definitions are PsyQ's XBSS commons,
  which psylink allocated apart from the objects, after the `.bss` of the
  modules before them, grouped by library and module in link order but not
  in each module's order: libpad WAITRC2's (`_startTime` first), libspu's
  (SPU's `_spu_RQ`, then `SpuCommonError`), libsnd SSINIT's, VM_F's and
  VM_G's (a module of nothing but commons). Each is defined in its module's
  C, where the executables have it, the way cc1 writes a static without an
  initializer, made global (`SDK_XBSS`, `lib/psyq/include/sdkpad.h`: `.globl`
  and `.lcomm`, which `as` lays out after the section's other contents, in
  order; cc1 would write a common, which `ld` allocates after every
  object's `.bss`); the C declares it `extern`, the other modules' tentative
  definitions resolve to it. The gaps between the groups are `MODULE_PAD_BSS`
  (the game's SPU, 8 bytes; the boot executable's SSINIT, 12, and VM_F, 4).
  libspu's `SpuCommonError` (S_SCMV, S_SCCV, S_SCCM, S_SCA) is used by
  nothing, so no code says where it is: it's defined where 4 bytes are left
  after `_spu_RQ` (the boot executable's 0x801CEA3C, before `SsFCALL`; the
  game's 0x800DE6DC), in SPU's C, as the boot executable has it before
  SSINIT's, a module before S_SCA. libsnd's that the executable's other code
  doesn't name are named by the SDK objects' relocations at the same
  offsets (`_SsMarkCallback`, `_autovol`, ...), and VM_G's `_svm_vg`, which
  nothing uses, where 4 bytes are left between `_svm_pg` and `_svm_vh`.
  psylink put the commons at any multiple of 4 (`_spu_RQ` at 0x801CEA28),
  while binutils 2.8's as aligns one of 16 bytes or more to 16, and ld
  warned that the label defining it was less aligned: the Makefile
  (`PSYQ_COMM4`) gives every common of 4 bytes or more cc1 writes an
  alignment of 4 (`.comm _spu_RQ,20,4`), which changes no byte.
- **Names**: the data the module uses gets its Sony name in
  `config/<target>/symbol_addrs.txt` (`tools/rename.py`), the game's
  `_spu_AllocBlockNum` for one.

| Module | Game | Boot | From |
|---|---|---|---|
| libspu `S_I` (`SpuInit`) | lib_05 | lib_06 | psy-q-decomp `src/spu/s_i.c` as it is |
| libspu `S_INI` (`_SpuInit`, `SpuStart`, libspu's state) | lib_05 | lib_06 | psy-q-decomp `src/spu/s_ini.c` (VERSION 43; 4.4's stamp added) |
| libpress `LIBPRESS` (DecDCTReset, DecDCTBufSize, DecDCTin, DecDCTout, DecDCToutSync, DecDCToutCallback, the six statics; the MDEC's tables and registers) | lib_01 | lib_02 | psy-q-decomp `src/press/libpress.c` (VERSION 43) without the functions the executables lack; `SDK_PAD` |
| libgpu `EXT` (game: `SetDefDrawEnv`, `SetDefDispEnv`, the object's last two functions), `E03` (`SetDefDrawEnv`), `E04` (`SetDefDispEnv`) (boot) | lib_02 | lib_03 | psy-q-decomp `src/gpu/ext.c` (VERSION 40 on) as it is, with the default flags; `lib/psyq/src/libgpu/setdefdrawenv.c`, `setdefdispenv.c` |
| libcard (game only): `INIT` (InitCARD, StartCARD, StopCARD; its stamp) and `CARD` (`_card_clear`) in C; the BIOS call stubs `C171`, `C172`, `A74`-`A76`, `A78`-`A80`, `A88`, and `PATCH`, `END` (each with its `.bss`) hand-written | lib_01, lib_03 | | psy-q-decomp `src/card/init.c` (VERSION 43), `card.c`, `mips/*.s`, `gnu/patch.s`, `gnu/end.s` as they are; `A79` and `A88` written here as its other stubs; `lib/psyq/src/libcard/` |
| libspu `S_DCB`, `S_Q`, `S_SR`, `S_SRV`, `S_SAV`, `S_CRWA`, `S_SK`, `S_STSA`, `S_STM`, `S_ITC`, `S_SRA` | lib_06 | lib_06, lib_08, lib_09, lib_10 | psy-q-decomp's files as they are |
| libspu `S_SPLV`, `S_SRMT`, `S_SRMD` | lib_06, lib_07 | | as they are |
| libspu `S_GVEX`, `S_IT`, `S_M_F`, `S_M_INIT`, `S_M_INT`, `S_SNC`, `S_SNV`, `S_SRMP`, `S_SVA` (`src/spu/gnu/s_sva.c`, the GNU build's) | | lib_07 to lib_09 | as they are |
| libspu `SN_SVA` (`SpuNSetVoiceAttr`) | lib_06 | | psy-q-decomp has no file for it, but its `src/spu/gnu/s_sv.h` has its form (`SV_N`): as it is, with the pre970318 cc1 as `S_SVA` |
| libspu `S_W` (`SpuWrite`; `SpuRead` before: S_R's code is the same but for the call, `_spu_Fr`) | lib_06 | lib_09 | psy-q-decomp `src/spu/s_w.c`, calling 4.x's `_spu_Fw` |
| libspu `S_M_M` (`SpuMalloc`) | | lib_09 | psy-q-decomp `src/spu/s_m_m.c`, the size rounded up in place, with the pre970318 cc1 |
| libspu `S_M_UTIL` (`_SpuIsInAllocateArea_` only) | lib_06 | lib_06 | psy-q-decomp `src/spu/s_m_util.c`, the first function static (inlined) |
| libsnd `SSEND`, `SSINIT_C`, `SSQUIT`, `SSSATTR`, `SSSMV`, `SSCALL`, `CRES`, `PAUSE`, `PLAY`, `MIDIREAD`, `MIDITIME`, `NEXT`, `REPLAY`, `SSSV`, `SSTABLE`, `SSTICK`, `TEMPO`, `UT_RDEP`, `UT_ROFF`, `UT_RON`, `VM_DOFF`, `VM_VSU`, `VS_VTC` | | lib_06 to lib_10 | psy-q-decomp's files as they are (VERSION 44) |
| libcd `CDROM` (`StSetRing`), `C_002`, `C_005`, `C_007`, `C_008`, `C_009`, `C_010` (the streaming ring: `StClearRing`, `StSetStream`, `StFreeRing`, `init_ring_status`, `StGetNext`, `StSetMask`), `CDREAD2` (`CdRead2`) | | lib_00, lib_01 | psy-q-decomp's files as they are (VERSION 44; `event.c`'s KERNEL.H not needed); each has a `.data` of four unused statics (the CD-ROM's registers), from C: `data_801BD884` is cut around lib_00's and lib_01's. The ring's globals are XBSS commons (PsyQ's, allocated apart), defined in CDROM's C where psylink put them (`SDK_XBSS`, before BIOS's `.bss`); the other modules' tentative definitions resolve to them |
| libcd `CDREAD` (`CdRead`, `CdReadSync`, their callbacks and retry: `func_800A9D24`, `func_800A9D58`, `func_800A9FCC`, `func_800AA09C` in the game, `func_80139490`, `func_801394C4`, `func_80139738`, `func_80139808` in the boot executable; the read's state, `.data`) | lib_01 | lib_01 | psy-q-decomp `src/cd/cdread.c` (VERSION 40), with the pre970318 cc1: this build (no release's: 4.4's `CdRead` and `CdReadSync`, 4.3's statics) keeps the read mode apart and a busy flag, and has a sync callback (`cb_sync`, the first) that puts the caller's back; `CdRead` waits for it (2 seconds at most) and `CdReadSync` counts a read still pausing as one to go, its `CdReady` and return inside its loop (after it, the flag's address isn't kept in a register); `cd_read_retry` (the last) as above; `lib/psyq/src/libcd/cdread.c` |
| libcd `ISO9660` (`CdSearchFile`, its caches of the path table and a directory: `.data`, `.bss`) | lib_01 | lib_01 | psy-q-decomp `src/cd/iso9660.c` (VERSION 40 on), with the pre970318 cc1 (970404's copies a zero from another register): `memcpy` is libc's (not a static) from 4.0 on, and in 4.3's on `CdSearchFile` sets its directory to the root after the path's first check and `CD_newmedia` starts at the path table before its debug message. BIOS's `CD_debug` and `CD_nopen` named by the executable's module (`lib/psyq/<target>/libcd/iso9660.c`). Its `.data` and CDREAD's are lib_01's first (libcd BIOS's, from its C, ends before them), its `.bss` lib_01's (after BIOS's, before libgpu FONT's; in the boot executable too, and FONT's follows C_011's). `CdSearchFile` compares with the end of its 0x800-byte buffer, which FONT's wrapper named as its own until this was C |
| libcd `C_004` (`data_ready_callback`, without `StGetBackloc`: nothing calls it), `C_011` (`StCdInterrupt`, its statics `mem2mem` and `dma_execute`; `debug_cause`) | | lib_01 | psy-q-decomp `src/cd/c_004.c` (`C_004_NO_BACKLOC`) and `c_011.c` as they are (VERSION 44), C_011 with the pre970318 cc1. C_004's `.text` isn't padded (its padding was after `StGetBackloc`), C_011's is (`MODULE_PAD16`). Their statics without an initializer are `.lcomm`s, after the section's other contents, so the padding Sony's objects give their `.bss` (16 bytes) is `.lcomm`s too (`MODULE_PAD_BSS`, `lib/psyq/pad_bss.s`). C_005's `StFunc1` and `StFunc2` are in its `.bss` (between C_004's and C_011's), not commons: `c_002.h` defines them in assembly (`.lcomm`, made global; cc1 has no section attribute for MIPS). C_011's string was lib_02's `D_8014C8C0` |
| libcd `SYS` (`CdStatus`, `CdMode`, `CdLastPos`, `CdFlush`, `CdSetDebug`, `CdReady`, `CdSyncCallback`, `CdReadyCallback`, `CdControl`, `CdControlF`, `CdControlB`, `CdMix` (game), `CdGetSector`, `CdGetSector2`, `CdDataCallback`, `CdDataSync`, `CdIntToPos`, `CdPosToInt`; `setloc`, `.data`) | lib_00 | lib_00 | psy-q-decomp `src/cd/sys.c` (VERSION 43, 44) as it is but for what the executables lack (`SYS_LINKED_ONLY`: `CdLastCom`, `CdReset`, `CdComstr`, `CdIntstr`, `CdSync`; `SYS_NO_CDMIX` in the boot executable, whose `CdFlush` was misnamed `CdSync`), with the pre970318 cc1. Its `.rdata` (`CdComstr`'s and `CdIntstr`'s `"none"`, which the executables have without them) from `CdComstr` and `CdIntstr` made `static inline` (cc1 leaves them out but for the string), padded to 16 bytes (`MODULE_PAD16`, its skew the functions left out: 0x104 bytes, 0x124 in the boot executable). BIOS's data it uses named (`CD_status`, `CD_mode`, `CD_com`, `CD_pos`, `CD_debug`, `CD_nopen`, `CD_status1`) |
| libcd `BIOS` (`CD_sync`, `CD_ready`, `CD_cw`, `CD_vol` (game), `CD_flush`, `CD_initvol`, `CD_init`, `CD_datasync`, `CD_getsector`, `CD_getsector2`, `CD_set_test_parmnum`; the statics `getintr` and `callback`, the interrupt handler; the command names and attributes, the driver's state: `.rdata`, `.data`, `.bss`) | lib_00 | lib_00 | psy-q-decomp `src/cd/bios.c` (VERSION 43, 44) as it is but for what the executables lack (`BIOS_NO_INITINTR`: `CD_initintr`; `BIOS_NO_CDVOL` in the boot executable), with the pre970318 cc1. The game's is no release's: 4.3's code and data with a version stamp of its own (`BIOS_LIBINFO`, `50 73 04 26 F4 2D 43 10`); the boot executable's has 4.4's (`50 73 04 00 00 00 44`, from the SDK object: psy-q-decomp has none). Its sections are padded as Sony's (`MODULE_PAD16`, skewed by what's left out: 0x4C, 0xD4). `StMode`, a common of Sony's object (PsyQ's `XBSS`), is right after its `.bss`, which cc1 would write after any `SDK_XBSS`: so the C writes the `.bss` out, `Result` and `Alarm` as cc1 would (`.lcomm`, declared `extern`), Sony's 12 bytes of padding, `SDK_XBSS(StMode, 4)`, then a word (ISO9660's `.bss` is 8-byte aligned). It straddled lib_00 and lib_01 (`CD_getsector` on in the game, `callback` in the boot executable): lib_01 starts at ISO9660 now. `CheckCallback` is libetc INTR's (Sony's object exports it; the signatures don't find it) |
| libcd `TOC` (`CdGetToc`, `CdGetToc2`; its strings) | lib_00 | | psy-q-decomp has no file for it: written here from 4.3's object, with the pre970318 cc1. `CdGetToc2`'s debug loop puts each minute in `first` (free by then), which gives `first` the saved register Sony's object has |
| libcd `EVENT` (`CdInit`, its static reset, the default callbacks; `CD_cbread`, `CD_read_dma_mode`) | lib_00 | lib_00 | psy-q-decomp `src/cd/event.c` (its 4.3-on form) with what it used of KERNEL.H declared, the pre970318 cc1. Its `.data` is after CDROM's in the boot executable; in the game `data_800BCF5C` is cut around it |
| libsnd `VS_VAB` (`SsVabClose`) | | lib_09 | psy-q-decomp `src/snd/vs_vab.c` with 4.4's `SsVabClose` written here (a `switch` on the bank's state, 1 or 2, and the transfer flag put back) |
| libsnd `UT_REV` (`SsUtSetReverbType` only) | | lib_08 | psy-q-decomp `src/snd/ut_rev.c` (its 4.1-on form), `SsUtGetReverbType` static (left out), and no padding: it went with the last function |
| libspu `SR_GAKS` (`SpuGetAllKeysStatus` only) | lib_06 | | psy-q-decomp `src/spu/sr_gaks.c`, `SpuRGetAllKeysStatus` static (left out); `SpuGetAllKeysStatus` as 4.3's |
| libgpu `FONT` (`FntPrint`, the only function of the object the executables have; the streams, CLUT and bitmap, `.data`; the digits' string, `.rdata`; FntOpen's and FntLoad's buffers, `.bss`) | lib_02 | lib_02 | psy-q-decomp `src/gpu/font.c` (VERSION 37 on: 4.3's and 4.4's are the same) with `padZeros` a `char`, `sign` an `int` and `va_arg` loading before it steps on; the data global (cc1 drops unused initialized statics); FntOpen's statics at file scope, the `.bss` padded by a last one (as aligns it to 8); cygnus-2.7.2-pre970318's cc1 (970404's reuses a -1 in FntPrint's last loop); `SDK_PAD` (.text 12, .rodata 4). Its `.bss` is the 0x4410 bytes after libcd ISO9660's 0x2400 (game 0x800D8588, boot 0x801C8908, after libcd C_011's there), as both objects' `.bss` sizes and the link order give; `lib/psyq/src/libgpu/font.c` |
| libpad `PADENTRY` (`PadGetState` in the game, `PadInfoMode`, `PadInfoAct`, `PadSetActAlign`, `PadSetMainMode`, `PadSetAct`), `WAITRC2` (`setRC2wait`, `chkRC2wait`; its commons `_waitTime`, `_startTime`), `PDENT2` (`PadGetState`, boot only) | lib_04, lib_05 | lib_04, lib_06 | PADENTRY and WAITRC2 written here from 4.3's objects (psy-q-decomp has no libpad), PADENTRY's padding the release's (`SDK_PAD`, 8 bytes in the game, 12 in the boot executable); PDENT2 (4.7's) from dcb_decomp's `libpad_pdent2.c` as it is; WAITRC2's words are commons, defined where psylink put them (`SDK_XBSS`); `lib/psyq/src/libpad/` |
| libpad `PADMAIN` (`_padSetVsyncParam`, `PadStartCom`, `PadStopCom`, `_padInitSioMode`, `_padSioRW`, `_padSioRW2`, `_padClrIntSio0`, `_padWaitRXready`, three statics; libpad's shared `.data`, the functions' pointers and the communication's state, and `.bss`, the interrupt handler's record) | lib_04 | lib_04 | written here from 4.3's and 4.4's objects (`VERSION`), with dcb_decomp's 4.7 `libpad_pdresres.c`, `libpad_pdresres_2.c` and `libpad_pdmaiini.c` as a guide: the release's but for `PadEnableCom` and `_padChkVsync` (`PADMAIN_LINKED_ONLY`), its `_padStartCom` and `_padStopCom` under the names `PadStartCom`, `PadStopCom` (4.7's PDMAIINI has the same code under them: the executables don't have that object, whose `.data` is another); cygnus-2.7.2-pre970318's cc1 (970404's gives the saved registers in another order); `_padSioRW2`'s baud rate stored in a loop of one turn (the permuter's: the registers come out so); the release's padding (`SDK_PAD`: `.data` 12 bytes, `.text` 12 in the boot executable; `MODULE_PAD_BSS`: `.bss` 8); `lib/psyq/src/libpad/padmain.c` |
| libpad `PADIF` (the exchange's steps, `padIntFunc`: five statics), `PADPORTD` (`PadInitDirect` and seven statics; the ports' records and buffers), `PADSEQD` (`_padInitDirSeq`, `_dirFailAuto` and three statics) | lib_05 | lib_05 | written here from 4.3's and 4.4's objects (`VERSION`), with dcb_decomp's 4.7 `libpad_pdresres_2.c`, `libpad_pddirini.c` and `libpad_pddirres.c` as a guide (4.4's are 4.7's but for a few checks; 4.3's PadInitDirect sets up the ports itself), whole and padded as Sony's (`MODULE_PAD16`), with the pre970318 cc1; the port's answer buffer's pointer not `volatile` there (`LIBPAD_RX`: PADPORTD's loop reaches it through the same pointer as the next field); PADIF's results read through `_padFixResult[chan]` itself (through a pointer of its own its address is loaded after the index); `lib/psyq/src/libpad/` |
| libgpu `SYS` (`ResetGraph`, `SetGraphDebug`, `DrawSyncCallback`, `SetDispMask`, `DrawSync`, `ClearImage`, `LoadImage`, `StoreImage`, `MoveImage`, `ClearOTagR`, `DrawPrim`, `DrawOTag`, `PutDrawEnv`, `SetDrawOffset`, `SetDrawEnv`, `DrawOTag2`, `PutDispEnv` and the rest the executables have, the queue and its statics; `.data`, `.rodata`, `.bss`) | lib_02 | lib_03 | psy-q-decomp `src/gpu/sys.c` (VERSION 40) adapted to 4.3's and 4.4's objects (the old GPU's commands only, `_version`'s three types, ResetGraph's mode 5, ClearOTag(R) through a terminator, PutDispEnv's display mode first and its ranges per width, `SetDrawEnv2`, `SetDrawStp`, the `*Image2` transfers, `DrawOTag2` and their DMA callback; the functions an executable lacks static inline, `NO_<function>`); cygnus-2.7.2-pre970318's cc1 (970404's allocates SetGraphQueue's, DrawOTag's and the transfers' registers otherwise); `ctlbuf`, the `.bss` padding and `_que` as `.lcomm` (cc1 writes them in another order); `SDK_PAD`. PutDispEnv takes jtbp into a local for its three commands (set more than once, so cc1's first scheduling pass doesn't hoist the load and the commands' constants get `$v0`), reads the first one's `disp.x` and jtbp as volatiles (jtbp by its assembler name, `vjtbp`) and scales the width in one expression (so CSE doesn't carry `env->pad0` past it); `lib/psyq/src/libgpu/sys.c` |
| libpad `PADCMD` (`_padSetAct`, `_padSendAtLoadInfo`, `_padRecvAtLoadInfo`, `_padGetActSize`, `_padLoadActInfo`, `_padSetActAlign`, `_padSetMainMode`, `_padCmdParaMode` and its 11 statics; no `_padSetCmd`): whole in both executables | lib_05 | lib_05 | written here from 4.3's and 4.4's objects (`VERSION`; psy-q-decomp has no libpad), with dcb_decomp's 4.7 `libpad_pdresres_2.c` as a guide (4.4's reads each answer twice, as 4.7's); the port's record in `lib/psyq/src/libpad/libpad.h`, its answer buffer's pointer `volatile` (4.3 loads it again after each store); cygnus-2.7.2-pre970318's cc1 (970404's sets a store's 1 from the return value's register), `_padFuncChkEng` called with the port (without an argument its pointer is loaded before the prologue's stores), `_padLoadActInfo`'s aligned buffer through a variable of its own (found by the permuter); 4.3's blocks' receive function returns after its next block through the return after the loop (a `goto` back: a return of its own is cross-jumped the other way and the loop's decrement isn't put in the break's delay slot); the release's padding (`SDK_PAD`); its `.bss` (the block's pointer, padded as the release's: `MODULE_PAD_BSS`) from its C; `lib/psyq/src/libpad/padcmd.c` |
| libspu `SPU` (`_spu_init`, the transfers, the registers; its `.data`, `.rdata` and the common `_spu_RQ`) | lib_06 | lib_06 | psy-q-decomp `src/spu/spu.c` with the `spu_i.c` and `spu_sb.c` it includes, its 4.x form only, without `_spu_Fr_`, `_spu_Fr` and `_spu_FgetRXXa` (`SPU_LINKED_ONLY`), with the pre970318 cc1; the 0x148 bytes they took were in the middle of Sony's object, so its padding is 8 bytes (`MODULE_PAD16_SKEW`) |
| libspu `S_M` (the allocator's state), `ZEROBUF` (`_spu_zerobuf`): data only | lib_06 | | psy-q-decomp `src/spu/s_m.c`, `gnu/zerobuf.c` as they are; their `.data` is between SPU's and S_N2P's, so the chunk has them after SPU; with no code, `tools/psyq_link.py` places them by their data alone |
| libspu `S_N2P` (`_spu_note2pitch` only; its tables) | lib_06 | lib_08 | psy-q-decomp `src/spu/s_n2p.c` (4.3's) without `_spu_pitch2note` (`S_N2P_FIRST_ONLY`), with the pre970318 cc1 |
| libspu `S_SCCV` (game), `S_SCA` (boot) | lib_06 | lib_06 | psy-q-decomp's files as they are (`S_SCA` with the pre970318 cc1) |
| libspu `S_SCMV` (`SpuSetCommonMasterVolume`), `S_SCCM` (`SpuSetCommonCDMix`) | lib_06 | | psy-q-decomp has no file for them: written here from the SDK objects, as its `s_sccv.c` and `s_sca.c` |
| libspu `S_M`, `ZEROBUF`, `S_RMP0` (`_spu_rev_startaddr`): data only | | lib_06 | psy-q-decomp's `s_m.c`, `gnu/zerobuf.c`, `s_rmp.c` (`OBJ_S_RMP0`) as they are: their data is between S_INI's and libsnd SSINIT's |
| libspu `S_RMP0` (`_spu_rev_startaddr`), `S_RMP2` (`_spu_rev_param`): data only | lib_07 (both) | lib_07 (`S_RMP2`) | psy-q-decomp's `s_rmp.c` (`OBJ_S_RMP0`, `OBJ_S_RMP2`) as it is: the game's between libspu's other data and libapi PAD's, the boot executable's S_RMP2 between lib_06's and lib_08's |
| libsnd `SSINIT` (`_SsInit`; `_snd_vmask`, the volumes, the commons) | | lib_06 | psy-q-decomp `src/snd/ssinit.c` with 4.4's stamp; 4.4's `_SsInit` doesn't write the voices' registers (`voice_on`, VERSION 44) |
| libsnd `SSSTART` (`_SsStart`, `SsStart`, `SsStart2`, its two statics; the tick environment) | | lib_06 | psy-q-decomp `src/snd/ssstart.c`, its 4.1-on form but with the statics after `SsStart2` as before 4.1 (VERSION 44) |
| libsnd `VM_F` (`_SsVmFlush`; its commons), `VM_G` (nothing but commons: written here from 4.4's object), `VM_INIT` (`_SsVmInit`; its `.bss`) | | lib_08 | psy-q-decomp's files; 4.4's voice (`struct SpuVoice`) is 0x38 bytes, a field more that `_SsVmInit` clears, with `_svm_vab_not_send_size` (VERSION 44) |
| libsnd `VM_N2P` (`note2pitch2`, `SsPitchFromNote`; the tables) | | lib_08 | psy-q-decomp `src/snd/vm_n2p.c` without `note2pitch` (`VM_N2P_LINKED_ONLY`, the first: `MODULE_PAD16_SKEW` 0x4C) |
| libsnd `VM_ALOC1`, `VM_ALOC2`, `VM_NO1`, `VM_NOWOF`, `VM_NOWON` | | lib_08, lib_09 | psy-q-decomp's files as they are (VERSION 44) |
| libsnd `VS_VTB` (`SsVabTransBody`) | | lib_09 | psy-q-decomp `src/snd/vs_vtb.c` with 4.4's form: the body is written only if `SpuSetTransferStartAddr` took the address |
| libsnd `VM_SEQ` (`_SsVmSetSeqVol`, `_SsVmGetSeqVol`, `_SsVmSeqKeyOff`) | | lib_09 | 4.7's (no `_SsVmGetSeqLVol`, `_SsVmGetSeqRVol`): psy-q-decomp `src/snd/vm_seq.c` with VERSION 47 |
| libsnd `VS_VH` (`_SsVabOpenHeadWithMode`) | | lib_09 | psy-q-decomp `src/snd/vs_vh.c` with 4.4's `_svm_vab_not_send_size` and the size rounded up to 64 bytes, without what comes before it (`VS_VH_LINKED_ONLY`: `MODULE_PAD16_SKEW` 0x70) |
| libsnd `SSSTOP` (`_SsSndStop`) | | lib_07 | psy-q-decomp `src/snd/ssstop.c` without `SsSeqStop` and `SsSepStop` (`SSSTOP_LINKED_ONLY`) |
| libsnd `UT_KEY` (`SsUtKeyOn`), `VS_VH2` (`SsVabOpenHead` and its allocator) | | lib_07, lib_09 | psy-q-decomp has no file for them: written here from 4.4's objects, as its `ut_keyv.c` and `vs_vh.c` (`UT_KEY` whole matches the object; the boot executable's copy without `SsUtKeyOff`, `UT_KEY_LINKED_ONLY`, and no padding, as `UT_REV`'s) |

No open-source decompilation with a licence has the rest of what `make
sdk` doesn't link (the pad layer after libgte and libcard isn't Sony's,
"input" below).
The 16-byte function after
libapi's `A66` is libapi `PAD`'s `ReadInitPadFlag` (libcard's `InitCARD`
calls it; it returns the first word of PAD's `.data`, with PAD's 0x1F801040
and 0x1F801070 after it): C now, the module's only code in the game, all of
its data. The boot executable's 8
bytes after libc2's `PUTS` (and `SETJMP`) were its `__CTOR_LIST__` and
`__DTOR_LIST__` (a constructor and a destructor), split as a function:
they're the `ctors` segment now, as in the game, and the library code ends
before them (`tools/psyq_match.py`).

### input: the developers' pad layer

What the tables above counted as libgte's `PATCHGTE` and libcard's `END`
"and what follows" isn't Sony's: it's the developers' own pad and memory
card layer, which the game's code calls (`InputReleaseAll`, `InputPoll`,
`InputRumble`, ...), linked as a library after libgte and libcard and
before libpad. It starts the pads (`PadInitDirect`, `PadSetAct`) and, in
the game, the memory cards (`InitCARD`, `StartCARD`, `_bu_init`); reads
each port's buffer (`PadBuf`, 34 bytes) and type; scales the analog sticks
(a centre, a dead zone and a divisor per axis and port); hands every
button's press and release to a handler's table of callbacks; and drives
the vibration motors. In the game it's two objects (9 functions after
`PATCHGTE`, 19 after libcard), in the boot executable one (25 functions,
an older version without the memory cards).

The game's copy is C built with **GCC 2.91.66, `-G0`, signed char and
maspsx**, the boot executable's settings: the game's `InputSetMainMode` and `InputPortBuf` come
out as written with it, 2.95.2 and Sony's GNU toolchain are tens of
instructions off. The modules are in `lib/psyq/<target>/input/`, and the
Makefile builds them with `MODULE_GCC` (the compiler, `tools/gcc-<this>`)
and `MODULE_CFLAGS` instead of the GNU toolchain. Two modules are the
exception, with Sony's GNU toolchain: the wrappers of `PadStartCom` and
`PadStopCom` in both executables (`padcom.c`: 2.91.66 and 2.8.1 put
their `addiu $sp` in the `jr`'s delay slot, that `as` before the `jr`).

The boot executable's copy is an older build, with **GCC 2.8.1, `-G0`,
signed char and maspsx** (`INPUT_281` in the Makefile: `MODULE_GCC :=
2.8.1-psx`, the compiler the heap's modules use the cc1 of). Its functions
are the game's C, with the boot executable's symbols, and 2.91.66 gets
most of them wrong in the same few ways: the registers it allocates
(`InputPortBuf` keeps its flag in `$v1`, as if it scheduled after
reload, which changes 2.91.66's local allocation), a field's offset folded
into the symbol (`la t+4; addu i` where the original has `addu t, i; sb
4(...)`), a pointer per field in its loops (`InputSetAnalogScale`), a load moved
above a store to another global (`InputCheckPort`). 2.8.1 gets them as the
game's C has them. Sony's binutils `as` after 2.8.1's cc1 is right but for
`InputAnalogEvents`, where it puts a load's `nop` before a loop's label and the
original (maspsx) after it. A few differ from the game's: the event
functions `InputDigitalEvents` and `InputAnalogEvents` take no test flag (their
callers leave `$a3` as it is), set the event's value before updating the
port's buttons, and read the handler's table into a local first;
`InputStart` has its loop's bound 2 in a variable. The last two,
`InputBothButtons` (both ports' buttons, in `paddig.c`; the game has none)
and `InputInit` (the game's `InputInit`, in `padquit.c`), each
copy a constant from a register that already holds it: 2.91.66 never did,
2.8.1 does as written.

| | Game | Boot |
|---|---|---|
| Matching | 28 of 28: `pad.c` (9), `padact.c` (3), `padana.c` (2), `padrel.c` (2), `padsel.c` (4), `padpoll.c`, `padtypes.c` (2), `padvib.c` (3), `padcom.c` (2) | 25 of 25: `padinfo.c`, `padmode.c`, `padinit.c`, `padstop.c` (2), `padport.c` (3), `paddig.c` (2), `padact.c` (3), `padana.c`, `padquit.c` (2), `paddev.c`, `padrel.c`, `padaev.c`, `padarel.c`, `padmask.c`, `padsel.c`, `padpoll.c`, `padcom.c` (2) |
| Left | none | none |

How they matched: [docs/matching/issue-97-psyq-input.md](matching/issue-97-psyq-input.md).

Splat finds the library functions' boundaries itself; `symbol_addrs.txt`
gives sizes only for one-function objects (the BIOS call stubs, which
splat can mistake for data). `lib/psyq/include/psyq.h` declares what the
executables' own code calls.
