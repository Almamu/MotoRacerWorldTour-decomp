# The game's chunk_61: layers, zones and copies (#62)

What's here:
- **Layers (`Zone61`).** A scroll position and four colours faded from
  one set to another: their settings, a frame's step, and the fade.
- **Zones (`Plane61`).** Each has two planes (a normal and a distance
  each) and a position. A point can be tested against a zone's planes,
  and the nearest zone found that applies to a given player.
- **A rectangle and its flags.** Set, and constructed.
- **Small helpers.** Seven counters stepped; words and 6-in-8-byte pairs
  copied or cleared.

Two files: `src/langimg/chunk_61.cpp` (0x8008B208-0x8008C500, built with
`-fno-expensive-optimizations`) and `chunk_61b.cpp` (0x8008C500-0x8008D168).

23 functions: 19 match, 4 are hand-written and stay asm (chunk_61.cpp's first four).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, 31 small
globals; chunk_61 also `-fno-expensive-optimizations` (Group 5, wave 6).

## Notes

- **The order of increments shows in the relocations.** `WorldViewStaticInit`
  steps seven gp globals. With two of them the other way round, every
  instruction matched (so `try_func` was happy) but `make` failed. The
  differing bytes were the two globals' `%gp_rel` relocations.
- **A colour as a word or four bytes.** The layer's colours are copied as
  words (`lw`/`sw`) and faded byte by byte (`lbu`/`sb`). A union of an
  `int` and `u8[4]` serves both.
- **Both fields read first.** `PosePositionsCopy` copies 6-byte entries,
  loading the word and the halfword before storing either; locals for
  both (the `VecCopyL` pattern) matched.
- **A store's order before a call.** `MeshFaceInit` matched once its two
  stores were swapped. The original reads the last stack argument first,
  and that read follows the store order. The permuter found it.
- **A mask in a local.** `TrackCamNearest` tests a bit `1 << b` in each
  zone. Written in the test, GCC turned it into `(m >> b) & 1`; with
  the mask in a local, it's an `and`, as in the original. It matched
  with that local declared inside the loop's body (GCC still computes it
  once, before the loop); declared before the loop, the registers
  differed. The permuter found where.
- **Two sums the other way round.** `SceneLayer::Update`'s scroll step adds to
  `m_10` before `m_14`, though it stores `m_14` first; written in the
  store order, the registers differed (the permuter).
- **A clean build that wasn't.** One `make clean && make` here linked the
  sound library's `chunk_00` four bytes off (`SndVoiceKeyOff` at
  0x80011928); the next clean build didn't. The same thing happened once
  in chunk_49.

## The functions

| Function | State | Notes |
|---|---|---|
| `WorldViewDrawGT3`, `WorldViewDrawGT4`, `WorldViewDrawFT3`, `WorldViewDrawFT4` | hand-written | a strip's triangles and quads from the scratchpad's vertices (`addi`) |
| `WorldView::DrawSectors` | matches | a view's strips drawn |
| `TrackCam::InZone` | matches | a point against a zone's planes |
| `TrackCam::Enter` | matches | a camera entered: its easing in set up, or the view put there |
| `TrackCam::Update` | matches | the camera along its path (Group 5, wave 6, with `-fno-expensive-optimizations`) |
| `TrackCamAtPoint` | matches | the camera of a bike's track point by the lap (the "texture" of earlier notes) |
| `TrackCamNearest` | matches | the nearest zone |
| `WorldViewStaticInit` | matches | seven counters stepped |
| `SceneLayer::SetTiles`, `SceneLayer::SetColours`, `SceneLayer::FadeTo` | match | a layer's settings and colours |
| `SceneLayer::Draw` | matches | a layer drawn: tiles or a grid of quads (group D93) |
| `SceneLayer::Update` | matches | a layer's frame |
| `SceneLayer::Fade` | matches | the colours faded |
| `MeshFaceInit`, `MeshFaceSetPoints` | match | a rectangle constructed and set |
| `PosePositionsCopy`, `PosePositionsClear` | match | pairs copied and cleared |
| `PoseAnglesCopy`, `PoseAnglesClear` | match | words copied and cleared |

## Group C large functions, continued

`TrackCam::Update` (532 instructions), a camera following its path: where it
looks from (eased in from a curve over the first frames), the lens eased
towards its limit, then the matrix by the camera's mode (a look-at built
from cross products, or turns about y and z read from the sine table), and
the two lens calls. It is written in the original's shape, frame and
stack slots, and parked (368 off; 119 with stack offsets and branch
targets left out): the lens's two stores and jumps are laid out in another
order, which shifts the middle by one instruction, the struct copies use
`$t5`-`$t7` for `$t4`-`$t6`, and the angle sits in `$a2` for `$a1`.

