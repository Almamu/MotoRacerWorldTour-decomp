# The game's chunk_30: the race's cameras (#31)

The race's cameras (`Cam30` at the race's 0x43C, a matrix and a position at
0xF8), each following the bike its racer index at 0x470 picks through the
run's 0x1E24, when that bike is of kind 1 in the race:
- the camera's matrix from the bike's model's angles at 0x70 and the value
  at 0x15A (through chunk_17's `Cockpit::Angles`), its translation cleared,
  its position the model's at 0x64 plus a vector (0, 0x1000, 0) turned by
  a second matrix (`CModuleMr3::CameraEyeView`);
- the camera along the race's path at 0x45C: its position the path's at
  0xC, a turn about y by the path's angle at 0x68 and one about z
  interpolated between the path's values at 0x72 and 0x74 by that angle,
  both built inline from the sine table `rcossin_tbl`, then
  `Frustum::SetView` twice with the path's value at 0x6E (at least 100)
  (`CModuleMr3::CameraPath`);
- each camera by its mode at 0x430 (`CModuleMr3::CameraUpdate`): the
  camera at 0x488 bit 0 live or not by `CModuleMr3::CameraChooseMode`, the fog from the
  setting's table (in 1/360ths) set before each mode's function, the mode
  5 function tried until it gives a mode, then the camera's speed at 0xEC
  from its move unless it was cut (0x438), its mode changed or it moved
  too far;
- the camera that follows a bike from behind (`CModuleMr3::CameraChase`) and the
  camera that rides on the bike (`CModuleMr3::CameraFollow`).

One file, `src/langimg/chunk_30.cpp`, 0x8004D560-0x8004F6C8.

5 functions, all matching (`CModuleMr3::CameraFollow` the last, group D80b).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **Two locals in one stack slot: a union.** `CModuleMr3::CameraPath` copies the
  path's position into a vector at 0x18, then writes an angle (a short
  vector) over the same slot and reads its y back: declared as a union
  of the two, first, they got the original's slots (the matrices after
  them at 0x28 and 0x48).
- **The index read before the run.** Both functions load the racer's
  index at 0x470 before the run's pointer: `int k = o->m_470[i];` first.
- **Parked at first** (both match now, see the last section).
  - `CModuleMr3::CameraEyeView`: the original needs a saved register less: it keeps
    the angles' and the second matrix's addresses in one register and
    recomputes the last vector's address; GCC keeps each in its own (a
    frame of 0xA0 against 0x98, 119 off).
  - `CModuleMr3::CameraPath`: the original computes the product's translation
    address (`sp+0x5C`) again for each of its two calls; GCC keeps it in
    a saved register (a frame of 0x80 against 0x78, 149 off), the stack
    slots and the two rotations' stores otherwise as the original's.
