#include "common.h"
#include "gte.h"
#include "langimg/envmap.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "psyq.h"

/* The drawing code's end (docs/source_files.md; its start is chunk_52a): the
 * double-drawn loops (the old chunk_54c), the lit sprites (the old chunk_54b)
 * and GCC's static initializer, gEnvMap's (was chunk_55's first
 * function). Built with the game's flags and -fno-gcse, which the old chunk_54c
 * needs (chunk_52a changes with it), and -fconserve-space: its .sbss is the
 * environment map and its sentry.
 * (docs/matching/issue-55-langimg-chunk54.md)
 *
 * Each face writes two packets (frame.h's Packet*): the map's textured one at
 * p and the face's own after it at r. p is the cursor through the packets'
 * buffer: it links the map's, then the face's, then steps past both. */

extern "C" {
void ModelDrawG3Env(FaceTriG *f, SVECTOR *v, int n);
void ModelDrawG4Env(FaceQuadG *f, SVECTOR *v, int n);
void ModelDrawGT4Env(FaceQuadG *f, SVECTOR *v, int n);
void ModelDrawF4Env(FaceQuad *f, SVECTOR *v, int n);
void ModelDrawFT4Env(FaceQuad *f, SVECTOR *v, int n);
void ModelDrawGT3Env(FaceTriG *f, SVECTOR *v, int n);
void ModelDrawF3Env(FaceTri *f, SVECTOR *v, int n);
void ModelDrawFT3Env(FaceTri *f, SVECTOR *v, int n);
}

/* A model's flat triangles (POLY_F3), each drawn twice as ModelDrawFT3Env's, a
 * face seen from behind kept when two-sided and its colour halved (plus 0x10
 * in the code byte: semi-transparent) with flag 0x80. */
void ModelDrawF3Env(FaceTri *f, SVECTOR *v, int n) {
  PacketFT3 *p0 = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 15;

  if (used + n * 4 < gPacketSize) {
    PacketFT3 *p = p0;
    int mask = 0x7FC7E000;
    FaceTri *g = f;
    u32 i;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + g->m_p2;
    u16 clut = t->m_clut;
    u16 tp = t->m_tpage + 0x20;

    for (; n != 0; n--) {
      int fl, z, s;
      int k;
      u32 col;
      PacketFT3 *q;
      PacketF3 *r;
      PacketF3 *r2;

      GTE_LDV3(a, b, c);
      f = g;
      g = f + 1;
      GTE_RTPT_B();
      r = (PacketF3 *)(p + 1);
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = c->pad;

        r2 = r;
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv2.h.uv = pc;
      }
      i = g->m_p01;
      k = f->m_flags;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + g->m_p2;
      q = p;
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      col = f->m_colour;
      r->tag = 0x4000000;
      GTE_MFC2(s, 24);
      if (s < 0) {
        if ((k >> 30) & 1) {
          if (k & 0x80) {
            col = (col >> 1) + 0x10000000;
          }
        } else {
          continue;
        }
      }
      r2->rgbc = col;
      GTE_STSXY3(r2, 8, 12, 16);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_AVSZ3();
      {
        int oz;
        int bz;

        p->tag = 0x7000000;
        p->rgbc = 0x26808080;
        bz = (int)((k << 19) & 0xC0000000) >> 25;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        GTE_MFC2(oz, 7);
        z = bz + oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT3 *)r2;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT3 *)(r + 1);
    }
    gPacketNext = (u8 *)p;
  }
}

/* A model's flat quads (POLY_F4), each drawn twice as ModelDrawF3Env's
 * triangles: culled when both halves face away unless two-sided, the colour
 * then halved (semi-transparent) with flag 0x80. */
