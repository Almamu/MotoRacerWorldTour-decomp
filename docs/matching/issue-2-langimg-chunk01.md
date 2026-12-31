# The game's chunk_01: 3D sounds and CD audio (#2)

The chunk after the sound engine. It isn't the game's code either: every
function compiles only with GCC 2.91.66, and none of them reaches a small
global through `$gp`. It's two files of library code, and was cut in two
at 0x80014CB8 (docs/libraries.md):

| Chunk | What | Where | Settings |
|---|---|---|---|
| `src/langimg/chunk_01.cpp` | 3D sounds: a world of 64 emitters and 2 listeners, a note map, the emitters' frame | 0x80013764-0x80014CB8 | the sound engine's, with `-G0` (`langimg.chunk_01_G`) |
| `src/langimg/chunk_01b.cpp` | CD audio: music tracks played from the disc, fades, the drive's callback | 0x80014CB8-0x80015798 | GCC 2.91.66, `-G0`, split addresses, checked divisions (`LIB_cdaudio_*`) |

36 + 17 functions: all 53 match.

## How the settings were found

1. **The compiler.** `SndWorldInit` (sets a world up) matches with
   2.91.66 and is 30 instructions off with 2.95.2.
2. **No `$gp`.** The functions read the sound engine's small globals
   (`SndEngine::s_notes`, `SndEngine::s_reverb`) with `lui` + `lw`, where the engine itself
   uses `%gp_rel`: this file was built with `-G0`. `SndWorldNoteLoop`
   matched once compiled with `--cflags=-G0`.
3. **Two files.** From `CdDaUpdate` on, the code has `lui` in branch
   delay slots (`CdDaSetFadeSteps`) and divisions with ASPSX's checks
   (`CdDaUpdate`): split addresses and the default assembler, unlike
   the first part. `CdDaEnded`, `CdDaSetVolume`, `CdDaSetFadeSteps` and
   `CdDaSetWaitCallback` match only with split addresses; `SndWorldNoteLoop` only
   without. `SndWorldNoteLength` (the last of the first part) reads the same
   note map as `SndWorldNoteLoop`, so the cut is at 0x80014CB8, where the
   chunk's `.rodata` (the CD strings) starts being used.

The build then needed `-G` per library (`LIB_<name>_G`) and settings per
chunk (`<target>.<chunk>_GCC`, `_CFLAGS`, `_G`, `_MASPSXFLAGS`), see
libraries.md.

## The sound engine: chunk_01

`SndWorld` (0x1D00 bytes) starts with the note map (`notes`, 256 note
numbers at 0x6), then 64 `SndEmitter`s at 0x20C, 2 `SndListener`s at
0x1C0C, a stack of free emitters and the defaults new emitters get. An
emitter's handle is its index (6 bits), its note map slot (8) and a serial
number (18).

| Function | State | Notes |
|---|---|---|
| `SndEmitterFrame` | matches | (group D1) the note's address as an integer sum, index first |
| `SndEmitterSetVolume`, `SndEmitterSetParams`, `SndWorldInit` | match | |
| `SndWorldClearNotes`, `SndWorldAddNotes` | match | |
| `SndWorldFindNote` | matches | one counter for both loops, the first compared unsigned |
| `SndWorldFrame` | matches | (group D1) one call for both passes, the emitter in a local, `n = 0` after the clearing loop |
| `SndWorldTakeEmitter` | matches | `(&w->emitters[i])->flags` |
| `SndWorldGiveEmitter` | matches | an inline taking the emitter (`ClearEmitterFlags`) |
| `SndWorldNewEmitter` | matches | (group D1) `serial++; serial &= 0x3FFFF;` |
| `SndWorldEmitter` | matches | (group D1) the serial number `handle >> 14` in a local (decomp-permuter) |
| `SndWorldSetVolumePitch` ... `SndWorldSetParams` | match | `Changed()`: the flags read into a local first |
| `SndWorldSetPlace` ... `SndWorldStop` | match | |
| `SndWorldAddNote` | matches | no return statement |
| `SndWorldLoadBank` | matches | `int r = 0` at its declaration |
| `SndWorldSetupEmitter` | matches | |
| `SndWorldPlay` | matches | one condition, `i != -1 && notes[i] != -1` |
| `SndWorldNoteName`, `SndWorldNoteLoop`, `SndWorldNoteLength` | match | |

- **Functions without a return statement.** `SndWorldAddNote` (puts a note
  in the map) is called for its result, and the original leaves in `$v0`
  what its callee returned: written with `return n;` GCC copies the value
  to another register first. Declared `short` with no `return`, it
  matches. `SndEmitterFrame` uses the result of the sound engine's
  `SndEmitterFacingVolume` the same way, which was declared `void` there (it
  matched either way); both are now declared to return their value.
- **The emitters.** `(&w->emitters[i])->flags = 1` (`SndWorldTakeEmitter`)
  rather than `w->emitters[i].flags`, as in the engine's voice loops; and
  `SndWorldGiveEmitter` clears the flag through an inline that takes the
  emitter, so the emitter's address is computed before its field's.
