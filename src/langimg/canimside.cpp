#include "common.h"
#include "gte.h"
#include "langimg/backdrop.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"
#include "stdarg.h"

/* The animations' third file (canim.cpp): CanimSide, a model's polygons'
 * texture coordinates and colours; its data is its vtable. */

CanimSideKey::CanimSideKey() { m_polys = 0; }

CanimSide::CanimSide() {
  m_id = 1;
  m_model = -1;
  m_keys = 0;
  m_prims = 0;
}

CanimSide::~CanimSide() {
  if (m_prims) {
    delete[] m_prims;
    m_prims = 0;
  }
}

/* The step started: with a key, snapped to it, or its polygons' texture pages
 * and CLUTs set from the key's and their state kept; then the base's start. */
void CanimSide::Start(int a, int b, int c, int d) {
  if (m_key) {
    if (c) {
      ApplyKey();
    } else {
      int i = m_count - 1;
      CanimPoly *poly = &m_polys[i];
      int *idx = &m_prims[i];
      u32 *c0 = poly->m_rgb;
      MeshFace *prims = ((Model *)gModels->m_items[m_model])->Faces();
      CanimPoly *src = &((CanimSideKey *)m_key)->m_polys[i];

      do {
        MeshFace *p = &prims[*idx];
        int k;

        p->m_tex.m_tpage = src->m_tpage;
        p->m_tex.m_clut = src->m_clut;
        ((BackdropFace *)p)->SetTexturePage();
        if ((p->m_flags & 0x20004) == 0x20000) {
          *c0 &= 0xFF000000;
          *c0 |= (u32)p->m_colours & 0xFFFFFF;
        }
        k = (p->m_flags & 0x18000000) >> 27;
        do {
          u8 *ca, *cb;

          if ((p->m_flags & 0x20004) == 0x20004) {
            ((u32 *)poly)[k + 2] &= 0xFF000000;
            ((u32 *)poly)[k + 2] |= p->m_colours[k] & 0xFFFFFF;
          }
          cb = &poly->m_u[k];
          ca = cb;
          cb += 4;
          switch (k) {
          case 0:
            *ca = p->m_tex.m_u0;
            *cb = p->m_tex.m_v0;
            break;
          case 1:
            *ca = p->m_tex.m_u1;
            *cb = p->m_tex.m_v1;
            break;
          case 2:
            *ca = p->m_tex.m_u2;
            *cb = p->m_tex.m_v2;
            break;
          case 3:
            *ca = p->m_tex.m_u3;
            *cb = p->m_tex.m_v3;
            break;
          }
        } while (--k >= 0);
        src--;
        c0 -= 9;
        poly--;
        idx--;
      } while (--i >= 0);
    }
  }
  CanimBase::Start(a, b, c, d);
}

void CanimSide::ApplyKey() {
  if (m_key) {
    int i = m_count - 1;
    CanimPoly *dst = &m_polys[i];
    CanimPoly *poly = &((CanimSideKey *)m_key)->m_polys[i];
    MeshFace *prims = ((Model *)gModels->m_items[m_model])->Faces();
    int *idx = &m_prims[i];

    do {
      MeshFace *p;
      u32 f;
      int k;

      *dst = *poly;
      p = &prims[*idx];
      f = p->m_flags;
      if ((f & 0x20004) == 0x20000) {
        p->m_colours = (u32 *)((u32)p->m_colours & 0xFF000000);
        p->m_colours = (u32 *)((u32)p->m_colours | (poly->m_rgb[0] & 0xFFFFFF));
      }
      k = (f & 0x18000000) >> 27;
      do {
        u8 a, b;

        if ((p->m_flags & 0x20004) == 0x20004) {
          p->m_colours[k] &= 0xFF000000;
          p->m_colours[k] |= ((u32 *)poly)[k + 2] & 0xFFFFFF;
        }
        a = poly->m_u[k];
        b = poly->m_v[k];
        switch (k) {
        case 0:
          p->m_tex.m_u0 = a;
          p->m_tex.m_v0 = b;
          break;
        case 1:
          p->m_tex.m_u1 = a;
          p->m_tex.m_v1 = b;
          break;
        case 2:
          p->m_tex.m_u2 = a;
          p->m_tex.m_v2 = b;
          break;
        case 3:
          p->m_tex.m_u3 = a;
          p->m_tex.m_v3 = b;
          break;
        }
      } while (--k >= 0);
      dst--;
      poly--;
      idx--;
    } while (--i >= 0);
  }
}

