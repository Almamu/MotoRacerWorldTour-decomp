# The game's chunk_33: the race and its bikes (#34)

The race (`Race33`, chunk_39's `Own39`) and its run's five bikes (0x568
bytes each, chunk_39's `Obj39`):
- a bike by a player's slot (`m_470`): the element after its current one
  marked (bit 1), the others unmarked;
- a string and one or two numbers drawn, the text state set first;
- up to four images drawn, a counter advanced by a bike's value at 0x43E;
- the zones' entries flagged (0x10) once each, the zones out of the
  current map dropped;
- the entries flagged (0x10) when `Frustum::Contains` accepts their position;
- the course's three lists of items unflagged;
- each bike's two boxes reset to empty (low corners 0x7FFFFFFF, high
  0x80000000), then updated through `Anim::SubtreeBounds`, `VecMin`
  and `VecMax`;
- the race's counts (bikes in, of kind 1), its reset: fields and flags
  set, the counts recomputed;
- a string by index (a `switch` over six), and an image drawn scaled by
  a bike's values.

One file, `src/langimg/chunk_33.cpp`, 0x800536F4-0x800554E0.

21 functions: 17 match, 3 are parked, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `CModuleMr3::s_slipstreamImage0`, `CModuleMr3::s_slipstreamImage1`, `CModuleMr3::s_slipstreamImage2` and `CModuleMr3::s_slipstreamImage3`;
`-fmove-all-movables` and maspsx's `--jtbl-align=2` since wave 2 (below).

## Notes

- **The racer declared small.** `CModuleMr3::ScanGround` and `CModuleMr3::MarkObjects` pass
  `gFrustum` (chunk_06's racer) as one `la`, never split. Declared as a
  `Racer` or an array of unknown size it was split and scheduled (with a
  `nop` gone from the call's delay slot); declared `extern int
  gFrustum;` and passed as `(Racer *)&gFrustum`, both matched.
- **A bike's flags as shifts.** `CModuleMr3::CountEntries` counts the bikes in the
  race (bit 6) and those of kind 1 (bits 1-5, signed). As bitfields, GCC
  merged the two tests into one masked compare (`andi 0x7E`, `== 0x42`)
  and compared the kind as `andi 0x3E`; the original extracts each
  field. `(p->m_00 >> 6) & 1` and `(int)(p->m_00 << 26) >> 27 == 1`
  matched.
- **A counter and an end per loop.** The same function's two loops each
  have their own count and end pointer: with one count and one end for
  both, the first loop's registers swapped. Then the constant 1 in a
  local (`one = 1;` before the second loop, `== one`) put its `li` where
  the original has it (the permuter found it).
- **A load in each branch.** `CModuleMr3::DrawPoints` loads the screen's x from
  one of two fields and the y (the same field either way) in each branch;
  with the y loaded after the `if`, it was scheduled later.
- **A field read before a copy.** `CModuleMr3::MarkObjects` reads the found
  object's pointer at 0x04 before copying a vector to the stack:
  `Ent33x *y = x->m_04;` first.
- **The step's order.** `CModuleMr3::EndCrashes`'s loop increments its pointers
  before its count: `for (i = 0; i < 5; b++, i++)`.
- **`do { } while (0)` around three statements.** `CModuleMr3::InitShadows` copies
  a vector to the stack and passes its address to a call in a loop; GCC
  hoisted the address out of the loop and kept it on the stack, the
  original computes it before the call. The permuter's `do { ... } while
  (0)` around the copy, a store and the call matched; an inline function
  for them didn't.
- **`&= 1` on a flag.** `CModuleMr3::MarkCells` masks a 0-or-1 flag with
  `andi 1` before clearing it: `test &= 1;` written out matched, a `bool`
  didn't.
- **A `mult` for a constant.** `CModuleMr3::DrawCrouch` multiplies by 0xB33 with
  `mult`; written `* 0xB33`, GCC used shifts and adds; with the constant
  in a local (`sc = 0xB33;`), `mult`.
- **Parked.**
  - `CModuleMr3::Message` (a call on one of two objects with a value from a
    table): the call through an inline function (the permuter's idea)
    and the colour masked first get it to registers, one up from the
    original's.
  - `CModuleMr3::DrawCrouch` (an image drawn scaled): registers only.
  - `CModuleMr3::DrawShadows` (the bikes' blocks updated, then passed on for each
    of two flags): saved registers swapped.
  - `CModuleMr3::DrawSlipstream` (the four images): the drawing loop walks more
    pointers than the original's.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::ShowDashboard` | matches | two of the screen's fields passed on, unless 0x358 is set |
| `CModuleMr3::MarkNextPoint` | matches | the element after a bike's current one marked |
| `CModuleMr3::DrawPoints` | matches | a string and numbers drawn |
| `CModuleMr3::DrawSlipstream` | matches | four images: the images' address in a local (the permuter's) |
| `CModuleMr3::MarkCells` | matches | the zones' entries flagged |
| `CModuleMr3::MarkObjects` | matches | the entries flagged by position |
| `CModuleMr3::ScanGround` | matches | the course's lists unflagged |
| `CModuleMr3::DrawView` | matches | a player's view drawn: the camera, the course's items and sounds, the bike |
| `CModuleMr3::InitShadows` | matches | the boxes reset and updated |
| `CModuleMr3::QuitHook`, `Mr3Entry15` | match | empty |
| `CModuleMr3::DrawShadows` | matches | the blocks updated and passed on |
| `RaceEntry::ModeName` | matches | a string by index |
| `CModuleMr3::Message` | matches | a call on one of two objects |
| `CModuleMr3::DrawCrouch` | matches (group 3v) | an image drawn scaled |
| `CModuleMr3::Frame` | matches | the race's frame |
| `CModuleMr3::CountEntries` | matches | the race's counts |
| `CModuleMr3::FrameBegin` | matches | the race's reset |
| `CModuleMr3::StartSeqs` | matches | the sequences of kind 2 started |
| `CModuleMr3::FrameRecord` | matches | two calls if set |
| `CModuleMr3::EndCrashes` | matches | the bikes' flags cleared |

## Group 2

`CModuleMr3::DrawView` matches. The "matrices by value" are three locals: the
camera's turned matrix made in a block's own local (`m`, at 0x50), copied
to the one passed on (`t`, at 0x10) and from that to a third never read
(`u`, at 0x30); the camera's position copied into a block-local vector
in `m`'s slot and set as `t`'s translation through an inline taking
`&t`. Then the course's three lists of items with the player's sound set
(`SetSp` around the walks), and the followed bike's position. It needed:
- `TrackVis::SetPlayer` given the function's own `i` (it takes two arguments);
- the sound set's address as an `la`: `gWorldViews` declared `int`
  (small) and indexed as `&((Snd33 *)&gWorldViews)[i]` at each call, as
  chunk_28 does; declared as an array, GCC kept `%hi` in a register;
- the bike through an inline taking the run and the index
  (`Bike33At(o->m_378, o->m_470[i])`), so the run is loaded before the
  index's test;
- the player's flags read as `((u32 *)o->m_488)[i]`: with the field
  read as `int` (or the field declared `u32`), GCC adds the index's
  offset to the object the other way round (`addu $v0, $s1, $v0`).

## Group 2, wave 2

`CModuleMr3::Frame` (437 instructions, untouched before) matches: the race's
frame, which calls chunk_35's `CModuleMr3::BikesFrame` for the bikes, with seven
calls on the scratchpad's stack (`SPAD_STACK`, see chunk_35's write-up;
one at 0x1F800300). Notes:

- **Two chunk settings.** The loop over the bikes keeps 0x42 in a saved
  register: `-fmove-all-movables`, which changes none of the chunk's other
  functions, matched or parked. And its `switch`'s jump table sat 4
  bytes after the original's, every later address with it (`make` failed,
  `try_func` passed): the chunk's `.rodata` starts at 0x800B7674, off the
  8-byte grid, so maspsx's `--jtbl-align=2` (chunk_73's case).
