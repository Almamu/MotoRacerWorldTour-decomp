# The game's chunk_43: a bike's model and its motion (#44)

Functions on a bike's model (`Model43`, chunk_35's `Body35`: the bike at
0x54, its speed at 0x278 and velocity at 0x27C, the link to another bike
at 0x1B4), called with the camera (`Tab43`, chunk_35's `Cam35`, its table
at 0x28):
- the bike's byte at 0x188 set (`MotoAi::Crash`);
- the values at 0xE8, 0xF0, 0xF2, 0x110 and 0xF4 cleared between two calls
  (`MotoAi::PutBack`);
- the velocity set from a direction passed by value: blended with the
  current one by their dot product, limited to the top speed at 0x118,
  its length to 0x278 and its direction to 0x2E4, then `MotoAi::SetHitVelocity`
  (`MotoAi::Bounce`);
- the value at 0x33C from a top value (0x488 in the state 6 at 0x490, the
  small global `gAiSlowAccel` with the flags 0x202 at 0x494, else 0x45C) and
  the speed against half the argument, a third of it with bit 0 of
  `gGameCheats` (`MotoAi::Accel`);
- whether the table row at the model's 0x1F4, 0x210 and 0x1F8 has its byte
  at 0xF set (`MotoAi::AtStop`);
- the models linked from this one, each given its distance to the
  camera's bike and the time (`MotoAi::PickLane`, parked).

One file, `src/langimg/chunk_43.cpp`, 0x800673CC-0x800692EC.

