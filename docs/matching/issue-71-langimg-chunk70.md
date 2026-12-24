# The game's chunk_70: a demo menu page (#71)

A menu page that plays a recorded demo: its object (`Obj70`), the
buttons' states, the demo's playback each frame, a save's data copied in
and restored, a gauge drawn with hand-linked primitives, the table of
settings' names and values, and the page's digits. One file,
`src/langimg/chunk_70.cpp`, 0x8009D0E4-0x8009F180. It's a sibling of
chunk_71 (the same callees and menu fields).

39 functions: 36 match, 3 are parked, none is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, four small
globals (`D_800C935C`, `D_800C9360`, `D_800C9C04`, `D_800CBE98`).

## Notes

- **Callees' return types.** Three functions loaded a pointer into `$v1`
  where ours used `$v0`, before any call. They matched once the callees
  were declared as returning what their asm returns: `func_800A41BC`
  (1), `func_800A4284` (0 or 1), `func_8009D830` (0), and
  `func_8003CC78` (its second argument). The first was found by the
  permuter. chunk_71's parked `func_8009F180` matches with the same
  declaration.
- **A copy's result returned.** `func_8009E01C` returns `memcpy`'s
  result.
- **A string kept across a call.** `func_8009D1F8` takes the string's
  address into a local before the call whose result is the next call's
  first argument.
- **Bitfields.** A button's word holds a 4-bit state at bit 16 and a 2-bit
  mode at bit 20; `func_8009D0E4` sets both, and only bitfields keep the
  two masks apart. Other functions use the word whole (an anonymous
  union).
- **The demo's playback.** `func_8009D830` switches on the state with an
  empty `case 0` (the original's `< 2` test), then on the input with a
  jump table, and returns 0 once at the end.
- **The save restored.** `func_8009DE0C` matched with the page's object
  read before the flag's `and` (the constant then fills both branches'
  delay slots).

## The functions

| Function | State | Notes |
|---|---|---|
| `func_8009D0E4` | matches | a button's state and mode (bitfields) |
| `func_8009D1F8` | matches | two calls made when a flag is set (a string and 0x100, 0x100) |
| `func_8009D25C` to `func_8009D3E4` | match | a callback set, a sound chosen, two modes set, two tables made and freed |
| `func_8009D410` | matches | the settings' 15 names and values (the table through a pointer local to the `if`) |
| `func_8009D7A0` to `func_8009D804` | match | a label, the demo started and stopped |
| `func_8009D830` | matches | the demo's playback |
| `func_8009D9CC` | match | the card load task: its state, then the card's result |
| `func_8009DDA8` to `func_8009DF90` | match | a save's data in and out, the page's frame |
| `func_8009E01C` to `func_8009E360` | match | the buffer, buttons' states and flags, the gauge's call |
| `func_8009E3C0` | parked | the gauge: a frame, a tick and the fill, with hand-linked packets (117 off aligned) |
| `func_8009E724` | matches | empty |
| `func_8009E72C` | matches | the selected entry's four digits |
| `func_8009E930` | matches | the digits' caller |
| `func_8009E954` | matches | the page's setup: rectangles and two rows of cells |
| `func_8009EAD0` | matches | a flag set when a choice is 0 |
| `func_8009EAEC` | matches | the memory card task (group C large functions) |

## GPU packets

`func_8009E3C0` went from 188 to 160 off: its first packet's colour word
(`p[6]`) written before its code word (`p[1]`) in the C, which gives the
original's store order, and its draw modes set through an inline helper. Its draw mode blocks
are the "GPU packets" pattern in the techniques, but with another
primitive built right after each one GCC keeps the stepped pointer in its
own register; that part isn't solved.

## Group C large functions

