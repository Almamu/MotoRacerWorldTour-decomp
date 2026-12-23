# The game's chunk_07: a pool of linked nodes (#8)

A pool of up to 1600 nodes in 200 slots: each slot a position, a size and
its first node; the nodes linked to each other by their distance in the
array. Then the slots' visibility, a table of random fractions, and the
particles' and slots' drawing. One file, `src/langimg/chunk_07.cpp`,
0x8001F7E4-0x80021154.

24 functions: 18 match, 4 are parked, 2 are still asm.

## The settings

As chunk_06: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks; its one small global is the random table's reference count,
`D_800CA960` (`langimg.chunk_07_*`).

## The types

`Node` (0x38 bytes): `m_next` and `m_prev` at 0x26 and 0x2E are
distances to the linked nodes, `-32000` (`NODE_NONE`) when there's none;
`m_slot` at 0x36, -1 when free. `NodeSlot` (0x18 bytes): a position, a
size, the first node at 0x16. `NodePool`: the nodes, 200 slots, the
nodes' count and two cursors. A handle is the node's index and the
slot's, `(node << 16) | slot`; a handle whose node has moved to another
slot is stale.

## A node's ends

`func_800203A8` (the matrix and width from `func_80020868` and
`func_80020998`) places a node's two ends, `-w/2` and `w/2` on x, by the
matrix (`func_80098768`, then the GTE's `func_8009887C` with the matrix
already set), grows its slot's box to them, turns the previous node's
position towards the new one and stores the angles (`Ang07`, three
shorts at the slot's 0x10). The node's position (0x06, 0x0E, 0x16) and its
direction's x and z bytes (0x1E, 0x1F) are stored last, in 1/32.

Parked at 6 off. What got it there: the slot indexed each time
(`p->m_slots[slot]`, not a pointer), the copies as inlines with locals
(`VecCopy07`) so the two copies of the slot's position load twice, the
second rotation in an inline (`Rot07`) so its address is a temporary,
the previous node's position and the angles read in one group, and `&h`
taken into a pointer local just before the midpoint calls (`Vector3 *ph =
&h;`), which lets the delay slot of the call before them build the
address into `$s7` as the original (it held the `a2` move). Left: the
last copy into `h` swaps `$v0`/`$v1` (its halfword in `$v1`, the
original's `$a1`); a copy through a block of locals, a `short` local for
the first field, and a second pointer to `h` did not change it.

## The functions

| Function | State | Notes |
|---|---|---|
| `func_8001F7E4` | asm | the particles drawn (`rtpt`, `avsz3`, OT links by hand; 314 instructions) |
| `func_8001FCC8` | parked | the particles drawn as lines from their last position: registers, two runs (94 off) |
| `func_8001FEE4` | parked | the frame's queued lines drawn the same way: registers only (69 off) |
| `func_800200E4` to `func_8002034C` | match | a node's links, a slot's first, the pool reset and given memory, a slot emptied, a node taken out |
| `func_800203A8` | matches | a node's ends and its slot's box (wave 2) |
| `func_8002083C` | matches | the node cursor |
| `func_80020868`, `func_80020998` | match | a position added in a new slot, or linked to a handle's |
| `func_80020AB0` | matches | the frame: visibility into the scratchpad, then the draw |
| `func_80020AE4` | parked | the slots' visibility (as chunk_06's `func_8001E118`): registers, loop pointers (25 off) |
| `func_80020C48` | hand-written | the slots drawn as lines (wave 2: `config/langimg/handwritten.txt`) |
| `func_800210B0` | matches | the random table, made by its first user |
| `func_80021138` | matches | a vector to an `SVECTOR` |

- **A copy through an inline.** `func_80020868` copies the position into
  its slot; field by field, or through locals, GCC computes the slot's
  address as `p + (i * 24 + 4)`; the original's `(p + i * 24) + 4` came
  only from an inline (`VecCopy`) taking the slot's vector, with the
  values read into locals first in x, y, z order.
- **A return inside the branch.** `func_80020998` has two copies of the
  return (one jumping to the epilogue): `return handle;` inside the
  successful branch as well as at the end. `handle` itself is the
  result, set to -1 when stale.
- **A wrapped `short` compared as unsigned.** `(u16)++p->m_12CA == 200`
  gives the original's `andi 0xFFFF`; without the cast GCC sign-extends.
- **A `short` index from an `int`.** `func_8002012C` takes an `int` and
  indexes with `n[(short)d]`: the stored halfword is the `int`, the
  multiplication the extended value.
- **Loads first.** `func_80021138` copies three halfwords with all three
  loads before the stores: read into locals.

## Group 1: the particles' lines (`func_8001FCC8`, `func_8001FEE4`)

Both written and parked. `Particles` moved to `include/langimg/particle.h`
(chunk_06 moves them, this chunk draws them), and its first 0x2580 bytes
are a hundred more `Particle`s: the lines queued for the frame
(`m_lines`, only their two positions used), their count at 0x2580
(`m_nlines`). Each is a `LINE_F2` (tag `0x3000000`, code and white
`0x40FFFFFF`): both ends relative to the camera, shifted right by 5,
through `rtpt` (the second end as V1 and V2), `avsz3`, and linked by
hand (`ADD_PRIM`). The particles' version skips the dead ones, links at
the ordering table's entry `z - 50` and counts what it drew in
`m_4B0E`.

- **The translation cleared through one register.** Both set the GTE
  translation to 0 with the 0 in `$s4` (`$s5`), a saved register nothing
  else uses: it's the reload register for an `asm` operand that is a
  constant. Written `GTE_SET_TRANS(0, 0, 0)` (or with a local 0), reload
  needs three registers for the statement and pushes two more saved
  registers that are never used; `GTE_SET_TRANS_0()`, one `"r"(0)` operand
  for the three moves, takes one, and both functions came to the
  original's length.
- **The differences before the shifts.** The original subtracts the
  camera from all six coordinates, then shifts all six: written as six
  locals (`ax = e->m_pos.vx - cx`), then `ax >>= 5` for each. With
  `(e->m_pos.vx - cx) >> 5` in one expression they come out in pairs.
- The camera's matrix is loaded through `$v1` and `$a0`
  (`GTE_SET_ROT_VA`), the GTE's other fixed sequence.
- Left in both: registers. The camera is in `$a3` (the original's
  `$a2`), the matrix's address in `$a1` (`$v0`), the Z scale factors'
  quotients and each line's two ends swapped, the ordering table and its
  limit in each other's registers. The particles' version also sets its
  loop counter at the top of the function in the original.

## Wave 2, group 2: `func_80020C48` is hand-written

`func_80020C48` (the node slots drawn as lines through the GTE) uses
`$s6` as a scratch register: it spills values to `0($sp)` to `0x28($sp)`
and reloads them between uses, restores `$s6` after its last use, and
runs `rtpt` and `avsz3` without the `nop`s GCC's GTE macros put before
them. No compiler wrote that; it's listed in
`config/langimg/handwritten.txt`.

## Wave 2, group 3: `func_800203A8`

Matches, from 6 off: chunk_68's `func_800998D0` (`a - b`) is called
through a `void` declaration (`func_800998D0_void`, an `__asm__` alias),
as chunk_12 calls it. Declared returning its destination, GCC gave the
last copy's loads the other registers. The permuter found it, from a
base made by a script that turns the headers' structs and the chunk's
declarations into plain C (classes become incomplete structs).
