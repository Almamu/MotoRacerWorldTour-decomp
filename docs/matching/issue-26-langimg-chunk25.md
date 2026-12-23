# The game's chunk_25: a list of six, a class keeping five globals (#26)

A list of six 20-byte entries, each with a flags word of bitfields (a
20-bit key at bit 12 and six 2-bit fields), added to and searched; a
class that saves five globals in its fields and sets them back before
its calls; an object holding eight 0x50-byte items, claimed and set up
from varargs by kind; and their constructors and destructor. One file,
`src/langimg/chunk_25.cpp`, 0x8004316C-0x800452BC.

25 functions: 24 match, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **Bitfields cleared in three stores.** `func_800449A8` resets each
  entry's flags with three stores: two fields at a time, one, then two;
  the statements in that grouping (with the entry's other fields set
  between them) matched.
- **Loops that aren't rotated.** `func_80045168` searches its eight items
  with the bound tested at the top and the result at the bottom: `while
  (!t) { if (i >= 8) break; ... }` (the result known 0 on entry, so GCC
  drops the first test). Its varargs list is read with a `goto` loop
  after the array's address taken into a local (the original hoists it).
- **An empty `case 0`** makes the item's kinds a jump table from 0.

## Second pass

- `func_80045168`: the list's index as a byte offset (`(char *)q + (n << 2)`); the word after its jump table, which its `.s` carried, spelled out in `.rodata` (`D_800B74B0`).
- `func_80044C80`: the found entry returned out of line (`goto found`), the counter set before the pointer.
- `func_80044BF8`: the search with its test at the top (a `goto`), the pointer set right after the count.
- `func_80044D0C`: `func_8001687C` declared as defined, without arguments (passing `k` kept it in another register).

## The functions

| Function | State | Notes |
|---|---|---|
| `func_8004316C` | asm | 1551 instructions |
| `func_800449A8` | matches | the list reset |
| `func_80044A14` | matches | an entry added |
| `func_80044AFC` | matches | entries searched |
| `func_80044BF8`, `func_80044C80` | match | entries searched |
| `func_80044B88`, `func_80044C54` | match | the next entry, the current one |
| `func_80044CBC`, `func_80044F34` | match | return 1 |
| `func_80044CC4` | matches | the class's constructor |
| `func_80044D0C` | matches | the globals cleared, then the base's calls |
| `func_80044D70` to `func_80044ED8` | match | the five globals cleared or set back, around the base's calls |
| `func_80044F3C`, `func_80044F9C`, `func_80044FC8` | match | a message formatted through a `va_list` |
| `func_80044FE8`, `func_8004506C`, `func_80045154` | match | the items' constructor and destructor, an item's |
| `func_800450C0` | matches | the timer's tick and the frame's time |
| `func_80045168` | matches | an item claimed and set up from varargs |

## Near-misses pass

- `func_80044CC4` and `func_800450C0` match: both matched with
  `-mno-split-addresses`, which the chunk can't take (it shortens the
  matched `func_80045168`), so the one symbol each needs as an `la` is
  declared small instead (`extern int D_800C55E8;` and `extern int
  D_800D60E8;`, used through `&`), each used only in that function.

## Group 2, wave 2

`func_80044AFC` (the first entry from `i` on that is on and set) matches
with the count read from the list each time, `l->m_80`, in the range test
and the loop's: with the count in a local GCC copied the list and the
result into other registers first (33 of 35 off). The permuter found it;
every one of its 28 zero-score results read the field in the loop.

`func_80044A14` (an entry added) matches too. The original stores the
entry's packed word three times: after its first three fields, after the
fourth, and at the end. GCC drops a store to the word when the next
bitfield's store follows with nothing between; the plain fields' stores
written between them keep it: `m_00`, then three bitfields, `m_04 = b`,
the flag from `b`, `m_0C = c`, then the last three. A script trying the
two plain stores at every place (90 orders) found the one.
