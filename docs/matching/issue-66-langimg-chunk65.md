# The game's chunk_65: a renderer's subdivision, clipping and projection (#66)

A renderer that draws faces through the GTE (coprocessor 2) and
subdivides the ones that need it:
- faces of three and four points (28 bytes each, the points' indices
  first) passed to chunk_64's `Backdrop::DrawFace` unless all their points
  share a flag in the scratchpad's table at 0x1F800030, the points'
  addresses written to the scratchpad first;
- a camera's projection (`Proj65`): copies of its fields, an angle from
  `ratan2` and values from the table at `gTanTable`; and a view's five
  planes from it (`Backdrop::SetView`, called by chunk_27);
- vertices of 20 bytes (a depth at 6, a screen position at 0x0C, flags
  at 0x11 and 0x13): a triangle or quadrangle subdivided (`RenderVertex::SubdivTri`,
  `RenderVertex::SubdivQuad`) while the counter at 0x1D of the renderer's state
  lasts, by the edges `RenderVertex::SplitEdge` splits (a new vertex from the pool
  at 0x10 when a length from its ends' screen positions and depths is
  over the value at 0x22), the tables at
  `gSubdivTriTurns` and `gSubdivQuadTurns` giving the pattern; a face's screen
  bounds tested against the state's (`RenderVertex::FaceOnScreen`);
- a polygon's edges each drawn as a thin quadrangle (`RenderVertex::DrawEdges`,
  `RenderVertex::DrawEdge`: the two ends moved a pixel up and down, their depth
  increased).

The drawing functions keep the renderer's state in `$t9` and never set
it: the caller does, and every function reads it from there.

