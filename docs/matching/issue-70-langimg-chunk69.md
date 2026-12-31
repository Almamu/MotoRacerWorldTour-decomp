# The game's chunk_69: a game object's screens (#70)

Functions on a large game object (`Game69`; chunk_70 works on the same
one). Through its two views (`m_A80`, `m_A84`, chosen by the mode at
`m_A90`) it reaches a screen (`Scr69`). The small functions here:
- a screen's three request flags set when a state is 2, and those
  requests handled (one copies a name back);
- a name copied between the screen's drawing and a record (`m_A9C`);
- a 0x7000-byte buffer passed to `WorkBuf::DecodePicture` through chunk_58's
  buffer class;
- timers and a flag set or cleared;
- a part of the screen moved by a fraction of the time;
- three slots reset;
- a 0x15AC-byte block passed to `CardTask::Init`, and one copied back
  into `gGameStatePtr`, with two of the display's values set from it.

One file, `src/langimg/chunk_69.cpp`, 0x8009B17C-0x8009D0E4.

23 functions, all matching (after group D82; 20 matched and 3 parked after group 5, wave 3).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, one small
global.

## Notes

- **An 11-byte name copied as a block.** The names are `char c[11]`
  structs at odd offsets (0x17C, 0x187); struct assignment gave the
  original's two `lwl`/`lwr` words and three byte moves.
- **chunk_58's buffer on the stack.** `MenuFirstPageDisp` builds a buffer
  object on the stack around a `new char[0x7000]`, calling its
  constructor and destructor (`WorkBuf::WorkBuf`, `WorkBuf::~WorkBuf` with 2)
  by hand. The array is freed with an explicit `if (p) delete[] p;`.
- **`memcpy` called, not inlined.** With `gGameStatePtr` declared as a
  `u8 *`, GCC expanded the 0x15AC-byte `memcpy` inline. Declared as a
  `void *` (as chunk_70 does), it's a call, as in the original.
- **A callee's result, unused.** `MenuLectureClose` ends with a call to
  `SfxPlay`, which returns a handle (chunk_71 keeps it). Declared
  `void`, two registers swapped before the call; declared returning
  `int`, it matched (the permuter found it).
- **A record's address kept.** `MenuSrSinglePreOpen` and `MenuSrChampPreOpen` keep
  `&o->m_A9C->m_08` in one saved register and store its first field
  through it. GCC folds that first store into `m_A9C + 8` and keeps both
  addresses. Both are parked.
- **`try_func` doesn't see relocations, again.** `MenuSrChampPreOpen` was 4
  instructions off but left unparked by mistake; `make` failed and the
  differing bytes, mapped to an address (`0x80011800 + offset - 0x10`),
  pointed at it.

## Group C, continued

- `MenuBdVitesseOpen` (the settings screen filled from the record: the
  fields hidden or shown by the record's mode, eight values set through
  `MenuActionPignon`, the name copied) is written and parked, 10 off, in
  registers only. The entries' counter incremented in a statement of its
  own (`k++;` after the call, not `s->m_5C[k++]` in it) took it from 153
  to 10. `Scr69` now names its fields at 0x30 to 0xA4.

## The functions

| Function | State | Notes |
|---|---|---|
| `BdVitesseUpdate` | matched | the run's results printed |
| `MenuBdVitesseOpen` | matches | the settings screen filled |
| `MenuBdVitesseClose` | matches | the name copied to the drawing |
| `MenuBdVitesseHandle` | matches | a call when there's a screen |
| `MenuActionPignon` | matches | a part moved by a fraction |
| `MenuBdVitesseDraw` | matches | the speed graph (group D82) |
| `StandShowStats` | matches | a run's measures computed and shown (group C large functions) |
| `StandShowPits` | matches | the view's four items shown or hidden |
| `MenuStandHandle` | matches | the screen's requests handled |
| `MenuStandOpen` | matches | the view's record picked and named |
| `MenuStandClose` | matches | the name kept from the drawing |
| `MenuActionPitsYes`, `MenuActionPitsNo`, `MenuActionClear` | match | a request flag set when the state is 2 |
| `MenuSrChampPreOpen` | matches | the record set up, with a label (group 5, wave 3) |
| `MenuSrSinglePreOpen` | matches | the record set up (group 5, wave 4) |
| `MenuFirstPageOpen` | matches | a timer set, a flag cleared |
| `MenuFirstPageDisp` | matches | a buffer passed to `WorkBuf::DecodePicture` |
| `MenuFirstPageClose` | matches | a timer reset |
| `MenuLectureOpen` | matches | the 0x15AC-byte block passed on |
| `MenuLectureClose` | matches | the block copied back |
| `MenuActionClearChamp` | matches | three slots reset |
| `MenuStartCheatKey` | matches | a script's cheat codes |

