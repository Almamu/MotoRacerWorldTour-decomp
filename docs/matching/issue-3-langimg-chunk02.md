# The game's chunk_02: 2D items, names, objects (#3)

The chunk mixes code from two compilers, and it took finding that out to
get anywhere: the classes (`CName`, `Cobjet`) match only with GCC 2.95.2,
and the plain functions around them only with GCC 2.91.66. The chunk was
cut in three:

| Chunk | What | Where | Settings |
|---|---|---|---|
| `src/langimg/chunk_02.cpp` | the 2D item lists (quads, sprites) | 0x80015798-0x80015EAC | GCC 2.91.66, `-G8`, split addresses, no small externs (`langimg.chunk_02_*`) |
| `src/langimg/chunk_02a.cpp` | C++: `CName`, `CNamed`, `Cobjet`'s constructor, destructor, `Init` | 0x80015EAC-0x80016144 | the game's (2.95.2, `-G8`) |
| `src/langimg/chunk_02b.cpp` | the objects' helpers | 0x80016144-0x800168A8 | GCC 2.91.66, `-G8`, divisions without checks, `--small-externs` (`langimg.chunk_02b_*`) |
| `src/langimg/chunk_02c.cpp` | the angle cache's write (cut in group 1i) | 0x800168A8-0x80016914 | as chunk_02b, with split addresses |
| `src/langimg/chunk_02d.cpp` | the rest of chunk_02b, the scene tree's draw (cut in group 1i) | 0x80016914-0x800177E8 | as chunk_02b |

3 + 9 + 22 functions: 27 match, 7 are parked.

**Revised in #4** ([issue-4-langimg-chunk03.md](issue-4-langimg-chunk03.md)):
the 2.91.66 code isn't C. It allocates with `new[]` and calls `Cobjet`'s
constructor, and `CName::Equals` takes the arguments chunk_03 passes it, so
it's C++ built with the other compiler, and called "the 2.91.66 code"
below. And chunk_02 is built as chunk_03 is: `-G8` with split addresses,
small externs limited (here to none). Everything matched still matches,
and `FaceSetTexturePage`'s table addresses (`la` + `addu`) now do.

## How the settings were found

