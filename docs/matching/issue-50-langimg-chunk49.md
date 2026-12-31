# The game's chunk_49: a pool of entries and its owner (#50)

A pool of 0xCC-byte entries (`Pool49`, `Ent49`):
- how many are free;
- a free one picked at random, with the C library's `rand`
  (`seed * 214013 + 2531011`);
- the one in use nearest ahead along the track;
- those ahead passed on with their heading.

Their owner (`Obj49`): its constructor and destructors, a time and a
direction set, and a walk along a ring of links. Also `CobjetLink`'s
destructor, and globals saved from the game's timers.

One file, `src/langimg/chunk_49.cpp`, 0x8007345C-0x80075440.

26 functions: 14 match, 9 are parked, 3 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, six small
globals.

## Notes

- **A C++ destructor by its own name.** `_._10CobjetLink` is defined in C
  through a declaration with an `asm` label (`void CobjetLinkDtor49(...)
  asm("_._10CobjetLink");`), so the emitted symbol is the mangled one.
  Its list walk does nothing (the elements' destructors are empty): `if
  (p) do { p = p->m_00; } while (p);`.
- **`delete` tested by hand.** The owner's destructor frees a ring of
  nodes with an explicit `if (n) delete n;` (GCC doesn't test for this
  type), and sets the ring's first node before testing it.
- **A chained assignment's order.** `gCanimStepRun = gCanimStepNow = x;` stores
  `gCanimStepNow` first (now `CanimBase::s_clockSteps[CLOCK_RUN] =
  s_clockSteps[CLOCK_NOW] = x;`). Written the other way round, the two stores
  swapped and the image differed by two bytes, which `try_func` doesn't
  see: it compares instructions, not their relocations.
- **A loop's body moved out.** `CanimBase::NextKey` steps `n` times from the
  same link (`r = l->m_00` each time round), so GCC moves the load out
  and leaves an empty count-down. The game's own code, kept as it is.
- **Bitfields in the flags word.** The word at 0xC holds a signed 4-bit
  direction (bits 0-3), a signed 4-bit index (bits 4-7) and two more
  4-bit fields; `CanimBase::Start` matched with bitfields for them and the
  direction's sign read from the whole word (`((u32)o->m_0C >> 3) & 1`).
- **A constant in a local.** `Traffic::Avoid`'s original keeps 0x14000 in
  a saved register set before its loop; a local set inside the loop
  (moved out by GCC) gave that.
- **A callee returns its vector.** `Traffic::Avoid` then matched once
  `VecMul` (`v * k`) was declared returning its `Vec49 *`, as
  chunk_05 declares it (the permuter found it).
- **A bitfield's store placed early.** The constructor (`CanimBase::CanimBase`)
  sets the direction bitfield right after `m_20`, before the other
  fields; written last with the other bitfields, GCC merged it into one
  store of the word. The permuter found the order.
- **`-fmove-all-movables` (fifth pass).** The chunk is now built with it:
  `CanimBase::Update` keeps 2 and 1 in saved registers as the original does
  (139 off to 105), and every matched function still matches.
- **Parked (fifth pass).** `CanimBase::Update` (an object stepped along its
  links by the time, two virtual calls): the next link and the direction
  in other registers (105 off). `Traffic::IsClear` (whether a stretch of track
  is free of the pool's objects and the racers): GCC hoists `lo - m` out of
  the first loop where the original recomputes it (73 off).

## The functions

| Function | State | Notes |
|---|---|---|
| `Traffic::FreeCar` | parked | a free entry at random: the original walks two pointers and resets both |
| `Traffic::FreeCount` | matches | how many entries are free |
| `Traffic::Avoid` | matches | the entries ahead passed on, with their heading |
| `Traffic::Collide` | matches | the entries near a racer: its box and reach tested, pushed away |
| `Traffic::PatternSpan` | matches | a kind's range along the track |
| `Traffic::MakeWay` | matched | the entry nearest ahead flagged if no other row is nearer |
| `Traffic::IsClear` | matches | whether a stretch of track is free (group 4u) |
| `Traffic::NearestAhead` | parked | the entry nearest ahead: registers |
| `Traffic::BrakeBehind` | matches | the group's entries close ahead of a racer, sorted by distance |
| `CanimKey::CanimKey` | matches | a base's fields set |
| `CanimBase::CanimBase` | matches | the owner's constructor |
| `CanimBase::~CanimBase` | matches | the owner's destructor |
| `CanimBase::UpdateClocks`, `CanimBase::UpdateGameClock` | match | timers saved |
| `CanimBase::NewKey` | matches | returns 0 |
| `CanimBase::Start` | matches | a time, a direction and a link set |
| `CanimBase::Seek` | matches | the current link set and stepped by time |
| `CanimBase::NextKey` | parked | a link `n` steps along: the flags word copied for the negation (4 off) |
| `_._10CobjetLink` | matches | `CobjetLink`'s destructor |
| `CanimBase::Update` | matches | an object stepped along its links |
| `CanimBase::KeepState`, `CanimBase::ApplyKey` | match | empty |
| `CanimMoveKey::CanimMoveKey`, `_._9CanimMove` | match | a constructor and a destructor |
| `CanimMove::Start` | parked | an object along keys: registers |
| `CanimMove::Update` | matches (group D24b) | the object moved along its keys |

## Third pass

- `CanimBase::Seek` is written and parked (62 off): the current link set n
  links in, forwards from the start or backwards from the end of the
  first run of links, then stepped while the time covers each link's
  time. The original walks the backward count and the result in one
  register, copies n for the forward walk and lays the time loop's test
  at its top.

## Fourth pass

- `Traffic::PatternSpan` (the lowest and highest distance along the sections of
  a kind, from chunk_48's tables) is parked 49 off: its loop over a
  section's points matches in shape with the rows indexed as 2-D arrays
  (`(*(int (*)[][11])&gTrafficScriptDist)[s][j]`, the row's byte offset added
  before the table's), the first point by bytes as chunk_48 does; the
  section and the list pointer are in other registers than the original's.

## Group B follow-up

- `CanimMove::Start` written and parked (45 off): a derived object's update
  (`Obj49k`): a virtual function by its fourth argument, the base update
  `CanimBase::Start`, then the current key's angles eased into 0x74 (chunk_50's
  `CanimMove::AngleNear`), its flag bits 8-9 and 10-11 set from a distance test
  and an angle comparison, then chunk_50's `CanimMove::Tangents` and
  `CanimMove::AngleTangents`. The vtable call loads its offset and function in each
  branch into two locals and makes one call; the angle comparison is an
  inline function returning a flag through a pointer. Left: the object
  and the second argument in swapped saved registers, and the call's two
  registers.

## $fp pass

- **`Traffic::BrakeBehind`** (the group's entries within reach ahead of a racer,
  sorted nearest first, the near ones told to give way) matches. The
  entries are walked with a pointer and the in-use test is a `continue`;
  the sort's inner index reuses the first loop's counter `i`, which puts it
  in the same saved register as the original's; the comparison is written
  `d[a] > d[i]`, and the last loop steps its threshold before its counter
  (`k += 0xA000, i++`).
- `Traffic::MakeWay` written and parked (207 off, a first draft): the entry
  nearest ahead, when free and clear of the others, flagged if no other
  row's point ahead is nearer (`Ahead49`). Left: the original keeps nine
  values in saved registers and the track in its argument slot.

## Second wave, group 3

- **`CanimMove::Update`** (the object moved along its keys: to the next key's
  position and angles at once when it has no time or a single key, else
  eased towards them, along a curve for a key of kind 1; then what it
  drives at `gCobjetAnimated` given its matrix, or its angles and position) is
  written and parked, 201 off, registers. The instructions are all but
  two the original's. What it took: the frame's unused 0x28 bytes as a
  local array, every local at function level in the original's slot
  order, the key's kind compared as a value (`int curve = ... == 1;`,
  the original's `xori`), the matrix flag read into a local for the
  shifts. Left: the original keeps `&o->m_44` in `$s2` through both
  branches and the end, a copy of it in `$s1` for the eased position's
  copy, and the result in `$s3`; GCC keeps one pointer. A pointer
  variable for `&o->m_44` gives four saved registers but swaps the object
  and the pointer (174 off). `Obj49k` now has its position at 0x44 and
  its flags at 0x94 and 0x98 as bitfields.
- `CanimMove::Start` (parked at 45 off) is at 6 with a `do { } while (0)`
  around its `CanimMove::Tangents` call, the permuter's find (a workaround in
  the parked C, commented there): the saved registers come out the
  original's. Left: the vtable call's delta and function are loaded into
  `$v1` and `$v0` where the original has `$a0` and `$v1`. The call written
  in each branch gives the `$a0` but hoists the vtable's load.
- **`Traffic::FreeCar`** (a free entry picked at random; parked since the
  first wave) matches. The search indexes the array afresh (`(&b[i])->m_80
  & 1`, `return &b[i];`), so the loop pass makes the original's two
  pointers, one for the entry and one for its flags, both reset on the
  wrap; with an entry pointer stepped by hand there was one. And the
  count is read twice, once as the divisor and once for the loop (`start
  = (r->m_04 >> 16) & 0x7FFF; start = start % p->m_30; n = p->m_30;`),
  which gives the original's copy of it into `$t0`; read once, GCC used
  the one register (the permuter split the modulo, the second read was
  found by hand).
- **`Traffic::NearestAhead`** (the entry nearest ahead of a racer; parked since
  the first wave) matches with the distance computed in two statements,
  `int d = e->m_38; d -= w->m_30->m_208;`: the pool then stays in `$a0`
  and the distance takes `$a3`, as in the original. In one expression
  GCC put the distance in `$a0` and copied the pool away.

## Third wave, group 3

- **`CanimMove::Start`** (an object's next link: a virtual call by `e`, the
  links' turn and position copied) matches with the virtual call written
  whole in each branch (`if (e) { v = &vt[4]; v->m_func(o + v->m_delta); }
  else { v = &vt[5]; ... }`): GCC merges the two calls and the offset is
  loaded into `$a0`, as in the original. The `do { } while (0)` the
  permuter had put around `CanimMove::Tangents` is no longer needed.

## Fourth wave, group 4: a flag lead

A sweep of the `-O2` passes' switches over the parked functions
(`tools/try_func.py NAME -D NON_MATCHING --cflags=-fno-...`) moves three of
this chunk's: with `-fno-rerun-cse-after-loop`, `CanimBase::Update` goes from 105
off to 31, `CanimBase::NextKey` from 74 to 54 and `CanimMove::Update` from 201 to 180.
The flag changes most of the chunk's matched functions, `CanimMove::Start` (between
them) included, so it would take a cut on each side of `CanimMove::Start` or C for
it that matches both ways; not tried yet.

## Fifth wave, group 4: chunk_49b

The flag lead above, checked per function with every matched function's `.s`
restored from git (`tools/try_func.py NAME -D NON_MATCHING
--cflags=-fno-rerun-cse-after-loop`): the functions it changes are all before
`CanimKey::CanimKey` (`Traffic::FreeCar`, `Traffic::Avoid`, `Traffic::NearestAhead` and
`Traffic::BrakeBehind` stop matching, `Traffic::PatternSpan` and `Traffic::IsClear` get worse),
and from `CanimKey::CanimKey` on nothing that matches changes, `CanimMove::Start`
included (it changed with its earlier C). So one cut is enough: chunk_49 is cut
at `CanimKey::CanimKey` into chunk_49b (`config/langimg.yaml`, the Makefile, splat run
again), with `-fmove-all-movables -fno-rerun-cse-after-loop`.

- `CanimBase::Update` (the object stepped along its links) is at 31 off with no
  change to its C (105 before). Left: the original sets the hoisted 2 before
  the 1 in its saved registers, loads 1 afresh for the compare of `m_08` (in
  GCC's loop dump that compare's 1 is one of the movables, matched with the
  `m_04 == 1` one), reads `m_24` before `m_14`, and has the link and the
  direction in each other's registers. A local for `m_14` (as the divisor
  too) puts it back to 105.
- `CanimBase::NextKey` (the link the direction steps to) is at 49 off (54 with the
  flag, 74 before): its two walks are `do { } while (--n)`, as the original's
  empty count-down loops show (`n` isn't 0 there; the step, invariant, is
  hoisted in front). A `case 1: break;` gives the original's tree of mode
  tests (== 2, < 3, == 3) but two more copies of the direction (76 off).
- `CanimMove::Update` is at 180 off (201 before), registers as before.

## Sixth wave, group 4

- `Traffic::Collide` (each entry in use near the racer: the racer's point taken
  into the entry's frame by the inverse of its matrix; inside the entry's box
  the racer is pushed away along the entry's heading, and within reach ahead
  its 0x490 set to 8) written from m2c's draft, 218 off to 4. What mattered:
  the original keeps `&mat` (the matrix copy) and 0x88888889 (`* 25 / 30`) in
  saved registers but recomputes the next vector's address at its two calls:
  that vector goes into an inline helper by address (`Place49(em, ref, &v)`),
  declared in the caller before the pushed direction so their slots are 0x60
  and 0x70 (a local of the inline goes after every caller local; a block-local
  shares the inline's slot). The matrix's third column is read through
  `em = &e->m_mat`, the pointer passed to the inline, and the reach clamped
  with a ternary (`c < -lo ? -lo : c > 0x19000 ? 0x19000 : c`; an `if` chain
  loses the 0x19000 hoisted into `$fp`). Left: the entry's position's y and z
  in `$v0` and `$v1` where the original has `$a1` and `$v0`; field copies,
  a struct copy, temporaries, inline copies, the sweeps (swap, do-while) and a
  permuter run (6000 iterations) don't move it.

## Seventh wave, group 4

- **`Traffic::Collide`** (4 off) matches: `VecSubTo` (a vector's
  difference, `a - b` into `out`) is declared returning `void` in this
  chunk; none of its callers here use the result. Declared returning the
  vector, the call sets `$v0`, and the entry's position's y and z took
  `$v0` and `$v1`; as `void`, they come out in the original's `$a1` and
  `$v0`. A permuter run on the unchanged C found it (the `void`) within a
  few hundred iterations.

## Group 4, wave 4

`Traffic::PatternSpan` went from 49 off to 33:
- **The sections' count table declared `const`** (`extern const int
  gTrafficPatternCars[];`, read as `gTrafficPatternCars[k]`). The original reads the count
  once, before the outer loop, though the loop stores through `lo` and
  `hi`: the load is a loop invariant only if it can't alias them, and
  GCC knows that only for a `const` object read directly (an
  `ARRAY_REF` of the declaration; through a cast pointer, `const` or not,
  the load stays in the loop). See matching_techniques.md.
- **The sections' pointer stepped** (`s = *++ids;`) with `*lo` set before
  the pointer is computed: the pointer and its step share `$t4`, as in
  the original.
- **The points' tables by bytes**, the point's offset added to the row's
  (`(j << 2) + (s * 11 << 2)`), and the inner loop's test as `nx != j`.

Left: the section, its first point and the next point in other `$t`
registers, and the count's address built table first (the original shifts
the index first, which the `const` array's indexing doesn't give).

`CanimBase::Seek` (chunk_49b) matches, from 62 off:
- **The forward walk's counter declared before the test** (`int k = n;
  if (p && k > 0) do ... while (--k);`): the copy of `n` is made before
  the branch, in its delay slot, as the original has.
- **The backward walk's result in a variable of its own.** After the
  count, `int m = n + 1; int k = c - m; Lnk49 *r; r = h;` and the walk on
  `r`: the count's subtraction comes out as the original's `n + 1` first
  (written `c - (n + 1)`, fold makes it `c - 1 - n`), and `r`, set after
  the count's last use, takes the count's register (`$v1`), which leaves
  the two delay slots the original has unfilled. Walking the first
  walk's pointer again (the old C) or an inline's parameter kept it in
  `$a0`.

`Traffic::IsClear` (73 off) in the same wave: loop.c moves `lo - m` out of
the first loop (`-dL`: `moved to`); the original recomputes it in the
loop, in a branch's delay slot. `t->m_2C` read in the loops, the wrap
written out with its own subtraction (`d -= pos` inside the inline, so
the parameter is set twice) and the second loop's constants as the
inline's second argument (56 off, the first loop unchanged) don't stop
it.

## Group 4, wave 4g

- `Traffic::PatternSpan` from 33 to 12 off, read from the register dumps: the
  original's first table read (`TAB49(gTrafficScriptFirst, s)`) is in `$t0`, the
  walk's point `j`, not the loop counter's `$t2`. With `j` declared at the
  function's level and used for that first read, `j`, the next point and
  the section all took the original's registers; `while (j != nx)` gave
  the compare's operand order. Left: the count's address (index first in
  the original) and the section read before the table's address.

## Wave 4, group 4

- `CanimBase::Update` matches. The 1 compared with `m_08` is a local set
  before the test of `f` (`one = 1; if (f && o->m_08 == one)`): as a user
  variable set on a conditional path and used in another block, loop.c
  leaves it in the loop, and it lands in the test's delay slot as the
  original's; the 1 of `m_04 == 1` stays hoisted. With that, a local `t`
  for `m_14` (read again after the calls, the divisor) gives the order
  `m_24` before `m_14` and the division's register (alone it was 105 off),
  and the permuter's find, the direction read in each test rather than kept
  in `dir`, the link's and direction's registers.
- `CanimBase::NextKey` from 49 off to 18: the walk's link a copy of `r` in each
  branch (`r = o->m_28; if (...) { Lnk49 *l = r; do r = l->m_00; ... }`),
  which lets the step load into `r`'s own register as the original's, and
  the count read on its own before the direction (`int n = o->m_0Cf.m_a; if
  (n < 0) n = -n; d = o->m_0Cf.m_a;`). Left: the mode's tree (`case 1:
  break;` gives it but two extra copies, 72 off), the direction and the
  flags word in other registers, and the `m_08` load's place.

## Wave 5, group 4

- `Traffic::PatternSpan` matches. The count table is declared `const int
  gTrafficPatternCars[2]`: const so the loop reads it once, and small enough for
  GCC to take it for `-G8` small data, which makes the `ARRAY_REF` add the
  index before loading the table's address (12 off to 4). The last four: the
  first section read before `*lo`'s store (the read can't move above the
  store, `lo` may alias the table), with `*lo`'s constant a local set at
  the top (`int m = 0x7FFFFFFF;`), so it is built first as the original's.
- `CanimBase::NextKey` from 18 off to 4: `int n = abs(o->m_0Cf.m_a);` with the
  mode read right after it (`int mode = o->m_08;`), a `case 1: break;`
  for the original's tree, and the case-2 tests reading the field again
  (`o->m_0Cf.m_a > 0`) instead of a `d`. Left: the negation's
  read-modify-write copies the flags word (`addu $v0, $a1, $zero` in both
  branches' delay slots) where the original uses `$a1`; a second pointer
  to `o`, `int v = -o->m_0Cf.m_a`, `*= -1` and splitting the test don't
  change it.

## Wave 6, group 4j

- chunk_49b's `CanimBase::NextKey` matches. The case-2 flip reads the flags
  word into a local at the top (`int w = o->m_0C;`) and stores `(w &
  ~0xF) | (-o->m_0Cf.m_a & 0xF)`: as `o->m_0Cf.m_a = -o->m_0Cf.m_a;`,
  CSE replaced the store's own load of the word with a copy of the top's
  (a pseudo local to the store's block, which got `$v0`, the copy put in
  both branches' delay slots). With the field read as `w << 28 >> 28`
  too, CSE reuses the top's shift (62 off). Also tried before: `*= -1`,
  `-(...)`, a struct copy of the flags, a `goto` for the two tests.

## Group 4, wave 4o

- `CanimMove::Update` (chunk_49b) from 180 off (57 aligned) to 82 (25
  aligned). `&o->m_44` goes through a pointer local `q` that is
  assigned in each branch, where the original computes `$s2` (`q =
  &o->m_44;` before the position's copy in the jump branch and before
  `was` in the eased one). The copies read through it: `was`, `now`, and
  the end's `pos`. The matrix's translation still reads `&o->m_44`. The
  object then keeps the original's `$s0` and the pointer `$s2`. At the
  top and used everywhere (the earlier try), the pointer took the object's
  register. Reading the matrix's translation through `q` too gives 59
  aligned, and leaving `now` on `&o->m_44` gives 31. Left: the original
  copies the pointer into `$s1` in the curve test's delay slot (before
  the calls) and reads `now` through that copy, its first word through
  `o + 0x44`. Here the pointer is read directly and the result's 1 takes
  that slot. A second pointer local assigned from `q` (before or after
  the `was` copy, or chained `w = q = &o->m_44`) is merged with `q`.
  `-fno-gcse` doesn't change it, so the copy isn't GCSE's.
- `Traffic::MakeWay` from 207 off (128 aligned, 227 instructions for 225) to
  41 (225), registers only. The racer's track position is a struct at its
  0x1B4 (`Lnk49p`, the section and point at +0x40 and +0x44, as the
  original reads them through `m + 0x1B4`), passed by pointer. The
  point's index is read into a local once, and the point is copied into
  ints before the stores. The direction part is an inline (`Dir49`). The
  difference's two calls are in the caller, through `Vec49 *pd = &d`,
  which the original keeps in `$s0`. Set after the first direction,
  `pd` leaves that direction's `&d` computed at each call, as the
  original does. Set again at the loop's top, the set is hoisted. With
  only the one set, `pd` has a long life, ranks below the count and `&v`,
  and takes `$s3`. With the two sets its life is short and it takes `$s0`
  (66 to 41 off). The track then stays in its argument slot (0x80), as
  in the original: ten values want saved registers. Left: the section's
  temporaries in `Dir49` (the original's section in `$a2`, the point's
  index in `$a3`) and the entry's row index (`$t1`). Reading the section
  pointer, the index or the table base in another order changes nothing.

## Group 4, wave 4p

- `Traffic::MakeWay` from 41 off to 3, registers only. The section's
  temporaries: the original adds the table's base to the scaled index's
  register (`sll $a2, $v0, 2; addu $a2, $a2, $v0; sll $a2, $a2, 2; addu
  $a2, $a2, $v1`), where `&t->m_28[l->m_40]` adds the index to the base's
  (`addu $t1, $t1, $v0`) and moves five registers after it. Written as an
  int sum with the scaled index first, `(Sec49 *)(l->m_40 * 20 +
  (int)t->m_28)`, it's the original's; the other order of the same sum
  (`(int)t->m_28 + l->m_40 * 20`) and the pointer sum `l->m_40 *
  sizeof(Sec49) + (char *)t->m_28` give the old 41. Left: the loop's
  direction computes `&d` at each of its three calls, where ours uses `pd`
  (the hoisted second set of `pd`, which gives it `$s0`, makes CSE use it
  there). Without the second set `pd` takes `$s3` (30 off); set after the
  direction it isn't hoisted (one `addiu` too many, 1 aligned); set in
  the `for`'s step, 21; the difference's calls through an inline taking
  `&d`, 63 aligned.
- `CanimMove::Update` (25 aligned): a block-local `Vec49 *w = q;` before the
  curve test, `now` read through it, is merged with `q` as before.

## Group 4, wave 4q

- `Traffic::MakeWay` matches. The loop's difference goes through its own
  pointer, declared in a block after the direction: `Vec49 *q = &d;`, set
  once in the loop, is hoisted (`-fmove-all-movables`) and shares `$s0`
  with the `pd` of the first difference, while the direction's three `&d`
  stay `sp + 0x38`. `pd` itself set at the same place is set twice in the
  function, so the loop can't move it (the one extra `addiu` of the last
  wave's "set after the direction").
- `CanimMove::Update` (chunk_49b) from 82 off (25 aligned) to 59 (23). The
  moved flag of the last test read into a local first, `int ps =
  o->m_94f.m_pos; if (ps || o->m_98f.m_ang)`: the original extracts it
  (`sll 16; sra 28; bnez`), where the field tested in place folds into
  an `andi 0xF000`. The angle flag is still an `and` with 0xFFFFFF where
  the original shifts it (`sll 8; beqz`); only `o->m_98 << 8` gives that
  (18 aligned, not taken), and a local, a signed field or `!= 0` don't.
  The `now` copy through an inline taking the pointer (the curve's calls
  in it, with or without the `was` copy, `q` or `&o->m_44` passed) gives
  25 to 27 aligned: the copy into `$s1` in the curve test's delay slot
  doesn't appear.

## Group 4, wave 4r

- `CanimMove::Update` (chunk_49b) from 23 to 18 aligned (54 off): the last
  test of the angles' flag is `o->m_98 << 8` (the original's `sll $v0,
  $v0, 8` and `beqz`). As the 24-bit field it's an `and` with `0xFFFFFF`
  however it's read: unsigned or signed, in the test or in a local first.
  Tried, no better: `q = &o->m_44;` first in the first branch (the
  original has it in the `blez`'s delay slot, both branches setting it),
  a second pointer for the eased position's read (`q2 = q;` before or
  inside the curve block: CSE folds it), the driver's block moved into
  the `if (a || b)` block where `r` is always 1 (the original's early
  return goes straight to the epilogue; 63 aligned, 3 instructions short).

## Group 4, wave 5 (tries, nothing kept)

- `CanimMove::Update` (18 aligned). What's left, read off the dumps: the
  original reads `o->m_44`'s first word as `0x44($s0)` and the next two
  through the pointer in three places (after the eased-position call
  through `$s1`, a copy of `q` made in the curve test's delay slot; in
  the matrix branch and for `pos` through `$s2`); it fills the `blez`
  slot with the first branch's `q = &o->m_44` and the early exit's
  `beqz` slot with `move $v0, $s3` (the return value). Tried, no
  better: `&o->m_44` in place of `q` for `now` (25), for `pos` (79), for
  both (48), `SetTrans49(&m, q)` (54); a block-local copy of `q` for
  `now` (no change); `q` set once before the `if` (57), or first in its
  branch, or inside the call (no change).

## Group 4t, wave 4

- `Traffic::IsClear` (73 off, 33 aligned), not moved. `lo - m` set into
  `a` and the entry's position subtracted from it after (`int a = lo -
  m; a -= e->m_38;`, a user variable set twice, which loop.c doesn't
  move) keeps it in the loop, in the original's delay slot and
  registers (`subu $a3, $s3, $a2`, `m` in `$a2`). With both wraps
  written out in place on `a` and `b` (no inline), every instruction of
  the first loop is the original's but two: the original copies `len`
  into `$t2` before the first loop and into `$t0` before the second
  (`addu $t2, $a0, $zero`), and keeps the entries' count in `$s1` (one
  more saved register, `$s7`); ours has neither copy, so the count stays
  in `$a2` and the frame's saves shift (47 aligned). With `Wrap49` kept
  for both it's 51-57 aligned (the inline's result copied back and
  forth); an inline taking `len` alone and halving it inside is 67. Lead:
  find what makes the two `len` copies (an invariant copy loop.c hoists
  into each loop's preheader, perhaps an inline parameter that's
  modified).

## Group 4u

- **`Traffic::IsClear` matches** (33 aligned to 0), from wave 4g's lead.
  With both wraps written out on variables set twice (`int a = lo - m; a
  -= e->m_38;`, `b = hi + m; b -= e->m_38;`, and `a = lo - pos -
  0x32000;` in the second loop) and the lap's length read as `t->m_2C`
  at each of its uses in the loops, loop.c hoists those reads into each
  loop's preheader and CSE makes them copies of the first read: the
  original's `addu $t2, $a0, $zero` and `addu $t0, $a0, $zero`, and the
  entries' count in `$s1`. `half` is `t->m_2C >> 1` read once at the
  top. `Wrap49` is gone: an inline taking `t` and reading `t->m_2C` is 84
  to 90 aligned (its result copied back), and reading the length in
  memory in the first loop only, or the second, gives 26 or 27.

## Group D3

`CanimMove::Update` (18 aligned, unchanged). The original's test of `a ||
b` jumps straight to the exit (`addu $v0, $s3` in the delay slot), past
the `r && gCobjetAnimated` test ours jumps to. `q = &o->m_pos` before the
`if`, `SetTrans49(&m, q)`, the new position read through `&o->m_pos`,
the animated part nested in `if (a || b)`: 53-60 aligned.

## Group D3b

`CanimMove::Update` (18 aligned, unchanged). An early exit when both keys
are null was tried: `if (!a && !b) goto out;` (with `out:` at the
`return r`) gives 60 aligned. `return r;` or `return 0;` there gives 120.

## Group D13

`CanimMove::Update` (18 aligned, unchanged). The two things left read as
CSE's choices. The `a || b` test jumping straight to the exit means the
`r && gCobjetAnimated` test was threaded with `r` known to be 0 on that
path, and the copy into `$s1` for `now` means `now`'s pointer was the
class head after the calls, which takes a pointer whose last use comes
after `q`'s (cse.c's `make_regs_eqv`). Tried, all 18 or worse: every
subset of the five pointer uses (the jump arm's copy, `was`, `now`, the
matrix's translation, `pos`) through `q` or `&o->m_pos` (32 variants, and
no `q` at all); a block-local `w = q` or `w = &o->m_pos` before the curve
test with `now` read through it, crossed with `q` or `&o->m_pos` at the
other four uses (32); the last test as `if (r) { if (gCobjetAnimated)`,
`r != 0 && ...`, `gCobjetAnimated && r` (20), `r = 0` set after the
declaration or in the `if`'s condition.

## Group D20

`CanimMove::Update` (18 aligned, unchanged). Read off the CSE dump: the
new position is read through `q` (`(mem (reg q))`) because CSE starts
afresh at the curve test's join, which the line's arm falls into, so
`cse_end_of_basic_block` doesn't follow the curve arm's jump there (it
follows only a jump to a label nothing else reaches); for `was` (same
block as `q`'s set) the first word is folded into `0x44($s0)` as in the
original. The original's first word at `now` folded the same way means
its path reached `now` with `q`'s value known; with the copy in `$s1`
set before the test. Not tried further.

## Group D24b

- **`CanimMove::Update` matches** (18 aligned before), with three changes:
  - the `a || b` test written as an early `goto out` (`if (!a && !b) goto
    out;`, `out:` at the `return r`): its branch then goes straight to the
    exit with `r` in its delay slot, as the original's (6 aligned with the
    pin below; 60 without it, group D3b);
  - `q` (`&o->m_pos`) pinned to the original's `$s2`: as a pseudo it
    outranks the object (13 refs over 76 insns against 30 over 296,
    `tools/regprio.py`) and takes `$s0`; with the `goto` and no pin that
    swap was all that was left but the new position's first word (50
    aligned, every one a register);
  - with the pin, GCSE (which tracks pseudos only) no longer knows `q` is
    `&o->m_pos` past the curve test's join, so the three later copies (the
    new position, the matrix's translation, `pos`) read their first word
    through `q` where the original folds it into `0x44($s0)`. Those copies
    go through two inlines reading the first word as `o->m_pos.vx` and the
    other two through the pointer (3 aligned to a match). The new
    position reads through a plain copy `w = q;` made before the curve
    test, the original's `$s1`.
