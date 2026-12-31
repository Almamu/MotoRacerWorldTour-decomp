# The game's chunk_66: a bit stream, CD reads, planes (#67)

The bit stream that chunk_45's settings are written to and read from,
over plain words or over halves of words kept in 16-byte blocks; CD
sector reads with retries; a pack of entries loaded from a file; an
object of settings with a "placed" flag; planes stored as a normal and a
31-bit distance. One file, `src/langimg/chunk_66.cpp`,
0x800950B0-0x80097128.

59 functions: 55 match, 4 are parked, none is still asm (after group 5, wave 3).

## The settings

GCC 2.91.66 (`BitStream::AtEnd`'s registers came out right only with it),
`-G8`, split addresses (`CollEdge::Direction` builds the sine table's address
with `lui`/`addiu`), divisions without checks, five small globals
(`langimg.chunk_66_*`).

## The types

- `Bits66` (now bitstream.h's `BitStream`): the stream. The words (`m_words`) or the blocks (`m_blks`),
  the position in each, how many words and halves are left, the size, a
  mode (2 when written), whether the words are its own to free, and the
  bit in the current word.
- `Plane66` (now plane.h's `Plane`): a pointer to the normal and one word holding a 31-bit
  distance and, in its top bit, the side of the normal (`m_d : 31`,
  `m_flip : 1`).
- `Obj66`: an object with a rectangle, a size, values set by setters that
  clear its "up to date" flag (0x38), the one placed before it (0x50), a
  sub-object (0x98, with a vtable at 0x14) and a sub-struct at 0xA0.

## The functions

| Function | State | Notes |
|---|---|---|
| `RenderState::FaceIsFront`, `World::Draw` | match | a face's light test; the models drawn through chunk_65 (group 5, wave 2) |
| `Screen::Place` | matches | the layout against the neighbours (group D4) |
| `World::SetAnchor` | matches | a track point into the camera's frame (Group 5, wave 6) |
| `NameListFind` to `Screen::PlaceDepth` | match | a lookup by name, the constructor, setters, the placement |
| `Screen::UpdateLens` | matches | a view's projection set (third pass) |
| `Screen::AllocOt` | matches | the sub-object made and called (group 5, wave 3) |
| `Screen::FreeOt` to `Vrm::FindChunk` | match | a virtual call, a rate, a lookup by id |
| `Vrm::Load` | matches | a pack loaded, its LPAL entries made absolute |
| `Vrm::Free` | matches | the pack freed |
| `CdReadVolume` | matches | the disc's sector 16 kept, the path reset (third pass) |
| `CdShellOpen` to `CdReadRawRetry` | match | the CD's shell, sectors read, retried |
| `BitStream::Clear`, `BitStream::Rewind` | match | the stream emptied, back to its start |
| `BitStream::Alloc` | matches | the stream over a buffer (Group 5, wave 4i) |
| `BitStream::Free` to `BitStream::Copy` | match | the stream freed, its words and bits, its copy |
| `BitStream::WriteVar` | matches | a value written with the first width it fits (group 5, wave 3) |
| `BitStream::ReadVar` to `Plane::Dist` | match | a varargs read, planes |

- **A varargs list read with PsyQ's `va_arg`, the named argument
  copied.** `BitStream::ReadVar` keeps the width in a register and the named
  argument in its stack slot: `int w = n;` and `w = va_arg(ap, int);`.
  Reassigning `n` itself kept it in memory; a pointer walked by hand
  loaded before adding.
- **`n = 32 - n` in place.** `BitStream::Read` and `BitStream::Write` compute
  the shift into the parameter's own register: `n = 32 - n; return (int)(v
  << n) >> n;`.
- **A product in each local.** `Plane::SetPoint`'s three `MULSHIFT`s matched
  as three locals summed; `Plane::DistXZ`'s two as `d = ...; d += ...;`;
  `Plane::Dist` with the shift a literal, not a variable.
- **Bitfields for a flag in a word's top bit.** `if (p->m_flip)` tests
  the word's sign, `p->m_d` reads it with `sll`/`sra` by 1, and storing
  both makes one masked store (`Plane::SetPoint`).
- **An `int` stored into a `short` is loaded as a halfword.**
  `Screen::GetRect` reads the rectangle's `int`s with `lhu`; the fields are
  `int`s (the constructor stores whole words to them), GCC narrows the
  load.
- **A callee's return.** `NameListFind`'s registers after
  `strupr` (a string upcased) needed it to return `char *`.
- **The test that controls the loop.** `NameListFind` loops while the
  result is -1, the count an inner `break`: `for (i = 0; r == -1 && i <
  n; i++)`.

## Third pass

- `Screen::UpdateLens` matches: the view's projection (at 0xA0) given the
  view's two sizes, then chunk_65's projection maths through an inline
  function (`Proj66Set`, the body of `CameraLens::Update`), the result passed
  to the owner at 0x9C. The two sizes are read into locals before either
  is stored (`int x = o->m_08; int y = o->m_0C;`), as the original's
  loads; stored as read, the first store came before the second load.
- `CdReadVolume` matches: sector 16 read into `gCdVolumeSectors` and copied to
  `gCdVolume` as a 0x800-byte struct of bytes (GCC's copy loop with its
  alignment test), the path at `gCdPath` reset to `"\\"` and the
  volume's name copied 0x35 bytes before it. The `"\\"` is an inlined
  `strcpy`: its 2 bytes come from a 4-byte `.rodata` word, `gCdRootPath`.
  A literal goes to `.sdata` here (`-G8`); a `const char[4]` with
  `__attribute__((section(".rodata")))` gave the place, but read where
  its initializer is visible, GCC folded it into a fresh literal, again
  in `.sdata`. Declared `extern` before the function and defined after
  it, the copy reads `gCdRootPath` (`*(Root66 *)gCdPath = *(Root66
  *)gCdRootPath`).

## Group C large functions

- `Screen::Place` (an object laid out against its neighbours at 0x54 to
  0x60, or by its sizes, then its edges and centre) is written and parked,
  334 off. Its branches are the original's: a size above 1.0 (16.16) is
  absolute, else a fraction of the whole read inside that branch (an
  inline function taking the whole by pointer, so the `lw` stays in the
  branch, and returning an `int`, so the shift stays `sra`); the result is
  set before the clamp's call (`r = 1; Screen::RectMin(&rc);`), which keeps
  it in `$s1` as the original. What differs is the tails: GCC merges the
  branches' final `+ 1` into one block where the original repeats it in
  each branch's delay slot, which shifts the rest. Obj66's 0x18 to 0x34
  are now named (the inner edges, centre and size).

## Group 5, wave 2

Both GTE functions are C around single GTE instructions.

- `RenderState::FaceIsFront` (whether a face turns away from the light: two edges
  normalised by chunk_65's `Vector3::ShiftTo22Bits`, their outer product with `op`,
  normalised, rotated, against the first vertex's position scaled by the
  renderer state's 0x24, through the light matrix) matches. The moves
  between the GTE and the stack all go through `$t3`: one local `t`
  (group 2ac's wave 4 dropped its `register ... asm("$11")`), one `GTE_CFC2`/`GTE_CTC2`/`GTE_MFC2` and one C load or
  store at a time, which lets GCC put other work between them as the
  original does. The rotation is saved in a local `int m[5]` and put back.
  The last flags and MAC1 are read in one `asm` with two outputs
  (`GTE_GET_FLAG_MAC1`): as two moves GCC gave them the same register.
- `World::Draw` (chunk_65's renderer state set up in the scratchpad from
  the screen, the rotation and translation doubled, the stack moved into the
  scratchpad around `World::DrawObjects`, the matrix put back) matches. What it
  took: the state's address set in `$t9` by an `asm` (`lui $25, 0x1F80`;
  assigned in C, GCC loaded the screen's pointer before the prologue's
  stores); the screen's corners added in place (`x += sc->m_08; g->m_02 =
  x;`, which keeps the `lw`s: added in the store, GCC narrowed the loads to
  `lhu`); the two shorts copied through an `int` each in a block of its own
  (the original's `lh`; directly, GCC copies with `lhu`); the packet and
  vertex pointers, the ordering table and the count stored in the order
  that schedules as the original's (`m_0C`, `m_10`, `m_08`, `m_1D`, found
  by trying the 24 orders); the view's range test nested (`if (v < 9) { if
  (!(v < 7)) ...`), which GCC doesn't fold into one unsigned compare; and
  the eight doubled words computed into locals before the eight `ctc2`s.

## Group 5, wave 3

- `Screen::AllocOt` (the scale set, then the object at 0x98 made if needed and
  given n and x) matches, from 42 off. The scale is stored in both branches
  of the `if` (`s->m_44 = 0x1555;` / `= 0x1000;`): cross-jumping merges the
  two stores into one, and the constant is set in `$v0` on each path, with
  the `j` over the second, as the original's. Through a local or a `?:`, GCC
  set 0x1000 first and overwrote it in the branch's delay slot. The object is
  made inside the test of one `if` (`if (o->m_98 || (o->m_98 =
  OtBuffer::OtBuffer(...))) { r = ...; }`), so the failure shares the one return
  of `r` (kept in `$s3`, as in the original) instead of returning 0 early.
- `BitStream::WriteVar` (a value written with the first width of a list it fits)
  matches, from 38 off. The range's two ends are locals (`lo = -lim; hi =
  lim - 1;`), which put `lim` and `-lim` in the original's registers, and the
  next width is read in the loop's test (`while ((w = va_arg(ap, int)) !=
  -1)`): the bottom test then reads it into `$v0` and copies it to `w` in the
  back branch's delay slot, as the original does.
- `World::SetAnchor` stays parked (28 off at best, from 43): the translation's
  three words read into locals and moved with three `GTE_CTC2`s, the vector
  stored y, z, x, get the stores' order; the camera and course loads are
  still in the other order.
- `Vrm::Load` stays parked: the original computes `size - (size - x)`
  from two copies of the size; every way of writing it (a temporary, a copy
  of the size) folds to `x`.

## Group 5, wave 4

- Tried and failed: wave 3 went back to `BitStream::Alloc` (the stream over a
  buffer, 13 off, registers) and got it no closer. It is left for a fresh
  idea rather than another round of the same shapes.

## Group 5, wave 5

- `BitStream::Alloc` (13 off): the original loads the sixth argument into
  `$v0` and the fifth into `$v1`, GCC the other way round. A local for the
  rounded size, the rounding in the test, the minimum as an `if` either way
  round, the roundings' order: 13 or worse (40 with the local).

## Wave 4g: register priorities from the dumps

- `BitStream::Alloc` (13 off): `tools/regprio.py --local` shows why the byte
  count gets `$v1`: its stack load comes first in sched1's order, so it's
  live across block 0's local `size >> 2` (in `$v0`, allocated before any
  global) and can't take `$v0`; in the original the load comes after that
  value dies. Splitting `n` into one block-local variable per `if` makes
  them short but changes nothing else; statement swaps, the rounding
  inside the condition, a new variable for it and `-fno-schedule-insns`
  were all no better.

## Wave 4h

- `BitStream::Alloc` (13 off): the `.greg` dump says why the first block's
  `n` takes `$a0` where the original has `$v1`: `$v1` is free, but `h` and
  `bytes` (both conflicting with `n`) prefer it, and global alloc's first
  pass skips registers another conflicting pseudo prefers (and never takes
  a register for the first time in that pass; `$a0`, a parameter's, is
  already used). Splitting `n` in two (one per block) or writing the
  minimum as an if, an if/else or `n = bytes >> 2; if (n >= left) n =
  left;` changes nothing (12 to 14).

## Group 5, wave 4i

- `BitStream::Alloc` matches: the rounded byte count in a variable of its
  own (`u32 by = (bytes >> 4) << 4;`, where the parameter was reassigned)
  together with a block-local `m` for the first block's minimum (where the
  two blocks shared `n`). Both are the preferences wave 4h's `.greg` read
  showed pushing `n` off `$v1`; each change alone was tried before and
  gave 13 and 40.

## Group 5, wave 6

- `World::SetAnchor` matches (from 43 off), in four steps: the camera read
  first and its `y` computed before the track point's address (31); `x`
  and `z` shifted, then offset, then each shifted down as it's stored, `vy`,
  `vx`, `vz` (15: the original interleaves the two); the translation moved
  with three `GTE_CTC2`s from fresh block-local copies read `y`, `z`, `x`
  (4: with `GTE_SET_TRANS`, or the function's own `x`, `y`, `z`, reload
  loads all three into `$t1`-`$t3` in operand order); and
  `ApplyRotMatrixLV` declared returning its `Vector3 *` (0, found by
  `tools/sweep.py ret`).
- `Vrm::Load` (65 off) still folds `size - (size - x)`: the inner
  `size` as `*&size`, `((int *)&size)[0]`, through a pointer, a copy in a
  local, or both subtractions in inline helpers all give the folded code.
  The original's `lw $a3` / `addu $v1, $a3, $zero` is two pseudos for the
  one read, so combine had something it couldn't fold through.

## Group 5o, wave 4

- `Vrm::Load` from 27 off aligned to 15: the `size - (size - x)`
  no longer folds. The inner size is updated in place and the outer one
  is a copy made before it: `int t = size; int r = t; ... t -= k; r -= t;
  size = r;`. Combine can't substitute `r`'s copy into the last
  subtraction across `t`'s update, so both `subu`s stay (and the copy,
  the original's `addu $v1, $a3, $zero`). Then the image's two pointers
  through one offset variable (`y = x + 8; a = h + y; y = x + 16; b = h +
  y;`, the original's `$t0` twice; 23 to 17), `h[1]` in a local added to
  `m += 16` (the original's `addiu $v0, $v0, 0x10`), and the PLAL fix-up
  as `p[2] = (int)gVrmData + p[2]` (the `addu` operands' order). Left:
  the stores of the count and the entries' pointer in the other order,
  `size`'s load first, and so the count, the entries' pointer, `h[1]` and
  the copy in other registers. Tried: the entries' pointer not in a local
  or through `gVrmChunks`, `h[1]` or `size` read earlier, the copy made
  later, a dead store after the last use of each (#558), `(char *)(e +
  n)` for the data's start, `-fno-schedule-insns` (19).

## Group 5p, wave 4

- `Vrm::Load` (15 aligned), looked at again. `h[1]` is `*(h + 1)`,
  which GCC 2 marks as in a struct, so it can't alias the scalar globals
  and the scheduler is free to move it; `h[0]` is not, and stays after
  the stores before it. The entries' pointer computed before the count's
  read (`e = (Ent66 *)(h + 2); gVrmChunks = e;` first): 14 aligned, not
  kept for one. One pointer for the entries and the data (`p = h + 2;
  gVrmChunks = p; p += m; gVrmData = p;`, the original's `$v1` for
  both) gives the count `$a1` as the original but 18 to 21 aligned, with
  `h[1]` read between the stores (as the original's order suggests) no
  better.

## Group 2t, wave 4

- `Screen::Place` (86 off aligned), looked at again: what the original's
  tails show. Every leaf of the width's tree ends with a `j` to one shared
  `sh $v0, 0x14($sp)` (`rc.w`), its last instruction in the delay slot:
  the `+ 1` of the branches that have one, the `sra` of each arm of the
  size's inline. The `+ 1`s are not cross-jumped into one block although
  they are identical (`addiu $v0, $v0, 1`), so the shared store is the
  source's: each leaf sets a local and `rc.w` is stored once after the
  tree. The leaf that sets the width first (a right neighbour and a size)
  stores `rc.w` itself, reads it back as a short and stores `rc.x` in the
  delay slot of a `j` past the shared store; the fail block is `j` past it
  with `sw $zero, 0x38($s0)` in the slot. In the no-neighbour leaf the x
  is an `int` in `$a0` (`lw` of `m_74`, not `lhu`), set from either arm
  and used in `m_10 - m_78 - x`. Written that way (`int x, w;`, `rc.x =
  x = ...; w = ...;` per leaf, `rc.w = w;` after the tree, the size-first
  leaf through `goto y`), the jumps and delay slots of the x half come out
  as the original's, but the loads are `lw` (int `x`, `w`) and the
  aligned count is worse: 125; `short x, w` 145 (281 by position, from
  334); the y half written the same way 134 to 230. Not kept.

## Group 2x, wave 4

- `Screen::Place` from 86 to 80 aligned: a greedy `tools/sweep.py` pass,
  `o->m_20`'s and `o->m_FA`'s stores in `do { } while (0)`.
- `Vrm::Load` from 15 to 13 aligned (18 to 21 by position): greedy,
  `gVrm = h` in `do { } while (0)`.

## Group 2ab, wave 4

- `Screen::Place` (80): `Size66` as a `?:` or an if/else into a local is
  still 80, and as a macro it is 95.

## Group 2ac, wave 4

Workarounds in matched functions:

- `RenderState::FaceIsFront`: the `register int t asm("$11")` pin is gone; a plain
  `int t` matches. `GTE_GET_FLAG_MAC1` (one asm for the flags and MAC1)
  stays: as `GTE_CFC2(y, 31); GTE_MFC2(x, 25);` the unused flags take
  `$v0` (the original's `$v1`). `g` in `$t9` is chunk_65's renderer state,
  a global register, not a workaround.
- `World::Draw`: the `lui $25, 0x1F80` asm stays. As `g = (Rnd66
  *)0x1F800000;` the screen's pointer is still loaded before the prologue.

## Group 2ad, wave 4

- `Vrm::Load` (13 aligned): a 24-minute `-j1` permuter run. Its best
  (450 from 600) reads the count before the buffer's store (`n = h[0];`
  before `gVrm = h;`, the original's `lw $a1, 0($s0)` after the
  `sw`, but scheduled): 19 by position (from 21), still 13 aligned, with
  or without the store's `do { } while (0)`. Not kept.

## Group 2af, wave 4

- `Vrm::Load` from 13 to 2 aligned (21 to 6 by position): an
  exhaustive sweep of which variable each value of the top lives in
  (`tools/sweep.py edits` with a generated spec: the count, the entries'
  pointer, the count times 12, the data's pointer, the size and its copy,
  `h[1]`, the image's offset and the four updates, each in a fresh
  variable or one whose values are dead by then; the three in-place
  updates fixed; `h[1]`'s read at three places). 940 assignments with
  `h[1]` read just before the offset gave 9 aligned; read right after the
  count's store, 3 (every register as the original's). The winner: the
  entries' pointer and the size's copy in one variable (the original's
  `$v1`, which also holds the data's pointer through the store), the
  count's variable separate from the offset's. Then moving the entries'
  pointer above the buffer's store and the size's read after the count's
  (86 placements): 2. Left: `DrawSync`'s `$a0 = 0`, the entries' pointer
  and the buffer's store scheduled in another order, and the size read
  after the multiply's first `sll`. A 35-minute `-j1` permuter run from
  there (20,000 iterations) found nothing below its base.

## Group 2ag, wave 4

- `Vrm::Load` (2 aligned, unchanged). Flags, each added to the
  chunk's (none) by `tools/try_func.py --cflags`: `-fno-schedule-insns`
  17, `-fno-schedule-insns2` 33, `-fno-gcse` 6, `-O1` 43, the
  strength-reduction, expensive-optimizations, rerun-cse and
  delayed-branch switches 13 to 20; the rest (scheduling variants
  `-fschedule-insns`, `-fmove-all-movables`, the cse jump switches,
  regmove, caller-saves, force-mem/addr, ...) change nothing. The
  `do { } while (0)` around the buffer's store can't give the original's
  top: the `.sched` dump (`-dS`) shows the first insn after the loop
  notes (the count's load) made a barrier that every later insn depends
  on, `DrawSync`'s `$a0 = 0` included, while the original sets `$a0`
  right after the call's result is copied, above the count's load. The
  original's top has no barrier there. Sweeps without it: 3000 random
  dependency-respecting orders of the top's 20 statements, each with one
  or no statement in `do { } while (0)` (best 5 aligned, all with a
  `do`); 1500 local reorderings of the committed assignment without the
  `do` (16 at best: the committed assignment needs the barrier). Every
  assignment again without the barrier (79,117 for one `h[1]`
  placement) is too many for `-j1`; group 2af's best plain one was 4.

## Group 2ah, wave 4

- `Vrm::Load` from 2 aligned (with the impossible `do { } while (0)`)
  to 3 aligned plain (10 by position): a pruned search instead of the
  79,117-assignment sweep. Best-first: from the committed form and group
  2af's two keeps, all without the `do` (18 aligned each), expand the best
  state not yet expanded by every one-step change (one value moved into
  another live-compatible variable or a fresh one; one of the top's
  statements moved to another place its uses allow; the data's pointer
  inline in its store or not), queue the changes no worse than their
  parent, repeat. 2500 compiles reached 3 (from 4 after 23 compiles, a
  long plateau, 3 at compile 2036); 500 more from there with one aligned
  of slack found nothing. The kept form has every register as the
  original: the entries' pointer set first and stored right after the
  buffer's store, the size read after the count's store, the size's copy
  in its own variable and the result back in the entries' variable.
  Left: `DrawSync`'s `$a0 = 0` comes after the entries' pointer, not
  first, and the entries' store and the size's read are scheduled above
  the count's load (the original: count, size, `h[1]`, then the entries'
  store). Committed for the honest base, although it counts one more.
- Sibling ranking (C-side Jaccard and opcode ratio, against every matched
  function of both executables and every parked one): the best whole
  scores are `Screen::Place` 0.51 C-side against `Screen::Init` (same
  chunk, but 0.26 by opcodes), `QuatMatrix` 0.41 by opcodes against
  chunk_67's `QuatRotate` (a quaternion rotating a vector, written as
  whole expressions), `MenuBdVitesseDraw` 0.43 against parked
  `CModuleMr3::ProgressGaugeDraw`, `CardTask::DrawGaugeAt` 0.40, `MenuConfigurationShow` 0.40,
  `CardDirRead` 0.37. No mirror (a real one is ~0.95); nothing ported.

## Group 2ai, wave 4

- `Vrm::Load` (3 aligned, unchanged). Group 2ah's best-first search
  again, its compiles four at a time, with a budget of 20,000 and one
  aligned of slack, seeded from the committed form and group 2af's two
  keeps (all without the `do { } while (0)`), the moves as before (one
  value into another live-compatible variable or a fresh one, one of the
  top's statements moved to any place its uses allow, the buffer's store
  and the count's read included, the data's pointer inline or not):
  20,067 compiles in under 100 minutes. Nothing below 3: 4823 of the 22,181
  forms seen are 3 aligned (10 by position at best), a plateau so wide
  that the 203 states expanded were all 3s and the slack never reached a
  4. The best-first search can't leave that plateau; group 2ah's
  committed form stays.

## Group D4

**`Screen::Place` matches** (80 aligned before). Read against jump2's
cross-jumping, which merges the insns before a jump with those falling
into its label, the original's tails are each leaf storing `rc.w` (or
`rc.h`) itself: the shared `sh` they jump to is the last leaf's. What it
took, in the x half and the same in the y half:
- the fail block (`o->m_placed = 0`) as the `else` of the right (below)
  neighbour's `placed` test, labelled for the other branches' `goto`s:
  that is where the original lays it out, between that neighbour's
  leaves and the no-neighbour leaf;
- the no-neighbour leaf's position as an `int x` (`lw` of `m_gapLeft`),
  the size first (`if (o->m_posX != 0x7FFFFFFF) x = Size66(...); else x
  = o->m_gapLeft;`), then `rc.x = x` and the width from `x`; its last
  arm then matches the left-only leaf's for long enough to be its shared
  tail;
- the right (below) neighbour in a local of that branch (`Screen *c`):
  `$v1` there, as the original's;
- in that neighbour's leaves, the size stored through an inline taking
  the field's address (`SizeTo66(&rc.w, ...)`, a store in each arm), so
  the later `e - rc.w + 1` reads `rc.w` back (`lhu`) as the original
  does after the join;
- the done block: the edges written `rc.x + rc.w - 1 - o->m_marginRight`
  (GCC folds that into the original's `m + 1` and subtraction; the
  `- (m + 1)` form folded the other way), the centres' chained stores
  as `o->m_FC = o->m_F8 = ...`, and the stores in the order x, w, y, h,
  left, right, top, bottom (found by a sweep moving each statement to
  each place); the two `do { } while (0)`s of the earlier sweep are gone.

## Group D12

**`Vrm::Load` matches** (3 aligned before). Read from the `-dS`
dumps:
- For GCC the loads through `h` never alias the `$gp` globals. `h` is
  a copy of the call's `$v0`, so alias.c gives it the hard register as
  its base, and a register base never conflicts with a symbol. So the
  stores float free of `h[0]` and `h[1]`, while the original keeps the
  count's store before `h[1]`'s load and the entries' store after it.
  The two stores made volatile (`*(volatile int *)&gVrmChunkCount = n;`,
  and the entries' stored after `k = h[1];`) keep that order. Any two of
  the count's store, the entries' store and `h[1]`'s read made volatile
  give the same, as long as the entries' store is one of them.
- That left `DrawSync`'s `$a0 = 0` under the entries' pointer (`addiu
  $v1, $s0, 8`). In sched2 the two tie at the top (priority 1, no
  unit), and the later luid goes lower. In sched1 the pointer lost that
  tie because its variable `e` was set twice (the entries, then the size
  cut). sched1's `adjust_priority` only raises a pseudo that is set
  once, so the pointer kept priority 1 and the move won on the hazard
  rule. With the size cut written straight into `size` (`size = r -
  t;`), `e` is set once: sched1 raises it and places it under the move,
  sched2 keeps that order, and the result is the original's.
