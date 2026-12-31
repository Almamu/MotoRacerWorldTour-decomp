# The game's chunk_00: the sound engine (#1)

The first pass at the game's own code (`LANGIMG.DAT`). Before it, the only
matched game functions were eight small `Cobjet`/`CName` methods in
chunk_02, none of which touches a global; this chunk showed what the
rest of the game's build needs, and that chunk_00 itself was built
apart from the game. It now lives in `src/langimg/` (sndengine.cpp, sndlistener.cpp, sndworld.cpp;
[source_files.md](../source_files.md), "The sound engine").

## What the build needed

Found in this order; each is a build setting, not source:

1. **Small externs through `$gp`** (`tools/maspsx_plus.py`). The game reads
   and writes small globals with `%gp_rel` from every file. maspsx only
   did that for variables the file defines, so the first eleven
   functions came out with `lui` + `lw` everywhere. GCC does say which
   externs are small (`.extern x, 4`), at the end of the file; the wrapper
   lets maspsx use that.
2. **Unsplit addresses** (`-mno-split-addresses`, the whole game).
   `SndEngine::SetOutput` got `lui` in a branch delay slot in every source form
   (ternary, `switch`, early returns, re-reading the global); the original
   has a `nop` there because its address is one `la` macro. Nothing
   matched before changes with it; the boot executable stops matching
   with it, so it isn't used there.
3. **GCC 2.91.66 for this chunk.** `SoundSlot::Of` matches only with
   2.91.66, and `SndNote::Rate` (found afterwards) too. A loop compiled
   with an up-counting counter and a pointer per field had pointed the
   same way: 2.91.66 compiles loops like that, 2.95.2 doesn't, and no
   2.95.2 flag (`-fno-rerun-loop-opt`, `-fno-strength-reduce`, `-O3`,
   ...) reproduced it.
4. **Divisions without checks** (`--div-no-checks`). `SndEngine::VolumeAt`'s
   division is a bare `div`/`mflo`; the game's own code has ASPSX's
   checks.

## Functions

| Function | State | Notes |
|---|---|---|
| `SndEngine::SetCdVolume` | matches | `s8` arguments: `(x << 24) >> 16` is a sign-extended byte times 256 |
| `SndEngine::WaitQuiet` | matches | `goto` into the loop; 24 bytes of unused locals |
| `SndNote::Rate` | matches | 2.91.66 only; pointer variable, then `t += i` |
| `Voice::Reset` | matches | (group D1c) the voice a pointer stepped before the index |
| `Voice::KeyOff` | matches | result assigned last |
| `SndEngine::SetReverb` | matches | |
| `SndEngine::Quit` | matches | `$gp` externs |
| `SndEngine::FreeBank` | matches | |
| `SndEngine::SetOutput` | matches | `-mno-split-addresses` |
| `SndEngine::VolumeAt` | matches | (group D1) in chunk_00b, split addresses |
| `SndNote::PlayPanned` | matches | |
| `SndEngine::Stop` | matches | takes the handle and passes it on |
| `SoundSlot::FreeAll` | matches | (group D1) in chunk_00c, no second CSE pass; `ClearFlags` |
| `SndEngine::SetFixedVoice` | matches | takes the handle |
| `SndEngine::IsPlaying` | matches | takes the handle |
| `SoundSlot::Of` | matches | 2.91.66 only |
| `SndWorldPreInit`, `SndListenerInit`, `SndListenerFrame` | match | empty |
| `SndEngine::Init` | matches | (second pass) |
| `SndEngine::FreeAll` | matches | (group D1b) cc1's `-G1024`; `FreeSlot` |
| `Dir::Find` | matches | a struct array and a plain `for` |
| `Dir::SetGroupVolume` | matches | an `int` parameter; the key loaded before the loop |
| `SndNote::ChainLength` | matches | an unsigned division; the `mflo` delay |
| `SndEngine::Start` | matches | store order (group D40) |
| `Dir::Compare` | matches | (group D27) a `goto` loop; each byte loaded into a variable of its own and copied to a `u8`; `OPAQUE(cb)` at the loop's top against GCSE's PRE |
| `SoundSlot::Collect` | matches | (group D1c) the slot a pointer stepped before the index |
| `SoundSlot::KeyOff` | matches | (fourth pass) `u8 end = 0xFF` in the loop |
| `SndListenerPlace` | matches | (fourth pass) `CopyVector`; `x` divided first |
| `Voice::Status` | matches | (fourth pass) `s8` status; zeroed after the call |
| `SndEngine::PlaceFrom` | matches | (fourth pass) `-(angle + 0x400) + ratan2(...)` |
| `SndEmitterFacingVolume` | matches | (fourth pass) the facing vector's address taken early |
| `SndEmitterPlace` | matches | (fourth pass) `CopyVector`; `VecShrTo` declared `void` |
| `Voice::StopAll` | matches | (fourth pass) `VOICE(i)`; `-1` set in the loop |
| `Voice::UpdateAll` | matches | (fourth pass) `VOICE(i)`; `-1` and `1` set in the loop |
| `SndNote::PlayStereo` | matches | (fourth pass) |
| `SndEngine::Play3D` | matches | (fourth pass) the voice pointer once; the counter first |
| `SndEngine::Play` | matches | (fourth pass) as `SndEngine::Play3D`, with `u8 end` |
| `SndEngine::LoadBank` | matches | (fourth pass) one `|=` of a conditional; the last stores' order |
| `SndNote::Play3D` | matches | (group D1c) the scaled volume back in `vol`; the master volume read after right's first product |
| `Voice::Collect` | matches | (group D1c) as `SoundSlot::Collect`; `FreeSlot`; `-fmove-all-movables` |
| `SndNote::FindVoice` | matches | (group D1d) a stepped voice pointer, reused after the loop; `found = best` once; `free = free && free2` |
| `SlotVoice::Start` | matches | (group D45) the voice through `vp`, `&sv[1]` through `n`, `r = 1` after the key-on |