void ModelDrawF4Env(FaceQuad *f, SVECTOR *v, int n) {
  PacketFT4 *p0 = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + n * 5 < gPacketSize) {
    PacketFT4 *p = p0;
    int mask = 0x7FC7E000;
    FaceQuad *g = f;
    u32 i;
    u32 j;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + (g->m_p23 & 0xFFFF);
    SVECTOR *d = v + (g->m_p23 >> 16);
    u16 clut = t->m_clut;
    u16 tp = t->m_tpage + 0x20;

    for (; n != 0; n--) {
      int fl, z, m, s;
      int k;
      u32 col;
      PacketFT4 *q;
      PacketF4 *r;
      PacketF4 *r2;
      PacketF4 *r3;
      SVECTOR *e;

      GTE_LDV3(a, b, d);
      f = g;
      g = f + 1;
      e = c;
      GTE_RTPT_B();
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = e->pad;
        u16 pd = d->pad;

        q = p;
        r = (PacketF4 *)(p + 1);
        r2 = r;
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv3.h.uv = pc;
        p->uv2.h.uv = pd;
      }
      i = g->m_p01;
      j = g->m_p23;
      k = f->m_flags;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + (j & 0xFFFF);
      d = v + (j >> 16);
      r3 = r;
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      r->tag = 0x5000000;
      GTE_MFC2(s, 24);
      GTE_SWC2(12, 8, r3);
      GTE_SWC2(13, 12, r3);
      GTE_SWC2(14, 16, r3);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_LWC2(0, 0, e);
      GTE_LWC2(1, 4, e);
      GTE_RTPS();
      col = f->m_colour;
      r->rgbc = col;
      GTE_CFC2(m, 31);
      if (m & mask) {
        continue;
      }
      GTE_SWC2(14, 20, r3);
      GTE_SWC2(14, 32, q);
      if (s < 0) {
        GTE_NCLIP();
        GTE_MFC2(m, 24);
        if (m >= -12) {
          if ((k >> 30) & 1) {
            if (k & 0x80) {
              r->rgbc = (col >> 1) + 0x14000000;
            }
          } else {
            continue;
          }
        }
      }
      GTE_AVSZ4();
      {
        int oz;

        int bz;

        p->tag = 0x9000000;
        bz = (int)((k << 19) & 0xC0000000) >> 25;
        p->rgbc = 0x2E808080;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        GTE_MFC2(oz, 7);
        z = bz + oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT4 *)r2;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT4 *)(r + 1);
    }
    gPacketNext = (u8 *)p;
  }
}

/* A model's shaded triangles (POLY_G3), each drawn twice as ModelDrawF3Env's
 * flat ones, the three colours through the face's pointer (all three halved
 * for a two-sided face seen from behind with flag 0x80). */
void ModelDrawG3Env(FaceTriG *f, SVECTOR *v, int n) {
  PacketFT3 *p0 = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 15;

  if (used + n * 6 < gPacketSize) {
    PacketFT3 *p = p0;
    int mask = 0x7FC7E000;
    FaceTriG *g = f;
    u32 i;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + g->m_p2;
    u16 clut = t->m_clut;
    u16 tp = t->m_tpage + 0x20;

    for (; n != 0; n--) {
      int fl, z, s;
      int k;
      u32 *col;
      u32 c0, c1, c2;
      PacketFT3 *q;
      PacketG3 *r;
      PacketG3 *r2;

      GTE_LDV3(a, b, c);
      f = g;
      g = f + 1;
      GTE_RTPT_B();
      q = p;
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = c->pad;

        r = (PacketG3 *)(p + 1);
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv2.h.uv = pc;
      }
      i = g->m_p01;
      r2 = r;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + g->m_p2;
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      col = f->m_colours;
      k = f->m_flags;
      c0 = col[0];
      c1 = col[1];
      c2 = col[2];
      r->tag = 0x6000000;
      r->rgbc0 = c0;
      r->rgb1 = c1;
      r->rgb2 = c2;
      GTE_MFC2(s, 24);
      if (s < 0) {
        if ((k >> 30) & 1) {
          if (k & 0x80) {
            r->rgbc0 = (c0 >> 1) + 0x18000000;
            r->rgb1 = c1 >> 1;
            r->rgb2 = c2 >> 1;
          }
        } else {
          continue;
        }
      }
      GTE_STSXY3(r2, 8, 16, 24);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_AVSZ3();
      {
        int oz;

        z = (int)((k << 19) & 0xC0000000) >> 25;
        p->tag = 0x7000000;
        p->rgbc = 0x26808080;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        GTE_MFC2(oz, 7);
        z += oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT3 *)r2;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT3 *)(r + 1);
    }
    gPacketNext = (u8 *)p;
  }
}

