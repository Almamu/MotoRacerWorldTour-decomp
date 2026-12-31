# The game's chunk_31: the race's bikes and their objects (#32)

The race object (`Run31`) and its five bikes (`Bike31`, 0x568 bytes
from 0x2E8). It covers:
- the race's reset;
- each bike's mode, slot and rank (`qsort` with three comparators);
- the bikes' objects, made by kind, named (`"Moto %d"`, `"Moto X"`) and
  freed through their virtual destructors;
- a bike's lap time passed on;
- a position along a track segment;
- a position pushed back out along a collision's normal;
- a matrix set from an object's rotation and position.

One file, `src/langimg/chunk_31.cpp`, 0x8004F6C8-0x800514F4.

32 functions: 27 match, 4 are parked, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **Tables named for their last entry.** The bikes are walked from the
  fifth down, and so are the tables beside them. splat named each table
  for the fifth entry's fields:
  - `gGameLastSeat`, `D_800D5E69` and `D_800D5E6C` are three fields of one
    8-byte table;
  - `gGameDemoTime` is a word table.

  Each is declared as a scalar and indexed from there,
  `(&D_800D5E69)[i - 4]`. The scalar declaration also put the address in
  the loop's register rather than a temporary.
- **A search's return out of line.** `Race::RankOf` keeps the found
  case's return at the end of the function: `if (*p-- == k) goto found;
  ... return -1; found: return i;`. The pointer's decrement there fills
  the branch's delay slot.
- **The order of a loop's increments.** In `Race::FreeBikes` the counter
  is incremented before the bike pointer (`i++; b++;` at the end of a
  `while`); with the `for`'s `i++` last, the pointers' increments came
  first.
- **An argument read before the call.** `Race::EntryRecord` matched once
  `b->m_4C` went into a local before the call that takes it.
- **Addresses in locals.** `CamCollider::Slide` keeps the addresses of its
  local vectors in pointer variables (`pn = &n`, `pa = &a`, `pb = &b`).
  The permuter found it.
- **An index rather than a pointer.** `Race::RankByPoints` fills the rank
  list with `r->m_18[n++] = ...`; a pointer of its own kept the list's
  address in a saved register.
- **The callee takes the bike too.** `RaceEntry::UpdateCockpit` copies the bike into
  `$a1` before its call: `Cockpit::Update(b->m_31C, b)`.
- **Comparators.** The `qsort` comparators load `*a` before `*b`, which
  locals in that order give.
- **Vectors copied with all three loads first, through pointers.** Three
  functions copy a 12-byte vector with its first access folded
  (`lw 0x64($v1)`) and the others through an address register
  (`addiu $v0, $v1, 0x64; lw 0x4($v0)`). Struct assignment, `memcpy` and
  pointer locals all folded every offset. What matched, found in
  chunk_41:
  - an inline that reads the three fields into locals and stores them,
    called with the fields' addresses (`VecCopyL31(&b->m_548,
    &b->m_30->m_64)`, chunk_47's `VecCopyL`);
  - for a matrix's translation, the inline taking the matrix
    (`SetTrans31(&t, &p->m_F8)`), so the stores go through `&t` with the
    field's offset.

  The matrices and the 8-byte short vectors are struct assignments.
- **Constants through `$t2`.** `Race::SetupSeats` loads every constant into
  `$t2` just before its use, even loop invariants, and sets a bit from a
  test without a branch. It is plain code after all (Group 2, below).

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::ViewFrustum` | matches | a matrix from an object's rotation and position |
| `CModuleMr3::UpdateFrustums` | matches | the matrices of two entries |
| `CModuleMr3::UseCamera` | matches | a value set, plus 0x40 |
| `CamCollider::Slide` | matches | a position moved, and pushed back along the normal when it hit |
| `CamCollider::ProbeFloor` | matched (group D60) | v kept on the floor by five probes |
| `CamCollider::KeepClear`, `MatRotationSV_31` | match | wrappers |
| `Race::ResetTimes` | matches (group 3m) | the race's reset |
| `Race::CompareDown`, `Race::CompareUp` | match | `qsort` comparators, without the low 3 bits |
| `Race::SortPlaces` | matched (group D23c) | the race's order |
| `Race::EntryLapProgress` | matches | a position along a segment (`MULSHIFT`) |
| `Race::SetupSeats` | matches | the bikes' modes and slots |
| `Race::SetupSeatBikes` | parked | the bikes' slots: where the constant 1 is set (4 off) |
| `Race::KeepPoints` | matches | the bikes' values saved to or loaded from a table |
| `Race::MakeBike` | matches | an object made by kind, placed and named |
| `Race::MakeBikes` | matches | the bikes' objects made and listed by mode |
| `Race::FreeBikes` | matches | the bikes' objects freed |
| `Race::EntryRecord` | matches | a bike's lap passed on, in a race of kind 3 |
| `Race::TrackKind`, `Race::KindOfType` | match | a kind's number, through a jump table |
| `Race::ComparePoints` | matches | a `qsort` comparator, without the low 4 bits |
| `Race::ClearRanking`, `Race::RankByPoints` | match | the rank list cleared, and the bikes ranked |
| `Race::RankOf` | matches | a bike's place in the rank list |
| `RaceEntry::SetCockpit`, `RaceEntry::SetMode`, `RaceEntry::ClearState` | match | a bike's values set or reset |
| `RaceEntry::SetTeam`, `RaceEntry::UpdateCockpit` | match | a bike's entry from a table, a call when a flag is set |
| `RaceEntry::Box` | matched (wave 5) | a bike's box from its model's corners |
| `RaceEntry::SetPath` | matches | a bike's position from its model |

