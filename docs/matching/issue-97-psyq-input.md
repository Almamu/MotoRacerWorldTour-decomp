# #97: the developers' pad layer among the PsyQ libraries

What `make sdk` couldn't place after libgte's `PATCHGTE` (game 9, boot 25
functions) and libcard's `END` (game 19) turned out not to be Sony's code
but the developers' pad and memory card layer (docs/source_files.md, "The pad layer").
No SDK object is close because there is none: the game's code calls it.

## Compiler

Tried on the game's `InputSetMainMode`, `InputFindPads` and `InputPortBuf`:
GCC 2.91.66 with `-G0` and maspsx came out a few instructions off at once,
2.95.2 and Sony's GNU toolchain (cygnus-2.7.2 cc1 with binutils 2.8's `as`,
either cc1) 20 to 40 off. The status bytes are read with `lb`, so signed
char (the boot executable's `-fsigned-char`). Exceptions, matching only
with Sony's GNU toolchain: the one-line wrappers of `PadStartCom` and
`PadStopCom` in both executables (2.91.66, or 2.91.66 with
`-fno-delayed-branch`, has `lw $ra; nop; jr; addiu $sp`, the original
`lw $ra; addiu $sp; jr; nop`), and the boot executable's `InputSetMainMode`
(the same C with 2.91.66 saves `$s0`-`$s3` in another order).

`make sdk` only links C that's a module (its own object, `tools/psyq_link.py`),
so the code is in modules under `src/<target>/input/`, built with
`MODULE_GCC` (new in the Makefile).

## What made them match

- Globals indexed as arrays in place, not through a pointer: the game's
  `InputSetMainMode` reads `gInputPorts.port[p]` twice (a pointer kept in a
  register schedules `sll` before the address's `lui`/`addiu`);
  `InputPortBuf` returns `&gInputBufPtr[p]` after testing
  `gInputBufPtr[p].status` (testing through a local swaps `$v0` and `$v1`, or
  loses the copy of `$a0` into `$a1`).
- `InputCheckPort` matches only with the struct and both arrays in locals
  (`t = &gInputPads; type = t->type; buf = gInputBufs;`, then
  `type[p]`, `buf[p]`).
- `InputInit`, `InputStop`: early `return 0` on the failed test, the
  work after it.
- `InputStart`'s copy of the two port numbers is a struct assignment
  (`lw`/`lw`/`sw`/`sw`).
- lib_04's: loops indexing the handler's tables (`h->dig[i]`) from `i = 0`
  before a do-while; `ev.val = 0` before the `&= ~mask` update
  (`InputDigitalRelease`, `InputAnalogRelease`); `base = gInputBufs; p = &base[port];`
  (`InputCanRumble`, `InputRumble`); `InputSetPortCount` clears
  `gInputDigital[i]` before `gInputAnalog[i]` (a comparison that ignores
  relocations doesn't see the two swapped; the build does).
- `InputButtons` (`padtypes.c`): the type tests leave a flag that one
  `if (!ok) return 0` tests (`ok = flags & 4` for a digital pad, and
  `type == 4 && (ok = flags & 4)` and so on for the analog types, so a set
  flag jumps straight past the test); `if (p == 0) return 0` first. Its
  last two instructions (`nor $a1, $a1, $a0`) need the two bytes in
  locals, the high one already shifted: `hi = data[1] << 8; lo = data[0];
  gInputButtonsRead = ~(hi | lo);` (`~(data[0] | data[1] << 8)`, a `u16`
  temporary, `^ 0xFFFF`, `~(a + b)` and a local pointer to the data all
  give `nor $a0, $a0, $a1`).
- `InputDigitalEvents`, `InputAnalogEvents` (`padana.c`, `padrel.c`: the digital
  and analog buttons' events to a handler's callbacks): the loop has three
  variables, the mask pointer (the exit test), the callback pointer and an
  offset `i * 4` that only the path without a callback uses. Indexing
  everything with `i` keeps `&gInputButtonBits` in a register and the offset for
  the callbacks (119 off); what matches is a local for the table,
  `tbl = h->dig;` set inside `if (!test) { ... }` before the call of the
  handler's own callback (set before the loop, the `addiu` lands one slot
  off; set before the `if`, 33 off). Around it: `if (b != 0) { ... } else
  gInputLastPads = ...;`, `if (!test) { if (tbl[i] != 0) { ... } else { ... }
  } else ...` in the loop, and `ret = 1; if (gInputStopAtFirst) break;` after
  each of the three calls (in `InputAnalogEvents` a `goto` to the final
  `return ret`, past the axes' calls). `InputAnalogEvents` needs `int old`
  (with `unsigned short old` its `xor`s take their operands the other way
  round) and `ev.port = port` last among the event's fields.
- `InputPoll` (`padpoll.c`, the frame's poll): the types the handlers
  were last told aren't a plain array at `D_800DE36C` but `type[]` of a
  second `PadTypes` at `gInputToldTypes` (the boot executable's copy reads them
  as `0x4(gInputToldTypes)`, next to `0x4(gInputPads)` for `gInputPads`'s). With
  the array, `&D_800DE36C[i]` (a symbol alone) isn't a loop variable and the
  loop is 51 off; with `gInputToldTypes.type[i]` (a symbol plus 4) it is, and is
  spilled, as in the original. The current types and states are
  `gInputPads.type[i]` and `.state[i]` (`&state[i]` from `&type[i] + 4`);
  making the other two one struct with them puts the old types at
  `&type[i] + 0x28` instead of their own `lui`. `gInputToldTypes` has no label of
  splat's, so it's defined in `linker/langimg/undefined_syms_manual.txt`;
  `pad.c`'s `InputFindPads` clears it the same way and still matches.

## What's left

Nothing: the game's 28 functions and the boot executable's 25 match.

The boot executable's last two, `InputBothButtons` and `InputInit`,
were 1 instruction off with 2.91.66, both a constant taken from a register
that already holds it (the second call's 0 copied from `$a0` to `$a1`;
the 1 for `gInputReady` copied from `$v0`). A variable for the zero, a
`ret` for the 1, a loop, an inline helper, 2.91.66's optimisation flags and
an hour of the permuter each changed nothing; Sony's GNU toolchain gave
both copies but its `$at` addresses, its own epilogue and the load delay's
`nop` before the label. With 2.8.1 and maspsx (below) the plain C matches
as written:

```c
p = InputButtons(1, 0);
bits = 0;
if (p != 0) bits = *p;
bits <<= 16;
p = InputButtons(0, 0);
if (p != 0) bits |= *p;
return bits;
```

and `if (InputStart(a, n) == 0) return 0; gInputLastPads =
InputFindPads(); gInputReady = 1; return 1;` (the game's `InputInit`).
They're in `paddig.c` and `padquit.c`, after and before the function next
to them by address.

## The boot executable's copy: GCC 2.8.1

The other 15 boot functions were redrafted from the asm and the game's
matched C. Looking for the compiler on the smallest first:

- `InputPortBuf` (the game's `InputPortBuf`, the same C): plain 2.91.66
  holds the started flag in `$v1` and copies `$a0` to `$a1`; it matches
  with 2.91.66 only given `-fno-schedule-insns2` (2.91.66's local
  allocation changes with the second scheduling pass: the `.lreg` dumps
  differ, nothing before), and 2.95.2 does the same. Sony's GNU toolchain
  branches to one shared `return 0`.
- `InputFindPads` (`InputFindPads`): with 2.91.66 it also needed
  `-fno-gcse` and `-fno-strength-reduce`, and `t->type[i]` written as
  `((PadTypes *)((char *)t + i))->type[0]` (the original keeps `&t` in a
  register and the 4 in the `sb`; 2.91.66 folds `t + 4` into the symbol
  for every other form).
- `InputSetAnalogScale` and the next two: one pointer with the four stores at
  offsets; 2.91.66 with strength reduction makes a pointer per field.
- `InputCheckPort` (`InputCheckPort`): the store of the type before the load
  of the status; 2.91.66 moves the load up (its alias analysis tells the
  two globals apart).

That made 6 match with 2.91.66 and four flags (and no first scheduling
pass for `InputCheckPort`), but the functions that call others need the
second pass for their prologues, so no one set fitted. Then #1211 brought
GCC 2.8.1 (`tools/gcc-2.8.1-psx`, for the heap): the game's C for all of
them matches with it as written, the six above included, and so do the
eight boot functions that matched before (`InputSetMainMode`, which needed
Sony's GNU toolchain, too), but `padcom.c`'s wrappers. So the whole copy
(`INPUT_281`) is built with 2.8.1, `-G0`, signed char and maspsx (2.8.1's
cc1 with Sony's `as` instead puts `InputAnalogEvents`'s load `nop` before its
loop's label).

What differs from the game's C:

- `InputDigitalEvents`, `InputAnalogEvents` (the game's have a fourth, a test flag)
  take no test flag: `InputPoll` calls them with three arguments, its
  `$a3` left holding a `%hi` (with a fourth argument 2.8.1 sets `$a3`, and
  the frame's poll is 15 off). Without the flag, the `!test` branches are
  the code. They read the handler's table into a local before testing the
  buttons' word (`tbl = h->dig;` before `if (b != 0)`), mask the port
  before reading the word, and set `ev.val` before updating the port's
  buttons; `InputAnalogEvents`'s `old` is an `unsigned short` and its xors
  are `old ^ a->buttons`.
- `InputDigitalRelease`, `InputAnalogRelease` (`InputDigitalRelease`, `InputAnalogRelease`):
  the handler's table in a local too (`tbl = h->dig`), and the port's word
  read in place (`gInputDigital[port]`) after `port &= 0xF`, no `old` (the
  permuter found it on `InputDigitalRelease`).
- `InputButtons` (`InputButtons`): `if (type == 4) ok = flags & 4;
  else return 0;` for the digital case (the game's `if (type != 4) return
  0;` puts the `return 0` elsewhere).
- `InputStart` (`InputStart` without the memory cards): the loop's
  bound 2 in a variable (`ports = 2; for (i = 0; i < ports; i++)`), which
  the original keeps in `$s3`.
- `InputPoll` (`InputPoll`): the game's C with #1212's second
  `PadTypes` at `gInputToldTypes`, and the three-argument calls above.
