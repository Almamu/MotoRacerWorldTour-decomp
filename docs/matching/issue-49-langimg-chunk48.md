# The game's chunk_48: a track's sections and the objects groups place on it (#49)

The track's sections (`Ent48`, 0x68 bytes: a count of points at 8, the
next section at 0x50 and the previous at 0x54, -1 at 2 for the track's
ends) and groups of objects placed along them (`Group48`: the run's bikes
in the race, objects of 0xCC bytes with a matrix at 0x14, a random seed
at 4):
- a section by index, or 0 (`TrackSections::SectionAt`);
- a point found along the sections from a position, going back or on
  to the neighbouring section (`TrackSections::FindPointBehind`, recursive), and three
  more functions on the sections (`TrackSections::WalkTo`, `TrackSections::WalkToNext`,
  `TrackPathPoint::Between`, still asm);
- a group set up: its bikes in the race listed, its objects reset
  (`Traffic::Reset`); an object reset to its defaults, 0xCD filled, its
  matrix the identity (`TrafficCar::Reset`); its four entries' flags cleared
  (bits 1 and 2, `TrafficCar::Hide`); an object placed from its kind's tables
  (`TrafficCar::Spawn`, then `TrafficCar::Start`, still asm); a group's objects
  spawned with the seed (`Traffic::Spawn`: `seed * 214013 + 2531011`,
  xored with the definition's value at 0x10C);
- an object's values at 0x74 and 0x78 set and the time stored at 0x48
  (`TrafficCar::Brake`).

One file, `src/langimg/chunk_48.cpp`, 0x8007142C-0x8007345C.

14 functions: 7 match, 3 are parked, 4 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gTrackAroundGuard1` and `gTrackAroundGuard2`.

## Notes

- **A `goto` into the other branch.** `TrackSections::FindPointBehind`'s loop leaves
  straight for the "went back" branch when the distance is negative, and
  otherwise tests the value it re-read at the bottom: `if (r < 0) goto
  back; ... t = *pr; } while (t >= 0 && ...); if (t < 0) { back: ...`.
  A `break` with `t = r` cost a copy.
- **The loop's end in a local.** `Traffic::Reset` counts the bikes from
  the last to the first with a pointer, against the first's address in a
  local set between two stores (`first = r->m_2E8;`); written in the
  `while`, the two addresses came out in the other order (the
  permuter's find).
- **A shared counter.** The same function's second loop counts with the
  variable the third loop uses (one saved register for both).
- **Tables indexed by bytes** (chunk_37's case): `TrafficCar::Spawn` reads
  three tables with the index shifted before the table's `lui`:
  `*(int *)((u8 *)&D + (i << 2))`, the tables declared `extern int`.
- **A field read before two stores.** The same function reads the
  definition's value at 0x1F8 before storing two of the object's fields
  (`base = t->m_1F8;`), which put its stack arguments' loads where the
  original has them (the permuter's find).
- **Chained assignments store the last first.** `TrafficCar::Reset` zeroes a
  vector with `v->vx = v->vy = v->vz = 0` and each matrix row with
  `m[r][a] = m[r][b] = t[r] = 0` through inline functions taking
  pointers, as the original's stores (`vz` first, through the vector's
  address).
- **Parked.**
  - `TrafficCar::Reset` (an object reset): registers only; the 0xCDCDCDCD,
    0x1000 and `memset` arguments in other registers (25 off).
  - `Traffic::Spawn` (a group's objects spawned): two pointers in
    swapped saved registers (57 off then, 9 after the seventh wave).
- **Still asm.** `TrackSections::WalkTo` (143 instructions), `TrackSections::WalkToNext`
  (189), `TrackPathPoint::Between` (148), `TrafficCar::Update` (654), `TrafficCar::Start`
  (177) and `Traffic::Update` (198), not tried.
- **`Traffic::Update` (fifth pass)** matched as written, with the bikes'
  definition test written `d->m_10C <= gTrafficLaneSpeed` (the original keeps 1
  when the definition's value isn't above the global).
- **`TrafficCar::Start` (fifth pass), parked.** The original loads the frame's
  time first and walks the points' tables with the row's byte offset added
  to the point's; GCC loads the time late and folds the offsets otherwise
  (63 off; the tables as `[k][11]` arrays came out worse).

## The functions

| Function | State | Notes |
|---|---|---|
| `TrackSections::SectionAt` | matches | a section by index |
| `TrackSections::WalkTo` | asm | 143 instructions |
| `TrackSections::WalkToNext` | matches | the nearest point in the sections ahead or behind (group D28c: `r` and `ends` declared after the first call) |
| `TrackSections::FindPointBehind` | matches | a point found along the sections |
| `TrackPathPoint::Between` | matches | the planes through two sections (wave 5) |
| `TrafficCar::Reset` | matches | an object reset (group 4, wave 4n: the identity row by row) |
| `TrafficCar::Update` | matches | an object each frame: its run timed, flags, speed, place and matrix (group D49: `m.t` pinned to `$s2`, the first sine negated in place, the second rotation's sine and cosine locals of their own) |
| `TrafficCar::Spawn` | matches | an object placed from its kind's tables |
| `TrafficCar::Start` | matches | an object's run timed (group 4v: the time read as a struct's field) |
| `TrafficCar::Hide` | matches | an object's four entries' flags cleared |
| `TrafficCar::Brake` | matches | an object's values and the time |
| `Traffic::Reset` | matches | a group set up |
| `Traffic::Update` | matches | a group each frame |
| `Traffic::Spawn` | matches | a group's objects spawned |

## Group B, more $fp functions

- `TrackSections::WalkToNext` (the nearest point searched in the sections linked ahead
  or behind) is parked at 171 off with the original's stack slots and
  calls. The candidates' table is cleared in an inline helper (as #289's
  rule says for the recomputed address), but our first walker still shares
  the table's address; the step's sign and the found flag (the original
  keeps it on the stack) differ after.

## Group 3

- **`TrackSections::WalkTo`** (a walk of `step` points from point `*pt` of section
  `*sec` through `TrackSection::Walk`, into the sections ahead or behind through
  `TrackSections::WalkToNext` when it runs off an end; 0 and the largest distance when
  it ends nowhere) matches. Its step is an `s8` (read with `lb` from the
  stack); the point read after the section lookup is kept in the variable
  that then takes `TrackSection::Walk`'s result (`int k = *pt; if (e) { k =
  f(e, k, ...);`); the section behind is read once through a local
  (`short *n = e->m_58.m_04; cs = *n; if (n)`), before its test.

## Fifth wave, group 4

- **`TrackPathPoint::Between`** (whether a point lies between two sections: in
  front of the first and behind the second, then inside the planes through
  their front and back points, upright along them) matches. Its argument is
  a `Vec48` by value (`a0` to `a2` stored to the argument slots). Some
  points about the C:
  - The temporaries (the difference, the cross product and the two upright
    vectors) are in a block of their own, so the planes reuse their stack
    slots, as in the original.
  - Copies go through an inline that reads all three words first (a struct
    assignment copies through `$t0` to `$t2`).
  - The upright vectors are set by an inline that returns its pointer. As
    the call's argument, that gives the original's `$v0` base for `vy`.
  - The tests are nested, so the result stays in `$s5`. With early returns
    GCC returned a constant 0.
  - `VecShlTo` is declared `void`, which puts the copy after it in
    `$v0`, `$v1`.
  - `gTrackAroundGuard1` and `gTrackAroundGuard2` are two local statics' guards (their
    constructors are empty, so only the guards are set). The statics
    themselves, `gTrackAroundNormal1` and `gTrackAroundNormal2`, are the planes' normals.
    They are declared as small `int`s so that each address is one `la`.
    Split, the second guard's `bnez` delay slot took the `lui`.
    `-mno-split-addresses` does that too, but it breaks `TrafficCar::Spawn`
    and worsens `TrafficCar::Start` and `Traffic::Spawn`.

## Seventh wave, group 4

- **`TrafficCar::Update`** (an object each frame) written and parked, 530 off
  with only 11 instructions out of place. It steps the object's run along
  its kind's points to the frame's time, sets its flags' visibility and
  colour (by the kind of the track point it is on), eases its speed toward
  its point's, places it on the track (with a second point ahead, eased
  toward, while it turns) and builds its matrix from the direction, tilted
  by the turn with two rotations. What brought it close:
  - The callees' real types first. `Track::Seek`'s fifth argument is a
    direction vector (the parked `TrafficCar::Start` passes a `MATRIX`); the
    vectors are 16 bytes (`Vec4_48`: the frame is 0xF0 only with the pad);
    `Flag48`'s word at 0x34 is a `MATRIX *` (its translation at 0x14) and
    0x48 its colour; the object's 0xAC a pointer to a track point.
  - **A test of a known 1.** The points loop tests a register just set to
    1 (`addiu $v1, 1` in a `bne`'s delay slot, then `beqz $v1`). That's an
    inline returning 1 on both paths
    (`if (o->m_78 == 3) { o->m_04++; return 1; } return 1;`) and the loop
    breaking when it returns 0. A `return 1` after the `if` folds away.
  - **Switch cases in the original's order.** The jump table's targets
    come in the order the cases are written, so the case for 8 goes
    before the cases for 2 to 4. The colour's `switch` likewise has 7
    before 6.
  - **A wrap loop's length copied.** The distance to each bike is wrapped
    to +-half the track by two loops. Written as two inlines (one `while`
    each, the half passed in), the loops take the copies of the length
    the original has. One copy is still missing.
  - **The rotations as inlines.** A Y and a Z rotation build a `MATRIX`
    (one row's 0x1000 stored through the pointer), and an inline applies
    it: `MatMul`, `VecRotateGte` on the rotation's translation,
    `VecAdd`, then a struct copy. With the matrix's address in a
    pointer for the second call (the permuter's find), `$fp` is used, and
    the object lands in `$s6` as in the original.
  - Smaller points: `(u32)` on the point kind's `& 7` gives the `lb`; the
    m_38 read in the bikes loop comes from the object each time (the loop
    pass hoists it); `pos = o->m_38; pos += ...` makes the call read
    `m_38` again.

## Seventh wave, group 4, second pass

`TrafficCar::Update` went from 530 off to 90. Only registers are left, in the
rotations at the end. What helped:
- **The wrap loops written out, reading the length each time.** Both
  loops read `tr->m_2C` themselves (`while (half < dd) dd -= tr->m_2C;`)
  rather than taking it from a local or an inline's parameter. That gives
  the two copies of the length the original has. Most of the function's
  registers fell into place with it (491 off to 129).
- **The points loop's time as a conditional expression.**
  `o->m_48 = t != -1 ? now + t : t;` makes the original's reload of the
  kind and the table row after the store. The `if` that adds `now` to `t`
  kept them in registers.
- **A table's address in a local set before the test.** `tab =
  &gTrafficLaneSpeed;` before `if (o->m_78 == 0)` loads the address first, as
  the original does.
- The sine's index written into both reads, and in the rotations the
  sine read before the cosine for the second matrix (the permuter's
  finds).

## Seventh wave, group 4, third pass

`Traffic::Spawn` (a group's objects spawned) went from 57 off to 9. Only
two pointers in swapped saved registers and one add's operand order are
left. What helped:
- **The span through a block-local.** The original keeps the span and
  the result in temporaries, not the saved register it had. The span is
  `{ int d = tab[k] - 1; span = g->m_38 - d; }`, a variable of its own,
  not the result reused. That put the group back in `$s3` and the
  result in `$s2` (78 off to 20 with the steps below).
- **The kinds read by index.** `(*(int (*)[][4])&gTrafficPatternScripts)[k][i]` in
  the loop, rather than a pointer stepped by hand. The loop pass then
  builds its own pointer after the count's test, as the original does
  (71 to 40).
- **Two tables' addresses in locals.** The permuter found that the
  delays' table should be in a local set before the loop, and the
  offsets' table in a local set in the loop after the object's store
  (40 to 20).

## Group 4, wave 4

`Traffic::Spawn` (a group's objects spawned) matches. The last 9 off:
- **The delays' table indexed as an array** (`delay[kk]`, not by bytes):
  the add's operands come in the original's order (9 off to 8).
- **The kind's section read three times, no local.** The call's fourth
  argument, the delays' index and the offsets' index each read the kinds'
  table themselves (`KIND48(k, i)`, the row's and column's byte offsets
  added together before the table's address, as chunk_48 indexes its
  tables). CSE merges the three reads into one load, but the loop pass
  meets them in another order than with a local, and the kinds' and the
  buffer's pointers come out in the original's saved registers. A permuter
  run found the idea (the expression written in place of `kk` in the call);
  the byte form came from a sweep of the ways to write it.

`TrafficCar::Start` (63 off) in the same wave: the points' loop written
with the next point read after the difference and stored before the time
(`int nx = NEXT(j); t[i] = d * 1000 / span; i = j; j = nx;`, the tables by
bytes, `(j << 2) + row`) comes closer in shape (45 aligned differences to
37) but is three instructions short, so it isn't kept. The tables as
`const` 2-D arrays give the original's load before the store but fold the
row into the index. The frame's time (`gTimerGameTime`) is loaded after the
stores even when read through a `volatile` pointer: the RTL has it first,
so the scheduler or register allocation moves it, not the source.

## Group 4, wave 4g

- `TrafficCar::Reset` from 25 to 16 off: the `m_34` store before `IdentMat48`
  (`tools/sweep.py swap`). The rest is local alloc in its one block: the
  original has 0xCDCDCDCD in `$v1` and 0x1000 in `$a1` (then memset's
  0xCD), ours 0xCDCDCDCD in `$a2` and 0x1000 in `$v1`.

## Group 4, wave 4g, second batch

- `TrafficCar::Update` from 90 to 77 off. `tools/regprio.py` showed the racers
  loop's `i` as one long value (9 references over 43 insns) because the
  run's reset also read its next point into `i`; the original has that
  read in `$a1` and the loop's counter after the loop's pointers. The
  read in a block-local `nx` gave both the original's registers. Left:
  the rotations at the end (the original keeps `&m.t` and `&o->m_14.t`
  in saved registers and uses nine of them; writing `&m` at both calls
  in place of `pm` makes it 4 instructions short).
- `TrafficCar::Start` from 63 to 49 off: the tables' offsets as the point's
  `i << 2` plus the row's `(k * 11) << 2` (the original's addu order),
  and the times addressed in bytes from `t` (`*(int *)((u8 *)t + (i <<
  2))`; the original adds `t` first). Left: the frame's time loaded first
  in the original, and its loop copies of `t` and the next table's
  address. A `for` loop or a third variable for the walk came out worse.

## Group 4, wave 4n

- `TrafficCar::Reset` matches (from 16 off). The identity set row by row
  (`m[0][0] = 0x1000; m[0][1] = m[0][2] = t[0] = 0; m[1][1] = 0x1000;
  ...`) where the inline had the three `0x1000`s first: the 0x1000 then
  has its references spread over the stores, which lowers its local-alloc
  priority below 0xCDCDCDCD's, and 0xCDCDCDCD gets the original's `$v1`,
  the 0x1000 `$a1` (memset's 0xCD after it). With that, the `m_34` store
  goes back after the matrix, the original's place (wave 4g had moved it
  before for 25 to 16).
- `TrafficCar::Start` (49 off): the frame's time read anywhere among the
  first statements compiles the same (its load still after the stack
  arguments'); a greedy sweep found only a swap of the first two stores
  (47 off, no better aligned). Not kept.

## Group 4, wave 4o

- `TrafficCar::Update` from 77 off (643 instructions for 642, 27 aligned) to
  29 (642, 26 aligned). The rotations' `&r` goes through a local, `MATRIX
  *pr = &r;`, passed to both `MulRot48`s with `&m` (the turns `RotY48(&r,
  ...)`, `RotZ48(&r, ...)` still take `&r`). The original then gets `&m`
  computed again at each call (`addiu $a2, $sp, 0xA0`), as it does, and
  the right count. The old `pm = &m` kept `&m` in a saved register. Left:
  the original keeps `m.t` in `$s2` (made after the first
  `VecRotateGte`) and computes `r.t` at each use; ours keeps `r.t`
  (`pr`'s +0x14) and computes `m.t` again. CSE keeps a pointer local's
  offset in a register but folds a stack address's. These didn't move
  it: `long *mt = m->t` in `MulRot48`, a `Vec48 *` for the second call's
  argument, an inline for the two vector calls, the inline's own `MATRIX
  m`, `pr` in the turns too, all sixteen mixes of `&r`/`pr` and `&m`/`pm`
  in the two calls, and the calls written out without the inline (651
  instructions).

## Group 4, wave 4o, third batch (tries, nothing kept)

- `TrafficCar::Update` (26 aligned): `m.t` through a pointer local set after
  the first `VecRotateGte`, as the original's `$s2` (`long *mt = m.t;`),
  only goes through without `MulRot48`. Both versions tried compile to
  651 instructions (200 aligned) with an 8-byte larger frame, and the
  object moves to `$fp`: the calls written out, or `MulRot48` split so
  the caller sets `mt`, with `&o->m_14` in a local or not. The
  translation part through a small inline taking `mt` gives the same.
  The product's inline keeps something that matters to the whole
  function's allocation.

## Group 4, wave 4p

- `TrackSections::WalkToNext` from 33 aligned (186 instructions for 189) to 24 (189).
  The step is an `int` local, not an `s8`: `TrackSections::WalkTo` takes an `s8`,
  and the original narrows the step at the call (`lui $v1, 0xFF00` or
  `0x0100` in the switch's arms, `sra $v0, $v1, 24` before the store). An
  `s8` local is known to be extended and is passed as it is. Left: the
  candidates' first walker still shares the init loop's base (`$t1`)
  where the original computes `sp + 0x28` again, and the original loads
  `x` (`lw $t2, 0x138($sp)`) and a -1 before the init loop that nothing
  reads. The init loop written out at the call site is worse (53
  aligned); the dowhile and swap sweeps find nothing.

## Group 4, wave 4q

- `TrackSections::WalkToNext` (24 aligned): the two loads before the init loop
  (`x` into `$t2`, a -1 into `$v1`) aren't the clear's unused parameters
  (`Clear48(c, x, -1)` with neither read: 24), a volatile read of `x`
  (35), a copy of `x` passed to the call (24), nor `-fmove-all-movables`
  (18 aligned but 172 off). `int step = -1;` at its declaration is 91
  off for 120 but 25 aligned.
- `TrafficCar::Update` (26 aligned): the original computes `r.t` at each use
  and sets `m.t`'s register after the first product's
  `VecRotateGte(r.t, m.t)` (that call takes both fresh). `m.t` passed to
  the inline (24 aligned, 36 off), the translation calls through an
  inline of their own or locals for `m->t` and `o->t` in the inline (27
  aligned), and the product written out at its two uses (200) don't
  reach it.

## Group 4u (tries, nothing kept)

- `-fmove-all-movables` on the whole chunk changes no matched function
  (the objects compared function by function), and takes
  `TrackSections::WalkToNext` from 24 to 18 aligned (172 off by position, the two
  dead loads still missing); `TrafficCar::Update` and `TrafficCar::Start` don't
  move. With the flag, `Clear48(c, x, -1)` with its unused parameters (or
  read as the -1s), `x` and -1 copied into block locals, and `step = -1;`
  set before the init loop leave it at 18: the original's dead `lw $t2,
  0x138($sp)` and `addiu $v1, $zero, -1` look like a loop's hoisted
  invariants (the walk passes `x` and tests `!= -1`), but every loop's
  preheader in ours is after the switch. Not kept, as it's worse by
  position.
- `TrafficCar::Start` (22 aligned), a lead from chunk_49's `Traffic::IsClear`:
  the original's walk has three copies in its preheader (`addu $t5, $t3`
  for `t`, `addu $t6, $a1` for `&gTrafficScriptNext`, `$t2` for the row's
  offset) and the next index loaded into `$v1` and copied to `$t0` at the
  loop's top. The times' store through a block-local `int *u =
  o->m_4C;` (not `t`) gives all of the preheader's copies (15 aligned,
  but one instruction long: 141 off by position). With the index's copy
  as well (`int jj = j;` at the loop's top, the next index read from
  `jj` into `j`, then `i = jj;`), the loop's top and body are the
  original's but for registers (the next index in `$v0`, `i` in `$a3`,
  the original's `$v1` and `$a0`) and the times' store isn't in the
  branch's delay slot (22 aligned, 131 by position). Not kept. The head
  (the frame's time loaded first, before the stack arguments) is as
  before.
- `TrafficCar::Update` (26 aligned): `MulRot48` split into two one-call-pair
  inlines with `m.t` set between them (#639's `Mul41`/`Add41` shape:
  `Mul48(&o->m_14, &r, &m); mt = m.t; Add48(mt, &o->m_14);`, `mt` set
  once or before each, `&r` or `pr`, the copy in the second inline or
  after it) is 172-178 aligned: the frame and every register after the
  first product move. Not the way.

## Group 4v

- **`TrafficCar::Start` matches** (22 aligned before). Three changes:
  - the walk is an `if (j != i) { do { ... } while (j != jj); }` with
    `jj = j;` at the top (the original's copy `addu $t0, $v1` there), the
    next index read before the time's store and `i = jj;` after it: the
    store then follows the load and the delay slot filler takes it, and
    the test compares the next index with `jj`, which keeps `j` and `jj`
    apart (in a `while (j != i)` they coalesce);
  - `int *u = o->m_4C;` declared between the two `gTrafficScriptDist` reads and
    the `gTrafficScriptNext` read, so the preheader's copies come out in the
    original's order (`t2`, `t4`, `t5`, `t6`: loop.c moves the movables in
    the order of their first use);
  - the frame's time read as a struct's field (`gTimerGameTimeBox.m_00`, an
    `__asm__` alias declared beside the `int`), and `o->m_78` stored
    before `o->m_7C`. A plain `int` load can't alias the object's
    `MEM_IN_STRUCT_P` stores as far as GCC 2.91's alias rules go, so
    sched1 sinks it to the end of the block, after the stack arguments'
    loads; as a field it may alias them, stays above them, and lands
    after the table's address as the original's. No position of the
    plain read in the source changed that (14 off).
- `TrackSections::WalkToNext` (24 aligned; the lead from `-fmove-all-movables`):
  not applied. With the flag it's 188 instructions for 189, and so is
  `-fno-rerun-loop-opt` alone (24 aligned); the 172 by position is the
  missing instruction shifting the rest. A `do { } while (0)` around the
  init loop and the walk (to have the walk's invariants hoisted again,
  before the init loop, where the original's dead `lw $t2, 0x138($sp)`
  and `addiu $v1, $zero, -1` are) hoists the switch's constant 1 too
  (25 aligned, 129 by position). `-fno-gcse` and `-fno-strength-reduce`
  are worse (37 and 63 aligned).

## Group 4z (greedy sweeps, aligned ranking)

- `TrackSections::WalkToNext` (24 aligned) and `TrafficCar::Update` (26): nothing better.

## Group 3ai: -fmove-all-movables

A flag re-sweep: with `-fmove-all-movables` (most of chunks 15 to 56 have
it) `TrackSections::WalkToNext` goes from 24 to 18 aligned and `TrafficCar::Update` stays at
26; compiled with it, every matched function's words stay the same (and
`make` still matches), so the chunk now builds with it. `TrackSections::WalkToNext`'s
init loop written in the function rather than through `Clear48` is worse
(47 aligned).

## Group D5

- `TrafficCar::Update` (26 aligned, unchanged): a 60-minute `-j4` permuter run
  (base score 720, best 680): `RotZ48`'s sine passed straight from the
  table (`RotZ48(&r, rcossin_tbl[a & 0xFFF][0], cs)`), 34 aligned by
  `tools/try_func.py`.

## Group D2b

- `TrackSections::WalkToNext` from 18 to 17 aligned (172 to 41 by position: the
  original's length now). The walkers' three pointers set right after
  `Clear48(c)`, before the switch on `dir`. Walking by an index instead
  (`c[w].sec = cs; ... w++`) has strength reduction set the three walkers
  after the switch, at the loop's start, as the original does, and leaves
  only the two dead loads before the init loop (`lw $t2, 0x138($sp)` and
  `addiu $v1, $zero, -1`) and the `$t1`/`$t2` reload registers they push
  along (20 aligned, two instructions short). Those dead loads look like
  movables hoisted out of the walk loop whose pseudos got no register: x
  for the call and a -1. `gccdump.loop` shows ours hoists only the 1 and
  the two stack addresses out of the walk. A `do { } while (0)` around the
  init loop and the walk, copies of x in the loop or at the top, and
  `best`/`min` set at the top don't bring them back.

## Group D5c

- `TrafficCar::Update` (26 aligned, unchanged). In the two rotations the
  original computes `r.t` (`sp+0x94`) at each use, and `m.t` (`sp+0xB4`)
  bare for the first `VecRotateGte`. It only keeps `m.t` in `$s2` from the
  first `VecAdd` on. By "Stack addresses kept or recomputed" that is
  `VecRotateGte` called inside an inline function and `VecAdd` called from
  the caller, whose argument pseudo CSE then reuses for the second round.
  Written that way (`MulRot48` doing only `MatMul` and `VecRotateGte`, with
  the `VecAdd` and the matrix copy after each call), the build is 7 to 11
  instructions longer and spills: 172 and 178 aligned, with `pr` and with
  `&r`. These were also worse: `m.t` through a local in the inline, `m.t`
  as a fifth parameter given a caller-level pointer, and `&m` through a
  pointer local (181, 201).

## Group D11b (tries, nothing kept)

`TrackSections::WalkToNext` (17 aligned). `Clear48` in a `do { } while (0)` (alone
or in two), `x` copied into a local at the top, `step = -1` at its
declaration: 17, 17, 17, 18 (168 by position). The `do` around
`Clear48` and the three walkers' pointers: 27. `const` on each parameter:
17-19. Where the dead `lw 0x138($sp)` and `-1` sit (right after the
first call, before the init loop) is a loop preheader only if a loop
starts there and contains the walk; no natural loop around both was
found.

## Group D13

`TrafficCar::Update` (26 aligned, unchanged). Read off the dumps, an address
argument stays a fresh `addiu` when the call is given a frame address
directly (an inline's parameter given `&m` takes it as a constant
equivalence, so `m->t` is `sp + 0xB4` again at each use), and is kept in
a saved register when it's computed from a pointer variable (`pr->t`,
CSE then reuses that pseudo). The original's `r.t` is fresh at each
`VecRotateGte` and its `m.t` fresh at the first one, then kept from the
first `VecAdd` on: so `r.t` from `&r` directly and the first `VecAdd`'s
`m.t` from a pointer. Tried: the rotations written out (no `MulRot48`)
with `r.t` from `r` or `pr` and each `m.t` from `m` or a `MATRIX *pm =
&m` (8 variants): 200 aligned, one more saved register and an 8-byte
larger frame. `MulRot48` and the rotations' setup given `&r` or `pr` in
each of the four places (16): 26 at best, with the first product's `pr`
needed.

## Group D20

`TrafficCar::Update` (26 aligned, unchanged). Its differences are which saved
register holds which address (`&r`, `&rcossin_tbl[0][1]`, 0x1000,
`m.t`, `o->m_14.t`). Pinning `pr` to `$s3`, or `m.t` and `o->t` to `$s2`
and `$s4` inside `MulRot48`: 153 to 167 aligned, 7 to 11 instructions
longer. Pins on saved registers change the allocation wholesale.

## Group D23b

`TrafficCar::Update` stays at 26 aligned. The rotations' addresses: the
original keeps `&r` (`$s3`) and `&m.t` (`$s2`, from the first `VecAdd`
on) and builds `r.t` and `&m` at each call; ours keeps `&r` and `r.t`
(the inline's `r->t` off `pr` is one pseudo for both products) and
builds `m.t`. Tried:

- `&r` passed bare (no `pr`): `r.t` is then built at each call and `&r`
  still kept, as the original's, but nothing holds `m.t` and the
  function is one saved register short (149).
- `m.t` kept from the first `VecAdd` on: only with that `VecAdd`
  written in the caller (`VecAdd((Vector3 *)m.t, ...)` after an inline
  of `MatMul` and `VecRotateGte`); `&m` is then kept as well, for the
  second `MatMul` (172-178, with the copy of `m` as an inline or
  written out, either product or both split).
- A grid of the inline's arguments: `r->t` or a separate `Vector3 *`
  argument, `m->t` or one (for the rotation and the sum apart), `pr` or
  `&r`, `&m` or a pointer local: 26, 149 or 172-200; a pointer local
  for `m.t` inside the inline (folded away, 26).

## Group D24b (tries, nothing kept)

`TrackSections::WalkToNext` (17 aligned). The two dead loads written as pinned
locals before the init loop (`register int xd asm("$10") = x;` and a -1
in `$3`, each kept by an empty `asm` reading it; a probe only) give the
loads in the original's place, but the init loop keeps sharing its base
with the walk (`$t1`, then `$s3`), and with the walk by index the
walkers come out as a giv from 0 (26, 23). `do { } while (0)` around
`Clear48` and the walk (with this chunk's `-fmove-all-movables`) hoists
the walk's 1 into `$fp`, not `x` and -1 (25, 28). `Cand48` given an
inline constructor (the array's init as g++'s own loop): it counts
down and runs before the first call (34, 38).

## Group D23c

`TrafficCar::Update` stays at 26 aligned. Tried: the two products written out
in the caller with a `Vector3 *mt = (Vector3 *)m.t;` set after the first
rotation (as the original's `$s2` from the first `VecAdd` on), with and
without `OPAQUE(mt)` (chunk_48 doesn't include `match.h`; added for the
test), and before the rotation: 649-655 built, 168-202 aligned. A
second inline taking the rotation's and the sum's vectors as arguments,
`mt` passed in: 181. Each holds `mt` in a saved register of its own on
top of the others (the frame grows), so the swap needs `r.t`'s register
given up in the same change, which no shape so far does.

## Group D23d

`TrafficCar::Update` stays at 26 aligned. `tools/regprio.py --local` shows
the rotations' pointers are locals of one block that cross calls (block
102, not global alloc). Ours, highest priority first:

| Value | Register |
|---|---|
| `pr` | `$s1` |
| the table | `$s0` |
| `&o->m_14.t` | `$s2` |
| `r.t` | `$s3` |
| `0x1000` | `$s4` |
| the table + 2 | `$s5` |

The original's order is table `$s0`, table + 2 `$s1`, `m.t` `$s2`, `r`
`$s3`, `&o->m_14.t` `$s4`, `0x1000` `$s5`. Its second rotation's cosine
address also ties to the dying table + 2 (`addu $s1, $v0, $s1`), where
ours ties the sine's to the table.

Tried:
- Swapping the sine and cosine reads in either rotation: 27-38.
- A `MulRot48b(o, r, m, rt)` taking `r.t` from the frame as its own
  argument, with or without an `mt` set before or after the first
  `VecRotateGte`, with `pr` or `&r`: 649 built, 181 aligned. The object
  moves to `$s7`.
- The pair written out with the frame's `r.t` and an `mt` set after
  the first call: 651 built, 204-212 aligned.

Any change to `MulRot48`'s parameters or body moves the global
allocation.

## Group D28

`TrackSections::WalkToNext` (17 aligned), read again, not changed: the original's
`lw $t2, 0x138($sp)` before the init loop is dead, `$t2` being loaded
again from 0x134 before its first use (0x800717B0's `beq $t2, $t1`), and
so is the -1 in `$v1`. So they are the sets of two movables hoisted out
of the walk whose uses went, presumably left by reload (a pseudo
with no register whose uses become the stack slot it's equivalent to);
the next try is the register pressure in the walk, not the shape.
`TrafficCar::Update` not tried.


## Group D28b

`TrackSections::WalkToNext` from 17 aligned (41 by position) to 1 (3), still parked:
- The walk by an index again (`c[w].sec`, `c[w].pt`, `&c[w].dist`,
  `w++`), with `w = 0;` just before the `for` rather than before the
  switch: loop.c then knows the biv starts at 0 and sets the three givs
  to `sp + 0x28`, `+ 0x2C`, `+ 0x30` afresh after the switch, in the
  entry test's delay slot, as the original (with `w = 0` before the
  switch it computed `0 + base`, and the pointers set before the switch
  share the init loop's base in `$t1`). The `for` or an `if (k) { do
  ... while ((k = k->m_00)); }` are the same.
- The two dead loads before the init loop: `KEEP_LIVE(x);` before
  `Clear48(c)` gives `lw $t2, 0x138($sp)` (the asm operand's reload, in
  the original's register; 23 aligned with the old walkers, 2 with the
  index). A -1 kept live the same way loads into `$t1`; pinned to `$3`
  (`register int m asm("$3") = -1; KEEP_LIVE(m);`) it is the original's
  `addiu $v1, $zero, -1`. A workaround, commented as one: no source
  form found makes them (copies of `x` or of -1 in locals at the top
  are propagated away; `best = -1` at its declaration spills `best`;
  a `do { } while (0)` around the init loop and the walk changes
  nothing; register pressure in the walk wasn't found to matter).
- Left: the prologue's `addiu $t1, $zero, 1` (r's constant, stored to
  its stack slot) comes before `sw $fp`, the original's after `addu
  $fp, $a0`. sched2's ready lists are the same with or without the
  KEEP_LIVEs (a tie the rank function breaks by the insns' relation to
  the last scheduled one); it was there in every earlier version too.
  `r` set later, `ends` declared first, or `r` set only on success: 2
  to 52 aligned. `tools/sweep.py swap` and `dowhile` on this base: none
  better.

## Group D28c

`TrackSections::WalkToNext` matches (1 aligned before) with `r` and `ends` declared
after the first call (`TrackSection *e = TrackSections::SectionAt(l, *sec); int r
= 1; int ends = 0;`). The prologue tie was sched2's luid rule: `t1 = 1`
and `$fp = $a0` both ready, priority 1, and the later of the two in the
stream goes later. That stream is sched1's output, where `r = 1` was at
the block's top: `r` is set twice, so sched1 doesn't raise it (only
pseudos set once are raised when ready), and declared first it has the
lowest luid of the block, so it is picked last and placed first, above
`l`'s copy (raised). Both `r` and `ends` cross later calls, so sched.c
gives their sets no anti-dependence on the call before them (it only
adds one for a pseudo that crosses no call): declared after it, they
still go above the call in sched1 (stored to their slots before the
`jal`, as the original), but with the highest luids they are placed
after the copy, and sched2 then puts `r`'s 1 after the `addu`. Declared
in the other order (`ends` first) the two stores swap (6 aligned).

`TrafficCar::Update` (26 aligned) not tried this pass: its differences are
the block-local saved registers' priorities (group D23d), which the
luid finding above doesn't reach.

## Group D38

`TrafficCar::Update` (26 aligned) read again, not tried this pass.

## Group D42 (tries, nothing kept)

`TrafficCar::Update` stays at 26 aligned. The original's rotations read again:
`b` is in `$s2` until the first table index (`andi $v0, $s2, 0xFFF`),
and `m.t`'s `addiu $s2, $sp, 0xB4` comes right after the first
`VecRotateGte` (whose two arguments are computed fresh), so `m.t` takes
the register `b` gives up. Pins, tried for that:
- The products written out with `register long *mt asm("$18")` set
  after the first `VecRotateGte` and used for both `VecAdd`s and the
  second rotation, `r.t` from the frame or through `pr`: 651 built, 187
  aligned. The frame grows by 8 (a stack temporary at 0xC4) and the
  object moves to `$fp`, as with the unpinned local (200).
- The pin inside `MulRot48`, a block around its `VecAdd` (`register long
  *mt asm("$18") = m->t;`): 649 built, 164. The same block with a plain
  local through `OPAQUE`: 644 built, 28.
Every shape that gives `m.t` a pseudo of its own so far grows the frame;
a pin doesn't change that.

## Group D46

`TrafficCar::Update` from 26 to 24 aligned (29 to 24 off), the original's shape in the rotations. Why `m.t` couldn't have a pseudo
without growing the frame: ours keeps `r.t` (`$sp + 0x94`) in a saved
register, as GCSE's expression for `pr->t` (the same `pr` in both
products); the original computes `r.t` fresh at both rotations. A
pseudo for `m.t` on top of that is one call-crossing block local too
many: `o` is then pushed to `$fp` and `a` to the stack (651 built). With
`&r` passed to each product instead of `pr` (each inline's `r` a pseudo
of its own, so `r->t` isn't common), `r.t` is fresh as the original's
(639 built, 149 aligned on its own). Then `m.t` from the first product
returned by its inline (`long *MulRot48a(...)`: `t = m->t;
OPAQUE(t);` after the rotation, `VecAdd(t, o->t)`, `return t;`) and
passed to a second inline for the second product (`MulRot48m(o, &r, &m,
mt)`) gives the original's shape: `addiu $s1, $sp, 0xB4` right after the
first `VecRotateGte`, used by both `VecAdd`s and the second rotation,
642 built, 2 runs out of place, the frame the original's. The block's
saved registers are then permuted (ours `m.t` `$s1`, `&r` `$s2`,
`&o->m_14.t` `$s3`, `0x1000` `$s4`, the table + 2 `$s5`, `b` `$s3`; the
original's `$s2`, `$s3`, `$s4`, `$s5`, `$s1`, `b` `$s2`): 35 aligned.
The second rotation's cosine read before its sine (`cs = ...[1]; sn =
...[0];`) puts `b`, `&r`, `&o->m_14.t` and `0x1000` in the original's
registers: 24 aligned, kept. Left: the table, its + 2 and `m.t` in
`$s1`/`$s2`/`$s0` for the original's `$s0`/`$s1`/`$s2`, and the
sines' and cosines' temporaries. Without the `OPAQUE` CSE folds `t`
back into the frame address (150); with `pr` kept, 28-179; the first
rotation's reads swapped too, 27; an `OPAQUE(mt)` at the call as well,
21 aligned but 643 built; `KEEP_LIVE(t)` after the copy, 28.

## Group D49

`TrafficCar::Update` matches (24 aligned to 0), in three steps:

- **`m.t` pinned to the original's `$s2`** (`register long *t asm("$18");`
  in `MulRot48a`, its `OPAQUE` dropped): 24 to 13. `tools/regprio.py
  --local` showed the rotations' block: `t` (6 refs over 31 insns) was
  its busiest call-crossing local and took `$s0` first, the table
  (`$s1`) and its + 2 (`$s2`) coming after it; the original's order
  is the table's. No source shape gives the table a higher priority
  (its reads wrapped in `do { } while (0)`s, to weight its references,
  25-41; `mt` declared at the function's top, the same 24). The pin
  also keeps the copy that CSE folded back into the frame address
  without the `OPAQUE`.
- **RotY48's sine stored, then negated in place** (`r->m[0][2] = sn; sn
  = -sn; r->m[2][2] = cs; r->m[0][0] = cs; r->m[2][0] = sn;`): the
  original's `negu $a3, $a3` after the first store. 13 aligned but no run
  out of place left; the 24 orders of the four stores as they were
  gave 6 at best, still with a `negu` into another register.
- **The second rotation's sine and cosine block locals of their own**
  (`int c2 = ...[1]; int s2 = ...[0];` in a block around `RotZ48`),
  not the first rotation's `cs` and `sn` assigned again: 13 to 0. The
  shared pseudos took each other's registers in both rotations (the
  cosines `$a3` for the original's `$t0` and `$v1`). The sine read first,
  or both passed to the call as they are, was 15-26.

