# The game's chunk_52: the display (#53)

The display's object (`Gfx52`) and the graphics system around it:
- its draw and display environments' origin and colour, from the
  settings;
- the vsync callback (the frame's work, then a user callback with its
  argument) and the drawsync callback (the frame's length);
- the callbacks installed and removed inside critical sections;
- `ResetGraph`;
- a buffer allocated and freed;
- the screen cleared;
- the GTE's matrix set from the camera or from an object through it;
- a list of entries drawn.

One file, `src/langimg/chunk_52.cpp`, 0x800792DC-0x8007B3C0.

27 functions, all matching since group D82 (14 matched, 4 parked and 9 still asm at first; the last seven are chunk_52b's, `src/langimg/chunk_52b.cpp`).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **PsyQ's functions.** `VSync`, `VSyncCallback`, `DrawSyncCallback`,
  `EnterCriticalSection`, `ResetGraph`, `ClearImage` and the others come
  from `lib/psyq/include/psyq.h`, as in chunk_72.
- **Globals read split.** The callback, its argument and the frame's
  times are read with `lui $v1` and `lw $v0, %lo(x)($v1)`, two registers.
  That's GCC's split, so they're declared as arrays of unknown size and
  used as `x[0]`. The camera pointer (`gViewMatrix`) is read with one
  register (the assembler's expansion of a small global's `lw`), so it's
  a scalar. The techniques doc has the rule.
- **A result variable.** `Display::Clear` returns 1 through a variable set
  at the top (`int ok = 1; ... return ok;`); a plain `return 1` changed
  its registers. The permuter found it.
- **The GTE's matrix.** `Camera::SetGteMatrix` uses chunk_56's `GTE_SET_ROT_V`
  (the matrix through `$v0` and `$v1`), `GTE_SET_TRANS`, and `MULSHIFT`
  with a shift of 24 for the scaled translation. It stays parked on two
  saved registers.

## The functions

| Function | State | Notes |
|---|---|---|
| `Display::ApplySettings` | matches | the environments' origin and colour |
| `Display::Close` | matches | the callbacks removed, `ResetGraph(3)` |
| `Display::OnVSync`, `Display::OnDrawSync` | match | the vsync and drawsync callbacks |
| `Display::SetCallbacks`, `Display::ClearCallbacks` | match | the callbacks installed and removed |
| `Display::BeginFrame` | matches | a check through the buffer |
| `Display::SelectScreen`, `Display::Entry7`, `Display::EndFrame` | match | a wrapper, a return of 1, a reset |
| `Display::Clear` | matches | the screen cleared (and the line at 510 moved to 511) |
| `Display::AllocPackets`, `Display::FreePackets` | match | the buffer allocated and freed |
| `Display::SetVSyncHook` | matches | the user's callback set |
| `Display::Flip` | matches | the frame swapped |
| `Display::DrawAreas` | matches | the entries drawn |
| `Display::DrawArea` | matches | the drawing area's two packets (group D82) |
| `Camera::SetGteMatrix` | matches | the GTE's matrix (group 4u: the camera's product as an inline) |
| `MeshQuad::Draw` | matches | a textured quad (`POLY_FT4`) |
| `Model::DrawSprite` | matches | a sprite in 3D (wave 4m: an `OPAQUE` between the scaling and the rotation) |
| `Model::DrawCopies` | matches | a mesh with lighting (chunk_52b) |
| `Model::DrawF3`, `Model::DrawF3Semi`, `Model::DrawG3`, `Model::DrawG3Semi`, `Model::DrawG4`, `Model::DrawF4` | match | chunk_52b |

## Second pass

- `Display::SetVSyncHook` matches: `EnterCriticalSection` returns a value (the syscall's), so `lib/psyq/include/psyq.h` now declares it `int`.

## Fourth pass

- `Display::Flip` (the frame: `DrawSync`, `VSync` by the mode at 0x14C,
  the frame's length in 312ths, the buffer's environments put, a callback,
  the primitives' size kept, `DrawOTag`, the buffer flipped) is parked 32
  off: the first 75 instructions match with `ok = 1` set after `DrawSync`
  and compared with as the `1` of the mode's test; the original then loads
  the primitives' end (`gPacketNext`) before their start, GCC the start.
- `Display::DrawArea` (the drawing area's two packets, 0xE3 and 0xE4, linked at
  the ordering table's last entry, offset by the buffer unless 0x15C is
  set) is parked 127 off: the original builds each global's high half
  once and keeps it (`$a3`, `$t0`, `$t1`), GCC builds it at each use.

## Group B near-misses

- `Display::DrawAreas` matched (from 51 off): the entry's four fields are read
  into locals in order before the call that takes them
  (`int a0 = e->m_00, a1 = e->m_04, a2 = e->m_08, a3 = e->m_0C;`). With
  that the system pointer's `%hi` is no longer hoisted out of the loop into
  `$s3`, the frame is the original's 0x28, and the loads come in the
  original's order.

## Group B near-misses, continued

`Display::BeginFrame` went from 29 off to 4 with the result set to 0 after the
first call (`int ok = f(...); r = 0; if (ok) r = ...;`) and the global
written first in the product (`gDrawBuffer[0] * g->m_24`). Left: the
argument's temporaries (the original loads `m_24` into `$a1` and `m_28`
into `$v0`).

## Group B large functions, third pass

`Display::BeginFrame` matches. Its last four instructions were a missing
argument: `OtBufferBase::SetPackets` takes the buffer and its size (`m_24`), and
the prototype here declared only the buffer. The `m_24` in `$a1` was the
second argument, not a temporary.

## Group 3: the mesh drawers, and chunk_52b

The functions from `MeshQuad::Draw` on draw a mesh's faces, one function per
kind of primitive. Each takes the faces (`MeshQuad`, `MeshTri`, `MeshTriG`,
`MeshQuadG`, now in `include/langimg/mesh.h`: two 16-bit point indices per
word, the colour or a pointer to the colours, flags at 0x18), the mesh's
`SVECTOR`s and a count (or, for `MeshQuad::Draw`, one quad and its colour
code). They project the points with the GTE, drop a face the GTE flags
(`0x7FC7E000`) or that faces away (unless its bit 30 is set; bit 7 then
halves its colours), and link the packet at the average depth plus a bias
from bits 11-12, kept below the table's last five entries.

- `MeshQuad::Draw` (a textured quad, `POLY_FT4`) matches in chunk_52. The
  flags' mask goes in a local set first, the packet pointer is copied for
  the `swc2`s (`s = p;`), the UVs are read into locals before they're
  stored, and the bias is computed step by step into its own variable
  before OTZ is read.
- The loops after it keep their packet tags, colour codes and
  `0xC0000000` in saved registers: `-fmove-all-movables`, which breaks
  chunk_52's matched `Display::DrawAreas`. The chunk is cut at `Model::DrawCopies`:
  **chunk_52b** (0x8007A198-0x8007B3C0, `src/langimg/chunk_52b.cpp`) has the
  flag. Its functions are this issue's.
- `Model::DrawF3` (flat triangles, `POLY_F3`), `Model::DrawF3Semi` (the same
  with a draw mode packet before each, semi-transparent), `Model::DrawG3`
  (Gouraud triangles, `POLY_G3`), `Model::DrawG3Semi` (the same with a draw
  mode), `Model::DrawG4` (Gouraud quads, `POLY_G4`) and `Model::DrawF4`
  (flat quads, `POLY_F4`) match. The buffer is checked first
  (`int used = gPacketNext - gPacketStart + 4; if (used + n * 4 < gPacketSize)`);
  each iteration loads the face's points, steps to the next face (`t =
  c++;`), runs `rtpt` without the two `nop`s (`GTE_RTPT_B`), then computes
  the next face's point pointers. The quads project points 0, 1 and 3 with
  `rtpt` and point 2 with `rtps`; one whose first three points face away
  is tested again with a second `nclip` on its last three (`opz2 >= -12`).
  Three findings:
  - **The link's macro.** With `ADD_PRIM` (a `do { } while (0)`) the
    ordering table took the depth limit's register: GCC counts the `do` as
    a loop, which weighs the operands' references. `ADD_PRIM_E`, the same
    `asm` as a statement expression, matched five of them;
    `Model::DrawG4` wants the `do`, with the entry in a local
    (`e = ot + z; ADD_PRIM(e, p);`). The permuter found both.
  - **`(flags >> 30 & 1) != 1`** for the face drawn from behind gives the
    original's `sra`/`andi`/`beqz`.
  - **`swc2` after `mfc2 $12`.** `Model::DrawG4`'s `mfc2 $t4, $24` is
    followed by `swc2 $12, ...` (GTE register 12); maspsx took that for a
    read of `$t4` and put in a `nop`. `tools/maspsx_plus.py` now reads only
    `swc2`'s base register.
- Still asm: `Model::DrawSprite` (a sprite in 3D, 247 instructions, which
  calls `MeshQuad::Draw`) and `Model::DrawCopies` (a mesh with lighting, 332
  instructions, chunk_52b's first function).

## Second wave, group 3

- **`Model::DrawSprite`** (a sprite in 3D: the model's quad drawn facing the
  camera at a matrix's position, turned by where its centre lands on the
  screen, as bright as the matrix faces the camera, nothing when it faces
  away) is written and parked, 38 off, registers only (from 213 off with
  the first draft). It saves and restores the Z scale factors, sets its
  own from the lens, projects the position with the camera's view
  matrix, then builds a rotation from the sine table scaled the way
  chunk_51's `Camera::SetView` scales the view (an inline, `ScaleRow52`, on
  a matrix whose translation is never set: the original multiplies the
  uninitialised word too) and calls `MeshQuad::Draw`. What it took:
  - the camera's inverse matrix through a pointer taken before the call
    (`ci = &c->m_20;`, the camera's register reused for it);
  - the position's difference in three statements, then the copies into
    the vector to normalise (`d.vx = ...; d.vy = ...; d.vz = ...; n.x =
    d.vx; ...`);
  - both direction vectors read into block locals before their stores
    (the second is never used);
  - the translation cleared with three `GTE_CTC2(0, n)`s (three zero
    registers, `$t2`-`$t4`), the second rotation through
    `GTE_SET_ROT_VA` (`$v1`/`$a0`);
  - the screen x's offset shifted first (`t = ofx >> 16; t = (((short)sxy
    - t) << 2) & 0xFFF;`);
  - the colour's bytes through a pointer, the brightness in a `u8`.
  Left: from the lens's scales on, the original has the camera in `$a1`,
  the numerator in `$v1` and the quotients in `$v0`, `$v1`; ours `$a2`,
  `$v0`, `$v1`/`$v0`, and the registers after it follow. A local for the
  camera or the numerator, `GTE_SET_ZSF` and the declarations' order
  don't move them.

## Third wave, group 3

- `Model::DrawSprite` from 38 to 16 off. `GTE_SET_ROT_V` is now wrapped in
  `do { } while (0)` (it was a bare `asm`), which put the camera in `$a1`,
  as in the original (`Camera::SetGteMatrix`, its other user, stays at 9). The
  lens's numerator is read into a local before the first shifted
  denominator (`num = l->m_1C << 16; h = l->m_14 << 11; z3 = num /
  ((l->m_14 << 12) + h);`). The screen x is sign-extended in a statement
  of its own (`sxy = (short)sxy;`). Left: the angle and the GTE's MAC
  registers (the original `$a1` and `$v1`/`$a0`/`$v0`, ours `$v0` and
  `$a1`/`$a0`/`$v1`) and one `MULSHIFT`'s shift count.
- `Camera::SetGteMatrix`: reading the camera after `s = &t`, a pointer to the
  translation, and `&t.t` in place of `&s->t` leave it at 9.

`Camera::SetGteMatrix` (9 off) in group 4's wave 4: the translation written
through `t` directly, a pointer to it in a local, `&c->t` in a local, the
camera in a block of its own or read at each use (46 off) don't move
the camera into `$s0`.

## Group 4, wave 4g

- `Camera::SetGteMatrix` from 9 to 5 off. The camera `c` and the translation's
  address (`&s->t`) are both local to the first branch's block, so local
  alloc orders them, by the same `floor_log2(refs) * refs / length`:
  3 references over 8 insns for the camera, 3 over 4 for the address,
  which took `$s0`. Reading the camera in a `do { } while (0)` (its set
  counts twice) makes it 4 over 9 and gives it `$s0`. Left: the first
  call's argument setup is scheduled in another order (the original has
  `$a0` in the delay slot). Statement swaps and the other placements of
  `s = &t` don't move it.

## Wave 5, group 4

- `Display::Flip` matches: the two buffer pointers read through array
  aliases (`extern u8 *gPacketNextArr[] asm("gPacketNext");`, `[0]`), which
  GCC splits (each high half in its own register, the loads through
  `%lo`) where the scalars were one `lw` macro each.
- `Display::DrawArea` with the same aliases for `gPacketNext`, `gOt`
  and `gOtBuffer` gets the original's shared high halves, and the
  ordering table's index as `int i = ... - 1; return ot + i;` (an inline)
  keeps the -1 before the scaling. Still far: the original stores the
  second packet's words before the buffer pointer (its `p[0]` at
  `8($a0)` from the old pointer), then reloads the pointer for the
  second `ADD_PRIM` though it just stored it; no source order tried gives
  both.

## Wave 6, group 4j

- `Display::DrawArea` from 127 to 104 off. The aliases for `gPacketNext`,
  `gOt` and `gOtBuffer` (`gOtArr`, `gOtBufferArr` added beside
  the scalars) give the shared high halves; the ordering table's entry
  through `OtAt52(ot, z)` keeps the `-1` before the `sll`; each colour
  word as `0xE3000000 | (y part) | (x part)` puts the y part first, as
  the original; and the first branch's second packet written as `p =
  end; p[2] = ...; end = (u8 *)(p += 2); p[1] = ...;` gives the
  original's `addu $a0, $t6; sw 8($a0); addiu $a0, 8` and its reload of
  the end for the link. Left: the original's store of the end comes after
  the second colour word and the `gOtBuffer` load (ours keeps it before
  the colour word; stored after it, GCC doesn't reload the end), and the
  registers. Stored through `*gPacketNextArr` or a cast pointer, the store
  doesn't move. The same second-packet shape in the else branch costs one.

## Wave 4, group 4k

- `Model::DrawSprite` from 16 to 6 off. The angle kept in the screen
  position's variable (`ofx >>= 16; sxy = (short)sxy; sxy = ((sxy - ofx)
  << 2) & 0xFFF;`, `t` gone) puts it in `$a1` with the screen position, as
  in the original (16 to 10). MAC1-3 read and set one register at a time
  (`GTE_MFC2(x, 25)` ... `GTE_CTC2(z, 7)`) gives their `$v1`, `$a0`, `$v0`
  (10 to 6); one `GTE_GET_MAC` with its outputs in any order doesn't.
  Left: the last `MULSHIFT`'s second temporary (`$v1` in the original,
  ours `$a3`); the row scaled through locals or `l->m_40` in one doesn't
  change it.

## Group 4, wave 4l

- `Model::DrawSprite` (6 off, unchanged): the last `MULSHIFT`'s second
  temporary is an unused asm output, so local alloc places it last, by
  the scheduling-widened lifetime (a block-local quantity's life is
  stretched by an insn each way under `INSN_SCHEDULING`): in ours every
  register to `$a2` is taken by its neighbours (the third `MULSHIFT`'s
  outputs, the rotation's address, `GTE_SET_ROT_VA`'s `$v1`/`$a0`
  clobbers), in the original `$v1` isn't. Not moved by: every order of
  `ScaleRow52`'s four statements, the third row's stores after the
  scaling, the colour's statements between the scaling and the rotation,
  a pointer to the rotation, the inputs in locals, the temporaries
  declared the other way round, an empty asm on any input, swap and
  `do { } while (0)` sweeps, and a permuter run (11000 iterations).
- `Display::DrawArea` (104 off): a permuter run found only the ordering
  table's base read once for both links of a branch (no better counted).


## Group 4, wave 4m

- `Model::DrawSprite` matches (from 6 off): `OPAQUE(k);` (match.h) between
  `ScaleRow52` and `GTE_SET_ROT_VA`. The brightness is live there and
  used after, so the asm stays; it is one more insn between the last
  `MULSHIFT` and the rotation's address and asm, so the temporary's
  widened life no longer reaches `GTE_SET_ROT_VA`'s `$v1`/`$a0`
  clobbers, and it takes `$v1`. It emits nothing and isn't a barrier for
  the scheduler (not volatile): an empty `__asm__ volatile("")` in the
  same place gave the register too but kept sched2 from moving the
  rotation's `addiu` above the translation's store (2 off). Found by
  testing which of the asm's clobbers mattered: with only `$4` clobbered
  the temporary took `$v1`.

## Group 4, wave 4n (tries, nothing kept)

- `Camera::SetGteMatrix` (5 off): `s = &t` before the camera's read (7 off), the
  first call in a `do { } while (0)` (9), `&m->t` in a local (in the
  block or before the read), `m`'s translation as a byte offset, or the
  matrix written as `t` with `s = &t` after the calls (89, the copies
  merged) leave the first call's arguments in the order they were: the
  original sets `$a1` first and puts the camera's copy to `$a0` in the
  delay slot.

## Group 4, wave 4o (tries, nothing kept)

- `Model::DrawSprite`'s `OPAQUE(k)` (an insn between the last `MULSHIFT` and
  `GTE_SET_ROT_VA`) stays. Without it: 6 off. Replacements tried, all
  worse (22 to 85 off): the byte `v = k` (or an `int` copy of `k`) moved
  before or after `GTE_SET_ROT_VA`, the colour block opened before it, the
  last row's constant stores after `ScaleRow52`, `k` unsigned.

## Group 4, wave 4q

- `Display::DrawArea` (104 off, 94 aligned): the two branches end
  differently in the original. The buffered one stores the second
  packet's end after its colour word and reloads it for the link (`lw
  $t6`); the other stores it after the colour word too but links the
  register it stored, copied (`addu $t6, $a1, $zero`), and steps that by
  8. The second branch written in the first's form (`p = D; p[2] = ...;
  D = (p += 2); p[1] = ...;`) is 105 off, 94 aligned, and it reloads;
  stored after the colour word (`p += 2; p[1] = ...; D = p;`) it takes
  the original's order without the copy, 109 off but 106 aligned (the
  registers before it move). The registers from the start (`x` and `y`
  copied into `$t2`/`$t1`, the buffer's byte in `$a1`) are unexplained.
- `Model::DrawCopies` (chunk_52b, 332 instructions) is still unwritten: it
  copies two tables into the scratchpad, sets the GTE's light and
  projection from the camera and draws each part's quads with `rtpt`,
  `rtps` and `avsz4` in a three-deep loop, spilling through `$s6` (its
  stack slots at 0x48 to 0x68 reloaded at each use).

## Group 4, wave 4r

- **`Model::DrawCopies` is compiled C** (chunk_52b, 332 instructions; written
  and parked, 28 off). The verdict: everything spilled goes through one
  register, `$s6` (saved, and used for nothing else), each stack slot
  reloaded at its use and written back (`lw $s6, 0x50($sp); addiu $s6,
  $s6, -5; sw $s6, 0x64($sp)`): GCC 2.x reload with one spill register,
  its slots in pseudo order. The draft compiled the same way (`$s5` its
  spill register at first), and the store to `gPacketNext` after the
  saved-register restores is GCC's too: sched2 runs after the epilogue
  is in place and moved the store there in the draft as well.
- What it does: it copies the mesh's parts (four points, 32 bytes each)
  and their quads' colours and UVs (16 bytes each) to the scratchpad, asks
  `Frustum::SpheresVisible` which groups of copies the camera sees (a byte each,
  after the quads), sets the projection from the camera's lens as
  `Model::DrawSprite` does, the light matrix from the view and the rotation
  from view times the model's matrix, then for each seen group and each
  part draws the part's quad (`POLY_FT4`) at each of its run of
  positions: the position less the camera's, `>> 5`, turned by the light
  matrix (`mvmva` without nops) into the GTE's translation; points 0, 1
  and 3 with `rtpt`, point 2 with `rtps`, linked at `avsz4`'s depth.
- Three findings took it from 326 off to 28:
  - **Each copy loop on its own pointer.** One `d` for both scratchpad
    loops and the visibility bytes made `d` a register for the whole
    function (226 to 103 aligned when changed). The original's slot
    0x48 gets the first loop's end, then the second's (stored in the
    first call's delay slot), and the loops step registers of their own:
    `e` for the first loop, `f = d` for the second, `d = e` and `d = f`
    after them.
  - **The position's offset in three steps.** `x = pp->vx; ... x -= cx;
    ... x >>= 5;` (the three loads, then the three subtractions, then
    the shifts) for the first position and the next ones in the loop:
    the more references give `x`, `y` and `z` the priority to take
    `$t1`, `$t0` and `$a3` before the loop's pointers (101 to 36 off,
    then 28).
  - **Locals for the values copied** (eight words, then four, then the
    quad's five), as the original loads them all before storing.
- Left: the camera's translation is read through `long *b =
  c->m_view.t;`. In the original `b` is in `c`'s `$s0`, stepped in place
  after `b[0]` was read as `0x74($s0)` (combine folding the first use).
  Here `b` is a local of its own (`$v0`). Reusing `c` for it (`c = (Camera
  *)c->m_view.t;`) steps `$s0` in place but before the first read (30
  off); a function-level pointer reused for it (`s`) gives the folded
  read but its own register. The view matrix and `r` also swap `$s1`
  and `$s2` (local-alloc ties: `rp` lives two insns shorter); the order
  of their declarations and assignments changes nothing.
- `Display::DrawArea` (chunk_52), tried and not kept: the second branch with
  its end stored after the colour word (106 aligned, as before, however
  the link's pointer is spelled); the ordering table's entry through an
  inline taking the depth first (`OtAtR52(z, ot)`, so `gOtBuffer`'s high
  half is built first as the original's: 94 aligned, 107 off), and both
  (97); the whole entry in an inline taking the `Ot52` (100 and 108).

## Group 4, wave 5

- **`Model::DrawCopies` from 28 off to 10** (try_func.py says 14: it also
  counts the four GTE words, the same in both): the camera's translation
  read with `a`'s three words first, then `b = view->t;` and `x -= b[0];
  ...`. `b` then takes `c`'s `$s0` and is set after `b[0]` is read as
  `0x74($s0)`, the original's sequence, with the subtractions in its
  order. Left: the view matrix and `r` swap `$s1` and `$s2`. Both are
  block-local pseudos with 3 uses, and sched1 puts `r`'s set after the
  call's first two argument moves, so it lives 22 insns to the view's 24
  and local alloc takes it first. A fourth use of the view (`x -=
  view->t[0];`) gives the original's registers, but reads `b[0]` through
  `$s1`. Tried, no change: the assignments' and declarations' order,
  both set inside the call's arguments, `&r` for each use of `rp`; `rp
  = &r` set before `Frustum::CullEnd`'s call also gives the original's
  registers, but sched then puts its `addiu` in that call's delay slot
  (the original's nop; 14 aligned, everything after one off).

## Group 4, wave 6

- **`Model::DrawCopies` matches** (chunk_52b's only function, so the chunk is
  done), with one workaround: the light matrix set by two asm statements
  (`SET_LIGHT_V2`, the same instructions as gte.h's `GTE_SET_LIGHT_M`).
  The last 10 instructions were the view matrix and `r` in each other's
  saved registers. The regprio dumps show why: both are block-local with
  3 uses, and sched1 puts `r`'s set after the call's first two argument
  moves, so its life is 22 insns to the view's 24 and local alloc gives
  it `$s1`. The original gives that to the view, so the view must have
  more uses there. No ordering of the C changes the lives (wave 5's
  tries), and a fourth use in C (`view->t[0]`) moves a load onto `$s1`.
  An asm split in two reads the view twice and gives it the fourth use
  without changing any instruction.

## Group 4u

- **`Camera::SetGteMatrix` matches.** The three calls (the translation through
  the camera, the camera's added, the product) as an inline taking the
  camera, the matrix and the result, `Comp52(gViewMatrix, m, &t); s =
  &t;`: the camera is the inline's parameter, so its copy to `$a0` is the
  last of the first call's arguments and goes in the delay slot, as in
  the original (5 off to 0). The camera's `do { } while (0)` isn't needed
  any more. With `s = &t` before the call, or only the first two calls in
  the inline (chunk_35's `Xform35` shape), it stays at 5.

## Group 4z (greedy sweeps, aligned ranking)

- `Display::DrawArea` from 94 to 86 aligned (103 off): `buf` read first and
  two `do`s. The original loads the buffer's end before computing the
  colour word (ours computes first); the cast form of #679
  (`*(u_long **)gPacketNextArr`), the plain global, and casts for the
  ordering table's two globals all changed nothing.

## Group 4aa (hand edits on the swept source)

- `Display::DrawArea` to 101 off, 91 aligned, 122 instructions as the
  original (103 off, 86 aligned, 124 built): the three `do`s dropped.
  Each packet's `p[0]` is stored before its `p[1]`, as the original,
  and the last `+= 8` in a block of its own let cross-jumping merge
  the two branches' tails, which the original doesn't do (two
  instructions more). On the end stored after the colour word: with
  `p += 2; p[1] = ...; gPacketNextArr[0] = (u8 *)p;` the stores come in
  the original's order, but CSE has the link take a copy of `p` where
  the original reloads the end (stored through the plain `gPacketNext`
  it reloads, but through a `$at` store; a `volatile` store, 99/92).
  Left: the registers throughout (the parameters' copies and `buf` one
  along).

## Group 4ab

- `Display::DrawArea` (91 aligned): nothing committed. The end read again
  through a `volatile` alias for the link (`u8 *q = ((u8 *volatile
  *)gPacketNextArr)[0];`, with the store after the colour word) reloads it,
  and with `gPacketNextArr[0] = q + 8` the tail is the original's, but the
  reload then stays right after the store where the original loads the
  table's two words first (85 aligned, 123 built). `do`s around any of
  the second packet's statements, alone or two at a time, change
  nothing. The registers one along come from `p`: declared outside or
  in each branch, it lives across the ADD_PRIM macro's `do` blocks and
  is global with the highest priority (12 refs), so it takes `$a1`. In
  the original, the first packet's pointer is `$t0`, after `buf`, the
  0x01000000 constant and the `%hi` register.

## Group 3ae (workarounds reviewed, none removed)

- `Model::DrawSprite`'s `OPAQUE(k)`: without it 6 off; `&r` through a local pointer (6), `v = k`
  or `pc[3] = 0x2E` moved above `GTE_SET_ROT_VA`, or the `k` clamp moved there: 64 to 172
  off. Kept.

## Group D2 (tries, nothing kept)

- `Display::DrawArea` (91 aligned): each packet's tail written as the
  original's idiom (`p = gPacketNext; p[2] = 0x01000000; gPacketNext = (u8
  *)(p += 2); p[1] = ...;`, the last step `p = gPacketNext; p += 2;
  gPacketNext = p;`) with `buf` read at the top and shifted in the branch:
  76 to 78 aligned (generated specs, 243 + 216 variants). Not committed:
  more off by position (102), and the prologue still differs. The original
  copies `x` and `y` out of `$a1`/`$a2` (to `$t2`/`$t1`) and loads
  `gDrawBuffer` into `$a1`. Ours keeps `x` in `$a1` (global alloc's `buf`
  avoids the register `x` prefers).

## Group X1: today's techniques, swept over the parked functions

A script applied each of the day's transformations (a macro's or a sweep's `do { } while (0)` as a plain block or dropped, struct-order stores, chained assignments split or joined, a global read as a one-element table or through a one-field struct alias, each local's type) one at a time to every parked function, then greedily combined the ones that helped. Here:

`Display::DrawArea`: 91 to 58 aligned with `ADD_PRIM52` a plain block (Font::DrawEditing's finding), except the first branch's second link, which keeps a `do` (written as a `do` around that one call: 58 with it, 80 with every link a block). The matched `MeshQuad::Draw`, the macro's other user, is unchanged. Left: registers.

## Group D9b

`Display::DrawArea` stays at 58 aligned. `tools/localalloc_trace.py` shows
where the first branch's registers come from. The tag constant
`0x01000000` (used twice, refs 3 over 46 halves) is local alloc's last
quantity in the block and gets `$t1`, after `gOt`'s high half (refs 4,
`$a2`) and `gOtBuffer`'s (`$t0`). The original has the constant in `$a2`
and `gOt`'s high half in `$t1`, so `y` is copied out of `$a2` (to `$t1`),
which ours doesn't do. Tried: the constant's stores in a `do { } while (0)`
(each, both, with and without the second link's `do`) and the constant in
a local. None is better (56 to 79 aligned; `p[2]`'s `do` without the
link's is 67 by position, 79 aligned).

## Group D17

`Display::DrawArea` (58 aligned): the tag constant pinned to `$a2`
(`register u32 tag asm("$6") = 0x01000000;`, for both of the first
branch's tags or only the first), `x` and `y` copied into locals at the
top, plain or pinned to the original's `$t2` and `$t1`: 58 to 66,
nothing better. The first branch's order differs beyond the registers.

## Group D29

`Display::DrawArea` 58 to 48 aligned (96 to 90 off), 6 runs out of place
(12 before), 122 built. Each branch's second packet goes through a
pointer of its own (`q`, declared beside `p` at the top). With one `p`
for both packets, `p` is a global pseudo of 12 references and the
highest priority, and takes `$t2`, the original's `x`; with two, `p`
(6 over 22) gets the original's `$t0`, the first branch's `q` its `$a0`,
and `x` is copied to `$t2` as in the original. `p` and `q` declared in
the branches (or in a block each) instead: 48 aligned but 123 built.
The second link's `do` is still needed (77 without it).

Left: `y` stays in `$a2` where the original copies it to `$t1`. Local
alloc gives `gOt`'s high half `$a2` before the tag constant (the
original has the tag in `$a2` and `gOt`'s high half in `$t1`); with the
tag pinned to `$a2` (`register u32 tag asm("$6")`, both of the first
branch's tags), `y` and `x` take `$t2`/`$t3` and the first branch's
order changes (52 aligned).

## Group D29b (tries, nothing kept)

`Display::DrawArea` (48 aligned, unchanged). `tools/regprio.py --local`
gives the first branch's block-local order: `gPacketNext`'s high half
(`$a3`, 3750), `gOt`'s (refs 4 over 46, 1739, `$a2`), `gOtBuffer`'s (4
over 48, 1667, `$t0`), `buf << 8` (`$a1`), the tag constant last (3
over 48, 625, `$t1`). The original's registers (tag `$a2`, `gOtBuffer`'s
high half `$t0`, `gOt`'s `$t1`) need the tag first and `gOtBuffer`'s
before `gOt`'s; then `y`, still live at the tag's set, can't keep `$a2`
and goes to `$t1` as in the original. The tag needs a fifth weighted
reference to pass `gOt`'s high half (`gOt`'s comes from the second
link's `do`, which weighs its use twice). Tried, all measured with
`tools/try_func.py --aligned`: a `do` around `p[0]`'s tag store, around
`q[2]`'s, around `p[1]`'s word, the tag in a local for both stores, `y`
copied to a local at the top (48 to 59, every `do` moves the branch's
schedule, 10 to 15 runs out of place); the second link's `do` widened to
start at each earlier statement of the branch, once or nested twice
(73 to 84); the second link plain with `p[1]` stored before `p[0]`, `q`'s
words the other way round, or `gOt` read through an inline taking only
the index (64 to 77).

## Group D33

`Display::DrawArea` (48 aligned), checked for chunk_65's `RenderVertex::DrawQuad`
pattern (an asm's temporaries one register off): its links' temporaries
differ, but only as a consequence of the block-local order group D29b
describes (`gOt`'s high half in `$a2` where the original has the tag
constant, `y` not copied to `$t1`); no value of the original's is held
across the asm. Nothing tried.

## Group D38 (tries, nothing kept)

`Display::DrawArea` (48 aligned, unchanged). With the tag pinned to `$a2`
for both of the first branch's tags (`register u32 tag asm("$6")`, group
D17's; 52 aligned, 123 built), the first branch's top is the original's
instruction for instruction up to the registers: `$a2` now taken, `y` is
copied out of it, but to `$t2` (`x` to `$t3`) for the original's `$t1`
(`$t2`). `tools/localalloc_trace.py` shows why: `gOt`'s high half (4
references over [40,84), 1818) is still allocated before `gOtBuffer`'s
(4 over [28,74), 1739) and takes `$t0`, so `gOtBuffer`'s gets `$t1`,
which it can't share with `y` (born at 28, before `y`'s last use in
the block); the original has them the other way round. The two high
halves' `lui`s are raised (set once) and sit right above their first
loads, so their births follow the index's dependences, not the source:
`gOt` read into a local before the link, before `p[1]`, at the top or
in a block of its own around the link, plain or pinned to `$v1` (CSE
folds the pinned copy into the asm's input, no change): 48-91 aligned.
The second link's `gPacketNext` store moved into its `do` or after
`q[1]`, `gOtBuffer` read before the store or inside the `do` (the
original loads it before the store and `gOt` after), with and without
the tag's pin: 52-79.

## Group D42 (tries, nothing kept)

`Display::DrawArea` stays at 48 aligned. `tools/localalloc_trace.py` on
the first branch: the tag (`0x01000000`, both packets' first word) is
quantity reg 99, 3 references over [6,52), so priority 1 × 3 / 46, and
`gOt`'s high half (reg 111) 4 over [40,84), 2 × 4 / 44: the high half is
allocated first and takes `$a2`, the tag gets `$t1`, and `y` (global)
keeps its incoming `$a2`. The original has the tag in `$a2` and the high
half in `$t1`, so `y` is copied to `$t1` at the top, which moves every
register after it. Pins tried: `y` copied to a local pinned to `$9`
(with `x` to `$10` or not), and those with the first branch's tag pinned
to `$6`: 63-73 aligned (the pinned sets float up, and the tag's
store reads `$t1`). The tag would need a priority above the high
half's (a fourth reference isn't enough: 2 × 4 / 46 is still lower).
One of the first branch's two links read through the plain `gOt` (so
each link has a high half of its own, with fewer references), with
`gOtBuffer` plain too or not: 59-96 aligned, and a `lui` more.

## Group D49 (tries, nothing kept)

`Display::DrawArea` (48 aligned, unchanged). #1077's check, each cached
local written as a plain read at every use: `buf` (`gDrawBufferArr[0]`
at both uses, 85), `x1` and `y1` (`x + w - 1` in place, 91 each),
together 100-107; `buf` declared in the first branch, where it's used,
53. Pins for the copies the original makes at the entry: `y` copied
into a local pinned to `$t1` (the original's), `$t2` or `$t3`, 72-74;
`x` to `$t1`-`$t3`, 63-65; both, 70; the tag pinned to `$a2` (D29's
try) 47, one better, not kept for a pin (its x and y then take
`$t2`/`$t3`).

## Group D56

`Display::DrawArea` 48 to 36 aligned (90 to 51 off by position, 3 runs out
of place), still parked.

- **Both branches' tag constants pinned**: `register u_long tag
  asm("$6") = 0x01000000;` in the first branch and `tag2` in `$a3` in
  the second, the original's registers, with each branch's two packets
  storing the pinned local. The `$a2` pin alone was 47; with the second
  branch's `$a3` as well, local alloc no longer gives the second branch's
  constant `$t1` while `y` is live there, so `y` (a global pseudo used in
  both branches) is copied to `$t1` at the entry and `x` stays in `$t2`:
  the prologue is the original's to the first packet (44). No copy of
  `y` is written: with an `OPAQUE` copy, a pinned copy or a plain one,
  the count is the same or worse (36-73).
- `DELAY_SLOT_BARRIER()` before the first branch's first link: sched1
  had put gOtBuffer's `lui` above the packet's stores, inside `p`'s life,
  so it couldn't take `$t0` after it (43).
- The first branch's second link with gOt and the packet end read into
  block-locals first (`u_long *ot = gOtArr[0]; u_long *pk = ...;`), and
  without the `do { } while (0)` it had (36, the original's 122
  instructions; with the `do` 39 and 123 built).
- Left: gOtBuffer's and gOt's high halves are `$t1`/`$t0` where the
  original has `$t0`/`$t1`, in both branches. `tools/localalloc_trace.py`:
  gOt's half has the shorter life (34 to 48 luids) and so the higher
  priority and the first pick. Reading gOtBuffer first in the second link
  (a block-local `OtBuffer *`, the entry's index first, both orders with
  the gOt local) or the same locals in the second branch: 34-43, the
  halves unchanged.

## Group D60

`Display::DrawArea` 36 to 32 aligned (51 to 46 off by position), still
parked. The first branch's second link reads only `gOt` into a
block-local; the packet end is read in place (`(u_long
*)gPacketNextArr[0]` as the link's argument) instead of through a `pk`
local. The high halves are still swapped.

- `tools/localalloc_trace.py`: in the first branch `gOt`'s half (reg
  110, 3 references over [42,86)) still goes before `gOtBuffer`'s (reg
  112, 3 over [30,76)). They tie on references, so `gOtBuffer`'s half
  needs a life no longer than `gOt`'s (it would then win on its lower
  quantity number). Both `lui`s are raised (set once) and sit right above
  their first loads, so the lives follow sched1 and not the source. Every
  order of `ot`, `pk`, an `OtBuffer *ob` and the index `z` as block-locals
  in the second link (`v.py`): 32 at best. The first link's `gOt`,
  `gOtBuffer` or index in a block-local, before or after the
  `DELAY_SLOT_BARRIER()`: 32-51.
- A `do { } while (0)` around one read in the second link (a loop weighs
  its references double, so `gOtBuffer`'s half would reach 4 and the
  first pick): around `gOtBuffer`'s, 80-81 (the loop notes are
  scheduling barriers); around `gOt`'s, 31, but the halves stay swapped
  (`gOt`'s half gets the extra weight).
- The second branch written like the first (`q = gPacketNextArr[0];
  q[2] = tag2; q += 2; q[1] = ...; gPacketNextArr[0] = (u8 *)q;`): its
  top is then the original's to the first link, high halves included
  (`$t0`/`$t1`), but CSE folds the link's packet into `q`, so the
  original's two copies (`addu $t6, $a1`, `addu $v1, $t6`) are missing
  (120 built, 49). Variants keeping a copy (`p = q;` before the link,
  `pk` locals, `q + 2` for the end): 121-122 built, 46-61.

## Group D62 (tries, nothing kept)

`Display::DrawArea` (32 aligned, unchanged). #1111's lead, the second
branch written like the first (`q[1]` stored, then `gPacketNextArr[0] =
(u8 *)q;`, then the link reading `gPacketNextArr[0]`): the original's
link packet is a copy of `q` (`addu $t6, $a1`) and the end a copy of
that (`addu $v1, $t6`); ours links `q` itself (120 built, 49). What CSE
does: the link's load is replaced by `q`, the register `q` is the class's
first, so every use of the load's pseudo becomes `q`.

- `KEEP_LIVE_G(q)` or `KEEP_LIVE(q)` after the link, before it, or after
  the end: 49-53, no copy (CSE has already substituted `q`).
- The link read through a `const` alias of `gPacketNext` (`extern u8
  *const gPacketNextC[] asm("gPacketNext");`): CSE doesn't see the store
  of `q` through it, so the link loads `gPacketNext` (`lw`, not the
  original's copy): 49-50, also with the end through the alias. (A
  non-const second alias for the store would be wrong code: CSE would
  keep the stale value for the plain name.)
- `OPAQUE` on a copy of `q` for the link (`pk = q; OPAQUE(pk);`), with
  the end from `pk` or from `gPacketNextArr[0]`: 50-52.
- `q` pinned to `$a1` (the original's) for the second packet: the first
  copy (`addu $a1, $t6`) comes out, the link still takes `q` (51). The
  link's packet pinned to `$t6` too: the copy is there but placed after
  the `gPacketNext` store, the first branch's links move to `$t7`
  (47-51).
- The high halves' lives lengthened with `KEEP_LIVE_G(gOtArr[0])` (or
  `gOtBufferArr[0]`) after a branch's second link or at its end, so the
  other half would be allocated first: the asm's operand is then the
  memory word, not a constant, and it costs instructions (123-126 built,
  39-62 aligned).

## Group D66 (tries, nothing kept)

`Display::DrawArea` (32 aligned, unchanged).

- The first link's `gOtBuffer` read into a block-local `ob` inside a `do
  { } while (0)` (after the `DELAY_SLOT_BARRIER()`, `OtAt52(gOtArr[0],
  ob->m_len + ob->m_margin - 1)`): a loop weighs its references double,
  so `gOtBuffer`'s high half wins local alloc's first pick, and the
  first branch's halves come out as the original's (`$t0` for
  `gOtBuffer`, `$t1` for `gOt`). But `ob` takes `$v1` (the original's
  `$a0`) and the loop's notes keep `gOt`'s load above the packet end's:
  35 (the `do` before the barrier) or 36. With `gOt` or the packet end
  in a block-local as well: 36 to 55; the index `z` in the `do` instead:
  38 to 40; `gOt`'s read in the `do`: 58; the second branch's first
  link written the same way: 43 to 61; a `do` around the second link's
  `gOtBuffer` read on top: 80 to 84.

## Group D68 (tries, nothing kept)

`Display::DrawArea` (32 aligned, unchanged). Read from
`tools/localalloc_trace.py` on group D66's form (`gOtBuffer`'s read in
a `do` before the barrier, 35): besides the high halves, each branch's
first link has the asm's two temporaries the wrong way round. In the
first branch the original's are `$t3`/`$t2` (`_l`/`_p`), ours
`$t2`/`$a0`; in the second the original's are `$t2`/`$a0`, ours
`$t3`/`$t2`. They are the block's last picks (one reference each), so
they take what the widened lives leave: in the original's first branch
`$a0` is taken over the asm, in ours it is free (the last value in
`$a0`, the `m_margin` load, dies six insns before). `p` and `q` are global pseudos (each is
set in both branches), so nothing global can hold `$a0` there for local
alloc.

- `p` and/or `q` declared in each branch (block-locals, so local alloc
  places them), on D66's form: 44 (`p`), 53 (both), 60 (`q`, or only
  the first branch's).
- The first branch's end stored after its colour word (`q += 2; q[1] =
  ...; gPacketNextArr[0] = (u8 *)q;`, the original's store order), the
  second link reading the packet through a `const` alias (`extern u8
  *const gPacketNextC[] asm("gPacketNext");`, so CSE doesn't take `q`)
  or the plain array, with `gOtBuffer` read into a block-local or not,
  and a `DELAY_SLOT_BARRIER()` or `KEEP_LIVE(q)` after the store or
  neither: 43 to 87 (on the current source or on D66's form).

## Group D72

`Display::DrawArea` 32 to 28 aligned (46 to 32 off by position, 8 to 4
runs out of place), still parked, 122 instructions.

- **The first link's temporaries.** In the first branch the original's
  asm temporaries are `$t3`/`$t2` (`_l`/`_p`), ours were `$t2`/`$a0`:
  they are local alloc's last picks, and `$a0` was free over the asm (the
  `m_margin` load's base died before it). The first link's `gOtBuffer`
  read into a block-local `ob` and kept live past the link with
  `KEEP_LIVE(ob)` (no instruction): `ob` keeps `$a0` across the asm, so
  `_p` takes `$t2` and `_l` `$t3`, as in the original. Without the
  `KEEP_LIVE`, `ob` changes nothing (32 aligned with it alone; with
  the second-branch change below, 46).
- **The second branch's second packet written as the first's:** `q =
  gPacketNext; q[2] = tag2; gPacketNext = q += 2; q[1] = ...;` (it was
  `q = (gPacketNext += 8); q[0] = tag2; ...`). On its own this was 28
  aligned too, but it took the position count from 42 to 32. Its first
  link's `_p` is now the original's `$a0`, and the tail's order is the
  original's. Written with the end stored after `q[1]` (D60's form):
  32, 120 built.
- `q` declared in each branch (block-locals), or a second `q2` for the
  second branch: 86. Then `q` is local, `buf` loses `$a1` and the
  prologue moves. In the original the first branch's `q` is `$a0` and
  the second's `$a1`. One global `q` here is `$t2`, the first pick in
  global alloc (12 references).
- Left: the high halves (`gOtBuffer`'s/`gOt`'s `$t1`/`$t0` in the first
  branch for the original's `$t0`/`$t1`; in the second `gPacketNext`'s
  `$a1` for `$a2` and `gOt`'s `$a2` for `$t1`, which also leaves that
  link's `_l` in `$t1` for `$t2`), `q`'s register, and the first branch's
  second-link order (the original stores `q[1]`, loads `gOtBuffer` into
  `$a2`, then stores the end).

## Group D75 (`Display::DrawArea`, 28 aligned, unchanged)

- **The copies are reload_cse's.** The original's `addu $a0, $t6,
  $zero` (the first branch's `q`) and, in the second branch, `addu $t6,
  $a1, $zero` (the second link's input as a copy of the end just
  stored) are made after reload, as chunk_69's (issue-70, group D75):
  the link's `(mem)` input is reloaded into `$t6` and reload_cse turns
  the following loads of `gPacketNext` into copies of whichever register
  holds it. The second needs the end stored after `q[1]` (no store
  through `q` after the store of the end, D60's form) and the link's
  input still a `(mem)` at reload. D60's form plain: 120 built (CSE
  gives the asm `q` itself, 32 aligned). With a `KEEP_LIVE` (of `tag2`,
  `q` or `x1`) between the store and the second link, the asm keeps its
  `(mem)` input and reload_cse makes the copy (`addu $t6, $t2, $zero`,
  121 built, 36-37 aligned), but cse1 has already folded the last `+= 8`
  into `q + 8` (`addiu $v0, $t2, 8`), where the original copies `$t6`
  and adds; a second `KEEP_LIVE` after the link doesn't stop that (37).
- The first link's `gOt` read into a local before or after `ob`: no
  change (28).

## Group D76 (`Display::DrawArea`, 28 aligned, unchanged)

The second branch's last step, as chunk_69's (issue-70, group D76):
- in D60's form (the end stored after `q[1]`, `KEEP_LIVE(tag2)` before
  the link, 36) the step is folded by cse1 here (no `do` around
  `ADD_PRIM52`, so nothing ends cse1's block): `-fno-rerun-cse-after-loop`
  and `-fno-gcse` change nothing (36-37). The link in a `do { } while
  (0)` to end cse1's block there: 52-57;
- the step as a volatile read (`*(u8 *volatile *)gPacketNextArr + 8`):
  an `lw`, 123 built, 30 (on D60's form also 30);
- the step through the plain `gPacketNext` (the chunk's other accesses
  go through the `gPacketNextArr` asm alias, so another symbol to CSE):
  an `lw` too, 124 built, 31.

## Group D82 (`Display::DrawArea`, 28 aligned to matching)

chunk_69's lever (issue-70, group D82): in each branch the second packet
is written as `q[2] = tag; q += 2; q[1] = ...;`, then the end stored
(`gPacketNextArr[0] = (u8 *)q;`, D60's order), then `OPAQUE(q);`. CSE
sees `q` set again, so the memory is no longer in `q`'s class: the
second link's input stays a `(mem)` and the last `+= 8` a load. Nothing
reads `q` after the asm, so flow deletes it before reload, and
reload_cse makes both loads copies: the second branch's `addu $t6, $a1,
$zero` (the end's register) and in both the step's `addu $v1, $t6,
$zero`. In the first branch the end's `$a0` is overwritten by `gOt`'s
load before the link, so its input stays the original's `lw $t6`.

- With `OPAQUE` in the second branch alone: its step is the copy, but
  the link takes `q`'s `$t2` directly (121 built, 32 aligned). The
  second packet's pointer as a block-local of each branch (`q1`, `q2`;
  D72's 86 without the asm): it is `$a0`/`$a1` as the original's, the
  link's `_p` takes `$a1` and reload copies the input to `$t6` (47; both
  branches 48, every register after the prologue one along).
- Then the older workarounds removed, one at a time: without
  `KEEP_LIVE(ob)` it matches. The `DELAY_SLOT_BARRIER()`, the second
  branch's `tag2` pin to `$a3` and the `ob`/`ot` block-locals of the
  first branch's links are no longer needed either (each removal and all
  of them together still match). The first branch's `tag` pin to `$a2`
  stays (without it 34 aligned).

