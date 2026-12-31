# The game's chunk_36: the race's checks between frames (#37)

More of the race (`Own36`, chunk_38's `Own38`: a named object of
chunk_23's kind, its vtable at 0x68) and its run's bikes:
- the race's slots at 0xC74 (0x4C bytes each, objects with their own
  vtable at 0xC): one set from the race's values at 0x3B0 and 0x3B4,
  0xFFFFFF at 0x38, 16 at 0x3C, its fourth argument at 4 and a value from
  `gSignImages` at 0x48, then passed to chunk_44's `HudList::Add`
  (`CModuleMr3::ShowSign`);
- a bike's slot started when its bit 7 is set and the dot product of its
  body's vector with its section's direction is negative, or else its
  slot's virtual function called (`CModuleMr3::WrongWay`);
- the race's checks: whether some bike is racing (state 1 or 2, kind 1
  or 3, or the run's flag at 0x1E38), else chunk_34's `CModuleMr3::RaceOver`
  (`CModuleMr3::RacingUpdate`); the bikes of kind 1 given 25 at 0x327 when the run's
  value at 0x1DF4 is under -4000 (`CModuleMr3::StartIdle`); the state of the
  object at 0xB8, the run's list entries copied into `gTeams`'s
  table and the current step's checks (`CModuleMr3::EndUpdate`); a definition
  started by name by the game mode (chunk_24's `CModuleGameMenu::OpenMenu`), then two
  of its virtual functions (`CModuleMr3::EndMenu`).

One file, `src/langimg/chunk_36.cpp`, 0x800593CC-0x8005B788.

10 functions: 6 match, 2 are parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gRaceMusicPicked`, `gMr3IntroDone` and `gReplayCaptionEntry`.

## Notes

- **One store order of 720.** `CModuleMr3::ShowSign` stores six of a slot's
  fields; a script trying every order found the one (the table's value
  third) that gives the original's registers.
- **The result set after the first call.** `CModuleMr3::EndMenu` returns 1
  through a saved register set between two virtual calls: `r = 1;` after
  the first call (GCC moves it before the `jalr`); before the call, the
  call's argument came out second.
- **A negated test for the else first.** The same function tests the
  game mode for 2 and jumps to its call, then tests for 4 inline: `else
  if (gGameMode != 2) { if (gGameMode == 4) ... } else ...`.
- **Nested `if`s for the result** (chunk_20's note): its two early exits
  return the result's register, not a constant.
- **The run re-read in the loop.** `CModuleMr3::RacingUpdate` reads `o->m_378` again
  for the flag at 0x1E38 inside its loop; GCC keeps it in a copy of the
  run's register (`$t0`), as the original. The loop is a `do`/`while
  (!found && ++i < 5)`, entered at its body.
- **The bikes through a pointer, stepped first** (chunk_33's note):
  `CModuleMr3::StartIdle` walks the bikes with `b` from the run read once,
  `for (...; b++, i++)`.
- **A dot product through an inline function.** `CModuleMr3::WrongWay` sets a
  vector with `SetVec36` and takes its dot product with `Dot36(&d, &v)`,
  both through pointers, as the original's loads.
- **Parked.**
  - `CModuleMr3::EndUpdate`: the search of the run's list. The original tests
    the first entry, then counts the other four down from 4 (with a
    fix-up of the count when found); GCC keeps the loop as written.
  - `CModuleMr3::WrongWay`: the slot's address for the virtual call: the
    original adds the race to the index's offset and loads the global
    before the slot's field; GCC adds them the other way round (7 off).
    Indexing the slot through the array each time and the comparison
    written `gWrongWaySigns == ...` took it from 15.
- **Still asm.** `CModuleMr3::RaceReset` (1154 instructions), not tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::EntryFollowTrack` | matches | a bike's progress on the track |
| `CModuleMr3::WrongWay` | matches | a bike's slot started or called |
| `CModuleMr3::ShowSign` | matches | a slot set and passed on |
| `CModuleMr3::RacingUpdate` | matches | whether a bike is racing |
| `CModuleMr3::EndUpdate` (chunk_36b) | matches | the checks between frames: a search (-fno-gcse) |
| `CModuleMr3::StartIdle` (chunk_36c) | matches | the bikes of kind 1 given 25 |
| `CModuleMr3::EndMenu` (chunk_36c) | matches | a definition started by the game mode |
| `CModuleMr3::EndMenuRanked` (chunk_36c) | matches (group 3m) | the race's message by mode (GCSE on) |
| `CModuleMr3::CountdownUpdate` (chunk_36c) | matches | returns 1 |
| `CModuleMr3::RaceReset` (chunk_36c) | matches (group D46) | the race (re)started |

## Large functions

- `CModuleMr3::EntryFollowTrack` (357 instructions) matches: a bike in the race found on
  the track again (chunk_48's `TrackSections::SectionAt` and `TrackSections::FindPointBehind` from its
  model's position), its wrong-way bit set from the points it moved
  through (`TrackSection::IsBehind`, a fifth and four fifths of the sections), its
  slot handled (`CModuleMr3::WrongWay`), and its distance from the start line at
  0x3C and 0x3E counted along the sections. Three things mattered:
  - the model's position copied field by field from the pose's
    translation, its three loads first and the stores after the bike's
    two copies at 0x24 and 0x26 (`pt = b->m_22` between them);
  - after the search, the section written back first (`b->m_20 =
    sec->m_00; b->m_22 = pt; b->m_45 = k;`), which puts its load ahead of
    the point's and the flag's, as the original's;
  - the wrong-way bit set as a bitfield and read back as `(b->m_00 >> 7) &
    1`; the in-race test the same way, `(b->m_00 >> 6) & 1`.

## Group B large functions, third pass

`CModuleMr3::EndMenuRanked` is written and parked at 49 off. It's the message shown
between races, chosen by the game mode (`gGameMode`): in mode 8 by the
place and the record, in mode 4 by the bike's state and the laps left,
otherwise by the bikes' kind at 0x00 (0xA8: both bikes' names put in a
text with `sprintf`; 0x54; the rest). Then the object's vtable entries 22
and 24 are called. The branches and calls are the original's. What's left:
in the 0xA8 branch's last call, GCC computes the name's address before it
loads `o->m_B8`. Because of that, the branch doesn't join the other two at
the shared `2` argument. Folding the three calls into one after the
branches (the original's shape at the source level) made it worse
(80 off).

## Group 2

`CModuleMr3::WrongWay` matches (from 7 off). The original loads `gWrongWaySigns`
with `lui $v1` and `lw $v0, %lo(...)($v1)`, two registers: GCC's own split
of a global it doesn't think small, so it is declared as an array of
unknown size and read as `gWrongWaySigns[0]`; that also lets the slot's field
be loaded between the two halves, with the comparison written field
first. The slot's vtable is read through `(o->m_C74 + k)->m_0C[5]`, which
adds the index's offset to the race as the original does; `o->m_C74[k]`
added them the other way round.

## Group 3, wave 4

- **`CModuleMr3::EndUpdate`** matches. The list's search is written as the
  original's loop: the first entry tested in the `while`'s condition, the
  count decremented and tested inside, `n = 5; while (e->m_08 != k) { if
  (!--n) goto none; e++; } found = e; none:`. GCC rotates it (the first
  test before the loop) and reorg takes the decrement into the branch's
  delay slot with an `addiu 1` fix-up after the loop, as in the original.
  That left the list's address: GCSE keeps `run->m_1E3C` in a register
  from before the search where the original reads it again after the
  join, and only `-fno-gcse` gives that (38 aligned instructions off to
  0).
- The flag breaks `CModuleMr3::EntryFollowTrack`, so chunk_36 is cut at `CModuleMr3::EndUpdate`
  into chunk_36b (`src/langimg/chunk_36b.cpp`, `-fno-gcse`, the jump table
  at 0x800B76E8 with it), as chunk_54 was into chunk_54c.
  `CModuleMr3::StartIdle`, `CModuleMr3::EndMenu` and `CModuleMr3::CountdownUpdate` match with it too;
  `CModuleMr3::EndMenuRanked` goes from 49 to 52 off.

## Wave 4 (group 3)

`CModuleMr3::EndMenuRanked` (chunk_36b) goes from 52 to 49 off without chunk_36b's
`-fno-gcse`: GCSE then keeps `gMr3EndTwoPlayersName`'s `%hi` in `$s3` for both of
its uses (the original's `lui $s3`). What's left is the 0xA8 branch's
last call. The original loads `o->m_B8` first and puts the name's `%lo`
in the jump's delay slot, joining the shared tail before
`addiu $a2, $zero, 2`. GCC adds the `%lo` first and fills the slot from
the tail. Arguments read into locals didn't change it, and a
`do { } while (0)` around the call gave 47. If this one matches, it
wants a cut (a chunk_36c with GCSE on).

## Wave 4 (group 3i)

`CModuleMr3::RaceReset` (chunk_36b, 1147 instructions; until now asm) is written
and parked with the original's length and frame, 802 differing, mostly
registers. It's the race (re)started: the race's settings registered with
`CModuleMr3::SetVar` on the first start, the HUD's messages set up through
`GameMenuKeys::Add`, the tune chosen (from `gRaceMusicPicked`'s tables in a replay,
otherwise at random from five tables copied from rodata by the track's
kind), the race's flag word at `m_498` (bitfields), cameras, racers and
bikes' slots reset, and `m_2F8` counted up. When a replay can't start,
the race's vtable entries 24 and 23 are called instead. What mattered:

- The bike counts compare the bike's pointer before its decrement with the
  first bike's (`bne $v0, $a2` after `addu $v0, $v1, $zero`): an explicit
  pointer loop in an inline, `b = &r->m_2E8[4]; do { ... } while (b-- !=
  r->m_2E8);`. As `for (i = 4; i >= 0; i--)` or `do ... while (i--)`
  the counter stays.
- The in-race test as `(b->m_00 >> 6) & 1` (`srl`, `andi 1`); the bitfield
  gives `andi 0x40`.
- The track kinds' test (`k == 1 || k == 2 || k == 4 || k == 5 || k ==
  6`) as a macro: as an inline function returning it, GCC makes a 0/1
  value and tests that (9 more instructions).
- The slots' numbers: `for (i = 4; i != 0; i--) a[i] = -1;` and then `for
  (; i < n; i++)`, without setting `i` again (the original compares `$s0`,
  which is 0, with the count); the run read again after each
  `CModuleMr3::ResetEntry` (`r = o->m_378;` in the `if`), which the original's
  next loop then uses.
- `t % 3` computed before the test on `gRaceVarFinalPosition`, where both branches
  can use it.

Left: the HUD's count copies the run's pointer (`$a3` to `$a1`) before its
loop; the tables a, c and e are indexed through addresses kept in `$s0`,
`$s3` and `$s2` (b and d straight off `$sp`); the struct copies take
`$t2`-`$t5` where GCC takes `$t1`-`$t4`; and the marks' loop
(`RaceEntry::SetPath`).

## Wave 6 (group 3j)

`CModuleMr3::RaceReset`: 802 to 412 off. The HUD's bike count (`InRace36`) is
written with a counter again (`for (i = 4; i >= 0; i--)`): its own loop
keeps the counter and `bgez` (one instruction more, 1148 built), but the
rest of the function's registers line up. The pointer loop matches the
loop itself but not the copy of the run's pointer before it (`lw $a3`,
then `addu $a1, $a3, $zero`), and without that copy every later pseudo's
register shifts. Tried for the copy, none giving it: the call with
`o->m_378` (the load is repeated after the loop), the `m_00 & 0x102` test
inside an inline (a 0/1 value), the run read through an inline returning
it, `q = r`, `r = ...` in the call's argument, one function-level `r`, a
copy of `r` or of `r->m_2E8` in the inline, the base read through `o` in
the loop's test; the permuter (20 minutes) neither. The `-G8` small-table
trick doesn't apply to the tune tables: they're 12- and 20-byte copies to
the stack.

## Wave 8 (group 3l)

The greedy pass kept, parked: chunk_36b's `CModuleMr3::EndMenuRanked` (52 to 50: the
vtable call at 22 after `r = 1`, a `do` around `o->m_380 = 0`).

### Wave 8 (group 3l), third batch

`CModuleMr3::RaceReset`'s copy of the run's pointer (`lw $a3, 0x378($s4)`, then
`addu $a1, $a3, $zero`), checked against group 4's account of entry
copies (a parameter loses its register's preference when a block-local
value takes that register while it's live): this isn't a parameter, and
nothing else uses `$a3` between the load and the end of the count, so
that cause doesn't show here. Writing the run read again into `r` in the
test (`(r = o->m_378)->m_00`), the call on `o->m_378` with `r` read
apart, or `r` assigned in the call's argument didn't give the copy
(139-141 aligned, from 139).

## Wave 9 (group 3m)

`CModuleMr3::EndMenuRanked` matches, cut into chunk_36c. With `-fgcse` (the
flags chunk_36 has) it was 9 off aligned, against 12 with chunk_36b's
`-fno-gcse`. Three changes then matched it:

- The 0xA8 branch's `CModuleGameMenu::SetTextNamed(o->m_B8, h, gMr3Time2Item, buf)`, after
  `if (run->m_00 == 0x20) ... else ...`, written at the end of each arm.
  Once after the join, it is in one block with the next call,
  `CModuleGameMenu::OpenMenu(o->m_B8, gMr3EndTwoPlayersName, 2, 0)`, and the first scheduling
  pass puts that call's `o->m_B8` load (which depends on the call before
  it) after the name and the 2. So the branch didn't end like the other
  two and wasn't cross-jumped onto their shared `li $a2, 2`. With the
  call in each arm, the last call starts a block, and cross-jumping
  merges the two copies back into the original's one (`.L8005A4CC`).
- `r = 1` after the first vtable call (the original sets `$a1` to 0
  before loading the vtable).
- The second vtable entry read before `o->m_380 = 0` (the store goes
  between the entry's load and the call's), and the `do` around the
  store dropped.

Compiling chunk_36b with and without `-fno-gcse`, the matched functions'
`.s` files restored from git: only `CModuleMr3::EndUpdate` needs the flag
(0 against 80 off with GCSE); `CModuleMr3::StartIdle`, `CModuleMr3::EndMenu` and
`CModuleMr3::CountdownUpdate` match either way, and the parked `CModuleMr3::RaceReset` is
closer with GCSE (98 aligned, from 112). So chunk_36b is now
`CModuleMr3::EndUpdate` alone and chunk_36c (no extra flags) goes on from
`CModuleMr3::StartIdle`, with the chunk's .rodata (`CModuleMr3::RaceReset`'s).

Tried for `CModuleMr3::EndMenuRanked` first: the vtable through `o->m_vtable` read
once, `r = 1` before either call or after both, the `o->m_B8` of the
last call or the name through a local, `-fno-schedule-insns2`,
`-fno-expensive-optimizations` (2-65 aligned).

`CModuleMr3::RaceReset` (98 to 91 aligned, 408 to 397 by position): the HUD's
bike count is now a pointer loop, `InRace36(o->m_378)`, with the run
read again in the call and in the `0x102` test. With the counter loop, or
with a pointer loop over a local `r`, the shape was worse. The
original's copy of the run's pointer (`lw $a3`, then `addu $a1, $a3`)
still doesn't appear. Tried for it (group 4's `OPAQUE55`, an empty asm
that reads and writes the copy): the asm on `r`, on a copy `q` of it, on
both, and inside the inline. None of them gave the copy (90-94 aligned),
so none were kept.

## Wave 10 (group 3n)

The greedy sweep (aligned) on `CModuleMr3::RaceReset`, 91 to 72 aligned: chunk_36c
declares `GameMenuKeys::Add` as returning `int` (chunk_25's definition does;
it was `void` here), a `do` around `o->m_498->m_c = 0`, and the
`CModuleMr3::ResetEntry` call before the store `a[i] = i` (the array isn't the
call's), in a `do`. Its last round's `CModuleMr3::CamerasReset` as `int` was
dropped: that function is `void`, and it was 397 worse by position.

### Wave 10 (group 3n), second batch

`CModuleMr3::RaceReset` (72 to 70 aligned, 387 to 345 by position): the replay's
tune index `t & 1` in a local next to `t % 3`, before the
`gRaceVarFinalPosition` test (`int k1 = t & 1;`). The original computes it there,
in the test's delay slot, and uses it in one arm only. Tried without
effect: `ModuleRunner::Find`'s table argument as `&gMr3ModuleRunner[0]`, cast, or
its result through a local (the original sets the call's second
argument before the first). A new greedy pass found only the
`CModuleMr3::CamerasReset`-as-`int` change again (dropped: the function is `void`).

Group 3y: the greedy pass (aligned) on `CModuleMr3::RaceReset` found the same `int` alias again (70 to 68), not kept.

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`CModuleMr3::RaceReset` (chunk_36c): 71 to 55 aligned. The entries' clearing loop steps a pointer (62). `gGameLastSeat` is read through a small `[1]` alias (58), and `gGameEntryOrder` through a scalar one, `(&gGameEntryOrder_s)[i]` (55).

## Group D14

`CModuleMr3::RaceReset` (chunk_36c) from 71 to 46 aligned (345 to 231 off by
position), 1147 instructions as the original; merged with group X2's
small aliases for `gGameLastSeat` and `gGameEntryOrder` (#957), 41 aligned (1148
built, the marks' loop as X2's through the alias):

- `tools/try_func.py --fields` listed `lb 0x1e2b 0/1`: the mode 3 bikes
  are `o->m_race->m_1E2B[i]`, written `m_1E24[i + 7]` (past the end of a
  two-entry array, with the index added to `&m_1E24` first). 71 to 66.
- The marks' loop through a stepped pointer (`Mark36 *mk =
  &gGameLastSeat[4]; ... i--, mk--`, the flag stored at `2($a0)`) and the
  last loop's entries through a pointer (`b->m_0C`, `b->m_0E` off one
  register, `sh -2`/`sh 0` as the original): 57.
- The placement loop's counter a block-local `j`, and the mark's index
  taken before the call (`int m = n++;`): the original copies `n` before
  its increment (`addu $a1, $s2; addiu $s2, 1; sll $a1, 3`). 46.

Left: the `Seq::ResetLinks` loop's entry `beqz` takes `gTimer`'s `lui` in
its slot where the original's takes the body's `addu $a0, $s0` (a
`while`, an `if` around a `do`, and a `goto` into the test don't change
it), the two pointer constants of the tune tables (0xCC0, 0xCCC) in the
other saved registers, the gMr3ModuleRunner call's argument order, and the
registers of the bike count loop.

## Group D20c

`CModuleMr3::RaceReset` (41 aligned, unchanged). The `ModuleRunner::Find` call's
argument order (the original sets `$a1` before `gMr3ModuleRunner`'s `la`):
through an inline taking the two constants or all three, the runner's
address in a local, the kind in a local: all 41, the same code.

## Group D20d

`CModuleMr3::RaceReset` from 41 to 40 aligned. The `ModuleRunner::Find` call's
argument order: GCC loads constant arguments into their registers in
argument order at the call, so the runner's `la` comes before the
kind. The kind pinned to `$a1` and set before the call behind an `OPAQUE`
(`register int kind asm("$5") = 0x12; OPAQUE(kind);`) puts the kind's
`li` first, and reorg then takes it into the `bnez`'s delay slot, as in
the original. A plain local, a pin without the `OPAQUE`, or the runner's
address behind an `OPAQUE`: no change (41). Left: the block from 0x9D0
on (the `Seq::ResetLinks` loop's delay slots: ours fills the `beqz`'s
with the next block's `lui`, one instruction more), and registers in
a few blocks (0x44C, 0x668, 0x8DC).


## Group D20e

`CModuleMr3::RaceReset` from 40 to 30 aligned, 1147 instructions as the original
(49 off by position, from 531):

- The `Seq::ResetLinks` loop: the original's guard `beqz` has the call's
  `addu $a0, $s0` in its slot and the loop's label on the `jal`. reorg's
  backward fill takes an insn from before a branch, so the argument was
  set before the guard: with a pin, `register Seq *a asm("$4")`, `a = s;`
  before `if (s) do { Seq::ResetLinks(a, -1); s = s->m_next; a = s; } while
  (s);` both branches take the copy from before them. With the plain copy
  in the body (a `for`, `while`, `if`/`do` or `goto`, group D14), the
  label sits on the copy, the guard can't take it and takes the next
  block's `lui` (one instruction more). 40 to 39, every instruction from
  there on in place.
- `InRace36` with the first bike's pointer taken before the walk's start
  (`RaceEntry *e = r->m_entries;`): the original sets the end before the
  start. The same in `OfKind36` is worse (42: its two calls then share the
  pointers, where the original recomputes them off a copy of `r`).
- A function-scope `Race *r` for the `m_1E08 != 1` test (`(r =
  o->m_race)->m_1E08`): `$a3` as the original's. For the `m_1DF4` store
  and the HUD count CSE drops the copy (no change, and 1146 built).
- The marks' loop through `Mark36 *mk` set in the `for`'s init (`sb
  2($a0)` off `&gGameLastSeat[4]`); set at its declaration the `lui` goes
  before the race's load (38).
- The slots' loop with `&((Slot36 *)o->m_C74)[i]` written in both the
  entry and the argument, no `s` local: the slot and its table's pointer
  take `$s2` and `$s1` as the original's (36 to 30).

Left (registers): `o->m_race` in `$a3` for the HUD count and the
`m_1DF4` store; the `OfKind36` counts' copy of `r`; the tune's `a[k1]`
stores; `m_498`'s pointer in `$a0`; the last loop's counter in `$a1` (a
block-local `j` there is 31); and a `nop` in the slot of the call after
`CModuleMr3::ClearPlace`'s loop (ours takes `a0 = o` there and the loop's `bgez`
copies it from the loop's top).

## Group D20f

`CModuleMr3::RaceReset` from 30 to 25 aligned (44 off by position, from 49), two
pins (commented):

- `m_498`'s first bitfield clear through `register Mr3Step *mb asm("$4")
  = o->m_498;` (30 to 27); a plain local: no change.
- The last loop's counter as `register int j asm("$5")` (27 to 25); `i`
  takes `$s0`, a plain block-local `j` was 31 (group D20e).

Not moved: the HUD count's `o->m_race` pinned to `$a3` (the inline's copy
of `r` then takes `$v0` and the end `$a1`, 33; pinning that copy to `$a1`
as well, 37-41); the CModuleMr3::ClearPlace loop as a `do`/`while`/`goto` (the
`nop` after it stays: reorg takes the loop's top copy of `o` into the
`bgez`'s slot and the fall-through's goes in the call's slot); the
OfKind36 counts as two statements, in the other order, one off a reload of
`o->m_race`, or their end as `&r->m_entries[0]` or a byte offset (25-27).

## Group D20g

`CModuleMr3::RaceReset` from 25 to 22 aligned (39 off by position, from 44):

- The `nop` after `CModuleMr3::ClearPlace`'s loop: the argument pinned as the
  `Seq::ResetLinks` loop's (`register CModuleMr3 *a asm("$4"); a = o;`
  before the loop, `a = o;` after each call, `MapMarker::Reset(a)` after),
  so the call after the loop finds `o` in `$a0` from the `bgez`'s slot
  and has nothing left for its own (28 alone: the scheduler then hoists
  the copy above `m_498->m_lo`'s store, whose pointer takes `$a1`; that
  pointer pinned to `$a0` as well, 24).
- The third count (`OfKind36(r, 3)`) with its end pointer set first, as
  `InRace36` (`OfKind36e`): 23.
- The last loop's first entry set in the `for`'s init rather than at its
  declaration (the `addiu` after the counter's clear): 22.

Not moved: `*const` on `o` or on the inlines' `Race *` (the same code);
the first two counts through an `OPAQUE` copy of `r` (`Race *q = r;
OPAQUE(q);` and again between them, with the end first: the shape of the
original's two loops off one register, but combine folds the copy into
`o->m_race`'s load, 1146 built, 26; an `OPAQUE(r)` before the copy keeps
it but the asm stops the scheduler moving the constants over it, 25;
`q` pinned to `$a2`, the struct copies' registers shift, 86); the counts
off `o->m_race` twice, as an inline of the two, off `r->m_entries`
(25-26), or in a one-field struct (26); the tune's `a[k1]` through a
pointer (`int *pa = a; pa[k1]`: the original's `addiu $v0, $sp, 0x28`
base, but the stores still before the index's `sll`), with the stores at
the join or from locals (25-32); `a[i] = i` before `CModuleMr3::ResetEntry`
(31-32).


## Group D37

`CModuleMr3::RaceReset` from 22 to 18 aligned (32 off by position, from 39):

- **`a[i] = i` in `CModuleMr3::ResetEntry`'s delay slot.** The original stores
  before the call (`addu $a3, $s0; jal; sw $s0, 0($s2)`: sched2 puts
  the store last, reorg takes the insn right before the call). Written
  before the call as `a[i] = i`, the address stopped being a reduced giv
  (31): GCSE's copy of `&a` lives one insn inside the loop and loop.c
  finds it "not desirable" to hoist (`-dL`: `savings 1 not desirable`).
  With `int *pa = &a[i];` at the body's top (after `b`) and `*pa = i;`
  before the call, the copy lives two insns, is hoisted, and the
  address steps `$s2` as the original's: 22 to 21. The `do` around the
  call is gone.
- **The tune's `a[k1]`.** The original's stores sit at the join,
  interleaved with the index's `sll` and the address, so they were
  written there: `x`/`y` set in the arms, `a[0] = x; a[1] = y;` after.
  The index pinned to `$a0` (`register int off asm("$4") = k1 << 2;`,
  read as `*(int *)((char *)a + off)`) keeps sched1 from raising its
  `sll` as a birth (`$a0` has many sets), and it stays first: the join
  as the original's. Plain `off` or `a[k1]`: 23. With `x` first in both
  arms `x` lives one insn longer and `y` (allocated first) takes `$v0`
  where the original has `x`; `y` set first in the else arm (21 to 18)
  gives the original's registers, with that arm's two constants in the
  other order.

Found, not fixed:

- **The HUD count, the `1E08` test and the `1DF4` store** read one
  pseudo: GCSE's PRE register for `o->m_race` (`-dl`/`.lreg`: the
  reaching register is the same for every occurrence of the expression,
  the HUD's load included). The original gives it `$a3`; ours is
  allocated before `r` (priority 9333 against 8936) and takes `$v1`.
  Giving `r` more references (`(r = o->m_race)` in the then arm and at
  the join: 12800, allocated first) doesn't help: the PRE copy
  `737 = r` in the else arm conflicts with `r` (still live for the
  store), so the copy preference can't join them. With the counts'
  `r` a block local of its own (function `r` then only the `1E08`
  test), cse2 makes the PRE register canonical, `r` disappears into it
  and the copy goes, but it still takes `$v1` (22). `r` pinned to
  `$a3` matches the `1E08` block but stops PRE (a hard register isn't
  recorded as an expression's set), and the HUD's copy then folds into
  the load (17 aligned but 1146 built).
- **The `OfKind36` counts' copy of `r`.** The original's shape (both
  loops' pointers recomputed off one register) comes from two counts on
  `o->m_race` (`OfKind36e(o->m_race, 1) + OfKind36e(o->m_race, 2)`),
  but combine folds the copy into the load (1146 built, 30). The inline
  parameter's copy survives only when its source can't be folded: a
  hard register (`register Race *rp asm("$7")`: the copy, but the second
  count then reads `$a3`, 91) or, as for the HUD count, a PRE register.


## Group D46

`CModuleMr3::RaceReset` matches (18 aligned, 32 off by position, to identical):

- **`o->m_race` read plainly from the `1E08` test on.** The original's
  `$a3` loads of the race (the `1E08` test, the join before the `1DF4`
  store, the counts, the placement loop and its reload after
  `CModuleMr3::ResetEntry`) are all GCSE's PRE register for `o->m_race`. With
  `r` gone from the `1E08` test, the counts written
  `OfKind36e(o->m_race, 1) + OfKind36e(o->m_race, 2)`, the loop's entry
  `&o->m_race->m_entries[k]` with no reload after the call (PRE inserts
  it on the call's path) and the third count on `o->m_race`, every read
  is one pseudo, the counts' copy survives (the copy of a PRE register
  isn't folded into the load), and it takes `$a3`: 18 to 2 aligned.
  Each part alone was 19-79 (a local or PRE copy is left beside it);
  the `1E08` test and the counts without the loop's change 26.
- **The tune's `x` pinned to `$v0`.** Both arms set `x` first (reorg
  takes `x = 2` and `x = 8` into the branches' delay slots); `x` then
  lives one insn longer than `y`, and `y` takes `$v0` (7 aligned, 1146
  built); D37's `y` first in the else arm swaps that arm's constants
  (2). Declarations swapped, the stores at the join in the other order
  or apart, a `switch`, `!KIND36` or ternaries: 2-46. `register int x
  asm("$2")` (or `y` on `$3`) matches.
- **The marks' table.** `&D_800D5E68_s[4]` was 0x20 past the original's
  address (`try_func` masks relocations, the linked build showed it):
  `gGameLastSeat` is the last bike's mark, as chunk_31's `(&gGameLastSeat)[i
  - 4]`, so `mk` starts at it.
- The last loop's `j` no longer needs its `$a1` pin; the others (the
  runner's kind, both `m_498` pointers, the two `$a0` call arguments,
  the tune's index) are still needed (1-7 aligned without each).
- The jump table's padding word is the chunk's `gRacePlacesRodataPad` in
  `.rodata`, as chunk_19's.

