# The game's chunk_74: strings, times, CRC-32, overlays (#75)

The game's small library: case-insensitive compares through a folding
table, `strupr` and `strlwr`, number and time formatting, a small
`vsprintf`, a frame timer object, CRC-32, two relocation passes, an
overlay loader, cheat-code sequences, and hand-written decoders. One
file, `src/langimg/chunk_74.cpp`, 0x800A54F0-0x800A7084.

43 functions: 36 match, 6 are hand-written (they stay asm), 1 is
parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, and no
small globals.

## Hand-written

`config/langimg/handwritten.txt` (new) lists the game's hand-written
functions, which count as done: `func_800A6A4C` (a table into the scratchpad), `func_800A6A98`,
`func_800A6BD8` and `func_800A6D54` (a bitstream decoder in pieces that
jump into each other), `func_800A6FA0` (a 64-bit multiply and divide),
`func_800A7034` (a call on a stack in the scratchpad). Each has
instructions GCC doesn't emit (`neg`, `add`, `addi`) or handles `$sp` and
`$ra` itself.

## Notes

- **Signed strings.** `char` is unsigned with this compiler; the string
  functions test characters with `lb`, so their strings are `s8 *`.
- **The folding table read again.** `stricmp` (`func_800A60AC`) keeps
  pointers to both folded characters and loads them again for the
  result; `strnicmp` (`func_800A6100`) matched with its character a
  `short` (the permuter).
