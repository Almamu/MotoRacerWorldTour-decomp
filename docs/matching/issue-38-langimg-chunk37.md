# The game's chunk_37: a race's bikes and cameras (#38)

The race (chunk_33's `Race33`, here `Own37`) and its run's bikes (0x568
bytes each):
- the bikes counted by kind (1 and 2), then as many of the run's bytes
  at 0x1E26 (for kind 2) and 0x1E24 (for kind 1) written to a table of
  four (`gGameEntryOrder`), the rest -1;
- a bike reset: its fields and flags set, its list's eight entries
  cleared, its body placed (by name, `"n_moto"` and a digit, a matrix
  copied from the object found), the calls for its kind, an entry of the
  run's list at 0x1E40 looked up, the grid node at its position
  recorded;
- the bike at the run's 0x1E2B flagged (0x40) or unflagged by
  `gMr3PlaybackPath`, and a call when the bike at 0x1E24 is in state 3;
- a call by a bike's state (4 or 3).

The race's three cameras (chunk_58's `Cam58`, 0x5C bytes): each reset
from the race's position at 0x3BC, or set from the value at 0x30 of what
`ScreenList::Get` returns (and a scale by the camera's index, from a
table), and its value at 0x5A cleared.

Also a value by index (an 18-case `switch`, then `CModuleMr3::Text`), two
delay loops on a counter's first use, a vector's three shorts passed to
`MatRotation`, and three small calls.

One file, `src/langimg/chunk_37.cpp`, 0x8005B788-0x8005D15C.

21 functions: 18 match, 2 are parked, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, one small
global (`gMr3StaticUsers`).

## Notes

