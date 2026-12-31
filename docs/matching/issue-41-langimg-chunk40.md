# The game's chunk_40: a bike's object's base class (#41)

The base class of a bike's model object (`Obj40`; chunk_41's `Obj41`
derives from it, and calls its constructor). Its functions:
- its constructor and destructor (the five states freed);
- everything that moves reset, and the current values kept as the
  last ones;
- a band found in one of three tables (by its kind) and a value
  interpolated from it;
- a vector from two of its vectors, scaled.

Around it, on the bike (`Ply40`, 0x568 bytes; chunk_31's bike):
- whether another bike is within reach on the same segment;
- the parts of an object set from a list, and two animations' frames;
- a reset, and a word of waiting bits (set, tested, the first taken).

Also the four lists sorted with `qsort`, the first time only.

One file, `src/langimg/chunk_40.cpp`, 0x80061484-0x80063428.

23 functions: 16 match, 5 are parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, two small
globals.

## Notes

- **A table of pairs as two symbols.** The four lists to sort are pairs
  (words, count), and the original addresses the counts through their
  own symbol, `D_800C75D8`, four bytes after `gAnimSortLists`. As a struct
  array the counts were addressed from the first symbol; declared as two
  scalars indexed `(&gAnimSortLists)[i * 2]` and `(&D_800C75D8)[i * 2]`,
  `AnimListsStaticInit` matched.
- **Zeroing through a pointer, last field first.** The constructor and
  the resets clear vectors with the third field's store first and the
  first's last, the second and third through an address register. An
  inline `VecZero40(Vec40 *v) { v->z = 0; v->y = 0; v->x = 0; }` (and
  the same for three shorts) matched; a setter storing x first gave
  another order.
- **The tables chosen by an `if`/`else` chain.** `MotoBase::RevsFromSpeed` picks one
  of three tables by the object's kind (`m_58`). `t = A; if (k) { t = C; if (k ==
  1) t = B; }` put the first table's address in a delay slot the
  original leaves empty; an `if`/`else if`/`else` chain, with the counter
  set before it, matched.
- **A result variable, again.** `RaceEntry::Near` keeps its result in the
  register that held a pointer before the calls; `int r = 0;` at the
  top did it (chunk_52's `Display::Clear`). The bike's object is also read
  into a local before the first call, as the original does.
- **Stack vectors through pointers.** `MotoBase::UpdateVelocity` keeps two stack
  vectors' addresses in saved registers; with pointer locals (`Vector3
  *pa = &a;`) it's right but for the last copy's two registers. Parked.
- **A bug kept.** `RaceEntry::TakeHit` looks for the first waiting bit but
  tests bit 0 each time round, so it returns 0 or -1 (and GCC moves the
  test out of the loop). The game's own code.
- **`CModuleMr3::SolveChains` (fifth pass)** matched as written: each flag's three
  vectors copied with `VecCopyL40` at byte offsets of the model (re-read
  for each copy), then the two node functions per flag.

## Group B, more functions

- **`RaceEntry::CrashEnd`** (the bike put back on the track: at its start in the
  race's state 5, else on the camera's track, turned along it) is written
  and parked, 16 off. Its frame and saved registers are the original's:
  the six vectors declared together in the original's slot order, the
  flag set only after the model's test, the side offset's call through a
  pointer to its result while the copy reads it from the stack. Left: the
  two branches' point copies and the direction's copy use other
  temporaries.

## The functions

| Function | State | Notes |
|---|---|---|
| `FaceAnimSetFrames` | matches | two animations' frames |
| `CModuleMr3::SetBikeLods`, `CModuleMr3::SetObjectLods`, `Cobjet::SetLodList` | match | a bike's object's parts set from a list |
| `CModuleMr3::SolveChains` | matches | the parts' positions kept, their nodes updated |
| `CModuleMr3::BikeDraw` | matches (group D6) | a bike drawn |
| `RaceEntry::CrashStep` | matches (group D25) | a bike's crash steps |
| `RaceEntry::CrashStart` | matches | a bike reset |
| `RaceEntry::CrashEnd` | parked | the bike back on the track: temporaries |
| `RaceEntry::ClearHits`, `RaceEntry::AddHit`, `RaceEntry::HasHits`, `RaceEntry::TakeHit` | match | the waiting bits |
| `RaceEntry::Bump` | matches (wave 4) | two bikes hitting: their speeds along the line between them traded |
| `RaceEntry::Near` | matches | another bike within reach |
| `AnimListsStaticInit` | matches | the lists sorted, once |
| `MotoBase::MotoBase` | matches | the constructor |
| `MotoBase::~MotoBase` | matches | the destructor |
| `MotoBase::Reset` | matches | everything moving reset |
| `MotoBase::ResetDrive` | parked | a reset: one register for an address and a constant (13 off) |
| `MotoBase::KeepLast` | matches | the last values kept |
| `MotoBase::RevsFromSpeed` | matches | a band from three tables, a value interpolated |
| `MotoBase::UpdateVelocity` | parked | a vector from two others: the last copy's registers |

## Group B follow-up

- `RaceEntry::CrashStep` written and parked (109 off): a bike's crash steps
  (`Bike40`): its animation stepped (chunk_17's `CrashBody::Step`,
  `CrashBody::Matrix`), the model's position kept, then the next step from the
  list at 0x2F8 started (`AnimTrackPlayer::Start`), and at the first one the bike's
  matrix and position set from the key's angles. The crash state is read
  again through its byte field (the original's sign extension), and the
  shape's position is copied field by field (not `VecCopyL40`, whose
  pointer form loads through the address). Left: the bike and the step's
  index in other saved registers, and the matrix at 0x2A4's address not
  kept in `$s0`.

## Group B near-misses, continued

`MotoBase::ResetDrive` went from 19 off to 13 with the chained `0x199` stores
before the `3`. Left: the original has `&m_11C` in `$v0`, reused for
`0x199` after the vector's stores, so its `li` stays there; ours has the
address in `$v1` and the `li` is scheduled first. `-fno-schedule-insns`
changes nothing.

## Second wave, group 3

- **`MotoBase::UpdateVelocity`** matches: `VecShrTo` (a vector shifted right,
  which returns its destination) called through a `void` alias,
  `VecShrToV`. With the pointer return the last copy's `$v0` and
  `$v1` were swapped. The return-type sweep found it.
- `MotoBase::Reset`: the 24 orders of its first four statements (the
  chained 10000, both zero stores, the first vector) and the constant
  through a local gave nothing better than the 5 off.
- **`RaceEntry::CrashEnd`** (the bike back on the track) matches with
  `func_800998D0_40`, its alias of the vector difference, declared `void`
  (the permuter's find, 16 off to 0). It was the alias's only user.
- **`MotoBase::ResetDrive`** (a reset, parked at 13 off) matches with a
  workaround the permuter found: `o++; o--;` after zeroing the vector at
  0x11C. The vector's address then takes `$v0` and the first 0x199 is
  loaded after its stores, as in the original. A block-local constant, a
  pointer to the vector, a copy of `o`, the first nine statements in an
  inline function and `do { } while (0)` around the store didn't give it.
  The same two statements anywhere in `MotoBase::Reset` change nothing
  there (5 off).

## Wave 4 (group 3)

`MotoBase::Reset` (5 off) is still parked. The original has 10000 in
`$v1` and the first vector's address in `$v0`, both before the stores
(the left column of `tools/try_func.py` is ours). GCC puts 10000 in `$v0`
and computes the address after the stores. Not it: 10000 stored in
either order, through a local, a copy or `do { } while (0)`; the
second store moved after any of the next five statements; `o++; o--;`
before any of the first five; the vector's address in a pointer taken
before the stores; identical branches around either store. No flag
helps either. The permuter ran 4000 iterations without getting
closer.

## Wave 4 (group 3d)

`RaceEntry::Bump` (two bikes' models hitting, the other one possibly
null) matches, written for the first time: the speed along the line
between them computed by dot products, traded, halved when either is
fast, cut by a factor from the race's kind (`MULSHIFT`, 0xAAA or 0xE00),
at least 0x2000 for the faster, pushed along the line and applied by
`MotoAi::SetHitVelocity` or `CobjetMotoHumain::SetHitVelocity` by the model's kind. From the first
draft (298 off):
- copies: `VecCopyL40` for the ones whose loads go to `$v0`-`$a3`, plain
  struct assignments for the three through `$t2`-`$t5` (92 to 89);
- `#include "mulshift.h"` (without it `MULSHIFT` compiled as a call!);
- the factor as `k = 0xAAA; if (...) k = 0xE00;` (89 to 32);
- `hit = 0;` placed after the first cross product (a placement sweep:
  the two flags' saved registers swapped otherwise, 32 to 15);
- `f`'s address in a pointer taken after the first dot product, used
  for the next call only (`$s1` set before the call, in its delay slot;
  15 to 4);
- `VecDivTo` declared `void` for the chunk (the copy after the
  second call to it took `$v0` first; 4 to 0). The chunk's other callers
  still match.

## Wave 5 (group 3g)

`CModuleMr3::BikeDraw` (a bike drawn: its animation through the pointer to
member at the animation's 0x2C, twice when the race has shadows, or its
model alone) written for the first time and parked, 4 off: registers
only, D_800CC2A8's value and 0x9E (the sprite's two header words) swap
`$v1` and `$a0`. Its seventh argument is a flag, its sixth the draw mode
(2 or 3 animated, else the model's detail), its fifth "don't step the
animation". From the first draft (476 off):
- the table's pointer to member set by a conditional expression
  (`gAnimDrawByKind[1] = p->m_304 ? &A::DrawShadow : &A::Draw`) and "player
  or null" as `if (i < 0) e = 0; else e = &...` (the null in `bltz`'s
  delay slot);