Names (#98, Group 4ao): what was taken for a rear-view mirror is the
backdrop (`Backdrop*`): `Backdrop::Draw` links its packets into the ordering
table's entries 0x8BB-0x8BF, past the depths' 0-0x7FA, which
`ClearOTagR`'s reversed table draws first, and fills the player's screen
with the run's colour before them. The `$t9` renderer's functions are
`Rnd*`, the world's objects it draws `World::DrawObjects` (set up by
chunk_66's `World::Draw`).

One file, `src/langimg/chunk_65.cpp`, 0x80093150-0x800950B0.

16 functions: 9 match, 5 are parked, 2 are still asm (after group 5, wave 3).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals; `-fmove-all-movables` since group 5r (`World::DrawObjects`'s -1; the
other functions are the same with it or without).

## Notes

- **`$t9` as a register variable.** `RenderVertex::SubdivTri`, `RenderVertex::SubdivQuad`,
  `RenderVertex::FaceOnScreen` and `RenderVertex::SplitEdge` read the renderer's state through
  `$t9`, set by their caller, also after their own calls. A local
  `register Rnd65 *g_rnd65 asm("$25");` in each, never assigned, reads
  it: GCC uses `$t9` for it and doesn't save it around calls. A global
  register variable would be the natural declaration, but cc1plus
  refuses it in this file ("global register variable follows a function
  definition", even before `common.h`). To permute such a function, the
  base declares `Rnd65 *g_rnd65;` (pycparser doesn't read the `asm`) and
  `compile.sh` puts the `register ... asm("$25")` back with `sed`.
- **The factor's shift.** `CameraLens::Update` multiplies by `a * 2` with the
  shift on `a` (`sll $a1, $a1, 1; mult $a2, $a1`): `t * (a << 1)`
  matched; `t * (a * 2)` doubled `t` instead.
- **An edge loop counted down from `n - 1`.** `RenderVertex::DrawEdges` draws the
  edges between consecutive vertices, then the closing one: `n--; do {
  ...; p++; } while (--n);` matched.
- **The projection's body twice.** `Backdrop::SetView` calls `CameraLens::Update`
  on a projection of its own, changes three fields, and then repeats
  `CameraLens::Update`'s body in place, its last stores after the planes it
  computes. As an inline function GCC called it (`jal`) instead of
  inlining it; written out, the order of the stores is what's left.
- **Flags read and combined first.** The subdivisions test the vertices'
  flags at 0x13 with an `and` (all set: nothing to draw) and an `or`
  truncated to a byte (none set: the bounds test): `all = fc & (fa &
  fb); any = fc | (fa | fb);` with `any` an `s8`, both before the tests,
  gave the original's `and`s, `or`s and `sll`/`sra`.
- **Parked.**
  - `RenderVertex::SubdivTri` and `RenderVertex::SubdivQuad` (a triangle and a quadrangle
    subdivided): the original moves the last vertex into `$a2` (`$a3`)
    again before the bounds test; GCC sees it's still there and drops
    the move, which shifts everything after by one instruction.
    `RenderVertex::SubdivTri` also sets its count to 0 earlier in the prologue.
    The permuter's best was a `do { } while (0)` after the flags' loads.
  - `RenderVertex::FaceOnScreen` (the bounds test): GCC turns the last test into
    `slt`/`xori`; the original branches to a `return 1` and a `return 0`
    (7 off).
  - `RenderVertex::SplitEdge` (an edge split): the two vertices in swapped
    registers and the default length set earlier (13 off).
  - `Backdrop::DrawTris` and `Backdrop::DrawQuads` (faces of three and four
    points): the original steps the face pointer in the loop's delay
    slot from one face before the first; written as `for (i = n; i; i--,
    f++)` the rest is registers and the order of the index loads (28 and
    44 off).
  - `Backdrop::SetView` (a view's planes): the planes' addresses (the
    original computes each from the view and `i`) and registers (114
    off).
  - `RenderVertex::DrawEdge` (an edge drawn as a quadrangle): the original copies
    each end's last three words as a block (`$t2`-`$t4`) into two of the
    four vertices; field by field, or as a struct copy, didn't give it
    (37 off).
- **Still asm.** `RenderVertex::MidVertex`, `RenderVertex::ProjectVertex`, `RenderVertex::DrawQuad` and
  `Vector3::ShiftTo22Bits` are GTE code spimdisasm marks hand-written, and look
  it: `RenderVertex::DrawQuad` saves its registers in an order GCC doesn't use
  (it does: group H1),
  `RenderVertex::ProjectVertex` ends with a `nop` in the `jr $ra`'s delay slot where
  GCC would put its last store. `Backdrop::Draw` (440
  instructions) and `World::DrawObjects` (358) mix GTE instructions into
  larger functions.

## The functions

| Function | State | Notes |
|---|---|---|
| `Backdrop::Draw` | matches | the backdrop drawn (group 5, wave 5) |
| `Backdrop::DrawTris` | matches | faces of three points |
| `Backdrop::DrawQuads` | matches | faces of four points |
| `Backdrop::SetView` | matches | a view's planes (Group 5ae) |
| `CameraLens::Update` | matches | a camera's projection |
| `RenderVertex::SubdivTri` | matches | a triangle subdivided (wave 2) |
| `RenderVertex::SubdivQuad` | matches | a quadrangle subdivided (wave 2) |
| `RenderVertex::FaceOnScreen` | matches | a face's bounds tested (group 5, wave 2) |
| `RenderVertex::SplitEdge` | matches | an edge split (wave 2) |
| `RenderVertex::MidVertex` | matches | an edge's middle vertex projected (group 5v) |
| `RenderVertex::ProjectVertex` | matches | a vertex projected (wave 2) |
| `RenderVertex::DrawQuad` | matches (group D33) | a quadrangle's packet: the entry's offset pinned to `$a0`, the FT4's 9 held in `$v1` |
| `World::DrawObjects` | matched | the course drawn through the renderer (group 5u) |
| `RenderVertex::DrawEdge` | matches | an edge drawn as a quadrangle (wave 3) |
| `RenderVertex::DrawEdges` | matches | a polygon's edges drawn |
| `Vector3::ShiftTo22Bits` | matches | a vector normalised to 22 bits (wave 3) |

## Group 5

- `RenderVertex::FaceOnScreen` (a face's bounds tested) is 4 off, from 7: with the last
  test's failure a `goto` to a `return 0` of its own after the function's
  other one (`if (lo2 > m_06) goto none; return 1; } return 0; none: return
  0;`), GCC keeps the branch and two returns instead of folding the test
  into `slt`/`xori`. Left: the two exits come out the other way round (the
  original falls through to the `return 1`). A `return` per test, `||`,
  nested `if`s, a result variable and other label placements didn't change
  that.
- `RenderVertex::SplitEdge` (an edge split): the parameters' copies (`$t0`, `$t1`)
  come out swapped and the default length is set first; setting it just
  before the test, nesting the two tests or setting it in an `else` didn't
  move it.

## Group 5, wave 2

- `RenderVertex::FaceOnScreen` (a face's bounds tested) matches. The 4 instructions left
  were reorg's: with `if (m_06 < lo2) goto none; return 1;`, the RTL until
  the delay slot pass is the original's (`bnez` to the last `return 0`, the
  `return 1` falling through), but reorg moves `li $v0, 1` into the branch's
  slot (the register isn't read at the target), then inverts the branch to
  a new `return`. An empty `asm` before the `return 1`
  (`DELAY_SLOT_BARRIER()`, new in `include/match.h`) stops that, and the
  `li` goes into the `jr`'s slot. Found by reading `-da`'s `gccdump.jump2`
  and `gccdump.dbr`.

### The GTE functions (wave 2)

The four functions marked hand-written are C around single GTE instructions
(`include/gte.h`, which the chunk now includes):

- `RenderVertex::ProjectVertex` (a vertex projected from its own position: `lwc2` V0,
  `rtps`, the screen position and depth stored, the flags at 0x11 and 0x13
  from the GTE's flag word) matches. Its flags are `a = (f & 0x3F) ? 2 : 0;
  b = (f & 0x3C) ? 2 : 0;` stored after the depth (the `sltu`, `sll` pairs;
  stored directly, GCC branched), the model point's position copied to 0x14
  as a word and a halfword read into locals first (`VtxP65`), and its last
  store stays out of the `jr`'s delay slot through `DELAY_SLOT_BARRIER`: the
  `nop` the first wave took for a sign of hand-written code.
- `RenderVertex::MidVertex` (the vertex halfway between two: the position averaged and
  projected, the colours averaged, the flags as above but tested `> 0`) is
  parked, 19 off: its shape is the original's, with the colour words read
  before the position's stores (GCC can't move them over stores through
  another `Vtx65 *`) and the barrier at the end; the halves' registers
  differ (`$v0`/`$a3` for x and y where the original has `$v1`/`$a2`).
- `Vector3::ShiftTo22Bits` (a vector shifted, all three components alike, so the
  largest has 10 leading zero bits, through `GTE_LZC`) is parked, 12 off:
  the count goes through `$t0` where the original has `$a3`, and x and z
  are shifted into other registers.
- `RenderVertex::DrawQuad` (a quadrangle drawn as an FT4 or GT4 packet by the
  state's flags, at the vertices' average depth from `avsz4`, clamped to
  0x7FA, linked with `ADD_PRIM`) is parked far off (134): the packets are
  right, the registers not (the original keeps the four vertices in `$t7`
  and `$s0`-`$s2`). `Rnd65` now names its fields at 0x08 to 0x1B.
- `RenderVertex::SplitEdge` (an edge split) stays parked, 13 off. A 15-minute permuter
  run (its base with `g_rnd65` put back in `$t9` by the compile script) came
  closest with a copy of `a` for some of the field reads and of `g_rnd65`
  for the compare: that gives the original's `$t0`/`$t1` for the vertices,
  but the copy of `$t9` costs an instruction and the default length still
  comes first.

### Barriers (wave 2)

Three of the parked functions match with empty `asm` statements, which GCC
neither schedules across nor fills delay slots across (`include/match.h`):

- `RenderVertex::SubdivQuad` (a quadrangle subdivided): the move of `d` into `$a3` for
  the bounds test that GCC dropped (it sees the argument still there) comes
  back with `CLOBBER_REG("$7")` (new: an empty `asm` clobbering the
  register) before the test, and the last two stores stay before the
  epilogue's loads with `DELAY_SLOT_BARRIER()` at the end.
- `RenderVertex::SubdivTri` (a triangle subdivided): `CLOBBER_REG("$6")` for `c`, and
  the count set to 0 after the prologue's stores with a
  `DELAY_SLOT_BARRIER()` before it.
- `RenderVertex::SplitEdge` (an edge split): the default length set after a
  `DELAY_SLOT_BARRIER()` at the top, which also gave the vertices' copies
  the original's `$t0`/`$t1` (13 off before).

The same barrier at the top or the end of the other parked functions
(`Backdrop::DrawTris`, `Backdrop::DrawQuads`, `Backdrop::SetView`, `RenderVertex::MidVertex`,
`RenderVertex::DrawEdge`, `Vector3::ShiftTo22Bits`, `RenderVertex::DrawQuad`) changed nothing or made
them worse. These functions all read the state through `$t9`; the barrier
may stand for however the original got at it.

## Group 5, wave 3

- `Vector3::ShiftTo22Bits` (a vector shifted so its largest component has 10 leading
  zero bits) matches, from 12 off. Each component is shifted in place in both
  branches (`v->x <<= n; ...` and `v->x >>= n; ...`); the two branches' stores
  are the same instructions, and jump optimization's cross-jumping merges them
  into one tail, as the original's. Written with three locals stored once
  after the `if`, the shifted values took other registers (x and z in `$a3`
  and `$v0`) and `v`'s copy wasn't needed for `$a0`.

- `RenderVertex::DrawEdge` (an edge drawn as a quadrangle) matches, from 37 off. Each
  end's words are read into four locals once (`w = a->m_08; c = a->m_0C; z =
  a->m_10;`, the depth word moved into `p`) and each stored into the two
  vertices that share it, in the original's order (`q[0]` then `q[3]` for a,
  `q[1]` then `q[2]` for b); the same four locals are reused for b. Written
  as field copies from the vertices already filled (`q[3].m_08 =
  q[0].m_08;`), or with chained assignments, the loads and stores came in
  another order.
- `Backdrop::DrawTris` (faces of three points) is still parked, from 28 off to 39
  but with the original's loop: the face pointer stepped at the top of the
  body from one before the first (`f--; while (n) { f++; ...; n--; }`), which
  gives the `addiu` before the loop and in the back branch's delay slot.
  Left: the first scheduling pass puts the halfword load of the third index
  after the first store to the scratchpad, where the original loads it right
  after the face's first word; neither its type nor computing the pointers
  before the stores moves it. The parked code keeps the `for` loop.
- `RenderVertex::DrawQuad` (a quadrangle's packet) stays far off: the original keeps
  all four vertex pointers out of the argument registers (`$t7`, `$s0`-`$s2`)
  and the packet's colours loaded together after the length byte; neither
  `ADD_PRIM` with fixed `$a1`/`$a2` nor the colours read into locals first
  changed that.

## Group 5, wave 4

- `Backdrop::DrawTris` (faces of three points) matches, from 28 off. It keeps
  wave 3's loop (the face pointer from one before the first, stepped at
  the top) and adds three changes:
  - The count is read first (`int i = n;` before the clip table), which
    gives the original's prologue.
  - The third index is read through a cast of the union's other member
    (`*(u16 *)&f->m_04w`). Through `f->m_04`, its `lhu` came after the first
    scratchpad store; now it sits in the first `lw`'s delay slot, as in the
    original. That took it to 13 off.
  - The first word is read into the second index and shifted in place
    (`i1 = f->m_00; i0 = i1 & 0xFFFF; i1 >>= 16;`), a permuter run's hint,
    and the clip flags are read into locals before they're and-ed (`c0 =
    clip[i0]; ...; if (!(c0 & c1 & c2))`).
- `Backdrop::DrawQuads` (faces of four points) matches, from 44 off, with the same
  loop and reads: each word is read into the second index of its pair and
  shifted in place, and the four flags are read into locals. Its second
  word needs no cast (`f->m_04w`, an `int`).

## Group 5, wave 5

- `Backdrop::Draw` (the backdrop drawn) written and parked, 5 off of
  426. It's one of the functions spimdisasm marks hand-written because of
  its GTE moves. The C is plain GCC output around the `cfc2`/`ctc2`s. It
  saves the GTE's H and offsets and sets them for the backdrop's view, moves
  the draw offset, builds the backdrop's matrix, and turns the camera's
  rotation by angle 80 with its y row flipped and scaled by the zoom. Then
  it projects the model's points into the scratchpad with their clip flags
  (`rtps` with no `nop`s), copies the view's planes there, makes the light
  matrix from the rotation, draws the faces by kind (chunk_65's
  `Backdrop::DrawTris` and `Backdrop::DrawQuads`), puts everything back and fills the
  screen behind it. What it took:
  - The first product and the translation turn as an inline taking
    pointers (`Comp65(pm, &cam->m_00, &t)`, CompMatrix's steps), with `pm =
    &m` passed in and used for the second product: 357 to 46 off. Written
    out, `&r`, `r.t` and `&m` each took a saved register.
  - The packet links as `ADD_PRIM_E` (46 to 26) and the projection loop's
    two moves as single `GTE_MTC2`s (`GTE_SET_V0`'s one `asm` gave other
    registers, 24 to 16).
  - The frame's screen fields copied through an `int` each, in blocks
    (stored straight into `short`s, GCC narrowed the loads to `lhu`), with
    the height kept in a variable for the halving.
  - The face loop in a `do { } while (0)` (16 to 5): global alloc's order
    put the view's pointer ahead of the face list's address (the `-dg`
    and `-dl` dumps; matching_techniques.md, "Register allocation").
  - The `MULSHIFT` operands cast to `int` (the original's `lh`). As shorts,
    GCC loaded them with `lhu`.
- Left: the model's pointer and the planes' loop constant 1 swap `$t3`
  and `$t4`. Other declaration orders, the plane loop written in other
  ways, other places for the `do { } while (0)` (all 359 that balance) and
  a permuter run (4,000 iterations) didn't fix it.
- `World::DrawObjects` stays asm: it's GCC output under heavy register pressure
  (values spilled to the stack and reloaded through `$t1`/`$t2`), like
  chunk_62's `Anim::DrawKind0` and chunk_63's `Anim::DrawKind1` (through
  `$s7`/`$t9` and `$t5`/`$t8`).

## Group 5, wave 6

- `Backdrop::Draw` matches, from 5 off. The model's pointer has a copy for
  the face loop, set before the `do { } while (0)` (`j = 0; m2 = mdl; do {
  for (; j < 25; j++) { c = m2->m_10[j]; ...`). The `-dl` dump showed the
  model's pointer at 4 weighted references (the list's address computed
  inside the `do`), one more than the planes' constant 1, so it took `$t3`
  first. With the copy it has 3, and the copy's hoisted address is still
  the list's (`addu $v0, $s4, $v0`; through a `u16 *lst` the operands come
  out swapped).


## Wave 4h

- `RenderVertex::MidVertex` (19 off): reading `a`'s depth before the rest (`z =
  a->m_zDepth[0];` first, then `z = (z + b->m_zDepth[0]) >> 1;` after `y`) gives
  the original's instruction order exactly (0 runs out of place) and the
  x half's registers, but 29 registers differ, so it isn't committed. In
  the original the pitch `y` is computed in `$a2`, so the copy of `m` out
  of `$a2` comes before it; here sched1 moves that copy down to the first
  `mtc2` and `y` takes `$a3`, which moves the constant `0xFEFEFE` and the
  colours. The depth then goes to global alloc (`$t3` or `$t2`) where the
  original has `$t0`. A permuter run from that base only found copies of
  `m` (22 off).

## Group 5, wave 8

- `Backdrop::SetView` from 114 off (90 aligned) to 102 (80), a greedy
  `tools/sweep.py` pass: `w->m_28[i][1].x = 0;` in `do { } while (0)` and
  two stores to different fields swapped.

## Group 5q: `World::DrawObjects` is compiled

- `World::DrawObjects` (358 instructions) is GCC output: GCC's prologue and
  epilogue, `$t9` the renderer's state as in the chunk's other drawing
  functions, and sixteen values that live across its calls spilled to the
  stack (0x78-0xB4) and reloaded through `$t1` and `$t2`, reload's
  registers. It never uses `$t3`-`$t8`.
- Written and parked at 46 of 357 off aligned (55 by position): each
  object's part (16 bytes in the course's table at 0x50: its first face,
  the track point its points follow, how many faces, its first point
  index), its points from `World::SetAnchor` (called again only when the
  track point changes), and per face (8 or 12 bytes) its three or four
  points copied and projected through `RenderVertex::ProjectVertex`, dropped when all
  are clipped, culled by `nclip` or `RenderState::FaceIsFront` unless two-sided
  (flag 0x100), bounded by `RenderVertex::FaceOnScreen`, then its texture words and
  colours set and drawn subdivided (`RenderVertex::SubdivTri`/`RenderVertex::SubdivQuad`,
  `RenderVertex::DrawEdges`).
- **Spill slots follow declaration order.** The sixteen values the
  original spills sit at 0x78-0xB4 in the order they're declared: with
  the face loop's count declared after its pointers they came out
  shifted; declared first, every slot is the original's.
- What else took it there: the gouraud colours loaded into four locals
  before their stores (the stores to the stack array could alias the
  colour pointer), the face's index word and texture offset read through
  the pointer past the header (`fw[-1]`, `fw[-3]`) and only the flags
  through the face pointer (the original's `$s5` and the spilled 0xAC),
  the texture words `u32` (`srl`), the last point's address computed
  after the first point's copy.
- Left: the four-point flag and `fw` swap `$s5`/`$s6` (priorities 7500
  and 4233); the -1 the part id is compared with is a `$t2` reload in the
  original; the face loop's preheader fills a delay slot with `&v[0]`
  where the original has `j = 0`.

## Group 5r: `World::DrawObjects`'s -1 is a loop constant

The original compares the object's part with -1 through `addiu $t2,
$zero, -0x1`, `$t2` a reload register: a constant hoisted out of the
objects' loop whose pseudo got no register, rebuilt at its use. With
`-fmove-all-movables` for the chunk it comes out so (46 to 42 aligned);
no other function of the chunk changes. The `$s5`/`$s6` swap of the face
pointer and the four-point flag stays: the flag declared at the
function's top, the third point's index read before the first point's
copy (45), and `tools/sweep.py` swap and dowhile (nothing better) didn't
move it.

## Group 5u

- `World::DrawObjects` matches, from 42 off aligned. In order of what each
  took off: the first point's word and depth read into two locals (the
  depth `u16`, the original's `lhu`) before their stores (35, then 34);
  the texture's halves stored lows first (`v[0..2].m_uvBytes[0]`, then the
  `>> 8`s) with `c >> 16` read into a local before `if (quad)` (the
  original computes it before the branch: 29); the four-point flag's mask
  in a variable of its own (`u32 q = fl & 0xC; quad = q == 0xC;`): written
  as one expression, GCC computes the mask into the flag's own pseudo,
  three more references that put its priority (7500) over the face
  pointer's (4211), the `$s5`/`$s6` swap the earlier waves couldn't move
  (4); the fourth point's flags read once into an `int` (2); the face's
  words read off `f` itself (`((int *)f)[1]`, `f + 8`) instead of a second
  pointer `fw`: loop's strength reduction makes the same `f + 8` pointer,
  but sets it after the hoisted `&v[1]`/`&v[2]`, as the original does;
  with that, `j = 0;` before `if (!nf) continue;` puts its store in that
  branch's delay slot (one branch target left). The last: the second
  `nclip`'s test is `if (m > 0) goto next;` (the draft had `m <= 0`, the
  wrong way round; the branch to the face's bounds is the original's).
- `RenderVertex::MidVertex` (18 aligned): the copy of `m` out of `$a2` is moved
  down to its first use by sched1 (`.sched` dump: insn 9 after the
  loads), so `$a2` isn't free for `y` and the halves take the next
  registers. `__asm__ volatile("" : : "r"(m));` at the top keeps the copy
  first: 9 aligned with `z = a->m_zDepth[0];` read first (wave 4h's order).
  Left: `z`, set twice, has two lifetimes, so it goes to global alloc
  (`$t2`, after the locals `c2`/`w2` took `$t0`/`$t1`); a separate
  variable for `a`'s depth (or `z += ...; z >>= 1;`) is local but sched1
  then moves the load next to its use (15 to 18). Not committed (the
  barrier is a workaround and it doesn't match).

## Group 5v

- `RenderVertex::MidVertex` matches, from 18 off aligned. The depth's sum in a
  variable of its own, declared after `y`'s and halved after the pitch
  (`int z = a->m_zDepth[0] + b->m_zDepth[0]; y <<= 16; x &= 0xFFFF; y += x; z
  >>= 1;`): one lifetime, so local alloc gives it `$t0`, and sched1 loads
  `a`'s depth fifth as the original does (`z = a->m_zDepth[0];` first and `z
  = (z + ...) >> 1` later is two lifetimes and goes global; `z += ...; z
  >>= 1;` is local but its load moves up). With that, a plain
  `DELAY_SLOT_BARRIER()` at the top keeps the copy of `m` out of `$a2`
  first, as in `RenderVertex::SplitEdge` just above (the wave 8 barrier took `m` as
  an input; it isn't needed). It's a workaround: without it the copy sinks
  to `m`'s first use and the pitch can't take `$a2` (18 off).

## Group 5v, second batch

- `RenderVertex::DrawQuad` from 106 aligned to 96 (greedy `tools/sweep.py`: the
  GT4's colour code stored after the second colour, the FT4's last UV in
  a `do { } while (0)`). `Backdrop::SetView`: nothing better (80).

## Group 5ab: workarounds in matched functions (none removed)

- `RenderVertex::SubdivTri`'s `DELAY_SLOT_BARRIER` before `k = 0;`: `k = 0;` after
  the `save` read, after the decrement, or first without the barrier all
  let the scheduler move it into the prologue's stores (7 off). The other
  barriers (`RenderVertex::SubdivQuad`, `RenderVertex::FaceOnScreen`, `RenderVertex::SplitEdge`,
  `RenderVertex::MidVertex`, `RenderVertex::ProjectVertex`), the two `CLOBBER_REG`s and the `$t9`
  register variables stand for code GCC's passes don't produce: an empty
  `jr` delay slot, an argument moved again into the register it's already
  in, and a register shared across calls. The wave 1 notes take these
  functions for hand-written. Not tried further. `Backdrop::Draw`'s `do { }
  while (0)` around the face loop: not tried (16 off without, by the wave 8
  notes).

## Group 5ae

- `Backdrop::SetView` matched, from 102 off (80 aligned), by hand. Two
  changes: the five planes set through an inline taking the plane's
  address and its three components (chunk_06's `VecSet`, which sets the
  same two angle planes in `Frustum::Transform`), and the angle read back from
  the projection after its store (`p->m_38 = ratan2(...) * 2;` then `j =
  (p->m_38 / 2) & 0xFFF;`, as chunk_06 reads `m_38`). The inline alone,
  with the view's `m_A0` store moved after the division, is 2 off: GCC
  then computes each plane's address from the view and `i` on its own
  (the original's `$t2`, `$t3`, `$t5` and the two copies of the row's
  base), where field stores share one row base. The last two were the
  angle's index: the original's `sll 1` and `andi 0x3FFC` from the
  doubled angle is `((x / 2) & 0xFFF) * 4` with `x` not known to be
  `r * 2`; from the local `r` GCC folds the `/ 2` into the `* 2` and
  indexes from the raw angle (`andi 0xFFF`, `sll 2`), and `r & 0xFFF`
  (the parked C's) indexes the table at the doubled angle, another entry.
  The `do { } while (0)` around the second plane's first store is gone.

## Group D19

`RenderVertex::DrawQuad` (96 aligned, 127 built for 135): the four vertices
pinned to `$t7`, `$s0`-`$s2` as the original copies them at the start
(`register RenderVertex *a asm("$15") = a0;` ...): 96 aligned still;
only `a` lands in `$t7`, `b` is copied to `$t6` and `c`, `d` stay in
`$a2`/`$a3`, and the frame stays 8 bytes for the original's 0x18 (the
original saves `$s0`-`$s5`). X2's
greedy: every `do` as a plain block 93, then `z` as `s8` 89 (a narrower
type, the pitfall). Not kept.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `RenderVertex::DrawQuad`: four `mtc2`s (0x8009470C-0x80094718) and an `mfc2`
  (0x800947A8). The "order GCC doesn't use" of its saves (above, "Still
  asm") is GCC's: the slots go `$s0` at 0 to `$s5` at 0x14, `$s0`-`$s2`
  are stored first because the copies of `a1`-`a3` into them follow at
  once, then `$s5`, `$s4`, `$s3` in GCC's descending order; chunk_57's
  `CModuleMr3::ProgressGaugeDraw` stores its first four the same way. The restores run
  `$s5` down to `$s0`. Its `$t9`, read and never set, is the caller's
  `register ... asm("$25")`, as in the chunk's matched `Rnd*`.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D23

`RenderVertex::DrawQuad` 96 to 56 aligned (135 instructions, 132 built):
- the vertex pins of group D19 didn't take because GCC folds a pinned
  copy of a parameter back into the argument register in a function with
  no calls; with `OPAQUE` after each copy the four land in `$t7` and
  `$s0`-`$s2` as the original's (96 to 96 alone, the frame now 0x18);
- with them, the GT4's four colours read into block locals together
  (`int ca = a->m_08;` ... before the stores) give the screen positions
  the original's `$s3`, `$s4`, `$t6`, `$t8` (86);
- the depth bias read into a local before the GTE's `mfc2` (`z = bias +
  o`, 84);
- the packet linked through an inline returning the packet
  (`AddPrim65(ot, p)`, `q = AddPrim65(...) + 0x34`): the ordering
  table's entry is then read before the packet pointer (72);
- a greedy sweep: `do { } while (0)` around three stores and the final
  `m_packet` store, two load orders (56).
Left: the texture words' registers, the reloaded packet pointer the
original keeps in `$s5` and copies into `$v0` to step (pinned to `$s5`
inside the inline, 78: the pin's register is reused for a screen
position), and the FT4's order around its length byte. Clobbering the
caller-saved registers in the link's `asm` (an experiment) put the
pointer in `$t7`, not `$s5`.

## Group D23b

`RenderVertex::DrawQuad` 56 to 26 aligned:

- The reloaded packet pointer pinned to the original's `$s5`
  (`register u8 *pk asm("$21") = g_rnd65->m_packet;`, no `OPAQUE`), with
  the ordering table's entry (`u_long *ot = g_rnd65->m_ot + z;`) computed
  before it so that it is read first, and the inline's result through
  `OPAQUE` before the step (`q = AddPrim65(ot, pk); OPAQUE(q); q +=
  0x34;`): the original's `addu $v0, $s5, $zero` and `addiu $v0, $v0,
  0x34` (51). With `OPAQUE(pk)` after the pin, an extra `nop` (53).
- With `$s5` taken the screen positions move; pinned to the original's
  `$s3`, `$s4`, `$t6` and `$t8` (53, with the rest), and the first packet
  pointer to `$v0` (32).
- The GT4's colours read in vertex order (29), then a greedy sweep's
  store orders and two `do { } while (0)`s (26).

Left: the texture words of `c` and `d` in each other's register (`$t4`
and `$t5`; pinned, the pins take the masks' temporaries too, 29), the
link's temporaries, and where a few stores and shifts are scheduled.
Every order of the texture-word loads (0123, 0132, 2013, 3012) gave the
same registers.

## Group D23c

`RenderVertex::DrawQuad` 26 to 17 aligned:

- The texture words' registers: `c`'s and `d`'s are global pseudos (both
  branches store them), and `gccdump.lreg` showed `c`'s with 7 refs to
  `d`'s 6, its FT4 store being in a `do { } while (0)` from the greedy
  sweep (a loop to GCC, so that use weighs double). With that `do` gone
  and `d`'s word computed before `c`'s, as the original's order, `d`'s
  takes `$t4` and `c`'s `$t5` (21). Pinning the words, or only their
  final values behind `OPAQUE`, had the masks' temporaries take the
  dying word's register (29).
- The GT4's stores back in the packet's order (the sweep had moved
  `uv2`'s up to make up for the swapped registers), with `code << 24`
  in a local set at the top of the block: every GT4 store is in place
  (19).
- The inline's result pinned to `$v0` (`register u8 *q asm("$2")`): the
  ordering table's entry then stays out of `$v0` and takes the
  original's `$v1`; the FT4's colour and shift read into locals first
  (17).

Left: the entry's offset (`z * 4`) is computed after the colour stores,
where the original's comes before them in `$a0`, so the link's two asm
temporaries are a register lower (`$a1`/`$a0` for `$a2`/`$a1`), and the
FT4's first insns are in another order. `z * 4` in a local set after
`p[1]` gets the right place but reuses `z`'s `$t1`; pinned to `$a0` it
moves elsewhere (26). A pinned entry address alone changed nothing.

## Group D23d

`RenderVertex::DrawQuad` stays at 17 aligned. What was found, for the next try:

- **A function-scope `int zz;`.** It is set to `z * 4` after each
  branch's `p[1]` store, and the entry is
  `(u_long *)((u8 *)g_rnd65->m_ot + zz)`. The `sll` is then in the
  original's place in both branches (17 aligned, 20 by position). `zz`
  is one global pseudo across the two branches and takes `$t0` (the
  dying `code`'s), not `$a0`. With `OPAQUE(zz)` after the set, or after
  the link, nothing changes.
- **A block-local `zz` in each branch.** Local alloc gives it `$a2`.
  Global alloc's copy preference then moves `z` into the same register,
  because `z` dies at the `sll`, and the colours shift (31).
  `OPAQUE(z)` after the `sll` doesn't stop this: it is not volatile and
  its output is unused, so it is deleted.
- **`zz` pinned to `$a0` with `z` pinned to `$t1`** (`zp_pin`, 22
  aligned). The link's two asm temporaries are then the original's
  `$a2`/`$a1`, and the GT4's `sll $a0, $t1, 2` is in place. But a pinned
  hard register is closed to every local of its block, so the GT4's
  `ca` leaves `$a0` (`$a1`), and `code` (global) takes `$a0`. Pinning
  `code` to `$t0` as well loses the scheduling of its `sltu`/`sll` (46).
- **`CLOBBER_REG("$4")` before the link** keeps the temporaries out of
  `$a0`, but the entry then moves to `$a2` (19, or 18 in one branch
  only).
- **`z` folded into the linking inline** (`AddPrim65z(ot, z, p)` with
  `ot += z`, `o = ot + z`, `ADD_PRIM(ot + z, p)` or `ADD_PRIM_E`) gives
  the same code as now (17), or 29 for `ADD_PRIM(ot + z, p)`.
- **The macro's two temporaries declared at function scope** (a local
  copy of `ADD_PRIM` taking them as operands) builds 137 instructions
  for 135.

So the original has `$a0` busy at the link's asm but free for `ca` and
the GT4's `z * 4`. No C shape tried so far gives both.

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`RenderVertex::DrawQuad`: still 17 aligned without three `do`s (the gouraud packet's `((u8 *)p)[3] = 0xC`, `p[2] = xy0` and `p[1] = ca | c24`) and without the third screen position's `$t6` pin (it takes `$t6` by itself). Its other twelve pins, six `OPAQUE`s and four `do`s are still needed (18 to 65 aligned without one).

## Group D28

`RenderVertex::DrawQuad` (17 aligned). Group X3's lead (`$a0` busy at the link
but free for the GT4's `z * 4`; a block-local `zz` had `z`'s register
follow it by global alloc's copy preference because `z` dies at the
shift) with the new `KEEP_LIVE` (an empty volatile asm reading `z`, which
flow can't delete as it did `OPAQUE(z)`): `int zz = z * 4;
KEEP_LIVE(z);` in each branch is 28 (`z` and `code` swap `$t0`/`$t1`);
with `z` pinned to `$t1` as well, 21 (the GT4's `sll` lands in `$a2`,
the asm being a barrier that keeps it above `ca`'s store), the
`KEEP_LIVE` after the link 22, after the entry 25. Not kept.

## Group D33: `RenderVertex::DrawQuad` matches

From 17 aligned (23 off). Group D31b's insight (an asm's temporaries one
register off because the original has a value still in the register
skipped) applied to the link: in the original `z * 4` is in `$a0` and
dies at the entry's `addu`, three insns before the asm, inside the
temporaries' widened range in local alloc, so they skip `$a0` and take
`$a2`/`$a1`. The entry itself must be allocated before them to take
`$v1`: with the offset's copy to `$a0` between the entry's add and the
asm (a dying copy read after the asm by `KEEP_LIVE`, as in
`Font::DrawKerned`) the entry's life is one insn longer, its priority
below the temporaries', and it took `$a2`.

- `register int z4 asm("$4") = z * 4;` before the entry, the entry
  `(u_long *)((u8 *)g_rnd65->m_ot + z4)`: GT4 right (11 aligned with the
  FT4 as before). The `int z4` / `register int hold asm("$4") = z4` form
  is the same code (combine folds the shift into the hard-register set).
- The same in the FT4: 26. `z` then takes `$a0` (global alloc's copy
  preference, `z` dies in both shifts) and the GT4's `sll` moves to the
  top: sched1's `birthing_insn_p` treats a set of a register with
  `REG_N_SETS == 1` specially, and a second set of `$a0` in the function
  changes the GT4's schedule. A `DELAY_SLOT_BARRIER()` after the GT4's
  `p[1]` store keeps the `sll` after it (7, and 4 with the FT4's colour
  read after the `sb`).
- The FT4: the packet pointer's `do` dropped and `ca` read after `code |=
  0x2C` (3); `ca |= c24` before a `DELAY_SLOT_BARRIER()`, then `p[1] =
  ca` (the `sll` between the `or` and the store, 2; with a barrier before
  the `or` as well, same, so it is not kept); the two `do`s around
  `p[3]`/`p[5]` no longer needed.
- Left: the code's shift took `$v1` (the 9's, dead at the `sb`) where the
  original's takes `$a0`. The 9 copied into `register int hold
  asm("$3")` after the `sb`, `KEEP_LIVE(hold)` after the first position's
  store (D31b's pattern): 0 off. With the `KEEP_LIVE` right after the
  shift, sched2 puts the shift above the `sb` (6); after `p[2]`, `p[8]`,
  `uv3` or the `or`, all 0.
