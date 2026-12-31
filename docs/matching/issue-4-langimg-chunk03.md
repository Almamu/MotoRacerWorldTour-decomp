# The game's chunk_03: object lists, trees, 2D drawing (#4)

More of the code GCC 2.91.66 built between the game's classes: the
`Cobjet` lists, the object tree's editing, three small `Cobjet` subclasses,
a sequence of objects and their linked entries, and the 2D drawing that
`CobjetModel::DrawTree` and the item lists use. One file, `src/langimg/chunk_03.cpp`,
0x800177E8-0x8001983C.

33 functions, all matching (the last, `Cobjet::ScreenPosition`, in group D25c).

## The settings

GCC 2.91.66, `-G8`, split addresses (no `-mno-split-addresses`),
`--small-externs=gBlinkTime,gCobjetRefs` (`langimg.chunk_03_*`).

1. **The compiler.** `CobjetList::Draw`, `Cobjet::GetModel`, `Cobjet::StartSound` and
   `Cobjet::StopAnims` match with 2.91.66 only (2.95.2 is 3 to 53 off).
2. **First `-G0`, unsplit.** The first functions read globals with `lui`
   and matched with `-G0` and unsplit addresses, as chunk_02's had.
3. **Split addresses.** `CobjetText::Align`'s jump table address is built in a
   register (`lui`/`addiu`, `addu`, `lw 0(...)`); unsplit, GCC folds it into
   the load (`lw $3,$L146($2)`), and only 2.91.66 with split addresses
   matched it (2.8.0, 2.8.1 and 2.95.2 didn't). But with `-G0` and split
   addresses, five functions with global loads stopped matching.
4. **`-G8` with limited small externs.** `CobjetStaticInit` reaches
   `gCobjetRefs` through `$gp`, and `CobjetText::DrawLetters` `gBlinkTime`, which a
   `-G0` file can't. With `-G8`, GCC emits a global it might reach through
   `$gp` as a single `lw` macro, whatever the address mode, so the loads
   came out as before; and with only those two taken as small, everything
   else stays `lui`. All 29 match this way, `CobjetText::Align` included.
5. **chunk_02 too.** chunk_02 builds the same way with no small externs,
   every function still matching, and its parked `FaceSetTexturePage` now gets
   its table addresses right. chunk_02b doesn't: one of its matched
   functions breaks with split addresses.

So the 2.91.66 code is probably several files with these settings, each
defining a couple of small globals; chunk_02b's divisions without checks
set it apart.

## Not C after all

chunk_02's write-up called this code C. It isn't: `Cobjet::AllocLods`
allocates with `new[]` and `delete[]`, the subclasses call `Cobjet`'s
constructor and destructor, and `CobjetList::FindIndex` calls `CName::Equals`
with three arguments. `Equals` matched with one in chunk_02a because it
passes `$a2` and `$a3` on untouched; its callee, `strnicmp`, is a
case-folded `strncmp` that uses `$a2` as its length. So `Equals` is
`(const char *, int n, int)`, renamed `Equals__5CNamePCcii`.

## Second pass

- `Seq::Start`: chunk_03 built with `-fmove-all-movables` (the constants -0xF01 and 2 hoisted, as the original's), and the linked entries' loop as the original has it: only the list's first entry tested, then the rest walked (its branch goes back to the `m_next` load).

## Large functions pass

- `CobjetText::DrawLetters` (401 instructions, a prim's text drawn by its kind:
  plain, shadowed, boxed, blinking, or typed out through chunk_55's
  `Font::DrawEditing`) is written and parked, 53 off: `CobjetText::DrawItem`'s text
  sibling, with the same box. The prim word's fields are shifted as
  unsigned (`srl`); the box's corners are computed into locals first and
  its second packet's pointer stored before its tag. Left: registers, the
  second link reusing the stored pointer where the original reads the
  global again, and the draw state's call with its two registers swapped.

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetList::Draw` | matches | draws a list's object trees (`CobjetModel::DrawTree`) |
| `Cobjet::AllocLods`, `Cobjet::GetModel`, `Cobjet::SetSound`, `Cobjet::StartSound` | match | parts (`new short[n]`), the current model, `m_3F` |
| `Cobjet::StopAnims`, `Cobjet::RestartAnims` | match | the object's linked entries; virtual calls |
| `Cobjet::ApplyAnim` | matches | a linked entry applied: a `switch` for types 3-5, bitfields as shifts, an unused 0x20-byte local for the frame |
| `CobjetList::Set`, `CobjetList::DeleteAt`, `CobjetList::Find` | match | a list's slots; `delete` through the virtual destructor |
| `CobjetList::FindIndex` | matches | find by name: the copy loop entered in the middle, a second pointer, `p = buf` before `q = name` (the permuter) |
| `CobjetList::FreeSlot` | matches | the first free slot: a `goto` loop, `do { i = 0; } while (0)` (the permuter) |
| `CobjetList::FindParent`, `CobjetList::FindParentIndex` | match | find by child; the constants set before a `goto` loop |
| `__18CobjetCameraMotion`, `__17CobjetLightMotion`, `__15CobjetInterface`, `_._15CobjetInterface`, `_._18CobjetCameraMotion`, `_._17CobjetLightMotion` | match | three subclasses' constructors and destructors |
| `CobjetList::InsertInterface`, `CobjetList::RemoveInterface` | match | an object put into the tree and taken out (`Next`, `NextOf`) |
| `CobjetList::SetFlags` | matches | flags on a range of the list |
| `CobjetList::ResolveTextures` | matches | textures resolved; its body inside `do { } while (0)` (the permuter) |
| `CobjetStaticInit` | matches | a wait: `i = 10; while (i--);` |
| `MatRotationSV`, `CobjetText::Align` | match | a rotation; the alignment table (split addresses) |
| `Cobjet::ScreenPosition` | matches | a position on screen; pins and `OPAQUE`s hold sched1's and sched2's order (groups D25b, D25c) |
| `CobjetText::DrawLetters` | matches | the text drawer: plain, shadowed, boxed, blinking or typed out |
| `CobjetText::DrawItem` | matches | a prim's 2D item: a texture with a white frame, or a list |
| `Cobjet2dVFonts::Draw` | matches | a 2D object's draw: the page tested twice, the prim read again |
| `Seq::Start` | matches | a sequence started |

- **Subclasses without names.** The three classes after `Cobjet` add only a
  destructor (their vtables, `_vt.15CobjetInterface`, `_vt.18CobjetCameraMotion`, `_vt.17CobjetLightMotion`,
  have one entry). Their constructors and destructors are plain functions
  here, calling `Cobjet`'s through `asm`-labelled declarations
  (`CobjetCtor`, `CobjetDtor`, since `_._6Cobjet` isn't an identifier) and
  setting the vtable pointer at 0x50 themselves; written as C++ classes
  they'd need names, and the vtables would be emitted here.
- **Virtual calls by hand.** `gDisplay`'s object has its vtable pointer
  at 0x68; `DRAW_SET` calls entry 14 through a `VtEntry` table, as GCC 2
  does (`lh` the delta, `lw` the function, `jalr`).
- **`goto` loops aren't loops to GCC's loop pass.** `CobjetList::FreeSlot` and
  `CobjetList::FindParentIndex` test the count at the top and the result at the bottom
  (the `goto` shape, as `Cobjet::SetLods`). Constants the original holds
  across such a loop are set in locals before the label: the loop pass
  doesn't see a `goto` loop, so it hoists nothing out of it.
- **Cross-jumping.** `CobjetList::FindIndex` reads the first character and the
  others with the same statements; GCC merged the two copies until the
  loop used a second pointer (`q`), as the original's `$t0`.
- **Range tests.** `id >= 3 && id <= 5` became one unsigned compare in
  `Seq::Start`, as the original has (written `(u32)(id - 3) < 3`); in
  `Cobjet::ApplyAnim` the original has two compares, which a `switch` with
  cases 3, 4, 5 gave.
- **A constant compared with a variable stays hoisted.** `CobjetList::ResolveTextures`
  holds `2` in a saved register only when the prim's kind is compared with
  a loop-local `two`; through a `switch` the case's `2` is a literal.

## What went wrong on the way

- A helper that swapped a function into a scratch copy matched the first
  occurrence of the name, a call or a declaration, and once replaced a
  declaration block in the real source; it now looks for the definition
  (a line ending in `{`).
- `try_func` can't check a function once its `.s` is gone. When a flag
  changes for the whole chunk, `make` (and `diff_func`) is the check.

## Wave 4, group 1: `CobjetText::DrawItem`

From 164 to 83 off with greedy `tools/sweep.py` runs: the page's store
in a `do { } while (0)`, two packet words stored in the other order, and the
flipped corners computed as `x - (1 - w)` (and `y - (1 - h)`) where the
draft had `x - 1 - w`. That last one changes the meaning, but written
`x - 1 - w` the function goes back to 154 off. Most likely the original
computes `x + w - 1`, so the draft had the sign wrong. Check it against the
asm before matching the rest.

Checked against the asm (wave 4, group 1b): the draft was right and
`x - (1 - w)` was wrong. Each flipped corner is `addiu $v1, $s3, -1` then
`subu $t2, $v1, $a2`, `(x - 1) - w`, with `w` the width before any halving
or zeroing; `x - (1 - w)` would end in an `addu`. Written `x - 1 - w`, GCC
folds it to `x - (w + 1)` (an `addiu` of `w`, then `subu` from `x`), which
is where the 154 came from. Two statements, `x0 = x - 1; x0 -= w;`, keep the
original's order: 87 off with the right meaning. What's left is the
register allocation of the two packets (the original has `x0` in `$t2`,
`y0` in `$t1`, `x + w` in `$a3`) and the order of their stores; greedy
swap, do-while and split sweeps find nothing better from there.

## Group 1n: `CobjetText::DrawItem` (still 87 off, 68 aligned)

Either or both of the frame's two links as `ADD_PRIM_E` (the statement
expression) was worse: 73 to 78 aligned.

## Group 1o: `CobjetText::DrawLetters` matches (51 off to 0)

- **The reload of the free pointer for the second link**: with the second
  packet's tag stored through `q` (`q[0] = 0x06000000;`, not `p[4]`) the
  link reads `gPacketNext` again, as the original (48 off).
- **The box's links through `ADD_PRIM_E`** (no `do { } while (0)`, so no
  loop weight on the packet pointers): 36.
- **The second packet's pointer in a variable of its own** (`p2 =
  (u_long *)gPacketNext; q = p2 + 4;`): `p` was one pseudo for both
  packets, long-lived and in `$t3`; split, the first takes the original's
  `$a1` and `h` its `$a2` (8 off).
- **The drawing state's virtual call returning `int`** (`VtEntry`'s
  `m_func`): the table in `$v1` and the function in `$v0` at both calls,
  which matches. With a real C++ class (the vtable pointer after the
  fields at 0x68, `Set` as its 13th virtual) the registers were the same
  as through the macro. The macro is shared: `CobjetText::DrawItem` goes from
  87 to 79 off (68 to 60 aligned) with it.

## Group 1o: `Cobjet::ScreenPosition` (110 to 94 off, 74 to 45 aligned)

- **The divisions have no checks**: the original's two `div`s (the Z
  scale factors) are bare, with no `bnez`/`break 7`. No matched function
  of chunk_03 divides by a variable, so the chunk now has
  `--div-no-checks` (both lines still `OK`): 58 aligned.
- **The rotation's loads through `$a2`/`$a3`**: a `GTE_SET_ROT_A23`
  (gte.h) for the original's `lw $a2`/`lw $a3` pairs: 45.
- Left: the top. The original takes `&m` into `$a1` (the call's argument)
  before the identity's stores, two of which go through it, and reads
  `pos` through a pointer in `$v0` (`vx` at its stack offset, `vy` and
  `vz` through the pointer), the "pointer local in a block of the
  caller" mix. Written at function level with inline helpers taking `&m`
  and `&pos` (`IdentTrans03`, `Sub03`), the top comes out that way but
  `&rot` is then kept in a saved register (54 aligned); with the rest in an
  inline of its own the frame is laid out otherwise (65). Pointer locals
  in a block of the inline body changed nothing (48).

## Group 1p: `CobjetText::DrawItem` matches (79 off, 60 aligned, to 0)

- **`CobjetText::DrawLetters`'s packet edits**: both links through `ADD_PRIM_E`, the
  second packet's pointer of its own (`p2`, `q = p2 + 4`), the tag stored
  through `q`, the corners' words in locals (`xy0`, `x1`, `xy1`, `y1`)
  computed before the first packet: 26 off, 19 aligned.
- **`x - 1` in a temporary of each case** (`xh = x - 1; x0 = xh - w;` in
  the half case, `xf` in the full one, the same for `y`): the original
  computes it into `$v1` in one case and `$v0` in the other, so two
  pseudos. One temporary for both cases: 15 aligned; in each case: 11.
- **The `if`, not the ternary**: `if (!(prim[0] & 0x380000)) { gSpriteMode =
  8; ... } else { ... }` lays the branches out as the original (the `8` on
  the fall-through, in the delay slot of the jump); `!c ? 8 : e` and the
  other ternary forms keep GCC's order. 5 aligned.
- **`gSpriteLevel = 0x80` in both branches**: written once after the `if`,
  GCC moves the halving's first load above the two stores; in both
  branches, cross-jumping merges them into the join and the stores come
  first, with `0x80` loaded before them: 2 off.
- **The `do { } while (0)` around `gSpriteRed = page` dropped**: it had
  helped the old layout and now cost the last 2 (page in `$v0` instead of
  `$a2`).

## Group 1p: `Cobjet::ScreenPosition` (still 45 aligned, rotated off)

- The whole body at function level with three inline helpers
  (`IdentTrans03(&m, &pos)`, `Sub03(d, m.t, view->t)`, `Proj03(&rot,
  sxy)`): 59 aligned. The top is the original's, but `&rot` (the first
  call's argument) is CSE'd into the projection's and kept in `$s1`
  across both calls, where the original recomputes `addiu $v0, $sp,
  0x20` after the `ctc2`s of the Z scale factors. A pointer `rp = &rot`
  for all three uses (56), `rot.t - 5` for the projection's (59), and the
  two calls in an inline of their own (59) changed nothing.

## Group 1r: `Cobjet::ScreenPosition` (still 45 aligned)

Inside the whole-body inline (`ScreenPos03`), the identity and the
position copy through a nested inline taking `&m` and `&pos`
(`IdentTrans03`): the 0x1000s now go through `&m` as the original's
(`sh 0x10($a1)`, `sh 0x8($a1)`, then `0x40($sp)`). The address comes
through `$v0` and a copy to `$a1`, though, and the position is still
read at its stack offsets (48 aligned, 9 runs). A pointer local for the
position (in a block, or at the inline's top) and one for the matrix
change nothing, because CSE folds them. The subtraction through
`Sub03(d, m.t, view->t)` is 45.

## Group 1ab: `Cobjet::ScreenPosition` (45 to 40 aligned)

The translation as three `GTE_CTC2`s (as `CobjetModel::DrawPrim`'s, #704) in
place of `GTE_SET_TRANS`: 40 aligned. The ZSF as two single moves, alone
or with it, is no better (45, 40). Still 94 off: the identity's stores
and `&m` (the first item above).

## Group 1ac: `Cobjet::ScreenPosition` (94 off, 40 aligned, to 27 off, 9 aligned)

The shape first, then the registers, by `CobjetModel::DrawPrim`'s recipe:

- The body in the function itself (not an inline called from it), the
  calls to `MatMul` and `VecRotateGte` through inline wrappers:
  their stack arguments are computed straight into `$a2`/`$a0`/`$a1` and
  `&rot` is recomputed for `GTE_SET_ROT_A23` (`addiu $v0, $sp, 0x20`), not
  kept in a saved register (with the calls direct, 101-105 insns).
- `pos` and the difference read with the first word through the struct
  and the others through a pointer (`long x = pos.vx; Vector3 *p =
  &pos;`, and `long x = m.t[0]; a = m.t; x -= view->t[0]; b = view->t;`
  ...): the original's `addiu $v0, $sp, 0x10` / `0x54` bases.
- The ZSF as `CobjetModel::DrawPrim`'s two `GTE_CTC2`s with the `<< 14` in a
  variable: the lens's registers.
- No register pins: `GTE_MTC2(0, 0)`, `GTE_MTC2(0, 1)` and a plain `r`
  give the original's `$t1`, `$t2`, `$t3`, and `pos`'s struct copy then
  takes `$t1`-`$t3` too (the pins had pushed it to `$t4`-`$t6`).
- The identity through an inline taking the matrix (`Ident03(&m)`; the
  diagonal through a pointer local, `m.m[0][0] = mp->m[1][1] = mp->m[2][2]`,
  is the same) gives the original's mix (`sh 0x10($a1)`, `sh 0x8($a1)`,
  `sh 0x40($sp)`, the 0s at `$sp`), but sched1 hoists the address above
  `pos`'s copy, so it's `$v1` with a copy into `$a1` (6 aligned, 103
  insns). In a `do { } while (0)` it's `$a1` (102 insns, 9 aligned, 27
  by position), kept; but then the `sxy` copy and `pos`'s reads stay out
  of the identity's block, where the original interleaves them. The
  identity first, after the translation's stores, the copy in a `do` or
  an inline, or the address in a block's pointer local are worse.

## Group 1ad: `Cobjet::ScreenPosition` (still 9 aligned)

- Without the `do`, `&m` in a pointer local (set before `pos`'s copy,
  after it, or declared first and set after) and passed to both the
  identity and `Mul03`, or the identity before the copy: 103 insns, 14-17
  aligned (`&m` still hoisted to the top, then copied into `$a1`).
- A `register MATRIX *mp asm("$5")` there (only to see the schedule) is
  ignored by this GCC: `&m` is in `$v0`, also hoisted, though the `sxy`
  copy then lands among the identity's stores as in the original. The
  original's `addiu $a1, $sp, 0x40` comes after `o`'s loads from `$a1`, as
  if `&m` were the hard register already in sched1 (an anti-dependency on
  `o`); no source form found for that.

## Group 1af: `Cobjet::ScreenPosition` (9 to 4 aligned, the permuter)

The permuter (`-j1`, score 355 to 190 in ten minutes) put `pos`'s pointer
in a function-level local set after the identity's `do`, `p = &pos;`
before the block that reads `pos.vx` and `p->vy`/`p->vz` (in place of
the block-local `Vector3 *p = &pos;`): 27 to 22 off, 9 to 4 aligned,
`pos`'s copy and reads in the original's registers. Its other change in
the same candidate (`tz = 2; tz = rot.t[2] >> tz;`) does nothing alone or
with it, dropped.

## Group 1ag: `Cobjet::ScreenPosition` (still 4 aligned)

35 minutes of the permuter (`-j1`) from #730's base (function-level `p =
&pos;` after the identity's `do`): base score 190, nothing lower. By hand:
the identity without its `do` 103 built (6 aligned), `pos`'s copy after
the identity 103 built (20 aligned), `sxy` through a local first no
change. What's left is the prologue's schedule: the original puts `ra`'s
save before `s1`'s and the `sxy` copy and `pos`'s first load in among the
identity's stores.

## Group 1aj: the chunk's flag again (unchanged)

`-fmove-all-movables` checked against today's C: without it
`Cobjet::ScreenPosition` is the same (4 aligned) and `Seq::Start` (matched)
changes; `-fno-gcse`, `-fno-strength-reduce` and `-msplit-addresses`
don't change `Cobjet::ScreenPosition` either. The flag stays.

## Group 1am: `Cobjet::ScreenPosition` on a long permuter run (unchanged, 4 aligned)

90 minutes at `-j4`, 92k iterations, from the parked C (base 190): no
score below the base. The difference stays the scheduling of the
prologue: the original stores `$ra` before `$s1` and copies `sxy` into
`$s1` after `p` and `pos.vx` are loaded (between the identity's diagonal
and its zeros); ours copies it right after `sw $s1`, and its `pos.vx`
load waits for all of the identity's stores.

## Group D2b: `Cobjet::ScreenPosition` (still 4 aligned)

The identity without its `do { } while (0)` gives the original's prologue
and interleaving: `$ra` saved before `$s1`, the `sxy` copy and `pos.vx`'s
load among the identity's stores. But sched1 then hoists `&m` above
`pos`'s copy, where it can't be `$a1` (still `o`), and it's `$v1` with a
copy into `$a1` (6 aligned, 99 by position). An empty `do { } while (0)`
right before `Mul03` (in place of the one around the identity) keeps the
copy's arguments in place and gives the body exactly (`&m` in `$a1`, `p`
and `pos.vx` among the stores). The prologue then saves `$ra`, `$s1`,
`$s0` first and copies `view` and `sxy` late, because the block now ends
before `view` is used (5 aligned, 30 by position). 15 combinations of
boundaries (around `pos`'s copy, after the identity, before or around
`Mul03`) give 5 at best.

## Group D11b (notes, nothing kept)

`Cobjet::ScreenPosition` (4 aligned): `const` on each parameter, the same.
What is left is sched1's: without the `do` around the identity the
original interleaves the identity's stores with the reads of `pos` and
the copy of `sxy` (as there is no block boundary), but then ours puts
`&m` above `pos`'s copy. In the original the identity's stores also wait
for the copy, as if they might alias `o->m_pos`; through `Ident03(&m)`
alias.c probably sees a stack address, which can't alias a parameter's
memory (not traced).

## Group D15 (tries, nothing kept)

`Cobjet::ScreenPosition` (4 aligned). Without the identity's `do`, the
copy of `pos` read through a volatile cast (or stored through one) and
the identity's diagonal stored through volatile casts: all 6 aligned,
the same as the plain form. Volatile orders the memory references, but
`&m`'s `addiu` is not one: sched1 still places it at the top, and it's
`$v1` with a copy into `$a1`. Nested `do`s around each statement (depth
2 and 3) and `*const` on the parameters: none better.

## Group D18 (tries, nothing kept)

`Cobjet::ScreenPosition` (4 aligned). Register variables don't reach the
identity's address: `register MATRIX *q asm("$5") = &m;` (through
`Ident03(q)` or with the identity's stores written out on `q`, and `q`
passed to `Mul03`) computes `&m` into a pseudo first and copies it into
`$a1`, and CSE then stores through the pseudo (17 aligned, one insn more;
the prologue's order, `$ra` before `$s1` and the `sxy` copy among the
stores, is the original's in that form). Without the `do`, an empty
`asm volatile` between `pos`'s copy and the identity: 13; `&m` in a local
through `OPAQUE` (so the stores might alias `o->m_pos`, as D11b guessed
the original's do): 12.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `Cobjet::ScreenPosition`: marked for its 13 GTE moves (10 `ctc2`, 2
  `mtc2`, 1 `mfc2`) and nothing else. Its frame (`$ra` at 0x78, `$s1`,
  `$s0` below) is GCC's, and the parked C is 4 aligned.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D25: `Cobjet::ScreenPosition` (still 4 aligned)

Read in sched1's dump (`-dS`) without the identity's `do`: block 0 is
the whole function, and the `movstrsi` of `pos`'s copy (one insn until
final), `&m` (`addiu`, raised: set once) and the identity's stores come
in the original's order. What goes wrong is the call's argument move
`$a1 = &m`: a move into a hard register with priority 1, it loses every
cycle to the stores and computations and is placed right after `&m`'s
`addiu`, so `$a1` is live across the identity's stores through `&m`'s
pseudo and the pseudo can't be tied to `$a1` (it takes `$v1`, and the
copy stays). For the original the move must come after the last store
through `&m`.
- `OPAQUE` on `&m`'s pointer after the identity (to make the move
  depend on an insn that must follow the stores, an anti-dependence):
  the pointer is then set twice, loses the raise and is hoisted above
  the copy (`$a1` still holds `o`); a second `OPAQUE` before the
  identity keeps CSE from using an earlier equivalent, but combine folds
  the second asm into the move to `$a1` (`(set (reg a1) (asm_operands
  ...))`), which then floats up again. 6-28 aligned.
- `DELAY_SLOT_BARRIER()` after the diagonal's stores (the zeros after
  it): `&m` goes straight into `$a1` and the identity's mix of `$a1`
  and `$sp` stores is the original's, but `p`'s `addiu` (CSE'd with the
  struct copy's address, set before the copy) and the `sxy`/`view`
  copies are held above it (9-10 aligned, 21-23 by position).
- `&m` pinned to `$5` (with `OPAQUE`, and the identity written out so
  the pin isn't copied into an inline's pseudo): the hard register's set
  is hoisted to the top (13-19).

## Group D25b: `Cobjet::ScreenPosition` 4 to 1 aligned

The identity's `do { } while (0)` is gone; three workarounds put sched1's
order back instead.
- **`&m` in `$a1`.** `o` is read through a copy pinned to `$a1`
  (`register Cobjet *oo asm("$5") = o; pos = oo->m_pos;`), so pos's copy
  reads the hard register. `&m` goes in a local pinned to `$a1` too, set
  right after the copy and behind `OPAQUE` (`q = &m; OPAQUE(q);`), and
  the diagonal is written on `q` (`m.m[0][0] = q->m[1][1] = q->m[2][2] =
  0x1000;`, so `m[0][0]` goes through `$sp` as the original's). The set of
  `$a1` is then anti-dependent on the copy's read of it, so sched1 can't
  hoist it above. Without `OPAQUE`, CSE puts `&m` back in a pseudo that is
  copied into `$a1` (25 aligned). Without the `oo` pin, the copy reads
  `o`'s pseudo, and the `$a1` set floats to the top (23). `Mul03(view,
  q, &rot)` as before; a direct `MatMul` call saves `&rot` in a register
  of its own.
- **The view's copy into `$s0` first.** A `DELAY_SLOT_BARRIER()` before
  the body keeps the parameters' copies above it. Without it, sched1
  raises the copy just above the call's `$a0` move, which wins its tie
  with the `OPAQUE` on `luid`, so the copy lands below pos's copy.
- **`sxy`'s copy into `$s1` among the identity's stores.** The barrier
  holds `sxy`'s own copy at the top too, so a local copied after it and
  behind `OPAQUE` (`s = sxy; OPAQUE(s);`, then `*s = r`) takes `$s1`,
  with `sxy` left in `$a2`. 3 to 1 aligned. The `OPAQUE` can go anywhere
  between the barrier and the call (the same 1).

Left: that copy (`addu $s1, $a2`) comes just before pos.vx's load, where
the original has it just after. sched2 sees the two ready together (both
priority 1). By the sched.c ranking, the load wins when the move is data
dependent on the insn just scheduled (the `OPAQUE`) and the load isn't;
when both are (an asm reading `x` and `s`), the move is ranked first,
but the load has "a greater potential hazard" and goes first anyway.
Tried, all 1 aligned or worse: the `OPAQUE(s)` in eight places, `s` set
through an asm reading `x` or `y` (`"=r"(s) : "0"(sxy), "r"(x)`), `s`
pinned to `$s1` (3, 23 with `OPAQUE`), the view pinned to `$s0` (11),
`pos.vx` read through `p`, `*const` on each parameter and on all three
(no change at 4 or at 1). The asm with a memory input (`"m"(m)`) after
the stores orders the `$a1` move in sched1 but adds a pseudo that local
alloc doesn't tie (an asm has no insn code for `combine_regs`), so it
costs a copy (8-12).

## Group D25c: `Cobjet::ScreenPosition` matches

The last move was sched2's, and `-fsched-verbose=5` showed why. `OPAQUE(s)`
with `s` in `$s1` makes reload copy `$a2` into `$s1` just before the asm
(insn 300), so the move is true dependent on nothing but the barrier, and
the asm (`$s1` in and out) depends on the move. The asm also keeps the
`REG_DEAD` note for `$a2`, which sched.c reads as a use after reload, so
it can't be scheduled before the call's `$a2 = &rot`. Scheduling backwards,
the six zero stores take a cycle each and keep pos.vx's load blocked (a
load right before a store); in the first cycle after them the load is
still blocked, and the asm, with the largest `luid` of the ALU insns left,
takes that cycle. The move only becomes ready the cycle after, when the
load is free again: the load wins on its potential hazard and goes last.

So the move must be ready in that cycle with nothing above it in the
ranking. Read `sxy` through a copy pinned to `$a2` behind `OPAQUE`, then
copy that into the plain local:

```c
register long *t asm("$6") = sxy; // read after the barrier
OPAQUE(t);                        // the copy into $s1 a move of its own
s = t;
```

The asm is `$a2` in and out, needs no reload, and `s = t` is an ordinary
move into `$s1` with a `luid` above `p`'s `addiu`. It takes the cycle after
the stores, and the load the one after: `lw $v1, 0x10($sp)`, `addu $s1,
$a2`, the stores, as the original. `s` pinned to `$s1` as well matches
too; `t` left a pseudo doesn't (it takes `$s1`, the asm needs reload's
copy again: 1 aligned). Without the `$a2` copy, `s` pinned to `$s1` has
its set merged into the parameter's copy at the top (16 off), or with
`OPAQUE(s)` pulls the load up (28-35 off).