- the colour's two kinds as a `switch` with `case 7` written first: the
  tests stay in value order, the bodies in source order;
- the identity matrix row by row in an inline (diagonal through the
  pointer), the bitfield kind read through an inline function: compared
  to a constant directly, fold-const turns `m_kind == 1` into `andi
  0x3E; == 2`, and GCC 2.91's inlining is in RTL, after that fold;
- the pointer to member called with `MATRIX *po = &out;`: with `&out`
  the argument's `addiu $a1` comes in the `jalr`'s delay slot, with a
  local it is set before the index test as in the original (17 runs to
  13);
- the eye's position subtracted through pointer locals in a block of
  the function itself (`Vec40 *mt = (Vec40 *)r1.t, *et = ...;
  VecSub40(&d, mt, et);`): the original's first field read at its stack
  offset and the other two through the pointers. Through an inline's
  parameters (or locals of an inline) every field folds to its stack
  offset, since GCC's inliner substitutes a stack address argument
  directly; the same function's matrix copies took `$t2`-`$t5` again
  once the subtraction did (60 lines to 21);
- `extern int D_800CC2A8[]` read as `[0]`: as an `int` GCC thinks it
  small and emits one `lw` macro, the assembler using the destination
  for the `lui`; as an array the address is split and the `lui` goes in
  the branches' delay slots. The sprite's address the other way round:
  `(Spr40 *)&gEnvMapIndex`, the cobjet.h `int`, gives the unsplit `la`
  (`lui`/`addiu` on `$s4` together) where the struct declaration split it
  (21 to 13);
