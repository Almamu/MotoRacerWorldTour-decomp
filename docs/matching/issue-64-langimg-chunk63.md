# The game's chunk_63: an animation's bounds (#64)

Bounding boxes of chunk_62's animations (`Anim63`, chunk_62's `Anim62`:
its model at 4, its channels of 0x80 bytes at 8, which are also the nodes
of a tree, a child at 0 and a sibling at 8):
- the channels' values at 0x10 saved in a `new[]` array and pointed at
  32-byte buffers of a second one, then chunk_64's `Anim::LinkParents`
  (`Anim::UseScratchMatrices`); put back, `Anim::LinkParents` again, and both arrays and
  the record deleted (`Anim::RestoreMatrices`);
- a channel's box: its part's points (a count at 0x16, the first at 0x1C,
  in the model's table at 0x14) shifted by 12 minus the model's value at
  0x1C, through `VecMin` and `VecMax` (the lowest and the
  highest), or zero when the part has none (`Anim::PartBounds`);
- a node's box moved by its vector at 0x1C, added into a box, then its
  child's and its sibling's (`Anim::TreeBounds`, recursive);
- the box of a channel's subtree (`Anim::SubtreeBounds`) or of the channel alone
  moved by its vector (`Anim::ChannelBounds`), each optionally after the
  channels are set up with chunk_64's `Anim::PoseMatrices` and an identity
  matrix, then chunk_62's `AnimChannel::TreePositions` (between the save and the
  restore). chunk_33 calls both with 1.

One file, `src/langimg/chunk_63.cpp`, 0x8008F368-0x800910EC.

8 functions, all matching.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals; `-fmove-all-movables` since group 5r (the two drawing functions'
loop constants; the other six match either way).

## Notes

- **`new[]` of a class with an empty constructor.** `Anim::UseScratchMatrices`'s
  first `__builtin_vec_new` is followed by an empty loop counting down
  from the count minus one to -1: GCC's loop over the elements for a
  constructor that does nothing. `struct Buf63 { int m_00[8]; Buf63() {}
  };` gave it; the second array (of pointers) has none.
- **`delete` tested.** `Anim::RestoreMatrices` tests the record for 0 before
  `__builtin_delete`; for a struct without a destructor GCC doesn't, so the
  source does: `if (s) { delete s; }`. `delete[]` of a type without a
  destructor is `__builtin_vec_delete` with the pointer alone.
- **The box through a pointer.** `Anim::TreeBounds`, `Anim::SubtreeBounds` and
  `Anim::ChannelBounds` keep the local box's address in a saved register:
  `Box63 *pb = &b;` used for the calls. For the last copy out, where the
  original addresses the highest corner from the stack, it's `&b.m_max`,
  not `&pb->m_max`.
- **A shift read first, subtracted later.** `Anim::PartBounds` reads the
  model's value at 0x1C before the part's fields and computes `12 - sh`
  after them: `int sh = m->m_1C; ...; sh = 12 - sh;` (computed at once,
  33 off).
- **Stack slots shared.** `Anim::ChannelBounds`'s vector for the move shares
  the matrix's slot (0x28): the matrix is declared in the `if`'s block, the
  vector in a block of its own ("Locals in separate blocks share slots" in
  the techniques).
- **Chained assignments** (chunk_48's note) gave the boxes' corners set
  to `0x7FFFFFFF` and `0x80000000` and the identity's rows, through inline
  functions; the corners zeroed one statement at a time.
- **The drawing functions.** `Anim::DrawKind1` (643 instructions, matched
  in group D101) and `Anim::DrawKind1Lit` (849, matched in group D64), marked hand-written
  by splat, are compiled GTE code (group 5q), written in group 5r (below).

## The functions

| Function | State | Notes |
|---|---|---|
| `Anim::DrawKind1` | matches | the shadow (group D101) |
| `Anim::DrawKind1Lit` | matches | the lit draw (group D64) |
| `Anim::UseScratchMatrices` | matches | the channels' values saved |
| `Anim::RestoreMatrices` | matches | the channels' values put back |
| `Anim::PartBounds` | matches | a channel's box |
| `Anim::TreeBounds` | matches | a subtree's boxes added |
| `Anim::SubtreeBounds` | matches | a subtree's box |
| `Anim::ChannelBounds` | matches | a channel's box, moved |

## Group 5q: compiled, not hand-written

- `Anim::DrawKind1` (644 instructions) and `Anim::DrawKind1Lit` (850) are GCC
  output: GCC's prologues and epilogues (`$ra`, `$fp`, `$s7` down to
  `$s0`), their two `sub`s each `MULSHIFT`'s, the GTE moves `asm`s. Still
  asm for their size.

## Group 5r: the two drawing functions written

Both parked, the same structure (`Anim63` grown to its fields at 0x24-0x36,
`Model63` to 0x74, `Part63` to 0x20, the faces `Face63`, the groups `Grp63`):

