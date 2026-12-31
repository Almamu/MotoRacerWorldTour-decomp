# The game's chunk_38: a race's bikes and their controls (#39)

The race of chunk_37 (`Own38`) and its run's five bikes (0x568 bytes):
- a counter at `gMr3SetupStaticUsers`, a call when it reaches 1 and another when
  it's back to 0;
- a bike set up: its controls cleared (`BikeControls::Clear`: 16 bytes, a
  table of 32 and one of 24, then `BikeControls::NewFrame`), its body pointed back
  at it, then the calls for its kind (`CModuleMr3::SetupBike`, parked);
- a bike's calls by kind when its state's first byte is set;
- a bike's controls read into flags (the two shorts at 0 and 2 or'ed),
  two of them dropped by the value at 4, then set by its state
  (parked);
- the bikes of kind 1 in the race passed to chunk_45's table at 0x308
  (`ReplayInput::SetControls`, `ReplayInput::SetParity`, `ReplayInput::Play`, `ReplayInput::CheckParity`),
  by the race's flags and the frame's time;
- a configuration's blocks copied into the run (parked).

One file, `src/langimg/chunk_38.cpp`, 0x8005D15C-0x8005F464.

17 functions: all match (the last, `CModuleMr3::Start`, in Group D5e).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, one small
global (`gMr3SetupStaticUsers`).

## Notes

- **The callees' real prototypes.** chunk_45 defines the table's
  functions: `ReplayInput::CheckParity` returns an `int`, and with that
  `CModuleMr3::ReplayCheck` matched (declared `void`, one register differed);
  `ReplayInput::SetControls` takes three arguments, and `CModuleMr3::RecordControls` passes its
  own second and third on (the original keeps `$a1` and `$a2` free in
  its loop). `MotorConfig::ApplySetup` (hand-written asm) also takes a third, the
  element whose fields its first two are.
- **Loops entered at their body.** The loops over the five bikes jump
  into their body and test the count at the top of the next pass: `i =
  0; b = o->m_378->m_2E8; do { ...; b++; } while (++i < 5);`. A `for`,
  with either step order, came out rotated.
- **A `continue` that skips the step.** `CModuleMr3::ReplayCheck`'s path for a
  frame time of 0 counts on without moving to the next bike: `if
  (!gTimerFrameMs) continue;` before the `b++` at the end of the body.
- **Constants as locals.** The same loops keep 1 and 2 in registers:
  `int one = 1;` (and `two`) in the body.
- **The found path through the common return.** `CModuleMr3::ReplayPlay` returns
  `$s2`, -1 until found: both paths of the found bike end in `break`, and
  one `return r;` follows the loop.
- **A return per test.** `CModuleMr3::ReplayRecord`: `if (!o->m_308) return 0; if
  (!(o->m_378->m_00 & 0x54)) return 0; if (o->m_304) return 0;`.
- **The body read first.** `CModuleMr3::PlaceBike` reads the bike's body
  pointer before testing its state's byte.