- `VecMulFix` declared returning `long *` (13 to 6; nothing in
  this file uses it), and `do { r = p->m_378; } while (0)` (sweep.py
  dowhile; the flag's `on = 0` otherwise filled the `lb`'s load delay,
  6 to 4).
Not it for the last four: the two stores in either order, the clut read
into a local first, an inline setting both and returning the sprite,
the colour stored after them, the permuter (1000 iterations, with the pointer-to-member
calls written as plain calls).

`RaceEntry::CrashStep` (parked, 109 off) to 28, all scheduling now:
- `VecAdd`'s call in `do { } while (0)` (sweep.py dowhile, 109 to
  79): the bike went to `$s4` and the step's index to `$s5`, as the
  original;
- the translation copied into the matrix through an inline taking the
  matrix (`SetTrans40(mt, &p->m_278)`, stores at 0x14-0x1C from `mt` in
  `$s0`) where `VecCopyL40(&mt->t, ...)` shared a pointer to `t` with
  the call's argument (79 to 39);
- `VecNegTo`'s call in `do { } while (0)` too (`&w` and `&x` take
  the original's `$s1` and `$s0`; 39 to 28).
- the timeline's address in a local taken before the first
  `VecShlTo` (`g = p->m_360b;`, then passed to `AnimTrackPlayer::Start` and
  `AnimTrackPlayer::Play`; the permuter's): it goes to `$s0` before the call as
  the original, and the call's arguments move with it (28 to 12).
Left: `VecNegTo`'s `$a1` in its delay slot, and the copy from `w`
with its three loads first (the original stores `x` before loading `y`
and `z`; field by field, `VecSet40`, two halves: all the same code).

## Wave 6 (group 3h)

- `CModuleMr3::BikeDraw` (4 off): `tools/regprio.py --local` gives the 0x9E,
  the table's `%hi` and the clut value one priority (2 references over
  4); the 0x9E takes `$v1` and the clut `$a0` whichever is written
  first. Not it: the clut in a local before the stores or before the
  colour, 0x9E in a local, the stores through `D_800CBCA0_40`'s fields
  or an `int *`, either store in `do { } while (0)`.
