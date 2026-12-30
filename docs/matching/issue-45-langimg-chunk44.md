# The game's chunk_44: sound objects and their lists (#45)

A sound object class (its vtable at 0x0C, `gHudItemVtable`) and two
subclasses (`gHudTextVtable`, `gHudSpriteVtable`), lists of up to 16 of them with
the first free place kept, arrays of them made with `new`, the
position of a sound on the screen, and the channels' resets. One file,
`src/langimg/chunk_44.cpp`, 0x800692EC-0x8006B3B0.

50 functions, all matching (the last, `MotoAi::Wheels`, in group D20d).

The "sound objects" turned out to be the HUD's items (texts and sprites drawn
on a screen; include/langimg/hud.h): `HudItem`, `HudText`, `HudSprite`, their
list `HudList` and the feeds' places. The text below keeps its first reading.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, one
small global (`gHudTextItems`). `gHudTextObjects` is built with one `la` here, as
in chunk_45: declared an `int`, not an array.

## Notes

- **`new T[n]` with a constructor.** The original allocates, then calls
  the constructor on each element through a guarded loop that counts
  down to -1 while the pointer goes up:
  `i = n - 1; if (i >= 0) do { ctor(q++); } while (--i != -1);`
  (`HudTextPool::Alloc`, `HudFeed::Alloc`). A plain `for (i = n - 1; i >= 0;
  i--)` tested `>= 0` at the bottom instead.
- **An `int` argument stored in a `short`.** `HudTextPool::Alloc` stores its
  count unextended and uses the extended value: `int n` stored, `short k
  = n` used.
- **The virtual call's type.** Calls through vtable slot 8 matched with a
  function returning `int` (`VCALL2`), others with `void` (`VCALLV`):
  the result's type changes the registers even when it's ignored.
- **A loop guarded with `i > 0`.** `HudList::Clear` tests `i > 0` before a
  loop that runs down to 0, so a list of one is left alone (`i =
  n - 1; if (i > 0) do ... while (--i >= 0);`); the searches
  `HudList::HasId` and `HudList::RemoveId` have the same shape.