- `func_8009EAEC` (the memory card task: its state at 0 stepped by the
  card's last result at 8, with debug `printf`s through `func_800A5DA4`)
  matches. Two things mattered beyond the two switches' shape:
  - the callees declared as their definitions are: `printf` and chunk_73's
    `func_800A4384`, `func_800A442C` and `func_800A444C` return `int`.
    Declared `void`, GCC took `$v0` for the values loaded right after
    their calls where the original takes `$v1` (16 off, then 2, then 0);
  - one case label before each of four debug tests that fall through into
    each other (`case 7: if (r == 7) ...; case 8: if (r == 8) ...`). With
    the four cases on one label the code was the same, but the jump table
    in `.rodata` sent cases 4, 8 and 11 to the first test, which only the
    full build showed (`tools/try_func.py` compares the text).

## Group C, more functions

- `func_8009D9CC` (the card load task, `func_8009EAEC`'s twin) matches.
  The first switch has an empty `case 0` (its table starts at 0); the
  result's `< 2` is unsigned and written as the reset's test (`if
  ((u32)o->m_08 >= 2 && o->m_08 != 0x12) o->m_00 = 0; else ...`), so the
  work falls after it; and `func_800A42EC` returns `int`, which moved the
  retry counter's increment from `$v0` to `$v1`.

## Group C, prototypes

`func_8009E72C` was 112 off because `func_80037C80` (chunk_19) was
declared with two arguments; it takes one. Declared as defined, it was 7
off, and the digits' table address matched once its base is assigned
first and the index added after (`e = p->m_14; e += ...;`).

## Group 5, wave 4

- Tried and failed: wave 3 went back to `func_8009D410` (19 off: each
  `memset`'s size in the call's delay slot) and got it no closer. It is left
  for a fresh idea.
- `func_8009E954` from 73 off to 11 (registers only), by a greedy run of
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

- `func_8009D410` (19 off): only the second `memset` differs. Its size
  (`addiu $a2, $zero, 8`) is scheduled first in the block, so the call's
  delay slot takes the table address's `%lo` from the next block instead.
  Each entry in its own block with its own `e`, the size as 8 or
  `sizeof(Entry70)`, the copy through a pointer: all 19; an inline
  function or `do { } while (0)` per entry: 230 and more.
- `func_8009E954` (11 off): a 25-minute permuter run found nothing. No
  `-fno-*` flag helps the chunk's parked functions.

## Wave 4h

- `func_8009E954` (11 off): tools/sweep.py (do-while, swap, split) and a
  permuter run (4700 iterations) found nothing better. The loop is one
  block for local alloc: the second lookup's halfword (26667) is
  allocated fourth and takes `$a0` where the original has `$v1`, and the
  index chain (`r * 8 + i`, its x4 and the address) follows into `$a1`.

## Group 5, wave 6

- `func_8009D410` (19 off): a 15,000-iteration permuter run (-j4) found
  nothing better.

## Group 5, wave 8

- `func_8009E3C0` from 145 off aligned to 121 (160 to 155 by position), a
  greedy `tools/sweep.py` pass: two `ot = D_800CBDC0 + 1;` split (`ot =
  D_800CBDC0; ot += 1;`), the third in `do { } while (0)`, and a draw
  mode's word in one.

## Group 5n

- `func_8009D410` (3 off aligned): what the dumps show (`-dr -ds -dS`).
  Each entry's address is expanded as its own `high`/`lo_sum` of
  `D_800CBEA0+8*i`; CSE finds the first entry's register for
  `D_800CBEA0` (reg 87, set by the struct copy's expansion) and makes
  every later address `87 + 8*i`. That leaves 87's `lo_sum` in the first
  entry's block, and sched1 puts it last before the second `memset`, so
  the delay slot filler takes it in place of the size. The original has
  the same two `lo_sum`s (`$t2` for entry 0's copy, `$s0` after the
  call), so its later base is computed after the second call. Not fixed
  by: entry 0 written through `*D_800CBEA0`, the entries through a
  pointer (`p[i]`, `p = &D_800CBEA0[i]; *p = e;`: 67 to 74 aligned), a
  `do { } while (0)` around entry 0, entry 1 or entries 1 to 14 (10 to 88).
- `func_8009E954` (10 off aligned): the copy loop's index in a local, the
  two pointers through one variable, `(p->m_8C + r * 8)[i]`: 10 to 13.

## Group 5p, wave 4

- `func_8009E3C0` from 121 off aligned to 117 (155 to 151 by position):
  the last link's depth written with a variable, `int z = 1; int n =
  D_800CBDC4->len; if (z >= n) z = n - 1;`. The original compares with
  the 1 in a register (`addiu $a0, $zero, 1; slt $v0, $a0, $v1`, the
  shift in the branch's delay slot); `OT_Z(1)` folds it to `slti`. `z`
  and `n` still come out swapped (`$v1`/`$a0`) whatever the declaration
  order.
- Tried and not kept (better shape, worse aligned: 137): each draw mode
  written as `p = D_800C8C70; p[7] = 0x01000000; p += 7; p[1] =
  0xE1000220;` with `ot = D_800CBDC0 + 1;` read before `D_800C8C70 =
  p;` and the link through `D_800C8C70` (through `p` the first store is
  dead and goes), then the next packet built from the stepped pointer as
  chunk_68's `func_8009AA2C` does (`r = p; p += 2; D_800C8C70 = p;` and
  the tag through `u_long *t = r + 2`). That gives the original's
  instructions for every draw mode and the packet after it (8 opcode runs
  out of place where the kept version has 14) but every saved constant one
  register lower (`0xE1000220` in `$a3`, the original's `$t0`: there the
  links' `asm` outputs take `$a3`/`$a2`). The tail also differs: the
  original copies `p` into `$v0` at the end of both arms of the fill's
  `if` and adds 8 after the join (GCSE's copy for `D_800C8C70 += 8`), then
  reads `D_800C8C70` again for the last packet; ours reloads at the join
  and reuses the value for the packet.

## Group 2t, wave 4

- `func_8009E954` matches, from 10 off aligned. The loop over the cells
  reads each row's cell into one pointer, set again for the second row
  (`Cell70 *a = p->m_34[i]; *a->m_38 = ...; a = p->m_54[i]; *a->m_38 =
  ...;`): the original's `$v1` for both cells and `$a0` for the index,
  where `*p->m_34[i]->m_38` and `*p->m_54[i]->m_38` gave the cells
  `$a2`/`$a1`. The two `do { } while (0)` from wave 4 stay: without the
  image's, 27 aligned; with the second y's read as a plain statement, in
  any of the six orders of its arm, 1 to 7 off.
- `func_8009D410` (3 off aligned), looked at again with `-dr -ds -dS`.
  The if-body is one block for the scheduler (the calls don't end it,
  but each call depends on every insn before it back to the previous
  call), so the order relative to the calls is fixed by the RTL. The
  original's `$s0` holds entry 0's `%hi` across the second `memset` and
  gets the `%lo` after it: its shared base (`lo_sum`) was emitted after
  that call, in entry 1. Here the struct copy's expansion for entry 0
  makes the base register (`87 = lo_sum(88, D_800CBEA0)`, then copied for
  the block move), CSE folds entry 1's `D_800CBEA0+8` into `87 + 8`
  (a related value), and 87's set stays before the call, where the delay
  slot filler takes it over the size. Not fixed: `memset`'s size
  `unsigned`, entries 1 to 14 through a pointer set after entry 0 (`p =
  D_800CBEA0; p[1] = e;`, 3), entry 0 copied field by field (10 aligned),
  gcc 2.95 (103).

## Group 2u, wave 4

- `func_8009D410` (3 aligned). The original's two `lo_sum`s (entry 0's
  in `$t2`, the later entries' in `$s0` after the second call) look like
  entry 0 in a CSE block of its own (the `%hi` shared by GCSE, the
  `lo_sum` not). Nothing that adds a block around entry 0 is near:
  `for (;;) { ...; break; }` or `while (1)` (21 aligned), `switch (0) {
  case 0: ... }` (3, folded away), a loop over one index (29), an early
  return after it (58). Entry 0's copy as `__builtin_memcpy`, `*(Entry70
  *)D_800CBEA0 = e`, through a pointer local (all 3); the index as a
  counter `D_800CBEA0[n++]` (148). `-fno-gcse`, `-fno-rerun-cse-after-loop`
  and `-fno-cse-follow-jumps` change nothing; `-fno-schedule-insns` is
  117 aligned.

## Group 2x, wave 4

- `func_8009E3C0` from 117 to 103 aligned (147 by position): a greedy
  `tools/sweep.py` pass, the last `D_800C8C70 += 8`, the fill's `p[2]` and
  the second draw mode in `do { } while (0)`, and the first fill's draw
  mode set after `ot = D_800CBDC0 + 1`.

## Group 2y, wave 4

- `func_8009D410` matches. The table is written through a pointer taken
  at the top of the `if` (`Entry70 *d = D_800CBEA0;`, then `d[i] = e`).
  The same pointer at function scope is 67 aligned, the global indexed
  directly 3. With the pointer born inside the block, its `%lo` add for
  entry 0 (`$t2`) and the later entries' (`$s0`) come out as in the
  original, and the second `memset` keeps its size in the delay slot.

## Group 2ac, wave 4

- `func_8009E954`: both `do { } while (0)` stay (without them, about 75
  off).