10 functions: 7 match, 1 is parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gAiPressureMax` to `gAiCloseFollowGap` (twelve of them).

## Notes

- **The division first in the compare.** `MotoAi::Accel` computes half
  its argument before loading the speed, so `reorg` fills the three
  branches' delay slots with the halving: `if (len / 2 > m->m_278)`. With
  the speed read first (`x < len / 2`), the delay slots stayed empty.
- **One copy after two branches.** `MotoAi::Bounce` copies its working
  vector back once after two of its three branches (`VecCopyL43(&r,
  &t);`), the third copying its own and jumping past it (a `goto`); with a
  copy in each branch GCC merged different tails.
- **A pointer for each vector passed twice** (chunk_35's case):
  `MotoAi::Bounce`'s first branch takes `&u` and `&t` into pointers before
  its two calls, as the original's saved registers.
- **A returned vector copied with all three loads first** (`VecCopyL43(&r,
  VecMulFix(&r, l))`), where `r = *f(...)` used `$t0`-`$t2`.
- **Parked.** `MotoAi::PickLane`: the original keeps 1000's reciprocal, 2
  and 5 in saved registers for the whole loop (a frame of 0x30); GCC
  loads them where they're used (0x20), which changes everything after.
  A `do`, a `for (;;)` with `break`s and a `while` entered at its body all
  gave the same. Its flag at 0x14D is the two compares or'ed without
  short-circuit (`(a < d) | (d < b)`).
- **Still asm.** `MotoAi::Lean` (476 instructions) and `MotoAi::Ground`
  (466), not tried.

## Group B, more functions

- **`MotoAi::Copy`** (a model copied from another, then set up) matches.
  The view matrix is copied three, two, then three words through a pointer
  (as chunk_09's `MatCopy`; a struct assignment gives four-register
  groups), with **each word in its own variable**: reusing three variables
  for the eight words made each one a single long-lived pseudo, and GCC
  gave them other registers (13 off). This is #298's "one variable doing
  two jobs" rule. The block at 0x1B4 is copied as the original does it,
  words and two vectors (`Ctr43`).

## The functions

| Function | State | Notes |
|---|---|---|
| `MotoAi::Crash` | matches | the bike's byte at 0x188 set |
| `MotoAi::PutBack` | matches | five values cleared |
| `MotoAi::Bounce` | matches | the velocity set from a direction |
| `MotoAi::Copy` | matches | a model copied from another |
| `MotoAi::Lean` | matches (group D20d) | each linked bike's lean, drawn matrix and parts |
| `MotoAi::Accel` | matches | the value at 0x33C |
| `MotoAi::Behave` | matches | the bikes' chase states and flags |
| `MotoAi::PickLane` | matches (group D28) | the linked models: their gaps and lanes |
| `MotoAi::Ground` | parked (wave 5) | each linked bike's floors, ground state and wheels: 466 built, 52 aligned (group D80c) |
| `MotoAi::AtStop` | matches | a table row's flag |

## Second pass

- Built with `-fmove-all-movables` (the Makefile's CFLAGS for the chunk, group A's finding in the techniques): every matched function still matches, and the parked ones it touches come closer. `MotoAi::PickLane` went from 146 to 95 off.

## Group B, large functions

`MotoAi::Behave` (480 instructions: each linked bike's chase state, then its
flags) matched from 126 off with:
- the `m_438 > 0` test nested in its own `if` (not one more `&&`);
- the walk's last test written `own != m->m_54`;
- the slot's value a signed byte;
- the third rule's two indices read into locals first (`k = c->m_80`,
  `i = m->m_218`, `j = i + 1`); with only `j` a local it got worse;
- the flags for game mode 2 as an `if`/`else if` chain, not a `switch`.

## Wave 5 (group 3e)

`MotoAi::Lean` (476 instructions, never tried before) is written and
parked, far off. It walks the linked bikes as `MotoAi::PickLane` does: the
lean flag at 0x14C from 0x2A0, the drawn matrix at 0x2C4 (the model's
turned by the lean, `MatMul`) or the model's own, the position
copied into it (sunk by 0x35C's count), the parts' angles and offsets
in the bike's 0x330 block (`Parts43`, SVECTORs copied with
`lwl`/`lwr`), and 0x14A when the next section allows less speed than
this one. The angle's divisor is 0x6488 (`(m_D4 << 12) / 0x6488`,
the multiplier 0xA2F96525 with a shift of 14).

What's left is the saved registers: the original keeps the divisor's
multiplier, -0x14000, 1, 2, `&r` (the turn matrix, 0x20), the sine
table and `own` in them, and rebuilds every other stack address and the
cosine table's at each use (hoisted pseudos that got no register). Here
`&out`, `&out.t` and `&o` get them (they're used more than once, and
loop.c merges the same address used in two blocks into one pseudo), so
`own` is spilled and the frame is 8 bytes bigger. The turn matrix through
an inline taking its address, and the two matrix blocks as inlines (their
frames then don't share slots: 0xD8), didn't help.

`MotoAi::Ground` (466 instructions, never tried before) is written and
parked too, far off. For each linked bike: the floor cell under it and
its height and normal (`CollSurface::FindFace`, `CollFace::Height`, the state at
0x220 moved on: `St43`), whether it's on the ground (0x158, with the
landing's and take-off's flags at 0x34C and 0x358), its height from the
race's height map by the cell's kind (`Own43::m_C64`), a wall's push
(`CollPos::Move`, then the model's third virtual taking the wall's
normal by value and 0x666), the pitch's rate at 0x444, and the two
wheels' points (0x234, 0x240) from its matrix turned by its three angles,
each then put on its floor (0x24C, 0x250). The matrices are an inline
(`Turn43`): its locals as one frame slot at 0x58 gives the original's
frame of 0x130 (0x140 with them in a block). Left: the spilled stack
addresses (0xF0-0x104 hold the hoisted addresses of locals, `own` in
0xF0) and the registers they leave; the ground test loads 0x158 later
in the original.

## Wave 8 (group 3l)

The greedy pass kept, parked: `MotoAi::PickLane` (91 to 63: `done = 1`
after `k = 0`).

### Wave 8 (group 3l), second batch

`MotoAi::PickLane`: 91 to 6 off. The aligned sweep's split (`bits &=
0x3F;` apart, 33 to 17 aligned), then by hand: the first test inverted
with its `done = 1` in the `else` (the original lays it out last, after
the third branch's `j`), the third branch's `done = 1` before `k = 0` (in
the other order cross-jumping merged it with the first's), the bit tests
as `== 0` (`!(...)` gives `xori`), bit 0 tested by the `while` itself
rather than in the `if`, and `own != m->m_54` in the loop's test (`bne`'s
operands). Left: the next model's mask is loaded with `$a1`/`$a0` for the
table and its index where the original has `$a0`/`$a2`: the index or the
row in locals, the mask split or not, didn't move them; the permuter's
only zero was a `n->m_210++; n->m_210--;` pair.

### Wave 8 (group 3l), third batch

The safe sweep kept: `MotoAi::Lean` (291 to 173 aligned: a `do` around
`VecRotate(&r, &s, &o)` and others), `MotoAi::Ground` (235 to 190).

## Wave 9 (group 3m)

`tools/try_func.py --fields` on `MotoAi::Ground` (167 aligned to 162):
- The original loads the three angles at 0x298-0x2A0 whole (`lw`), where
  GCC narrowed the direct copies into the `SVECTOR`s (`lhu`). Reading them
  into `int` locals first keeps the `lw`.
- In the no-floor branch, the normal's y and z are stored through
  `&m->m_328` (`sw $fp, 0x4($v0)`) and its x directly.

The other differences it lists (`lb`/`lbu` at 0x4, the `lw` counts at 0x4
and 0x8) are from different bases, not wrong members.

## Wave 12 (group 3p)

`MotoAi::Lean`: 155 to 149 aligned. `int k = 0` before the
`m_494 & 0x100` test (the original sets it in the `bnez`'s delay slot,
shared by both arms), and the turn's sine and cosine read into `int`s
first (`lh`, as the original; read into the matrix directly GCC used
`lhu`), with `r.t` cleared from `t[2]` down. Tried as well:
- `MATRIX *pr = &r;` with only `pr->m[1][1] = 0x1000` through it (the
  original's one store off `$s3`, `sh $t6, 0x8($s3)`): `&r` is then
  hoisted into a saved register and `own` gets `$fp` as in the original, but
  `&out.t` (0x54) keeps its saved register where the original has the
  sine table's address, and the count goes up (159; all of `r` through
  `pr`, 165).
- `MATRIX out, r;` (162).
The constant 8 of `(8 - m_35C) * 50` is hoisted too: the original
rebuilds it in `$t7` (a hoisted pseudo with no register), and its dead
`slti $v0, $v0, 0x9` after the `subu` looks like a test whose branch
jump2 deleted.

`MotoAi::Ground` (162 aligned): the original's frame, for the next try.
The bike's probe `v` is at 0x18 (its address hoisted into `$s5`; one `v`
for the body and the wheels' blocks is far worse, 225). The wall block has `n` at
0x28, `p` at 0x38 and the by-value copy at 0x48 (then 0x10 and
`$a1`-`$a3`). The matrix block's `f` is at 0x28 too, over those, with `w` at
0x68 (in `$s4`) and `x` at 0x58; `Turn43`'s matrices are `r` 0x78,
`t` 0xA0, `q` 0x58, `s` 0xC8 and the angles 0x98, 0xC0, 0xE8. The wheels'
`v`/`n` are 0x88/0x78 and 0xA8/0x98. The spilled hoisted addresses are
`own` at 0xF0, then sp+0x6C (`q.t`), 0x3C (`f.t`), 0x58, 0x78 and
0x98 at 0xF4-0x104. Slots shared between blocks like that suggest
temporaries (struct values returned or passed by value) more than
block locals.

`MotoAi::Lean` with chunk_42's inlines (see that write-up): the turn
matrix built by `RotY43(&r, s, c)` gives the original's stores exactly
(the 0x1000 through `&r` in a saved register, `sh $t6, 0x8($s3)`; 151
aligned), and with the product as `MulT43(&r, &m->m_2A4, &out)` too,
`out.t` is built at each call as in the original. But the 0x1000 is then
hoisted into `$fp` (`own` moves to `$s7`, the sine table gets no
register), and the count goes up (196). The sine table's pseudo, used
once, loses to the 0x1000 on live length (priority 48 each, `own`'s 93),
where the original gives it `$s7` above `own`. Not kept.

## Wave 13 (group 3q)

`MotoAi::Lean`: 149 to 34 aligned (473 of 476 instructions built).
- The cosine read as `rcossin_tbl[i][1]` (the original's `D_800BF3A2` is
  the sine table plus 2): the sine table's pseudo then has 4 references
  and gets `$s7` over `own` and the 0x1000, with `RotY43(&r, l)` (the
  table read inside, the stores in the original's order) and
  `MulT43(&r, &m->m_2A4, &out)`. `&r` is then set before the table in the
  prologue, as in the original.
- `m->m_14C` as `if (a <= 0x80) { ... } else { v = 1; }` (the original
  lays the 1 out last).
- `Vec43 p`'s block widened over the four parts' blocks: their
  temporaries go to 0x20 as in the original.
- The last block's `m_46C` in a local `k`: that gave `$t3` to the
  constant 7, and every struct copy's reload registers moved from
  `$t3`-`$t6` to the original's `$t4`-`$t7` (168 to 47 aligned).
- The position written into `m_34->t` through `TCopy43` (the stores at
  0x14-0x1C off the matrix, no `addiu`), and `B28`'s vector through
  `SetV43` and `VecCopyL43`.
- The dead `slti $v0, $v0, 0x9`: `if (n < 9) { d *= 50; } else { d *=
  50; }` (a workaround, commented; jump2 cross-jumps the two arms).
Left: the last block loads `m_210` and `m_46C` after the row's pointer
where the original loads `m_210`, `m_468` and `m_46C` first and copies
`m_468` from `$a1` to `$a2` in the first test's delay slot (three
instructions). A `j` for `m_210`, `Lim43` as an inline taking `b` and
`k`, and the whole block as an inline taking `m_468` and `m_46C` didn't
move them.

`MotoAi::Ground` (162 aligned, unchanged): the original's slot map is
reproduced by three changes. The probe `Vec43 v` moves to the loop
body's scope (0x18 stays taken). The wall block declares `Vec43 n, p` (n
0x28, p 0x38) and passes `n` itself by value (the copy at 0x48, no `w`).
And `Vec43 x, w` go in a block after `Turn43(m, &f)` (x 0x58, w 0x68,
over `Turn43`'s freed frame at 0x58-0xF0, `f` at 0x28 over `n`). But
the frame is then 0x120, not 0x130, and the count goes up (188): the
original also hoists five addresses out of the loop and spills them
(`q.t` 0x6C, `f.t` 0x3C, `q`/`x` 0x58, `r` and the first wheel's `n`
at 0x78, `e1` and the second wheel's `n` at 0x98, in 0xF4-0x104 with
`own` at 0xF0). Ours hoists only `w`'s. Each of those is an address
used in two blocks (`Turn43`'s and a wheel's, or two calls), so the
original's wheels and matrices take those addresses where ours doesn't.
Lead: the wheels as an inline whose frame lands on `Turn43`'s, or
`Turn43`'s matrices as block locals at those offsets.

## Wave 14 (group 3r)

`MotoAi::Lean` (34 aligned, unchanged). The original's last block, read
off its registers: `b` (`m_468`) in `$a1` for the first limit, then `r0`
takes `$a1` (b's register, b dead there) while a copy of `b` in `$a2`
serves the second limit, whose `v` and `r1` share `$v0` (the `<<= 1` in
place, the `bne`'s slot a `nop`). So the second limit's `b` is a second
pseudo, copied at the join after the first `if` (reorg moves the copy
into the `beqz`'s slot). None of these gave it (all 34-35 aligned, 473
or 474 instructions):
- `i = m->m_210`, `b`, `k` read first, then the row pointer (no change:
  the scheduler places the loads);
- the second limit reading `m->m_468` (and `m->m_46C`) again, `b2 = b`
  in either place, `if ((b = m->m_468) < v)` in one or both limits
  (chunk_55's copy recipe);
- the limit as an inline (`b`, `k` parameters) for the first, the second
  or both; reading `m_468` itself (`Lim43k(m, v, k)`: 474, `$t1` for
  `m_210 << 2` as the original, but `v` copied to `$a0`); reading both
  fields itself (476 instructions but 156 aligned: the constant 7 loses
  `$t3` again);
- the second limit without `r1` (`v <<= 1` and `v < r0`).

## Group 3t

`MotoAi::Lean`: 34 to 31 aligned. The lean's turn (`VecRotate(&r,
&s, &o)` then `VecAdd(&o, r.t)`, each in its own `do`) through
one inline taking the matrix and both vectors (`Xf43(&r, &s, &o)`, no
`do`s): the original builds `$a1`/`$a2` (`&s`, `&o`) before the input's
three stores, the last of them in the call's delay slot, which the
inline's arguments give; with the `do`s around the inline instead, 34.
The `slti` workaround's two arms are still needed (one multiply: 155).
An inline for the last block's two section speeds (`Top43(m, v, b, k)`,
for the original's copy of `b` into `$a2`): 34, the loads still late.
Left: that block's `m_210`, `m_468` and `m_46C` loaded after the row's
pointer (the original loads them first).

## Group 3u

`MotoAi::PickLane` (6 aligned, unchanged). The local alloc dump of the
`bits` block: `c->m_28` (pseudo 155) and `n->m_210` (161) have the same
priority (4 refs over 6), and `n->m_210 << 2` (164) is allocated before
both and takes `$a0`. Because `c->m_28` lives past that shift in sched1's
order, it can't share `$a0` and takes `$a1`. In the original it does
share it. `rows` or `row` locals, the index in a local, pointer
arithmetic for the row: all 6.

## Group 3v

`MotoAi::PickLane` (6 aligned, unchanged). The `bits` block in sched1
(`-fsched-verbose=5`): the `n->m_210` load (286) and the `c->m_28` row
base's `addu` (284) are ready in the same cycle and the load wins the
tie, so it goes after the `addu`. `c->m_28` then dies before the load,
`n->m_210` and its `<< 2` share `$a0` and `c->m_28` takes `$a1`. The
original's registers (`m_28` and the shift in `$a0`, `m_210` in `$a2`)
need the load before the `addu` in sched1's order. `int j = n->m_210;`
before the read emits the load first, but it is still ready together
with the `addu` and wins the tie again (6); a row pointer local, or the
index scaled first (`(n->m_210 << 2) + (char *)...`, `j * 4`): 6.

## Group 3w

`MotoAi::PickLane` (6 aligned, unchanged). In the `.lreg` chain (sched1's
order) `c->m_28` (155) lives from its load (insn 274) to the row base's
`addu` (284), and `n->m_210` (161, tied to its `<< 2`) from 286 on, so
the two don't overlap; local alloc still gives `c->m_28` `$a1`, not
`$v1` (free after 280) or `$a0`. Not explained yet. The index in a
variable live in other blocks (`done = n->m_210;`, so it's a global
pseudo and can't be tied to the shift) gives the shift `$a0` and the
index its own register, as the original, but `c->m_28` keeps `$a1` and
the bike pointer moves (16 aligned). Also 6: the row through
`Ent43 *e`, `*(Row43 **)((char *)... + n->m_210 * 4)`, the row's index
added first (`(n->m_1F8 + rows[...])->m_0F`), a local for `n->m_1F4`.

## Group 3y

- `MotoAi::PickLane` (6 off), #683's lead (untie `n->m_210` from its shift):
  the row read in steps (`Row43 **rs = c->m_28[...].m_08;`, or the row
  `Row43 *r = ...[n->m_210];` first), the index in a local (`int j =
  n->m_210;`), the index scaled by hand through a byte pointer (`* 4` or
  `<< 2`), and `c` through a local copy: all 6, the same registers.
- Greedy sweeps (aligned) on `MotoAi::Lean` (31) and `MotoAi::Ground`
  (162): nothing better.

## Group 3x

`MotoAi::PickLane` (6 aligned, unchanged). Its row block has well over
three local quantities, so local alloc qsorts it and the sort of three
(matching_techniques.md) isn't the cause. The `$a1` for `c->m_28` is
local alloc's widened lives ("An insn between two neighbours"): its
life stretched one insn each way covers the `addu` before its load
(the `* 5` chain in `$v0`, `n->m_1F4` dying in `$v1`) and the load of
`n->m_210` after its last use. That load is tied to its `<< 2` and the
row's `addu`, so its quantity has more references, is allocated
first, takes `$a0`, and `c->m_28` gets `$a1`. The same model gives the
original's registers if `n->m_210` is not tied to the shift: `c->m_28`
then gets `$a0`, the row `$a1` (stretched over `$a0`'s shift) and
`n->m_210` `$a2`, as the original. So the lead is whatever stops that
tie. A global index (`done = n->m_210;`) stops it, but sched1 then
loads it before `c->m_28` (16 aligned). Locals for the index, the row
pointer, `n->m_1F4` or `n->m_1F8`, a `u8` for the byte and pointer
arithmetic for the row: all 6.

## Group 3ad (#706 sweep)

`MotoAi::Ground` (162 aligned) is the reverse of #706: the original hoists
more stack addresses into the loop's preheader (`q.t` at 0x6C, `f.t` at
0x3C, `q`/`x` at 0x58, `r` at 0x78, spilled to 0xF0-0x100), while ours
rebuilds `q.t` at each of its three uses. `Vec43 *qt = (Vec43 *)q.t;` in
`Turn43`, or the product-and-translation as an inline taking the three
matrices by pointer (`Comp43(&r, &t, &q)`), compile to the same
instructions as before (frame addresses passed to an inline are
substituted, and CSE folds the pointer back). The frame's slots differ
throughout (the original's `f` at 0x28, its first block's `v` alone at
0x18), so that comes first. `MotoAi::Lean` (31) and `MotoAi::PickLane` (6)
have no stack-address differences.

## Group 3ag (permuter)

`MotoAi::PickLane` (6 aligned): 30 min (`-j1`), 17.3k iterations, nothing
beat the base (score 30).

## Group 3ah (assignment sweeps)

`MotoAi::PickLane` (6 aligned, unchanged): the next model's mask read with
its values (the segment index, the rows, `n`'s index, the column, the
row) each inline, in a fresh local or (the ints) in `d` or `done`, two
orders of the sets, and the mask in `bits`, `d` or `done`: 66 and then
972 variants (`-j1`), none better. The matched reads of the same table
(chunk_42's at line 834, this chunk's at 1223) are written as ours.

## Group 3ak (long permuter run, `-j4`, 90 min)

`MotoAi::PickLane` (6 aligned, unchanged): 142k iterations with weights
favouring natural rewrites (chunk_40's write-up), `--keep-prob 0.7`:
nothing beat the base (score 30).

## Group D4

`MotoAi::Lean` (31 aligned): a 75-minute `-j4` permuter run with the
natural weights (base 1320, best 975: the parts' pointer in a temporary
before the angle's stores, 40 aligned written plainly). The last block's
declarations in all 24 orders, with the lane in a local of its own used
by both rows or by the first: none better.

## Group D4b

`MotoAi::Lean` (31 aligned). The original's last block keeps `m_468`
in `$a1` for the first row, copies it to `$a2` at the first `if`'s join
and puts the first threshold in `$a1`: one variable that holds `m_468`
and then the threshold. Written that way (`int r0 = m->m_468; ... if (r0
< v) v = ... + r0; b = r0; r0 = v;`, the second row through `b`), the
copy and those three registers come out as the original's, but the count
is 29: the block's loads (the lane, `m_468` and `m_46C` first in the
original, `m_46C` into `$t0`) still come in our order, and no
declaration order of the four (48 variants, the lane in a local or not)
moves them. An inline for the threshold, given `b` or `m->m_468` as its
argument, with or without the doubling: 32 to 35.

## Group D6

`MotoAi::PickLane` (6 aligned, unchanged), from local-alloc.c's
`combine_regs`. Local alloc ties the shift's output to `n->m_210` (the
input that dies there) whenever all three of these hold. If any one
fails, the shift gets a quantity of its own, and the widened-lives
model then gives the original's registers (Group 3x):
- the input has a quantity: it is local (one block, one death);
- the output has none yet: it is local, so `reg_qty == -2`;
- the input dies in the insn.
So the original had `n->m_210`'s value used again after the shift, or
global, or the shift's result global. A variable `j` for the lane, set
in both the `m_490 == 2/5` branch (`j = n->m_1B4.m_lane; k = j;`) and
the bits block: 6, with the same registers (CSE uses the load's pseudo).
A row pointer local with `j`: 6. `done` reused for the lane (global, so
sched1 moves its load first): 16.


## Group D14

`MotoAi::Ground` 162 to 157 aligned: the height map's cell read through a
pointer to the position (`Vector3 *pos = &m->m_64;` in the `p` arm). The
original reads `vx` at 0x64 off the bike and `vz` through `$s2 =
&m->m_64` (set in the `bnez`'s slot, then used again for the wall's
copy); ours now has the pointer but CSE still folds both reads. As an
inline taking the pointer (`MapHeight43(p, &m->m_64)`), the same. The
cell's kind (`m_220->m_00->m_04 & 7`) is `lb` in the original: GCC
narrows the `s8 & 7` to `lbu`, also through an `int` local. The hoisted
stack addresses (above) are still the main difference.

## Group D21

- `MotoAi::Ground` (157 aligned): the locals' addresses saved to the stack
  at the top are a different set (the original's `0x6C`, `0x3C`, `0x98`,
  `0x78`...; here `0x2C`, `0x38`) and `$s3`/`$s5` are swapped: the frame's
  layout first, not pins. Nothing tried.

## Group D23

`MotoAi::Ground` (157 aligned, unchanged). `Turn43`'s body written in
place, in a block of the loop body: its locals take the original's slots
from 0x58 (`q`, `r`), and five stack addresses are hoisted out of the loop
and spilled as the original's are, but the three `SVECTOR`s go elsewhere
(into freed slots: the inline's frame keeps them between the matrices as
the original does) and the frame is 0x120 (194-197). The original's
`Turn43` passes `q.t` fresh to `VecRotateGte` and from the hoisted pseudo
to `VecAdd`, `f.t` from its pseudo to both: so an inline with its frame
(the layout) whose `VecAdd`s see pointer values. `MATRIX *pf = &f` passed
in, or `f->t` through a local in the inline: the same code (157).

## Group D20c

`MotoAi::Lean` from 31 to 20 aligned, every opcode in place (476
instructions). The last block's loads: in the `-dS` dump `m_46C` and the
lane are set once, so sched1 raises them to the top priority when ready
and they fill the row's load delays.

- The lane pinned to `$v1` and `m_46C` to `$t0` (`register int i
  asm("$3")`, `register int k asm("$8")`), with D4b's shape for `m_468`
  (`r0` holding it and then the first speed, `b` a copy for the second
  row): the section's, the spilled track's, the lane's and `m_468`'s
  loads come in the original's order, and the lane's `sll $t1` with them
  (26). Every subset of pins on the lane, `r0`, `k` and `b` was tried
  (16): these two are the best. The declarations' order doesn't matter
  (24 orders, all the same), and a `DELAY_SLOT_BARRIER()` after the
  loads changes the whole allocation (270-280 aligned).
- The copy `b = r0` before the first test and the first row through `b`:
  `m_46C`'s load then comes first too, and the first `lbu`'s delay is
  the original's `nop` (23, 475 built).
- The second row's speed a variable of its own pinned to `$v1` (`register
  int v2 asm("$3")`, the lane's register, dead by then): the original's
  instruction count, the `bne`'s `nop` (20). Pinned to the original's
  `$v0` it is 29 (the threshold, the copy and the lane's shift move to
  other registers; with those pinned too, 28-31). Each of the three pins
  is still needed (22 to 25 without one).

Left: the spilled track's reload comes after the lane's load (sched2),
the first row's element address and the product take `$v0`/`$v1` the
other way round (a pointer to the element, the sum written either way,
the product pinned: the same or worse), and the second row's speed is in
`$v1`.

## Group D20d

`MotoAi::Lean` matches (20 aligned before). In the order it was found:

- The spilled track's reload after the lane's load: sched2 keeps the
  order of loads of equal priority as sched1 left them, and reload
  puts the reload right before the first use of the track (the
  `m_lists` load). In the `-dS` dump, sched1 moves the pinned lane's load
  only when nothing else is ready, and a load into a register set once
  (a pseudo, or a hard register like a pinned `$t2`) is raised to the top
  priority. `m_lists` pinned to `$t2` behind an `OPAQUE` (a second set,
  which removes the boost), loaded before the lane, with the section
  pinned to `$a0`, gave the original's order (20 to 19).
- The rows' element addresses: `((u8 *)row + (pt << 5))[0xE]`, the
  pointer first, gives the original's `addu` (the row's register; an
  index puts the shifted index first, docs/matching_techniques.md, "A
  pointer sum's operand order"). 14.
- The second row's speed unpinned and set in one statement (`v2 = ... <<
  11`, the original's load into a temporary): 6.
- The first row's speed (`v`) takes `$a0`, its preference from the
  byte it is shifted from, once the products are right. A
  `CLOBBER_REG("$4")` after the first row's test makes `$a0` conflict
  with it, and it takes the original's `$v1`. That matched (with the
  products and the intermediates pinned to `$v0` in both rows).
- Then each workaround was removed in turn: the `OPAQUE`, the section's
  pin, the lane's and `m_46C`'s pins (D20c), the `m_lists` pin and both
  rows' product pins all went. What is left is the byte addressing of
  both rows and the clobber. Without the clobber it is 5; with the
  first row indexed as before, 15; with `m_46C` read at each use, 142.

## Group D28

`MotoAi::PickLane` matches (6 aligned before). The lead from Group D20d
(`combine_regs` ties `n->m_210` to its `<< 2` only while the input is
local, the output new and the input dying there) taken literally: the
lane read into `j` and kept live past the shift by an empty volatile asm
(`KEEP_LIVE(j)`, new in `include/match.h`) gives `c->m_28` `$a0`, the lane
`$a2` and the row `$a1`, as the original; the row's index `n->m_1F8`
pinned to `$v1` then puts the scaled lane in `$a0` and the rest in
place. Without the pin it's 6 again (the scaled lane in `$v1`), without
`KEEP_LIVE` 6. Tried first: pins alone. The lane pinned to `$a2` and the
scaled lane to `$a0` (written `o + (int)rows`, the index first as the
array's own sum is) came to 1 with the table pinned to `$a0`, but a
pinned load (a hard register's set, never raised by sched1) is placed
above the loads before it, in every order of the declarations; the lane
reused for the row's index (two sets) floats up the same way (16).


## Group D34

`MotoAi::Ground` 157 to 158 aligned, but 443 to 337 off by position: it
now builds 466 instructions with the original's frame (0x130) and every
local in the original's slot, the base the hoisting work needs. Three
changes, from group 3q's slot map: the turn's matrices written in place
in a block of their own (`MATRIX q, r; SVECTOR e1; MATRIX t; SVECTOR e2;
MATRIX s; SVECTOR e3;`, `Turn43` dropped), with `f` around it and `Vector3
x, w` in a block after it (x 0x58, w 0x68, over the freed matrices); the
first probe `v` in the loop body's scope (0x18 stays taken); the wall
block's `Vector3 n, p` in that order with `n` passed by value itself (the
copy at 0x48). The `SVECTOR`s as one-element arrays: the same code.

Left: written in place, every stack address passed to a call is a pseudo
hoisted out of the loop (`&r`, `&t`, `&q`, `&f`, `&s`, `q.t`, `f.t`, ...);
the original hoists `q.t`, `f.t`, `x`, `w` and the wheels' `n` (0x78,
0x98) and passes the turn's other addresses fresh, its `VecAdd`s taking
the hoisted `q.t`/`f.t` and its `VecRotateGte`s fresh ones. With the turn
as the inline again (its addresses substituted) or its products through
chunk_43's `MulT43`, or its rotations through an inline, the layout moves
(173-184). `0x1000` is hoisted (`-dL`: insn 99 moved, the wheels' copies
matched to it) but gets no register, where the original gives it `$fp`
and the `1` `$s7`; ours gives the `1` `$fp`. The first two floor blocks
copy the cell into `$s2` (the third doesn't); one `c` for those two
blocks gives the copy but a longer build (467, 156). `m_64.vy >
m_324` in the ground test loads `vy` first, as the original (148), but
adds an instruction; the height map's `if (p)` first, 161.

## Group D34b

`MotoAi::Ground` still 158 aligned (337 off by position, 466 built), still
parked. What loop.c does with the stack addresses (`-dL`, `-dumpbase`): it
hoists every one passed to a call in the turn block (frame offsets 120,
160, 88, 108, 200, 40, 60, 104 relative to the frame pointer, insns
1474-1483 in the preheader), the turn's `&q` matched with `x`'s (both 88)
and `&r` with the first wheel's `n` (120). The original's preheader has
`q.t` (0x6C, spilled to 0xF4), `f.t` (0x3C, 0xF8), `x` (0x58, 0xFC), `w`
(0x68, `$s4`), both wheels' `n` (0x78 at 0x100, 0x98 at 0x104), `v`
(0x18, `$s5`), `0x1000` (`$fp`) and `1` (`$s7`). Its turn passes `&r`,
`&t`, `&q`, `&s`, `&f`, `r.t`, `t.t`, `s.t` and, to `VecRotateGte`, `q.t`
and `f.t` fresh; only the `VecAdd`s take the hoisted `q.t`/`f.t`. So in the
original, the same address 0x58 (0x78) is a hoisted pseudo for `x` (`n`)
and a fresh `addiu` in the turn: the turn's were never movables there (a
moved one would have matched them). Two ways for that: an address pseudo
used once with no label in between is substituted into its use by loop.c
(the `reg_single_usage` case in `scan_loop`), so it is never hoisted; or it
is computed off another pointer (`m->t` through an inline's parameter) that
CSE doesn't fold into the frame-pointer form, so it doesn't match.

Tried: the first product through chunk_43's `MulT43(&r, &t, &q)` makes its
`VecRotateGte`'s and `VecAdd`'s addresses fresh, as the original's (158 to
146 aligned), but `&r`, `&t` and `&s` are still hoisted and the build is
464 instructions (416 off by position), so it isn't in; the second product
through it as well, 173 (457 built); either `VecRotateGte` through
block-local `MATRIX *` pointers: no change.

## Group D44: `MotoAi::Ground` (158 to 135 aligned, 464 built)

D34b's reading, taken further: the original's hoisted addresses are the
ones a pointer held, set where CSE can't fold it back into the frame
address. `f`'s block opened before the `m_44C` block (its slot is the
same), with `Vector3 *ft = (Vector3 *)f.t;` at its top, before that
block's branches, and `ft` passed to both `VecAdd`s: loop.c hoists `ft`,
and `VecRotateGte`'s `f.t`, written as the address, stays fresh, as the
original's (158 to 135; `ft` gets `$s0` where the original spills it to
0xF8).

The other hoisted pseudos can't be set that early: `q` (`q.t`), `x` and
`w` share slots with the turn's locals, so their blocks open after it.
What's left of the preheader is ours: CSE merges the turn's repeated
frame addresses (`&r`, `&t`, `&q`, `&s`) into one pseudo each and loop.c
hoists them, where the original passes each fresh (a single-use pseudo,
substituted by loop.c's `reg_single_usage` case, or no pseudo at all);
`0x1000` still loses `$fp` to the 1.

## Group D59: `MotoAi::Ground` (135 to 101 aligned, 465 built)

- **The wheels' slots.** The original's wheel blocks have `n` at 0x78
  and `v` at 0x88, then `n` at 0x98 and `v` at 0xA8 (over the turn's
  matrices); ours had both at 0x38/0x28. Both blocks moved into the `x,
  w` block (after the second `VecCopy43`), the second nested at the end
  of the first, each declaring `Vector3 n, v;` in that order, give the
  original's four slots (132 aligned alone: the registers move first).
- **The wheels' `&n`.** The original's no-cell arm stores `n.vx` and
  `n.vz` at their offsets and `n.vy` (the `0x1000` in `$fp`) through the
  hoisted `&n` (spilled to 0x100 and 0x104): `Vector3 *pn = &n; n.vx = 0;
  pn->vy = 0x1000; n.vz = 0;`, as the first floor block's `m_328` (125).
- **The products through an inline.** `MulR43(&r, &t, &q)` (`MatMul`
  and the translation's `VecRotateGte`) for both products: the inliner
  substitutes the frame addresses, so they're passed fresh as the
  original's, the matrices keep their slots, and `0x1000` and `1` get
  `$fp` and `$s7` (101). The rotations' `MatRotationSV_44` plus the
  translation's clear through an inline the same way (`RotSV43`) make
  every turn address fresh, but alone or with the products they're
  101-169 (the best with all five, 157); the whole turn as an inline
  taking the caller's matrices, 167-171 (the frame 0x120: `q.t` goes
  fresh too).
- Left: the hoisted `&r`, `&t`, `&s` (the rotations' calls), `q.t`'s
  register, `w` (the original's `$s4`; through a pointer, `pw->vz =
  0xCF5`, as the original's store, 128) and `ft`, which isn't hoisted
  any more (the original's 0xF8). `OPAQUE` on each turn address (a
  statement-expression copy) keeps them from being hoisted but costs
  moves: 138-227. A greedy sweep from 101 gave 100 with a swap that
  reorders a call's argument and its store; not kept.

## Group D59b: `MotoAi::Ground` (101 to 90 aligned, 466 built)

- The ground test as `!(m->m_64.vy > m->m_324)`: `vy` is loaded first,
  as the original's, and the build is now the original's 466
  instructions (D34 had it at 148 then, one instruction longer).
- Tried from 101, no change or worse: one cell variable in the first
  and third floor blocks (the original computes the cell straight into
  the register it tests there; CSE merges the copy either way, 101); the
  height map without the `pos` pointer (101) or without its `do` (96),
  `h`'s read without its `do` (96), `d = 0` before `if (p)` (92), the
  kind read as `(s8)` (no change: still `lbu`); `MatRotationSV_44`
  alone through an inline (`Rot43`) for each of the three rotations,
  120-155 (all fresh, the build shortens to 461: the original spills
  some of the hoisted addresses); `q.t` through a pointer at the turn's
  top, 115; `VecAdd(&x, f.t)` with the address, 101; `w` and `x`
  through pointers (`pw->vz = 0xCF5`, the original's store), 128-129.

## Group D61: `MotoAi::Ground` (notes, nothing kept, 90 aligned)

- **The rotations through an inline, alone or mixed.** Each subset of
  the three `MatRotationSV_44` calls through a one-call inline (`TRot43`)
  is worse, 120-155 (all three: 142, 461 built). With all three through
  it, `-1` (the `k != -1` tests) gets `$fp` and `ft` isn't hoisted.
- **The first wheel's `cell = 0` early.** The original sets the first
  wheel block's `cell` (`$s3`) in the delay slot of the turn's last
  `VecAdd`, before `w`'s stores, so the source sets it before the `x, w`
  block's calls. `Cel43 *cell = 0;` at the top of the `x, w` block
  (dropped from the wheel block): 126 with the rotations written in
  place, but 102 with all three rotations through `TRot43` (21 opcode
  runs out of place, against 26 at 90, and 463 built). On that base the
  preheader is the original's except that `x` (0x58) has `$s4` where
  the original gives it to `w` (0x68), and `ft` isn't hoisted.
- **Why `x` keeps `$s4`.** Once a hoisted address is in a hard register,
  the constant addresses an inline passes for the same slot come out
  as that register too (`addu $a2, $s4`), with or without `-fno-gcse`.
  The original's fresh `&x` in `VecRotate`/`VecAdd` and hoisted `x`
  (0xFC) in `VecSubTo`/`VecAddTo` therefore need `x` spilled, not in a
  register. On the 102 base: `Xf43(&f, &w, &x)`, or an inline taking
  `(m, w, x, t)` with `ft`, 141; `Vector3 *px = &x;` for the last two
  uses, no change (CSE folds it); `pw` for `w`'s uses, 137-156; `w`
  through `SetV43` (with the inline): `w` gets `$s5`, but `x` keeps
  `$s4`, `0x1000` loses `$fp` and the frame is 0x128 (154).
- **`ft` hoisted.** Setting `ft` after the `m_44C` branches (same block
  as its uses, so loop.c moves it) hoists it, but `&f` too, and 0x1000
  loses its register (124; with the inline above 99, but 468 built).
- Lead: the 102 base (the three rotations through `TRot43`, the first
  wheel's `cell = 0` at the `x, w` block's top) plus the original's
  allocation of `x` and `w`: `w` in a register and `x` spilled, without
  `0x1000` losing `$fp`.


## Group D63: `MotoAi::Ground` (notes, nothing kept, 90 aligned)

On D61's 102 base (the three rotations through `TRot43`, the first
wheel's `cell = 0` at the `x, w` block's top):

- **What the hoisted 0x58 pseudo serves.** In ours, `x`'s address pseudo
  (hoisted to the preheader, `$s4`) has 12 weighted references against
  `w`'s 5, which are spilled. It serves `x`'s four uses and also the second
  `MulR43`'s `&q`: the rotation block's `q` shares the slot at 0x58. The
  first `MulR43`'s `&q` stays fresh. The original passes `&q` fresh to
  both, `&x` fresh to `VecRotate` and `VecAdd`, and the spilled copy
  (0xFC) to `VecSubTo` and `VecAddTo`. `&w` is in `$s4`, and the
  original even stores `w.vz` through it (`sw $t1, 0x8($s4)`; `vx` and
  `vy` go to `0x68($sp)` and `0x6C($sp)`). For that, `x`'s hoisted
  pseudo must rank under `w`'s, so `q`'s and `x`'s first uses must not
  be merged into it.
- Tried, worse: `x`, `w` or both declared in the enclosing block (the
  rotation block's slots move, 154-181); `Vector3 w, x;` (158); `pw`
  for all of `w`'s calls, with `w.vz` through it or not (151-152).
  `KEEP_LIVE_G(x)` (a struct) does not compile ("cannot reload integer
  constant operand"). `-fno-rerun-cse-after-loop`, `-fno-rerun-loop-opt`
  and `-fno-strength-reduce` leave `$s4` on `x` (102-107).

## Group D71: `MotoAi::Ground` (notes, nothing kept, 90 aligned)

On the 90 build: a pointer to `x` for its last two uses (`VecSubTo`,
`VecAddTo`), set before or after `VecRotate`, is folded by CSE (no
change); `w` through a pointer for its three calls, 120. chunk_30's
`CModuleMr3::CameraFollow` (group D71b there) found that the original used an
enclosing block's vector as a product's temporary where the C had a
block local, which put that address in a saved register and moved the
slots. Not tried here: whether a temporary of this function (the
wheels' or the turn's) is likewise one of an enclosing block's.

## Group D78: `MotoAi::Ground` (notes, nothing kept, 90 aligned)

- **`w.vz` through a pointer (the #1149 rule).** The original stores
  `w.vx`, `w.vy` as `0x68($sp)`, `0x6C($sp)` and `w.vz` as `0x8($s4)`,
  with `&w` in `$s4`: `w.vx = 0; w.vy = 0; pw->vz = 0xCF5;` with `Vector3
  *pw = &w` at the block's top. The `x, w` block then has the original's
  shape: `pw` takes `$s4` (9 references over 356, 758), the three stores
  and `VecRotate`'s arguments match. With `pw` for `w`'s other calls as
  well: the same. But it costs elsewhere (119 aligned, 468 built): `x`'s
  hoisted address (12 references, 1003) still takes a saved register
  (`$s3`) and serves all four of `x`'s uses, where the original passes
  `&x` fresh to `VecRotate` and `VecAdd` and has the spilled copy (0xFC)
  for `VecSubTo` and `VecAddTo`, and `ft` (0xF8) is spilled in the
  original but in `$s0` in ours.
- On that base, `VecRotate` and `VecAdd` through an inline `XfT43(&f, pw,
  &x, ft)` (so `&x` is a constant there, through integrate), with or
  without `px = &x` for the last two uses: 118, `x` still one pseudo
  everywhere. With `-fmove-all-movables` (chunk_43's flags) every set of a
  pseudo to `sp+0x58` in the loop is hoisted and matched into one, so the
  original's fresh `&q` and `&x` must be uses that are never a pseudo's
  set: arguments loaded straight into their registers.
- Left as D63: `x`'s hoisted address ranking under `w`'s, with `pw` the
  next step once that is found.

## Group D80b: `MotoAi::Ground` (90 to 82 aligned, 465 built)

- **Why every `sp+0x58` was one pseudo.** `-dt` (`gccdump.cse`) shows
  it. Written `(Vector3 *)q.t` in the caller, the translation's address
  is expanded as `&q` into a pseudo plus 0x14. CSE folds the sum to a
  constant, but the `&q` pseudo stays, and CSE then replaces every later
  `sp+0x58` in the same extended block with it: the second `MulR43`'s
  `&q` and the bare `&x` an inline passes. That is the pseudo loop.c
  hoists into a saved register. With the translations through an
  accessor (`MatT43(&q)`, `return (Vector3 *)m->t;`, chunk_17's
  `MatTrans17`), the address is formed inside the inline with no `&q`
  pseudo, and the later uses stay fresh. `ft = MatT43(&f)` the same
  way.
- **`x` fresh, then hoisted.** `VecRotate` and `VecAdd` through an
  inline taking `&x` bare (`XfT43(&f, &w, &x, ft)`), then `px = &x;`
  for `VecSubTo` and `VecAddTo`. This is the original's: `&x` fresh in
  the first two calls, and `px` hoisted and spilled for the last two
  (ours 0x100, the original's 0xFC). With D78's `pw` for `w.vz`, `w`
  takes `$s4`, and `x`'s block is now the original's code but for the
  spill slot and `ft`'s register (82). `r.t` goes through `AddT43(qt,
  &r)`, so it is fresh as the original's.
- **The lead: all six of the original's hoisted addresses.** On top of
  this, the three rotations through a one-call inline (`TRot43`) and `ft
  = MatT43(&f)` set after the `m_44C` block give exactly the original's
  hoisted set: `q.t`, `ft`, `w`, `x` and the two wheels' `&n`. That reads
  119, 465 built, because `ft` takes `$s7` (the original spills it to
  0xF8) and every saved register after it moves one down. With `ft` at
  the block's top it is not hoisted (138, 461 built). `TRot43` for `t`
  and/or `s` only: 107-133. `ft` moved without `TRot43`: 102 (469
  built). What's left is to get `ft`'s priority under the five others
  without moving its set.

## Group D80c: `MotoAi::Ground` (82 to 52 aligned, 466 built, 332 to 134 off by position)

From D80b's lead (the three rotations through `TRot43`, `ft = MatT43(&f)`
after the `m_44C` block: the original's six hoisted addresses, 119):

- **Why `ft` outranked the others.** `regprio` gave `ft` 7 weighted
  references (prio 390, over `0x1000`'s 367). The third use was CSE's:
  with `ft` set in the same extended block as the second product,
  `MulR43`'s `VecRotateGte(&s.t, &f.t)` took `ft` for `&f.t`, where the
  original passes it fresh (`addiu $a1, $sp, 0x3C`). Set after that
  product, `ft` has 5 (prio 279) and is spilled (124), but then the `-1`
  of the `k != -1` tests takes `$fp`: the original has one more saved
  register in use than ours.
- **The extra register is the first wheel's cell.** The original's first
  two floor blocks copy the cell (`cell` `$s0`, `c` `$s2`; the wheel's
  `cell` `$s3`), the third doesn't. `Cel43 *c` declared once in the loop
  body for the floor's block and the first wheel's (D34's "one `c` for
  those two blocks") gives the floor's copy; the first wheel's `Cel43
  *cell = 0;` declared at `f`'s top (before the `m_44C` block) gives it a
  life across the turn, so it ranks under the wheel's `&v` pointer and
  the copy and takes `$s3`. `pw` then gets `$s4`, `&v` `$s5`, `g` `$s6`,
  the 1 `$s7` and `0x1000` `$fp`, the original's (124 to 52; the cell's
  declaration in the `x, w` block or just set there, 115-124).
- **`f.t` with no variable.** `VecAdd(MatT43(&f), MatT43(&q))` and
  `XfT43(&f, &w, &x, MatT43(&f))`: loop.c hoists the two sets and
  matches them into one pseudo, created after `q.t`'s, so its spill slot
  (0xF8) follows `q.t`'s (0xF4) as the original's. As a variable, its
  pseudo is made where it's declared (at `f`'s top, before `q.t`'s), and
  the two slots were swapped (52 to 46). `TRot43` is still needed
  (without it 103-157).
- **The kind read first.** `kind = m->m_220->m_00->m_04;` before the
  height map's `do { h = o->m_C64; } while (0);`: the original's `lb` and
  load order, and the build is the original's 466 instructions (46 to 52
  aligned, the kind's `$v0`/`$v1` swapped, but 294 to 134 off by
  position). Without the `do`, 464 built; masking the kind early, 468.
- Left: the height map's `pos` (the original's `addiu $s2, $s1, 0x64` in
  the `bnez`'s slot, `vz` read through it), the first wheel's `cell = 0`
  (the original sets it at the turn's end, ours at `f`'s top) and its
  copy (`cell` and `c` share `$s3`), the `m_44C` block's and the
  rotations' store order, and the `x, w` block's scheduling around
  `VecAddTo`.

## Group D88: `MotoAi::Ground` (52 aligned to a match)

From D80c's 52 (466 built, every saved register and spill slot the
original's), each step measured alone and kept in this order:

- **The height map's `pos` (52 to 38).** The original reads `vx` at
  `0x64($s1)` and `vz` through `$s2`, set in the `bnez`'s slot. In ours
  CSE folded `vx`'s read (a bare register address) and combine then
  folded `vz`'s, the pointer's only use left, into its set. `Vector3 *pos
  = &m->m_64;` before `if (!p)`, in the block that ends with the branch,
  keeps it: combine doesn't cross blocks. The `bnez` round the `j` then
  comes out as the original's (with the set in its slot, reorg no longer
  inverts it into a `beqz`), and `h = o->m_C64;` loses its `do` (with
  it, 469 built). A `register ... asm("$18")` pin changes nothing;
  `OPAQUE(pos)` keeps it but the reads are scheduled apart (52-62).
- **The index's sum (38 to 35).** `x` and `z` as locals, in that order,
  summed `z + x`: the original's `addu $v1, $v1, $v0` (the sum in `z`'s
  register). Written `z_part + x_part` inline, `z` is loaded first.
- **The translations' clears (35 to 29).** `r.t[0] = r.t[1] = r.t[2] =
  0;` (so `t[2]` first), for all three matrices.
- **The first wheel's copy (29 to 26).** `OPAQUE(c)` after `c = cell;`:
  CSE replaced `c` with `cell` in the wheel's block (both `$s3`); the
  original keeps the copy in `$s2`.
- **The first wheel's `cell = 0` (26 to 23).** Set just before the turn's
  last `VecAdd`, as the original's (in its delay slot), with `Cel43 *cell;`
  still declared at `f`'s top. Alone that's 96-101: sched1 sinks the set
  to after the `x, w` block's last use of `&m->m_64` (`$s2`), and the
  cell takes `$s2`. `DELAY_SLOT_BARRIER()` right after the `VecAdd` keeps
  the set above the call, and reorg still puts it in the call's slot.
- **The wheels' copies (23 to 21).** `VecCopyL43` (all three loads, then
  the stores) for `m_234` and `m_240`, where `VecCopy43` interleaved
  them. With both, the first copy's pointer took `$v1` (the original's
  `$v0`) and the second copy's values moved one register up: `VecAddTo`
  is declared returning `Vector3 *`, so its call sets `$v0`, and local
  alloc's stretched lifetime for the pointer reaches it. `VecAddTo43`, a
  `void` alias of it (`asm("VecAddTo")`), 21 to 8. `VecSubTo` as `void`
  too changes nothing.
- **The angles read first (8 to 0).** `{ int z = m->m_2A0; e3.vx = 0;
  e3.vy = 0; e3.vz = -z; }` and the same for `e1` (the `y` block around
  all three stores): sched1 has the load, and `&r`'s `$a0`, above the
  `m_44C` block's stores, as the original's (`y` in `$a2`). Without the
  block (`e3.vz = -m->m_2A0;`) it's as before.
