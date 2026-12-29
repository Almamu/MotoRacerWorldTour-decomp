#include "langimg/render.h"
#include "common.h"
#include "gte.h"
#include "langimg/anim.h"
#include "langimg/archive.h"
#include "langimg/backdrop.h"
#include "langimg/bitstream.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/plane.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"
#include "stdarg.h"

/* The renderer's second part, after the hand-written RenderVertex::MidVertex
 * and ProjectVertex (src/langimg/render_vertex.s, their own object between
 * render's and this one): the quads' drawing, the world's objects, the screens,
 * the VRM banks, the CD volume and the bit streams (the rest of chunk_65, then
 * chunk_66). Its data follows render.cpp's, with no colours of its own
 * (docs/source_files.md). */

/* A quadrangle drawn: a, b, d, c as a textured packet (FT4) or a textured,
 * Gouraud-shaded one (GT4, by the state's flag at 0x1A), semi-transparent by
 * the flag at 0x1B, linked at the vertices' average depth (plus the state's
 * bias, within the ordering table's 0 to 0x7FA). The texture coordinates are
 * the bytes 0 and 2 of each vertex's word at 0x10. */
// The original copies the four vertices to $t7 and $s0-$s2 at the start: pinned
// there, each through OPAQUE, as GCC otherwise folds a pinned copy back into
// its argument register. The reloaded packet pointer is pinned to the
// original's $s5 (no OPAQUE: in this block it holds), the ordering table's
// entry computed before it, and the pointer the inline returns goes through
// OPAQUE so that it is copied into $v0 before it is stepped, as the original's;
// that result is pinned to $v0 too, which keeps the entry's address out of $v0
// (the original's $v1). With $s5 taken, the screen positions are pinned to the
// original's $s3, $s4 and $t8 (the third takes its $t6 unpinned), and the first
// packet pointer to $v0 (pins, workarounds). The texture words: d's computed
// before c's (d's is $t4, c's $t5 as the original's). The entry's offset (z *
// 4) in a local pinned to the original's $a0: the asm's two temporaries then
// skip it and take $a2/$a1 (workaround); a DELAY_SLOT_BARRIER() after the
// colour word's store keeps its sll after that store (a second set of $a0 in
// the function lets sched1 move it up). The FT4's 9 held in $v1 (a register
// variable it dies into, read by KEEP_LIVE after the first store), so the
// code's shift takes $a0, and its colour or-ed before a DELAY_SLOT_BARRIER(),
// the offset's sll between the or and the store as the original's
// (workarounds). The packet linked through an inline: the ordering table's
// entry is then read before the packet pointer, as the original's.
static inline u8 *AddPrimEntry(u_long *ot, u8 *p) {
  ADD_PRIM(ot, p);
  return p;
}
void RenderVertex::DrawQuad(RenderVertex *b0, RenderVertex *c0,
                            RenderVertex *d0) {
  register RenderState *rs asm("$25");
  // The original's registers for the vertices (pins; OPAQUE keeps each copy)
  register RenderVertex *a asm("$15") = this;
  register RenderVertex *b asm("$16") = b0;
  register RenderVertex *c asm("$17") = c0;
  register RenderVertex *d asm("$18") = d0;
  // The screen positions and the first packet pointer in the original's
  // registers (pins)
  register int xy0 asm("$19");
  register int xy1 asm("$20");
  int xy2;
  register int xy3 asm("$24");
  int uv0, uv1, uv2, uv3;
  int code;
  int z;
  register u_long *p asm("$2");
  register u8 *q asm("$2"); // the original's $v0 for the result (pin)

  OPAQUE(a);
  OPAQUE(b);
  OPAQUE(c);
  OPAQUE(d);
  {
    int za = a->m_04s[1];
    int zb = b->m_04s[1];
    int zc = c->m_04s[1];
    int zd = d->m_04s[1];

    GTE_MTC2(za, 17);
    GTE_MTC2(zb, 18);
    GTE_MTC2(zc, 19);
    GTE_MTC2(zd, 16);
  }
  xy0 = a->m_0C;
  xy1 = b->m_0C;
  GTE_AVSZ4();
  uv0 = a->m_uv;
  uv1 = b->m_uv;
  uv3 = c->m_uv;
  uv2 = d->m_uv;
  xy3 = c->m_0C;
  xy2 = d->m_0C;
  uv0 = (uv0 & 0xFF) | ((uv0 >> 8) & 0xFF00) | (rs->m_clut << 16);
  uv1 = (uv1 & 0xFF) | ((uv1 >> 8) & 0xFF00) | (rs->m_tpage << 16);
  uv3 = (uv3 & 0xFF) | ((uv3 >> 8) & 0xFF00);
  uv2 = (uv2 & 0xFF) | ((uv2 >> 8) & 0xFF00);
  code = rs->m_semiTrans ? 2 : 0;
  {
    int bias = rs->m_depthBias;
    int o;

    GTE_MFC2(o, 7);
    z = bias + o;
  }
  if (z < 0) {
    z = 0;
  }
  if (z > 0x7FA) {
    z = 0x7FA;
  }
  if (rs->m_gouraud) {
    p = (u_long *)rs->m_packet;
    code |= 0x3C;
    ((u8 *)p)[3] = 0xC;
    {
      int ca = a->m_colour;
      int cb = b->m_colour;
      int cc = c->m_colour;
      int cd = d->m_colour;
      int c24 = code << 24;

      p[2] = xy0;
      p[5] = xy1;
      p[8] = xy2;
      p[11] = xy3;
      p[3] = uv0;
      p[6] = uv1;
      ((u16 *)p)[18] = uv2;
      ((u16 *)p)[24] = uv3;
      p[1] = ca | c24;
      DELAY_SLOT_BARRIER(); // the offset's sll after this store (workaround)
      p[4] = cb;
      p[7] = cd;
      p[10] = cc;
    }
    {
      register int z4 asm("$4") = z * 4; // the original's $a0 (pin, see above)
      u_long *ot = (u_long *)((u8 *)rs->m_ot + z4);
      register u8 *pk asm("$21") = rs->m_packet; // the original's $s5 (pin)

      q = AddPrimEntry(ot, pk);
      OPAQUE(q); // copied into $v0 before the step (workaround)
      q += 0x34;
    }
  } else {
    int ca;
    int c24;
    int nine = 9;

    p = (u_long *)rs->m_packet;
    ((u8 *)p)[3] = nine;
    register int hold asm("$3") =
        nine; // $v1 held over the shift (workaround, see above)
    code |= 0x2C;
    ca = a->m_colour;
    c24 = code << 24;
    p[2] = xy0;
    KEEP_LIVE(hold);
    p[4] = xy1;
    p[6] = xy2;
    p[8] = xy3;
    p[3] = uv0;
    p[5] = uv1;
    ((u16 *)p)[14] = uv2;
    ((u16 *)p)[18] = uv3;
    ca |= c24;
    DELAY_SLOT_BARRIER(); // the offset's sll after the or (workaround)
    p[1] = ca;
    {
      register int z4 asm("$4") = z * 4; // the original's $a0 (pin, see above)
      u_long *ot = (u_long *)((u8 *)rs->m_ot + z4);
      register u8 *pk asm("$21") = rs->m_packet; // the original's $s5 (pin)

      q = AddPrimEntry(ot, pk);
      OPAQUE(q); // copied into $v0 before the step (workaround)
      q += 0x28;
    }
  }
  // In a do-while (0), a workaround: its loop notes keep the store before
  // the epilogue's loads, as the original's (docs/decomp.md, "Loop-note
  // workarounds")
  do {
    rs->m_packet = q;
  } while (0);
}