- `RaceEntry::CrashStep` (12 off): `&y` in a pointer set before
  `VecNegTo`'s `do` (for its `addiu` in the call's delay slot),
  `p->m_278` copied as a struct or x first: 57 to 96 off.
- `MotoBase::Reset` (5 off): the original's 10000 is in `$v1` because the
  first vector's address (`$v0`) is live across its stores; ours sets
  the address after them (sched1 puts it next to its use, so a pointer
  set at the top doesn't help), and sched2 can't move it above while
  `$v0` holds 10000. Not it: 10000 in a local, the two stores apart,
  other statement orders (14-18 off), the permuter.

## Wave 10 (group 3n)

Tried, none kept:
- `CModuleMr3::BikeDraw` (4 off): the clut's load and the 0x9E stored in each
  order, with the colour's store moved before or after them, through
  locals, or the 0x9E stored twice: the same 4, or worse. In the local
  allocation dump the two are pseudos of equal priority; the scheduler
  puts the clut's load first either way.
- `RaceEntry::CrashStep` (12 off): the position copied with `x` stored first and
  `y`, `z` through a pointer to it (the original's stores), `&y` or `&x`
  in a pointer local before `VecNegTo`, the `do` around that call
  dropped: 12-57, never better. A permuter run found nothing natural.

## Group 3v

`MotoBase::Reset` (4 aligned), read in sched1's dump: the stores are
chained by memory dependences, so `&o->m_78`'s `addiu` (31) becomes
ready only when its first store is placed, together with the four
stores before it, and goes right before that store (it is the one
listed with priority `7f000001`). Its pseudo then never overlaps the
10000's, which local alloc puts in `$v0` too; sched2 can't move the
`addiu` above the 10000's stores while they use `$v0`. The original's
10000 in `$v1` needs the address born before those stores in sched1's
order, which no statement order gives here.

## Group 3y

`CModuleMr3::BikeDraw` (4 off, the clut's value and 0x9E in each other's
registers): the clut read through a cast (`*(int *)D_800CC2A8`, #679's
form), through a temporary above the 0x9E store, or the two stores
swapped: still 4. Through a scalar alias of the clut, or the sprite's
stores through `D_800CBCA0_40`'s fields (#664's form): 5-9 aligned.

Greedy sweeps on `RaceEntry::CrashStep` (9) and `MotoBase::Reset` (4): nothing better.

## Group 3x

`CModuleMr3::BikeDraw` (4 aligned, unchanged). The block with the 0x9E and
`D_800CC2A8[0]` has four local quantities (the `%hi`, the value, the
0x9E and `m_304`), so it is qsorted, not the sort of three. With local
alloc's widened lives it works out: the `%hi` and the 0x9E (2/2) come
before the value (2/6, its load placed before the 0x9E by sched1), so
the 0x9E takes `$v1` and the value, stretched over both, `$a0`. The
original's value in `$v1` and 0x9E in `$a0` need the value allocated
first: the 0x9E born earlier in sched1's order (then it is 2/6 and the
value 2/4). `gEnvMapTexture = ...` in a `do { } while (0)` gives exactly
those registers, but its block boundary moves the stores (6 aligned).
No order of the two statements, local for the value or the 0x9E, the
colour in a local stored after them, or the 0x9E through `Spr40` moved
anything. sched1 keeps the load first because its chain is longer and
the two stores don't depend on each other.