- **The callee's second argument.** `StartLights::Init` (chunk_58) takes two
  arguments and the original passes the run's time to it and to
  `StartLights::Update` in `$a1`; declared with one, the time went into `$v1`
  and two saved registers swapped.
- **A place stored as a byte through a local** (`int p = r->m_40[i];
  b->m_41 = p;`): stored directly, GCC narrowed the load to `lbu`.
- **The bikes by index through `Bike33At`**, the run read for each call,
  and the counting loops as `do`/`while` from `two` (the original tests
  the count only at the bottom).
- `o->m_380 = o->m_380 && o->m_382;` gave the original's copy and test.

`CModuleMr3::Message` matches with the image table indexed by hand, `*(int
*)((u8 *)gMr3MessageLines + (r << 2))`: indexed, GCC built the object's
address (`o->m_310[i]`) before the table entry's and every register
from there was one up (23 of 44 off).

## Wave 7 (group 3k)

`CModuleMr3::DrawCrouch`: 32 to 6 off, every opcode in place. `D_800CC28C` is
read through an array (`extern Img33 *D_800CC28C[]`, `[0]`): the
original builds its `%hi` in another register than the loaded pointer
(`lui $v0`, `lw $a3, %lo(D_800CC28C)($v0)`), which only GCC's split of
an array gives. Then the sums built in place (`v += q; v += ... >> 12`),
`0xB33` copied into `w` before the multiply, the x through a local (`int
y = s->m_1C - 1; x = y - (...)`) and `gSpriteLevel` stored before
`gSpriteMode` (the permuter's, 110 to 40 in its score). Left: the speed's
multiply by 0xB33 swaps `$v0` and `$v1` (6 off).

## Wave 8 (group 3l)

`CModuleMr3::DrawCrouch` (6 off): the multiply `(diff * o->m_39C[i])` is `mult
$v1, $v0` in the original (the field first) and its product and `0xB33`
swap registers. Written `o->m_39C[i] * diff` the multiply's operands
match but the loads before it move and the quarter and the screen swap
`$t0`/`$t1` (20 off); with the product into a local first, or the two
factors in locals in either order, 6 again; `w = (v * sc >> 12) + 0x666`
without the copy into `w`, 29-31. The permuter (5000 iterations from the
6-off base) found nothing.

The greedy pass kept, parked: `CModuleMr3::DrawSlipstream` (93 to 88: `p =
&CModuleMr3::s_slipstreamImage0; p += n;`, a `do` around `gSpriteLevel = 0x80`, the two flag
stores swapped).

### Wave 8 (group 3l), second batch

`CModuleMr3::DrawShadows`: 61 to 36 off (30 aligned). The bike's vector copied
field by field with the flag stored between its loads and its stores
(`x = ...; y = ...; z = ...; b->m_184 = one; v.vx = x; ...`, 57), and the
first loop and the two pointers' setup after it in a `do { } while (0)`
(the permuter's idea, 60 to 30 aligned). Left: the first loop's saved
registers (the count, the bike, its 0x178 and 0x54 fields) in another
order.

The aligned sweep kept: `CModuleMr3::DrawSlipstream` (a `do` around the colour index's
sum and the flag stores swapped, 80 to 57 aligned).

### Wave 8 (group 3l), third batch

`CModuleMr3::DrawShadows` matches (61 off). After the second batch's 30 aligned:
the second walk with a bike pointer and a count of its own (21), `c`
bumped before `f` and the second loop's `j = 0` before its pointers (16),
the vtable entry cast to a function returning `int` (8; its result is
unused, and as declared, returning a pointer, the table took `$v0`), the
count set to 0 at the top and the flag 1 after it (4: the prologue sets
them before copying `o`), and the permuter's last step: the first loop
out of its `do { } while (0)`, which the other changes made unneeded.

## Wave 10 (group 3n)

`CModuleMr3::DrawSlipstream` (89 off) tried: the loop's table row through one
pointer (`int *e = CModuleMr3::s_slipstreamOffsets[n];`), a base pointer local, a `for`, and
a `goto` loop. The original indexes the table from `n` in each pass
(`sll $v0, $s0, 3` in the back branch's delay slot, the base hoisted to
`$s4`); GCC strength-reduces both reads (`-dL`: "giv ... reduced"). The
`goto` loop isn't reduced but loses the hoisting and the branch's shape
(97 off). None kept.

## Wave 11 (group 3o)

`CModuleMr3::DrawSlipstream`: 46 to 8 aligned (89 to 11 off), scheduling only now.
- The table row through one pointer bumped between its words (`int *e =
  CModuleMr3::s_slipstreamOffsets[n]; int tx = *e++ - 0x20; int ty = *e + 0x20;`): GCC no
  longer strength-reduces the two reads, so the row's address is
  rebuilt from `n` each pass (`sll $v0, $s0, 3` in the back branch's
  delay slot) off one hoisted base, and the frame and saved registers
  are the original's. `e[0]`/`e[1]` is still reduced (47 aligned), and
  `-fno-strength-reduce` with `e[0]`/`e[1]` gets 34.
- The flag read into an `int` (`int on = o->m_00a; if (!on)`): the
  original sign-extends the 1-bit field (`negu`) before testing it;
  `!o->m_00a`, `== 0` and `(int)` casts fold it to the `andi`.
- The speed's step stored and then added in two statements
  (`CModuleMr3::s_slipstreamStep[i] = (v & 0x1E00) >> 10; CModuleMr3::s_slipstreamFrame[i] += CModuleMr3::s_slipstreamStep[i];`)
  in place of the chained assignment in a `do { } while (0)` (30 to 13
  aligned): GCC adds the stored value without reloading it, as the
  original.
- No `do` around the brightness's store, `p = &CModuleMr3::s_slipstreamImage0 + n` in one
  expression, the screen's load before `n`, and the brightness's store
  before the colour's (the greedy sweep's swap, 12 to 8).

Left: the table's base is built in `$v0` and copied to `$s4` where the
original builds it in `$s4`, and the colour's store, the screen's load
and `&CModuleMr3::s_slipstreamImage0` come in a different order. Not it: every order of the
six statements from the mode's store to `p` (359 variants), the base in
a local (`int (*tab)[2]` or `int *` with `n * 2`) set at four places
(9-18), `-fno-move-all-movables`, `-fno-strength-reduce`.

## Wave 12 (group 3p)

`CModuleMr3::DrawSlipstream`: 8 to 6 aligned (11 to 9 off). The images' table
declared with one row (`extern int CModuleMr3::s_slipstreamOffsets[1][2];`, an 8-byte
object): GCC loads its address as one `la`, both halves in `$s4`, as
the original does, where the full-size array split it with the high half in
`$v0` (matching_techniques.md, "Why the scalar declaration works").
Left: the stores to the brightness and colour, the screen's load and
`&CModuleMr3::s_slipstreamImage0` come in another order, so `&CModuleMr3::s_slipstreamImage0` takes `$v0` where
the original has `$a0`. Not it: every order of the mode, brightness and
colour stores, the screen's load, `n` and `p` (the source order doesn't
change the schedule at all), the three stores through an inline (with
`int` or `u8` parameters), `p` as `n + &CModuleMr3::s_slipstreamImage0`, `&(&CModuleMr3::s_slipstreamImage0)[n]`,
by bytes, or through an alias `int[1]`, `[2]`, `[4]` or `[]`; the
swap, `do` and split sweeps find nothing.