- **Still asm.** `CModuleMr3::CameraFollow` (1185 instructions) and `CModuleMr3::CameraChase`
  (285, with `$fp` and a 0x130 frame), not tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::CameraEyeView` | matches | a camera from its bike |
| `CModuleMr3::CameraFollow` | matches | the camera that rides on the bike, 1178 instructions (group D80b) |
| `CModuleMr3::CameraChase` | matches | the camera that follows a bike from behind (group D26b) |
| `CModuleMr3::CameraPath` | matches | a camera along the path |
| `CModuleMr3::CameraUpdate` | matches | each camera by its mode |

## Group B large-functions pass

- `CModuleMr3::CameraPath` (parked) went from 149 to 5 off with #289's finding: the
  product's two calls (`VecRotateGte`, `VecAdd`), the turn about y
  (`RotY30`) and the one about z (`RotZ30`) through inline functions, which
  recompute the stack matrices' addresses as the original does, and the
  angle set through an inline function and read back from the stack. Left:
  the fog clamp, which the original loads into `$s0` and then sets to 100
  after a branch; written as a `?:` here, GCC tests a copy.

## Group B large functions, continued

- `CModuleMr3::CameraPath` matches: the fog clamp as an `if` (`f = p->m_6E; if (f <
  100) f = 100;`), and `gFrustum` declared as a small object (`extern
  int`, passed as `&gFrustum`) so that its address is one `la` the
  scheduler leaves out of a branch's delay slot ("One address unsplit" in
  the techniques).
- `CModuleMr3::CameraEyeView` matches with #289's finding, written like chunk_17's
  `Cockpit::PlaceCamera`: the transposed matrix is an inline function's own
  local (its address computed straight into `$a0`), the offset vector and
  its result belong to a second inline function, and the second matrix is
  in a block of its own, so only its address is kept in a saved register.
- `CModuleMr3::CameraUpdate` (the cameras by mode, 396 instructions) is written and
  parked, 58 off. The live flag at 0x488 is a 1-bit field (`m_on`), which
  gave the original's addressing; the fog's two calls go through an inline
  function; the mode is compared as `mode != o->m_430[i]`. Left: the
  speed's three vectors. The original puts the last one lowest in the
  frame (0x18) and recomputes its address, with far's and fog's registers
  reused for the time and the first vector. Declared last here it is kept
  in a saved register; declared first, the cases' delay slots fill
  differently (300 off).

## Group 2

`CModuleMr3::CameraChase` (the camera behind a bike: the bike's matrix turned by the
camera's two angles, the eye from its offset eased towards the last one and
kept at its distance, then aimed above the bike) is written and parked,
206 off. It is chunk_29's `CModuleMr3::CameraBody` with more after it, and is
written the same way: both turns in one inline (`Turn2_30`), the eye
through an inline (`Apply30`), the bike's position and the eye's old
position copied to locals with pointers kept to them. The calls come in
the original's order; what is left is the frame. The original's is 0x10
bigger: it spills the race to its own argument slot and the bike's
matrix's address to 0x100, and shares the vectors' stack slots between
blocks differently, and the registers follow from that.

## Group 3, wave 4

`CModuleMr3::CameraFollow` (the camera on the bike, 1178 instructions; until now asm)
is written and parked: all its 63 calls in the original's order, 1161
instructions, a frame of 0x168 (the original's 0x170). It eases the
camera's height (`m_158`, 0 to 0x1000) by the bike's slope and speed,
puts the eye behind and above the bike's heading, turns it about the bike
by the camera's angle (`m_144` plus the spring at 0x160, an `AnimChan`
eased by `Ease::Step`), and keeps it out of the scenery
(`CamCollider::KeepClear`, which returns whether it moved it). What mattered:

- Copies into the camera's fields go through `VecCopyL30` (the three
  loads, then the first store at the field's offset and the other two
  through its address in a register, as the original's
  `sw $v0, 0x11C($s5); sw $a0, 4($v1)`). A struct assignment gives three
  stores at the offsets and `$t` registers. The copies from the body's
  fields to the stack (`pos = m->m_64`) are struct assignments.
- The camera's `m_110`, `m_104` and `m_128` are taken as pointers at the
  top of the blocks that use them (`Vec30 *p110 = &c->m_110;`): the
  original computes these addresses before the block's first call and
  keeps them in `$s7`, `0x140($sp)` and `$s3`.
- `kind == 2 || kind == 3` is folded into an unsigned range test; the
  original tests both, so the two arms are written out (cross-jumping
  merges them again). `a + (kind == 3 ? 0x400 : 0x1400)` folds the
  addition into each arm; the original picks the constant into a variable
  first.
- The height's difference `d = c->m_158 - c->m_150` comes before the copy
  of the body's vector to the stack: after the copy GCC loads the height
  again.

Left: the original also spills the race flag and `&c->m_104`, keeps `c`
in `$s5` and the body in `$s2`, and holds the addresses of each
scale-then-divide pair's vectors (`VecMulToK` then `VecDivTo`) in
saved registers, `&tmp` in `$s1` before the first call and `&out` in
`$s0`, as an inline function's pointer arguments would. An inline with a
local temporary gave a new stack slot and plain addresses; inlines
returning the vector by value added copies.

### Wave 8 (group 3l), third batch

The safe sweep (`do`s, splits and return types only, aligned) kept:
`CModuleMr3::CameraChase` (179 to 126 aligned: a `do` around the up vector's
`SetVec30` and others, `VecShr` returning `int`), `CModuleMr3::CameraFollow`
(469 to 319 aligned).

## Wave 10 (group 3n)

The greedy sweep (aligned): `CModuleMr3::CameraChase` 116 to 111 aligned with a
`do` around `a = c` (the struct copy). On `CModuleMr3::CameraFollow` it went from
273 to 234 aligned, but its best swap put `VecCopyL30(p110, &r)` before
the `VecAddTo(&r, ...)` that sets `r`; without that swap the rest
was worse than nothing (282-284), so none of it was kept.

## Wave 11 (group 3o)

`CModuleMr3::CameraUpdate` matches (58 off, 42 aligned, to 0). The speed's three
vectors declared `Vec30 d, b, a;` put `d` lowest in the frame (0x18), as
the original's, but then `&b` took `$s0` and the time `$s1` (161
aligned); with `Vec30 *pb = &b;` passed at `&b`'s two uses, `&a` and
`&b` are made once in `$s1` and `$s2`, the time in `$s0` and `&d` at
each use, as the original's. Every order of the three declarations was
tried (only `a, d, b` was better than before, 39 aligned).

## Group 3y (greedy sweeps, aligned)

- `CModuleMr3::CameraFollow`: 273 to 270 aligned with `VecDivTo` declared
  `void` (no call in the chunk uses its result). The sweep's path to 234
  starts with a swap that copies `r` to `m_110` before the
  `VecAddTo` that sets it; the original stores `m_110` from the
  call's result (0x3C550), so it was dropped, and without it the rest of
  that path is worse (282).
- `CModuleMr3::CameraChase` (111): nothing better.

## Group 3ad (#706 and #704 sweeps)

`CModuleMr3::CameraFollow` is the one function of chunks 30-44 whose original passes
a saved register where ours rebuilds the stack address (16 such places,
aligned): there the original holds each call's destination in a saved
register set before an earlier call, and ours the source. In the `kind`
arms (`VecMulToK(&a, 0x4650, &t)` ... `VecSubToV(&at, &pos,
&b)`), `Vec30 *pat = &at;` at the arm's top, passed for `&at`, gives the
original's `addiu $s2, $sp, 0x80` before the first call there (#706's
pointer set before the previous call), but the arms' other registers swap
and the frame is still 0x168, so the whole is worse (270 to 281 aligned):
not kept. The lead stands for when the frame matches. No GTE macro in the
chunk (#704 doesn't apply). `CModuleMr3::CameraChase`'s differences of this kind
are the frame's slots, not a rebuilt address.

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`CModuleMr3::CameraFollow`: 291 to 258 aligned. `VecAddTo` and `VecDivTo` are called as `void` (291 to 273 and 265). Three `VecCopyL30` sources (`e`, `at`, `r`) are passed through block-local pointers, and `o` is declared `CModuleMr3 *const`. After that, X1's transformations add one `do` as a block (257), which isn't kept.

`CModuleMr3::CameraChase`: 112 to 111 aligned, with `Matrix::RotationY` called as `void`.

## Group D14

`CModuleMr3::CameraFollow` (read at 291 aligned, before group X2's 258). `--fields`: the original's
copies into `m_110`, `m_104` and `m_128` store their first word at the
field's offset off `c` (`sw $v0, 0x110($s5)`) and the other two through
the saved pointer (`sw $v1, 4($s7)`), six times where ours stores all
three through the pointer (`sw 0x0` 6/0). Written `VecCopyL30(&c->m_110,
...)` at those copies (the pointer kept for the other uses), the stores
come out as the original's, but the pointers' registers and the frame
move: 302 aligned for the 0x110 copies, 416 for 0x104, 291 for 0x128; all
the block's uses through `&c->m_...` 399-415. One at a time, only the
second `m_104` copy (line 544) gains (289): kept out, too small to
judge with the frame still 8 bytes short.

## Group D22b: `CModuleMr3::CameraFollow` (no change, 258 aligned)

66 opcode runs, most of them one or two instructions: calls' argument
copies in other slots, and the `m_3F4` block's pointers. The original sets
`&c->m_110` (`$s7`) and `&c->m_104` (spilled to 0x140) together, just before
`VecAddTo`. The block after `f = 0` sets them again, in the same `$s7` and
the same slot 0x140, and the 0x140 pointer is read back at five places
later on. Setting the three pointers after `Apply30` instead of at their
declarations gives the same code (258): CSE places the `addiu`s itself.
Tried next: one function-level pair of pointers, assigned in both blocks,
so the spilled `&c->m_104` is one pseudo over the whole function. That is
worse: 394 aligned with both blocks, 266 with only the second.

## Group D26: `CModuleMr3::CameraChase` (111 to 6 aligned)

The frame first. The original's 0x130 bytes, read from the calls'
addresses: `r` at 0x10, the turned matrix `t` then `bp` at 0x30, `op`
0x40, a vector at 0x50 (the one passed to `Camera::LookAt`), `out` 0x60,
`o1` 0x80 (with `Turn2_30`'s matrices and angles above it), then `a` at
0x80 and `x` at 0x90 (so `o1`'s slot is free again), `w`, `d`, `e` at
0xA0-0xC0, and in the last block `t2` at 0xA0 (`w`'s slot), `c`, `up`,
`h`, `f` at 0xC0-0xF0, the spilled `&r` at 0x100. Written so: `l`
declared with `bp` and `op`, `Vector3 a, x;` declared after `o1`'s block
(a C++ declaration mid-block takes its slot there, matching_techniques.md,
"A slot held below a later block"), and the `{ w, d, e }` block after it.
The vector copies (`a = c`, `l = c`) as `VecCopyL30`: the original loads
three words into `$v0`, `$v1`, `$a2`/`$a3`; a struct assignment goes
through `$t3`, `$t0`, `$t1` (285 instructions, the original's length).
Then the old `do { } while (0)`s around `SetVec30(&up, ...)` and
`VecAddTo(&c, &up, &a)` were in the way (81 aligned with them, 42 without),
and the second turn's `Apply30(&t2, &up, MatTrans30(&t2), &c)` written
out as `VecRotate` and `VecAdd`: through the inline its third argument
is evaluated before the call and kept in a saved register, where the
original computes `sp + 0xB4` after it (37). `pos->vz` as `bp.vz` (the
original reads it off `$sp`). A greedy `tools/sweep.py` pass then put
the first `Apply30` in a `do { } while (0)` (8: `p` takes `$s1` and the
three addresses after it `$s2`, as the original, where `p` had `$s2`;
pinning `p` to `$s1` instead moved everything, 44), and `&d` through a
pointer set before `VecCopyL30(&p->m_F8, &x)` (6: the original computes
it before `VecSubTo`'s call). `VecShrI` (the `int`-returning alias) is no
longer needed and went; `MatRotationYV` (the `void` alias) still is (14
without it).

Left (6): the original computes `&x` (`$s3`) in the first `VecRotate`'s
delay slot, with `&w` set before the `jal`; ours fills the slot with
`&w` and sets `&x` after `VecAdd` (a pointer to `x` set before the
`do`: 9, inside it after the turn: 42); `m_190` loaded into `$v1` for
the original's `$v0` (a `do` around its `SetVec30`: 16); and in the
tail the copy of `o + i * 4` into `$s7` is scheduled after the second
store (each of the three stores in a `do`: 60 to 67).

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`CModuleMr3::CameraFollow`: 258 to 257 aligned (1054 to 1008 by position) without the `do` around `f = 0`. Its other three `do`s are still needed.

## Group D26b: `CModuleMr3::CameraChase` matches (6 aligned to 0)

The `do { } while (0)` around the first `Apply30` is no longer needed
(6 without it, also found by group X4's sweep) and went. Then `o`
declared `CModuleMr3 *const` (matching_techniques.md, "A const pointer
parameter"): the tail's copy of `o + i * 4` into `$s7` goes into the
load delay slot after `lw 0x408`, as the original (one `nop` less, 285
instructions). With it, `Vector3 *px = &x;` set before the first
`Apply30` and passed to `VecAddTo` puts `&x`'s `addiu $s3` right before
`jal VecRotate`, which the assembler swaps into its delay slot (2
without the pointer, 7 with it but `o` not `const`; a pin of `px` to
`$s3` gave 7, `OPAQUE` 52, an inline taking `&x` 50). Last, `m_190` read
into `register int hy asm("$2")` for the original's `$v0` (2 to 0).
Removed singly after the match: the `&d` pointer is still needed (33),
the `MatRotationYV` void alias too (8).

## Group D41: `CModuleMr3::CameraFollow` (257 to 238 aligned)

Every reload register in the build was one below the original's (`sll
$t0, $s7, 2` for `sll $t1, $s6, 2` at 0xEC, and so on through the
function): the original has a pseudo in `$t0` that ours lacks. Its only
`$t0` is the copy of the bike matrix's translation before `VecAddTo(&d,
&bk->m_30C, &t)`: three loads at their offsets (`lw $v1, 0x14($v0); lw
$a3, 0x18($v0); lw $t0, 0x1C($v0)`), i.e. three locals read off the
matrix, where `VecCopyL30(&t, MatTrans30(m->m_34))` loaded through a
pointer (`addiu $v1, $v0, 0x14`) and a struct assignment used reload's
scratch registers (267). Written as `int x = mt->t[0]; ...` in a block,
with no `do { } while (0)`, the reload registers take the original's
numbers (238).

A greedy sweep from there was stopped at 223: its gains were one to six
each, three of four kept steps were `do { } while (0)`s or swaps, and one
swap read `h` before `SetVec30` set it. Left: global alloc, as before
(`c` and `m` in `$s5`/`$s2`, the race flag and `&c->m_104` spilled, the
scale-then-divide pairs' addresses in saved registers).

## Group D44: `CModuleMr3::CameraFollow` (238 aligned, no change kept)

Read against the original's registers (aligned by opcode, operand
pairs tallied): `c` `$s5`, `bk` `$fp` as ours; the original has `m` in
`$s2` (ours `$s6`), `i` in `$s6` until the `m_438` store, then `d`, then
`pF8` (ours `i` `$s7`, `d` `$s4`), the slope in `$s4`, `p110` in `$s7` in
both blocks, `p128` in `$s3` in both, `&c->m_104` spilled to 0x140 in
both, the race flag spilled to 0x13C, and `i << 2` spilled to 0x12C.
`-dg`: ours `m` conflicts with `$s0`-`$s4` as hard registers, from the
`m_3F4` block's local allocation (`p110` `$s1`, `p104` `$s2`, `p128`
`$s3`, a temporary `$s4`); in the original that block's only locals are
`&r` (`$s1`) and `&b` (`$s0`), so the three camera pointers there were
global pseudos (as one function-wide pointer each, set in both blocks,
they'd share the 0x140 slot and `$s7`/`$s3`, as the original's do).

Tried:
- `p110`, `p104`, `p128` declared once for both blocks: 332-338
  (`p128`'s 15 references give it `$s2` and push `c` to `$s4`).
- The `m_3F4` block's `Apply30` written as `VecRotate` and `VecAdd` (the
  original takes `mat.t`'s address after the call, ours keeps it in `$s0`
  across it): 244.
- The scale-then-divide pairs through inlines with pointer parameters
  (`VecBack30(&at, &pos, &t, k)`, `VecMulDiv30(&t, &at, ...)`): GCC
  2.91.66 substitutes frame addresses passed to an inline, so they come
  out fresh, not in the original's saved registers (243-327).
- `Vector3 *pat = &at;` in the `kind` arms: the original's `addiu $s2,
  $sp, 0x80` before the first call, but `&a` and `&b` take each other's
  registers and `b` is at 0xB0 for the original's 0x90 (249). The `m_F0`
  block's `&at` and `&p2` through pointers the same way: 240-246.

## Group D59: `CModuleMr3::CameraFollow` (238 aligned, no change kept)

D44's reading (the camera pointers global in the original, set in both
blocks) tried as written, every combination of the three:
- each of `p110`, `p104`, `p128` declared once in the `!o->m_35C` block
  and set in both the `m_3F4` block and the later one (set twice):
  325-362; declared and set once at that block's top: 299-343;
- each written as `&c->m_1xx` with no pointer local, in the `m_3F4`
  block, the later blocks or both: 238 (`p110` in the `m_3F4` block
  only, no change) to 346;
- the `m_3F4` block's `&r` and `&b` through pointer locals (the
  original's `$s1`/`$s0`), with or without the camera pointers: 341-345
  (the build drops to 1162-1163 instructions).
Every one of these moves the registers of the whole function (the
smallest change is ~90 aligned), so the allocation isn't reachable one
pointer at a time from here.

## Group D71: `CModuleMr3::CameraFollow` (238 to 163 aligned)

Fixed one register at a time, each from the pseudo furthest from the
original's order in `tools/regprio.py` (read against the original's
registers by aligning opcodes), the build re-read after each. Each step
alone could read worse aligned than the one before it (step 1 did); the
registers are what was followed.

1. **The camera pointers (the root).** D44's reading held: the `m_3F4`
   block's three pointers were that block's locals (`$s1`-`$s4` with a
   temporary), so `m` conflicted with `$s0`-`$s4` and fell to `$s6`. The
   original sets `p110` in `$s7` and `p104` to the 0x140 slot in both
   blocks, and `p128` in `$s3` in the `m_3F4` block and again in the
   `kind != 3` block, with `$s3` used for other things in between: one
   variable each, set twice. Declared once in the `!o->m_35C` block and
   set in the `m_3F4` block (after its `Apply30`, where the original's
   `addiu`s are) and again where the later blocks start, they are global
   pseudos, the `m_3F4` block's locals are the original's two (`$s0`,
   `$s1`), `m` takes `$s2` and `p104` spills. Alone this read 327 aligned
   (D59 saw the same, 325-362): `c` fell to `$s4`.
2. **`c` in `$s5`.** The original's `m_F0` block has `w` `$s0`, `&p1`/`&p3`
   `$s1`, `&p4` `$s2`, `&p2` `$s3` and `&at` `$s4`, the last two set before
   the first call: block locals that conflict with `c` there, so `c` skips
   `$s4`. Pointer locals for `&p2` and `&at` at the block's top and `&p4`
   set before the second `VecMulToK` give those five registers, and `c`
   `$s5` (245).
3. **`p128` `$s3`, `m` `$s2`.** As one pseudo `p128` (15 references over a
   short life, the gap between its sets not counted) outranks `m` and took
   `$s2`. The original's clamp branch holds `&p`, `&r`, `&q` in `$s1`,
   `$s2`, `$s0`, all set before its first call, with `p128` live across
   them: as pointer locals, set after the clamps, they keep `p128` off
   `$s0`-`$s2`, so it takes `$s3` and `m` `$s2` (196). Set at the block's
   top instead (before the clamps), 208.
4. **`p110` `$s7`, `pF8` `$s6`.** `p110` (17 references, priority 1535)
   ranked ahead of `pF8` (1157) and took `$s6`. The original stores the
   first word of three copies into `m_110` off `c` (`sw $v0,
   0x110($s5)`; D14's lead): written `VecCopyL30(&c->m_110, ...)` there
   (the `m_F0` arms and the `m_189` copy), `p110` has 14 references (948),
   `pF8` goes first and takes `$s6`, `p110` `$s7`, and `d` and `i` share
   `$s6` as the original's (167). The two `kind` arms' copies into `m_104`
   the same way (163).

Every saved register now matches. Left: the original spills `f` (0x13C,
the frame's missing 8 bytes), though `$s3` and `$s6` look free over its
life (an `f` live from earlier, or from the entry, would explain it;
nothing in the C reads it there), and a few vector addresses are set in
other places (the `m_3F4` block's `&b`/`&r`, the `kind` arms').

## Group D71b: `CModuleMr3::CameraFollow` (163 to 93 aligned)

- **Why `f` spills.** `f` is read twice, the second time (`if (f)
  t.vy += ...`) after the `a`/`q` block, so it is live across that
  block, where the original holds the constant 3 of the `kind == 3`
  tests in `$s3` (across the scale-then-divide pair's calls), and across
  `d` (`$s6`): with `$s0`/`$s1` that pair's two addresses, nothing is
  left, and `f` spills. Ours had the 3 in `$s1` and the pair's `&u` in
  `$s0` (at 0xA0, the original's 0x80). The original's temporary there
  is `at` (0x80), not a block local: `VecMulToK(pu, a + v, &fw);
  VecDivToV(pt, pu, 0x1000);` with `pu = &at`, `pt = &t` set before the
  call gives `$s1`/`$s0`, the 3 in `$s3`, and the frame the original's
  0x170 (117). `f` and `d` then had nearly equal priorities (494 and
  490) and `f` took `$s6`.
- **`f = 0` before the `m_3F4` block** (it was after): `f` is live over
  that block too, ranks under `d` (309) and spills, `d` takes `$s6` (93).
  The original stores the 0 after the block, so its `f` ranks low for
  another reason; placed at the declaration, before `r = 0` or before
  the `m_3F5` test, 94.
- Tried: `Vector3 *pat = &at` in the `kind` arms (the original's
  `addiu $s2, $sp, 0x80` before the first call), with `a, b` either way
  round or `&a` through a pointer too: 103-104.

Left (39 opcode runs out of place, most one or two instructions): `f`'s
store, the `kind` arms' `&at` and `b`'s slot (0x90 in the original, a
variable of the enclosing block's), and the `m_3F4` block's argument
order.

## Group D71b, second pass: `CModuleMr3::CameraFollow` (93 to 85 aligned)

- **`f = 0` where the original stores it** (at the top of the block after
  the `m_3F4` block) is now also the allocation the original has: `f`
  spills and `d` takes `$s6`. What was missing was `f`'s life: the pitch
  step's chain (`k`) was 5 instructions short of the original's, and with
  it in the original's shape `f` lives 3 insns longer and ranks under `d`
  (482 to 488) without being set early. The chain, read against the
  original: the kind 0 arms read `c->m_158` once, before `blez $s4`
  (`int h = c->m_158;` at the top of an `else` holding both, 91), and the
  `+= k` after the chain reads it again only on the other arms' paths (PRE:
  the load is in each of them, `lw $a2` with the lim arms jumping past
  it). PRE can only put the load in an arm that is a block of its own:
  `k = 50;` ahead of the chain made the `!turning` edge go straight to the
  join, and PRE put the load there, ahead of the `f` test, for every path.
  `if (!turning) { k = 50; } else if ...` gives the original's 1178
  instructions (86), and `f = 0` after the `m_3F4` block then 85.
- Left in the chain: the original's non-lim arms all jump to one block
  holding the load (`L048`), ours have one load each (three copies, and
  the kind 1 arm laid out around its own). A block of its own between
  the non-lim arms and the join would give that; nothing in plain C
  without a `goto` makes one. Tried: one `Vector3 u` of the enclosing
  block for the `kind` arms' `b` and the next block's `a` (the original's
  0x90 for both): 177-189, every register moves.

## Group D71c: `CModuleMr3::CameraFollow` (85 to 81 aligned)

- **The chain's shared load: a `goto`.** The original's non-kind-0 arms
  all jump to one block that loads `c->m_158` (`lw $a2`) before the `f`
  test, and the kind 0 arms (which read it into `h` up front) jump past
  it. PRE in this compiler inserts at the end of predecessor blocks and
  never splits an edge, so without a block between the arms and the join
  it makes one copy per arm. Written with one `h` for the whole step: the
  kind 0 arm sets `h = c->m_158` and ends in `goto lim;`, and `h =
  c->m_158;` sits after the chain, ahead of `lim:`, with `c->m_158 = h +
  k`. The block and its jumps come out as the original's (106 alone,
  1170 built: `f`'s life got shorter and it took `$s6` over `d`).
- **`f = 0` ahead of the `m_3F4` block** then gives `f` back its spill
  (0x13C) and `d` `$s6`: 81, 1173 built. (Set at the declaration, 82;
  after `prev = *p110`, 107.)

Left: the kind 1 arm's `CLAMP30(k, -150, 200)` is cross-jumped into the
kind != 0 arm's identical upper half (5 instructions short). The original
keeps both, in the ternary's shape (`addu $v1, $a1, $zero; j; addu $a1,
$v1, $zero`). Written as if/else instead, there's no cross-jump (1177
built), but the shape is different (82). A temporary of its own, or the
ternary spelled out: no change (81). Also left are the kind arms' and the
`m_3F4` block's vector-address order.

## Group D71d: `CModuleMr3::CameraFollow` (notes, nothing kept, 81 aligned)

- **What jump2 merges.** After reload (`-dg`) the kind 1 arm's clamp reads
  `v1 = 200` (hoisted above `slt 201`), `beqz` to the join, `v1 = a1`, a
  jump to the join, the -150 block, then the join (`a1 = v1`, a jump to
  the shared `m_158` block). The kind != 0 arm has the same layout. In
  `-dJ` the kind 1 arm's `beqz` goes to the kind != 0 arm's `v1 = 200`
  (label 3607), and its -150 block jumps to the kind != 0 arm's join. The
  original keeps both arms whole, each ending `L: j lim; addu $a1, $v1,
  $zero` with `v1 = -150` in the first branch's slot (dbr took it from the
  target).
- **Tried, per arm** (if/else into a temporary, the inner test as `k <=
  200` / `k < 201` / `?:`, the default set first, the clamp around the
  product): a temporary with if/else in the kind 1 arm reads 79 (1176
  built), but its 200 test branches the other way (`bnez` with `v1 = a1`
  falling through). In the kind != 0 arm it reads 80. With the clamp
  written around the product (`k = CLAMP30(slope * 160 / 4096, -100,
  200);`), or the kind != 0 arm as `if (k < -100) k = -100; else k = k >
  200 ? 200 : k;`, it reads 83-88, and 498-505 by position (1175 built).
  The kind 1 arm then has the original's code down to its last branch,
  but its two-instruction tail still merges into the kind != 0 arm's
  (`a1 = v1; j`). Nesting the two arms under `kind != 0` reads 100.

## Group D80: `CModuleMr3::CameraFollow` (81 to 76 aligned)

- **What keeps the two clamps apart.** jump2's cross-jumping compares
  the insns before two jumps to the same label (`find_cross_jump`). It
  steps back through labels on one side, and on the other a label ends
  the match while lowering the minimum. So a one-insn tail (`a1 = v1`
  after the clamp's join label, then `j`) is enough to merge two arms.
  The original keeps both arms whole, so at jump2 time its two tails
  can't have matched. In plain C every form tried (D71c, D71d, inline
  helpers taking the clamp's bounds: 80-88, and the inline helpers change the
  clamp's shape) either merges or changes the shape. Written with the
  clamp into a temporary that a `KEEP_LIVE` reads before the copy back into
  `k` (`int t = CLAMP30(k, -150, 200); KEEP_LIVE(t); k = t;`), in both
  arms, the two arms are the original's instruction for instruction. Each
  empty asm carries its own line number, so the patterns differ and the
  match stops after `a1 = v1`. It reads 76, 1177 built. With `KEEP_LIVE` in
  one arm only, the other arm's tail merges into its `a1 = v1` (78). After
  the move, the `j`'s delay slot loses the move to a nop (77, 1178 built).
- Left: one instruction short in the eye block (`c->m_144 ||
  c->m_160.m_00`). The original's matrix `rm` sits at 0xA0 and its address
  is recomputed for each call (`addiu $a0, $sp, 0xA0`). Ours sits at 0xB0
  and is kept in `$s2`. `MATRIX rm;` declared first reads 82, and declared
  after `ang` 163. The kind arms' and the `m_3F4` block's vector
  addresses are as before.

## Group D80b: `CModuleMr3::CameraFollow` matches (76 aligned to 0)

The missing instruction was a stack-slot problem, and fixing the slots
showed what else the original's source looked like.

- **Why 0x90 stayed taken.** GCC 2.91.66 gives block locals temporary
  slots (function.c's `assign_stack_temp`), and their bookkeeping decides
  where a later block's locals go. A new slot records the size asked for
  (12 for a `Vector3`), though it takes 16 bytes of frame. Freed slots
  next to each other are combined, their sizes added. A request takes a
  free slot of exactly its size first, else the smallest bigger one, and
  splits it only if 8 or more bytes would be left (the part it takes
  counts 16). The `m_3F5` block's `t`, `s`, `res` and `w` (32 + 12 + 12
  + 12 = 68 over 80 bytes) left one free slot of size 68 at 0x50. The
  `{prev}` block's four vectors took 16, 16, 16, and then `at` the whole
  remaining 20, so `at` covered 0x80-0xA0 and the kind arms, the `{a}`
  block, `dv` and `rm` were all 16 bytes higher than the original's.
  `-g` and the `.def`/`.val` lines of `cc1plus -g`'s output give every
  local's offset (`.val` plus the frame size). Those offsets showed this
  in one compile, with no need to read the code.
- **The original's sizes.** With `w` as the local of an inline
  (`Fwd30(&t, &res)`), its slot is the inline's frame. That frame asks
  for 16 bytes, not 12, so the total is 72: `at` then takes 16 and leaves
  8 at 0x90. That is too small for `m_F0`'s `p2`, which stays at 0xA0,
  as the original's. When `m_F0`'s block is freed, the 8 bytes combine
  with its slots and the kind arms get 0x90. Declared `b, a` (the
  division's result first) they are the original's 0x90 and 0xA0, and
  the `{a}` block and `dv` take 0x90 too. With both of `res` and `w` in
  the inline (32 bytes), 12 are left and `p2` takes 0x90.
- **An unused `SVECTOR` after `rm`.** `rm` (32) split the 40 free bytes
  at 0xA0 and left 8 at 0xC0, which `ang` (8 bytes, `BLKmode`) took
  exactly. The original's `ang` is a new slot at 0xE0, so something took
  those 8 bytes first: an unused `SVECTOR` declared between `rm` and
  `ang`. An 8-aligned struct (`DImode`) for `ang` instead went to the end
  of the frame (an `ADDRESSOF` pseudo given its slot last).
- **`rm`'s address fresh at each call.** `MatRotationSV_31(&rm, ...)`
  called directly made `&rm` a pseudo that CSE then shared with the
  inlined `Apply30`'s uses (`$s2`). With every use inside one-call
  inlines (`Rot30(&rm, &ang)` for the rotation and the zeroed
  translation, `Apply30b(&rm, &v, &out)` taking the translation from `m`
  after `VecRotate`), each call builds it again (`addiu $a0, $sp, 0xA0`),
  and `&rm.t` is set just before `VecAdd`, as the original's. The same
  `Apply30b` in `Fwd30` and the `m_3F4` block builds `&t.t` and `&mat.t`
  fresh for their one `VecAdd`.
- **Pointer locals in the original's order.** `pe = &eye` after the
  rotation and `po3 = &o3` before the second turn (both `$s1`). In the
  kind arms, `pat = &at; pb = &b;` declared in that order, so `pb` is
  the last before the first call and goes into its delay slot. In the
  `{a}` block, `pat`. In `m_F0`, `qat` before `q2`. In the `m_3F4`
  block, `pr = &r` at the top and the three camera pointers set after
  its `VecAddToV`. In the else arm of the `m_318` test, `pe = &e` before
  the sum. In the last block's two arms, `pp`/`pr` set at the top
  (`VecCopyL30(&c->m_128, &r)` in the first, so the first word is stored
  off `c`).
- **A `do` that kept a copy out of a call's arguments.** The `m_3F4`
  block's `do { VecMulToK(&b, 10, &dir); } while (0);` (from group X2)
  ended the basic block. Without it, the copy into `m_110` before it is
  scheduled among that call's arguments, as the original's (5 left).
  `f = 0` stays ahead of the block.
- **The bike's index first** (`int id = o->m_470[i];` before the run's
  pointer, as chunk_30's other functions do): the last 5.

Still needed: D80's two `KEEP_LIVE`s (without them 28-31 aligned, the
clamps' tails cross-jumped again) and D71c's `goto`.
