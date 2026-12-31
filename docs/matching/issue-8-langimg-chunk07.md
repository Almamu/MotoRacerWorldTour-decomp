# The game's chunk_07: a pool of linked nodes (#8)

A pool of up to 1600 nodes in 200 slots: each slot a position, a size and
its first node; the nodes linked to each other by their distance in the
array. Then the slots' visibility, a table of random fractions, and the
particles' and slots' drawing. One file, `src/langimg/chunk_07.cpp`,
0x8001F7E4-0x80021154.

24 functions: 20 match, 3 are parked, 1 is still asm.

## The settings

As chunk_06: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks; its one small global is the random table's reference count,
`gRandomFractionsRefs` (`langimg.chunk_07_*`).

## The types

`Node` (0x38 bytes): `m_next` and `m_prev` at 0x26 and 0x2E are
distances to the linked nodes, `-32000` (`NODE_NONE`) when there's none;
`m_slot` at 0x36, -1 when free. `NodeSlot` (0x18 bytes): a position, a
size, the first node at 0x16. `NodePool`: the nodes, 200 slots, the
nodes' count and two cursors. A handle is the node's index and the
slot's, `(node << 16) | slot`; a handle whose node has moved to another
slot is stale.

## A node's ends

`SkidMarks::Place` (the matrix and width from `SkidMarks::Start` and
`SkidMarks::Add`) places a node's two ends, `-w/2` and `w/2` on x, by the
matrix (`VecRotate`, then the GTE's `VecRotateGte` with the matrix
already set), grows its slot's box to them, turns the previous node's
position towards the new one and stores the angles (`Ang07`, three
shorts at the slot's 0x10). The node's position (0x06, 0x0E, 0x16) and its
direction's x and z bytes (0x1E, 0x1F) are stored last, in 1/32.

Parked at 6 off. What got it there: the slot indexed each time
(`p->m_slots[slot]`, not a pointer), the copies as inlines with locals
(`VecCopy07`) so the two copies of the slot's position load twice, the
second rotation in an inline (`Rot07`) so its address is a temporary,
the previous node's position and the angles read in one group, and `&h`
taken into a pointer local just before the midpoint calls (`Vector3 *ph =
&h;`), which lets the delay slot of the call before them build the
address into `$s7` as the original (it held the `a2` move). Left: the
last copy into `h` swaps `$v0`/`$v1` (its halfword in `$v1`, the
original's `$a1`); a copy through a block of locals, a `short` local for
the first field, and a second pointer to `h` did not change it.

## The functions

| Function | State | Notes |
|---|---|---|
| `Particles::Draw` | matches | the particles drawn as sprites (group D103: pins, `do`s and reused variables for the registers, one empty asm for `n`'s life) |
| `Particles::DrawStreaks` | matches | the particles drawn as lines from their last position (group 1ak: written as its twin, the rotation and translation as one asm per instruction) |
| `Particles::DrawLines` | matches | the frame's queued lines drawn the same way (group 1ak, as `Particles::DrawStreaks`) |
| `Particles::OnTexturesLoaded` to `SkidMarks::FreeNode` | match | a node's links, a slot's first, the pool reset and given memory, a slot emptied, a node taken out |
| `SkidMarks::Place` | matches | a node's ends and its slot's box (wave 2) |
| `SkidMarks::Advance` | matches | the node cursor |
| `SkidMarks::Start`, `SkidMarks::Add` | match | a position added in a new slot, or linked to a handle's |
| `SkidMarks::Draw` | matches | the frame: visibility into the scratchpad, then the draw |
| `SkidMarks::Cull` | matched | the slots' visibility (as chunk_06's `Frustum::SphereVisible`), wave 4 group 1b |
| `SkidMarks::DrawSeen` | hand-written | the slots drawn as lines (wave 2: `config/langimg/handwritten.txt`) |
| `RandomFractionsInit` | matches | the random table, made by its first user |
| `PosFromVec_07` | matches | a vector to an `SVECTOR` |

- **A copy through an inline.** `SkidMarks::Start` copies the position into
  its slot; field by field, or through locals, GCC computes the slot's
  address as `p + (i * 24 + 4)`; the original's `(p + i * 24) + 4` came
  only from an inline (`VecCopy`) taking the slot's vector, with the
  values read into locals first in x, y, z order.
- **A return inside the branch.** `SkidMarks::Add` has two copies of the
  return (one jumping to the epilogue): `return handle;` inside the
  successful branch as well as at the end. `handle` itself is the
  result, set to -1 when stale.
- **A wrapped `short` compared as unsigned.** `(u16)++p->m_12CA == 200`
  gives the original's `andi 0xFFFF`; without the cast GCC sign-extends.
- **A `short` index from an `int`.** `SkidNode::Link` takes an `int` and
  indexes with `n[(short)d]`: the stored halfword is the `int`, the
  multiplication the extended value.
- **Loads first.** `PosFromVec_07` copies three halfwords with all three
  loads before the stores: read into locals.

## Group 1: the particles' lines (`Particles::DrawStreaks`, `Particles::DrawLines`)

Both written and parked. `Particles` moved to `include/langimg/particle.h`
(chunk_06 moves them, this chunk draws them), and its first 0x2580 bytes
are a hundred more `Particle`s: the lines queued for the frame
(`m_lines`, only their two positions used), their count at 0x2580
(`m_nlines`). Each is a `LINE_F2` (tag `0x3000000`, code and white
`0x40FFFFFF`): both ends relative to the camera, shifted right by 5,
through `rtpt` (the second end as V1 and V2), `avsz3`, and linked by
hand (`ADD_PRIM`). The particles' version skips the dead ones, links at
the ordering table's entry `z - 50` and counts what it drew in
`m_4B0E`.

- **The translation cleared through one register.** Both set the GTE
  translation to 0 with the 0 in `$s4` (`$s5`), a saved register nothing
  else uses: it's the reload register for an `asm` operand that is a
  constant. Written `GTE_SET_TRANS(0, 0, 0)` (or with a local 0), reload
  needs three registers for the statement and pushes two more saved
  registers that are never used; `GTE_SET_TRANS_0()`, one `"r"(0)` operand
  for the three moves, takes one, and both functions came to the
  original's length.
- **The differences before the shifts.** The original subtracts the
  camera from all six coordinates, then shifts all six: written as six
  locals (`ax = e->m_pos.vx - cx`), then `ax >>= 5` for each. With
  `(e->m_pos.vx - cx) >> 5` in one expression they come out in pairs.
- The camera's matrix is loaded through `$v1` and `$a0`
  (`GTE_SET_ROT_VA`), the GTE's other fixed sequence.
- Left in both: registers. The camera is in `$a3` (the original's
  `$a2`), the matrix's address in `$a1` (`$v0`), the Z scale factors'
  quotients and each line's two ends swapped, the ordering table and its
  limit in each other's registers. The particles' version also sets its
  loop counter at the top of the function in the original.

## Wave 2, group 2: `SkidMarks::DrawSeen` is hand-written

`SkidMarks::DrawSeen` (the node slots drawn as lines through the GTE) uses
`$s6` as a scratch register: it spills values to `0($sp)` to `0x28($sp)`
and reloads them between uses, restores `$s6` after its last use, and
runs `rtpt` and `avsz3` without the `nop`s GCC's GTE macros put before
them. No compiler wrote that; it's listed in
`config/langimg/handwritten.txt`.

## Wave 2, group 3: `SkidMarks::Place`

Matches, from 6 off: chunk_68's `VecSubTo` (`a - b`) is called
through a `void` declaration (`VecSubToV`, an `__asm__` alias),
as chunk_12 calls it. Declared returning its destination, GCC gave the
last copy's loads the other registers. The permuter found it, from a
base made by a script that turns the headers' structs and the chunk's
declarations into plain C (classes become incomplete structs).

## Wave 3, group 1: `Particles::Draw`, a first draft

The particles drawn as sprites (`POLY_FT4`, 9 words), or as lines
(`Particles::DrawStreaks`) when `m_4B08` is set. Per particle: its position
through the camera (`rtps`, with DQA the particle's `m_58` and DQB 0,
so IR0 is a size scale by depth), its sprite's words (`gVrmTable[m_28]`,
read again only when the sprite changes) with the definition's blend
mode (`m_04 << 21`, the tpage's bits 5-6), its colour depth-cued
(`dpcs`) from the definition's colour (0x34) towards its far colour
(0x38, 8 bits each) by its age (`m_4C`), and its size from the
definition's two ramps (0x1C and 0x22, by the life's halves at
`m_mid`) scaled by IR0. The quad is the screen position widened by
half the width either side and raised by the height. Definitions with
`m_05` set draw a second packet with the next blend mode (`+
0x200000`). `ParticleDef`'s 0x04 and 0x05 are `s8`s now and 0x38 an
`int`.

Parked 263 off (2 instructions short), registers mostly. Both spill
the camera's position, the depth limit (`len - 5`), the last sprite and
the count, reloaded through `$t7`, `$s1` and `$s4` (reload's spill
registers, which also take the zeros of the translation and DQB, three
registers for four `ctc2`s), but the draft hoists `len - 6` and its
`* 4` out of the loop where the original computes it at each clamp,
and the particles, the OT, the length and the packet land in other
registers. The original reads the particle's fields through two
pointers past it (`e + 0x40`, `e + 0x48`), as the draft does; indexing
`ps->m_items[i]` was worse. `MULSHIFT` needs `mulshift.h`: without it
the macro compiles as a call to an undeclared function, with only a
warning (the first try was 328 off that way).

## Wave 3, group 1: `Particles::DrawLines` on the permuter

From 69 to 40 off, registers only, the permuter's two finds (its first
run on this function: the GTE macros declared to it with `PERM_PRETEND`,
and `gte.h` plus `ADD_PRIM`/`XY` included by the compile script): the Z
scale's sum written `(m_14 << 11) + (m_14 << 12)`, and the first
vertex's three `>>= 5` in a `do { } while (0)`. The run was stopped
early (the session ended), at 255 against a base of 515.

## Wave 4, group 1b: `SkidMarks::Cull` matches

