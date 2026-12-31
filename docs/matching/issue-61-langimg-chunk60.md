# The game's chunk_60: pools, ids and frame buffers (#61)

Small C++ classes the menus are built on: a buffer of frames (an
ordering table for each of two frames, with vtables `_vt.12OtBufferBase` and
`_vt.8OtBuffer`), pools of items of a fixed size, ids handed out with
reference counts and linked items, a holder of four of these, entries
dispatched once for each parity of the frame, and a menu's entries
searched and chosen. Three files: `src/langimg/chunk_60.cpp`
(0x80089200-0x8008A70C), `chunk_60b.cpp` (`WorldView::AddSector` alone; built
with `-fno-rerun-cse-after-loop` until Group 5ad) and `chunk_60c.cpp` (0x8008A91C-0x8008B208).

51 functions: 45 match, 2 are parked, 4 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, seven
small globals (`langimg.chunk_60_*`), as chunk_71 and chunk_72; chunk_60b
had `-fno-rerun-cse-after-loop` too (Group 5, wave 6), dropped in Group 5ad.

## The functions

| Function | State | Notes |
|---|---|---|
| `ScreenList::Find` | matches | an entry that can be chosen, searched down or up |
| `ScreenList::Select` to `Screen::Delete` | match | an entry chosen, its menu sound |
| `LensSetup` | matches | a projection's derived values (third pass) |
| `OtBufferBase::OtBufferBase` to `OtBuffer::SetSize` | match | the frame buffer: constructors, destructor, its frames, its allocation |
| `OtBuffer::Clear` | matches | the frame's ordering table cleared (Group 4 pass) |
| `OtBuffer::~OtBuffer` to `IdTable::Reset` | match | the pools and ids: constructors, destructors, allocation, reset |
| `IdTable::Ref` | matches | a reference to an id (group 5, wave 4) |
| `IdTable::Release` to `WorldView::BeginFrame` | match | an id released, the pool of 0x68-byte items, the holder |
| `WorldView::Draw` | matched | a view drawn and its sizes |
| `PiecePool::NodeListAddChain` | matches | a chain of nodes added to a list |
| `WorldView::ReleaseOld` | matches | the entries past their frame released (`-fmove-all-movables`) |
| `WorldView::MakePackets` | matched | an entry's faces made into packets (Group 5ad) |
| `WorldView::AddSector` | matched | a sprite's node from the pool, chunk_60b (Group 5ad: matched once `-fno-rerun-cse-after-loop` was dropped) |
| `WorldView::BuildPending` | matches | the entries of this frame dispatched once |
| `WorldView::PlacePoints` | matches | a group's points seen from the camera (Group 4 pass) |
| `WorldView::Project` | matches | a strip's points projected into the scratchpad (group 5q: compiled after all) |

- **An empty constructor's loop.** `IdTable::Alloc` allocates an array of
  36-byte items and then counts down to -1 doing nothing: the loop GCC
  emits for `new T[n]` when `T` has a constructor that does nothing
  (`T36() {}`).
- **Deleting destructors.** The `(p, flags)` functions call the
  destructor's body and `__builtin_delete` when `flags & 1`; a holder's
  destructor calls its members' with 2.
- **`int`, not pointer arithmetic.** The frame buffer's size is
  `a + n * 2` on `int`s; as `u16 *` arithmetic it was close, and one
  function still matched, but `OtBufferBase::SetSize` needed the `int`s, and
  `OtBuffer::SizeOk` the order `a + n * 2`.
- **A virtual call through the vtable's entry.** As chunk_23 and chunk_45:
  `VCALL`, with the vtable at 0x14 here.
- **A global read two ways.** `gPacketNext` is one of the file's small
  globals (`%gp_rel` everywhere) except in `OtBuffer::Clear`, which reads it
  with `lui` and `lw` into one register: a declaration this file
  can't give with one symbol.

## Third pass

- `LensSetup` matches: it is chunk_65's matched `CameraLens::Update` (a
  projection's focal length, half-height and angle, through `ratan2` and
  the table `gTanTable`) on this file's `Proj60`, written the same way.

## Group C: more functions