## Second pass

- `Race::SetupSeatBikes` matches: the bikes of kind 1 counted through an inline function taking the kind (`Count31(r, 1)`), which sets the constant first as the original.
- Built with `-fmove-all-movables` (the Makefile's CFLAGS for the chunk, group A's finding in the techniques): every matched function still matches, and the parked ones it touches come closer. `Race::MakeBikes` went from 141 to 6 off.

## Group B near-misses

- `CModuleMr3::UpdateFrustums` matched (from 9 off) with #298's rule for saved
  registers: the counter and the flags' pointer have the same priority, and
  the tie goes to the value born later. The original's flags pointer is in
  `$s0`, so it is assigned last (`int i = 0;` first, then the other two
  pointers, then `f = o->m_488`).
- `RaceEntry::Box` (a bike's box from its model's eight corners) is 14 off,
  with every register and stack slot the original's. What it took: sixteen
  unused words ahead of the locals (the original's frame is 0x40 bigger);
  pointer locals for the up, the cross product and the side vectors
  (`pw`, `pv`, `px`), which the original keeps in saved registers; the
  first turn in an inline helper taking the translation's address from a
  pointer local; and the corner loop's counter and table pointer set at the
  top (`i = 0; id = gBoxCornerChannels;`, `for (; i < 8; id++, i++)`), so the
  pointer lives through the whole function as the original's `$s5`. What
  is left is two orders of independent instructions at the top and around
  the first call.

## Group 2

`Race::SetupSeats` matches, `$t2` and all: GCC puts the constants there by
itself once the rest is right. Each bike's mode comes from the slots'
table (walked from the fifth entry, `(&D_800D5E6C)[i - 4]`), its live bit
from the mode, and the bikes in mode 1 get their slot by the race's kind;
then the other live bikes take the first free slots. It needed:
- the flags word through a local bitfield struct, read, set and stored
  once (`f = *(Bits31 *)&b->m_00; f.m_mode = ...; f.m_live = (u32)f.m_mode
  != 0; *(Bits31 *)&b->m_00 = f;`). The `(u32)` matters: with `f.m_mode !=
  0` GCC tests the value it stored (`sltu` on the shifted table entry);
  with the cast it reads the field back (`sll 26`, `sra 27`) as the
  original. With shifts and masks on an `int` it branched.
- one variable for the slot in both loops (`j`), which puts the first
  loop's slot in `$a1` as the second loop's counter;
- `for (i = 4, j = 0; ...)` so the counter is set after the index;
- a 16-word table of slots (the frame is 0x40 bytes of locals).

### Group 2, second pass

`Race::SortPlaces` (the race's order: the bikes racing by lap and by where
they are on their segment, the bikes of mode 4, then the rest by
distance, each group sorted with `qsort`, into `m_2C`, and each bike's
place into `m_40`) is written and parked, 150 off. The loop's shape and
most of its stack spills are the original's with:
- one bike pointer stepped by 0x568 (`k`), read through a view of the
  fields the ranking uses (`Rank31`, the mode as byte 1); indexed from
  the run each time, GCC made a pointer for every field (320 off);
- the three counts unsigned (`sltiu` in the tests before the sorts);
- the segment's two values read into locals before the first test, so
  the `-1` stored back is the loaded value, not a constant.
Left: which value gets which saved register and spill slot (`i` in
`$s1`, the lap in `$s3`, the first list's pointer in `$s4`, and `r +
0x40` kept at 0x68 for the last loops), and the mode's later tests,
which the original masks (`andi 0xFF`) before testing 3, then 4 and 1. A
`switch` for those (alone, or after the first `if`) made it worse.

## Group 2, wave 2

`Race::MakeBikes` matches. Its one-element loop over the mode-3 bytes,
`for (i = 0; i >= 0; i--) r->m_1E2B[i] = -1;`, is a pointer stepped down
from the array with the -1 in a local set before it: `s8 none = -1; s8
*p; for (i = 0, p = r->m_1E2B; i >= 0; i--) *p-- = none;`. Indexed, GCC
added `i` to the base each pass; with the pointer but a literal (or the
local set inside the loop), the -1 was hoisted after the pointer's set-up,
the original sets it first. The other parked notes (the 2 in `$fp`) came
right with it.

## Wave 4 (group 3d)

`CamCollider::ProbeFloor` written and parked: five probes around a point (offsets
from a 3-byte table, `gCamProbeOffsets`) walked to their floor cells by five
walkers copied from the caller's; the centre one's floor height raises
the point (bit 0), and in some race kinds the nearest side probe that
hit a wall moves it and gives the wall's plane (bit 1). It's C++: the
walkers are an array of a class with chunk_04's constructor and
destructor (`Wk31`; the destructor's mangled name `_._4Wk31` is given
its address in linker/langimg/undefined_syms_manual.txt), the points an
array of a class with an empty constructor (the empty countdown loop).
It spills twenty values. Steps (the aligned instruction diff, not
try_func's count, which the one-instruction shifts inflate):
- field-by-field copies: a struct assignment's block move made reload
  rotate through `$t6`-`$t9`; the original only uses `$t6`;
- `if (one)` around the floor test, `one = 1` set at the start: the
  original tests a rematerialised constant;
- a second counter for the second loop (the first's is spilled, the
  second's in `$fp`): try_func 299 to 149;
- `min` and `found` declared in the second loop's block (their spill
  slots after the first loop's);
- the table through three pointer locals, one per column, and the
  third's byte loaded before `found = 1` (the permuter's), 63 to 37.
Left: the preheader's order (`gGameTrack`'s index in `$v0`, the `y`
column's address through a temporary), and the second loop's body
order. Flags (`-fno-gcse`, `-fno-rerun-loop-opt`, ...) and GCC 2.95.2
are further off.

## Wave 5 (group 3e)

- **`RaceEntry::Box` matches** (14 off before). Two changes: the corner
  table declared a scalar (`extern short gBoxCornerChannels;`, `id =
  &gBoxCornerChannels;`), so its address is one `la` into `$s5` as the
  original's, with `i = 0; id = ...;` moved after the first call (the
  prologue's order then came out right: 14 to 4); and the translation's
  address taken inside the first turn's inline, after its call, through
  a pointer to the caller's pointer (`Turn31(&r, &tr, &u, &w, &u)`, with
  `*tr = &r->t;` between `VecRotate` and `VecAdd`): with `tr`
  set before the inline, its `addiu` went into the call's delay slot.
- `CamCollider::ProbeFloor`: `D_800C66ED` (the probes' y column) and `gTrackWallProbes`
  (the race kinds' flags) declared scalars: both addresses are now one
  `la` as in the original (`$fp`, and `$v1` with the index in `$v0`).
  Left: the flag's byte is loaded after the walkers' spilled addresses
  (before them in the original), whatever the order of the statements
  before the loop, and the second loop's order.

## Wave 8 (group 3l)

`Race::EntryLapProgress` matches (58 off). A greedy `tools/sweep.py` pass
(`do { } while (0)` around the fraction and around `a = o->m_3E`) took
it to 25; then by hand: the divisor of the last two divisions in a local
(`int q = t->m_14 + o->m_3C;`, 10 off), the distance into the segment
taken in place (`pos -= start; f = (pos << 11) / (n - start);`, 1 off)
and the segment number read into a local before the compare (`int seg =
t->m_1F26; if (o->m_20 == seg)`): the original loads `t`'s field first
and branches `bne o, t`, which neither order of the plain compare gives.
With those the two `do`s aren't needed.

The greedy pass also kept (parked, still not matching):
`CamCollider::ProbeFloor` (do-whiles and two adjacent swaps, the probes' y and z
sums, 285 to 263, length still differs), `Race::ResetTimes` (78 to 76),
`Race::SortPlaces` (150 to 109: a `do` around the run's slot store, `lap`
split, two declarations swapped).

### Wave 8 (group 3l), second batch

`Race::ResetTimes`: 78 to 3 off. The pairs at 0x1A8 cleared through a row
pointer (`Pair31 *p = r->m_1A8[i]; p[j].m_00 = -1; p[j].m_04 = 0;`):
written `r->m_1A8[i][j]`, `-fmove-all-movables` put `r + 0x1A8` and `r +
0x1AC` in saved registers (7 more instructions). The counters' `do`s
from the first sweep dropped, and `m_1DF4` set before `m_1E0C`, the
original's last store. Left: the original's outer pointer is `r` itself
(`r + i * 0x40`, with 0x1A8 and 0x1AC added for the inner loop); ours
starts at `r + 0x1A8`. Tried: the row as `(char *)r + i * 0x40 + 0x1A8`,
a byte pointer bumped by 0x40 (which gets the giv right but puts its
setup first and swaps `$t5`/`$t6`, 9 off), the pair through a pointer per
iteration, a flat index (3-43).

The aligned sweep kept: `CamCollider::ProbeFloor` (a `do` around the found flag
and the result's x; 100 to 84 aligned).

## Wave 9 (group 3m)

`Race::ResetTimes` matches (3 off to 0): the row computed in the body,
`char *row = (char *)r + i * 0x40;`, and the pairs indexed from it,
`((Pair31 *)(row + 0x1A8))[j].m_00 = -1;`. The loop pass then makes `r
+ i * 0x40` the giv (set up as `addu $t2, $a0, $zero`, among the other
loop pointers) and adds 0x1A8 and 0x1AC in the inner loop's setup, as
the original. Also tried: the row as a `Run31 *` (`q->m_1A8[0][j]`:
the offsets folded into outer givs again, 78 off), the byte pointer
bumped at the loop's end or in a `do` (10-11), the pairs through two
`int` pointers stepped by 2 (47-57), a flat `Pair31` index from `r`.
The `row` with `*(int *)(row + 0x1A8 + j * 8)` matches too.

## Wave 12 (group 3p)

`Race::SortPlaces` (85 aligned): the original's spill slots say how the
second list is written. The slots go up in pseudo order: `nb` at 0x58,
the flags at 0x5C/0x60, then the loop's givs (`r + 0x2E8` at 0x64, `r +
0x40` at 0x68 and 0x6C), and the list's pointer last at 0x70. That
pointer is numbered after the givs, so it is a giv too, not a
variable: `b[nb++] = (k->m_04 << 3) | i;` (no `pb`) gives exactly that
layout, where `*pb++` puts `pb` first at 0x64. With it, the reload registers
are `$t3`/`$t4` for the original's `$t2`/`$t3`, and the saved registers
are in another order (the original's `i`, `k + 0xC`, `lap`, `pa` in
`$s1`-`$s4`; ours has `lap` first and `i` fourth), so it counts 126
aligned and isn't kept. `int lap = k->m_40 + 1;` in one statement,
or the lap read after the call, with it: 128-135. The `a` list
indexed the same way (`a[na++]`) changes nothing (85); the original
does step a pointer for it (`$s4`).

## Group 3y

Greedy sweeps (aligned) on `CamCollider::ProbeFloor` (68) and `Race::SortPlaces`
(85): nothing better.

## Group D9

`CamCollider::ProbeFloor` (68 to 11 aligned, 285 off, 333 built). #920's sweep
found every `do { } while (0)` turned into a plain block at once worth
68 to 12. None of the blocks matters (each dropped, and all of them
dropped, gives the same code), so the function now has none. In the
second loop, `ox` read into a local next to `oz`, both first: 12 to 11.
That gives the original's `$s1`/`$s2` for the two tables. Reading either
one where it's used swaps the table's giv with the walker's, and
reordering the four statements in all 24 orders, with `int` or
`signed char` locals, doesn't help.

What's left:

- The race kind's flag `(&gTrackWallProbes)[gGameTrack]` (3 instructions,
  one of them a nop). After combine its load is in source order, before
  every address the first loop hoists. sched1 (`-dS`) then moves it last
  in the block: its latency is 2 and nothing in the block uses it. After
  reload the hoisted addresses are spills through `$t6`, and the char
  load depends on every one of those stores in sched2 (its LOG_LINKS
  list them: a `char` read may alias anything), so it stays last with a
  nop. The original loads it between the first two spills. The
  statement's position (before or after any of the setup, in a block or
  not, through a local, `*(p + i)`, `i[p]`) doesn't change it. Moving it
  into the loop moves it worse. `const` on the tables doesn't help
  either (no `/u` on the `mem`).
- The second loop's `d.vy` and `d.vz` are in `$t0`/`$a3` where the
  original has `$a3`/`$v0`, and its loads are ordered a little
  differently.

X1's greedy (`xform.py`), then `tools/sweep.py greedy`, from the
block-free version: nothing better.

## Group D9b

`CamCollider::ProbeFloor` (11 to 4 aligned, 332 built, the original's length).
Both of D9's leftovers are fixed:

- The race kind's flag is read from a `const` array
  (`extern const signed char D_800C66FC_s[4] asm("gTrackWallProbes");`,
  `D_800C66FC_s[gGameTrack]`). The `mem` of a `const` array's element is
  unchanging (`/u`), and alias.c's `true_dependence` lets an unchanging
  read pass any store. sched1 still puts the `lb` last, but sched2 now
  lifts it between the spills as in the original, and the nop goes (11 to
  8). `(&x)[i]` on a `const` scalar is an `INDIRECT_REF` with no `/u`,
  which is why D9's `const` didn't help. The size keeps it small (one
  `la`, as the scalar was).
- `VecSubTo` called through a `void` alias. `tools/localalloc_trace.py`
  showed `d.vz` (life [26,32), tried [23,35)) passing over `$v0`: the
  `-dl` dump has `VecSubTo`'s `call_value` setting `$v0` right after
  `d.vz`'s store, inside its widened range. Declared `void`, the call sets
  nothing, and `d.vz` gets `$v0` and `d.vy` `$a3` (8 to 4).
  `tools/sweep.py ret` didn't find it, since it only flips prototypes in
  the file and `VecSubTo` is declared in `vecmath.h`.

What's left is the order at the top of the second loop's body: the
original sets `$a1` (`&d`) after `oz`'s `lb`, and stores `found` after
`c`'s reload. Our sched1 (`-dS`) puts the three argument moves and
`found = 1` first. They have priority 1, the lowest in the block, and the
loads' chains are scheduled before them (backwards). The 30 orders of the
six statements, `int` or `signed char` offsets, a pointer to `d` (set
first or just before the call), `&c->m_08` in a local, the arguments in
locals, and `d` and `t` declared in the loop's block don't change it.
`tools/sweep.py greedy` finds nothing.

## Group D17

`CamCollider::ProbeFloor` stays at 4 aligned. The constraints, read from the
`-dS -fsched-verbose=5` dumps of the second loop's body:

- **`oz`'s `lb` and `d`'s stores.** In sched2 a byte load conflicts
  with every store (`true_dependence` gives up on QImode, and `$s2`'s
  base is unknown after reload), so `lb oz` can only come before the
  `d.vx`/`d.vy` stores if sched1 put it there. sched1 sees no conflict
  (the giv's base is the table's symbol, the stores' the frame), so it
  is a race: the `lb` becomes ready (backwards) two cycles after its
  `sll` is placed, the stores when `w[j].m_08.vz`'s load is placed
  (it depends on them), both at T-11; the `lb` sets a once-set pseudo,
  so it is raised to the top priority and wins over the stores'
  priority 2. Set twice (`int oz = ...; oz <<= 8;`, one variable `o` for
  both offsets, or a shared shift variable), it isn't raised, and then
  it loses to every raised insn and floats to the block's top (5 to 21
  aligned). A volatile read gives `lbu` and a sign extension.
- **`D_800C66EE` read as a `const` array in the second loop**
  (`D_800C66EE_c[j * 3]`, an unchanging `mem`, so sched2 may move it):
  the second loop's body then matches except the first two loads' order
  (`lw $a2` and `lb $v1`), but `pz` is no longer used after the first
  loop, loop.c makes `pz` itself the first loop's giv, and its set and
  spill move to the function's top (8 aligned, 53 by position). Moving
  `pz = ...`'s statement doesn't change that.
- **`found = 1;` after the `VecSubTo31` call** (`found` crosses calls,
  so sched1 may move its set above the call; its luid is then the
  block's highest and it is placed below `lb ox`): `found`'s spill store
  comes after `lb ox` as in the original, but the arguments' moves still
  go first (5 aligned).
- A search of the six statements' orders with `int`/`signed char`
  offsets and the shifts split or not (3520 variants, then 500 with
  `found` after the call): nothing under 4.

## Group D19

`Race::SortPlaces` (85 aligned): register pins for the original's saved
registers (`i` in `$s1`, `lap` in `$s3`, `pa` in `$s4`), one at a time
and together: `pa` alone 80 aligned (131 off by position, from 109),
the others 103 to 145; not kept. The spill slots' order (the givs' at
0x64-0x6C, the list's at 0x70) and the type of `m`'s later compare
(`andi 0xFF` in the original where ours keeps a constant 3 in `$t2`)
differ before the registers do. X2's sweeps again: only `u8 m` as
`int` and `v` as `u16` (84, the masks the original doesn't have).

## Group D23

`Race::SortPlaces` 84 to 80 aligned: the mode read into an `int` and
compared as a `u8` (`(u8)m == 3`, `(u8)m == 4 || (u8)m == 1`) gives the
original's `andi 0xFF` before the second test, with its 3 in `$t2`. With
`b[nb++]` for the second list (wave 12's finding) the spill slots are all
the original's, but the reload registers are `$t3`/`$t4` for its
`$t2`/`$t3` and the saved registers rotate (125); pins of `i` (`$s1`),
the lap (`$s3`) and `pa` (`$s4`) on that base, alone or together,
118-144.

## Group D23b

`Race::SortPlaces` 80 to 14 aligned. The key was the last three loops: the
original's index there is in `$s1`, `i`'s register, so it reuses `i`
(`i = *p++ & 7;`) rather than a block local; `i` then outranks the lap
and the first list's pointer and every saved register is the
original's. With it:

- `b[nb++]` for `*pb++` (the second list's address a hoisted invariant,
  spilled at 0x70 after the givs, as the original's): 59, and the
  `do { } while (0)` in the second loop dropped: 37.
- The lap as one sum (`int lap = k->m_40 + 1;`): 24, with the loop's
  steps `k` first (`k = ..., i++`): 16.
- The segment's length read before the division's dividend, the first
  list's pointer set in the loop's init (16, fewer runs out of place).
- The point's `-1` test as `(short)n == -1`: with `n == -1`, CSE stores
  the constant's register (`$t2`) into `m_10` on that path, not `n` as
  the original (14).

Left: the first list's pointer is set before the givs' inits (the
original's after them), the point and the division's operands are in
other temporaries (`$v1`/`$a1`/`$v1` for `$a1`/`$a2`/`$a3`), and mode
3's shifted value is in `$v1` (the original's `$v0`; the shift written
after the `if`, 19). `n + 1 == 0`, or `m_22` read again for the test or
the store: no better.

## Group D23c

`Race::SortPlaces` matches (14 aligned to 0):

- The first list filled as `a[na++] = ...` (no `pa`): loop.c then makes
  the pointer itself, set after the givs' inits as the original's `$s4`
  (13).
- Mode 3's value or'd into a variable of its own (`w = v | i; c[nc++] =
  w;`): the shift stays in `$v0` and the or goes to `$v1` (10). `v |= i`
  (13), the shift after the `if` (15), a `?:` (13 or worse) did not.
- The division's dividend read into `d` first (`int d = k->m_1C; d = (d <<
  12) / s;`): the load goes to `$a3`, `d`'s (the call's fourth argument)
  register (6).
- The point (`k->m_22`) pinned to the original's `$a1` and the segment's
  length times 4 to its `$a2` (both temporaries, no call in their lives;
  3 each, 0 together). Unpinned, reading the point into the call's
  argument variable, or declaring it before the call, changed nothing.

## Group D56 (tries, nothing kept)

`CamCollider::ProbeFloor` (4 aligned, unchanged). Read from the `-dS
-fsched-verbose=5` dumps: in sched2 the three argument moves, `lb ox`
and `found`'s reload and spill store are all priority 1, so their order
is the sched1 output's (a later luid is placed first, backwards). The
original's `addiu $a1` between `lb oz` and `d`'s stores is not a
priority: it is sched2 filling the cycle `lb oz` is blocked for (a load
right above a store), which only happens when sched1 left `lb oz` above
the stores.

- **`oz` read from a `const` array in the second loop** (D17's lead,
  `extern const signed char D_800C66EE_c[] asm("D_800C66EE");`, its
  read `/u`): the second loop's body is then the original's but for `lw
  $a2` and `lb ox` swapped; with `found = 1;` after the `VecSubTo31` call
  as well, it is the original's but for `found`'s spill store, two
  places early. (In sched1 the moves, `found = 1` and `lb ox` wait for
  an idle cycle at T-18, before `lb ox` is ready: whichever of them has
  the highest luid takes it. The original's order needs `$a2`'s move
  there, so `found = 1` would need a luid between `lb ox`'s and the
  moves', which no source position gives.) The cost is the first loop:
  `pz` is no longer read after it, so its giv starts from a hoisted copy
  of the symbol (`lui`/`addiu $v0` among the first insns, spilled to
  0x184 later), where the original sets the spilled giv straight from the
  symbol through `$t6` after the other spills: 8 aligned in every form
  tried (the first loop also through the `const` array, `pz` a `const
  signed char *`, `pz` set after the flag, no `pz`, `found` after the
  call). A way to keep `pz` live into the second loop without code, and
  still read `oz` as an unchanging `mem`, would leave 2.
- 300 random near orders of the second loop's body (one to three
  statements moved), with `ox`/`oz` shifts in locals, `d.vx`/`d.vz` set
  then decremented, through `int` locals set twice, `v->vy` in a local,
  `found` before or after the call: 4 at best, with the plain `pz` read
  and with the `const` read (8).
- `&d` through a pointer local (set at the top of the body, before the
  call, before the loop, or `OPAQUE` at three places), `&t` or
  `&c->m_08` through locals before the loop, an inline for the call and
  `VecLength64`, an inline for `d`'s three stores: 4 to 118.
- `oz * 256`, `w[j].m_08.vz` in a local, `w[j]` through a pointer, the
  offsets read as `int`s already shifted: 4 to 17.

## Group D58 (tries, nothing kept)

`CamCollider::ProbeFloor` (4 aligned, unchanged). D56's form (`oz` read from the
`const` alias `D_800C66EE_c[j * 3]` in the second loop, `found = 1;`
after the `VecSubTo31` call) with `pz` kept live after the second loop:

- `KEEP_LIVE(pz)` (`"r"`) anywhere after the first loop: 6 to 10
  aligned, 334 built. The first loop is then the original's, but reload
  loads the symbol again for the asm's operand (`lui`/`addiu $t6`).
- The same asm with `"g"` (or `"rX"`; `"X"` and `"m"` 137, `"i"` doesn't
  compile) before `if (found)`, before `if (on)`, or at the loop's end:
  4 aligned, 332 built, 6 off by position (11 committed). The first loop
  and `found`'s spill store are the original's. Left: (1) the second
  loop's `+3` giv starts from the symbol in `$v0`
  (`lui`/`addiu $v0; addiu $s2, $v0, 3`) before `&t`'s spill store,
  where the original reloads it through `$t6` after that store; (2)
  `lw $a2` (`&c->m_08`'s reload) and `lb ox` swapped.
- Why (1): in the `-dG`/`-dl` dumps the const read's address is split
  at expand (`high`/`lo_sum` of `"*D_800C66EE"`, the asm alias's name),
  and after loop its giv init is a block-local pseudo that local alloc
  gives `$v0`. The original's `$t6` is a reload: its base is a spilled
  pseudo with a constant equivalence, i.e. `pz` itself (a plain `pz[j *
  3]` read gives exactly that init, but then `lb oz` can't pass the `d`
  stores, D17). Declaring `D_800C66EE` itself `const` (one symbol name,
  `pz = (signed char *)D_800C66EE;`): GCSE's PRE then finds the second
  loop's `high` redundant with `pz`'s, but not its `lo_sum` (another
  register until the next CPROP, and PRE runs once), so the same 4.
- With the `"g"` asm: `oz` through `pz` (5), through `(const signed char
  *)pz` or `pz` a `const signed char *` (5; a read through a pointer to
  `const` isn't unchanging in 2.95), `found = 1;` back before the stores
  (4), `OPAQUE` on `ox`/`oz` (7 to 20), `&c->m_08` or `&t` in locals
  (before the loop or in a block at the call: 4 to 19), and 150 random
  near orders of the body (ord.py, `K=3`, `const` read): 4 at best, none
  with `lw $a2` after `lb ox`.

## Group D60

`CamCollider::ProbeFloor` matched (4 aligned to 0). From D58's form (`oz` from the
`const` alias in the second loop, `pz` kept live by the `"g"` asm, now
`KEEP_LIVE_G` in `match.h`):

- **The `+3` giv's base.** `D_800C66EE_c`'s symbol is `"*D_800C66EE"`
  (the asm name), `pz`'s `"D_800C66EE"`: two constants to CSE. A second
  pointer set from the alias before the loop (`qz = (signed char
  *)D_800C66EE_c;`) and kept live after it (`KEEP_LIVE_G(qz)`) is one
  CSE substitutes for the loop's address pseudo, so the giv starts from
  it, a spilled pseudo with a constant equivalence that reload loads
  through `$t6` after `&t`'s spill store, as the original (4 to 1). Set
  from the plain name, or not kept live, nothing changes (4).
- **`lw $a2` and `lb ox`.** In sched2 the arguments' reloads, `lb ox`,
  `found = 1` and its spill store are all priority 1 and taken by luid,
  and the spill store has to follow `lb ox` (a byte read through a
  pointer may alias the slot). `ox` read through `D_800C66EC_c` too (an
  unchanging read) lifts that, and with a `qx` and `px` kept live the same
  way (the first loop's and the second's `+3` givs as the original's) the
  body is the original's (1 to 0). Each of the four `KEEP_LIVE_G`s is
  needed: without `pz` 4, `px` 2, `qz` 3, `qx` 3 aligned.
- Not kept: `found = 1;` after the `VecLength64` call (50), the empty
  asms `"+g"`/`"+r"` on `found`, `ox` or `oz` and an empty volatile asm at
  each place of the body (`ins.py`, 1 at best), 300 random near orders of
  the body with the `oz` alias alone (1 at best).
