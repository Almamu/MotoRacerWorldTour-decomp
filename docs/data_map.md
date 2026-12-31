# langimg's data map

Where langimg's initialized data comes from. All of it is C (or the
hand-written assembly of the modules that are assembly): every byte of
`.data`, `.sdata`, `.sbss` and `.bss` is emitted by the object that owned it
in the original link, and nothing is disassembled. The addresses below are
the build's (build/langimg.sym, build/langimg.map), which are the
original's: the build is byte-identical. docs/decomp.md ("Data") has the mechanics of
a chunk owning its `.data`; this file is the map and the state.

## Tools

After a `make`:

```sh
tools/data_map.py labels                 # every label: address, size, referrers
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

The data was converted from splat's disassembly chunk by chunk (the
"Converted" table below); every game object has `-fwritable-strings` where
its literals are data, and maspsx's `--data-as-sdata` puts its data in
`.sdata`. When a change to some data doesn't match, the link map's
`<file>.o(.data)` size against the range says whether the data is too long
or short; `tools/diff_func.py` shows a function the definitions changed.

## Layout

- **0x800B8734-0x800BCF5C**: the CD audio's chunk_01b (its first 16 bytes
  four words nothing reads, `D_800B8734` to `D_800B8740`) and, from 0x800B8788, the `.data` of the game's
  `-G0` files in link order (".bss", below): the rumble's patterns
  (chunk_44b), the display's frame (chunk_52), `Cd::s_reading`, the math
  tables and `gGameStatePtr` (the game state's file, chunk_71b), the memory
  card's (chunk_73), the timer's file's (`Timer::s_clockMs`: chunk_74b) and what
  follows it (`gCaseFold`, the CRC table, ...: chunk_74c). It was one object, globals.c (#1221), until
  the files were cut out of the chunks.
- **0x800BCF5C-0x800C46F0**: the PsyQ libraries' `.data` (lib_00 to lib_07 in
  order), with libgte's 16 KB table at 0x800BF3A0 (read by many game chunks);
  libcd EVENT's (0x800BCF80-0x800BCF90, lib_00), libcd ISO9660's, CDREAD's and
  libpress's (0x800BD330-0x800BD4D0, lib_01), libetc's (0x800BD4D0-0x800BE660,
  lib_02: VSync's registers and counts, the interrupt handler's environment and
  stack, the callbacks, the video mode) libgpu FONT's
  (0x800BE660-0x800BF1F0, lib_02) and SYS's (0x800BF1F0-0x800BF390, lib_02) and libgte's (0x800BF390-0x800C3BB0, lib_03:
  MSC00's saved return address, CSTBL's sines and cosines, RATAN's arctangents)
  from their C (`lib/psyq/src/libcd/`, `lib/psyq/src/libpress/libpress.c`,
  `lib/psyq/src/libetc/`, `lib/psyq/src/libgpu/font.c`, `sys.c`, `lib/psyq/src/libgte/`), libcd SYS's (0x800BCF90-0x800BD010, lib_00) from `lib/psyq/src/libcd/sys.c`, BIOS's (0x800BD010-0x800BD330, lib_00) from `lib/psyq/src/libcd/bios.c`, SNMAIN's (0x800BCF5C-0x800BCF80, lib_00) from
  `lib/psyq/src/libsn/snmain.s`; the other modules' data from theirs too
  (`lib/psyq/src/`, docs/libraries.md, "Modules in C").
- **0x800C46F0 ($gp)-0x800C9F48**: the game's per-file data, in link order:
  each file's strings, small and large initialized globals and vtables in one
  section, `.sdata` (hence maspsx_plus's `--data-as-sdata`). The order follows the
  chunks broadly, but the original files don't follow the chunks:
  - the old chunk_00/00b interleave (the sound engine, chunk_00 now); 02a/02b/02d/03 interleave:
    their data (chunk_02d's now, 0x800C493C-0x800C4988) ends with the vtables
    of chunk_03's CobjetInterface, CobjetCameraMotion and CobjetLightMotion
    (destructors after its static initializer) and chunk_02a's Cobjet, so that file
    ends inside chunk_03, with `MatRotationSV` (its deferred inline, called
    from the old chunk_02b): chunk_03's head is chunk_02d's now. `gBlinkTime`,
    after the vtables, is the next file's: chunk_03's text code from
    `CobjetText::Align` on reads it (with $gp), and defines it;
  - chunk_09's vtable (CobjetMotoHumain's, its constructor and destructor
    chunk_09's) sits after chunk_14's data, a word nothing reads before it:
    09 to 14 look like one file; chunk_14 defines both;
  - chunk_23 was two files: the scene's script bindings and CModule up to
    `CModule::Draw` (its strings, then `_vt.7CModule`, the end of the file:
    chunk_23 now), and from `CModuleGameMenu::OptionKey` the game menu's module, one file
    with the old chunk_24 and chunk_25: their strings in one run
    (0x800C4F70-0x800C53E8; the three share literals: "EndMenu",
    "f_%d (1)", "f_name%d (1)", ...), then the vtables of CModuleGameMenu, a
    zero table `gGameMenuPadHandlers` and CModuleKeep's vtable (0x800C53E8-0x800C56B0),
    what GCC writes at the end of a file. They are one source now, chunk_24
    (0x8003FF70-0x800452BC; chunk_25 is gone). The three had declared the
    entry functions (`CModuleGameMenu::SetText`, `CModuleGameMenu::SetTextNamed`, `CModuleMr3::Text`, ...) with
    their own structs; one `MenuEntry` (NamedEntry/Entry24/Entry25 were the
    same layout), `ScenePage` for `Holder`, and the definitions' `int`
    arguments typed (`CModuleGameMenu::SetText(o, d, e, fmt, ...)`) changed no
    instruction. The flags: chunk_23's tail took chunk_24/25's
    `-fmove-all-movables` with no change;
  - CModuleMenu's file (chunk_26's tail and chunk_27's head, one source now:
    chunk_27; docs/source_files.md): chunk_27's tables (0x800C56B0) come before
    chunk_26's strings, then chunk_27's `gMenuStopBuffer`, chunk_26's scene names and
    tables, chunk_27's strings and tables, then what GCC writes at the end of a
    file: CModuleMenu's vtable. The two small vtables after it, and
    CModuleMenu::CModuleMenu's zero table and two bytes (0x800C5CD8-0x800C5E0C, `gForcePlayerCrash`
    racestep.cpp's), begin modulemr3.cpp's data. The module runner before it (chunk_26 now) has no data;
  - three words after that (0x800C5E0C: a word the old chunk_28 reads,
    `SkidMarks::s_instance`, `gRace`), before the colours at 0x800C5E18: CModuleMr3's
    file (chunk_27a now) defines them, its first data;
  - two files from the colours (docs/source_files.md): CModuleMr3's
    (chunk_27a: the old chunk_27a, 27b and chunk_28's head, to its static
    initializer and finalizer, GCC's), whose data is the colours, `gBikeSuffix` and
    CModuleMr3's vtable, its end (0x800C5E18-0x800C5F28); then chunk_28's tail and
    chunk_29's head (chunk_29 now): the scene's files, the class table's
    names, the screens' layouts, chunk_29's data (0x800C6444), then the vtables
    at 0x800C6488-0x800C6518, of chunk_28's tail's classes and chunk_29's;
  - 0x800C6518-0x800C66EC, between that file and chunk_31's: tables of seven
    words chunk_37 reads and `"NOTHING TO TRACK"`, which chunk_29's tail reads:
    the data of chunk_29's tail and chunk_30, one file (chunk_30 now);
  - chunk_31's data (0x800C66EC-0x800C675C) ends before the colours at
    0x800C675C, which start chunk_32's file (`gCheatBitsCounter`); chunk_33's data
    follows (both read theirs with $gp), but they are two files: their jump
    tables are on two 8-byte grids (docs/source_files.md). chunk_32 defines
    the colours and its word;
  - 38/39/40 were one file: the colours at 0x800C6AE0 start it, then
    chunk_38's tables, chunk_39's, chunk_27's `gMr3PadHandlers`, chunk_38's second
    tables (of chunk_39's functions), chunk_39's tricks, the trick names,
    chunk_40's tables, then from 0x800C75F4 bytes of chunk_17's, 39's and
    18's, a string of 39's and 40's tables again: a run neither 38/39 nor
    39/40 can be cut in. One source now, chunk_38 (0x8005D15C-0x80062E40;
    chunk_39 and chunk_40 are gone, and 38 and 40 match with 39's
    `-fmove-all-movables`; its head, to GCC's static initializer (`_GLOBAL_.I.StartIdle__10CModuleMr3`), is the file
    before's), owning 0x800C6AE0-0x800C7644. Its tail
    (0x800C75F4) is the tricks' start poses (`gCrashFallTrack[8]`; chunk_17
    reads them too, and chunk_38 reads bytes 2 and 3 with $gp), chunk_18's crash shapes (`gFallRows[6][2][5]`,
    two 5-byte halves per kind of fall) and `"%s: %d PTS"`. The
    file ends there (its code with its static initializer, GCC's):
    the three tables of speeds and a vtable after it (0x800C7644-0x800C7684)
    are the next file's, chunk_41 (a bike model's base class, from
    `MotoBase::MotoBase`: only its `MotoBase::RevsFromSpeed` reads the tables), the next
    vtable (0x800C7684) chunk_42's (the derived class: chunk_41's tail to
    chunk_44's head), then the HUD's three, which its file defines (`hud.cpp`)
    (docs/source_files.md: deferred inlines end those files). The merge
    had one snag: chunk_38 read `gReplayIntroSkipFlag` with lui, chunk_39 with $gp
    (its `--small-externs`), one symbol and one file. ASPSX reached a symbol
    with lui until it knew its size, so it must have learned this one's
    between the two parts (a definition there, `.comm` or `.lcomm`?).
    maspsx's list is per file, so chunk_38's read goes through a second
    name, `D_800CB410_lui` (a `.set` in a top-level asm);
  - the old chunk_46/47 (below) were three files: the scene's sounds
    (0x8006D388-0x8006E054, which read `SceneSounds::s_player` at 0x800C7F90, the
    word before the colours) end chunk_45c's file; the bike sounds
    (0x8006E054-0x8006FC70, to its static initializer) are chunk_46, their data
    0x800C7F94-0x800C8450 (the colours to their vtables); the replay paths
    after the static initializer are chunk_46b, with `gReplayPathSpare`, a word
    nothing reads after the vtables;
  - the trick names (0x800C72F0-0x800C751C, read by chunk_57's
    `TrickMsg::Show`) are chunk_38's file's (above), defined there;
  - the language names (an unreferenced table at 0x800C8C10-0x800C8C60, after
    `gTexts`, the texts) are chunk_58's file's (the first data after
    the dashboard's file's, which its static initializer ends; that file
    holds the old chunk_59 and chunk_60's head too, and the ordering tables'
    vtables end its data at 0x800C8D0C, where the next file's colours
    start), defined there (Latin-1: `"Fran\347ais"`);
  - chunk_36c's strings (0x800C690C-0x800C6AB8), chunk_36 and chunk_36b
    declaring the first twelve as well (36/36b/36c one file?), end with
    `"n_motoX"`, which chunk_37 reads: then the colours at 0x800C6AB8 start
    chunk_37b's file ("BonusTrack", `"n_curmotoX"`). chunk_36c defines its
    strings (named, declared first, so not small data) and the bike name;
  - chunk_65/66 were one file: the colours at 0x800C8D44 start it, then
    `gRndSplitLength` (read by chunk_66 and chunk_28, not by chunk_65), chunk_65's
    subdivision tables and chunk_66's `KernTables::s_instance`, `gScreen` and `gVrm`; their
    `.rodata` is adjacent too (0x800B78FC, 0x800B7940). One source now, chunk_65
    (0x80093150-0x80097128; chunk_66 is gone, and matches with chunk_65's
    `-fmove-all-movables`), its data 0x800C8D44-0x800C8D98. The two declared
    `rcossin_tbl` differently (shorts in pairs; chunk_66 reads a pair as one
    word: `gSinCosTableW`, an asm alias) and passed `World::SetAnchor` and
    `RenderState::FaceIsFront` their own structs (casts at chunk_65's calls now);
  - shared small globals (gModels, gScreen, KernTables::s_instance, ...) sit in the file
    that defines them, not in their users';
  - `gSignImages` and `gWrongWaySigns` (0x800C8A70-0x800C8A7C), which only
    chunk_36 reads, with `lui` as a declaration of unknown size, sit between
    chunk_55's and chunk_56's data, among words chunk_57 and chunk_58 read:
    another file's, not chunk_36's (whose code comes before chunk_37's, and
    its data would too). From 0x800C89F4 the race panel's words (chunk_56
    reads `RacePanel::s_instance` and `HudUnits::s_instance` with $gp), chunk_57's colours, these
    two and chunk_58's `gDashboardDef` come before chunk_56's strings, and
    chunk_57's and chunk_58's data follow chunk_56's. They aren't one file:
    the jump tables in `.rodata` show chunk_56 and chunk_57 apart
    (docs/source_files.md), so the run is chunk_56's file's globals, which
    the dashboard's file (chunk_57, with chunk_58's head) reads. chunk_56
    defines the run, at the top of its source;
  - the animations' data (0x800C873C: `gCobjetAnims`, `gCobjetAnimated`,
    then the vtables of CanimBase, CanimMoveCamera, CanimMove, CanimSide and
    CanimVertex) ends the animations' file, the old chunk_49b, chunk_50 and
    the start of chunk_51 (CanimVertex's code), one source now, canim.cpp.
    The display table's code after it (chunk_51 now) is another file, whose
    data (0x800C885C) ends with `_vt.11DisplayBase`; the display's own
    vtable, `_vt.7Display`, is `.rodata` (0x800B77E0), defined by the
    display's file (chunk_52, with chunk_51's old tail);
  - the old chunk_70's `gMenuBindings` and `gOptionBindings` (read with $gp
    there) sit among chunk_69's tables, strings and cheats
    (0x800C9330-0x800C94D0): chunk_69 and chunk_70's head, to
    `MenuDataStaticInit`, are one file, chunk_69 now (docs/source_files.md);
  - 0x800C8DBC-0x800C8DD0, after chunk_67's data: a seed (chunk_36c,
    chunk_38), a word of chunk_71's, LIBSN's `_ramsize` (2 MB) and
    `_stacksize` (4 KB) (`_ramsize`, `_stacksize`: the startup and the
    heap read them; chunk_28 prints the free memory) and a word of chunk_27's
    and chunk_70's. They're `main`'s file's (chunk_68b, the old chunk_68's
    tail: `_ramsize` and `_stacksize` are a program's main file's), which
    defines them before its layouts;
  - 0x800C9CD8-0x800C9F38, after chunk_70b's data (whose card words and
    messages run to 0x800C9CD8): chunk_71's two files' data, the sound
    preview's (to 0x800C9D3C) then the game state's (words chunk_05, 26,
    27, 71, 72 read, the game modes' table and the tracks' short names'
    table, the game state's words in gamestate.h, the data file's name
    `Database::s_fileName`, which only chunk_71 reads, with $gp), then chunk_72's
    loading screen (`Loading::s_spinnerSize`, `Loading::s_defaultPicture`, ...). chunk_71 and
    chunk_72 define them, as named arrays: their strings are in `.rodata`,
    no `-fwritable-strings` (below). The game modes' table is `{id, name}`
    pairs from 0x800C9DFC (the `""` splat shows is mode 0's id);
- `.sbss` and `.bss` (0x800C9F48-0x800DE7B0): below.

## Findings

- **-fwritable-strings**: every game chunk's strings are in the per-file data
  except the memory card code's: chunk_72c, chunk_73, and the tails of
  chunk_71 (`"\\MR3.DAT;1"`) and chunk_72 (strings in `.rodata`). So the flag
  is per chunk (the chunk's `_CFLAGS` replace the target's anyway); a global
  flag would need those four excluded and chunk_71/72 split.
- **Short literals and variables** (8 bytes or less) go to `.sdata` with
  `-G8`; the original has them among the rest in order: `--data-as-sdata`
  (literals keep `lui`/`addiu`; named variables stay `$gp`-eligible).
- **Initialized globals** are emitted where they're defined, in order with the
  literals of the functions around them.
- **Strings.** Identical literals aren't merged under `-fwritable-strings`,
  not even in one initializer (checked with cc1plus 2.91.66: `{"aaa", 1},
  {"aaa", 3}` gives two copies). So a string the data has once but that's read
  twice is one object:
  - read twice by code: a named global (chunk_22's gPageListName, chunk_69's
    `gMenuBdVitesseName`), a block-scope `static char`, or an inline function's
    literal (shared by all its inlined copies: chunk_69's `Time69`). Where
    the reads are interleaved with other literals, all of that run's strings
    are named, defined in order before the function (chunk_21's `""` and
    `"NULL"` in Scene::Frame, chunk_29's record formats). A string another
    chunk reads is a named global of the file whose data holds it (chunk_34's
    three that chunk_36c reads). Keep the `extern char x[];` declaration
    before the definition: GCC then doesn't take a short one for small data
    (`$gp`), as the original didn't;
  - in a table twice, or in two tables: the strings are named arrays defined
    before the table (`char gMenuStandOpenName[] = "STANDOPEN";`), all of that
    table's, since a named array is emitted at its definition and a literal
    when the table is: chunk_70's `gMenuHooks` and `gMenuActions`, chunk_45c's
    sound names, banks and bike sets. A table with no shared string takes
    literals (chunk_70's `gMenuCallbacks`, chunk_46's `Sfx::s_volumeGroups`).
- **Vtables are written at the end of the file** (GCC 2 emits them in
  `finish_file`), after all of the file's other data. As data they're plain
  tables in C: `{0, 0, 0}` then `{0, 0, fn}` per entry (chunk_58's
  `_vt.12OtBufferBase`, chunk_46's bike sounds'). This is how the bike sounds show
  as one file: chunk_46's tables, chunk_47's variables, then the vtables of
  the bike sound classes, whose functions are all chunk_46's. The two are one
  source now (chunk_46): chunk_46 had no flags of its own and matches with
  chunk_47's `-fmove-all-movables -fwritable-strings` (it has no literals);
  the bike's structs the two declared (Ride46/Bike46, Mdl47/Bk47) are one
  layout, and `rcossin_tbl` one declaration.
- **An unlabelled string is a string.** The disassembly had a string
  nothing reads under the label before it (`gGameMenuOvalItemFormat: .asciz "f_oval%d (1)"`, `.asciz ""`
  at 0x800C53E4): in C it's an array of its own, not part of the first
  (`"a" ""` is one string, 4 bytes short).
- **A table defined in the chunk but declared small.** Once defined, a table
  of 8 bytes or less is small data to GCC and its address loads change; one
  over 8 bytes that the code read through a small `asm` alias isn't. Define
  it under another name with the symbol as its asm name, and keep the
  declaration the code had: `SceneHook gOptionHooks_def[] asm("gOptionHooks")
  = {...};` after `extern SceneHook gOptionHooks[];` (chunk_70), the same for
  a global declared as a scalar but defined as an array (chunk_45c's
  `Sfx::s_volumes`, chunk_46's (was chunk_47's) `Sfx::s_twoPlayerPans`,
  chunk_35's tables).
- **Words the disassembly named as symbols.** A small number some code
  loads as an address was a symbol there (`.word D_13`, in Sfx::s_raceNames):
  it's a number.

## Converted (own .data segment)

| PR | Chunks |
| --- | --- |
| #1207 | chunk_27 |
| #1218 | the sound engine's chunk_01, chunk_04, 11, 14, 19, 22, 22b, 33, 37, 39, 45c (literals), 56 (and its table), 57 (literals), 59, 68 |
| #1220 | chunk_26 (5 strings), 29 (2), 31 (2), 35 (2 strings, 2 tables), 69 (10), 70 (15), 74 (1) |
| #1221 | globals.c and the CD audio's chunk_01b (0x800B8744-0x800BCF5C) |
| #1248 | globals.c split by file: chunk_44b, 52, 71b, 73, 74b (0x800B8788-0x800BCF5C) |
| #1224 | chunk_00, 02, 02d, 06, 46, 48, 53, 55, 58 (0x800C8B58 tables), 65, 67 (tables and initialized globals) |
| #1223 | chunk_70 (the menu bindings: 0x800C94D0-0x800C9BF8), chunk_45c (sound names, banks, reverbs and its globals: 0x800C7764-0x800C7F90), chunk_60 (packet globals, vtables, settings: 0x800C8C6C-0x800C8D34), chunk_47 (0x800C8388-0x800C8454) |
| #1227 | chunk_21 (0x800C4D88-0x800C4E14), chunk_23 (0x800C4E54-0x800C4F70, with CModule's vtable), chunk_29 (its record formats, to 0x800C6488), chunk_34 (0x800C6818-0x800C68AC) |
| #1229 | chunk_24, the game menu's file (0x800C4F70-0x800C56B0: 22 strings read once as literals, the rest named, both vtables and `gGameMenuPadHandlers`) |
| #1231 | chunk_65 with the old chunk_66 (0x800C8D44-0x800C8D98: the colours and `gRndSplitLength` too) |
| #1233 | chunk_38 with the old chunk_39 and chunk_40 (0x800C6AE0-0x800C75F4: chunk_27's `gMr3PadHandlers`, the picks' and tricks' tables, the trick names and their table) |
| #1240 | chunk_01 (`"Null handle"`), 02 (`gFarScaledObjects`), 02d (the four Cobjet vtables), 03 (`gBlinkTime`), 14 (`gBikeUnusedWord`, CobjetMotoHumain's vtable), 17 (`gCockpitBlink`), 33 (`gMr3MessageLines`), 36c (its strings and tables, 0x800C690C-0x800C6AB8), 37 (its colours), 38 (its tail, 0x800C75F4-0x800C7764, with the vtables of 41-44), 58 (the texts' pointer and the language names), 59 (`gModels`), 68 (`StandPage::s_instance`, `"%d"`) |
| #1242 | chunk_51 (the animations' data and vtables, 0x800C873C, and the display's tail: 0x800C873C-0x800C88FC), 56 (0x800C89F4-0x800C8AB0, with `gSignImages`/`gWrongWaySigns` and `gDashboardDef`), 68 (0x800C8DBC-0x800C92B0: the loose words, `_ramsize`, the layouts), 69 (0x800C9330-0x800C94D0: the cheats, the bindings' pointers), 70 (0x800C9BF8-0x800C9CD8: the card pages' words and messages), 71 (0x800C9CD8-0x800C9F14), 72 (0x800C9F14-0x800C9F38) |
| #1245 | chunk_26 (0x800C56B0-0x800C5804, 0x800C5868-0x800C5994: chunk_27's tables, the scene names), 27 (0x800C5A80-0x800C5E0C: CModuleMenu's vtable, the zero table), 27b (`gRace`), 28 (0x800C5E18-0x800C6444: CModuleMr3's vtable, the class names, the screens' layouts), 29 (its vtables), 30 (0x800C6518-0x800C66EC), 31 (0x800C66EC-0x800C675C), 32 (its colours and word), 33 (0x800C6770-0x800C67CC) |

## Left in the per-file data

- Nothing: every byte from 0x800C46F0 to 0x800C9F40 is a chunk's `.sdata`
  (the chunk at its place in link order; the files above marked "one file"
  aren't merged yet), and the last word lib_00's (0x800C9F40, libsn
  `_NEW_HAN`'s `__new_handler`, C in `lib/psyq/src/libsn/new_han.c`).
- chunk_71/72: their rodata-string tails are files of their own, not split
  (their data is defined as named arrays meanwhile).
- The PsyQ libraries' data (0x800BCF5C-0x800C46F0) and `.bss` are their
  modules' C too (#1419-#1432; docs/libraries.md, "Modules in C"), the
  developers' pad layer's (`src/langimg/input/`), libpad's, libcard's,
  the libraries' commons (docs/libraries.md, "Commons") and the heap's
  `.bss` (`lib/psyq/src/heap/heap.h`) among them.
- The vtables are GCC's, in each file's data after its other data (docs/decomp.md, "Vtables").

## .data and .sdata

As psylink grouped them, which the build follows (docs/decomp.md,
"Linking"): `.data` from 0x800B8734 to 0x800C46F0 (chunk_01b's,
the `-G0` files' data and the PsyQ libraries'), `.sdata` from 0x800C46F0 ($gp) to
0x800C9F48 (all of the per-file data: the chunks' `.sdata` segments), then
`.bss`.

## .bss

`tools/data_map.py labels --start 0x800C9F48` lists the uninitialized
data's labels with the objects whose code reads them (`runs` groups them).
psylink laid it out as two sections, each in link order:

- **`.sbss`, 0x800C9F48-0x800CC4C8**: the game's files in link order (the
  sound engine's, the Cobjet file's matrix stack, chunk_06's frustum, ...,
  chunk_71's), then the libraries' `.sbss`: SNMAIN's (0x800CC4C0-0x800CC4C8,
  the return address its startup keeps, `lib/psyq/src/libsn/snmain.s`; Sony's
  SNMAIN.OBJ has a 4-byte `.sbss`, the executables 8 bytes). Everything `$gp` reaches in `.bss` is here
  (`0x800C9F48`-`0x800CBF20`, offsets up to 0x7830), but its sizes are
  mixed: chunk_02d's `gCobjetMatrixStack` is 0x400 bytes, chunk_06's
  `gFrustum` 0x15C.
- **`.bss`, 0x800CC4C8-0x800DE7B0**: the CD audio library's first
  (chunk_01b, linked right after chunk_01: its `.data` starts `.data` too;
  its first word, `CdAudio::s_unread0`, nothing reads, a global g++ writes as
  `.data` and maspsx_plus.py's `--space-to-bss` moves to `.bss`, before its
  statics: psylink's `.bss` starts there, SNMAIN's table says so),
  then the game's (`gParticles`, the rumble's, `gSndWorld`, the CD
  volume's, `Archive::s_main`, the game state `gGame*`, the memory card's
  `gCard*`, the timer's `gTimer*`), then the libraries' (libcd's BIOS.OBJ
  `.bss` at 0x800D6150, its 0x34 bytes and `StMode`, lib_00, from `lib/psyq/src/libcd/bios.c`; libgpu FONT's at
  0x800D8588-0x800DC998, lib_02, from `lib/psyq/src/libgpu/font.c`, right
  after libcd ISO9660's 0x2400 bytes, whose end CdSearchFile compares with;
  libgpu SYS's at 0x800DC998-0x800DE2E8, lib_02, `lib/psyq/src/libgpu/sys.c`).

`ld`'s default script does the same (`.sbss` before `.bss`, each from the
objects in command-line order), so an object's uninitialized data goes
where it belongs once it's in the right section of the right object.

**What goes in `.sbss`.** GCC (2.91.66 and 2.95.2 alike) writes a C++ global
without an initializer (`int x;`) as data with no value (a label and
`.space`, in `.sdata` up to 8 bytes, `.data` above), at the end of the file,
in the order the file first *declares* them (a header's `extern` counts:
`extern int b, a;` then `int a, b;` gives b, then a); `int x = 0;` is a
`.word 0` where it's defined, and stays in the file's data. The original
has the first kind in `.sbss`, whatever the size: maspsx_plus.py writes a
definition that is only `.space` in `.sbss` (in `.bss` for a `-G0` file).
So a chunk owns its part of `.sbss` with plain definitions,

```c
// canim.h: CanimBase's, the original's .sbss in the reverse order (GCC
// writes a class's uninitialized static members in the reverse of the
// class's order of declaring them, whatever the definitions' order)
static int s_clockTimes[CLOCK_COUNT];
static int s_clockSteps[CLOCK_COUNT];
// canim.cpp
int CanimBase::s_clockSteps[CLOCK_COUNT];
int CanimBase::s_clockTimes[CLOCK_COUNT];
```

each defined in its own file, which emits its `.sbss` where the
original's object did (while the rest was disassembled, a segment of splat's
config cut the disassembled `.sbss` around it). The declarations' order
is the layout's: a header that declares them in another order (anim.h had
`Pose::s_defaultPosition` before its users count) is put in the original's.
A small one stays small data for `$gp` within the chunk's `--small-externs`.
A label nothing reads (the disassembly sized the one before it to cover it) is a
variable of its own, unless it's the 4 bytes before an
object of 8 bytes or more on an 8-byte boundary: alignment (below; the word
after `CanimBase::s_clockSteps`, once `D_800CB87C`).

**Alignment: 8 bytes or more on 8.** ASPSX aligned an uninitialized global
(a common or `.lcomm`) of 8 bytes or more to 8 (maspsx writes `.align 3`
before such an `.lcomm`), and the original shows it wherever a 4-byte word
nothing reads sits before one: after the users counts (`__sngFrustum`, then
`gFrustum` on 8; `__sngRandomFractions`, `__sngMenuData`, `__sngTimer`, the
game state's `__sngGameState`), after `Rumble::s_motorsOn` and `Rumble::s_step` in the
rumble's `.bss`, at the end of chunk_06's `.sbss` (chunk_07's starts on 8);
and every 8-byte-or-larger object of the memory card's `.bss` is on 8 with no
gap needed. So maspsx_plus.py writes `.align 3` before a definition of 8
bytes or more that it moves to `.sbss` or `.bss`, and the compiled objects'
`.sbss` keep the alignment that gives (the Makefile's `ALIGN_CC`; every
other section is set to 4). `.bss` can't: an input section aligned to 8
would start ld's whole `.bss` on 8 (which it wasn't, at 0x800CC4CC, before
the CD audio library's first word, 0x800CC4C8, was in it). Its objects keep 4, so an `.align 3` there counts from the
object's start (each game object's `.bss` starts on 8 in the original), and
a word that only pads the end of one (the CD audio's `CdAudio::s_unread4`)
stays a placeholder.

Converted: chunk_42 (0x800CB428-0x800CB478, 20 words the old chunk_41-43 read,
MotoAi's static members since #1731), canim (the animations' file: the clocks, 0x800CB870-0x800CB88C),
chunk_62 (the animations' file: the default pose entries and their users, 0x800CBE58-0x800CBE6C),
chunk_65 (the VRAM bank's entries, 0x800CBE80-0x800CBE90), chunk_69 (the menus' file:
`gMenuData` and its users count, 0x800CBE98-0x800CBF18), chunk_46
(0x800CB5D0-0x800CB850: `Sfx::s_kind` and `Sfx::s_track`, which sfx.h now
declares first, the users counts, `gSfxMotoSounds`, then `Sfx::s_raceBike`, declared
in bikesound.h after them: the race's bike, which picks the bikes' sounds),
chunk_71 (0x800CBF18-0x800CBF24: `SndPreview::s_volume`, a short, then a word
nothing reads, `gUnreadCardPagesWord`, then `gCardPagesDisplay`), the HUD's file (`hud.cpp`, the old
chunk_44c and chunk_45 up to its static initializer and finalizer, GCC's:
0x800CB478-0x800CB5D0, `gHudVisibleList`, `gHudTextObjects` on 8, the sprites' sentry
`__sngHudSprites`, `gHudSprites` on 8, the texts' sentry `__sngHudTextObjects`),
chunk_48 (0x800CB850-0x800CB870: two 16-byte normals only it reads), chunk_51
(the display table's file, which GCC's `_GLOBAL_.I.__13DisplayHolderiiiii` ends:
`__sngDisplayTable` (its sentry), `gDisplayTable`, 0x800CBC90-0x800CBC98), chunk_54c (the
drawing code's file, which GCC's `_GLOBAL_.I.ModelApplyColour__FPUcUi` ends (draw_colour.cpp): `__sngEnvMap`, the sentry of `gEnvMap`,
0x800CBC98-0x800CBC9C), chunk_61b
(0x800CBDC8-0x800CBE58, chunk_61's and chunk_61b's interleaved words: from
0x800CBDF8 six vectors of four words on 8, whose fourth words nothing reads:
the "unread" labels there were their padding and fourth words) and chunk_72
(the loading screen's `Vrm::s_table`, 0x800CC030-0x800CC4C0: 292 pointers,
`Vrm::FillTable` fills 163; one array fits the space with no padding, and
every chunk reads its entries as `Vrm::s_table[n]`), chunk_02d (the matrix
stack's file, 0x800CA350-0x800CA7D0: `gCobjetMatrixStack`,
`gCobjetAngleObjectList`, ten pointers, the tenth what splat called `D_800CA774`,
`__sngCobjetAngles`, the sentry GCC's static initializer counts the angles'
construction under (-fconserve-space), then `gCobjetAngles` on 8).

chunk_32, 36c, 37b and 38 (0x800CB368-0x800CB428, once chunk_37 was cut at
`Race::LoadSounds`): chunk_32's start lights (`gStartLights`, a StartLights, 0x34 bytes, read by
chunk_33 too), then on 8 the race places'
(the music picked, an int and 0x18 bytes nothing reads, `CModuleMr3::s_introDone`,
`__sngParticles`, the sentry of `gParticles`, `gReplayCaptionEntry`), the race start-up's (`__sngMr3Static`,
the sentry of `gMr3Static`, the 0x30-byte object GCC's static initializer constructs, `gRacePicAspects`'s two scales,
8 bytes nothing reads) and the race's three words, each with a word nothing
reads after it.

chunk_24, 26, 28, 29 and 30 (0x800CAB68-0x800CB368, once the files were cut
as docs/source_files.md has them): the game menu's (`TrackVis::s_instance`, a buffer
and its last byte, two words), the module runner's (`gMr3ModuleRunner`, 0x2B8
bytes, its fields read as fields: small data in its own file, where its
`m_nextId` and `m_list` are read through `$gp`), `gModuleUnusedPair`, `gModuleAdding`, `gModuleUnread`, its sentry `__sngMr3ModuleRunner`), CModuleMr3's (the two replay
paths and the pair of 0x74-byte objects, with their sentries:
`__sn_10CModuleMr3.s_ghostReplay`, `__sn_10CModuleMr3.s_recordingPath`, `__sngWorldViews`), the race texts' (`CModuleMr3::LevelFileName`'s buffer, words,
the race's slots owner, `gMr3ModuleSlots`, and its sentry, `__sngMr3ModuleSlots`) and the race players' words.

0x800CB88C-0x800CBCE0 (once the files from chunk_51 to chunk_55 were cut): a
word, then on 8 0x400 bytes nothing reads, defined by the display table's
file (chunk_51) before `__sngDisplayTable` (its sentry) and `gDisplayTable`. That owner is a
guess, the animations' file before it being the other candidate; the word
is the alignment of chunk_51's start, as at chunk_07c's. Then the drawing
code's file (chunk_54c): `__sngEnvMap`, then on 8 the environment map
(`gEnvMap`, envmap.h's `EnvMap`, 0x38 bytes, to 0x800CBCD8). These are read by
chunk_54c and by other files' code, but not by the fonts after them. Then
the fonts' box (chunk_55, `Font::s_box`).

The rest (the last disassembled runs, once every file was cut):

- **The sound engine's** (0x800C9F48-0x800CA350): the old chunk_00's, 00b's
  and 00c's words interleave, so they are one file's (one object now,
  chunk_00), defined after the old chunk_00c's code (the last of the three;
  the listener, chunk_00d, reads none of them): the four
  masks and counts, the voices' last key status (24 bytes on 8), the 24
  voices (`Voice`, 16 bytes each), `SndEngine::s_voicesPlaying`, then on 8 the 30 sound
  slots (`SoundSlot`, 20 bytes each). The word after `SndEngine::s_voicesPlaying` is the
  slots' alignment, and the labels inside the arrays splat made
  (`D_800C9F7A`, `D_800CA0FE`, ...) are fields. sound.h declares the eight
  in this order.
- **The dashboard's file's** (chunk_57, 0x800CBCE0-0x800CBDC0), in the order
  the file first declares them: the dashboard (`gDashboard`, 0x4A bytes), then
  on 8 the HUD's context, which its static initializer clears (`gHudContext`),
  the gauge's ends (four shorts on 8), the HUD's layouts
  `gHudLayouts`, on 8 the four fonts (`gRaceFont0`, a table of four, which
  racepanel.h declares: the word before is its alignment), the five map markers (`gMapMarkers`, 16 bytes each),
  `gLevelRoot21` and a word nothing reads, `gUnreadDashboardWord`. `gLevelRoot21` is read
  only by chunk_29, whose race script binds it next to `gHudLayouts` and the
  race panel's globals, so it is put with them in this file rather than in
  chunk_58's (a guess; the unread word after it could be either file's).
  Then chunk_58's `gOt` and `gOtBuffer` (0x800CBDC0-0x800CBDC8), frame.h's
  order.
- **0x800CBE6C-0x800CBE80**: five words nothing reads, between the
  animations' file's (chunk_62) and the VRAM bank's entries. They can't be
  one object (it would be on 8), and nothing tells which of the two files
  had them; chunk_65 defines them before `gVrmChunks` (vrm.h declares them
  first), next to `D_800CBE8C`, its other unread word.
- **`gLevelRoot3`, `gLevelRoot4`** (0x800CBE90-0x800CBE98): two words the
  game modules' start functions set from their module's `m_7C` and `m_80`
  (chunk_24, 27, 28, 37b) and nothing reads, between the VRAM bank's file
  and the menus'. The files between are chunk_65's, chunk_67's (the
  vectors) and main's (chunk_68b); main's file, whose data already has a
  word chunk_27 reads, defines them (a guess).
- **0x800CBF24-0x800CC030**: 0x10C bytes nothing reads, after chunk_71's
  run. The loading screen's file (chunk_72) defines a 0x108-byte array on 8
  (`Loading::s_unreadWords`) before `Vrm::s_table`: its `.sbss` is aligned to 8, so the
  word at 0x800CBF24 is that alignment, as at chunk_07c's start, and the
  array ends exactly at `Vrm::s_table`. Given to chunk_71 (the data loader)
  instead, the word would have to be a variable of its own; that is the
  only reason for the choice.

So the game's `.sbss` is all from C (0x800C9F48-0x800CC4C0), then SNMAIN's
8 bytes (its startup keeps the return address there, `lib/psyq/src/libsn/snmain.s`).
The 4 bytes after them (`CdAudio::s_unread0`), where psylink's `.bss` starts
(SNMAIN's table says so), are the CD audio library's first `.bss` word.

**What goes in `.bss`.** Not size alone (the game's `.bss` has 4-byte
words, its `.sbss` 0x400-byte arrays). What's settled, each in link order:

- **A `-G0` file's uninitialized globals**, and its initialized data in
  `.data` before the libraries', not in the per-file `.sdata`. The CD audio
  library's (chunk_01b, `LIB_cdaudio_G`) and six of the game's files
  (below). Which code is `-G0`: compiled with `-G0` (and no
  `--data-as-sdata`), a function of a `-G8` file changes as soon as it reads
  a small global (GCC builds the address of one it knows is small in one
  `la`, of any other in two halves, scheduled apart), and a `-G0` file's
  doesn't. Every chunk from 44 to 74 compiled both ways, function by
  function, gives exact runs:

  | `-G0` (same code) | `-G8` (differs at `-G0`) |
  | --- | --- |
  | chunk_44's `Rumble::Init` to `Rumble::Update` | `MotorConfig::ApplySetup` before is either; the HUD after (`HudItem::MoveTo` on) |
  | chunk_52's `Display::ApplySettings` to `Display::DrawArea` | `Camera::SetGteMatrix` to `Model::DrawSprite` (it reads chunk_51's `gViewMatrix` in one `la`) |
  | chunk_71's `MemCopyBack` to the end, chunk_72's start to its static initializer | chunk_71 up to `Database::Load`; chunk_72's `Loading::DrawSpinner`, `Game::Init`, `Vrm::FillTable` |
  | chunk_72's `Cd::ReadingBegin` to `Cd::MusicUpdate`, and `MemFill` | `Loading::SetStartPhase` (`$gp`: `Loading::s_startPhase`) |
  | chunk_72b, 72c, 73, 74: all | chunk_74's SDF functions are either, but their `"SDF0"` is `.sdata` (0x800C9F38) |

  and the `.data` run and the `.bss` follow those runs in link order, each
  file's in its order: the rumble's (`Rumble::s_patterns`; `Rumble::s_*` at
  0x800D11A8), the frame's (`gDrawBuffer`, `gDrawTime`, `gVSyncHook`: only
  chunk_52 reads the last three), the game state's (`Cd::s_reading`, the math
  tables, `gGameStatePtr`, `BootInfo::s_instance`, `gGameFlagSpare`; `Archive::s_main`, the
  sentry `__sngGameState`, `gTextWork`, `gGameState` at 0x800D4788), the CD
  reader's (`Cd::s_readHook`, 0x800D6000), the memory card's (`Card::s_gameOnly`
  to `Card::s_pollFrames`; `Card::s_readFd` to `Card::s_prefix`, 0x800D6008), the
  timer's (`Timer::s_clockMs`; `__sngTimer`, `gTimer`, 0x800D60E0) and what follows
  it (`gCaseFold` to `gSpadStackSave`;
  `Music::s_tracks`). The files' strings are `.rodata` too (no
  `-fwritable-strings`: the archive's CRC message, `"\\MR3.DAT;1"`, the
  memory card's), unlike every `-G8` file's. Each is a source now, built with
  `-G0` and maspsx_plus.py's `--space-to-bss` (the Makefile's
  `langimg_G0_FILES`): chunk_44b (the rumble), chunk_52 (the frame; its
  `-G8` tail is chunk_52a), chunk_71b (the game state: chunk_71's tail and
  chunk_72's head, one source; it matches with both chunks' flags,
  `-fno-cse-follow-jumps -fmove-all-movables`), chunk_72d (the CD reader
  and the archive; `Loading::SetStartPhase` and `MemFill` are chunk_72e, `-G8`, as
  `Loading::SetStartPhase` uses `$gp`), chunk_72b/72c/73 (the memory card: one file,
  three objects for their flags, the data defined by chunk_73), chunk_74b
  (the timer, to its static initializer `_GLOBAL_.I.__5Timer`) and chunk_74c (the
  strings, CRC-32 and the rest after it; chunk_74's SDF reader, with
  `"SDF0"` in `.sdata`, stays chunk_74). `gRumbleBssPad` (the rumble's)
  and `gUnreadCdWord` (the CD reader's) only pad their file's `.bss` to 8 and
  stay placeholders ("Alignment", above).
- **The game state is large.** `gGameState` (0x800D4898) is one struct of
  0x1744 bytes (gamestate.h), over `SBSS_MAX`: the "4-byte words many chunks
  read" (`gGameTrack`, `gGameMode`, `gGameDifficulty`, ...) are its fields, read
  by names of their own (second names now), and its file is `-G0` anyway.
  `__sngGameState` is its sentry (`++__sngGameState == 1` in the file's
  static initializer, its last function), `gGameStatePtr`
  in the same file's `.data` points at it. So nothing in `.bss` needed
  another rule; `0x800CC030-0x800CC4C0` isn't this file's (it has no `.sbss`
  at `-G0`): `Vrm::s_table` is the loading screen's table of 163 pointers
  into the VRAM bank (`Vrm::FillTable`), the `-G8` file after it (chunk_72).
- **File statics over 8 bytes.** GCC writes a static without an
  initializer as `.lcomm`, which maspsx puts in `.bss` over -G: chunk_65's
  CD volume (`gCdVolume`, the sectors read, `gCdPath`), chunk_01b's.
- **The two largest globals**, `gParticles` (0x4B10 bytes, 0x800CC698) and
  `gSndWorld` (0x1D00, 0x800D11D0, with `nListeners` and `emitterPan`
  inside it). Every uninitialized global in `.sbss` is 0x420 bytes or
  less (`gCobjetMatrixStack` 0x400, `gSfxMotoSounds` 0x26C, `gMr3ModuleRunner`
  0x2A0, `gFrustum` 0x184), so a limit between 0x420 and 0x1D00 bytes
  fits; maspsx_plus.py has one (`SBSS_MAX`, 0x1000). `gSndWorld`'s users
  count is chunk_46's `.sbss` (its constructor's), `gParticles`' is the
  race places' (raceplaces.cpp, whose static initializer builds it: its
  elements' constructor is empty), so each is defined there.

**The users counts** (`__sngFrustum`, `__sngSndWorld`, `__sngSfxMotoSounds`,
`gHudUsers`, `__sngMenuData`, ...) are what GCC 2's `-fconserve-space`
writes: with it a global without an initializer is a common symbol
(`.comm`), and one of a class with a constructor is built under a sentry
(`__sn<name>`, a common int), `if (++sentry == 1)` in the file's static
initializer, which is exactly the code of the old `FrustumStaticInit`,
`SfxStaticInit` (now bikesound.cpp's, GCC's) and the other `...StaticInit`s (cc1plus 2.91.66
`-fconserve-space` writes it so; without it there's no sentry). So the
original's uninitialized globals were commons, which psylink allocated
after each object's own, in `.sbss` (or `.bss`) as ASPSX had sized them;
the build defines them in the file instead, which gives the same layout
when the definitions are in the file that had them first. A file built with
`-fconserve-space` (the Makefile's list; the timer's first) has its objects
as plain definitions (`Timer gTimer;`) and GCC writes the sentry and the
counted static initializer and finalizer (`_GLOBAL_.I.__5Timer`); maspsx_plus.py
writes its commons as the file's own uninitialized globals, at its end, in
psylink's order.

**psylink's order** is its symbol table's: by bucket, the low 9 bits of the
sum of the name's bytes and its length (the object file's length-prefixed
name), lowest first, the newest first in one bucket. The libraries' commons
show it (docs/libraries.md, "Commons"): every module's in both executables
is in that order against the SDK objects' XBSS records (CDROM's 18
streaming globals, VM_F's 15, VM_G's 19, SSINIT's 8, WAITRC2's, C_005's;
the characters' sum modulo 507 to 509 fits them too), and no order of GCC's
does (GCC writes a file's objects with constructors first, then the
sentries, then the rest in first-declaration order: cc1plus 2.8.1, 2.91.66
and 2.95.2 alike). The game's commons are in that order of their names:
the original's aren't known, so the names are descriptive ones whose
buckets give the original's order (the 18 C++ files' 94 commons, sentries
included; a sentry's bucket is its object's less 93, `__sn`'s: before it,
unless the object's is under 93, as the HUD's texts', the module runner's
and the played replay path's sentries, after everything else). Where an
object's constructor is empty, its sentry shows only through the static
initializer's counts, in declaration order, so the declaration order pairs
sentries with objects: of the track camera's 7 vectors only one order
(worldview_end.cpp's) fits the rule. No file lists its order.

**A file's end owns them.** GCC writes them at the end of the file, after
its static initializer, so the chunk holding the end of the original file
defines them: the frustum's file (chunk_03, from the texts to the frustum) ends with its static initializer, the
particles' and skid marks' file (chunk_07: from the old chunk_06's `Particles::Reset`
through the old chunk_07 and 07b) with the old chunk_07c's, which builds `gRandomFractions`.

Converted (`.bss`): chunk_01b (0x800CC4C8-0x800CC698, a global, then file statics; the
words nothing reads keep placeholders), raceplaces (`gParticles`,
0x800CC698-0x800D11A8), chunk_46 (`gSndWorld`, 0x800D11D0-0x800D2ED0), chunk_65 (the CD volume,
0x800D2ED0-0x800D4788, file statics, its root record
`gCdVolume + 0x9C`). And `.sbss`: chunk_03, the frustum's file (0x800CA7D0-0x800CA960:
`__sngFrustum`, `gFrustum` on 8), chunk_07 (0x800CA960-0x800CAB68: `__sngRandomFractions`,
`gRandomFractions` on 8).

The game's `.bss` is all from C now (0x800CC4C8-0x800D6150); the
libraries' follows.

# SCES_030.37's data map

The boot executable's data, 0x8014D0C0 to 0x801C0A58, is all `.data` (it's
built with `-G0`, no small data), then `.sbss` and `.bss` to 0x801CFDD8.
`tools/data_map.py --target sces` maps it like the game's.

## Layout

| Address | What | Source |
| --- | --- | --- |
| 0x8014D0C0-0x8014D3F8 | chunk_00's file: the movie player's globals, the pad handlers of the movie and of the language choice | `src/sces/movie.cpp` |
| 0x8014D3F8-0x8019D480 | chunk_01's file (main): the global WorkBuf, the movie table, `_ramsize` and `_stacksize`, then the two VLC buffers (0x28000 bytes each) | `src/sces/main.cpp` |
| 0x8019D480-0x8019DB74 | chunk_01b's file: the archive, a lower-casing table nothing reads, `Crc32Table`, libsnd's sequence table, the display's globals | `src/sces/system.cpp` |
| 0x8019DB74-0x8019DC88 | the VLC decoder's table (108 run/level pairs), its limit and state | `src/sces/vlc.s` (hand-written) |
| 0x8019DC88-0x801A050C | the language choice's sound bank, a VAB: header `gMenuVh` (0xC20 bytes), body `gMenuVb` (0x1C60) | `src/sces/resources.c` (`src/sces/data/menu.vh`, `menu.vb`) |
| 0x801A0510-0x801BD884 | three BSx0 pictures ([formats/bs.md](formats/bs.md)): "Sony Computer Entertainment Europe Presents" (`gPresentsBs`, 640x256), the language choice (`gLanguageBs`, 640x256), the title and copyright (`gTitleBs`, 512x256) | `src/sces/resources.c` (`src/sces/data/presents.bs`, `language.bs`, `title.bs`) |
| 0x801BD884-0x801BD8A8 | libsn SNMAIN's (lib_00): the heap's bounds, psylink's table of the sections | `lib/psyq/src/libsn/snmain.s` |
| 0x801BD8A8-0x801BD8C8 | libcd CDROM's and EVENT's (lib_00) | `lib/psyq/src/libcd/cdrom.c`, `event.c` |
| 0x801BD8C8-0x801BD948 | libcd SYS's (lib_00): `setloc`, the commands that take a position | `lib/psyq/src/libcd/sys.c` |
| 0x801BD948-0x801BDC68 | libcd BIOS's (lib_00): the version stamp, the driver's state, the command names and attributes, the CD-ROM's registers | `lib/psyq/src/libcd/bios.c` |
| 0x801BDC68-0x801BDD78 | libcd ISO9660's, CDREAD's and the streaming modules' (lib_01: C_002 to C_011) | `lib/psyq/src/libcd/` |
| 0x801BDD78-0x801BDEC8 | libpress's data (lib_02): the MDEC's tables and registers | `lib/psyq/src/libpress/libpress.c` |
| 0x801BDEC8-0x801BF058 | libetc's data (lib_02): VSync's registers and counts, the interrupt handler's environment and stack, the vertical blank's and DMA's callbacks, the video mode | `lib/psyq/src/libetc/` |
| 0x801BF058-0x801BFBE8 | libgpu FONT's data (lib_02): the streams, the CLUT, the bitmap, the digits' pointer | `lib/psyq/src/libgpu/font.c` |
| 0x801BFBE8-0x801BFD88 | libgpu SYS's data (lib_03): the functions' table, the environment (`GEnv`), the commands, the display ranges, the registers' pointers, the queue's state | `lib/psyq/src/libgpu/sys.c` |
| 0x801BFD88-0x801BFD98 | libgte MSC00's (lib_03): InitGeom's saved return address | `lib/psyq/src/libgte/msc00.s` |
| 0x801BFD98-0x801BFE54 | the developers' pad layer's data (lib_04) | `src/sces/input/padinfo.c` |
| 0x801BFE54-0x801BFED4 | libpad PADMAIN's data (lib_04): the functions' pointers, the ports' records' pointer, the communication's state | `lib/psyq/src/libpad/padmain.c` |
| 0x801BFED4-0x801BFF14 | libpad PADIF's (`padIntFunc`) and PADPORTD's data (lib_05) | `lib/psyq/src/libpad/padif.c`, `padportd.c` |
| 0x801BFF14-0x801C0484 | libspu SPU's, S_INI's, S_M's, ZEROBUF's, S_RMP0's, libsnd SSINIT's and SSSTART's (lib_06) | `lib/psyq/src/libspu/`, `lib/psyq/src/libsnd/` |
| 0x801C0484-0x801C0734 | libspu S_RMP2's (lib_07): the reverb presets, `_spu_rev_param` | `lib/psyq/src/libspu/s_rmp0.c, s_rmp2.c` |
| 0x801C0734-0x801C0974 | libspu S_N2P's and libsnd VM_N2P's tables (lib_08) | `lib/psyq/src/libspu/s_n2p.c`, `libsnd/vm_n2p.c` |
| 0x801C0974-0x801C0A54 | libapi COUNTER's (the counters' and the interrupt controller's addresses, their masks), libc2 CTYPE_0's (`_ctype_`), PUTCHAR's (the column, the count), SPRINTF's (its default format) and PUTS's (its version stamp) (lib_10) | `lib/psyq/src/libapi/counter.c`, `libc2/ctype.c`, `libc2/putchar.c`, `libc2/sprintf.c`, `lib/psyq/src/libc2/puts.c` |
| 0x801C0A54-0x801C0A58 | `.sdata`: libsn `_NEW_HAN`'s `__new_handler` (lib_00) | `lib/psyq/src/libsn/new_han.c` |
| 0x801C0A58-0x801C0A60 | `.sbss`: SNMAIN's (the saved `$ra`) | `lib/psyq/src/libsn/snmain.s` |
| 0x801C0A60-0x801C6460 | `.bss`: chunk_00's slice buffer (`gSliceBuf`, 0x5A00 bytes) | `src/sces/movie.cpp` |
| 0x801C6460-0x801C64A8 | `.bss`: libcd CDROM's commons (lib_00: the streaming ring's globals) | `lib/psyq/src/libcd/cdrom.c` |
| 0x801C64A8-0x801C64E0 | `.bss`: libcd BIOS's (lib_00): the results, the timeout, `StMode` | `lib/psyq/src/libcd/bios.c` |
| 0x801C64E0-0x801C8908 | `.bss`: libcd ISO9660's, C_004's, C_005's, C_011's (lib_01) | `lib/psyq/src/libcd/` |
| 0x801C8908-0x801CCD18 | `.bss`: libgpu FONT's (lib_02): FntOpen's text and sprites, FntLoad's texture page and CLUT | `lib/psyq/src/libgpu/font.c` |
| 0x801CCD18-0x801CE668 | `.bss`: libgpu SYS's (lib_03): `ctlbuf`, the queue `_que` | `lib/psyq/src/libgpu/sys.c` |
| 0x801CE668-0x801CE678 | `.bss`: libgte PATCHGTE's (lib_04): `_patch_gte`'s saved return address | `lib/psyq/src/libgte/patchgte.s` |
| 0x801CE678-0x801CE780 | `.bss`: the pad layer's | `src/sces/input/padinfo.c` |
| 0x801CE780-0x801CE7A0 | `.bss`: libpad PADMAIN's (lib_04: the interrupt handler's record) | `lib/psyq/src/libpad/padmain.c` |
| 0x801CE7A0-0x801CEA20 | `.bss`: libpad PADCMD's and PADPORTD's (lib_05: the ports' records and buffers) | `lib/psyq/src/libpad/padcmd.c`, `padportd.c` |
| 0x801CEA20-0x801CF370 | `.bss`: the libraries' commons (lib_06): libpad WAITRC2's, libspu's (`_spu_RQ`, `SpuCommonError`), libsnd SSINIT's | `lib/psyq/src/libpad/waitrc2.c`, `libspu/spu.c`, `libsnd/ssinit.c` |
| 0x801CF370-0x801CFC70 | `.bss`: libsnd VM_F's and VM_G's commons (lib_08) | `lib/psyq/src/libsnd/vm_f.c`, `vm_g.c` |
| 0x801CFC70-0x801CFD80 | `.bss`: libsnd VM_INIT's (lib_08) | `lib/psyq/src/libsnd/vm_init.c` |
| 0x801CFD80-0x801CFDB8 | `.bss`: the heap's (lib_10) | `lib/psyq/src/heap/heap_comm.s` |
| 0x801CFDB8-0x801CFDD8 | `.bss`: libc2 PUTCHAR's buffer (lib_10) | `lib/psyq/src/libc2/putchar.c` |

The file ends at 0x801C0A58; the zeros after it up to its 2 KB sector
(0x801C0B34) are `tools/exe_header.py`'s, as in the game.

## Findings

- **What GCC 2.91.66's C++ front end writes where.** A global with an
  initialiser (or of a class with a constructor) is written where it's
  defined; one without, at the end of the file's `.data` (as `.space`, not
  `.comm`: C++), in the order the names were first declared, which is the
  headers' order, not the definitions'; a `static` one without, in `.bss`
  (`.lcomm`). So a run of zeros before an initialised table is initialised
  globals (chunk_00's: every global there has an initialiser), and
  zeros after a file's last initialised data can be either.
- **chunk_01 was two files.** Its data is the movie table, `_ramsize` and
  `_stacksize`, then the VLC buffers, then the archive's pointer and two
  more words (0, 1) and the tables: uninitialised buffers come at the end
  of a file's data, so a file ends after them, and the WorkBuf's
  initialiser and finaliser (the last functions before `CdAudio::ReadToc`)
  end a file too. `chunk_01` is that file now (0x80135024-0x801354FC: the
  language choice's callbacks, `main`, the WorkBuf's init and fini), with
  `gMr3DatFileName` (the unreferenced `"\\MR3.DAT;1"`, which `chunk_00` had
  spelled out) as its `.rodata`; `chunk_01b` the rest (0x801354FC-0x801365F8:
  LZSS, the archive, CRC-32, sound and display), its data the next.
- **`_ramsize` and `_stacksize`** (2 MB, 4 KB) are the program's: PsyQ's
  startup (`__SN_ENTRY_POINT`) reads them, and `main`'s file defines them.
- **The resources were C arrays.** The sound bank's two files and the three
  pictures are whole files (a VAB's `fsize` is the header and body's, a
  BSx0's size field its length minus 12), each followed by a zero word: a
  NUL padded to the next word, which is what a char array with a
  terminating NUL (a string, or a bin2c that adds one) gives, each array
  word-aligned. So `src/sces/resources.c` defines them as arrays whose
  bodies are the files: the binaries are in `src/sces/data/` (their bytes
  were in the disassembly before), `tools/bin2c.py` writes each as an
  initialiser at build time (`build/sces/src/sces/data/*.inc`, the
  Makefile's `sces_RESOURCES`), and each array ends with a `0`. The code
  passes `WorkBuf::DecodePicture` a picture past its magic (`gPresentsBs + 4`), and
  `SsVabTransBody` the body (`gMenuVb`, not `gMenuVh` + 0xC24).
- **The VLC decoder's data** follows chunk_01b's, so it's the next object
  (`vlc`, hand-written assembly): `src/sces/vlc.s`, with its `.data`. The
  game's copy of the decoder (`src/langimg/vlc.s`) has its data after
  chunk_74c's the same way, and `src/langimg/helpers.s` `gSpadStackSave` after it.
- **Where `.bss` starts.** SNMAIN's table of the sections (lib_00's data at
  0x801BD890: `.text` 0x80133334 and its size, `.data` 0x8014D0C0 and
  0x73994, `.bss` 0x801C0A60 and 0xF378) and the startup (it clears from
  `D_801C0A58` to `_end`, and sets `$gp` to 0x801C0A54) give psylink's
  groups: `.data` to 0x801C0A54, one word of `.sdata` (libsn `_NEW_HAN`'s
  `__new_handler`, `__default_new_handler`: lib_00's `.sdata`, which `ld`
  puts after every `.data` as psylink did), 8 bytes of `.sbss` (SNMAIN's), then `.bss`, whose first
  object is chunk_00's: `ld`'s default script also puts `.sbss` before
  `.bss`, and `.bss` in link order.
- **The game's `.bss` is one buffer.** Its C++ globals without an
  initialiser are `.data`; only a file static goes to `.bss`, and the boot
  code has one, chunk_00's decoded slice buffer (`DECENV`'s `imgbuf`),
  movie.cpp's `static u_short gSliceBuf[0x2D00]`. SNMAIN's table points at
  it as the start of `.bss` (ld's `ADDR(.bss)`, not its name, so it stays a
  file static, #1816).
- **The pad handlers** (input.h's `InputHandler`) are 0x98 bytes, one
  per port: the movie's table has two (`Movie::s_pads`, the second empty), the
  language choice's one (`LanguageChoice::s_pad`).

## Left

- Nothing: the libraries' data and `.bss` are their modules' C, the developers' pad layer's (one object in
  the original, so its data is all defined in its first module,
  `padinfo.c`) and the heap's among them (docs/libraries.md, "Modules in
  C").
