# The game's chunk_54: GTE drawing, a sprite facing the camera (#55)

More of chunk_53's drawing through the GTE:
- a sprite's matrix (`Spr54`, at 0x18) set to face the camera (its matrix
  at 0x14): the camera's position minus `gEnvMapLight`, normalised, two cross products with the vertical (`VecCrossFix`,
  `VecNormalize`) for the rows, the sprite's position through that
  matrix, then chunk_67's `MatMulGte` with the camera's matrix, the
  first two rows scaled by the texture's width and height (`gEnvMapTexture`'s
  corners at 0/0xA and 1/0xB) over 32, the translation set from the
  texture's centre (`EnvMap::SetMatrix`);
- the primitives from one to the end of the frame's (`gPacketNext`) given
  a colour through the GTE's depth cueing (`dpcl`, IR0 cleared, the colour
  packed in 15 bits into register 28), each primitive's length from its
  byte at 3 (`Model::ApplyColour`, parked).

Two files since the third wave: `src/langimg/chunk_54.cpp`, 0x8007D130-0x8007F000 (the drawing loops), and `src/langimg/chunk_54b.cpp`, 0x8007F000-0x8007F290 (`EnvMap::SetMatrix`, `Model::ApplyColour`).

13 functions: 5 match, 1 is parked, 7 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gModelPalette` and `gEnvMapTexture`.

## Notes

- **A callee that returns its output.** `EnvMap::SetMatrix` ignores chunk_67's
  `MatMulGte`'s result, but the callee leaves its output pointer in
  `$v0`; declared `MATRIX *` (as chunk_18's `CollPos::Move`), the code
  around the call matched, from 21 off to 6 (the permuter's find, checked
  against the callee).
- **Values computed before the stores.** The same function scales six
  shorts of the matrix and stores them after all six products (each
  shifted by 5 on its store): the products in locals first. It reads the
  texture's four corners before clearing the translation's z.
- **GTE loads and stores in C.** `Model::ApplyColour` is marked hand-written by
  splat (its `mtc2`, `lwc2`, `dpcl`, `swc2`), but it's C with
  `GTE_MTC2`, and `GTE_LWC2`, `GTE_SWC2` and `GTE_DPCL`, new in
  `include/gte.h`: the loop, the GTE sequence and its `nop`s come out as
  the original's.
- **Parked.**
  - `EnvMap::SetMatrix`: the first vector's copy (the camera's position) is
    scheduled differently: the original loads the camera pointer before
    taking the copy's address and loads `gEnvMapLight`'s address after the
    three loads (6 off).
  - `Model::ApplyColour`: registers. The original copies the primitive pointer
    to `$a2` and builds the colour in `$a0`, the pointer's argument
    register; here the colour goes to `$a1` (7 off).
- **Still asm.** `Model::DrawGT4Cell` to `Model::EnvMapUVs` (eleven functions of
  130 to 210 instructions), marked hand-written by splat: GTE code, not
  tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `Model::DrawGT4Cell` | matches | shaded textured quads by visible cell, mipmapped UVs (third wave) |
| `Model::DrawF4Cell` | matches | flat quads by visible cell (third wave) |
| `Model::DrawF3Env` | parked | flat triangles drawn twice: registers, 39 off (third wave) |
| `Model::DrawF4Env` | asm | 194 instructions (GTE) |
| `Model::DrawG3Env` | asm | 174 instructions (GTE) |
| `Model::DrawG4Env` | asm | 201 instructions (GTE) |
| `Model::DrawFT3Env` | matches | flat textured triangles drawn twice (third wave) |
| `Model::DrawFT4Env` | asm | 208 instructions (GTE) |
| `Model::DrawGT3Env` | asm | 169 instructions (GTE) |
| `Model::DrawGT4Env` | asm | 210 instructions (GTE) |
| `Model::EnvMapUVs` | asm | 183 instructions (GTE) |
| `EnvMap::SetMatrix` | matches | a sprite facing the camera |
| `Model::ApplyColour` | matches | the primitives' colours (second wave: a do { } while (0)) |

## Second pass

- `EnvMap::SetMatrix` matches with the chunk built with `-mno-split-addresses`
  (the Makefile's `langimg.chunk_54_CFLAGS`): its addresses are unsplit
  `la`s, so the scheduler can't move the `lui`s. `Model::ApplyColour` is
  unchanged by it, so the whole chunk takes the flag.

## Second wave

- `Model::ApplyColour` matches. The 24-bit colour's conversion to 15 bits ends
  in a `do { } while (0)` (the blue shifted and masked in the colour's own
  variable, then or'd into the result), as a macro's would: the permuter
  found the loop, which weighs those registers for the allocator, and with
  `c >>= 8; c &= 0x7C00;` in it every register is the original's.
- The drawing loops (`Model::DrawF3Env` to `Model::EnvMapUVs`) were tried with
  chunk_53's macros (one GTE instruction per `asm`, the statement-expression
  `ADD_PRIM`) and not kept. Notes for the next pass:
  - they draw each face twice (a flat or textured triangle and a
    semi-transparent `POLY_FT3` over it with `gEnvMapTexture`'s CLUT and page,
    the UVs from each vertex's `pad`), the depth clamp written twice (its
    test computed once);
  - the chunk takes `-fmove-all-movables` without changing `EnvMap::SetMatrix`
    or `Model::ApplyColour`, but `Model::DrawFT3Env` keeps `0x7000000` in the loop
    (`lui $t8` before its two stores) while other constants are hoisted,
    which looks like the default hoisting with its register-pressure limit;
  - `Model::DrawG3Env` sets `$s3` to `0x6000000` inside the loop although `$s3`
    holds the depth limit (`len - 5`), which the clamp then reads: no
    compiler does that, so the tag is stored by an `asm` that uses `$s3`
    without declaring it (the clamp is broken from the second face on);
  - `Model::DrawF3Env` leaves two delay slots empty that GCC fills from the
    fall-through (after the nclip sign test and the semi-transparency
    test).

## Third wave: the chunk cut, four loops

- **The chunk is cut at `EnvMap::SetMatrix`** into chunk_54b (`config/langimg.yaml`,
  the Makefile), as chunk_52 was: `EnvMap::SetMatrix` needs `-mno-split-addresses`
  (second pass), and the drawing loops need split addresses and
  `-fmove-all-movables`. With unsplit addresses GCC folds the scratchpad table's
  constant into the first test's address (`lui $at; addu; lb 8($at)`), and
  without the flag the depth's bias mask is folded away (`sll 19; sra 30`) where
  the original keeps `and` with `0xC0000000` in a saved register. chunk_54 now
  takes `-fmove-all-movables`, chunk_54b `-mno-split-addresses`; both keep
  their small globals.
- **`Model::DrawF4Cell` and `Model::DrawGT4Cell` match**: they are chunk_53's code-table
  loops (`Model::DrawFT4Cell`'s, issue-54-langimg-chunk53.md) for flat quads and
  shaded textured quads, written the same way (the face pointer a copy of the
  argument, the face's copy declared before the loop, the scratchpad through a
  pointer, the packet's copy after the flags' test); `Model::DrawGT4Cell` matched as
  first written. Its UVs are copied into the packet first and read again for
  the mipmap. `rtps` there has one `nop` before it (`GTE_RTPS_1`).
- **`Model::DrawFT3Env` matches.** Each face is drawn twice: its own `POLY_FT3` at
  `p + 8` and, linked first at the same depth, a semi-transparent `POLY_FT3` at
  `p` (code 0x26, colour 0x808080) with `gEnvMapTexture`'s CLUT and page and the UVs
  from the vertices' pad words. The depth clamp is written twice (`y = z; if (z
  >= len - 5) y = len - 6;` before each link), the test shared by CSE. With the
  flag the tag 0x7000000 stays in the loop as the original's (used twice, it is
  one pseudo). What it took: the colour word read into a variable after the
  flags (`k = f->m_18; col = f->m_08;`), the bias computed into `z` after the
  overlay's two first stores (`z = bias; ... z += oz;`), and (the permuter's
  find, 4 off to 0) the first face's indices read twice in the set-up (`a = v +
  (g->m_00 & 0xFFFF); b = v + (g->m_00 >> 16);`).
- **`Model::DrawF3Env` is parked**, 39 off in registers with every instruction in
  place (the two empty delay slots the second wave noted come out as the
  original's): flat triangles (`POLY_F3`) drawn the same way twice, a face seen
  from behind kept only when two-sided and its colour halved with bit 0x10 of
  the code set (semi-transparent) when flag 0x80 is. The original copies the
  second packet's pointer early (for its `swc2`s and the second link) and the
  first's late; GCC does the reverse whatever the statements' order. A permuter
  run was stopped early.
- Still asm: `Model::DrawF4Env`, `Model::DrawG3Env`, `Model::DrawG4Env`, `Model::DrawFT4Env`,
  `Model::DrawGT3Env`, `Model::DrawGT4Env` (the other double-drawn loops; the quads have
  the mask split around a copy, which chunk_53 gets with `OPAQUE` between the halves) and
  `Model::EnvMapUVs`.

## Fourth wave, group 4: the other double-drawn loops

All of the chunk's remaining loops are `Model::DrawFT3Env`'s and `Model::DrawF3Env`'s
pattern (the overlay's semi-transparent `POLY_FT3`/`POLY_FT4` at `p`, the
face's own packet after it, both linked at the same clamped depth), each
written from one of them:

- **`Model::DrawGT3Env` matches** (shaded textured triangles, `POLY_GT3`, the three
  colours through the face's pointer, read before the flags' test). As
  `Model::DrawFT3Env` but for the order of the hoisted constants: the
  `0x7000000`/`0x26808080` stores before the bias's `& 0xC0000000` (the flag
  hoists them in the order the loop uses them; 6 off the other way).
- **`Model::DrawG3Env` is parked, 9 off in registers** (shaded triangles,
  `POLY_G3`, three colours halved for a two-sided face from behind with flag
  0x80). Two `do { } while (0)`s (around `i = g->m_00;` and the first packet's
  `GTE_STSXY3`) put the packets' copies in the original's registers (33 to 9).
  What's left is the end: the original links the second packet through
  `p = r2` (a copy of `r`) and then steps from `r` (`addiu $a3, $t1, 0x1C`);
  GCC knows `p`, `r` and `r2` equal there and steps from `p` (`addiu $a3, $a3,
  0x1C`), with `r2`'s copy turned into `r`'s. No placement of the copies, no
  `p += 7`/`r2 + 7`, no identity inline, and linking `q` instead of `p` changes
  it (sweep `edits`); a permuter run found nothing.
- **`Model::DrawGT4Env` is parked, 16 off in registers** (`POLY_GT4`, four colours):
  the same end (`p = r + 13` from `r`), and the three copies one register over.
- **`Model::DrawF4Env` (`POLY_F4`), `Model::DrawG4Env` (`POLY_G4`) and `Model::DrawFT4Env`
  (`POLY_FT4`) are parked as first drafts** (131, 74 and 169 off): the
  instructions are the original's but the registers aren't. The original
  spills more (`len - 5`, the CLUT, the page, the first nclip's result) and
  rebuilds the tags in the spill register (`lui $s6` before each use); it keeps
  three copies of the second packet's pointer in `Model::DrawFT4Env`. A permuter
  run on `Model::DrawFT4Env` (545 to 120) only added a copy of `p` for the first
  link.

The copies are the lead for all five (and `Model::DrawF3Env`): whatever makes the
original keep `r2` apart from `r` to the end is likely the same in each.

## Fourth wave, second PR: `-fno-gcse`, chunk_54c

The end the first PR left (the original steps to the next packet from `r`
after `p = r2`) is egcs's global CSE: with `-fno-gcse` GCC keeps `r2` apart
from `r` as the original does. `Model::DrawGT4Cell` and `Model::DrawF4Cell` change with
the flag, so **the chunk is cut at `Model::DrawF3Env` into chunk_54c**
(`-fmove-all-movables -fno-gcse`; `config/langimg.yaml`, the Makefile), which
holds `Model::DrawF3Env` to `Model::EnvMapUVs`. All six double-drawn loops match:

- `Model::DrawGT4Env` and `Model::DrawG4Env`: with the flag alone.
- `Model::DrawFT4Env`: 169 off to 4 with the flag; the CLUT read after the page
  (`u16 tp = ...; u16 clut = ...;`), a statement swap, gave the rest. Its
  three copies of the second packet's pointer (`r`, `r2` for the second link,
  `r3` for the `swc2`s) are all needed.
- `Model::DrawF4Env`: 131 off to 34 with the flag; `q = p; r = p + 10; r2 = r;`
  inside the pads' block (in that order, as `Model::DrawFT4Env`'s), the depth's
  bias in a local of its own (`z = bz + oz`, as `Model::DrawF3Env`) and the pads
  stored in packet order gave the rest.
- `Model::DrawF3Env` and `Model::DrawG3Env`: 4 off with the flag (the pads in `$v0`,
  `$v1`, `$a0` where the original skips `$v1`); the face's first word read
  twice in the set-up (`v + (g->m_00 & 0xFFFF)`, `v + (g->m_00 >> 16)`, as
  `Model::DrawFT3Env`) instead of through `i` frees `$v1` for `i` in the loop.
  `Model::DrawG3Env`'s two `do { } while (0)`s from the first PR aren't needed
  with the flag.

Still asm in chunk_54c: `Model::EnvMapUVs` (the GTE colour loop chunk_53's
`Model::DrawCells` calls).

## Fourth wave, third PR: `Model::EnvMapUVs`, chunk_54b moved

**`Model::EnvMapUVs` matches** (the last of chunk_54c's asm), and it takes
chunk_54b's flags: `EnvMap::SetMatrix`'s sprite matrix (the camera's direction
crossed with up, through the overlay's texture corners) made the GTE's light
colour matrix (`$16`-`$20`, `GTE_SET_LCM_V`), the corners' sums the background
colour, then each vertex's packed normal (three signed bytes, `<< 2`) through
`cc`, the colour stored in the vertex's pad. Under chunk_54c's flags it stays
16 off (6 with the `do { } while (0)` below); with `-mno-split-addresses` it
matches, so **chunk_54b now starts at `Model::EnvMapUVs`** (`config/langimg.yaml`).
What it took:

- the normal's bytes masked first and shifted after, in statements of their
  own (`x = k << 24; y = (k << 16) & 0xFF000000; ...; x >>= 22; ...`), and
  set in one asm (`GTE_SET_IR`): written `(int)(k << 24) >> 22` each, the
  shifts interleave;
- the matrix and its translation through pointers (`rp = &r; tp = (Vec54
  *)r.t;`), as `EnvMap::SetMatrix`;
- `MatMulGte(e, rp)` in a `do { } while (0)` (a sweep's find; without it
  `rp` and `tp` swap `$s0` and `$s1`, 10 off).
