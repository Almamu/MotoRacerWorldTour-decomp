# The original source files

The code was split into chunks of about 8 KB for decompiling (docs/decomp.md,
"Chunks"); the goal of #100 is one source per original translation unit. This
file is the table of those files: each one's extent (code, `.rodata`, per-file
data, `.sbss`) and the evidence, and which source holds it now.

## What marks a file

- **Deferred inlines end a file.** GCC 2 writes an inline function it didn't
  inline everywhere (a header's `MatRotationSV`, `PosFromVec`, a class's
  `IsUsed`) as a local copy, once per file, in `finish_file`: after every
  other function, after the static initializer too. So a copy marks the end
  of the file whose code calls it: `MatRotationSV_37` (0x8005C5D8) is called
  from 0x800584EC and sits right after `func_8005C594`, a static initializer;
  `MatRotationSV_64` and `PosFromVec` follow `PoseInitDefaults`; the HUD's
  `HudSpriteIsUsed`, `HudTextIsUsed` and `HudItemIsUsed` follow
  `HudStaticInit`. Two copies of one inline are two files: `MatRotationSV_41`
  (called from 0x80063584) ends one at 0x80064340, `MatRotationSV_44`
  (called from 0x80064428 and 0x80068F98) the next at 0x8006976C.
- **Static initializers** (the constructor list at 0x800B716C:
  `_GLOBAL_.I.*`, with `-fconserve-space`'s `if (++sentry == 1)`) are a
  file's last function but its deferred inlines.
- **The per-file data**: a header's colour table (`0xFF4040, 0x4040FF,
  0x40FF40, 0xA0A0A0`) starts some files' data, vtables end it; a file's
  literals and file-local tables are read by its own code (a global another
  file reads proves nothing). docs/data_map.md has the details.
- **`-G0`** files (docs/data_map.md, ".bss"): code that doesn't change when
  built with `-G0` while its neighbours do.
- **Flags**: the parts of one file must build with one set of flags. Where
  they can't (yet), they stay separate objects, recorded below.

## langimg, from chunk_37's tail to chunk_74

Addresses are `.text`; data is the per-file `.sdata` unless said otherwise.
"Source" is the file that holds the code now.

| Code | What | Data, .sbss | Evidence | Source |
| --- | --- | --- | --- | --- |
| 0x8005C608-0x8005DB70 | the race module's start-up: `RaceLoadSounds`, `Mr3RaceInit`, ..., `Mr3Start` | 0x800C6AB8-0x800C6AE0 (the colours, then `Mr3RaceInit`'s and `Mr3Start`'s words); .sbss 0x800CB3C8-0x800CB410 | starts after `MatRotationSV_37` (the end of the file before), ends with `func_8005DB30`, a static initializer (sentry `D_800CB3C8`) | chunk_37's tail and chunk_38's head: not merged (chunk_37 is in the other half of #100's work) |
| 0x8005DB70-0x80062E40 | the race: the bikes' set-up, replays, steps, tricks, crashes, `BikeDraw` | 0x800C6AE0-0x800C7644 (the colours to `"%s: %d PTS"`); .sbss 0x800CB410-0x800CB428 | ends with `func_80062DB4` (static initializer, sentry `D_800CB418`); the data was the old chunk_38, 39 and 40's (#1233) | chunk_38 |
| 0x80062E40-0x80064340 | a bike model's base class (`func_80062E40`, its constructor; CobjetMotoHumain derives from it) | 0x800C7644-0x800C7684: the three speed tables (only `func_80063250` reads them) and the class's vtable | starts after the static initializer before; ends with `MatRotationSV_41`, a deferred inline called from 0x80063584 | chunk_41 (was chunk_38's tail and chunk_41's head) |
| 0x80064340-0x8006976C | the derived class (`func_80064340`): the model and its motion | 0x800C7684-0x800C769C: its vtable; .sbss 0x800CB428-0x800CB478 (race.h's words, read here) | ends with `MatRotationSV_44`, a deferred inline called from 0x80064428 and 0x80068F98; its vtable follows the base class's | chunk_42 (was chunk_41's tail, chunk_42, chunk_43, chunk_44's head) |
| 0x8006976C-0x80069A28 | `MotorApplySetup` | none | reads no global: its `-G0` build is the same, so it may be the rumble file's first function | chunk_44 |
| 0x80069A28-0x80069F50 | the rumble (`-G0`) | `.data` 0x800B8788, `.bss` 0x800D11A8 | `-G0` | chunk_44b |
| 0x80069F50-0x8006BB70 | the HUD | 0x800C769C-0x800C7764: the items' vtables; .sbss 0x800CB478-0x800CB5D0 | `HudStaticInit`, then the items' `IsUsed` (deferred inlines: only the vtables name them) | hud (was chunk_44c and chunk_45's head; chunk_45 matches with chunk_44c's `-fmove-all-movables`) |
| 0x8006BB70-0x8006BD78 | an eased value (`func_8006BB70`, `func_8006BB9C`, `func_8006BBC4`) | none | after the HUD's last inline; called from many files, so not the HUD's inlines | chunk_45b (was chunk_45's tail and chunk_45b, built with chunk_45b's `-fno-gcse`) |
| 0x8006BD78-0x8006E054 | replay input, the sound effects, the scene's sounds | 0x800C7764-0x800C7F94 (`gReplayDesyncs`, the sound names and banks, ..., the word `SceneSoundsUpdate` reads); .sbss 0x800CB5D0-0x800CB5D8 | the next file's colours start at 0x800C7F94 | chunk_45c (was chunk_45c and chunk_46's head; chunk_45c matches with chunk_46's `-fmove-all-movables`) |
| 0x8006E054-0x8006FC70 | the bikes' sounds | 0x800C7F94-0x800C8450 (the colours, the bike sounds' tables, their vtables); .sbss 0x800CB5D8-0x800CB850, `.bss` `gSndWorld` | colours; ends with `SfxStaticInit` | chunk_46 |
| 0x8006FC70-0x8007142C | the replay paths | `D_800C8450`, a word nothing reads, after the vtables that end the file before | after `SfxStaticInit`; called from chunk_28, 36, 37, 38 (not inlines) | chunk_46b (was chunk_46's tail, the old chunk_47's) |
| 0x8007142C-0x80074510 | ? | 0x800C8454-0x800C873C; .sbss 0x800CB850-0x800CB870 | chunk_49 reads chunk_48's tables (one file?) | chunk_48, chunk_49 |
| 0x80074510-0x80077BE4 | the animations (Canim*) | 0x800C873C-0x800C885C (their vtables at the end); .sbss 0x800CB870-0x800CB88C | ends with `PosFromVec_51`, a deferred inline called from 0x80077B4C | chunk_49b, chunk_50, chunk_51's head: not merged yet |
| 0x80077BE4-0x80079078 | the display table | 0x800C885C-0x800C88FC (ends with `gDisplayBaseVtable`); .sbss 0x800CBC90-0x800CBC98 | ends with `DisplayTableStaticInit` | chunk_51 |
| 0x80079078-0x800792DC | the display's constructor, destructor and set-up | ? | after the static initializer; `-G0` or not unknown (they read no global): may be the frame file's head | chunk_51's tail |
| 0x800792DC-0x80079AE4 | the display's frame (`-G0`) | `.data` 0x800B8868 | `-G0` | chunk_52 |
| 0x80079AE4-0x8007F2AC | the drawing code | 0x800C88FC-0x800C89D0 (chunk_53's); .sbss: `D_800CBC98` (the static initializer's count) | `-G8` after the `-G0` file; ends with `func_8007F294`, a static initializer (at chunk_55's start) | chunk_52a, 52b, 53, 54, 54c, 54b and chunk_55's first function: flags differ (`-fmove-all-movables`, `-fno-gcse`, `-mno-split-addresses`), not merged |
| 0x8007F2AC-... | the fonts | 0x800C89D0-0x800C89F4 | after the static initializer | chunk_55 |
| ...-0x80086A38 | the race panel, the dashboard, ... | 0x800C89F4-... (interleaved: 56/57/58) | ends with `func_800869E4`, a static initializer | chunk_56, 57, 58's head |
| 0x8008B208-0x8008C7E8 | ? | .sbss 0x800CBDC8-0x800CBE58 (61's and 61b's interleaved) | ends with `func_8008C78C`, a static initializer | chunk_61, 61b's head |
| ...-0x80092918 | the animations' drawing, poses | .sbss 0x800CBE58-0x800CBE6C | `PoseInitDefaults`, then `MatRotationSV_64` and `PosFromVec` (deferred inlines) | chunk_62?, 63, 64's head |
| ...-0x8009D7A0 | the menus' pages | 0x800C92CC-0x800C94D0 (69's) and 0x800C94D0-0x800C9CD8 (70's) interleaved; .sbss 0x800CBE98-0x800CBF18 | ends with `MenuDataStaticInit` | chunk_69, chunk_70's head |
| 0x800A0558-0x800A164C | the game state (`-G0`) | `.data`, `.bss` | `-G0`, ends with `GameStateInit` | chunk_71b |
| 0x800A5D68-0x800A5DA4 | the timer's end (`-G0`) | | `TimerAcquire`, a static initializer: the timer's file ends here, the strings, CRC-32, ... after it are other files | chunk_74b: not split yet |

The rows with "?" or "..." are still to be worked out; docs/data_map.md has
the data of each region.