/* The course drawn through the renderer: each object's part, its points from
 * the track point it follows (WorldSetAnchor, again only when that changes),
 * each face's points projected, culled (all out, or facing away unless
 * two-sided), bounded (RenderVertex::FaceOnScreen), given its texture and
 * colours and drawn, subdivided. The face's words are read off f itself (loop's
 * strength reduction makes the f + 8 pointer, set after the hoisted &v[1] and
 * &v[2]); j = 0 before the face count's test (its store fills the branch's
 * delay slot); the four-point flag's mask in a variable of its own (computed
 * into the flag, its extra references gave it $s5 over the face pointer's). */
void WorldDrawObjects(void) {
  register RenderState *rs asm("$25");
  RenderVertex v[5];
  CModuleMr3 *gm = gRace;
  int za, zb;
  int s;
  int last;
  SVECTOR *recs;
  u8 *faces;
  u8 *texs;
  SVECTOR *pts;
  int wide;
  int step;
  WorldCell **list;
  int cnt;

  if (!gm) {
    return;
  }
  GTE_CFC2(za, 29);
  GTE_CFC2(zb, 30);
  s = gFrustumFar >> 12;
  {
    int a = 0x8000000 / (s * 3 << 12);
    int b = 0x8000000 / (s << 14);
    GTE_CTC2(a, 29);
    GTE_CTC2(b, 30);
  }
  {
    World *c = gm->m_world;
    WorldMesh *gr = c->m_mesh;
    WorldFaceSet *st = gr->m_faceSet;

    last = -1;
    step = 8;
    wide = st->m_wide == 1;
    recs = gr->m_points;
    faces = st->m_faces;
    texs = st->m_textures;
    if (wide) {
      step = 12;
    }
    cnt = c->m_countA;
    list = c->m_visA;
  }
  for (; cnt; cnt--) {
    WorldCell *o = *list++;
    WorldSector *pa;
    int nf;
    u8 *f;
    short *idx;
    int j;

    if (!o) {
      continue;
    }
    if (o->m_sector == -1) {
      continue;
    }
    pa = &gm->m_world->m_sectors[o->m_sector];
    f = faces + pa->m_firstFace * step;
    idx = &gm->m_world->m_indices[pa->m_firstIndex];
    nf = pa->m_faceCount;
    if (pa->m_block != last) {
      last = pa->m_block;
      pts = WorldSetAnchor(last, recs);
    }
    j = 0;
    if (!nf) {
      continue;
    }
    do {
      int k = ((int *)f)[1];
      SVECTOR *p0 = &pts[idx[k & 0xFF]];
      SVECTOR *p1 = &pts[idx[(k >> 8) & 0xFF]];
      SVECTOR *p2 = &pts[idx[(k >> 16) & 0xFF]];
      SVECTOR *p3;
      int all, any;
      u32 fl;
      int quad, one;

      int w0 = *(int *)&p0->vx;
      u16 z0 = p0->vz;

      *(int *)&v[0].m_00 = w0;
      v[0].m_04s[0] = z0;
      p3 = &pts[idx[(k >> 24) & 0xFF]];
      v[0].ProjectVertex(p1);
      v[1].ProjectVertex(p2);
      v[2].ProjectVertex(p3);
      all = (s8)(v[0].m_10b[1] & v[1].m_10b[1] & v[2].m_10b[1]);
      any = (s8)(v[0].m_10b[1] | v[1].m_10b[1] | v[2].m_10b[1]);
      fl = ((WorldFace *)f)->m_flags;
      {
        u32 q = fl & 0xC;

        quad = q == 0xC;
      }
      one = ((fl >> 8) ^ 1) & 1;
      if (quad) {
        v[3].ProjectVertex(p3);
        {
          int t3 = v[3].m_10b[1];

          all = (s8)(all & t3);
          any = (s8)(any | t3);
        }
      }
      GTE_NCLIP();
      if (all) {
        goto next;
      }
      if (one) {
        if (quad) {
          if (!any) {
            int sxy = v[0].m_0C;
            int m;

            GTE_MFC2(m, 24);
            if (m < 0) {
              GTE_MTC2(sxy, 13);
              GTE_CMD("nclip");
              GTE_MFC2(m, 24);
              if (m > 0) {
                goto next;
              }
            }
          } else if (!RndFaceIsFront((SVECTOR *)&v[0], (SVECTOR *)&v[1],
                                     (SVECTOR *)&v[3]) &&
                     !RndFaceIsFront((SVECTOR *)&v[2], (SVECTOR *)&v[3],
                                     (SVECTOR *)&v[1])) {
            goto next;
          }
        } else {
          if (!any) {
            int m;

            GTE_MFC2(m, 24);
            if (m < 0) {
              goto next;
            }
          } else if (!RndFaceIsFront((SVECTOR *)&v[0], (SVECTOR *)&v[1],
                                     (SVECTOR *)&v[2])) {
            goto next;
          }
        }
      }
      if (quad) {
        if (!v[0].FaceOnScreen(&v[1], &v[2], &v[3])) {
          goto next;
        }
      } else {
        if (!v[0].FaceOnScreen(&v[1], &v[2], &v[2])) {
          goto next;
        }
      }
      {
        WorldFaceTex *t;
        int sh = fl & 0x10;
        u32 a, b, c;

        rs->m_semiTrans = fl & 0x40;
        rs->m_gouraud = sh;
        rs->m_depthBias = (int)(fl << 30) >> 25;
        t = (WorldFaceTex *)(texs + ((u16 *)f)[1]);
        if (sh) {
          int *cs = (int *)t->m_colors;
          if (wide) {
            cs = *(int **)(f + 8);
          }
          int c0 = cs[0];
          int c1 = cs[1];
          int c2 = cs[2];
          int c3 = cs[3];
          v[0].m_colour = c0;
          v[1].m_colour = c1;
          v[2].m_colour = c2;
          v[3].m_colour = c3;
        } else {
          int col;
          if (wide) {
            col = *(int *)(f + 8);
          } else {
            col = t->m_colors[0];
          }
          v[0].m_colour = col;
          v[1].m_colour = col;
          v[2].m_colour = col;
          v[3].m_colour = col;
        }
        a = t->m_uv0;
        b = t->m_uv1;
        c = t->m_uv23;
        rs->m_clut = a >> 16;
        rs->m_tpage = b >> 16;
        v[0].m_10b[0] = a;
        v[1].m_10b[0] = b;
        v[2].m_10b[0] = c;
        v[0].m_10b[2] = a >> 8;
        v[1].m_10b[2] = b >> 8;
        v[2].m_10b[2] = c >> 8;
        u32 c3 = c >> 16;

        if (quad) {
          v[3].m_10b[0] = c3;
          v[3].m_10b[2] = c >> 24;
          RenderVertex::SubdivQuad(&v[0], &v[1], &v[2], &v[3]);
          v[0].DrawEdges(4);
        } else {
          RenderVertex::SubdivTri(&v[0], &v[1], &v[2]);
          v[0].DrawEdges(3);
        }
      }
    next:
      j++;
      f += step;
    } while (j < nf);
  }
  gPacketNext = rs->m_packet;
  GTE_CTC2(za, 29);
  GTE_CTC2(zb, 30);
}

