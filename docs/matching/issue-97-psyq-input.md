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

## What's left

Game:

- `func_800B01A0`: 2 instructions, `D_800DE418 = ~(data[0] | data[1] << 8)`
  gives `nor $a0, $a0, $a1` where the original has `nor $a1, $a1, $a0`.
  Swapping the operands, a `u16` temporary, `^ 0xFFFF` and `~a & ~b` change
  nothing. A permuter candidate.
- `func_800AF3A8`, `func_800AF700` (the digital and analog buttons'
  events to a handler's callbacks): the shape is right, but the original
  keeps two loop variables (the mask pointer, and an offset `i * 4` that
  only the path without a callback uses) and has the three callback paths
  share one test of `D_800C3BB8`.
- `func_800AFD38` (the frame's poll): `&D_800DE36C[i]` is a loop variable
  spilled to the stack, and `&D_800DE348[i]` is computed from
  `&D_800DE344[i] + 4`, which suggests one struct at `D_800DE340`; two struct
  layouts tried didn't get closer.

Boot executable: 17 functions, drafted in C. `func_8013ED84` (the second
call passes `$a0`'s zero copied to `$a1`) and `func_8013F188` (the 1 for
`D_801BFE3C` copied from `$v0`) are 1 instruction off; `func_8013EC5C`,
`func_8013EBF4` and `func_8013EB30` hold the started flag in `$v0` where
this gives `$v1` (the game's copies match with `$v1`), which suggests
another build of the library; the three per-port setters (`func_8013EDE4`
and the next two) walk one pointer with offsets where 2.91.66 makes four;
the event functions are far off.
