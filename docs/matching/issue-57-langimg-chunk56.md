# The game's chunk_56: a height map, a camera, the race's panel (#57)

A list of pointers and its searches; a map of columns (`Map56`), each a
sorted run of spans searched for a height, and its parts allocated and
freed by kind; an object holding the map and its constructor and
destructors; a camera set from a position, and the GTE moving a set of
vertices onto the ground beneath them; and the race's panel (`Grid56`):
its strings emptied, the riders' count, the laps, each row's number,
times and markers. One file, `src/langimg/chunk_56.cpp`,
0x80081270-0x800831BC.

34 functions: 33 match, 1 is parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, seven
small globals.

## Notes

- **Searches that aren't rotated.** The list's lookups test the bound at
  the top: `while (r == -1) { if (i >= l->m_08) break; ... i++; }`, the
  array indexed (`l->m_00[i]`) so that strength reduction makes the
  pointer.
- **A table as a scalar.** `RacePanel::SetTopSpeed` reads `gTrackSpeedLimits` with the
  index's shift before the address; it's declared `extern int` and read
  through `&gTrackSpeedLimits` and a byte offset, as in chunk_47.
- **A binary search with two returns.** `KernTable::Get` returns 3 from
  two `if`s in a row and its result once at the end.
- **Allocated or freed by kind.** `ModelMesh::Part` has a jump table per
  path: the allocations' table runs to 8 (two empty cases at the end),
  the elements with empty constructors leave count-down loops (`new
  Ctor12[n]`), the map itself comes from `operator new` (`__builtin_new`)
  and its constructor. Each path has its own pointer variable.
- **The GTE through `$v0` and `$v1`.** `Shadow::FitGround` loads the camera's
  matrix like `GTE_SET_ROT` through `$v0` and `$v1`, then its translation
  shifted right by 4; both are `asm` macros (`GTE_SET_ROT_V`,
  `GTE_SET_TRANS_V`). The translation's is an assumption: its registers
  alternate in a way GCC's don't.
- **Tests apart.** `RacePanel::SetLapTimes` tests a time against -1 and 0 in
  nested `if`s, where `&&` became one unsigned test. It stays parked on
  its registers.
- **`count - 1` once.** `RacePanel::UpdateRow` computes the riders' count less
  one into a local and uses it for the clamp and the call.
- **Strings copied from the data.** `RacePanel::Setup` copies `" Laps"` or
  `" Lap"`, `RacePanel::SetRacers` a two-character string: probably `strcpy`s of
  literals, turned into block moves. A `memcpy` from the data's symbols
  gets the loads and stores but not the address's registers; both stay
  parked.
- **`try_func` doesn't compare calls.** `new u8[0x30]` matched in
  `tools/try_func.py` but called `__builtin_vec_new`; `make` failed on
  one byte.

## The functions

| Function | State | Notes |
|---|---|---|
| `KeyTable::Find`, `KeyTable::FirstFree`, `KeyTable::Key` | match | the list: a key's index, the first empty place, an entry |
| `KernTable::Get` | matches | the map's height at (x, y): a binary search of the column's spans |
| `ModelCellsInit`, `ModelCellsDelete` | match | the map's constructor (a `memset`) and destructor (ten arrays freed) |
| `ModelMesh::Init` to `ModelMesh::Delete` | match | the object's constructor, reset, release and destructor |
| `ModelMesh::Part` | matches | the map's parts allocated or freed by kind |
| `Shadow::Init` | matches | a camera with four textured quads (a four-aligned colour struct, two register pins) |
| `Shadow::Free` | matches | two arrays freed |
| `Shadow::Place` | matches | the camera at a position, unturned |
| `Shadow::Update` | matches | the camera turned to a heading, its grid sized to a box through it (four register pins) |
| `Shadow::FitGround` | matches | the vertices moved by the camera, each set on the ground |
| `Shadow::Draw` | matches | two virtual calls on `gOtBuffer` around a draw call |
| `RacePanel::InitFonts` | matches | four values from a table |
| `RacePanel::SetUnits` | matches | an index kept and two fields set from a table |
| `Display::PlaceProgressGauge` | matched | the race's viewport rectangle from the screens' layout (group D24: three pins and a barrier) |
| `HudLayoutIndex`, `HudLayoutList::Find` | match | a table's index from a value's size in bits (the GTE's leading zeros) |
| `RacePanel::Clear` | matches | the panel's strings emptied |
| `RacePanel::Setup` | matches | the panel set up |
| `RacePanel::SetRacers` | matches | how many riders are in, and a marker |
| `RacePanel::SetBest`, `RacePanel::SetTopSpeed` | match | a time as text, a rider's value tested against a table by mode |
| `RacePanel::SetLapTimes` | matches | a row's three times around the rider's (the colour word pinned to `$t1`) |
| `RacePanel::SetPlace` | matches | a cell's digit, or `-` |
| `RacePanel::SetSpeed` | matches | a 4-byte string |
| `RacePanel::SetIcon` | matches | a pointer chosen by an item's kind |
| `RacePanel::SetLap` | matches | a row's number as text |
| `RacePanel::SetLapTime` | matches | the lap's time, coloured by how fast (the dashes' colour pinned to `$a3`, `OPAQUE` on the pointer) |
| `RacePanel::UpdateRow` | matches | a row of the panel, for the rider shown |

