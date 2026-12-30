#include "langimg/render.h"
#include "common.h"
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
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>
#include <stdarg.h>

/* The backdrop (the old chunk_64's tail, after the animations' file's deferred
 * inlines; docs/matching/issue-65-langimg-chunk64.md) and chunk_65's head: the
 * renderer's subdivision, to RenderVertex::MidVertex. Its data the colours
 * start; render_vertex.cpp (ProjectVertex, built without delayed branches)
 * and render_world.cpp follow it (docs/source_files.md). */

/* The backdrop's matrix: no rotation, its position seen from the camera scaled
 * by its factors, then moved back by the camera's position. */
void Backdrop::GetMatrix(Matrix *m) {
  Vector3 c;
  Vector3 v;
  int x, y, z;

  c.Zero();
  if (gCamera) {
    c.Set(gCamera->m_pos);
  }
  x = c.vx - m_posX;
  y = c.vy - m_posY;
  z = c.vz - m_posZ;
  x = MULSHIFT(x, m_scaleXZ, 12);
  y = MULSHIFT(y, m_scaleY, 12);
  z = MULSHIFT(z, m_scaleXZ, 12);
  v.vx = x * m_mul / m_divXZ;
  v.vy = y * m_mul / m_divY;
  v.vz = z * m_mul / m_divXZ;
  v += c;
  {
    int tx = v.vx;
    int ty = v.vy;
    int tz = v.vz;

    m->Identity();
    m->t[0] = tx;
    m->t[1] = ty;
    m->t[2] = tz;
  }
}

// The polygon a of n points clipped against a plane (each point's distance to
// it in m_10's high half) into b: the new count. Hand-written assembly, in its
// place between the file's functions (docs/source_files.md, "Hand-written
// assembly")
__asm__(".include \"src/langimg/clip_polygon_plane.s\"");

// Matched from 118 off aligned. What it took: each packet loop's loaded values
// as block locals set once (three per group, each dying once, so local alloc
// gives them $v0, $v1, $a0 and the packet's copy rr $a1, ahead of the loop's
// givs), rr = pk where the original copies it, the fields stored through
// ((BackdropPolyGT3 *)pk)-> and the texture's as uv0, uv1, uv2, tpage, clut
// (which gives loop.c's address givs the original's three pointers), ADD_PRIM
// (no do { } while (0) to weigh rr's uses) and the entry's index set at the top
// of each body (so its addiu is hoisted before the length's constant); the
// face's last two colours in block locals; the plane loop's own counter j and
// its own swap pointer s; the first point's address read in both lwc2s (*pts),
// so reload loads it once into $s7 as the original's.

/* A face drawn: its points transformed, clipped against the four planes in the
   scratchpad at 0x1F800010 (dropped if all are out), projected and drawn as a
   fan of triangles. */