/* An edge drawn as a quadrangle: a and b, each moved a pixel up and down on
 * the screen (the screen position's y) and 0xA00 deeper. */
// Each end's words are read into locals once (the same four reused for b)
// and stored into both vertices that share them, in the original's order.
void RenderVertex::DrawEdge(RenderVertex *b) {
  RenderVertex q[4];
  int c, w, z, p;

  w = m_colour;
  c = m_0C;
  z = m_uv;
  q[0].m_colour = w;
  q[3].m_colour = w;
  q[0].m_uv = z;
  q[3].m_uv = z;
  q[0].m_0C = c - 0x10000;
  q[3].m_0C = c + 0x10000;
  p = m_04 + 0xA000000;
  q[0].m_04 = p;
  q[3].m_04 = p;
  w = b->m_colour;
  c = b->m_0C;
  z = b->m_uv;
  p = b->m_04 + 0xA000000;
  q[1].m_04 = p;
  q[2].m_04 = p;
  q[1].m_colour = w;
  q[1].m_0C = c - 0x10000;
  q[1].m_uv = z;
  q[2].m_colour = w;
  q[2].m_0C = c + 0x10000;
  q[2].m_uv = z;
  q[0].DrawQuad(&q[1], &q[2], &q[3]);
}

void RenderVertex::DrawEdges(int n) {
  RenderVertex *p = this;

  n--;
  do {
    if (!(p[0].m_10b[1] | p[1].m_10b[1])) {
      p->DrawEdge(p + 1);
    }
    p++;
  } while (--n);
  if (!(m_10b[1] | p->m_10b[1])) {
    DrawEdge(p);
  }
}

/* v shifted, all three components alike, so the largest has 10 leading zero
 * (or one) bits: the GTE's count of each, the least of them. */
// Each component shifted in place in both branches: the branches' identical
// stores are cross-jumped into one tail, as the original's. With the shifted
// values in locals and stored once after the if, x and z took other registers.
void VecShiftTo22Bits(Vector3 *v) {
  int n;
  int t;

  GTE_LZC(n, v->vx);
  GTE_LZC(t, v->vy);
  if (t < n) {
    n = t;
  }
  GTE_LZC(t, v->vz);
  if (t < n) {
    n = t;
  }
  n = 32 - n;
  if (n) {
    n -= 10;
    if (n < 0) {
      n = -n;
      v->vx <<= n;
      v->vy <<= n;
      v->vz <<= n;
    } else if (n > 0) {
      v->vx >>= n;
      v->vy >>= n;
      v->vz >>= n;
    }
  }
}

/* Was chunk_66 (docs/matching/issue-67-langimg-chunk66.md) */

/* (docs/matching/issue-67-langimg-chunk66.md) */

extern "C" {

// A two-byte string (gCdRootPath's "\\"), copied as a block; a helper of this
// file's, not a layout
struct RootPath {
  char m_00[2]; // no use as a field (only its place in the struct)
};

void VecFromAngle(short *a, Vector3 *v, int s);
}

extern "C" {
extern u16 gRndSplitLength;
}

/* Whether the face a, b, c faces the camera (WorldDrawObjects' test where a
 * point is off the screen and NCLIP can't tell): its normal (the cross product
 * of two edges, each normalised by VecShiftTo22Bits) through the rotation,
 * against a's position through the rotation and translation scaled by the
 * state's 0x24 (the light matrix holds it for the product): 1 when their
 * product is below 1. */
