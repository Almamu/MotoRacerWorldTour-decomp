# #97: the developers' pad layer among the PsyQ libraries

What `make sdk` couldn't place after libgte's `PATCHGTE` (game 9, boot 25
functions) and libcard's `END` (game 19) turned out not to be Sony's code
but the developers' pad and memory card layer (docs/libraries.md, "input").
No SDK object is close because there is none: the game's code calls it.

## Compiler

Tried on the game's `func_800AE800`, `func_800AE8A8` and `func_800AEA30`:
GCC 2.91.66 with `-G0` and maspsx came out a few instructions off at once,
2.95.2 and Sony's GNU toolchain (cygnus-2.7.2 cc1 with binutils 2.8's `as`,
either cc1) 20 to 40 off. The status bytes are read with `lb`, so signed
char (the boot executable's `-fsigned-char`). Exceptions, matching only
with Sony's GNU toolchain: the one-line wrappers of `PadStartCom` and
`PadStopCom` in both executables (2.91.66, or 2.91.66 with
`-fno-delayed-branch`, has `lw $ra; nop; jr; addiu $sp`, the original
`lw $ra; addiu $sp; jr; nop`), and the boot executable's `func_8013E90C`
(the same C with 2.91.66 saves `$s0`-`$s3` in another order).

`make sdk` only links C that's a module (its own object, `tools/psyq_link.py`),
so the code is in modules under `lib/psyq/<target>/input/`, built with
`MODULE_GCC` (new in the Makefile).

## What made them match

- Globals indexed as arrays in place, not through a pointer: the game's
  `func_800AE800` reads `D_800DE358.port[p]` twice (a pointer kept in a
  register schedules `sll` before the address's `lui`/`addiu`);
  `func_800AEA30` returns `&D_800DE33C[p]` after testing
  `D_800DE33C[p].status` (testing through a local swaps `$v0` and `$v1`, or
  loses the copy of `$a0` into `$a1`).
- `func_800AE964` matches only with the struct and both arrays in locals
  (`t = &D_800DE340; type = t->type; buf = D_800DE2F8;`, then
  `type[p]`, `buf[p]`).
- `func_800AEBF0`, `func_800AEC38`: early `return 0` on the failed test, the
  work after it.
- `func_800AEAA0`'s copy of the two port numbers is a struct assignment
  (`lw`/`lw`/`sw`/`sw`).
- lib_04's: loops indexing the handler's tables (`h->dig[i]`) from `i = 0`
  before a do-while; `ev.val = 0` before the `&= ~mask` update
  (`func_800AF608`, `func_800AFA24`); `base = D_800DE2F8; p = &base[port];`
  (`func_800B0264`, `func_800B031C`); `func_800AFB98` clears
  `D_800C3C68[i]` before `D_800C3C6C[i]` (a comparison that ignores
  relocations doesn't see the two swapped; the build does).
- `func_800B01A0` (`padtypes.c`): the type tests leave a flag that one
  `if (!ok) return 0` tests (`ok = flags & 4` for a digital pad, and
  `type == 4 && (ok = flags & 4)` and so on for the analog types, so a set
  flag jumps straight past the test); `if (p == 0) return 0` first. Its
  last two instructions (`nor $a1, $a1, $a0`) need the two bytes in
  locals, the high one already shifted: `hi = data[1] << 8; lo = data[0];
  D_800DE418 = ~(hi | lo);` (`~(data[0] | data[1] << 8)`, a `u16`
  temporary, `^ 0xFFFF`, `~(a + b)` and a local pointer to the data all
  give `nor $a0, $a0, $a1`).
- `func_800AF3A8`, `func_800AF700` (`padana.c`, `padrel.c`: the digital
  and analog buttons' events to a handler's callbacks): the loop has three
  variables, the mask pointer (the exit test), the callback pointer and an
  offset `i * 4` that only the path without a callback uses. Indexing
  everything with `i` keeps `&D_800C3BC4` in a register and the offset for
  the callbacks (119 off); what matches is a local for the table,
  `tbl = h->dig;` set inside `if (!test) { ... }` before the call of the
  handler's own callback (set before the loop, the `addiu` lands one slot
  off; set before the `if`, 33 off). Around it: `if (b != 0) { ... } else
  D_800DE410 = ...;`, `if (!test) { if (tbl[i] != 0) { ... } else { ... }
  } else ...` in the loop, and `ret = 1; if (D_800C3BB8) break;` after
  each of the three calls (in `func_800AF700` a `goto` to the final
  `return ret`, past the axes' calls). `func_800AF700` needs `int old`
  (with `unsigned short old` its `xor`s take their operands the other way
  round) and `ev.port = port` last among the event's fields.
- `func_800AFD38` (`padpoll.c`, the frame's poll): the types the handlers
  were last told aren't a plain array at `D_800DE36C` but `type[]` of a
  second `PadTypes` at `D_800DE368` (the boot executable's copy reads them
  as `0x4(D_801CE6E8)`, next to `0x4(D_801CE6C0)` for `D_800DE340`'s). With
  the array, `&D_800DE36C[i]` (a symbol alone) isn't a loop variable and the
  loop is 51 off; with `D_800DE368.type[i]` (a symbol plus 4) it is, and is
  spilled, as in the original. The current types and states are
  `D_800DE340.type[i]` and `.state[i]` (`&state[i]` from `&type[i] + 4`);
  making the other two one struct with them puts the old types at
  `&type[i] + 0x28` instead of their own `lui`. `D_800DE368` has no label of
  splat's, so it's defined in `linker/langimg/undefined_syms_manual.txt`;
  `pad.c`'s `func_800AE8A8` clears it the same way and still matches.

## What's left

Game: nothing.

Boot executable: 2 functions. `func_8013ED84` (the second
call passes `$a0`'s zero copied to `$a1`) and `func_8013F188` (the 1 for
`D_801BFE3C` copied from `$v0`) are 1 instruction off, both a constant
taken from a register that already holds it, as a later reload pass would
(`p = func_8013ECC8(1, 0); bits = 0; if (p) bits = *p; bits <<= 16; ...`
and `D_801CE778 = func_8013EB30(); return D_801BFE3C = 1;`). A variable
for the zero, a `ret` for the 1, a loop, an inline helper and 2.91.66's
optimisation flags (`-O3`, `-g`, `-fno-gcse`, `-fno-regmove`,
`-fno-expensive-optimizations` and others) change nothing; Sony's GNU
toolchain gives both copies but `$at` addresses and its own epilogue in
`func_8013F188`, and the load delay's `nop` before the label instead of
after it in `func_8013ED84`; cygnus-2.7.2 or 2.7.2 with maspsx is a few
instructions off. The permuter (about an hour each) found nothing for
`func_8013F188`, and for `func_8013ED84` only a zero in a variable set in
the `if (p != 0)` branch alone (uninitialised otherwise), which copies it;
setting it on both paths, or before the `if`, makes it a constant again. Both were tried with 2.91.66 only: the rest of the
boot executable's copy matched with GCC 2.8.1 and maspsx (below), whose
symptoms these are (a constant from a register, the `nop` after the label),
so they're the first thing to try with it.

## The boot executable's copy: GCC 2.8.1

The other 15 boot functions were redrafted from the asm and the game's
matched C. Looking for the compiler on the smallest first:

- `func_8013EC5C` (the game's `func_800AEA30`, the same C): plain 2.91.66
  holds the started flag in `$v1` and copies `$a0` to `$a1`; it matches
  with 2.91.66 only given `-fno-schedule-insns2` (2.91.66's local
  allocation changes with the second scheduling pass: the `.lreg` dumps
  differ, nothing before), and 2.95.2 does the same. Sony's GNU toolchain
  branches to one shared `return 0`.
- `func_8013EB30` (`func_800AE8A8`): with 2.91.66 it also needed
  `-fno-gcse` and `-fno-strength-reduce`, and `t->type[i]` written as
  `((PadTypes *)((char *)t + i))->type[0]` (the original keeps `&t` in a
  register and the 4 in the `sb`; 2.91.66 folds `t + 4` into the symbol
  for every other form).
- `func_8013EDE4` and the next two: one pointer with the four stores at
  offsets; 2.91.66 with strength reduction makes a pointer per field.
- `func_8013EBF4` (`func_800AE964`): the store of the type before the load
  of the status; 2.91.66 moves the load up (its alias analysis tells the
  two globals apart).

That made 6 match with 2.91.66 and four flags (and no first scheduling
pass for `func_8013EBF4`), but the functions that call others need the
second pass for their prologues, so no one set fitted. Then #1211 brought
GCC 2.8.1 (`tools/gcc-2.8.1-psx`, for the heap): the game's C for all of
them matches with it as written, the six above included, and so do the
eight boot functions that matched before (`func_8013E90C`, which needed
Sony's GNU toolchain, too), but `padcom.c`'s wrappers. So the whole copy
(`INPUT_281`) is built with 2.8.1, `-G0`, signed char and maspsx (2.8.1's
cc1 with Sony's `as` instead puts `func_8013F4E0`'s load `nop` before its
loop's label).

What differs from the game's C:

- `func_8013F204`, `func_8013F4E0` (`func_800AF3A8`, `func_800AF700`)
  take no test flag: `func_8013FA3C` calls them with three arguments, its
  `$a3` left holding a `%hi` (with a fourth argument 2.8.1 sets `$a3`, and
  the frame's poll is 15 off). Without the flag, the `!test` branches are
  the code. They read the handler's table into a local before testing the
  buttons' word (`tbl = h->dig;` before `if (b != 0)`), mask the port
  before reading the word, and set `ev.val` before updating the port's
  buttons; `func_8013F4E0`'s `old` is an `unsigned short` and its xors
  are `old ^ a->buttons`.
- `func_8013F3F0`, `func_8013F7A0` (`func_800AF608`, `func_800AFA24`):
  the handler's table in a local too (`tbl = h->dig`), and the port's word
  read in place (`D_801BFE40[port]`) after `port &= 0xF`, no `old` (the
  permuter found it on `func_8013F3F0`).
- `func_8013ECC8` (`func_800B01A0`): `if (type == 4) ok = flags & 4;
  else return 0;` for the digital case (the game's `if (type != 4) return
  0;` puts the `return 0` elsewhere).
- `func_8013E9A8` (`func_800AEAA0` without the memory cards): the loop's
  bound 2 in a variable (`ports = 2; for (i = 0; i < ports; i++)`), which
  the original keeps in `$s3`.
- `func_8013FA3C` (`func_800AFD38`): the game's C with #1212's second
  `PadTypes` at `D_801CE6E8`, and the three-argument calls above.
