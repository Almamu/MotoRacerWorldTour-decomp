# The game's chunk_59: a sound's state and a grid of tiles (#60)

A sound's state (`Snd59`: a word of bitfields, its data, a buffer):
- its constructor and destructor (its data released through
  `ModelMesh::Delete`);
- its voices' two values: a voice's value times one of two scales, and
  0x8000000 divided by three and by four times that.

A grid of tiles (`Grid59`), each tile chunk_66's 0x110-byte object
(`Tile59`):
- its constructor and destructor, its tiles deleted (one by one, then
  the array of pointers and an array of tiles);
- a tile made anew at an index, a tile at an index or at a row and
  column;
- the tiles resized, brought up to date in two passes, each live tile's
  object told through its vtable;
- each drawn tile's primitives linked after the next one's (PsyQ's
  24-bit tags, the length byte kept).

One file, `src/langimg/chunk_59.cpp`, 0x80087468-0x80089200.

17 functions: 12 match, 5 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **A tile's constructor and destructor, inline.** `ScreenList::Free` and
  `ScreenList::NewScreen` call `Screen::Delete` before each `__builtin_delete`,
  and run a loop from the end of an array before `__builtin_vec_delete`
  (the count read from the cookie). `ScreenList::NewScreen` sets ten words of the
  part at 0xA0, then calls `LensSetup` on it and `Screen::Init` on
  the tile. With `Tile59` given an inline constructor and destructor that
  make those calls, and its part an inline constructor of its own, plain
  `delete`, `delete[]` and `new Tile59` matched.
- **`a = b = c` stores `b` first.** The part's constructor stores 0x2AA
  at 0x34 and then at 0x10: `m_10 = m_34 = 0x2AA;`.
- **A bitfield set first.** `func_8008784C` stores the bitfield word
  twice: once after setting its 12-bit field, once after clearing the
  next two. With the 12-bit field set first and the other three fields
  stored between, the two stores stayed apart.
- **Two results.** `ScreenList::Place` returns whether both passes worked
  (`r2 && r1`), so it's declared `int`; `ScreenList::Resize` returns that, or
  0 when it doesn't call it (chunk_70's technique).
- **A virtual call's result.** `ScreenList::ClearOts` matched with the call at
  0x24 declared returning `int`; with `void`, 4 instructions differ.
- **Parked.** `ModelTable::SetZScales` swaps two registers. `ScreenList::Place` tests
  each search loop's count at the top, where GCC tests it at the bottom.
  `ScreenList::LinkOts` keeps 0xFF000000 in `$fp` through the loop.

## The functions