void Backdrop::DrawFace(BackdropFace *f) {
  BackdropClipVertex a[9];
  BackdropClipVertex b[9];
  BackdropClipVertex *v, *w, *t;
  int **pts = (int **)0x1F800000;
  u32 fl;
  int n, k, gour, x, y, cnt, i, d;
  int *pl;
  int xy;
  u8 *pk;
  int abr, tp, cl;
  u_long *ot0;
  int e;

  fl = f->m_flags;
  n = ((fl >> BackdropFace::POINTS_SHIFT) & 3) + 1;
  k = n;
  v = a;
  GTE_LWC2(0, 0, *pts);
  GTE_LWC2(1, 4, *pts);
  do {
    GTE_MVMVA_LV0BK();
    k--;
    pts++;
    if (k) {
      int *q = *pts;
      x = q[0];
      y = q[1];
    }
    GTE_SWC2(9, 0, v);
    GTE_SWC2(10, 4, v);
    GTE_SWC2(11, 8, v);
    GTE_MTC2(x, 0);
    GTE_MTC2(y, 1);
    v++;
  } while (k);

  a[0].m_uvd.h.uv = f->m_uv0;
  a[1].m_uvd.h.uv = f->m_uv1;
  a[2].m_uvd.h.uv = f->m_uv2;
  a[3].m_uvd.h.uv = f->m_uv3;
  gour = fl & BackdropFace::FLAG_GOURAUD;
  if (gour) {
    int *c = f->m_colors;
    int c0 = c[0];
    int c1 = c[1];
    a[0].m_color = c0 & 0xF7FFFFFF;
    a[1].m_color = c1 & 0xF7FFFFFF;
    {
      int c2 = c[2];
      int c3 = c[3];
      a[2].m_color = c2 & 0xF7FFFFFF;
      a[3].m_color = c3 & 0xF7FFFFFF;
    }
  } else {
    int c = f->m_color & 0xF7FFFFFF;
    a[0].m_color = c;
    a[1].m_color = c;
    a[2].m_color = c;
    a[3].m_color = c;
  }

  v = a;
  w = b;
  i = 4;
  pl = (int *)0x1F800010;
  do {
    int b;
    y = pl[0];
    b = pl[1];
    GTE_CTC2(y, 16);
    GTE_CTC2(b, 17);
    int j = n;
    cnt = 0;
    t = v;
    do {
      GTE_LWC2(9, 0, t);
      GTE_LWC2(10, 4, t);
      GTE_LWC2(11, 8, t);
      j--;
      t++;
      GTE_MVMVA_B(1, 2, 3, 3, 0);
      GTE_MFC2(d, 25);
      t[-1].m_uvd.h.d = d;
      if (d < 0) {
        cnt++;
      }
    } while (j);
    if (!cnt) {
      return;
    }
    if (cnt != n) {
      n = ClipPolygonPlane(v, w, n);
      if (!n) {
        return;
      }
      BackdropClipVertex *s = v;
      v = w;
      w = s;
    }
    pl += 2;
  } while (--i);

  w = v;
  i = n;
  xy = (u16)v->m_x + (v->m_y << 16);
  do {
    GTE_MTC2(xy, 0);
    GTE_LWC2(1, 8, w);
    GTE_RTPS();
    i--;
    xy = (u16)w[1].m_x + (w[1].m_y << 16);
    GTE_SWC2(14, 0, w);
    w++;
  } while (i);

  w = v;
  v++;
  n -= 2;
  abr = (int)(fl << 19) >> 30;
  pk = gPacketNext;
  tp = f->m_tpage;
  cl = f->m_clut;
  ot0 = gOt;
  if (fl & BackdropFace::FLAG_TEXTURED) {
    if (gour) {
      do {
        u8 *rr;
        e = abr + 0x8BE;
        ((BackdropPolyGT3 *)pk)->len = 9;
        {
          int e0 = w->m_color;
          int e1 = v[0].m_color;
          int e2 = v[1].m_color;
          ((BackdropPolyGT3 *)pk)->c0 = e0;
          ((BackdropPolyGT3 *)pk)->c1 = e1;
          ((BackdropPolyGT3 *)pk)->c2 = e2;
        }
        {
          int e0 = w->m_x;
          int e1 = v[0].m_x;
          int e2 = v[1].m_x;
          ((BackdropPolyGT3 *)pk)->xy0 = e0;
          ((BackdropPolyGT3 *)pk)->xy1 = e1;
          ((BackdropPolyGT3 *)pk)->xy2 = e2;
        }
        {
          int e0 = w->m_uvd.w;
          int e1 = v[0].m_uvd.w;
          int e2 = v[1].m_uvd.w;
          rr = pk;
          ((BackdropPolyGT3 *)pk)->uv0 = e0;
          ((BackdropPolyGT3 *)pk)->uv1 = e1;
          ((BackdropPolyGT3 *)pk)->uv2 = e2;
        }
        ((BackdropPolyGT3 *)pk)->tpage = tp;
        ((BackdropPolyGT3 *)pk)->clut = cl;
        pk += sizeof(BackdropPolyGT3);
        ADD_PRIM(&ot0[e], rr);
        v++;
      } while (--n);
    } else {
      do {
        u8 *rr;
        e = abr + 0x8BE;
        ((BackdropPolyFT3 *)pk)->len = 7;
        ((BackdropPolyFT3 *)pk)->c0 = w->m_color;
        {
          int e0 = w->m_x;
          int e1 = v[0].m_x;
          int e2 = v[1].m_x;
          ((BackdropPolyFT3 *)pk)->xy0 = e0;
          ((BackdropPolyFT3 *)pk)->xy1 = e1;
          ((BackdropPolyFT3 *)pk)->xy2 = e2;
        }
        {
          int e0 = w->m_uvd.w;
          int e1 = v[0].m_uvd.w;
          int e2 = v[1].m_uvd.w;
          rr = pk;
          ((BackdropPolyFT3 *)pk)->uv0 = e0;
          ((BackdropPolyFT3 *)pk)->uv1 = e1;
          ((BackdropPolyFT3 *)pk)->uv2 = e2;
        }
        ((BackdropPolyFT3 *)pk)->tpage = tp;
        ((BackdropPolyFT3 *)pk)->clut = cl;
        pk += sizeof(BackdropPolyFT3);
        ADD_PRIM(&ot0[e], rr);
        v++;
      } while (--n);
    }
  } else {
    if (gour) {
      do {
        u8 *rr;
        e = abr + 0x8BE;
        ((BackdropPolyG3 *)pk)->len = 6;
        {
          int e0 = w->m_color;
          int e1 = v[0].m_color;
          int e2 = v[1].m_color;
          rr = pk;
          ((BackdropPolyG3 *)pk)->c0 = e0;
          ((BackdropPolyG3 *)pk)->c1 = e1;
          ((BackdropPolyG3 *)pk)->c2 = e2;
        }
        {
          int e0 = w->m_x;
          int e1 = v[0].m_x;
          int e2 = v[1].m_x;
          ((BackdropPolyG3 *)pk)->xy0 = e0;
          ((BackdropPolyG3 *)pk)->xy1 = e1;
          ((BackdropPolyG3 *)pk)->xy2 = e2;
        }
        pk += sizeof(BackdropPolyG3);
        ADD_PRIM(&ot0[e], rr);
        v++;
      } while (--n);
    } else {
      do {
        u8 *rr;
        e = abr + 0x8BE;
        ((BackdropPolyF3 *)pk)->len = 4;
        ((BackdropPolyF3 *)pk)->c0 = v[0].m_color;
        {
          int e0 = w->m_x;
          int e1 = v[0].m_x;
          int e2 = v[1].m_x;
          rr = pk;
          ((BackdropPolyF3 *)pk)->xy0 = e0;
          ((BackdropPolyF3 *)pk)->xy1 = e1;
          ((BackdropPolyF3 *)pk)->xy2 = e2;
        }
        pk += sizeof(BackdropPolyF3);
        ADD_PRIM(&ot0[e], rr);
        v++;
      } while (--n);
    }
  }
  gPacketNext = pk;
}