- `WorldView::AddSector` (a sprite's node taken from the holder's pool and filled
  from the game's table) is written and parked, 121 off: the code is the
  original's, with the pool's pop as an inline function (`Take60`), but the
  original leaves the second test's delay slot empty and loads -1 after
  the table's pointers where GCC fills the slot with the -1, which shifts
  everything after by one instruction.

## Group C near-misses

- `ScreenList::Find` matches. The downward search is a `while (1)` with its
  bound tested first inside (`if (i < 0) break;`), the found test after
  the work, and `i--` last: GCC doesn't rotate that loop, so it keeps the
  original's test at the top and indexes the entries afresh each time.
  As a `for` loop it was rotated (13 off); a `goto` loop came out worse.

## The `$fp` pass

- `WorldView::ReleaseOld` releases the entries past their frame: each one's four
  node chains for this parity given back to the lists at 0x3C and 0x4C
  (`PiecePool::NodeListAddChain`), and those two frames old unlinked, their id released
  and put back in the pool. `Ent60` and `Cnt60` filled in for it (the
  entries' list at 0x2C is the pool's first word). `frame - 2` sits in
  `$fp` in the original: a local set inside an `if (e)` around a `do`
  loop gives that (`while` computes it before the test). The constant 1
  for `rm == 1` is built in `$a2` ahead of the loop: chunk_60 is built
  with `-fmove-all-movables` now, which matches it with no change to the
  C. (An earlier note said the flag broke other functions here; with
  today's C every matched function in the chunk still matches, and the
  parked ones are as far off as before.)
- `OtBuffer::Clear` reads `gPacketNext` through a second linker symbol now,
  `gPacketNext_far` in `linker/langimg/undefined_syms_manual.txt` (see "A
  second linker symbol" in the techniques): the address is the original's,
  `lui` and `lw`. Left: the value loaded into `$v0`, where the original
  loads it into `$v1`, the `lui`'s register (2 off; the scalar form is 3).

## Group 4

Rebased onto `-fmove-all-movables` (#321); the parked `IdTable::Ref`
and `WorldView::AddSector` are as far off with it as before (41 and 121).

- `WorldView::PlacePoints` matches: each point of a group (the list at 0x1C) is
  placed in the camera's view, its offset from the camera
  (`VecSubTo`) shifted down by 5 and rotated through the GTE in two
  halves of 15 bits, the high one with `mvmva` unscaled (`sf=0`) and
  shifted back by 3, the low one scaled; the sum at 0x18. The split
  keeps the sign on both halves (`x = -x; hi = -(x >> 15); x = -(x &
  0x7FFF);`), the low half in the value's own variable. The offset is
  read through an inline taking `&u` (the first load at the stack
  offset, the others through the address); read in the function, all
  three went through a register or all through the stack.
- `WorldView::Project` is listed in `config/langimg/handwritten.txt`: a loop
  software-pipelined by hand, entered in its middle with a pointer set 8
  below its first store, `rtps` without the two `nop`s.
- `OtBuffer::Clear` matches: `gPacketNext_far` declared as an `int` (small)
  rather than an array, so GCC reads it `$gp`-relative and maspsx, the
  name not being in the chunk's small globals, writes the assembler's
  `lw` macro, which loads into the `lui`'s register; a `register int r
  asm("$3")` for the value gives the original's `$v1` (without it, `$v0`,
  the 3 off the earlier note mentions).
- `WorldView::Draw` (parked, 11 off) draws a view: the GTE's far colour
  and depth cueing cleared around chunk_60's three passes and chunk_61's
  `WorldView::DrawSectors`, through a register variable on `$t2` as the
  original's; then the view's half sizes and their maxima, and the size
  its far plane needs (`gWorldViewFrameLines`, from the setting `gWorldViewFrames` or
  `gWorldViewFramesRace2P`). What it took: the first difference computed twice
  (`o->m_5E = (o->m_40 - o->m_3E) / 2;` then `d = o->m_40 - o->m_3E;`,
  the original's copy), the two sizes read back as `u16` locals after
  their differences and sign-extended into `int`s that are tested and
  divided by, and the three quotients as ternaries (`a = x ? ... : 0`,
  the zero in the `else`'s delay slot and a `j` over it). Left: the last
  maximum, where the original copies the previous one to `$a0` before
  the test.


## Second wave

- `WorldView::Draw` from 11 off to 8: the GTE's zeros written as constant
  operands (`"r"(0)`, three `ctc2`s in one `asm`, then two) rather than
  through a register variable set to 0. Reload loads the constant into
  `$t2` after the argument's copy to `$s0`, where the original has it; the
  register variable's `addu $t2, $zero, $zero` was scheduled first. What's
  left is the last maximum's copy (`addu $a0, $a2, $zero`), which GCC
  propagates. The permuter keeps it only when the first maximum's variable
  is assigned again after the copy, which isn't real code.

## Group 5, wave 4

- `IdTable::Ref` matches, from 41 off. Two `tools/sweep.py swap` rounds
  put the new item's stores in the original's order (`m_0C`, `m_10`,
  `m_14`, `m_next`, 30 then 29 off). What was left was at the end: the
  original adds `m_items` and the item's offset again for the return,
  after the list's stores, so the return is `&o->m_items[k]`, not `t`
  (1 off). The last difference, `addu $a2, $a3, $v0` for the reference's
  address with the index's offset first, only came with the sum written
  as an int, `(Ref60 *)(i * 4 + (int)o->m_08)`: as a pointer sum
  (`i + o->m_08`, `&o->m_08[i]`, `&i[o->m_08]`, through `u8 *`) the
  array's address comes first.
- `WorldView::Draw` from 8 off to 4: the last maximum written with the
  quotient set before the copy (`t = ...; k = s; if (k < t) k = t;`) keeps
  the original's copy; the quotient takes `$a1` and the copy `$v0`, where
  the original has `$v0` and `$a0`. The other way round (`k = quotient;
  t = s;`) the copy is propagated again (8), and testing the quotient
  against the copy (`if (t < k) t = k;`) gives 20. A permuter run from 4
  off found nothing.

## Group 5, wave 4, second part

- `WorldView::MakePackets` (400 instructions, no calls) is written and parked, 99
  off with only registers differing inside the four cases. It walks an
  entry's faces (8 or 12 bytes each, by whether the model's faces carry
  their colours), takes a node from the list at 0x3C (flat textured
  triangles and quads) or 0x4C (shaded ones), fills the node's packet
  (code, length, colours, texture words), links it into one of four lists
  and, after the loop, keeps the four lists for this frame's parity in the
  entry, with a bit for whether a pool ran out. From the first draft (384
  off): the packet's values read into locals before its stores (the
  original reads every word first: with the stores between the reads they
  can't move past each other, 312); each case's locals declared in its
  own block (as one set for the four cases they were long-lived and
  spilled, 111); the eight heads and tails as scalars, not two arrays (the
  original's `lw $t9, 0x10($sp)` are spill reloads: `$t9` is reload's
  register here, and the zero stores at the top are the eight pseudos'
  spill slots); the fail flag set in each case before its `goto` (six
  references, not three: it takes `$s3` and the count `$fp`, where with
  one `fail = 1` at the label the count was spilled and the entry kept);
  the faces as a `Face60 *` parameter (the prologue's copies in order, 102)
  and the lists initialized where they're declared (the eight zero stores
  together, 99). Left: in each case the flags word (`m`) should be in
  `$v1`; GCC's first scheduling pass puts the flag bit tests before the
  packet's stores, so a value read for them can't take `$v0`, the flags
  word moves to the next free register and the case's other values shift.
  The flags as one variable reassigned three times (`m = fl << 30; m &=
  ...; m >>= 9;`) or with the bits masked first made it much worse, and
  the code and the flags as one variable too (138).

## Group 5, wave 5

- The per-function flag sweep: `WorldView::AddSector` goes from 121 off to 24
  with `-fno-rerun-cse-after-loop` and no change to its C (the one-
  instruction shift is gone; left: the table's pointers and -1 in other
  registers, the -1 set first and taken into the second test's delay
  slot). The flag changes `IdTable::Release` and `WorldView::ReleaseOld`, both
  matched, so it would take a chunk of its own (`WorldView::AddSector` alone, cut
  on both sides), not worth it until it matches. `WorldView::Draw` and
  `WorldView::MakePackets` are helped by no flag (`-fno-schedule-insns` makes
  `WorldView::MakePackets` no better).

## Group 5, wave 6

- Cut on both sides of `WorldView::AddSector` (chunk_60b, `-fmove-all-movables
  -fno-rerun-cse-after-loop`; chunk_60c from `WorldView::MakePackets` on, the
  chunk's own flags). Found by compiling the chunk with and without the
  flag and comparing each function's words, relocations masked (the
  matched functions are C, so no `.s` files need restoring): the flag
  changes the matched `IdTable::Release` and `WorldView::ReleaseOld` before it and no
  matched function after it, but makes the parked `WorldView::MakePackets` much
  worse (99 off to 368), so it stays out of chunk_60b.
- `WorldView::AddSector` with the flag and `t` (`h->m_08`) read after `wide`: 14
  instructions off when aligned, but one more instruction than the
  original, so `tools/try_func.py` counts 112 by position. The extra one is
  a copy made by global CSE's PRE: the entry's slot is read again at the
  end (`e->m_08[h->m_00]`), after the new node's call on one path, so PRE
  copies the test's load of `h->m_00` into the register both paths reach
  (the `.gcse` dump says "copying expression 17 in insn 98 to reg 179").
  The test's address still uses the load's own register, so the two can't
  share one and the copy stays (`lw $v0, 0($s2)` ... `addu $a0, $v0,
  $zero`); the original loads into `$a0` once. A local for `h->m_00` in
  some of the four uses, the slot through a pointer to `e->m_08`, the
  pointer `&e->m_08[h->m_00]` as a local, the slot read into `n` first,
  the test nested instead of a return, and a sweep of twenty `-fno-*`
  flags on top all keep it or make it worse. With the copy left, the
  index is read before the `wide` test (`$v1`, the original `$v0`
  after it). The permuter (two runs) found only nonsense (an `if` on
  an uninitialized `n`, both arms computing `e`) that moves the index
  load to the original's place.
- After chunk_61's inlines (`TrackCam::Update`), `WorldView::AddSector` with its
  slot's read, its address, the holder's index or `wide` through small
  inlines (alone and together): still 14 or worse. The copy is PRE's, so
  only a source in which the test's load isn't also the address's
  operand would avoid it, and none of these does.

## Group 5, wave 7

- `WorldView::MakePackets` (99 off): the per-function flag sweep (#428's method:
  about thirty `-f` flags, `-O1`, `-mno-split-addresses` and GCC 2.95.2)
  gives no drop worth a cut; most flags make it worse.

## Wave 4g: register priorities from the dumps

- `WorldView::Draw` (4 off): the same kind of copy as chunk_72's
  `GameState::SeriesStart`. The original copies the first maximum into `$a0` and
  compares the quotient against the copy; written that way
  (`k = s; if (t < k) t = k;`) cse drops the copy, whatever variable it's
  in (a fresh block-local one, or one of the function's earlier ones).
  In an if/else (`if (!(u < s)) k = u; else k = s;`) the copy survives,
  in the arms (6 off). A permuter run (6,000 iterations) found nothing.

## Wave 4h

- `WorldView::Draw` (4 off): tools/regprio.py shows it isn't the
  remainder this time (local, priority 0): the result `k` (the copy,
  4 references over 5 insns) is allocated before the quotient (3 over 5)
  and takes `$v0`. The original's result is the quotient's register, with
  a copy of `s` compared and moved in. Written so (`if (t < s) t = s;`,
  or a copy `k = s;` before or after the division), cse propagates `s`
  and the copy goes (20 off); reusing `s` for the quotient with the copy
  in `k` keeps the copy but adds two more (12 to 24). Ternaries give 4 to
  15.

## Group 5n

- `WorldView::Draw` matches, from 4 off. The last maximum is the
  quotient's own variable against a copy of the first maximum (`int u =
  ... / gWorldViewFrameLines; k = s; if (u < k) u = k; o->m_5C = u;`), with a dead
  `k = 0;` after the store. Without it the copy is propagated (20 off):
  per the load-then-copy rules in matching_techniques.md, the copy's
  register is kept for the uses only when it lives past the end of the
  CSE block and longer than its source; the dead store (deleted by flow,
  after CSE) makes it. `u` must be a new variable: reusing `t`, which is
  live earlier, shuffles every register before it (15 off).

## Group 5p, wave 4

- `WorldView::MakePackets` (92 aligned): the mode word `m` computed before the
  texture words' loads, in every case or the first only: no change
  (the first scheduling pass orders them anyway); before the code's
  test: 277.

## Group 5q: `WorldView::Project` is compiled

- `WorldView::Project` matches; it's out of `config/langimg/handwritten.txt`.
  The "loop entered in its middle" is GCC's: a `do { } while` entered with
  a `goto` to the projection, so each pass stores the previous point's
  results (`swc2` through `q` and `q + 1`: GCC's `addiu $v0, $v1, 4` for
  the second, which hand-written code would fold into the offset) and
  loads the next while the GTE works. The `rtps` is a local macro without
  `nop`s, and the -1 the count is compared with stays in the loop (the
  chunk has no `-fmove-all-movables`). It matched first try.

## Group 5u

- `WorldView::MakePackets` from 99 off (92 aligned) to 97 (90): the four-point
  mask in a variable of its own (`u32 q = fl & 0xC; int k = q == 0xC;`),
  as in chunk_65's `World::DrawObjects`: written as one expression the mask is
  computed into `k`'s register (`andi $a1`, then `xori $v0, $a1`), where
  the original uses `$v0` for both. Left, in each case's body: the
  packet's code, colour word and flags take the register after the
  original's (`$a0`/`$t1`/`$a2` for `$v1`/`$a2`/`$v1`). The flags computed
  in place (`m = fl << 30; m &= 0xC0000000; m >>= 9;`) changes the shape
  (267 aligned); the flags' statement moved above the stores or the
  texture reads changes nothing (the first scheduling pass places it).

## Group 5v

- `WorldView::MakePackets` 90 to 52 aligned (180 off by position: one instruction
  more than the original), a greedy `tools/sweep.py` pass: a packet's
  code byte stored before its colour, the colours and a UV read after
  their neighbours, three statements in `do { } while (0)`.

## Group 5w

- `WorldView::MakePackets` (chunk_60c) 52 to 49 aligned: the shaded quad's mask
  computed after its first colour (`c0 = c[0];`, still in its
  `do { } while (0)`). The one instruction too many is that
  `do { } while (0)` (a greedy find): it puts the mask after the colours'
  loads, so the `lw` of the colours' pointer is followed by a `nop`.
  Written plainly the count is right (400) and that case's order is the
  original's (85 by position), but 70 aligned: the original computes each
  case's mask first, in `$v1`; moving the mask anywhere in cases 0 to 2
  on that base changes nothing.

## Group 5x

- `WorldView::MakePackets` from 181 off (49 aligned, 401 built) to 50 off by
  position and aligned (400 built, no opcode out of place): the plain
  `c0 = c[0];` in case 3, then in each case the mask computed right after
  the first colour (or the colours' pointer) and the plain packet stores
  in the original's order. The flat cases needed the colour or-ed in after
  the if/else (`if (full) c0 = f->m_08; else c0 = uv->m_0C; c0 |= code << 24;`):
  `f->m_08 | (code << 24)` in each arm puts the `or` in the shift's
  register (`$v0`), and `code <<= 24` first moves the code to the shift's
  register as well; with the or-assign the `or` has the load's (`$a2`), as
  in the original. Left: the shaded cases' registers. There `c0`, `c1`,
  `c2` are block-local (no if/else around them), so local alloc gives
  `c0` `$v1` before global alloc gives the mask (`$t2`) and the colours'
  pointer (`$a0`) theirs; the original has the colours from `$a0` on and
  the mask in `$v1`, as if `c0` were global: the sweep's
  `do { c0 = c[0]; } while (0)` in case 3 gives that case exactly those
  registers, but splits its block so the mask is scheduled after the
  loads (a `nop`, 401). Tried and worse: `c0` (or `c0` to `c2`, or the
  UVs) declared at the top for cases 2 and 3 (99 aligned and more: a long
  life, low priority), the mask in a variable of its own copied to `m`
  late (copy-propagated away), the colours' pointer as a `?:` or through
  a block-local copy (no change), the mask in place
  (`m = (fl << 30) & 0xC0000000; m >>= 9;`, 60 aligned: the mask's shifts
  then in its own register, `$a2`, the pointer in `$v0` as the original's).

## Group 5y

- `WorldView::MakePackets` (50 aligned) unchanged; tried for case 3's `c0`
  (local alloc's `$v1` where the original has it global):
  - `c0` declared at function scope, used in case 3 only: no change.
  - `c0` shared with case 2: 99 aligned; with the flat cases: 78 to 138.
  - A dead `c0 = 0;` before it, a `?:`, or reusing `q` or `k` for it:
    50 to 60.
  - `c0` set before the `full` branch, with the loads in both arms: 87.
  - The mask built step by step into `m`: 60 (`c` then in `$v0` as the
    original's, `m` in `$t0`).
  - `do { } while (0)` around case 3's `c0`: 29 aligned, but 146 by
    position and one instruction longer (the block split moves the mask
    after the loads).

## Group 5ab: workarounds in matched functions (none removed)

- `OtBuffer::Clear`'s `register int r asm("$3")` (the `$v1` of the far
  `gPacketNext`'s load): `return gPacketNext_far != 0;`, `r = ... != 0`,
  `int r = 0; if (b->m_10) {...}` all load into `$v0` (3 off); `if (D) return
  1;` changes the shape (13 off).
- `WorldView::Draw`'s dead `k = 0;`: `u < s ? s : u` (23 off), `if (s > u) u
  = s;` (8), the maximum in `k` (22), stored in each arm (20), a copy `int m = s;` (8),
  a statement expression with `_a`/`_b` copies (6 to 8). The original's copy
  `addu $a0, $a2` after the `mflo` only comes with the copy kept live.

## Group 5ac: the permuter at -j1

- `WorldView::AddSector` from 12 off aligned (112 by position) to 5 (102), a
  permuter find (35 minutes; base score 280 to 120): the slot's last read
  through a copy of the holder (`g = h;` before `e`'s address,
  `e->m_08[g->m_00]` at the end). Global CSE doesn't see `g->m_00` as the
  test's `h->m_00`, so there's no PRE copy; but the index is then
  reloaded on both paths, one instruction short (131 of 132), where the
  original reuses the test's load (in `$a0`, no copy) on the path where
  the node was there. Kept as a commented workaround, since it is closer
  by both counts. A `volatile` read there is the same (5); the end's
  store through an inline taking `h`, or the index in a local `k` (at the
  test, reloaded at the end or in the new node's block) are 9 to 16. A
  second 30-minute run from the copy found only noise.

## Group 5ad: chunk_60b's flag dropped

- `WorldView::AddSector` matched, with no workaround: the plain C (the slot's
  last read `e->m_08[h->m_00]`, no copy of `h`) built without chunk_60b's
  `-fno-rerun-cse-after-loop` is all 132 instructions. The flag was found
  by the Group 5 wave 5 sweep on the C of then (121 to 24 off), but the C
  was revised after (`t` read after `wide`), and with that C the second
  CSE pass is what removes global CSE's PRE copy of the test's load of
  `h->m_00` (the one extra instruction since wave 6). chunk_60b now has
  chunk_60's flags; the Group 5ac copy of `h` is gone. A fresh flag sweep
  over the range's other 15 parked functions (nineteen switches each)
  moved none by more than 14 of 172.
- `WorldView::MakePackets` matched, from 50 aligned: a 35-minute run (17,000
  iterations, base score 405 to 275) assigned case 3's first colour with
  the code or-ed in to an unrelated variable as well (`pk[1] = par = c0 |
  code << 24`, 39 aligned). Its point was the or as a value of its own:
  written as the flat cases have it, `c0 = c[0]; c0 |= code << 24;` and
  then `pk[1] = c0;`, case 3 is right (23 aligned), and the same in case 2
  matches all 400 instructions. The or as its own statement gives the
  colour's pseudo a second set, so it is allocated with the global ones
  (the original's `$a0`) instead of first.