- **`Changed()`.** Five functions end with the same step (flag 0x100000 set
  or cleared by the world's `unk3`, then 0x100 or 0x140): an inline, which
  matched once it reads the flags into a local before testing.
- **`SndEmitterFrame`** (an emitter's frame) is 3 instructions off, from 184:
  `(flags & 0x400004) == 0x400004` and `flags & 2` tested apart (GCC merges
  them into one mask otherwise), the flags `u32` (`srl`), the pan read once,
  the note's flags read into a local before `Voice::s_fixed = -1`, and the
  values of the 0x8000 case read before storing.

- **Group D1.** `SndWorldEmitter` (an emitter by its handle) matched with
  `handle >> 14` in a local before the test (`u32 serial = handle >>
  14;`), found by decomp-permuter in a minute: the shift is then done
  into the handle's register in the branch's delay slot, and the id's
  mask stays next to its shift. `SndWorldNewEmitter` (takes an emitter) with
  the serial number stepped and masked in its own variable (`serial++;
  serial &= 0x3FFFF;`). `SndWorldFrame` (the world's frame): `n = 0`
  set after the clearing loop (12 off from 44), then the loop shortened
  until loop.c hoists `done`'s address (matching_techniques.md, "A
  stack array's address hoisted"): one call to `SndEmitterFrame` under
  `!pass ? flags & 0x10000 : !(flags & 0x10000)`, and the emitter's
  address taken once.

## The CD audio: chunk_01b

A small CD player: a state (`gCdDaState`: 9 start, 11 playing, 10/13 fade,
7 stop, 12/15 go on) run once a frame by `CdDaUpdate`, a ready callback
(`CdDaReady`) that moves to the next track, and start/stop functions.

| Function | State | Notes |
|---|---|---|
| `CdDaUpdate` | matches | (group D1) the fades' step subtracted in one statement |
| `CdDaReady` | matches | the drive's callback |
| `CdDaEnded`, `CdDaSetFadeSteps`, `CdDaReadToc`, `CdDaSetWaitCallback` | match | split addresses |
| `CdDaSetEnded` | matches | `gCdDaEndedFlag` volatile |
| `CdDaPlay` | matches | (group D1) as parked, once `EnterCriticalSection` returned `int` |
| `CdDaStop` | matches | (group D1) as parked, once `EnterCriticalSection` returned `int` |
| `CdDaSetVolume` | matches | `SndEngine::SetCdVolume` called with `short`s |
| `CdDaPoll`, `CdDaStart`, `CdDaEnd` | match | |
| `CdDaWait` | matches | `gCdDaState` volatile |
| `CdDaRecover` | matches | |
| `CdDaMono`, `CdDaStereo` | match | `CdMix` |

- **Volatile state.** The drive's callback changes the player's state, and
  the code reloads it for every test. `gCdDaState` declared `volatile`
  made `CdDaWait` match (its first read and the loop's are separate);
  `gCdDaEndedFlag` too, which keeps `CdDaSetEnded`'s store out of the return's
  delay slot.
- **Another file's prototype.** `CdDaSetVolume` and `CdDaUpdate` call
  the sound engine's `SndEngine::SetCdVolume` with `short` arguments (the caller
  extends them to 16 bits), where the engine declares them `s8`: this file
  had another declaration. Called through a cast (`SET_CD_VOLUME`).
- **Orphan strings.** The chunk's `.rodata` has strings no function uses
  ("Pause Play", "CdlSetmode Error", ...). They're spelled out as
  `extern "C" const char` arrays after the function whose strings they
  follow; while that function is parked, inside its `NON_MATCHING` block,
  since its `.s` file carries them.

- **Matched without a change** (group D1). `CdDaPlay` and
  `CdDaStop` were parked for scheduling (the first stores' order,
  the wait test's delay slot), and their parked C compiled to the
  original's words when tried again. Since they were parked, psyq.h has
  come to declare `EnterCriticalSection` as returning `int` where it was
  `void`: a callee's return type changes the registers and the
  scheduling around its call
  (matching_techniques.md, `tools/sweep.py ret`). A parked function is
  worth re-trying after its callees' declarations change.

- **`SndEmitterFrame`** (group D1), 3 off to matching: the note's flags
  cleared at the end (`*nf = f & ~0xC00`) through `(u16 *)(e->unkE * 44
  + (int)SndEngine::s_notes + 4)`. As a pointer sum, `SndEngine::s_notes + e->unkE *
  44`, C puts the pointer first whichever way it's written, and the
  `addu` took the base's register for its result
  (`addu $a1, $a1, $v0`); with integers the index stays first and
  takes it (`addu $v0, $v0, $a1`), as the original.
- **`CdDaUpdate`** (group D1), 48 aligned to matching: each fade
  ended `step = (gCdDaVolume << 16) / gCdDaFadeSteps; gCdDaFadeStep++;
  gCdDaFadeVolume -= step;`, and the original reads `gCdDaFadeStep` only after
  the division, reloading just `gCdDaFadeSteps` in the branch before it.
  `gCdDaFadeVolume -= (gCdDaVolume << 16) / gCdDaFadeSteps; gCdDaFadeStep++;`
  matches (found with `tools/sweep.py edits`): the count is then read
  after the division, as in the original, and not again in the branch
  before it. The parked comment blamed the `%hi` parts' saved
  registers, which were right all along; the loads' registers were what
  differed.

## What went wrong on the way

`tools/try_func.py` reported matches for a chunk that didn't compile:
the compile pipeline had the assembler's exit status, and cc1's errors
left an object without the broken functions. It now runs the pipeline
with `pipefail`.