/* A model's shaded quads (POLY_G4), each drawn twice as ModelDrawF4Env's flat
 * ones, the four colours through the face's pointer. */
void ModelDrawG4Env(FaceQuadG *f, SVECTOR *v, int n) {
  PacketFT4 *p0 = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + n * 8 < gPacketSize) {
    PacketFT4 *p = p0;
    int mask = 0x7FC7E000;
    FaceQuadG *g = f;
    u32 i;
    u32 j;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + (g->m_p23 & 0xFFFF);
    SVECTOR *d = v + (g->m_p23 >> 16);
    u16 clut = t->m_clut;
    u16 tp = t->m_tpage + 0x20;

    for (; n != 0; n--) {
      int fl, z, m, s;
      int k;
      u32 *col;
      u32 c0, c1, c2, c3;
      PacketFT4 *q;
      PacketG4 *r;
      PacketG4 *r2;
      SVECTOR *e;

      GTE_LDV3(a, b, d);
      f = g;
      g = f + 1;
      e = c;
      GTE_RTPT_B();
      r = (PacketG4 *)(p + 1);
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = e->pad;
        u16 pd = d->pad;

        r2 = r;
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv3.h.uv = pc;
        p->uv2.h.uv = pd;
      }
      i = g->m_p01;
      j = g->m_p23;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + (j & 0xFFFF);
      d = v + (j >> 16);
      q = p;
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      k = f->m_flags;
      r->tag = 0x8000000;
      GTE_MFC2(s, 24);
      GTE_STSXY3(r2, 8, 16, 24);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_LWC2(0, 0, e);
      GTE_LWC2(1, 4, e);
      GTE_RTPS();
      col = f->m_colours;
      c0 = col[0];
      c1 = col[1];
      c2 = col[2];
      c3 = col[3];
      GTE_CFC2(m, 31);
      if (m & mask) {
        continue;
      }
      GTE_SWC2(14, 32, r2);
      GTE_SWC2(14, 32, q);
      if (s < 0) {
        GTE_NCLIP();
        GTE_MFC2(m, 24);
        if (m >= -12) {
          if ((k >> 30) & 1) {
            if (k & 0x80) {
              c0 = (c0 >> 1) + 0x1C000000;
              c1 >>= 1;
              c2 >>= 1;
              c3 >>= 1;
            }
          } else {
            continue;
          }
        }
      }
      GTE_AVSZ4();
      {
        int oz;

        z = (int)((k << 19) & 0xC0000000) >> 25;
        r2->rgbc0 = c0;
        r2->rgb1 = c1;
        r2->rgb2 = c3;
        r2->rgb3 = c2;
        p->tag = 0x9000000;
        p->rgbc = 0x2E808080;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        GTE_MFC2(oz, 7);
        z += oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT4 *)r2;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT4 *)(r + 1);
    }
    gPacketNext = (u8 *)p;
  }
}

/* A model's flat textured triangles (POLY_FT3), each drawn twice: the face's
 * own packet (culled when it faces away, unless two-sided) and under it a
 * semi-transparent POLY_FT3 with gEnvMap.m_texture's CLUT and page, its UVs
 * from the vertices' pad words, both at the same clamped depth. */