- **Callees' return types again.** `func_800A6788` matched once
  `func_800A22B0` (which passes on its callee's result) was declared
  `int`; `func_800A6650`'s two virtual calls are declared returning `int`,
  one taking only `this`.
- **Masks that store twice.** The timer object's word at 0x3C is a 30-bit
  time and a 2-bit flag. Its constructor clears the time and sets the
  flag with two masked writes, each stored; as bitfields, GCC made one
  store. The order (`m_38` between the two) came from the permuter.
- **Relocations.** `func_800A54F8` adds a base to the words at a list of
  offsets; `func_800A658C` handles four kinds (a word, a `%hi`, a `%lo`, a
  jump's target), its cases laid out in source order and the next entry
  read through a temporary. The overlay loader `func_800A6650` loads a
  file, relocates its code, flushes the cache and calls it.
- **Divisions by 10 with `div`.** The `itoa`s divide with a `div`
  instruction where GCC would multiply: the divisor was a variable
  (`int base = 10`). The originals also reload it each time round; three
  functions stay parked on that.

## The functions

| Function | State | Notes |
|---|---|---|
| `func_800A54F0` | matches | empty |
| `func_800A54F8` | matches | words relocated by a base |
| `func_800A5530` | matches | a module loaded and linked: its exports, relocations, imports by name, entry points |
| `func_800A57E4`, `func_800A5888` | match | the timer object's constructor and deleting destructor |
| `func_800A58B0` | matches | a counter advanced by `m_150 * 64 / 1000` of the game object, and returned |
| `func_800A5908`, `func_800A594C` | match | the timer's reset and start |
| `func_800A59D4` | matches | the timer each frame |
| `func_800A5BB8`, `func_800A5CBC` | match | the frame's length, a pause flag |
| `func_800A5CD0` | matches | milliseconds as minutes, seconds, hundredths |
| `func_800A5D2C`, `func_800A5D68` | match | the global timer's reference count |
| `func_800A5DA4` | matches | an empty function taking `...` |
| `func_800A5DBC`, `func_800A5ED0` | match | times as text |
| `func_800A5F90`, `func_800A6000` | match | `itoa`, plain and padded |
| `func_800A60AC`, `func_800A6100` | match | `stricmp`, `strnicmp` |
| `func_800A6168` | matches | `vsprintf` (`%d`, `%s`, widths) (group 5, wave 2) |
| `func_800A6344`, `func_800A638C` | match | `strupr`, `strlwr` |
| `func_800A63D4`, `func_800A63DC` | match | empty |
| `func_800A63E4` | matches | a halfword's bytes swapped |
| `func_800A63FC` | matches | the CRC table copied to the scratchpad |
| `func_800A6448`, `func_800A645C` | match | the CRC table set, CRC-32 |
| `func_800A658C` | matches | code relocation |
| `func_800A6650` | matches | an overlay run |
| `func_800A6788`, `func_800A67E8`, `func_800A6818` | match | small wrappers around `func_800A22B0`, `func_800A2290` and `func_800151F0` |
| `func_800A6850` | matches | a value scaled one of two ways by a flag |
| `func_800A68BC` | matches | cheat-code sequences (Group 5, wave 4j) |
| `func_800A6A4C`, `func_800A6A98`, `func_800A6BD8`, `func_800A6D54`, `func_800A6FA0`, `func_800A7034` | hand-written | |

## Second pass

- `func_800A63FC` is C after all (it is off `config/langimg/handwritten.txt`):
  the 8-byte frame is a local whose address is the stack's (`if (((int)&here
  >> 16) != 0x1800)`), and the copy a `for (i = 255; i != -1; i--)` loop.

## Inline helpers and small symbols

- `func_800A59D4` (the timer each frame) matches: the four frames' lengths
  summed by index (`o->m_24 += q[i]`) instead of a walking pointer, which
  gave the original's two registers, and the frame's slot stored through
  its byte offset (`*(int *)((u8 *)q + (o->m_38 << 2))`), which adds the
  base first as the original does.

## The `$fp` pass

`func_800A5530` matches: a module loaded (`func_800A06AC`), its magic
checked, its exports given out (address and size), its relocations done
(`func_800A54F8`), its imports looked up by name in the caller's table
(0x24 bytes each, the value at 0x20), its entry points given out (or 0
for -1) and the file shrunk to its code (`func_800B5730`). What it took:
the first loops' counter apart from the others' (it's in `$a2`, not a
saved register), `ok` declared before the base, the spilled sizes in the
original's slots by their declaration order (the imports' count first,
then the size, then the buffer), the imports indexed (`imp[i]`, strength
reduced to the original's pointer) and the tail nested in `if (ok)`.

## Group 5

The divisions by 10 (and 60000 and 1000) are `asm` statements, as
chunk_67's: `DIV74`/`DIVU74` for the divide, `MFLO74` and `MFHI74` for
each result. What the original showed:
- the divisor reloaded each time round (`addiu $t0, $zero, 10` before each
  `div`): an `asm` operand `"r"(10)` is a constant GCC loads into a
  register for each use; a C `/` by a constant became a multiply, by a
  variable kept it in a register;
- work between the `mflo` and the `mfhi` (`mflo $t0; sw $t0, 0($a1); mfhi
  $a0`), which GCC can't schedule into a C division's single insn.

`func_800A5CD0`, `func_800A5F90` and `func_800A6000` match with them, plus
the counter declared before the buffer's pointer (`int i = 15; char *p =
&buf[15];`, their registers), the `-1` test as `if (ms != (u32)-1) { ...
return 1; } return 0;` (the `return 0` laid out first) and `func_800A6000`'s
width clamped with `if (width > i) width = i;` (the original compares with
the counter's register, 31 at that point).

`func_800A6168` (`vsprintf`) is one instruction off now, from 104: with
`DIV74` the divisor goes to `$s0` as in the original, the conversions as a
`switch` hoist the six character constants in the original's order (`'s'`
before `'-'`), and `pad = ' '` before the `'%'` test. Left: the `"0"` flag's
`if`/`else` (`skip = 1; pad = '0';` or `skip = 0;`), whose test's delay slot
the original fills from the `"0"` side, keeping a `j` with `pad = '0'` in its
slot; GCC fills it from the `else` (`skip = 0`) and drops the jump. A
15-minute permuter run found only changes that move `va_arg`s.

## Group 5, wave 2

`func_800A6168` (`vsprintf`) matches. The `"0"` flag is `skip = 1; if (*fmt
== '0') pad = '0'; else skip = 0;`: the test's delay slot then takes `skip =
1` and a `j` with `pad = '0'` in its slot jumps over the `else`, as in the
original. That change moved the digits' reverse copy, whose store came after
the pointer's decrement; as `for (p--; *p; p--) *d++ = *p;` (the decrement
after the store, not `*d++ = *p--`) it's the original's again.

## Group 5, wave 4j

`func_800A68BC` (the cheat-code sequences) matched, from 94 of 100 off:
the entries indexed (`s[i].m_00`, not `s->m_00` with `s++` in the loop),
so the loop pass keeps a pointer to each field as the original (13 off);
`r = -1` declared before `best = 0` (11); and the advanced step `s[i].m_00
+ 1` in `c`, not `p` (the original gives it the register `c` had, 0).

## Group 5q: the hand-written ones checked again

- The six stay hand-written: `func_800A6A4C` steps with `addi` and
  `neg`s a value; `func_800A6A98`, `func_800A6BD8` and `func_800A6D54`
  make a 4-byte frame with `addi $sp` and keep thirteen values in
  registers including `$ra`; `func_800A6FA0` has `neg`, `add`, `addi` and
  a `j` to the next instruction; `func_800A7034` saves `$ra` and `$sp` in
  a global and runs its callee on a stack in the scratchpad. None is GCC
  output.