// vrm.h's (uninitialized: this file's .sbss, docs/data_map.md ".bss")
int D_800CBE6C, D_800CBE70, D_800CBE74, D_800CBE78, D_800CBE7C;
VrmChunk *gVrmChunks;
char *gVrmData;
int gVrmChunkCount;
int D_800CBE8C;

/* The file's data starts with the four colours a header's unused table gives
 * each file that includes it, then gRndSplitLength, which only render_world.cpp
 * (the old chunk_66) reads, before the subdivision's tables (defined at the
 * end); render_world.cpp's data follows (docs/data_map.md;
 * docs/matching/issue-66-langimg-chunk65.md, issue-67-langimg-chunk66.md). */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int gRndSplitLength = 80;
// A word after it nothing reads
static int sRndSplitUnused UNUSED = 0x400100;

extern s8 gSubdivTriTurns[];  // by the new vertices: the turns
extern s8 gSubdivTriSplit[];  // and the split
extern s8 gSubdivQuadTurns[]; // the same for four vertices
extern s8 gSubdivQuadSplit[];

/* Player i's backdrop drawn behind everything (the ordering table's entries
 * 0x8BB-0x8BF, past the depths'): the GTE's projection offset and distance set
 * for its view, the draw offset moved, its matrix (Backdrop::GetMatrix), the
 * camera's rotation turned and its y row flipped (scaled by the lens) when the
 * bike's 0x320 is set, its model's points projected into the scratchpad with
 * their clip flags, its planes copied there, the light matrix set from the
 * rotation and the faces drawn by kind; then everything put back, and the
 * screen filled with the run's colour first (a tile, half height if half). */