None is asm only any more: 40 match, 3 are parked (group D1d).

### SndEngine::WaitQuiet

Waits up to 300 frames for the voices to go quiet. The original enters
its loop in the middle: `j` to the body, past the test of `n`. `while (n)`,
`for`, `do` with `&&` and `goto` loops with the test at the top all
compile the test on the way in; only an explicit `goto body;` (or a
`while` loop with a label inside it) skips it. Its frame is 0x30 bytes
with nothing in it but `$s0` and `$ra`: `int unused[6];` reproduces it.
The permuter (4 minutes) found neither.

### SndNote::Rate

A field of a VAB tone: `(base + (prog * 0x200 + 0x820))[tone].field`.
Under 2.95.2 GCC folded `0x820 + 0xC` into the load in every inline form;
assigned to a pointer variable it didn't, and that got within two
instructions (the final `addu` with its operands swapped). Index forms,
byte offsets, a 2D struct, a precomputed offset and the permuter didn't
fix those two. Under 2.91.66, `t += note[2]; return t->unkC;` matches;
2.95.2 is 7 off with that same C.

### Voice::KeyOff

`r = 1;` before the two stores made GCC reuse `r`'s register (holding 1)
for `1 << voice`; the original loads 1 again. Moving `r = 1;` after the
stores matches.

### SndEngine::Stop, SndEngine::SetFixedVoice, SndEngine::IsPlaying

They call `SoundSlot::Of` with `$a0` untouched: they take a sound handle
and pass it on. Written with no parameters they matched as well (the
register is simply left alone), which was wrong; the callers pass the
handle.

### Parked

- `Voice::Reset` (clears the 24 voices) and `SoundSlot::FreeAll` (frees the 30
  sound slots): under 2.91.66 both loops keep the counter and use a
  pointer per field, like the original, but derive the pointers from one
  `la` where the original loads each with its own. In `Voice::Reset` the
  original also shares one pointer between `unk4` and `unkA`; a nested
  struct for `unk4`..`unkB` didn't do that. In `SoundSlot::FreeAll` the
  original keeps `~1` in a register: through an inline `ClearFlags()`
  (the permuter's idea) the mask stays in a register too (21 off, from
  23), the pointers still don't.
- `SndEngine::VolumeAt` (the volume by distance): the division is right since
  `--div-no-checks`; the clamping (`v < 0`, `v > 127`) comes out in
  another order.

## Second pass

Six more functions: four match, two are parked, and `SndEngine::VolumeAt` came
closer.

