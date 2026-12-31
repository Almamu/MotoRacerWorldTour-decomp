# Boot executable: chunk_01's parked functions (#85, #84)

A retry of the boot executable's parked functions, all of which had
equivalent C under `#ifdef NON_MATCHING`, plus a first decompilation of
the movie loop (chunk_00, #84). Compiler: GCC 2.91.66, `-G0`,
`-fsigned-char`.

| Function | Chunk | Was | Now | What did it |
|---|---|---|---|---|
| `LzssDecompress` | 01 | parked, 3 off | matches | `STORE_UNALIGNED` (`usw`) |
| `OpenArchive` | 01 | parked, ~70 off | matches | a `CdlFILE *` local; the entry pointer before the null check |
| `main` | 01 | parked, 2 off | matches | the entry point through a literal pointer |
| `LoadFile` | 01 | parked, 21 off | matches | statement order; a block-local margin; `allocated` cleared late |
| `Archive::FindEntry` | 01 | parked, ~65 off | parked, registers only | one range condition; reading `p->hash` |
| `MoviePlay` | 00 | asm | parked, 77 off | (new) |

## LzssDecompress

The word-copy loop stores through an unaligned pointer (`swl`/`swr`). As
a store through a packed struct, GCC 2.91.66 emits the `usw` macro but
schedules the counter's decrement before it; the original has it after.
Every loop form tried (`for`, `while`, `do`, a temporary, a pointer
increment, `--len` in the condition) gave the same order. An `asm
volatile("usw ...")` after the load and the source increment matches:
GCC can't move anything across it. It's `STORE_UNALIGNED` in
`include/match.h`.

## OpenArchive

Two differences, each fixed by one change:

- The original keeps `&file` in a saved register for the search loop:
  `CdlFILE *fp = &file;` and `CdSearchFile(fp, path)`.
- It computes `arc + 16` in the delay slot of `if (arc)`, and the entry
  pointer from that: `e = arc->entries;` before the check, then the loop
  advances `e` by the entry size. (Assigning `loc` in the `for` header,
  or before the check, didn't.)

## main

Only the last call differed: the original loads the game's entry point
(`LANGIMG.DAT`'s first word, at 0x800117F0) into `$v1`; through a
declared symbol GCC uses `$a0` (`void` return) or `$v0` (`int`). No
return type or cast gave `$v1`. A literal pointer,
`(*(void (**)(void))0x800117F0)()` (`GAME_ENTRY`), does; the bytes are
the same as with the symbol (`lui $v1, 0x8001; lw $v1, 0x17F0($v1)`).

## LoadFile

- The packed-data copy sets its count and source (`n = size; s = dest +
  size;`) before loading the unpacked size.
- The original computes `size - 0x1400` and subtracts it; GCC reassociates
  `unpacked - (size - 0x1400)` to `unpacked + 0x1400 - size` in every
  inline form (casts, signed types, reordering). A block-local
  `u32 margin = size - 0x1400;` keeps it; a function-wide variable adds a
  saved register.
- decomp-permuter found the last one: `allocated = 0;` after the
  `Archive::FindEntry` call rather than as the declaration's initialiser.

## Archive::FindEntry (parked)

Two shape changes brought it to registers only:

- The sorted case checks the range with one condition, `if (hash >=
  e->hash && p->hash >= hash) { ... }`; with two early returns GCC folded
  the result to 0 on one path.
- The binary search compares `p->hash` directly; with an `h = p->hash`
  copy, the comparison was scheduled into a delay slot.

Left: the original swaps the saved registers of `arc` and `found`, and of
`e` and `count`. Declaration order makes no difference; 30,000 permuter
iterations found nothing plausible.

## MoviePlay: the movie loop (parked)

Sony's `cd/MOVIE` play loop with a retry: 492 instructions, the control
flow matching. A `DPSHEADER` struct (`"DP"`, `"S"`, width, height, frame
count) for the file's first sector, read through a pointer, and a signed
compare of the frame counter (`(int)gMovieFrame > 60`) brought it from
339 differences to 77. The retry path is a `goto` back to the start, as
the original's layout shows (the retry code is placed before the start).

Left: the saved registers of `skipped`, the volume's address and the
decoder's address are rotated, and `strSetDefDecEnv`'s stack arguments
are computed in another order. A local `DECENV *dec` made it much worse;
`/ 2` vs `>> 1` and reordering the arguments' terms didn't help.

## Second pass (group 2p)

| Function | Chunk | Was | Now | What did it |
|---|---|---|---|---|
| `Archive::FindEntry` | 01 | parked, 30 off | matches | `found` set inside both search loops; `hash != p->hash` |
| `WorkBuf::Rgb24To15` | 00 | asm ("hand-written") | matches | C with one `mtc2` per channel |
| `MoviePlay` | 00 | parked, 57 aligned | parked, instructions match | `hdr` reused for the END sector; two callees return `int`; `.rodata` order left |
| `WorkBuf::DecodePicture` | 00 | parked, 128 aligned | matches (Group 2q: 2 aligned, Group 2r) | a `goto` column loop, one `return`, byte sizes |

### Archive::FindEntry

The two swaps were priorities: `e` below `count`, `found` below `arc`.
Each search written as `for (;;) { if (hash == x->hash) { found = x;
break; } ... }`, with `found` set in the loop rather than after it,
raises both `found` and the pointer (their references count at the loop's
depth), and the comparisons read `hash` first as the original's operands
are.

### Rgb24To15: not hand-written

`config/sces/handwritten.txt` listed it, from its `mtc2`/`mfc2`s, but it
is GCC's: four rows of 24-bit pixels copied to the scratchpad (four words
at a time, loads first), then each pixel's channels plus a 4x4 ordered
dither, `<< 4`, into IR1-IR3 and back as ORGB, 15-bit, in place. The
next pixel's channels are loaded before the previous colour is read back
(the `asm`s keep GCC from scheduling that itself). What it took:

- `r += d; g += d; b += d; r <<= 4; ...` as statements (as `asm` operands
  `(r + d) << 4` interleaves the adds and shifts);
- one `GTE_MTC2` per channel: with `GTE_SET_IR(r, g, b)` the channel
  loaded first lives longest and gets `$a1`, not `$v1`;
- the copy loop's own counter, `s += 4` before `sp += 4`, and the row
  loop's `n--` and `p += 12` before its last `mfc2`.

### MoviePlay: everything but one string

The `END` sector check reads the sector through `hdr`
(`hdr = (DPSHEADER *)gMovieRing; } while (hdr->width != 0x4E45 || ...)`,
the words being a stream header's width and height): the pointer then
takes `hdr`'s saved register, which fixed the rotated saved registers and
the stack arguments' order (57 aligned to 8). Swapping the stores of
`gMovieId` and `gMovieTable` (sweep.py `swap`) fixed the prologue, and
`InputBothButtons` and `InputPoll` declared as returning `int` (they do)
fixed two loads that take `$v1` after those calls.

The last difference was `.rodata`, where the original has `"Retry \n"`
after the DPS check's strings (GCC 2.91 writes a literal out when it
expands it, and the retry code comes first). A `for (;;)` loop with the
retry code at its end would give that order by rotation, but weighs the
references as a loop's. It matches with a workaround: the retry code
prints `retryMsg`, declared `extern` before the function, and a block
after the check declares `static const char m[] asm("retryMsg") =
"Retry \n";`, which GCC writes out there (matching_techniques.md, Data).

### DecodePicture

- The column loop as a `goto` loop: the original recomputes `x + i * 16`
  and `&offsets[i]` each pass, and a C loop strength-reduces them.
- One `return ok;` at the end, `ok` set on each path (the original keeps
  `ok` in `$s6` on both paths).
- Each path's own size, word count and output pointer, and the size in
  bytes (`DecDCTBufSize(col) * 4`): `sz * 4 + nw * 4` otherwise folds to
  `(sz + nw) * 4`.
- The transparency loop's limit in a variable and the three masks
  computed before the test; the next index through a temporary
  (`j = i + 1; ... i = j;`), as the original's copy shows.

Group 2q: the swapped saved registers are a loop's weights. As a `do`
loop, `regprio.py` gives `i`, `buf` and `image` the original's `$s3`-`$s5`
(their references count double), but the loop pass then hoists
`(mode + 2) * 4`. A `do { } while (0)` around the `goto` loop's body gives
the weights alone. Then: the 16-bit path's `rect` stores as `w`, `y`, `h`
(one instruction fewer), `nw = (mode + 2) * (h << 2)`, the table index
`*(u32 *)(data + (j << 2))` and the first column `(u8 *)(cols * 4 +
(u32)image + 0xC)` for the operand orders: 32 to 2 aligned. Left: the
branch after `bcmp` takes `i = 0` into its delay slot where the original
takes `DecDCTReset`'s argument (sched2 puts `i = 0` first in that block
wherever it is written, before or after `cols`, `col`, in the call).

Group 2r: matches. "Wherever it is written" missed one place: after
`DecDCTReset(0);`. sched2 still moves `i = 0` (a saved register) above
the call, but behind the call's argument, which then fills the delay slot.