void ModelDrawFT3Env(FaceTri *f, SVECTOR *v, int n) {
  PacketFT3 *p0 = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 15;

  if (used + n * 7 < gPacketSize) {
    PacketFT3 *p = p0;
    int mask = 0x7FC7E000;
    FaceTri *g = f;
    u32 i;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + g->m_p2;
    u16 clut = t->m_clut;
    u16 tp = t->m_tpage + 0x20;

    for (; n != 0; n--) {
      int fl, z, s;
      u32 k;
      u32 col;
      PacketFT3 *q;
      PacketFT3 *r;

      GTE_LDV3(a, b, c);
      f = g;
      g = f + 1;
      GTE_RTPT_B();
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = c->pad;

        q = p;
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv2.h.uv = pc;
      }
      i = g->m_p01;
      r = p + 1;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + g->m_p2;
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      k = f->m_flags;
      col = f->m_colour;
      r->tag = 0x7000000;
      r->rgbc = col;
      {
        int uv0 = gModelPalette + f->m_uv0;
        int uv1 = f->m_uv1;
        u16 uv2 = f->m_uv2;

        r->uv0.both = uv0;
        r->uv1.both = uv1;
        r->uv2.h.uv = uv2;
      }
      if (!((k >> 30) & 1)) {
        GTE_MFC2(s, 24);
        if (s < 0) {
          continue;
        }
      }
      GTE_STSXY3(r, 8, 16, 24);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_AVSZ3();
      {
        int oz;

        p->tag = 0x7000000;
        p->rgbc = 0x26808080;
        z = (int)((k << 19) & 0xC0000000) >> 25;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        GTE_MFC2(oz, 7);
        z += oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = r;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p++;
    }
    gPacketNext = (u8 *)p;
  }
}

/* A model's flat textured quads (POLY_FT4), each drawn twice as ModelDrawFT3Env
 * draws its triangles: culled when both halves face away (unless two-sided). */
void ModelDrawFT4Env(FaceQuad *f, SVECTOR *v, int n) {
  PacketFT4 *p0 = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + n * 9 < gPacketSize) {
    PacketFT4 *p = p0;
    int mask = 0x7FC7E000;
    FaceQuad *g = f;
    u32 i;
    u32 j;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + (g->m_p23 & 0xFFFF);
    SVECTOR *d = v + (g->m_p23 >> 16);
    u16 tp = t->m_tpage + 0x20;
    u16 clut = t->m_clut;

    for (; n != 0; n--) {
      int fl, z, m, s;
      u32 k;
      PacketFT4 *q;
      PacketFT4 *r;
      PacketFT4 *r2;
      PacketFT4 *r3;
      SVECTOR *e;

      GTE_LDV3(a, b, d);
      f = g;
      g = f + 1;
      e = c;
      GTE_RTPT_B();
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = e->pad;
        u16 pd = d->pad;

        q = p;
        r = p + 1;
        r2 = r;
        r3 = r;
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv3.h.uv = pc;
        p->uv2.h.uv = pd;
      }
      i = g->m_p01;
      j = g->m_p23;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + (j & 0xFFFF);
      d = v + (j >> 16);
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      k = f->m_flags;
      r->tag = 0x9000000;
      r->rgbc = f->m_colour;
      GTE_MFC2(s, 24);
      GTE_STSXY3(r3, 8, 16, 24);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_LWC2(0, 0, e);
      GTE_LWC2(1, 4, e);
      GTE_RTPS();
      {
        int uv0 = gModelPalette + f->m_uv0;
        int uv1 = f->m_uv1;
        u16 uv2 = f->m_uv3;
        u16 uv3 = f->m_uv2;

        r->uv0.both = uv0;
        r->uv1.both = uv1;
        r->uv3.h.uv = uv2;
        r->uv2.h.uv = uv3;
      }
      GTE_CFC2(m, 31);
      if (m & mask) {
        continue;
      }
      GTE_SWC2(14, 32, r3);
      GTE_SWC2(14, 32, q);
      if (!((k >> 30) & 1)) {
        if (s < 0) {
          GTE_NCLIP();
          GTE_MFC2(m, 24);
          if (m >= -12) {
            continue;
          }
        }
      }
      GTE_AVSZ4();
      {
        int oz;

        p->tag = 0x9000000;
        p->rgbc = 0x2E808080;
        z = (int)((k << 19) & 0xC0000000) >> 25;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        GTE_MFC2(oz, 7);
        z += oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = r2;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = r + 1;
    }
    gPacketNext = (u8 *)p;
  }
}