- **`Dir::Find`** (a bank entry's value by name): with byte offsets
  and a `do` loop the counter's increment and the offset's add landed
  elsewhere; a `Dir`/`DirEntry` struct and `for (i = 0; i < dir->count;
  i++)`, re-reading the global, match.
- **`Dir::SetGroupVolume`** (a byte of every record whose 4-letter name
  matches): the value parameter is an `int` (as `s8` it got a sign
  extension the original doesn't have), and the key word is read into a
  variable before the loop.
- **`SndNote::ChainLength`** (the longest note of a chain of 44-byte records):
  the parameter is an `int`, the division unsigned
  (`(u32)(x * 28000) / rate`), and the original has a `nop` after the
  division's `mflo`, before the instruction that reads it. `SndEngine::VolumeAt`
  has the same `nop`, across a label; `--div-no-checks` now adds it.
- **`SndEngine::VolumeAt`**: two `if`s for the clamp (not `else if`) and
  `v = 127 - v;` before the table read bring it to the table's address
  only: the original forms it with `la` and `addu`, which GCC does with
  split addresses. With split addresses it matches, but `SndEngine::SetOutput`
  doesn't.
- **`SoundSlot::FreeAll`**: matches with `ClearFlags` and
  `-fno-rerun-cse-after-loop`, which breaks `Dir::Find`.
- **`SndEngine::FreeAll`** (frees every slot and voice) has the same loop as
  `SoundSlot::FreeAll`, writing the flags field twice through two pointers
  (`unk6 = 0`, later `unk6 &= ~1`).
- **`SndEngine::Start`** (starts a sound in a free slot): close in shape; the
  order of the slot's stores and of the serial number's load differs in
  every order tried.
- Also tried for the library as a whole: `-fno-delayed-branch` (matches
  `SndEngine::SetOutput` with split addresses, and breaks nearly everything
  else).

## Third pass

Four more functions written, all parked, and some negative results worth
keeping:

- **`Dir::Compare`** (compares a name with a directory entry's, ignoring
  case): the original range-checks the unsigned byte (`(u32)(c - 'A') <
  26`) and compares sign-extended ones, reading the entry's byte signed
  for the zero test and unsigned for the value: a `tolower()`-style
  macro. Closest: 37 of 45 off.
- **`SoundSlot::Collect`** (frees the slots whose voices all stopped, returns
  a free one): the same freeing sequence as `SoundSlot::FreeAll` and
  `SndEngine::FreeAll` (`unk4 = 0; unk0 = -1; unk6 &= ~1;`), so likely a
  shared macro or inline. An inline `FreeSlot()` alone didn't help.
- **`SoundSlot::KeyOff`** (keys off a sound's voices along its chain of
  notes): the original keeps `0xFF` in a saved register and jumps back to
  the top of the outer loop; `while (1)`, `goto` and `do` forms all miss.
  (Matched in the fourth pass: the `0xFF` as a `u8` set in the loop.)
- **`SndListenerPlace`** (places the listener): struct copies of four
  vectors, then an angle with `ratan2`; libgte's `copyVector` macro shape
  was further off than a plain struct assignment (56 of 65). (Matched in
  the fourth pass: an inline that copies a word at a time.)
- The slot loops are no better as C (`cc1`) than as C++, nor with GCC
  2.7.2, 2.8.0 or 2.8.1 (fetched for the test): 2.91.66 is closest
  throughout. `-fsigned-char` changes nothing that matters.
- The 3D functions' divisions have no checks: they're library code.

## Fourth pass

Twelve more match (two of them were parked), and the last five
functions are written and parked: 32 of the 43 match, the other 11 are
parked. What did it:

- **Why the voice loops wouldn't strength-reduce.** `Voice::UpdateAll`'s
  loop came out indexing `i * 16 + SndEngine::s_voices` on every access, the
  original walking the fields with pointers. GCC's loop dump
  (`tools/try_func.py ... --cflags=-dL`) said why: the array's address
  was "not desirable" to hoist (computed once, the loop too long for it
  to pay), and the one address "not worth" reducing. Written
  `(&SndEngine::s_voices[i])->field` each access computes it again, so it's
  hoisted and every field gets its pointer: `VOICE(i)`. The constants
  the original keeps across the loop (`-1`, `1`) had to be locals set in
  the loop, so they're hoisted first, in the original's order.
  `Voice::StopAll` was found with the permuter (a `Voice *` taken after
  the first store), then reduced to the same two changes.
- **The note chains.** `SndEngine::Play3D`, `SndEngine::Play` and
  `SoundSlot::KeyOff` follow a sound's notes (`note += note[3] * 44` until
  `0xFF`); `u8 end = 0xFF;` set in the loop puts `0xFF` in a saved
  register as the original has it. The voice entry's address is taken
  once and passed on, and the result counter is zeroed before the
  slot lookup.
- **The 3D functions.** The vector copies are three loads then three
  stores (`CopyVector`), not a struct assignment. `ratan2`'s second
  argument is divided first, through a variable. `SndEmitterPlace` needs
  the shift function `VecShrTo` declared `void` (it returns its
  destination; with that declared, the registers after the call differ).
- **The voice's owner.** A voice's 0xC field is the `SlotVoice` of the
  sound that has it (set to -1 when the voice is taken away):
  `Voice.owner`. The bank's directory starts the bank file; its pointers
  are offsets until `SndEngine::LoadBank` relocates them, `records` is the VAB
  (header and programs) and 0x1C its samples, sent to SPU memory and
  then freed.

- **`SndEngine::LoadBank`** (loads the bank), from 54 off: the permuter found
  the chained `p = *(u16 **)(vab + 0x1C) = ...` and the samples'
  relocation before `SndEngine::s_vab = ...` (to 10); `SndEngine::s_spuState |= (flags &
  0x80) ? 4 : 2;` rather than an `if` with a `|=` in each branch (to 3:
  GCC merges the two identical stores only after scheduling, so the
  loop's constants couldn't move above them); and the four stores at
  the end in one of the 24 orders, found by trying them all (to 0).

Parked:
- **`SndNote::Play3D`** (a note placed in 3D): 23 off, the order of the
  parameter copies in the prologue and of the volume multiplications.
- **`Voice::Collect`** (frees stopped voices): the same `la`-per-field
  problem as `Voice::Reset` and `SoundSlot::FreeAll` (matching_techniques.md,
  "Open problems"), and `~1` in a register.
- **`SlotVoice::Start`** (starts a voice: fills libspu's `SpuVoiceAttr` from
  the note and its VAB tone): the original takes `&SndEngine::s_voices[v].owner`
  as `la D_800C9F7C` + an index, which GCC only does with split
  addresses; with them the frame, the saved registers and most of the
  code line up, once the result is returned through one exit (`r` in
  `$fp`), `|x|` is the branchless `ABS()` and the tone's fine tune is
  read before the pitch. Left: the two volumes are multiplied in the
  other order.
- **`SndNote::FindVoice`** (finds a voice, stealing the lowest-priority one):
  the original walks the voices of a pair with three pointers that serve
  both, and reads the priority (`Voice.unk8`) as a `u16`.

### The flags, function by function

Every function compiled with each of the two flags in question (the
library's `-mno-split-addresses` dropped; `-fno-rerun-cse-after-loop`
added), matched or parked:

| Functions | Unsplit addresses | Second CSE pass |
|---|---|---|
| `Voice::StopAll`, `Voice::UpdateAll`, `Voice::Status`, `SndEngine::SetOutput` | needed | needed (`Dir::Find` too) |
| `SndEngine::VolumeAt` | breaks it (it matches only without) | either |
| `SlotVoice::Start` (parked) | the original's shape only without | either |
| `SoundSlot::FreeAll` | needed | breaks it (it matches only without, with `ClearFlags`) |
| `SoundSlot::Of` | needed | either |
| `SndEmitterFacingVolume` | either | needed |
| every other matched function | either | either |

So no one set of flags builds the whole chunk, but the conflicts fall in
address ranges: the voice code up to `SndEngine::SetOutput` needs both; the
note code from `SndNote::FindVoice` (`SlotVoice::Start`, `SndEngine::VolumeAt`) wants
split addresses; the slot code around `SoundSlot::FreeAll` and `SoundSlot::Of`
unsplit addresses without the second pass; the 3D code at the end the
second pass. That's the shape of several source files built with
different options (libraries.md). Testing it means cutting chunk_00
into one chunk per supposed file, each with its flags; not done yet.

Tried for those loops, without effect: `(&a[i])->`, constants in the
loop, `short` for the flags, the array defined in the file or of unknown
size, split addresses. `-fno-rerun-cse-after-loop` still fixes
`SoundSlot::FreeAll`, and now breaks three more matched functions.

## Group D1: the chunk cut in four

The ranges above held: chunk_00 is now four chunks, one per supposed
source file, each with its flags (libraries.md has the table): chunk_00
(0x80011820, the voices and banks) and chunk_00d (0x80013440, the
listener) with the library's, chunk_00b (0x800121F4, the notes) with
split addresses, chunk_00c (0x80012F40, the slots) with
`-fno-rerun-cse-after-loop`. `SndEngine::VolumeAt` and `SoundSlot::FreeAll` match
with their parked C; every matched function still does.

How it was checked: the chunk compiled with each flag set and every
function compared, the matched ones against the build's object and the
parked ones (aligned) against their `.s` (the quick check in
matching_techniques.md, "When a flag fixes one function and breaks
another"):

| Flags | Breaks | Parked functions it brings closer |
|---|---|---|
| split addresses | `Voice::StopAll`, `Voice::UpdateAll`, `Voice::Status`, `SndEngine::SetOutput`, `SoundSlot::Of` | `SndEngine::VolumeAt` (7 to 0), `SndNote::FindVoice` (119 to 113) |
| `-fno-rerun-cse-after-loop` | `Voice::StopAll`, `Voice::UpdateAll`, `Dir::Find`, `SndEmitterFacingVolume` | `SoundSlot::FreeAll` (6 to 0), `SndEngine::FreeAll` (16 to 12), `Voice::Reset` (16 to 14) |
| `-fmove-all-movables` | none | none |
| `-fno-gcse` | `Voice::UpdateAll`, `SoundSlot::KeyOff` | `SndNote::FindVoice` (119 to 113) |

`SndEngine::FreeAll` and `Voice::Reset` are closer without the second CSE
pass too, but sit among the voice functions that need it
(`Voice::StopAll`, `Voice::UpdateAll`); neither matches with it, so the cut
stops there. `SoundSlot::Collect` (24 to 29) and `Voice::Collect` (33) in
chunk_00c are no closer without it.

`SndEngine::Start` (starts a sound in a free slot), 19 to 9 aligned: the
original leaves `$a0` alone for `SoundSlot::Collect`, so `id` is passed on
(its parameter is unused), and with the slot's address taken first and
the serial number read from the global in each use, the shape is the
original's. Left: the original reads the serial number and the slot's
flags before its first stores. Reading them into locals first doesn't
do it, in any of the orders tried (about 2,000, with
`tools/sweep.py edits`): this build then reads them after the stores.
`SndNote::Play3D` (17): `-fno-schedule-insns` takes it to 13 and breaks
six matched functions of chunk_00b; nothing in the source moved its
multiplications.

`SoundSlot::Collect` (29 to 17 aligned) and `Voice::Collect` (33 to 23) walk
a slot's voices with a pointer stepped in the loop (`SlotVoice *v =
slot->voices; ... j++, v++`), as the original does (`lb 0($a1)`, `addiu
$a1, $a1, 2`), and `SoundSlot::Collect` clears the flag through `ClearFlags`.
What's left in both is the open problem (matching_techniques.md, "Loops
from 0 over a global array"): this build takes the fields' pointers from
one `la`. Writing the fields as `SndEngine::s_slots[i].field` gives each its own
`la`, but the rest then goes further off (23 to 30 aligned).
`SndEngine::FreeAll` under `-fno-rerun-cse-after-loop` with an inline that
frees the slot (`FreeSlot`) comes to 8 aligned, the first store to
`unk6` then through a pointer of its own as in the original; it would
need a chunk of its own with that flag, which isn't worth it until it
matches.

Re-splitting a library chunk: splat writes a chunk's `.s` files only
where its source is in `src/`, so the new sources go there for `make
split` and then back to `src/langimg/`, `tools/chunks.py relink
langimg` after (libraries.md, "Moving a chunk into a library").

## Group D1b: the arrays are small data to cc1

The "each field's pointer from its own `la`" problem was a cost: loop.c
gives every field of `SndEngine::s_slots[i]` a pointer of its own (each
initialised from the field's address, `SndEngine::s_slots+6` and so on), and CSE
then rewrites those constants as one register plus offsets because an
`addiu` is cheaper than an `la`. mips.h costs an `la` one instruction,
not two, when the symbol is small data to cc1 (`SYMBOL_REF_FLAG`, size up
to its `-G`). The egcs 1.1.2 sources (loop.c's `combine_givs_p` and
`express_from`, cse.c's `use_related_value`, mips.h's `CONST_COSTS`) and
GCC's dumps (`-dL`, `-ds`) led there; `--cflags=-G1024` tried on
`SndEngine::FreeAll` matched it. `-G600` (the slot array's size) is the least
that works, `-G599` gives 6 aligned. cc1 alone gets it (the library's
CFLAGS come after the Makefile's `-G8` on cc1's command line, maspsx keeps
`-G8`), so the arrays are still reached with `lui`/`addiu`.

Every function of the five sound chunks compiled with and without it: no
matched one changes, and with it chunk_00c no longer needs
`-fno-rerun-cse-after-loop` (`SoundSlot::FreeAll` keeps its `la`s with CSE's
second pass on), so that flag is gone. chunk_00b takes the `-G` too.

| Function | Aligned before | After | What |
|---|---|---|---|
| `SndEngine::FreeAll` | 16 | matches | the `-G`, and the freeing as an inline, `FreeSlot` (`unk4 = 0; unk0 = -1; ClearFlags(&unk6, 1)`), after `unk6 = 0` |
| `SoundSlot::Collect` | 17 | 5 | the `-G`, the slot pointer for every field, `FreeSlot(slot)`; left: the scheduler's order for the slots' `la` and the pointers' steps (the permuter, run briefly, found only noise) |
| `Voice::Collect` | 23 | 18 | the `-G` alone; left: `slot->unk6 &= ~1` is `andi 0xFFFE` here, an `and` with `-2` in a register in the original (`ClearFlags` and `FreeSlot` don't change it), and register choices |
| `Voice::Reset` | 16 | 12 | the `-G` alone; left: the original reaches `unk4` through `unkA`'s pointer (`sw $zero, -6($v1)`), which loop.c's `express_from` only does when the first giv's offset is a constant. 81 forms (each field as `SndEngine::s_voices[i].`, `v->` or `VOICE(i)->`) are no closer |
| `Dir::Compare` | 25 | 20 | the comparison in the loop's condition (`while ((ca = *a) != 0 && (cb = *b) != 0 && LOWER(ca) == LOWER(cb))`, the range check on the unsigned int, `(u32)(c - 'A') < 26`); left: this build tests only `*a` at the bottom and reads the entry's byte unsigned for its zero tests, the original signed (`lb`) |
| `SndNote::Play3D` | 17 | 15 | `vol *= ...; v = (u32)vol >> 7;` (vol copied to its saved register first); left: the scheduler interleaves the two volumes' multiplications. `-fno-schedule-insns` doesn't, but changes `SndEngine::PlaceFrom`, `SndNote::PlayStereo`, `SndNote::PlayPanned` before it and `SndEngine::Play3D`, `SndEngine::Play`, `SoundSlot::KeyOff` after: it isn't a file of its own |
| `SndEngine::Start` | 9 | 9 | the serial number read once into a variable gives the original's single `lw` but puts the slot's address later: 18 at best over the 6,048 orders of its eight statements (and 14 with the slot's address taken before the `if`); the permuter found only noise |
| `SlotVoice::Start` | 53 | 52 | the `-G` |
| `SndNote::FindVoice` | 113 | 119 | the `-G` (its C was shaped without it) |

So the library's lever was a build setting again, not the source: of the
loops in "Open problems" only the two with other differences are left.
`SoundSlot::Collect` and `Voice::Collect` started from the shape of the pushed
`d1-sound-4` branch (29 to 17 and 33 to 23, the voices walked with a
stepped pointer).

## Group D1c: the pointers' steps and the hoisted constants

| Function | Aligned before | After | What |
|---|---|---|---|
| `SoundSlot::Collect` | 5 | matches | the slot a pointer of its own, stepped before the index (`slot = SndEngine::s_slots; for (i = 0; i < 30; slot++, i++)`): the fields' pointers are then givs of `slot` and loop.c steps them in the original's order (`i++, slot++`: 2 off) |
| `Voice::Collect` | 18 | matches | the same loop (11), `sv = slot->voices` before `all = -1` and `sv++, j++` (9); the library's `-fmove-all-movables` and `FreeSlot(slot)` for the rest: the -1 compared with and the -2 the flag is cleared with are hoisted, get no saved register and are reloaded into `$a3` where they're used (`-dL`: "not desirable" without the flag). Two locals for them (`int none = -1; int mask = ~1;`) matched it first; the flag makes them literals again |

| `Voice::Reset` | 12 | matches | the same pointer (`v = SndEngine::s_voices; for (i = 0; i < 24; v++, i++)`), set after the globals: the fields' offsets from a pointer biv are constants, so loop.c's `express_from` reaches `unk4` through `unkA`'s pointer (`sw $zero, -6($v1)`) |
| `SndNote::Play3D` | 15 | matches | the master volume read into a local after right's first product (`right = pans[127 - pan] * vol; g = SndEngine::s_masterVolume; right *= g; left = pans[pan] * vol * g;`: 2 off), and the scaled volume put back in `vol` (`vol = (u32)(vol * SndEngine::VolumeAt(place[1])) >> 7;`), not in a variable of its own: the product then goes through `$v0` |

chunk_00b matches with any `-G` from 8 to 1024 for cc1 (X1 measured
`SndNote::FindVoice` at 113 with `-G256` or less, 119 with `-G1024`): nothing
there needs the arrays small, so its `-G1024` is only the library's.

`SndEngine::Start` is still 9: the original's two loads (the serial number,
the slot's flags) come before the slot's first two stores. sched.c
schedules backwards, and two stores nothing depends on (priority 1) end
up first in the block unless they depend on those loads; with the slot's
address traced to `SndEngine::s_slots` (alias.c's `find_base_value`) the serial's
load doesn't conflict with them. Reading both into locals first (`s =
SndEngine::s_slotSerial; f = slot->unk6;`) still leaves the stores first (18); a
`volatile` read of the serial changes nothing.

Also tried in group D1c, no closer:

- `Dir::Compare` (20): the original's loop has both bytes' tests at
  its bottom and a copy of them before it (`b`'s byte read twice there,
  `lb` to test it and `lbu` for its value): a `for` or `while` on `*a &&
  *b` with the comparison as a `break` in the body (`b` as `s8 *`) gets
  the copy before the loop (23) but only `a`'s test at the bottom, which
  jumps back into the copy's `b` test; a `do`/`while` under an `if`
  doesn't help.
- `SlotVoice::Start` (52): `tools/sweep.py greedy` gets 45 only through a
  `do { } while (0)` around `*owner = sv;` (splitting `left * level >>
  14` alone: 51); the left volume's multiply still comes after right's.
- `SndNote::FindVoice` (119): the voice walked with a pointer stepped with
  `i` (`v->`, `v[-1].`) gives 198 instructions of the original's 196
  (208 now) but 132 aligned.

## Group D1d: the voice search reshaped

`SndNote::FindVoice` went from 119 aligned to a match, in steps:

| Change | Aligned |
|---|---|
| the voices walked with a pointer of their own (`v = &SndEngine::s_voices[i]; for (; i < 24; i++, v++)`, `v->`, `v[-1].`) | 132 |
| the same `v` after the loop for the stolen voice (`v = &SndEngine::s_voices[best]`, the pair's second test `v[-1].unk0`) and for the voices taken (`v = &SndEngine::s_voices[found]`): the original keeps it in `$s0` across the call | 99 |
| `found = best;` once, after both stolen voices: the two `addu $t5, $s3` are reorg's, one filling the stereo test's delay slot from the target. With it in both blocks too (as before), CSE drops the second, `found` crosses the call and gets a saved register | 46 |
| the flags read before the tests (`u16 f = v->unkA;`, `f2` the same): the original loads them before the branches | 24 |
| the loop's index a variable of its own, `for (i = first; ...)` after `first = Voice::s_count` (the original copies `$a0` to `$v1`) | 32, and the pre-loop part matches |
| the second voice's index in a local (`int prev = best - 1;`, used for `VOICE(prev)` and the shift): `VOICE(best - 1)` folds to `best * 16 + (D - 16)` | 19 |
| `v++, i++` | 18 |
| `free = free && free2;` (was `free ? free2 != 0 : 0`): the original's copy of the second free test (`addu $t0, $v0` in a delay slot) | 39, the original's length |
| `pri2 = 0;` after that line, not at its declaration: the `&&`'s 0 and `pri2`'s share `$a0` | matches |

The `free2` type (`u8`, `s8`, `short`) changed nothing; `pri2 = 0` after
the `?:` form was 11 worse than at the declaration, so each of the last
two steps looked like a loss alone.

The other three, still parked:

- `Dir::Compare` (20 to 19): stmt.c's `expand_end_loop` rolls a
  `while`'s exit test to the loop's bottom, and with it everything up to
  the last conditional jump to the loop's end within 30 insns of the
  first: an `if (...) break;` in the body is one, so the comparison went
  to the bottom too. Written `if (LOWER(ca) == LOWER(cb)) { a++; b++; }
  else { break; }` it stays in the body (`while ((ca = *a) != 0 && *b !=
  0)`, `cb = *(const u8 *)b;` first in the body), and jump.c then copies
  the rolled test before the loop (`duplicate_loop_exit_test`): the
  original's top half. Left: cross-jumping merges the bottom's test of
  the entry's byte with the copy's (identical code), so the bottom tests
  `a` and jumps into the copy. In the original the two differ (the copy
  `lb` to test and `lbu` for the value, the bottom one `lbu` for both),
  so they weren't merged; `(cb = *(const u8 *)b) != 0` in the condition
  gives the copy the bottom's form, and they're merged again (18). With
  the comparison in the condition too (`... && *b != 0 && (cb = *(const
  u8 *)b, LOWER(ca) == LOWER(cb))`) the test can't be copied (its `?:`
  has labels): 16 aligned, but the loop entered at its bottom, no copy.
  An explicit `if` and `do`/`while` (20) and `for` forms (23 to 28) are
  no closer.
- `SndEngine::Start` (9): sched1 decides it (`-dS`/`-dR` dumps). In sched2
  the slot's register (`$v1`, set four times) has no known base, so with
  the serial number read through a one-field struct (`/s`, the
  struct/scalar rule of `anti_dependence` off) every access keeps
  sched1's order. In sched1 the slot's pseudo has `SndEngine::s_slots` as its
  base: `find_base_value` takes the symbol from either operand of the
  `plus`, and two symbols never conflict (`base_alias_check`), so the
  slot's two stores (priority 1, nothing after them) are scheduled last,
  backwards, which is first in the block. Only a pseudo whose first set
  has no base (`record_set` keeps 0 after it) or an argument's `ADDRESS`
  would hide it; no natural source found gives either. A `do { s =
  SndEngine::s_slotSerial; f = slot->unk6; } while (0)` (the `LOOP_END` note is a
  barrier in both schedulers) puts the two loads first, but the slot's
  address after `h`'s computation (25). Every single read of the serial
  is 25; the parked one (two reads) stays the best.
- `SlotVoice::Start` (52): its `$fp` holds `&SndEngine::s_voices[0].owner` for both
  owner stores and `r` (0 at the start, 1 at the end) around them. The
  second store's index in a local (`int prev = voice - 1; sv[1].voice =
  prev; SndEngine::s_voices[prev].owner = &sv[1];`) gives both the same constant
  (`VOICE(voice - 1)` folds to `voice * 16 + (D - 4)`), and with `-G8` for
  cc1 the original's saved registers follow (29 aligned), but `-G8`
  reaches the entry's fields from the owner's address where the original
  has an `la` of its own (`-G1024`'s); with the chunk's `-G1024` the
  shared constant is rematerialized and `note`, not `r`, gets `$fp` (64).
  Left as well: the left volume's multiply comes after the right's. The
  permuter (on the `prev` form) only found non-equivalent rewrites.

## Group D1e: the loop not rolled, the slot's base

| Function | Aligned before | After | What |
|---|---|---|---|
| `Dir::Compare` | 19 | 14 | the loop as a label and `goto`s (`if ((ca = *a) == 0 \|\| *b == 0) goto done; loop: cb = ...; if (LOWER(ca) == LOWER(cb)) { a++; b++; if ((ca = *a) != 0 && *(const u8 *)b != 0) goto loop; } done:`) and the final test on `ca`, not `*a` (the original tests `$t0`, the loaded byte, there): both tests at the bottom and before the loop, the original's 45 instructions |
| `SndEngine::Start` | 9 | 9 | the cause found, no natural source for it |
| `SlotVoice::Start` | 52 | 52 | not reached |

`Dir::Compare`: a `while`'s condition is expanded as "if (!X) goto drop;
if (Y) goto body; drop: goto end", and `expand_end_loop` rolls the head
only up to its last conditional jump to the end or the drop label, so
`while (X && Y)` moves `X` alone to the bottom; `X && Y && Z` moves `X`
and `Y`, but the copy before the loop is then the same code as the
bottom's and the last jump pass cross-jumps them (16 aligned, the loop
entered at its bottom). An `if (...) break;` or `else break;` near a
`do`'s top is an exit too and takes the body with it
(matching_techniques.md, "Which of a while's tests go to the bottom").
The `goto` loop isn't rolled. Left: the original loads each byte into a
register of its own and copies it to the body's variable (`lbu $t0;
addu $a3, $t0` for `ca`, `lbu $v0; addu $a2, $v0` at the bottom for
`cb`, with `cb`'s `lbu` before the top's test of the signed byte), and
tests `$t0` after the loop; here the bytes are loaded into `ca` and `cb`
directly. Neither an inline for `LOWER` (its parameters are copies:
23 to 30), `cb`'s load before the second test or at the bottom (16, 17),
`u32` variables (14) nor a final `*a == 0` (20) gives the copies, and
GCSE's PRE inserts nothing (the top's exit isn't anticipated on the
`done` path).

`SndEngine::Start`: the original's two loads before the slot's stores need
the slot pointer's alias base unknown in sched1. alias.c's
`find_base_value` takes `SndEngine::s_slots` from the address's `plus`; the base
is lost only when the pointer's first set has none, a later set isn't
relative to itself, or it comes from a call (`$v0` resolves to no base).
An inline returning `0` for `-1` and the slot otherwise (`r` set twice)
puts the serial number's load first, as in the original (22 aligned, a
second test of the pointer remains); `OPAQUE(slot)` 16 to 23; the slot
`volatile` 21; the slot initialised to `SndEngine::s_slots` (two sets) 27, its
other code moving. With `-fno-schedule-insns` the source order is kept
and only sched2 runs (where the slot's register has no base): 2 aligned
(the prologue's `-1` and the `ori`), so the original did run sched1.

## Group D27: `Dir::Compare` matches

`Dir::Compare`: 14 aligned to a match, in two steps.

- **The bytes' copies (14 to 4).** Each byte is loaded into a variable
  of its own and copied, as the original's `lbu $t0; addu $a3, $t0` and
  `lbu $v0; addu $a2, $v0`: `t = ca = *a;` before the loop and `t = *a;
  ca = t;` at its bottom (`t` tested after the loop; chained at the
  bottom too, 14), `cb = *(const u8 *)b;` before the loop and `c =
  *(const u8 *)b; cb = c;` at the bottom, each copy before its test
  (reorg puts it in the branch's delay slot). As ints the copies of `t`
  reach the loop's top from both paths and GCSE's copy propagation
  removes them; `ca` as a `u8` keeps them (a zero extension for GCSE,
  made a move by combine). `OPAQUE(ca)` after each copy kept them too
  (7), with the copies out of the slots. With the copies, `r` takes the
  original's `$t1` by itself.
- **`OPAQUE(cb)` at the loop's top (4 to 0).** With the copies, GCSE's
  PRE computed `cb`'s sign extension (the `sll` both arms of its `?:`
  start with) once, before `ca`'s range test (`-dG`: a new pseudo set
  there and after `cb`'s load before the loop), and it took `$a3`, free
  once `ca` is dead; reorg then hoisted it into the first test's slot.
  The original computes it in each arm, into `$v0`, and reorg merges the
  two into the second test's slot. The asm makes `cb` a new value at the
  loop's top, so the shift isn't anticipated across `ca`'s test. Without
  it, the comparison written `LOWER(cb) == LOWER(ca)` was the closest (4
  aligned, the two `sll`/`addiu` pairs reading `$a2` and `$a3` the other
  way round). Tried before the asm: `!(... != ...)`, the difference
  against 0, the results in locals in either order (4 to 19); `cb` and
  `c` as `u8` (8); `ca` or `cb` pinned to `$a3`/`$a2` (13 to 23).

`SndEngine::Start` (9, unchanged): the slot's base made unknown in sched1
(`slot = (SoundSlot *)(h * 20);` then the table added in a second
statement, so the pointer is set twice; 18), the serial read once into a
local in every order of the other six statements, with the slot pinned
to `$v1` and behind `OPAQUE` (360 orders, 10 at best): with the base
unknown, the stores keep the source's order relative to the serial's
load, but the serial's store and the flags' load then move.

## What went wrong on the way

`tools/try_func.py` at first compiled a function even when its source
still had the `INCLUDE_ASM` (or kept the C under `NON_MATCHING` without
the define), and so compared the original's instructions with
themselves. Several variants "matched" that way, and three functions
were unparked on it before the build said otherwise. It now refuses
both cases (matching_techniques.md, "Pitfalls").

## Group D30 (tries, nothing kept)

`SndEngine::Start` (9, unchanged). The slot computed as `h * 20` (or
`h * sizeof`) and then added to the table in a second statement, each
with five bodies (the serial and the flags read into locals first, the
flags' store last or before the serial's, the slot's stores before or
after `h`'s): 18 to 25. In those builds the slot's two stores still come
first: the two sets are folded back into one sum with the table's
symbol, so alias.c still finds `SndEngine::s_slots` as the base. With the plain
slot and the flags read into a local after `h`: 9, the parked form's
count.

## Group D40: `SndEngine::Start` matches

9 aligned to 0 (40 instructions, the original's count; the parked form
read the serial number twice, 41). From the form with the serial and the
flags read into locals first:

- **The loads before the slot's stores: `do { } while (0)`s.** The loop
  note makes the insn after it a barrier in sched1 (group D35c's rule).
  One before the slot's first store holds both loads above it (5
  aligned with the serial pinned to `$a2`). A pinned set isn't raised,
  so without the pin the serial's load drifts; with it, the order is
  the original's.
- **h's low bits before the loads, the `0` store right after the `id`
  store.** A second `do` after `h`'s low bits (computed before the
  loads, as `h &= 0x1F; h |= (id & 0x3FF) << 5;`: one statement leaves
  the `andi` in a new register) and a third after the `0` store: every
  instruction in the original's place. The barrier between the loads
  and the stores is then no longer needed: the pinned loads, unraised,
  float up to the barrier after `h` by themselves.
- **The registers.** The flags pinned to `$v0`, and `OPAQUE(slot)` after
  the slot's address: with the address traced to `SndEngine::s_slots`, local
  alloc kept the slot in `$a0` and the table's `la` in `$v1` (13
  aligned); through the asm, the slot takes `$v1` as the original's.
  Pinning the slot instead does nothing (CSE reads the sum's pseudo at
  each use and the copy dies).

Each of the remaining workarounds is needed: without `OPAQUE` 13, the
serial's pin 16, the flags' 5, either `do` 1 to 20.

## Group D42

`SlotVoice::Start` from 52 aligned to 15 (196 instructions for 194),
still parked:
- The owner fields through an array of their own, `extern Owner00b
  D_800C9F7C_s[] asm("D_800C9F7C");` (a 16-byte struct with `owner`
  first; the label is in bss.bss.s), stored as `D_800C9F7C_s[voice].owner
  = sv;` and `D_800C9F7C_s[voice - 1].owner = &sv[1];` (27). Of unknown
  size, the symbol isn't small to cc1 under the chunk's `-G1024`, so its
  address is split, and its `%hi` goes in `$fp`, the register `r` has
  outside the branch, as the original's (it keeps the whole address
  there). Through a `u8 []` with `voice * 16`, nothing changes (52); the
  second index in a local (`prev`) is 16, without it 15.
- The volumes in new locals (`int l = left * level >> 14; ... int rt =
  right * level >> 14;`) instead of the parameters set again: the left
  multiply now comes first, as the original's (16).
- `prog` with the index first, `(u8 *)(note[0] * 16 + (int)vab)`: the
  `addu`'s operands in the original's order (15).

Left: the original keeps the owner array's whole address in `$fp` and the
voice's (`SndEngine::s_voices + 16 * voice`, `$a2`) for `unk8` and both `unkA`
accesses; ours adds the `%lo` at each owner store and adds the index to
`SndEngine::s_voices` again for each `unkA` access (the two extra
instructions). Tried:
- The array declared `[24]`: small, an unsplit `la`, but rematerialized,
  and `note` then takes `$fp` with `r` spilled (53). Through a local with
  `OPAQUE` (after including `match.h`), sized or not: the same (53).
- Pinned to `$fp` (`register Owner00b *ob asm("$30")`), with `r` pinned
  there too or not: 68-97.
- The voice's address through a local (`Voice *vp = &SndEngine::s_voices[voice];`
  for `unk8` and `unkA`): 194 instructions, but the frame grows by 8 and
  `r` is spilled (57). `VOICE(voice)->` for the three: 15, the same.

## Group D45

`SlotVoice::Start` matches (15 aligned to 0). `tools/regprio.py` on the
`vp` form above (194 instructions, 57 aligned) showed why `r` was
spilled there: `note` (7 refs over 212 insns, priority 660) now
outranked `r` (3 over 46, 652), and took `$fp`; in the original `note`
is the one spilled (to its argument slot, reloaded into `$t3`). Then:
- `r = 1` after `if (!again) SpuSetKey(1, bit);` instead of before it:
  `r`'s life is 42 (714), it takes `$fp` and `note` the stack, and reorg
  copies the `r = 1` into the `bnez`'s slot, keeping it after the
  `SpuSetKey` as well (the original's two `addiu $fp, $zero, 1`): 19
  aligned, 196 built.
- The owner stores back to `SndEngine::s_voices[voice].owner` and
  `SndEngine::s_voices[voice - 1].owner` (the `D_800C9F7C_s` array dropped): the
  constant `SndEngine::s_voices + 12` (the label the disassembly calls
  `D_800C9F7C`) stays in `$fp` and the voice's address in `$a2`: 194
  built, 1 aligned. Before `r`'s change this form had given `note` the
  `$fp` (53).
- `&sv[1]` through a local (`SlotVoice *n = &sv[1]; n->voice = voice -
  1; SndEngine::s_voices[voice - 1].owner = n;`): its `addiu` ahead of the `sb`,
  as the original's. `sv++` instead: 43.