## Group 3ag (permuter)

`CModuleMr3::BikeDraw` (4 aligned): `permuter_setup.py` can't parse its
pointer-to-member calls and the `&Anim40d::Draw` select, so the base came
from a scratch copy with them in macros. The setup keeps a macro as a
call (and compile.sh defines it again) only if its body has an asm in
it, so each macro's body is a block with an asm-labelled extern
declaration, which generates no code:
`#define PMCALL40(a, m) { extern int perm40a __asm__("perm40a"); ((a)->*(a)->m_2C)(m); }`
(the same 4 off as the parked C). 30 min (`-j1`), 16.1k iterations,
nothing beat the base (score 40).

## Group 3ah

- `CModuleMr3::BikeDraw` (4 aligned, unchanged): the draw block's colour, `0x9E`
  and `D_800CC2A8[0]` each inline, in a fresh local or in a variable dead
  there (`kind`, `on`, `mode`, `sel`, `x`, `f`, `draw`), both orders of
  the two sets: 1179 variants (`-j1`), none better. The only other
  writer of the same sprite (chunk_17's `Cockpit::Draw`) is parked too.
- `RaceEntry::CrashStep` (9 aligned): permuter 35 min (`-j1`), 19.5k iterations,
  base score 500, best 170. The 170 adds a second `p->m_2FD = 0;` before
  the position's copy into `m_278` (an extra `sb`, 210 instructions:
  invalid). It does give the copy's registers (4 aligned), so the
  difference there is what holds `$v0` at the copy. The 315 and 330
  finds were not looked at further (above the 170).

## Group 3ak (long permuter runs, `-j4`, 90 min)

The permuter's weights were set to favour natural rewrites (no masks,
xor-zero, dummy commas, self-assignments, removed or duplicated code;
statement and declaration reorders, temps, inlining and blocks raised),
`--keep-prob 0.7`.

- **`MotoBase::Reset`** matches (4 aligned before): 122k iterations, base
  score 75, a score 0 with `o->m_EC = o->m_E8 = 10000;` split, the
  chain's value in a junk temp stored to `m_EC` after `o->m_108 = 0;`.
  Written plainly, the constant twice: `o->m_E8 = 10000; o->m_108 = 0;
  o->m_EC = 10000;` (the copy `o->m_EC = o->m_E8;` there matches too).
- `func_800618BC` (4 aligned, unchanged): the macro-hidden base of group
  3ag, 91k iterations, nothing beat the base (score 40).
- `RaceEntry::CrashStep` (9 aligned, unchanged): 133k iterations, base score
  500, best 175. The 175 and the 320s read `m_278`, `m_328` and the done
  block's `m_189` through a copy of `p` set only in the -1 branch
  (uninitialised on the other paths): invalid. Written validly, `Bike40
  *q = p;` at the top of the -1 branch for every subset of the tail's five
  reads of `p` (31 variants, `tools/sweep.py edits`): none better.

## Group D4b

`CModuleMr3::BikeDraw` (4 aligned, unchanged): the sprite's two stores through an
inline taking the 0x9E and the clut, the clut only, or the 0x9E only
(each a parameter, so a pseudo of its own born at the call): the same 4.

## Group D6

`CModuleMr3::BikeDraw` matches (4 aligned before). Two changes made it match:

- The clut's value takes `$v1` and the 0x9E `$a0` once the value ranks
  above the 0x9E in local alloc. Both have two references, and the
  value's life is three times as long (2/6 against 2/2). Counted two
  loops deep, the value's references weigh 4 (2 * 4 / 6). So the colour's
  store and the clut's read go together in two `do { } while (0)`s:
  `do { do { a->m_color = Colour40(p, b); v = D_800CC2A8[0]; } while
  (0); } while (0);`, with the stores after. One `do` is not enough.
  With only the read inside the two `do`s, the registers are right, but
  the clut's `lui` can't cross the loop note to go above the colour's
  store, where the original has it (2 aligned).
- The parked C picked `DrawKind1` when `m_304` was set. The original
  falls through to `Anim::DrawKind1Lit` (`beqz $v1` goes to `DrawKind1`).
  `tools/try_func.py` doesn't see this, because it ignores relocations.
  The linked build did: `make` failed, and `tools/diff_func.py` showed
  the two `%lo`s swapped. The ternary is now `p->m_304 ?
  &Anim::DrawKind1Lit : &Anim::DrawKind1`.

`RaceEntry::CrashStep` (9 aligned, unchanged). Looked at, not worked: the
original's position copy stores `x` at `0x278($s4)` and `y`, `z` through
`&m_278` in `$v0`, with `Anim::SetAnglesListed`'s `&p->m_328` computed
between. `VecNegTo`'s `$a1` is set before the `jal` (the slot holds the
next block's `addiu`). The `do { } while (0)` around that call keeps
the slot to its own block.

## Group D6b

`RaceEntry::CrashStep` (9 aligned, unchanged). `VecNegTo`'s `$a1` move is
before the `jal` in the original, and the slot takes the next block's
`addiu`. reorg.c's backward scan (`fill_simple_delay_slots`) would move
that move into the slot: it ignores the call's argument `USE`s
(`mark_referenced_resources` with `include_delayed_effects` 0), and
`stop_search_p` stops only at a label, a jump, a filled `SEQUENCE` or
an asm. So in the original something of that kind stood between the
move and the call, or the move wasn't a one-insn `move`. Dropping the
`do` around the call, an address local for `&u`, or an empty `do`
after it: 26 or 9.

## Group D15

`RaceEntry::CrashStep`: 9 to 8 aligned. The original's `VecNegTo` slot holds
`addiu $s2, $sp, 0x40`, the sum's `&y`: it was before the `jal` in
sched2's output and reorg took the nearest insn, so the address was
taken before the call. `py = &y;` before `VecNegTo(&x, &u);` (no `do`
around that call any more) gives the slot. Then `&w` and `&x` swap
`$s1`/`$s0`; the matrix's address set in a `do { } while (0)` (`mt`,
one loop level more) swaps them back. Left: the position copy, all
three loads of `w` before the first store, where the original stores
`x` (`sw 0x278($s4)`) before loading `y` and `z`, with `&p->m_328`
built between. Tried for it, none better: the copy as a struct
assignment (11), field by field (14), through a pointer local (8, same),
the first store volatile (13).

## Group D25: `RaceEntry::CrashStep` matches (8 aligned before)

The `do { } while (0)` around `VecAdd` (an early sweep's find) was what
held the position copy. Its `NOTE_INSN_LOOP_END` makes the first insn
after it a barrier in both schedulers, here the load of `w.vx`, so
sched2 couldn't move `&p->m_328`'s `addiu` (the next call's `$a0`) into
that load's delay slot, and the rest of the copy followed from the
registers. Without the `do` the copy is the original's: `x` stored at
`0x278($s4)` before `y` and `z` are loaded, `&m_278` in `$v0`. With it
gone the matrix's address no longer needs its own `do` (or the `mt`
local) either. Found on the way, with the `do` still there: `x`'s store
volatile and `y`'s load volatile order the copy as the original, and
`Anim::SetAnglesListed`'s first argument pinned to `$4` (`register Anim
*an asm("$4")`) gives the call's other arguments their registers; both
were unnecessary once the `do` went.