/* A model's shaded textured triangles (POLY_GT3), each drawn twice as
 * ModelDrawFT3Env draws its flat ones: under it the overlay's semi-transparent
 * POLY_FT3. */
void ModelDrawGT3Env(FaceTriG *f, SVECTOR *v, int n) {
  PacketFT3 *p0 = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + n * 7 < gPacketSize) {
    PacketFT3 *p = p0;
    int mask = 0x7FC7E000;
    FaceTriG *g = f;
    u32 i;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + g->m_p2;
    u16 clut = t->m_clut;
    u16 tp = t->m_tpage + 0x20;

    for (; n != 0; n--) {
      int fl, z, s;
      u32 k;
      u32 *col;
      u32 c0, c1, c2;
      PacketFT3 *q;
      PacketGT3 *r;

      GTE_LDV3(a, b, c);
      f = g;
      g = f + 1;
      GTE_RTPT_B();
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = c->pad;

        q = p;
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv2.h.uv = pc;
      }
      i = g->m_p01;
      r = (PacketGT3 *)(p + 1);
      k = f->m_flags;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + g->m_p2;
      col = f->m_colours;
      c0 = col[0];
      c1 = col[1];
      c2 = col[2];
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      r->tag = 0x9000000;
      r->rgbc0 = c0;
      r->rgb1 = c1;
      r->rgb2 = c2;
      if (!((k >> 30) & 1)) {
        GTE_MFC2(s, 24);
        if (s < 0) {
          continue;
        }
      }
      GTE_SWC2(12, 8, r);
      GTE_SWC2(13, 20, r);
      GTE_SWC2(14, 32, r);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_AVSZ3();
      {
        int oz;

        p->tag = 0x7000000;
        p->rgbc = 0x26808080;
        z = (int)((k << 19) & 0xC0000000) >> 25;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        {
          int uv0 = gModelPalette + f->m_uv0;
          int uv1 = f->m_uv1;
          u16 uv2 = f->m_uv2;

          r->uv0.both = uv0;
          r->uv1.both = uv1;
          r->uv2.h.uv = uv2;
        }
        GTE_MFC2(oz, 7);
        z += oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT3 *)r;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT3 *)(r + 1);
    }
    gPacketNext = (u8 *)p;
  }
}

/* A model's shaded textured quads (POLY_GT4), each drawn twice as
 * ModelDrawFT4Env draws its flat ones, the four colours through the face's
 * pointer. */