## Group C follow-up

- `StandShowPits`: the view's four items (two through objects at 0x21C0
  and 0x21C4, two directly) get flag 2 set or cleared, and the layout's
  two values are set to match; with flag set, chunk_20's `ScenePage::GroupShow`.
  Matched as written once `View69` and `Scr69` had the fields.
- `MenuStandOpen`: the record (0x198 bytes, `Draw69`) for the mode, the
  track's laps (`gSetupBankByClass`'s table copied to the stack) and the player,
  named from the saved name. `gGameBike` is also read as a number here
  (an `asm` alias, as in chunk_71), and the scene's words at 0x14 and
  0x21D0 are written as words.

## Group C, continued

`MenuStartCheatKey` (a script's handler: a code looked up in `gCheatSeqs`'s
list, its effect, then a flash) matches:
- the list is declared small (`extern int gCheatSeqs;`, passed as
  `(char *)&gCheatSeqs`): GCC then accesses it `$gp`-relative and maspsx,
  the symbol not being one of the chunk's small globals, expands it into
  one `la`, which the scheduler can't split into the branches' delay slots
  as it did the `lui` of an array's address;
- the flash's colours go through two locals (`lo`, `hi`), and the call is
  the two-argument `SfxPlay(6, 127)` after the stores through a
  pointer to the flash.

## Group C large functions

- `StandShowStats` (the run's measures: chunk_09's `Motor::SimAccel` and
  `Motor::RunStats` fill a record of 0x3C bytes per track and units at the
  screen's 0x1FF8, its times in tenths, then eleven lines printed into the
  texts at 0x2180) matches. The times go through an inline function that
  reads the text's pointer inside each branch (`Time69(s, k, v)`, not the
  pointer passed in). Two of the lines pass `SpeedInUnits`'s and
  `Texts::Get`'s results straight as `sprintf`'s arguments, which put
  the results in the original's saved registers (written into locals, the
  last two came out swapped; the permuter found the first). The screen's
  0x14 is read as a word here and as a `short` by `MenuLectureClose`: a
  union (`m_14`, `m_14w`).

## Group C: more functions

- `MenuBdVitesseDraw` (the speed graph) is written and parked, 188 off: the
  frame line, the two rows of ticks and the curve with a draw mode after
  each segment are the original's packets in its order (the corners as one
  4-short array: two 2-short arrays get 8-byte-aligned slots). The original
  keeps the corners and the last point in temporaries after the two calls
  (a frame of 0x30); GCC keeps one of them in a saved register more (0x38),
  which shifts everything after. The chunk now includes `psyq.h`.

## Group C near-misses

- `MenuBdVitesseOpen` matches. The record's table at 0x194 is a pointer,
  indexed in the loop through a hand-scaled byte offset
  (`*(int *)((u8 *)d->m_194 + (i << 2))`): that gives the original's
  base + offset order and its temporaries; as `d->m_194[i]`, GCC added the
  offset first and the loop's values came out in other registers (10 off).

## Group C: more `$fp` functions

`BdVitesseUpdate` prints a run's results once (unless the view's name is
`gMenuBdVitesseName`): the racers' names copied into the record, the record
saved, the times computed (`Motor::GearTopSpeeds`), three columns per racer,
two more rows, then the speeds sampled and the graph's top value by the
track. Reading the view before the test brought it from 269 to 234 off.
Parked: the screen in `$s5` where GCC uses `$s4`, the counters in
`$s1`/`$s4`, and the original spills the row offset (`i * 12`) where GCC
spills a column pointer.

## Group 5, wave 3

- `MenuSrChampPreOpen` (the record set up for the current track, with a label)
  matches, from 4 off. The fold of the record's first store into `m_A9C + 8`
  is the first CSE pass's: it knows `q` equals `h + 8` and, the address costs
  being equal, picks the sum, so `h` stays live in a saved register. Reading
  `m_A9C` into a local `h`, computing `q = &h->m_08` from it and clearing
  `h` after the first call (`h = 0;`, a dead store that flow deletes later)
  makes CSE forget the equivalence: `q` is stored through, and `h` is a
  temporary, as in the original. Hiding `q` behind an empty `asm` worked for
  the registers but kept the branch's delay slot empty. A 15-minute permuter
  run found nothing (best 20 from 35).
- `MenuSrSinglePreOpen` (the same without the label) comes from 70 to 7 off with
  the same `h`; left, `o`'s copy takes `$v1` where the original has `$v0`,
  and the pad's field `$a1` (no declaration order or copy of `o` moved them).

## Group 5, wave 4

- `MenuSrSinglePreOpen` matches, from 7 off: the pad read before the screen
  (`Pad69 *p = o->m_A98;` above `Scr69 *sc = o->m_A80->m_60;`), found by
  `tools/sweep.py swap`. Both are loaded before the first call either
  way; the order of their declarations decides which pseudo comes first,
  and with it `o`'s copy in `$v0` and the pad's field in `$v1`.

