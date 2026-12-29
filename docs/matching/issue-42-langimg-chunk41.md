# The game's chunk_41: a bike's model object (#42)

The class of a bike's model object (`Obj41`; chunk_31's `Def31` is the
same object, `Bike31::m_30`). Its functions:
- its constructor and destructor;
- getters and setters, and an angle converted to 4096ths of a turn
  (`(a << 12) / 25736`, 25736 being 2π × 4096);
- two lookups through its states, and the states copied between objects;
- a counter and a shift register;
- a speed from a table, capped;
- its orientation matrix from its three angles;
- the bikes ahead and behind on the track walked.

One file, `src/langimg/chunk_41.cpp`, 0x80063428-0x800653F4.

23 functions: 19 match, 1 is parked, 3 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, twenty
small globals.

## Notes

- **Vectors copied through pointers.** `MotoBase::CopyColl` copies five
  0x20-byte states. Each vector in them is read whole before it's
  written (all three loads first), and the second and third accesses go
  through an address register (`addiu $a3, $t0, 0x8; lw 0x4($a3)`). An
  inline `VecCopyL41(Vec41 *d, Vec41 *s)` called with the fields'
  addresses matched at once (chunk_47's `VecCopyL`).
- **The base's constructor returns `this`.** `MotoAi::MotoAi` matched once
  the base class's constructor (`MotoBase::MotoBase`) was declared returning
  the object. C++ constructors return `this`, and with `void` its
  registers differed (the permuter found it). The empty count-down loop
  for its eight-element member array is chunk_47's dead-pointer loop.
- **A narrowed load avoided through an inline.** In `MotoAi::UpdateMatrix`,
  `b.x = -o->m_298` (a short from an int) was loaded with `lhu`; through
  an inline setter taking `int`s it's an `lw`, as in the original. The
  function stays parked on the open problem of stack addresses kept in
  saved registers (chunk_02b).
- **An empty varargs function.** `MotoBase::Bounce` saves `$a1`-`$a3` to the
  stack and nothing else. GCC 2.91.66, 2.8.1 and 2.95.2 also save `$a0`,
  whether it's written as `f(int a, ...)`, `f(Obj *o, ...)` or a C++
  member `f(...)`. It has no direct callers. It stays asm.

## The functions

| Function | State | Notes |
|---|---|---|
| `MotoBase::GetSteerAngle` to `MotoBase::SetBarAngle` | match | getters and setters |
| `MotoBase::BarTurn` | matches | the angle in 4096ths of a turn |
| `MotoBase::Bounce` | matches | an empty method taking a vector by value |
| `MotoBase::GetPlace` | matches | two values into out-parameters |
| `MotoBase::PlaceColl` | matches (wave 16) | the cells under the object and to either side |
| `MotoBase::CopyColl` | matches | the states copied |
| `MotoBase::FrontSurface`, `MotoBase::RearSurface`, `MotoBase::Speed` | match | a state's kind, a value |
| `MotoBase::AvoidBikes` | matches (group D24c) | the bikes ahead and behind passed to `MotoBase::Avoid` |
| `MotoBase::Avoid` | matches (group 3z) | another bike's push and the speed limit behind it |
| `MotoBase::KeepGround` | matches | a counter up to 16, two bits shifted in |
| `MatRotationSV_41` | matches | a vector's three shorts passed on |
| `MotoAi::MotoAi` | matches | the constructor |
| `MotoAi::~MotoAi` | matches | the destructor |
| `MotoAi::UpdateMatrix` | matches | the orientation matrix and the forward vector |
| `MotoAi::Reset` | matches (wave 4) | the model's reset: motion state, floor state, lane |
| `MotoAi::Setup` | matches | a bike's values from its motor and the race |
| `MotoAi::LineSpeed` | parked | a speed from a table, capped: the cell's address the other way round (2 off) |
| `MotoAi::Slope` | matches | a slope between two points |

## Second pass

- `MotoAi::LineSpeed` matches: the cell's address as a byte offset added to the row (`(Cell41 *)((j << 5) + (u8 *)row)`).
- Built with `-fmove-all-movables` (the Makefile's CFLAGS for the chunk, group A's finding in the techniques): every matched function still matches, and the parked ones it touches come closer. `MotoBase::AvoidBikes` went from 116 to 86 off.

## Group B follow-up

- `MotoAi::Slope` written and parked (5 off): the slope between the
  bike's point and the next one, each a section's point moved sideways to
  its lane (`LanePt41`: the point copied, a vector from the sine table
  turned by the lane's side and added), the heights' difference times
  their mean over the distance, limited to `gAiSlowAccel`. What got it from
  162 to 6: one scratch vector passed into the inline function for both
  points (the original's frame), the cell indexed from the index inside
  the inline function, as arrays, `d->x` stored before `d->y = 0`, and
  the first row written in place, not through a local (a permuter's find).
  Left: the second row's index and table loaded into swapped registers.

## Large functions

- `MotoAi::Setup` (369 instructions) matches: a bike's values at
  0x45C-0x48C and 0x118 from its motor's entry (0x34 bytes) in the race's
  table at 0x390, and twenty globals from the race's settings at 0x3EC,
  through `MULSHIFT` by a factor (the settings' value at 0x174 by
  `gGameDifficulty`, plus `gGameAiSkill`, at least 0x199) or `0x2000` minus it.
  Three things mattered:
  - the last switch (the game mode, 1-4 and 5-6) written with a body per
    case: with the cases sharing two bodies GCC compared; with one each it
    built the original's jump table and merged the bodies after;
  - the top speed at 0x118 stored after the entry's value at 0x30 (the
    original's store order);
  - the run's value read into a local before the index is stored
    (`int r = ...; o->m_450 = k; o->m_3F0 = r;`).
  The repeated `MULSHIFT`s (with their shift loaded again where the
  original does) needed nothing special.

## Inline helpers and return types

- `MotoAi::UpdateMatrix` matches (from 139 off). The angles' three rotations go
  through an inline function `Rot41` and the whole angle part through an
  inline body (`Angles41`), so the stack matrices' addresses are computed
  again for each call, as the original's (#289's finding); the product's
  translation is passed through an accessor (`MatTrans41`). The forward
  vector's part stays in the function, with the orientation matrix and the
  result through pointer locals (kept in `$s2` and `$s1`, as the
  original's), the vector set by `SetVec41` and the position by
  `SetTrans41` (all three loads first). The last four instructions came
  from the callees' return types: `VecAdd` (chunk_68's, `v += a`)
  and `VecRotate` both return their first or last argument (the
  definition's `return v`, the asm's `addu $v0, $a2, $zero`); declared
  `void` here, GCC used `$v0` for a constant the original keeps in `$v1`.
- `MotoAi::Slope` matches with the same two declarations, from 5 off.
- `MotoBase::PlaceColl` written and parked (48 off, registers only): the grid's
  cells under the object and at 0x147A to either side pushed into its
  five states. The heading is read inside the helper that builds the yaw
  matrix (`Yaw41`), so the matrix's address is born before the square
  root; the position is copied as a struct before its address is taken
  into a variable. Left: the original gives the object, the matrix and
  the result vector other saved registers.

## Fourth wave, group 3

- **`MotoBase::Bounce`** isn't varargs: it is an empty function (a method in
  two vtables) taking a 12-byte struct by value after its object,
  `void MotoBase::Bounce(Obj41 *o, Vec41 v) {}`. GCC stores a struct passed
  in registers to its stack home as ordinary insns, so the last store fills
  the `jr`'s delay slot; a varargs function's prologue saves all four
  argument registers, `$a0` too, with a `nop` in the slot.

## Wave 4 (group 3d)

`MotoAi::Reset` (the model's reset) matches. It holds chunk_42's
`MotoAi::ResetMotion` store run (with more fields: two identity matrices, the
vectors at 0x2E4-0x328 zeroed last field first, 0x404 set to
0xCDCDCDCD), then the state at 0x220 put on the floor, the lane from the
race's kind (`m_3EC->m_14`) and the bike's index, and `m_58` from the
game mode. Written in the asm's store order it was 13 off; what fixed it:
- the identity's off-diagonal shorts as separate statements in the
  asm's order (`m[0][2]`, `m[0][1]`, ...): chained `a = b = 0` stores
  the right one first, which got rows 1 and 2 backwards;
- the matrix's translation cleared again through the same `Mat41 *`
  (`m->t.x = m->t.y = m->t.z = 0`, so through `$v0`, not `$s0`);
- `(unsigned)` range test from `m_450 == 1 || m_450 == 2` (a `case 1:
  case 2:` gave two compares);
- `o->m_400 = -1;` stored last before the first matrix, after 0x294 to
  0x3FC, instead of where the asm has it: the scheduler moves it back up
  among the stores through `$s0`, and with its constant's pseudo now
  living across the matrix pointer's birth it gets `$v1` and is hoisted
  above the stores through 0x318's address as in the original (13 to 2
  off). The `if (o) { } else { }` barrier of `MotoAi::ResetMotion` made it far
  worse here (284 off);
- `CollPos::Move` declared returning `int` (chunk_04's definition does):
  0x220's reload after the call went to `$v1` (2 to 0).

## Wave 5 (group 3e)

`MotoBase::Avoid` (412 instructions, never tried before) is written and
parked 3 off. It takes another bike close by (its position, heading,
speed, the push's limit, the bike and its distance along the track),
works out whether it's in the way, sets the push into 0x174 and 0x180
or 0x18C, the minimum at 0x198, and the speed limit behind it at
0x19C/0x1A8. Fourteen stack vectors, declared in their frame order
(0x10 to 0xE0); the parameter copy and the bike's speed are spilled to
0xF0 and 0xF4 as in the original. What took it from 273 to 3:
- `lim = 0;` as the `else` of the `VecDotFix(&e, &w) < 0` test, not
  before it: the original sets it in the branch's delay slot;
- the three tests that set `flag` as an `if`/`else if` chain: as one `||`
  GCC reused the registers holding `&r` and `&u` for the third
  `VecDotFix`, where the original builds both addresses afresh;
- a pointer to `w` set after the clamp (`pw = &w;`) for every later use
  but the last test's: with `&w` written each time, the `else` of the
  `other` test rebuilt it;
- `VecLength(&u)` called before 0x19C's copy, and 0x1A8 copied field
  by field (`VecCopy41`, stores as it loads; `VecCopyL41` loads first);
- `VecShrTo` declared `void` (its result is never used; with a
  pointer return the last copy's loads took other registers);
- `lim = l; lim <<= 3;` in both arms (the permuter's): with `lim = l <<
  3` the length's copy out of `$v0` went before the loads of the game's
  rule, into `$a2`;
- pointers for `&u` (set right after the copy into `w`, used only by the
  discarded `VecDotFix`) and `&x` (set before `VecNegTo(&g,
  &u)`): each moves its address's set into the place the original has
  it (17 to 3).

Left: the first dot product's result is copied into `$s1` right after
the call; the original copies it in the next call's delay slot, after
that call's arguments.

## Wave 6 (group 3h)

`MotoBase::Avoid` (3 off) unchanged. The miss is in the second dot
product's call: the original sets `$a0`/`$a1` first and copies the first
product to `$s1` in the delay slot; ours copies it right after the first
call, so the last argument takes the slot. The copy is already right
after the call in the sched1 dump. Not it: the second product assigned
or cast to `void`, the first one through a temporary, an inline wrapper
for either call, `do { } while (0)` around one or both, `&u` for `pu`,
`-fno-move-all-movables`, other scheduling flags, the permuter (1400
iterations).

## Wave 10 (group 3n)

`MotoBase::AvoidBikes`, 85 to 23 off (38 to 24 aligned), registers only now:
- each inner loop is a `while` whose condition loads the next bike and
  calls `Track::Gap` (`while (p = b->m_30, d = Track::Gap(t, at,
  &p->m_1B4), d <= t->m_38)`), the other two exits tests in the body. GCC
  lays a `while` out with its test after the body, as the original's
  are; the `for (;;)` had it first;
- `MotoBase::Avoid`'s register arguments read into locals before the call,
  so they're loaded before the stack arguments are stored, as in the
  original, and `d` keeps `$t0`;
- `&o->m_1B4` in a local (`at`) for both calls, the permuter's;
- `self != o->m_54` in the loop's test, for `beq $s6, $v1`.

The 2 in `$s7` and the jump into the outer loop's test come without a
`two` local here (chunk_42's `MotoAi::Speeds` needs one). Left: `o` in `$s1`
and `t` in `$s2` (the original's are the other way round; `o`'s priority
is higher, 14286 to 11636), and `at` set two tests before the original's
(in the delay slot of the jump into the first loop). Not it: `at`
declared in the inner block (one instruction more), `*at` for the
tests and the second loop's start, the body as an inline function.

## Wave 11 (group 3o)

`MotoBase::AvoidBikes` (23 off): without the `at` local (`&o->m_1B4` in both
calls), or with it set after `b = o->m_1B8`, loop.c hoists the address
into the delay slot of the jump into the first loop, as the original's;
but then `$a0 = t` is no longer copied into the delay slots before the
loop and after its body (77 off by position, 23 aligned, one more
instruction). With `b = *at` for the second loop, `o`'s weighted refs go
from 30 to 28, still above `t` (allocno priority is `floor_log2(refs) *
refs / live`: `o` needs fewer than 16 refs, or `t` 32, to swap them). The
greedy sweep finds nothing on either.

`MotoBase::PlaceColl` (45 aligned): the first turn and translation through an
inline taking `&v` (`Xf41(&m, &w, &v)`, `VecRotate` then
`VecAdd(v, &m->t)`) rebuilds `&v` at those two calls as the
original (its pseudo then born at `VecAddTo`, in `$s0`), 31
aligned; but the cell lookups' -1 is then shared in `$fp` (two
instructions short, 128 by position), so it isn't kept. `&out` through a
pointer set at four places (29-52), `&v` through a pointer from
`VecAddTo` on (45: CSE merges it with the earlier `&v`).

## Wave 16 (group 3s)

**`MotoBase::PlaceColl` matches** (45 aligned to 0). Four steps:
- `&m.t` in a pointer local (`mt`) for both `VecAdd` calls, with
  the transform through an inline taking it: the -1 of the cell lookups
  then has no saved register left and is rebuilt at each test, as in the
  original (45 to 13). `&m.t` written in the inline is folded into the
  argument and frees the register.
- `&out` in a pointer set before the first turn, used only for
  `VecAddTo` (the others written `&out`, which CSE merges with it):
  `out`'s register is then born early and `mt`'s late, so they take
  `$s7`/`$s6` as the original (13 to 10). Using the pointer at all four
  places was 39-41.
- The two calls of each turn as one-call inlines (`Mul41(&m, &w, &v);
  mt = &m.t; Add41(&v, mt);`): `&v` is built for each call, and `mt`'s
  set stays between the calls where sched1 had moved it up (10 to 7). A
  two-call inline, or `mt` set in one, was 30.
- `Yaw41`'s nine stores by columns (`m[0][0]`, `m[1][0]`, `m[2][0]`,
  `m[0][1]`, ...): the original's store order (7 to 0).

## Group 3y

`MotoBase::Avoid` (3 off, `s1`'s copy of the first `VecDotFix` set
before the second's arguments where the original has it in that call's
delay slot): the second call's result cast to `void`, or added to `s1`
times 0: 3. Kept in a block-local `q` copied to `s1` after the second
call, the copy goes to the delay slot but through `$s0` and an extra
move (2 aligned, 413 instructions); `pw = &w` set first: 4 aligned.
A greedy sweep on `MotoBase::AvoidBikes` (24 aligned): nothing better.

## Group 3z

**`MotoBase::Avoid` matches** (3 off to 0). The first dot product
(`VecDotFix(&r, &t)`, used only by the first two tests that set
`flag`) is its own variable (`dot`), not `s1`, which is assigned again
by the `MathSqrt` call further down. With one variable for both,
GCC copied the result into `$s1` right after the call; as a variable of
its own the copy goes in the next call's delay slot, after that call's
arguments, as in the original. A block-local temporary copied into `s1`
after the second call had it in the slot too, but in `$s0`, with an
extra move into `$s1` (2 aligned, 413 instructions).

## Group 3aj

- `MotoBase::AvoidBikes` (24 aligned, registers and one placement): `at =
  &o->m_1B4` set inside the `if`, after `b` (the original's is in the
  delay slot of the jump into the first loop), is one instruction longer
  (23 aligned, 77 off). `t` declared at the top (before or after `self`)
  and `o` copied from the parameter change nothing. No sibling (best
  opcode ranking 0.46).

## Group D11 (tries, nothing kept)

`MotoBase::AvoidBikes` (24 aligned): `o` (30 refs over 84) outranks `t` (16
over 55), 14286 to 11636 (`tools/regprio.py`). Reading `o->m_1B4`
through `at` (`*at` for the test, the second loop's start and the next
object, `at` set at the `do`'s top) changes nothing: CSE folds each
`*at` back to `o->m_1B4`. `o` would need 24 refs or fewer to drop below
`t`.

## Group D16: `MotoBase::AvoidBikes` 24 to 2 aligned

`o` (30 refs over 84, 14286) outranked `t` (16 over 55, 11636) for the
saved registers; the original has `t` in `$s1` and `o` in `$s2`. With
`t = g->m_3EC;` four `do { } while (0)`s deep, `t`'s set weighs four
loop levels more (20 refs, 14545) and the two take the original's
registers: 2 aligned. Two or three `do`s aren't enough (24), five give
the same 2. Left: `at = &o->m_1B4` set two tests early (in the first
test's delay slot; the original's is in the delay slot of the jump into
the first loop). Set after `b`, inside the `if` (as its first
statement), or in a `do` there, it goes to the jump's slot, but then the
copies of `t` into `$a0` leave the branches' delay slots (127
instructions, 2 or 23 aligned); without `at` 23; `at` in a `do` at its
place 24.

Not it (this pass): `g` or `t` declared `const`, the parameter copied
into a loop variable, `o->m_54` read into a local for the breaks (32,
the original reads it each time), no `t` at all (58).

## Group D16b: how reorg fills `MotoBase::AvoidBikes`'s slots (2 aligned, unchanged)

Traced under gdb (breakpoints on reorg.c's `fill_slots_from_thread`,
`add_to_delay_list`, `delete_from_delay_slot`, `steal_delay_list_from_*`,
`reorg_redirect_jump`). Before reorg both forms have the original's
layout: `lw a1, 0x1B8(s2)` (`b`), the `j` into the first loop's test, and
the test starting with `a0 = s1` (`t`, Track::Gap's first argument).

- Ours (`at` before the tests): `fill_simple_delay_slots` puts `at` in
  the first test's `beqz` slot (the nearest insn before it the slot can
  take). The `j` finds nothing behind it (the `lw` is a load, which
  never goes in a slot, then the `beqz`), so it takes `a0 = s1` from its
  target and is redirected past it. `fill_eager_delay_slots` then fills
  the second `beqz` from its fall-through: the `lw` is skipped, and
  `steal_delay_list_from_fallthrough` takes `a0 = s1` out of the `j`'s
  slot, which stays empty in the second pass. With the `j` redirected,
  the loop's own `bne` owns the test and takes its `a0 = s1` too.
- `at` set after `b`: the backward scan of the `j` takes it first, so the
  `j` keeps its target; the second `beqz`'s steal of `at` fails (reorg
  takes `$s3` as live at the exit), the loop's `bne` doesn't own the test
  (the `j` still jumps there) and its slot stays a `nop`: 127
  instructions.
- The original has both: `a0 = s1` stolen into the second `beqz`'s slot
  (so the `j` was redirected past it, with `a0 = s1` in its slot, during
  the first pass) and `at` in the `j`'s slot (a backward fill of the
  second pass, from just before the `j`). The `at` insn would have to be
  out of the first pass's backward scan and inside the second's. Nothing
  found that does that; `at` between the two tests (in the `&&` or an
  `if` of its own) and `*(at = &o->m_1B4)` as the test give 2 unchanged
  (the insn still lands before the first test), a `do` around `at` after
  `b` 23, no `at` (the loop's hoisted invariant, before the `j`) 23 with
  `o` and `t` swapped again.

## Group D24

`MotoBase::AvoidBikes` (2 aligned, unchanged). With `DELAY_SLOT_BARRIER()`:

- `at` set in the second test after a barrier, `({ int v;
  DELAY_SLOT_BARRIER(); v = (int)o->m_1B4; at = &o->m_1B4; v; })`
  (or with `at` before the load): the first `beqz` keeps its `nop` as
  in the original. `at` then fills the second `beqz`'s slot and `a0 =
  s1` the `j`'s, the original's two swapped (2 aligned, 126 built). With
  the barrier after `at` instead (`at = ...; DELAY_SLOT_BARRIER();` in
  the test, or before the tests), the build is 127 instructions, or the
  same 2.
- `at` inside the `if` with a barrier before or after it, or before `b`:
  127 instructions (2-3 aligned, 67-81 by position).

## Group D24c: `MotoBase::AvoidBikes` matches (2 aligned to 0)

The original's slots (the second test's `beqz` with `a0 = t`, the `j`
into the first loop with `at`) are what reorg gives when the copy into
`$a0` is not the first insn of the loop's test but sits in each of the
test's predecessors: one before the second test, one at the end of the
body. Track::Gap's first argument is a local pinned to `$a0` (`register
Track *ta asm("$4")`), set in the second test (`t->m_enabled && (ta = t,
o->m_1B4)`) and again as the body's last statement (the
`MotoBase::Avoid` call clobbers it), and passed to the first loop's
`Track::Gap` as is (the argument move is a no-op and goes); `at` set after
`b`, inside the `if`. Then reorg's first pass fills the second `beqz`
backwards with the first copy (the `lw` of `o->m_1B4` between, a load,
doesn't stop the scan), the `j` backwards with `at` (it now targets the
test's first load, with no copy to redirect past), and the body's last
`beq` with the second copy from its fall-through. The second loop stays
as it was (its test's copy, the `j` redirected past it, as the
original). The four `do`s on `t`'s set are still needed (23 aligned
without them).