void ModelDrawGT4Env(FaceQuadG *f, SVECTOR *v, int n) {
  PacketFT4 *p0 = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 20;

  if (used + n * 9 < gPacketSize) {
    PacketFT4 *p = p0;
    int mask = 0x7FC7E000;
    FaceQuadG *g = f;
    u32 i;
    u32 j;
    VrmTexture *t = gEnvMap.m_texture;
    int len = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVECTOR *a = v + (g->m_p01 & 0xFFFF);
    SVECTOR *b = v + (g->m_p01 >> 16);
    SVECTOR *c = v + (g->m_p23 & 0xFFFF);
    SVECTOR *d = v + (g->m_p23 >> 16);
    u16 clut = t->m_clut;
    u16 tp = t->m_tpage + 0x20;

    for (; n != 0; n--) {
      int fl, z, m, s;
      u32 k;
      u32 *col;
      u32 c0, c1, c2, c3;
      PacketFT4 *q;
      PacketGT4 *r;
      PacketGT4 *r2;
      SVECTOR *e;

      GTE_LDV3(a, b, d);
      f = g;
      g = f + 1;
      e = c;
      GTE_RTPT_B();
      q = p;
      r = (PacketGT4 *)(p + 1);
      {
        u16 pa = a->pad;
        u16 pb = b->pad;
        u16 pc = e->pad;
        u16 pd = d->pad;

        r2 = r;
        p->uv0.h.uv = pa;
        p->uv1.h.uv = pb;
        p->uv3.h.uv = pc;
        p->uv2.h.uv = pd;
      }
      i = g->m_p01;
      j = g->m_p23;
      a = v + (i & 0xFFFF);
      b = v + (i >> 16);
      c = v + (j & 0xFFFF);
      d = v + (j >> 16);
      GTE_CFC2(fl, 31);
      if (fl & mask) {
        continue;
      }
      GTE_NCLIP();
      k = f->m_flags;
      r->tag = 0xC000000;
      {
        int uv0 = gModelPalette + f->m_uv0;
        int uv1 = f->m_uv1;
        u16 uv2 = f->m_uv3;
        u16 uv3 = f->m_uv2;

        r->uv0.both = uv0;
        r->uv1.both = uv1;
        r->uv3.h.uv = uv2;
        r->uv2.h.uv = uv3;
      }
      GTE_MFC2(s, 24);
      GTE_SWC2(12, 8, r2);
      GTE_SWC2(13, 20, r2);
      GTE_SWC2(14, 32, r2);
      GTE_STSXY3(q, 8, 16, 24);
      GTE_LWC2(0, 0, e);
      GTE_LWC2(1, 4, e);
      GTE_RTPS();
      col = f->m_colours;
      c0 = col[0];
      c1 = col[1];
      c2 = col[2];
      c3 = col[3];
      GTE_CFC2(m, 31);
      if (m & mask) {
        continue;
      }
      GTE_SWC2(14, 44, r2);
      GTE_SWC2(14, 32, q);
      if (!((k >> 30) & 1)) {
        if (s < 0) {
          GTE_NCLIP();
          GTE_MFC2(m, 24);
          if (m >= -12) {
            continue;
          }
        }
      }
      GTE_AVSZ4();
      {
        int oz;

        z = (int)((k << 19) & 0xC0000000) >> 25;
        r2->rgbc0 = c0;
        r2->rgb1 = c1;
        r2->rgb2 = c3;
        r2->rgb3 = c2;
        p->tag = 0x9000000;
        p->rgbc = 0x2E808080;
        p->uv0.h.attr = clut;
        p->uv1.h.attr = tp;
        GTE_MFC2(oz, 7);
        z += oz;
      }
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT4 *)r2;
      {
        int y = z;

        if (z >= len - 5) {
          y = len - 6;
        }
        ADD_PRIM(ot + y, p);
      }
      p = (PacketFT4 *)(r + 1);
    }
    gPacketNext = (u8 *)p;
  }
}

/* Was chunk_54b */

/* The lit sprites (docs/matching/issue-55-langimg-chunk54.md): they matched
 * with unsplit addresses first; split, their light's position is declared small
 * (one la). */

/* A model's vertices lit facing the camera: EnvMapSetMatrix's sprite matrix
 * (the overlay's texture corners) as the light colour matrix, each vertex's
 * packed normal (three signed bytes) through cc, the colour in its pad. */