Parked: `HudItem::Place` (the position scaled: registers, 19 off),
`HudItem::Draw` (a key-off: one register, 8 off), `HudSprite::Draw` (a
sound played: two loads swapped, 4 off), `HudList::FirstFree` (the first free
place: the original tests the first item before its loop, 21 off).
Still asm: 13 functions of 43 to 276 instructions, among them
`HudItem::MoveTo` (the GTE's leading-zero count).

## Second pass

- `HudItem::Draw` and `HudSprite::Draw` match: both are virtual functions that pass their second argument on untouched (`HudItem::Draw(o, a)` calls the vtable's entry 7 with it), and the entry's function returns nothing.
- `HudList::FirstFree` matches: the list's first item tested before a `do` loop counting down (`if (!*p++) { r = 0; goto done; } do {...} while (*p++);`).
- New: `RumbleVSync` (the channels' pattern steps each frame), `HudText::DrawAt` (a text sound drawn), `HudTextPool::Add` (a text kept in the buffer: the sound's address as `(r * 5 << 4) + base`), `HudTextPool::Remove` (a text taken out), `HudList::AddText` (a text sound added: its five stores in the order x, y, colour, -1, index, found by trying all 120), `HudList::Update` (expired sounds removed, a `do` loop) and `HudList::Draw` (a player's sounds drawn) match.
- `HudFeed::Draw` (a group drawn with a box over its view) is written and parked, 36 off: the packets' constants and `ADD_PRIM`'s registers.

## Group 3

- `HudItem::Update` (a sound's move at frame `now`: between its two ends set
  by `HudItem::MoveTo`, the position from `MULSHIFT` of the distance by the
  fraction done, `((now - first) << 16) / (last - first)`, with a shift of
  `s + 16`; past the end, the end, and the move cleared) matches as
  written. `Snd44`'s 0x18-0x30 are now the move's fields.
- `HudItem::MoveTo` (the move set up: from now plus a delay to plus a
  length, both ends shifted left by the larger of `30 - lzc(distance)`
  per axis, with the existing `GTE_LZC`) is parked, 6 off, registers
  only: the original takes the leading-zero count in `$v1` and 30 in
  `$v0`, GCC the other way round. `GTE_LZC` as separate `mtc2`/`mfc2`
  statements gets 30 into `$v0` but moves the other registers (20 off);
  an early-clobber output, a `u32` or `short` count, the subtraction
  written other ways and a permuter run (7000 iterations, nothing better) didn't
  help.
- **`MotorConfig::ApplySetup`** (a bike's motor set up from its chosen parts: each
  gear's ratio from the gearbox's, final drive's and wheel's factors, the
  gear count, and four values scaled by the engine's) matches. The parts'
  table is `Parts44`, and `Motor` (`include/langimg/motor.h`) now has ints
  at 0x2C, 0x38, 0x40 and 0x54. Three things made it: each scale read
  into its own block-local `int` (one reused variable shifted every
  register; read in the `MULSHIFT` call, the table's offset wasn't folded
  into the load), the scaled fields read back after they're stored
  (`m->m_40 = v; m->m_40 = MULSHIFT(m->m_40, sc, 12);`), and the last
  value an `int` stored to the short `m_26` and read back for the
  division (`m->m_26 = k; m->m_26 = (m->m_26 << 12) / m->m_34;`).
- **`Rumble::Update`** (a player's pad vibration picked each frame: the
  pattern from the bike's speed, a landing, a crash's shake, with two
  counters per player) is written and parked, 145 off, a first draft with
  the original's tests and stores. The original keeps the player's index
  times 4 in two saved registers (`$s0` and a copy in `$s3`) and uses one
  or the other per access, and reaches the second counters through their
  own base (`st + 2`); ours has one index and folds the 8 into each
  access.

## Second wave, group 3

- `HudItem::MoveTo`: the leading-zero count through an inline function or a
  statement expression, into the difference's own variable, as a tied
  `"0"` operand, a non-`volatile` `asm`, and `30 - lz` spelled `-lz + 30`
  or through a local 30 gave nothing better than the 6 off.
- **`HudItem::Place`** (the sound's position on the screen, scaled when
  it's far; parked at 19 off) matches. The second coordinate's result is
  a variable of its own, set in both arms (`if (far) c = scaled; else c =
  b;`: scaled in place, the original's copy of `b` in the other arm was
  missing), and the two sums are added into the locals before the stores
  (`a += oa; c += ob; o->m_34 = a; o->m_36 = c;`). With the sums in the
  stores the registers of the whole function moved (the two coordinates'
  loads swapped). The permuter found that storing `m_36` first gave the
  original's registers, which pointed at the locals.

## Third wave, group 3

- `MotoAi::Wheels` (the lean pass over the ring of bikes: each one's lean
  rate from its speed, its three lean targets from the force's
  difference, clamped and eased a quarter of the way) is written and
  parked, 82 off, registers only. The original keeps its three division
  constants out of the loop (two in `$fp`/`$s7`, one spilled to the
  stack) and the turn vector's address in `$s6`. Only
  `-fmove-all-movables` gives that, so chunk_44 now builds with it, and
  every other function in the chunk stays identical. The turn is
  `v = a / 4;` and then the clamp of `-v` in a block, and the vector's
  y and z go through a pointer to it (`pt->y`), its x not. Left: the
  original clamps into `$v1` and copies the result to `$s0`, and from the
  spilled constant's reload on it uses one register higher for the
  speed, the state and the constants (`$a1`/`$a2`/`$a3` for our
  `$a0`/`$a1`/`$a2`). The clamp into a temporary gives the copy but one
  more instruction elsewhere (144 off). A 15-minute permuter run found
  only a copy of the state for its second test (90 off).

## Wave 4 (group 3)

- `HudItem::MoveTo`: 6 to 5 off with y's distance taken into a local
  before its test (the permuter's). The leading-zero count is still in
  `$v0` where the original has `$v1`. Not it: the count written into
  `sx`, 30 in a local, `-lz + 30`, the asm split in two, a register
  variable in `$v1` (37 off).
- `HudFeed::Draw` (36 off): the original builds the mode packet from
  the pointer it already has in a register (`addu $v0, $t1, $zero`,
  stores at 0x24 and 0x28, then the global stored back and the second
  `ADD_PRIM` through that register), so the C is
  `p = (u32 *)(gPacketNext + 0x24); p[0] = ...; p[1] = ...;
  gPacketNext = (char *)p; ADD_PRIM44(gOt + 1, p);`. With that the
  function has the original's length (128 to 127 built), but its
  registers differ more (44 off), so it isn't applied. What's left is
  register allocation: the packet pointer and the two colour constants
  (`$a2`, `$a3`, `$t0`) and `ADD_PRIM`'s `$a1`.

## Wave 6 (group 3h)

- `HudItem::MoveTo`: 5 to 2 off with the first count's subtraction in
  `do { } while (0)` (`sx = 30 - lz;` alone: the `GTE_LZC` in it, or
  the whole branch, stays at 5). `tools/regprio.py` showed why it
  helps: the count (one pseudo for both branches) had 4 references over
  6 against the shift's 8 over 13, so the shift was allocated first, took
  `$a3`, and global alloc gave the count `$a3` too (they don't conflict).
  The loop level gives the count 5 weighted references and the priority
  over the shift: it takes `$v1`, as the original, and the shift still
  gets `$a3`. Left: x's distance in `$v1` where the original has `$v0`.
  Local alloc won't give it the same register as the 30 that follows,
  though in the lreg dump the 30 is set after the asm that reads the
  distance; with the `do` the 30 (weighted 4 refs) takes `$v0` first.
  Not it with the `do`: the asm as separate `mtc2` and `mfc2`
  statements, a memory clobber on it, 30 in a local, x's distance in a
  local or before its test (18-25).

## Wave 8 (group 3l)

`HudFeed::Draw` matches (36 off). The mode packet through a pointer of
its own, copied from the reloaded `gPacketNext`: `q = (u32 *)gPacketNext;
q[9] = 0x01000000; q += 9; q[1] = 0xE1000240; gPacketNext = (u8 *)q;`,
then the link on `q` (34 off; one pointer for both packets gave the box
the mode packet's register). Both links as a statement expression
(`ADD_PRIM44_E`, ui.h's `ADD_PRIM_E`; 23 off), the last bump `q += 2` in
a `do { } while (0)` (the greedy sweep's, 4 off), and the box's colour
in a local (`grey = 0x808080`) so it's loaded before the code word
0x3A808080 as in the original. Every one of those is needed (4 to 30
off without any one).

The greedy pass kept, parked: `MotoAi::Wheels` (82 to 58: `v = a; v /=
4;` and a `do` around the bike's store), `Rumble::Update` (145 to 123: a
`do` around `st[i]++`, two independent stores swapped).

### Wave 8 (group 3l), second batch

The aligned sweep kept: `Rumble::Update` (a `do` around `Rumble::s_pattern[i] =
5`, 83 to 80 aligned).

### Wave 8 (group 3l), third batch

The safe sweep kept: `MotoAi::Wheels` (33 to 32 aligned, a split).

## Wave 9 (group 3m)

`Rumble::Update` (73 aligned to 69): the original reads the two shake flags
through `&p->m_190` (`addiu $a2, $s6, 0x190`, then `lb $v0, 0xC3($a2)`).
That inner struct is now named `Shk44`, and the C reads it through a
pointer, `Shk44 *q = &p->m_190;`. `--fields` reported these as 0xC2/0xC3
against 0x252/0x253: same members, different bases. Also tried: the
second counters through their own base (`int *st2 = st + 2;`): 68 aligned,
but 181 by position and 204 instructions built, so it was dropped.

`MotoAi::Wheels`: `v = MotoBase::GetSteerAngle(b) + (v = v * 0xB33 / 4096);` puts
the sum's operands in the original's order (30 to 28 aligned), but it
isn't kept. What's left there is the next call's argument being set
early (`addu $a0, $s2` in the rounding branch's delay slot) and the
halving done in place in `$s0`.

## Wave 10 (group 3n)

The greedy sweep (aligned): `Rumble::Update` 69 to 66 aligned with a `do`
around `st[2 + i]++`. Its swap of the `Rumble::s_pattern[i] = 0` and
`Rumble::s_strength[i] = 0` stores (64) was dropped: the original stores them
in the C's order.

`MotoAi::Wheels` (30 aligned): the clamp of `-v` through a temporary
(`int c = n < -0x1000 ? ... : n; v = c;`) gives the original's copy into
`$s0` in the `st == 2` test's delay slot and its instruction count up
to the sum (32 aligned with the sum's operands swapped), but not the
halving in place, and it is worse overall, so it isn't kept.

## Wave 11 (group 3o)

`MotoAi::Wheels` (30 aligned): 35 combinations of the sum (in one
expression, through a temporary for the getter's value, `v = (g + v) /
2`), the clamp (as now, through a temporary, as `if`s) and the quarter
(`v = a; v /= 4;` or `v = a / 4`): none under 28 aligned (the known
`v = MotoBase::GetSteerAngle(b) + (v = v * 0xB33 / 4096)`, 58 by position), the
clamp through a temporary 32-34, `v = a / 4` 52.

## Wave 12 (group 3p)

`Rumble::Update` matches (125 off, 66 aligned, to 0):
- The two counters per player as a struct of two arrays (`Rumble44`,
  `st->m_00[i]` and `st->m_08[i]`) in place of `int *st` with `st[i]` and
  `st[2 + i]`: the original adds the index to the base (`addu $v0, $s4,
  $s0`), and reaches the second array 8 bytes off that sum (`sw $a0,
  0x8($a1)`) or off `st + 8` kept in `$t1`. 66 to 49 aligned.
- The strength's ternary as an `if`/`else` with a store in each arm
  (the original builds the address in both arms and stores once after
  the join), the landing's pulse in the original's order
  (`Rumble::s_pattern[i] = 5` first, then the strength from `st->m_08[i]`,
  reloaded after that store), and the earlier sweeps' `do`s dropped: 49
  to 1.
- `any = 1` after the jump's `Rumble::s_pattern[i] = 3`: 0.

## Wave 17 (group 3u)

- `HudItem::MoveTo` matches (2 off before), and the `do` is gone. Two
  changes together: one variable for both distances (`dd = x - ox;` in
  the first branch, `dd = y - oy;` before the second test) and a count
  declared in each branch (`int lz;` in each block). The `.greg` showed
  why the 2 were left: x's distance was a pseudo local to its block,
  and local alloc kept the 30 (whose life spans the whole block) in `$v0`,
  so the distance went to `$v1`. As one variable with y's, the
  distance is a global pseudo and gets `$v0`. On its own that broke the
  count: `oy` then prefers `$v1` (it dies in the `sllv $v1` of the last
  block), and global alloc's first pass skips a register that a
  conflicting pseudo prefers, so the shared count took `$a3`. Counts
  local to their blocks are allocated by local alloc, which doesn't look
  at preferences, and get `$v1`. Neither change alone matches (the
  shared variable: 13 aligned; counts per block: 26).

## Group 3v

`MotoAi::Wheels` (30 aligned, unchanged). Read off the original's
registers: the quarter is `a / 4` with its operand copied into `$v0`
(expand_divmod's temporary, the copy in both arms of the sign test) and
the result in `$s0`. The clamp's result is a separate pseudo (`$v1`),
copied into `v` in the `st == 2` test's delay slot, and `-v` sits in
`$a0` (a's register). `v = a / 4;` with the clamp into a block-local `c`
(`int n = -v; int c = n < -0x1000 ? ... : n; v = c;`) gives the
division's copy, the clamp's branches and the copy into `$s0` as the
original. But `n` and `c` both prefer `$v1`/`$a1` (`.greg`), so `n`
(allocated first) takes `$v1` and `c` `$a1`, and everything after is one
register up: the speed in `$a2`, the state in `$a3`, and the hoisted
constants' reloads from `$t0` (58 aligned, 277 instructions: the
known `nop` for the next call's argument). Declaring `c` first gives `c`
`$a1` (its `$v1` is pruned for `n`). Neither `a = -v` for `n`, nor the
clamp as `if`s or split ternaries, nor a `do` around `v = c` gave
better than 25-34 aligned, and none of them under 276 instructions.

## Group 3w

`MotoAi::Wheels` (30 aligned, unchanged). Where Group 3v's shared
`$v1`/`$a1` preference of `n` and `c` comes from (`.greg`: both list
3 and 5, the division copy's are 2 3 5): global alloc's
`expand_preferences` gives the register an insn sets the preferences
of a register that dies in it, when the two don't conflict. So `n`
inherits `v`'s through `n = -v` (`v` dies there) and `c` through
`v = c`. Neither `n` nor `c` lives in a single block (the ternary
spans three), so declaring one inside a block (#661) doesn't make
local alloc take it. Reusing `a` for the clamp (`a = n < ... : n;
v = a;`) gives `st` and the speed the original's registers but loses
the division's copy of `a` (33 aligned). Also tried: `n = -(a / 4)`
(65), a `do` around `n = -v` or around the clamp (58).

## Group 3y

A greedy sweep (aligned) on `MotoAi::Wheels` (30): nothing better.

## Group 3ad (#704 sweep)

`MotoAi::Wheels` (30 aligned) is the only function of chunks 30-44 with
GTE macros, and its only one is `GTE_LZC` (one input, one output), so
#704's split of a multi-operand macro has nothing to split; the
differences are the temporaries of the distance's scaling.

## Group 3ae (workarounds reviewed, none removed)

- `HudFeed::Draw`'s `do { q += 2; } while (0)`: `q += 2` plain, `gPacketNext = (u8 *)(q + 2)`
  or `&q[2]`, `gPacketNext += 8`: 19 off; the ADD_PRIM and the step in one `do` (a macro's
  shape): 36. Kept.

## Group D3

`MotoAi::Wheels` (30 aligned, unchanged). The clamp through `c` (`int c
= n < -0x1000 ? ... ; v = c;`) gives the original's copy into `$s0`, and
`v = a / 4` the original's division into a fresh register (`addu $v0,
$a0` then `sra $s0`), but the speed (`m_278`, read once) then takes `$a2`
over the state (`tools/regprio.py`: 13043 to `st`'s 10588) and every
register after shifts one up (57 aligned). `c` declared before `n`, the
call's sum written `v * 0xB33 / 4096 + MotoBase::GetSteerAngle(b)` or through a
local, the speed in a local: no better.

## Group D3c

`MotoAi::Wheels` (30 aligned, unchanged). In 40 minutes (-j3, 27.8k iterations), the
permuter's best was the clamp in a variable declared at function scope
(`c = n < -0x1000 ? ... : n; v = c;`). By itself that is 34 aligned
(133 off by position, an instruction more), with 4 runs out of place
instead of 7. It doesn't matter whether `c` is declared in the function,
the `if`, the block or the clamp's own block, or is `unsigned`. Adding
`v = a / 4` (the division into a fresh register, as the original's
`addu $v0, $a0` and then `sra $s0`) gives 3 runs. But the registers move
one up from the hoisted constant on (the constant in `$t0` where the
original has `$a3`), 58 aligned. In the original the clamp takes `$v1`
and the negation `$a0`; ours gives the negation `$v1`, so `c` takes
`$a1` and pushes the speed and the state up a register. The clamp written
without `n`, as an `if` chain, or on `c` itself: 58-59 aligned. The
sum and halving after `MotoBase::GetSteerAngle` (the original computes it all in
`$s0` and halves in the next call's delay slot) written in four other
ways: 57-68 aligned.

## Group D13

`MotoAi::Wheels` (30 aligned, unchanged). The turn's clamp as the same
variable negated and clamped in place (`v = -v; v = v < ... : v;`, 34),
through an inline clamp given `-v` or `-(a / 4)` (64 to 65), or an `if`
chain on `v` or after `a /= 4` (no better), crossed with the getter's
sum and halving as one statement or through a local for the getter's
value (31): nothing at or under 30.

## Group D20c

`MotoAi::Wheels` from 30 to 10 aligned, every opcode in place (276
instructions):

- The getter's call through an inline that takes the halved sum as an
  argument and returns it (`v = Get44(b, (MotoBase::GetSteerAngle(b) + v * 0xB33 /
  4096) / 2, &w);`, the inline storing `MotoBase::GetBarAngle(b)` through `w`).
  The `-dS` dump shows why: the block's insns all have priority 1, so
  sched2 keeps their RTL order, and a direct call's `$a0` move comes out
  last before the `jal`. Through the inline the move is emitted before
  the sum and the halving; reorg then takes it into the rounding
  branch's delay slot and the halving goes into the `jal`'s, as in the
  original (the sum and halving in `$s0` in place, 30 to 13). The same
  mechanism as chunk_53's `Begin53`.
- The turn's quarter as `v = a / 4` (the division's copy into `$v0`)
  with the negation pinned to `$a0` and the clamp to `$v1`, copied into
  `v` in the `st == 2` test's delay slot: as pseudos both inherit `v`'s
  `$v1`/`$a1` preference (Group 3w) and everything after moves a
  register up. Without the inline the same pins gave 19.
- The lean's clamp pinned to `$v1` and its shift to `$a0` (13 to 10).

Left: `a` takes `$v1` where the original has `$a0` (five instructions;
pinning it loses the division's copy, 29; `a` reused for the negation,
an `OPAQUE` on it, a copy out of a pinned multiply, a ternary or a
block-local multiply: no better), and the quotient by 25736 is built in
`$a1` for `$v1` (five; the quotient pinned to `$v1` moves the
schedule, 12-14; unpinning the clamp, 13-14).

## Group D20d

`MotoAi::Wheels` matches (10 aligned before). The two register
differences left by group D20c:

- The turn `a` in `$a0`: pinned (`register int a asm("$4")`), with the
  product built in a pseudo `p` and copied (`a = p`; pinned and assigned
  directly, the whole product is built in `$a0`). The quarter's division
  needs the original's copy into `$v0`: `a / 4` of the pinned value drops
  it, and a copy behind `OPAQUE` divided by 4 takes `$v1` (its
  preferences no longer include `$v0`). The rounding written by hand on
  the `OPAQUE` copy, `a2 >= 0 ? a2 >> 2 : (a2 + 3) >> 2`, gives the
  original's code. The same without the `OPAQUE`, or without the pin:
  worse (5 to 160 off).
- The quotient by 25736 in `$v1`: `tools/localalloc_trace.py` shows
  local alloc trying the quotient over its life stretched by an insn
  either side (`fake_birth`/`fake_death`), where `$v1` is held by the
  pinned clamp's last use (the shift) before and by the next block's
  `m_330` load after (allocated first, over its own stretched life). In
  the original the clamp was a global pseudo, which local alloc doesn't
  see. The quotient pinned to `$v1` (`register int z asm("$3")`) with the
  shift no longer pinned to `$a0` matched; with the shift pinned the
  schedule moves (12). On the way: the `m_54` load taken out of the
  `do { } while (0)` (raising its priority over the quotient's) gave the
  quotient `$v1` with the clamp unpinned, but the clamp then took `$a0`
  (its preference from the pinned shift).