1. **Two compilers.** `CName::Equals` matches with 2.95.2 only, and
   `CobjetAngles::Cached`, `Cobjet::SetTop`, `Cobjet::CountNext` with 2.91.66 only.
   The C++ part lies between 0x80015EAC and 0x80016144, so the chunk was
   cut there (docs/libraries.md, "Moving a chunk into a library", for the
   steps; the chunks stay in `src/`, being the game's own code).
2. **`-G0` before the classes** (first found; revised in #4).
   `UiListResolve` reads its globals with `lui`; it matches with 2.91.66
   and `-G0`, and as well with `-G8` once no extern is taken as small.
3. **chunk_02b's assembler.** Its divisions are bare `div`/`mflo`, as in
   the sound engine (`--div-no-checks`, `CobjetList::ScaleModels`). It reaches two
   small globals through `$gp` (`gCobjetAngleLast`, `gCobjetMatrixDepth`) and the
   others, also in `.sdata`, with `lui`: the assembler only knew the sizes
   of the variables the file defined. `--small-externs=gCobjetAngleLast,gCobjetMatrixDepth`
   (tools/maspsx_plus.py) limits the small externs to those two; the
   data isn't split by file yet (#101).

## chunk_02: 2D items

A `UiList` holds `UiItem`s (kind 0 a flat quad, 1 a gouraud quad, 2 a
sprite) and the list's size, for its alignment. A sprite's `id` is the
texture's block until `UiListResolve` resolves it to the address of its
`UiTexture` (UVs, CLUT, texture page).

| Function | State | Notes |
|---|---|---|
| `UiListDraw` | matches | draws a list: GPU packets, linked in by a hand-written `addPrim` (group 1p) |
| `UiListResolve` | matches | loop-local constants (`two`, `magic`, `one`) |
| `FaceSetTexturePage` | matched | the first table declared as a scalar and indexed by bytes; the second's address taken first (group 1i) |

- **`addPrim` in assembly.** The original links each packet into the
  ordering table with `lwl`, `sll`, `swl`, `swl` on the 24-bit links.
  PsyQ's `addPrim` (bitfields of `P_TAG`) compiles to masks with every
  compiler here; four instructions with registers GCC picks are an `asm`
  statement (`ADD_PRIM`).
- **`UiListDraw`** is 337 instructions off. The original holds all its
  constants (`1` for the switch, the packets' tags, `0xE1000200`, the
  colour mask, both sprite codes) in saved registers for the whole loop.
  The loop-local constants that matched `UiListResolve` bring five of
  the eight out; the switch's `1` and the sprite codes stay in the loop.
  An explicit decision tree comparing with `one` got closer (299) and was
  not kept. The item's fields are read into locals before the first store,
  as the original does.
- **Group 1p: matches** (163 aligned to 0).
  - All six links as `ADD_PRIM_E` (125 aligned; any one or two back to
    `ADD_PRIM` is worse).
  - The loop dump (`--cflags=-dL`) showed all ten constants hoisted, `1`
    and `2` included: what differed was global alloc
    (`tools/regprio.py`). Reload took two spill registers (`$s3`, `$s4`)
    where the original takes one, so two of the hoisted constants lost
    their registers. The second came from the sprite's clamp: `OT_Z(1)`
    as a macro folds the constant into both arms (`ot + 4` or `ot + (len
    - 1) * 4`). The original sets `z = 1`, sets it again to `len - 1`
    when out of range, then shifts it (`addiu $a0, $zero, 1; slt; bnez;
    sll $a0, $a0, 2` in the delay slot). An inline taking `z` with an
    `if (z >= len) z = len - 1;` (`OT_Z02`) gives that, at both links:
    58 aligned. The `?:` form of the inline was 116, chunk_55's `len > z
    ? z : len - 1` 105.
  - The gradient quad's colours (`p[3]`, `p[5]`, `p[7]`) before its
    corners: 28.
  - The sprite's mode packet through a pointer of its own (`u_long *q =
    (u_long *)gPacketNext;` in a block, not `p` reassigned): 10.
  - The sprite's words in the order `p[3]` (uv and clut), `p[4]` (size),
    `p[2]` (position): 0.

## chunk_02a: names and objects

`CName` (a heap-copied string), `CNamed` (an object with a name) and
`Cobjet`'s constructor and destructor match. `Cobjet::Init` is parked:
the original sets the matrix row by row and stores `m_38` and `m_3C`
twice, and GCC drops the first pair.

Group 1n: `Cobjet::Init` matches, with a workaround. Its pairs of zeros
in rows 1 and 2 are chained the other way round (`m[1][0] = m[1][2] =
0`: the inner one, `m[1][2]`, is stored first, as in the original's
`0xA` before `0x6`). That alone also gives the original's scheduling of
the whole matrix (26 off to 15, the `-1` then in `$v0`). The first
`m_38`/`m_3C` pair is the dead store flow's life analysis deletes (it
walks the block backwards and drops a store to an address stored again
later with no read between). Here it is kept with `volatile` stores
(`*(short *volatile *)&m_38 = 0;`), and the function matches. Through a
pointer to `m_38` (CSE folds its offset-0 store back onto `this`) it was
still dropped. chunk_02a is done.

## chunk_02b: the objects' helpers

| Function | State | Notes |
|---|---|---|
| `Cobjet::SetLods` | matches | variadic: PsyQ's `stdarg.h`; the second loop as a `goto` |
| `Cobjet::SetMatrix`, `Cobjet::UseOwnMatrix` | match | |
| `Cobjet::SetRotationXYZ`, `Cobjet::SetRotationXZY`, `Cobjet::SetRotationZYX` | match | the rotation setters (the inline-helpers pass, below) |
| `Cobjet::GetPosition` | matched | the original moves `o` to `$a2`: an `if` with two identical arms (group 1h) |
| `Cobjet::GetAngles` | matches | locals declared `b`, then `a`, for their stack slots |
| `CobjetAngles::Clear`, `CobjetAngles::Cached` | match | the angle cache |
| `CobjetAngles::Cache` | matched | in chunk_02c, with split addresses; the angle table as a scalar alias (group 1i) |
| `Cobjet::SetAngles` ... `Cobjet::RotateZ` | match | empty |
| `Cobjet::SetTop`, `Cobjet::CountNext` | match | |
| `CobjetModel::DrawModel` | matches | draw at a level of detail |
| `CobjetModel::DrawPrim` | matches | a point projected with the GTE; the ZSF and translation one `ctc2` at a time (group 1aa) |
| `CobjetModel::DrawTree` | matches | the scene tree's draw (group 1q) |
| `CobjetList::ScaleModels`, `CobjetList::FindTops` | match | |

- **Variadic, PsyQ's way.** `Cobjet::SetLods` takes the part numbers as
  `...`. With GCC's own `stdarg.h` (`__builtin_next_arg`) the named
  arguments weren't kept in their stack slots; `include/stdarg.h` is
  PsyQ's, from the last named argument's address. Its second loop tests
  `j < n` at the top and `m_3D == -1` at the bottom, which only a `goto`
  gave (a `while`, a `for` with both tests and a `do` were each 27 to 48
  off), with `j = 0` and `n`'s load before `m_3D = -1`.
- **`CobjetList::ScaleModels`.** `if (o->m_38 && o->m_3C > 0)` before the loop
  over the parts had one test too many: the `for` loop's own entry test is
  the original's only one.
- **`CobjetList::FindTops`.** Two `do`/`while (--n)` loops over the list, each
  element read into one shared `Cobjet *o`.
- **`CobjetModel::DrawModel`** (was 20 off; it matches since the near-misses pass, below). The distance is an inline
  (`CameraLod`), and that made the global PRE (egcs's GCSE) move `m_3C`'s
  load the way the original has it: one `lbu` before the branch, reloaded
  in the branch with the call. Then: `m = x; if (m < y) m = y;` for the
  maximum, the result passed through a variable, `d = n >= 2 ? CameraLod(&pos)
  : 0; lod = d;` (the permuter's idea), the scale `(m_14 << 13) + (m_14 <<
  12)` (written `* 0x3000` GCC multiplies by 3 first), and
  `gEnvMapTexture = o->m_54;` before `gEnvMapIndex = -1;`, since the original
  reads `m_54` before either store. Left: the sum and the lens fields in
  other registers.
- **`CobjetModel::DrawPrim`** projects a triangle and a point with the GTE.
  `include/gte.h` has the moves: one instruction per `asm` statement where
  GCC chooses the registers (`GTE_CTC2`, `GTE_MFC2`, ...), sequences where
  the original's registers are fixed (`GTE_SET_ROT` through `$a1`/`$a2`),
  and the constants as plain `GTE_MTC2(0, n)`s (group 1ac; before, a
  `register int r asm("$9")`).
  `mfc2`/`cfc2` get a load's delay in maspsx_plus (the original has a
  `nop` after `mfc2 $v0, $24` before the `blez` that reads it). The
  transformed vector goes into the matrix's own `t` (`rot.t`), as in the
  rotation setters. The original's copy of `prim` in `$a2` came with the
  texture page tested twice and the prim read again (found on
  `Cobjet2dVFonts::Draw` in #4): 94 to 42 off. Left: the matrix and the camera
  in each other's saved registers.
- **`CobjetModel::DrawTree`** walks the object tree: each matrix composed onto the
  matrix stack (`gCobjetMatrixStack[depth]`) with its parent's, or the camera's for
  an object attached to the camera (flag 0x20000), the object drawn as its
  flags say (0x40 a projected sprite, 0x20 with 0x200000/0x400/0x8000000
  models in camera space, otherwise a model at a level of detail), then its
  next sibling and its first child (flag 0x1000: the child's matrix
  borrowed for the call and restored). Its blocks' locals share stack
  slots as in the original.

### Stack addresses (open)

The rotation setters (`Cobjet::SetRotationXYZ`, `Cobjet::SetRotationXZY`, `Cobjet::SetRotationZYX`)
and `CobjetModel::DrawTree` pass the addresses of their locals to several calls.
The original computes each address anew for each call (`addiu $a0, $sp,
0x20`); GCC keeps them in saved registers, so its frame, its saved
registers and everything after differ. Only one address is kept in the
original (`tmp.t` in `Cobjet::SetRotationXYZ`, `&rot` in `CobjetModel::DrawPrim`).

GCC rematerializes a local's address only when the local is the first
one in the frame (its address is the frame pointer itself); every other
local's address it keeps in a register. Tried without change: 2.7.2,
2.8.0, 2.8.1, 2.91.66 and 2.95.2, `cc1` and `cc1plus`, `-O1`,
`-fno-gcse`, the CSE and register options, `-fforce-addr`, the vectors
in separate blocks, one array or struct of matrices. A permuter run kept
the code only by giving two matrices one variable.

## What went wrong on the way

- **`try_func --gcc`** takes the version (`2.91.66`), not the directory
  name (`2.91.66-psx`): with the latter it failed with a Python error
  that read like a missing source file.
- **`cc1` doesn't preprocess.** Testing a macro with `cc1` alone compiled
  it as a call; pipe through the compiler's `cpp`.

## Stack-address pass

The rotation setters are written with the body as an inline function called
from the real one (code inlined from an `inline` function computes each
stack address anew for every call, as the original's), the rotations through
`RotX02b`/`RotY02b`/`RotZ02b` (an `int` angle, the original's `lh`; the
vector by pointer) and `tmp`'s translation through an inline accessor,
`MatTrans02b(&tmp)`, which keeps it in `$s0`: `Cobjet::SetRotationXYZ` and
`Cobjet::SetRotationXZY` from 131 to 22 off (the position's copy at the end
scheduled otherwise), `Cobjet::SetRotationZYX` from 111 to 101 (its first local's
address, the frame register here, is kept in `$s0` in the original).
`CobjetModel::DrawTree`'s two matrix products through `CompMatrixTo02b` took it from
461 to 423 off. docs/matching_techniques.md, "Stack addresses kept or
recomputed: inline functions".

## Inline-helpers pass

The rotation setters match with only the rotation in an inline function,
the rest in the real one: the position's copy (`SetTrans02b(o->m_matp,
&cur)`) then reads `cur` through a pointer as the original does, which it
didn't when the copy too was inside the inline function.
- `Cobjet::SetRotationXYZ` and `Cobjet::SetRotationXZY`: `RotXYZ02b`/`RotXZY02b(o, rot)`,
  their matrices the inline function's locals (each address computed anew
  for each call), `tmp`'s translation through `MatTrans02b`; `cur` stays
  the real function's (the frame's first local).
- `Cobjet::SetRotationZYX`: `mx`, the frame's first local, is the real function's
  and passed in (`RotZYX02b(o, rot, &mx)`): as a parameter its address is
  kept in `$s0` and its translation cleared through it, as in the
  original; the other matrices are the inline function's.

`CobjetModel::DrawTree` stays parked: its frame is 0x10 bigger in the original,
its blocks' locals at other offsets (the products' matrix and the camera's
vectors at 0x10 and 0x20, the saved child matrix at 0x30). Its parent matrix copied into a
local takes it from 425 to 389 off, not kept.

## Near-misses pass

- **`CobjetModel::DrawModel` matches** (20 off before): the level of detail's
  divisor is the lens value times 0x3000, and the original's
  `(x << 13) + (x << 12)` comes from `(l->m_14 << 12) * 3` (GCC expands the
  `* 3`). Written as the two shifts the registers around it differed;
  as `* 0x3000` GCC expands it as `(x * 3) << 12`.

## Wave 5, group 1c: `FaceSetTexturePage` (still 10 off)

The permuter (score 460 to 125) found that the register for `v` follows
the return type: with `v0` and `v1` the return pair (`long long`), `v`
takes `$v1` as in the original. The same change in the chunk itself
doesn't move it (still 10 off), so the permuter's compile differs from
the chunk's there. Testing `p->unk12` each time instead of a local puts
the first part in `$v1`, but then the index reloads it (22 off). Tables
through locals, `int v` and a `switch` were worse.

## Group 1h: `Cobjet::GetPosition` matches

The original copies `o` from `$a0` to `$a2` and uses `$a0` for the
second field. In a function of one block `o`'s pseudo is local and tied
to `$a0`; a parameter copy (`Cobjet *p = o;`), temporaries, a `do { }
while (0)`, labels and an inline didn't change that. The permuter (score
165 to 0 in under a minute) found the same three statements in both arms
of `if (o->m_matp)`: the jump pass merges the arms and the test goes
with them, but flow had already seen two blocks, so `o` is a global
pseudo and global alloc gives it `$a2` (the locals took `$v0`, `$a0`,
`$v1` first). `if (o)` with the same arms was 8 off, `if (o->m_04 &
0x40000)` 16 (its load stays).

`CobjetAngles::Cache` (still parked): with `-msplit-addresses` it builds 27
instructions (12 off, the `lui` scheduled before the index's load), but
the chunk's `Cobjet::SetLods` stops matching with split addresses, so the
chunk stays unsplit.

## Group 1i: chunk_02b cut, `CobjetAngles::Cache` matches

Compiled both ways (the chunk's object with and without
`-msplit-addresses`, disassembled and compared function by function),
only `CobjetAngles::Clear` and `CobjetAngles::Cached` change with split addresses, on
either side of `CobjetAngles::Cache` (`Cobjet::SetLods` doesn't, the earlier note
was wrong). So the chunk is cut as chunk_12 was: chunk_02b keeps
0x80016144-0x800168A8, chunk_02c holds `CobjetAngles::Cache` alone with split
addresses, chunk_02d goes on from `CobjetAngles::Cached` as chunk_02b is built
(the parked `CobjetModel::DrawPrim` and `CobjetModel::DrawTree` move there; neither gets
closer with split addresses).

In chunk_02c, from 12 off: the permuter (score 135 to 60) put the second
table's pointer before the copy (`p = &gCobjetAngleObjectList[i]; gCobjetAngles[i] = *v;
*p = o;`), which left the copy's `lui` scheduled above the index's `lw`
(2 off). The angle table as a scalar, `extern SVECTOR D_800CA780s
asm("gCobjetAngles");` written `(&D_800CA780s)[i] = *v`, puts it after, as
the original (an 8-byte object's address is one `la`: matching
techniques, "Why the scalar declaration works").

## Group 1i: `FaceSetTexturePage` matches

From 10 off, two things. The index table declared as its first entry
(`extern int gFaceTextures;`) and read by bytes, `*(int *)((u8 *)&gFaceTextures
+ (v << 2))`: the index's shift then comes before the table's `la`, as
the original's, and `v` takes `$v1` (5 off). Then the object table's
address in a local before that read (`u8 **tab = gVrmTable;` then
`tab[i]`), which schedules its `lui` first, into the range test's delay
slot. Read in one expression, or by bytes too, it stayed after.

## Wave 9, group 1m: `CobjetModel::DrawPrim` (still 42 off, 40 aligned)

`m` and the camera are local-alloc pseudos (block 0 runs to the first
test), so their saved registers go by local priority: the camera (4
refs over 9 insns, 8889) before `m` (4 over 36, 2222), where the original
has `m` in `$s0` and the camera in `$s1`, each then reused for `a = m->t`
and `b = c->m_view.t` (here `b` takes `$v0`). Reading the lens through
the camera again (`c = gCamera; l = c->m_lens;`) lengthens its life:
`m` gets `$s0`, but the camera drops to `$s3` (49 aligned). Also tried:
`a`/`b` before the call or in the other order, the subtraction in an
inline (taking the vectors or the matrices), `m` itself reused for `a`,
the call through an inline: 39 to 53.

## Group 1p: chunk_02d's `CobjetModel::DrawTree` (423 to 265 off, 190 to 103 aligned)

- **The camera-attached position through an inline** (`CamPos02b(pp, o)`:
  the camera, the vector `v` and the three calls in the inline, the
  position through a pointer local `pp = &pos` in the caller's block): the
  original recomputes `&v` at each call and keeps `&pos` in `$s0`, as the
  "stack addresses kept or recomputed" rule predicts. Copied into the
  matrix through locals (`x = pp->vx; ...`), not as a struct: `vx` at its
  stack offset, `vy`/`vz` through the pointer. 116 aligned, and the saved
  registers now match (`o` in `$s4`, `flags` in `$s3`, `mat` in `$s2`).
- **`draw = 0` once after both arms** (the original's join has it):
  103; `flags |= 0x12` stays in the camera arm.
- **`vis` set by an `if`** (`if (!(flags & 0x2000000)) vis = 1;`): the
  original's `sltiu`, where `vis = !(...)` gave `srl`/`xori`/`andi`.
- Left: the frame. The original's is 0x88 (locals 0x10-0x5B): 0x10-0x2F
  shared by the matrix products' temporary, the camera's vectors and the
  child block's offset vector (0x20), then the child block's saved matrix
  at 0x30 and its position at 0x50; here the saved matrix takes 0x10. The
  draw branches' copies of the translation into the camera's `m_A0`/`m_C0`
  (loaded into `$v0`/`$a1`/`$a0`, stored to `pos`, read back through a
  pointer in `$v1` and stored through `&gCamera->m_A0` plus 0x14) were
  worse (114 to 120) written field by field, through locals or through an
  inline `SetT02b(&gCamera->m_A0, pp)`, though the block itself came
  closer: try them again once the frame matches.

## Group 1q: chunk_02d's `CobjetModel::DrawTree` matches (103 aligned to 0)

- **The frame.** The original's draw vector (0x10) and the child's offset
  vector (0x20) are one pair of `Vector3`s declared after the matrix is
  set up (`Vector3 tpos; Vector3 v;` in the `if (!o->m_46)` block, before
  the draw): the slots 0x10-0x2F, freed by the matrix products and the
  camera's vectors, are then held, and the child block's saved matrix and
  position go to 0x30 and 0x50. The draw branches' two copies and the
  `m_pos` copy use `tpos`; the child block's `v` is the same `v`. With the
  child block in an inline instead (one frame for its three locals) the
  frame was 0x10 too big; a nested inline for the offset vector put it
  above them.
- **The copies.** Each of the three copies of the translation (into
  `m_C0`, `m_A0` and `m_pos`) is the three words read into locals and
  stored into `tpos` by name, then copied through an inline taking
  pointers that reads into locals first (`TSet02d`, `VSet02d`); the
  offset vector into the sibling's translation through `TSet02d(g->m_matp,
  &v)`, and the position read back after the call through
  `VSet02d(&pos, (Vector3 *)child->m_matp->t)` (the one before the call
  stays a struct copy). With these the saved registers of `parent` and
  `hidden` also came right, and it matched.

## Group 1r: `CobjetModel::DrawPrim` (still 40 aligned)

A `tools/sweep.py dowhile` run: the best is `zsf4`'s division in a `do {
} while (0)` (39 aligned, 4 runs), and around `a = m->t` or `b =
c->m_view.t` (to weigh `m` above the camera in local alloc) it is 39 too.
Under `-fno-expensive-optimizations` it is 37 (the group's flag sweep).


## Group 1x: greedy sweeps (aligned ranking)

`tools/sweep.py greedy NAME --keep DIR` on every parked function, each
kept rewrite read against the original (all swaps here are of adjacent
stores or loads with no call between them).

- `CobjetModel::DrawPrim`: 40 to 22 aligned (42 to 94 by position): `do { }
  while (0)` around `a = m->t` and `GTE_SET_ZSF`, `y = a[1]; y -= b[1];`
  split, and `tz` read before `ty`.

## Group 1y: hand edits on the swept source

- `CobjetModel::DrawPrim`: 22 to 17 aligned, 94 to 22 by position (126
  instructions again). The sweep's `do` around `GTE_SET_ZSF` added the
  extra one: the translation's first read was shifted straight after its
  load (a nop), where the original loads all three, then shifts. With the
  three reads inside that `do` (after the ctc2s), the loads come first.
  Writing the 1.5 half of the Z scale as a variable of its own, as
  chunk_52b's matched `Model::DrawCopies` does (`h = l->m_14 << 14;
  zsf3 = num / ((l->m_14 << 15) + h)`), gives the lens the original's
  `$v0` and its shifts their order. Dropping the sweep's other `do`
  (`a = m->t`) or its `y` split costs 9-10. Left: the difference's two
  vectors (the original reads `a[0]` through `m` and then reuses `m`'s and
  `c`'s saved registers for the pointers) and `tx` in `$a3` (the original's
  `$a0`); `tx`'s order among the three, a `do` of its own or the
  translation passed inline don't move it.

## Group 1z: `CobjetModel::DrawPrim` (22 to 7 off, 17 to 5 aligned)

- The difference written as the original reads it: `long x = m->t[0];`
  first, then `a = m->t;`, `x -= c->m_view.t[0];`, `b = c->m_view.t;`, and
  the other two words read into `y` and `z` and subtracted in place. The
  first word read through `m` before the pointer is taken lets `a` take
  `m`'s `$s0` (`addiu $s0, $s0, 0x14`) and `b` `c`'s `$s1`, and the whole
  difference then matches. The same three statements as `d[i] = a[i] -
  b[i]` (or with `x` subtracted at once) give 25 aligned.
- Left: `tx` in `$a3` (the original's `$a0`). It is a local of the one
  block (`-dl`: "used 3 times across 7 insns in block 0"), `$a0` is free
  over its life, and local alloc still takes `$a3`; the three reads' six
  orders, the reads outside the `do`, through `rp`, shifted after the `do`
  or as the difference's own variables don't fix it (5-32 aligned).

## Group 1aa: `CobjetModel::DrawPrim` matches (7 off, 5 aligned, to 0)

- `tx` in `$a3` was local alloc's widened lives ("An insn between two
  neighbours"). In sched1's order (the `.lreg` chain) the second Z-scale
  division (`l->m_14 << 16` in `$a0`, dying at the `div`), the
  `GTE_SET_ZSF` asm and `tx`'s load follow one another. Allocated with its
  life one insn longer at each end, the shift's `$a0` reaches the asm, and
  so does `tx`'s, so `tx`'s first try (the widened one) skips `$a0` and
  finds `$a3` free; the exact-life retry never runs. Clobbering `$7` next
  to it gave `$t0`, not `$a0`, which is what showed `$a0` was taken over
  `tx`'s whole widened life. An empty `__asm__ volatile("")` after the
  ZSF gave `$a0` (one insn more between them).
- The plain C for that: the ZSF as two `GTE_CTC2`s (`ctc2 zsf3, $29`;
  `ctc2 zsf4, $30`). Then `tx`'s widened life reaches only the second one
  (`zsf4`'s `$v1`). With the translation also written one `ctc2` at a time
  (`GTE_CTC2(tx, 5)` ... `(tz, 7)`), `ty` dies before `tz`. The reads can
  then be in the source order (x, y, z) and keep `$v0` and `$v1` as the
  original has them. The `do { } while (0)` around the ZSF and the reads
  is no longer needed. Matches.

## Group 1ac: `CobjetModel::DrawPrim` without its register pin

The vertices' constants written as constants (`GTE_MTC2(0xFF00FF00, 0)`,
`GTE_MTC2(0, 1)`, ... and `GTE_MTC2(0, 0)`, `GTE_MTC2(0, 1)` in the
`opz > 0` block) match as well, with no `register int r asm("$9")`: CSE
makes all the 0s one value that stays live into the block, as the
original's `$t1`. The same with a variable set to 0 for them (once at the
top, or again in the block), or the pin just dropped, is 8-12 aligned
(the 0 in `$a2`, the prim's copy then in `$t0`).