What got it there:
- **Vectors kept as three small words.** The camera's vectors
  (`gTrackCamEyeX` and the others) are read and written through `$gp` word by
  word, so they're declared as three `int`s each, with `(Vec61 *)&` where
  an address is passed; declared as `Vec61` globals, their fields came out
  as `lui`/`addiu` addresses.
- **An `int *` store makes GCC reload them.** The original reads
  `gTrackCamEyeX` again after copying it into the camera; with the copy's
  destination a `Vec61 *` (a struct field) GCC reused the loaded words,
  through an `int *` it reloads them (451 off to 368).
- **The blocks' order sets the stack slots.** The original's slots show
  case 0 of the mode's switch first (its vectors at 0x48-0x68, case 2's
  matrices reusing them), so it comes first in the source.
- **Inline helpers for the turns** (`RotX61`, `RotY61`, `RotZ61`) and one
  for the product (`Apply61`, its matrix a local): the product's
  translation address is recomputed for each call, as in the original
  (#289's finding), and the frame came down to the original's 0xC0.

## Group C: more functions

- `TrackCamAtPoint` (the texture for the point of the track a bike is on, by
  the lap's parity) matches. What mattered:
  - the sections are 0x68 bytes (chunk_48's `Ent48`), their points 20;
  - the point's two 7-bit ids read as shifts of one `u32` word (`(int)(w
    << 10) >> 25`, `(int)(w << 3) >> 25`), the word read into a local in
    each branch; as bitfields GCC merged the two branches' tails;
  - the even lap as the fall-through (`if (!odd)`), the odd lap's id tested
    with a `goto` past the shared test;
  - both "return 0" exits through one `none:` label after the normal
    return, as the original lays them out;
  - `TrackCam::Enter` takes the texture (`$a0`).

## The `$fp` pass

`TrackCam::Enter` matches: a plane entered sets up the camera's easing in
(its move and where it looks from blended over the plane's frames into
the vectors at 0x800CBE08-0x800CBE40) or puts the camera there at once.
The struct copies go through `VecCopyL61` (the first word through the
stack slot, the others through the address, as the original), the zeroed
vector through `SetVec61`; both moved above it. One vector's address held
in a pointer local (`Vec61 *pb = &b`) gives the two scratch vectors the
original's `$s4` and `$s5`.

## Group 4: the strips

- `WorldView::DrawSectors` matches: for each strip of the view (`View61`'s list at
  0x2C) shown in this view and on this frame's parity, the GTE's
  translation set from its part, chunk_60's `WorldView::Project`, then its four
  lists drawn by the four functions below; around it the Z averages'
  scale factors are set from the far plane (`gFrustumFar >> 12`, times 3
  for ZSF3) and put back. The two quotients go through locals and two
  `GTE_CTC2`s: as one `GTE_SET_ZSF` with the divisions inside, or two
  moves of the expressions, `$v1` and `$a0` were swapped
  (docs/matching_techniques.md).
- `WorldViewDrawGT3`, `WorldViewDrawGT4`, `WorldViewDrawFT3` and `WorldViewDrawFT4`
  are listed in `config/langimg/handwritten.txt`: each holds an `addi
  $reg, $zero, -0x10` (a mask), which GCC never emits (it loads constants
  with `addiu`/`li`), and their GTE sequences are scheduled by hand (loads
  between `lwc2` and `avsz3`, no `nop`s before the GTE operations). They
  build shaded textured triangles and quads and flat textured triangles
  and quads from vertices already projected into the scratchpad, the
  texture's colour shifted down by the depth when flag 0x20 is set.

## Group 5, wave 4

- `TrackCam::InZone` (a point against a zone's planes) matches, from 8 off.
  The tests return 0 and the end returns 1 (`if (A < 0 || B < 0) return 0;`
  for both planes, `if (A < 0 && B < 0) return 0;` for either), so the
  shared return is 1, at the end, as the original's. Written as tests that
  return 1, the shared return was 0 and the last branches were inverted.

## Group 5, wave 4

- `SceneLayer::Draw` (364 instructions) is written and parked, 276 off. It
  draws a layer (chunk_21 calls it for its scene's): after telling the
  scene (its fifteenth virtual, with the layer's second word), a fixed
  layer (kind 1) draws each of its four tiles' images 5 by 3 times around
  the scroll, each followed by a draw mode with the tile's texture page
  (its blending bits set from the layer's); a fading layer (kind 2) covers
  the screen with a grid of cells, four flat quads each in the layer's four
  colours. The chunk now has `-fmove-all-movables` (Makefile): the packet
  codes, the masks and the tile pointer are hoisted into saved registers in
  the original, and nothing else in the chunk changes. The stack words are
  spilled pseudos, reloaded through `$s4`; the tile's width in kind 1 and
  the cell's width in kind 2 share a slot, so they are one variable. The
  tiles' ordering table entry (`OT_Z(1)`, 1 or the last) comes through an
  inline function: with the macro GCC folded the 1 into the test (`slti
  $v1, $v0, 2`), where the original loads it (`addiu $a0, $zero, 1`,
  `slt $v1, $a0, $v0`): 343 to 276. Left: which saved register each
  constant gets, the colour's code ORed with the blue rather than the
  green (as written, GCC moves the constant out; held in a variable it is
  worse), and kind 2's quads scheduled differently.

## Group 5, wave 5

- The per-function flag sweep: `TrackCam::Update` goes from 368 off to 46
  with `-fno-expensive-optimizations` and no change to its C, and to 38
  with three changes made for the flag (the copy's `a.y` stored before
  `a.z`, `ang = (...) + o->m_6C`, and `gTrackCamLensNow > o->m_6E`). Left: in
  case 2 the span and the angle swap `$s0` and `$s1`, and the `j` to the
  end fills its delay slot from the target. The flag changes the matched
  `TrackCamAtPoint` and `SceneLayer::Fade` after it, and none of those before
  (`WorldView::DrawSectors` to `TrackCam::Enter`): a match would make
  `TrackCam::Update` a chunk of its own (cut before it and at
  `TrackCamAtPoint`). The source stays the flagless version.

## Group 5, wave 6

- Cut at `TrackCamAtPoint` into chunk_61b, and chunk_61 built with
  `-fno-expensive-optimizations`. The chunk compiled with and without the
  flag, each function's words compared (relocations masked), changes only
  `TrackCamAtPoint` and `SceneLayer::Fade` among the matched ones, both after
  `TrackCam::Update`; the matched ones before it are the same either way and
  the others there are still asm, so one cut is enough.
- `TrackCam::Update` from 38 off (wave 5's three changes) to 19:
  - `gFrustum` declared `extern int` and passed as `&gFrustum` (as
    chunk_06 and chunk_30 do): small to GCC, its address is one `la`, which
    reorg can't put in a delay slot, so the `j` to the end of the switch
    keeps its `nop` (an array's address is split, and its `lui` was taken
    into the slot).
  - In case 2, the angle's step as its own variable (`k = span * ... >>
    13; ang = k + o->m_6C;`), and `RotX61` (the lean's matrix) built after
    `RotY61`, not before: the turn's table loads and the lean's stores then
    take the original's registers, and the struct copies' temporaries are
    `$t4`-`$t7` again (with `k` but `RotX61` first they move one up, 90
    off).
  - Left, all in case 2: the span's two loads in `$a1`/`$v1` (GCC loads the
    first straight into the span's `$s0`), the first square in `$v1` for
    `$v0`, the angle's `addu` with its operands swapped (`ang = o->m_6C +
    k` swaps them but moves the rest, 38), and the lean `y` in `$a3` for
    `$v0` (also as a `?:` in `RotZ61`'s argument, or written into `len` or
    `k`). Moving `d.x * d.x` into `len` first gives 17, not kept.
- Then it matched: case 2's span (`o->m_6A - o->m_6C`), turn (`o->m_6C +
  (span * (s + 0x1000) >> 13)`) and lean's quotient (`(o->m_74 - o->m_72)
  * d / span`) each through a small inline (`Span61`, `Step61`,
  `Lean61`). Written in place, GCC loads `m_6A` straight into the span's
  `$s0`; through the inline both loads take temporaries, and the turn's
  and lean's registers move the same way. The permuter suggested the
  lean's (19 to 8); the other two were tried by hand from there.

## Group 5, wave 7

- `SceneLayer::Draw` (276 off): the per-function flag sweep (#428's method:
  about thirty `-f` flags, `-O1`, `-mno-split-addresses` and GCC 2.95.2)
  gives no drop worth a cut (the best, `-fno-omit-frame-pointer`, 260); most
  flags make it worse.

## Group 5v

- `SceneLayer::Draw` from 176 aligned to 145 (276 to 255 off), a greedy
  `tools/sweep.py` pass: four `do { } while (0)` (the tile's `oy`, both
  packets' tag words, the grid's last bump), the tile packet's size and
  the grid's last corner stored after their links, the tile pointer
  stepped before the draw mode's bump, and `y2` split.

## Group 5af: siblings

- `SceneLayer::Draw` (145 aligned): its fixed kind draws chunk_51's
  `SpriteDraw` (a sprite, then its texture page's draw mode) 15 times
  per tile, so that matched function is the sibling. Written in its shape
  (`p[1] = 0x66000000 | (b2 << 16) | (b1 << 8) | b0`; the image's two
  halves into `u16 uv`, `u16 c` and `p[4]`, `p[2]`, `p[3]` stored in that
  order before the link; the link through a block-local `z = 1` clamp;
  the page's mode through `u16 *pg = &t->m_06` and the draw mode through
  its own `q`), the sprite loop's body is the original's instruction for
  instruction but for registers (255 to 228 off by position), but 156
  aligned: the hoisted constants, the tile pointer and `oy` take other
  registers (the original: `$s7` 0x04000000, `$s6`/`$s5` the two codes,
  `$fp` 0x01000000, `$s3` 0xE1000200, `$s2` the tile pointer, `oy` in
  `$t6`; ours puts `oy` in `$s5`). A 35-minute `-j1` permuter run on that
  version (15,600 iterations, base score 4240, best 3660) found only
  noise (a dead `if (z)` around the draw mode, `py` written out twice;
  the third quad's tag without its `do { } while (0)`: 157). Not
  committed; `-fno-expensive-optimizations` (chunk_61's flag) changes
  neither version.

## Group X1: today's techniques, swept over the parked functions

A script applied each of the day's transformations (a macro's or a sweep's `do { } while (0)` as a plain block or dropped, struct-order stores, chained assignments split or joined, a global read as a one-element table or through a one-field struct alias, each local's type) one at a time to every parked function, then greedily combined the ones that helped. Here:

`SceneLayer::Draw`: 145 to 114 aligned: `ADD_PRIM61` a plain block (135), the last step's `do` dropped (124), `gOt` read as a table (`gOtArr61[0]`, 119), the fading grid's column count `nx` a `short` (114).

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`SceneLayer::Draw` (chunk_61b): 114 to 108 aligned, with `p` declared in each case that uses it. The closing packet's `p[1] = 0xE1000200; p[1] |= ...;` changes only the position count (302 to 284), so it isn't kept.

## Group D21: register pins

`SceneLayer::Draw` 108 to 104 aligned (302 to 285 off), still parked.

- The tile pointer pinned to `$s2` gives its register but not its place:
  the original sets it after the hoisted constants, where the build sets it
  before. Read as `((Tile61 **)&z->m_60)[i]`, loop.c strength-reduces it
  into a pointer of its own, set after the hoisted constants as the
  original's `addiu $s2, $s0, 0x60` (no pin needed).
- The fixed kind's two links through plain `gOt` (the original's
  `lui`/`lw` at each link; through `gOtArr61` the table's address is
  hoisted into `$t7`): 104.
- Tried, worse: the five hoisted constants written as pinned locals set
  before the loop, in the original's `$s7`, `$s6`, `$s5`, `$fp`, `$s3`
  (138-163: the manual hoist moves the parameter to `$fp`; with `z` pinned
  to `$s0` too, 154); `oy` as a case-local, pinned to `$t6` or not
  (106-116); the colour word's code ORed in another order or through a
  block-local (104-115); dropping the `oy` or tag-word `do`s (110-119).

## Group D32

`SceneLayer::Draw` 104 to 101 aligned (285 to 196 off by position), still
parked.

- The fixed kind's colour word with its high byte and code in locals of
  each arm (`u32 b2 = z->m_20[2] << 16; u32 c = (z->m_20[1] << 8) |
  0x66000000; p[1] = b2 | c | z->m_20[0];`): written as one expression
  GCC ORs the code into the blue; this way it goes into the green, as
  the original's, and the two arms' tails cross-jump from the OR on (104
  to 102, 285 to 218 by position). With `c` alone in a local: 115.
- The size word `p[4] = wh;` stored before the link (101, 196 off), as
  the original's `sw $t5, 0x10` comes before the other stores.

The fading kind (case 2), tried: plain `gOt` at its four links (the
original's `lui`/`lw` at each, where `gOtArr61` hoists the address) puts
`nx` in `$fp` as the original's and cuts the runs out of place from 33
to 23, and computing `x2` after the first link and `y2` after the second
(where the original computes them; the links' `asm volatile` keep sched1
from moving them) to 16, but both raise the aligned count (115-127)
through the registers. The original keeps a copy of `oy` per row on the
stack (`sw $s7, 0x18($sp)` in the inner loop's entry test, reloaded into
`$s4` at each quad) with `oy` itself in `$s7`; `oy = y * h2` per row,
`ox = x * w2`, a row-local copy of `oy` or the multiply in the sums
never kept the copy (loop.c folds it). `oy` and `ox` declared in each
case: 103-105; `x` and `y` in each case: 171-187 (the original shares
them, `$t8`/`$t9` in both).

## Group D39

`SceneLayer::Draw` 101 to 86 aligned (196 to 177 off by position), still
parked.

- **The row's offset as `y * h2`** (`int py = z->m_14 - h2 + y * h2;`,
  no `oy` stepped in the fading case): the inner loop hoists the
  product into a pseudo set before it, and the outer loop strength-reduces
  the product into a giv, so the hoisted pseudo is a copy of the giv,
  left without a register and spilled: the original's `sw $s7, 0x18($sp)`
  at the inner loop's entry and the reloads at each quad (105 alone).
  `x2` computed after the first link (103), then a greedy
  `tools/sweep.py` pass: `do { } while (0)` around `p[4] = x0 | y1`
  (first quad), `p[4] = x1 | y1` moved after the second quad's link and
  in a `do`, the third quad's `p[1]` and `p[2]` each in a `do`, the
  fourth quad's `p[3]` stored after `p[5]` (86; the pass's fifth `do`
  changed nothing and was dropped).
- Left: `nx` is spilled where the original keeps it in `$fp`: the copy
  (5 references, 89 long) outranks it in global alloc (1124 to 1111) and
  takes `$fp`. And `gOtArr61`'s hoisted address takes `$s7`, where the
  original reads plain `gOt` at each link; with plain `gOt` the giv takes
  `$s7`, `w` keeps `$s4`, and reload then spills the giv (fewer
  references) instead of `w` to get its register (124 aligned, 367
  built). The original's reload register is `$s4` with `w` spilled at
  0x20.
- Tried: `px` with `x * w2` too (108), `(y - 1) * h2` (151), `nx` an
  `int` (no change).

## Group D45 (tries, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged). Read against the original's
saved registers: the two cases' allocations are one swap apart. The
original's `$fp` holds the fixed kind's hoisted `0x01000000` and the
fading kind's `nx`, its `$s7` the fading kind's `oy` giv (with its
per-row copy spilled to 0x18); ours gives the `0x01000000` `$s7`, the giv
`$fp`, and spills both `nx` (0x18) and the copy (0x1C): one saved
register short in the fading kind, the one `gOtArr61`'s hoisted address
takes. `nx` computed after `ny`, declared first, after `ny` or at
function scope: 88-106.

## Group D47 (tries, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged). The fixed kind's saved
registers, read against the original's: its `$s7` holds `0x04000000`,
`$fp` `0x01000000`, `$s3` `0xE1000200` and `$s2` the tiles' pointer
(`addiu $s2, $s0, 0x60`); ours has `$s3`, `$s7`, `$s2`, and the pointer
in `$t7`. The original's `$t7` is the quad's `py` (`addu $t7, $v1, $t6`
in the colour test's delay slot), ours `$a1`: with `py` in `$t7` the
pointer finds no caller-saved register free and takes `$s2`, which moves
`0xE1000200` to `$s3` and the rest one up, `0x01000000` into `$fp`. So
the fixed kind's swap comes from `py`'s register, not from the fading
kind. The original also stores `p[4] = wh` before `p[2]` (after `p[3]`'s
two loads); every order of the three stores: 86-97 (`p[2]`, `p[3]`, `p[4]`
and `p[4]`, `p[2]`, `p[3]` both 86), `p[3]`'s halves in locals: 92.

The fading kind: plain `gOt + 1` at its four links (no hoisted address,
as the original) is 124 (367 built): the copy of the row's offset (5
refs, 89 long) then takes `$fp` over `nx` (6 refs, 108 long) and the giv
is spilled. `nx` computed after `ch`, `h2` or `ny` (shorter): 96-106 with
the table, 130-138 with plain `gOt`; `w` a block-local in either case
(the original shares its slot 0x20 between them): 142-174.

## Group D52 (tries, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged).

- The fixed kind's quad in every order of its statements: `px`, `py`
  and the packet's load in all 6 orders, then `p[0]` (with and without
  its `do`), the colour's `if`, `p[2]`, `p[3]` and `p[4]` in all 120:
  1440 builds, 86 at best (the current order, and `p[4]` before `p[2]`
  and `p[3]`, tied). `py` is a global-alloc pseudo there (it lives
  across the colour's branch), and global alloc gives it the lowest
  free register (`$a1`). In the original something else holds `$a1` to
  `$t6` over that branch.
- Each of the six links with chunk_58's unused third (or fourth) link
  output (`ADD_PRIM58`, group D52 there), alone or all together: 84 at
  best (the fading kind's third link). Not kept: a 2-aligned win from a
  workaround that doesn't touch what is left.
- `gOtArr61` declared with a size (`[1]`, `[2]`, so small to cc1): 124,
  the same as plain `gOt`; `[4]`: 86.

## Group D56 (tries, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged). The fading kind's four links
with plain `gOt` read in other forms, after #1095's operands as
statements: `{ u_long *o = gOt; ADD_PRIM61(o + 1, gPacketNext); }`, the
same with `o = gOt + 1`, `gOtArr61[0] + 1` in a block-local: 124 with
plain `gOt` in every form (each link loads gOt again, as the original:
the six loads are there; what costs is the registers, D39's spilled giv),
86 with the table. `OtZ61(1)` at those links: 207; the links through `p`
rather than `gPacketNext`: 182. `nx` pinned to `$fp` (as `s16` or `int`,
with plain `gOt` or the table): 174-205, the pin takes `$fp` from the
fixed kind's `0x01000000` for the whole function.

## Group D62 (tries, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged). #1110's `const` alias lever on
`gOt` (the function never writes it): `gOtArr61` declared `u_long *const
gOtArr61[] asm("gOt");`, so its reads are unchanging loads: 159 aligned
(360 built); only the fixed
kind's two plain-`gOt` links through a `const` alias of the plain name,
99 (363 built).

## Group D70 (notes, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged). Why the fixed kind's `py` gets
`$a1` (the original's `$t7`), from `tools/regprio.py`: `py` (8
references, 26 long, priority 9231) is the eighth pseudo global alloc
takes, after `z`'s copies, `p` (`$a2`) and `t` (`$a3`) and before `px`
(8889), the column's offset giv (7759), `x`, `y`, `i`, `oy` (1892) and
`wh` (1846); it takes the lowest free register, `$a1`. The original's
`$t7` is above all of those (`px` `$t0`, the giv `$t1`, `i` `$t3`, the
row's giv `$t4`, `wh` `$t5`, `oy` `$t6`), so there `py` is allocated after
them, or every one of `$a1` to `$t6` is busy over its life; `$a1` is
free over `py`'s life in the original's final code (its `lhu $a1` comes
after `py`'s last use), so sched1's order, which allocation sees, may
have had the `p[3]` loads before `py`'s shift. The original has `py` in
`$t7` and `px` in `$t0` in the fading kind as well.
- `px`/`py` at function scope (one pseudo each for both kinds): `px`
  91, `py` 97, both 104; `py`'s priority goes up (18605: the fading
  kind's references add, its life only to 43).
- `py` pinned to `$t7` in the fixed kind: 114 (`p` then takes `$a1`,
  everything below moves); in both kinds 130.

## Group D74 (tries, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged). D70's lead, `py` (8
references, 26 long, 9231) allocated after `$t0` to `$t6`'s pseudos:

- **The tile word's loads before `p[2]`.** `u32 tw = *(u16 *)&t->m_00 |
  (t->m_02 << 16);` in a block before `p[2]` (or the two loads in
  locals, or `py << 16` in a local too): the `lhu`s now come after `py`'s
  shift, as the original's, but `py` keeps `$a1` (the shift writes it in
  place) and the count goes to 92 (`p[4]` first as well: 95-96).
- **`py` kept live longer.** `py` at the case's scope with `KEEP_LIVE(py)`
  (match.h) after the column loop or the row loop: 10 references over 56
  (5357), still ahead of `oy` (1892) and `wh` (1846); `py` takes `$t1`,
  96. Inside the column loop's end: 110. To pass under `wh` its life
  would have to span the whole loop nest.
- Left: as D70. In the original `wh` is `$t5` and `oy` `$t6`, ours the
  other way round, so `wh` is also ahead of `oy` there.


## Group D77 (tries, nothing kept)

`SceneLayer::Draw` (86 aligned, unchanged). D74's lead, `py` ranked under
`oy` and `wh` (or `$a1` busy over its life, as a local of the `p[3]`
loads would make it in sched1's order):

- The tile word's loads moved ahead: `u32 tw` read before `p[0]` (live
  across the colour's branch): 110; the low half alone in a local after
  `py`: 107; both halves in locals in a block with `p[2]`, `p[3]`: 92.
- `oy` added at `p[2]` (`py` without it, so it ends one add earlier):
  92.
- `oy` without its `do { } while (0)` (the original has `wh` in `$t5`
  and `oy` in `$t6`, ours the other way round): 90, with `p[4]` stored
  first as well: 90.

## Group D79 (86 to 82 aligned)

`SceneLayer::Draw`: the scene's fifteenth virtual read into a variable pinned
to `$v0` (`register void (*fn)(void *, int) asm("$2") = ...m_func;`). Free,
the vtable's pointer took `$v0` and the function `$v1`, the original's
other way round. The pointer pinned to `$v1` instead: 88, `gDisplay` then
loaded into `$v0` (the original's `$a2`; pinned there too, 84). chunk_57's
`CModuleMr3::ProgressGaugeDraw` has the same call, and pinning there took it from 38 to
34. Left: the hoisted constants' saved registers (`0x4000000` in `$s3` for
`$s7`, `0x1000000` and `0xE1000200` one up, the tile pointer `$t7` for
`$s2`), and the fading grid's `nx`, row copy and quads.


## Group D81 (notes, nothing kept)

`SceneLayer::Draw` (82 aligned, unchanged). chunk_61b doesn't include
`match.h`, so `KEEP_LIVE` and the other macros compile there as calls (a
`KEEP_LIVE(nx)` try came out 369 built). Include it before trying them.

- **Why the fading grid's `nx` is spilled.** In the original, `nx` is in
  `$fp`, the row offset's giv in `$s7` (copied to 0x18 at the inner
  loop's entry), and `w` is a stack word reloaded through `$s4`. Ours
  hoists the OT's address (`gOtArr61`, one `la`) into `$s7`. The giv
  (priority 1429) then takes `$fp`, and `nx` (1101) is left on the stack
  at 0x18. Without that hoist (plain `gOt` at the four links, the
  original's `lui`/`lw` at each), `$s7` is free, but `w` (2773) takes
  `$s4` and the giv is spilled instead (120 aligned, 367 built). So in
  the original, `w` must have had no saved register left when global
  alloc reached it, or `$s4` was busy over its life. The case-1
  constants, also in saved registers, may be what keeps it busy.
- `nx` as an `int` (no change), `nx = 0x200 / w2; nx++;` (93).

Left: as D79.

## Group D83 (read only)

`SceneLayer::Draw` (82 aligned, unchanged). #1163's `OPAQUE` lever (a
global's load that CSE folds where the original keeps a load or a
reload_cse copy) has nothing to work on: every `gPacketNext`, `gOt`
and `gOtBuffer` load of the original is in ours, the steps are
`gPacketNext += N` on the global, and the only extra loads are the
spilled `nx`'s stack reloads (D81).

## Group D85 (tries, nothing kept)

`SceneLayer::Draw` (82 aligned, unchanged), with `match.h` included in a
scratch copy.

- **Why reload spills the giv and not `w`.** With plain `gOt` at the
  fading kind's four links (D81: 120 aligned, 367 built), global alloc
  gives `w` `$s4` and the row offset's giv `$s7`, as the original's, and
  reload then evicts `$s7` (the giv) where the original evicts `$s4`
  (`w`). Ours makes the fixed kind's `0x01000000` again through `$s7`
  (`lui $s7, 0x100` at the tiles' closing packet): a constant left
  without a register, or evicted with the giv, and nothing else of the
  fixed kind's in `$s7`, so `$s7` is the cheap register. In the original
  that constant is in `$fp`, which reload never takes, and `$s7` holds
  the fixed kind's `0x04000000` as well as the giv, so `$s4` (`w` alone)
  is the cheapest. So the fading kind's spill follows from the fixed
  kind's allocation (D47's chain: `py`'s register, then the tile pointer,
  `0xE1000200`, `0x04000000`, `0x01000000`).
- `KEEP_LIVE(w)` (match.h) after the row loop, after the column loop, in
  it, or at the function's end: 120-140.
- The fixed kind's `w` a local of its own (the fading kind's `w` then 5
  references, 862): 363 built (the original 364) and 22 opcode runs out of
  place, the fewest yet, but `w` is never allocated, so its slot is 0x10
  (the original's 0x20, reload's eviction slot), reload takes `$s7` and
  the constants and giv move one register down: 140 aligned. The original
  stores the fixed kind's `w` to 0x20 too, so it is one variable there.
- Pins (`register ... asm`) of the fixed kind's constants to the
  original's `$s7`, `$fp`, `$s3`, `$s6`, `$s5` (in five combinations):
  117-164. The tile pointer as a pinned `Tile61 **` stepped by hand
  (`$s2`): `i` takes the original's `$t3` and `0xE1000200` a temporary
  (`$t7`), 81 aligned (from 82) with the table and 119 with plain `gOt`;
  with `py` pinned to `$t7` as well, 109 and 147. Not kept: a pin for one
  aligned.

## Group D89 (tries, nothing kept)

`SceneLayer::Draw` (82 aligned, unchanged), with `match.h` included in a
scratch copy. The lever that unpinned chunk_62's `Anim::DrawKind0` (more
references through `KEEP_LIVE`, which ranks a value earlier in
allocation) applied to D70's lead: the fixed kind's `py` (9231) is taken
before `oy` (1892), `wh` (1846), `i` and `px`, so it gets `$a1` where the
original has `$t7`.

- `KEEP_LIVE` of `oy`, `wh`, `i` or `px` in the inner loop (after `p[4]`;
  no longer lives, only more references): 96-104. The asm is volatile,
  and the loop's schedule moves around it.
- The same at the row loop's level (its top or after the column loop),
  once or twice each: 89-92. Twice each, `wh` and `oy` rise to 5217 and
  5000, still under `py`, and the loop weights make every reference
  there count 3, so getting all of them over `py` would take many more.
  That's unlikely to be how the original got its order.
- `KEEP_LIVE(py)` after `p[4]`: 88.
- No call in the function drops a non-void result (the virtual is
  `void`), so the `void` alias lever has nothing to work on.

## Group D91 (tries, nothing kept)

`SceneLayer::Draw` (82 aligned, unchanged), with `match.h` included in a
scratch copy. D70's lead, the fixed kind's `py` (`$a1`, the original's
`$t7`):

- **What `py` in `$t7` would fix.** With `py` forced off the temporaries
  (case-scope `py = 0`, `KEEP_LIVE(py)` at the tile loop's top and
  `CLOBBER_REG("$5")` before `p[2]`; 85 aligned, not kept), the tile
  pointer (the one in `$t7` now) takes the original's `$s2`, and
  `0x01000000` (`$fp`) and `0xE1000200` (`$s3`) are the original's too:
  D85's chain starts at `py`. Left then: `0x04000000`, `0x66000000` and
  `0x64000000` in `$s5`/`$s7`/`$s6` (the original's `$s7`/`$s6`/`$s5`).
- **`py` needs a low priority and `$a1` busy.** In the original's code
  `$a1` is free over `py`'s life, and `px` (`$t0`), the giv (`$t1`), `i`,
  the row giv, `wh` and `oy` (`$t3`-`$t6`) all come before it. `py` at the
  case's scope, kept live at the end of the tile loop or after it: life 83
  to 107, priority 3084-3614, still over `oy` (1892) and `wh` (1846); 96-108
  aligned. The references are weighted by the loop depth (each one in the
  column loop counts 4), so its life would have to be about 160 insns.
- **The lead: `px` and `py` shared with the fading kind, over the fading
  kind's block-locals.** The original has `px` in `$t0` and `py` in `$t7`
  in both kinds. The fading kind's column body is one block, so its own
  `px`/`py` are block-locals; at function scope (one pseudo each for both
  kinds) they are global, and global alloc places them after local alloc
  has placed the fading body's block-locals. The original's fading body has
  those in every register from `$a0` to `$t6` (`p` `$a0`, the links'
  `$a1`/`$a2`, `y0` `$a3`, `y1` `$t1`, `x1` `$t2`, `x0` `$t3`, `x1|y0`
  `$t4`, `x1|y1` `$t5`, `x0|y1` `$t6`), so a shared `py` living over them
  can only take `$t7`, which is free in the fixed kind too. (The same
  lever as chunk_62's `Anim::DrawKind0` in group D91: one face pointer for
  two loops took the original's `$t0`.) Tried:
  - `px`/`py` at function scope: 100 aligned (`py` 18605, `$t1`).
  - With that, the fading kind's `y2 = (py + h2) << 16` moved after the
    first link, where the original computes it (`addu $a3, $t7, $s2`
    after the first `swl`s): `py` lives to there (life 54) and takes
    `$t3`, and the fixed kind's tile pointer, `0x01000000` and
    `0xE1000200` are the original's; 103 aligned, as the fading body's
    locals are not in the original's registers yet. `y2` moved with `px`
    and `py` per kind: 98.
  - Left in that body: the original computes `y1 = (py + ch) << 16` after
    `p[3]`'s store, reloads the row offset, `w` and `ch` through `$s4`
    (0x18, 0x20, 0x10), and loads `gPacketNext` before the row offset.
  Next: with `px`/`py` shared, rework the fading body's statement order
  until its block-locals take the original's registers.

## Group D93 (82 aligned to matching)

`SceneLayer::Draw` matches; chunk_61b has no parked function left. From
D91's lead (`px`/`py` at function scope, `y2` moved), one step at a time:

| Step | Aligned |
|---|---|
| D91's variant: `px`/`py` shared, `y2` after the first link | 103 |
| `y2` after the second link instead (the original's `addu $a3, $t7, $s2` follows the second quad's `swl`s) | 68 |
| `gOt + 1` at the fading kind's four links, not `gOtArr61[0] + 1` | 61 |
| `KEEP_LIVE(nx)` after `h2` (nx over the giv's copy: `$fp`, the copy spilled to 0x18) | 52 |
| the fading body rewritten plainly: each quad's six words in order, then its link and step; D39's four `do { } while (0)`s and two moved stores dropped | 20 |
| the column offset `x * w2` in `px`, no stepped `ox` in this kind (its giv set after the hoisted constants, as the original's `$s1`) | 19 |
| the fixed kind's `p` per block (the closing packet's its own, `$a0`) | 14 |
| `p[0] = 0x04000000` out of its `do` (its references 6 to 5: the three colour constants then go `$s5`/`$s6`/`$s7` in the original's order) | 8 |
| the row loop a `do { } while ((y += 2) < 6)` with `y = 0` at the tile's top (the original sets it first; `for (; y < 6;)` lost the constants' hoist) | 7 |
| `oy` out of its `do` (`oy` `$t6`, `wh` `$t5`) | 2 |
| `p[3]`, `p[4]`, then `p[2]` | 0 |

The `KEEP_LIVE(nx)` and `nx`'s `s16` were no longer needed at the end
(both 0 without), so chunk_61b doesn't include `match.h`; the virtual's
pin to `$v0` (D79) is still needed (7 aligned without). With the fading
kind on plain `gOt`, `gOtArr61` had no use left and is gone.