- the Z scale factors saved, the matrix (the camera's at 0x40 by default)
  as the light matrix and the background colour, the packet colours in
  the scratchpad at 0x3F0 (and, for `Anim::DrawKind1Lit`, the halved ones at
  0x3F8 and the environment map's at 0x3DC-0x3EE);
- the model's origin projected for its depth (clamped to -0xBF..0x7FA) and
  new Z scale factors from its size; an ordering table of 512 entries
  cleared in the packet buffer and linked into the main one at that
  depth;
- channels (indices from the model's table at 0x24, from the last) and the
  model's face groups (0x70, four bytes each, faces from 0x4C): a
  channel's matrix times the light matrix as the rotation (`Mul63`), its
  translation by the same in two halves (`Tr63`), a table of ten depth
  offsets in the scratchpad at 0x3D0 from the result's last row
  (`Tab63`), the part's points projected into the scratchpad (three at a
  time, the shadow; one at a time with its normal lit by `cc`, the draw);
- each face culled with `nclip` (a quad's second triangle tried too) and
  added as a POLY_FT3/FT4 at its average depth plus two table entries and
  a bias from its flags; the draw adds a second packet (the environment
  map) first when the face's flag 0x400 is set; the count of faces at
  0x36.

`Anim::DrawKind1` (643 instructions, the original's size and frame) differs
in registers: the original copies the scale into `$t2` from where it's
computed, its spill registers are `$t5`/`$t8`/`$t9` where this has `$t6`,
and the loads at the top are scheduled otherwise (244 aligned).
`Anim::DrawKind1Lit` is 846 instructions of 849 with a frame 8 bytes smaller
(498 aligned): its scratchpad pointer gets `$s7` (the original builds
0x1F800000 again at each read and keeps the group pointer there, the
depths' table spilled). What got them there is in the techniques ("The big
drawing functions, written from scratch").

## Group 5s: `Anim::DrawKind1Lit` to the original's frame

498 to 243 aligned (268 in #633, 243 in the next pass), the frame now the
original's (851 instructions of 849). In the order it mattered:

- **The scratchpad's words through an inlined pointer argument.** The
  original has no register for 0x1F800000 in the loops: `lui $t8; lw $t8,
  0x3DC($t8)` for each read, `sh` through `$at` for each store, the
  assembler's macros for a constant address. As `*(int *)0x1F8003DC` the
  address goes into a register when the RTL is made and
  `-fmove-all-movables` hoists it (947 instructions); through `spad +
  0x3DC` the variable takes `$s7`. `Lw63((int *)0x1F8003DC)` (`static
  inline int Lw63(int *p) { return *p; }`, and `Lh63`, `Lhu63`, `Sh63`)
  keeps it a constant: the inliner puts the constant itself in place of
  the argument, with no register. A `spad` variable stays for the one
  place the original builds the base in a reload register and adds to it
  (`spad + c->m_3C->m_1E - 8`: `lui $t8, 0x1F80; addu; addiu -8`); with 3
  references it gets no register.
- **`i == ng - 1`, not a `last` variable.** The original computes `ng - 1`
  in `$s5` for `i = a->m_00 + ng - 1`, and copies it to a stack slot at
  the loop's entry (`sw $s5, 0x50($sp)` after the `beqz`): the loop pass
  hoisting `ng - 1` out of the loop's `i == ng - 1`, as a copy of the
  value it already had. `{ int t = ng - 1; i = a->m_00 + t; }` and the
  comparison written out gave that (and `$s5` free for the face loop's
  0x07000000, which the original keeps there): 385 to 268 aligned and the
  frame right.
- **`i1 >> 16` in a variable of its own.** The original decodes the four
  offsets (`andi`, `srl`, `andi`, `sra` into `$a0`, `$v1`, `$a1`, `$t0`)
  before the three `lwc2`s; `i1 >>= 16` reused `i1`'s register. `int o0 =
  i0 & 0xFFFF; ...; int i3 = i1 >> 16;` first moved the face loop's
  registers up one, as the original's (508 to 413).
- **`m` one loop deeper (not kept).** The face loop's 0x07000000 (8
  references) comes before `m` (14) and takes `$s4`, `m` `$s5`, the
  original's swapped. A `do { } while (0)` around the channel loop's three
  `ctc2`s of `m->t` gives `m` 17 references and `$s4`, but costs 11
  elsewhere (the `do`'s notes change the schedule around it), so it's out.
- **The channel's matrix read through `cm`, not a copy.** `u16 *h = (u16
  *)cm;` for the colour matrix's halves cost an `addu $v0, $t3, $zero` and
  put `cm` in `$t3`; `((u16 *)cm)[k]` directly gives the original's `$t0`
  (268 to 243 with the `do` above dropped).

Left: `m` and 0x07000000 swapped, the scratchpad's stores at the top in
another order (the original keeps them in source order with the globals'
loads moved up; `volatile`, plain or through the inlined accessors, keeps
the order but loses the CSE of `gEnvMapTexture` and the folded addresses, 862
instructions), `Mul63`'s loads in another order, the scale computed in
`$a1` and copied to `$t1` there (`Anim::DrawKind1` has the same copy; `scale
= 0x1000; scale <<= sh;` and a temporary don't give it). `Anim::DrawKind1`
doesn't want the `i == ng - 1` change: its `last` is computed in `$t8` and
stored at once (244 to 274 with it).

## Group 5t: the scale's copy and the skipped channels

`Anim::DrawKind1` 244 aligned (unchanged in count, two of its shapes now the
original's), `Anim::DrawKind1Lit` 243 to 241.

- **The scale's copy.** Both originals compute `0x1000 << sh` at the top
  (`$a0`/`$a1`) and copy it (`addu $t2, $a0` / `addu $t1, $a1`) right
  before its first use, `w = (scale >> 8) * l->m_14`. `sc = 0x1000 << sh;`
  at the top and `scale = sc;` there gives the copy: `scale` lives on past
  the depth clamp's branches (`r = MULSHIFT(size, scale, 24)`), so CSE
  makes it the class's first register and keeps the copy, and combine
  doesn't fold the shift into it. (`scale = 0x1000; scale <<= sh;` and a
  temporary in the same statement don't.) Only the register of the copy
  is left in `Anim::DrawKind1` (`$t1` for `$t2`).
- **`goto` the face loop, not `continue`.** The original fills the outer
  loop's `bnez` (to the groups' branch) with `addu $t2/$t6, $zero, $zero`:
  `nf = 0` at the top of the body is live into the channels' branch,
  whose skipped channels (`fl & 0x30`, the mask) jump to the face loop's
  test (`.L8008FB18`/`.L80090778`, just inside it) instead of the outer
  loop's. As `continue` the `nf = 0` is dead there and GCC drops it.
- Tried, no better: `i == ng - 1` in `Anim::DrawKind1` (272: the copy at
  the loop's entry comes, but `col` keeps `$fp` and the order is spilled,
  where the original spills `col` at 0x48 and keeps the order in `$fp`;
  moving `order = model->m_24` later doesn't change that), the `nf = 0`
  of the skipped groups as the else's default (265), `Mul63`'s loads
  reordered (its three loads are already the original's m[1], m[3],
  m[0] once scheduled; reordered in C 277).

## Group 5v (greedy `tools/sweep.py` passes, each swap read)

- `Anim::DrawKind1` 244 to 163 aligned and `Anim::DrawKind1Lit` 241 to 177: the
  divisions' constants and `last` split (`k = 0x100000; k /= r * 2;`),
  several stores and loads in `do { } while (0)`, neighbouring
  statements swapped. One swap the sweep kept in `Anim::DrawKind1Lit` put
  `GTE_MFC2(otz, 7)` before the `avsz3` that sets it (the old OTZ read),
  so it was undone (still 177).

## Group 4ac

- Each of the greedy passes' `do { } while (0)`s dropped on its own
  (`tools/sweep.py edits`, one variant per `do` and one with all):
  every one is worse aligned in both functions (`Anim::DrawKind1` 163 to
  164-205, `Anim::DrawKind1Lit` 177 to 178-199), so they stay. `Anim::DrawKind1Lit`
  is still 852 built for 849: the scratchpad stores at the top (the
  original loads `gEnvMapTexture`, `gEnvMapUV00` and `gEnvMapUV02` before the
  first stores) and the `0x1F8003E8` store's place account for most of
  the count.

## Group 4ae: #716's block locals in the drawing loops

`Anim::DrawKind1` 163 to 53 aligned, `Anim::DrawKind1Lit` 177 to 105, both still
parked.

- **One variable set twice isn't tied.** The original's depth tables come
  from a value reused: the channel's flags, then the two translations
  (`int fl = c->m_36; ... GTE_CFC2(fl, 3); fl = (fl << 16) >> 23;
  Tab63(..., fl); GTE_CFC2(fl, 4); fl >>= 7; ...`), and the groups' two
  rows through one `x` set twice. Local alloc then doesn't tie the shift's
  result to its operand, and the values take the original's `$a0`/`$v0`
  (`Anim::DrawKind1` 105 to 71).
- **The face loop's loads as block locals** (#716): the two index words
  and their four halves first (`int a0 = e0 & 0xFFFF; ...`, then the
  three addresses), each packet's `m_0C`, `m_10`, `m_14` loaded together
  in a block before their stores, the quad's second `mfc2` in its own
  `ms2` (163 to 105). In `Anim::DrawKind1Lit` the triangle's last store and the
  quad's (`((u16 *)q2)[14]`, both from `$v1`) then cross-jump into one, as
  the original's.
- **The loop-entry copy of `last`**: a copy made just before the outer
  loop (`int lst = last;` inside `if (i != 0)`, compared in the loop) is
  kept, as CSE doesn't follow it into the loop's blocks: the original's
  `lw 0x3C; sw 0x44` there, and the order pointer in `$fp` with `col`
  spilled (163 to 138).
- **The tables' pointers inside the face loop's body** (`s8 *tab =
  (s8 *)0x1F8003D0;` as the body's locals, only the scratchpad's base
  before the loop): loop.c hoists them after the loop's entry test, the
  base's `lui` before it, as the original's (65 to 60).
- `z0 = otz + bias;` and the clamp on `z0` (no new variable, no `otz +=`),
  `f++, nf--` in the loop's step, `do { last = ng; } while (0);` (the
  globals' loads at the top in the original's order, 643 built), `order`
  loaded before `g`.
- `Anim::DrawKind1Lit`: the colour matrix's two `lhu` words as `u16` asm
  operands (`Lhu63` returns `u16`): combine folds a plain `mem` into the
  `ctc2`'s operand and reload loads it into `$t9`/`$t8` as the original's;
  through an `int` (a `zero_extend`) it got a pseudo. The triangle's
  `mfc2` after both of its `q2[1]`/`p[1]` stores, `ms` a local of each
  branch, the normals' mask set after the first `lwc2`s.
- Left in both: the scale's copy and the size's product in swapped
  registers (`$t0`/`$t2`; scale's priority is the higher), the
  scratchpad's base at the top in `$t0` (local alloc gives it what's
  left), the divisions' registers (`k` is set again later, so `k = d /
  (w * 3)` isn't tied; fresh locals for the two quotients move every
  global register, 53 to 84), and the depth's sum (the original's `z` in
  `$a3`, `fl` reused for the bias). In `Anim::DrawKind1Lit` the quad's
  `0x09000000` stores together after the fourth `lwc2` are the original's
  (one reload), but flip the spill registers after them (105 to 111).

## Group 4af: the depth sum and the divisions

`Anim::DrawKind1` 53 to 38 aligned, `Anim::DrawKind1Lit` 105 to 103, both still
parked.

- **The depth sum as one expression, then set again** (53 to 44): `y = z
  + tab[(fl >> 14) & 7] + tab5[(fl >> 22) & 7]; y = y + ((int)((fl << 19)
  & 0xC0000000) >> 27) - sub.m_10;`. The mfc2'd `z` now gets the
  original's `$a3`, and the two table adds stay in it; `z +=` statements
  (any order, the bias reusing `fl` or not, the mfc2 moved) put the whole
  chain in one quantity with `$v0`. The `(int)` keeps the `sra` (the
  constant is unsigned). Left: the second add goes to `$v0` where the
  original keeps it in `$a3` (only the third, `+ b`, moves to `$v0`); no
  split tried gives that. In `Anim::DrawKind1Lit` the same rewrite is worse
  (110-114), as its sum is scheduled around a `tab5` kept in `$s1`.
- **The second quotient in `w`** (44 to 40 with the next): `k = d / (w *
  3); ... w = d / (w * 4);` and both `ctc2`s after the second `div`, as the
  original's. `d` takes the original's `$v1`; a fresh local for either
  quotient changes the global registers (the frame's 547 by position).
  Not in `Anim::DrawKind1Lit` (129-134).
- **`{ int c = 0x100000; k = c / (r * 2); }`** (42 to 38 with the above,
  `Anim::DrawKind1Lit` 105 to 103): the constant in `$a0` as the original's.
- Tried, no better: `scale`'s copy at every earlier place (its priority
  stays above `size`'s: 4 references to 3, as each asm input counts twice),
  `w` from `sc`, `size` set or used in a `do { } while (0)` (the latter
  breaks the frame), the packet table's `s->m_08`/`m_0C` stores after
  `gPacketNext`'s load (the original's order only through `sub.` directly,
  which then addresses them from `$sp`), and single `swap`, `split` and
  `dowhile` sweeps after these.
- Why `m` gets `$t1` and `size` `$t0` in the original isn't clear: no
  local holds `$t0` in its first blocks, so either `size` outranks `m` (8
  references over 54 instructions to 3 over 37) or the scratchpad's base
  isn't a local there (it's `$a1`, possibly a reload register of an
  unallocated constant pseudo, as in the face loop).

## Group 4ag: the points' loads and the first quotient

`Anim::DrawKind1` 38 to 34 aligned, still parked; `Anim::DrawKind1Lit` stays at
103 (none of these port).

- **The points' four words in load order, declared `x0, x1, z0_, z1`**
  (38 to 36): `x0`, `z0_`, `x1`, `z1` loaded in the original's order
  (`lw`, `lh`, `lw`, `lh`), `x1` declared before `z0_`. Their priorities
  tie and global alloc then takes the lower pseudo first, giving `x1` the
  original's `$t0`.
- **The first quotient in `sh`** (36 to 34): `sh = d / (w * 3);`, `sh`
  dead after the scale's shift. The scale's copy then takes the
  original's `$t2`. Left: `size` in `$t3` for `$t0` and the quotient in
  `$t0` for `$a0` (`sh` is global, as the scale's `do { } while (0)`
  splits the block). The original's quotient is in `sc`'s `$a0`, but
  `sc` as the quotient (global too, 46), without the `do { } while (0)`
  (48) or with a fresh local (71, the frame moves) is worse.
- Tried, no better: the scratchpad's base set just before its stores
  (still `$t0`, one more `nop`); `pts` loaded just after `ng` gives the
  original's reload registers (`$t5` for `pts`, `$t8` for `last - 1`) but
  not its schedule (39); the stores through the constant addresses (the
  assembler's `$at`); the tables' pointers set in the depth block (the
  original's hoisting order, `0x09000000` first, but CSE folds the
  constants into the adds, whose operands then swap: 37); the packet
  table's `0x100`/`0x80` stores after `gPacketNext`'s load (the scheduler
  still puts them first, also with the global read through a one-element
  array alias; through `sub.` it keeps them after but addresses them
  from `$sp`); `w` from `sc` (CSE puts `scale` back) and `scale`'s copy
  at earlier places.

## Group 4ah: the face loop's tables and the depth sum

`Anim::DrawKind1` 34 to 25 aligned, still parked; `Anim::DrawKind1Lit` stays at
103 (none of these port).

- **Flags re-swept first** (#735): without `-fmove-all-movables` the two
  parked functions go to 140 and 161 aligned, and none of 16 other flags
  added to it (`-fno-strength-reduce`, `-fno-gcse`, `-fno-force-mem`,
  `-fregmove`, ...) or GCC 2.95.2 helps either; the flag stays.
- **The first quotient in a fresh variable** (34 to 30): every assignment
  of the top block's values to variables (`sc`, `size`, `w`, the lens
  product, both quotients; 1278 variants, then 288 more with `size` and
  fresh variables) found one shape: the lens product in `sh` and the first
  quotient in a variable of its own (`d` now, the original's `$a0`); the
  product in `d` instead moves every global register (528 by position).
- **The depth sum** (30 to 26): `z += tab[...]; z += tab5[...];` (both in
  the mfc2'd `z`'s `$a3`), then `y = z + bits;` and `y = (y - sub.m_10) &
  0x1FF;`: the subtraction gets a register of its own (`$v1`, from
  `sub.m_10`'s load) and the mask goes back to `$v0`, as the original's.
  120 combinations of the sum's form, the bits' variable and the last two
  steps; only this one gives all four.
- **The tables' pointers at their use, from `sp`** (26 to 25): declared in
  the depth block as `s8 *tab = (s8 *)(sp + 0x3D0);` (the face block's
  scratchpad base), not at the top of the loop's body. loop.c then hoists
  `0x09000000` before them, as the original's, and the adds keep the
  pointer first (`addu $v1, $t6, $v1`); as plain constants in the depth
  block the order is right too but the adds' operands swap (27).
- Left, all in the top block: `size` in `$t3` for `$t0`, the lens product
  in `$t0` for `$v1` and the second quotient in `$v0` for `$v1`, the
  scratchpad base's `lui` in `$a2` for `$a1` with `a->m_00`, `sh`, `pts`
  and `last - 1` one register off around it, and the packet table's
  `0x100` stored before `gPacketNext`'s load.
- Tried, no better: every order of the 0x3F0 store, `pts`, the scale's
  `do { } while (0)`, the 0x3F4 store and `bias` (480 variants, the
  `do`s on and off, `spad` set at the top or just before), `spad` set at
  any place or as an `int *` (it's a constant: no change at all; the loop
  reading 0x3F0/0x3F4 through the face block's `sp` is the same), `i`'s
  sum in four forms at six places, the packet table's two stores at every
  place in `gPacketNext`'s block or through `sub.` (the scheduler moves
  them first whatever the order: it knows `s` is the frame). A 35-minute
  permuter run at `-j1` (score 1810 to 1180) only copied `pts` through a
  second variable, which moves the frame in the real build.
- `Anim::DrawKind1Lit`: the tables' pointers from `sp` and the depth sum's
  forms (108-115), and 112 assignments of its lens product and quotients,
  are all worse or the same.
- After #750: chunk_64's `Backdrop::DrawFace` isn't a sibling of the top
  block (it clips, it doesn't set up a table), and chunk_03's and
  chunk_07's shapes of the lens product and its quotients were tried in
  `Anim::DrawKind1` (25 to 66 aligned, none better).

## Group 4ai: one size, the lens product local

`Anim::DrawKind1` 25 to 17 aligned, `Anim::DrawKind1Lit` 103 to 98, both still
parked. The method: the regprio dumps (`tools/regprio.py --local
--keep`) and the lreg's insn order, then sweeps on what they showed.

- **`size` is the face loop's packet size too** (25 to 21 with the
  lens product in `k`, 17 with the next). In two variables the model's
  size (3 refs over 37 insns) came 50th in global alloc and took `$t3`;
  the original has it in `$t0` and the parameter `m` (4444) in `$t1`
  around it, so `size` was allocated before `m`: the loop's `0x20` /
  `0x28` (`$t0` there too) in the same variable gives it the loop's
  weight. It moved `m` to `$t1` and every global that had been one off.
  On the #750 base alone it's worse (121): the lens product in `sh` was
  global and in `$t0`, over `size`'s life.
- **The lens product in a block-local `ln`** (21 to 17). `sh` (the
  model's shift and the lens product) is set twice, so global, and took
  `$t0`; as `k` it took `$a2`. In `ln`, local alloc ties the load, the
  shift and the second quotient (`ln = ln / (w * 4)`, or a fresh `q2`)
  into one quantity that outranks `w * 3` and its quotient, so it takes
  `$v1` and they take `$a0`, as the original's. 3240 orders of the
  block's ten statements with `d`/`q1` and `ln`/`q2`/`w` (compiled one
  at a time): 96 at 17, none better. With `s =
  &sub` before the `ctc2`s `bias -= 12` lands after them, and the other
  way round; with both before, the registers move (24 or more). The
  `do { } while (0)` around `s = &sub` is no longer needed.
- **The `0x100` store** (still left). sched1's ready lists
  (`-fsched-verbose=4`) show `gPacketNext`'s load at the top priority
  (`7f000001`: it sets a register used later, set once), so it's placed
  just above its uses, below both packet stores (priority 1), and sched2
  then keeps the order (after reload the store through `$s1` may alias
  the global). Neither the stores' place nor a struct or array alias of
  the global moves it alone: the stores are through `s = &sub`, a stack
  base, which can't alias a global. Loaded into `e` (set again for the
  ordering table's entry) it's no longer "birthing", ties at priority 1
  and stays in source order, the block then the original's, but `e`'s
  two lives make one quantity across the call that can't take `$a0`
  (`$a3` and a copy, 27). A struct alias plus an `asm` copy of `s` (base
  unknown) gives the order too (one extra copy, 19 before fixing the
  global's later load); not kept.
- Left: the scratchpad's base (`spad`, local, the lowest priority) in
  `$t0` for `$a1`, `a->m_00` in `$a2` for `$a0`, the model's shift in
  `$a1` for `$a2`, `pts` and `last - 1` swapped (`$t8`/`$t5`, reload
  registers), the stores in that block in another order; `s`/`bias`; and
  the `0x100` store.
- `Anim::DrawKind1Lit`: `size` the loop's packet size as well (103 to 98);
  the lens product's forms in `d` (108, 109) were worse.
- A 35-minute permuter run at `-j1` on the result (score 2345 to 1375)
  only moved the `0x3F0` store into the scale's `do { } while (0)`,
  33 aligned in the real build.
- chunk_62's `Anim::DrawKind0` has no packet-size variable (its loop steps
  `p` by constants), so neither change ports; not retried.

## Group 4aj: the packet table's load and the scratchpad's base

`Anim::DrawKind1` 17 to 14 aligned, `Anim::DrawKind1Lit` 98 to 95, both still
parked (chunk_62's `Anim::DrawKind0` 256 to 251 with the same C).

- **`gPacketNext` loaded into the division's constant `c`** (16 to 14 with
  the next): `c = 0x100000; k = c / (r * 2); ... c = (int)gPacketNext;
  s->m_00 = (u_long *)c; ... ClearOTagR((u_long *)c, 0x200);`. Set twice,
  so sched1 no longer gives the load `birthing_insn_p`'s top priority and
  it stays above the `0x100`/`0x80` stores, as the original's. Its lives
  are in different blocks (the `k < k2` branch between), so it's a global
  pseudo that isn't live across the call, and it keeps `$a0` in both
  (`e`, set after the call, was one local quantity across it: 27). Other
  variables for the load (`k2`, `r`, `w`, `d`, `ln`, `otz`, `z0`, `p`)
  were all worse (18 to 129).
- **`sh` first, the scratchpad's base after `ng`** (17 to 15 alone): 1680
  orders of `spad`, `ng`/`last`, `i`, `sh`, the two scratchpad stores,
  `pts` and the scale's `do { } while (0)`; six at 15, all with `sh`
  loaded before `ng` and the base set after it. The base then takes the
  original's `$a1` and `sh` `$a2`.
- **`s`/`bias`**: 180 placements of `s = &sub` (plain or in a `do { }
  while (0)`) and `bias -= 12` over the block: with both between the
  divisions the lens product's live length grows by one, it drops below
  the `w * 3` temporary (14000 to 15000) and the quotients rotate (31).
  With `s` there and `bias` after the `ctc2`s, `s` is right and `bias`
  one place late (14, same count). The lens product's statements in `do
  { } while (0)`s give `s`/`bias` the original's order and `bias` its
  `$a3`, but the quotients rotate (26-29). `bias` in one assignment, or
  negated, worse (16-49).
- Left: `a->m_00` in `$v0` for `$a0`, `pts`/`last - 1` in each other's
  reload registers, the top block's order around them, and `bias`.
- A 35-minute permuter run at `-j1` from 14 (score 1390 to 950) only
  copied `a->m_00` through `z0`, 14 in the real build.
- `Anim::DrawKind1Lit` takes `Anim::DrawKind1`'s lens product, quotients and
  packet table (`c`) as they are (98 to 95): the two originals are the
  same there (#761's twin diff), and its build now has `Anim::DrawKind1`'s
  `s`/`bias` difference. `Anim::DrawKind0` the same (256 to 251).

## Group 4ak: pts and last - 1 in the original's reload registers

`Anim::DrawKind1` 14 to 13 aligned, still parked; `Anim::DrawKind1Lit` (95) and
`Anim::DrawKind0` (251) unchanged (their top blocks are their own).

- **`pts`/`last - 1`**: both are spilled, and reload hands out its spill
  registers (`$t5`, `$t8`, `$t9`) in rotation, insn by insn (the `.greg`
  dump: `chans` `$t8`, `ng` `$t9`, `last` `$t5`, `pts` `$t8`). The
  original's `pts` `$t5`, `last` `$t8` is `pts` reloaded first: `pts =
  model->m_14;` after the `do { last = ng; } while (0);` barrier, above
  `last -= 1;`, gives that (15 alone, the block's order then off).
- **The block's order**: 240 orders of `sh`, `ng`, the `last` barrier,
  `pts`, `last -= 1`, `spad`, `i`, the two stores and the scale's barrier
  (one per partition between the two barriers), then 306 more inside the
  six best partitions: 12 at 13, kept `ng; pts; spad; store 0x3F0; do {
  last = ng; } while (0); sh; last -= 1; i; do { sc } while (0); store
  0x3F4`.
- **`a->m_00`** still in `$v1` (`$a0`): the original's `v0`/`v1` are
  live across it (`a->m_28 | 0x24000000`), so its `i` add is after the
  `or` in sched1's order; moving `i` below the store, the scale or `bias`
  was worse (15 to 24).
- **`s`/`bias`**: the quotients rotate whenever `s`'s insn is in the
  lens product's life (in sched1's order sched1 puts it after the second
  division, before the `ctc2`s, wherever it's written between `MULSHIFT`
  and the `ctc2`s: 30); written above `MULSHIFT` it changes the block's
  local alloc (30). A separate variable for the second quotient, `w * 3`
  through `d`, `w << 2`, the lens product loaded twice: no better (27 to
  146).
- A 35-minute permuter run at `-j1` from 13 (score 1500 to 865) found `k2
  = sh;` after `last -= 1;` and `sc = 0x1000 << k2;` (10 aligned: the
  scratchpad's base takes `$a1`); a copy, not kept. `sh` as `short`,
  `u_short`, `s8` or `u8`, or loaded where the copy is, stays at 13.

## Group 4al: the shift's variable reused for the clamped quotient

`Anim::DrawKind1` 13 to 10 aligned, still parked; `Anim::DrawKind1Lit` (95)
unchanged, chunk_62's `Anim::DrawKind0` worse with it (251 to 255, not
ported).

- **`sh` is also the clamped quotient** (`k2` before): `sh =
  model->m_1C; ... sc = 0x1000 << sh; ... sh = 0x7FFF000 / (sz + r); if
  (k < sh) { sh = k; } k = sh;`. Set in two blocks, `sh` is a global
  pseudo instead of one of the top block's locals, and the scratchpad's
  base (`spad`, local) then takes the original's `$a1`. It is #765's
  permuter find (`k2 = sh;` and `sc = 0x1000 << k2;`, the same 10) with
  the copy's reason: the original's one variable for both. `k2` loaded
  straight from `model->m_1C` where `sh` was gives the same 10.
- Left: `sh` in `$v0` for `$a2` and `a->m_00` in `$v1` for `$a0` (in the
  original both are loaded before the `0x3F0` store's `a->m_28 |
  0x24000000`, so `$v0`/`$v1` are taken over their lives, and the store
  is after `sc`'s `sllv`), and `s`/`bias`.
- Tried, no better: 3000 random orders of the top block (`ng`, `pts`,
  `spad`, the two stores, `last` as `ng - 1`, `ng; -= 1` or the barrier
  and `-= 1`, `sh`, `i`, `sc` plain or in its barrier; `tools/sweep.py
  edits`), and the greedy sweep (swap/dowhile/split). `sc` without its
  barrier or `last = ng - 1` lose the scale copy and the reload rotation
  (26 to 51).
- Permuter runs at `-j4`, randomizing the top block only
  (`PERM_RANDOMIZE` from `model = a->m_04;` to `col = ...`, statement
  reordering and temporaries weighted up): from 13, 90 minutes (82000
  iterations), best the same `k2` copy; from 10, 45 minutes (24000
  iterations), best a dead `a->m_27 += 0;` store (invalid).

## Group X1: today's techniques, swept over the parked functions

A script applied each of the day's transformations (a macro's or a sweep's `do { } while (0)` as a plain block or dropped, struct-order stores, chained assignments split or joined, a global read as a one-element table or through a one-field struct alias, each local's type) one at a time to every parked function, then greedily combined the ones that helped. Here:

`Anim::DrawKind1Lit`: 95 to 87 aligned with the `do` around the model's shift dropped.

`Anim::DrawKind1Lit`, then 87 to 86 aligned (850 built for 849, 195 off by position from 764) with the model's local dropped and each use written `a->m_model->...`.

## Group D11b (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, the top block's order). Dropping the `do`
around `last = ng;`, the one around `sc = 0x1000 << sh;` or both: 26, 41
and 51 aligned; the first scratchpad store after `i = a->m_count + last;`
or after `sc`'s `do`: 30 and 25. `const` on either parameter: 10 (or
not compiling for `m`, which is reassigned).

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `Anim::DrawKind1` (77 GTE moves, `sub`s at 0x8008F4A4 and 0x8008F5C4) and
  `Anim::DrawKind1Lit` (106 GTE moves, `sub`s at 0x8008FF80 and 0x800900A0):
  GTE moves and `MULSHIFT`, as group 5q found. The frame is GCC's: `$ra`
  in the top slot, then `$fp` and `$s7` down to `$s0`, stored in that
  order except for the registers the scheduler moves up to before their
  first write.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D21: register pins, one at a time

`Anim::DrawKind1Lit` 86 to 59 aligned (195 to 170 off), still parked.

- **`m` pinned to `$s4`** (`void Anim::DrawKind1Lit(Anim *a, MATRIX *m0) {
  register MATRIX *m asm("$20") = m0;`): the face loop's 0x07000000 then
  takes `$s5`, the two swapped everywhere they're used (86 to 60). The
  camera's matrix for a null `m` is then built in `$s4` itself (`lui $s4`,
  where the original loads `gCamera` through `$v0`); a block-local camera
  pointer, pinned to `$v0` or not, or a `do { } while (0)` around the
  assignment doesn't change that.
- **The depth sum's `z` pinned to `$a3`**, the face's flags read before
  the `mfc2`, and the two table adds as statements of their own (`z +=
  tab[...]; z += tab5[...];`): 59. Without the pin the same order is 75.
  Left there: the original's last two adds go to new registers (`$v1`,
  `$v0`) where this stays in `$a3`, and the bias is computed before the
  table loads (pinning `fl` or the bias to `$a0`, the original's, breaks the
  schedule, 851 built; the bias computed into `fl` itself, 59-61).
- Tried for the stores at the top: without the `do` around the `0x3E8`
  store the function is 849 instructions, the original's count, but every
  global's load floats above the colour stores (81 aligned); a `do` around
  the first one to four colour stores, with `gEnvMapUVTx` read into a local
  inside or before it, 77-105.

## Group D24

`Anim::DrawKind1` (10 aligned, unchanged). With the newer pins:

- `model->m_shift` read into a block-local pinned to `$a2` and copied
  to `sh`: no change. The copy is folded into `sh`'s global pseudo,
  which still takes `$v0`. Through `OPAQUE`: 11. `a->m_count` pinned
  to `$a0` for `i`'s sum: 24, 644 built.
- The `0x3F0` store moved after `sc`'s `do`, with or without a
  `DELAY_SLOT_BARRIER()` before it, or its value computed in place into
  `col` and stored there: 25 and 45. A barrier just before or after the
  store in place: 17 and 23.

## Group D24c (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, unchanged). The `do { } while (0)`s split
the top block into sched regions (`-dS`): the first ends with the `0x3F0`
store, so the colour's `or` and store come before `sh` and `a->m_count`
are loaded, and those then take the free `$v0`/`$v1` (the original loads
them while the colour and `0x24000000` are live, into `$a2`/`$a0`).
Reordered in source (the store after `sc`, `sh`/`i` before the store,
`last -= 1` and `i` first): 25-31. `sh` declared as a `$a2` register
variable for the whole function, alone or with the count read into a
local pinned to `$a0` (with or without `OPAQUE`): 34-45; the count's pin
alone 24, the shift through a pinned `OPAQUE` copy 24.

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`Anim::DrawKind1`: still 10 aligned without the `do` around the second `fl >>= 7; Tab63(...)`. The other two are still needed.

## Group D29b (tries, nothing kept)

`Anim::DrawKind1Lit` (59 aligned, 850 built of 849, unchanged). The
original stores the top's scratchpad words in the source's order
(`0x3F0`-`0x3FC`, `0x3EE`, `0x3E8`, `0x3DC`, `0x3E0`, `0x3EA`, `0x3E4`,
`0x3EC`) and only then the `mtc2` of -1; it loads `gEnvMapUVTx` before
the first colour store, `gEnvMapTexture` just before the `0x3FC` store and
the other globals after it. Tried: the `0x3EC` store moved before
`GTE_MTC2(-1, 6)` (66 aligned, 24 runs); `gEnvMapUVTx` read into a local
(before the colour stores, or right after the translation's `ctc2`s)
with the `do` around its store kept: 849 built, the original's count,
59 aligned (23 runs with the `0x3EC` move); our build then loads
`gEnvMapTexture` early instead and `gEnvMapUVTx` after the `0x3FC` store.
`gEnvMapTexture` in a local for both of its reads: no change. Without the
`do` (81-82, 849 built) every global's load floats above the colour
stores.

## Group D30 (not changed)

`Anim::DrawKind1` (10 aligned). Group D28c's call-crossing rule has
nothing to act on in the top block: no call comes before it (the first
`jal`, `ClearOTagR`, is after it). Its order is set by the two
`do { } while (0)`s' loop notes, which split the block into regions
(group D24c).

## Group D39

`Anim::DrawKind1Lit` 59 to 57 aligned, 849 built (the original's count),
still parked.

- `gEnvMapUVTx` read into a local before the colour stores (`u16 ccc =
  gEnvMapUVTx;`, its store kept in the `do`): 849 built. The depth's
  bias as one statement (`b = ((int)((fl << 19) & 0xC0000000)) >> 27;`)
  and the last terms in the link's index (`ot + ((z + b - sub.m_10) &
  0x1FF)`): 57.
- The top block, read from the sched dumps: the original's stores are
  in source order and each global's load floats up to just after the
  last use of the register it got (`gEnvMapUVTx` in `$a2`, unused before,
  goes to the top; `gEnvMapTexture` into `$a1` after the mask's last `and`;
  the others into `$v1`/`$a0` after the `0x3FC` store). So the
  difference there is local alloc's registers in sched1's order, not the
  order itself. Without the `do` our sched1 keeps the stores in order
  except `0x3EE`'s, whose chain (two loads and the add) is the longest,
  so it goes last; the original's is first. Tried: the stores
  `volatile` (the addresses are then forced into registers: 860 built,
  96), a `do` around each one of the other stores in turn (59-97), the
  `0x3EC` store before `GTE_MTC2(-1, 6)` (66-84).
- The depth sum: the original adds the two table values into `z`
  (`$a3`) and the bias and `m_10` into new registers; with `z` pinned
  the whole sum stays in `$a3`. `KEEP_LIVE(z)` after the index gives the
  new registers but moves the table loads (67); the sum unpinned, 64-67.

## Group D40 (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, unchanged). The original loads
`a->m_count` and `model->m_shift` at the top block's start, into `$a0`
and `$a2`, so they were read into block-locals pinned there (pinned
loads aren't raised and float up), with `sh` and `i` set from them: the
copy into `sh` stays (644 built). Over every combination of the pins
(either or both), the two `do { } while (0)`s kept or dropped, the
`0x3F0` store first or after `sc`, and `last` as `ng` then `-= 1` or
`ng - 1`: 15-28 aligned, the shift's pin alone with both `do`s best.

## Group D45

`Anim::DrawKind1Lit` 57 to 44 aligned, 849 built, still parked. The top
block, read again: the stores' values that come through `gEnvMapTexture`
(`m_06` and `m_02`) are loads that may alias the scratchpad stores, so
each one stays after the stores before it in the source; the plain
globals' loads float freely. The original's `lhu $a3, 0x2($a1)` right
after the `0x3EE` store says `m_02` was read there.
- `u16 e2 = gEnvMapTexture->m_02;` right after the `0x3EE` store, stored
  (`*(short *)0x1F8003EC = e2;`) before `GTE_MTC2(-1, 6)`, and the `do`
  around the `0x3E8` store dropped: 49. The `gEnvMapUVTx` local is no
  longer needed (44 with or without it, dropped).
- The four global stores in every order (23 tried): `0x3EA` first
  (`0x3EA`, `0x3DC`, `0x3E0`, `0x3E4`) comes out in the original's order
  (`0x3DC`, `0x3E0`, `0x3EA`, `0x3E4`): 44, every instruction of the top
  block in the original's place.
- Left there: `e2` takes `$t0` where the original's is `$a3`. Local alloc
  gives the depth bias (`reg 101`, born just after `e2` dies) `$a3`
  first, and `e2`'s widened range (`tools/localalloc_trace.py`: life
  [66,86), tried [63,89)) overlaps the bias's [87,177). The original's
  bias load is later (after the shift's). The bias moved after `sc`, after
  `nrms`, or folded into one statement with the `- 12`: 44, its load
  stays in place; `e2` pinned to `$a3`: 48. And the camera's matrix still
  built in `$s4`.

## Group D48

`Anim::DrawKind1` (10 aligned, 643 built, unchanged in count), still
parked. The registers of the top block are now the original's: the
shift is read into `k` (`k = model->m_shift; ... sc = 0x1000 << k;`,
`k` later the clamped quotient's copy, in `$a2` there in both) and the
count into `c` (`c = a->m_count; i = c + last;`, `c` later the
division's constant and the packet table, in `$a0`). Group D40's pins
gave the same registers but left a copy into `sh` (644 built); with the
variables reused there is no copy, as in the original, which keeps one
variable per register here. What is left is only the block's order: the
original loads the count, the shift, the colour and the points before
the `0x3F0` store and puts the store after `sc`'s `sllv`, where the two
`do { } while (0)`s cut the block so that the store comes first. Tried
with the new registers (`tools/try_func.py --aligned`): 750 random
orders of the block's eleven statements (and of `bias`, `size` and the
lens with them), each of the four `do`s on or off: none under 10 (17 at
best); without any `do` the scale's copy stays but every load floats
above the stores (52-62, 644-645 built); the `0x3F0` store in each
place with the `do`s kept: 13-31.

## Group D47

`Anim::DrawKind1Lit` 44 to 34 aligned, 849 built, still parked.
- **The camera through a pseudo pinned to `$v0`** (`register Camera *cam
  asm("$2") = gCamera; m = &cam->m_40;`, a workaround): with `m` pinned
  to `$s4`, GCC loads `gCamera` into `$s4` itself; the original loads it
  into `$v0` and adds 0x40 into `$s4` (44 to 41). A block-local without
  the pin, a cast to `u8 *` or `m0` tested in the `if`: 44.
- **The negated bias in a variable of its own, set once, declared after
  `sc`'s statement** (`int nb = -a->m_depthBias;`, then `bias = nb -
  12;` where `bias -= 12;` was): 41 to 34. `bias` set twice (`= -x`,
  then `-= 12`) isn't a birthing insn for sched1, so its `negu` sank to
  the top of the block, right after the `mtc2`, and its life began two
  insns after `e2`'s ended: local alloc gave it `$a3` first and `e2`'s
  widened range then overlapped it (`$t0`). Set once, sched1 raises it to
  just above its last use in the block, `e2` and the bias both take
  `$a3`, and the whole top block is the original's, the bias's `lh` and
  `negu` in place. Declared at the `bias` statement's place, after
  `chans`, or anywhere before `sc`: 41 (the load then still goes first);
  after `nrms` or later: 34 too but one instruction more (850).
- **Both quads' tags stored after the fourth point's `lwc2`**
  (`GTE_LWC2(16, 4, vd); p[0] = 0x09000000; q2[0] = 0x09000000;`): one
  `lui` for both, as the original's, and 849 built again (the `lwc2` is
  a barrier, so a store above it keeps a constant of its own).
- `s = &sub;` before `bias = nb - 12;` (the original's `addiu $s1` is
  there): 45, worse.

Left (34): `s`'s address after the `ctc2`s, the scratchpad pointer's
`- 8` folded the other way (`addu`/`addiu`, the original's `%lo` of
`D_1F7FFFF8`), the face loop's `0x07000000` hoisted one place off, the
triangle's `q` in `$a3` (the depth's pin; the original's `$a0`), and
the depth sum, still in `$a3` where the original moves to `$v1`/`$v0`.

## Group D51 (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, unchanged). Group D47's set-once/set-twice
switch, scripted on every top-block variable together with the block's
order (`tools/try_func.py --aligned`): `last` as `ng; -= 1` or `ng - 1`,
`i` as `c + last`, `last + c` or `c; += last`, `sc` as `0x1000 << k` or
`0x1000; <<= k`, the bias negated in place (`bias -= 12` later) or in a
set-once `int nb` (`bias = nb - 12`). 1,500 orders near the source's
(one to three statements moved, the two `do`s kept or dropped, others
added at random) and 1,000 random orders: nothing under 10 (the `nb`
form ties the base at 10; everything else 11 and over, the random orders
27 and over).

`Anim::DrawKind1Lit` (34 aligned, unchanged). `s = &sub;` (the original's
`addiu $s1` comes before the bias's `addiu -0xC`, ours after the
`ctc2`s) moved before each of the twenty statements from `order`'s read
to `GTE_SET_RT_V(m)`: 45-62 aligned (848 built when it goes before
`sc`), never under 34. The other blockers of group D47 are unchanged.

## Group D60

`Anim::DrawKind1Lit` 34 to 32 aligned (53 to 44 off by position), still
parked.

- **The point loop's scratchpad pointer.** The original has `addu $a1,
  $a0, $t8` (the offset first) and the `- 8` (`addiu $a1, $a1`, splat's
  `%lo(D_1F7FFFF8)`) after the two `lwc2`s. `(u8 *)(c->m_part->m_1E +
  (int)spad)` gives the operand order (as `int`s neither operand is a
  pointer, so expand keeps the source's order), and `q -= 8;` as a
  statement of its own after the loads keeps one register and the
  original's place (34 to 33). `spad + ... - 8` with the casts in any
  form folds the other way; a literal `0x1F800000` instead of `spad` is
  hoisted out of the loop (106).
- **The triangle's tag in a local at the face loop's top** (`u_long t7
  = 0x07000000;` before `tab`, stored as `p[0] = t7; q2[0] = t7;`):
  loop.c hoists the constant before the tables, so its `lui` lands
  between `tab`'s halves as in the original (33 to 32). After `tab` or
  `tab5`, 33.
- Left: `s`'s address after the `ctc2`s, the triangle's `q` in `$a3`
  (the depth's pin; the original's `$a0`), the depth sum's order and
  registers, two spilled values swapped (`$t8`/`$t9`) at the end.

## Group D62

`Anim::DrawKind1Lit` 32 to 7 aligned (44 to 13 off by position), 849
instructions, still parked. Each step measured on the one before:

- **`s`'s address**: `s = &sub;` moved before the lens quotients (`d = ln
  / (w * 3);`) with `KEEP_LIVE_G(s);` after the two `ctc2`s (an empty
  asm using it; `match.h` is now included). Its `addiu $s1, $sp, 0x10`
  then comes before the bias's `addiu`, as the original: 32 to 31.
  `KEEP_LIVE` is the same here; `OPAQUE(s)` there or right after the
  set is far worse (83-96); the set at the top without the asm, 19 (on
  the final source).
- **The depth sum's last steps in a variable set twice**, Anim::DrawKind1's
  form (`int y = z + b; y = (y - sub.m_10) & 0x1FF; u_long *o = ot +
  y;`): the original's `$v1`/`$v0` for them, where in one expression
  they stayed in the pinned `z`'s `$a3`: 31 to 11. `y -= sub.m_10;` then
  `& 0x1FF` at the use is 31; one statement, 27.
- **The triangle's copy of `p` a block-local** (`u_long *qt = p;` in
  the triangle's arm, for its three `swc2`s, where it shared the quad's
  `q`): `$a0`, as the original, where `q` took `$a3`: 11 to 7. Pinned
  to `$a0` it is far worse (850 built); `q` itself pinned there, 231.
- Left: the order of the depth sum's first block. The original computes
  `tab5`'s index (`>> 22`) and loads it before `tab`'s (`>> 14`), and
  reloads the spilled `tab` (`lw $t9, 0x58($sp)`) early; ours computes
  `tab`'s index first. The two reads, `b` and `sub.m_10` in every
  order (24 orders, as block-local temporaries), the `tab5` read first
  or its index in a local: 7 at best.

## Group D54 (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, unchanged). The permuter for 45 minutes at
`-j8` (128,000 iterations, its own randomization) from the parked C:
base score 930, best 685. That one moves `last -= 1;` below the scale's
`do` (after `i = c + last` reads it: not equivalent), and adds two
changes that alone move nothing (`sh = r; sh = 0x7FFF000 / (sz + sh);`
set twice, `unsigned long a4`): 10 aligned either way. The 755s put the
`0x3F4` store's constant in a local first (written so in a block of its
own: 26 aligned) and split a shift (`(uv >> 15) >> 1`, noise).

## Group D64

`Anim::DrawKind1Lit` 7 aligned to a match (849 instructions).

- **The depth sum's `mfc2` out of its `do { } while (0)`.** The `do`
  (group D21's, with `z` pinned to `$a3`) put a loop note after the
  `mfc2`, and the first insn expanded after it, `tab`'s index (`sra
  $v1, $a0, 14`), became a barrier: in sched2's dump
  (`-fsched-verbose=5`) every later insn of the block depends on it
  (`ref_count` 20) and the reload of `tab` (`lw $t9, 0x58($sp)`) has a
  true dependence on it, so it stayed first and the reload after the
  `b` shifts. The original computes `tab5`'s index first, then reloads
  `tab` early. Without the `do` the block is the original's and the
  function matches. With `tab5`'s index in a local before the reads (as
  group D62 tried, and with the `do` kept), it became the barrier
  instead, but took `$v1` and the rest came out in another order (12).
- **The pin on `z` dropped**: with the `do` gone, `int z;` matches too.
  The other workarounds each still earn their place (removed one at a
  time from the match, `tools/try_func.py --aligned`): `m` unpinned
  from `$s4`, 32; the camera's pseudo unpinned from `$v0`, 5;
  `KEEP_LIVE_G(s)` dropped, 14.

## Group D67 (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, 643 built, unchanged).
- **The top block's order is sched1's region order.** cc1's own output
  for the block is the same as the `-dR` dump's insn order: neither
  maspsx nor the assembler moves anything. In sched1's dump
  (`-dS`), region 1 ends with the `0x3F0` store (insn 113). The `do`
  around `last = ng;` then puts `LOOP_BEG`/`LOOP_END` notes there, and
  the shift's `lh` after them (142) depends on all twelve earlier insns
  of the block. The original has no such cut in its top block. The
  `0x3F4` statement's `lui 0x2C00` comes before `sc`'s `li 0x1000`, and
  the points' spill and the `0x1199` constant come between the `sllv`
  and the `0x3F0` store, so neither `do` was there.
- Without the `do`s the order is no longer cut, but the build grows
  (644-645): the `do` around `sc` is what keeps 643. I scripted 30
  orders of the block's eight statements (`ng`, `pts`, `last = ng -
  1`, `k`, `c`, `i`, `sc`, the `0x3F0` store), with the original's
  emitted order among them, each with either `do` on or off (120
  variants, `--aligned`). Best: the current form, 10. Every form without
  the `do` around `sc` is 644 built and 13-20 aligned, or worse.

## Group D83 (read only)

`Anim::DrawKind1` (10 aligned, unchanged). #1163's `OPAQUE` lever has
nothing to work on: our loads and stores of `gPacketNext`, `gOt` and
the rest are the original's. What is left is the top block's order
(D67) and one `addiu $s1, $sp, 0x10` placed after the GTE writes.

## Group D97 (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, 643 built, unchanged). I tried
`Anim::DrawKind0`'s top-block recipes here (chunk_62 groups D80-D97):

- **`Anim::DrawKind0`'s shift** (`sc = 0x1000; sc <<= k;`, or through a
  block-local `ks`) in place of the `do` around `sc`: 644-645 built
  (43-57 aligned), with or without the `do` around `last = ng`. `k` then
  takes `$a3` and `c` takes `$a1` (the original's `$a2` and `$a0`).
- **The `0x3F0` store moved after the `do`**, so that it sits in sched1's
  second region with the statements the original schedules before it.
  After `last -= 1;`, reload's rotation is the original's (`chans` `$t8`,
  `ng` `$t9`, `pts` `$t5`, `last` `$t8`). But `ng`'s load then has a
  `nop` before its spill store, and `last`'s `addiu` and `i`'s `addu`
  stay below the store: 644 built, 13 aligned. After `i = c + last;`:
  16 aligned. Just before the `0x3F4` store: 37 aligned (644 built each).
- **`chans` held at the top of the block.** `KEEP_LIVE(chans)` right after
  its load, with the `do` around `last = ng` dropped, is a barrier: sched1
  keeps `chans` first, as the original does (643 built). But `last` then
  takes `$t5` and `pts` takes `$t8`, swapped (18 aligned). It stays 18 with
  `pts` loaded before `ng` and with `last = ng - 1;` in one statement. A
  `do` around the `chans` load instead: 644 built (30-32 aligned).

The lead is still D67's: the original's top block has no region cut. Its
reload rotation must come from sched1's own order of the `chans`, `ng`,
`last` and `pts` sets.

## Group D99 (tries, nothing kept)

`Anim::DrawKind1` (10 aligned, 643 built, unchanged). I read sched1's
ready lists (`-dS -fsched-verbose=5`) for the forms without the `do`s.

- **Births sink to the barrier.** sched1 gives a birth, an insn that
  sets a pseudo set only once (`REG_N_SETS == 1`) and live after it,
  the top priority (`7f000001`) as soon as it is ready. `chans`, `ng`,
  `pts`, `last`, the `0x1000` and `sc` are births. `order`, `g`, `c`,
  `k` and `i` are set more than once, so they keep their path
  priorities. With no `do`, `chans` and `pts` have no use before the
  `MULSHIFT` asm (volatile, so a barrier): they are scheduled first
  after it, so they land at the bottom, and `ng` sinks to just above
  `last`. The sets then come out as `ng`, `last`, `chans`, `pts`, and
  reload rotates `$t8`, `$t9`, `$t5`, `$t8` over them, not the
  original's `chans`, `ng`, `pts`, `last`.
- **What would give the original's order.** If `i`, the only user of
  `last`, were a birth too, the backward pass would schedule `i`, then
  `last`, then `pts`, `ng` and `chans`. That is the original's order,
  top-down. But `i` is the loop counter (`--i`). A counter set once
  (`n = c + last;`, then `i = n;` in the `if`) is not tied to `i`. It
  gets a stack slot instead: 644-646 built, 97-142 aligned.
- **The `do` around `sc` sets the arguments' registers.** Without it,
  `k` (global) loses the `do`'s doubled references. It drops below `c`
  in global alloc: `k` `$a3`, `c` `$a1`, `spad` `$a0`, `sc` `$v1`
  (644 built). With `k` pinned to `$a2` and `c` to `$a0`, the build is
  643 again with only the `do` around `last` kept (32 aligned). With
  both `do`s gone it is 644: the `0x3F0` store moves up above `k`'s load,
  and the size's
  load has a `nop` before the `mult` (no `negu` to fill it), 43 aligned.
- **`MULSHIFT` as a plain (not volatile) asm** for the size: 57 aligned
  with both `do`s, 91-101 without one or both.
- **The `0x3F0` store moved next to the `0x3F4` one**: with the `do`
  around `sc` kept, 42; with no `do`, 62 (645 built). With
  `KEEP_LIVE(chans)` as well: 40 and 53.

- **The plain forms (#1199's lead).** The two stores through constant
  addresses (`*(int *)0x1F8003F0`): 13 aligned (644 built), 56 with no
  `do`. Through `volatile int *`: 10 with the `do`s (the same code), 63
  without. `k` and `c` dropped (`i = a->m_count + last;`, `sc = 0x1000
  << model->m_shift;`), with no `do`: 38 (644 built); with the constant
  or volatile stores as well, 38-41.

Left: a shape where `last`'s only user in the block is a birth, or
where `chans` and `pts` have a use above the barrier, with no extra
instruction.

## Group D101

`Anim::DrawKind1` 10 aligned to a match (643 instructions).

- **Plain-pointer loads.** `chans`, `pts` and the shift are read as
  `*(AnimChannel **)((u8 *)a + 8)`, `*(SVECTOR **)((u8 *)model + 0x14)`
  and `*(short *)((u8 *)model + 0x1C)`. As fields (`MEM_IN_STRUCT_P`)
  egcs's `anti_dependence` lets them pass the scalar stores at the
  scratchpad's fixed `0x3F0`/`0x3F4`, so sched1 sank `chans` and `pts`
  (D99's births) to the barrier. As plain loads they may alias the
  stores, so sched1 keeps them above, and the spill stores, so sched2
  keeps each after the spills before it. With both `do`s gone, reload's
  rotation is the original's.
- **The count and the shift in variables of their own** (`cc`, `ks`, each
  set once; `k` stays the quotient's copy and `c` the division's
  constant). `cc`'s load is a birth, sunk to just above `i = cc + last;`,
  after `ng`'s load and spill (the original's `lb` after `sw $t9`).
  `c` stays pinned to `$a0`: unpinned it takes `$a1` (644 built).
- **`s`'s address** as in `Anim::DrawKind1Lit` (group D62): `s = &sub;`
  before the quotients with `KEEP_LIVE_G(s);` after the `ctc2`s, and the
  bias as `nb = -a->m_depthBias; ... bias = nb - 12;` (the negation set
  once): `s`'s `addiu` is then before the bias's.
- Removed one at a time from the match: `chans` as a field, 644 built
  (17 aligned); `pts` as a field, 644 (11); the shift as a field, 3;
  `c` unpinned, 644 (9); the count back in `c`, 4; the shift back in
  `k`, 2; no `KEEP_LIVE_G(s)`, 21; `bias -= 12` on the bias itself, 33.
  `ng` read as a field or through a pointer, `last = ng - 1;` in one
  statement or two, and `sc`/`ks` pinned or not all match.
- Found by sweeping the block's statement orders (12,600 orders under
  the data dependences, 2,000 sampled per form): with the forms above, 13
  orders of the 1,500 measured matched up to `s`.