The 17 off were registers: the original shifts x and y into new registers
(`sra $v0, $v1, 8`) and keeps the GTE's results there, and negates y into
a register of its own. Written that way, `sx = x >> 8; sy = y >> 8; z >>=
8;`, the GTE read back into `sx, sy, z`, and `int ny = -sy; ok = ny < far +
radius;`, it matches; the earlier finds (the `do { } while (0)` and `x =
-y`) aren't needed. A spec of 24 variants for `tools/sweep.py edits` (which
of x, y in a variable of its own, where the negation goes) found it; only
the one with both shifts and the negation separate matches.

## Group 1i: `Particles::DrawStreaks` (68 to 27 off), `Particles::DrawLines` (31 to 24)

- `Particles::DrawStreaks`: the original loads the loop's count (100, `$t8`)
  among the prologue's stores, so it's set first: `i = 100;` at the top
  and `for (; i != 0; ...)`, 68 to 43 off and no runs out of place. Then
  a `tools/sweep.py dowhile` find, `GTE_SET_ROT_VA` in a `do { } while
  (0)` with the lens read after it (as the original, which loads the
  lens in `$v0` after the rotation): 27. Left: the Z scale's two shifts
  swapped, the camera's position, the table and the count in other
  registers. Neither the inline below nor the sum's operand order moves
  the shifts here.
- `Particles::DrawLines`: the permuter (score 195 to 140) put the Z scale's sum
  in an inline, `ZSum07(m_14, m_14 << 12)` returning `(a << 11) + b`:
  the two shifts in the original's registers. Other operand orders of the
  inline were 31 again. Left: the matrix address, the vertices' ends and
  the loop's registers; 20 more minutes of the permuter found nothing.

## Wave 8, group 1j: `Particles::DrawStreaks` (27 to 17)

