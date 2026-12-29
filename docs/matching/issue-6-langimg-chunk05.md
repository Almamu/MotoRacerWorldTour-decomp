# The game's chunk_05: race positions (#6)

The race state: which entries are racing, their order and places, the
ring of entries by distance, the racers' setup. One file,
`src/langimg/chunk_05.cpp`, 0x8001B778-0x8001D760, built as chunk_04
(GCC 2.91.66, `-G8`, split addresses, divisions without checks).

14 functions: 10 match, 4 are parked.
over the large functions).

The race types moved to `include/langimg/race.h`: the race's five
entries (0x568 bytes from `Race` + 0x2E8), their records (`RaceEntryX`,
with a `RacePos` at 0x1B4: the ring's links and the distance along the
track), the race state (`RaceSort`: kinds, entries sorted by kind, the
ring's first), a racer and its slot, a camera's state.

| Function | State | Notes |
|---|---|---|
| `Track::Reset` | matches | the entries sorted by kind (as chunk_04's `Track::GroupAi`, counts on the stack) |
| `Track::Update` | matches | the race state's frame |
| `TrackPlaceBike` | matched | an entry's place on the track stepped between two points' planes; the track declared `Track *const t` (group D11b) |
| `Track::Seek` | matches (group D24b) | a position along the track |
| `Track::LinePos` | matches (group D51) | a position on the track, between two points, across a lane (the track's sections, points and lanes are in `race.h`) |
| `Track::GroupBehind` | matches | the highest kind index along a chain |
| `Track::LinkRing` | matched | the ring by distance and its biggest gap (wave 4, group 1b) |
| `Track::RankGroups` | matches | places by distance |
| `Track::Gap` | matches | the difference along the track, within half a lap |
| `RacePosInit`, `FrustumInit`, `FrustumDelete`, `Frustum::SetLens` | match | a camera's and a racer's setup, a destructor, a racer's slot |
| `Frustum::SetView` | matches | a racer's view set up: its distance eased by the screen's size and clamped by the game's mode, its frame and planes' values (wave 2) |

- **An inline defined after its first use isn't inlined.** `VecZero` was
  called as a function until its definition moved above
  `Track::Update`, its first user.
- **Two of five vectors through an inline.** `RacePosInit` sets five
  vectors to `0xCDCDCDCD`; two of them through a pointer (the original's
  `addiu $v1, $a0, 0x14` and stores off `$v1`), which an inline taking
  the vector gives; the other three field by field.
- **Chained assignments store the innermost first.** `r->m_24 = r->m_20 =
  -1` stores `m_20` first (`FrustumInit`).
- **One statement per stored value.** `r->m_180->m_00 = v > 0x1000 ? v >>
  12 : v` loads the target pointer before the compare, as the original
  does; with an `if` on a local the pointer was loaded after
  (`Frustum::SetLens`).
- **A carried pointer in a bubble sort.** `Track::LinkRing`'s sort keeps the
  current entry's position in a register: `q = p; p = next; if (p < q) {
  swap; p = q; }`, moved forward and back on a swap.
- **The struct's size is in the stride.** The entries' records are 0x568
  bytes apart (`addiu $s0, $s0, 0x568`); a field added without its tail
  showed up as a stride of 0x538.

## Second pass

- `Track::RankGroups`: chunk_05 built with `-fmove-all-movables`, and the places' loop counting with `j`.

## Third pass

- `Track::Seek` (new, parked): a lane's position and direction at a
  distance along the track: the section and point walked forward or
  back until the distance falls between a point and the next (the next
  point found inline, wrapping into the section's successor), the
  fraction between them, then three positions through `Track::LinePos`
  (the previous point, this one, the one after next) and the direction
  between them normalised. Written on locals: a helper taking pointers
  to the section and point forced them onto the stack (275 off). The
  original keeps the track in `$s1` and the next point's pair in
  `$s0`/`$s2`, where GCC uses `$s2` and `$s1`/`$s0`, which moves the
  temporaries too (220 off); a permuter run got its score from 3335 to
  2630 without a match.

## Wave 2, group 1: `Frustum::SetView`

Matches. A racer's (a view's) setup from a distance, an angle and two
values passed on: the distance eased through `MulDiv64` by the
screen's larger side (`gWorldView1Load`, `gWorldView0Load`: 0x80 for 0x119, else
0x10000 over it within 0x40..0x200, 0x100 for 0), averaged with the one
asked for and clamped (by the racer's range, then by the game's mode:
`m_304`, the race holder's kind 0x80 and `gSettingsSplitMode`); then, when the
angle or distance changed, the models' level of detail
(`CobjetList::ScaleModels`), the racer's 0x138 to 0x170 (`MULSHIFT`s by the
tangent table `gTanTable`), its frame as in `Frustum::Setup`, and its
slot's 0x44 (0x1555 or 0x1000). `Racer` has words at 0x148, 0x14C and
0x170 now, `RacerSlot` one at 0x44, `Game` one at 0x34C and
`RaceHolder` its kind at 0.

- **One variable for a value and what it becomes.** The screen's side
  and the factor computed from it are one variable (`k`), as the
  original keeps them in one register: with two, the factor's `0x80`
  went into a `beq`'s delay slot where the original has `bne`, `j`.
- **Clamps as `?:` chains, each bound computed when it's needed.** The
  original computes the upper bound only past the lower test, the
  macro `CLAMP05(x, lo, hi)`: `x < lo ? lo : x > hi ? hi : x`. Written
  `hi < x`, it compiles another way.
- **Two copies of one clamp, merged halfway.** Two branches end with the
  same clamp (`m / 2` to `(m * 2) >> 1`); the original has two copies of
  its lower test that join for the upper one. Written the same way twice,
  GCC merges them whole; one of them has to be written another way
  (nested `if`s with the `>=` test first, the other as an `if`/`else if`
  chain), so the two differ until the jump pass cross-jumps their tails.
  `m * 2 / 2` GCC folds to `m`.
- **An unused local in the frame.** The frame has 8 bytes the code never
  touches; an unused `int u[2]` gives them (GCC 2.91 gives every
  aggregate local its stack slot, used or not).
- **The `else` that stores sets the order.** The slot's 0x44 is stored
  before the call's first argument is set only as `if (...) s->m_44 =
  0x1000; else s->m_44 = 0x1555;`, not through a ternary.

## Wave 4, group 1: `Track::LinkRing`

From 111 to 3 off:
- **`abs()` for both distances** (111 to 60): with `if (d < 0) d = -d;`
  GCC copied each call's result before negating it.
- **The tail's two returns** (`return list[best];`, then the single entry's
  `m_30` in a local and `return 0;`), and **the found entry's two flags read
  into locals** before the tests (60 to 41).
- **The entry's `m_30` read again for the last store**
  (`list[j]->m_30->m_pos.m_last = list[j]->m_30->m_pos.m_prev;`), not
  through the local the tests used (41 to 7).
- **The sort's test written `q->m_dist > p->m_dist`** (7 to 3).
Left: the gap search's previous index in `$a1` where the original has `$a2`.

`Track::LinePos` went from 95 to 48 off with greedy `tools/sweep.py` runs:
the second section's pointer is taken after the first lane's width is read,
and the first rotation call is in a `do { } while (0)`.

## Wave 4, group 1b: `Track::LinkRing` matches

The last three were the gap search's previous index, in `$a1` where the
original has `$a2`. Sweeps, the permuter (3,000 iterations) and moving or
retyping `prev` changed nothing; reusing the sort loop's `i` for it (`i =
last; ... &list[i] ...; i = j;`) matched. Reusing `k` (the first loop's
counter) matches too; `last` or `n` don't, since they're still live.

## Wave 6, group 1d: `TrackPlaceBike` written (parked)

The entry's place on the track (715 instructions, untouched before). Each
entry keeps the planes across two track points, the one behind it and the
one ahead (normal from the point's heading through the sine table, and
distance); each frame they are moved back while it's behind the first and
on while it's past the second (the first lap's sections wrap at the
track's start; on the player's kind, three tracks jump to a fixed point at
the second section's end), its distance along the lap interpolated between
the two points', and its neighbours by place found from the race's tables
(`m_2C`/`m_40`); for the player's kind, the rival ahead and the last-lap
flag at 0x88. An entry not yet placed takes the nearest point it's past
over the whole track, then is stepped again (recursively).

- **`RacePos` named to 0x68** (the two planes, the points' sections and
  indices, the last frame's distance, the place at 0x60 and the
  placed-flag at 0x68), `RaceEntryX`'s 0x214/0x218 are now its `m_60`/
  `m_64`; `Race`, `RaceEntry` and `RaceSort` gained the fields read here.
- **The kind's bitfield by shifts**: `(e->m_flags << 26 >> 27) == 1`; the
  `m_kind5` bitfield compared with a constant became one `andi` with 0x3E,
  where the original extracts it (`sll 26`, `sra 27`) and compares.
- **The plane as an inline taking its normal's address** (`PlaneOf(n, q)`):
  the original stores the normal's x by the field's name and y and z
  through the pointer, the mix the inlines with pointer parameters give.
- **The race read before the entry test** (`r = w->m_race; e = 0; if (i >=
  0) e = &r->m_entries[i];`), not `RaceGetEntry`.

Left (37 runs): before each of the two walks the original copies the two
planes' pointers into other saved registers (`addu $s2, $s6`, `addu $s0,
$s5`), as an inline function's parameters would be; the registers of the
walks and of the search over the track differ from there.

## Wave 7, group 1e: `TrackPlaceBike` (37 runs to 30)

- **The walks name the planes by the entry's fields.** The original's
  copies of the planes' pointers before each walk (`addu $s2, $s6`,
  `addu $s0, $s5`) aren't inline functions' parameters: passing the
  pointers to inlines (`StepBack(p, n1, n2, ...)`) gave no copies, and
  passing the fields' addresses gave them before the loop's first test.
  Inside the loops, `&p->m_n1` and `&p->m_n2` (for the copy, the planes
  and the dot products) give them where the original has them: the loop
  moves the addresses out to its preheader and CSE makes them copies of
  the outer pointers. The first walk then matches, the vector copy's
  folded first field included.
- **`EntryAt`, the null set first** (`e = 0; if (k >= 0) e = ...`), for
  the two neighbours: `RaceGetEntry`'s ternary gave each a jump over the
  null (a `j` and its delay slot each).
- **The successor's point read before the section is cleared** in the
  search's tail (`p->m_pt2 = t->m_28[p->m_sec2].m_next; p->m_sec2 = 0;`):
  the section's address is then reused, the size right (715).

Left (425 off, 30 runs): the second walk copies `n2`'s register where
GCC computes `p + 0x2C` again (past the first walk's exit CSE no longer
knows them equal; `n2` itself or `&x->m_pos.m_n2` in the body were worse),
and the scheduling of the section/point index loads in both walks.

## Wave 8, group 1j: `TrackPlaceBike` (30 runs to 11)

Counted by aligning the opcodes (the build is 2 or 3 instructions longer,
so `try_func`'s count, 262 now, is mostly the shift): 162 instructions
differing to 35.
- **The copies' order in the walks** (`p->m_d2 = p->m_d1;` before
  `p->m_pt2 = p->m_pt1;`, both walks; a `tools/sweep.py swap` find): 162
  to 148.
- **The search's plane through `PlaneOf`** (`dd = PlaneOf(&n, ...)`):
  the original sets the normal's x by name and y and z through `&n` in
  `$s3`, as the walks' planes. 148 to 106.
- **The point's address written in the call**, `PlaneOf(&p->m_n1,
  &s1->m_pts[p->m_pt1])`, not through `q`: GCC copied `q` into another
  register for the inline's parameter, where the original builds the sum
  in the argument's (`addu $a1, $s2, $a1`). In the search alone 106 to
  97; in all six calls 37, and 11 opcode runs where there were 21.
- **`t->m_7C = ++j;`**: the increment in place. 35.

Left: the second walk's `n2` copy (as before); the track pointer `t`
(spilled to its argument slot) reloaded after stores to the entry's
fields where the original reloads it before them, around the distance
and after the search; and the rival test's call passing `t` from memory
(`lw $a0, 0x70($sp)`) where the original copies the `$t2` it loaded for
`t->m_78`. Reading the distance into a local first (45), the two points
through pointers (48) and the locals of the search outside its loops
(no change) didn't help.

## Wave 8, group 1k: `TrackPlaceBike` (35 off aligned to 19)

Counted aligned (difflib over the instructions, registers included), it
was 22 off, most of it in three places.

- **The second walk's copy of n2.** The loop hoists `&p->m_n2` before the
  walk; the original's is a copy of n2's register (`addu $s0, $s6`), ours
  `p + 0x2C` again. CSE makes it a copy only when it knows, in the block
  the hoisted insn lands in (after the first walk, so past a label), that
  n2 holds `p + 0x2C`: `n2 = &p->m_n2;` written again just before the
  second walk's test does it (n2 is already that, so it costs nothing).
  Naming the walk's pointer instead (`m2 = n2` or `m2 = &p->m_n2` in the
  loop) only moved registers; a small script tried each of the three uses
  with `&p->m_n2`, `n2` or `m2` (24 to 75 aligned).
- **`p->m_sec1 = p->m_sec2;` before `p->m_pt1 = p->m_pt2;`** at the second
  walk's top puts the two loads in the original's order (21 to 19).
- Left: the track's pointer (spilled to its argument slot 0x70) reloaded
  later than the original reloads it, in three places, and the rival's
  test: the original loads it once into `$t2` and uses it for the call's
  argument and for `t->m_84 = -1` across a label without a reload, so it
  is a pseudo of its own there. A copy `RaceSort *tt = t;` for that block
  is folded back into `t` by CSE (no change).

## Group 1n: `Track::LinePos` (48 to 43 off, 30 aligned)

- A greedy sweep found a second `do { } while (0)` around the first
  `VecMul(&r1, w)` (48 to 43, 35 to 30 aligned); nothing after it.
- Left at the top: the original copies `sec` into `$t0` (for `ns`), tests
  and indexes the section count through the copy, and computes `a` from
  the parameter's `$a2`. Here `sec * 4` from the count's index stays in
  `$t1` and is reused for `b`'s index, with a `$t1 = 0` added on the
  wrapped path (`ns = 0`). That looks like GCSE's PRE of `ns * 4`.
  The test and the `m_next` read through `ns`, `ns` set in both arms,
  and the section through a pointer taken before the test all left it
  at 43.

## Group 1r: `Track::Seek` (131 to 114 aligned, 18 to 11 runs)

Untouched since the third pass. Both searches jump into their loops at
the point test (`j .L8001C554`, the step back to the previous or next
point laid out first), so the test is the loop's condition: `while (tab
= t->m_sections, p = *pt, !In05(t, tab, s, p, to)) { ...step... }`, the
test an inline returning 0 or `to < b` (as chunk_41's `MotoBase::AvoidBikes`
calls in its `while`): 18 runs to 11, 116 aligned. Before it, the test
as an `if (to >= a) { ... } else in = 0;` (the computing arm laid out
first, as the original's) was 14 runs; a `goto` into a `do`/`while` or
a statement expression for the condition gave the layout less well (the
latter makes `!in` a value, `sltiu`). Also kept: the divisor in a
block-local before the quotient (the original subtracts `b - a` first),
the wrap after the loop on `ns` and reading `t->m_sections` again.

Left (4 instructions short): the entry's `s = *sec` is cross-jumped into
the forward wrap's own `s = *sec` before the same jump (the original
keeps both), the loops' `ns` and `q` copies (`addu $t0, $a2`, `addu $t4,
$a3`) are folded, and the saved registers: `ns`, the track and `np` are
`$s4`, `$s0`, `$s1` here, `$s0`, `$s1`, `$s2` in the original (`ns`
priority 1613 to the track's 2233: it would need about twice its
references).

## Group 1r: `Track::LinePos` and `TrackPlaceBike` (unchanged)

- `Track::LinePos` (30 aligned): the original indexes the sections with
  the index first (`addu $t3, $s7, $a0`), and the section count through
  the copy of `sec`. The int sum with the index first for `a`, for `b`,
  for the count and its `m_next` too, and a `tab` local for all of them
  all compile the same as the parked C, so GCC canonicalises them. The
  copy of `sec * 4` kept for `b` (with `$t1 = 0` on the wrap) is still
  there.
- `TrackPlaceBike` (13 aligned, 717 instructions for 715): what is left
  is the track's pointer, spilled to 0x70. The original keeps it in
  `$t2` from the rival's `t->m_74 = e` store through the call's argument
  and the `t->m_84 = -1` after the label, so there it is a pseudo of its
  own, not a reload. A copy is folded back into `t` by CSE (wave 8), as
  long as `t` lives longer than the copy.

## Group 1s: `Track::Seek` (still 114 aligned)

On the entry's `s = *sec` that is cross-jumped into the forward wrap's
(both are `lw $a2, 0($s5); j .L8001C554` in the original): the wrap's
read as `sec[0]`, the entry's as `sec[0]`, a `continue` after the wrap's
read, and the loop as a `for` with the read in its init: all 114, the
same code. Both reads are the same RTL by the time jump2 cross-jumps
(same hard registers), so a difference has to survive reload: a value of
another type or a second pointer (`CobjetList::FindIndex`), not a spelling.

Then 114 to 84 aligned: the wrap into the next section after the search
(`np = t->m_sections[ns].m_next; ns = 0;`) in a `do { } while (0)`. The
loop weighting raises `np` (8 references over 65, 3692) and `ns` (1935)
past the track (2222 to `ns`'s old 1613), so the track gets the
original's `$s1`. `np` and `ns` are now swapped (`$s0`/`$s2` for the
original's `$s2`/`$s0`). The same around the whole wrap was 99, around
its test 84 (one more instruction); `ns = s` or `ns = 0` alone in a `do`,
and the later wrap (`s = ns; p = np + 1; ...`) in a `do` in any of four
places: 84 to 112. `tools/sweep.py dowhile` and `swap` from there found
nothing better.

Also left: `s << 2` is kept in a register (`$t2`, set to 0 with `s` in
the wrap) and reused for the later `tab[s]`, where the original computes
`s * 20` again each time (`sll`, `addu`, `sll`). With `-fno-gcse` that
goes (135 aligned, other code worse), so it is probably gcse's
redundancy elimination; `-fno-cse-follow-jumps` gives the original's
264 instructions (87 aligned).

## Group 1w: `Track::LinePos` (still 43 off, 30 aligned)

Against the kept `sec << 2` (`$t1`, zeroed on the wrap): `ns = 0` in a
`do { } while (0)`, as `ns -= sec`, `ns` unsigned, the count's test or
the `m_next` read through `ns`: all the same code. `ns = sec` in an
`else` 45 aligned, set in both arms 48, `ns` a `short` 49, `ns = 0`
before the `m_next` read 55, `b` taken before `a` 47. Flags:
`-fno-gcse` 80, `-fno-expensive-optimizations` 41,
`-fno-cse-follow-jumps` and `-fno-strength-reduce` unchanged.

## Group 1ae: `Track::LinePos` and `TrackPlaceBike` (unchanged)

- `Track::LinePos` (30 aligned): the width as one variable set twice
  (#722's form, `w = w1 << 9; w = ((w - (w0 << 9)) * frac >> 12) + (w0 <<
  9);`) 42; the widths shifted in place 80; shifted at their loads 31; the
  sum moved up to the loads 30 (the same code).
- `TrackPlaceBike` (13 aligned): the track's pointer as a local copy
  (`RaceSort *tt = t;`) for the rival's block, its call argument alone, or
  the call and `m_84 = -1`: the same code, CSE folds the copy back as
  before. No division with its quotient in the divisor's register here
  or in `Track::Seek`, so #722 doesn't apply.

## Group 1af: `Track::LinePos` (30 to 24 aligned, the permuter)

Two runs at `-j1` (10 and 22 minutes, score 795 to 565, then 555):

- The first lane's width read through a pointer to its `TrackLane`, in a
  block (`TrackLane *l = &a->m_lanes[lane][pt]; w0 = l->m_width;`): 43 to
  41 off, 30 to 25 aligned. The permuter had it as an `s8 *` to the
  field; the struct pointer is the same code.
- The width's sum in two steps, `w = (((w1 << 9) - (w0 << 9)) * frac) >>
  12; w += w0 << 9;`: 24 aligned. Its other find there, `w0 << 9` into
  `w` first and subtracted from it, is 39 aligned by try_func though the
  permuter scored it better.

## Group 1af: `TrackPlaceBike` on the permuter (unchanged, 13 aligned)

30 minutes at `-j1` (base 915, best 900): `&p->m_n1` through a pointer
for the first loop's `PlaneOf` (as the second loop's `m1`), set after the
`VecCopyL` or at the body's top: 14 and 24 aligned by try_func.

## Group 1ah: `Track::LinePos` (24 to 20 aligned, the permuter)

Two runs at `-j1` (7 and 25 minutes). The first (555 to 535) split the
width's shift off its product: `w = ((w1 << 9) - (w0 << 9)) * frac; w
>>= 12;` alone is 40 to 36 off, 24 to 20 aligned (its other changes, a
`0xFFF` mask through a variable and the next lane through an inline,
junk). From there (535 to 385): the next point cast `(char)` (185 built)
and the first lane's index masked `& 0xFFFF` (seven times; once is 185
built, 14 aligned): neither kept.

## Group 1aj: assignment sweeps and flags (`Track::LinePos`, `TrackPlaceBike`, unchanged)

Exhaustive variable-assignment sweeps (`tools/sweep.py edits -j1`, specs
generated by a script, #734's technique), nothing below the base:

- `Track::LinePos` (20 aligned), 201 variants: `w` in its own variable or
  `w1`'s; the far lane's width read directly, through a pointer of its
  own or through `l` again; the end point's copy in `q` or `r2` (dead by
  then); the positions through `a` and `b` or `t`; the widths shifted at
  their loads or in the sum (192, best 20, the current form). `a` set
  before the wrap test (and the test through it) 45; the sections' base
  in a variable, for `a` and `b`, the same code.
- `TrackPlaceBike` (13 aligned), 300 variants: `n2` into `n1`, `m1` into
  `n1` or `n2`, `j` into `d`, `r` into `r0`, the rival's `ox` into `x`,
  `kk` and the distance (inline, or in its own variable, `d` or `j`) in
  every valid combination: 13 at best (the current one), 17-83 otherwise.
  The spilled track pointer doesn't move with any of them.

Flags (the chunk has `-fmove-all-movables`, picked on older C): without
it `TrackPlaceBike` is 66 aligned and `Track::LinePos` unchanged (20), and
`Track::RankGroups` (matched) changes. `-fno-gcse`, `-fno-strength-reduce`,
`-fno-expensive-optimizations`, `-fno-cse-follow-jumps`,
`-fno-rerun-loop-opt`, `-fno-rerun-cse-after-loop` and
`-msplit-addresses` are no better for either (or `Track::Seek`, 84).
The flag stays.

## Group 1am: `func_8001C8C0` and `func_8001B974` on long permuter runs (unchanged)

`func_8001C8C0`: 75 minutes at `-j4`, 79k iterations (base 535, best
370). Every find below 500 casts an index (`[(short)pt]`,
`[(unsigned char)np]`): 13 aligned for `(short)pt`, but one instruction
more (the sign extension) and not what the code means. They point at the
same spot: GCC keeps `sec << 2` from the count's test and sets it to 0
on the `ns = 0` path (`addu $a3, $zero, $zero`), where the original
computes `ns * 20` again. No form of the wrap (an `else`, `else if`, the
section through a pointer, `ns` tested in place of `sec`, the stores
swapped) changes that: 20-48 aligned. The width's product in two steps
(`w = (w1 << 9) - (w0 << 9); w = w * frac;`) 23.

`func_8001B974`: 60 minutes at `-j4`, 67k iterations (base 915, best 805:
`t` copied into a second pointer used for the reads after it, unnatural).

## Group D5b: `TrackPlaceBike` (still 13 aligned)

- The original's `$t2` across the rival block (the call's `addu $a0, $t2`
  and `t->m_84 = -1` after the label with no reload) is what a value
  CSE holds would give if `t` were read from memory there (a load CSE keeps
  across the branch, the call then invalidating it, as the `lw $t1,
  0x70($sp)` after the call is). Taking `t`'s address for the whole function
  (an `asm` input `&t`) turns every use into a load: 722 instructions,
  140 aligned, so `t` is a spilled pseudo everywhere else and the original
  has a pseudo of its own in that block only.

## Group D11 (tries, nothing kept)

`Track::LinePos` (20 aligned). The original computes `sec * 20` again from
`$a2` for `a` and adds the index first (`addu $t2, $fp, $a0`, `addu $t3,
$s7, $a0`, the lists' base in `$a0`); ours keeps `sec * 4` from the
bounds check and adds the base first. #913's integer sums with the index
first (`a = (TrackGateList *)(sec * 20 + (int)t->m_lists);` for `a`, `b`
or both, also reassigned in two steps) give that order but 25 aligned;
the bounds check and the rejoin through `ns` instead of `sec` change
nothing (CSE sees them equal).

## Group D11b: `TrackPlaceBike` matches

What was left (13 aligned, 717 instructions for 715) was the track's
pointer, spilled to its home slot 0x70: the original reloads it above
the `p->m_dist` store and twice more above stores where ours reloads it
after them, and passes `$t2` to `Track::Gap` where ours loads the slot
again. Both are the slot's aliasing: declared `Track *const t`, its slot
is `RTX_UNCHANGING_P` (as a method's `this` would be), `anti_dependence`
says no store conflicts with reading it, so sched2 moves the reloads up
and post-reload CSE keeps `$t2` as the track through the rival block's
stores. 715 instructions, a match (docs/matching_techniques.md, "Calls
and declarations"). The same declaration on `Track::Seek` and `Track::LinePos`
changes nothing (84 and 20 aligned): their track isn't spilled.

## Group D16: `Track::LinePos` 20 to 2 aligned, `Track::Seek` 84 to 32

- **The next point as an inline taking the section and point by
  address** (`TrackNext05(t, &ns, &np)`: `(*p)++`, the count test, the
  wrap). Written out, the section's count test leaves `ns << 2` in a
  pseudo that GCSE's PRE carries across the wrap (`-dG`: "copying
  expression 5", an `addu $a3, $zero, $zero` on the rejoin path), where
  the original computes `ns * 20` again after the join. Through the
  inline the shift is no longer reused (20 to 16 aligned). Track::Seek
  wraps its point the same way three times; its third wrap through the
  inline took it from 84 to 46 (the first one too, or the search loop's,
  were worse: 114, 93; In05's wrap through it changes nothing).
- `Track::LinePos`: the first lane's width read directly (16 to 7), the
  width's difference a statement of its own (`w = (w1 << 9) - (w0 <<
  9); w *= frac;`, 6), the two sections' entries as integer sums with
  the index first (`(TrackGateList *)(sec * 20 + (int)t->m_lists)`, the
  original's `addu $t2, $fp, $a0`, and the lists' base then takes `$a0`
  as there: 2). Left: `w1 << 9` in `$a1` (tied to the byte it shifts),
  the original's in `$s1`, `w`'s register. As `w = w1 << 9; w -= w0 <<
  9;` it is in `$s1`, but `w` is then set twice, sched1 no longer raises
  the shift and the block is scheduled otherwise (11 aligned); in a
  `do { } while (0)` worse (18). A local that is set once can only be
  in `$s1` if it isn't local alloc's (it would take the free `$a1`).
- `Track::Seek`: a greedy sweep on top put the wrap's `ns = 0` in a second
  `do { } while (0)` (46 to 32). Left: `ns`/`np` in `$s2`/`$s0` (the
  original's `$s0`/`$s2`), and a copy of the table (`addu $t4, $t1`) in
  the first search loop where the original copies it only in the
  second (266 instructions for 264). The loop conditions' order of
  assignments changes nothing.

## Group D16b: why `Track::LinePos`'s shift isn't in `$s1` (2 aligned, unchanged)

Traced with `-dl`, `-dS -fsched-verbose=4` and local alloc's own
choices (`tools/localalloc_trace.py`):

- In ours the byte `w1` (pseudo 92) dies in the shift, so local alloc
  ties the shift (227) to it (`combine_regs`, the insn's first operand)
  and the pair takes `$a1`. The subtraction's result is `w` (93), live
  past the `if (dir)` join, so it is global: a local can never be tied
  to a global, and global alloc gives `w` `$s1`. A global 227 would not
  help either: it would inherit `w`'s copy preference for `$a1` (the
  `VecMul` argument) through `expand_preferences`.
- The shift must be raised by sched1 (`birthing_insn_p`, the
  `7f000001` priority) to land after the heading's `lh` as in the
  original: nearly every insn of the block is raised, and an unraised
  one (priority 4) loses to all of them and drifts up (`w = w1 << 9;
  w -= ...`, 11 aligned). So the shift sets a pseudo of its own, set
  once.
- What gives such a pseudo a saved register: a local quantity that
  crosses calls. With `w` copied into a second variable through an empty
  `asm` before the `if` (a probe only), `w`'s whole chain becomes local,
  crosses the `Vec*` calls, and local alloc gives it a saved register
  (`$s0`, `&r2` then `$s1`); the copy's global takes the same register
  by preference and the copy vanishes. But the byte is tied in as well
  (`lb $s0`). A plain copy (`w2 = w;` before the `if`, after
  `VecNormalize`) is undone by GCSE's copy propagation (2, unchanged).
- So the original's form has two things ours lacks: `w`'s chain local
  to the block (its use after the `if` through something that isn't
  propagated back), and the byte not tied to the shift (global, or not
  dying there). Not found: the byte read into a parameter that is dead
  by then (`sec`, `pt`, `lane`: 49 to 84 aligned), `w1` initialised at
  the top (deleted as dead), `w1`/`w0` as `signed char`, `short`,
  `s8`, `s16` (2, unchanged); a greedy sweep on top of the `w = w1 <<
  9; w -= ...` form (11, nothing better).

`Track::Seek` (32 aligned, unchanged): `ns = s` and `np = p + 1` in one to
four `do { } while (0)`s each, or both, and the wrap's `np = 0` the same
way: none swaps `$s0`/`$s2` (32 to 48 aligned).

## Group D24

`Track::LinePos` (2 aligned, unchanged).

- The shift pinned to `$s1` (`register int h asm("$17") = w1 << 9; w =
  h - (w0 << 9);`) takes `$s1`, but local alloc ties the byte, which
  dies in the shift, to the hard register (`lb $s1`). The table's base
  then moves into the freed `$a1`: 20 aligned. `w` pinned instead is
  also 20. Pinning the byte to `$a1` too loses sched1's raise for its
  load, and the block is scheduled otherwise (50). Either pin followed
  by `OPAQUE`: 28 and 67.
- `(w1 - w0) << 9` shifts straight into `$s1` but subtracts first (4);
  `-(w0 << 9) + (w1 << 9)` 3; `w1 * 512` and an unsigned shift change
  nothing. An `OPAQUE` copy of `w` before the `if (dir)` (group D16b's
  probe) makes `w`'s chain local, 36 to 39.

## Group D24b

- **`Track::Seek` matches** (32 aligned before; 266 instructions for 264).
  In order:
  - `ns` pinned to the original's `$s0` (`np` then takes `$s2` by
    itself): 26 aligned, the third wrap through `TrackNext05` unchanged.
  - The second wrap (`ns = s; np = p + 1;` and the count test) through
    `TrackNext05` on copies, `ns`/`np` then set from them: 19 (GCSE no
    longer carries `ns << 2` across it; the test then reads the copy's
    `$a2`, not `$s0`).
  - The searches given `t->m_lists` straight (`In05(t, t->m_lists, s, p,
    to)`) and `tab = t->m_lists;` after each loop, at the end of its
    branch: CSE reuses each loop's last load, and the first search no
    longer copies the table (`addu $t4, $t1`) for `In05`: 264
    instructions, 4 aligned. Set after both branches instead, it is read
    again on the second's path (10).
  - `In05`'s entry as an integer sum with the index first (`(TrackGateList
    *)(s * 20 + (int)tab)`, the original's `addu $a1, $v1, $t1`).
  - The second wrap written out on the pinned `ns` with the count read
    into a local pinned to `$v1` (the entry's address then keeps `$v0`
    for the rejoin's load, as the original) and `OPAQUE(ns)` right after
    that read, `np = p + 1` after it. With `ns` pinned, GCSE's PRE still
    shared `ns << 2` between the count test and the read after the wrap
    (an `addu $a0, $zero, $zero` on the rejoin path); the `OPAQUE` gives
    `ns` a new value on every path, so the read after the wrap computes
    it again, as the original. `OPAQUE(ns)` after the wrap does the same
    but starts the join with an asm insn, and reorg can't fill the count
    test's slot from there (1 aligned, its `nop`); inside the count test's
    `if`, PRE inserts the shift on that path (6).

`Track::LinePos` (2 aligned, unchanged). Pinning the byte to `$a1` and the
shift to `$s1` (in place, or after `r1.vx`, with or without a barrier
before the shift or after the byte's load): 50 to 77; the shift alone
pinned after `r1.vx`: 28.

## Group D24c (tries, nothing kept)

`Track::LinePos` (2 aligned, unchanged). Ways to keep the byte from being
tied to the shift (local alloc's `combine_regs` ties only two pseudos;
with a hard register on one side it records a suggestion instead):

- The byte copied into a local pinned to `$a1` and the shift pinned to
  `$s1` (two hard registers: neither tie nor suggestion): CSE replaces the
  pinned copy by the byte, which then takes the shift's suggestion (`lb
  $s1`), 20 aligned. With `OPAQUE` on the copy (so it stays) and the shift
  a pseudo, 22; `OPAQUE(w1)` after its load breaks the block's schedule
  (48-58, 185 built). The byte's copy pinned alone: unchanged (2).

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`Track::LinePos`: still 2 aligned without the two nested `do`s around `VecMul(&r1, w)`.

## Group D27 (tries, nothing kept)

`Track::LinePos` (2 aligned, unchanged). The widths in other forms: `w0`
shifted in place and reused for the sum (64), both shifted in place (75),
each read already shifted (`w1 = ... m_offset << 9;`, 7; only `w1`, 12),
the product folded into one statement (3) or the whole sum in one (63),
the shift into the dead parameter `lane` (41: `lane` is global, so the
byte isn't tied to it, but its life from the entry moves the other
registers).

## Group D30 (tries, nothing kept)

`Track::LinePos` (2 aligned, unchanged). The `w = w1 << 9; w -= w0 <<
9;` form (11 aligned, `w1 << 9` in `$s1` as the original's) read in
`-dS`: in sched1 (backwards) the unraised shift (insn 329, priority 4)
is the only insn ready at `T-50`, the cycle the second heading's `lh`
(insn 237) is waited for, so the shift fills that load delay and lands
between the `lh` and its store to `r1.vz`. That lengthens the `lh`'s
life: local alloc gives it `$v1` and the next index `$v0` (the
original's `$a0`/`$v1`), sched2 then sees one more priority on that
index (insns 251-255, 8 for 7) and places `&r2`'s `addiu $s0` late
(`0x104`; the original's `0xAC`). `w`'s first set moved in the source
(before `r1`, after `r1.vx`, right after the byte's read) and `w`
declared at the top, before the sections, after the vectors or at its
first set: all 11, the same code. The shift's place comes from the
load's delay, not from its luid.

## Group D40 (tries, nothing kept)

`Track::LinePos` (2 aligned, unchanged), with group D35c's sched1 rules
(a pinned set isn't raised; the insn after a loop note is a barrier):

- The `w = w1 << 9; w -= w0 << 9;` form (11) with a `do { } while (0)`
  before the shift's statement, placed at its source place, after
  `r1.vx`, after the byte's read or before it: 17-57. The barrier keeps
  the shift out of the `lh`'s delay, but also every later insn below it.
- The byte pinned to `$a1` (its load not raised, so free to float) after
  a `do { } while (0)`, the heading's `lhu` read into a local before the
  barrier so the original's insns above the byte's load stay above it,
  and the shift pinned to `$s1` (raised: `$s1` is set once): 61-73,
  every insn after the barrier moved.
- The shift pinned to `$s1` with `KEEP_LIVE(w1)` later (so the byte
  doesn't die in the shift and isn't given `$s1` by local alloc's
  suggestion): right after the subtraction 24, after `VecSub`,
  `VecNormalize` or before `if (dir)` 74, at the end 47. The volatile
  asm holds the block's insns.

## Group D42 (tries, nothing kept)

`Track::LinePos` (2 off, unchanged): the permuter on the parked C (base
score 10), 30 minutes at `-j4`, 58,000 iterations, found nothing better.

## Group D51: `Track::LinePos` matches (2 aligned before)

The width set twice, its two statements moved up among the first
heading's: `w = w1 << 9;` right after the second byte's read (before
`r1.vx`), `w -= w0 << 9;` after `r1.vy = 0;`, then `w *= frac;` and the
rest where they were. Set twice, the shift writes `w`'s pseudo, so local
alloc no longer ties it to the byte (the byte keeps `$a1`, the shift is
`w`'s `$s1`); group D16's `w = w1 << 9; w -= ...` at the old place left
the unraised shift in the `lh`'s delay (11 aligned, group D30), but from
its new source places sched1 leaves both insns where the original has
them. Found by a scripted search over the block's statement orders (1,500
orders near the source's, each of four forms of the width: set once, set
twice, the shift in a block-local, both shifts in block-locals); this was
the only one at 0, the next best 2. No workaround.