## Group 5, wave 5

- `MenuBdVitesseDraw`: 188 to 154 off, three statements in `do { } while (0)`
  (greedy `tools/sweep.py` runs; the swap the first round found was undone
  by a later one). No `-fno-*` flag helps.

## Group 2t, wave 4

- `MenuBdVitesseDraw` with chunk_68's `MenuCurveDraw` fix (each loop's packet
  pointers declared in the loop, the curve's draw mode through a pointer
  of its own): 173 to 175 aligned, no help; its problem is the frame's
  extra saved register.
- `BdVitesseUpdate` (108 aligned; the screen `$s4` for the original's `$s5`,
  the counters in other saved registers): each of the three loops'
  counters a variable of its own declared in the loop's block (110 to
  135), and the text arrays' pointers `a`/`b` (the original spills only
  one) read through `s->m_1C` in place (111 to 151): no better.

## Group 2u, wave 4

- `MenuBdVitesseDraw` (154 off by position, frame now 0x30 as the
  original's). Its start shows the open problem "A loaded value used
  through a copy": the original loads the first corner's x (`lh $t5`),
  copies it to `$s2` and computes the width from `$t5`, the frame's
  packet then from `$s2`; here the width comes from `$s2` (`lx` is the
  CSE head: it lives past the block), and the height likewise from `ly`.
  `x0` is read again in every loop, so it can't simply be `lx`. The
  copies after the width (173 aligned, unchanged), `ly` first (175), or
  set just before the curve's loop (162 aligned, but the copies are gone
  and every corner sits in another register): none is the original's.

## Group 2x, wave 4

Counted aligned.

- `BdVitesseUpdate` from 108 to 52 aligned (234 to 210 by position). A
  greedy `tools/sweep.py` pass put the `k++` for 5 rows in `do { }
  while (0)` (78); then by hand: the second loop's `k++` at the end of
  its body rather than in the `for` (`for (i = 0; ...; i++)`, 66), and
  the table at 0x194 read as base plus offset, `*((u8 *)p + o2 + 0x20)`
  where it was `((u8 *)p)[o2 + 0x20]` (52): the original adds the offset
  to the freshly loaded base for each read (`lw $v0, 0x194`, `addu $v0,
  $v0, $s0`), where the index form folded the offset into `$s0` once. Left:
  the counters' registers, and `buf[k]`, which the original reduces to a
  pointer of its own (`$s7`) where ours computes `k * 4` at the loop's
  top (GCC's `-dL` dump: that giv "not worth while", its lifetime the
  whole body). A pointer to `buf` read as `bp[k]` is worse (81).
- `MenuBdVitesseDraw` from 173 to 123 aligned (by position 154 to 235: the
  build is one instruction shorter): greedy, `do { } while (0)` around the
  x ticks' `gPacketNext += 0x10` and `p[0]`, and the frame's `p[5]` stored
  before `p[4]`. The original leaves the first `bnez`'s delay slot empty
  (`nop`) where ours fills it with `&c[0]`'s `addiu`; the copies of the
  corners moved after the size checks, or set with them (`lx = x0 =
  c[0]`): 153 and 138.

## Group 2y, wave 4