void Backdrop::Draw(int i, int half) {
  DVECTOR b;
  DVECTOR a;
  Matrix mat;

  if (m_object) {
    int h, ofx, ofy;
    RaceEntry *e;
    int n;
    Model *mdl;
    ModelMesh *ms;
    SVECTOR *pts;

    m_player = i;
    GTE_CFC2(h, 26);
    GTE_CTC2(m_projDist[i], 26);
    GTE_CFC2(ofx, 24);
    GTE_CFC2(ofy, 25);
    GTE_CTC2(0x8000, 24);
    GTE_CTC2(0x8000, 25);
    a.vx = 0;
    a.vy = (u8)gDrawBuffer << 8;
    b = a;
    SetDrawOffset((DR_OFFSET *)gPacketNext, (u_short *)&b);
    ADD_PRIM(gOt + 0x8BB, gPacketNext);
    gPacketNext += 0xC;
    GetMatrix(&mat);
    GteSetViewMatrix(&mat, m_scale);
    {
      CModuleMr3 *g = gRace;
      Race *hd;

      n = g->m_playerEntry[i];
      hd = g->m_race;
      e = 0;
      if (n >= 0) {
        e = &hd->m_entries[n];
      }
    }
    if (e->m_cockpitView) {
      Matrix m;
      Matrix *pm = &m;

      m.m[0][0] = 0x1000;
      m.m[1][0] = 0;
      m.m[0][1] = 0;
      m.m[2][0] = 0;
      m.m[0][2] = 0;
      {
        Matrix t;
        int c = rcossin_tbl[80][1];
        Camera *cam = gCamera;
        int s = rcossin_tbl[80][0];

        m.m[2][2] = c;
        m.m[1][1] = c;
        m.m[1][2] = -s;
        m.m[2][1] = s;
        t.Compose(pm, &cam->m_matrix);
      }
      {
        Matrix r;

        pm->Mul(&gCamera->m_matrix, &r);
        {
          CameraLens *z = gCamera->m_lens;

          if (z) {
            r.m[1][0] = MULSHIFT((int)r.m[1][0], z->m_yScale, 12);
            r.m[1][1] = MULSHIFT((int)r.m[1][1], z->m_yScale, 12);
            r.m[1][2] = MULSHIFT((int)r.m[1][2], z->m_yScale, 12);
            r.t[1] = MULSHIFT(r.t[1], z->m_yScale, 12);
          }
        }
        r.m[1][0] = -r.m[1][0];
        r.m[1][1] = -r.m[1][1];
        r.m[1][2] = -r.m[1][2];
        GTE_SET_ROT_V(&r);
      }
    }
    {
      Cobjet *l = m_object;
      int v;

      n = l->m_lodCount;
      v = 0;
      if (n <= 0) {
        v = n - 1;
      }
      l->m_lod = v;
      mdl = gModels->m_items[l->m_lods[v]];
    }
    ms = mdl->m_mesh;
    pts = ms->m_points;
    if (ms->m_faceCount) {
      int k = ms->m_pointCount;
      SVECTOR *p = pts;
      u8 *clip;
      int *d;
      int j;
      BackdropFace *f;
      Model *m2;

      GTE_LWC2(0, 0, p);
      GTE_LWC2(1, 4, p);
      p++;
      clip = (u8 *)0x1F80002F;
      do {
        int xy, z, fl;

        GTE_RTPS_B();
        xy = *(int *)&p->vx;
        z = (u16)p->vz;
        p++;
        clip++;
        k--;
        GTE_CFC2(fl, 31);
        GTE_MTC2(xy, 0);
        GTE_MTC2(z, 1);
        *clip = (fl >> 13) & 0x3F;
      } while (k);
      d = (int *)0x1F800010;
      {
        int q;

        for (q = 0; q < 5; q++) {
          if (q != 1) {
            d[0] = ((m_planes[0][q].vx >> 14) & 0xFFFF) +
                   ((m_planes[0][q].vy >> 14) << 16);
            d[1] = m_planes[0][q].vz >> 14;
            d += 2;
          }
        }
      }
      GTE_LIGHT_FROM_RT();
      f = (BackdropFace *)ms->m_faces;
      j = 0;
      // The faces through a copy of the model's pointer, the loop in a
      // do { } while (0): global alloc's order then gives the list's
      // address and the view, the model and the planes' constant 1, the
      // original's registers (a workaround).
      m2 = mdl;
      do {
        for (; j < 25; j++) {
          int c = m2->m_codes[j];
          int t;

          if (!c) {
            break;
          }
          t = c & 0x3F;
          c >>= 6;
          switch (t - 5) {
          case 0:
          case 2:
          case 8:
          case 9:
            DrawTris(pts, f, c);
            break;
          case 4:
          case 6:
          case 10:
          case 11:
            DrawQuads(pts, f, c);
            break;
          }
          f += c;
        }
      } while (0);
    }
    b.vx += ofx >> 16;
    b.vy += ofy >> 16;
    SetDrawOffset((DR_OFFSET *)gPacketNext, (u_short *)&b);
    ADD_PRIM(gOt + 0x8BF, gPacketNext);
    gPacketNext += 0xC;
    GTE_CTC2(ofx, 24);
    GTE_CTC2(ofy, 25);
    GTE_CTC2(h, 26);
  }
  {
    PacketTile *p = (PacketTile *)gPacketNext;
    Screen *s;
    int h;

    p->rgbc.both = gRace->m_race->m_settings->m_bgRgb; // the screen's colour
    s = gScreen;
    {
      int t = s->w;
      p->w = t;
    }
    h = s->h;
    p->h = h;
    {
      int t = s->x;
      p->x0 = t;
    }
    {
      int t = s->y;
      p->y0 = t;
    }
    if (half) {
      p->h = (short)h / 2;
    }
    p->tag = 0x3000000;
    p->rgbc.b.code = GPU_TILE;
    ADD_PRIM(gOt + 0x8BF, gPacketNext);
    gPacketNext += 0x10;
  }
}