/* Its polygons given its model's primitives' colours and UVs
 * (CanimSide::SetPrims the other way round): the step's start kept. */
void CanimSide::KeepState() {
  int i = m_count - 1;
  CanimPoly *poly = &m_polys[i];
  MeshFace *prims = ((Model *)gModels->m_items[m_model])->Faces();
  int *idx = &m_prims[i];
  u32 *c0 = poly->m_rgb;

  do {
    MeshFace *p = &prims[*idx];
    int k;

    if ((p->m_flags & 0x20004) == 0x20000) {
      *c0 &= 0xFF000000;
      *c0 |= (u32)p->m_colours & 0xFFFFFF;
    }
    k = (p->m_flags & 0x18000000) >> 27;
    do {
      u8 *ca, *cb;

      if ((p->m_flags & 0x20004) == 0x20004) {
        ((u32 *)poly)[k + 2] &= 0xFF000000;
        ((u32 *)poly)[k + 2] |= p->m_colours[k] & 0xFFFFFF;
      }
      // k + poly, then + 4: the original adds the index first (poly->m_v + k
      // gives poly + k shared with ca, then + 4 in another order).
      cb = &((u8 *)k)[(int)poly];
      cb += 4;
      ca = &poly->m_u[k];
      switch (k) {
      case 0:
        *cb = p->m_tex.m_u0;
        *ca = p->m_tex.m_v0;
        break;
      case 1:
        *cb = p->m_tex.m_u1;
        *ca = p->m_tex.m_v1;
        break;
      case 2:
        *cb = p->m_tex.m_u2;
        *ca = p->m_tex.m_v2;
        break;
      case 3:
        *cb = p->m_tex.m_u3;
        *ca = p->m_tex.m_v3;
        break;
      }
    } while (--k >= 0);
    c0 -= 9;
    poly--;
    idx--;
  } while (--i >= 0);
}

/* The model's primitives given the key's polygons' colours and UVs. */
int CanimSide::SetPrims(CanimSideKey *s, int *m) {
  int i = m_count - 1;
  CanimPoly *a = &s->m_polys[i];
  int *idx = &m_prims[i];
  MeshFace *prims = ((Model *)m)->Faces();

  do {
    MeshFace *p = &prims[*idx];
    int k;

    if ((p->m_flags & 0x20004) == 0x20000) {
      *(u32 *)&p->m_colours &= 0xFF000000;
      *(u32 *)&p->m_colours |= a->m_rgb[0] & 0xFFFFFF;
    }
    k = (p->m_flags & 0x18000000) >> 27;
    do {
      u8 ca, cb;

      if ((p->m_flags & 0x20004) == 0x20004) {
        p->m_colours[k] &= 0xFF000000;
        p->m_colours[k] |= ((u32 *)a)[k + 2] & 0xFFFFFF;
      }
      ca = a->m_u[k];
      cb = a->m_v[k];
      switch (k) {
      case 0:
        p->m_tex.m_u0 = ca;
        p->m_tex.m_v0 = cb;
        break;
      case 1:
        p->m_tex.m_u1 = ca;
        p->m_tex.m_v1 = cb;
        break;
      case 2:
        p->m_tex.m_u2 = ca;
        p->m_tex.m_v2 = cb;
        break;
      case 3:
        p->m_tex.m_u3 = ca;
        p->m_tex.m_v3 = cb;
        break;
      }
    } while (--k >= 0);
    a--;
    idx--;
  } while (--i >= 0);
  return 1;
}

/* The model's primitives given the colours between the key's polygons and its
 * own, by its progress. */
