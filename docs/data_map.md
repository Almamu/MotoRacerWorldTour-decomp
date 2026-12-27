# langimg's data map

Where langimg's initialized data comes from, and how much of it the C owns.
The goal is a build that doesn't need splat's disassembled data
(`asm/langimg/data/*.s`): every byte of `.data` emitted by the object that
owned it in the original link. docs/decomp.md ("Data") has the mechanics of
a chunk owning its `.data`; this file is the map and the state.

## Tools

After a `make`:

```sh
tools/data_map.py labels                 # every label: address, size, kind, referrers
tools/data_map.py runs --start 0x800C46F0   # the per-file data grouped by owning chunk
tools/data_map.py uses 800C9500 800C9B6C    # labels in a range, and how often each source names them
```

A label's referrers are the objects whose code refers to it; a label only
reached through other data (a string in a pointer table) gets the referrers
of the table, marked `*` (`@LABEL` when nothing's code reaches the table).
`runs` flags `OUT OF ORDER` where the data doesn't follow the chunks' link
order: interleaved files, or a global defined in one file and used by
another. `uses` counts names in the sources: 2 or more in one chunk for a
string stored once is a string read twice (see "Strings" below).

Converting:

```sh
tools/data_own.py dump 800C8388 800C8454        # a first draft of the C for a range
tools/data_own.py literals src/langimg/chunk_70.cpp D_800C94D0 ...   # symbols -> literals
tools/data_own.py segment chunk_70 800C94D0 800C9BF8   # the yaml segment and the flags
```

`segment` writes the `[offset, .data, chunk]` entry into config/langimg.yaml
(cutting the disassembled block around it, or growing the chunk's segment)
and adds `-fwritable-strings` and `--sdata-as-data` to the chunk's flags.
`make` then re-runs splat and must print OK for both. When it doesn't, the
link map's `chunk_X.o(.data)` size against the range says whether the data
is too long or short; `tools/diff_func.py` shows a function the definitions
changed.

## Layout

- **0x800B8734-0x800BCF5C**: 16 bytes still disassembled, then lib/cdaudio's
  chunk_01b (0x800B8744) and, from 0x800B8788, globals of many chunks in no
  chunk order (gRumblePatterns, gDrawBuffer, gAcosTable, gTanTable,
  gGameStatePtr, the card names, SJIS tables, gCaseFold, gCrcTable...): one
  object of its own, src/langimg/globals.c (#1221).
- **0x800BCF5C-0x800C46F0**: the PsyQ libraries' `.data` (lib_00 to lib_07 in
  order), with libgte's 16 KB table at 0x800BF3A0 (read by many game chunks).
- **0x800C46F0 ($gp)-0x800C9F48**: the game's per-file data, in link order:
  each file's strings, small and large initialized globals and vtables in one
  section (hence maspsx_plus's `--sdata-as-data`). The order follows the
  chunks broadly, but the original files don't follow the chunks:
  - chunk_00/00b interleave (the sound engine); 02a/02b/02d/03 interleave;
    chunk_09's vtable sits after chunk_14's data;
  - chunk_23 was two files: the scene's script bindings and CModule up to
    `func_8003FF68` (its strings, then `_vt.7CModule`, the end of the file:
    chunk_23 now), and from `func_8003FF70` the game menu's module, one file
    with the old chunk_24 and chunk_25: their strings in one run
    (0x800C4F70-0x800C53E8; the three read each other's: `D_800C4FE0`,
    `D_800C5010`, `D_800C501C`, ...), then the vtables of CModuleGameMenu, a
    zero table `D_800C54B8` and CModuleKeep's vtable (0x800C53E8-0x800C56B0),
    what GCC writes at the end of a file. They are one source now, chunk_24
    (0x8003FF70-0x800452BC; chunk_25 is gone). The three had declared the
    entry functions (`func_800401FC`, `func_80040178`, `Mr3Text`, ...) with
    their own structs; one `MenuEntry` (NamedEntry/Entry24/Entry25 were the
    same layout), `ScenePage` for `Holder`, and the definitions' `int`
    arguments typed (`func_800401FC(o, d, e, fmt, ...)`) changed no
    instruction. The flags: chunk_23's tail took chunk_24/25's
    `-fmove-all-movables` with no change;
  - chunk_28/29: the vtables at 0x800C6488-0x800C6518 (classes of chunk_28's
    and chunk_29's) end one file; chunk_27's data is interleaved before;
  - 26/27 interleave (26's strings, 27's words, 26, 27's strings, 26's vtable,
    27, 26); so do 28/29/37;
  - 38/39/40 were one file: the colours at 0x800C6AE0 start it, then
    chunk_38's tables, chunk_39's, chunk_27's `D_800C71BC`, chunk_38's second
    tables (of chunk_39's functions), chunk_39's tricks, the trick names,
    chunk_40's tables, then from 0x800C75F4 bytes of chunk_17's, 39's and
    18's, a string of 39's and 40's tables again: a run neither 38/39 nor
    39/40 can be cut in. One source now, chunk_38 (0x8005D15C-0x80063428;
    chunk_39 and chunk_40 are gone, and 38 and 40 match with 39's
    `-fmove-all-movables`), owning 0x800C6AE0-0x800C75F4 so far. Its file
    goes on: 0x800C75F4-0x800C7684 is its too (globals chunk_17, chunk_18
    and chunk_41 read; still disassembled), and CHudSprite's, CHudText's and
    CHudItem's vtables at 0x800C769C-0x800C7764 (chunk_44's classes) look
    like its end, so chunk_41 to chunk_44 may be the same file. The merge
    had one snag: chunk_38 read `D_800CB410` with lui, chunk_39 with $gp
    (its `--small-externs`), one symbol and one file. ASPSX reached a symbol
    with lui until it knew its size, so it must have learned this one's
    between the two parts (a definition there, `.comm` or `.lcomm`?).
    maspsx's list is per file, so chunk_38's read goes through a second
    name, `D_800CB410_lui` (a `.set` in a top-level asm);
  - 46/47 were one file (below): one source now, chunk_46 (0x8006D388-0x8007142C;
    chunk_47 is gone), its data 0x800C7F90-0x800C8454 one segment;
  - the trick names (0x800C72F0-0x800C751C, read by chunk_57's
    `func_80083D40`) are chunk_38's file's (above), defined there;
  - the language names (an unreferenced table at 0x800C8C10-0x800C8C60, after
    `D_800C8C0C`, the texts) are chunk_58's file's (its `func_80086A38`
    reads the texts);
  - chunk_65/66 were one file: the colours at 0x800C8D44 start it, then
    `gRndSplitLength` (read by chunk_66 and chunk_28, not by chunk_65), chunk_65's
    subdivision tables and chunk_66's `gKernTables`, `gScreen` and `gVrm`; their
    `.rodata` is adjacent too (0x800B78FC, 0x800B7940). One source now, chunk_65
    (0x80093150-0x80097128; chunk_66 is gone, and matches with chunk_65's
    `-fmove-all-movables`), its data 0x800C8D44-0x800C8D98. The two declared
    `gSinCosTable` differently (shorts in pairs; chunk_66 reads a pair as one
    word: `gSinCosTableW`, an asm alias) and passed `WorldSetAnchor` and
    `RndFaceIsFront` their own structs (casts at chunk_65's calls now);
  - shared small globals (gModels, gScreen, gKernTables, ...) sit in the file
    that defines them, not in their users';
  - 0x800C9D3C-0x800C9F38, after chunk_71's and chunk_72's data: words and
    tables used by chunks 05, 26, 27, 28, 29, 31, 34, 36, 37, 66 and 71/72,
    and two string tables nothing's code reads (the game modes'
    `D_800C9DE8`). Which objects these are is open: chunk_71's and chunk_72's
    tails are a different, rodata-strings file (below).
- `.bss` (0x800C9F48-) isn't mapped yet.

## Findings

- **-fwritable-strings**: every game chunk's strings are in the per-file data
  except the memory card code's: chunk_72c, chunk_73, and the tails of
  chunk_71 (`"\\MR3.DAT;1"`) and chunk_72 (strings in `.rodata`). So the flag
  is per chunk (the chunk's `_CFLAGS` replace the target's anyway); a global
  flag would need those four excluded and chunk_71/72 split.
- **Short literals and variables** (8 bytes or less) go to `.sdata` with
  `-G8`; the original has them in `.data` in order: `--sdata-as-data`
  (literals keep `lui`/`addiu`; named variables stay `$gp`-eligible).
- **Initialized globals** are emitted where they're defined, in order with the
  literals of the functions around them.
- **Strings.** Identical literals aren't merged under `-fwritable-strings`,
  not even in one initializer (checked with cc1plus 2.91.66: `{"aaa", 1},
  {"aaa", 3}` gives two copies). So a string the data has once but that's read
  twice is one object:
  - read twice by code: a named global (chunk_22's gPageListName, chunk_69's
    `D_800C92CC`), a block-scope `static char`, or an inline function's
    literal (shared by all its inlined copies: chunk_69's `Time69`). Where
    the reads are interleaved with other literals, all of that run's strings
    are named, defined in order before the function (chunk_21's `""` and
    `"NULL"` in SceneFrame, chunk_29's record formats). A string another
    chunk reads is a named global of the file whose data holds it (chunk_34's
    three that chunk_36c reads). Keep the `extern char x[];` declaration
    before the definition: GCC then doesn't take a short one for small data
    (`$gp`), as the original didn't;
  - in a table twice, or in two tables: the strings are named arrays defined
    before the table (`char D_800C9564[] = "STANDOPEN";`), all of that
    table's, since a named array is emitted at its definition and a literal
    when the table is: chunk_70's `gMenuHooks` and `gMenuActions`, chunk_45c's
    sound names, banks and bike sets. A table with no shared string takes
    literals (chunk_70's `gMenuCallbacks`, chunk_46's `gSfxVolumeGroups`).
- **Vtables are written at the end of the file** (GCC 2 emits them in
  `finish_file`), after all of the file's other data. As data they're plain
  tables in C: `{0, 0, 0}` then `{0, 0, fn}` per entry (chunk_60's
  `gOtBufferBaseVtable`, chunk_46's bike sounds'). This is how 46/47 shows
  as one file: chunk_46's tables, chunk_47's variables, then the vtables of
  the bike sound classes, whose functions are all chunk_46's. The two are one
  source now (chunk_46): chunk_46 had no flags of its own and matches with
  chunk_47's `-fmove-all-movables -fwritable-strings` (it has no literals);
  the bike's structs the two declared (Ride46/Bike46, Mdl47/Bk47) are one
  layout, and `gSinCosTable` one declaration.
- **An unlabelled string is a string.** splat puts a string nothing reads
  under the label before it (`D_800C53D4: .asciz "f_oval%d (1)"`, `.asciz ""`
  at 0x800C53E4): in C it's an array of its own, not part of the first
  (`"a" ""` is one string, 4 bytes short). `data_own.py dump` prints it
  apart.
- **A table defined in the chunk but declared small.** Once defined, a table
  of 8 bytes or less is small data to GCC and its address loads change; one
  over 8 bytes that the code read through a small `asm` alias isn't. Define
  it under another name with the symbol as its asm name, and keep the
  declaration the code had: `SceneHook gOptionHooks_def[] asm("gOptionHooks")
  = {...};` after `extern SceneHook gOptionHooks[];` (chunk_70), the same for
  a global declared as a scalar but defined as an array (chunk_45c's
  `gSfxVolumes`, chunk_46's (was chunk_47's) `D_800C838C`, chunk_56's `D_800C8AC4_la`,
  chunk_35's tables).
- **Words splat named as symbols.** splat writes a small number some code
  loads as an address as a symbol (`.word D_13`, in gSfxRaceNames): it's a
  number. `data_own.py dump` prints it as one.

## Converted (own .data segment)

| PR | Chunks |
| --- | --- |
| #1207 | chunk_27 |
| #1218 | lib/sound chunk_01, chunk_04, 11, 14, 19, 22, 22b, 33, 37, 39, 45c (literals), 56 (and its table), 57 (literals), 59, 68 |
| #1220 | chunk_26 (5 strings), 29 (2), 31 (2), 35 (2 strings, 2 tables), 69 (10), 70 (15), 74 (1) |
| #1221 | globals.c and lib/cdaudio's chunk_01b (0x800B8744-0x800BCF5C) |
| #1224 | chunk_00, 02, 02d, 06, 46, 48, 53, 55, 58 (0x800C8B58 tables), 65, 67 (tables and initialized globals) |
| #1223 | chunk_70 (the menu bindings: 0x800C94D0-0x800C9BF8), chunk_45c (sound names, banks, reverbs and its globals: 0x800C7764-0x800C7F90), chunk_60 (packet globals, vtables, settings: 0x800C8C6C-0x800C8D34), chunk_47 (0x800C8388-0x800C8454) |
| #1227 | chunk_21 (0x800C4D88-0x800C4E14), chunk_23 (0x800C4E54-0x800C4F70, with CModule's vtable), chunk_29 (its record formats, to 0x800C6488), chunk_34 (0x800C6818-0x800C68AC) |
| #1229 | chunk_24, the game menu's file (0x800C4F70-0x800C56B0: 22 strings read once as literals, the rest named, both vtables and `D_800C54B8`) |
| #1231 | chunk_65 with the old chunk_66 (0x800C8D44-0x800C8D98: the colours and `gRndSplitLength` too) |
| this PR | chunk_38 with the old chunk_39 and chunk_40 (0x800C6AE0-0x800C75F4: chunk_27's `D_800C71BC`, the picks' and tricks' tables, the trick names and their table) |

## Left in the per-file data

- Strings: chunk_36c's (0x800C690C-0x800C6AB0; several
  read more than once, and chunk_36/36b declare them too).
- String tables: the
  tail region's (chunk_05, chunk_28), chunk_58's language names.
- Tables and initialized globals: chunk_00b (sound), 37 (0x800C6518-0x800C66D8),
  chunk_38's file's tail (0x800C75F4-0x800C7684), 44, 51, many small shared words (gRace etc.).
- Vtables: as tables in C (above), with the rest of their file's data.
- chunk_71/72: their rodata-string tails must be split (or the strings given
  a `.rodata` section) first.
- The PsyQ libraries' data (0x800BCF5C-0x800C46F0) and `.bss`: not started.

## The .data/.sdata boundary for a link with ld's default script

langimg's `_gp` needs `.data` to end at 0x800BC700, everything from 0x800BC700
to 0x800C9F48 in `.sdata` (and the `$gp`-reached `.bss` in `.sbss`):

- `.data` side (0x800B8734-0x800BC700): the start of the globals: D_800B8734,
  gRumblePatterns, gDrawBuffer .. gCdReading, gAcosTable, and most of
  gTanTable (0x800BA884-0x800BC884; the boundary falls inside it).
- `.sdata` side: the rest of the globals (gTanTable's tail, gGameStatePtr
  0x800BC884 .. 0x800BCF5C), the PsyQ libraries' data (0x800BCF5C-0x800C46F0)
  and all of the per-file data, so every chunk segment so far (all at
  0x800C48E0 or later). For those the natural end state is the inverse of
  today's `--sdata-as-data`: GCC's `.data` written as `.sdata` too (one
  section per object either way, so only the section's name changes).