/* The n faces of three points drawn: each point's vertex put in the
 * scratchpad, and the face drawn unless all three are clipped by one plane.
 * The pointer starts one face before the first, the third index is read
 * through a cast (through the union's u16 its load came after the first
 * store), and the clip flags are read into locals before they're and-ed. */
void Backdrop::DrawTris(SVECTOR *v, BackdropFace *f, int n) {
  int i = n;
  u8 *clip = (u8 *)0x1F800030;

  f--;
  for (; i; i--) {
    int i0, i1, i2;
    int c0, c1, c2;

    f++;
    i1 = f->m_p01;
    // m_p2 read through the word's address: f->m_p2 schedules the load
    // elsewhere (the build differs)
    i2 = *(u16 *)&f->m_p2w;
    i0 = i1 & 0xFFFF;
    i1 >>= 16;

    ((SVECTOR **)0x1F800000)[0] = &v[i0];
    ((SVECTOR **)0x1F800000)[1] = &v[i1];
    ((SVECTOR **)0x1F800000)[2] = &v[i2];
    c0 = clip[i0];
    c1 = clip[i1];
    c2 = clip[i2];
    if (!(c0 & c1 & c2)) {
      DrawFace(f);
    }
  }
}

/* As DrawTris, with four points. */
void Backdrop::DrawQuads(SVECTOR *v, BackdropFace *f, int n) {
  int i = n;
  u8 *clip = (u8 *)0x1F800030;

  f--;
  for (; i; i--) {
    int i0, i1, i2, i3;
    int c0, c1, c2, c3;

    f++;
    i1 = f->m_p01;
    i3 = f->m_p2w;
    i0 = i1 & 0xFFFF;
    i1 >>= 16;
    i2 = i3 & 0xFFFF;
    i3 >>= 16;

    ((SVECTOR **)0x1F800000)[0] = &v[i0];
    ((SVECTOR **)0x1F800000)[1] = &v[i1];
    ((SVECTOR **)0x1F800000)[2] = &v[i2];
    ((SVECTOR **)0x1F800000)[3] = &v[i3];
    c0 = clip[i0];
    c1 = clip[i1];
    c2 = clip[i2];
    c3 = clip[i3];
    if (!(c0 & c1 & c2 & c3)) {
      DrawFace(f);
    }
  }
}

// A plane's normal set (chunk_06's Vector3::Set): each call's address computed
// from the view and i on its own, as the original does
static inline void SetPlane(Vector3 *p, int x, int y, int z) {
  p->vx = x;
  p->vy = y;
  p->vz = z;
}

/* A view's five planes from a projection of its own. The projection's body
 * is LensUpdate's written out: as an inline function GCC called it. The
 * angle is read back from the projection, as chunk_06's Frustum::Transform does
 * (from a register, GCC folds the / 2 into ratan2's * 2). */
