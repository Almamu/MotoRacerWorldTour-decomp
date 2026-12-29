# The game's chunk_51: buffered objects and their parts (#52)

C++ classes of the race's objects: one with a buffer at 0x28 and a part
at 0x30 (its vtable at 0x68, `_vt.11DisplayBase`), a subclass of it
(`_vt.7Display`) made for mode 6, another with a vtable at 0x34
(`_vt.11CanimVertex`), an object's motion and matrices, a one-slot table with
its users, and stubs. One file, `src/langimg/chunk_51.cpp`,
0x800773E8-0x800792DC.

51 functions: 40 match, 4 are parked, 7 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, eight
small globals (`langimg.chunk_51_*`), as the chunks around it.

## Notes

- **A result set after a call** again (chunk_23): `DisplayBase::BeginFrame`'s
  result is 0 only after the first call, `int ok = f(); int r = 0; if
  (ok) r = ...;`.
- **A field's object read once for two stores.** `DisplayHolder::Open` stores
  two fields through one load of `g->m_04`, then reloads it for the
  virtual call: a local for the stores, `g->m_04` for the call.
- **`short` locals for a narrowing copy.** `PosFromVec_51` copies a
  vector's `long`s into an `SVECTOR` with `lh` loads, all three first:
  `short x = s->vx;` and so on.
- **A matrix transposed in place** (`Camera::SetLook`): three swaps through
  a `short` temporary match the original's six loads and six stores.
- **The one-slot table.** `DisplayTable::DisplayTable`, `DisplayTable::Add` and
  `DisplayTable::Find` loop over an array of one: GCC still emits the loops,
  counting down in the first.
- `Display::Display`, the subclass's constructor, holds an unreachable
  exception-cleanup block (`ThrowStub`, `TerminateStub`) that
  `-fno-exceptions` doesn't emit; it stayed asm (matched later with
  `-fexceptions`, below).