int RndFaceIsFront(SVECTOR *a, SVECTOR *b, SVECTOR *c) {
  register RenderState *g asm("$25");
  int t;
  Vector3 e1;
  Vector3 e2;
  Vector3 n;
  int m[5];
  short q[4];
  int x, y;
  int f;

  GTE_LWC2(0, 0, a);
  GTE_LWC2(1, 4, a);
  GTE_MVMVA(1, 0, 0, 0, 0);
  GTE_CFC2(t, 0);
  m[0] = t;
  GTE_CFC2(t, 1);
  m[1] = t;
  GTE_CFC2(t, 2);
  m[2] = t;
  GTE_CFC2(t, 3);
  m[3] = t;
  GTE_CFC2(t, 4);
  m[4] = t;
  e1.vx = b->vx - a->vx;
  e1.vy = b->vy - a->vy;
  e1.vz = b->vz - a->vz;
  e2.vx = c->vx - a->vx;
  e2.vy = c->vy - a->vy;
  e2.vz = c->vz - a->vz;
  VecShiftTo22Bits(&e1);
  VecShiftTo22Bits(&e2);
  GTE_MFC2(x, 9);
  q[0] = x;
  GTE_MFC2(y, 10);
  q[1] = y;
  GTE_MFC2(x, 11);
  q[2] = x;
  t = e1.vx;
  GTE_CTC2(t, 0);
  t = e1.vy;
  GTE_CTC2(t, 2);
  t = e1.vz;
  GTE_CTC2(t, 4);
  t = e2.vx;
  GTE_MTC2(t, 9);
  t = e2.vy;
  GTE_MTC2(t, 10);
  t = e2.vz;
  GTE_MTC2(t, 11);
  GTE_OP(1);
  GTE_CFC2(f, 31);
  GTE_MFC2(t, 25);
  n.vx = t;
  GTE_MFC2(t, 26);
  n.vy = t;
  GTE_MFC2(t, 27);
  n.vz = t;
  VecShiftTo22Bits(&n);
  GTE_LWC2(9, 0, &n.vx);
  GTE_LWC2(10, 0, &n.vy);
  GTE_LWC2(11, 0, &n.vz);
  t = m[0];
  GTE_CTC2(t, 0);
  t = m[1];
  GTE_CTC2(t, 1);
  t = m[2];
  GTE_CTC2(t, 2);
  t = m[3];
  GTE_CTC2(t, 3);
  t = m[4];
  GTE_CTC2(t, 4);
  GTE_MVMVA(1, 0, 3, 3, 0);
  q[0] = (q[0] * g->m_frontScale) >> 8;
  q[2] = (q[2] * g->m_frontScale) >> 8;
  t = *(int *)&q[0];
  GTE_CTC2(t, 8);
  t = *(int *)&q[2];
  GTE_CTC2(t, 9);
  GTE_CFC2(f, 31);
  GTE_MVMVA_1(1, 1, 3, 3, 0);
  GTE_GET_FLAG_MAC1(y, x);
  return x < 1;
}

/* A track point moved into the camera's frame (the GTE's translation), and what
 * it indexes. ApplyRotMatrixLV returns its output (PsyQ's VECTOR *): declared
 * void, the rotated words were loaded into $v0 and $v1. The translation goes in
 * with three ctc2s, its words read into fresh locals in the order y, z, x. */
SVECTOR *WorldSetAnchor(int i, SVECTOR *recs) {
  Vector3 v;
  int x;
  int y;
  int z;
  WorldBlock *p;
  Camera *c = gCamera;

  y = -c->m_pos.vy >> 5;
  p = &gRace->m_world->m_blocks[i];
  x = p->m_x << 12;
  z = p->m_z << 12;
  x -= c->m_pos.vx;
  z -= c->m_pos.vz;
  v.vy = y;
  v.vx = x >> 5;
  v.vz = z >> 5;
  ApplyRotMatrixLV(&v, &v);
  {
    int ty = v.vy;
    int tz = v.vz;
    int tx = v.vx;
    GTE_CTC2(tx, 5);
    GTE_CTC2(ty, 6);
    GTE_CTC2(tz, 7);
  }
  return &recs[p->m_idx];
}

/* The models drawn through chunk_65's renderer: its state set up in the
 * scratchpad from the screen (4 subdivisions, 5 for some views of the run),
 * the rotation and translation doubled for it, the stack moved into the
 * scratchpad around WorldDrawObjects, then the matrix put back. */
void WorldDraw(void) {
  register RenderState *g asm("$25");
  Screen *sc;
  Race *r;
  int r0, r1, r2, r3, r4, t0, t1, t2;
  int m;
  int x, y;
  long sp;

  // The state's address set in $t9 by an asm: assigned in C, the screen's
  // pointer is loaded before the prologue and the registers move
  __asm__("lui $25, 0x1F80");
  sc = gScreen;
  x = sc->x;
  g->m_x0 = x;
  y = sc->y;
  g->m_y0 = y;
  x += sc->w;
  g->m_x1 = x;
  y += sc->h;
  g->m_y1 = y;
  g->m_packet = gPacketNext;
  g->m_freeVtx = (RenderVertex *)0x1F800028;
  g->m_ot = gOt + 1;
  g->m_subdivLeft = 4;
  {
    int a = sc->m_centreX;

    g->m_centreX = a;
  }
  {
    int b = sc->m_centreY;

    g->m_centreY = b;
  }
  g->m_splitLength = gRndSplitLength;
  g->m_frontScale = *(u16 *)&sc->m_lens.m_yScaleSq;
  r = gRace->m_race;
  if (!(r->m_mode & 0xA8)) {
    if (r->m_settings->m_discipline == 5) {
      g->m_subdivLeft = 5;
    } else {
      int v = gRace->m_camMode[0];

      if (v < 9) {
        if (!(v < 7)) {
          g->m_subdivLeft = 5;
        }
      }
    }
  }
  GTE_CTC2(0, 27);
  GTE_CTC2(0, 28);
  GTE_CFC2(r0, 0);
  GTE_CFC2(r1, 1);
  GTE_CFC2(r2, 2);
  GTE_CFC2(r3, 3);
  GTE_CFC2(r4, 4);
  GTE_CFC2(t0, 5);
  GTE_CFC2(t1, 6);
  GTE_CFC2(t2, 7);
  m = 0x7FFF7FFF;
  {
    int a = (r0 & m) << 1;
    int b = (r1 & m) << 1;
    int c = (r2 & m) << 1;
    int d = (r3 & m) << 1;
    int e = r4 << 1;
    int f = t0 << 1;
    int h = t1 << 1;
    int k = t2 << 1;

    GTE_CTC2(a, 0);
    GTE_CTC2(b, 1);
    GTE_CTC2(c, 2);
    GTE_CTC2(d, 3);
    GTE_CTC2(e, 4);
    GTE_CTC2(f, 5);
    GTE_CTC2(h, 6);
    GTE_CTC2(k, 7);
  }
  sp = SetSp(0x1F8003F0);
  WorldDrawObjects();
  SetSp(sp);
  GTE_CTC2(r0, 0);
  GTE_CTC2(r1, 1);
  GTE_CTC2(r2, 2);
  GTE_CTC2(r3, 3);
  GTE_CTC2(r4, 4);
  GTE_CTC2(t0, 5);
  GTE_CTC2(t1, 6);
  GTE_CTC2(t2, 7);
}

