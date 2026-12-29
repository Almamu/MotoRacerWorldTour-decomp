# The game's chunk_70: a demo menu page (#71)

A menu page that plays a recorded demo: its object (`Obj70`), the
buttons' states, the demo's playback each frame, a save's data copied in
and restored, a gauge drawn with hand-linked primitives, the table of
settings' names and values, and the page's digits. One file,
`src/langimg/chunk_70.cpp`, 0x8009D0E4-0x8009F180. It's a sibling of
chunk_71 (the same callees and menu fields).

39 functions: 37 match, 2 are parked, none is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, four small
globals (`gMenuBindings`, `gOptionBindings`, `gCardStartupDone`, `gMenuDataRefs`).

## Notes

- **Callees' return types.** Three functions loaded a pointer into `$v1`
  where ours used `$v0`, before any call. They matched once the callees
  were declared as returning what their asm returns: `CardInit`
  (1), `CardRequestCheck` (0 or 1), `CardTask::StartupUpdate` (0), and
  `Scene::SetPage` (its second argument). The first was found by the
  permuter. chunk_71's parked `MenuSaveOpen` matches with the same
  declaration.
- **A copy's result returned.** `CardTask::Init` returns `memcpy`'s
  result.
- **A string kept across a call.** `MenuStartDraw` takes the string's
  address into a local before the call whose result is the next call's
  first argument.
- **Bitfields.** A button's word holds a 4-bit state at bit 16 and a 2-bit
  mode at bit 20; `MenuStartHandle` sets both, and only bitfields keep the
  two masks apart. Other functions use the word whole (an anonymous
  union).
- **The demo's playback.** `CardTask::StartupUpdate` switches on the state with an
  empty `case 0` (the original's `< 2` test), then on the input with a
  jump table, and returns 0 once at the end.
- **The save restored.** `MenuLoadClose` matched with the page's object
  read before the flag's `and` (the constant then fills both branches'
  delay slots).

## The functions

| Function | State | Notes |
|---|---|---|
| `MenuStartHandle` | matches | a button's state and mode (bitfields) |
| `MenuStartDraw` | matches | two calls made when a flag is set (a string and 0x100, 0x100) |
| `MenuStartStart` to `OptionBindingsFree` | match | a callback set, a sound chosen, two modes set, two tables made and freed |
| `MenuDataStaticInit` | matches | the settings' 15 names and values (the table through a pointer local to the `if`) |
| `CardTask::StartupText` to `CardTask::StartupEnd` | match | a label, the demo started and stopped |
| `CardTask::StartupUpdate` | matches | the demo's playback |
| `CardTask::LoadUpdate` | match | the card load task: its state, then the card's result |
| `MenuLoadOpen` to `MenuLectureHandle` | match | a save's data in and out, the page's frame |
| `CardTask::Init` to `CardTask::DrawGauge` | match | the buffer, buttons' states and flags, the gauge's call |
| `CardTask::DrawGaugeAt` | matches | the gauge: a frame, a tick and the fill, with hand-linked packets |
| `MenuMotosDraw` | matches | empty |
| `MotosUpdate` | matches | the selected entry's four digits |
| `MenuMotosHandle` | matches | the digits' caller |
| `MenuMotosOpen` | matches | the page's setup: rectangles and two rows of cells |
| `MenuMotosClose` | matches | a flag set when a choice is 0 |
| `CardTask::SaveUpdate` | matches | the memory card task (group C large functions) |

## GPU packets

`CardTask::DrawGaugeAt` went from 188 to 160 off: its first packet's colour word
(`p[6]`) written before its code word (`p[1]`) in the C, which gives the
original's store order, and its draw modes set through an inline helper. Its draw mode blocks
are the "GPU packets" pattern in the techniques, but with another
primitive built right after each one GCC keeps the stepped pointer in its
own register; that part isn't solved.

## Group C large functions

