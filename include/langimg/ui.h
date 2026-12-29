#ifndef LANGIMG_UI_H
#define LANGIMG_UI_H

#include "common.h"
#include "langimg/frame.h"
#include "langimg/vrm.h"
#include "psyq.h"

// A 2D item: a flat or gouraud quad, or a sprite
struct UiItem {
  int kind; // 0 flat quad, 1 gouraud quad, 2 sprite
  short x;
  short y;
  int color;  // 0x08: and the first corner's
  short semi; // 0x0C: semi-transparency mode + 1; 0 opaque
  short done; // 0x0E: (sprites) the texture resolved
  union {
    struct {
      short w;
      short h;
    } size; // quads
    int id; // sprites: the texture's block, then its address
    VrmTexture *tex;
  };
  int color1; // 0x14: the other corners' (gouraud)
  int color3;
  int color2;
};

// A list of 2D items (a Cobjet's primitive of kind 2)
struct UiList {
  UiItem **items;
  int w;
  int h;
  int count;

  // Drawn at (x, y), aligned by align (0x10 centred, 0x20 right; 0x100
  // middle, 0x200 bottom), at the ordering table's entry 1
  void Draw(int x, int y, int align);
  // Its sprites' textures resolved once (their blocks become addresses)
  void Resolve();
};

// Links packet p in at ordering table entry ot: p takes the entry's link
// (24 bits), the entry then points at p. Hand-written: its loads and stores
// are lwl/swl on the links' 3 bytes.
#define ADD_PRIM(ot, p)                                                        \
  do {                                                                         \
    u_long _l, _p;                                                             \
    __asm__ volatile(                                                          \
        "lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)"     \
        : "=&r"(_l), "=&r"(_p)                                                 \
        : "r"(ot), "r"(p));                                                    \
  } while (0)
// The same as a statement expression. GCC counts a do { } while (0) as a loop,
// which makes the entry's operands weigh more for the register allocator: in
// chunk_52b's mesh loops the ordering table took the depth limit's register
// through ADD_PRIM (ModelDrawF3).
#define ADD_PRIM_E(ot, p)                                                      \
  ({                                                                           \
    u_long _l, _p;                                                             \
    __asm__ volatile(                                                          \
        "lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)"     \
        : "=&r"(_l), "=&r"(_p)                                                 \
        : "r"(ot), "r"(p));                                                    \
  })

// ADD_PRIM with a third, unused scratch output (no instruction): the
// original's links of the outline and the box have their two temporaries one
// register up from the lowest free ones (its $a2/$a0 and $a1/$a0 for our
// $a0/$v1), as if one more value were live across the asm; the unused output
// takes that register (StartLightsDraw, group D52, 22 to 10 aligned with the
// side's link too, which no longer needs it once the colour table has its size)
#define ADD_PRIM_X(ot, p)                                                      \
  do {                                                                         \
    u_long _l, _p, _x;                                                         \
    __asm__ volatile(                                                          \
        "lwl %0, 2(%3)\n\tsll %1, %4, 8\n\tswl %0, 2(%4)\n\tswl %1, 2(%3)"     \
        : "=&r"(_l), "=&r"(_p), "=&r"(_x)                                      \
        : "r"(ot), "r"(p));                                                    \
  } while (0)
#define ADD_PRIM_X_E(ot, p)                                                    \
  ({                                                                           \
    u_long _l, _p, _x;                                                         \
    __asm__ volatile(                                                          \
        "lwl %0, 2(%3)\n\tsll %1, %4, 8\n\tswl %0, 2(%4)\n\tswl %1, 2(%3)"     \
        : "=&r"(_l), "=&r"(_p), "=&r"(_x)                                      \
        : "r"(ot), "r"(p));                                                    \
  })

#define XY(x, y) (((x) & 0xFFFF) | ((y) << 16))
// The ordering table entry z, or the last one
#define OT_Z(z) ((z) < gOtBuffer->m_len ? (z) : gOtBuffer->m_len - 1)

extern "C" {
// The texture slots' textures (gVrmTable's ids), declared as the first
// entry: BackdropFace::SetTexturePage reads it by bytes from there
// (uilist.cpp)
extern int gFaceTextures;
}

#endif