void ModelEnvMapUVs(Matrix *e, Vector3 *v, SVECTOR *a, u32 *b, int n) {
  VrmTexture *t = gEnvMap.m_texture;
  Matrix r;
  Matrix m;
  Vector3 d, f, c;
  int du, dv, x0, x1, x2, y0, y1, y2;
  Vector3 *tp;
  Matrix *rp;

  Vector3 w = *v - gEnvMap.m_light;
  c.Set(w);
  c.SetExactLength(12);
  w.Set(0, -0x1000, 0);
  d.SetCrossFix(w, c);
  d.Normalize();
  f.SetCrossFix(c, d);
  m.m[0][0] = d.vx;
  m.m[0][1] = d.vy;
  m.m[0][2] = d.vz;
  m.m[1][0] = f.vx;
  m.m[1][1] = f.vy;
  m.m[1][2] = f.vz;
  m.m[2][0] = 0;
  m.m[2][1] = 0;
  m.m[2][2] = 0;
  rp = &r;
  tp = (Vector3 *)r.t;
  m.Rotate((Vector3 *)e->t, tp);
  *tp += *((Vector3 *)m.t);
  // A workaround (docs/decomp.md, "Loop-note workarounds"): the call in a
  // do-while (0), without which the two matrices' pointers swap $s0 and $s1
  do {
    e->MulGte(rp);
  } while (0);
  du = t->m_u3 - t->m_u0;
  x0 = r.m[0][0] * du;
  x1 = r.m[0][1] * du;
  x2 = r.m[0][2] * du;
  dv = t->m_v3 - t->m_v0;
  y0 = r.m[1][0] * dv;
  y1 = r.m[1][1] * dv;
  y2 = r.m[1][2] * dv;
  r.m[0][0] = x0 >> 5;
  r.m[0][1] = x1 >> 5;
  r.m[0][2] = x2 >> 5;
  r.m[1][0] = y0 >> 5;
  r.m[1][1] = y1 >> 5;
  r.m[1][2] = y2 >> 5;
  {
    int u = (t->m_u0 + t->m_u3) * 8;
    int w2 = (t->m_v0 + t->m_v3) * 8;
    u32 k;
    int x, y, z;

    GTE_SET_LCM_V(rp);
    GTE_CTC2(u, 13);
    GTE_CTC2(w2, 14);
    GTE_CTC2(0, 15);
    GTE_MTC2(-1, 6);
    k = *b++;
    x = k << 24;
    y = (k << 16) & 0xFF000000;
    z = (k << 8) & 0xFF000000;
    x >>= 22;
    y >>= 22;
    z >>= 22;
    GTE_SET_IR(x, y, z);
    a--;
    do {
      int col;

      GTE_CC_1();
      k = *b++;
      a++;
      x = k << 24;
      y = (k << 16) & 0xFF000000;
      z = (k << 8) & 0xFF000000;
      x >>= 22;
      y >>= 22;
      z >>= 22;
      GTE_MFC2(col, 22);
      GTE_SET_IR(x, y, z);
      a->pad = col;
    } while (--n);
  }
}

