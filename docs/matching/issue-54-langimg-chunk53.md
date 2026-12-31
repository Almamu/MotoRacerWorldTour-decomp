# The game's chunk_53: drawing models through the GTE (#54)

Code that draws a model (`Obj53`: its description at 4, its codes at 0x10)
with a matrix, called from chunk_02b's `model->Draw(m)`; most of
it is GTE code that splat marks hand-written:
- a model drawn: `Model::EnvMapUVs` with the matrix's translation when the
  description's flag 4 is set, the GTE's matrices set (`Model::SetMatrix`),
  the stack moved to the scratchpad (`SetSp(0x1F8003F0)`), then
  `Model::DrawCells` (flag 2) or `Model::DrawFaces`, and the stack put back
  (`Model::Draw`);
- the GTE's rotation and translation from the camera's view times the
  matrix (into the scratchpad at 0x1F8003E0), the translation scaled by the
  second argument through `MULSHIFT` unless it's 0x80000 (`Model::SetMatrix`,
  parked);
- the same with the Z averages' scale factors set from the camera's lens
  and the scale for `Model::DrawFT4`, then put back (`ModelMesh::DrawFT4Faces`);
- an ordering table of `16 << n` entries (n from the model data's count)
  taken from the packet buffer `gPacketNext`, cleared and linked into the
  frame's table, then the model's codes run through the table of
  functions `gModelDrawByKindCell` (a kind in the low 6 bits, a count above), at most
  25 of them (`Model::DrawCells`, parked).

One file, `src/langimg/chunk_53.cpp`, 0x8007B3C0-0x8007D130.

14 functions: 12 match, 2 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, `-fmove-all-movables` (second wave), divisions without checks, small
globals `gModelPalette`, `gModelColour` and `gModelInScratch`.

## Notes

- **A vector copied field by field.** `Model::Draw` copies the matrix's
  translation to a local with three loads into `$v0`-`$a0` (`v.x =
  e->t[0]; ...`); as a struct copy GCC used `$t0`-`$t2`.
- **Reading the Z scale factors in one statement** (`GTE_GET_ZSF`, new in
  `include/gte.h`). `ModelMesh::DrawFT4Faces` saves ZSF3 and ZSF4 in `$s2` and `$s3`
  around its call: with two `GTE_CFC2`s, or one `asm` listing its outputs
  in order, GCC swapped the two saved registers. Listing ZSF4's output
  first (the macro does) gave the original's.
- **Parked.**
  - `Model::SetMatrix`: the original drops the scratchpad matrix's address
    (`$s2`) after the third `MULSHIFT` and sets the rotation through two
    fresh copies of it (`$t2`, `$t1`); GCC keeps it in `$s2`, and the
    camera and the matrix are in swapped saved registers (68 off). The
    view's translation subtracted through pointers to both translations
    (the original's `$s0`/`$s1` + 0x14 and 0x74) and the rotation set
    through the matrix's variable got it from 97.
  - `Model::DrawCells`: the ordering table's count and pointer in swapped
    saved registers, the function table's address built in another
    register (76 off, most of it shifted by one instruction). The frame's
    table entry is read as `e[-6]` from `gOt + (len + base)`, as
    the original's load offset.
- **Still asm.** `Model::DrawG4Semi`, `Model::DrawGT3`, `Model::DrawGT4`,
  `Model::DrawFT3`, `Model::DrawFT4`, `Model::DrawFaces`, `Model::DrawF4Semi`,
  `Model::DrawFT4Cell`, `Model::DrawFT3Cell` and `Model::DrawGT3Cell` (127 to 178
  instructions each) are GTE code (`mtc2`/`ctc2`/`cop2`) marked
  hand-written; not tried (they are C: see "Group 4" below).

## The functions

| Function | State | Notes |
|---|---|---|
| `Model::DrawG4Semi` | matches | shaded quads behind a draw mode (third wave: the mask in two asms) |
| `Model::DrawGT3` | matches | shaded textured triangles (second wave) |
| `Model::DrawGT4` | matches | shaded textured quads (third wave: the mask in two asms) |
| `Model::DrawFT3` | matches | flat textured triangles (second wave) |
| `Model::DrawFT4` | matches | flat textured quads (third wave: the mask in two asms) |
| `Model::DrawFaces` | matches | the model's codes run from the scratchpad (second wave) |
| `Model::SetMatrix` | matches | the GTE's matrices |
| `Model::Draw` | matches | a model drawn |
| `ModelMesh::DrawFT4Faces` | matches | the same with the Z scale factors |
| `Model::DrawF4Semi` | matches | flat quads behind a draw mode (third wave: the mask in two asms) |
| `Model::DrawCells` | matches | the model's codes run (the first cull call through an inline, two register variables) |
| `Model::DrawFT4Cell` | matches | flat textured quads by visible cell, mipmapped UVs (third wave) |
| `Model::DrawFT3Cell` | matches | flat textured triangles by visible cell, mipmapped UVs (third wave) |
| `Model::DrawGT3Cell` | matches | shaded textured triangles by visible cell, mipmapped UVs (third wave) |

## Group 4: the drawing loops are C

The "hand-written" loops of chunk_53 and chunk_54 (`Model::DrawG4Semi` to
`Model::EnvMapUVs`, 24 of them) are GCC's code around GTE `asm`s: a
gp-relative `gModelPalette`, GCC's frame, its loop strength reduction
(the packet pointer and two pointers into it, all stepped together) and
its delay-slot filling. What they share, from `Model::DrawFT3` (flat
textured triangles):

- the space check (`gPacketNext - gPacketStart + 4` into a local, plus `n`
  times the packet's words, against `gPacketSize`), the face list read
  one face ahead (`f = g; g = f + 1;` between the vertex loads and
  `rtpt`), the three vertex pointers computed from the next face's
  indices while the GTE works;
- the GTE operations without `GTE_RTPT`'s two `nop`s (the original puts
  its own instructions there): local `GTE_RTPT_N`, `GTE_AVSZ3_N`, and
  `GTE_LDV3` / `GTE_STSXY3` for the six `lwc2`s and three `swc2`s;
- the flag test against `0x7FC7E000` held in a local, the backface test
  skipped by flag bit 30 (`!((k >> 30) & 1)`, the original's `srl`,
  `xori`, `andi`), the depth's bias as `(int)((k << 19) & 0xC0000000) >>
  25` (the mask hoisted into a saved register as the original's) and
  the depth clamped to the table's length minus 5;
- the `swc2`s through a copy of the packet pointer: `q = p;` after the
  `nclip`, `GTE_STSXY3(q, ...)`. Written with `p` there's no copy (and
  one saved register fewer); `q = p` at the top of the loop is reduced by
  the loop pass into a register of its own;
- the texture words loaded into a block's locals before their three
  stores, which needs `$a1` and moves the vertex array out of it, as the
  original's copy to `$t8`.

`Model::DrawFT3` is parked 28 off, all registers: the vertex array and the
three vertex pointers rotate (`$t6`, `$t8`, `$t7`, `$t5` for `$t8`,
`$t7`, `$t5`, `$t4`), and the table's length, its limit and the table
take `$s1`, `$s2`, `$s0` for `$s0`, `$s1`, `$s2`. Declaration orders,
`len - 6` as `lim - 1` and three permuter runs (15 minutes in all) found
nothing closer. `Model::DrawGT3` (shaded textured triangles) is the same
loop with three colours read through a pointer; parked at 127 off, its
count leaves `$a2` and two of the constants aren't kept in saved
registers.


## Second wave: the triangle loops match

`Model::DrawFT3` and `Model::DrawGT3` match. Three changes, in the order
they were found:

1. **`-fmove-all-movables` for the chunk.** The original computes the
   depth limit (`len - 5`) in the loop's preheader, after the `beqz` on
   the count, with the packet tag and the bias mask; written as a local
   (`lim`) GCC computes it before the branch. Written in the test (`if (z
   >= len - 5)`) and with the flag, loop.c hoists it where the original
   has it, and the mask (declared first in the block) lands before the
   face pointer's copy. That put the instructions in order (0 runs out of
   place, 23 off) and took `Model::DrawGT3` from 127 off to the same 28 as
   `Model::DrawFT3`. The chunk's matched functions (`Model::Draw`,
   `ModelMesh::DrawFT4Faces`) don't change with it; the parked `Model::SetMatrix` and
   `Model::DrawCells` stay where they were (68, 76).
2. **`ADD_PRIM53` as a statement expression** (ui.h's `ADD_PRIM_E`):
   the `do { } while (0)` counts as a loop for the register weights, and
   with it the table, its length and its limit took the saved registers in
   the wrong order (16 off after this, the permuter's first find being the
   same idea: the entry in a local).
3. **One `lwc2` per `asm`.** What was left: the vertex array and the three
   vertex pointers rotated (`$t7`, `$t8`, `$t6`, `$t5` for `$t8`, `$t7`,
   `$t5`, `$t4`) with the packet's `+0x1C` pointer. `gccdump.lreg`
   (`--cflags=-dlg`) gave the counts and live lengths, and global.c's
   priority (`floor_log2(refs) * refs / live_length`) the order: the
   original's (the last vertex pointer, the second, the `+0x1C` pointer,
   the first, the array) needs each vertex pointer to weigh more, two more
   references in the loop each. `GTE_LDV3` as six `GTE_LWC2`s (two per
   pointer) gave exactly that, and both functions matched. The macro is
   now that, in a statement expression.

The remaining loops of chunk_53 and chunk_54 should take the same three.

### The quads and the code table (second wave, batch 2)

- **`Model::DrawFaces` matches.** It's C, not GTE code: the model's
  vertices (two words each) and faces (`Face28`, seven words, which GCC
  copies through `$t5`, `$t6`, `$t3`, `$t4`) are copied to the
  scratchpad when they fit and the model isn't the one copied last, then
  the codes run through the table `gModelDrawByKind`. What it took:
  - the vertex copy reads both words into locals before storing them,
    and each copy loop counts with its own variable, set after the store
    of `gModelInScratch` (with the count set first, `$a0` was still `o`);
  - the codes' pointer read early into one local and copied to the
    loop's pointer before the loop (`c = o->m_10; ... p = c;`), the
    original's `$t2` then `$s1`;
  - **the table declared small** (`extern int gModelDrawByKind;`, indexed as
    `((DrawF53 *)&gModelDrawByKind)[n & 0x3F]`): as an array GCC splits its
    address and the high half takes `$v0`; as a small global it's one
    `la`, which the assembler expands into the same register
    (`lui $s5` / `addiu $s5, $s5`), the original's.
  `Model::DrawCells` (the same code loop) takes the same declaration for
  `gModelDrawByKindCell` and gets the table's address right; it stays parked at 76
  off for the ordering table's registers.
- **`Model::DrawFT4` and `Model::DrawGT4` are parked 2 off.** They are the
  quad loops: three vertices through `rtpt`, the fourth through `rtps`,
  a quad culled when both halves face away. Along the way:
  - the vertex pointers are named in the original's order: the
    second word's low half is the fourth vertex (the one `rtps` takes),
    the high half the third;
  - the high half's offset in `j`'s register (`j >>= 16; j <<= 3; c =
    (SVECTOR *)((u8 *)v + j);`): written `v + (j >> 16)` the shift took
    `$v1`;
  - the nclip result kept for the second test in its own variable (`s`),
    not the flags' `fl`;
  - `Model::DrawGT4`'s four colours declared at the top of the loop body,
    before `s`: they then come before it in global-alloc's order (equal
    priorities, the earlier pseudo first), which took it from 162 off to
    11;
  - `Model::DrawFT4`'s store pointer (`q`) needs its three `swc2`s as three
    `asm`s, so `GTE_STSXY3` is now three `GTE_SWC2`s too (the triangle
    loops match either way).
  What's left is the order of three instructions after the space check:
  the original sets the mask's high half, copies the face pointer, then
  sets the low half (`lui`, `addu`, `ori`); GCC keeps `lui` and `ori`
  together after the copy or before it. `-dS` shows why: both scheduling
  passes go bottom-up and break ties by original position, and the
  original's order only comes out when the first pass is stalled with
  only the `ori` ready, which `Model::DrawFT3` happens to be and these
  aren't. No order of the declarations moved it, nor did 15 minutes of
  the permuter on each. The other quad loops (`Model::DrawG4Semi`,
  `Model::DrawF4Semi`, chunk_54's `Model::DrawFT4Env`, `Model::DrawGT3Env`,
  `Model::DrawGT4Env`) have the same three instructions.

### The other two quad loops (second wave, batch 4)

`Model::DrawG4Semi` (shaded quads, `POLY_G4` behind a draw mode whose
transparency comes from the face's flags) and `Model::DrawF4Semi` (flat
quads, `POLY_F4`, the same) are written the same way as `Model::DrawFT4`
and are parked at the same 2 instructions, the mask's `lui` and `ori`.
In `Model::DrawF4Semi` the packet pointer's copy is in the space check's delay
slot, so the copy isn't the cause. What the four quads share and the
triangles don't is a second load at the top of the block (the face's
second word, `j`): in the first scheduling pass it is ready when the
`ori` would be, and wins on position, where `Model::DrawFT3`'s pass has a
cycle with only the `ori` ready. Loading `j` later, or the mask, the face
pointer and the table in any other order, changed nothing. Their two-sided
test is `if ((k >> 30) & 1) { ... } else continue;` with a signed `k`
(`sra`, `andi`, `beqz`); `if (!((k >> 30) & 1)) continue;` gives `srl`,
`xori`, `andi`.

## Third wave: the quad loops match

The four quads (`Model::DrawG4Semi`, `Model::DrawGT4`, `Model::DrawFT4`,
`Model::DrawF4Semi`) match. What was left was the mask's `lui` and `ori`
split around the face pointer's copy, which GCC's scheduler never does
here (its ties go by position). The mask is now set by two plain `asm`s,
`LUI53(mask, 0x7FC7)` and `ORI53(mask, 0xE000)` (the second ties its
input to its output), with `g = f;` written between them; nothing else
changed. Tried first and not kept: the high half in C (`mask =
0x7FC70000;`) and only the `ori` as an `asm`, 34 off, the mask moving to
`$s3`. Whether the asms are volatile doesn't matter.

D35b replaced the two asms with C: `mask = 0x7FC70000; OPAQUE(mask); g =
f; mask |= 0xE000;`. Combine puts the constant into the `OPAQUE`'s input
and reload loads it just before the asm, so the `OPAQUE` has to go before
the copy; after it, the copy comes first (2 off each). All four still
match.

### The code-table loops (third wave, batch 2)

`Model::DrawFT4Cell`, `Model::DrawFT3Cell` and `Model::DrawGT3Cell` match. They are the
model loops `Model::DrawCells` calls through `gModelDrawByKindCell` with the codes'
pointer as a fourth argument: two bytes per face, the second a cell
index into the scratchpad's table at `0x1F800008` (a face is drawn only
when its cell is set), the first added to the depth. The ordering table is
the scratchpad's (`0x1F800004`), its index `((bias + 2) << shift) +
code * 4 + level` with the shift at `0x1F800000`; the level is the
average Z over 512 clamped to 3 (taken only with flag 0x200 in the first
two), and each UV is shifted right by it and masked with `(0xF0F0 >> level)
| 0xF0F`, a smaller mipmap. Faces whose cell is hidden are skipped by a
loop before the main one, which the main loop jumps back into (`goto
again`): the skipped face's vertex pointers have to be computed again.

What it took, beyond the quads' shapes (one GTE op per `asm`, the
statement-expression `ADD_PRIM53`, `j >>= 16; j <<= 3;` for the last
vertex):
- **The face pointer a copy of the argument** (`FaceF53 *f = f0;` after
  the mask): the original copies `n` first and the face pointer later;
  with the argument itself it was copied first (`Model::DrawFT4Cell`, 18 to 12).
- **The bias in the second flags' variable, the shift read just before it**
  (`sh = *(int *)0x1F800000; m = ... >> 30;` among the UV stores) **and the
  index summed into it in one statement** (`m = ((m + 2) << sh) + c[0] * 4
  + lvl; ADD_PRIM53(ot + m, p);`). The permuter's first find was the bias
  in a variable (1510 to 820); the sum in the call's argument, or in two
  statements, put the partial sum in another register.
- **The colour word read into a variable after the flags** (`k =
  g->m_18; col = g->m_08;`): from 12 to 2.
- **The scratchpad through a pointer** (`int *spad = (int *)0x1F800000;`,
  `ot = (u32 *)spad[1]`, `sh = spad[0]`) in `Model::DrawFT3Cell` and
  `Model::DrawGT3Cell`: the original rebuilds `0x1F800000` in the loop (`lui
  $v0, 0x1F80`) though it hoists every other constant. Read as
  `*(int *)0x1F800000` in the loop, the constant is a loop movable hoisted
  last, so it has the shortest life of the hoisted constants and the
  highest priority, and takes a register another constant needed. Through
  `spad` it's one pseudo from the function's start: the longest life, the
  lowest priority, no register, rematerialised where it's used.
  `Model::DrawFT4Cell` (one more value in the loop) matched without it.
- **The face's copy declared at the top** (`Face53 *g = f;`, reassigned at
  the top of the loop) in `Model::DrawFT3Cell` and `Model::DrawGT3Cell`: as a
  loop-local, CSE took the face pointer as the name for both (its life is
  longer and the copy doesn't outlive the block), rewrote the copy's
  loads as offsets from the stepped pointer, and the loop made three
  pointers of them. A copy first mentioned before the loop is the one CSE
  keeps (cse.c's `make_regs_eqv`).
- **The first face's indices read twice** (`a = v + (f->m_00 & 0xFFFF); b
  = v + (f->m_00 >> 16);`) in `Model::DrawFT3Cell`: through a variable the word
  took `$v1` for the original's `$v0` (10 off to 0).
- **The packet's copy after the flags' test** (`if (fl & mask) continue; q
  = p;`) in `Model::DrawGT3Cell`: the delay slot gets it either way, but made
  before the test it overlaps the flags and took `$v1`, which pushed a
  colour, the packet and finally the ordering table out of registers (a
  stack slot and 140 off, to 0).

`Model::DrawGT3Cell`'s only other difference from `Model::DrawFT3Cell` is its three
colours, read through the face's pointer before the flags' test.

## Group 4, wave 4

`Model::DrawCells` went from 76 off to 34 (`tools/sweep.py dowhile`): the
drawing's colour (`c = d->m_28->m_0C;`) read inside a `do { } while (0)`
puts the first code's load before it, as the original has, which takes
away the one-instruction shift. Left: the ordering table's count and
pointer swapped between `$s0` and `$s1`, and the codes' pointer set before
the first call rather than in its delay slot. The count written into `c`
or `k` (the variables that share its register in the original) moves the
registers but doesn't swap them.

In the same wave, the count written as bytes (`m = (4 << sh) * 4`), the
table's end in a local, `&ot[...]` and the entry read before the store
(34 to 51 off) don't swap `$s0` and `$s1`: both are local to one block
(local-alloc), the count's byte size (`m * 16`) a CSE temporary.

## Group 4, wave 4g

- `Model::DrawCells` from 34 to 4 off. The original builds the table's end
  as `ot + (m * 4 - 1)`: it shifts the count to `m * 16`, adds that to
  `ot` for the buffer's new end, then takes 4 off the count's register
  and adds it to `ot` again. With `ot + m * 4 - 1` GCC kept `ot + m * 16`
  and stepped that back, which swapped the count and the pointer. The
  colour's `do { } while (0)` isn't needed any more. Left: the codes'
  pointer (`p = o->m_10`), which the original sets in the first call's
  delay slot.

## Wave 4, group 4 (tries, nothing kept)

- `Model::DrawCells` (4 off): `p = o->m_10` before the GTE read, after `d`,
  or after the first call (then `o` is kept in `$s0`: 18 off) doesn't put
  its `addiu` in the first call's delay slot; a permuter run (8400
  iterations) found nothing better.

## Wave 6, group 4j

- `Model::DrawCells` (4 off: `p = o->m_10`'s `addiu $s2` scheduled first,
  the original's in the first call's delay slot): `p` set after the call
  keeps `o` in `$s0` (18 off), before the GTE read or between the
  loads changes nothing or breaks the frame; a permuter run (5000
  iterations) found nothing.

## Group 4, wave 4l

- `Model::SetMatrix` (70 off): in the original the rotation's five words are
  compiler loads (not marked handwritten) into `$v0`/`$v1`, through two
  separately built copies of the scratchpad's address (`$t2` for words
  0, 2, 3, `$t1` for 1 and 4), each fed to a `ctc2`. Reading the words
  through `SCRATCH_MAT53` instead of `sm` builds the address once per
  load (78 off, 109 instructions); a one-asm `GTE_SET_ROT_V` on the
  scratchpad is 60 off but isn't the original's shape (its loads would be
  handwritten). The difference vector read as `e->t[0]` before the
  pointer to it (the original's `lw 0x14($s0)` then `addiu $s0, 0x14`)
  is CSE'd to the same code.

## Group 4, wave 4n

- `Model::SetMatrix` from 70 off (69 aligned) to 44 (41 aligned). Two
  `lui`/`ori` pairs for the same scratchpad address, at the join and
  between the first two loads, are reload loading a constant operand:
  each `lw` of the rotation is an asm of its own taking the address as an
  `"r"` operand (`LW53(2, 0, SCRATCH_MAT53)`, the `ctc2`s apart), and
  reload loads the constant into a reload register for one and reuses it
  for the next while it still holds it. That also lets `sm`'s last use be
  the third `MULSHIFT`, whose load then takes `$s2` as the original's.
  Words read in C fold the address into the loads (`lui`, `lw 0x3E0`);
  one asm with `"m"` operands does the same, and one asm with the address
  in a register keeps `$s2`. Every way of cutting the ten instructions
  into consecutive asms was compiled (512): the best is 40 aligned, all
  with the reload registers one along (`$t3`/`$t2`, alternating, where the
  original uses its first register for the loads at 0, 8 and 12). Left as
  well: the camera and the matrix argument in swapped saved registers.

## Group 4u (tries, nothing kept)

- `Model::DrawCells` (2 aligned): the first call (or all three) as an inline
  taking the table's address, `p` set before the loads of `d` or between
  them, `-1` and the table's address through locals, `p` as `&o->m_10[0]`,
  and `do { } while (0)` around the call, `p`, the camera's loads or `d`:
  none puts `p`'s `addiu` last before the call (2 to 22 aligned). In the
  original `$a1`'s `-1` is set right after `$a0`, before the loads; ours
  sets it last, so reorg fills the slot with it.

## Group 4z (greedy sweeps, aligned ranking)

- `Model::SetMatrix` from 41 to 20 aligned (30 off). A `do` around `d.x =
  ax - bx;` keeps e and the camera in `$s0`/`$s1` with their translations'
  pointers in temporaries (`$a3`, `$t0`), as the original (without it
  GCC moves the saved registers on to the translations); the scaled
  branch's reads through `sm` then line up the rest (the `>> 5` branch
  keeps the constant address, as the original). A `do` around the first
  call: 22 to 20.
- `Model::DrawCells` (2 aligned): nothing.

## Group 4aa (hand edits on the swept source)

- `Model::SetMatrix` (20 aligned): no change committed. Leads: without the
  `do` around the first call, and with the translation's x read first
  (`int ax = e->t[0]; int bx = c->m_view.t[0];`, then the two pointers),
  the first 17 instructions (prologue and call) match exactly and the
  camera's pointer is moved on in `$s1` as the original (35 aligned,
  the rest's shape off). e and the camera are then local pseudos (the
  call doesn't end the block), so a pointer shares a parameter's
  register only when local alloc can tie it to the parameter's death;
  sched1 puts `pa = e + 20` before the x read, so e lives on and `pa`
  takes `$a3`. With e reassigned (`e = (MATRIX *)e->t`) the x read stays
  first, but the camera then outranks e (e lives 20 insns, the camera
  8) and the two swap `$s0`/`$s1`.

## Group 4ab

- `Model::SetMatrix` from 30 to 22 off (20 aligned), with no `do`s: the
  translations through two `long *` pointers (`long *pa = e->t; long
  *pb = c->m_view.t;`), each loaded into a local and the loads in the
  order `ax, by, ay, az, bx`, then `d.x`, `bz`, `d.y`, `d.z` (a random
  sample of 160 statement orders, several tied at 22). CSE folds the x
  loads into `e + 20` and `c + 0x74`, so e's pointer takes e's own
  register after the load as the original (`lw $t0, 0x14($s0); addiu
  $s0, $s0, 0x14`). Left: e and the camera swapped in `$s0`/`$s1`. Both
  are local to the first block (the call doesn't end it), and local
  alloc takes the camera first (4 refs over 11 insns against e's 4 over
  28, e living from the prologue's copy); e would need about 8
  references to win. Reading the other loads through e directly, or
  reassigning e and the camera to their translations, is worse (37-90).
  The camera's pointer is also still a temporary (`addiu $a3, $s0,
  0x74` before the x read), and the tail's two scratchpad bases are one
  register along.

## Group 3ai: Model::SetMatrix matched (20 aligned to 0)

Ported from chunk_40's and chunk_64's matched eye-relative translations
(`VecSub40`, `VecSub64`): `Vec53 *` pointer locals to the two translations
(`mt = e->t`, `et = c->m_view.t`), the six loads first, then the three
differences, then the stores. That gives the original's pointer moves (each
saved register stepped on to its translation, `addiu $s0, $s0, 0x14`) and
fixes the e/camera swap: 2 off. Through an inline taking `&d` (as the
siblings write it), `&d` stays in a register (22 aligned), so the body is
written out in the block. The last 2: the rotation's words at 8 and 12 are
read by one asm (one register for the scratchpad's address, `$t2` for 0, 8
and 12, `$t1` for 4 and 16, as reload alternates between asms). The
per-word asms are the earlier groups' workaround for the scratchpad loads
(a macro of the original's); C forms of them fold the address or keep it in
`$s2`.

## Group 5ag (long permuter runs)

- `Model::DrawCells` (2 aligned, scheduling only: the codes' pointer
  `p = o->m_10` is set before the first call's arguments, where the
  original has it in the call's delay slot). 90 minutes at `-j4` (45
  default weights, 47.4k iterations; 45 with the junk passes off and
  reordering raised, 61.3k): nothing tied or better. A sweep of every
  order of the six statements before the first call that keeps `d`
  ahead of its two reads (the scratchpad's `GTE_GET_ZSF`, `d`, `a`, `b`,
  `p` and the call: 239 orders) found none better than 2.

## Group D7: reading the dumps

- `Model::DrawCells` (2 aligned), from `-fsched-verbose=5`: reorg fills the
  call's slot with the nearest insn before it that may go there (loads
  may not), so the original's sched2 had `p`'s `addiu` after the `-1`
  move. `p`, `&gFrustumSmall`, `-1` and the load of `d` all have
  priority 1, so both scheduler passes order them by luid (the later
  one is placed later), and the argument moves are emitted right before
  the call, after every statement: `p` comes out first whatever the
  source order. Only a true dependence on a load (priority 2) would
  move it after them, and `p = o->m_10` is an address. Not explained;
  docs/matching_techniques.md, "Reading the scheduler's decisions".

## Group D7b (tries, nothing kept)

- `Model::DrawCells` (2 aligned). Read in `-fsched-verbose=5` with reorg in
  mind: sched2 leaves `p, &gFrustumSmall, lw d, -1, lw a, lw b, jal`
  (uids 39, 43, 27, 45, 31, 35, 47; sched1's order is the same, and it
  sets sched2's luids). reorg first offers a call's slot to the insn
  immediately before it (`lw b`, a load, not eligible), then scans back
  past the two loads to the `-1`, which it may take (only the insns it
  skips count as needing `$a1`, not the call). The original's slot holds
  `p`, so its sched2 had `p` after the `-1`, between `lw d` and `lw b`:
  at the cycle where `lw d` isn't ready yet (`launching 27 before 45`),
  the build takes the `-1` (priority 1, the highest luid). A priority is
  the longest path from the block's start, an ALU producer adding 0 and
  a load 1, so `p` (an `addiu` off the argument's copy) can only win by a
  luid after the argument moves or by depending on a load. Tried, none
  better: `p` as `(u16 *)((u8 *)o + 0x10)`, `&o->m_10[0]` or `(u16 *)o +
  8`, `p` before `b`, the `-1` through a local, the frustum through a
  local (101 off).

## Group D15 (tries, nothing kept)

- `Model::DrawCells` (2 aligned). `p` assigned inside the first call's
  arguments (`(p = o->m_10, -1)`, or with `a`/`b` there too, in any
  order), before `d`, `Obj53 *const o`, and `o` re-read through a
  volatile cast (16): all the same 2. `p`'s `addiu` comes out first
  whatever the expansion order.

## Group D18

- `Model::DrawCells` matches, from 2 aligned, with workarounds. The first
  cull call goes through an inline that takes the codes' pointer as an
  argument and returns it (`p = Begin53((Frustum *)&gFrustumSmall, -1,
  o->m_10);`, `Begin53` calling `Frustum::CullBegin(f, n)` and returning
  its third argument): in the sched2 dump the two argument moves (insns
  from the inline) then come before the pointer's `addiu`, so reorg
  takes the `addiu` for the call's slot, as the original has it. On its
  own that is 34 aligned: the returned pointer is a pseudo of its own
  that the loop's pointer doesn't share, a saved register more (frame
  0x48). With `p` pinned (`register u16 *p asm("$18")`) only the
  object's copy is off (it takes `$s2` too, 4); with the copy pinned as
  well (`register Obj53 *o asm("$2") = o0;`, the parameter renamed) it
  matches. Either pin without the inline: 2, as before. Inline shapes
  that don't help: the pointer's set inside the inline (returned, or
  stored through a reference or pointer parameter: 34), the plain
  call through a two-argument inline (2), the pointer in a comma inside
  either argument of it (2); the frustum and `-1` in block-local
  variables before the pointer (42 placements: 9, CSE keeps the
  frustum's register across the next calls).