| Function | State | Notes |
|---|---|---|
| `WorkBuf::DecodePicture` | matched | a movie frame decoded and loaded |
| `func_8008784C`, `func_8008788C` | match | a constructor and destructor (chunk_37b's static object, D_800CB3D0) |
| `ModelTable::SetZScales` | matches | the models' Z averages' scale factors (the second quotient pinned to `$a0`) |
| `ScreenList::ScreenList`, `ScreenList::~ScreenList` | match | a grid's constructor and destructor |
| `ScreenList::Make` | matches | the grid made |
| `ScreenList::SetLayout` | matches | the tiles laid out (mode 0's 2 pinned to `$s2`) |
| `ScreenList::Resize` | matches | the tiles resized |
| `ScreenList::Free` | matches | the tiles deleted |
| `ScreenList::NewScreen` | matches | a tile made anew |
| `ScreenList::Place` | matches | the tiles brought up to date |
| `ScreenList::ClearOts` | matches | each live tile's object told |
| `ScreenList::LinkOts` | matches | the primitives linked |
| `ScreenList::GetAt`, `ScreenList::At`, `ScreenList::Get` | match | a tile at a row and column, or at an index |

## Group C: more `$fp` functions

- **`ScreenList::Make` matches**: the grid made (`new Tile59 *[n]`, then
  `new Tile59[k]`, whose constructors GCC inlines in the loop, see
  "Arrays of a class with a constructor" in the techniques), the tiles
  made in order or backwards, then values given to the edges' tiles and
  the rows' from a `va_list`. Two flags (`ok`, and one inside for the two
  allocations) live on the stack in the original. What gave the match:
  the stride added after the call in its own statement (`func(g, j); j +=
  st;`, not in the `for`'s step: 141 to 4 off), the stores in the
  original's order, and the last value read into the variable the earlier
  branch used (`x`, one saved register).
- **`ScreenList::SetLayout` parked** (480 off): the tiles laid out by a mode (a
  switch from -1 to 3: two rows, one row, the whole grid, or none). In the
  original's shape, with the result kept in one exit and the "same mode"
  case as the `else`. Left: in the two-row modes the original keeps the
  sizes on the stack and computes `x + 8`, `y + 8` and `w + 12` again
  before each row's loop; GCC hoists them out of both loops, which moves
  the saved registers. Computing them in the row loop's body made it
  worse (566).

## Group 5, wave 4

- `ScreenList::LinkOts` (each tile's primitives linked after the next one's)
  matches, from 16 off. The tag searched for is read into a local first
  (`u32 k = b[0] & 0xFFFFFF;`), then the new link (`v = a->m_addr`), then
  the list's start, and the loop tests `r->m_addr != k`. A permuter run
  found the order of the three reads (2 off); the comparison's operand
  order fixed the last two.

## Wave 4g: register priorities from the dumps

- `ModelTable::SetZScales`: 10 to 2 off, read off `tools/regprio.py`'s priorities
  one register at a time (the steps are in docs/matching_techniques.md,
  "Register allocation"). Two nested `do { } while (0)` around the
  divisions put the constant 0x8000000 above the index; a permuter run
  found `nv` doing two jobs (the kind's flags, then `k * 4`, read back
  into `k` before the second division), which put the product in `$a0`;
  the pitch in its own variable, multiplied as `k = p; k *= b;` in one arm
  and `k = p * a;` in the other, gave it `$v1` without GCC moving a
  multiply before the branch. Left: the second quotient takes `$a1`
  because the division's unused remainder gets `$a0` first in local
  alloc (1 reference over 1 insn against the quotient's 2 over 6).

## Wave 4h

- `ModelTable::SetZScales`: the C committed in wave 4g measured 26 off, not 2 (its
  two `do { } while (0)` were around the divisions only, with `k = nv;`
  outside). With both `do`s around all of the last three statements it's
  the 2 off described there, and so is a plainer form without `nv`:
  `v->m_0C = 0x8000000 / (k * 3); k *= 4; s->m_00[i]->m_0E = 0x8000000 /
  k;` inside the two `do`s. A script trying every span and depth of `do`
  (1 to 3) over those statements found it; spans that leave the second
  division out are 20 to 37 off. Still left: the second quotient's `$a1`.
  The remainder (4 over 1 insn, 80000) is still allocated before the
  quotient (8 over 6, 40000); the quotient's store in a deeper `do` of
  its own raises it to 9 but moves the constant (8 off), and with the
  quotient in `k` the shape changes (28). A permuter run (5000
  iterations) found nothing better.
- `ScreenList::Place` from 25 off aligned to 16 (group 5): the two search
  loops written with gotos (`i = 0; loop1: if (i < g->m_00) { ...; i++;
  p++; if (need1) goto found1; goto loop1; }`, `found1:` inside the `if
  (need1)` that follows), so the count's test stays at the top with the
  compare computed before each jump to it, as in the original (a `for` is
  rotated, its test moved to the bottom). The second search's test
  through a block-local (`need2 = 0; if (*p) { int b = m_3C && m_40; if
  (!b) need2 = 1; }`): the original computes the pair into `$a0` and
  then sets the flag. Left: the second flag in `$t0` (here `$a2`), which
  the original sets to 0 at the start and copies into the first flag
  (`addu $a0, $t0`; `need1 = need2;` folds to 0), and the second update
  loop's count in `$v1` (no chunk flag helps: `-fno-rerun-cse-after-loop`
  gives 17 off aligned, 141 instructions).

## Group 5n

- `ScreenList::Place` (16 off aligned): the original's first flag starts as
  a copy of the second (`addu $t0, $zero, $zero` at the entry, `addu
  $a0, $t0, $zero` for `need1 = 0`); `need1 = need2;` there is folded
  to `need1 = 0` (CSE knows `need2` is 0), no change. `t0`'s only other
  uses are the second search's own sets.
- `ModelTable::SetZScales` (2 off): the second quotient into `k` (`k =
  0x8000000 / k;`, with or without the `* 4` folded in or a `do { }
  while (0)` around its store): 29 to 34 aligned. A 20-minute permuter
  run found nothing.

## Group 5o, wave 4

- `ScreenList::Place` (16 aligned): the chained `need1 = need2 = 0;` (and
  `need2 = need1 = 0;`) at the top with `if (all) need1 = 1;`, `int
  need1 = need2;`, `need1 = need2; need2 = 0;` in the `!all` arm: none
  gives the copy (17 to 59 aligned).

## Group 5v

- `WorkBuf::DecodePicture` from 70 aligned to 52, a greedy `tools/sweep.py` pass
  (the slice loop's `i = 0;` and the `DecDCTout` call in `do { } while
  (0)`, the words' count read after the next statement, the rectangle's
  `y` after its neighbour).
- `ScreenList::SetLayout`: the greedy pass's best (111 aligned) swaps two
  `va_arg` reads, which reads x and y the wrong way round, so it isn't
  kept (172).

## Group 5x

- `WorkBuf::DecodePicture` matched (198 off, 52 aligned, 253 of 249 before). The
  four instructions too many were two givs loop.c made in the strip loop
  and spilled: `tab[++i]` became a pointer `&tab[i]` stepped by 4
  (`lw`/`addiu`/`sw` of a stack slot each strip, and its setup), and the
  mask's row `(u8 *)mk + i * 2` one stepped by 2. The original indexes
  both afresh (`addiu $a0, $s6, 1; sll $v0, $a0, 2; ...; addu $s6, $a0,
  $zero`): the next index in a variable of its own (`int ni = i + 1;
  bs += tab[ni] >> 2; i = ni;`) gives that and frees the registers
  (13 aligned, 248 built), and `(u8 *)mk + (i * 2 + 0x34)` (the
  original's `sll`, `addiu 0x34`, `addu` with `mk`) the rest of the
  count (2). Then operand order: the table read as a byte offset
  (`*(u_long *)((u8 *)tab + (ni << 2))`, `tab` first) and the strips'
  start from `h->m_08` (`(u8 *)h->m_08 + n * 4 + 4`, `n * 4` first). The
  greedy pass's two `do { } while (0)`s were then in the way: `i = 0;`
  after the two calls, and `DecDCTout` plain.
- `ModelTable::SetZScales` (2 off, the second quotient in `$a1`): the quotient
  assigned to `k` before its store (`k = 0x8000000 / k;`, 34 aligned),
  through a quotient local or the voice read into a pointer first (no
  change), or both divisions outside the `do`s (22 and more): none
  gives it `$a0`.

## Group 5z

- `ScreenList::Place` (16 aligned): the original's first flag starts as a
  copy of the second's register (`addu $a0, $t0`), cleared at the top.
  `need1 = need2;` with `need2 = 0` at the top, set in a `do { } while (0)`,
  or `all & 0`, or `need1 = need2 = 0`: CSE folds the copy to a constant
  (16). With `need2` left unset the copy stays (9 aligned, only the top's
  clear and the update loops' count register, `$v1` in the original, left)
  but `need1` is then undefined on that path, so it isn't kept.
- #701's pattern: no change in `ScreenList::SetLayout` (`ScreenList::Place`'s or
  `ScreenList::Get`'s result in its own variable) or `ScreenList::Place` (each
  update's result in its own variable before the `&=`).

## Group 5aa

- `ScreenList::Place` (16): `need2 = skip1;` at the top (zero on the path
  where it's read) is folded too: CSE records `skip1 == 0` from the
  branch. `need1 = need2;` with `need2 = 0` just before the `if` instead
  of in the declaration, or with `if (all) ... else` order: no change.
  Only the copy and the top's clear differ (139 built of 140).
- `ModelTable::SetZScales` (2): the second quotient in a variable of its own
  (block-local, declared up front, `short`, or both quotients computed
  before both stores), assigned back to `k` (29 to 34), to `p` (32), or
  through `v = s->m_00[i]` (3): none gives it `$a0`.

## Group 5ac: the permuter at -j1

- `ModelTable::SetZScales` (2 off; base score 10): 35 minutes, 3,200 iterations
  (each compile is slow here), nothing below the base.
- `ScreenList::Place` (16 aligned; base 175): 35 minutes, 18,000
  iterations, nothing below the base.

## Group 5ad: every valid assignment

- `ModelTable::SetZScales` (2 off, the second quotient in `$a1` for `$a0`): the
  "every valid assignment" sweep over the divisions' values (the product
  x4 in `k`, `p` or a fresh variable; each quotient inline, in `k`, `p`
  or a fresh one; zero to two `do { } while (0)`; 150 variants at `-j1`)
  found nothing below 2. The quotient in `k`'s own variable, the
  original's register, is 28 off.

## Group 5af: siblings

- `ScreenList::SetLayout` (172 aligned): no sibling. Its setters
  (`Screen::SetMarginLeft` and the rest) are only called here; chunk_66 defines
  them.

## Group 5ag (long permuter runs)

Each run 90 minutes at `-j4`: 45 with the default weights, then 45 with
"natural" weights (the junk passes off: masks, `^ 0`, `* 0`, comma
expressions, self-assignments, empty statements, dead ifs, duplicate
assignments, padding; statement and declaration reordering, commutation,
conditions, splits and variable reuse raised) and `--keep-prob 0.4`.

- `ModelTable::SetZScales` (2 aligned): 58.4k + 96.2k iterations, not even a tie.
- `ScreenList::Place` (16 aligned): 59.3k + 96.8k iterations. Best permuter
  score 100 (base 175) from `i = (need1 = 0);` after the `need1 = 0;`
  already there: **9 aligned** (11 by position), with the first flag
  copied from `$t0` (`addu $a0, $t0, $zero`) as in the original; what's
  left is the update loops' count in `$a1` (the original's `$v1`) and the
  prologue's order. Not committed: the second store to `need1` is
  redundant. Its natural neighbours don't do it: `i = need1;` alone,
  `i = need1 = 0;` or `need1 = i = 0;` without the earlier store,
  `need1 = need2;`, the flag's reset in an `else` arm or before the `if`,
  and every combination of the flags' initialisers at their declarations
  (69 + 7 variants, 16 to 18). Lead: something that sets `need1` twice
  on that path is what moves it to `need2`'s register.

## Group D5d

`ScreenList::SetLayout`: 172 to 107 aligned. The original subtracts an
`x + 8` that loop.c hoisted before each row's loop (`addiu $s7, $t0, 8`
from the spilled `x`, then `subu $a1, $a1, $s7`). Written `g->m_h - (x +
8)`, fold turns that into `(g->m_h - 8) - x` before loop.c sees it. All
six such subtractions now go through `Sub59(a, b)` (an inline `a - b`),
which fold can't see into. The frame grows to the original's 0x68. Only
a few of the six was 109 to 112. Left: in mode 1 the original keeps
`first` and `rowfirst` on the stack (0x28 and 0x2C) where the build has
them in saved registers. The build is 740 instructions to the
original's 726.

X1's sweep suggestion of `v` as `u16` (108 here) adds an `andi 0xFFFF`
that the original doesn't have, so it isn't kept.

## Group D7: reading the dumps

- `ScreenList::Place` from 16 aligned to 8. The permuter's `i = (need1 =
  0);` worked because CSE turns a clear of a flag already known to be 0
  into a copy of another zero register (`need2`'s, the original's `addu
  $a0, $t0`); docs/matching_techniques.md, "Temporaries and folding".
  The natural form: each flag cleared at its declaration and again
  before its search, with the "all" case's `need = 1` in an `else`
  after the search (written before the test, or in an `if (all)` arm
  before the search, jump.c hoists it and the flag is 1 at the clear).
  The declarations in the order `r1`, `need1`, `need2`, `r2` then give
  the prologue's (`need2`'s clear between the two `1`s): 9 to 8. Left:
  the update loops' count in `$a1` (the original's `$v1`). GCSE's PRE
  gives all six reads of `g->m_n` one reaching register (`PRE: ...
  reaching reg is 141` in `-dG`, set 6 times), so the search and update
  loops share it; in the original the update loops' reads are apart.
  Nothing between the sections kills the read in the original's asm
  either.
- `ModelTable::SetZScales` (2): traced with `tools/localalloc_trace.py`. The
  second division's unused remainder outranks its quotient (80000
  against 24000) and is tried over halves [9,16), where the first
  remainder (`$v0` to 12), the voice's address (`$v0` from 13) and the
  first quotient (`$v1`) leave it `$a0`; the quotient gets `$a1`. A
  quotient ahead of the remainder needs its store one insn after the
  division (life 2) in sched1's order, which the division's latency rules
  out (sched1 puts it as early as it can), or a remainder outside any
  loop (priority 0), which loses loop.c's hoisting (a goto loop: 30
  aligned). `k = 0x8000000 / (k * 4);` (the quotient into its divisor's
  variable) gives the original's global shape (`a` copied out of `$a1`,
  the quotient in `k`'s `$a0`), but `k * 4` then ties the address's
  priority (6) and wins on its lower number, taking `$v0` (29 aligned).
  The first and last stores in `do { } while (0)` to outweigh it: the
  `do`s stay barriers in sched2 and the order breaks (19).

## Group D5e

`ScreenList::SetLayout`: 107 to 50 aligned (734 instructions to the
original's 726). `first`, `rowfirst` and `prev` were declared once for
the whole function, so each was one pseudo shared by modes 3, 1 and 0,
with uses in all three: global alloc gave them saved registers. Declared
in each case's own block (mode 3: `first, rowfirst, prev`; mode 1:
`first, rowfirst`; mode 0: `prev, rowfirst`), mode 1's `first` goes to
the stack at 0x28 as in the original. Mode 1 alone: 96; modes 1 and 3: 65;
`prev` in mode 3 as well: 60; mode 0 alone: 56; all three: 50. A per-case
`t` and the order of the declarations change nothing. Left: mode 1's
`rowfirst`, which the original keeps at 0x2C where the build spills `x`
there (`x + 8` and `x` then at 0x30/0x34, in the other order).


## Group D7b (tries, nothing kept)

- `ModelTable::SetZScales` (2 aligned). The plain form, `v->m_0C = 0x8000000 /
  (k * 3); s->m_00[i]->m_0E = 0x8000000 / (k * 4);` with no `k *= 4`
  and no `do { } while (0)`, gives the division block's local alloc
  exactly the original's (`tools/localalloc_trace.py`): `k * 4` ties
  with the second quotient (one quantity, refs 10 over [10,22), `$a0`)
  and the unused remainder takes `$a1`, so `a` is copied to `$t4` as in
  the original. What's left there (7 off) is global alloc's order of the
  hoisted 0x8000000, `i * 4` and `i`: the original's `$t0`, `$t1`,
  `$t2`, the build's `$t2`, `$t1`, `$t0`. From `-dl`: the constant is
  REG_EQUIV, so `update_equiv_regs` doubles its live length (60 against
  `i`'s 31), and with the divisions at loop weight 2 or 3 (no `do`, one
  `do`) `i` (9 refs: 0.87) outranks it (13 refs at weight 3: 0.65) and
  `i * 4` (0.64). Two `do`s (weight 4) give the globals' order (1.13,
  1.09, 0.87), but then the tied quantity (5 refs x 4 = 20 over 12
  halves: 6.7) loses to the remainder (4 over 1: 8), which takes `$a0`
  (the parked form keeps `k *= 4` to sidestep that, and loses the
  quotient's register instead). For both, the tied quantity needs a life
  of 10 halves or 24 weighted refs at weight 4; sched1 puts `k * 4`'s
  `sll` right after the first division (its chain is one insn shorter),
  so neither comes from the statement order. Also tried, none better:
  `i = 0` at its declaration, a `for` or `while` loop without the `> 0`
  test, the second division alone or the first alone in their own `do`s
  (the `do`s are scheduling barriers: 20 to 28 aligned), `int`/`short`
  temporaries for the quotient or for `k * 4`, the quotient into `k` in
  every `do` depth (29), and an inline `0x8000000 / x` helper (7 or 9).

## Group D5f

`ScreenList::SetLayout`: 50 to 39 aligned (734 to 727 instructions, the
original's 726). Mode 1's `rowfirst` cleared only after each row, not
before the loop as well: `rowfirst` then loses its register and lives at
0x2C as in the original, `x` keeps one. The original's own shape is
different, though: its `rowfirst = 0` is at the top of each row (the
initial store before the row loop's label, the `beqz` out with an empty
slot, then the `j` back with the store in its slot: reorg's "reverse the
condition and swap the targets" in `relax_delay_slots` only fires while the
conditional branch's slot is still empty, and a stack store can't be taken
from the target thread). Written that way (49 aligned) `rowfirst` takes
`$fp` and `y` the stack: by the lreg dump `rowfirst` is 11 weighted refs
over 184 insns, `y` 11 over 189, so global alloc ranks `rowfirst` first.
The permuter (one run, -j3, from that shape) found the mode's inner loop
wrapped in `do { } while (0)` (59 aligned, but the s6/s7 pair of `mode`
and `w + 12` swaps all over the function, as the extra loop level weighs
every inner use once more); not kept. Also tried, no change: `ScreenList
*const g`, `rowfirst` declared in the row loop's block, the declarations of
mode 1's variables in other orders. Left besides the mode 1 registers:
mode 3's `row`/`rowfirst` pair ($s2/$s3 swapped), and mode 0's `i == 2`:
the original keeps the 2 in `$s2`; here loop.c hoists one pseudo for the 2
out of all three modes' loops (life 789), global alloc gives it nothing
and reload loads it into `$t0` at each compare.

## Group X2

`ScreenList::SetLayout`: 39 to 26 aligned. Group X2's sweep (per-block
declarations, #936) found `row` declared once at the top and used by
modes 3 and 1, which each set it first. Declared in each case's block
it is two pseudos, and it gives 27. The greedy pass with X1's
transformations then joined mode 3's `first = 0; prev = 0;` into `first
= prev = 0;` (26). Nothing else in either sweep helps.

## Group D15

- `ScreenList::Place` matches (8 aligned off). The update loops' count was
  one PRE pseudo with the searches' (`$a1`). In the original each
  update loop keeps the count in `$v1`, reloaded only after the call
  (`lw $v1` before the join, the skipped path reusing it). Written so:
  the count in a local, `n = g->m_n;` after each call, and the first
  update loop's entry read through `*(volatile int *)&g->m_n` so PRE
  doesn't take it for the searches' read. The cast on both entry reads
  (also a match), on the second only (3 aligned) or on neither (3);
  volatile reads at the loop's bottom instead put the load under the
  increment (8 to 14).
- `ModelTable::SetZScales` (2 aligned, unchanged). Group D7b's numbers checked
  with `tools/regprio.py`: with the divisions in one `do` (loop weight
  3, local alloc as the original's) global alloc has `i` (9 refs over
  31: 8710), the constant (13 over 60: 6500), `i * 4` (7 over 22:
  6364). The constant needs about 17 references for the original's
  `$t0`, which only weight 4 on both divisions gives, and that loses the
  quotient's `$a0`. Swept: `do` depths 0-3 around the block, each
  division and each store (with and without temporaries for the
  quotients: those are worse, 9 to 18, a `do` around a quotient's
  temporary makes it global), the voice's load in `do`s, `Set59 *const
  s`, nested `do`s around each statement: none better.

## Group D18

- `ModelTable::SetZScales` matches, from 2 aligned, with a workaround: the parked
  form (both divisions in two `do { } while (0)`, which give global alloc
  the original's order of the constant, `i * 4` and `i`) with the second
  quotient in a register variable, `register int q asm("$4") = 0x8000000
  / k;`. At that loop weight local alloc ranks the unused remainder (4
  weighted references over 1 insn) above the quotient and gives it `$a0`;
  the pin takes `$a0` for the quotient, and the remainder (never read)
  gets the next. The constant as a variable of its own (set before the
  loop, in 0 to 5 `do`s, `int`, `unsigned`, `long` or `const`) with the
  plain divisions: 7 at best. loop.c moves its set out of the `do`s, so
  they don't weigh it, and its REG_EQUIV doubles its live length.

## Group D17

`ScreenList::SetLayout` matches (26 aligned before), with one register
pin. The changes, in the order found:

- The two-row mode's third tile (`i == 2`) calls `Screen::SetY` in each
  arm of the row test, `- y` written in both (`Screen::SetY(t, (g->m_h / 2
  - x - y) << 16);` and `Screen::SetY(t, (Sub59(g->m_h, x + 8) - y) <<
  16);`), not through a `v` set in the arms and passed once. The
  original's arms each load `g->m_h` straight into `$a1` and copy `t`
  into `$a0` in that load's delay slot, then the first arm jumps into the
  other's tail (`subu $a1, $a1, $s4`, the call, the shift in its slot):
  cross-jumping merged the two calls' identical tails. Through `v` the
  value was a global pseudo live across the join (`$v0`), and `t`'s copy
  came after the subtraction. 26 to 9 aligned, 726 instructions built
  (the original's length).
- Its flag word `t->m_4C = !row ? 0x10 : 0x210;`: the original tests
  with `bnez`, 0x210 in the slot (`row ? 0x210 : 0x10` gives `beqz`). 9
  to 7.
- Mode 0's `i == 2`: `register int two asm("$18") = 2;` at the top of
  the loop's body, compared as `i == two`. Without it loop.c hoists one
  pseudo for the 2 of every mode's `i == 2` (life 789), which gets no
  register and is rematerialised into `$t0` at each compare; the
  original sets `$s2` in the body (between `prev`'s last use and its
  next set). 7 to 5.
- The two-row mode clears `rowfirst` at the top of each row (group D5f's
  reading of the original's `j` with the store in its slot; with the
  changes above `y` no longer loses its register to it). 5 to 1.
- The three-row mode clears `prev` there too (`prev = 0; rowfirst = 0;`
  at the top of each row, `first = 0;` before the loop), instead of
  `first = prev = 0;` before the loop and `prev = 0;` after each row: its
  zero is then set last, among the `va_arg` loads, as the original's.
  1 to a match. (`rowfirst = prev = 0;` matches too.)

Linked, the build still differed in four bytes: the switch's jump table
sent mode 1 to the two-row layout and mode 2 to the simple one, the
other way round from the original's. `tools/try_func.py` ignores the
table (it compares the function's instructions, and the table is data),
so every count above said nothing about it. The parked C had the two
case labels swapped; they are now the original's (`case 2` the two-row
layout, `case 1` the plain list).