/* The index of the item with this name (any case), or -1. */
int NameList::Find(const char *name) {
  char buf[257];
  int r = -1;
  int i;

  strncpy(buf, name, 256);
  buf[256] = 0;
  strupr(buf);
  if (m_items) {
    for (i = 0; r == -1 && i < m_count; i++) {
      if (m_items[i] && m_items[i]->m_name &&
          !stricmp(buf, m_items[i]->m_name)) {
        r = i;
      }
    }
  }
  return r;
}

/* The constructor. */
void Screen::Init() {
  m_44 = 1;
  x = 0x7FFFFFFF;
  y = 0x7FFFFFFF;
  w = 0x7FFFFFFF;
  h = 0x7FFFFFFF;
  m_areaW = 0;
  m_areaH = 0;
  m_centreX = 0;
  m_centreY = 0;
  m_centreX2 = 0;
  m_centreY2 = 0;
  m_depthPlaced = 0;
  m_40 = 0;
  m_placed = 0;
  m_used = 0;
  m_ot = 0;
  m_94 = 0;
  m_prev = 0;
  m_nbLeft = 0;
  m_nbRight = 0;
  m_nbAbove = 0;
  m_nbBelow = 0;
  m_posX = 0x7FFFFFFF;
  m_posY = 0x7FFFFFFF;
  m_width = 0x7FFFFFFF;
  m_height = 0x7FFFFFFF;
  m_gapLeft = 0;
  m_gapRight = 0;
  m_gapAbove = 0;
  m_gapBelow = 0;
  m_marginLeft = 0;
  m_marginRight = 0;
  m_marginTop = 0;
  m_marginBottom = 0;
  m_align = 0x110;
  m_camera = 0;
  m_focal = 0x276000;
  m_F4 = 0x276000;
  m_depth = 0;
  m_depthScale = 0;
  m_depthStart = 0x1000;
  m_depthEnd = 0x1000;
}

int Screen::GetRect(RECT *r) {
  int ok = 0;

  if (m_placed) {
    r->x = x;
    r->y = y;
    r->w = w;
    r->h = h;
    ok = 1;
  }
  return ok;
}

/* The size set, if both are at least 2. */
int Screen::SetArea(int a, int b) {
  int r = 0;

  if (a >= 2 && b >= 2) {
    r = 1;
    m_areaW = a;
    m_areaH = b;
  }
  return r;
}

int Screen::SetLeft(Screen *a, int b) {
  m_nbLeft = a;
  m_gapLeft = b;
  m_placed = 0;
  return 1;
}

int Screen::SetRight(Screen *a, int b) {
  m_nbRight = a;
  m_gapRight = b;
  m_placed = 0;
  return 1;
}

int Screen::SetAbove(Screen *a, int b) {
  m_nbAbove = a;
  m_gapAbove = b;
  m_placed = 0;
  return 1;
}

int Screen::SetBelow(Screen *a, int b) {
  m_nbBelow = a;
  m_gapBelow = b;
  m_placed = 0;
  return 1;
}

int Screen::SetPrev(Screen *a) {
  m_prev = a;
  m_placed = 0;
  return 1;
}

int Screen::SetWidth(int a) {
  m_width = a;
  m_placed = 0;
  return 1;
}

int Screen::SetHeight(int a) {
  m_height = a;
  m_placed = 0;
  return 1;
}

int Screen::SetX(int a) {
  m_posX = a;
  m_placed = 0;
  return 1;
}