// Each colour is b + (a - b) * t / 0x10000 written out, b's read first: an
// inline taking a and b evaluates a's address first, and the loop's pointers
// into b then come after a's. The corners' colours go through their words'
// addresses (((u8 *)&a->m_rgb[k])[j]), which keeps a + k * 4 + 8 for the first
// byte and a + k * 4 for the others, as the original. b is declared and stepped
// before a, which gives its pointers the original's registers.
int CanimSide::BlendPrims(CanimSideKey *s, int *m) {
  int i = m_count - 1;
  CanimPoly *b = &m_polys[i];
  CanimPoly *a = &s->m_polys[i];
  int *idx = &m_prims[i];
  MeshFace *prims = ((Model *)m)->Faces();

  do {
    MeshFace *p = &prims[*idx];
    u32 f;
    int k;
    int c = a->m_tpage; // stored as read (the original's sh of the loaded byte)

    if (c == 0x40) {
      p->m_tex.m_tpage = c;
      ((BackdropFace *)p)->SetTexturePage();
    }
    f = p->m_flags;
    if ((f & 0x20004) == 0x20000) {
      p->m_rgb[0] = b->m_rgbc[0][0] +
                    (a->m_rgbc[0][0] - b->m_rgbc[0][0]) * m_progress / 0x10000;
      p->m_rgb[1] = b->m_rgbc[0][1] +
                    (a->m_rgbc[0][1] - b->m_rgbc[0][1]) * m_progress / 0x10000;
      p->m_rgb[2] = b->m_rgbc[0][2] +
                    (a->m_rgbc[0][2] - b->m_rgbc[0][2]) * m_progress / 0x10000;
    }
    k = (f & 0x18000000) >> 27;
    do {
      u8 ca, cb;

      if ((p->m_flags & 0x20004) == 0x20004) {
        ((u8 *)&p->m_colours[k])[0] =
            ((u8 *)&b->m_rgb[k])[0] +
            (((u8 *)&a->m_rgb[k])[0] - ((u8 *)&b->m_rgb[k])[0]) * m_progress /
                0x10000;
        ((u8 *)&p->m_colours[k])[1] =
            ((u8 *)&b->m_rgb[k])[1] +
            (((u8 *)&a->m_rgb[k])[1] - ((u8 *)&b->m_rgb[k])[1]) * m_progress /
                0x10000;
        ((u8 *)&p->m_colours[k])[2] =
            ((u8 *)&b->m_rgb[k])[2] +
            (((u8 *)&a->m_rgb[k])[2] - ((u8 *)&b->m_rgb[k])[2]) * m_progress /
                0x10000;
      }
      ca = b->m_u[k] + (a->m_u[k] - b->m_u[k]) * m_progress / 0x10000;
      cb = b->m_v[k] + (a->m_v[k] - b->m_v[k]) * m_progress / 0x10000;
      switch (k) {
      case 0:
        p->m_tex.m_u0 = ca;
        p->m_tex.m_v0 = cb;
        break;
      case 1:
        p->m_tex.m_u1 = ca;
        p->m_tex.m_v1 = cb;
        break;
      case 2:
        p->m_tex.m_u2 = ca;
        p->m_tex.m_v2 = cb;
        break;
      case 3:
        p->m_tex.m_u3 = ca;
        p->m_tex.m_v3 = cb;
        break;
      }
    } while (--k >= 0);
    b--;
    a--;
    idx--;
  } while (--i >= 0);
  return 1;
}

/* Was chunk_51's head: CanimSide's update, CanimVertex
 * (docs/matching/issue-52-langimg-chunk51.md) */

// The vector "To" calls go through a void type (vecmath.h's VecOpK, SVecOp3):
// with the pointer return, CanimVertex::Update's first copy loads x and y into
// $v0 and $v1 the other way round

int CanimSide::Update() {
  int r = 0;

  if (CanimBase::Update()) {
    CanimSideKey *a = (CanimSideKey *)m_nextKey;
    CanimSideKey *b = (CanimSideKey *)m_endKey;

    if (a || b) {
      int *t = gModels->m_items[m_model];

      if (!a) {
        a = b;
      }
      if (m_duration <= 0) {
        r = SetPrims(a, t);
      } else {
        r = BlendPrims(a, t);
      }
    }
  }
  return r;
}

CanimKey *CanimSide::NewKey() { return new CanimSideKey; }
