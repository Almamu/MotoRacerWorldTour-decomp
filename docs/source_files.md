# The original source files

The code was split into chunks of about 8 KB for decompiling (docs/decomp.md,
"Chunks"); the goal of #100 is one source per original translation unit. This
file is the table of those files: each one's extent (code, `.rodata`, per-file
data, `.sbss`) and the evidence, and which source holds it now.

## The files' names

Each source is named after what it holds (its class or subsystem), the
original's name not being known. The tables below name each file's source
(src/<target>/<name>.cpp) in their last column, but their evidence, the
issues and the older write-ups use the old chunks' names (docs/decomp.md,
"Chunks"); this is where each went. Where one original file is built as several objects for
their flags, the parts are `<file>_<part>.cpp`.

| Old chunk | Source |
| --- | --- |
| chunk_02 | src/langimg/uilist.cpp |
| chunk_02a | src/langimg/cname.cpp (CName, CNamed), src/langimg/cobjet.cpp |
| chunk_03 | src/langimg/cobjettext.cpp (the texts), seq.cpp (the sequences), dashboard.cpp (the dashboard), collision.cpp (the collisions), track.cpp (the track) and frustum.cpp (the frustum, with the static initializer and finalizer that end the original's file) |
| chunk_07 | src/langimg/particle.cpp |
| chunk_08 | src/langimg/rider.cpp |
| chunk_08b | src/langimg/vector3.cpp, src/langimg/motor.cpp (its head; was chunk_08's tail) |
| chunk_09 | src/langimg/bike.cpp (from CobjetMotoHumain's constructor; its head is motor.cpp's) |
| chunk_17 (its middle) | src/langimg/cockpit.cpp (the cockpit) |
| chunk_17b | src/langimg/trackvis.cpp (the track's visibility), then src/langimg/crashbody.cpp (the crashed bodies) |
| chunk_18 | src/langimg/widget.cpp (the controls and widgets), src/langimg/scenepage.cpp (the pages), src/langimg/scene.cpp (the scene) |
| chunk_22b | src/langimg/scene_bind.cpp (`Scene::BindPages`, `-fno-gcse`: the scene's file) |
| chunk_23 | src/langimg/scene_module.cpp (the scene's script bindings and CModule: the scene's file's end) |
| chunk_24 | src/langimg/gamemenu.cpp (CModuleGameMenu), src/langimg/modulekeep.cpp (CModuleKeep) |
| chunk_26 | src/langimg/modulerunner.cpp |
| chunk_27 | src/langimg/modulemenu.cpp (CModuleMenu; chunk27.h was its header, gone with #99) |
| chunk_27a | src/langimg/modulemr3.cpp (CModuleMr3) |
| chunk_29 | src/langimg/raceslots.cpp (the race's slots, settings, texts and scales; its static initializer builds `gMr3ModuleSlots`) |
| chunk_30 | src/langimg/racecamera.cpp (the race's cameras, `Mr3Camera*`) |
| chunk_31 | src/langimg/race.cpp (the race's entries' times, bikes and ranking, Race) and src/langimg/raceentry.cpp (RaceEntry's cockpit, team, box and path, then its checkpoints from chunk_32's head): one file, after `MatRotationSV` (0x8004FE58) and before racedraw's colours |
| chunk_32 | its head (RaceEntry's checkpoints) at raceentry.cpp's end, src/langimg/mr3script.cpp (the race's script), src/langimg/racedraw.cpp (the race's drawing) |
| chunk_33 | src/langimg/raceframe.cpp (the race's frame, shadows, slipstream; where its file ends is open) |
| chunk_34 | src/langimg/raceclock.cpp (the clock, the intro, the countdown, laps; its file is open) |
| chunk_35 | src/langimg/racestep.cpp (the bikes' and the AI's frame, collisions, sounds, places; its file is open) |
| chunk_36 | src/langimg/racing.cpp (`CModuleMr3::RacingUpdate`, the wrong way; maybe raceplaces' file) |
| chunk_36b | src/langimg/raceend.cpp (`CModuleMr3::EndUpdate`, `-fno-gcse`; maybe raceplaces' file) |
| chunk_36c | src/langimg/raceplaces.cpp (the race's places, ghosts, texts, to its static initializer) |
| chunk_37b | src/langimg/racesetup.cpp (the race module's start-up, to its static initializer) |
| chunk_38 | src/langimg/racebikes.cpp (the bikes' set-up, controls, replays, tricks, crashes, `CModuleMr3::BikeDraw`) |
| chunk_41 | src/langimg/motobase.cpp (a bike model's base class) |
| chunk_42 | src/langimg/motoai.cpp (the derived class, `MotoAi*`) |
| chunk_44 | src/langimg/motorsetup.cpp (`MotorConfig::ApplySetup` alone: maybe the rumble file's first function) |
| chunk_44b | src/langimg/rumble.cpp (`-G0`) |
| chunk_44c | src/langimg/hud.cpp (the HUD: chunk_44c and chunk_45's head) |
| chunk_45b | src/langimg/ease.cpp (the eased value, `-fno-gcse`) |
| chunk_45c | src/langimg/replayinput.cpp (replay input), src/langimg/sfx.cpp (the sound effects), src/langimg/scenesound.cpp (the scene's sounds) |
| chunk_46 | src/langimg/bikesound.cpp |
| chunk_46b | src/langimg/replaypath.cpp (the replay paths), src/langimg/tracksections.cpp (its tail: the track's points and sections) |
| chunk_48 | src/langimg/tracksections.cpp (the track's walks), src/langimg/traffic.cpp (the traffic along it) |
| chunk_49b | src/langimg/canim.cpp, canimmove.cpp, canimside.cpp, canimvertex.cpp (the animations, Canim*: chunk_49b, chunk_50 and chunk_51's head) |
| chunk_51 | src/langimg/sprite.cpp (sprites), src/langimg/camera.cpp (the camera), src/langimg/displaybase.cpp (the display's base class), src/langimg/displaytable.cpp (the display's table) |
| chunk_52 | src/langimg/display.cpp (`-G0`, `-fexceptions`) |
| chunk_52a | src/langimg/draw.cpp (the drawing code) |
| chunk_54c | src/langimg/draw_env.cpp (the drawing code's end: the environment-mapped kinds, to `EnvMap::SetMatrix`; `-fno-gcse`), src/langimg/draw_colour.cpp (`Model::ApplyColour` and `gEnvMap`, to the static initializer; `-fno-gcse -fno-schedule-insns`) |
| chunk_55 | src/langimg/font.cpp, src/langimg/keytable.cpp (its tail, with chunk_56's head) |
| chunk_56 | src/langimg/kerntable.cpp (the kerning tables' lookup), src/langimg/mesh.cpp (the models' meshes), src/langimg/shadow.cpp (shadows), src/langimg/racepanel.cpp (the race panel: the race's fonts, the progress gauge, the HUD's layouts) |
| chunk_57 | src/langimg/racehud.cpp (the race HUD), src/langimg/mapmarker.cpp (the map's markers), src/langimg/startlights.cpp (the start lights), src/langimg/mr3pic.cpp (the pictures, to `DashboardStaticInit`) |
| chunk_58 | src/langimg/trackmap.cpp (the texts' lookup, the track's map), src/langimg/workbuf.cpp (a picture's decoding), src/langimg/models.cpp (the static models, the models' table's Z scales), src/langimg/screenlist.cpp (the screens' list), src/langimg/otbufferbase.cpp (the ordering tables' base class, the packets' buffer) |
| chunk_60b | src/langimg/worldview.cpp (the views' file: the pools, `WorldView::WorldView`, `WorldView::Draw`) |
| chunk_61 | src/langimg/worldview_cam.cpp (`TrackCam::Update`, `-fno-expensive-optimizations`: the views' file) |
| chunk_61b | src/langimg/worldview_end.cpp (the views' file's end: `TrackCamAtPoint`, `TrackCamNearest`, the static initializer) |
| chunk_61c | src/langimg/scenelayer.cpp (the layers), src/langimg/meshface.cpp (a mesh's face), src/langimg/pose.cpp (the poses' copies; where its file ends is open: maybe anim's head) |
| chunk_62 | src/langimg/animchannel.cpp (the channels' tree, IK and offsets), src/langimg/anim.cpp (the animations' poses and drawing by kind, to `PoseStaticInit`) |
| chunk_65 | src/langimg/render.cpp (the backdrop and the renderer's subdivision, to `RenderVertex::MidVertex`), src/langimg/render_vertex.cpp (`RenderVertex::ProjectVertex`, `-fno-delayed-branch`), src/langimg/render_world.cpp (the quads, the world), src/langimg/screen.cpp (the screens), src/langimg/vrm.cpp (VRAM; the three `-G1024`), src/langimg/cd.cpp (the CD volume), src/langimg/bitstream.cpp (bit streams), src/langimg/plane.cpp (`CollEdge::Direction`, planes; its end is open) |
| chunk_67 | src/langimg/script.cpp (`Script::Eval`), src/langimg/matrix.cpp (the math's helpers and the matrices), src/langimg/quaternion.cpp, src/langimg/random.cpp, src/langimg/vecmath.cpp (the vectors' operators); its start is open |
| chunk_68b | src/langimg/main.cpp (`main` and the menus' code after it; its end is open) |
| chunk_69 | src/langimg/menupages.cpp (the menus' pages and bindings, to its static initializer) |
| chunk_70b | src/langimg/cardpages.cpp (the memory card's pages: load, bikes, save), src/langimg/optionpages.cpp (the screen position, sound and option pages), src/langimg/worldpage.cpp (the world pages), src/langimg/database.cpp (`Game::Setup`, the records, the data file, to `Database::Load`, and the object's data) |
| chunk_71b | src/langimg/lzss.cpp (the archive's packed files: LZSS, `Archive::LoadFile`), src/langimg/gamestate.cpp (the game state); both `-G0` |
| chunk_72 | src/langimg/loading.cpp (the loading screen, `Game::Init`, the VRAM bank's table) |
| chunk_72d | src/langimg/archive.cpp (the CD reader and the archive, `-G0`) |
| chunk_72e | src/langimg/memfill.cpp (`Loading::SetStartPhase` and `MemFill`: `-G8`, a file of its own, or `MemFill` the card file's first function) |
| chunk_72b | src/langimg/memcard_sjis.cpp (the memory card's file: `Card::CharToSjis`, with its own flags) |
| chunk_72c | src/langimg/memcard.cpp (the memory card's events, reading and writing) |
| chunk_73 | src/langimg/memcard_requests.cpp (the memory card's file's end: saving, the directory, the requests, `Card::Update`) |
| chunk_74 | src/langimg/sdf.cpp (the SDF files' reader) |
| chunk_74b | src/langimg/timer.cpp (the timer, `-G0` and `-fconserve-space`, to its static initializer) |
| chunk_74c | src/langimg/strutil.cpp (the game's printf, strings, CRC-32, overlays, music, key sequences: one source for now, as nothing marks where its files start) |
| sces chunk_00 | src/sces/movie.cpp (the movie player, the pictures, the language choice's frame, `LanguageChoice::Run`; maybe main's file: nothing marks a boundary between them) |
| sces chunk_01 | src/sces/main.cpp (the language choice's pad handlers, `main`, to WorkBuf's static initializer and destructor) |
| sces chunk_01b | src/sces/system.cpp (the CD, the archive, CRC-32, the sound bank, the display) |

## What marks a file

- **Deferred inlines end a file.** GCC 2 writes an inline function it didn't
  inline everywhere (a header's `MatRotationSV`, `SVector::FromVector`, a class's
  `IsUsed`) as a local copy, once per file, in `finish_file`: after every
  other function, after the static initializer too. So a copy marks the end
  of the file whose code calls it: `Matrix::Rotation` (0x8005C5D8) is called
  from 0x800584EC and sits right after `_GLOBAL_.I.StartIdle__10CModuleMr3`, a static initializer;
  `MatRotationSV` (0x800928CC) and `SVector::FromVector` follow `PoseStaticInit`; the HUD's
  `HudSprite::IsUsed`, `HudText::IsUsed` and `HudItem::IsUsed` follow
  its static initializer, `_GLOBAL_.I.__7HudItem` (in the source, `vecmath_late.h` gives them their bodies after a file's code: docs/decomp.md, "A chunk's copy of a function"). Two copies of one inline are two files: `MatRotationSV` (0x80064310)
  (called from 0x80063584) ends one at 0x80064340, `MatRotationSV` (0x8006973C)
  (called from 0x80064428 and 0x80068F98) the next at 0x8006976C.
- **Finding the copies**: functions with the same bytes at two addresses
  (a script over the linked ELF) are the copies of one inline: every
  `MatRotationSV` and `SVector::FromVector` copy came out that way, and the calls to
  each copy show the file it ends.
- **Static initializers** (the constructor list at 0x800B716C:
  `_GLOBAL_.I.*`, with `-fconserve-space`'s `if (++sentry == 1)`) are a
  file's last function but its deferred inlines.
- **The per-file data**: a header's colour table (`0xFF4040, 0x4040FF,
  0x40FF40, 0xA0A0A0`) starts some files' data, vtables end it; a file's
  literals and file-local tables are read by its own code (a global another
  file reads proves nothing). docs/data_map.md has the details.
- **Jump tables** are on 8 within their file (GCC's `.align 3`), so two of
  one file are a multiple of 8 bytes apart in `.rodata`; one 4 bytes off
  from the table before it starts another object (chunk_56/57; splat,
  which first split the executables, warned of these as "jumptables that
  are not aligned properly file-wise").
- **`-G0`** files (docs/data_map.md, ".bss"): code that doesn't change when
  built with `-G0` while its neighbours do.
- **Flags**: the parts of one file must build with one set of flags. Where
  they can't (yet), they stay separate objects, recorded below.

## Tools

All run from the repo root in the devshell, on a build:

- `tools/inline_copies.py LO HI`: functions with the same bytes at two
  addresses or more, in `.text` LO-HI: the copies of one inline, each the
  end of a file.
- `tools/data_xref.py START END [--byfunc]`: the functions (and objects)
  that read each data address in START-END, from the linked ELF's `lui`
  pairs and `$gp` offsets.
- `tools/flagtest.py CHUNK " FLAGS" [--gcc VER] [--G N]`: compiles a source
  with other cc1 flags (a leading space before them) and lists the functions
  whose code changes.
- `tools/srcmerge.py`: joins sources. `cut SRC FUNC` gives the line where a
  function starts; `append DST SRC [A B]` moves SRC (or its lines A-B) to
  DST's end after a marker, its includes merged; `fix OBJ DST` compiles and
  gives each declaration that conflicts with an earlier one a second name
  (renamed in its part's code, not inside an `asm("...")` label, a string or
  a comment; the declaration, even one wrapped over lines, gets an asm label
  with the original name, and a line declaring several names is split first;
  a static inline defined again is renamed); `prune DST` drops each part's
  declarations nothing uses (`tools/srcprune.py`, on any line range);
  `selftest` checks the renaming.

## One command line

The original was most likely built from a makefile with one command line for
the game's code, and few exceptions. Every source of the game (the sound
engine's among them) was built under candidate project-wide flag sets with
`tools/flagtest.py` (GCC 2.91.66, `-O2`, the file's `-G`, split addresses but
where the set says otherwise), and compared with the normal build: "yes" is
the same object (code and data), a number the functions whose code differs
("data": the `.sdata`, `.rodata` or `.sbss` differ, `-fwritable-strings`
moving the strings). M is `-fmove-all-movables`, W `-fwritable-strings`; the
columns with a `+` are M W and that flag.

Every source matches with GCC 2.91.66; 2.95.2 doesn't fit (chunk_02, 02a and
02d, tried again with it: every function of chunk_02, 8 of chunk_02a's 18 and
29 of chunk_02d's 39 differ). The game's compiler is 2.91.66 throughout, as
is the boot executable's.

The result, the Makefile's defaults (`langimg_CFLAGS`, `langimg_G0_CFLAGS`):

- **`-O2 -G8 -fmove-all-movables -fwritable-strings`**, split addresses:
  the game's code. M W matches 56 of the 71 sources; with fewer flags a
  source gives the same code only when it has no loop invariant or string
  the flag moves (19 match with none).
- **`-O2 -G0 -fmove-all-movables`**: the `-G0` files (the rumble's, the game
  state's, the CD reader's, the memory card's, the timer's), a second command
  line. All but two match it, and W changes the strings of four of them
  (chunk_71b, 72b, 72d, 73): their literals are `.rodata`, not data.
- The sound engine (sndengine.cpp, sndlistener.cpp, sndworld.cpp): the game's
  flags and `-G1024` to cc1 (maspsx keeps `-G8`, its handles' file `-G0`),
  with which both its sources match split ("The sound engine", below). The
  CD audio (cdaudio.cpp) keeps its own (none: "The CD audio", below).

What's left, each a `<chunk>_CFLAGS` line on top of the default:

| Source | Its flags | Why |
| --- | --- | --- |
| chunk_22b (`Scene::BindPages`) | `-fno-gcse` | part of the scene's file, chunk_18 (below). With GCSE, PRE hoists the load of `s->m_pages` from `if (e)`'s store above the test (the `sprintf` after it reads it too); the original loads it in each place |
| chunk_36b (`CModuleMr3::EndUpdate`) | `-fno-gcse` | chunk_34 to 36c's files aren't bounded yet. With GCSE, the search's second read of the list (`run`'s 0x1E3C, after the first search's loop, no store between) reuses the first |
| chunk_45b (the eased value) | `-fno-gcse` | a file of three functions; with GCSE, `Ease::Step` reuses `tg - cur` from its first use and `cur + step` across its last tests, which the original computes again |
| chunk_54c (the drawing code's tail) | `-fno-gcse` | part of chunk_52a's file (below); with GCSE six double-drawn quad loops allocate their packet pointers otherwise |
| hud.cpp (chunk_44c, 45's head), racehud.cpp to mr3pic.cpp (chunk_57, 58) | `-G1024` to cc1 (maspsx keeps `-G8`) | their tables and objects (`gHudTextObjects`, `gHudSprites`, `gDashboard`, the map's tables) small data to GCC, each address one `la` (as `lui`/`addiu` the scheduler fills delay slots with them); before, two `int` declarations under their names (#1561) |
| chunk_61 (`TrackCam::Update`) | `-fno-expensive-optimizations` | part of the views' file with chunk_60b and 61b (below); with the flag on, `ang` takes `$a2` instead of `$a1`, and its store then shares a tail with another branch's |
| chunk_52 (the display, `-G0`) | `-fexceptions`, no M | `Display::Display`'s cleanup; M hoists `Display::DrawAreas`'s `%hi(gDisplay)` out of its loop (at `-G0` no small declaration helps) |
| chunk_74b (the timer, `-G0`) | `-fconserve-space` | most likely every file's (the original's uninitialized globals were commons, docs/data_map.md "The users counts"), moved to file by file: with it `Timer gTimer;` is a common built under GCC's sentry by the file's static initializer and finalizer, the original's `if (++__sngTimer == 1)`; a file still defining its objects as storage gives other code with it |
| the display table (displaytable) | `-fconserve-space` | as the timer's: `DisplayTable gDisplayTable;` a common built under its sentry (`__sngDisplayTable`) by GCC's `_GLOBAL_.I.__13DisplayHolderiiiii`; the commons, in psylink's order (docs/data_map.md, "The users counts"), give the original's `gUnreadDisplayBuffer`, sentry, table |
| the HUD (hud), the module runner (modulerunner) | `-fconserve-space` (and `-G1024`) | as the timer's: `HudTextPool gHudTextObjects;`, `HudSprite gHudSprites[4];` and `ModuleRunner gMr3ModuleRunner;` commons built under their sentries by GCC's static initializers (the texts and the runner destroyed by its finalizers); their commons in psylink's order of their names (docs/data_map.md, ".bss"); the module runner's `-G1024` (and main's) makes `gMr3ModuleRunner`'s address one `la`, as the `int` alias `gModuleRunnerS` did |
| chunk_72b (the memory card's glyph, `-G0`) | `-fno-cse-follow-jumps -fno-cse-skip-blocks` | the rest of the card's file (chunk_72c, 73) changes with them. `Card::CharToSjis` sets `range = 0` at its start and again for a digit; CSE following the jumps drops the second, the original keeps it |

And two settings of maspsx's that aren't the compiler's: the memory card's
file (chunk_72b, 72c, 73) has ASPSX's division checks where the rest of the
game has none (`--div-no-checks`), and chunk_33's and 73's jump tables are
aligned by hand (their `.rodata` starts 4 bytes off 8). Each file's
`--small-externs` (the externs it reaches through `$gp`, `langimg.<chunk>_SMALL`)
is per file too: ASPSX learnt a symbol's size as it went, and one list for the
whole game changes 35 objects.

The survey (`tools/flagtest.py` on every source, before chunk_71 joined chunk_70b, chunk_02c and 02d joined chunk_02a and chunk_54c matched with split addresses):

| File | none | M | W | M W | +`-fno-gcse` | +`-mno-split-addresses` | +`-fno-expensive-optimizations` | +`-fno-cse-follow-jumps` | +`-G1024` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| the sound engine's chunk_00 | 30 | 30 | 30 | 30 | 27 | 30 | 31 | 30 | yes |
| the sound engine's chunk_01 (-G0) | 5 + data | 5 + data | 5 | 5 | 31 | yes | 31 | 5 | yes |
| chunk_02 | 3 | yes | 3 | yes | 2 | 1 | 1 | yes | yes |
| chunk_02a | 1 | 1 | 1 | 1 | 7 | yes | 1 | 1 | yes |
| chunk_02c | yes | yes | yes | yes | yes | 1 | yes | yes | yes |
| chunk_02d | 2 | 2 | 2 | 2 | 28 | yes | 4 | 25 | 1 |
| chunk_03 | 53 | yes | 53 | yes | 54 | 52 + data | 57 + data | 27 | yes |
| chunk_07 | 19 | yes | 19 | yes | 19 | 1 | 9 | yes | yes |
| chunk_08 | yes | yes | yes | yes | 3 | 1 | 3 | 3 | yes |
| chunk_09 | 67 + data | 3 + data | 67 + data | yes | 63 + data | 15 | 75 + data | 65 + data | yes |
| chunk_17b | 6 | yes | 6 | yes | 9 | 6 | 10 | 9 | yes |
| chunk_18 | 72 + data | 4 + data | 72 + data | yes | 72 + data | 64 + data | 44 + data | 72 + data | 16 + data |
| chunk_22b | 1 + data | 1 + data | 1 | 1 | yes | 1 | 1 | 1 | 1 |
| chunk_23 | 2 + data | 2 + data | yes | yes | 5 | 5 | yes | yes | yes |
| chunk_24 | 19 + data | 8 + data | 15 | yes | 19 | 33 | 9 | 18 | 26 |
| chunk_26 | yes | yes | yes | yes | 13 | 14 + data | yes | yes | yes |
| chunk_27 | 3 + data | 3 + data | 1 | yes | 9 | 13 | 1 | yes | 12 |
| chunk_27a | 4 | yes | 4 | yes | 9 | 1 | 11 | yes | yes |
| chunk_29 | 2 + data | 1 + data | 1 | yes | 13 + data | 15 + data | 12 + data | 10 + data | 1 |
| chunk_30 | 1 | yes | 1 | yes | 19 + data | 7 + data | 6 | 1 | yes |
| chunk_31 | 18 + data | yes | 18 + data | yes | 18 + data | 17 + data | 3 | 15 + data | yes |
| chunk_32 | 7 | yes | 7 | yes | 11 + data | 11 + data | 8 | 2 | yes |
| chunk_33 | 7 + data | 2 + data | 6 + data | yes | 12 + data | 16 + data | 1 | yes | yes |
| chunk_34 | 7 | yes | 7 | yes | 8 | 8 | 7 | 8 | yes |
| chunk_35 | 10 + data | 3 + data | 9 + data | yes | 11 + data | 4 + data | 2 | 4 | yes |
| chunk_36 | yes | yes | yes | yes | 3 | 3 | 3 | 1 | yes |
| chunk_36b | 1 | 1 | 1 | 1 | yes | 1 | 1 | 1 | 1 |
| chunk_36c | 10 + data | yes | 10 + data | yes | 15 + data | 16 + data | 16 + data | 15 + data | 1 |
| chunk_37b | 6 + data | 1 + data | 6 | yes | 5 | 5 | 3 | 5 | 1 |
| chunk_38 | 33 + data | 1 + data | 33 | yes | 45 + data | 41 + data | 42 | 17 | 1 |
| chunk_41 | 3 + data | yes | 3 + data | yes | yes | 3 + data | 7 + data | yes | yes |
| chunk_42 | 12 + data | yes | 12 + data | yes | 16 + data | 13 + data | 15 + data | 16 + data | yes |
| chunk_44 | yes | yes | yes | yes | yes | yes | 1 | yes | yes |
| chunk_44b (-G0) | yes | yes | yes | yes | 2 | 5 | yes | yes | 5 + data |
| chunk_45b | 1 | 1 | 1 | 1 | yes | 1 | 1 | 1 | 1 |
| chunk_45c | 2 + data | 2 + data | yes | yes | 35 | 35 | 31 | 1 | yes |
| chunk_46 | data | data | yes | yes | 11 | 16 | 13 | 7 | yes |
| chunk_46b | 1 | yes | 1 | yes | 6 | 5 | 6 | yes | yes |
| chunk_48 | 19 + data | yes | 19 + data | yes | 19 + data | 16 + data | 9 | 20 + data | yes |
| chunk_51 | yes | yes | yes | yes | 12 | yes | 19 | yes | yes |
| chunk_52 (-G0) | 10 | 10 | 10 | 10 | 10 | 13 | 10 | 10 | 11 + data |
| chunk_52a | 22 | yes | 22 | yes | 9 | 23 | 20 | 1 | yes |
| chunk_54c | 11 | 11 | 11 | 11 | 2 | 11 | 11 | 11 | 11 |
| chunk_55 | 16 | yes | 16 | yes | 16 | 13 | 16 | yes | yes |
| chunk_56 | 7 + data | 1 + data | 7 | yes | 25 + data | 20 + data | 5 | 18 | 1 |
| chunk_57 | 14 + data | 4 + data | 12 + data | yes | 21 + data | 22 + data | 22 + data | 13 + data | 5 + data |
| chunk_58 | 27 + data | yes | 27 + data | yes | 22 + data | 20 + data | 23 + data | yes | 1 |
| chunk_60b | 2 + data | data | 2 | yes | 21 | yes | 15 | yes | yes |
| chunk_61 | 1 | 1 | 1 | 1 | 2 | 1 | yes | 1 | 1 |
| chunk_61b | yes | yes | yes | yes | 2 | yes | 1 | yes | yes |
| chunk_61c | 7 | yes | 7 | yes | yes | yes | 6 | yes | yes |
| chunk_62 | 30 | yes | 30 | yes | 23 | 30 | 31 | 11 | yes |
| chunk_65 | 46 + data | yes | 46 + data | yes | 46 + data | 47 + data | 49 + data | 36 | 1 |
| chunk_67 | yes | yes | yes | yes | 21 + data | 24 + data | 23 | 21 + data | yes |
| chunk_68b | 9 + data | 1 + data | 9 | yes | 9 | 10 | 7 | 9 | yes |
| chunk_69 | 6 + data | 6 + data | yes | yes | 26 + data | 29 + data | 27 + data | 6 | 27 + data |
| chunk_70b | yes | yes | yes | yes | 2 + data | 35 + data | 21 + data | 34 + data | yes |
| chunk_71 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | yes | 2 |
| chunk_71b (-G0) | yes | yes | 2 + data | 2 + data | 2 + data | 21 + data | 19 + data | 2 + data | 36 + data |
| chunk_72 | yes | yes | yes | yes | yes | 4 | yes | yes | yes |
| chunk_72b (-G0) | 1 | 1 | 1 + data | 1 + data | 1 + data | 1 + data | 1 + data | 1 + data | 1 + data |
| chunk_72c (-G0) | yes | yes | yes | yes | 2 + data | 17 + data | 2 + data | 2 + data | yes |
| chunk_72d (-G0) | 5 | yes | 5 + data | 1 + data | 2 + data | 10 + data | 2 + data | 1 + data | 14 + data |
| chunk_72e | yes | yes | yes | yes | yes | yes | yes | yes | yes |
| chunk_73 (-G0) | yes | yes | 1 + data | 1 + data | 11 + data | 15 + data | 13 + data | 11 + data | 17 + data |
| chunk_74 | yes | yes | yes | yes | 1 | yes | yes | 1 | yes |
| chunk_74b (-G0) | yes | yes | yes | yes | 1 | 8 | 1 | yes | 11 + data |
| chunk_74c (-G0) | 16 | yes | 16 | yes | 1 | 16 | 11 | 1 | 29 + data |
| canim | 21 | yes | 21 | yes | 23 | 25 | 18 | 23 | yes |
| cockpit | yes | yes | yes | yes | 3 | 7 | 5 | 6 | yes |
| hud | yes | yes | yes | yes | 22 | 32 | 36 | yes | yes |
| matches (of 71) | 19 | 42 | 21 | 56 | 9 | 10 | 8 | 23 | 44 |

## langimg, from chunk_00 to chunk_36c

Every game chunk here is GCC 2.91.66, built with the game's flags ("One
command line" above). A part that needs
other flags is a separate object: `-fno-gcse` (22b, 36b). A file's code reads its own
literals and tables (tools: the functions reading each data address, from
the linked ELF's `lui` pairs and `$gp` offsets), and a `.rodata` run used by
two chunks' functions joins them.

| Code | What | Data, .sbss | Evidence | Source |
| --- | --- | --- | --- | --- |
| 0x80011820-0x80013764 | the sound engine | 0x800C46F0-0x800C48D0; .sbss 0x800C9F48-0x800CA350 (the three old chunks' words interleave: one file's, defined after the old chunk_00c's code) | chunk_01's colours start the next file; 00d (the listener) reads none of this data, so its place is a guess | the sound engine sndengine.cpp (was chunk_00, 00b and 00c, built with split addresses: `SndEngine::SetOutput` takes its two tables small, so each address is one `la`), sndlistener.cpp (was chunk_00d) |
| 0x80013764-0x80014CB8 | the sound's handles | 0x800C48D0-0x800C4900 (the colours, `"Null handle"`) | colours | sndworld.cpp (`-G0`) |
| 0x80014CB8-0x80015798 | the CD audio | `.data`, `.bss` | its own build settings ("The CD audio", below) | cdaudio.cpp |
| 0x80015798-0x80015EAC | UiList | 0x800C4900-0x800C493C (`gFaceTextures`, then `gFarScaledObjects`) | before the Cobjet file's data, without colours: its own file or that file's head | uilist |
| 0x80015EAC-0x800188CC | CName, Cobjet and the matrix stack | 0x800C493C-0x800C4988 (the angles, the vtables of CobjetInterface, CobjetCameraMotion, CobjetLightMotion and Cobjet); .sbss 0x800CA350-0x800CA7D0 | the vtables; GCC's static initializer (`_GLOBAL_.I.__5CName`, -fconserve-space: the angles under their sentry, then the static matrix stack), the two synthesized destructors they point at, then `MatRotationSV`, a deferred inline (called only from 0x800162CC-0x800166A8, the old chunk_02b; the classes defined after its body, cobjetmotion.h, give that order) | cobjet (was chunk_02a, GCC 2.95.2 before, chunk_02b, chunk_02c, chunk_02d and chunk_03's head); since #1895 its head, `CName`'s 5 and `CNamed`'s constructor (to 0x80016000, no data), is cname, with its flags and `_SMALL` list; the static initializer is then named after `Cobjet::Cobjet` (`_GLOBAL_.I.__6Cobjet`). The rest can't be cut: Cobjet's vtable, the tables' order and the `Matrix::Rotation` copy bind it |
| 0x800188CC-0x8001F10C | the texts, sequences, dashboard, collisions, track, frustum | `.rodata` 0x800B7298-0x800B72D8 (chunk_03's jump tables); 0x800C4988 (03), 0x800C498C (04); .sbss 0x800CA7D0-0x800CA960 | its static initializer and finalizer (GCC's, `-fconserve-space`, for `gFrustum`) end the file; nothing before it marks a file's end or start (no static initializer, inline copy or colours, and none of chunk_03 to 05 has `.sbss` of its own), and each family runs across the old 8 KB cuts: `Seq::Start` ends chunk_03 and `Seq::Step` starts chunk_04, `Track::HasGates` ends chunk_04 and `Track::Reset` starts chunk_05, `Frustum::SetView` ends chunk_05 and `Frustum::Setup` starts chunk_06. All four build with `-fmove-all-movables -fwritable-strings` (chunk_05 and 06 had only the first: the second changes nothing there). One file, as the old chunk_58 to 60 are | six objects since #1895, each family's data being in their order: cobjettext (to 0x80019578, the jump tables and `gBlinkTime`), seq (to 0x80019F0C), dashboard (to 0x8001A62C, its string), collision (to 0x8001B6B4), track (to 0x8001D108), frustum (with the static initializer and finalizer, now `_GLOBAL_.I.__7Frustum`/`_GLOBAL_.D.__7Frustum` after the file's first global; was chunk_03's tail, from `CobjetText::Align`, chunk_04, chunk_05 and chunk_06's head) |
| 0x8001F10C-0x80021154 | particles and skid marks | 0x800C4994-0x800C4D18; .sbss 0x800CA960-0x800CAB68 | its static initializer (GCC's, `-fconserve-space`, for `gRandomFractions`), then `SVector::FromVector` (0x80021138) (a deferred inline) | particle (was chunk_06's tail, chunk_07, 07b and 07c), split addresses and `-fmove-all-movables` |
| 0x80021154-0x80022D20 | the rider's animation | none | ends with `MatRotationSV` (0x80022CD4) and `SVector::FromVector` (0x80022D04), deferred inlines called from 0x80022338-0x80022564 | rider (was chunk_08's head; split addresses: `RiderState::AnimRide` changes without them) |
| 0x80022D20-0x8002320C | vectors (`VecPerpY`, ..., `Vector3::ScaleToLength`) | none | after the rider's deferred inlines; no data, so the file boundaries from here to the bike's vtable are a choice (one object until #1895: nothing marks a file's end or start there). `Vector3::TurnLimited` takes the eight arguments the bike passes (the last two unused) | vector3 (was chunk_08's tail, chunk_08b's head), split addresses and `-fmove-all-movables -fwritable-strings`, bike's flags |
| 0x8002320C-0x80024064 | the motor (`Motor::Init` to `Motor::SimAccel`) | none (it reads `gGameState`'s options) | its functions run across the old 8 KB cut at 0x800236F0 (`Motor::Torque` ends the old chunk_08b, `Motor::SpeedToRpm` starts chunk_09); the old chunk_08b builds with the bike file's flags | motor (was chunk_08b's tail and chunk_09's head), bike's flags |
| 0x80024064-0x80033D4C | the bike (CobjetMotoHumain) | `.rodata` 0x800B72D8-0x800B72F0 (chunk_15's); 0x800C4D18-0x800C4D78 (chunk_11's tables, chunk_14's, CobjetMotoHumain's vtable last) | the vtable (its constructor and destructor chunk_09's) after chunk_14's data; ends with `MatRotationSV` (0x80033D1C), a deferred inline called from 0x80024380-0x80024400 (the old chunk_10) | bike (was chunk_09 to chunk_12, chunk_12b, and chunk_12c to chunk_16 and chunk_17's head, `CobjetMotoHumain::UpdateObject`), split addresses and `-fmove-all-movables -fwritable-strings` |
| 0x80033D4C-0x80034A38 | the cockpit | 0x800C4D78 (`gCockpitBlink`) | after `MatRotationSV` (0x80033D1C); ends with `MatRotationSV` (0x80034A08), called from 0x800342F4 | cockpit (was chunk_17's middle) |
| 0x80034A38-0x80034D14 | the track's visibility (TrackVisSection, TrackVis, TrackVisGrid) | none | after `MatRotationSV` (0x80034A08); no data, so its own object is a choice (#1895) | trackvis (was chunk_17's tail) |
| 0x80034D14-0x80037318 | crashed bodies, chunk_18's head | none | ends with `MatRotationSV` (0x800372E8), called from 0x80035AA0-0x80036A30 | crashbody (was chunk_17's tail and chunk_18's head; chunk_18 matches with chunk_17's `-fwritable-strings`) |
| 0x80037318-0x8003FF70 | controls, widgets, pages, the scene, the scene's records, its script bindings and CModule | 0x800C4D7C-0x800C4F70 (CModule's vtable last); `.rodata` 0x800B72F0-0x800B748C | starts after `MatRotationSV` (0x800372E8), the end of the file before; the vtable ends it. Nothing between marks a file's end or start (no static initializer, inline copy or colours), and the families run across every old 8 KB cut: `ControlListStep`/`Widget::ControlsPress` (chunk_18/19), `WidgetList::FocusNext`/`WidgetList::FocusPrev` (19/20), `Scene::Begin`/`Scene::SetState` (20/21), `Scene::BackKey`/`Scene::Disp` (21/22), `Scene::GetKey`/`Scene::BindPages` (22/22b), `Scene::BindPages`/the script bindings (22b/23). Every part but chunk_22b builds with `-fmove-all-movables -fwritable-strings`. Three objects: chunk_22b needs `-fno-gcse` (below). The classes are three more (#1895): the controls and widgets (0x80037318-0x80039BD8, `.rodata` 0x800B72F0-0x800B7308, data 0x800C4D7C-0x800C4D86) and the pages (0x80039BD8-0x8003B47C, `.rodata` 0x800B7308-0x800B73C8, no data) before the scene; each one's `.rodata` ends with the zero word that puts the next one's jump tables on 8 | widget (controls, widgets, widget lists), scenepage (the pages), scene (was chunk_18's tail and chunk_19 to 22), scene_bind (the records), scene_module |
| 0x8003FF70-0x80044CC4 | the game menu | 0x800C4F70-0x800C54B8 (CModuleGameMenu's vtable last); .sbss 0x800CAB68-0x800CABC0 | its vtable: GCC writes a file's vtables together at its end, and CModuleKeep's follows the pad handlers | gamemenu |
| 0x80044CC4-0x80044FE8 | CModuleKeep | 0x800C54B8-0x800C56B0 (the game menu's pad handlers, then its vtable) | its vtable ends the data, GCC's destructor (it declares none) the code; cc1 `-G1024` (the vtable's address one `la` in its constructor; docs/decomp.md, "Vtables") | modulekeep (was the game menu's tail) |
| 0x80044FE8-0x800467B8 | the module runner | `.rodata` 0x800B748C-0x800B74D8 (two jump tables); no data; .sbss 0x800CABC0-0x800CAE90 | its static initializer and finalizer, GCC's (`_GLOBAL_.I.__12ModuleRunner`, sentry `__sngMr3ModuleRunner`); the `.rodata` run joins chunk_24's last five functions to chunk_26's | modulerunner (was chunk_24's tail and chunk_26's head) |
| 0x800467B8-0x80048A2C | CModuleMenu | 0x800C56B0-0x800C5CB8 | its constructor (chunk_26's tail) reads the data's first tables; CModuleMenu's vtable ends it, then GCC's copies of CobjetEnvMap's and CobjetVFonts' (the class table's), with their destructors at the file's end | modulemenu (was chunk_26's tail and chunk_27's head) |
| 0x80048A2C-0x80049B9C | CModuleMr3 | 0x800C5CB8-0x800C5F28 (the two small vtables, the menu's pad handlers and two bytes, which follow CModuleMenu's vtable; a word chunk_29 reads, `SkidMarks::s_instance` and `gRace` before the colours, then a word, CModuleMr3's vtable); .sbss 0x800CAE90-0x800CB1C0 (the replay paths, a pair of objects, their sentries) | colours; the vtable ends the data, its static initializer and finalizer, GCC's (`_GLOBAL_.I.__10CModuleMr3`), the code | modulemr3 (was chunk_27's tail, chunk_27b and chunk_28's head), split addresses and `-fmove-all-movables -fwritable-strings`; the three words before the colours are this file's (its first data, as the old chunk_27b defined them) |
| 0x80049B9C-0x8004C1BC | the race's texts and scales | `.rodata` 0x800B74D8-0x800B7570; 0x800C5F28-0x800C6518; .sbss 0x800CB1C0-0x800CB2F0 | the vtables at 0x800C6488 hold functions of chunk_28's tail and of chunk_29; GCC's static initializer (`gMr3ModuleSlots` under its sentry), then the deferred inlines, newest first: TrackMemBudget::Scale and Size (inline, defined after their callers), ModuleSlotsOwner's four inline virtuals, the class table's synthesized destructors | raceslots (was chunk_28's tail and chunk_29's head) |
| 0x8004C1BC-0x8004FE88 | the race's players | `.rodata` 0x800B7570-0x800B75B0; 0x800C6518-0x800C6714 (to the probes' offsets, the race kinds' flags and `TrackList::s_instance`, which chunk_31's head reads); .sbss 0x800CB2F0-0x800CB368 | chunk_29's tail reads chunk_30's `"NOTHING TO TRACK"`; ends with `MatRotationSV` (0x8004FE58), a deferred inline called only from chunk_30's code (0x8004CF8C-0x8004EB4C) | racecamera (was chunk_29's tail, chunk_30 and chunk_31's head) |
| 0x8004FE88-0x80051060 | the race (Race: times, places, seats, bikes, records, ranking) | `.rodata` 0x800B75B0-0x800B75E8 (its jump tables); 0x800C6714-0x800C6723 (its strings) | after `MatRotationSV` (0x8004FE58); the race entries' functions read none of its data (#1895) | race (was chunk_31's tail) |
| 0x80051060-0x80051A84 | the race entries (RaceEntry's cockpit, mode, team, box, path; then from 0x800514F4 its checkpoints, respawn and penalties) | 0x800C6724-0x800C675C (`gBoxCornerChannels`, then a string and a table nothing reads) | ends before chunk_32's colours; since #1895 one object with racedraw's head (RaceEntry's 6, which have no data: the two objects' code is contiguous and both build with `-G5956`) | raceentry (was chunk_31's tail and chunk_32's head) |
| 0x80051A84-0x8005215C | the race's script (`Mr3Script`) | `.rodata` 0x800B75E8-0x800B7674 (its jump tables) | its own object since #1895, with racedraw's flags and `_SMALL` list | mr3script (was chunk_32's) |
| 0x8005215C-0x800536F4 | the race's drawing (`CModuleMr3::Draw` to `CModuleMr3::DrawViewText`) | 0x800C675C-0x800C6770 (the colours, `gCheatBitsCounter`); .sbss 0x800CB368-0x800CB3A0 (the start lights, `gStartLights`, 0x34 bytes) | the colours | racedraw |
| 0x800536F4-... | ? | 0x800C6770-0x800C6818 | not one file with chunk_32, though both read 0x800CB368-0x800CB3A0 with `$gp`: built as one object, chunk_32's jump tables need 8-byte alignment from its `.rodata`'s start (0x800B75E8) and chunk_33's sit 4 bytes off that grid (its `--jtbl-align=2`), so their `.rodata` had two starts | raceframe |
| 0x800554E0-0x800593CC | ? | 0x800C6818-0x800C690C | not worked out | raceclock, racestep |
| 0x800593CC-0x8005C608 | the race's places, ghosts, texts | `.rodata` 0x800B76E8-0x800B7748 (two jump tables, one of each part); 0x800C690C-0x800C6AB8; .sbss 0x800CB3A0-0x800CB3C8 | chunk_37's `CModuleMr3::PlaceOnGrid` reads `"n_motoX"`, the last string before the next colours; the `.rodata` is one run; GCC's static initializer (`_GLOBAL_.I.StartIdle__10CModuleMr3`, sentry `__sngParticles`: `gParticles`), then `Matrix::Rotation` (race_rotation.h) | racing, raceend (`-fno-gcse`: with it chunk_36's three functions change, without it chunk_36b's one, so they stay objects of their own) and raceplaces (was chunk_36c and chunk_37's head; chunk_36c matches with chunk_37's `-fmove-all-movables -fwritable-strings`) |

Where two files' .sbss interleave (the sound engine's chunks), the object of
the last of them defines the run. 0x800CB368-0x800CB428 doesn't interleave once
the files are cut: `gRacePicAspects`, which the file above reads (`CModuleMr3::ShowPlace`), is
written by the next one's `CModuleMr3::PlacesLayout` and sits in its run.

### Parts built with other flags

One original file was compiled with one command line. Where a part of a
file (bounded by the markers above) needs a flag the rest can't take, either
it is another file or its C isn't the original's form (a declaration, a
temporary, an access written another way). Every part tested with the other
parts' flags (`tools/flagtest.py`):

| Part | Its flags | The file's others | Which it looks like |
| --- | --- | --- | --- |
| chunk_02c (`CobjetAngles::Cache`) | split addresses | chunk_02a and 02d unsplit (they changed with split addresses: `CobjetAngles::Clear`, `CobjetAngles::Cached`, `CobjetModel::DrawTree`) | the C's form: matched the other way, the whole file with split addresses, one object (chunk_02a). The three functions that wanted unsplit addresses reach the angle cache's tables and the matrix stack through small declarations of them (`gCobjetAngleObjectsSmall`, `gCobjetAnglesSmall`, `gCobjetMatrixStackSmall` in cobjet.h, as `CobjetAngles::Cache` already reached the angles): an entry's address is then one `la` after the index's load, as the original has it |
| chunk_02 (UiList) | split addresses (`FaceSetTexturePage` changes without) | the Cobjet file unsplit (split since) | another file: its data (0x800C4900-0x800C493C) comes before the Cobjet file's, without colours |
| chunk_06's tail (the particles: `Particles::Reset`, `Particles::Emit`, `Particles::Step`) | split addresses | chunk_07 and 07c unsplit (`SkidMarks::Cull` and the random table's initializer change with split) | the C's form: matched split, one object (chunk_07). The file builds at -G1024 (cc1; maspsx keeps -G8), so `SkidMarks::Cull`'s frustum and the static initializer's random table are small data, each address one `la` |
| chunk_07b (`SkidMarks::DrawSeen`) | split addresses, no `-fmove-all-movables` | chunk_07, 07c | the C's form: matched with the flag, its restart a loop made of a `goto` (loop.c hoisted `&p->m_marks` out of the `for (;;)`), one `do { } while (0)` fewer |
| chunk_12b (`CobjetMotoHumain::GroundDrag`) | `-fno-gcse` | the bike file: six of chunk_09's functions, 13 of the old chunk_10's, ... change with it | the C's form: matched with GCSE on, one object (chunk_09). The second test's flags read through `b->m_motor` again (PRE copies `mo` for it, the field's load stays), and `still`'s `b->m_29A = 0` before its read of the motor (a store kills the load for PRE) |
| chunk_22b (`Scene::BindPages`) | `-fno-gcse` | chunk_18 (the old 21 and 22) and 23 change with it | the C's form: inside the scene's file, from after `MatRotationSV` (0x800372E8) to CModule's vtable |
| chunk_27b (`CModuleMr3::Attach`) | unsplit addresses | chunk_27a, chunk_28 (CModuleMr3's file, from its colours to its static initializer) split | the C's form: matched split, one object (chunk_27a), `gFrustum` passed through its small alias (`(Frustum *)&gFrustumSmall`: one `la`) |
| chunk_36b (`CModuleMr3::EndUpdate`) | `-fno-gcse` | chunk_36's three functions and chunk_36c's change with it | the C's form if chunk_36 and 36b are the race places' file (they declare chunk_36c's strings); or chunk_34 to 36b are another file, which nothing marks. Still open: chunk_36 and 36b read none of the file's data (its `.rodata` jump tables, `.sdata` and `.sbss` are read by chunk_36c's functions only), so the data doesn't settle it |
| chunk_54c (the old chunk_54c, 54b and chunk_55's head) | `-fno-gcse` (and unsplit addresses before) | chunk_52a (split, GCSE on: nine of its functions change with `-fno-gcse`, 23 unsplit) | the C's form (one file, to its static initializer). With chunk_52a's flags, six of chunk_54c's functions differ in their code (`Model::DrawF3Env`, `Model::DrawF4Env`, `Model::DrawG3Env`, `Model::DrawG4Env`, `Model::DrawFT4Env`, `Model::DrawGT4Env`: the double-drawn quads, where GCSE takes `p = r2` and `r = p + 10` as one value and steps from the wrong copy) and two needed unsplit addresses (`Model::EnvMapUVs`, `EnvMap::SetMatrix`: the light's position, `gEnvMapLight`, as one `la`), which they don't with `gEnvMapLight` declared small (an `int`, as `gFrustumSmall`); the others only move |
| chunk_36b (`CModuleMr3::EndUpdate`) | `-fno-gcse` | chunk_36's three functions and chunk_36c's change with it | the C's form if chunk_36 and 36b are the race places' file (they declare chunk_36c's strings); or chunk_34 to 36b are another file, which nothing marks |
| chunk_71 (`RecordTable::Insert`, `RecordTable::SetOne`, then `Database::Load`) | `-fno-cse-follow-jumps` | chunk_70b (the card pages: twelve functions change with it) | the C's form: matched with the file's flags, one object (chunk_70b). `RecordTable::Insert`'s two searches are the same shape, a first compare and a do-while; with the ascending one written with `goto`s, CSE followed the jump into the descending one and reused the -1 test's value for its first compare |

The others in these files took the file's flags with no change (chunk_09
and the old chunk_10 and 12 were built unsplit: split addresses give the
same code; chunk_08 and the old chunk_11, 13 to 16 had no
`-fmove-all-movables` or `-fwritable-strings`, which change nothing there).

## langimg, from chunk_37b to chunk_74

Addresses are `.text`; data is the per-file `.sdata` unless said otherwise.
"Source" is the file that holds the code now.

| Code | What | Data, .sbss | Evidence | Source |
| --- | --- | --- | --- | --- |
| 0x8005C608-0x8005DB70 | the race module's start-up: `Race::LoadSounds`, `CModuleMr3::RaceInit`, ..., `CModuleMr3::Start` | 0x800C6AB8-0x800C6AE0 (the colours, `"BonusTrack"`, `"n_curmotoX"`, which `CModuleMr3::Start` reads); no `.rodata`; .sbss 0x800CB3C8-0x800CB410 (`gMr3Static`'s sentry, `gMr3Static`, `gRacePicAspects`, 8 bytes nothing reads) | starts after `Matrix::Rotation` (the end of the file before), ends with GCC's static finalizer and initializer (`_GLOBAL_.I.RaceLoadSounds__Fv`, sentry `__sngMr3Static`) | racesetup (was chunk_37's tail and chunk_38's head) |
| 0x8005DB70-0x80062E40 | the race: the bikes' set-up, replays, steps, tricks, crashes, `CModuleMr3::BikeDraw` | 0x800C6AE0-0x800C7644 (the colours to `"%s: %d PTS"`); .sbss 0x800CB410-0x800CB428 | ends with its static initializer (GCC's, `-fconserve-space`: the empty `gAnimListsSorted`, sentry `__sngAnimListsSorted`); the data was the old chunk_38, 39 and 40's (#1233) | racebikes |
| 0x80062E40-0x80064340 | a bike model's base class (`MotoBase::MotoBase`, its constructor; CobjetMotoHumain derives from it) | 0x800C7644-0x800C7684: the three speed tables (only `MotoBase::RevsFromSpeed` reads them) and the class's vtable | starts after the static initializer before; ends with `MatRotationSV` (0x80064310), a deferred inline called from 0x80063584 | motobase (was chunk_38's tail and chunk_41's head) |
| 0x80064340-0x8006976C | the derived class (`MotoAi::MotoAi`): the model and its motion | 0x800C7684-0x800C769C: its vtable; .sbss 0x800CB428-0x800CB478 (race.h's words, read here) | ends with `MatRotationSV` (0x8006973C), a deferred inline called from 0x80064428 and 0x80068F98; its vtable follows the base class's | motoai (was chunk_41's tail, chunk_42, chunk_43, chunk_44's head) |
| 0x8006976C-0x80069A28 | `MotorConfig::ApplySetup` | none | reads no global: its `-G0` build is the same, so it may be the rumble file's first function | motorsetup |
| 0x80069A28-0x80069F50 | the rumble (`-G0`) | `.data` 0x800B8788, `.bss` 0x800D11A8 | `-G0` | rumble |
| 0x80069F50-0x8006BB70 | the HUD | 0x800C769C-0x800C7764: the items' vtables; .sbss 0x800CB478-0x800CB5D0 | its static initializer and finalizer, GCC's (`_GLOBAL_.I.__7HudItem`), then the items' `IsUsed` (deferred inlines: only the vtables name them) | hud (was chunk_44c and chunk_45's head; chunk_45 matches with chunk_44c's `-fmove-all-movables`) |
| 0x8006BB70-0x8006BD78 | an eased value (`Ease::Ease`, `Ease::Reset`, `Ease::Step`) | none | after the HUD's last inline; called from many files, so not the HUD's inlines | ease (was chunk_45's tail and chunk_45b, built with chunk_45b's `-fno-gcse`) |
| 0x8006BD78-0x8006C750 | replay input (ReplayEvent, ReplayInput) | 0x800C7764 (`gReplayDesyncs`) | the classes' data is in their order, so each is its own object (#1895) | replayinput (was chunk_45c's head) |
| 0x8006C750-0x8006CC40 | the sound effects (Sfx) | 0x800C7768-0x800C7F8E (the sound names and banks, the volumes, `SceneSounds::s_sounds` among the effects' words, the reverbs) | | sfx (was chunk_45c) |
| 0x8006CC40-0x8006E054 | the scene's sounds | 0x800C7F90 (`SceneSounds::s_player`, the word `SceneSounds::Update` reads); .sbss 0x800CB5D0-0x800CB5D8 | the next file's colours start at 0x800C7F94 | scenesound (was chunk_45c's tail and chunk_46's head; all three match with chunk_46's `-fmove-all-movables`) |
| 0x8006E054-0x8006FC70 | the bikes' sounds | 0x800C7F94-0x800C8450 (the colours, the bike sounds' tables, their vtables); .sbss 0x800CB5D8-0x800CB850, `.bss` `gSndWorld` | colours; ends with `SfxStaticInit` | bikesound |
| 0x8006FC70-0x80070C10 | the replay paths (ReplayPath, ReplayHist) | `gReplayPathSpare`, a word nothing reads, after the vtables that end the file before | after the bike sounds' static initializer; called from chunk_28, 36, 37, 38 (not inlines) | replaypath (was chunk_46's tail, the old chunk_47's) |
| 0x80070C10-0x80071E1C | the track's points and sections (TrackPathPoint, TrackSection: the replay paths' file's last functions, 0x80070C10-0x8007142C), then the track's walks (TrackSections, `TrackPathPoint::Between`) | 0x800C8454-0x800C845C (`gTrackAroundGuard1`, `gTrackAroundGuard2`); .sbss 0x800CB850-0x800CB870 (the two normals) | its own object since #1895: the cars read none of its data, and the points' and sections' functions none at all | tracksections (was chunk_47's tail and chunk_48's head) |
| 0x80071E1C-0x80074510 | the Traffic mode's cars (TrafficCar, Traffic) | 0x800C845C-0x800C873C (the tables) | the old chunk_49 reads chunk_48's tables (`Traffic::s_patternCars`, which chunk_48 reads too); the animations' data starts right after them; both parts build with `-fmove-all-movables` | traffic (was chunk_48 and chunk_49) |
| 0x80074510-0x80077BE4 | the animations (Canim*) | 0x800C873C-0x800C885C (their vtables at the end); .sbss 0x800CB870-0x800CB88C (then a word of alignment) | four files, each with its vtables at its data's end (CanimBase's after the animation table and the object animated; CanimMoveCamera's and CanimMove's; CanimSide's; CanimVertex's): the second ends with `_._15CanimMoveCamera`, a synthesized destructor, which GCC writes only at a file's end (after `CanimMove::AngleNear`), and the third starts with `CanimSideKey::CanimSideKey`; the last ends with `SVector::FromVector` (0x80077BC8), a deferred inline called from 0x80077B4C. All build with chunk_50's `-fmove-all-movables` and `-G1024` for cc1 (a vtable's address one la, as CanimMoveCamera's constructor has them; chunk_49b had `-fno-rerun-cse-after-loop` too, chunk_51 `-fexceptions`: neither changes them) | canim, canimmove, canimside, canimvertex (was chunk_49b, chunk_50 and chunk_51's head) |
| 0x80077BE4-0x80079078 | the display table | 0x800C885C-0x800C88FC (ends with `_vt.11DisplayBase`); .sbss 0x800CB890-0x800CBC98 (0x400 bytes nothing reads, then `__sngDisplayTable` (its sentry), `gDisplayTable`; the unread array's owner is a guess: this file's, as the word before it is its start's alignment) | ends with GCC's static initializer (`_GLOBAL_.I.__13DisplayHolderiiiii` since the split: GCC names it after the file's first global); matches without `-fexceptions` | displaytable (was chunk_51's middle); since #1895 four objects, all with its flags and `_SMALL` list: sprite (to 0x80078244, `VrmTexture`, with the first 8 bytes of data, the text's mode and colour), camera (to 0x800789C4, `Camera`'s 6), displaybase (to 0x80078DA8, `DisplayBase`, with the rest of the `.sdata` to its vtable: `gCamera`, `gViewMatrix`, which the camera's code sets, are defined there in the original's order) and displaytable (`DisplayHolder`, `DisplayTable`, the `.sbss` and the static initializer) |
| 0x80079078-0x80079AE4 | the display (`_vt.7Display`, `Display*`): its constructor, destructor, set-up, environments, callbacks and frame (`-G0`) | `_vt.7Display`, `.rodata` 0x800B77E0-0x800B7858 (every other vtable is per-file data); `.data` 0x800B8868 | starts after `DisplayTableStaticInit`; the vtable names `Display::~Display` and `Display::Setup` with the old chunk_52's functions, and chunk_51's `.rodata` was only that vtable; `Display::Display` to `Display::Setup` come out the same at `-G0`, and chunk_52 the same with `-fexceptions` (`Display::Display`'s cleanup needs it) | display (was chunk_51's tail and chunk_52) |
| 0x80079AE4-0x8007F2AC | the drawing code: meshes and faces through the GTE, by kind of primitive | 0x800C88FC-0x800C89D0 (the drawing loops by kind, the UVs' and colour's words); .sbss 0x800CBC98-0x800CBCD8 (the static initializer's sentry, then on 8 the environment map `gEnvMap`: read by this file's code, not the fonts') | `-G8` after the `-G0` file; ends with GCC's static initializer (`_GLOBAL_.I.ModelApplyColour__FPUcUi` in our build, was chunk_55's first function). No one set of flags builds it: the old chunk_53 and 54 change with `-fno-gcse`, which chunk_54c needs, and chunk_52a, 53 and 54 with unsplit addresses, which chunk_54b needs. Two objects: `-fmove-all-movables` for the first, `-fmove-all-movables -fno-gcse -mno-split-addresses` for the rest (neither of 54c and 54b changes with the other's flag) | draw (was chunk_52a, 52b, 53, 54), draw_env (was chunk_54c and 54b to `EnvMap::SetMatrix`) and draw_colour (`Model::ApplyColour`, then `gEnvMap` and its static initializer, was chunk_55's head). draw_colour is built without the first scheduling pass (`-fno-schedule-insns`): Model::ApplyColour computes its 15-bit colour in source order (red, green, blue, then the two ors), which that pass interleaves whatever the C's form (statement orders, one expression, temporaries, types, the colour in the loop, the permuter); with the flag its C matches with no barrier. Every other function of the drawing code changes with the flag (EnvMap::SetMatrix 89 instructions, Model::EnvMapUVs 86), so the boundary is at Model::ApplyColour, the file's last function. gEnvMap comes with it: GCC emits the static initializer at its object's end, and in the original it follows Model::ApplyColour. In link order the data is laid out as the one file's was (draw_env has no .sbss of its own; the sentry and the map are draw_colour's), and the constructor list keeps its 19 initializers |
| 0x8007F2AC-0x8008106C | the fonts | 0x800C89D0-0x800C89F4; .sbss 0x800CBCD8-0x800CBCE0 (`Font::s_box`) | after the static initializer; the race panel's data follows its own | font (without its first function now) |
| 0x8008106C-0x80081330 | the fonts' table (KeyTable): the fonts' file's last functions, then the race panel's first three | none | no data, so where the two files end and start around it is a choice (#1895) | keytable (was font's tail and racepanel's head) |
| 0x80081330-0x8008142C | the kerning tables' lookup (`KernTable::Get`) | none | no data, nor the next two: their own objects are a choice (#1895) | kerntable (was chunk_56's head) |
| 0x8008142C-0x80081A78 | the models' meshes (ModelCells, ModelMesh) | none | | mesh |
| 0x80081A78-0x8008264C | shadows (Shadow) | none | | shadow |
| 0x8008264C-0x800831BC | the race panel | 0x800C89F4-0x800C8B44 (`RacePanel::s_instance`, ..., `gDashboardDef`, `gTrackSpeedLimits`, its strings: globals the next file reads too); `.rodata` 0x800B7858-0x800B789C | its `.rodata` ends where the next file's jump table starts, 4 bytes off 8: GCC puts each jump table on 8 within its file (what splat warned of as "not aligned properly file-wise"), so the two aren't one object, though the data interleaves | racepanel |
| 0x800831BC-0x80084E1C | the race HUD: RaceGap, TrickMsg, HudLayout, HudContext, then `CModuleMr3::ProgressGaugeDraw`, `Dashboard::Show`, `CModuleMr3::DrawPauseText` | 0x800C8B44-0x800C8B56 (its strings); `.rodata` 0x800B789C-0x800B78E8 (its jump tables, 0x20 apart, `gDashboardRodataPad`); .sbss 0x800CBCE0-0x800CBD68 (`gDashboard`, `gHudContext`, the gauge's ends, the race panel's list, the fonts) | the old chunk_57 and chunk_58's head, one object until #1895: the four parts' data is in their order, so each is its own object. The `.sbss` is in its first declarations' order, so racehud.cpp includes dashboard.h first (gDashboard before racehud.h's gHudContext) | racehud |
| 0x80084E1C-0x80085888 | the map's markers (MapMarker) | 0x800C8B58-0x800C8BAC (the distances' shifts and the map's tables, which only its code reads); .sbss 0x800CBD68-0x800CBDB8 (`gMapMarkers`) | | mapmarker |
| 0x80085888-0x80086350 | the start lights (StartLights) | 0x800C8BAC-0x800C8C0C (the steps' lengths, the HUD box's colours) | | startlights |
| 0x80086350-0x80086A38 | the pictures (Mr3Pic), then `DashboardStaticInit` | .sbss 0x800CBDB8-0x800CBDC0 (`gLevelRoot21`, a word nothing reads) | ends with `DashboardStaticInit`, the four files' static initializer (it clears gHudContext and sets gDashboard up), which ends the original's object and so stays here; all parts build with the same flags | mr3pic |
| 0x80086A38-0x800897C0 | the texts' lookup (`Texts::Get`) and a picture's decoding, the screens' list (`ScreenList*`), the lens, the packets and the ordering tables' base class (`OtBufferBase*`) | 0x800C8C0C-0x800C8D0C (the texts, the languages' names, `D_800C8C60`, `gModels`, the packets' words, then OtBufferBase's vtable, which ends it); `.rodata` 0x800B78E8-0x800B78FC (`ScreenList::SetLayout`'s jump table); no .sbss | starts after the dashboard's static initializer; the vtables end its data and the colours at 0x800C8D0C start the next file's. The parts call each other (the list's screens are made with chunk_60's `LensSetup` and deleted with its `Screen::Delete`; chunk_58's `WorkBuf::Rgb24To15` decodes for chunk_59's `WorkBuf::DecodePicture`), and all three build with `-fmove-all-movables -fwritable-strings`. Nothing in it marks a file's end or start (no static initializer, inline copy or colours), but `TrackMap::Draw` reads `gPacketNext` with `lui` where the ordering tables' code reads it with `$gp` (one of the file's small externs), so `Texts::Get`, `TrackMap::Init` and `TrackMap::Draw` are trackmap.cpp, linked before screenlist.cpp with the same flags (#1617). chunk_58's part reads `gPacketNext` with `lui` and the ordering tables' code with `$gp`, as chunk_60 already mixed them (`OtBuffer::Clear`): a second name | screenlist (was chunk_58's tail, chunk_59, chunk_60's head); since #1895 four objects, all with its flags and `_SMALL` list: workbuf (0x80086E68-0x8008784C, `WorkBuf`, with the texts and the languages' names), models (to 0x800879D4, `Mr3Static`, `ModelTable::SetZScales`, `gModels`), screenlist (to 0x80089508, `ScreenList`, with `Screen::Delete` and `CameraLens::Setup` at its end, where the original has them), otbufferbase (to 0x800897C0, `OtBufferBase`, with the packets' words and its vtable): none reads another's literals or statics |
| 0x800897C0-0x80089950 | the ordering tables that allocate theirs (`OtBuffer`: its constructor, `SetSize`, `Clear`, GCC's destructor) | 0x800C8CC4-0x800C8D0C (`_vt.8OtBuffer`, GCC's); .sbss 0x800CBDC0-0x800CBDC8 (`gOt`, `gOtBuffer`) | a file of its own: the original's two vtables are the base's then OtBuffer's, which GCC writes the other way round in one file, and each ends a file's data here; `OtBuffer::Clear` reads `gPacketNext` with `lui` (not one of its small globals) where screenlist.cpp's packet functions use `$gp` | otbuffer (was chunk_60's ordering tables, with screenlist) |
| 0x80089950-0x8008C7E8 | the views: three pools of items, the holders CModuleMr3's static initializer constructs (`WorldView::WorldView`), `WorldView::Draw` and what it calls (the old chunk_60c, chunk_61), the trackers chunk_30 calls | 0x800C8D0C-0x800C8D34 (the colours, `"C.LOISEL"`, the views' settings, which only `WorldView::Draw` reads); .sbss 0x800CBDC8-0x800CBE58 (61's and 61b's interleaved) | the colours; ends with its static initializer (GCC's, worldview_end.cpp: the camera's vectors' sentries); `WorldView::Draw` calls chunk_60c's and chunk_61's functions. Two of the pools' functions are the same code (`PiecePool::PiecePool`, `NodePool::NodePool`), but both are called by `WorldView::WorldView`, so they aren't one inline's copies in two files. Three objects for their flags: chunk_61's `TrackCam::Update` needs `-fno-expensive-optimizations`, which changes eleven functions of chunk_60's tail, chunk_60c's `WorldView::MakePackets` and chunk_61b's `TrackCamAtPoint`; the rest build with `-fmove-all-movables -fwritable-strings` | worldview (was chunk_60's tail, chunk_60b, chunk_60c), src/langimg/worldview_draw.s (the four strip drawers, hand-written: their own object between worldview's and worldview_cam's), worldview_cam, worldview_end (to `WorldViewStaticInit`) |
| 0x8008C7E8-0x8008D168 | the layers (`SceneLayer::SetTiles` to `SceneLayer::Fade`, called from the scene's code), a mesh face (`MeshFace::Quad`, `MeshFace::SetPoints`, called by the race panel), the copies the poses use (`Pose::CopyPositions` to `Pose::ClearAngles`, called by `Pose::CopyFrom`) | none | after the static initializer that ends the file before; no data and no marker: a file (or files) of its own, or the animations' file's head | scenelayer (was chunk_61b's tail); since #1895 three objects, all `-G1024` with its `_SMALL` list: scenelayer (to 0x8008D05C), meshface (`MeshFace::Quad`, `MeshFace::SetPoints`, to 0x8008D0CC) and pose (the four copies) |
| 0x8008D168-0x80092918 | the animations: bones, poses, drawing by kind, bounds, tracks | 0x800C8D34-0x800C8D44 (`gAnimDrawByKind`); .sbss 0x800CBE58-0x800CBE6C | `gAnimDrawByKind` names chunk_62's `Anim::DrawKind0` and chunk_63's `Anim::DrawKind1`; ends with `PoseStaticInit` (static initializer), then `MatRotationSV` (0x800928CC) (called from chunk_64's `Anim::PoseMatrices`) and `SVector::FromVector` (from `PoseStaticInit`), deferred inlines; all three build with `-fmove-all-movables` | anim (was chunk_62, 63, chunk_64's head); since #1895 its head, `AnimChannel`'s tree, IK and offset with `SquaredLength3`, `Length3`, `SqrtRound` (to 0x8008E0C4, no data), is animchannel, with its flags and `_SMALL` list. Nothing after `Anim`'s code can be cut off: the copies of `Matrix::Rotation` and `SVector::FromVector` end the file, and `Anim::PoseMatrices` and `PoseStaticInit` call them |
| 0x80092918-0x80097128? | the backdrop, the renderer, the world, the screens, VRAM banks, the CD volume, bit streams, planes | 0x800C8D44-0x800C8D98 (the colours to `gVrm`); `.rodata` 0x800B78FC-0x800B7944; .sbss 0x800CBE6C-0x800CBE90 (five words nothing reads, whose owner is a guess, then the VRAM bank's entries) | starts after the deferred inlines that end the animations' file, the colours start its data; the old chunk_64's tail (`Backdrop::Matrix`, `ClipPolygonPlane`, `Backdrop::DrawFace`) has no data of its own and `Backdrop::Draw` calls it; both build with `-fmove-all-movables`. Its end is open: chunk_67's jump table is 0x48 bytes after its first (on 8 from it), and chunk_67's data follows its own | render (was chunk_64's tail and chunk_65's head, to `RenderVertex::MidVertex`; it defines the data from the colours to the subdivision's tables); its hand-written `ClipPolygonPlane`, between `Backdrop::Matrix` and `Backdrop::DrawFace`, is src/langimg/clip_polygon_plane.s, assembled in its place. Then render_vertex (`RenderVertex::ProjectVertex` alone, built with `-fno-delayed-branch`: its return's slot is empty after a plain store, docs/decomp.md) and render_world (the rest of chunk_65 and chunk_66 to `Vrm::Free`, with the data from `KernTables::s_instance` to `gVrm` and no colours of its own; `-G1024`, so `gFrustum.m_far` is one `lw` as the original's; since #1895 three objects with its flags and `_SMALL` list: render_world (0x800946D0-0x80095684, to `NameList::Find`), screen (to 0x80096240, `Screen`'s 24) and vrm (to 0x800963E8, `Vrm`'s 3, with all of the object's data, read by the other two as externs)), cd (the CD volume: its `.rodata` `gCdRootPath` and its `.bss`, at -G8: at -G1024 the 131-byte `gCdPath` would be small data and `Cd::ReadVolume` changes), bitstream and plane: in link order the C objects' data is laid out as the one file's was |
| 0x80097128?-0x80099F2C | the script's evaluator (`ScriptEval`), 64-bit division and square roots, matrices, quaternions, the random numbers, the vectors' operators | 0x800C8D98-0x800C8DBC (the random seed); `.rodata` 0x800B7944-0x800B7990 (`ScriptEval`'s jump table) | the old chunk_67 and chunk_68's head are one family cut at 8 KB (`VecSetLength` ends chunk_67 and `VecSetLength64`, the same code for 64-bit lengths, starts chunk_68), with no marker between them; both build with no flags. It ends before `main`, whose file's data (the heap's sizes) follows the seed. Its start is open: its jump table is on 8 from chunk_65's first (0x48 bytes on) and its data follows chunk_65's | script (`Script::Eval`, `Game::InitHook`; to 0x80097944, with the jump table), matrix (to 0x80098968: `MathDiv64` to `MathSqrt64`, Matrix, `Vector3::RotateGte`), quaternion (to 0x80098CE4), random (to 0x80098DD4), vecmath (the vectors, with the file's data, the seeds): #1895, the classes' parts read no data of the others' but the seeds, which stay where they are (was chunk_67 and chunk_68's head) |
| 0x80099F2C-0x8009B17C | `main` (which LIBSN's startup calls), the settings copied out, the HUD's graphs, menu handlers (`ConfigPage::Start`, ..., `StandPage::CurveDraw`, in the menus' tables) | 0x800C8DBC-0x800C92CC (a seed, a word of chunk_71's, `_ramsize` and `_stacksize`, a word chunk_27 reads, the layouts and their table, `StandPage::s_instance`, `"%d"`); .sbss 0x800CBE90-0x800CBE98 (two words the modules set and nothing reads; a guess) | `main` and the heap's sizes LIBSN reads (`_ramsize`, `_stacksize`) are a program's main file's. Flags don't tell it from the vectors' file: chunk_67 builds the same with `-fmove-all-movables -fwritable-strings`. Its end is open: its handlers are bound in the menus' tables like chunk_69's, and `"%d"` (0x800C92C8) is read by both | main (was chunk_68's tail) |
| 0x8009B17C-0x8009D7A0 | the menus' pages (gear ratios, the pit stand, the championship, the first page, the cheats), the start page, the menus' bindings and the settings' table | 0x800C92CC-0x800C9BF8 (chunk_69's tables and strings, `gMenuBindings` and `gOptionBindings` among them, then the bindings' names and the tables `gMenuHooks`, `gMenuActions`, `gMenuCallbacks`, the options', then the settings' table's strings); `.rodata` 0x800B7990-0x800B79A4 (`StartPage::CheatKey`'s jump table); .sbss 0x800CBE98-0x800CBF18 (`gMenuData`) | ends with its static initializer (GCC's, `-fconserve-space`: `gMenuData`, its pages variables, under the sentry `__sngMenuData`); `gMenuBindings` and `gOptionBindings`, which chunk_70's binding functions read (with chunk_24 and chunk_27), are defined among chunk_69's data; both parts build with `-fmove-all-movables -fwritable-strings`. chunk_70's first jump table (0x800B79A4) is 4 bytes off 8 from chunk_69's, but it is the card pages' (`CardTask::StartupUpdate`), after the static initializer | menupages (was chunk_69 and chunk_70's head) |
| 0x8009D7A0-0x8009F2C8 | the memory card's pages (the start-up demo, loading, saving, the gauge, the bikes' page), then the save page's handlers | 0x800C9BF8-0x800C9CD8 (the card pages' words, `"MRWT"`, `"MOTOS"`, the card task's messages); `.rodata` 0x800B79A4-0x800B7B08 (five jump tables, all 4 off 8) | starts after the menus' static initializer. Each card page's step (`CardTask::LoadUpdate`, `CardTask::SaveUpdate`) is followed by its page's handlers (`CardTask::LoadOpen` to `CardTask::LoadDraw`; `CardTask::SaveOpen` to `CardTask::SaveDraw`, which is `CardTask::LoadDraw`'s code), and the save page's run across the old 8 KB cut at 0x8009F180 (`CardTask::SaveUpdate` ended the old chunk_70b, `CardTask::SaveOpen` started chunk_71); nothing marks a file's end or start in between. Every function builds with `-fmove-all-movables -fwritable-strings` too | cardpages (was chunk_70's tail and chunk_71's head); since #1895 the original object is four: cardpages, optionpages, worldpage, database, each with its flags (`-G5956`) and `_SMALL` list. `MotosPage`'s handlers stay among the card task's |
| 0x8009F2C8-0x8009F82C | the screen position, sound and option pages (`ScreenPosPage`, `SoundPage`, `SndPreview`, `OptionPage`) | none of its own: `SndPreview`'s words are defined with the original object's data in database.cpp | its own object since #1895: the cut reads no literal, jump table or static of the card pages' | optionpages (was chunk_71's) |
| 0x8009F82C-0x8009FE70 | the world pages (`WorldPage`) | none of its own: `WorldPage::s_instance` and the pages' names are defined in database.cpp | as above | worldpage (was chunk_71's) |
| 0x8009FE70-0x800A0558 | `Game::Setup`, the data file's name, the records (`Record`, `RecordTable`) and the data file (`Database::Load`) | 0x800C9CD8-0x800C9F14 (the original object's last `.sdata`: the sound preview's, the world pages', the game's and the data file's words, in the original order); .sbss 0x800CBF18-0x800CBF24 | ends before the game state's `-G0` file | database (was chunk_71's) |
| 0x800A0558-0x800A080C | the archive's packed files (`MemCopyBack`, `LzssDecompress`, `Archive::OpenMain`, `Archive::LoadFile`; `-G0`) | `.rodata` 0x800B7B08-0x800B7B13 (`"\\MR3.DAT;1"`) | its own object since #1895: it reads none of the game state's data (`Archive::s_main` is a common the game state's file defines); same flags as the game state's | lzss (was chunk_71b's head) |
| 0x800A080C-0x800A164C | the game state (`-G0`) | `.data`, `.bss` | `-G0`, ends with its static initializer (GCC's, `-fconserve-space`: `gGameState`'s members' constructors, sentry `__sngGameState`; named `_GLOBAL_.I.__13ChampProgress` after the file's first global since the split) | gamestate |
| 0x800A164C-0x800A1BD0 | the loading screen (`Loading::DrawSpinner`, `Loading::ShowPicture`), `Game::Init`, the VRAM bank's table (`Vrm::FillTable`) | 0x800C9F14-0x800C9F38 (`Loading::s_spinnerSize`, `Loading::s_defaultPicture`, ...); .sbss 0x800CBF28-0x800CC4C0 (on 8: 0x108 bytes nothing reads, then `Vrm::s_table`) | `-G8` between two `-G0` files (docs/data_map.md, ".bss") | loading |
| 0x800A1BD0-0x800A22F8 | the CD reader and the archive (`-G0`) | `.rodata` 0x800B7B20-0x800B7B48; `.data`, `.bss` `Cd::s_readHook` | `-G0`; `Loading::SetStartPhase` after it reads `Loading::s_startPhase` with `$gp` | archive |
| 0x800A22F8-0x800A2380 | `Loading::SetStartPhase` (called by the scene's `Scene::Press`), `MemFill` | none | `Loading::SetStartPhase` is `-G8` between two `-G0` files, so a file of its own; `MemFill` (called by the memory card's `Card::FileSave`) is the same either way, so it may be the card file's first function | memfill |
| 0x800A2380-0x800A54F0 | the memory card (`-G0`): Shift-JIS titles, the card's events, reading, writing, saving, the directory, requests, `Card::Update` | `.rodata` 0x800B7B48-0x800B7CC4; `.data` 0x800BC898; `.bss` 0x800D6008 | `-G0`; `gCardSlotFileFormat`, `.rodata` at chunk_72c's start, is read by chunk_72c's `Card::FileRead` and chunk_73's `Card::FileSave` and `Card::FileErase`; every jump table of chunk_72c and chunk_73 is on 8 (0x800B7B70, 7B88, 7BC0, 7C48, 7C98), one object's. splat's warning at 0x800B7BC0 only said chunk_73's `.rodata` (from 0x800B7B9C, 4 off 8) doesn't start a file: it continues chunk_72c's. Three objects for their flags: chunk_72b `-fmove-all-movables -fno-cse-follow-jumps -fno-cse-skip-blocks`, chunk_72c `-fmove-all-movables`, chunk_73 none | memcard_sjis, memcard, memcard_requests |
| 0x800A54F0-0x800A57E4 | the SDF files' reader | 0x800C9F38 (`"SDF0"`) | `"SDF0"` in `.sdata` makes it `-G8`, between two `-G0` files | sdf |
| 0x800A57E4-0x800A5DA4 | the timer (`-G0`): the clock, `gTimer` and its frames' times | `.data` `Timer::s_clockMs` (0x800BC938); `.bss` `__sngTimer` (gTimer's sentry), `gTimer` (0x800D60E0-0x800D6148) | starts after chunk_74's SDF reader (`-G8`: its `"SDF0"` is `.sdata`); ends with GCC's `_GLOBAL_.D.__5Timer` and `_GLOBAL_.I.__5Timer`, its static finalizer and initializer (`-fconserve-space`'s sentry) | timer (was chunk_74b's head) |
| 0x800A5DA4-0x800A7084 | the game's printf, strings (`stricmp`, `StrFormatV`, ...), CRC-32, overlays (`Dxr::Run`), key sequences (`-G0`), then the hand-written VLC decoder and helpers | `.data` 0x800BC93C-0x800BCF5C (`gCaseFold`, the CRC table, ..., `gSpadStackSave`); `.bss` `Music::s_tracks` | after the timer's static initializer; all `-G0`; nothing marks where its files start (no static initializer, no inline copy), so one source for now; the hand-written functions at the end were assembled files of their own, their data after the file's (`gVlcTable` to `gVlcState`, `gSpadStackSave`, whose second word is an address in `MulDiv64`) | strutil (was chunk_74b's tail), src/langimg/vlc.s, src/langimg/helpers.s |

## SCES_030.37

The boot executable is GCC 2.91.66 throughout, with one set of flags (`-O2 -G0 -fsigned-char`). None of its code has a jump table, so the flags and the `.rodata` can't tell its files apart. Its data is all `.data`: docs/data_map.md, "SCES_030.37 memory map".

| Code | What | Data | Evidence | Source |
| --- | --- | --- | --- | --- |
| 0x80133334-0x801354FC | the movie player (`str*`), the language choice, WorkBuf's methods, `LanguageChoice::Run`, the pad handlers, `main` | `.rodata` 0x8014C22C-0x8014C398; `.data` 0x8014D0C0-0x8019D480 (chunk_00's globals and pad handlers' tables, then the global WorkBuf, the movie table, `_ramsize`, `_stacksize`, the VLC buffers); `.bss` 0x801C0A60 (the slice buffer) | It ends with WorkBuf's static initializer and destructor (`PictureBufStaticInit` and `PictureBufStaticFini`, the two words at 0x8014C224 that start `.rodata`). Nothing inside it marks a boundary: no static initializer, inline copy or colours. chunk_00's data holds the pad handlers' tables, which name chunk_01's first five functions. chunk_01's `main` reads chunk_00's data. WorkBuf's methods (`WorkBuf::Set`, its constructor and destructor) are out-of-line in chunk_00, not deferred copies, which would come after the static initializer. `"\\MR3.DAT;1"` is in `.rodata` twice (`Startup`'s literal at 0x8014C36C, and `gMr3DatFileName`), but `gMr3DatFileName` is a named array nothing reads, which one file can have next to a literal with the same text. So one file, or more cut where nothing shows | movie, main |
| 0x801354FC-0x801365F8 | the CD (`Cd::ReadSectors`, `Cd::Start`), the archive (`LzssDecompress`, `Archive::LoadFile`, `Archive::FindEntry`, `Archive::Open`, `Archive::LoadEntry`), CRC-32, the sound bank, the display | `.rodata` 0x8014C398-0x8014C3F0; `.data` 0x8019D480-0x8019DB74 | starts after the static initializer; nothing inside it marks a boundary | system |
| 0x801365F8-0x80136B4C | the VLC decoder (GTE leading-zero counts) | `.data` 0x8019DB74-0x8019DC88 (the run/level table and its state) | hand-written and assembled: an object of its own | src/sces/vlc.s |
| none | the language choice's sound bank and three pictures | `.data` 0x8019DC88-0x801BD884 | data only, after the decoder's | src/sces/resources.c |

## Built apart

Three parts of the game's code were built with other compilers or flags
than the rest, and two are linked away from it: the sound engine, the first
code of `LANGIMG.DAT`, and the CD audio after it, both C++ in `src/langimg/`
(sndengine.cpp, sndlistener.cpp, sndworld.cpp; cdaudio.cpp) with their own
settings in the Makefile (`SOUND_CFLAGS`, `langimg.cdaudio_*`), and the
developers' pad and memory card layer, C in `src/<target>/input/`, which the
original links among Sony's libraries (docs/libraries.md). None of it is
Sony's.

### The sound engine

The first chunk of the game, 43 functions: voices (24), sound slots (30,
20 bytes each, handles of slot number and serial), the VAB tone table,
reverb, CD audio volume, the volume curve by distance and 3D placement.
35 match and 8 are parked
(docs/matching/issue-1-langimg-sound.md).

**Compiler: GCC 2.91.66**, the boot executable's, not the game's 2.95.2:

- `SoundSlot::Of` (a handle to its slot) compiles to the original only
  with 2.91.66; with 2.95.2 the registers come out differently throughout.
  `SndNote::Rate` (a VAB tone's field) too: 2.95.2 gets within two
  instructions in every form tried.
- Every other function of the chunk matched so far matches with either.
- Loops in it (`Voice::Reset`, `SoundSlot::FreeAll`) keep their counter and
  walk the fields with separate pointers, the way 2.91.66 compiles them;
  2.95.2 reduces them to one count-down pointer.

**Divisions without checks.** The game's own code divides with ASPSX
2.79's divide-by-zero and overflow checks (`--expand-div`); the sound
engine's divisions (`SndEngine::VolumeAt`, `SndNote::ChainLength`) are a bare `div`
and `mflo`, with a `nop` before the next instruction that reads the
result. `tools/maspsx_plus.py --div-no-checks` assembles them that way.
So its assembler was another one, or ASPSX with other options.

**Addresses unsplit** (`-mno-split-addresses`), as in the rest of the game
(docs/matching_techniques.md, "Unsplit addresses"): with split ones,
`SndEngine::SetOutput` gets a `lui` in a branch delay slot the original doesn't
have. But `SndEngine::VolumeAt` only matches with split addresses, and
`SoundSlot::FreeAll` only with `-fno-rerun-cse-after-loop`, which breaks
`Dir::Find`, `Voice::StopAll`, `Voice::UpdateAll` and `SndEmitter::FacingVolume`: the
engine may be several files built with different flags
(matching_techniques.md, "When a flag fixes one function and breaks
another"). Compiling every function both ways puts the conflicts in
ranges: the voice code (to `SndEngine::SetOutput`) needs unsplit addresses and
the second CSE pass, the note code from `SndNote::FindVoice` wants split
addresses, the slot code around `SoundSlot::FreeAll` no second pass, the 3D
code the second pass (the table is in issue-1-langimg-sound.md, "The
flags, function by function"). So chunk_00 is cut into one chunk per
supposed file (group D1), each with its own flags:

| Chunk | From | What | Flags (besides the engine's) |
|---|---|---|---|
| chunk_00 | 0x80011820 | voices, banks | the engine's |
| chunk_00b | 0x800121F4 | notes: voices found and started, the volume by distance | split addresses |
| chunk_00c | 0x80012F40 | sound slots | the engine's (was `-fno-rerun-cse-after-loop`, below) |
| chunk_00d | 0x80013440 | the listener (3D) | the engine's |

Today's files: chunk_00 (with 00b and 00c) is `sndengine.cpp`, chunk_00d `sndlistener.cpp`, chunk_01 `sndworld.cpp`, and the CD audio's chunk_01b `cdaudio.cpp` (#100). The tables here keep the old chunk names as history.

(chunk_00, 00b and 00c are one object now, chunk_00, built with split
addresses (`langimg.chunk_00_CFLAGS`): their `.sbss` words interleave, so they
are one file ("langimg, from chunk_00 to chunk_36c" above). The one function of chunk_00 that
changed with split addresses, `SndEngine::SetOutput`, takes its two tables through
small aliases (`extern int D_800C4750s asm("gSndPanMono")`), so each address
is one `la` again. chunk_00d still builds with the engine's flags.)

With that `SndEngine::VolumeAt` and `SoundSlot::FreeAll` match as they were parked,
and every matched function still matches. The cuts are at the first
function that needs a flag and the last before one that can't have it,
except chunk_00b/chunk_00c: `SoundSlot::KeyOff` and `SndEngine::Stop` match
either way, and the cut is put before `SndEngine::Stop`, the first that
takes a slot's handle. chunk_00c ends before the empty `SndWorld::PreInit`,
where the listener's code starts (`SndEmitter::FacingVolume` needs the second CSE
pass).

**The arrays are small data to cc1** (group D1b): the sound engine's
loops load each field's address with its own `la` (`la D_800CA0FE` for
`&SndEngine::s_slots[0].unk6`), where CSE derives them from one (`addiu $a0, $v0,
6`). It does that only when the `addiu` is cheaper, and mips.h costs an
`la` one instruction when the symbol is small data to cc1 (its size up to
cc1's `-G`), two otherwise. With `-G1024` given to cc1 only (maspsx keeps
`-G8`, so the arrays are still reached with `lui`/`addiu`; `-G600`, the
slot array's size, is the least that works) `SndEngine::FreeAll` matches, and
no function of the engine changes. chunk_00c's `-fno-rerun-cse-after-loop`
was doing the same for `SoundSlot::FreeAll` (CSE's second pass is the one that
merged its `la`s) and is gone: with the `-G`, everything in chunk_00c
matches with the engine's flags. So chunk_00c may well be one file with
chunk_00 or chunk_00d; it stays cut until something says where.

**Every loop invariant hoisted** (group D1c): `Voice::Collect` compares
its slots' voices with -1 and clears the kept flag with an `and` of -2,
both loaded into `$a3` where they're used: loop.c hoisted them out of the
slot loop, the pseudos got no saved register (all nine are taken through
the call in the loop) and reload rematerialised them. GCC judges a
one-insn constant in that loop not worth moving; with
`-fmove-all-movables` (as many of the game's chunks have it) it matches,
and no matched function of the engine changes, so the engine has it.

That it was built apart, with the compiler the boot executable uses,
suggests a library Delphine kept and reused rather than code written for
this game.

**Its 3D part belongs to it.** `SndEngine::PlaceFrom`, `SndListener::Place` and
`SndEmitter::FacingVolume` place sounds around a listener with the game's vector
functions and libgte's `ratan2`; their divisions have no checks either,
so they were assembled with the rest of the engine, not with the game.

**chunk_01 belongs to it**, built with `-G0`: the 3D sounds' emitters and
listeners (a `SndWorld`), the note map and the emitters' frame. It only
matches with 2.91.66, reaches the engine's small globals with `lui`, and
ends at 0x80014CB8, where the CD audio starts (docs/matching/issue-2-langimg-chunk01.md).

### The CD audio

The second part of the old chunk_01 (now chunk_01b): playing the music
tracks from the disc through libcd, fading them, and the drive's ready
callback. GCC 2.91.66 as the sound engine, but with split addresses (`lui`
in branch delay slots, `CdDaSetFadeSteps`), no `$gp`, and ASPSX's checks on
its divisions (`CdDaUpdate`): the boot executable's settings.
`CdDaEnded`, `CdDaSetVolume`, `CdDaSetFadeSteps` and `CdDaSetWaitCallback` only
match with split addresses. It declares the sound engine's `SndEngine::SetCdVolume`
with `short` parameters where the engine has `s8` ones, so it had its own
headers.

### The pad layer

What the tables above counted as libgte's `PATCHGTE` and libcard's `END`
"and what follows" isn't Sony's: it's the developers' own pad and memory
card layer, which the game's code calls (`InputEvents::ReleaseAll`, `InputEvents::Poll`,
`InputRumble::Set`, ...), linked after libgte and libcard and
before libpad, as if it were one of Sony's libraries. It starts the pads (`PadInitDirect`, `PadSetAct`) and, in
the game, the memory cards (`InitCARD`, `StartCARD`, `_bu_init`); reads
each port's buffer (`PadBuf`, 34 bytes) and type; scales the analog sticks
(a centre, a dead zone and a divisor per axis and port); hands every
button's press and release to a handler's table of callbacks; and drives
the vibration motors. In the game it's two objects (9 functions after
`PATCHGTE`, 17 after libcard), in the boot executable one (23 functions,
an older version without the memory cards).

The game's copy is C++ built with **GCC 2.91.66, `-G0`, signed char and
maspsx**, the boot executable's settings: the game's `Input::SetMainMode` and `Input::PortBuffer` come
out as written with it, 2.95.2 and Sony's GNU toolchain are tens of
instructions off. The modules are in `src/<target>/input/`, and the
Makefile builds them (`INPUT_MODULES`) by Sony's modules' rule, with `MODULE_GCC` (the compiler, `tools/gcc-<this>`)
and `MODULE_CFLAGS` instead of the GNU toolchain (for C++, that GCC's
`cc1plus` with the game's `CXXFLAGS`, and maspsx's `--space-to-bss`: cc1plus
writes an uninitialized global as `.space` in `.data`). The C the layer was
first matched as compiles to the same code as C++ with both GCCs, function
for function (#2040). It starts and stops
libpad's communication by the SDK's `PadStartCom` and `PadStopCom`, which
follow it in both executables: libpad's PADENTRY's wrappers of PADMAIN's
`_padStartCom` and `_padStopCom` (`lib/psyq/src/libpad/padcom.c`, byte for
byte 4.3's and 4.4's, Sony's toolchain as the rest of libpad; #2040).

The boot executable's copy is an older build, with **GCC 2.8.1, `-G0`,
signed char and maspsx** (`INPUT_281` in the Makefile: `MODULE_GCC :=
2.8.1-psx`, the compiler the heap's modules use the cc1 of). Its functions
are the game's, with the boot executable's symbols, and 2.91.66 gets
most of them wrong in the same few ways: the registers it allocates
(`Input::PortBuffer` keeps its flag in `$v1`, as if it scheduled after
reload, which changes 2.91.66's local allocation), a field's offset folded
into the symbol (`la t+4; addu i` where the original has `addu t, i; sb
4(...)`), a pointer per field in its loops (`InputSticks::SetScale`), a load moved
above a store to another global (`Input::CheckPort`). 2.8.1 gets them as the
source has them. Sony's binutils `as` after 2.8.1's cc1 is right but for
`InputEvents::Analog`, where it puts a load's `nop` before a loop's label and the
original (maspsx) after it. A few differ from the game's: the event
functions `InputEvents::Digital` and `InputEvents::Analog` take no test flag (their
callers leave `$a3` as it is), set the event's value before updating the
port's buttons, and read the handler's table into a local first;
`Input::Start` has its loop's bound 2 in a variable. The last two,
`InputButtons::ReadBoth` (both ports' buttons, in `paddig.cpp`; the game has none)
and `Input::Init` (the game's `Input::Init`, in `padquit.cpp`), each
copy a constant from a register that already holds it: 2.91.66 never did,
2.8.1 does as written.

| | Game | Boot |
|---|---|---|
| Matching | 26 of 26: `pad.cpp` (9), `padact.cpp` (3), `padana.cpp` (2), `padrel.cpp` (2), `padsel.cpp` (4), `padpoll.cpp`, `padtypes.cpp` (2), `padvib.cpp` (3) | 23 of 23: `padinfo.cpp`, `padmode.cpp`, `padinit.cpp`, `padstop.cpp` (2), `padport.cpp` (3), `paddig.cpp` (2), `padact.cpp` (3), `padana.cpp`, `padquit.cpp` (2), `paddev.cpp`, `padrel.cpp`, `padaev.cpp`, `padarel.cpp`, `padmask.cpp`, `padsel.cpp`, `padpoll.cpp` |
| Left | none | none |

How they matched: [docs/matching/issue-97-psyq-input.md](matching/issue-97-psyq-input.md).

One header, `include/input.h`, declares the layer for both builds and for the
game's code that calls it: its types (a port's buffer, `PadBuf`; the
controllers found, `InputPads`; a handler, `InputHandler`, and its event,
`Ev`; the analog state, `InputAnalog`), its constants, and its classes, all
static members (one set of pads): `Input` (starting and stopping, the ports'
buffers, the controllers found and their modes), `InputSticks` (the analog
sticks' centre, dead zone and scale, and their state read), `InputButtons`
(a port's buttons read), `InputEvents` (the handlers' events, the frame's
poll) and `InputRumble` (the motors). Their data is the objects': the
initialized members in the order they're defined, the uninitialized ones
declared in the reverse of their `.bss` order (cc1plus writes them in the
reverse of their declaration order), so the classes too; in the game
`InputButtons`' `.bss` is `padtypes.cpp`'s, the second object's last. Where the boot executable's older build
differs from the game's (its event functions' missing test flag, where
`InputButtons::Read`'s result lies in its `.bss`), `TARGET_SCES` (the Makefile's
`sces_DEFINES`; the game's objects get `TARGET_LANGIMG`) picks its form. The
modules whose source is the same in both builds are one file in
`src/common/input/`, built into each executable with its own settings:
`padact.cpp` (the sticks' scale, centre and dead zone; GCC 2.8.1 and 2.91.66
build it alike).

None of it is Sony's (#1896): compared instruction by instruction with every
function of the 4.3, 4.4 and 4.7 releases' LIBPAD, LIBETC, LIBCARD, LIBAPI,
LIBGTE, LIBMCRD, LIBTAP and LIBGUN, no function comes close. (The two
one-call functions after it, once counted here, are PADENTRY's `PadStartCom`
and `PadStopCom`: the same 8 instructions each, calling `_padStartCom` and
`_padStopCom`, which this repository had named after them.) It calls libpad and libcard by their SDK declarations
(`lib/psyq/include/libpad.h`, `libcard.h`), its states and terms by libpad's
names (`PadStateStable`, `InfoModeCurExID`, ...).

## What's left disassembled

The game's code and data are source: C and C++, and the hand-written assembly
(docs/decomp.md, "Hand-written assembly"): `worldview_draw.s` (the
four strip drawers), `clip_polygon_plane.s`, `vlc.s` (the VLC decoder, with
its data; both executables) and `helpers.s` (`MulDiv64`, `SpadStackCall`).
The constructor and destructor lists are written by the build from the
objects (tools/ctors.py, docs/decomp.md, "The constructor lists").
Sony's libraries are source too (docs/libraries.md): each module is an
object of its own, the executables' lists have them in the original's
order, in C (adapted from psy-q-decomp and dcb_decomp, or written here:
libpress, libcard, pieces of libcd, libsn's `_NEW_HAN` with its
`__new_handler`, `.sdata`) or in Sony's hand-written assembly (the BIOS
call stubs, libgte's, SNMAIN: `lib/psyq/src/libsn/snmain.s`); the heap,
which isn't Sony's (docs/libraries.md, "Modules in C"), and the developers'
pad layer ("The pad layer" above) are C in both executables. Nothing is
disassembly any more.

The game's last strings that were included from the disassembly
(`INCLUDE_RODATA`) are C now: chunk_72c's
`gCardSlotFileFormat` (with the empty string after it), chunk_73's `gCardRootFormat` and the
boot executable's `gVabTransBodyFailedMessage`. Each is defined as a `char` array in `.rodata`
under a name of its own (`_def`, labelled with the original's name). A `const`
array would let GCC fold the text into each function that reads it as a literal
of its own.

The rows with "?" or "..." are still to be worked out; docs/data_map.md has
the data of each region.