## Group 3u

`CModuleMr3::DrawCrouch` (6 aligned, unchanged). The original multiplies
`m_39C[i]` by the difference (`mult $v1, $v0`, the product in `$v1`).
`v += (o->m_39C[i] * (o->m_3A4[i] - lo - q)) >> 12;` gives that
`mult`/`mflo` exactly, but then `w`'s 0xB33 (set early by `w = sc;`) and
the product overlap, so `w` moves to `$t0` and `q` and `s` swap (19
aligned). Taking 0xB33 into a block-local constant instead
(`{ int c = 0xB33; w = (v * c >> 12) + 0x666; }`, `w` born at the add, as
the original's `$v1`) moves `v` to `$a3` and the constant to `$a1` (28);
`w = (v * sc >> 12) + 0x666` and other splits: 19-37. The swap, `do` and
split sweeps on the first form find nothing.

`CModuleMr3::DrawSlipstream` (6 aligned): all 120 orders of the five statements
before the loop (the three stores to `gSpriteMode`, `gSpriteLevel` and
`gSpriteRed`, `scr`, `n`) give 6 or worse. The scheduler places the
stores the same way whatever their order (they are to distinct globals).
The difference is `gSpriteLevel`'s store: the original's comes last, so
0x80 holds `$v0` and `&CModuleMr3::s_slipstreamImage0` takes `$a0`.

## Group 3v

`CModuleMr3::DrawCrouch` matches (6 aligned to 0). The speed's sum and both
multiplies in one block, with the sum in a block-local `u` started from
`v + q`:

```c
{
    int d = o->m_3A4[i] - lo - q;
    int u = v + q;

    u += (o->m_39C[i] * d) >> 12;
    w = (u * sc >> 12) + 0x666;
}
```

Why it works, from the `.lreg`/`.greg` dumps: with `w = (v * sc >> 12)`
the constant (`sc`, moved next to its use by `update_equiv_regs`) is
block-local and dies in the `mult`, so local alloc ties the product to it
(the first operand `v` is global and can't be tied) and gives both `$a1`;
`v` then can't have `$a1`. The original has `v`, the product and the
shift all in `$a1`. With `u` local to the block, local alloc ties the
product to `u` (the first operand, dying there), the constant gets `$v0`,
and the copy into `u` gives `v` the preference that keeps `m_554`'s
pseudos off `$a1`. `m_39C[i]` first in the first multiply gives its
`mult $v1, $v0`.

## Group 3y

A greedy sweep (aligned) on `CModuleMr3::DrawSlipstream` (6): nothing better.

## Group 3ae (workarounds reviewed, none removed)

- `CModuleMr3::InitShadows`'s `do { } while (0)` around the vector copy and call: without it, or with a
  pointer to `v` for the copy and the call, `&v` is hoisted (127 off). Kept.

## Group 3ag (permuter)

`CModuleMr3::DrawSlipstream` matched. A permuter run (`-j1`, 30 min, 19.8k
iterations, base score 280) found score 0 in 54 variants, all the same
change: `&CModuleMr3::s_slipstreamImage0` assigned to a pointer local before `p = ... + n`.
Written plainly as `imgs = &CModuleMr3::s_slipstreamImage0; p = imgs + n;` (with `imgs`
declared in the block) it matches. With the address as its own
statement, the `lui`/`addiu` pair is a pseudo of its own that sched1
places earlier, before the text's brightness and colour stores, as the
original does. Spelled as `p = &CModuleMr3::s_slipstreamImage0; p += n;` it gets worse (8
aligned), and `&(&CModuleMr3::s_slipstreamImage0)[n]` stays at 6.
