# The game's chunk_42: more of a bike's model (#43)

More functions on a bike's model (`Model42`, chunk_43's `Model43`: the
bike at 0x54, its speed at 0x278 and velocity at 0x27C):
- the eight vectors at 0x388 and the values at 0x3E8 and 0x3EC cleared
  (`MotoAi::ClearPoints`);
- the velocity at 0x27C copied from a vector, passed with the value at
  0x454 to `VecMulTo`, then `VecDivTo` (with 0x1000) and
  `VecAddTo` with the vector at 0x78, the result copied to 0x64, 1 at
  0x308; then the bike's byte at 0x187 set to -3, or 25 at 0x35E
  (`MotoAi::SetHitVelocity`);
- the motion's values reset: 0x1000 at 0x440, the vectors at 0x27C, 0x30C,
  0x318 and 0x164 and some thirty values cleared, 25 at 0x35E, -1 at 0x400,
  the small global `gAiPressureMax` cleared (`MotoAi::ResetMotion`, parked).

One file, `src/langimg/chunk_42.cpp`, 0x800653F4-0x800673CC.

6 functions, all matched.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gAiPressureMax`, `gAiSlowMaxSpeed`, `gAiFollowMargin` and `gAiSlowLineScale`.

## Notes

- **A callee's return type.** `MotoAi::SetHitVelocity` matched once
  `VecAddTo` was declared `void` (as `include/langimg/cobjet.h` has
  it): declared returning a pointer, GCC scheduled the copy after the call
  differently (4 off, the permuter's find).
- **Parked.** `MotoAi::ResetMotion`: registers only. The original computes the
  address of 0x318 into `$v0` after the stores through 0x27C, and 0x164's
  after storing -1, reusing `$v0`; GCC computes 0x318's into `$a1` at the
  start and keeps -1 in `$v1` (19 off). Taking the first two addresses
  into pointers first gave the same.
- **Still asm.** `MotoAi::Speeds` (344 instructions; it walks the models
  linked from this one like chunk_43's parked `MotoAi::PickLane`, with `$fp`
  and stack spills), `MotoAi::Steer` (662) and `MotoAi::Turn` (912), not
  tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `MotoAi::Speeds` | matched (group 3n) | each linked bike's target speed and speed |
| `MotoAi::Steer` | matched (group D44b) | the AI bikes steered along their lanes |
| `MotoAi::Turn` | matched (group 3ac) | the bikes' direction, velocity and matrix |
| `MotoAi::ClearPoints` | matches | eight vectors cleared |
| `MotoAi::SetHitVelocity` | matches | the velocity and position set |
| `MotoAi::ResetMotion` | matched (wave 4) | the motion reset |

## Third wave, group 3

- `MotoAi::ResetMotion`: copying `m` into a second pointer used for any range of
  statements, and `m++; m--;` after any statement, gives 16 at best. A
  sweep wrapping each statement in `do { } while (0)` found 7 with it
  around `m->m_400 = -1;`. That isn't applied yet.

## Wave 4 (group 3)

`MotoAi::ResetMotion` matches. With `do { } while (0)` around
`m->m_400 = -1;` it was 7 off: the 25 for `m_35E` still went to `$v1`
before the stores through 0x318's address (gccdump.lreg: its pseudo
gets the block's lowest local-alloc priority). The permuter found the
block boundary that fixes it: the store of 25 in both arms of an
`if (m) { } else { }`, which cross-jumping merges back into one store
but which ends the block before it (2 off). The rest came from 0x164's
address taken into a pointer right after the store of -1
(`v = &m->m_164;`, `VecZero42(v)` at the end), with no `do { }` left.
Neither a `do { } while (0)` around the 25 nor one around the 0x318
vector does it (9 to 19 off).


## Wave 5 (group 3e)

`MotoAi::Speeds` (344 instructions, never tried before) is written and
parked 36 off. Like chunk_43's `MotoAi::PickLane` it walks the bikes linked
from this one (`do { ... } while (KIND == 2 && own != m->m_54)`): each
bike's target speed from its two sections (chunk_41's `MotoAi::LineSpeed`,
with the leader's or the camera's limits by the flags at 0x494), then
its speed towards it, by the slope (`MotoAi::Slope`) or, when the bike
is the player's (`mask`), towards the leader.

- **The chunk takes `-fmove-all-movables`**: the original keeps 2 (the
  kind compared at the bottom) and three stack vectors' addresses in
  saved registers through the loop, and reloads -1, 0x400 and 1 through
  `$t0` where they're used (hoisted pseudos that got no register). No
  other function of the chunk changes with it (333 to 61 off).
- The three vectors at function level, with pointers to them set before
  the loop (`Vec42 *pa = &a, *pc = &c, *pb = &b;`), `own` read before
  them and the 2 a local (`int two = 2;`) set first: that gives the
  original's frame (0x80), saved registers and prologue order. Hoisted by
  the flag instead, the pointers came in the wrong order, and pointers
  set inside the loop aren't hoisted at all.
- `1 << m->m_54->m_44` into a local before the `&`: in the test GCC
  folds it into a shift of the mask and an `andi 1`.
- `VecDivTo` called through a `void` alias: the copy after it then
  loads into `$v0` first.
- Left (36): the original sets `s` to 0 twice when the flags have no 8,
  once in the `bnez`'s delay slot and again on the fall-through, and
  computes `f & 0x202` into `$v0`; here the second store is gone
  (reload's CSE knows `$s0` is 0) and the `andi` goes to `$v1`, which
  moves the block's scheduling. An `else s = 0;`, a separate `s1` for the
  block, `s2 = 0` first and `f & 0x202` in a local all gave the same.
  The permuter got to 10 by copying `f` into `s1` before the test, which
  changes what the function does.

## Wave 5 (group 3i)

`MotoAi::Steer` (until now asm) is written and parked: each AI bike of the
run from this one (the loop follows `m_1B4`'s links while the owner is of
kind 2 and isn't the first one) steered along its lane of the track. The
track (`g->m_3EC`) has 20-byte sections, each with its points (a position
and the room to each side at 0x12 and 0x13) and, by lane, 32-byte records
(the speed at 0x07, the target speed at 0x0E, bit 7 of 0x0F a stop). The
point ahead is stepped with a macro (`NEXT42`: past the section's end, back
to 0, or from a side section to where it joins the main one at 0x10), once,
three times in mode 2, and on to the next stop while stopping. What
mattered: the loop's invariants written as the original's spills (the
divisor `0x1388000` and five vectors' addresses in locals, as
`MotoAi::Speeds` does; `-fmove-all-movables` keeps them), and the three
drifts at 0x19C eased to 0 with a macro storing before its test.

Left (654 of 662 built, all calls in order, the frame right): the repeated
steps (mode 2's and the stop's search) are laid out differently, the
original recomputing each section's address, and the registers that
follow.

## Wave 6 (group 3j)

`MotoAi::Turn` (until now asm) is written and parked, 294 of 912 off
(913 built, the original's frame): each bike of the run from this one, its
direction (`m_2E4`) turned towards the track's (on the ground: the wheels'
floor in modes 1 and 2, else the floor's normal at `m_328`; in the air:
the pitch of its last move and a turn by its heading), its velocity from
its speed (with the slide at `m_308` eased off), and its matrix at
`m_2A4` rebuilt from the direction and the lean at `m_2A0`. The model's
struct gained the fields (the wheels' points at 0x234, the matrix, the
normal, the last eight velocities at `m_388`); `m_28C` is now `m_288.y`.

What mattered, all for the frame and the loop's hoisted addresses (the
original spills seven of them, 0xC4 to 0xE0):

- Every vector but the first three is block-local, and the blocks' slots
  are reused: the ground branch's seven, the slide's six (to 0xB0), the
  air branch's quaternion and vector at 0x40 and 0x48, and the two
  matrices at 0x50 and 0x70. Eight vectors in the slide's block gave a
  0x130 frame; six give 0x110.
- The air branch's pitch is an inline (`Pitch42`), whose frame is freed at
  the end of its statement, so the quaternion takes its slot; so is the
  unused half step before the matrix (`Half42`), so the matrices sit
  above the vector kept from before them.
- `up = {0, 0x1000, 0}` through an inline taking its address
  (`VecSet42`): the original stores the 0x1000 through the hoisted
  address (`sw $t1, 0x4($t4)`), the zeros off `$sp`.
- The pitch's table index as `(dot / 4096 >> 1) + 0x800` (`addiu 0xFFF;
  sra 13; addiu 0x800`); written `(dot / 4096 + 0x1000) >> 1` it isn't
  folded.

Each of these moved the count by hundreds: one hoisted address more or
less shuffles the spills and every saved register. Left: GCC shares the
arc cosine table's high half between the ground and air reads (the
original has its own `lui`/`addiu` in the air read, and the first two
reads' halves in one register); the dead clamp of `-m_2A0` to ±650 (the
original keeps two `slti` of it, here three instructions more); the order
of the lean's sine and cosine loads. The permuter (20 minutes) found
nothing.

For `MotoAi::Steer`, the "next point" step as an inline taking the
section's address (`Step42(&secs[s], &pt, &s)`) recomputes the section's
address at each step as the original does, the point counted in one
register (657 built), but more registers move (583 off against 577), so
it isn't kept. An inline returning the point (`pt = Step42(&secs[s], pt,
&s)`) gave 567 off and 658 built, with a copy of the point after each
step. Declaring the divisor after the pointers (its spill slot is after
theirs in the original) gave 572.

### Wave 8 (group 3l), third batch

The safe sweep kept: `MotoAi::Steer` (287 to 225 aligned: a `do` around
`p164 = &m->m_164`, a split, `VecAdd` returning `int`).

## Wave 9 (group 3m)

`MotoAi::Speeds`: `tools/sweep.py greedy` put a `do` around the flags'
reload after the first pair of section lookups (`f = m->m_494;`),
which took it from 5 to 2 aligned (36 to 34 by position). Two things are
left:
- the original's second `addu $s0, $zero, $zero` (`s1 = 0;`, after the `s
  = 0` in the delay slot of the `f & 8` test);
- the reload's place: the original loads it between the mult and its
  `mflo`, ours after the sum.

Tried: `s = 0` in an `else` of the `f & 8` test, and the reload before
the sum (with or without a `do`, or the product in a local first): 2-8
aligned.

## Wave 10 (group 3n)

`MotoAi::Speeds` matches. Two changes:
- **`s = 0` in the `else` of the `& 8` test** (`if (m->m_494 & 8) s = 0;
  else { s1 = 0; ... }`), not before it: reorg moves the else's `s = 0`
  into the test's delay slot and keeps the `s1 = 0` after it, the
  original's two `addu $s0, $zero, $zero`. With `s = 0` first, or the
  `if` written the other way round, there is only one.
- **The flags read from the bike in each test** (`if (m->m_494 & 0x202)`,
  ...), no local `f` reloaded after each pair of calls. GCSE's PRE then
  makes the reload, in the original's place (between the mult and its
  `mflo`), and the next test's `andi` stays after the join label, where
  reorg later threads the `!= two` branch past it. With `f` reloaded by
  hand, PRE copies `f & 0x202` itself into the fallthrough block, and the
  scheduler hoists it into $v1 above the sum.

## Wave 12 (group 3p)

`MotoAi::Turn`: 71 to 56 aligned (294 to 221 off), with the original's
length (912). The original's spill slots for the loop's hoisted addresses
(0xC4-0xE0) have `sp + 0x50` among them and no `sp + 0x84`; ours had the
opposite. Three inlines give that:
- The lean's matrix built by an inline taking its address (`RotZ42(&r,
  sn, cs)`, the stores in the same order): the original stores the
  0x1000 through the hoisted `&r` (`lw $a1, 0xD8($sp)`, `sh $t3,
  0x10($a1)`) and the zeros and the sine and cosine at fixed stack
  offsets. That is what an inline gives; `r.m[2][2] = 0x1000` written
  directly, or through a `MATRIX *pr = &r` local, doesn't.
- The pitch's up vector through `VecSet42(&e, 0, 0x1000, 0)` (the
  original's `sw $t4, 0x4($t3)` through the same hoisted `sp + 0x50`).
- The product and its translations as an inline (`MulT42(&m->m_2A4,
  &r, &out)`): `out.t`'s address is then built at each call (`addiu $a1,
  $sp, 0x84`), not hoisted and spilled.
Left: the arc cosine table's address has its high half in `$s4` (the
original keeps both halves in `$s2`, so its `addiu` can't fill the `nop`
it does here), and the hoisted `sp + 0x20` and `sp + 0x30` are set in
the other order before the loop.

## Wave 13 (group 3q)

`MotoAi::Turn`, why the arc cosine table's high half is shared: it is
GCSE's PRE (`-dG`: "PRE: end of bb 31, insn 2699, copying expression
125 to reg 720"). The `high` of `gAcosTable` is computed in the
`m_34C` block (insn 922, the block's two reads share its `lo_sum`) and
again in `Pitch42`'s read after the join (insn 1115). The high half is
needed on both paths out of `if (m->m_34C)`, so PRE puts one `high`
before the branch (the `lui` in the `beqz`'s delay slot) and deletes
both: `$s4` lives to `Pitch42`. The original has the same `lui` in that
delay slot, but `Pitch42`'s read keeps its own `lui $t1`/`addiu $t1`.
The original's two reads therefore aren't the same expression to PRE.
One reads the table under another name, or some path from the branch
skips `Pitch42`'s read. Not tried yet: a second symbol for the table at
the same address (a workaround), and `Pitch42`'s read under a condition
the original's code would allow.

## Wave 14 (group 3r)

`MotoAi::Turn` (56 aligned, unchanged). The `lui $s2` in the original's
`beqz` slot needn't be PRE's: reorg fills that slot from the `m_34C`
block's first insn (`$s2` is dead on the other path), so the original's
`high` can be the block's own. Tried:
- A second symbol for `Pitch42`'s table (`D_800B8884_p`, compiled only):
  `Pitch42`'s read keeps its own `lui`/`addiu` as the original, but the
  block's `high` is then set twice (`lui $s4` in the slot and `lui $s2`
  in the block) and the count stays 56. Not kept.
- `Pitch42`'s read as `(&gAcosTable[0x800])[i]`: a different `high`
  (its own `lui`, 45 aligned), but the 0x800 folds into the `%lo` where
  the original adds it before the shift (913 instructions). The block's
  reads in that form, or through a `short *` local, are worse (57-58).
No `if` around the read fits: the original has no branch between the
lean's sum and the table read. Also seen: the original keeps `&d` (`sp +
0x40`) in `$s0` for `Pitch42`'s two calls where GCC rebuilds it (the one
instruction short before the 0x1000 store).

## Group 3t

`MotoAi::Turn`: 56 to 51 aligned (914 instructions for the original's
912; before, two differences cancelled out to 912):
- `Pitch42`'s `&d` through a pointer local (`Vec42 *pd = &d;`) for both
  calls: the original keeps it in `$s0` (`addiu $s0, $sp, 0x40`) where
  ours rebuilt it at each call (56 to 54);
- the lean's average in a local stored twice, then copied to `r` (`v =
  (m->m_298 * 3 + r) >> 2; m->m_298 = v; m->m_374 = v; r = v;`), the
  original's `addu $s0, $v0` after the `sra` (54 to 51; `r = v` first,
  or a chained assignment, 54).
Left: the arc cosine table. GCC sets its `%hi` before the `m_34C` test
(in `$s4`, that branch's delay slot) and shares it with `Pitch42`'s
lookup after the join. The original's `%hi` goes in `$s2` (both halves,
for the block's two lookups), and it builds the table again in `$t1` for
`Pitch42`, so the next block's two tables use `$t2`/`$t3`. A second name
for the table (`extern short D_800B8884b[] asm("gAcosTable");`) in
`Pitch42` or in the block keeps a separate `%hi` but still hoists it
above the test (54). `-fno-gcse`: 383 aligned.

## Group 3y (greedy sweeps, aligned)

- `MotoAi::Steer`: 181 to 177 aligned with three swaps (`big` set after
  `own`, `frac` read after `lane`, `VecLength(pd)` after `secs =
  t->m_28`; the call only normalizes `pd`).
- `MotoAi::Turn`: 51 to 45 aligned. `VecShr` declared as what it
  is, returning its vector (`Vec42 *`, as chunk_11 has it; the other
  functions' calls ignore it and still match), and the cosine read before
  the sine at the turn by `m_2A0`.

## Group 3z

`MotoAi::Turn`: 45 to 34 aligned (915 instructions for 912).
- `Pitch42`'s lookup from the table's middle,
  `(&gAcosTable[0x800])[(d.x * e.x + d.y * e.y) / 4096 >> 1]`: a `%hi`
  of its own (`lui $t1`/`addiu $t1` at the lookup, as the original), no
  longer PRE'd with the `m_34C` block's and kept in `$s4` (45 to 34).
  The 0x800 then folds into the `%lo` where the original adds it to the
  index before the shift (one instruction short).
Left: the `m_34C` block's `%hi` is set after the `m_3FC` load (in the
`bnez`'s slot) where the original's is the block's first instruction
(the `beqz`'s slot), and the loop's first two hoisted addresses.
Not it: the table through a pointer local set at the block's start
(`short *tb = gAcosTable;`: the `%lo` comes with it, 37) or just before
the first lookup (47 with the old `Pitch42`, unchanged), a second name
for the table in either place (47).

## Group 3aa

`MotoAi::Turn`: 34 to 8 aligned (11 off, 912 instructions):
- `Pitch42`'s index computed into a local (`i = (... >> 1) + 0x800;
  return gAcosTable[i];`), the table read plainly: PRE no longer shares
  the table's `%hi` with the `m_34C` block, whose `lui $s2` is now that
  block's first insn (in the `beqz` slot) with its `addiu` after the
  clamp, and `Pitch42` builds the table in `$t1` after the 0x800 is
  added to the index, as the original (34 to 32, 916 instructions);
- the lean limit's test as one value (`int past = v > 0 ? v < l : l < v;
  if (past) v = l;`): written in the `if`, jump threading gave each arm
  of the `?:` its own branch and store; in a variable, both `slt`s go to
  one register and one branch, as the original (32 to 29, 912
  instructions);
- the slope read alone and scaled in place (`int v = ...m_06; v *= 8;
  v = (m->m_2A0 * 2 + v) / 3;`): the original's load order (`m_210`
  early) and the `lb` and `sll` in one register (29 to 8; `* 8` in the
  first statement, 11; the read then `(.. + v * 8) / 3`, 23).
Left: the loop's two hoisted addresses set in the other order in the
prologue, `VecMulToK`'s `sp + 0x20` before its `jal`, and four calls
that take stack addresses from the hoisted registers in the original
(`$s6`, `$fp`, `$s7`, the spill at 0xD8) where ours rebuilds them with
`addiu`. `Half42` written out with `c` as its temporary: 26.

## Group 3ab

`MotoAi::Turn`: 8 to 3 aligned (3 off, 912 instructions):
- `Half42` (the unused half step) written out in a block of its own,
  `{ Vec42 e; VecAddTo(&e, ...); VecDivToV(&d, &e, 2); }`:
  `e`'s address, used twice, is a pseudo the loop pass merges with the
  hoisted `sp + 0x50` (the spill at 0xD8, both uses now `lw $aN, 0xD8`),
  and with the block closed the rotation's `MATRIX r` takes `e`'s slot as
  the original (8 to 6; `Vec42 d, e;` in the outer block put `r` at 0x60
  and hoisted another address, 46);
- `Vec42 *pe = &e;` set just before the second `VecMulToK(&w, k, &b)`
  of the `m_308` block and passed to the next call: `e`'s register is set
  before the call, which fills the `jal`'s slot with it and builds `&b` in
  `$a2` first, as the original (6 to 5);
- `Vec42 *pb = &b;` declared at the top of the `m_35C` block and passed to
  its two calls that take `b`: its set comes before `&c`'s, so the hoisted
  `sp + 0x20` (`$s6`) is set before `sp + 0x30` (`$fp`) in the prologue
  (5 to 3).
Left: three calls (`VecDivTo(&b, &c, 0x400)`, `(&c, &d, 0x400)`,
`(&d, &e, 2)`) whose destination is used once and then read back at its
stack offsets: the original passes the hoisted register, ours rebuilds it
(loop.c puts a pseudo used once back into its use). A pointer local
passed to the call and to the copy keeps the register but reads the
copy's second and third words through it (one more off); a block-local
pointer used once, a pointer set before the `if` chain (a register of its
own, 57), the `dowhile` and `swap` sweeps: no change.

## Group 3ac

`MotoAi::Turn` matches (3 off to 0). The dumps: after CSE each of the
three destinations is a pseudo set to `sp + N` and used once, in the
move to `$a0`; loop.c's single-use substitution (not the movables) puts
`(plus at N)` back into that move, so it never joins the hoisted
register. A pointer local set before the call ahead of the one it is
passed to (`Vec42 *pb = &b;` before `VecMulTo(&c, ...)`, `pc` before
`VecSubTo(&b, ...)`, `pd` before `VecAddTo(&e, ...)`) has a
call between its set and its use, which may clobber the frame base
(`$1` in the RTL), so it is left alone, hoisted and merged with the other
uses' register. The same pointer set just before its own call is
substituted back (1 off). Not it: `pb->x` for the copy's first word only
(CSE folds it to `sp + 0x20`, still one use; 235 off), the pointers at the
loop body's top (`b` and `c`: 1 off; `d` there as well loses its shared
slot, 885).


## Group 3ad (#706 sweep)

`MotoAi::Steer` (177 aligned) hoists the same stack addresses as the
original (0x10, 0x30, 0x20, 0x60, 0x50, spilled), but the constant
0x1388000 takes the first spill slot (0x74) where the original's takes
the last (0x84), so every spill slot is one off. No rebuilt address of
#706's kind and no GTE macro.

## Group D5d

`MotoAi::Steer` (177 aligned), `--fields`: `lw 0x0 16/17, sw 0x0 2/0,
sw 0x4 7/6, sw 0x8 7/6`. Two of the copies are written to the vector
itself in the original, not through its pointer variable. One is
`VecCopyL42(&a, ...)` for the first gate's position (the original stores
vx at 0x10($sp)). The other is `VecCopyL42(&d, ...)` for the point (the
original stores it at 0x40($sp)). With both, only `lw 0x0 16/17` is
left, but the count goes from 177 to 206 aligned, so they aren't kept.
The structural difference is still NEXT42 (see above). From the second
step on, the original computes `&secs[s]` from `s` each time (`sll`,
`addu`, `sll`, `addu secs`). The build keeps `s * 4` in a register of
its own and zeroes it with `s`. X1's `pt` as `u16` (157) adds five
`andi 0xFFFF`, and `big` as `s16` truncates 0x1388000 (the original
loads it with `lui`/`ori`), so neither is kept.

## Group D22

`MotoAi::Steer` (177 aligned, unchanged, not attempted past the opcode
diff). The original computes each `NEXT42`'s `&secs[s]` from `s` again
(`sll`, `addu`, `sll`, `addu`: `s * 20`), where GCC keeps `s * 4` in a
register of its own, zeroed with `s` (`addu $s3, $zero, $zero` beside `s =
0`), so the stop's search and mode 2's steps are laid out 35 and 44
instructions apart. That is the structure to fix before any pin.

## Group D41: `MotoAi::Steer` (150 to 96 aligned)

The structure the opcode diff showed, fixed in turn (661 of 662
instructions built, from 655):

- `NEXT42`'s steps through an inline taking the section, the index and the
  point by pointer (`Next42(secs, &s, &pt)`): with the macro, `s << 2` was
  one expression across all the steps and PRE kept it in a register of its
  own, inserting `addu $s4, $zero, $zero` where `s = 0` (the `-dG` dump:
  "PRE: end of bb N, copying expression"); through the inline each step's
  `&secs[*s]` is computed afresh from `s` (`sll`, `addu`, `sll`, `addu`) as
  the original's. `OPAQUE(s)` before each step was far worse (309).
- The stop search as `if (!stop) do { step; } while (!stop);`: the
  original tests before the loop and again at its bottom; the `while` was
  entered with a `j` to its bottom test. The loop's test and step read
  `t->m_lists` (the original copies the table into `$a2` before the loop:
  a hoisted load made a copy, "A copy of a value in each loop's
  preheader").
- r1's and r2's stop flags read once into locals before mode 2's tests
  (the original loads both `lbu 0xF` there and reuses them): 111 to 96.
- The last step (on `sn`, `pn`) written out on `&secs[s]`: through the
  inline on `sn` the section's address is `sn`'s (111 against 130).

Tried: the inline returning `pt` (114; only in the loop 100); `OPAQUE(sn)`
after `sn = s` (662 built but 104: the asm keeps `sn = s` out of the
branch's slot); `sn = s` after the section's address (103); the line
offsets read in other orders (107-119). Left: the last step's `s << 2`
shared with `sn`'s (one `addu $a3, $zero, $zero` more), `s * 20` and `sn *
20` in `$s2`/`$s5` the other way round, the original's copy of `pt` in
`$a0` in the search's delay slots, and `t`/`frac` in `$s5`/`$s7` for
`$s4`/`$s6`.

## Group D41b: `MotoAi::Steer` (96 to 64 aligned)

- The pointer locals' spill slots (0x70-0x88) go by pseudo number: the
  original has `big` (0x1388000) at 0x84, between `pf`'s and `pe`'s, so
  it is declared there (`Vector3 *pa = &a, ..., *pf = &f; int big = ...;
  Vector3 *pe = &e;`). That also gave `t` the original's `$s4` (96 to 76).
- `pd` and `frac` had each other's saved registers: the original copies
  the first gate into `d` with stores off `$sp` (`VecCopyL42(&d, ...)`,
  not through `pd`), which leaves `pd` three uses fewer, below `frac` in
  global alloc's order (76 to 64).

Left: mode 2's bound (`r2`'s `m_0E` and the result in `$a1`, `r1`'s in
`$v1`; with the sum written the other way round 62, but with the loads
in the other order), and D41's list (the last step's `s << 2`, `s * 20`
and `sn * 20` swapped, the copy of `pt` in the search's slots).

## Group D41c: `MotoAi::Steer` (64 to 45 aligned, 662 built)

- Mode 2's bound: in a local of its own under a nested `if` (the `&&`
  chain's last test then `m->m_10C >= lim`), worked on in place (`lim =
  r2->m_0E; int e1 = r1->m_0E; lim -= e1; lim <<= 11; lim *= frac; lim
  >>= 12; lim += e1 << 11;`), and the `* 3200` written as GCC splits it
  (`lim *= 25; lim <<= 7;`, then `lim >>= 12`): each step is then a copy
  of `lim`'s, which local alloc ties to the dying `r2`'s `$a1`, as the
  original's. With `lim *= 3200; lim >>= 12` (or `lim * 3200 >> 12`) 64
  to 50, the shift's result still in `$v0`; with `* 25`, `<< 7` the block
  matches (47 with the step below). In one expression (as before, or
  split at its operators but not in place) 62-73.
- The search's step from a copy of the point (`Next42c`: `int q = *pt;
  OPAQUE(q); *pt = q + 1;`): 662 built, the original's `addu $a0, $s3` /
  `addiu $s3, $a0, 1` (in the loop's body here, as PRE's `s << 2` takes
  the slots).
- `frac` declared (read) before `lane`, the original's load order (47 to
  45).

Tried: `OPAQUE(sn)` after `sn = s` (with or without the search's step:
56-72, and 663 built with it); `OPAQUE(s)` after the search, or in
`Next42c` before or after its wrap (chunk_05's `Track::Seek` fix,
matching_techniques.md "PRE across a wrap"): 195-201, every register
moves.
Left: the last step's `s << 2` (`-dG`: expression `(ashift s 2)` copied
from the search's step, inserted where `s = 0` and deleted at the last
step), which also swaps `s * 20` and `sn * 20`'s saved registers; and the
original's copy of `pa` (reloaded from its slot once, copied into `$t2`)
for the gates' copies.

## Group D44: `MotoAi::Steer` (45 to 8 aligned, 662 built)

- The last step's `s << 2` and the swapped `s * 20` / `sn * 20`: the
  `-dG` dump showed the last step's test computing `sn << 2`, not `s << 2`
  as written: after `sn = s;`, CSE made `sn` the head of the two's class
  (it lives past the block and its last use, in the height's second line,
  comes after `s`'s), so every later `s` read `sn`, and PRE shared that
  shift with the gate's `sn * 20`. With `sn = s; pn = pt;` moved into the
  block after `&secs[s]` is taken, the shift is gone (52 aligned, 661
  built), but `s * 20` still had `sn * 20`'s `$s2`: the sweep's `do { }
  while (0)` around `b`'s copy is a loop to GCC, and references inside a
  loop count twice in global alloc's priority, so `s * 20` (8 weighted
  references against 6) went first. Without the `do`: 32.
- The lane's height read `sn`'s offset first (`hn = ...[sn]...[pn].m_offset;
  h = ...[s]...[pt].m_offset; hn <<= 9; h <<= 9; h += (hn - h) * frac >>
  12;`), the original's load order: 18, 660 built.
- `p164`'s block: `VecShr(p164, 1)` and `VecShr(p164, 3)` in each arm
  instead of `k` (cross-jumping merges the two `jal`s, each arm keeping its
  `$a0` and `$a1`, the original's `addu $a0, $s2` before the `j`), and the
  first `VecLength` into a local before `p174` is set (the original's
  `addiu $s3, $s1, 0x174` after the call); the `do` around `p164` no longer
  needed: 14, 662 built.
- `Next42` reading `secs[*s].m_count` and `secs[*s].m_rejoin`, with no
  pointer: `&secs[*s]` gives `secs + s * 20` (`addu $v0, $t0, $v0`), the
  component reads `s * 20 + secs` as the original: 9. Then the last step
  through `Next42(secs, &sn, &pn)` instead of written out: 8 (its block
  no longer needed).

Tried: `VecCopyL42(&a, ...)` for the first gate's copy (the original's
first store is `sw $v1, 0x10($sp)`, the other two through a copy of `pa`'s
reload): PRE then keeps `&a` in a new pseudo spilled at 0x8C (18). The
search's copy of `pt` at the loop's bottom as the original's (`int q =
pt; OPAQUE(q); do { pt = q + 1; wrap; q = pt; } while (...)`): its slots
right but the entry branch's slot filled from the exit instead (6
aligned, 663 built); the search's step reading `secs[*s]` as `Next42`
does: 18-22.
Left: the search's copy of `pt` (in both branches' slots in the original)
and its step's `secs + s * 20`; `pa`'s copy.

## Group D44b: `MotoAi::Steer` (8 aligned to a match)

- The search's copy of `pt`: `q = pt;` before the first test, `pt = q + 1`
  in the step (`Next42q`), `q = pt;` at the loop's bottom. As an int
  pseudo, GCSE's copy propagation saw `q == pt` on both edges into the loop
  and stepped `pt` in place (661 built; with `-fno-gcse` the copies come
  back, in both slots); `OPAQUE(q)` after the first copy kept it, but in
  the loop's preheader after the branch (the entry's slot then filled from
  the exit, 663 built, 6). Pinned to the original's `$a0` (`register int q
  asm("$4") = pt;`) the copies stay plain and reorg puts them in both slots:
  5 aligned, 662 built.
- `Next42q`'s section address as `(T *)(*s * (int)sizeof(T) + (int)secs)`
  (offset first, as the original's `addu $v0, $v0, $a2`): 4. With no
  pointer (`secs[*s].m_count`, `.m_rejoin`) the rejoin recomputed the
  address (14); `&(*s)[secs]`, a `char *` sum, the pointer set after the
  step: still 5.
- The first gate's copy into `a` through `VecCopyA42(&a, pa, src)` (x
  stored on `&a`, y and z through `pa`): `pa`'s reload copied into `$t2`
  and the `sw $v1, 0x10($sp)`, the original's. Matches. Written out in place
  the address went through the gate pointer, in other registers (11).