void EnvMapSetMatrix(EnvMap *o) {
  VrmTexture *t = gEnvMap.m_texture;

  if (t) {
    Matrix m;
    Vector3 d, e, c, a;
    Matrix *cam;
    int du, dv, x0, x1, x2, y0, y1, y2;
    Vector3 *tp;
    Matrix *r;

    {
      int x = o->m_model->t[0];
      int y = o->m_model->t[1];
      int z = o->m_model->t[2];

      a.vx = x;
      a.vy = y;
      a.vz = z;
    }
    Vector3 b = a - gEnvMap.m_light;
    c.Set(b);
    c.SetExactLength(12);
    b.Set(0, -0x1000, 0);
    d.SetCrossFix(b, c);
    d.Normalize();
    e.SetCrossFix(c, d);
    m.m[0][0] = d.vx;
    m.m[0][1] = d.vy;
    m.m[0][2] = d.vz;
    m.m[1][0] = e.vx;
    m.m[1][1] = e.vy;
    m.m[1][2] = e.vz;
    m.m[2][0] = 0;
    m.m[2][1] = 0;
    m.m[2][2] = 0;
    cam = o->m_model;
    tp = (Vector3 *)o->m_uv.t;
    r = &o->m_uv;
    m.Rotate((Vector3 *)cam->t, tp);
    *tp += *((Vector3 *)m.t);
    cam->MulGte(r);
    du = t->m_u3 - t->m_u0;
    x0 = o->m_uv.m[0][0] * du;
    x1 = o->m_uv.m[0][1] * du;
    x2 = o->m_uv.m[0][2] * du;
    dv = t->m_v3 - t->m_v0;
    y0 = o->m_uv.m[1][0] * dv;
    y1 = o->m_uv.m[1][1] * dv;
    y2 = o->m_uv.m[1][2] * dv;
    o->m_uv.m[0][0] = x0 >> 5;
    o->m_uv.m[0][1] = x1 >> 5;
    o->m_uv.m[0][2] = x2 >> 5;
    o->m_uv.m[1][0] = y0 >> 5;
    o->m_uv.m[1][1] = y1 >> 5;
    o->m_uv.m[1][2] = y2 >> 5;
    {
      int u0 = t->m_u0;
      int u1 = t->m_u3;
      int v0 = t->m_v0;
      int v1 = t->m_v3;

      r->t[2] = 0;
      r->t[0] = (u0 + u1) * 8;
      r->t[1] = (v0 + v1) * 8;
    }
  }
}

/* The model's colour applied to the packets drawn since prim: each packet's
 * first colour depth-cued (DPCL, IR0 0) towards it, as 15 bits. */
void ModelApplyColour(u8 *prim, u32 c) {
  u8 *p = prim;
  u8 *end = gPacketNext;
  int z = 0;
  u32 k;

  GTE_MTC2(z, 8);
  {
    u32 r = (c >> 2) & 0x1F;
    u32 g = (c >> 5) & 0x3E0;

    // A workaround (docs/decomp.md, "Loop-note workarounds"): the last steps in
    // a do-while (0); its loop notes keep the scheduler from interleaving them
    // with the red and green, and its depth gives the result $a0 and the blue
    // the colour's own register
    do {
      c >>= 8;
      c &= 0x7C00;
      k = r | g;
      k |= c;
    } while (0);
  }
  while (p < end) {
    int n = ((s8 *)p)[3];

    GTE_LWC2(6, 4, p);
    GTE_MTC2(k, 28);
    GTE_DPCL();
    GTE_SWC2(22, 4, p);
    p += n * 4 + 4;
  }
}

/* The file's uninitialized global (docs/data_map.md, ".bss"): the environment
 * map. The file is built with -fconserve-space (the Makefile), so it is a
 * common symbol built by GCC's static initializer under its sentry
 * (__sngEnvMap, in .sbss 0x800CBC98, then the map on 8): EnvMap's constructor
 * is empty, so the initializer is the sentry's count alone (was chunk_55's
 * first function). */
EnvMap gEnvMap;
// The map's fields other files read by names of their own (envmap.h)
__asm__(".globl gEnvMapIndex, gEnvMapTexture, gEnvMapModel, gEnvMapUV00, "
        "gEnvMapUV02, gEnvMapUV11, gEnvMapUVTx, gEnvMapUVTy");
SECOND_NAME("gEnvMapIndex", "gEnvMap");
SECOND_NAME("gEnvMapTexture", "gEnvMap + 4");
SECOND_NAME("gEnvMapModel", "gEnvMap + 0x14");
SECOND_NAME("gEnvMapUV00", "gEnvMap + 0x18");
SECOND_NAME("gEnvMapUV02", "gEnvMap + 0x1C");
SECOND_NAME("gEnvMapUV11", "gEnvMap + 0x20");
SECOND_NAME("gEnvMapUVTx", "gEnvMap + 0x2C");
SECOND_NAME("gEnvMapUVTy", "gEnvMap + 0x30");
