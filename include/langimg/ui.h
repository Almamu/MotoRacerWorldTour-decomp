#ifndef LANGIMG_UI_H
#define LANGIMG_UI_H

#include "common.h"
#include "psyq.h"
#include "langimg/frame.h"

#ifdef __cplusplus
extern "C" {
#endif

// A sprite's texture: the UVs, CLUT and texture page of a textured quad
struct UiTexture {
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u16 tpage;
    u8 u2, v2;
    u16 pad0;
    u8 u3, v3;
    u16 pad1;
};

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
        UiTexture *tex;
    };
    int color1; // 0x14: the other corners' (gouraud)
    int color3;
    int color2;
};

struct UiList {
    UiItem **items;
    int w;
    int h;
    int count;
};

// Links packet p in at ordering table entry ot: p takes the entry's link
// (24 bits), the entry then points at p. Hand-written: its loads and stores
// are lwl/swl on the links' 3 bytes.
#define ADD_PRIM(ot, p) \
    do { \
        u_long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
// The same as a statement expression. GCC counts a do { } while (0) as a loop, which makes
// the entry's operands weigh more for the register allocator: in chunk_52b's mesh loops the
// ordering table took the depth limit's register through ADD_PRIM (func_8007A6C4).
#define ADD_PRIM_E(ot, p) \
    ({ \
        u_long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

#define XY(x, y) (((x) & 0xFFFF) | ((y) << 16))
// The ordering table entry z, or the last one
#define OT_Z(z) ((z) < gOtBuffer->m_len ? (z) : gOtBuffer->m_len - 1)

void UiListDraw(struct UiList *l, int x, int y, int align);
void UiListResolve(struct UiList *l);

// A model's face (backdrop.h): its texture page set from its slot
struct BackdropFace;
void FaceSetTexturePage(struct BackdropFace *f);
// The texture slots' textures (D_800CC030's ids), declared as the first
// entry: FaceSetTexturePage reads it by bytes from there
extern int gFaceTextures;

#ifdef __cplusplus
}
#endif

#endif