- `BdVitesseUpdate` from 52 to 29 aligned (210 to 216 by position, one
  instruction long). Two changes:
  - buf read through a pointer set at the top of the loop's body (`int
    *bp = buf;`, then `bp[k]`). The loop dump showed why buf[k] wasn't a
    giv: its address is `(reg 274) + k * 4`, where reg 274 = frame + 16 is
    set in the body just before the use, a movable that's "not desirable"
    (life 1, savings 1). Once it lives across the body, loop moves it out
    and buf[k] reduces to a pointer of its own, the original's `$s7`
    (`addiu $a0, $sp, 0x10` in the preheader). The same pointer before the
    loop (a saved register) is 81 aligned.
  - k as the last loop's counter (`for (k = 1999; ...)`): the original
    has it in `$s4`, k's register. This gave i, k and s the original's
    `$s1`, `$s4` and `$s5`. The k++ for 5 rows then needs no `do { }
    while (0)`.
  Left: the row index load (`$t0` in the original, `lw` then `sll $s0,
  $t0, 1`) is tied to o2 here, so the sections after the loop have k * 4
  and o2 one register off. The preheader's order also differs (the
  original computes `s + 0x7C` first, and `blez` takes the second store
  to the stack). Splitting the load into a variable of its own, `o2 = x
  + x`, and the operands swapped are all 29 or 30.
- `MenuBdVitesseDraw` (123): what fills the first `bnez`'s delay slot. The
  call's `&c[0]` passed as `c`, through a matrix pointer local, `!= 0`:
  no change. The first call in `do { } while (0)` empties the slot, but
  the second call then loses its delay slot (125 aligned).

## Group 2z, wave 4

- `BdVitesseUpdate` from 29 to 4 aligned.
  - The row index as one function-scope variable (`row = *s->m_5C[k]->m_48;
    o2 = row * 2 + i * 12;`, the same `row` in the two sections after the
    loop): referenced in three blocks, it is global alloc's, so local
    alloc can no longer tie its load to the shift and o2 (`.lreg`: the
    load, the `sll` and o2 shared one quantity, `$s0`). Global alloc gives
    it `$t0`, as the original. 29 to 15; only in the loop 29, only after it
    21.
  - The sections after the loop index a and b through a `k * 4` of their
    own (`*(Text69 **)((u8 *)a + k4)`): `a[k]` is `(plus (mult k 4) a)`,
    printed index first; with two registers GCC keeps the written order,
    the original's `addu $v1, $t2, $s0`. 15 to 11. The same for
    `s->m_5C[k]` is 73.
  - The third column's array as a pointer set at the body's top (`Text69
    **c = (Text69 **)s->m_7C;`): loop moves it out after the first test,
    and the giv starts from `s + 0x7C` as the original. 11 to 4. Set before
    the loop it's 12.
  Left: b's spill store (`sw $t2, 0x2C($sp)`) is in the first test's delay
  slot in the original, before the test here (and the test's `addu $a3`
  takes the slot). `b = a + 8`, b set in the for's init, before either
  call, before `k = 0`, in the body (also or only): 4 to 8.

## Group 2aa, wave 4

- `BdVitesseUpdate` from 216 off by position (4 aligned) to 7 (all
  aligned, the right length). b's spill store was before the first
  test's load (`lw $v0, 0x174($t1)`) where the original has it in the
  test's delay slot. The dumps (`-fsched-verbose=5`) show why: the store
  to the stack may alias the load, so it can't pass it, and reload puts
  it right after b's set, which sched1 had placed before the load (both
  at the same priority, the load later in the block). The original's set
  came after the load: GCSE's PRE put it there. With b a block local of
  the loop's body (declared after the first `sprintf`) and of each
  section after the loop, PRE finds `s + 0x3C` partially redundant and
  computes it at the end of the test's block, after the load (`PRE: end
  of bb 4, insn 792, copying expression 30`), so the spill store follows
  the load and reorg puts it in the slot. Declared before the first
  `sprintf`, its expression is inserted before the format's `lui` and
  sched1 still lifts it above the load (9). Left: b's and `s->m_5C`'s
  spill slots are swapped (0x30 and 0x2C, the original's 0x2C and 0x30):
  both are now PRE's registers, numbered in its hash table's order
  (`s->m_5C`'s first); b as a function-scope variable set in the same
  places, other forms of b (`a + 8`, `(u8 *)s + 0x3C`, `&a[8]`, which
  CSE folds to the same sum) and the first loop's read through a local
  don't change it.

## Group 2aa, wave 4 (second PR)

- `BdVitesseUpdate` matches, from 7 off. The swapped spill slots come from
  PRE's register numbering: `-dG` shows its reaching registers numbered in
  the expression hash table's bucket order, and with 123 buckets `s + 0x5C`
  (hash 23) comes before b's `s + 0x3C` (hash 114: the same sum 32 lower,
  wrapped). The table's size follows the function's insn count when GCSE
  runs. Four dead stores at the end (`row = 0; row = 1; ...`, deleted by
  flow; identical ones are merged by CSE and don't count) make it 125
  buckets, and the order and every slot come out as the original's. A
  workaround, commented at the stores: the original was longer at that
  point in some way not found. Tried and not it: the locals initialised
  at their declarations, `a` as a block local too, a `default:` in the
  switch, the last call's result in a local, the maximum through a copy.

## Group 2ab, wave 4

- `BdVitesseUpdate`'s dead stores are gone. The table's size is
  `max_cuid / 2`, made odd (244 insns: 123 buckets; 248 to 255: 125 or
  127; 256: 129, also wrong), so the original had 4 to 11 more insns when
  GCSE ran. They come from source that later passes delete: items 6 and 7
  of the first copy go through i (`i = 6; ... c[i] ...; i++; ... i++;`,
  CSE folds the indexes to constants and leaves three dead sets of i), and
  k is stepped after the last section as after the others (one more): 4
  insns, 125 buckets, matched. The same through k (`k = 6; ...`, the
  `k = 0` moved to the second loop) is 262 off (k's live range changes).
  A stray `k++` or `i = 0` alone is under the 4 needed.

## Group 2ac, wave 4

- `MenuSrChampPreOpen`, `MenuSrSinglePreOpen`: the dead `h = 0;` stays. Without `h`
  (`Rec69 *q = &o->m_A9C->m_08;`), CSE still rewrites `q->m_00`'s address
  as the header's 8 and keeps the header in a saved register (14 and
  about 70 off).

## Group D26: `MenuBdVitesseDraw` (123 to 122 aligned, 235 to 157 by position)

The original leaves the `stricmp` test's delay slot empty and sets the
first `Cobjet::ScreenPosition`'s `&c[0]` (`addiu $a2, $sp, 0x10`) after
it; ours had the `addiu` in the slot, one instruction short (256 built).
A `DELAY_SLOT_BARRIER()` after the test's `return` keeps reorg from
taking it: 257 built, the rest of the function back in step. Group 2y's
`do { } while (0)` around the first call did the same but took the
second call's delay slot as well.

Left: the corners. The original loads `x0`, `y0`, `x1`, `y1` (`$t5`,
`$t3`, `$t4`, `$a3`), copies `x0` and `y0` (`$s2`, `$t9`), computes the
width and height from the loaded values and the frame packet from the
copies. Here CSE makes the copies `lx`/`ly` the heads, so the width uses
`$s2`. Tried, each with the barrier: `lx`/`ly` behind `OPAQUE` (121:
the copies and the width come out as the original's, but the frame then
uses `x0` and the width's test loses its delay slot), the copies set
after the width, between the width and its test, after both tests or
before the curve's loop, the two tests as one `||`, `lx = x0 = c[0]`
(122 to 157); each old `do { } while (0)` dropped (124 to 155); a greedy
`tools/sweep.py` pass: nothing better.

## Group D36: `MenuBdVitesseDraw` (122 aligned, unchanged)

The original keeps `x0`/`y0` in the registers they're loaded into
(`$t5`/`$t3`) for the whole function, and `lx`/`ly` (`$s2`/`$t9`) are
copies, made the frame's corners: `p[2] = XY69(lx, y1)`,
`p[3] = XY69(lx, ly)`, `p[4] = XY69(x1, ly)` in the original's registers.
With `x0` and `y0` pinned to `$t5`/`$t3` (CSE then keeps the loaded
values as the heads, chunk_68's `MenuCurveDraw`'s lesson) the width and
height come from the loaded values as the original's, and with the frame
written from `lx`/`ly` the frame reads the copies. But `lx`/`ly` take
`$t9`/`$t8` and `x1`/`y1` `$t6`/`$t0`, and the rest moves: 119 aligned
with `x0` pinned alone (153 by position), 137 to 148 with the frame from
the copies, 137 to 156 with `x1`, `y1`, `lx`, `ly` pinned as well, in
every combination.

## Group D43: `MenuBdVitesseDraw` (122 aligned, unchanged)

- `ADD_PRIM69` as a statement expression (`ADD_PRIM69_E`, chunk_58's
  `Mr3Pic::Draw` lever): the frame's link that way 168, any of the
  ticks' and curve's links 122 (all 31 subsets), with the `do`s dropped
  as well 168 to 186. The `do { } while (0)`s dropped one at a time
  without it: 124 to 160, all of them 176.
- The frame's stores in the original's order (`p[0]`, `p[1]`, `p[2]`,
  `p[5]`, `p[3]`, `p[4]`; the original also loads `0x55555555` first):
  127 to 131, with the `do` around `p[5]` kept or not, from `lx`/`ly` or
  `x0`/`y0`.
- The original's ticks loop counts in a copy of `y1` (`addu $t0, $a3,
  $zero` in each switch arm) and every loop's variable is `$t0`; one
  variable (`x`) for the ticks' loop as well: 154.

## Group D54: `MenuBdVitesseDraw` (122 to 62 aligned, 256 built)

- The width and height computed before the corners' copies, in the
  first block: `w = x1 - x0; h = y0 - y1; lx = x0; ly = y0;`, then the
  two tests. CSE keeps the loaded `x0`/`y0` as the heads (the copy made
  after the subtractions), the first block is the original's
  instruction for instruction (reorg puts `h`'s `subu` in the first
  test's slot), and `x0`, `y0`, `x1` take `$t5`, `$t3`, `$t4`. On its
  own 128 aligned (the old count): the rest moved a register.
- The rows' ticks counted in `x`, the curve's variable (`for (x = y1; x
  < y0; x += h / n)`): the copy of `y1` appears in each switch arm as
  the original's (`addu $t0, $a3, $zero` in the slots).
- Then the `do { } while (0)`s around the first loop's `p[0]` and
  `gPacketNext += 0x10` dropped: the loop's variable takes the
  original's `$t0` (every loop's), the tick's 0x03000000 `$s3`, the
  packet table `$s4`: 66 aligned. A greedy `tools/sweep.py` pass from
  there: nothing. Then group D26's `DELAY_SLOT_BARRIER()` (now changes
  nothing) and the `do` around the ticks' `p[3]` dropped: 62.
- Left: the original loads the frame's 0x55555555 first (`$a1`, live
  over the whole packet), so the packet takes `$a2` and `y1` `$a3`;
  here the constant is loaded at its store (the `do` around `p[5]`), the
  packet is `$a1` and `y1` `$a2`. The original also sets the switch's
  `1` (`addiu $a0, $zero, 1`) among the frame's stores, leaving the
  `lw`'s delay slot before the `beq` empty (the one instruction we are
  short). Tried: all 720 orders of the frame's six stores, plain, from
  `x0`/`y0` or `lx`/`ly`: 69 at best (the `do` is better); the constant
  in a local `m` set before the packet's load (with or without a `do`,
  `p[5] = m` in one or not) or before the tests: the constant comes
  first and `y1` takes `$a3`, but `m` adds a register and the packet
  takes `$t0` (149-151, 258 built). `n = 1` at the declaration or the
  switch as an `if` chain: 154, 158.
- Not kept: the step `h / n` into `d` at the top of the body (loop.c
  then hoists the division: 140-147); the ticks' loop without a step
  in its `for` (279 built).

## Group D54b: `MenuBdVitesseDraw` (62 to 60 aligned)

The frame's six stores in all 720 orders with the `do { } while (0)`
around `p[5]` kept: field order (`p[4]` before the `do`) is 60, the
best; group 2x's `p[5]` before `p[4]` is now 62. Also tried on the new
base, nothing better: the frame from `lx`/`ly` (62), the switch's arms
reordered (64) or with a `default` (62), `p[0]` in a `do` (154).


## Group D66: `MenuBdVitesseDraw` (60 to 41 aligned, 257 built)

- The two rows' ticks write their packet through a block-local of each
  loop body (`u32 *q = (u32 *)gPacketNext;`) instead of the shared `p`:
  the original's `$a0` in both loops, and with `p` no longer live over
  them `y1` takes the original's `$a3` (60 to 48).
- The switch's `1`: the original sets it among the frame's stores
  (`addiu $a0, $zero, 1` after `p[2]`'s), not at the compare. A
  variable set to 1 in the frame's block (`one = 1;` before `p[3]`) is
  CSE's register for the case-1 compare, so the compare has no `addiu`
  of its own and the `lw`'s delay slot before the `beq` stays empty:
  257 built, the original's length (48 to 41). It needs `KEEP_LIVE(one)`
  after the link (or a second `one = 1;` there, the same 41): set only
  before the link's asm, CSE never substitutes it (256 built). Placing
  the set anywhere from `p[0]` to `p[5]` gives the same code; it lands
  before `p[0]` in `$a2`, where the original has `$a0`.
- `x = 1;` (the loop variable, set again by the loop) in the same place
  does the same without `KEEP_LIVE`, but in `x`'s `$t0`: 47.
- Not kept: the frame's packet in a variable of its own (`q`, the curve
  keeps `p`): `y1` loses `$a3` (105, or 96 to 112 with the forms
  below); the 0x55555555 in a local `m` set before the packet's load,
  plain, in a `do`, set twice, behind `OPAQUE`, or pinned to `$a1`
  (`register u32 m asm("$5")`): the constant comes first, as the
  original, but the packet takes `$t0` and the corners shift a register
  (95 to 162); the `1` pinned to `$a0` (CSE doesn't substitute a hard
  register: 256 built, 102 to 112).
- Left: the frame's 0x55555555 first in `$a1` with the packet in `$a2`
  and the `1` in `$a0`; the curve loop's `k` (`$s1` here, `$t7` in the
  original), the table base and the hoisted 0x01000000 (`$t6` here,
  `$s1`), and the draw mode's stores around `p += 4`.

## Group D68: `MenuBdVitesseDraw` (41 aligned, unchanged)

Read from `tools/localalloc_trace.py` and `tools/regprio.py`. The frame
block's locals can all be given the original's registers:

- `u32 m = 0x55555555;` set before the packet's load and stored as
  `p[5] = m;` (D66's form) puts the constant first, as the original.
- `one = 1;` inside the `do` around `p[5]`, after the store (`do { p[5]
  = m; one = 1; } while (0);`): set this late in sched1, its widened life
  no longer touches the `sll` of `y0` (`$a0`), so it takes `$a0`.
- The frame's link as a plain block (a copy of `ADD_PRIM69` without the
  `do`): the macro's `do` weighs the asm's temporaries double (2
  references over half an insn), so they were picked before `one` and
  took `$a0`. Plain, they take the original's `$a2`/`$a1`.

With all three the frame's constants, the `1` and the link's temporaries
are the original's, but the count is 91 aligned: `p` (one global pseudo
for the frame and the curve, the second pick of global alloc) can no
longer take `$a1` and gets `$t0`, so `x` and the corners each move a
register. The original's frame packet is `$a2`, a register that the
curve's `d` (a local) holds inside `p`'s life there, and the original's
curve packet is `$a1`: the frame's and the curve's packets look like
two variables. A frame-only packet variable is a block-local, though,
and local alloc gives it `$v1` (105). Each step alone: 95 (`m`), 95 (`m`
and `one` in the `do`), 92-96 (the plain link).

## Group D73: `MenuBdVitesseDraw` (41 to 24 aligned)

Still parked, 256 built for 257, 44 off by position (61).

The original's curve loop doesn't use the shared `p` either: its line
packet is `$a1` and its draw mode's `$v1` (`addu $v1, $s4, $zero`, the
reloaded `gPacketNext`), both block-local registers. So every packet is
a block-local now (`pf` for the frame, `q` for each tick, `q1` and `q2`
in the curve) and nothing is one global `p`:
- with the frame in D68's form (`m`, `one` in the `do`, plain link) the
  curve's line block is the original's, `k`, the table base and the
  0x01000000 too (`$t7`/`$t6`/`$s1`), but the frame's packet is a local
  in `$v1` (50); with D66's frame, 46;
- the draw mode's two words written out, the first before the step and
  the second through the stepped pointer (`q2[4] = 0x01000000; q2 += 4;
  q2[1] = 0xE1000220;`, the original's `sw $s1, 0x10($v1); addiu $v1,
  $v1, 0x10; sw $t1, 0x4($v1)`): through `SetDM69(q2 + 4, ...)` it was a
  sum of its own (`addiu $a1, $v0, 0x10`). Plain 41, the step in a `do`
  28, the first store in a `do` 34;
- then the frame's link as a plain block (D68's third change, without
  the other two): 24.

Tried, for the frame packet's `$a2` (a global pseudo in the original,
it seems: a local takes the first free register, `$a1` or `$v1`):
`KEEP_LIVE(pf)` after the link (46 on the 50 form), after the switch
(256 built, 48), in a case of the switch (case 0: `pf` takes `$a3`, `y1`
`$t0`, 49; case 1 51; case 2 48; all three 63); with `m` or `one`
moved, 31-42. For the draw mode's last step on a copy (`addu $v0, $v1,
$zero; addiu $v0, $v0, 8`): `u32 *r = q2; OPAQUE(r); r += 2;` gives the
copy (in `$a2`) but reorg then fills the `stricmp` test's delay slot,
and the registers move (66); `OPAQUE(q2)` before the step, or `r = q2`
after it: no copy (24); `KEEP_LIVE(q2)` after the store: 78.

Left: the frame's packet register and constants, the last step's copy,
and the first row's packet copy (`addu $v1, $s4, $zero`) placed before
the divide, where the original has it after the `mflo`.

## Group D75: `MenuBdVitesseDraw` (24 aligned, unchanged)

Where the copies come from. Every `addu $vX, $s4, $zero` before a
packet step (`gPacketNext += 0x18` after the frame's link, and so on) is
made after reload: the link's asm takes `gPacketNext` as a `(mem)`
input, reload loads it into its spill register (`$s4`, "Spilling reg
20" in the `.greg` dump), and reload_cse then replaces the step's own
load of `gPacketNext` with a copy of `$s4` (insn 235, `(set $v0 $s4)`
with a `REG_EQUIV` of the mem). So the original's last step (`addu $v0,
$v1, $zero; addiu $v0, $v0, 8`) is a load of `gPacketNext` that
survived both CSE passes, which reload_cse turned into a copy of `$v1`
(the end just stored, the link's input). Ours never has that load: CSE
folds it into `q2 + 8`.

- `gPacketNext += 8;` in place of `q2 += 2; gPacketNext = (u8 *)q2;`:
  24, plain, after `lx = x`, or in a `do` (26).
- With `KEEP_LIVE` (of `ot`, `x`, `q2` or `y`) between the link and the
  step, the load survives cse1 (`-ds` dump) but cse2 still replaces it
  with `q2` (`-dt`: `(set 223 216)`) and combine folds the add: 24
  (`KEEP_LIVE(k)` or `(x0)` 44-46).
- `u32 *r = q2; OPAQUE(r); r += 2;` (D73's), or `u8 *r = gPacketNext;
  OPAQUE(r); gPacketNext = r + 8;`: the copy, but `r` takes `$a2` and
  `y` moves to `$a3`, so `$a2` is no longer live at the return label and
  reorg fills the `stricmp` test's slot (66): the slot is a symptom of
  `y`'s register, not of the asm.
- The copy pinned (`register u32 *r asm("$2") = q2; r += 2;`): `q2`
  itself moves to `$v0` (43). `q2` pinned to `$v1` instead: 257 built,
  the original's length, but its step `q2 += 4` then goes through a
  copy in `$v0` (32).

## Group D76: `MenuBdVitesseDraw` (24 aligned, unchanged)

The curve's last step (`addu $v0, $v1, $zero; addiu $v0, $v0, 8`, group
D75's reload_cse copy) needs the step's load of `gPacketNext` to reach
reload as a plain `(mem gPacketNext)`.

- **cse2 is the pass that folds it.** With `-fno-rerun-cse-after-loop`
  (a diagnostic, not a fix) the step comes out as the original's, copy
  and all (98 off for the whole function, the rest moving). The
  `ADD_PRIM69` `do { } while (0)` ends cse1's block at its
  `NOTE_INSN_LOOP_END`, so cse1 never folds the load; cse2 runs with
  `after_loop` set, ignores the loop notes, and replaces it with `q2`
  (`(set 223 216)` in the `-dt` dump). A volatile asm between the link
  and the step doesn't stop cse2 in this compiler: `KEEP_LIVE(x)`, a
  bare `__asm__ volatile("")` and `__asm__ volatile("" : : )` all leave
  the fold (24, or 37 with two `KEEP_LIVE`s; also checked on a small
  test function).
- **A `const` asm alias** (`extern u8 *const gPacketNextC
  asm("gPacketNext");`, `gPacketNext = gPacketNextC + 8;`): the loop pass
  hoists the unchanging load out of the loop (35; with a `KEEP_LIVE` 33;
  set in a `do`, 61).
- **A non-`const` asm alias**: the load survives CSE (another symbol),
  but reload_cse doesn't see it as the stored `gPacketNext` either, so
  it stays an `lw` (258 built, 25; with a `KEEP_LIVE` or a barrier before
  it, 22).
- **A volatile read** (`*(u8 *volatile *)&gPacketNext + 8`): an `lw`
  too (reload_cse leaves volatile memory alone), 258 built, 25; through
  `q2` (`q2 = *(u8 *volatile *)&gPacketNext; q2 += 2;`) 48.
- **A memory clobber** (`__asm__ volatile("" : : : "memory")`, no
  instruction) before the step: the load survives cse2 too, but the
  clobber also empties reload_cse's table, so again an `lw` (22).
- `u8 **pn = &gPacketNext;` at the top and the step through it: 48-52
  (GCSE propagates the constant, and the rest moves).

So the original's load survived cse2 with nothing in between that also
flushes reload_cse: not a volatile asm, not a memory clobber, not
another symbol. Left as D75 left it.

## Group D82: `MenuBdVitesseDraw` (24 aligned to matching)

Three changes, each found with the others in place:

- **The curve's last step (24 to 19, 257 built).** `OPAQUE(q2);` after
  the second link, then `lx = x; gPacketNext += 8; ly = y;`. The asm
  sets `q2` anew, so cse2 no longer has `(mem gPacketNext)` in `q2`'s
  class and the step's load survives it (the `-dt` dump keeps insn
  `(set 223 (mem gPacketNext))`). Nothing reads `q2` after the asm, so
  flow deletes it (it isn't volatile) before reload, and reload_cse
  makes the load the copy of `$v1` it was in the original (group D75).
  `lx = x` before the step: sched1 then puts the load after it and the
  load's pseudo, shorter-lived, takes `$v0` (the step first: `addiu
  $v1, $v1, 8`, the copy a no-op deleted, 24). Without the `OPAQUE`
  cse2 folds the load again (5 aligned with the other two changes). A
  volatile `"+r"` asm in its place keeps the load but also sets `$v1`
  for reload_cse, so it stays an `lw` (258 built, 22).
- **The frame's 0x55555555 (19 to 1).** `pf[5] = 0x55555555;` stored
  right after `pf[0]` (or `pf[1]`), not last in a `do`: the constant is
  built first, in `$a1`, and the packet takes `$a2`, the original's.
  After `pf[2]` or `one = 1` 26 aligned (256 built); after `pf[3]` 11;
  through a local `m` set before the packet's load and stored last 11,
  stored after `pf[0]` the same 1.
- **The first row's step after the divide (1 to 0).** That row's link
  as the plain block (`ADD_PRIM69_BLOCK`). With the macro's `do`, the
  `NOTE_INSN_LOOP_END` before the for's increment makes the divide (the
  first insn after it) a barrier in sched2 (`reg_pending_sets_all`):
  the copy of `$s4` depended on it and went out with `x`'s add, ahead
  of the store, instead of between the `mflo` and `addu $t0`. A
  `while` with `x += h / n;` before the step does the same.

`KEEP_LIVE(one)` is still needed (without it 25 aligned).

