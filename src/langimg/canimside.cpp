#include "common.h"
#include "langimg/backdrop.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/mesh.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"

/* The animations' third file (canim.cpp): CanimSide, a model's polygons'
 * texture coordinates and colours; its data is its vtable. */

CanimSideKey::CanimSideKey() { m_polys = 0; }

CanimSide::CanimSide() {
  m_id = KIND_SIDE;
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
// Here, in ApplyKey, KeepState and SetPrims a corner's colour is the
// polygon's word k + 2 (((u32 *)poly)[k + 2], past m_u and m_v), as the
// original's k * 4 + 8 before the polygon's address: poly->m_rgb[k] adds the 8
// to poly first and changes 3 instructions in each.
void CanimSide::Start(int duration, int dir, int snap, int late) {
  if (m_key) {
    if (snap) {
      ApplyKey();
    } else {
      int i = m_count - 1;
      CanimPoly *poly = &m_polys[i];
      int *primIndex = &m_prims[i];
      u32 *colour = poly->m_rgb;
      MeshFace *prims = gModels->m_items[m_model]->Faces();
      CanimPoly *src = &((CanimSideKey *)m_key)->m_polys[i];

      do {
        MeshFace *face = &prims[*primIndex];
        int k;

        face->m_tex.m_tpage = src->m_tpage;
        face->m_tex.m_clut = src->m_clut;
        ((BackdropFace *)face)->SetTexturePage();
        if ((face->m_flags &
             (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
            MeshFace::FLAG_COLOURED) {
          *colour &= ~MESH_FACE_COLOUR_MASK;
          *colour |= face->m_colour & MESH_FACE_COLOUR_MASK;
        }
        k = (face->m_flags & MESH_FACE_LAST_POINT_MASK) >>
            MESH_FACE_LAST_POINT_SHIFT;
        do {
          u8 *uByte, *vByte;

          if ((face->m_flags &
               (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
              (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) {
            ((u32 *)poly)[k + 2] &= ~MESH_FACE_COLOUR_MASK;
            ((u32 *)poly)[k + 2] |= face->m_colours[k] & MESH_FACE_COLOUR_MASK;
          }
          vByte = &poly->m_u[k];
          uByte = vByte;
          vByte += 4;
          switch (k) {
          case 0:
            *uByte = face->m_tex.m_u0;
            *vByte = face->m_tex.m_v0;
            break;
          case 1:
            *uByte = face->m_tex.m_u1;
            *vByte = face->m_tex.m_v1;
            break;
          case 2:
            *uByte = face->m_tex.m_u2;
            *vByte = face->m_tex.m_v2;
            break;
          case 3:
            *uByte = face->m_tex.m_u3;
            *vByte = face->m_tex.m_v3;
            break;
          }
        } while (--k >= 0);
        src--;
        colour -= sizeof(CanimPoly) / sizeof(u32);
        poly--;
        primIndex--;
      } while (--i >= 0);
    }
  }
  CanimBase::Start(duration, dir, snap, late);
}

void CanimSide::ApplyKey() {
  if (m_key) {
    int i = m_count - 1;
    CanimPoly *state = &m_polys[i];
    CanimPoly *keyPoly = &((CanimSideKey *)m_key)->m_polys[i];
    MeshFace *prims = gModels->m_items[m_model]->Faces();
    int *primIndex = &m_prims[i];

    do {
      MeshFace *face;
      u32 flags;
      int k;

      *state = *keyPoly;
      face = &prims[*primIndex];
      flags = face->m_flags;
      if ((flags & (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
          MeshFace::FLAG_COLOURED) {
        face->m_colour &= ~MESH_FACE_COLOUR_MASK;
        face->m_colour |= keyPoly->m_rgb[0] & MESH_FACE_COLOUR_MASK;
      }
      k = (flags & MESH_FACE_LAST_POINT_MASK) >> MESH_FACE_LAST_POINT_SHIFT;
      do {
        u8 u, v;

        if ((face->m_flags &
             (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
            (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) {
          face->m_colours[k] &= ~MESH_FACE_COLOUR_MASK;
          face->m_colours[k] |= ((u32 *)keyPoly)[k + 2] & MESH_FACE_COLOUR_MASK;
        }
        u = keyPoly->m_u[k];
        v = keyPoly->m_v[k];
        switch (k) {
        case 0:
          face->m_tex.m_u0 = u;
          face->m_tex.m_v0 = v;
          break;
        case 1:
          face->m_tex.m_u1 = u;
          face->m_tex.m_v1 = v;
          break;
        case 2:
          face->m_tex.m_u2 = u;
          face->m_tex.m_v2 = v;
          break;
        case 3:
          face->m_tex.m_u3 = u;
          face->m_tex.m_v3 = v;
          break;
        }
      } while (--k >= 0);
      state--;
      keyPoly--;
      primIndex--;
    } while (--i >= 0);
  }
}

/* Its polygons given its model's primitives' colours and UVs
 * (CanimSide::SetPrims the other way round): the step's start kept. */
void CanimSide::KeepState() {
  int i = m_count - 1;
  CanimPoly *poly = &m_polys[i];
  MeshFace *prims = gModels->m_items[m_model]->Faces();
  int *primIndex = &m_prims[i];
  u32 *colour = poly->m_rgb;

  do {
    MeshFace *face = &prims[*primIndex];
    int k;

    if ((face->m_flags & (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
        MeshFace::FLAG_COLOURED) {
      *colour &= ~MESH_FACE_COLOUR_MASK;
      *colour |= face->m_colour & MESH_FACE_COLOUR_MASK;
    }
    k = (face->m_flags & MESH_FACE_LAST_POINT_MASK) >>
        MESH_FACE_LAST_POINT_SHIFT;
    do {
      u8 *uByte, *vByte;

      if ((face->m_flags & (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
          (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) {
        ((u32 *)poly)[k + 2] &= ~MESH_FACE_COLOUR_MASK;
        ((u32 *)poly)[k + 2] |= face->m_colours[k] & MESH_FACE_COLOUR_MASK;
      }
      // k + poly, then + 4: the original adds the index first (poly->m_v + k
      // gives poly + k shared with uByte, then + 4 in another order).
      vByte = &((u8 *)k)[(int)poly];
      vByte += 4;
      uByte = &poly->m_u[k];
      switch (k) {
      case 0:
        *vByte = face->m_tex.m_u0;
        *uByte = face->m_tex.m_v0;
        break;
      case 1:
        *vByte = face->m_tex.m_u1;
        *uByte = face->m_tex.m_v1;
        break;
      case 2:
        *vByte = face->m_tex.m_u2;
        *uByte = face->m_tex.m_v2;
        break;
      case 3:
        *vByte = face->m_tex.m_u3;
        *uByte = face->m_tex.m_v3;
        break;
      }
    } while (--k >= 0);
    colour -= sizeof(CanimPoly) / sizeof(u32);
    poly--;
    primIndex--;
  } while (--i >= 0);
}

/* The model's primitives given the key's polygons' colours and UVs. */
int CanimSide::SetPrims(CanimSideKey *key, Model *model) {
  int i = m_count - 1;
  CanimPoly *poly = &key->m_polys[i];
  int *primIndex = &m_prims[i];
  MeshFace *prims = model->Faces();

  do {
    MeshFace *face = &prims[*primIndex];
    int k;

    if ((face->m_flags & (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
        MeshFace::FLAG_COLOURED) {
      face->m_colour &= ~MESH_FACE_COLOUR_MASK;
      face->m_colour |= poly->m_rgb[0] & MESH_FACE_COLOUR_MASK;
    }
    k = (face->m_flags & MESH_FACE_LAST_POINT_MASK) >>
        MESH_FACE_LAST_POINT_SHIFT;
    do {
      u8 u, v;

      if ((face->m_flags & (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
          (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) {
        face->m_colours[k] &= ~MESH_FACE_COLOUR_MASK;
        face->m_colours[k] |= ((u32 *)poly)[k + 2] & MESH_FACE_COLOUR_MASK;
      }
      u = poly->m_u[k];
      v = poly->m_v[k];
      switch (k) {
      case 0:
        face->m_tex.m_u0 = u;
        face->m_tex.m_v0 = v;
        break;
      case 1:
        face->m_tex.m_u1 = u;
        face->m_tex.m_v1 = v;
        break;
      case 2:
        face->m_tex.m_u2 = u;
        face->m_tex.m_v2 = v;
        break;
      case 3:
        face->m_tex.m_u3 = u;
        face->m_tex.m_v3 = v;
        break;
      }
    } while (--k >= 0);
    poly--;
    primIndex--;
  } while (--i >= 0);
  return 1;
}

/* The model's primitives given the colours between the key's polygons and its
 * own, by its progress. */
// Each colour is from + (to - from) * m_progress / CANIM_BASE_PROGRESS_END
// written out, from's read first: an inline taking to and from evaluates to's
// address first, and the loop's pointers into from then come after to's. The
// corners' colours go through their words' addresses (((u8
// *)&to->m_rgb[k])[j]), which keeps to + k * 4 + 8 for the first byte and to +
// k * 4 for the others, as the original. from is declared and stepped before
// to, which gives its pointers the original's registers.
int CanimSide::BlendPrims(CanimSideKey *key, Model *model) {
  int i = m_count - 1;
  CanimPoly *from = &m_polys[i];
  CanimPoly *to = &key->m_polys[i];
  int *primIndex = &m_prims[i];
  MeshFace *prims = model->Faces();

  do {
    MeshFace *face = &prims[*primIndex];
    u32 flags;
    int k;
    int tpage =
        to->m_tpage; // stored as read (the original's sh of the loaded byte)

    if (tpage == CANIM_POLY_TPAGE_SET) {
      face->m_tex.m_tpage = tpage;
      ((BackdropFace *)face)->SetTexturePage();
    }
    flags = face->m_flags;
    if ((flags & (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
        MeshFace::FLAG_COLOURED) {
      face->m_rgb[0] =
          from->m_rgbc[0][0] + (to->m_rgbc[0][0] - from->m_rgbc[0][0]) *
                                   m_progress / CANIM_BASE_PROGRESS_END;
      face->m_rgb[1] =
          from->m_rgbc[0][1] + (to->m_rgbc[0][1] - from->m_rgbc[0][1]) *
                                   m_progress / CANIM_BASE_PROGRESS_END;
      face->m_rgb[2] =
          from->m_rgbc[0][2] + (to->m_rgbc[0][2] - from->m_rgbc[0][2]) *
                                   m_progress / CANIM_BASE_PROGRESS_END;
    }
    k = (flags & MESH_FACE_LAST_POINT_MASK) >> MESH_FACE_LAST_POINT_SHIFT;
    do {
      u8 u, v;

      if ((face->m_flags & (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) ==
          (MeshFace::FLAG_COLOURED | MeshFace::FLAG_SHADED)) {
        ((u8 *)&face->m_colours[k])[0] =
            ((u8 *)&from->m_rgb[k])[0] +
            (((u8 *)&to->m_rgb[k])[0] - ((u8 *)&from->m_rgb[k])[0]) *
                m_progress / CANIM_BASE_PROGRESS_END;
        ((u8 *)&face->m_colours[k])[1] =
            ((u8 *)&from->m_rgb[k])[1] +
            (((u8 *)&to->m_rgb[k])[1] - ((u8 *)&from->m_rgb[k])[1]) *
                m_progress / CANIM_BASE_PROGRESS_END;
        ((u8 *)&face->m_colours[k])[2] =
            ((u8 *)&from->m_rgb[k])[2] +
            (((u8 *)&to->m_rgb[k])[2] - ((u8 *)&from->m_rgb[k])[2]) *
                m_progress / CANIM_BASE_PROGRESS_END;
      }
      u = from->m_u[k] +
          (to->m_u[k] - from->m_u[k]) * m_progress / CANIM_BASE_PROGRESS_END;
      v = from->m_v[k] +
          (to->m_v[k] - from->m_v[k]) * m_progress / CANIM_BASE_PROGRESS_END;
      switch (k) {
      case 0:
        face->m_tex.m_u0 = u;
        face->m_tex.m_v0 = v;
        break;
      case 1:
        face->m_tex.m_u1 = u;
        face->m_tex.m_v1 = v;
        break;
      case 2:
        face->m_tex.m_u2 = u;
        face->m_tex.m_v2 = v;
        break;
      case 3:
        face->m_tex.m_u3 = u;
        face->m_tex.m_v3 = v;
        break;
      }
    } while (--k >= 0);
    from--;
    to--;
    primIndex--;
  } while (--i >= 0);
  return 1;
}

/* Was chunk_51's head: CanimSide's update, CanimVertex
 * (docs/matching/issue-52-langimg-chunk51.md) */

int CanimSide::Update() {
  int updated = 0;

  if (CanimBase::Update()) {
    CanimSideKey *next = (CanimSideKey *)m_nextKey;
    CanimSideKey *end = (CanimSideKey *)m_endKey;

    if (next || end) {
      Model *model = gModels->m_items[m_model];

      if (!next) {
        next = end;
      }
      if (m_duration <= 0) {
        updated = SetPrims(next, model);
      } else {
        updated = BlendPrims(next, model);
      }
    }
  }
  return updated;
}

CanimKey *CanimSide::NewKey() { return new CanimSideKey; }