void Backdrop::SetView(int i, Screen *v, int d) {
  CameraLens q;
  CameraLens *p = &q;
  int a, t, k, c, j;

  p->m_far = 200;
  p->m_near = 150;
  p->m_otLength = 0x800;
  p->m_aspectNum = 0x37;
  p->m_width = 0x200;
  p->m_aspectDen = 0x4C;
  p->m_height = 0x100;
  p->m_baseFov = 0x2AA;
  p->m_fov = 0x2AA;
  p->m_aspectScale = 0x1000;
  LensUpdate(p);
  p->m_baseFov = d;
  p->m_width = v->w;
  p->m_height = v->h;
  a = p->m_aspectNum * p->m_aspectScale / p->m_aspectDen;
  p->m_curFar = p->m_far;
  p->m_curNear = p->m_near;
  p->m_curWidth = p->m_width;
  p->m_curHeight = p->m_height;
  p->m_curFov = p->m_fov;
  p->m_yScale = a;
  t = (p->m_width << 12) / (gTanTable[(p->m_fov / 2) & 0xFFF] * 2);
  p->m_focal = t;
  p->m_vFov = ratan2(p->m_height << 12, t * (a << 1)) * 2;
  k = (p->m_curFov / 2) & 0xFFF;
  c = (gTanTable[k] << 8) / gTanTable[(p->m_baseFov / 2) & 0xFFF];
  m_projDist[i] = p->m_focal;
  SetPlane(&m_planes[i][0], -rcossin_tbl[k][1] << 14, 0,
           -rcossin_tbl[k][0] << 14);
  SetPlane(&m_planes[i][1], 0, 0, 0xFC000000);
  SetPlane(&m_planes[i][2], rcossin_tbl[k][1] << 14, 0,
           -rcossin_tbl[k][0] << 14);
  j = (p->m_vFov / 2) & 0xFFF;
  SetPlane(&m_planes[i][3], 0, -rcossin_tbl[j][1] << 14,
           -rcossin_tbl[j][0] << 14);
  SetPlane(&m_planes[i][4], 0, rcossin_tbl[j][1] << 14,
           -rcossin_tbl[j][0] << 14);
  p->m_yScaleSq = (p->m_yScale * p->m_yScale) >> 16;
  p->m_lodScale = c;
}