- **The tables declared small.** `CModuleMr3::StoreEntryOrder` stores through
  `gGameEntryOrder` and `CModuleMr3::ShowPlace` reads `gRacePicAspects` by index, the
  index's shift before the address's `lui`. Declared as arrays, GCC
  loaded the address first; declared `extern int` (chunk_47's case),
  `(&gGameEntryOrder)[n++]` matched, and `gRacePicAspects` only by bytes, after the
  other factor: `o->m_3C4.pad * *(int *)((u8 *)&gRacePicAspects + (i << 2))`.
- **The counts through an inline function.** `CModuleMr3::StoreEntryOrder` counts the
  bikes of kind 1, then of kind 2, with chunk_33's loop; each count is
  copied out of the same register. As an inline function taking the run
  (`func_8005B788_count(o->m_378, 1)`) it matched; with the run in a
  local first, the permuter's change, `o->m_378` passed each time, was
  needed.
- **Count-down copies.** The same function copies the counted indices
  with a count going down to 0 behind a `blez`: `if (n2 > 0) do { ... }
  while (--n2);`. `for` loops kept the count going up (`slt`).
- **The last loop's bound.** It then writes -1 to the table's entries
  from `n` to 4, a `blez` on `4 - n` and a `bgez` at the bottom: `k = 4
  - n; if (k > 0) do { ... } while (--k >= 0);`.
- **The bike through an inline function.** `CModuleMr3::ShowGhost` takes a slot's
  bike (or 0) through `Bike37At` into a local, then sets or
  clears its flag; written in place (a `?:` or an `if`) the pointer's
  copy into `$v1` was missing.
- **A load before the stores.** `CModuleMr3::ResetEntry` stores four fields of the
  bike after loading the run's byte at 0x1F44; `b->m_42 =
  o->m_378->m_1F44;` written before the three stores put them in the
  load's delay.
- **A loop counter of its own.** In the same function, clearing the
  run's eight entries with the counter later reused for a call's result
  swapped the loop's two registers; a separate `j` matched.
- **`while (i--)` from 100.** `Mr3StaticInit`'s delay loops start the
  original's count at 99 (chunk_03's "empty loops count from one more").
- **Parked.**
  - `CModuleMr3::PlaceOnGrid` (a bike's body placed): the name's copy matches
    (`name[0] = 0;` then the 8 bytes as a struct, `"n_motoX"`, the digit
    and the terminator), not the matrix's: the original copies it 3, 2 and
    3 words at a time through `$a0`-`$a2`, GCC's block move 4 and 4
    through `$t2`-`$t5`. Loads into locals in that grouping got it to
    `$v0`/`$v1` swapped; the permuter's matches were noise.
  - `CModuleMr3::ShowFinish` (a call by a bike's state): the -1 stored at 0x44 is loaded
    again in the original; GCC keeps the one `k` was compared with in a
    saved register. The permuter's matches reused one variable for -1 and
    for `k`.
  - `CModuleMr3::RaceEntryFindSection` (an entry of the run's list looked up): GCC
    copies the loop's first test before it (the index known to be 0);
    the original tests at the top each time. None of `while`, `do` with a
    `break`, or chunk_25's `while (!done) { if (...) break; ... }` gave
    the layout.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::StoreEntryOrder` | matches | the bikes counted by kind, the table written |
| `CModuleMr3::ResetEntry` | matches | a bike reset |
| `CModuleMr3::PlaceOnGrid` | matches | a bike's body placed |
| `CModuleMr3::RaceEntryFindSection` | matches | an entry of the run's list looked up |
| `CModuleMr3::KeepGhost` | matches | a call by a bike's state |
| `CModuleMr3::ShowGhost` | matches | a bike flagged or unflagged |
| `CModuleMr3::ShowFinish` | matched (group 3n) | a call by a bike's state |
| `CModuleMr3::HidePlaces` | matches | the three cameras reset |
| `CModuleMr3::ShowPlace` | matches | a camera set from `ScreenList::Get`'s value |
| `CModuleMr3::HidePlace` | matches | a camera reset |
| `CModuleMr3::ClearPlace` | matches | a camera's value at 0x5A cleared |
| `CModuleMr3::Text` | matches | a value by index, or 0 |
| `CModuleMr3::TrackName` | matches | a value by index, through a `switch` |
| `Mr3StaticInit` | matches | two delay loops on a counter's first use |
| `MatRotationSV_37` | matches | a vector's shorts passed on |
| `Race::LoadSounds` | matches | two calls |
| `CModuleMr3::RaceInit` | asm | 238 instructions |
| `CModuleMr3::PlacesLayout` | matched | the display's layout (group D10) |
| `CModuleMr3::SetupRaceEnd` | matches | empty |
| `CModuleMr3::SetupRace` | matches (group 3k) | the race set up: every arm stores the tables |
| `CModuleMr3::Setup` | matches | a call and a global copied |

## Group B follow-up, continued

- The chunk is now built with `-fmove-all-movables`: every matched
  function still matches, `CModuleMr3::RaceEntryFindSection` goes from 82 to 75 off and the
  new `CModuleMr3::SetupRace` from 214 to 134 (its loop keeps 4 in `$s7` as the
  original).
- `CModuleMr3::SetupRace` written and parked: the run's mode and laps from the
  settings, two and three of chunk_51's objects made (`operator new` and
  their constructor `Camera::Camera` called directly, as the original), the
  two text tables `gCameraViewDistances`/`gCamViewHeights` picked by the rules' kind and
  the mode, each object's values copied, three buffers made with `new
  u8[]`, then `SkidMarks::Alloc`, `ReplayInput::Alloc` and `SfxSetTwoPlayers`.
  `CModuleMr3::SetupRaceEnd` (empty) now takes the race, as its caller passes it.
  Left: in the third mode's two arms the original loads `gCamSpeedHeights` in
  each, GCC shares it (134 off, most of it a shift).
- `CModuleMr3::PlacesLayout` written and parked (165 off): the display's layout from
  the font's text sizes and the mode, the cameras' `gRacePicAspects` factors,
  and the cameras' fonts and texts. Left: the original keeps the first
  loop's counter in a saved register shared with the second loop, and
  reloads the text's height in another order.
- `CModuleMr3::RaceInit` matches: the race started (the display mode's top
  bits, the sprites' flags cleared by mode, the laps to run times the
  riders, the bikes numbered). The flags are cleared one statement at a
  time on an `int` read from the `u16` field, so each mask stays a
  constant the chunk's `-fmove-all-movables` hoists into a saved register
  (a `short` local reads them signed; a `u16` local folds them into one
  `andi`). The bikes are numbered through a pointer started after the
  counter. Last, from the permuter: the run is also assigned to a second
  variable (`r = run = o->m_378`) before the laps helper, which gives the
  original's copy of it (`$a0` to `$a2`) for the laps' read and write.

## Fourth wave, group 3

- **`CModuleMr3::PlaceOnGrid`** (a bike's body placed) matches with the matrix copied
  by an inline in three blocks of word locals (`MatCopy37`: words 0-2, 3-4
  and 5-7, each block's loads before its stores), the original's 3, 2 and
  3 words through `$a0`-`$a2`. A struct assignment is GCC's block move (4
  and 4 through `$t2`-`$t5`); the same locals reused across the blocks, or
  the translation through `&d->t`, put other registers or an address in.
- **`CModuleMr3::RaceEntryFindSection`** matches with the found flag in the loop's test,
  `while (!done && i < o->m_378->m_1F4A)`: GCC rotates the loop on `done`
  (known 0 on entry, so not tested before the loop) and keeps the count's
  test at the top of the body, as the original. With `while (i < n)` and
  `if (done) break;` at the end GCC copies the count's test before the loop
  (75 off).

## Wave 4 (group 3)

`CModuleMr3::ShowFinish` (54 off) is still parked. No `-fno-*` flag keeps the
compare's -1 out of the store to 0x44 (`-fno-gcse`,
`-fno-cse-follow-jumps`, `-fno-cse-skip-blocks`,
`-fno-rerun-cse-after-loop` change nothing), and neither do a local of
any 32-bit or smaller type, `~0`, a `do { } while (0)` or identical
branches around the store, or an early return. The store's -1 taken
from a `long long` local set at the top of the `if` (the permuter's)
stops the sharing, so no saved register for it, and brings it to 27 off,
with one more instruction: the -1's upper half, which nothing uses. So
the original's -1 is a constant CSE didn't tie to the compare's. Which
source gives that is still open.

## Wave 7 (group 3k)

`CModuleMr3::SetupRace` matches (134 off to 0):

- The last arm of the tables' chain (`else`) stores both tables in each
  of its two branches, `if (f) { F8 = X; F4 = Z; } else { F8 = Y; F4 =
  Z; }`, as the other arms do. Written `if (f) F8 = X; else F8 = Y; F4 =
  Z;`, its stores weren't one sequence, so cross-jumping merged the third
  arm's two branches into each other (its shared `gCamSpeedHeights` load)
  instead of every arm's stores into the last arm's (134 to 15).
- The last 15, `ReplayInput::Alloc`'s arguments loaded in the original's
  order (`m_308`, `m_B4`, then `gMr3BufferSizes`'s fields for the stack
  arguments): `o->m_B4[0]` read through an inline returning it
  (`Width37(o)`, the permuter's). Locals for the arguments, an inline
  taking all of them, or an array alias for `gMr3BufferSizes` didn't change it.

## Wave 8 (group 3l)

The greedy pass kept, parked: `CModuleMr3::PlacesLayout` (165 to 114 in seven
rounds: four `do`s around constant stores, swaps of the view fields'
independent stores, `m_3BC.y` set before the `m_3C4` fields).

### Wave 8 (group 3l), second batch

The aligned sweep kept: `CModuleMr3::PlacesLayout` (a `do` around `o->m_3AC =
0x49`, 95 to 86 aligned).

## Wave 10 (group 3n)

`CModuleMr3::ShowFinish` matches (the permuter's, 54 off before): the -1 stored at
0x44 goes through a local that the other arm sets too (`v = -1; ...
p->m_44 = v;`, and `v = j; CModuleMr3::ShowPlace(o, v, k);`). Written as `-1`,
or through a local set only once, CSE takes it from the register the
`k != -1` test loaded, which then lives across the calls in `$s4`; with
a second set anywhere (even `v = 0; return v;`) the store's -1 is loaded
again, as in the original. `k + 1 != 0` stops the sharing too, but tests
another way.

`CModuleMr3::PlacesLayout` (73 to 61 aligned, 115 to 132 by position): the greedy
sweep's four `do`s around the view's stores and `o->m_3B4` stored before
`o->m_3BC.y` (the original's order).

## Wave 11 (group 3o)

`CModuleMr3::PlacesLayout` (61 aligned): one counter for both loops (`i`, as the
original's `$s2`) gives the text in `$a3` and the counter in a saved
register as the original, but `o` and `i` then swap `$s1`/`$s2` (`i`'s
priority is 12500 to `o`'s 11914: `floor_log2(20) * 20 / 64` against
`floor_log2(83) * 83 / 418`), which costs every `o` access (95 aligned).
The first loop as a `do`, the second as a `do`, the first store out of
its `do`: 95-98. Not kept; making `o` outrank `i` is the lead.

## Wave 16 (group 3s)

`CModuleMr3::PlacesLayout`: 61 to 28 aligned. One counter for both loops, with the
second loop's `i = 2` set just before the `m_3CC.x` call instead of in
the `for` (`for (; i >= 0; i--)`; the original sets it in that call's
delay slot). That makes the counter's live range longer, so its priority
drops below `o`'s and they get `$s2`/`$s1` as in the original (95 to 48;
set before `o->m_3DC = 2;` the 2 is shared with those stores, 52). The
old sweep's `do`s were tuned for the swapped registers: without any of
them it's 45. The greedy sweep from there kept four `do`s and three
swaps (28). Left: `D_800CC088`'s load after the first store's constant,
the first branch's text height and 4 in each other's registers, and the
middle branch's `m_3BC.x`/`z` stored on their own where the original
jumps to the shared tail.

Group 3t: `CModuleMr3::PlacesLayout` to 27 aligned, 231 insns as the original (was
231 with a different shape). The four title ids' arms each make their
own call (`o->m_3B8[i].m_34 = CModuleMr3::Text(o, 0x36);` and so on), which
jump2 cross-jumps into one `jal` with each arm setting `$a0`/`$a1`, as
the original (an `id` per arm with one call after it is 32, a ternary
argument 41). The middle branch's inner `else` stores `m_3BC.z` then
`.x` like every other arm, so `x` is cross-jumped into the shared tail;
`z` isn't, because sched1 moves its `sh $zero` above `m_3B0`'s store
(no dependency) while the original keeps it last and jumps to it (with
`x` first, 22 aligned but nothing shared; `z` before `m_3B0`, a `do`
around either: 36-37). The `do` around `m_3AC = 0x49` is no longer
needed (same count without it).

## Group 3u

`CModuleMr3::PlacesLayout` (27 aligned, unchanged). Storing `z` and `x` through one
inline: as `ZX37(&o->m_3BC, t->m_30 >> 1)` the argument's load comes
before the `z` store, so nothing is shared (24 aligned, 235
instructions). With the inline reading `t->m_30` itself, `lw`, `sra` and
the `x` store are cross-jumped into the shared tail, but `z` still lands
above `m_3B0`'s store (27, in the middle branch alone or in every arm).
The sched1 dump shows why: `z`'s store has priority 3 and `m_3B0`'s 4
(see "Reading the scheduler's decisions" in docs/matching_techniques.md).

## Group 3y

A greedy sweep (aligned) on `CModuleMr3::PlacesLayout`: 27 to 22, but only by a swap that splits the two
branches' shared tail (the original cross-jumps them, `j .L8005CC30`; 4 more
instructions, 119 by position), so not kept.

## Group D3

`CModuleMr3::PlacesLayout` from 27 aligned to 5 (7 by position, 231 instructions,
still parked). The original's three non-split arms don't all jump to one
tail: the 0x54 arm jumps to `vz = 0; vx = ...`, the other two to `vy =
...` before them. Written as `else { if (...) { ... } else { ... } vz =
0; vx = innerW >> 1; }` the last two stores are one block after the arms
(the 0x54 arm then keeps its `m_3B0` store last, which sched1 had moved
below `vz`); the plain arm's stores ordered `m_3AC`, `m_3C4.pad`,
`m_3C4.vy`, `m_3BC.pad`, `m_3BC.vy` (a sweep of the 48 orders) so its
`vy` store has the 0x64 arm's registers and jump2 cross-jumps them, and
the 0x64 arm's `do` around `m_3C4.pad` dropped. The first font read
through a pointer to its entry (`int *f = &gRaceFont0[o->m_3DC];`, from
the permuter's `new_var = gRaceFont0`) gives the table's address the
original's `$s0`, shared with the loop.

Left, two things:

- `D_800CC088`'s load: the original has its `%hi` in a register of its
  own (`lui $v1`, `lw $t0, %lo(D_800CC088)($v1)`) and `0x800000` in `$a0`;
  ours is one `lw` the assembler expands into `$t0`. The load in the `do`,
  after the store, the `do` dropped, `t` set after it, or through a
  `volatile`: no change or worse.
- After `CModuleMr3::Text`, the original reads `o->m_3DC` (into `$v1`) before
  the table's `lui $s0`; ours has the `lui` first. The index read first
  in a local, the sum written with the index first (as ints too), the
  width in a local: the same code.

## Group D3b

`CModuleMr3::PlacesLayout` from 5 aligned to 1 (2 by position, still parked).
`D_800CC088` declared as a table (`extern u8 *D_800CC088[];`) and read
as `D_800CC088[0]`: the address is then computed and split, and its
`%hi` gets a register of its own (`lui $v1`, `lw $t0, %lo($v1)`), with
`0x800000` in `$a0` as in the original. Read as a plain pointer, it was
one `lw` the assembler expanded into `$t0`. A pointer to it (`u8 **pg =
&D_800CC088`) folds back. With that, the `do` around the `m_3B0` store
(the sweep's) is in the way: dropped, 1 aligned.

Left: after `CModuleMr3::Text`, the `m_3DC` reload (`lh $v1`) and the table's
`lui $s0`. sched2 (the backward scheduler, `-dR` dump) has both ready at
the same priority, and picks the load for its "greater potential
hazard", so it lands below the `lui`. The original has it above. The
pointer to the font written as `gRaceFont0 + k`, `k + gRaceFont0`, `(u8
*)gRaceFont0 + k * 4`, `k << 2`, a `short` or `int` index local, the
pointer declared before `CModuleMr3::Text`, the width in a local, the counter set
earlier: the same code or worse. 30 minutes of permuter (-j3) found
nothing.

## Group D3c

`CModuleMr3::PlacesLayout` (1 aligned, unchanged). The last difference read
against egcs 1.1.2's `sched.c` (the chunk's compiler) and the sched2
trace (`-dR -fsched-verbose=5`). After `CModuleMr3::Text`, the block's insns
are `s3 = v0` (M0), `a1 = s3` (M1), the `m_3DC` load (A, `lh`), the
table's `lui` (B) and `addiu` (C), the `sll` (D), `addu` (E), `lw` (F)
and the call. Backwards, F, E, D and C go at T-22 to T-25 in both. At
T-26 the `lui` and the `lh` are both ready with priority 1 (the `lh`
waits two cycles after the `sll`, its only consumer), and
`schedule_select` takes the insn with the largest potential hazard in
the top priority group, the load, so it ends up below the `lui`. The
original needs the `lh` to be not ready at T-26 and the `lui`
to win. Then at T-27 the `lh` beats M1 (the hazard again), which gives
the original's M1, A, B order. The `lui` has no inputs and touches only
`$s0`, which nothing else in the block uses, so its only dependence
is the anti-dependence on the call. Its priority can't rise above 1,
and it can't hold the `lh` back. What would do it, with the cost of each:
- an anti or output dependence of the `lui` on the `lh` (cost 1): the
  original's order exactly, but the two share no register or memory.
- a loop note (`do { } while (0)`) before the `lh`: the `lh` then
  depends on everything before it and everything after it on the `lh`.
  But the note has to come after M1, and expand emits the argument
  moves at the call, after the arguments. Tried (`do { k = o->m_3DC; }
  while (0);`): the `sll` and M1 then follow the `lh`, 3 aligned.
- a note before the `lui`: M1 then follows the `lui` (it reads a
  register, and the barrier insn is the last set of every register).
  With M1 before the note, the `lh` waits for the `lui`'s true
  dependence (two cycles), and M1 gets placed below it.
- `-mcpu`: a load latency of 3 (every cpu but r3000, r3900 and the
  r4x00 ones) would make the `lh` ready only at T-27. But `-mcpu=r4000`,
  `r6000` and `r8000` change the whole function (32 to 37 aligned), and
  `r2000` is the same as now.
So the original's block most likely had one more insn or dependence:
something that reads or sets `$s0` or `$v1` between the call and the
`lui`, which emits no code (a USE or CLOBBER, or a move deleted after
sched2). No source form has given one yet.

## Group D10

`CModuleMr3::PlacesLayout` matches (1 aligned before). The last difference was the
font table's `lui $s0` above the `m_3DC` reload, the sched2 tie described
above (both priority 1, the load wins). The missing dependence wasn't
needed: with the table declared small to cc1 through an asm label
(`extern int gRaceFont0_s asm("gRaceFont0");`, every font read in the
function as `(&gRaceFont0_s)[k]`), cc1 keeps the address as one `la`
(`mips_check_split` refuses `SYMBOL_REF_FLAG` symbols, chunk_35's
`CModuleMr3::BikeEffects`, group D6b). That one insn isn't tied with the `lh`, which
then goes first as in the original; the assembler expands the `la` to the
same `lui`/`addiu` (the chunk's `--small-externs` names only
`gMr3StaticUsers`, so it isn't reached through `$gp`). The alias only for the
first font read (`int *f = ...`) and the loops' reads through the table
gave 15 aligned: the loops reuse that first address, so both have to be
the same symbol. `D_800CC088` stays the split table of group D3b.
