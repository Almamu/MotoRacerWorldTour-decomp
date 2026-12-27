#include "common.h"
#include "langimg/vrm.h"
#include "langimg/cobjet.h"
#include "langimg/ui.h"
#include "langimg/screen.h"
#include "langimg/backdrop.h"
#include "langimg/loading.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-3-langimg-chunk02.md, issue-4-langimg-chunk03.md). */

extern "C" {

// The ordering table entry z, or the last one: z in a variable set again
static inline int OT_Z02(int z) {
    if (z >= gOtBuffer->m_len) {
        z = gOtBuffer->m_len - 1;
    }
    return z;
}

/* The links through ADD_PRIM_E, the sprite's entry clamped in an inline
 * with z in a variable (OT_Z02), the quads' colours before their corners,
 * the mode packet through a pointer of its own
 * (docs/matching/issue-3-langimg-chunk02.md). */
/* Draws a list of 2D items at (x, y), aligned by align (0x10 centred,
 * 0x20 right; 0x100 middle, 0x200 bottom), at the ordering table's
 * entry 1. */
void UiListDraw(UiList *l, int x, int y, int align) {
    int i;

    x += gScreen->x;
    y += gScreen->y;
    switch (align & 0xF0) {
    case 0x10:
        x -= l->w / 2;
        break;
    case 0x20:
        x -= l->w;
        break;
    }
    switch (align & 0xF00) {
    case 0x100:
        y -= l->h / 2;
        break;
    case 0x200:
        y -= l->h;
        break;
    }
    for (i = 0; i < l->count; i++) {
        UiItem *it = l->items[i];

        switch (it->kind) {
        case 0: {
            u_long *p = (u_long *)gPacketNext;
            int x0 = it->x + x;
            int y0 = it->y + y;
            int x1 = x0 + it->size.w;
            int y1 = y0 + it->size.h;
            int abe = (it->semi != 0) << 1;

            p[0] = 0x05000000;
            p[1] = ((abe | 0x28) << 24) | it->color;
            p[2] = XY(x0, y0);
            p[3] = XY(x1, y0);
            p[4] = XY(x0, y1);
            p[5] = XY(x1, y1);
            ADD_PRIM_E(gOt + 1, gPacketNext);
            gPacketNext += 0x18;
            if (abe) {
                p = (u_long *)gPacketNext;
                p[0] = 0x01000000;
                p[1] = 0xE1000200 | (((it->semi - 1) & 3) << 5);
                ADD_PRIM_E(gOt + 1, gPacketNext);
                gPacketNext += 8;
            }
            break;
        }
        case 1: {
            u_long *p = (u_long *)gPacketNext;
            int x0 = it->x + x;
            int y0 = it->y + y;
            int x1 = x0 + it->size.w;
            int y1 = y0 + it->size.h;
            int abe = (it->semi != 0) << 1;

            p[0] = 0x08000000;
            p[1] = ((abe | 0x38) << 24) | it->color;
            p[3] = it->color1;
            p[5] = it->color2;
            p[7] = it->color3;
            p[2] = XY(x0, y0);
            p[4] = XY(x1, y0);
            p[6] = XY(x0, y1);
            p[8] = XY(x1, y1);
            ADD_PRIM_E(gOt + 1, gPacketNext);
            gPacketNext += 0x24;
            if (abe) {
                p = (u_long *)gPacketNext;
                p[0] = 0x01000000;
                p[1] = 0xE1000200 | (((it->semi - 1) & 3) << 5);
                ADD_PRIM_E(gOt + 1, gPacketNext);
                gPacketNext += 8;
            }
            break;
        }
        case 2: {
            u_long *p = (u_long *)gPacketNext;
            int abe = (it->semi != 0) << 1;
            int color = it->color & 0xFFFFFF;
            VrmTexture *t = it->tex;
            int x0 = it->x + x;
            int y0 = it->y + y;
            int w = t->m_u1 - t->m_u0 + 1;
            int h = t->m_v2 - t->m_v0 + 1;

            p[0] = 0x04000000;
            p[1] = color | (abe ? 0x66000000 : 0x64000000);
            p[3] = *(u16 *)t | (t->m_clut << 16);
            p[4] = XY(w, h);
            p[2] = XY(x0, y0);
            ADD_PRIM_E(gOt + OT_Z02(1), gPacketNext);
            gPacketNext += 0x14;
            t->m_tpage &= ~0x60;
            if (abe) {
                t->m_tpage |= ((it->semi - 1) & 3) << 5;
            }
            {
                u_long *q = (u_long *)gPacketNext;

                q[0] = 0x01000000;
                q[1] = 0xE1000200 | (t->m_tpage & 0x1FF);
            }
            ADD_PRIM_E(gOt + OT_Z02(1), gPacketNext);
            gPacketNext += 8;
            break;
        }
        }
    }
}

/* The faces' texture slots' textures (0x800C4900, this file's .data): each
 * slot's own, declared here under a second name, as FaceSetTexturePage reads
 * it through its first entry (ui.h) */
int gFaceTexturesTab[14] __asm__("gFaceTextures") = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
int D_800C4938 = 0; // cobjet.h
// The textures, by id (the start of the game's settings; read with as many
// types as files read it, so not in a header yet)

/* Resolves the type-2 entries of a list once: an id whose block is a
 * "BLKS" becomes an address. */
void UiListResolve(UiList *l) {
    int i;

    for (i = 0; i < l->count; i++) {
        int two = 2;
        int magic = 0x534B4C42;
        int one = 1;
        UiItem *r = l->items[i];

        if (r->kind == two && !r->done) {
            VrmChunk *b = VrmFindChunk(r->id);

            if (b && b->m_tag == magic) {
                r->id = (int)(gVrmData + b->m_offset);
            }
            l->items[i]->done = one;
        }
    }
}

/* Sets a model face's texture page from its slot (m_tpage): none (0xFFFF),
 * the frame not drawn to (0x40), or the slot's texture's, with the face's
 * blend mode (its flags' bits 5-6). */
void FaceSetTexturePage(BackdropFace *f) {
    u16 v = f->m_tpage;
    int flags = f->m_flags;

    if (v == 0xFFFF) {
        return;
    }
    if (v == 0x40) {
        int t = (s8)(gDrawBuffer ^ 1) << 8;

        f->m_tpage = ((t & 0x100) >> 4) | 0x102 | ((t & 0x200) << 2);
    } else if (v < 14) {
        // The table first, so its lui fills the test's delay slot; the slots'
        // table read by bytes from its first entry, so the index's shift
        // comes before its la (docs/matching/issue-3-langimg-chunk02.md)
        VrmTexture **tab = (VrmTexture **)gVrmTable;
        int i = *(int *)((u8 *)&gFaceTextures + (v << 2));
        VrmTexture *e = tab[i];

        if (e) {
            f->m_tpage = e->m_tpage + (flags & 0x60);
        }
    }
}
}