void LensUpdate(CameraLens *p) {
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

// The original moves c into $a2 again for RenderVertex::FaceOnScreen
// (CLOBBER_REG: GCC sees it's still there and drops the move) and sets k after
// the prologue's stores (DELAY_SLOT_BARRIER).
void RenderVertex::SubdivTri(RenderVertex *a, RenderVertex *b,
                             RenderVertex *c) {
  register RenderState *rs asm("$25");
  int k;
  RenderVertex *save;
  RenderVertex *ab, *bc, *ca;
  u8 fa, fb, fc;
  int all;
  s8 any;
  int n;

  DELAY_SLOT_BARRIER();
  k = 0;
  save = rs->m_freeVtx;
  rs->m_subdivLeft--;
  fa = a->m_uvBytes[3];
  fb = b->m_uvBytes[3];
  fc = c->m_uvBytes[3];
  all = fc & (fa & fb);
  any = fc | (fa | fb);
  if (all) {
    goto done;
  }
  CLOBBER_REG("$6");
  if (!any && !a->FaceOnScreen(b, c, c)) {
    goto done;
  }
  if (!rs->m_subdivLeft) {
    goto draw;
  }
  ab = a->SplitEdge(b);
  if (ab) {
    k = 1;
  }
  bc = b->SplitEdge(c);
  if (bc) {
    k += 2;
  }
  ca = c->SplitEdge(a);
  if (ca) {
    k += 4;
  }
  if (!k) {
    goto draw;
  }
  k--;
  n = gSubdivTriTurns[k];
  k = gSubdivTriSplit[k];
  if (n) {
    do {
      RenderVertex *t = a;

      a = b;
      b = c;
      c = t;
      t = ab;
      ab = bc;
      bc = ca;
      ca = t;
    } while (--n);
  }
  switch (k) {
  case 0:
    RenderVertex::SubdivTri(a, ab, c);
    RenderVertex::SubdivTri(ab, b, c);
    goto done;
  case 1:
    RenderVertex::SubdivQuad(a, ab, bc, c);
    RenderVertex::SubdivTri(ab, b, bc);
    goto done;
  case 2:
    RenderVertex::SubdivTri(ab, b, bc);
    RenderVertex::SubdivTri(ab, ca, a);
    RenderVertex::SubdivTri(ab, bc, ca);
    RenderVertex::SubdivTri(bc, c, ca);
    goto done;
  }
draw:
  a->DrawQuad(b, c, a);
done:
  rs->m_freeVtx = save;
  rs->m_subdivLeft++;
}

// The original moves d into $a3 again for RenderVertex::FaceOnScreen
// (CLOBBER_REG: GCC sees it's still there and drops the move) and makes its
// last stores before the epilogue's loads (DELAY_SLOT_BARRIER).
void RenderVertex::SubdivQuad(RenderVertex *a, RenderVertex *b, RenderVertex *c,
                              RenderVertex *d) {
  register RenderState *rs asm("$25");
  int k;
  RenderVertex *save;
  RenderVertex *ab, *bc, *cd, *da, *m;
  int all;
  s8 any;
  int n;

  k = 0;
  save = rs->m_freeVtx;
  rs->m_subdivLeft--;
  all =
      d->m_uvBytes[3] & (c->m_uvBytes[3] & (a->m_uvBytes[3] & b->m_uvBytes[3]));
  any =
      d->m_uvBytes[3] | (c->m_uvBytes[3] | (a->m_uvBytes[3] | b->m_uvBytes[3]));
  if (all) {
    goto done;
  }
  CLOBBER_REG("$7");
  if (!any && !a->FaceOnScreen(b, c, d)) {
    goto done;
  }
  if (!rs->m_subdivLeft) {
    goto draw;
  }
  ab = a->SplitEdge(b);
  if (ab) {
    k = 1;
  }
  bc = b->SplitEdge(c);
  if (bc) {
    k += 2;
  }
  cd = c->SplitEdge(d);
  if (cd) {
    k += 4;
  }
  da = d->SplitEdge(a);
  if (da) {
    k += 8;
  }
  if (!k) {
    goto draw;
  }
  k--;
  n = gSubdivQuadTurns[k];
  k = gSubdivQuadSplit[k];
  if (n) {
    do {
      m = a;
      a = b;
      b = c;
      c = d;
      d = m;
      m = ab;
      ab = bc;
      bc = cd;
      cd = da;
      da = m;
    } while (--n);
  }
  if (k != 2) {
    m = rs->m_freeVtx++;
    a->MidVertex(c, m);
  }
  switch (k) {
  case 0:
    RenderVertex::SubdivTri(m, c, d);
    RenderVertex::SubdivQuad(a, ab, m, d);
    RenderVertex::SubdivQuad(ab, b, c, m);
    goto done;
  case 1:
    RenderVertex::SubdivQuad(a, ab, m, d);
    RenderVertex::SubdivQuad(ab, b, bc, m);
    RenderVertex::SubdivQuad(m, bc, c, d);
    goto done;
  case 2:
    RenderVertex::SubdivQuad(a, ab, cd, d);
    RenderVertex::SubdivQuad(ab, b, c, cd);
    goto done;
  case 3:
    RenderVertex::SubdivTri(m, a, ab);
    RenderVertex::SubdivTri(m, d, a);
    RenderVertex::SubdivTri(m, cd, d);
    RenderVertex::SubdivQuad(ab, b, bc, m);
    RenderVertex::SubdivQuad(m, bc, c, cd);
    goto done;
  case 4:
    RenderVertex::SubdivQuad(a, ab, m, da);
    RenderVertex::SubdivQuad(ab, b, bc, m);
    RenderVertex::SubdivQuad(da, m, cd, d);
    RenderVertex::SubdivQuad(m, bc, c, cd);
    goto done;
  }
draw:
  a->DrawQuad(b, c, d);
done:
  rs->m_freeVtx = save;
  rs->m_subdivLeft++;
  DELAY_SLOT_BARRIER();
}

/* A face's screen bounds tested against the renderer's: 0 when it's wholly
 * outside them. The last test's failure is a goto to a return 0 of its own
 * (with a return, GCC folds the test into slt/xori), and the original keeps
 * the return 1 out of that branch's delay slot: DELAY_SLOT_BARRIER. */
int RenderVertex::FaceOnScreen(RenderVertex *b, RenderVertex *c,
                               RenderVertex *d) {
  register RenderState *rs asm("$25");
  int lo, hi, lo2, hi2;

  lo = hi = m_screen[0];
  if (b->m_screen[0] < lo) {
    lo = b->m_screen[0];
  }
  if (hi < b->m_screen[0]) {
    hi = b->m_screen[0];
  }
  if (c->m_screen[0] < lo) {
    lo = c->m_screen[0];
  }
  if (hi < c->m_screen[0]) {
    hi = c->m_screen[0];
  }
  if (d->m_screen[0] < lo) {
    lo = d->m_screen[0];
  }
  if (hi < d->m_screen[0]) {
    hi = d->m_screen[0];
  }
  if (hi >= rs->m_x0 && rs->m_x1 >= lo) {
    lo2 = hi2 = m_screen[1];
    if (b->m_screen[1] < lo2) {
      lo2 = b->m_screen[1];
    }
    if (hi2 < b->m_screen[1]) {
      hi2 = b->m_screen[1];
    }
    if (c->m_screen[1] < lo2) {
      lo2 = c->m_screen[1];
    }
    if (hi2 < c->m_screen[1]) {
      hi2 = c->m_screen[1];
    }
    if (d->m_screen[1] < lo2) {
      lo2 = d->m_screen[1];
    }
    if (hi2 < d->m_screen[1]) {
      hi2 = d->m_screen[1];
    }
    if (hi2 < rs->m_y0) {
      return 0;
    }
    if (rs->m_y1 < lo2) {
      goto none;
    }
    DELAY_SLOT_BARRIER();
    return 1;
  }
  return 0;
none:
  return 0;
}

/* An edge split: a new vertex from the pool when its length on the screen,
 * less the nearer depth's share, is over the state's 0x22 (always, when either
 * end is flagged). The default length is set after a barrier
 * (DELAY_SLOT_BARRIER): before the prologue's stores, it moved the vertices'
 * copies into other registers. */
RenderVertex *RenderVertex::SplitEdge(RenderVertex *b) {
  register RenderState *rs asm("$25");
  int d;

  DELAY_SLOT_BARRIER();
  d = 0x400;
  if (!m_uvSigned[3] && !b->m_uvSigned[3]) {
    int dx = m_screen[0] - b->m_screen[0];
    int dy = m_screen[1] - b->m_screen[1];
    int z = m_zDepth[1];

    if (b->m_zDepth[1] < z) {
      z = b->m_zDepth[1];
    }
    if (dx < 0) {
      dx = -dx;
    }
    if (dy < 0) {
      dy = -dy;
    }
    d = dx + dy + (dy >> 1) - (z >> 7);
  }
  if (rs->m_splitLength < d) {
    RenderVertex *m = rs->m_freeVtx++;

    MidVertex(b, m);
    return m;
  }
  return 0;
}

/* The vertex halfway between a and b: its position projected (the screen
 * position at 0x0C, the depth at 6), its colours averaged, and its flags at
 * 0x11 and 0x13 set from the GTE's (2 when any of their bits is set). The
 * barrier at the top (DELAY_SLOT_BARRIER, as in RenderVertex::SplitEdge) keeps
 * the copy of m out of $a2 first: sched1 otherwise moves it down to m's first
 * use and the pitch y can't take $a2. The depth's sum in a variable of its own,
 * halved after the pitch, keeps it one local ($t0) loaded fifth. */
void RenderVertex::MidVertex(RenderVertex *b, RenderVertex *m) {
  int x, y;
  u32 c, c2, w, w2;
  u32 f, g;
  int d;

  DELAY_SLOT_BARRIER();
  x = (m_pos[0] + b->m_pos[0]) >> 1;
  y = (m_pos[1] + b->m_pos[1]) >> 1;
  int z = m_zDepth[0] + b->m_zDepth[0];
  y <<= 16;
  x &= 0xFFFF;
  y += x;
  z >>= 1;
  GTE_MTC2(y, 0);
  GTE_MTC2(z, 1);
  GTE_RTPS();
  c = m_uv;
  c2 = b->m_uv;
  w = m_colour;
  w2 = b->m_colour;
  m->m_posWord = y;
  m->m_zDepth[0] = z;
  m->m_uv = (c + c2) >> 1;
  m->m_colour = ((w + w2) & 0xFEFEFE) >> 1;
  GTE_CFC2(g, 31);
  f = g >> 13;
  GTE_SWC2(14, 0xC, m);
  GTE_MFC2(d, 19);
  m->m_zDepth[1] = d;
  if ((int)(f & 0x3F) > 0) {
    m->m_uvBytes[1] = 2;
  } else {
    m->m_uvBytes[1] = 0;
  }
  if ((int)(f & 0x3C) > 0) {
    m->m_uvBytes[3] = 2;
  } else {
    m->m_uvBytes[3] = 0;
  }
  DELAY_SLOT_BARRIER();
}

/* The subdivisions' tables, this file's .data (0x800C8D5C) */
s8 gSubdivTriTurns[8] = {0, 1, 0, 2, 2, 1, 0, 0};
s8 gSubdivTriSplit[8] = {0, 0, 1, 0, 1, 1, 2, 0};
s8 gSubdivQuadTurns[16] = {0, 1, 0, 2, 0, 1, 0, 3, 3, 1, 3, 2, 2, 1, 0, 0};
s8 gSubdivQuadSplit[16] = {0, 0, 1, 0, 2, 1, 3, 0, 1, 2, 3, 1, 3, 3, 4, 0};