## Second pass

- **Unsized string symbols.** `RacePanel::Setup`, `RacePanel::SetRacers` and
  `RacePanel::SetSpeed` copy short strings from the data with `memcpy` or a
  struct copy. Declared with a size (`extern short D_800C8AC0[2];`), GCC
  takes the symbol for small data and loads from it directly; declared
  unsized (`extern short D_800C8AC0[];`), it builds the address in a
  register first (`lui`/`addiu` into `$t3`), as the original. All three
  match that way, no `strcpy` needed.
- **A table indexed by bytes** (chunk_37's case): `RacePanel::SetUnits` reads
  `*(int *)((u8 *)gHudUnits + (i << 2) + 8)`.

## Group C, more functions

- `Shadow::Init` (a camera at a point with nine vertices and four quads
  of the texture at `D_800CC0C4`, each split in two both ways): written
  and parked, 108 off. The camera's setup is `Shadow::Place`'s body as an
  inline; `Quad56` (0x1C bytes, returned by value from `MeshFaceInit`)
  needs `int`s in front to be 4-aligned, or the copies are
  `lwl`/`lwr`. Left: the original puts the call's returned temporary at
  0x20 and the colour at 0x40, where ours has the colour first, which
  moves every copy's offsets; a named temporary adds copies, and the
  colour in an inner block or an inline doesn't move it.

## Fourth wave, group 4

- `Display::PlaceProgressGauge` from 24 off to 5: the second rectangle's width
  (`int w = e->m_20;`) and the third's x (`int x = f->m_18;`) read into
  locals before the others, and the first written in one call
  (`SetRect56(d, e->m_18, e->m_1C, e->m_24 - 1, e->m_24 - 1)`), give the
  loads' order. Left: the first rectangle's width minus one reuses the
  width's `$v0` where the original takes `$a0` (and `$a1` for its y);
  locals, `short`s and chained stores make it worse.
- `RacePanel::SetLapTime` from 21 off to 5: a `do { } while (0)` around the first
  dash's store gives the time and the pointer the original's registers.
  Left: the dashes' colour word is stored through `b + 0xBB` where the
  original stores through `q`'s register before moving it, with the constant
  in `$a3`; a permuter run found nothing.

## Fifth wave, group 4

- `RacePanel::SetLapTime` at 4 off: the dashes' word put in `c` and stored in a
  `do { } while (0)` (`c = 0xC0C0C001; do { q->v = c; } while (0);`) puts the
  store before `q` moves on, as in the original; it's still through `b + 0xBB`
  and from `$v1` (the original `q`'s `$s0`, and `$a3`). A sweep of the `-O2`
  pass switches moves nothing.
- `Display::PlaceProgressGauge` (5 off): the first rectangle's width (`m_24 - 1`) as a local,
  any order of the locals, stays 5; the width in the shared `v` merges the
  three branches' stores (50 off).

## Sixth wave, group 4

- `Shadow::Update` (when a racer stands on the camera's spot: the camera
  turned to the heading `m` gives, placed at its point, and its nine
  vertices spread over the box `lo`..`hi` seen through the camera's rotation,
  with the GTE's `rtir` and the absolute values of each axis's part) written,
  282 off to 60. The point copied through an inline taking the matrix
  (`TransOf56(&pos, m)`: through `(Vec56 *)m->t` GCC keeps `m + 0x14` in a
  saved register), the matrix product and its translation in an inline
  (`Mul56(&r, m)`, the product's own matrix recomputed at each call as the
  original's), the square root's two inputs declared before being read, and
  the depth's address in a pointer local in the loop. The GTE part is single
  moves (`GTE_LWC2`, `GTE_MTC2(0, n)`, `GTE_GET_MAC13`) and it matches. Left:
  the matrix's address in `$s2` where the original sets `$s0` late (after the
  camera's stores), and the box's vectors' in `$s1` and `$s0` (`$s2` and
  `$s1`); the matrix's address in a pointer local, the product and the halving
  in inlines, the rotation set through an inline, don't move it, and a
  permuter run (7000 iterations) only found 3 fewer.

## Seventh wave, group 4

- `RacePanel::SetLapTime` (4 off): the dashes' pointer as its own variable, the
  word stored without the `do { } while (0)`, the constant written in the
  store, `q += 4`: none better (`q += 4` the same, the rest worse).

## Wave 4, group 4 (tries, nothing kept)

- `RacePanel::SetLapTime` (4 off): the dashes' word stays stored through `b +
  0xBB` with the value in `$v1` whatever the form: its own variable, the
  `q` reset inside the `do`, `q += 4`, a `Packed56 *` local (in the block or
  at the top, set in both branches), a dead `b = 0;` before the store. The
  permuter's only wins read an uninitialised pointer.

## Wave 6, group 4j

- `Shadow::Init` from 108 to 107 off: the texture `D_800CC0C4` through
  an array (`[0]`): the original loads it with its high half in `$v0`
  and the word into `$t1`. The rest is the frame's order (the quad's
  temporary at 0x20, the colour at 0x40).
- `RacePanel::SetLapTime` (4 off): the dash case's colour word stored straight,
  through a block-local, or the pointer moved on by `q += 4` all fold
  `q` into `b + 0xBB` (the original stores through `$s0`, the word in
  `$a3`). The permuter's only gain (score 45 to 35) was a pointer left
  uninitialised on the dash path (set in the other branch), so CSE can't
  fold it: whatever the original stores through there, CSE didn't know
  it was `b + 0xBB`. A `Packed56 *` local set at the top and used for
  both stores still folds.
- `Display::PlaceProgressGauge` (5 off): the first rectangle's width in a local, its
  y or x read first, both, or the call in a `do { } while (0)` leave the
  registers as they are (local alloc gives the width `$v0` first: three
  references over three insns).

## Group 4, wave 4o

- The chunk takes `-fmove-all-movables` (the Makefile): every function
  already matched still matches, and the other parked ones are unchanged.
- `RacePanel::SetLapTimes` from 68 off (51 aligned) to 7. The original hoists the
  times' base (`run + 0x54`), `f * 32` and the -1 it compares with into
  `$s5`-`$s7`: with the flag, `run->m_54[f][t[i]]` gives the first two
  and the compare's -1 the third. Then: the row's address in a local
  before the test in the first branch (`char *c = (char *)g + row * 16;`,
  computed before the load as the original's); the time as `v = -1; if
  (t[i] >= 0) v = ...;` (the -1 in the branch's delay slot, as the
  original); and the colour stored in each arm through one variable (`int
  w; if (sel == i) { w = 0xFFFF01; store w; } else { w = 0xFFFFFF01; store
  w; }`). With the literals stored, the flag hoists both constants into
  saved registers; one variable set twice isn't a movable, and the two
  stores stay apart (a single store after the `if` is shared, 106
  instructions for 110). Left: the word is in `$t1` in the original,
  `$v0` here. That looks like a reload register: the two constants
  hoisted and left without a register (chunk_17's `CrashBody::Start`). But
  with the literals only one of them, the -1, loses here: `fp` takes the
  other.

## Group 4, wave 4o, third batch (tries, nothing kept)

- `Shadow::Update` (55 aligned): the matrix's `addiu $s0, $sp, 0x28` comes
  late in the original, after the cosine's last store, so `&r` gets `$s0`
  after the cosine. The mask's `lui $v1, 0xFFFF` comes early, among the
  rotation's stores. Ours has the two the other way round (sched1), so
  `&r` is set while the cosine is live and takes `$s2`. These change
  nothing: a pointer to `r` set after the translation's stores, the mask
  written `& ~0xFFFF`, and the `r` declarations moved. `>> 16 << 16` is
  worse (62 aligned), as is a `do { } while (0)` after the stores (63).

## Group 4, wave 4p (tries, nothing kept)

- `RacePanel::SetLapTimes` (7 off): the dumps (`-da`) say why the literal form
  can't give the original's `$t1`. Stored as literals, both colours are
  hoisted, but 0xFFFF01 is split into `lui`/`ori` (two sets of one
  pseudo) before local alloc, so it gets no `REG_EQUIV` and can't be
  rematerialized; it takes a saved register, while -255 (one set,
  `REG_EQUIV`) and the -1 lose. `$t1` is the first register the function
  doesn't otherwise use, which reload picks for a constant whose pseudo
  got none: the original's 0xFFFF01 must have been one insn until reload.
  `w = 0xFFFFFF01;` before the `if` (the original's delay slot looks like
  it) is 9 aligned.

## Group 4, wave 4q

- `Shadow::Init` (107 off): the returned quad's temporary at 0x20 with
  the colour at 0x40 suggests the temporary reuses a freed slot of 0x20
  bytes (a MATRIX-sized temporary allocated before the colour, in
  `CamAt56` or before it); nothing in the current source makes one. Not
  tried further.

## Group 4u (tries, nothing kept)

- `RacePanel::SetLapTime` (4 aligned): the dash word as a variable set at the top
  (its `lui`/`ori` then go there: 20 aligned), and `-fno-cse-follow-jumps`,
  `-fno-cse-skip-blocks`, `-fno-thread-jumps`,
  `-fno-expensive-optimizations` (no change). The original's `$a3` for
  the word says it conflicts with `$v0`-`$a2`, as a value live from the
  entry block would, though its `lui` is in the dash block.
- `Display::PlaceProgressGauge` (5 aligned): the first rectangle through a square
  inline (`s - 1` twice, `s--` then `s`, or the stores written out), the
  size read into a local, the width as `short`/`u16`, its loads in other
  orders, `+ -1`: the width keeps `$v0` (local alloc ties it to the load
  of `m_24`, which dies there; the original gives the width `$a0`).

## Group 4v (tries, nothing kept)

- `RacePanel::SetLapTimes` (7 off): the original saves `$s0`-`$s7` but not `$fp`,
  which ours gives the hoisted 0xFFFF01 when the colours are literals, so
  in the original both colours lost their registers to reload (`$t1`).
  No change: `w` as `u32`, `-fno-rerun-loop-opt`, `-fcaller-saves`,
  `-fexpensive-optimizations`. Worse: one colour a literal and the other
  through `w`, or a `w` declared in each arm (both 18 aligned, two
  instructions long), `w = 0xFFFF01; if (sel != i) w |= 0xFF000000;`
  (10), `-fno-schedule-insns` (15), `-fno-strength-reduce` (30).


## Group 4y (tries, nothing kept)

- `Display::PlaceProgressGauge` (5 aligned): the first rectangle's block has four
  local quantities (the inline's `w` at priority 10000, then `x`, `y` and
  the load of `m_24`, 5000 each), so it's qsorted and the sort of three
  isn't the cause. `w` isn't tied to the load: it takes `$v0` because the
  load dies where `w` is born. The original's `w` in `$a0` needs `$v0`
  held across `w`'s birth. The size, the width, `x` or `y` in locals
  (any of them, or all three): no change.
- `RacePanel::SetLapTime` (4 aligned): the dash word written in the store, in a
  block-local `w` (with or without the `do { } while (0)`), or in `c`
  without it: 4-8 aligned, none better.
- `RacePanel::SetLapTimes` (7 aligned): both colours as literals, or one: 18
  aligned (they're hoisted, one into `$fp`).

## Group 4z (greedy sweeps, aligned ranking)

- `Shadow::Update` from 55 to 42 aligned (99 off): four `do`s (the
  matrix's first word, the `VecAddTo` call, the third `LWC2`, the
  `sz` sum).
- `Shadow::Init` from 74 to 53 aligned (112 off): `wp` after `h`, the
  `m_12` store after `x` and `y`, two `do`s.
- `Display::PlaceProgressGauge` (5), `RacePanel::SetLapTimes` (7), `RacePanel::SetLapTime` (4): nothing.

## Group 4aa (hand edits on the swept source)

- `Shadow::Update` to 55 off, 51 aligned (99 off, 42 aligned, 293 built
  for the original's 290): the `do`s around `VecAddTo` and `sz`
  dropped. The first kept the next call's argument loads (`&a`, `hi`,
  `lo`) below the struct copy `*r = q` of the inline before it, where the
  original's sched1 put them above; the second split the z sums from
  their stores (three nops). The aligned count rose by nine, but the
  shape is now the original's; what's left is the three vectors'
  addresses in a rotation of `$s0`/`$s1`/`$s2` and the mask's `lui`.
- `Shadow::Init` to 63 off, 51 aligned (112 off, 53 aligned, 281
  built for 276): both `do`s in the grid loop's body dropped, so the
  loop's increments fill the load delays again. Left: the stack layout
  (the colour at 0x20 before the returned quad's temporary, the
  original's the other way) and the loop's registers.

## Group 4ab

- `Shadow::Update` (51 aligned): nothing committed. The three addresses
  (`&r` at 0x28, `&a` at 0x48, `&b` at 0x58) are local to one block in
  ours, and local alloc takes them by priority: `&b` (3 refs over 7
  insns) `$s0`, `&a` `$s1`, `&r` (4 over 42) `$s2`. The original's `&r`
  takes `$s0` the insn after `cs` (global, `$s0`) dies, then `&b`
  `$s1` and `&a` `$s2`: global alloc's order and first-free choice
  (`$s1` free once `sn` dies), so in the original the three are global
  (live across a block boundary inside the vector code) while ours are
  local. Not tried yet: a natural boundary there that doesn't cost the
  schedule (the `do` around the first subtraction's call gives one, but
  holds the call's argument loads behind the struct copy). Pointer
  locals for `&r`, `&a` or `&b` (as #577), alone or in the GTE block,
  change nothing (CSE folds them); dropping the two remaining `do`s,
  51 to 55; empty `do`s between statements vanish.

## Group 3ag (permuter)

- `Display::PlaceProgressGauge` (5 aligned): 30 min (`-j1`), 19.3k iterations,
  nothing beat the base (score 25).
- `RacePanel::SetLapTime` (4 aligned): 30 min, 11.9k iterations, base score 45.
  The 35 is the colour word stored through a `Packed56 *` local (set in
  the timed branch only, so the dashes' branch would store through an
  uninitialized pointer). Set at the top instead, it is still 4 aligned.
  The 25 adds a dead `if (b || q)` around `c = 0xC0C0C001`, also 4 by
  our count: the word stays in `$v1` (the original's `$a3`).
- `RacePanel::SetLapTimes` (7 aligned): 30 min, 16k iterations, nothing beat the
  base (score 40).
- `RacePanel::SetLapTime`, a sweep of which variable holds each value (the
  combined colour word direct or in `c`, `t` or a new `w`; the dashes'
  word in `c`, `t` or `w`; the dashes' pointer `q` or a new `s`; 24
  variants): none better than 4. With a new pointer for the dashes,
  everything shifts (28-30).
- `Display::PlaceProgressGauge`: the first rectangle's y and width through `v`, a
  new local or both, `e->m_24` read once into a local, and the block
  forms: 5 at best, 8-13 otherwise.

## Group D3

`Shadow::Init` (51 aligned, unchanged): the colour declared just before
`SetCol56` (C++ declares it there): the same frame. As a struct of four
bytes (`SImode`, kept in a register until its address is taken) it moves
to 0x20 and the calls change (138 aligned).

## Group D2 (tries, nothing kept)

- `RacePanel::SetLapTime` (4 off). The dashes' word is stored through `b +
  0xBB` because the first CSE pass follows the jump into the dash branch
  (`-fcse-follow-jumps` and `-fcse-skip-blocks` both off store through
  `q`'s `$s0`, as the original). A second jump to the dash label (a
  `goto`, as a probe) also stores through `$s0`, but the constant stays in
  `$v1`. The original's `$a3` is the first register no pseudo of the
  function uses, which is what reload picks, so the word looks reloaded
  (rematerialised) rather than allocated. A separate variable for it, set
  at the top, before the `if` or in the branch, with or without the `do`s
  (24 variants): 4 at best.
- `RacePanel::SetLapTimes` (7 off). The colours as literals in each arm are
  hoisted by `-fmove-all-movables` and get `$s5` and `$fp`, the -1 losing
  its register (106 off). The original spills both colours (reloaded into
  `$t1`, the first unused register) while `$fp` stays unused, so no plain
  priority order explains it. With `-ffixed-30` as a probe one colour
  still beats the -1 (53 off). Not kept.

## Group D3b

`Shadow::Init` (51 aligned, unchanged). The frame: the original's
return temporary is at 0x20 and the colour at 0x40. Variants tried:
- The colour as a four-byte struct set field by field, so its address
  is first taken in the first call's arguments: it still lands at 0x20,
  before the temporary (138 aligned).
- A `Quad56` declared before the colour and left unused: the colour goes
  to 0x40, but the calls get temporaries of their own above it (111).
- The calls' results through a named `Quad56`, at the top or in a block
  per call: 170 to 200.

## Group D2b (tries, nothing kept)

- The flags: `-fno-cse-follow-jumps` (with or without `-fno-cse-skip-blocks`)
  stores `RacePanel::SetLapTime`'s dashes through `$s0` as the original, but
  changes three matched functions of the chunk, two of them its neighbours
  (`KernTable::Get`, `RacePanel::SetIcon`, `RacePanel::UpdateRow`), so the file
  can't be cut there for it. No other flag (`-fno-caller-saves`,
  `-fno-gcse`, `-fno-rerun-cse-after-loop`, ...) changes either function's
  colour register.
- `RacePanel::SetLapTime` (4 aligned): the dashes' word in `$a3` is a pseudo
  live from the function's entry (it then conflicts with `$a0`-`$a2`,
  `$v0` and `$v1` of the first block, and `$a3` is the first register
  left). Two ways give it: the word as a local set at the top (`int dash =
  0xC0C0C001;`, the `lui`/`ori` then at the top, not in the dash block),
  or written in halves or bytes into a union (`u.h[0] = 0xC001; u.h[1] =
  0xC0C0;`, a partial write reads the uninitialised union, so flow sees it
  live from the entry; combine then folds the writes into the constant).
  The union form gives the original's dash block except the store's base
  (`b + 0xBB`, the jump-following above), but it costs an 8-byte stack
  slot the original's frame doesn't have (unions are BLKmode or
  addressable here; a bitfield struct read through `*(int *)&w` the same).
- `RacePanel::SetLapTimes` (7 aligned) is likely the same: its colours in
  `$t1` are what a pseudo live from the entry would get. Not tried further.

## Group 5ag (long permuter runs)

90 minutes each at `-j4`: 45 with the default weights, 45 with the junk
passes off and reordering raised (`--keep-prob 0.4`).

- `RacePanel::SetLapTime` (4 aligned): 47.3k + 72.7k iterations. The better
  scores (25 to 40, base 45) are all invalid: a dead `if (t || q)`
  around the colour, a `Packed56 *` set in one branch and read
  uninitialised in the other, or the store sent to `b` instead of `q`.
  The natural forms of the pointer (a `Packed56 *` for `b + 0xBB` at the
  top, in the branch, or in its own block) are 4 or 28.
- `Display::PlaceProgressGauge` (5 aligned): 70.3k + 123.5k iterations, nothing tied or
  better.
- `RacePanel::SetLapTimes` (7 aligned): 64.7k + 84.6k iterations, ties only
  (`run = run;`, `if (1) { }`, the cell's address written out each time).

## Group D3c

`Shadow::Init` (51 aligned, unchanged). The stack layout: the original's
returned-quad temporary is at 0x20, and `sizeof(Quad56)` is 0x1C, which
rounds to 0x20. The colour comes right after, at 0x40. So the temporary
was allocated first, and the colour after it. Ours has the colour at
0x20. Frame slots go in allocation order (MIPS frames grow upward), and
a declaration gets its slot where the C++ front end expands it.
Declaring `u8 col[4];` just before `SetCol56` instead of at the top
changes nothing (no temporary is allocated before it either). For the
original's order, the first call's return slot would have to exist before
the colour does. `CamAt56` has no frame (Shadow::Place, its out-of-line
copy, uses only saved registers), so no earlier temporary comes from
there. Not found.

## Group D9

`Shadow::Update` (51 aligned, unchanged). #920's lead, `v` as a `u16`
(then two stores joined into `y = x = e`, 31 aligned), isn't the
original's type. `v` is only stored to `short` fields, but as a `u16`
it gets two `andi 0xFFFF`s that the original doesn't have. By position
it's 54 off, against 55 now. The aligned count falls because the
vectors' registers get shuffled, not because anything is closer. The
real differences are as before: `&r`, `&q`/`a` and `b` in `$s2`/`$s1`/`$s0`
where the original has `$s0`/`$s2`/`$s1`, and the mask's `lui`.

## Group D7b (tries, nothing kept)

- `RacePanel::SetLapTime` (4 aligned). The dashes' word declared at the
  top (`int w = 0xC0C0C001;`, stored in the `else`) gets the original's
  `$a3`: a two-insn constant is set twice (`lui`, `ori`), so it has no
  REG_EQUIV and `update_equiv_regs` doesn't move it into the branch; it
  stays global and live from the arguments' copies, conflicting with
  `$v0`-`$a2`. But its `lui`/`ori` then stay at the top as well, and the
  saved registers swap (20 aligned). The original builds it in the
  branch, so the pseudo has to be live from the entry without being set
  there: chunk_57's `RaceGap::SetTime` has the same `$t0` puzzle.
- `Display::PlaceProgressGauge` (5 aligned). In the original the `m_bottom` load
  (`$v0`) and `m_bottom - 1` (`$a0`) are two quantities: local alloc
  ties a sum to its first input when that input dies there and is local
  (`combine_regs`), so the load has to be global or live on. Making it a
  variable shared with the other arms (`w = e->m_bottom;`, `w = e->m_top;`)
  unties it, but the load then comes first and the other arms'
  registers move (16 aligned). Also tried: `h = e->m_bottom - 1;` (`int`
  or `short`), `-1 + e->m_bottom`, casts, the four stores written out,
  `v` reused for the bottom (5 to 14).
- `RacePanel::SetLapTimes` (7 aligned): `$t1` is this function's reload
  register. With the colour words written as literals, the flag hoists
  them into `$s5` and `$fp`, and the loop's -1 is then left without a
  register and reloaded through `addiu $t1, $zero, -0x1` (18 aligned).
  So the original's two colour words in `$t1` (one set in a delay slot,
  the other after it) are reloads of constants whose pseudos got no
  register. But the original never uses `$fp`, which global alloc would
  have given one of them: what kept them out of a register isn't found.

## Group D15 (tries, nothing kept)

- `Display::PlaceProgressGauge` (5 aligned). The bottom in a local (`int b =
  e->m_bottom;`, read first or last, or through a volatile cast): 5; the
  load or the sum in `do { } while (0)`s (to make it global): 9, the
  `do`'s block boundary moves the stores.
- `RacePanel::SetLapTime` (4), `RacePanel::SetLapTimes` (7): `*const` on
  every subset of the pointer parameters, nested `do`s (2 and 3 deep)
  around each statement: none better.

## Group D18

- `RacePanel::SetLapTimes` matches, from 7 aligned, with a workaround: the
  colour word `w` (stored in each arm) as `register int w asm("$9")`.
  The original's `$t1` reads as a reload register for a constant whose
  pseudo got none; as a pseudo the word takes `$v0`.
- `RacePanel::SetLapTime` matches, from 4 aligned, with two workarounds in
  the dashes' arm: the colour word `register int w asm("$7") =
  0xC0C0C001;` (a pseudo takes `$v1`), and `OPAQUE(q)` before its store
  so the store goes through `q`'s `$s0` (otherwise folded into `b +
  0xBB`, `swl $a3, 0xBE($a2)`). The pin alone: 3 (the store's base);
  `OPAQUE` alone: 4. The old `do { } while (0)` around the store isn't
  needed with them.
- `Display::PlaceProgressGauge` (5 aligned, unchanged in the source). Pinning the first
  rectangle's values works for the registers but not the loads' order:
  with the bottom in `$v0`, the right in `$a1` and the height `b - 1` in
  `$a0` as register variables (all three needed: with only the height
  pinned, the bottom's load is combined into `$a0`), every register is
  the original's but the left's load comes last (`lw $v0, 0x24`, `lw
  $a1, 0x1C`, `lw $v1, 0x18`, the original left, bottom, right): 1
  aligned, 3 by position, in every order of the three loads in the
  source and with the left pinned too (48 variants). Through
  `SetRect56` the pins are lost (the inline copies its parameters into
  pseudos). Not committed.

## Group D19

- `Shadow::Update` matches (51 aligned before). Four register pins, each
  added where the first wrong register appeared and measured before the
  next: `&r` in `$s0` (`pr`, through `MatTranspose`, `Mul56` and the
  rotation's load), which also gave the box's two vectors `$s2`/`$s1`
  (33 aligned); the GTE's first `lwc2` address `&pos.vx` in `$v0` (31);
  the z difference `mz - sz` in `$a3` (11). The two `do { } while (0)`s
  of group 4z (around `m[0][0] = cs` and the third `lwc2`) then only
  kept the mask's `lui` from being scheduled up: dropped, 8. The first
  vertex pointer's load (`c->m_58` for `[2].x = sx`) in `$a0` matched
  it. Dropping any one pin is 6 to 47 off.
- `Shadow::Init` matches (51 aligned before). Probes first: locals are
  temp slots in this g++ (`expand_decl`, `assign_stack_temp(..., keep 1)`)
  and an inline's frame is one too (integrate.c), but empty `asm("" : :
  "m"(q))` probes on a `Quad56`-sized local in an inline, before the
  colour's declaration, left the colour at 0x20 (56 to 69 aligned). What
  moved it is the colour's mode: a struct of four `u8`s aligned to 4 is
  `SImode`, an `ADDRESSOF` pseudo whose slot is given last, at 0x40 above
  the returned temporary (15 aligned; group D3b's struct was aligned 1,
  `BLKmode`). Then `k++, i++` in the inner `for` (the quad's pointer
  stepped before the counter, 12),
  and two pins: the first call's last argument (3) in `$v1` (the
  original reuses the register of the 1 stored before it) and the quads'
  pointer loaded for the `m_15` store in `$v0` (the next two loads
  followed). Either pin alone leaves 2 or 10 off.

## Group D20

- `Display::PlaceProgressGauge` (5 aligned, unchanged). Group D18's three pins tried
  inside an inline's own locals (`SetRectP56(d, e)` reading the fields
  itself, or taking the values with the pins on its locals): every
  register right, 1 aligned, the left's load still last. Read off the
  sched dumps: sched1 raises a pseudo set once to the top priority when
  it becomes ready, so the left (the only pseudo left) is scheduled just
  above its store, under the pinned bottom and right, which are hard
  registers to it and get no boost; sched2 keeps that order (the loads
  have the same priority and the stores no output dependences between
  them). A sweep of every subset of the four values pinned in three
  orders (45 variants): 1 at best, with the bottom and the height
  pinned. `d` set in the arm or `gProgressGauge` passed directly: 6 to 20.
  So the original's four values were all pseudos, and the registers have
  to come from the allocator.

## Group D24

- `Display::PlaceProgressGauge` matches (5 aligned before). Group D18's pins (the
  bottom in `$v0`, the right in `$a1`, the height `b - 1` in `$a0`) gave
  every register but sank the left's load under the other two, as a
  pseudo raised by sched1 against hard registers that aren't. A
  `DELAY_SLOT_BARRIER()` right after the left's load (`int l =
  e->m_left;`, a plain local) keeps it first: neither scheduler moves the
  pinned loads above it. Of the 16 subsets of pins with the barrier, two
  match: bottom, right and height (committed) or left, bottom and height;
  the barrier without pins is 7. The stores are written out: through
  `SetRect56` the pins are copied into the inline's pseudos (7 off).