- **Parked.**
  - `CModuleMr3::SetupBike` (the calls for a bike's kind): the race's mode in
    `$a0` where the original has it in `$v1` (7 off). The slot's 11-byte
    name copies as a struct of `s8`.
  - `CModuleMr3::RaceEntryControls` (a bike's controls read into flags): its `switch` is
    a jump table for 0 to 4 (`case 0: case 2: break;` gave it); the
    original then loads the run's word at 0x1E08 before the last call
    and doesn't use it. GCC drops that load; read through a `volatile`
    pointer it was 13 off.
  - `CModuleMr3::ReplayRestore` (a configuration copied): the 12-byte record's copy.
    The original loads and stores its two words at their offsets, then
    its two halves through the records' addresses, the result in `$v1`;
    an inline function copying the four fields takes the source's
    address after the first word.
- **Still asm.** `CModuleMr3::Start` and `CModuleMr3::RaceEntryStep` (614 and 681
  instructions); `CModuleMr3::RaceEntryHitWalls` matched later (see the follow-up below).
- **`CModuleMr3::ApplyOptions` (fifth pass).** The picks' table is indexed by bytes
  (the index shifted before the table's `lui`), and each struct copy goes
  through a pointer to its destination taken first (`Set38 *d =
  &gP1DigitalHandlers; *d = ...;`); assigned directly, the source's address came
  first and the copy loop's registers were swapped.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::Start` | matched (D5e) | the race set up |
| `Mr3SetupStaticFini` | matches | the counter down, a call at 0 |
| `Mr3SetupStaticInit` | matches | the counter up, a call at 1 |
| `CModuleMr3::ResetBike` | matches | a bike set up |
| `CModuleMr3::SetupBike` | matched | the calls for a bike's kind |
| `CModuleMr3::PlaceBike` | matches | a bike's calls by kind |
| `CModuleMr3::RaceEntryControls` | matched (wave 4) | a bike's controls into flags |
| `CModuleMr3::RecordControls` | matches | the bikes passed to `ReplayInput::SetControls` |
| `CModuleMr3::ReplayRestore` | matches | a configuration copied |
| `CModuleMr3::ReplayRecord` | matches | a bike of kind 1 passed on with the time |
| `CModuleMr3::ReplayPlay` | matches | a value read for a bike of kind 1 |
| `CModuleMr3::ReplayCheck` | matches | a bike of kind 1 passed to `ReplayInput::CheckParity` |
| `CModuleMr3::RaceEntryStep` | matched (wave 6) | a bike's step: the replay's or the physics' |
| `CModuleMr3::RaceEntryHitWalls` | matches | the bike's contact points against two shapes |
| `CModuleMr3::ApplyOptions` | matches | the players' picks copied to the globals |
| `BikeControls::BikeControls` | matches | a bike's controls cleared, returned |
| `BikeControls::Clear` | matches | a bike's controls cleared |

## Second pass

- `CModuleMr3::RaceEntryControls` came from 83 to 39 off with its parameters copied into locals; still parked.

## Group B follow-up

- `CModuleMr3::RaceEntryHitWalls` matches: the bike's front and back contact points
  (0x234 and 0x240 of its body, each shifted by 5) looked up in the body's
  two collision sets with chunk_04's `CollPos::Move`, the hits' normals
  fetched, and chunk_10's `CobjetMotoHumain::HitWall` called with the four vectors by
  value; tried again once when that call returns non-zero (and the
  bike's byte at 0x188 is clear). Three things made it
  match:
  - the retry is a `goto` back to a label, not a loop: as a `for (;;)`
    GCC hoisted the contact points' addresses out of it;
  - the front point's address is a pointer set right after the label
    (`top: pa = &a;`): `reorg` then copies that first instruction into the
    backward jump's delay slot, as in the original;
  - the early exits go through one `out: return r;`, so the result comes
    from its saved register; written as `return r;` GCC returned the
    constant 1.

## Large functions

- `CModuleMr3::Start` (614 instructions, the race set up: the cameras from the
  ghost's model, the run's list, the racers' names "n_curmotoX" with their
  number, the bikes' values through chunk_41's `MotoAi::Setup`, the HUD's
  colours) is written in full and parked: 609 instructions against 614,
  529 off. The original rebuilds the tables' addresses (`gMr3PlaybackPath`,
  `gMr3RecordingPath`) for each call where GCC keeps them in saved registers,
  keeps the cameras' copy loop in temporaries, and has the race and its
  argument in other saved registers. What came right:
  - the name copied as an 11-byte struct from `gMr3CurMotoXItem` (in `.data`),
    not a string literal (which would go to `.rodata` elsewhere);
  - the HUD's colour through a pointer to its three bytes and an inline
    copy (`Rgb38`); written through `gDisplay` each time GCC read it
    again after every byte;
  - the globals it stores declared plainly (`extern int D_...;`): the
    assembler's `$at` form, as the original's.
  Its struct `Arg38` is new; the file already had a `Set38`, and a second
  one changed the other functions' code.

## Small tables

- `CModuleMr3::Start` from 529 to 504 off, and now the original's size (614
  instructions): the tables `gMr3PlaybackPath` and `gMr3RecordingPath` declared as
  small objects (`extern int gMr3PlaybackPath, gMr3RecordingPath;`, passed as
  `&gMr3PlaybackPath`), so each address is one `la` that GCC builds again for
  each call instead of keeping it in a saved register. Left: the race and
  its argument in other saved registers from the start (`$s4`/`$s1`
  against `$s2`/`$s0`; copying the parameters into locals changed
  nothing) and the cameras' copy loop.

## Second wave, group 3

- `CModuleMr3::SetupBike`: the mode read into a local (`int` or `u32`), the tests
  nested, the global read once, the `1` compared as `kind` and a `switch`
  gave nothing better than the 7 off (the mode in `$a0`); nor did a
  15-minute permuter run (its only gain was a dummy constant).

## Third wave, group 3

- **`CModuleMr3::SetupBike`** (the calls for a bike's kind) matches with the slot
  picked through a block-local copy of the argument: `int slot = k; if
  (mode is 8, 4, 0x20 or 0x10, or gGameMode is 1 or 3) slot = 0;
  s->m_5A0 = &o->m_388[slot];`. Clearing `k` itself put the mode in
  `$a0` (7 off).

## Fourth wave, group 3

- **`CModuleMr3::ReplayRestore`** (a configuration copied) matches with the run read
  into a block-local pointer, the record's two words copied as
  `run->m_1DF8.m_00 = c->m_F8.m_00` (stored at their offsets from the run)
  and its two halves through an inline taking both records' addresses
  (`RecHalves38`): the original's mix of offset stores and address
  registers, and the result in `$v1` (17 off with one inline copying all
  four fields).

## Wave 4 (group 3)

`CModuleMr3::RaceEntryControls` matches, in four steps (39 off before):

- the original's dead load, `lw $v0, 0x1E08($v1)` after the first call,
  is a volatile read, `*(volatile int *)&o->m_378->m_1E08;`: GCC drops
  a plain one. With it the function had the original's size (47 off);
- the flags written through the parameter `f_p` everywhere but in the
  `*f = 2` of modes 3 and 4 (the permuter's): GCC then copies the
  cleared flags into `$v1` (`addu $v1, $v0, $zero`) instead of loading
  them again after the first `if` (13 off);
- the volatile read in a `do { } while (0)`, which keeps the call's
  argument loads after it (9 off);
- the parameters copied into locals in the order `b`, `o`, `f`: `b` in
  `$s0` and `o` in `$s1`, as the original (0 off).

## Wave 5 (group 3g)

`CModuleMr3::RaceEntryStep` (a bike's step: the replay's bike placed from the
recording, with its speed from the distance moved; a player's bike run
through its physics calls, its wheels and body put back on the track,
each wheel's height raised by the surface's bump map, and the replay
recorded; it returns 1) written for the first time and parked, 2 off:
registers only, `len * 1000` ends in `$v1` (the shift's own source)
where the original moves it to `$v0` before the `div`. From the first
draft (227 off by position, 61 lines aligned):
- the return value: the original ends with `addiu $v0, $zero, 1`;
- locals declared in the frame's order (position, angles, matrix,
  difference);
- `int one = 1;` declared before the kind and compared as `kind == one`:
  the constant goes in `$a0`, and the parameters are copied in the
  prologue in the original's order (`o` first) (28 lines to 14);
- `VecSubTo` declared `void` for this chunk (sweep.py ret, 19 to 10
  instructions);
- in the bump's inline, the two halves of the index in locals, `x` first
  (`(map[z + x] - 0x80) * 4`), the null map as `if (!map) h = 0; else`;
  the surface byte read into an `int` first, or GCC loads it with `lbu`
  for the `& 7` (4 to 2).
Not it for the last two: the product in a local, `* 125` then `<< 3` or
`* 8`, `v /= dt` apart, the distance in a local (or in `do { } while
(0)`), an inline for the speed, `VecLength` as `long` or `u32`, the
permuter (1300 iterations).

## Wave 6 (group 3h)

`CModuleMr3::RaceEntryStep` matches. The speed written as three statements on one
variable, `v = VecLength(&d); v *= 1000; v /= dt;`: the product's
last shift then goes to `$v0` (the call's result register, free once the
multiply's last `addu` has read it) and the quotient to `$v1`, as the
original. Every one-expression form (`v = len * 1000 / dt`, the product
in a local, `v = v * 1000 / dt` after the call, `v = ...; v /= dt;`)
leaves the shift in `$v1`, its own source. Found by trying the forms
one after another; the `-dl` dump only showed that local alloc tied the
shift's result to its source in the other forms.

### Wave 8 (group 3l), third batch

The safe sweep kept: `CModuleMr3::Start` (309 to 286 aligned).

## Group 3y (greedy sweep, aligned)

`CModuleMr3::Start`: 243 to 242 aligned, `m_1E39 = 0` after the
`m_1E3C` clear.

## Group D5c

`CModuleMr3::Start`: 242 to 17 aligned (237 off by position, 9 opcode runs out
of place). `--fields` first, then one block at a time with an
opcode-only diff (difflib over the opcodes, to find the structural
spots under the register noise):

- The background colour: both drawing environments' bytes as direct
  fields (`h->m_draw[0].r0 = col[0]; ...`), not through `Rgb38` and a
  pointer to each `r0` (the original's stores at 0x86/0x87/0xE2/0xE3 off
  the display). 242 to 230.
- Every loop over the bikes through a pointer set once before it
  (`RaceEntry *b = o->m_race->m_entries; ... b++`): the original reads
  `m_race` once, where `o->m_race->m_entries[i]` reloads it after each
  call.
- A counter of its own in each loop (`for (int i = ...)`; one `i` for the
  whole function is one pseudo, so every loop's counter was in a saved
  register, and the camera and Track::HasGates loops' counters are
  temporaries in the original). 191 to 123.
- The bikes' loop's `n = 0; i = 0;` before the motor's read, so they live
  longer and rank below `o` in global alloc. 123 to 50.
- The cameras' loop indexing `o->m_444[k]` at each use, the matrix's
  translation read into three locals first (49).
- `D_800D5E70`, `gGameRecords`, `gGameRecordsB` and `gSettingsP1Gear` declared
  small (`extern int`, as chunk_27, chunk_29 and chunk_37 do), so each
  address is one `la` that stays out of delay slots. 47 to 37, and the
  position count from 419 to 121.
- The m_1E39 clear's test was the wrong way round: the original clears it
  when `gGameDemo` is set (`beqz` past the store), not when it's clear.
- The `m = 0` before the `if (x)` in the names loop, the counters set
  before the pointers in the later loops, `run = o->m_race` before the
  CModuleMr3::ResetBike loop. 37 to 17.

Left, in the comment above the function: the Track::HasGates loop's
counter set after its 0x44, the ghost's CModuleMr3::SetupBike call, `n = 0` in a
delay slot and the off loop's 0x42. Two rewrites give their blocks the
original's shape exactly, together leaving only 4 opcode runs out of
place, but each costs registers: without the do-while around
CModuleMr3::SetupBike the race goes to `$a2` (36 aligned), and with the bikes'
loop written `e = Bike38At(...); n = 0; i = 0; b = ...; motor =
BIKE38(e)->m_motor;` its counter comes just above `o` in global alloc
(priority 0.609, 7 references over 23 insns, against `o`'s 0.582) and
takes `$s2` (111 aligned). The `-dl` dump's references and lengths give
these priorities directly (`log2(refs) * refs / length`).

## Group D5d

`CModuleMr3::Start`: 17 to 1 aligned (2 off by position, 2 opcode runs out of
place). `tools/regprio.py` on each candidate, keeping the shapes D5c
found and moving the priorities instead:

- The bikes' loop written `e = Bike38At(...); n = 0; i = 0; motor =
  BIKE38(e)->m_motor;` and no do-while around the ghost's CModuleMr3::SetupBike
  (both shapes from D5c), then a `do { } while (0)` around the ghost's
  CobjetList::Set and CobjetList::FreeSlot: `o`'s five references there
  count twice, 89 to 94 over 918 insns, so `o` (0.614) ranks above the
  bikes' loop's counter (0.609) and keeps `$s2`. 111 to 32. Do-whiles
  around other uses of `o` (Track::GroupAi, CModuleMr3::RaceInit, CModuleMr3::CountEntries)
  moved code across their block boundaries and were worse.
- The bikes' loop's step `b++, i++`: the original bumps the bike
  pointer before the counter. 32 to 31.
- `run` against the ghost's entry. The original gives `run` `$a1`, the
  entry `$a2` and the ghost `$a3`, so `run` (27 references over 103
  insns, 1.05) has to be allocated before the entry (4 over 7, 1.14).
  Assigning `run` in more places raised it but put `run`'s `$a1` where
  the original loads `o->m_race` into a temporary (`$v0`/`$v1`); splitting
  the m_1E39 block's `run` into a variable of its own left `run` at 1.12.
  The permuter (run from the 31-aligned version) found the fix: a `do { }
  while (0)` around the m_1E39 block's body, which counts `run`'s uses
  there twice (31 references, 1.20). 31 to 3; with it every register
  matches.
- The off loop's offset written `n * 0x330` with a counter `n`, not a
  running `off += 0x330`: loop.c turns it into the same running offset (a
  giv), but sets the giv's 0 after the 0x42 it hoists, which is the
  original's order. 3 to 1.

Left: the Track::HasGates loop's `k = 0` and 0x44. In the `-dR` dump
(sched2) they're in the original's order, `k = 0` first, and the
registers are the original's (`$a1`, `$a3`), but reorg fills the
`bnez` delay slot with the 0x44 where the original takes `k = 0`. Neither
register is live at the branch's target. Tried without effect: the
counter declared after the pointer, in the for, a do-while or while loop,
the steps swapped, an index into the entries (`e[k]`, `r->m_entries[k]`),
and `b->m_flags = b->m_flags & ~0x40`.

## Group D5e

`CModuleMr3::Start`: 1 aligned to 0; it matches, the last of the chunk. The
`bnez`'s slot after Track::HasGates is filled by `fill_eager_delay_slots`
from the fall-through, which takes the first insn that sets nothing live
at the target. Under gdb, reorg's `mark_target_live_regs` for the
target (`lw $a0, 0x378($s2)`) had `$a1` live: the forward scan drops it
at Race::MakeBikes's call, then adds it back at a `(use)` marker in the
name loop, left where `m = 0;` (`$a1`) was when the `beqz $a0` took it
into its delay slot from before the branch (`fill_simple_delay_slots`,
which runs first). With `m = 0;` as the first statement of `if (x)`, the
`beqz`'s slot is filled later from its fall-through with the same insn,
no marker is there when the `bnez` is filled, and the `bnez` takes `k =
0` as the original does. The technique is in docs/matching_techniques.md
("A delay slot taken by the second insn ...").