int Screen::SetY(int a) {
  m_posY = a;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginLeft(int a) {
  m_marginLeft = a;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginRight(int a) {
  m_marginRight = a;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginTop(int a) {
  m_marginTop = a;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginBottom(int a) {
  m_marginBottom = a;
  m_placed = 0;
  return 1;
}

/* At least 2 by 2. */
void ScreenRectMin(RECT *r) {
  if (r->w < 2) {
    r->w = 2;
  }
  if (r->h < 2) {
    r->h = 2;
  }
}

int Screen::PlaceNop() { return 1; }

/* Placed after the one before it (m_50), if that one is placed. */
int Screen::PlaceDepth() {
  m_depthPlaced = 1;
  if (m_prev) {
    if (m_prev->m_depthPlaced) {
      m_depthStart = m_prev->m_depthEnd + 0x1000;
    } else {
      m_depthPlaced = 0;
    }
  } else {
    m_depthStart = 0;
  }
  m_depthEnd = m_depthStart + m_depth;
  return 1;
}

/* Placed against its neighbours (m_54 left, m_58 right, m_5C above, m_60
 * below) or by its sizes and positions (0x7FFFFFFF when unset), then its
 * edges and centre; m_38 cleared if a neighbour isn't placed yet. */
// A size: absolute above 1.0 (16.16), else a fraction of the whole, stored in
// *out. Storing in each arm (not returning the value) makes a later read of the
// field a load: the original's lhu after the join where the two stores were
// cross-jumped into one.
static inline void SizeStore(short *out, int v, int *whole, int d) {
  if (v > 0x10000) {
    *out = v >> 16;
  } else {
    *out = v * (*whole - d) >> 16;
  }
}
// The same, returned
static inline int SizeFrom(int v, int *whole, int d) {
  if (v > 0x10000) {
    return v >> 16;
  }
  return v * (*whole - d) >> 16;
}

// Each leaf stores rc.w (rc.h) itself: jump2 cross-jumps those stores into the
// shared one the original's leaves jump to. A failed neighbour's block is the
// right (below) one's else, a leaf without neighbours keeps its x (y) in an
// int.
int Screen::Place() {
  int r = 0;
  RECT rc;
  Screen *a, *b;
  short e;

  m_placed = 1;
  a = m_nbLeft;
  if (a) {
    b = m_nbRight;
    if (b) {
      if (!a->m_placed || !b->m_placed) {
        goto fail_x;
      }
      rc.x = m_gapLeft + (a->x + a->w);
      rc.w = b->x - m_gapRight - rc.x + 1;
    } else {
      if (!a->m_placed) {
        goto fail_x;
      }
      rc.x = m_gapLeft + (a->x + a->w);
      if (m_width != 0x7FFFFFFF) {
        rc.w = SizeFrom(m_width, &m_areaW, 0);
      } else {
        rc.w = m_areaW - m_gapRight - rc.x;
      }
    }
  } else {
    Screen *c;

    c = m_nbRight;

    if (c) {
      if (c->m_placed) {
        e = c->x - m_gapRight;
        if (m_width != 0x7FFFFFFF) {
          SizeStore(&rc.w, m_width, &m_areaW, 0);
          rc.x = e - rc.w + 1;
        } else if (m_posX != 0x7FFFFFFF) {
          SizeStore(&rc.x, m_posX, &m_areaW, 1);
          rc.w = e - rc.x + 1;
        } else {
          rc.x = m_gapLeft;
          rc.w = e - rc.x + 1;
        }
      } else {
      fail_x:
        m_placed = 0;
      }
    } else {
      int x;

      if (m_posX != 0x7FFFFFFF) {
        x = SizeFrom(m_posX, &m_areaW, 1);
      } else {
        x = m_gapLeft;
      }
      rc.x = x;
      if (m_width != 0x7FFFFFFF) {
        rc.w = SizeFrom(m_width, &m_areaW, 0);
      } else {
        rc.w = m_areaW - m_gapRight - x;
      }
    }
  }

  if (m_placed) {
    a = m_nbAbove;
    if (a) {
      b = m_nbBelow;
      if (b) {
        if (!a->m_placed || !b->m_placed) {
          goto fail_y;
        }
        rc.y = m_gapAbove + (a->y + a->h);
        rc.h = b->y - m_gapBelow - rc.y + 1;
      } else {
        if (!a->m_placed) {
          goto fail_y;
        }
        rc.y = m_gapAbove + (a->y + a->h);
        if (m_height != 0x7FFFFFFF) {
          rc.h = SizeFrom(m_height, &m_areaH, 0);
        } else {
          rc.h = m_areaH - m_gapBelow - rc.y;
        }
      }
    } else {
      Screen *c;

      c = m_nbBelow;

      if (c) {
        if (c->m_placed) {
          int f = c->y - m_gapBelow;

          if (m_height != 0x7FFFFFFF) {
            SizeStore(&rc.h, m_height, &m_areaH, 0);
            rc.y = f - rc.h + 1;
          } else if (m_posY != 0x7FFFFFFF) {
            SizeStore(&rc.y, m_posY, &m_areaH, 1);
            rc.h = f - rc.y + 1;
          } else {
            rc.y = m_gapAbove;
            rc.h = f - rc.y;
          }
        } else {
        fail_y:
          m_placed = 0;
        }
      } else {
        int y;

        if (m_posY != 0x7FFFFFFF) {
          y = SizeFrom(m_posY, &m_areaH, 1);
        } else {
          y = m_gapAbove;
        }
        rc.y = y;
        if (m_height != 0x7FFFFFFF) {
          rc.h = SizeFrom(m_height, &m_areaH, 0);
        } else {
          rc.h = m_areaH - m_gapBelow - y;
        }
      }
    }
  }
  if (m_placed) {
    r = 1;
    ScreenRectMin(&rc);
    x = rc.x;
    w = rc.w;
    y = rc.y;
    h = rc.h;
    m_left = rc.x + m_marginLeft;
    m_right = rc.x + rc.w - 1 - m_marginRight;
    m_top = rc.y + m_marginTop;
    m_bottom = rc.y + rc.h - 1 - m_marginBottom;
    m_centreX2 = m_centreX = x + rc.w / 2;
    m_centreY2 = m_centreY = y + rc.h / 2;
  } else {
    x = 0;
    y = 0;
    w = 2;
    h = 2;
    m_left = 0;
    m_right = 1;
    m_top = 0;
    m_bottom = 1;
  }
  m_cx = (m_left + m_right) / 2;
  m_cy = (m_top + m_bottom) / 2;
  m_innerW = m_right - m_left + 1;
  m_innerH = m_bottom - m_top + 1;
  return r;
}

// The projection's derived values (chunk_65's LensUpdate, chunk_60's LensSetup)
static inline void Proj66Set(CameraLens *p) {
  int a = p->m_aspectNum * p->m_aspectScale / p->m_aspectDen;
  int t;

  p->m_curFar = p->m_far;
  p->m_curNear = p->m_near;
  p->m_curWidth = p->m_width;
  p->m_curFov = p->m_fov;
  p->m_curHeight = p->m_height;
  p->m_yScale = a;
  t = (p->m_width << 12) / (gTanTable[(p->m_fov / 2) & 0xFFF] * 2);
  p->m_focal = t;
  p->m_vFov = ratan2(p->m_height << 12, t * (a << 1)) * 2;
  p->m_yScaleSq = (p->m_yScale * p->m_yScale) >> 16;
  p->m_lodScale = (gTanTable[(p->m_curFov / 2) & 0xFFF] << 8) /
                  gTanTable[(p->m_baseFov / 2) & 0xFFF];
}

/* The view's projection given its size, then passed to its owner. */
void Screen::UpdateLens() {
  CameraLens *p = &m_lens;

  int x = w;
  int y = h;

  p->m_width = x;
  p->m_height = y;
  Proj66Set(p);
  m_focal = p->m_focal << 12;
  if (m_camera) {
    m_camera->m_lens = p;
  }
}

/* The scale set (0x1555 when gWidescreen is set), then, for n > 0, the
 * object at 0x98 (made first if there's none) given n and x through its
 * third virtual function. Returns what that returned, or 0. */
// The scale stored in both branches (the stores cross-jumped into one, the
// value left in $v0 as the original's), and the object made inside the test
// of the one if, so r stays a variable to the shared return.
int Screen::AllocOt(int a, int n, int x) {
  int r = 0;
  CameraLens *s = &m_lens;

  if (gWidescreen) {
    s->m_aspectScale = 0x1555;
  } else {
    s->m_aspectScale = 0x1000;
  }
  if (n > 0) {
    if (m_ot || (m_ot = new OtBuffer)) {
      r = m_ot->SetSize(n, x);
      s->m_otLength = n;
    }
  }
  return r;
}

void Screen::FreeOt() {
  if (m_ot) {
    delete m_ot;
  }
}

int Screen::SetDepth(int a) {
  m_depth = a;
  m_depthEnd = m_depthStart + a;
  if (a && m_ot) {
    m_depthScale = (m_ot->m_len << 18) / (a >> 6);
  } else {
    m_depthScale = 0;
  }
  m_depthPlaced = 0;
  return 1;
}

/* The entry with this id, or 0. */
VrmChunk *VrmFindChunk(int hash) {
  int i;
  VrmChunk *r = 0;

  for (i = 0; i < gVrmChunkCount; i++) {
    if (gVrmChunks[i].m_hash == hash) {
      r = &gVrmChunks[i];
      break;
    }
  }
  return r;
}

/* A pack loaded: its entries, an image sent to VRAM, the rest freed; the
 * LPAL entries' pointers made absolute. The count's and the entries'
 * stores are volatile so they keep their order, the entries' after h[1]'s
 * load, as the original's (for GCC the loads through h never alias the
 * globals, since h's base is the call's $v0). The entries' pointer e is set
 * only once: as a pseudo set once, sched1 raises its priority, and it goes
 * under DrawSync's $a0 = 0 as the original's. */
int VrmLoad(char *name) {
  int size;
  int *h = (int *)LoadFile(name, 0, &size);
  char *a;
  int y;
  char *b;
  int i;
  int n;
  int k;
  int e; // the entries
  int m;
  int d;
  int t;
  int r;
  int x;
  int m2;

  e = (int)(h + 2);
  gVrm = h;
  n = h[0];
  *(volatile int *)&gVrmChunkCount = n;
  /* The size cut to the image's end: size - (size - (x + 16)), which the
   * original computes. Written as one expression it folds to x + 16; with
   * the inner size updated in place (t) and the outer a copy (r), combine
   * can't substitute the copy across t's update. */
  t = size;
  k = h[1];
  *(VrmChunk *volatile *)&gVrmChunks = (VrmChunk *)e;
  m = n * 12;
  d = e + m;
  gVrmData = (char *)d;
  r = t;
  x = k + m;
  y = x + 8;
  a = (char *)h + y;
  y = x + 16;
  b = (char *)h + y;
  m2 = m + 16;
  k += m2;
  t -= k;
  size = r - t;
  DrawSync(0);
  LoadImage((RECT *)a, (u_long *)b);
  DrawSync(0);
  gVrm = realloc(gVrm, size);
  for (i = 0; i < gVrmChunkCount; i++) {
    if (gVrmChunks[i].m_tag == VRM_TAG_LPAL) {
      int *p = (int *)(gVrmData + gVrmChunks[i].m_offset);

      p[2] = (int)gVrmData + p[2];
    }
  }
  return 1;
}

int VrmFree(void) {
  if (gVrm) {
    free(gVrm);
    gVrm = 0;
  }
  return 1;
}

// A sector (alignment unknown, so copied as bytes)
struct CdSector {
  u8 m_00[0x9C];   // no use as a field (only its place in the struct)
  s8 m_root[0x22]; // 0x9C: a volume descriptor's root directory record
  u8 m_BE[0x742];  // no use as a field (only its place in the struct)
};
// What CdReadVolume reads: sectors 16 and 17, then the root's directory record
struct CdVolumeRead {
  CdSector m_sectors[2];
  s8 m_root[0x35];
};

// The volume (0x800D2ED0-0x800D4788): file statics over 8 bytes, which GCC
// writes as .lcomm, so this file's .bss (docs/data_map.md, ".bss")
static CdSector gCdVolume;            // the volume descriptor kept
static CdVolumeRead gCdVolumeSectors; // the sectors read
static char gCdPath[0x83]; // the path, after the directory record read

/* The disc's sector 16 read and kept; the path reset to its root, after the
 * volume's name. */
int CdReadVolume(void) {
  if (!CdReadRawRetry(0x10, (u32 *)&gCdVolumeSectors, 2)) {
    return 0;
  }
  gCdVolume = gCdVolumeSectors.m_sectors[0];
  *(RootPath *)gCdPath = *(RootPath *)gCdRootPath;
  memcpy(gCdPath - 0x35, gCdVolume.m_root, gCdVolume.m_root[0x20] + 0x21);
  return 1;
}

// The root's path, "\\": what CdReadVolume copies (an inlined strcpy), after it
// in .rodata. Defined after the function so that it isn't folded into a copy.
extern "C" const char gCdRootPath[4] __attribute__((section(".rodata"))) = "\\";

/* The CD's shell open bit. */
int CdShellOpen(void) {
  u32 res[8];

  CdControlB(1, 0, (u_char *)res);
  return (res[0] >> 4) & 1;
}

/* n sectors read from pos: at double speed, until a disk error. */
int CdReadRaw(int pos, u32 *buf, int n) {
  u_char param[8];
  u_char res[8];
  CdlLOC loc;
  int i = 0;
  int r;

  param[0] = 0x80;
  if (!CdControlB(0xE, param, res)) {
    return 0;
  }
  CdIntToPos(pos, &loc);
  if (!CdControlB(6, (u_char *)&loc, res)) {
    return 0;
  }
  do {
    r = CdReady(0, res);
    if (r == 5) {
      return 0;
    }
    if (r == 1) {
      if (!CdGetSector(buf, 0x200)) {
        return 0;
      }
      buf += 0x200;
      i++;
    }
  } while (i < n);
  return CdControlB(9, 0, res) != 0;
}

/* A CD read, tried 20 times: the drive started again when its shell was
 * opened, and for the last ten tries. */
int CdReadRawRetry(int pos, u32 *buf, int n) {
  int tries = 20;
  int opened = 0;
  int ok;

  for (;;) {
    while (CdShellOpen()) {
      opened = 1;
    }
    if (opened || tries < 10) {
      CdInit();
      opened = 0;
    }
    ok = CdReadRaw(pos, buf, n);
    if (--tries < 0) {
      return 0;
    }
    if (ok) {
      return 1;
    }
  }
}

/* The stream emptied. */
void BitStream::Clear() {
  m_words = 0;
  m_blks = 0;
  m_word = 0;
  m_blk = 0;
  m_wordsLeft = 0;
  m_halvesLeft = 0;
  m_wordCount = 0;
  m_halfCount = 0;
  m_owned = 0;
  m_size = 0;
  m_mode = 0;
  Rewind();
}

/* Back to the start. */
void BitStream::Rewind() {
  m_bit = 0;
  m_word = m_words;
  m_blk = m_blks;
  m_wordsLeft = m_wordCount;
  m_halvesLeft = m_halfCount;
}

/* The stream over the blocks first, then the words (allocated if none are
 * given); its size, what fitted. The blocks' size rounded and their share
 * are variables of their own (with bytes and n reused, 13 off). */
int BitStream::Alloc(u32 size, u32 *words, u32 cap, BitStreamBlock *blks,
                     u32 bytes) {
  int left = (size >> 2) << 2;
  int n;
  u32 by;

  cap = (cap >> 2) << 2;
  by = (bytes >> 4) << 4;
  if (blks && by) {
    int h = by >> 2;
    int m;

    m_blks = blks;
    m = h < left ? h : left;
    m_halfCount = (u32)m >> 1;
    left -= m;
  }
  if (left) {
    if (words) {
      m_words = words;
      n = cap ? (cap < (u32)left ? cap : left) : left;
    } else {
      m_words = (u32 *)malloc(left);
      m_owned = 1;
      n = left;
    }
    m_wordCount = (u32)n >> 2;
    left -= n;
  }
  return m_size = size - left;
}

/* The destructor. */
void BitStream::Free() {
  if (m_owned && m_words) {
    free(m_words);
    Clear();
  }
  Clear();
}

int BitStream::HasBuffer() {
  int r = 0;

  if (m_words || m_blks) {
    r = 1;
  }
  return r;
}

/* At the end. */
int BitStream::AtEnd() {
  int r = 0;

  if (!m_wordsLeft) {
    r = !m_halvesLeft;
  }
  return r;
}

int BitStream::Tell() { return m_size - Left(); }

int BitStream::Left() { return m_wordsLeft * 4 + m_halvesLeft * 2; }

void BitStream::Open(int mode) {
  if (m_mode) {
    Close();
  }
  Rewind();
  m_mode = mode;
  if (mode == 2) {
    SetWord(0);
  }
}

void BitStream::Close() { m_mode = 0; }

void BitStream::SetWord(u32 v) {
  if (!AtEnd()) {
    if (m_halvesLeft) {
      m_blk->m_lo = v;
      m_blk->m_hi = v >> 16;
    } else {
      *m_word = v;
    }
  }
}

u32 BitStream::GetWord() {
  u32 r = 0;

  if (!AtEnd()) {
    if (m_halvesLeft) {
      r = m_blk->m_lo | (m_blk->m_hi << 16);
    } else {
      r = *m_word;
    }
  }
  return r;
}

/* On to the next word. */
void BitStream::NextWord() {
  if (!AtEnd()) {
    if (m_halvesLeft) {
      m_halvesLeft -= 2;
      m_blk++;
    } else {
      m_wordsLeft--;
      m_word++;
    }
  }
}

/* n bits of v written. */
void BitStream::Write(int n, u32 v) {
  int pos = m_bit + n;
  u32 x;

  n = 32 - n;
  x = (v << n) >> n;
  SetWord(GetWord() | (x << m_bit));
  if (pos >= 32) {
    NextWord();
    pos -= 32;
    SetWord(m_bit ? x >> (32 - m_bit) : 0);
  }
  m_bit = pos;
}

/* n bits read, sign-extended. */
int BitStream::Read(int n) {
  int pos = m_bit + n;
  u32 v = GetWord() >> m_bit;

  if (pos >= 32) {
    NextWord();
    pos -= 32;
    if (m_bit) {
      v |= GetWord() << (32 - m_bit);
    }
  }
  m_bit = pos;
  n = 32 - n;
  return (int)(v << n) >> n;
}

/* s copied into d. */
void BitStream::Copy(BitStream *s) {
  if (s->HasBuffer()) {
    Open(2);
    s->Rewind();
    while (!AtEnd()) {
      SetWord(s->GetWord());
      NextWord();
      s->NextWord();
    }
    Rewind();
  }
}

/* v written with the first width of the list (to -1) it fits, after a 1 bit
 * (a 0 bit for each width it doesn't). */
// The range's two ends in locals (lo = -lim, hi = lim - 1), and the next
// width read in the loop's test: its copy into w goes in the back branch's
// delay slot, as the original's.
void BitStream::WriteVar(int v, ...) {
  va_list ap;
  int w;

  va_start(ap, v);
  while ((w = va_arg(ap, int)) != -1) {
    int lim = 1 << (w - 1);
    int lo = -lim;
    int hi = lim - 1;

    if (v >= lo && v <= hi) {
      Write(1, 1);
      Write(w, v);
      return;
    }
    Write(1, 0);
  }
}

/* For each width of the list (to -1), a bit: when it's set, a value of that
 * width read. */
int BitStream::ReadVar(int n, ...) {
  int r = 0;
  int w = n;
  va_list ap;

  va_start(ap, n);
  while (w != -1) {
    if (Read(1)) {
      r = Read(w);
      break;
    }
    w = va_arg(ap, int);
  }
  va_end(ap);
  return r;
}

/* A vector from an angle's sine and cosine, with s bits of fraction. */
void VecFromAngle(short *a, Vector3 *v, int s) {
  int t = 0;

  if (*a >= 0) {
    t = *(int *)rcossin_tbl[*a]; // the pair read as one word
  }
  v->vx = ((t >> 16) << 18) >> (30 - s);
  v->vy = 0;
  v->vz = (t << 18) >> (30 - s);
}

Plane *Plane::Init() {
  m_n = 0;
  m_d = 0;
  m_flip = 0;
  return this;
}

/* The plane through v with the normal n. */
void Plane::Set(Vector3 *n, Vector3 *v) {
  Vector3 *d = m_n;
  int x = n->vx;
  int y = n->vy;
  int z = n->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
  SetPoint(v);
}

/* The plane's distance set from a point on it. */
void Plane::SetPoint(Vector3 *v) {
  int x = MULSHIFT(m_n->vx, v->vx, 26);
  int y = MULSHIFT(m_n->vy, v->vy, 26);
  int z = MULSHIFT(m_n->vz, v->vz, 26);

  m_d = -(x + y + z);
  m_flip = 0;
}

/* A point's distance from a plane, on x and z only. */
int Plane::DistXZ(Vector3 *v) {
  int d;

  if (m_flip) {
    d = MULSHIFT(v->vx, -m_n->vx, 26);
    d += MULSHIFT(v->vz, -m_n->vz, 26);
  } else {
    d = MULSHIFT(v->vx, m_n->vx, 26);
    d += MULSHIFT(v->vz, m_n->vz, 26);
  }
  return d + m_d;
}

/* A point's distance from a plane. */
int Plane::Dist(Vector3 *v) {
  int vx = v->vx;
  int vy = v->vy;
  int vz = v->vz;
  int x = m_n->vx;
  int y = m_n->vy;
  int z = m_n->vz;

  if (m_flip) {
    x = -x;
    y = -y;
    z = -z;
  }
  return MULSHIFT(vx, x, 26) + MULSHIFT(vy, y, 26) + MULSHIFT(vz, z, 26) + m_d;
}

/* The kerning tables, the screen drawn to and the texture bank, this file's
 * .data (0x800C8D8C) */
struct KernTables *gKernTables = 0;
Screen *gScreen = 0;
void *gVrm = 0;