The vectors read as `Particles::DrawLines` reads them (in field order, the
`a` shifts in a `do { } while (0)`): 24. Then the permuter's find, the
ordering table's entry in a local (`u_long *o = ot + z; ADD_PRIM(o,
p);`): 17. Left: the Z scale's two shifts swapped, the loop counter
(`$t7` for `$t8`) and the camera's position in other registers.
`Particles::DrawLines` took neither (24, 25 with the local).

## Wave 9, group 1m: `Particles::DrawStreaks` (17 to 16)

`for (; i != 0; e++, i--)`, the pointer's step first, puts the loop's two
steps in the original's order. The counter (`$t6` for `$t8`) is still
allocated before `cy` and `cx`: priority 1628 (7 refs, live 86) against
1613 and 1587, so it would need a live range of 89 to go after them.
Declaring the variables in other orders, loading the camera after `i =
100;` and the Z scale through inlines (both operand orders, the lens or
the `m_14` in a local, the lens passed to an inline doing the whole set)
were all 15 to 21 aligned.

## Wave 9, group 1m: `Particles::DrawLines` (still 24)

- The rotation's address (`cam + 0x60`, `$v0` in the original) is
  `$a1` here, though nothing else in the block holds `$v0` over its two
  instructions (the `.lreg` shows only `cam`, `ps` and the count live
  there). Passing it through an inline (`Rot07(&cam->m_view)` or
  `Rot07(cam)`) changes nothing.
- The count (`$t3` for `$t4`): it ranks above the lines' pointer (3000
  against 2642: 8 refs over 80 insns, 7 over 53). Loading it just before
  the loop is 25; the loop's step orders 24.
- The table, the length and `len - 5` want the reverse of their order
  here (the table last, `$s2`); `ot` has 4 references to `len - 5`'s 3.

## Group 1p: `Particles::Draw` (263 to 259 off, 212 to 206 aligned)

- Both links as `ADD_PRIM_E` (no `do { } while (0)` around the clamp's
  operands): 206 aligned. Either one alone is worse (216). The
  registers (the particles in `$fp`, the OT, the length and the packet
  in `$t9`, `$t8`, `$t1`) and the hoisted `len - 6` are still open.

## Group 1q: `Particles::Draw` (still 206 aligned; three leads)

Tried on top of the parked draft, none kept (each is worse aligned, the
registers being renamed throughout):

- **The clamp as an inline** (`if (z >= lim) z = len - 6; return z;`,
  as chunk_02's `OT_Z02`) gives the original's code at both links: the
  `slt` done once and reused by the second link, `len - 6` computed at
  each (`addiu $v0, $t8, -0x6`) and no `(len - 6) * 4` hoisted out of
  the loop. 244 aligned: with one fewer spilled value the frame is 8
  bytes short (0x50) and `cz` keeps a register the original spills.
- **The sprite table in a local** (`u8 **spr = gVrmTable;` before the
  loop): the original's `lui`/`addiu $s4` of the table at the sprite
  change is a spilled pseudo rematerialised by reload, not an address
  folded into the `lw`. With it the draft has the original's 313
  instructions and frame (0x58), 211 aligned.
- **Copies of the packet pointers for the `swc2`s**: the original copies
  `p` into `$a1` and `q` into `$t3` at the loop's top (and `p = q` is
  from that copy); `p0 = p; q = p + 10; q0 = q;` with the `swc2`s
  through `p0`/`q0` and `p = q0` gives them (211 aligned).

Left: the saved registers (the original has the particles in `$fp`, the
three sprite words and the tpage in `$s7`, `$s0`, `$s6`, `$s5`, the
particle pointer in `$s2` and the counter in `$s3`; here `ps` takes
`$s7` and `cz` gets `$fp`), and the spill slot at 0x1C that the original
never touches. All three changes together are probably right; the
allocation needs another look from there (`tools/regprio.py`).

## Group 1r: `Particles::Draw` (206 to 195 aligned, 28 to 11 runs)

The three leads of group 1q together were worse aligned (242: the
registers renamed throughout) but better in shape (21 opcode runs out of
place for 28), so the shape was worked first, by an opcode-only diff:

- The camera-relative position as three differences, then three `>>= 5`
  (as `Particles::DrawLines`): 19 runs.
- The far colour read before the `lwc2` of the near one, its three
  channels computed into block locals before the three `ctc2`s (the
  original's `sra 12`, `sra 4`, `sll 4`, then the moves): 17.
- Each arm's width ramp with its `MULSHIFT` first, `w = MULSHIFT(...); w
  = scale * (d->m_a[0] + w) >> 15;`: the original loads `m_a[0]` after
  the product and `m_b[0]` before its own (13 runs, the instruction count
  back to 312).
- The half width in a new variable (`ws = w >> 1;`, the original's
  `sra $v1, $a3, 1`): 220 aligned.
- The tpage loaded straight into its variable and the blend mode or'd in
  after the other words (`tp = s[1]; uv2 = ...; uv3 = ...; tp |= d->m_04
  << 21;`): 195 aligned, 11 runs, `tp` in the original's `$s0`.

The clamp is the inline at each link (`OtZ07(z, lim, len)`); written once
before both links or in place it is 307 built. Left: `cz` keeps `$fp`
where the original spills it (one `sw` short), the particles are in `$s7`
for `$fp`, and the temporaries are one register along from the
original's (`d` `$a3` for `$a2` behind the width, 23333 against 12121;
`q0` `$a2` for `$t3`; `len`/`ot` `$t7`/`$t8` for `$t8`/`$t9`; the sprite
definition's pointer `$t9` for `$s2`). A block-local temporary for the
`MULSHIFT`, `h` built in two steps, `p = q0 + 10` and the half height in
a new variable or in `scale` were no better.

## Group 1r: `Particles::DrawStreaks` and `Particles::DrawLines` (unchanged)

The links as `ADD_PRIM_E` (with the entry in a local or not), and the
depth limit in a block-local before the clamp: `Particles::DrawStreaks` stays at
15 aligned and `Particles::DrawLines` at 24 (two runs out of place with
`ADD_PRIM_E`).

## Group 1s: `Particles::Draw` (195 to 172 aligned)

The width ramp's `MULSHIFT` into `c` (the far colour's variable, dead by
then) instead of into `w` (`c = MULSHIFT(...); w = scale * (d->m_a[0] +
c) >> 15;` in both arms). `w` drops from 14 references to 6, below `d`
and the other globals that were one register along: global alloc now
gives the particles `$fp` and spills `cz`, and `len`/`ot` take the
original's `$t8`/`$t9` (`tools/regprio.py`: the saved registers are taken
in priority order, so one value fewer in the `$t`s moves the whole tail
along by one). A temporary of its own (`ws`) was 221, `flag` 197.

Left: `q0` gets no register (1404, after `q` 7333, `scale` and `dbl`),
where the original has it in `$t3` with `q` in `$t4`: in the original the
second sprite's corners are stored through `q0` and its header through
`q`, but here the copy is propagated (`q0[2] = a` compiles to stores
through `q`), and `q0 = p + 10; q = q0;` was back at 195. Because `q0`
is spilled, `n` keeps `$s2` (the original spills it, 0x28) and `e` takes
`$s1` for `$s2`. The height in `c` or in `scale` after the join, or the
scaled height in a new variable, were no better.

A lead for `q0`: the original's `MULSHIFT` inputs (the steps and shifts,
`lw $t7, -0x14($t0)`, `lw $s1, -0xC($t0)`, then `$s1`/`$s4`) are in
reload's spill registers (`$s1` and `$s4` hold nothing else, `$t7` is
also the reload register for the spilled `cx`), so there they are pseudos
that got no hard register. Here they are block-local and local alloc
gives them `$t6`/`$t7`/`$s5` first, which `q0`, live over the whole
body, then conflicts with; that is probably why `q0` gets no register.
In the original they must be global (or the block too full for local
alloc), losing to `q0` in global alloc.

Tried on that lead: the steps and shifts read into variables that are
used again later (so global): into `x`/`y` (`x = e->m_a.m_step[0]; y =
e->m_a.m_shift[0]; c = MULSHIFT(x, age, y);`, the same in each
`MULSHIFT`) gives 7 opcode runs out of place for 14, `n` spilled and `i`
in `$s3` as in the original, and `q0` a register (`$t2`). But `x` and
`y` take registers of their own (13333 and 7059, ahead of `p`), 184
aligned, 314 built. `flag` for both 171 (310 built), `ws`/`flag` 175 (7
runs), `flag`/`sz` 195. A form whose variables rank below `q0` (1404)
would be the next step.

## Group 1t: `Particles::DrawStreaks` and `Particles::DrawLines` (unchanged)

- `Particles::DrawStreaks` (15 aligned): the camera's position read after
  `GTE_SET_TRANS_0()` gives the counter and `cx`/`cy` the original's
  `$t8`, `$t7` and `$t6` (shorter lives put `cx` and `cy` above the
  counter), but the three loads then come after the `ctc2`s (9
  aligned, 2 runs out of place); the original loads them before the
  table's `-= 50`, as here. Read after `ot -= 50` it is unchanged (15).
  `for (; i; ...)`, `i--, e++`, `i > 0`: 15; `i-- != 0` 32; `i = 100` in
  the `for` or just before the loop 22. `tools/sweep.py split` found
  nothing.
- `Particles::DrawLines` (24 aligned): the table read first, between the code
  and the depth limit, or last: 24 each. In the original the table is
  `$s2` (after the depth limit's `len - 5`, `$s0`) and the depth limit
  `$t9`, so the table ranks below the hoisted `len - 5` there.

## Group 1u: `Particles::DrawStreaks` (unchanged, 15 aligned)

The cross-range techniques since #640, none better: the Z scale's
quotient and its divisor in one variable (`d = (m_14 << 12) + (m_14 <<
11); d = k / d;` 29, `d = k / ((m_14 << 12) + d)` 18), the second
quotient into `k` (15), `m_14` in a local (15), the two shifts as
separate locals (20); the camera's x and y read in the loop
(`e->m_pos.vx - cam->m_pos.vx`, #657's form) 71 and 68, through a
`Vector3 *` (15, 136 built), z, y, x order 18; the counter's step
through `one = 1` (15). The camera's loads can't be scheduled up past
`GTE_SET_TRANS_0()` (a volatile `asm`), so reading them after it keeps
them after the `ctc2`s.

## Group 1v: `Particles::DrawLines` (24 to 22) and `Particles::DrawStreaks` (16 to 14)

The `cfc2` flag read into a block-local variable of its own (`int flag;
GTE_CFC2(flag, 31); if (flag) continue;`) instead of `z`, which then
holds only the `mfc2`'s depth: the flag is the original's `$v0` and the
depth stays `$v1`, in both functions.

`Particles::DrawLines` left: the ordering table (`ot`, 4 references over 61
insns, 1311) is the original's `$s2`, after `len` (`$t9`), `len - 5`'s
hoisted register (`$s0`) and `ps` (`$s1`, 602), and the count (`$t4`)
after the loop's `&e->m_prev.vz` giv (`$t3`; 3000 against 2642 here).
`ot` read first thing (before the `ctc2`s) is 20 aligned but 46 off: the
`asm`s keep its load there. `gOt` read in the loop isn't hoisted
(the stores through `p` may change it): 41 aligned, 126 built.

`Particles::DrawStreaks` left: the lens and the shifts. `(m_14 << 11) + (m_14 <<
12)` puts the shifts in the original's order but each in the other's
register, with the lens in `$a1`; reading the lens in a do-while (as
`Particles::DrawLines`) gives it `$v0` but moves the rotation matrix's address
to `$a1`.

## Group 1w: `Particles::DrawStreaks` (still 14 off, 13 aligned)

The lens read inside the rotation's `do { } while (0)`, `m_14` in a
block-local (before or after `k`), and the two shifts as block-locals
with `<< 12` first: all 13 aligned; with `<< 11` first 18.

## Group 1x: greedy sweeps (aligned ranking)

`tools/sweep.py greedy NAME --keep DIR` on every parked function, each
kept rewrite read against the original (all swaps here are of adjacent
stores or loads with no call between them).

- `Particles::Draw`: 172 to 105 aligned (266 to 269 by position): `do`s
  around `lens = cam->m_lens`, `len = gOtBuffer->len`, `last = e->m_28`,
  `p[7] = uv2` and `lim = len - 5`; swaps: `spr` before `last = 0`, `fr`
  before `fg`, the sprite's `h` before `w`, the packet's stores
  reordered. The original loads `len` after the OT and packet pointers;
  moving the read there (with or without its `do`) is 117-165 aligned.
- `Particles::DrawStreaks`: 14 to 12 (13 to 10 aligned): `cy` read before `cx`.
- `Particles::DrawLines` (22): nothing better. Its Z scale's shifts as
  `lens->m_14 * 0x1800` is 20 by count but a different sequence
  (`sll 1; addu; sll 11`); written as two locals, or the sum in either
  order, 22-29. The rest is global alloc (count/pointer, OT/len).

## Group 1y: hand edits on the swept source

- `Particles::DrawStreaks` (10 aligned, unchanged). Two allocation problems left,
  both understood. The counter (`i`, 7 weighted refs over 86 insns, 1628)
  goes just above `cx`/`cy` (5 over 62-63, 1613 and 1587); the original
  has `cz`, `cy`, `cx`, `i` in `$t5`-`$t8`, so `i` needs 89 insns of life
  or `cx`-`cz` one more reference each. Reading the camera's position just
  before the loop gives all three registers (7 aligned) but moves the
  loads after the `GTE_SET_TRANS_0` ctc2s (17 by position); the counter
  set before the camera, an up-counting loop (not reversed), copies of the
  position and a `do` around the subtractions don't. The lens in `$a1`
  (the original's `$v0`): the sum's operands swapped (`(m_14 << 11) +
  (m_14 << 12)`) give the original's shift order but not the lens's
  register; `m_14 * 0x1800`, the 1.5 half as a variable (which fixes
  chunk_02d's `CobjetModel::DrawPrim`), `k` or `m_14` read first and a `do`
  around the ZSF don't (11-27).

## Group 1z: `Particles::Draw` to the right length, `Particles::DrawStreaks` unchanged

- `Particles::Draw`: 269 to 153 by position (105 to 104 aligned), 313
  instructions as the original. The extra one was the `do` around `len`'s
  read: it held the load back behind a nop (`lw $v0, gOtBuffer` then
  `nop; lw $t8, 4($v0)`). Dropped, the length is right (117 aligned, `p`
  in `$t2`); with `cx`, the OT and the prim pointer read inside the same
  `do`, the registers come back too. The greedy sweep after it only swaps
  stores (147 by position, 104 aligned), not kept.
- `Particles::DrawStreaks` (10 aligned): the camera's position read just before
  the loop, after `GTE_SET_TRANS_0` and `e` (x, y, z), gives every
  register of the original (7 aligned, the reads after the ctc2s). The
  volatile asm is a barrier for both schedulers, so the reads only come
  before it when they're before it in the source, and there `i` outranks
  `cx` and `cy` again: before the asm with `n`, `tag` and `e` moved up
  with them it's 134 instructions; the reads' six orders after `len`,
  after `ot -= 50`, before `len` or in a `do` give 10-18 aligned; the
  loop's test and step written otherwise don't change `i`'s priority.

## Group 1aa: `Particles::DrawStreaks` and `Particles::Draw` unchanged

- `Particles::DrawStreaks` (12 off, 10 aligned). The lens's `$a1` is local alloc's
  widened lives. In sched1's order the lens load comes right after
  `GTE_SET_ROT_VA`, which reads the matrix address in `$v0` (allocated
  first, prio 40000) and clobbers `$v1`/`$a0`, so the lens's widened life
  skips all three. Splitting the ZSF into two `GTE_CTC2`s (which matched
  chunk_02d's `CobjetModel::DrawPrim`), the 1.5 half as a variable, the lens read
  from `gCamera` or not as a variable, `m_14` read first, other
  statements moved between the asm and the lens, the `do` dropped, and the
  macro with two `"=&r"` temporaries instead of hard clobbers don't help
  (10-33 aligned).
- The counter. With the position read `cx`, `cy`, `cz` (the original's
  load order: 0xF8 then 0xFC), `cy` outranks `cx` as the original needs
  (`cz` 10/61 = 1639, `cy` 10/62, `cx` 10/63), but `i` (7 references
  over 86 insns, 1628) still comes before both. With 5 references `cx`
  and `cy` can't fit between `cz` and `i`, so `i` needs 89 insns of life
  or one reference fewer. `i` set at the loop, in the `for`, or after the
  camera reads moves its `li` out of the prologue (63 off). `i > 0`, `i--`
  before `e++`, unsigned or short `i`, and `e` set first don't change it.
  The read order alone is 14 off (13 aligned), not kept.
- `Particles::Draw` (153 off, 104 aligned): the same ZSF splits and the
  lens without its `do` are worse (109-129 aligned).

## Group 1ab: `Particles::DrawLines` (22 to 14 aligned)

- `Particles::DrawLines`: `GTE_SET_ROT_VA` with its last two `ctc2`s as asms of
  their own (`GTE_SET_ROT_VA_LOADS`, local to the chunk) gives the matrix
  address the original's `$v0` (22 to 16): the address dies two insns
  before the lens's load, which local alloc's widened lives then let share
  the register. With only the last `ctc2` split off it's still `$a1`. A
  `do`/`while (0)` around the three statements moves the blocks (24
  aligned, 129 built). Then the `<< 11` half of the Z scale's sum in a
  variable of its own (`h`), in place of the `ZSum07` inline, gives the
  two shifts' registers (16 to 14). Left: the count, the ordering table,
  `len` and `len - 5` (global alloc's order, as before).
- `Particles::DrawStreaks` (10 aligned): the same split is 21 aligned; its lens is
  in `$a1` because `k` (5 references over 7 insns) is allocated before it
  in local alloc and takes `$v0`, not because of the address. `k` folded
  in, the lens's `m_14` in a variable, or the quotients in variables don't
  change that (10), and ZSF as single moves is 23.
- `Particles::Draw`: the split is 112 aligned (104), not kept.

## Group 1ac: `Particles::DrawLines` (still 14 aligned)

`tools/regprio.py` gives what's left: the count (8 references over 82
insns) is allocated before the giv for `&e->m_prev.vz` (7 over 53), and
the ordering table (4 over 61) before `len` (4 over 62), `ps` and the
`len - 5` giv, where the original's registers need `len`, `len - 5`, `ps`
and then the table. The table read directly in the loop, read earlier or
later, `len - 5` in a variable (before the loop or at `len`'s load), `z >
len - 6`, the count read elsewhere, the loop as `while` with a `goto`,
its increments swapped and `do`/swap sweeps change nothing (or are
worse).

## Group 1ad: `Particles::DrawStreaks` (still 10 aligned)

- `cx` read before `cy` puts the camera's three in the original's order
  (`cz`, `cy`, `cx` in `$t5`-`$t7`) but the count (7 refs over 86, 1628)
  still ranks between `cz` and `cy` (13 aligned). The three read after
  `GTE_SET_TRANS_0` (shorter lives) give all four the original's registers
  but the loads move below the asm (7 aligned, 2 runs out of place). The
  count as an up-counter (`for (i = 0; i < 100; ...)`) is 20-21 aligned;
  `FEE4`'s `<< 11` in a variable changes nothing here, and a swap sweep
  finds nothing.

## Group 1af: `Particles::DrawStreaks` and `Particles::DrawLines` on the permuter (unchanged)

30 minutes each at `-j1`. `Particles::DrawStreaks` (base 85): one candidate at 75,
the Z scale's sum as `(m_14 << 11) + (m_14 << 12)` and an `unsigned long`
cast on `XY`'s mask: 10 to 11 aligned by try_func (the cast alone, or as
`0xFFFFu`, changes nothing). `Particles::DrawLines` (base 90): nothing better.

## Group 1aj: assignment sweeps and flags (`Particles::DrawStreaks`, `Particles::DrawLines`, unchanged)

Exhaustive variable-assignment sweeps (`tools/sweep.py edits -j1`, specs
generated by a script, #734's technique), nothing below the base:

- `Particles::DrawStreaks` (10 aligned), 1153 variants. The Z scale's `m_1C << 16`
  into `k` or any int variable dead by then (`code`, `len`, `cx`, `cy`,
  `cz`, `n`, `tag`), `m_14` read into its own variable or one of those,
  before or after it (26-35 aligned, `k` as now best). The loop's six
  differences, `xy`, the flag and `z` each in their own variable or a
  dead one (`k`, `h`, or for `xy` a difference dead by then): 10 at best,
  `xy` in `bx` the same code. The camera's three reads in each of six
  orders at each place between the lens and `GTE_SET_TRANS_0`, crossed
  with `k`'s variable: 10 (the current place and order), 11-13 elsewhere.
  None of these values is the problem: what's left is global alloc's
  order of `cz`, `cy`, `cx` and the counter, and the lens's `$a1`.
- `Particles::DrawLines` (14 aligned), 756 variants, the same axes (the `<< 11`
  half kept in its own variable): 14 at best.

Flags: `-fmove-all-movables`, `-fno-gcse`, `-msplit-addresses`,
`-fno-strength-reduce`, `-fno-expensive-optimizations`,
`-fno-cse-follow-jumps` change neither; `-fno-rerun-cse-after-loop` and
`-fno-rerun-loop-opt` are worse (19-48). `Particles::Draw`: 104 aligned as
it is, 113 with `-fmove-all-movables`, 163 with `-fno-gcse`. The chunk's
default flags stay.

## Group 1ak: `Particles::DrawStreaks` and `Particles::DrawLines` matched against each other

The two are twins (0.95 by opcodes, #758), so the two originals were
diffed against each other first, and then the two builds.

The originals differ only where the C must:

- `Particles::DrawLines` reads its count (`lw $t4, 0x2580($s1)`, right after the
  prologue) and tests it before the loop (`beqz`); `Particles::DrawStreaks` has
  `li $t8, 100` and no test, a second counter (`n`, `$t4`, stored in
  `m_4B0E`) and the `m_life` test. One saved register fewer in `FEE4`.
- The loads before the camera: `FCC8` the table, the prims, the
  `gOtBuffer` pointer; `FEE4` the pointer, the prims, the table. `FCC8`
  has the table's `-0xC8` (`ot -= 50`), `FEE4` the queue emptied
  (`sw $zero, 0x2580`).
- Registers, renamed: `FCC8`'s `ps`, code, OT, prims, `len`, `len - 5`,
  tag and the zero in `$s3`, `$s0`, `$t9`, `$t1`, `$s1`, `$s2`, `$s4`, `$s5`;
  `FEE4`'s in `$s1`, `$t8`, `$s2`, `$t0`, `$t9`, `$s0`, `$s3`, `$s4`.
  Everything else is the same: the rotation, the lens and Z scale block
  instruction for instruction (`$v0`, `$v1`, `$a0`, `$a1`), the camera's
  `cx`, `cy`, `cz` loaded from 0xF8, 0xFC, 0x100 into `$t7`, `$t6`, `$t5`,
  the loop body, the `&m_prev.vz` giv in `$t3`.

Our two C bodies differed where the originals don't: `FCC8` read `cy`
before `cx` and had its `do` around the rotation, the Z scale's `<< 11`
inline and the table entry in a local (`o`); `FEE4` the `do` around the
lens, `h`, and `ot + z` in `ADD_PRIM`. And both builds were wrong at the
same spot: the loop counter (`i`, `count`) a step too high in global
alloc's order, ahead of `cx`/`cy` in `FCC8` and of the giv in `FEE4`.
`tools/regprio.py` showed what it took: the counter, set first, lives
over the whole function up to the loop's end, so its priority falls only
with more RTL insns before the camera's reads (the values it has to go
below are set after them). Empty asms as a probe: 3 to 9 more insns put
`FCC8`'s `i` after `cx` (87 to 95 insns of life, from 86), 9 or more
`FEE4`'s count after the giv (91, from 82).

The joint fix, every change made to both:

- `GTE_SET_ROT_VA` as ten asms, one per instruction
  (`GTE_SET_ROT_VA_SPLIT`, the values carried in `$v1`/`$a0` from one to
  the next as the one asm had them): 9 insns more for `FCC8`, 7 for
  `FEE4` (it had three). `FCC8` then has every global register right but
  `cx`/`cy`; read in `FEE4`'s order (`cx` first) they're right too.
- The table entry as `FCC8` has it (`u_long *o = ot + z`) in `FEE4`: the
  OT has three references instead of four, and falls below `len`,
  `len - 5` and `ps` as in the original (14 to 7 aligned).
- `GTE_SET_TRANS_0` as three `GTE_CTC2`s (as `Particles::Draw` already has
  it): 2 insns more for both, which `FEE4`'s count needed (0) and `FCC8`'s
  order keeps (its window was 87-95; everything after the asm grows too).
- `FEE4`'s lens and Z scale in `FCC8` (the `do` around `lens`, the `<<
  11` in `h`): the lens's local alloc then gives `$v0` as the original
  (12 to 0).

Both match (10 and 14 aligned before). The rotation as C loads into
locals with `GTE_CTC2`s is 16 and 32 aligned, the loads two to an asm
(eight asms) 0 and 7; `Particles::Draw` with the split rotation or `h` is
worse or the same (112, 104).

## Group 1am: `Particles::Draw` from its twins' shape, and the permuter (unchanged, 104 aligned)

The two lines' twins (`Particles::DrawStreaks`, `Particles::DrawLines`, matched in group
1ak) and this one have the same prologue up to the loop. Ported where the
three originals agree, by try_func:

- the lens' `m_14 << 11` in a block local `h` before the divisions, as
  the twins: the `sll 11` before the `sll 12` as in the original, the
  registers of the two `m_14` reads still swapped (`$a1`/`$a0`); 104,
  unchanged. Reading `m_14` into a local, `h` first in the sum, or set
  before `k`: 104-111.
- `GTE_SET_ROT_VA_SPLIT`: 112 (with the camera's loads out of their
  `do`, or in the twins' order: 116). The three trans `GTE_CTC2`s are
  already split here.
- the camera's loads out of the `do` or in the twins' order: 106-108; the
  camera's `vx` first 141.

Here the trans `ctc2`s take the counter's 0 (`$s4`, `n = 0` CSE'd), so
the split that moved the twins' counters isn't what's missing: the
differences are in the loop (the second sprite's `q`/`q0` and the spilled
`q0`). 45 minutes at `-j4` on the permuter from the `h` form (55k
iterations, base 3205, best 2680: the first ramp's width through `k`,
104 by try_func).

## Group D19

`Particles::Draw` 104 to 98 aligned (153 to 147 off): the Z scale factors
written as `Particles::DrawStreaks` has them (`int h = m_14 << 11;` first),
which gives the original's `sll 11`, `sll 12`, `addu` order, and the
lens's `m_14` pinned to `$a0` for the original's registers there (the
shape alone moves nothing in the count: the two registers swap). The
camera's matrix address pinned to `$v0` (the original's) is 105; the
four reads in the `len` block in other orders 98 to 148. Left as
before: `q0` spilled, `i`'s `$s3`.


## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `Particles::Draw`: 25 GTE moves and four `MULSHIFT` `sub`s (0x8001FAA0,
  0x8001FAE8, 0x8001FB1C, 0x8001FB64). The frame is GCC's: `$ra` in the
  top slot, then `$fp` and `$s7` down to `$s0`, stored in that order
  except for the registers the scheduler moves up to before their first
  write.
- `SkidMarks::DrawSeen` stays listed, but the scan found no instruction GCC
  can't emit in it either: its entry rests on register use (`$s6` spilled
  and reloaded, `lw $s6, 0x58($sp)` from the caller's slot) and on
  `rtpt`/`avsz3` without `nop`s, which `GTE_RTPT_B` and `GTE_AVSZ3` give
  in C as well. Its epilogue (`sw $s0, 0x12CC($s6)` among the restores,
  `$s6` restored after it) is sched2's shape, as in `Frustum::ScanSpan`. It
  could be compiled; worth another look before anyone relies on it.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D22: `SkidMarks::DrawSeen` is compiled

Written in C (parked under `NON_MATCHING`, 198 aligned as built, 190
with `-msplit-addresses`; 284 instructions to 282), it reproduces, split,
the original's frame and its first 95 instructions exactly:

- The `$s6` "scratch register" is reload's spill register. The function is
  a leaf with more live values than registers: the camera's position (0,
  4, 8), `len` (0xC), the OT (0x10), the sprite's three words (0x14 to
  0x1C), the two restart pointers (0x20, 0x24) and the z field's pointer
  (0x28) are pseudos that got no register, and `p` stays in the caller's
  slot (0x58). Declared in that order, reload gives them those slots (it
  numbers them in declaration order). `$s6` restored after its last use
  is sched2's epilogue, as `Frustum::ScanSpan`'s.
- `rtpt` and `avsz3` without `nop`s are `GTE_RTPT_B` and `GTE_AVSZ3`.
- The original splits `D_800CC0E8`'s address (`lui $v1, %hi`, `lw $v0,
  %lo($v1)`): read as `D_800CC0E8[0]` with split addresses. chunk_07 can't
  be built that way: `SkidMarks::Cull`, just before, then splits
  `&gFrustum` where the original has one `la`. So the function likely
  comes from a file of its own; matching it needs a chunk split off
  chunk_07 (a re-split), with its own flags. (A first try seemed to show
  the whole chunk matching split: changing a chunk's `_CFLAGS` in the
  Makefile doesn't rebuild its object, so that `make` linked the old one.
  Touch the source, or `make clean`, after changing flags.)
- `seen` pinned to `$a1` (the original never copies it), `code` to `$t9`.
- 0x12CC is a count after the pool (`SkidMarksDrawn`, a local wrapper):
  adding the field to `SkidMarks` changes `SkidMarks::Cull`'s code.

Left: global alloc in the loops. The original spills the z field's pointer
and keeps 0x3E000000 in `$s7` and -32000 in `$s5`, both set per mark (loop
invariants of the node loop); here the pointer gets `$s4`, 0x3E000000 is
rematerialised at its stores, and the mark's coordinates and the quad's
corners take other registers. The function stays in
`config/langimg/handwritten.txt` until it matches, with its comment
corrected.

## Group D22b: `SkidMarks::DrawSeen` in a chunk of its own

chunk_07 is cut in three (`config/langimg.yaml`, re-split):

| Chunk | From | Functions | Flags |
|---|---|---|---|
| chunk_07 | 0x8001F7E4 | `Particles::Draw` to `SkidMarks::Cull` | unsplit addresses (langimg's) |
| chunk_07b | 0x80020C48 | `SkidMarks::DrawSeen` | `-msplit-addresses` |
| chunk_07c | 0x800210B0 | `RandomFractionsInit`, `PosFromVec_07` | unsplit addresses |

The ranges come from compiling all of chunk_07 with `-msplit-addresses` and
comparing each function with the build's object: only `SkidMarks::Cull` and
`RandomFractionsInit` change. So `SkidMarks::DrawSeen` is cut out on both
sides, and the two functions after it keep chunk_07's settings (their own
chunk, with `--small-externs=gRandomFractionsRefs`, which chunk_07 no
longer needs). `make clean && make` matches with every function where it
was.

In chunk_07b the parked C is 190 aligned, as D22 measured with the flag.
Then:

- `next` read before its test (`(next = s->m_first) != SKID_NONE`). This
  gives `next` its own register for the mark's index, `$t2`, as in the
  original: 187.
- A greedy sweep (`tools/sweep.py greedy`) took it to 110. The sweep used
  six `do { } while (0)`s (the lens, both `xy0`s, `pk[10]`, `pk[5]` and the
  `ADD_PRIM`), one split (`x1`) and swaps. These change loop weights, not
  the shape: the spill register is now `$s6` and the marks' pointer
  `$s1`, both as in the original. They stay in the parked C, commented.

Left: global alloc in the loops. The original keeps the packet in `$a2`
and `n` in `$s0`, and spills the z field's pointer. Here the packet takes
`$t0`: the node's sums use block-local temporaries in `$a2` and `$a3`,
where the original only uses `$v0`, `$v1` and `$a0`. The sprite's tpage is
spilled instead. Also tried, none better: the shift folded into the
mark's loads, `gt` at function level, `y << 16` in a local, -32000 in a
local, `nd` set after the camera's subtraction (194), and `z1` doubling as
the `m_16` load's temporary, as the original's `$t1` suggests (187 to 191).

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`SkidMarks::DrawSeen`: still 110 aligned, 190 to 170 by position, without the `do` around the FT4's `pk[10] = code`. Its other five `do`s and two pins are still needed.

## Group D36: `Particles::Draw` (98 aligned, unchanged)

Chunk_58's `MapMarker::Sort` fixes tried here: the second sprite's `q`
and its copy `q0` pinned to the original's `$t4`/`$t3` (147 to 180,
316 to 317 built); `GTE_SET_ZSF` as two `GTE_CTC2`s (109 to 110; without
the lens's `$a0` pin 104 to 109); `GTE_SWC2` through an `"=m"` operand
(143) or `GTE_LWC2` through an `"m"` (98).

## Group D43: `Particles::Draw` (98 aligned, unchanged)

- The first ramp's arm in the original's order (`c`, then `w`'s product
  issued, then `h`'s `MULSHIFT`, as the second arm is written): 152, two
  instructions short. Each of the five `do { } while (0)`s dropped: 108
  to 146, all of them 144 (and 145 to 174 with the arm swapped).
- The sprite's words: the original loads `d->m_04` before the two
  halfwords; `tp |= d->m_04 << 21` before them 98, in `tp`'s own
  statement (either operand order) 134, from a local set first 99.
- What's left is the saved registers' order (the counter in `$s3`, the
  sprite's halfwords in `$s6`/`$s5` in the original; `$s5`, `$s3`/`$s6`
  here) and what follows from it.
- The `do` around `p[7] = uv2` is what puts `uv2` above `uv3` and `i`
  in global alloc's order (787 to 682 for `uv3`, `i` 778). Without it the
  order is the original's for the sprite's words (`uv3`/`uv2`/`uv0` in
  `$s5`/`$s6`/`$s7`, as `tools/regprio.py` shows), but `i` takes `$s4`,
  the sprite table's address `$s3` (the original's `$s3` and `$s4`), and
  the rest moves: 111 aligned. Moved to `p[9]` instead: 98, the two
  halfwords' registers swapped the other way.

## Group D37: `SkidMarks::DrawSeen` (110 aligned, unchanged)

`tools/regprio.py` on the parked C: `pk` is allocated second (priority
46622) and takes `$t0`; `tp` (2222) and the textures' words get no
register. The original keeps `tp` in `$fp` (`or $fp, $a0, $v1`),
`0x3E000000` in `$s7`, -32000 in `$s5`, and spills the z field's
pointer (the giv off `s`, `0x28($sp)` through `$s6`); ours gives `$s7`
and `$fp` to `sx0`/`sx1`. More weight on `tp` (`pk[6] = tp` in a `do`,
or `pk[5]`'s `do` doubled) is much worse (157-159).

## Group D50: `SkidMarks::DrawSeen` (110 to 62 aligned)

Still parked (281 built for 282). Each step measured on the one before:

- The mark's coordinates shifted in place (`x <<= 7; x -= cx;`, then `y`,
  then `z`, the original's order) instead of `x = (x << 7) - cx`: the
  loaded value and the shifted one share a register, as the original's
  `sll $t3, $t3, 7`: 105.
- `pk` pinned to `$a2`, the original's: 89. Free, it took `$t0`, the node
  block's locals holding `$a2`.
- `sx0`/`sx1` pinned to `$s3`/`$s4`: 77. Ahead of the constants and the z
  field's pointer for the saved registers, they leave `$s6` to the z
  field's pointer, which reload then spills (the original's `0x28($sp)`),
  and `tp` takes `$fp`. Either pin alone is worse (144).
- `z1` pinned to `$t1`: 72. Then each node's `m_16` read into `z1` (`z1 =
  nd->m_16; ... z += z1;`, before `z1` is set to the far corner's z): the
  original loads it into `$t1` (`lh $t1, 0x16($a3)`) where ours used a
  local in `$a2`/`$a3`: 70.
- The node's address taken after the coordinates (`nd = &p->m_nodes[next];`
  after `z -= cz`), as the original computes it: 62.

Left: `nd` takes `$t0` (the original's `$a3`: the `++n > 200` test's local
holds `$a3`, where the original's is in `$v0`), `xy0` `$s0` for `$t7`, so
`n` and -32000 are in `$s5` and `$s7` for `$s0` and `$s5`; 0x3E000000 gets
no register (the original's `$s7`), and the two constants are set late in
the mark's block, where the original sets them first. Tried, none better:
`nd` pinned to `$a3` (a copy into it, 70 at 283 built), `xy0`/`xy1`/`n`/
`size`/`gt` pins (64-105), `-32000` as a block local set first (67), the
`n > 200` test split, `>= 201`, `n++` before `ADD_PRIM`, `ADD_PRIM_E`
(62-151), the node sums in each order (no change), each `do { } while (0)`
removed (all still needed), and a greedy sweep (nothing).

## Group D53: `SkidMarks::DrawSeen` (62 to 32 aligned, 282 instructions)

Still parked, now at the original's length. Each step measured on the one
before:

- The packet advanced before the count's test (`ADD_PRIM(...); pk += size;
  if (++n > 200) goto done;`). The original's `addu $a2, $a2, $t0` is in
  the test's delay slot and `$a2` is stored to `gPacketNext` at `done`, so
  reorg could only have put it there from before the test. Alone it is
  worse (151, 277 built: the frame's spills change), but it moves the
  test's `slti` local off `$a3` (local alloc's widened range no longer
  overlaps the asm's outputs), so the node's pointer takes `$a3`, as the
  original. The packet then takes `$a2` without its pin.
- `if (++n > 200)` in a `do { } while (0)`: `n`'s references (17 for 14)
  put it above `s` and `i`, so it takes `$s0` and they take `$s1`/`$s2`,
  as the original.
- `size` pinned to `$t0`, `xy0` to `$t7`, the node loop's -32000 (a local
  `none` set at the mark's top) to `$s5` and 0x3E000000 (`gt`) to `$s7`:
  39 aligned, 281 built. Then the z field's pointer is the last saved
  register's pseudo (`$s6`), and reload spills it, as the original.
- The first test's -32000 (`!= none0`, a function-level `int none0 =
  SKID_NONE;`) and the two codes 0xC000000 and 0x9000000 (`c0`, `c1`, set
  at the mark's top) in variables that get no register: reload loads each
  into the spill register `$s6` at its use, the original's `addiu $s6,
  $zero, -0x7D00` and `lui $s6, 0xC00`, and the z field's pointer is
  reloaded after the test, as the original: 32 aligned, 282 built.
- Three of D22b's `do { } while (0)`s (the second `xy0`, `pk[5]` and the
  `ADD_PRIM`) are no longer needed and are gone.

The original's spilled constants look like `-fmove-all-movables`'s
(constants hoisted out of a loop and left without a register), but the
flag is worse (70 aligned, 285 built): it also hoists `p->m_marks` (the
restart test's `p + 4`) out of the outer `for (;;)`, which takes a stack
slot of its own. The restart written as a `goto` (no loop for loop.c) is
worse with or without the flag (79-87): the prologue changes.

Left: the two pinned constants are set late in the mark's block (sched2),
where the original sets them first after `size = 0`; a
`DELAY_SLOT_BARRIER()` after them keeps them there but also keeps `sll
$v0, $t2, 3` out of the first test's delay slot (285 built), and a `do {
} while (0)` around the coordinates is the same (285). The node sums'
temporaries differ (`m_06` in `$a0` for `$v1`; the pinned `xy0` takes its
low half in `$t7` itself; unpinned it takes `$t8`, 36, and in a `do`
33), `lim` is in `$a0` for `$v0`, the original has a `nop` before the
`rtpt`, and `size = 1` isn't in the size test's delay slot. The pins on
`seen`, `code`, `z1` and the corners are all still needed (44-179 without
each).

## Group D57: `SkidMarks::DrawSeen` (32 to 24 aligned)

Still parked, 282 instructions. Each step measured on the one before:

- The two pinned constants (-32000 in `$s5`, 0x3E000000 in `$s7`) were
  set late because sched1 raised them: a move into a hard register set
  only once in the function is a birth (`7f000001` in
  `-fsched-verbose=5`), so backwards it is placed right away, at the
  block's end; sched2 then breaks the tie with the node pointer's
  `subu`/`sll` (priority 1 each) by luid, the constants later. An
  `OPAQUE(none); OPAQUE(gt);` (an empty asm with the register as
  in/out operand: a second set, no code) just before the node loop's `do`
  unraises them; both go first after `size = 0`, as the original, and the
  first test's delay slot keeps its `sll`: 28. (`OPAQUE` right after the
  sets, before the coordinates, or inside the `do` puts the asm between
  the test and the `sll`: reorg loses the slot, and `next`/`x` swap
  `$t2`/`$t3`. One `OPAQUE` alone: 31.)
- `size = 1` before `GTE_MFC2(sx0, 12)`: reorg puts it in the size
  test's delay slot, as the original: 26.
- The two arms' stores in an order found by a random search (600 orders),
  then the loop's node sums (300 orders): 24. The stores' order follows
  the spill register's reloads (`uv0`, `uv2`, `uv3` through `$s6`), so it
  isn't the original's source order; the first arm's `c0` store is still
  early.

Left: the node sums' temporaries and loads' order (the original loads
`m_06`, `m_16`, `m_0E` into `$v1`, `$t1`, `$v0` and builds `xy0` in `$v1`
and `$a0`; ours loads `m_16` first and builds it in the pinned `$t7`).
No form of the sums changed the code (80 tried: temporaries, the halves
in locals, the corner's x in a local or inline); `xy0` unpinned is 29
(it takes `$t8`, the marks' pointer `$t7`). The `nop` before the `rtpt`
(the original's `lh $t2, 0x26`, then `nop`) is still unexplained.

## Group D62: `SkidMarks::DrawSeen` (24 to 18 aligned)

Still parked, 282 instructions.

- Each arm's stores in the original's order, read off its `sw`s: the
  gouraud arm's two colours (`pk[1]`, `pk[4]`), its two codes (`pk[7]`,
  `pk[10]`), then the tag `c0`, `uv0`, `tp`, `uv2`, `uv3`; the flat arm's
  in packet order (`c1`, `code`, `uv0`, `tp`, `uv2`, `uv3`). The first
  arm's `lui $s6, 0xC00` now comes first, as the original's (24 to 20),
  and the second arm matches (18). Both arms fully in packet order: 23.
- Tried, nothing better: the node sums' loads in each source order at
  the first node and in the loop (no change at the first node: the
  pinned `z1`'s `lh` goes first whatever the order, a hard register's
  set; without its pin, 21-30), `xy0` built through a temporary
  (`u32 t = x & 0xFFFF; xy0 = t | (y << 16);`, or the whole value in a
  temporary: no change), the far corner's two `lb`s first, and
  `GTE_RTPT()` (two `nop`s, 284 built) or `next`'s load after the
  `rtpt` (283).
- Left: the node sums' temporaries and their loads' order (the original
  loads `m_06` into `$v1` first; ours `m_16` into the pinned `$t1`) and
  the `nop` between `next`'s `lh` and the `rtpt` (maspsx only adds one
  after a load when the next instruction reads its register, and `.word`
  doesn't; the original's may have been an asm whose text names `$t2`, or
  one with a `nop` of its own).

## Group D64: `SkidMarks::DrawSeen` (18 to 4 aligned)

Still parked, 282 instructions. Each step measured on the one before:

- **x's low half and `x1` kept live past their `or`s** (first node).
  `xy0 = (x & 0xFFFF) | (y << 16)` goes into the pinned `$t7`: the
  `andi`'s result dies in the `or` that sets `$t7`, so local alloc tries
  `$t7` for it first, and it goes there; the original's is `$v1`. `u32 lo
  = x & 0xFFFF; xy0 = lo | (y << 16); KEEP_LIVE(lo);` (an empty asm, no
  code), and `KEEP_LIVE(x1)` after `xy1` (whose `andi` was tied to `x1`):
  18 to 15.
- **The node steps in variables set twice.** sched1 raises a load into a
  pseudo set once (`7f000001` in `-fsched-verbose=5`) but not the pinned
  `z1`'s, so `m_16` came first. With `dx = nd->m_06; x += dx;` and `dy =
  nd->m_0E; y += dy;` at the first node and the same in the loop (`dx`
  and `dy` declared once, so each is set twice), none of the three loads
  is raised: they keep the source's order, the original's, into `$v1`,
  `$t1` and `$v0`: 15 to 12. The loop's sums are now written as the first
  node's (group D57's search had reordered them).
- The loop's `xy0` the same way (`lo` in a block, `KEEP_LIVE(lo)`): 8.
  Group D53's `do` around the first node's `xy0` dropped (a block
  instead): 6, at 281 instructions.
- **`rtpt` with one `nop` before it** (`GTE_RTPT_1()`, as chunk_54's
  `GTE_RTPS_1`): the original's `nop` between `next`'s `lh` and the
  `rtpt`. maspsx adds none before a `.word`, and ASPSX added none either
  where the game has a load right before a command (chunk_54's
  `Model::DrawGT4Cell`, chunk_65's `RenderVertex::DrawQuad`: a maspsx rule adding one
  broke both), so the `nop` was the macro's. The asm with `next` as an
  input operand, or `%0` in its text's comment, adds nothing. 282
  instructions again, 5; the loop's `x1` in a block with its
  `KEEP_LIVE`, 4.
- Left (4): x's low half in `$v0` where the original's is in `$v1`, at
  the first node and in the loop. Local alloc finds `$v0` free over its
  stretched life; in the original something else held it. Tried, none
  better: `lo` or `x1` declared once for both places (global pseudos),
  `lo` computed earlier among the sums, `hi = y << 16` in a variable,
  the `or`'s operands swapped, `OPAQUE(lo)` or `KEEP_LIVE_G(lo)`, and
  `xy0` unpinned (90 and over). Every pin and `OPAQUE` was removed one at
  a time again: all are still needed (5 to 168).

## Group D54: `Particles::Draw` (98 aligned, unchanged)

Scripted searches (`tools/try_func.py --aligned`), nothing under 98:
- the sprite's five stores (`p[3]`, `p[5]`, `p[0]`, `p[7]`, `p[9]`) in
  all 120 orders, each with the `do { } while (0)` around `p[7]`, around
  `p[9]` or none (360 builds): 98 at best (`p[0]` first is 145 off by
  position against 147, the same aligned);
- the second sprite's five stores in all 120 orders, and the four
  sprite words' loads in all 24 orders with `tp |= d->m_04 << 21` after
  each: 98;
- the counter's `i = 100` moved (before `Particles::DrawLines`, after
  `e`, `cam`, `k`, the camera's `vz`, `n`, `last`, or in the `for`),
  with or without the `do` around `p[7]`: 98 to 135;
- the sprite words set twice (each, or each two, initialised at the
  declaration) and their declarations in all 24 orders, with or
  without the `do`: 98 at best;
- a greedy `tools/sweep.py` pass: 97 only with a `do` around
  `GTE_SET_ROT_VA` and noise swaps, not kept.

## Group D69: `SkidMarks::DrawSeen` (4 aligned to a match)

Matched, unparked and its `.s` deleted. It started with local alloc traced on D64's code (`tools/localalloc_trace.py`).

- **Why x's low half takes `$v0`.** At the first node, `lo` (the `andi`)
  lives over halves [48,58) and is tried over [45,61). The only locals
  near it are `x1` (refs 15, [60,72), allocated first, `$v1`), the x1
  `andi` (`$v0`, [68,70)) and `y << 16` (`$a0`). `dx` and `dy` are
  global pseudos (D64 declares them once so they are set twice), so
  local alloc doesn't see them. Over `lo`'s range `$v0` is free and
  `$v1` holds `x1` (its life starts at 60), so `lo` takes `$v0`. With
  only local pseudos, `lo` can't get `$v1` while `$v0` is free.
  Something must hold `$v0` over its life. In the original that is
  `dy`: its add comes after the `andi` in the order register allocation
  sees, and sched2 moves the `andi` down.
- **sched1 keeps the `andi` next to the `or`.** `lo` is set once, so its
  `andi` is a birth (`7f000001`) and is raised to just above the `or`,
  after `y += dy`. No source order gives `dy` a life across it.
- **`lo` as one global pseudo** (declared next to `dx`/`dy`, set at both
  nodes) gives the right registers when `dy` outranks it in global
  alloc and its add comes after the `andi`. `dy` then takes `$v0`, and
  `lo` conflicts with it and takes `$v1`. Two ways to get there, both
  with the right registers but the wrong order:
  - `do { y += dy; } while (0);` with `lo` computed before it (dy 64000
    over lo 60000): registers right at both nodes, 2 aligned (6 by
    position). The `do`'s note makes `y += dy` a sched2 barrier (#1118),
    so the `andi` stays above the y and z adds, where the original's is
    below them.
  - `do { dy = nd->m_0E; } while (0);` with the three loads first
    (`dx`, `z1`, `dy`, then `x += dx; lo = ...; y += dy; z += z1;`): dx,
    dy and lo in `$v1`, `$v0` and `$v1` at both nodes. But the
    barrier on the load moves the `0x3E000000` set (`lui $s7`) up, and
    the `andi` still comes right after `x += dx` (sched2 keeps the RTL
    order between equal priorities): 3 aligned, 27 by position.
  Without a `do`, `lo` (60000) outranks `dy` (52500) and takes `$v0`.
  Without `KEEP_LIVE(lo)` it is 53. With `lo` pinned to `$v1`, it is
  56-143: the pin moves `dx`.
- **The match: `dy` kept live past the `andi`.** `lo` stays the one
  global pseudo, and its `andi` stays where sched1 puts it, next to the
  `or`. A `KEEP_LIVE(dy)` between the `andi` and the `or` makes `dy`
  conflict with `lo` without moving any insn. Its reads also add to
  `dy`'s references: one at the first node and two in the loop put `dy`
  above `lo` in global alloc. `dy` takes `$v0` and `lo` `$v1`, as the
  original. With one read at each node it is 4 aligned (`lo` still goes
  first), and with the `KEEP_LIVE` after the `or` it is 12 (`dy`'s life
  is longer and its priority drops to 42000). `KEEP_LIVE(lo)` is still
  needed: without it, 4.

## Group D70: `Particles::Draw` (98 to 89 aligned, 147 to 108 by position)

Read from `tools/regprio.py` and the `.greg` dump (`--keep`). The
original's saved registers are `e` `$s2`, `i` `$s3`, `uv3`/`uv2`/`uv0`
`$s5`/`$s6`/`$s7`, with `$s1` and `$s4` reload's spill registers. The
`.greg`'s "Spilling reg" lines show reload takes `$t7`, `$s1` and one
more saved register and evicts what global alloc had put there (`lim`,
`last`, `n`): the `$s4` that the original's `n = 0` shows (`addu $s4,
$zero, $zero` for the `CTC2`s) is where global alloc put `n` before
reload spilled it. So global alloc's order has to be `last`, `e`, `i`,
`n`, `uv3`, `uv2`, `uv0`:
- the `do { } while (0)` around `p[7] = uv2` (group D43) weights
  `uv2`'s references and puts it before `i`; without it the sprite's
  words come in the original's order but `n` (784) is before `i` (778)
  and takes `$s3`;
- `n = 0;` between `GTE_CTC2(0, 6)` and `GTE_CTC2(0, 7)` makes `n`'s
  life two insns longer (153 to 155, priority 774): `i` then takes `$s3`
  and every saved register is the original's. After the `CTC2`s it is
  `$s3` again (103); earlier spots (before `cam`, `k`, ...) move the
  prologue (128-142). `i = 100` moved instead: 89-113, nothing better.

With the saved registers right the loop's temporaries still differed.
The original keeps the second sprite's copy `q0` in a register of its own
(`addiu $t4, $t1, 0x28`, `addu $t3, $t4, $zero`) and stores the
second sprite's corners through it (`$t3`), its first five words and the
next packet's `p = q + 10` through `q` (`$t4`). In the C, `q0 = q` was
folded back into `q` by CSE whatever it was used for; `OPAQUE(q0)` after
the copy, with the corners stored through `q0`, gives `q0` `$t3`, `q`
`$t4` and `scale` `$t2` as the original. It takes the first ramp's arm
written in the second's order too (`w`, then `h`, as the original
computes it: `c`'s `MULSHIFT`, `w`'s product issued, then `h`'s): 90
aligned with the three, 130 with the corners still through `q`, 150 for
the arm alone. Then `p[0] = 0x9000000` first among the sprite's stores and
`d->m_04 << 21` read into a local before the sprite's words (`int m =
d->m_04 << 21;` ... `tp |= m;`): the original's `lb`, `nop`, `sll` at the
top, and the build is the original's 313 instructions (89 aligned, 108
by position).

Left: `d` in `$a3` (the original's `$a2`), the spilled `n`'s `sw $zero`
before the loop's pointers where the original stores it after them
(`n = 0` after the `CTC2`s puts the store there, but loses `i`'s `$s3`),
the camera's matrix address in `$a1` (`$v0`), the prologue's
`gOtBuffer`/`m_F8` load order, and the `MULSHIFT`s' reload registers.

## Group D73: `Particles::Draw` (89 to 81 aligned, 108 to 95 by position)

- The second sprite's corners stored in the original's order (`q0[2]`
  first, then `q0[4]`, `q0[8]`, `q0[6]`): 108 to 105 by position.
- `GTE_SET_ROT_VA(&cam->m_view)` in a `do { } while (0)`: the matrix
  address takes the original's `$v0` (88). The lens then takes `$a1`
  (the original's `$v0`): in local alloc's block 2 the address (`do`
  weighted, priority 40000) is picked first, and the lens's widened life
  touches the asm. Without the `do` over the lens, or both in one `do`,
  nested: the same 88.
- `tools/sweep.py dowhile` from there: `p[0] = 0x9000000;` in a `do`
  (82), then `GTE_LWC2(6, 0x34, d)` in one (81). Swaps find nothing.
- Tried, nothing kept: the colour (`d->m_38`) in a variable of its own,
  apart from the ramp's `c` (the original's `$v1` for the colour, `$a3`
  for the ramp; 88, the colour's shifts come out in another order); the
  scaled height stored back into `scale` (`scale = scale * h >> 15;`, the
  original's `sra $t2, $v1, 15`): `scale` is then the original's, but `d`
  and the particles' `$t0` pointer swap (99); `ws` before the height's
  multiply, after the `MFC2`s or in a `do`, and the height's multiply in a
  `do`: 88; `dbl` or `d` in a `do`: 90-108.

Left: the lens in `$a1`, `d` in `$a3` (the ramps' `w` prefers `$a2`,
its `sra`'s, and `d` skips it), the colour and the ramps' `c`, `w` and
`h` one register off, the spilled `n`'s store, the prologue's load order
and the `MULSHIFT`s' reload registers.

## Group D79: `Particles::Draw` (81 to 59 aligned)

- `d` took `$a3` because `w` (lower priority, conflicting) prefers `$a2`
  (its `sra`'s) and `c` (higher priority) had already taken `$a2`. A
  `CLOBBER_REG("$6")` anywhere in `w`'s life is a barrier inside the
  ramps' block, which sched1 reorders: 183-197. Pinning `w` alone to the
  original's `$a3`: 92. Pinning both `c` and `w` to `$a3`: `d` takes `$a2`,
  66.
- With `c` pinned, the colour is a variable of its own (`col`): 62, and
  pinned to the original's `$v1` with the shifts in the order `fb`, `fg`,
  `fr`: 59 (the other five orders 63-64, free 62-65).
- Tried on top, nothing kept: the height as `h = d->m_b[0]; h +=
  MULSHIFT(...)` (73) or with the operands swapped (66), `h` pinned to
  `$v1` (93-206), `scale = scale * h >> 15` (85-89), the ramps' `c` local
  to each arm (no change from 81).

Left: the height's load and sum in `$v1` (ours `$a0`/`$a2`) and its scaled
value in `scale`'s `$t2`, the first arm's last `MULSHIFT`'s registers, `m`'s
`$v0`, the 0x9000000 constant's register, the spilled `n`'s store and the
prologue's load order.

## Group D81: `Particles::Draw` (59 to 45 aligned)

Still parked, 313 instructions.

- **The second arm's height summed into its load's variable** (`h =
  d->m_b[1]; h += MULSHIFT(...)`) **and scaled into `scale`** (`scale =
  scale * h >> 15`, the corners' `y0` from `scale`): the step and shift
  take the original's `$t7`/`$s1` and the scaled value scale's `$t2`
  (59 to 55). Each alone, or the first arm written the same way, was
  worse (56-83, and 203 with both arms split and the scale).
- **`m` pinned to `$v0`** (free, it took `$a0`, freed by `last`'s
  store): 52.
- **The tag and the second sprite's 0x200000 as variables** (`int tag
  = 0x9000000;` stored to `p[0]` and `q[0]`, and `int k2 = 0x200000;`
  first in the `dbl` block): the tag takes `$v0` and the constant `$t7`,
  so the second sprite's tag is stored before the sum, as the original
  (47). The tag pinned to `$v0` as well is no better; without its
  variable, 59; with the sum first in the block or in a variable of its
  own, 58-60.
- **The Z scale's `w << 11` pinned to `$a1`** (free `$a3`): 45.
- Tried, nothing kept: `lens` pinned to `$v0` (48: the matrix address
  then takes `$a1`), `gOtBuffer` through a local, pinned or not
  (47-48), the height pinned to `$v1` for the function (102) or in a
  block of each arm (87-207), the colour's masks as separate statements
  (45-46).

Left: `lens` in `$a1` (the original's `$v0`) and `gOtBuffer`'s pointer in
`$a0` (`$v0`, with `cx`'s load before `gOt`'s), the spilled `n`'s 0 stored
before the loop's pointers, the heights' `$v1` (ours `$a0`/`$a2`) and the
product's `mflo` into it, `ws` computed after the scale, the screen
coordinates' registers (`sxy` `$a3`, `sz` `$a2`) and the colour's mask order.

## Group D81b: `Particles::Draw` (45 aligned, unchanged)

The first arm's height, from `tools/localalloc_trace.py`: the load
(`d->m_b[0]`, reg 184, life 4) and the `MULSHIFT`'s result (182, life
2) are locals that both die into the sum `h` (global). The result's
shorter life puts it first, and with `$v0` busy it takes `$v1`, the
load `$a0` and `h` (by preference for the load's register) `$a2`. The
original has the load in `$v1` and the result in `$a0`, so its load had
the higher priority or the result skipped `$v1`. The `MULSHIFT` in a
variable before the load (`int t = MULSHIFT(...); h = d->m_b[0] + t;`)
in the first arm, the second or both: 74-79 (the globals all move).

## Group D84: `Particles::Draw` (45 aligned, unchanged)

Tries on the heights. None kept.

- The original's `h` is in `$v1` in both arms (the load's register, by
  preference: `addu $v1, $v1, $a0`), and the scaled product's `mflo`
  goes into it too. Ours has `h` in `$a2`. In the second arm that moves
  the `MULSHIFT`'s temporaries off the original's `$a2`/`$a0`.
- The sum's operands swapped (`MULSHIFT(...) + d->m_b[0]`): first arm
  79, both arms 80. The second arm's sum in one statement (`h =
  d->m_b[1] + MULSHIFT(...)`, the first arm's form): 74.
- The load pinned to `$v1` in a block of its own (`register int hl
  asm("$3") = d->m_b[0]; h = hl + MULSHIFT(...)`): 85 in the second
  arm, 197-198 in the first or both (the colour is pinned to `$3` as
  well).

## Group D90: `Particles::Draw` (45 aligned, unchanged)

Tries after chunk_15's variable-reuse lever (#1180) and chunk_64's
parameter copy (Group D90 there). Nothing kept.

- **The parameter copy doesn't apply.** `ps` is the only parameter. It
  is already in the original's `$fp`, so its REG_EQUIV costs nothing.
- **The heights' `$v1`.** The original's `h` is `$v1` in both arms, and
  the scaled product's `mflo` goes into it as well. Reusing `h` for the
  product (`h = scale * h; scale = h >> 15;`) changes the whole
  allocation: no spill, a 0x50 frame, 308 built, 126 aligned. Also
  reusing it for `ws` (`h = w >> 1`, the corners from `h`): 57. With
  `ws` computed before the scale: 45. The load in a block-local (`int hl
  = d->m_b[k]; h = hl + MULSHIFT(...)`) reads 45 in the first arm and 74
  in the second or both. With the load one or two `do`s deep, to raise
  its local priority over the `MULSHIFT`'s result: 48 in the first arm,
  75-76 elsewhere. The result still takes `$v1`, because the `MULSHIFT`
  output's two-insn life ranks above any load's.
- **`n`'s store.** Reload evicts `n` from `$s4`. Together with the
  pseudos it evicts from `$t7` and `$s1`, that needs three reload
  registers (`Need 3`, insn 629). With `n = 0` moved after `last = 0` or
  into the `for`, the two stores come out in the original's place but
  in the order `last`, `n`, and `i` loses `$s3` to `n` (65). `n = 0`
  before `spr` or `last` (the original's store order) reads 61, and 71
  with `i = 100` in a `do`. At the top of the function it reads 108.
- **`lens`.** The `do { } while (0)` around `lens = cam->m_lens` (group
  D73) makes no difference now: 45 without it, and 45 two `do`s deep.
  Putting `k`'s set in it as well, or in a `do` of its own, reads 53.
- **`sxy`/`sz`** through the pinned `w`/`c` variables, to get the
  original's `$a3` and `$a2`: 56-57. Only `sz` through `c`: 48.

Left as D84: the first arm's `MULSHIFT` result takes `$v1` ahead of the
height's load, and that keeps `h` off `$v1` in both arms. `sxy`/`sz`
follow `w`'s pin.

## Group D95: `Particles::Draw` (45 aligned, unchanged)

Notes only. Why the first arm's `MULSHIFT` result takes `$v1`, read from
local-alloc.c.

- **The priorities can't change.** `QTY_CMP_PRI` is `floor_log2(refs) *
  refs / life`. The result (reg 182) has 4 refs over a life of 2, so 4.
  The height's load (reg 184) has 4 refs over a life of 4, so 2.
  `MULSHIFT` is a volatile asm, which sched1 treats as a barrier: it
  depends on every earlier insn and every later insn depends on it. So
  the load, written first, always comes before the asm, and its life is
  at least 2 longer than the result's. The original has the same order
  (`lh $v1, 0x22` before the asm's `mult`), so its load can't have won
  on priority either.
- **What can make the load win.** `block_alloc` first places every
  quantity that has a suggested hard register (`qty_phys_sugg`, set by
  `combine_regs` when one side of a tie is a hard register), before it
  sorts the rest by priority. The other way is for `$v1` to be taken
  over the result's whole life. Both need a hard register near the
  height. The load pinned to `$v1` in a block of the first arm, with
  the colour's `$3` pin scoped to its own block so the two don't
  overlap: 198. The register pressure changes, there is no spill, and
  the frame is 0x50. With the colour's block alone: the same code
  (45).
- **The scale in each arm**, to test whether jump2's cross-jumping made
  the tail the original shares (`scale = scale * h >> 15` in both arms,
  `ws` after the join). The first arm's sum then goes in place, `addu
  $a0, $a0, $v1`, the original's form with the registers the other way
  round. But the globals all move: 129. With `ws` in the arms too: 142.
  With `h` a block-local in each arm (`int h1 = ...`): 129-199.
- The `MULSHIFT`'s step and shift read into locals before the height's
  load (the per-arm scale base): the same code (129).

## Group D98: `Particles::Draw` (45 to 1 aligned)

Still parked, 313 instructions, 5 off by position: only the spilled `n`'s
0 is stored in the wrong place. In order:

- **The heights' `$v1`, from the second arm.** `h` is a global pseudo
  (set in both arms), so local alloc places each arm's `MULSHIFT`
  temporaries first, and in the second arm they took `$v1`/`$a0`, which
  `h` (live across the asm) then can't have. The original's second arm
  has the result in `$a0` and the temporary in `$a2`: `$v1` and `$a1`
  were taken there. `h` pinned to `$3` for the loop body (`register int
  h asm("$3")`; the colour's `col` is `$3` too, their lives don't
  overlap) takes `$v1` away from the asm's outputs. Alone that reads 93:
  `e` takes `$a2`, which in the original the temporary holds over `e`'s
  life.
- **The age past the middle a block-local** (`int a2 = age -
  d->m_mid;`, used by the arm's two `MULSHIFT`s): local alloc gives it
  `$a1`, so the earlyclobber temporary of the last `MULSHIFT` skips
  `$a1` and takes `$a2`, and `e` is back in `$t0` (43).
- **The first arm's height loaded into `h`** (`h = d->m_b[0]; h +=
  MULSHIFT(...)`, the second arm's form): the result takes `$a0`, the
  original's `addu $v1, $v1, $a0` (39). Without the pin this was worse
  (groups D79, D84).
- **The join's variables reused**, as the original's registers say: the
  product and the half width in `h` (`h = scale * h; scale = h >> 15; h
  = w >> 1;`, the corners from `h`). The half width's `sra` then stays
  after the product's `mflo`, because it writes `$3`, which the `mult`
  reads. 44 alone, with the mfc2s still off. Then the screen position
  read into `w` (`GTE_MFC2(w, 14)`, `$a3`, 29), the depth into `z`
  (`GTE_MFC2(z, 19)`, `$a2`, the OT depth's register: one variable set
  twice, a global pseudo, 19), and `x` as `w = (short)w;` (13). The
  corners' `x1 = x + h` then ties to `h`'s `$v1`, as in the original.
- **The loop's increments** as `e++, i--` (12): the pointers' `addiu`s
  before the counter's, the original's order.
- **The colour's masks** (11): `fg`'s shift and `fr` in a `do { } while
  (0)` and `fg`'s mask after it, giving the original's `sra`, `sll`,
  `andi` (fr), `andi` (fg). Other orders and splits read 12-14.
- **The OT and packet loads out of their `do { } while (0)`** (group
  D19's, 7): `gOtBuffer` is loaded into `$v0` first, then `cx`, `gOt`,
  `gPacketNext`, as in the original. Of the 24 orders with and without
  the `do`, the source order without it is best.
- **The position's three loads first** (`int ax = e->m_pos.vx; ...; ax
  -= cx; ...`, 6): `cx`'s reload then follows them.
- **`lens` and the matrix address pinned to `$v0`** (3). Local alloc
  first tries each quantity over a range two slots wider (the
  `INSN_SCHEDULING` fake birth and death), and over that range the
  matrix address still held `$v0`, so `lens` took `$a1`. Pinning `lens`
  alone reads 9 (the matrix address moves). With the matrix address
  pinned (`register MATRIX *mv asm("$2")`), group D73's `do` around the
  rotation is no longer needed.
- **`w` unpinned** (group D79's pin, 1). `w` is now also the screen
  position, so it is a global pseudo, and `x`'s sign extension's
  temporary (a local) doesn't tie to it. The temporary takes `$v0` and
  `w` keeps `$a3`. Pinned, the temporary took the dying `$7` by
  suggestion. `c`'s pin is still needed (9 without).
- Removed with no change, each one measured alone and then all together
  (#1199's lead: the plainest form): the `do { } while (0)` around
  `lens = cam->m_lens`, the tag's store, the far colour's `LWC2` and
  `lim`, and group D19's and D81's pins on the Z scale's `w` and `h`.
  Still needed: `last`'s `do` (61 without), `OPAQUE(q0)` (136), the
  pins on `m` (4), `col` (8) and `c` (9), and the `k2` variable (12).
  `n` or `i` as `short`/`u16`/`u32`: 4-23.

Left: `n = 0`'s spill store, before `CTC2(0, 7)`, where the original
stores it after the loop's pointers. Written after the CTC2s, the store
goes where the original's is, but `n`'s life shrinks from 155 to 153
insns. Its global-alloc priority (784) then passes `i`'s (778), and the
two swap `$s3`/`$s4` (18-20 aligned). `i = 100` moved trades lives with
`e` instead: after `e = ps->m_items` `i` is 177 (791, `e` 179). No
other place between 178 and 179 was found. Also tried: `n` and `last`
in one statement, `n` after `spr` or `last` (18-21), and `n = 0` in a
`do` (66).

## Group D103: `Particles::Draw` matches

The last difference, `n = 0`'s spill store, came down to integer live
lengths (`tools/regprio.py`). With the store after the CTC2s, `n` has 6
references over 153 insns, priority `2*6/153` (784), and must stay below
`i`'s `2*7/L` and `e`'s 791 above `i`, so `i`'s life must be at most 178
(or `n`'s at least 155 with `i` at 180).

- **`i` at 178 can't be had.** sched1 puts the gCamera load right before
  the matrix address with one filler (the load's delay) between them, and
  of `i = 100` and `e = ps->m_items` the one later in the source is the
  filler, the other goes before the load: `i` 179 and `e` 177, or `i` 177
  and `e` 179 (which swaps them). After the rotation asm `i` is 167 and
  passes `e`. `i` as an up-counter (`i < 100`, `i != 100`) isn't
  reversed: 314 instructions.
- **`i = 100` after the `if`** (179, 782): the first insn of the block,
  which reorg still moves into the branch's delay slot, as the original.
- **One empty asm after the loop**, before `gPacketNext = p`
  (`DELAY_SLOT_BARRIER()`, no code): `n` is live there, its life is 154
  (779, below `i`'s 782). Between the two stores it reads 17 off
  (the barrier splits the reload from its `sh`). With `i` before the
  `if`, two barriers (`n` 155) match as well; one is enough here.