- `CardTask::SaveUpdate` (the memory card task: its state at 0 stepped by the
  card's last result at 8, with debug `printf`s through `printf`)
  matches. Two things mattered beyond the two switches' shape:
  - the callees declared as their definitions are: `printf` and chunk_73's
    `CardRequestSave`, `CardErase` and `CardRequestFormat` return `int`.
    Declared `void`, GCC took `$v0` for the values loaded right after
    their calls where the original takes `$v1` (16 off, then 2, then 0);
  - one case label before each of four debug tests that fall through into
    each other (`case 7: if (r == 7) ...; case 8: if (r == 8) ...`). With
    the four cases on one label the code was the same, but the jump table
    in `.rodata` sent cases 4, 8 and 11 to the first test, which only the
    full build showed (`tools/try_func.py` compares the text).

## Group C, more functions

- `CardTask::LoadUpdate` (the card load task, `CardTask::SaveUpdate`'s twin) matches.
  The first switch has an empty `case 0` (its table starts at 0); the
  result's `< 2` is unsigned and written as the reset's test (`if
  ((u32)o->m_08 >= 2 && o->m_08 != 0x12) o->m_00 = 0; else ...`), so the
  work falls after it; and `CardRequestLoad` returns `int`, which moved the
  retry counter's increment from `$v0` to `$v1`.

## Group C, prototypes

`MotosUpdate` was 112 off because `Widget::Selected` (chunk_19) was
declared with two arguments; it takes one. Declared as defined, it was 7
off, and the digits' table address matched once its base is assigned
first and the index added after (`e = p->m_14; e += ...;`).

## Group 5, wave 4

- Tried and failed: wave 3 went back to `MenuDataStaticInit` (19 off: each
  `memset`'s size in the call's delay slot) and got it no closer. It is left
  for a fresh idea.
- `MenuMotosOpen` from 73 off to 11 (registers only), by a greedy run of
  `tools/sweep.py` (the best swap, `do { } while (0)` wrap or split, applied
  and swept again): the image's read in a `do { } while (0)` (73 to 17:
  the page takes `$s0` and the cell index `$s1`, as the original's) and the
  second y's read in another (17 to 11: `d` and its field in `$a2` and
  `$a3`). The loop over the cells is left: its pointers and the row index
  take `$a2`, `$a1` and `$a0` where the original has `$v1`, `$a0` and `$a1`.
  An index local, the sum the other way, a pointer to the row, the two
  stores swapped or read into locals first and a `do { } while (0)` around
  either store all gave 11 or more; a permuter run from 11 found nothing.

## Group 5, wave 5

- `MenuDataStaticInit` (19 off): only the second `memset` differs. Its size
  (`addiu $a2, $zero, 8`) is scheduled first in the block, so the call's
  delay slot takes the table address's `%lo` from the next block instead.
  Each entry in its own block with its own `e`, the size as 8 or
  `sizeof(Entry70)`, the copy through a pointer: all 19; an inline
  function or `do { } while (0)` per entry: 230 and more.
- `MenuMotosOpen` (11 off): a 25-minute permuter run found nothing. No
  `-fno-*` flag helps the chunk's parked functions.

## Wave 4h

- `MenuMotosOpen` (11 off): tools/sweep.py (do-while, swap, split) and a
  permuter run (4700 iterations) found nothing better. The loop is one
  block for local alloc: the second lookup's halfword (26667) is
  allocated fourth and takes `$a0` where the original has `$v1`, and the
  index chain (`r * 8 + i`, its x4 and the address) follows into `$a1`.

## Group 5, wave 6

- `MenuDataStaticInit` (19 off): a 15,000-iteration permuter run (-j4) found
  nothing better.

## Group 5, wave 8

- `CardTask::DrawGaugeAt` from 145 off aligned to 121 (160 to 155 by position), a
  greedy `tools/sweep.py` pass: two `ot = gOt + 1;` split (`ot =
  gOt; ot += 1;`), the third in `do { } while (0)`, and a draw
  mode's word in one.

## Group 5n

- `MenuDataStaticInit` (3 off aligned): what the dumps show (`-dr -ds -dS`).
  Each entry's address is expanded as its own `high`/`lo_sum` of
  `gMenuData+8*i`; CSE finds the first entry's register for
  `gMenuData` (reg 87, set by the struct copy's expansion) and makes
  every later address `87 + 8*i`. That leaves 87's `lo_sum` in the first
  entry's block, and sched1 puts it last before the second `memset`, so
  the delay slot filler takes it in place of the size. The original has
  the same two `lo_sum`s (`$t2` for entry 0's copy, `$s0` after the
  call), so its later base is computed after the second call. Not fixed
  by: entry 0 written through `*gMenuData`, the entries through a
  pointer (`p[i]`, `p = &gMenuData[i]; *p = e;`: 67 to 74 aligned), a
  `do { } while (0)` around entry 0, entry 1 or entries 1 to 14 (10 to 88).
- `MenuMotosOpen` (10 off aligned): the copy loop's index in a local, the
  two pointers through one variable, `(p->m_8C + r * 8)[i]`: 10 to 13.

## Group 5p, wave 4

- `CardTask::DrawGaugeAt` from 121 off aligned to 117 (155 to 151 by position):
  the last link's depth written with a variable, `int z = 1; int n =
  gOtBuffer->len; if (z >= n) z = n - 1;`. The original compares with
  the 1 in a register (`addiu $a0, $zero, 1; slt $v0, $a0, $v1`, the
  shift in the branch's delay slot); `OT_Z(1)` folds it to `slti`. `z`
  and `n` still come out swapped (`$v1`/`$a0`) whatever the declaration
  order.
- Tried and not kept (better shape, worse aligned: 137): each draw mode
  written as `p = gPacketNext; p[7] = 0x01000000; p += 7; p[1] =
  0xE1000220;` with `ot = gOt + 1;` read before `gPacketNext =
  p;` and the link through `gPacketNext` (through `p` the first store is
  dead and goes), then the next packet built from the stepped pointer as
  chunk_68's `MenuCurveDraw` does (`r = p; p += 2; gPacketNext = p;` and
  the tag through `u_long *t = r + 2`). That gives the original's
  instructions for every draw mode and the packet after it (8 opcode runs
  out of place where the kept version has 14) but every saved constant one
  register lower (`0xE1000220` in `$a3`, the original's `$t0`: there the
  links' `asm` outputs take `$a3`/`$a2`). The tail also differs: the
  original copies `p` into `$v0` at the end of both arms of the fill's
  `if` and adds 8 after the join (GCSE's copy for `gPacketNext += 8`), then
  reads `gPacketNext` again for the last packet; ours reloads at the join
  and reuses the value for the packet.

## Group 2t, wave 4

- `MenuMotosOpen` matches, from 10 off aligned. The loop over the cells
  reads each row's cell into one pointer, set again for the second row
  (`Cell70 *a = p->m_34[i]; *a->m_38 = ...; a = p->m_54[i]; *a->m_38 =
  ...;`): the original's `$v1` for both cells and `$a0` for the index,
  where `*p->m_34[i]->m_38` and `*p->m_54[i]->m_38` gave the cells
  `$a2`/`$a1`. The two `do { } while (0)` from wave 4 stay: without the
  image's, 27 aligned; with the second y's read as a plain statement, in
  any of the six orders of its arm, 1 to 7 off.
- `MenuDataStaticInit` (3 off aligned), looked at again with `-dr -ds -dS`.
  The if-body is one block for the scheduler (the calls don't end it,
  but each call depends on every insn before it back to the previous
  call), so the order relative to the calls is fixed by the RTL. The
  original's `$s0` holds entry 0's `%hi` across the second `memset` and
  gets the `%lo` after it: its shared base (`lo_sum`) was emitted after
  that call, in entry 1. Here the struct copy's expansion for entry 0
  makes the base register (`87 = lo_sum(88, gMenuData)`, then copied for
  the block move), CSE folds entry 1's `gMenuData+8` into `87 + 8`
  (a related value), and 87's set stays before the call, where the delay
  slot filler takes it over the size. Not fixed: `memset`'s size
  `unsigned`, entries 1 to 14 through a pointer set after entry 0 (`p =
  gMenuData; p[1] = e;`, 3), entry 0 copied field by field (10 aligned),
  gcc 2.95 (103).

## Group 2u, wave 4

- `MenuDataStaticInit` (3 aligned). The original's two `lo_sum`s (entry 0's
  in `$t2`, the later entries' in `$s0` after the second call) look like
  entry 0 in a CSE block of its own (the `%hi` shared by GCSE, the
  `lo_sum` not). Nothing that adds a block around entry 0 is near:
  `for (;;) { ...; break; }` or `while (1)` (21 aligned), `switch (0) {
  case 0: ... }` (3, folded away), a loop over one index (29), an early
  return after it (58). Entry 0's copy as `__builtin_memcpy`, `*(Entry70
  *)gMenuData = e`, through a pointer local (all 3); the index as a
  counter `gMenuData[n++]` (148). `-fno-gcse`, `-fno-rerun-cse-after-loop`
  and `-fno-cse-follow-jumps` change nothing; `-fno-schedule-insns` is
  117 aligned.

## Group 2x, wave 4

- `CardTask::DrawGaugeAt` from 117 to 103 aligned (147 by position): a greedy
  `tools/sweep.py` pass, the last `gPacketNext += 8`, the fill's `p[2]` and
  the second draw mode in `do { } while (0)`, and the first fill's draw
  mode set after `ot = gOt + 1`.

## Group 2y, wave 4

- `MenuDataStaticInit` matches. The table is written through a pointer taken
  at the top of the `if` (`Entry70 *d = gMenuData;`, then `d[i] = e`).
  The same pointer at function scope is 67 aligned, the global indexed
  directly 3. With the pointer born inside the block, its `%lo` add for
  entry 0 (`$t2`) and the later entries' (`$s0`) come out as in the
  original, and the second `memset` keeps its size in the delay slot.

## Group 2ac, wave 4

- `MenuMotosOpen`: both `do { } while (0)` stay (without them, about 75
  off).

## Group D33

`CardTask::DrawGaugeAt` (103 aligned, unchanged), checked for chunk_65's
`RenderVertex::DrawQuad` pattern (an asm's temporaries one register off because the
original has a value in the register skipped). The first and third links'
temporaries are `$a0`/`$v1` for the original's `$a1`/`$a0`, but what
skips `$v1` in the original is the packet pointer's copy (`addu $v1, $t5,
$zero`) set just after the asm and then stepped in place (`addiu $v1,
$v1, 0x1C`): the draw-mode block's own register, the GPU-packets case
matching_techniques.md leaves unsolved, not a value to hold. Written as
that section's pattern throughout (`p = gPacketNext; DrawMode70(p + 7);
p += 7; ot = gOt + 1; gPacketNext = p; ADD_PRIM(ot, gPacketNext);`, the
next primitive through `r = p; p += 2; gPacketNext = p; r[2] = tag;`):
127 aligned, the stepped pointer still a register of its own (`$a1` from
`$a3`) and the link reading the reloaded global from it.

## Group D35b

`CardTask::DrawGaugeAt` from 78 to 23 aligned (90 to 28 off):

- **The first draw mode's link.** Its temporaries were `$a2`/`$a0` where the
  original has `$a3`/`$a2`. The original has the line's mode word
  (`0x42008000`, `$a0`) set right after the link and `r`'s copy (`$a1`).
  As a plain local `m`, set after `r = d;` and stored as `d[1] = m;`, its
  life starts next to the asm. With that link written as `ADD_PRIM_E` (no
  do-while: the loop weighting changed the priorities), the temporaries
  skip `$a0`/`$a1`, and the five long-lived constants (`0xE1000220`,
  `0x01000000`, the reloaded packet, two `XY`s) take the original's
  `$t0`..`$t5`. Each piece is needed: without `m`, 73 aligned; without
  `ADD_PRIM_E`, 32. When `m` was set before `r`'s copy, its `lui` came
  first as in the original, but `r` moved out of the temporaries' widened
  range and they took `$a1` (77 aligned).
- **Both `r` unpinned, each behind `OPAQUE(r)`.** The second block's `r`
  pinned to `$a1` was born right after its link and kept that link's
  `lwl` temporary off `$a1`. Unpinned without `OPAQUE`, CSE folds it into
  `d` (37). The first block's `r` unpinned changes the entry (the display
  in `$v0` for `$t0`), but the aligned count stays the same and there are
  fewer instructions off.
- **The tail.** The last link as `ADD_PRIM_E` and `gPacketNext += 8;`
  without its do-while put the epilogue's restores before the step, as
  in the original. Dropping the do-while alone moved the tail's registers
  (39).

Left (all scheduling or the entry): the display's register and the
parameter copies' order at the entry, the first packet pointer and x's
low half in each other's registers, `0xE1000220`'s `lui`/`ori` after
`d`'s copy instead of before, and `m`'s `ori` before `r`'s copy instead
of after. Declaring `u_long c = 0xE1000220;` before `d`'s load fixes the
entry's order and `0xE1000220`'s, but the first prim's link temporaries
then take `$a0`/`$v1` (26 aligned, not kept).

## Group D35c

`CardTask::DrawGaugeAt` matches (23 aligned to 0). What was left, piece by piece:

- **The entry.** The original's sched1 put the method's load above the
  `this` adjustment into `$a0`, so the display (live over both) skips
  `$v0` and takes `$t0`. Ours had the adjustment above: the load, setting
  a pseudo set once, was raised to the top priority (`birthing_insn_p`),
  and the adjustment was not, because `q` pinned to `$a0` makes `$a0` a
  register set more than once (a pin counts as sets of the hard register).
  Unpinning `q` fixed the entry but lost the arms' registers. Kept: the
  method pinned to `$v0` (`register void (*f)(void *, int) asm("$2")`),
  which `j`'s pin also sets: neither insn is raised, and the load
  (priority 3) goes above the adjustment (4). Pinning anything to `$a1`
  breaks it again (the call's `0` into `$a1` must stay raised): `r`
  pinned to `$a1` gave 6 aligned with the entry off.
- **The first packet and x's low half.** `p` was one global pseudo for the
  first packet and the tail, given `$a1` after local alloc gave x's low
  half `$a0`. The first packet through a block-local pointer takes `$a0`
  in local alloc (14 aligned to 2).
- **`0xE1000220`'s `lui`/`ori` above `d`'s copy.** `ADD_PRIM`'s do-while
  leaves a `NOTE_INSN_LOOP_END`, and sched.c makes the insn after a loop
  note a barrier (every later insn depends on it): that was `d`'s load,
  so the constant had to follow it. With `ADD_PRIM_E` or an empty asm in
  between, the order is right but the link's temporaries take `$v1`: the
  hard `$v1` set right after the asm is what kept them off it.
  `CLOBBER_REG("$3")` after the link does both: the barrier moves to the
  asm, and its clobber of `$v1` keeps the temporaries off `$v1`.
- **`m`'s `ori` after `r`'s copy (`lui`, copy, `ori`).** With the split
  constant's halves adjacent in luid, no source order gives that in
  sched2's luid ties, and sched1 always raised `r`'s copy. `m` written as
  `m = 0x42000000; OPAQUE(m); ... m |= 0x8000;` gives the `ori` a luid of
  its own (the `lui` becomes reload's load of the asm's constant input),
  and `OPAQUE(r)` twice makes `r` set twice, so it is not raised.
  With `r = d; OPAQUE(r); OPAQUE(r);` right after the `OPAQUE(m)` and the
  `ori` just before `d = r + 2`, the order is right. Two more `OPAQUE(m)`
  give `m` more references than `r` in local alloc, so `m` takes `$a0`
  (with one, `r` took `$a0` and `m` `$a1`). `m`'s life starts next to the
  link and `r`'s two insns later, which keeps the link's temporaries on
  the original's `$a3`/`$a2` (with `r` set first by an empty volatile
  asm, `r` became a global pseudo, two deaths, and they moved to `$a2`/`$a1`).