The functions still asm are 46 to 160 instructions:
`CanimVertex::Start`, `CanimVertex::ApplyKey`, `CanimVertex::KeepState`, `CanimVertex::Update`,
`SpriteDraw`, `SpriteDrawScaled`, `CameraDefaults`, `CameraLookAt`,
`CameraSetView`, `DisplayBaseSelectScreen` (the GTE's offsets), `DisplayInit`,
`DisplaySetup`. Parked: `DisplayDefaults` (a reset: the constants'
registers, 6 off) and `CameraSetMotion` (a motion set from a table: the
stack argument's load scheduled earlier, 26 off).

## Second pass

- `CameraLookAt` (an object's matrix turned to face a point) matches.
- `CameraDefaults` (an object's defaults, through chunk_48's matrix and vector inline functions) is parked at 6 off (two constant stores swapped by the scheduler), `CanimVertex::KeepState` (a mesh's points placed) at 5 (the field pointers the loop walks).

## Third pass

- `Display::Defaults` (the settings' defaults) matches: its constants go through
  one variable reused for each (`v = 6; o->m_08 = v; v = 14; ...`). With
  separate constants the scheduler loaded the second before the first's
  store; one variable's reassignments keep each load just before its
  store, in the same register, as the original's.
- `Display::Setup` (the display set up for w by h: two drawing and two
  display buffers, interlaced above 256 lines) matches as written, the
  object's 0x6C to 0x14C now `DRAWENV m_draw[2]` and `DISPENV m_disp[2]`.
  It calls chunk_52's `Display::SetCallbacks` with the object, which that function
  doesn't use.
- `CanimVertex::Start` (still asm) contains the same loop as the parked
  `CanimVertex::KeepState` (the mesh's points), with the same pointers walked.

## Group B, more functions

- **`SpriteDrawScaled`** (a sprite drawn in the text's mode, placed by its
  alignment) is written and parked, 58 off. The branches, the colour words
  (`K | (g << 8) | (b << 16) | r`) and the packet are the original's, with
  the texture page cleared and set in two statements. Left: the two colour
  shifts come in the other order, the fourth UV pair is read later, and
  the ordering table's index is tested as `len < 2` where the original has
  `1 < len`. This texture's fourth UV pair is at 0xA, not `UiTexture`'s 0xC.

## $fp pass

- **`CanimVertex::Update`** (a mesh's points set from its source, rotated and
  normalised when it has an angle) is parked, 4 off. It has one exit
  through a result variable; both sources are read before they're tested;
  the copies go through short locals; the model's point table is read
  before the indices. `VecMulTo` returns `void`, which the permuter
  found (18 to 8 off), and the second loop's last call passes `off` and
  steps it afterwards. Left: the first loop's copy loads x and y into
  `$v0`/`$v1` the other way round, and no declaration or store order fixes
  it.

## Group 3

- **`DisplayBase::SelectScreen`** (the list's current screen made the one drawn to: the
  UI's screen and camera globals set, the GTE's offset to the screen's
  centre, `(x << 16) + (w << 15) + 0x8000`, and its projection distance;
  the screen or 0) matches. The camera is read from the screen before the
  two globals are stored (`Camera *c = s->m_9C; gScreen = s;
  gCamera = c;`); stored straight from `s->m_9C`, GCC loaded it after
  the first store and moved the `0x8000` into the branch's delay slot.
  `Mesh51` now has its source at 0x28 and its vtable at 0x34.
- **`CanimVertex::Start`** (the mesh updated: its points placed from its
  source, or its vtable's entry 4 called, then the base's update) is
  parked, 5 off. Its loop is `CanimVertex::KeepState`'s, with the same difference:
  the original walks the entries' `vy` and `vz` with two pointers and
  stores `vx` at `vy - 2`; GCC keeps the entry pointer for `vx` and one
  for `vz`. The loop pass (`-dL`) reduces the `vy` and `vz` addresses and
  combines `vy` into `vz`; the `out` pointer itself stays, used by the `vx`
  store. Store orders, an index in place of the pointer, and a 15-minute
  permuter run didn't change it.
- **`Camera::Defaults`** (an object's defaults) matches. Its two swapped
  constant stores (0x32 at 0x184, 3 at 0x188) come out in the original's
  order with the stores of 0 at 0x140 and 0x144 between them: `o->m_184 =
  0x32; o->m_140 = 0; o->m_144 = 0; o->m_188 = 3;`. A script trying the
  five constant stores' orders with the zero stores at each place found
  it.

## Second wave, group 3

- **`CanimVertex::Start` and `CanimVertex::KeepState`** (the mesh's points placed) match.
  The output pointer starts at the last entry (not one past it), is
  stepped down before the call, and the copy stores through `out[1]`:
  `out--; SVecSubTo(&r, ...); out[1].vx = x; out[1].vy = y; out[1].vz
  = z;`. With every store at an offset from `out` (8, 10, 12), the loop
  pass no longer keeps `out` itself for the `vx` store: it reduces `vy` and
  `vz` and stores `vx` at `vy - 2`, as the original does.
- **`CanimVertex::ApplyKey`** (a mesh with a source: each point moved by its
  offset through `SVecAddTo` into the model's points, and the source
  point kept in the mesh's) matches, written new. Both sides of its copy
  are read and written one past a stepped pointer: `SVecAddTo(&a,
  ..., from--); out--;` then `from[1]` into `out[1]`. With `from->` and
  `out->` it was 27 off for the same field pointers.
- **`CanimVertex::Update`** matches with `SVecAddTo` called through a `void`
  alias (`SVecAddToV`, `__asm__("SVecAddTo")`): the vector
  helper returns its destination, but this file was built against a
  `void` declaration, and with the pointer return the first loop's copy
  loaded x and y into `$v0`/`$v1` the other way round. Found by a sweep
  flipping each callee's return type in every parked function
  (non-`void` to `void`, `void` to `int`). `CanimVertex::ApplyKey` uses the same
  alias.

## Second wave, group 3, second batch

- **`SpriteDraw`** (a sprite of a texture placed by its alignment, in
  the text's mode and colour, then its texture page; `SpriteDrawScaled`'s
  unscaled sibling) is new and matches. What it took, all of which
  `SpriteDrawScaled` then needed too:
  - the colour words with the 16-bit shift first, `0x66000000 | (c2 <<
    16) | (c1 << 8) | c0` (the other order computes the shifts the other
    way round);
  - the ordering table's index as `int z = 1; if (z >= len) z = len - 1;`
    (the original's `slt` of a 1 in a register; `1 < len ? 1 : ...` is
    folded to `slti len, 2`), linked with `ADD_PRIM_E` (with `ADD_PRIM`'s
    `do`/`while` the index and the length swapped registers);
  - the UV word and the CLUT read into `u16` locals before the packet's
    stores (`uv | (c << 16)`): read in the store, the CLUT was loaded
    first and the parameter `x` kept its register, one instruction short;
  - the texture page's two updates through a `u16 *` (`*tp &= ~0x60; *tp
    |= ...`), which makes GCC read the packet pointer and the page again
    after them, as the original does;
  - the draw mode's packet pointer a new local, not the sprite's `p`.
- **`SpriteDrawScaled`** (parked, 58 off) matches with the same colour order,
  index test and `ADD_PRIM_E`, and its packet's last stores in the
  original's order: the three UV words stored first, then `x1 = x + w -
  1`, the fourth UV word read into a local, the four corners and the
  fourth UV word.
- **`Camera::SetView`** (the object's view matrices: its inverse, its matrix
  with the turned and negated position as translation and its second row
  scaled by the lens at 0x13C and negated, then a copy with the position,
  then the inverse with its second column scaled the other way) is new
  and parked, 104 off (108 before `VecNegTo` was declared `void`,
  the return-type sweep's find), registers only: the original's matrix copies go
  through `$t1`-`$t4` and never `$t0` (GCC's block moves here take
  `$t0`-`$t3`, as `Camera::SetLook`'s do in the original), and the object
  and `&o->m_40` have each other's saved registers. `C51`'s 0x20 to 0x9F
  are now its four matrices.

## Second wave, group 3, third batch

- **`Camera::SetView`** (the object's view matrices, parked at 104 off)
  matches with its last two statements swapped: the inverse's translation
  set, then `gViewMatrix = &o->m_40;`. With the global stored first, every
  register from the first matrix copy on differed (the copies' `$t0`-`$t3`
  for the original's `$t1`-`$t4`, the object and `&o->m_40` swapped): the
  store keeps `&o->m_40` live to the end, and its place decides the
  pseudo's priority. The permuter found it, from the base made with the
  stand-in headers for `MULSHIFT`. `VecNegTo` stays declared `void`
  (6 off without it).
- **`Camera::SetMotion`** (a motion set from a table; parked at 26 off since
  the first wave) matches with the table's word at 9 read into a local
  before the fifth argument's store: `e = src[9]; o->m_154 = i; o->m_140 =
  e;`. Read after it, GCC loaded the stack argument `i` first. The
  permuter found it (three of its outputs, all the same idea).

## Fifth wave, group 4: `-fexceptions`

- **`Display::Display`** matches, as a C++ constructor (`F51c::F51c()`, derived
  from `A51c`, whose constructor and destructor are `DisplayBase::DisplayBase` and
  `DisplayBase::~DisplayBase`) with the chunk built with `-fexceptions`. Its unreachable
  block is egcs's cleanup for a throw from the settings' call
  (`Display::Defaults`): the base destroyed, `__throw` (`ThrowStub`, empty in
  chunk_74) to rethrow, `terminate` (`TerminateStub`) if that throws. The
  exception table is the 8 words at the start of the game's `.text`
  (`text_table`: 0x8007908C to 0x800790A0 cleaned up at 0x800790B0, and
  0x800790B0 to 0x800790C4 at 0x800790C4). No other function of the chunk
  changes with the flag. The Makefile now puts a chunk's CFLAGS after the
  global `-fno-exceptions -fno-rtti`, and `maspsx_plus.py --no-frame-info`
  drops the frame info GCC writes to `.data`
  ([matching_techniques.md](../matching_techniques.md), "Exception cleanups").
