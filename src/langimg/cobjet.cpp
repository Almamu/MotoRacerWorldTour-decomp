#include "langimg/cobjet.h"
#include "common.h"
#include "langimg/display.h"
#include "langimg/envmap.h"
#include "langimg/font.h"
#include "langimg/mesh.h"
#include "langimg/scenesound.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/strutil.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include <inline_c.h>
#include <libgte.h>
#include <stdarg.h>
#include <string.h>

/* The Cobjet file (docs/source_files.md): CName, Cobjet, the angle cache and
 * the matrix stack, to GCC's static initializer and
 * MatRotationSV, its deferred inline. Once three objects for their flags (the
 * old chunk_02a and 02b, chunk_02c's CobjetAngles::Cache, chunk_02d and
 * chunk_03's head); one with the game's flags, the angle cache's and matrix
 * stack's tables reached through their small declarations (cobjet.h) where the
 * original builds an entry's address with one la
 * (docs/matching/issue-3-langimg-chunk02.md). */

CName::CName() { m_str = 0; }

CName::~CName() {
  if (m_str) {
    delete m_str;
    m_str = 0;
  }
}

void CName::Set(const char *str) {
  if (str) {
    if (m_str) {
      delete m_str;
      m_str = 0;
    }
    int len = strlen(str) + 1;
    m_str = new char[len];
    strncpy(m_str, str, len);
    m_str[len - 1] = 0;
  }
}

char *CName::Get() { return m_str; }

int CName::Equals(const char *str, int n, int x) {
  return strnicmp(str, m_str, n) == 0;
}

CNamed::CNamed() { m_flags = 0; }

Cobjet::Cobjet() { Init(); }

Cobjet::~Cobjet() {
  if (m_lods) {
    delete[] m_lods;
    m_lods = 0;
  }
  if (m_links) {
    delete m_links;
    m_links = 0;
  }
}

static inline void ClearParts(Cobjet *o) {
  o->m_lods = 0;
  o->m_lodCount = 0;
}

/* The object reset: position, its own identity matrix (row by row: the
 * diagonal, the translation, then the other two, the later first), its
 * parts and links cleared, colour 0x808080. */
void Cobjet::Init() {
  m_pos.Zero();
  m_matp = 0;
  m_mat.Identity();
  // the parts cleared here and again by ClearParts (the original stores
  // both twice)
  m_lods = 0;
  m_lodCount = 0;
  m_lod = -1;
  m_sound = -1;
  m_startSound = -1;
  m_links = 0;
  m_unused = 0;
  m_drawn = 0;
  m_top = 0;
  ClearParts(this);
  m_palette = 0;
  m_color = 0x808080;
  m_tree = 0;
}

/* Functions on Cobjet with C linkage, built with GCC 2.91.66 like the
 * game's other plain functions (docs/matching/issue-3-langimg-chunk02.md). */

/* Sets up the object's parts (Cobjet::AllocLods) and the n part numbers that
 * follow; m_3D is the first that isn't -1. The position and rotation given
 * aren't read. */
int Cobjet::SetLods(Vector3 *pos, SVector *rot, int n, ...) {
  int r = 0;
  int i;
  int j;
  int k;

  m_matp = 0;
  if (AllocLods(n)) {
    if (m_lods) {
      va_list ap;

      va_start(ap, n);
      for (i = 0; i < n; i++) {
        m_lods[i] = va_arg(ap, int);
      }
      va_end(ap);
    }
    j = 0;
    k = n;
    m_lod = -1;
  /* the test of j at the top, of m_3D at the bottom: a goto */
  top:
    if (j < k) {
      if (m_lods[j] != -1) {
        m_lod = j;
      }
      j++;
      if (m_lod == -1) {
        goto top;
      }
    }
    r = 1;
  }
  return r;
}

/* Points the object at a matrix; FLAG_SHARED_MATRIX when it isn't its own. */
void Cobjet::SetMatrix(Matrix *m, int own) {
  if (own) {
    m_flags &= ~FLAG_SHARED_MATRIX;
  } else {
    m_flags |= FLAG_SHARED_MATRIX;
  }
  m_matp = m;
}

static inline void AxisRotX(Matrix *m, SVector *a, int ang) {
  a->vx = ang;
  a->vy = 0;
  a->vz = 0;
  m->Rotation(a);
  m->t[0] = m->t[1] = m->t[2] = 0;
}

static inline void AxisRotY(Matrix *m, SVector *a, int ang) {
  a->vy = ang;
  a->vx = 0;
  a->vz = 0;
  m->Rotation(a);
  m->t[0] = m->t[1] = m->t[2] = 0;
}

static inline void AxisRotZ(Matrix *m, SVector *a, int ang) {
  a->vz = ang;
  a->vx = 0;
  a->vy = 0;
  m->Rotation(a);
  m->t[0] = m->t[1] = m->t[2] = 0;
}

// The rotation, x, then y, then z: its matrices are the inline's locals, so
// their addresses are computed anew for each call, as the original's
static inline void RotateXYZ(Cobjet *o, SVector *rot) {
  Matrix mx;
  SVector a;
  Matrix my;
  Matrix mz;
  Matrix res;
  Matrix tmp;
  Matrix *m;

  AxisRotX(&mx, &a, rot->vx);
  AxisRotY(&my, &a, rot->vy);
  AxisRotZ(&mz, &a, rot->vz);
  m = o->m_matp;
  my.Mul(&mx, &tmp);
  ((Vector3 *)mx.t)->RotateGte((Vector3 *)tmp.t);
  *tmp.Trans() += *((Vector3 *)my.t);
  tmp.Mul(&mz, &res);
  ((Vector3 *)mz.t)->RotateGte((Vector3 *)res.t);
  *((Vector3 *)res.t) += *tmp.Trans();
  *m = res;
}

/* Sets the object's rotation (x, then y, then z) and position; with no
 * position it keeps its own. */
void Cobjet::SetRotationXYZ(SVector *rot, Vector3 *pos) {
  Vector3 cur;

  if (!m_matp) {
    UseOwnMatrix();
  }
  if (!pos) {
    GetPosition(&cur);
  }
  if (rot) {
    RotateXYZ(this, rot);
  }
  if (pos) {
    m_matp->SetTrans(*pos);
  } else if (rot) {
    m_matp->SetTrans(cur);
  }
}

// The rotation, x, then z, then y
static inline void RotateXZY(Cobjet *o, SVector *rot) {
  Matrix mx;
  SVector a;
  Matrix my;
  Matrix mz;
  Matrix res;
  Matrix tmp;
  Matrix *m;

  AxisRotX(&mx, &a, rot->vx);
  AxisRotY(&my, &a, rot->vy);
  AxisRotZ(&mz, &a, rot->vz);
  m = o->m_matp;
  mz.Mul(&mx, &tmp);
  ((Vector3 *)mx.t)->RotateGte((Vector3 *)tmp.t);
  *tmp.Trans() += *((Vector3 *)mz.t);
  tmp.Mul(&my, &res);
  ((Vector3 *)my.t)->RotateGte((Vector3 *)res.t);
  *((Vector3 *)res.t) += *tmp.Trans();
  *m = res;
}

/* As Cobjet::SetRotationXYZ, the rotation in the order x, z, y. */
void Cobjet::SetRotationXZY(SVector *rot, Vector3 *pos) {
  Vector3 cur;

  if (!m_matp) {
    UseOwnMatrix();
  }
  if (!pos) {
    GetPosition(&cur);
  }
  if (rot) {
    RotateXZY(this, rot);
  }
  if (pos) {
    m_matp->SetTrans(*pos);
  } else if (rot) {
    m_matp->SetTrans(cur);
  }
}

// The rotation, z then y then x, into the caller's mx: a parameter, so its
// address stays in a saved register as the original's
static inline void RotateZYX(Cobjet *o, SVector *rot, Matrix *mx) {
  SVector a;
  Matrix my;
  Matrix mz;
  Matrix res;
  Matrix tmp;
  Matrix *m;

  AxisRotX(mx, &a, rot->vx);
  AxisRotY(&my, &a, rot->vy);
  AxisRotZ(&mz, &a, rot->vz);
  m = o->m_matp;
  my.Mul(&mz, &tmp);
  ((Vector3 *)mz.t)->RotateGte((Vector3 *)tmp.t);
  *tmp.Trans() += *((Vector3 *)my.t);
  tmp.Mul(mx, &res);
  ((Vector3 *)mx->t)->RotateGte((Vector3 *)res.t);
  *((Vector3 *)res.t) += *tmp.Trans();
  *m = res;
}

/* Sets the object's rotation (in the order z, y, x) and, if given, its
 * position. */
void Cobjet::SetRotationZYX(SVector *rot, Vector3 *pos) {
  Matrix mx;

  if (!m_matp) {
    UseOwnMatrix();
  }
  if (rot) {
    RotateZYX(this, rot, &mx);
  }
  if (pos) {
    m_matp->SetTrans(*pos);
  }
}

// The old chunk_02b ends here. MatRotationSV's body after its callers: they
// call it (its copy ends the file, as a deferred inline), and the classes
// defined after it (cobjetmotion.h) have their synthesized destructors
// written before that copy, as the original's
#include "langimg/vecmath_late.h"

#include "langimg/cobjetmotion.h"

/* Points the object at its own matrix. */
void Cobjet::UseOwnMatrix() {
  m_matp = &m_mat;
  m_flags &= ~FLAG_SHARED_MATRIX;
}

/* The object's position (its matrix's translation). The two identical
 * arms (merged again by the jump pass) put `o` in a register of its own,
 * as the original's copy to $a2 shows; written once, `o` stays in $a0. */
void Cobjet::GetPosition(Vector3 *out) {
  if (m_matp) {
    out->vx = m_matp->t[0];
    out->vy = m_matp->t[1];
    out->vz = m_matp->t[2];
  } else {
    out->vx = m_matp->t[0];
    out->vy = m_matp->t[1];
    out->vz = m_matp->t[2];
  }
}

/* The object's angles, from the cache or its matrix. */
void Cobjet::GetAngles(SVector *out) {
  if (!CobjetAngles::Cached(this, out)) {
    SVector b;
    SVector a;

    m_matp->AnglesYXZ(&a);
    b = a;
    *out = b;
  }
}

/* The file's tables, in .sbss at 0x800CA350 (docs/data_map.md, ".bss"): the
 * matrix stack (static) and the angle cache's objects and angles. Their
 * element types' empty constructors are GCC's static initializer, the file's
 * last function before the synthesized destructors: the cache's angles, a
 * common symbol under -fconserve-space (Makefile), counted by their sentry
 * (__sngCobjetAngles), then the stack's 32. */
CobjetAngles gCobjetAngles[10];
static CobjetStackMatrix gCobjetMatrixStack[32];
Cobjet *gCobjetAngleObjectList[10];

/* Empties the angle cache. */
void CobjetAngles::Clear() {
  int i;

  for (i = 9; i >= 0; i--) {
    gCobjetAngleObjectList[i] = 0;
  }
  gCobjetAngleLast = -1;
}

/* Caches an object's angles, over the oldest entry. */
void CobjetAngles::Cache(Cobjet *o, SVector *v) {
  Cobjet **p;

  if (++gCobjetAngleLast >= 10) {
    gCobjetAngleLast = 0;
  }
  p = &gCobjetAngleObjectList[gCobjetAngleLast];
  gCobjetAngles[gCobjetAngleLast] = *v;
  *p = o;
}

/* The angle cache's last entry and the matrix stack's depth, the file's .data
 * (0x800C493C), and between them a word nothing reads (0x5F6D, "m_" in
 * ASCII) */
int gCobjetAngleLast = 0;
int gCobjetUnusedWord = 0x5F6D;
int gCobjetMatrixDepth = -1;

/* An object's angles from the cache, newest first; 0 if not there. */
int CobjetAngles::Cached(Cobjet *o, SVector *out) {
  int i = gCobjetAngleLast;
  int start = i;

  if (i >= 0) {
    do {
      if (gCobjetAngleObjectList[i] == o) {
        *out = gCobjetAngles[i];
        return 1;
      }
      if (--i < 0) {
        i = 9;
      }
    } while (i != start);
  }
  return 0;
}

void Cobjet::SetAngles(SVector *v) {}

void Cobjet::RotateX(int angle) {}

void Cobjet::RotateY(int angle) {}

void Cobjet::RotateZ(int angle) {}

/* Sets m_44 on the object and, unless already set, its subtree. */
void Cobjet::SetTop(int v, int force) {
  if (force || m_top == -1) {
    m_top = v;
    if (m_tree) {
      if (m_tree->m_first) {
        m_tree->m_first->SetTop(0, 1);
      }
      if (m_tree->m_next) {
        m_tree->m_next->SetTop(0, 1);
      }
    }
  }
}

/* How many objects follow this one along m_40->m_next. */
int Cobjet::CountNext() {
  int n = 0;
  Cobjet *p = m_tree ? m_tree->m_next : 0;

  while (p) {
    n++;
    p = p->m_tree ? p->m_tree->m_next : 0;
  }
  return n;
}

/* The level of detail for a point: its distance to the camera, scaled
 * (0 to 3). */
static inline int CameraLod(Vector3 *pos) {
  Camera *c = gCamera;
  CameraLens *l;
  int x, y, z, m, lod;

  Vector3 d = *pos - c->m_pos;
  l = c->m_lens;
  x = d.vx;
  y = d.vy;
  z = d.vz;
  if (x < 0) {
    x = -x;
  }
  if (y < 0) {
    y = -y;
  }
  if (z < 0) {
    z = -z;
  }
  m = x;
  if (m < y) {
    m = y;
  }
  if (m < z) {
    m = z;
  }
  lod = (((m * 2 + x + y + z) * l->m_lodScale) >> 8) * 4 /
        ((l->m_curFar << 12) * 3);
  if ((u32)lod > 3) {
    lod = 3;
  }
  return lod;
}

/* Draws the object's model, its level of detail chosen by its distance to
 * the camera. */
void CobjetModel::DrawModel(Matrix *m) {
  Vector3 pos;
  int d;
  int lod;

  pos = *(Vector3 *)m_matp->t;
  d = m_lodCount >= 2 ? CameraLod(&pos) : 0;
  lod = d;
  if (lod >= m_lodCount) {
    lod = m_lodCount - 1;
  }
  m_lod = lod;
  gModelColour = m_color;
  {
    Model *model = gModels->m_items[m_lods[lod]];

    if (m_flags & FLAG_ENV_MAPPED) {
      gEnvMap.m_texture = (VrmTexture *)m_texture;
      gEnvMap.m_index = -1;
    }
    model->Draw(m);
  }
}

/* The ZSF and the translation written one ctc2 at a time (GTE_CTC2): an
 * insn between the Z scale's division and tx's load keeps local alloc's
 * widened lives off $a0, and ty dying before tz ranks it first (group
 * 1aa). The page tested twice and the prim read again give the original's
 * copy of the prim in $a2 (as Cobjet2dVFonts::Draw); the Z scale's 1.5 half in
 * a variable of its own puts the lens in $v0. */
/* Projects the point at the matrix's position and, if the triangle
 * around it faces the camera, draws the object's prim there. */
void CobjetModel::DrawPrim(Matrix *m) {
  Camera *c = gCamera;
  Matrix rot;
  Matrix *rp = &rot;
  long d[3];
  long *a;
  long *b;
  CameraLens *l;
  CobjetText *prim;
  int page;
  int zsf3, zsf4;
  int tx, ty, tz;
  int flag;
  int opz;
  int sxy;

  c->m_view.Mul(m, rp);
  {
    long x = m->t[0];

    a = m->t;
    x -= c->m_view.t[0];
    b = c->m_view.t;
    {
      long y = a[1];
      long z = a[2];

      y -= b[1];
      z -= b[2];
      d[0] = x;
      d[1] = y;
      d[2] = z;
    }
  }
  ((Vector3 *)d)->RotateGte((Vector3 *)rot.t);
  l = gCamera->m_lens;
  {
    int num = l->m_otLength << 16;
    int h = l->m_curFar << 14;

    zsf3 = num / ((l->m_curFar << 15) + h);
    zsf4 = num / (l->m_curFar << 16);
  }
  GTE_CTC2(zsf3, 29);
  GTE_CTC2(zsf4, 30);
  tx = rot.t[0] >> 2;
  ty = rot.t[1] >> 2;
  tz = rot.t[2] >> 2;
  GTE_SET_ROT(rp);
  GTE_CTC2(tx, 5);
  GTE_CTC2(ty, 6);
  GTE_CTC2(tz, 7);
  prim = m_prim;
  page = prim->m_colour;
  if (m_texture) {
    page = m_texture ? m_texture : prim->m_colour;
  }
  GTE_MTC2(0xFF00FF00, 0);
  GTE_MTC2(0, 1);
  GTE_MTC2(0x1000000, 2);
  GTE_MTC2(0, 3);
  GTE_MTC2(0x100, 4);
  GTE_MTC2(0, 5);
  GTE_RTPT();
  GTE_CFC2(flag, 31);
  GTE_NCLIP();
  GTE_MFC2(opz, 24);
  if (opz > 0) {
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
    GTE_RTPS();
    GTE_MFC2(sxy, 14);
    if ((m_prim->m_flags & CobjetText::KIND_MASK) == CobjetText::KIND_LETTERS) {
      m_prim->DrawLetters(page, (short)sxy, sxy >> 16);
    } else {
      m_prim->DrawItem(page, (short)sxy, sxy >> 16);
    }
  }
}

// out = m0 * m1, translation included, through a local
static inline void CompMatrixInto(Matrix *m0, Matrix *m1, Matrix *out) {
  Matrix tmp;

  m0->Mul(m1, &tmp);
  ((Vector3 *)m1->t)->RotateGte((Vector3 *)tmp.t);
  *((Vector3 *)tmp.t) += *((Vector3 *)m0->t);
  *out = tmp;
}

// The object's position seen from the camera, through a vector of its own
static inline void CameraSpacePos(Vector3 *pos, CobjetModel *o) {
  Camera *c = gCamera;
  Vector3 v;

  c->m_inverse.Rotate((Vector3 *)o->m_matp->t, &v);
  v += *((Vector3 *)c->m_inverse.t);
  pos->SetSum(gCamera->m_pos, v);
}

/* The translation copies field by field through locals (Matrix::SetTrans,
 * Vector3::Set), and the vectors of the draw (tpos at 0x10, v at 0x20) declared
 * once after the matrix, so that the child block's saved matrix and position go
 * above them at 0x30 and 0x50 (docs/matching/issue-3-langimg-chunk02.md) */
/* Draws an object and its tree: its matrix put on the matrix stack
 * (composed with its parent's, or the camera's for a camera-attached
 * one), the object drawn as its flags say, then its next sibling and its
 * first child. Returns whether it was drawn. */
int CobjetModel::DrawTree(Matrix *parent, int hidden) {
  int r = 0;
  int flags;
  Matrix *mat;
  int draw;
  int vis;

  gCobjetMatrixDepth++;
  flags = m_flags;
  if (!hidden) {
    if (!(flags & FLAG_SHOWN) &&
        (!m_tree || (!m_tree->m_first && !m_tree->m_next))) {
      m_drawn = 1;
    } else if ((flags & 0x300) == 0x100 || (flags & 0x100000)) {
      m_drawn = 1;
    }
  }
  if (!m_drawn) {
    Camera *c;

    if ((flags & FLAG_ON_CAMERA) && (c = gCamera)) {
      Matrix *m = m_matp;

      mat = &gCobjetMatrixStack[gCobjetMatrixDepth];
      CompMatrixInto(&c->m_inverse, m, mat);
      {
        Vector3 pos;
        Vector3 *pp = &pos;

        CameraSpacePos(pp, this);
        {
          long x = pp->vx;
          long y = pp->vy;
          long z = pp->vz;

          mat->t[0] = x;
          mat->t[1] = y;
          mat->t[2] = z;
        }
      }
      flags |= 0x12;
    } else {
      Matrix *m = m_matp;

      if (parent) {
        mat = &gCobjetMatrixStack[gCobjetMatrixDepth];
        CompMatrixInto(parent, m, mat);
      } else {
        mat = m;
      }
    }
    Vector3 tpos;
    Vector3 v;

    draw = 0;
    if (((flags & (FLAG_VISIBLE | FLAG_SHOWN)) == (FLAG_VISIBLE | FLAG_SHOWN) ||
         (flags & FLAG_ALWAYS_DRAWN)) &&
        !hidden) {
      draw = 1;
    }
    vis = 0;
    if (m_lods && m_lod != -1 && m_lods[m_lod] != -1) {
      if (!(flags & FLAG_NO_MODEL)) {
        vis = 1;
      }
    }
    if (draw) {
      r = 1;
      if (flags & FLAG_PRIM) {
        DrawPrim(mat);
      } else if (vis) {
        if (flags & FLAG_BILLBOARD) {
          if (flags & FLAG_SPRITE) {
            int lod = m_lodCount > 0 ? 0 : m_lodCount - 1;

            m_lod = lod;
            gModels->m_items[m_lods[lod]]->DrawSprite(mat);
          } else if (flags & FLAG_BILLBOARD_UPRIGHT) {
            {
              long x = mat->t[0];
              long y = mat->t[1];
              long z = mat->t[2];

              tpos.vx = x;
              tpos.vy = y;
              tpos.vz = z;
            }
            gCamera->m_billboardY.SetTrans(tpos);
            DrawModel(&gCamera->m_billboardY);
          } else if (flags & FLAG_COPIES) {
            int lod = m_lodCount > 0 ? 0 : m_lodCount - 1;

            m_lod = lod;
            gModels->m_items[m_lods[lod]]->DrawCopies(&gCamera->m_billboardY);
          } else {
            {
              long x = mat->t[0];
              long y = mat->t[1];
              long z = mat->t[2];

              tpos.vx = x;
              tpos.vy = y;
              tpos.vz = z;
            }
            gCamera->m_billboard.SetTrans(tpos);
            DrawModel(&gCamera->m_billboard);
          }
        } else {
          gModelPalette = m_palette << 24;
          DrawModel(mat);
        }
      }
    }
    {
      long x = mat->t[0];
      long y = mat->t[1];
      long z = mat->t[2];

      tpos.vx = x;
      tpos.vy = y;
      tpos.vz = z;
    }
    m_pos.Set(tpos);
    if (m_tree) {
      CobjetModel *child;

      if (m_tree->m_next) {
        ((CobjetModel *)m_tree->m_next)->DrawTree(parent, hidden);
      }
      child = (CobjetModel *)m_tree->m_first;
      if (child) {
        if (flags & FLAG_CHILD_OFFSET) {
          Matrix save = *child->m_matp;
          Vector3 pos;
          Cobjet *g;

          if (child->m_tree && (g = child->m_tree->m_next) && g->m_matp) {
            pos = child->m_pos;
            v.SetSum(*(&((CobjetInterface *)this)->m_offset), pos);
            g->m_matp->SetTrans(v);
          }
          pos = *(Vector3 *)child->m_matp->t;
          *child->m_matp = *m_matp;
          child->m_matp->t[0] = pos.vx;
          child->m_matp->t[1] = pos.vy;
          child->m_matp->t[2] = pos.vz;
          child->DrawTree(mat, hidden);
          pos.Set(*((Vector3 *)child->m_matp->t));
          *child->m_matp = save;
          child->m_matp->t[0] = pos.vx;
          child->m_matp->t[1] = pos.vy;
          child->m_matp->t[2] = pos.vz;
        } else {
          child->DrawTree(mat, hidden);
        }
      }
    }
    m_drawn = 1;
    m_flags &= ~FLAG_VISIBLE;
  }
  gCobjetMatrixDepth--;
  return r;
}

/* Scales the parts that the list's objects of a kind use. */
void CobjetList::ScaleModels(ModelTable *models, int a, int b, int kind) {
  s8 used[256];
  int n;
  int i;

  if (!models) {
    return;
  }
  n = models->m_count;
  memset(used, 0, n);
  for (i = 0; i < m_count; i++) {
    Cobjet *o = m_items[i];

    // 0x2800D841: FLAG_FLAT, FLAG_PRIM, FLAG_CHILD_OFFSET and bits whose
    // meaning isn't known
    if (o && !(o->m_flags & 0x2800D841) &&
        (o->m_flags & 0xC0000000) == (u32)(kind << Cobjet::KIND_SHIFT) &&
        o->m_lods) {
      int k;

      for (k = 0; k < o->m_lodCount; k++) {
        used[o->m_lods[k]] = 1;
      }
    }
  }
  for (i = 0; i < n; i++) {
    if (used[i]) {
      int v = (models->m_items[i]->m_scale >> 8) * a;

      models->m_items[i]->m_zsf3 = (b << 16) / (v * 3);
      models->m_items[i]->m_zsf4 = (b << 16) / (v * 4);
    }
  }
}

/* Resets m_44 on the list's objects, then sets it again down their trees
 * (objects with flag 1 left alone). */
void CobjetList::FindTops() {
  int n;
  Cobjet **p;
  Cobjet *o;

  n = m_count;
  p = m_items;
  do {
    o = *p;
    if (o && !(o->m_flags & Cobjet::FLAG_FLAT)) {
      o->m_top = -1;
    }
    p++;
  } while (--n);
  n = m_count;
  p = m_items;
  do {
    o = *p;
    if (o && !(o->m_flags & Cobjet::FLAG_FLAT)) {
      o->SetTop(1, 0);
    }
    p++;
  } while (--n);
}

/* chunk_03's head (docs/matching/issue-4-langimg-chunk03.md) */

/* The subclasses' constructors set the vtable pointer (Cobjet + 0x50)
 * themselves (cobjet.h). */

static inline Cobjet *Next(Cobjet *o) {
  return o->m_tree ? o->m_tree->m_next : 0;
}

static inline Cobjet *First(Cobjet *o) {
  return o->m_tree ? o->m_tree->m_first : 0;
}

/* Draws the list's objects from start on, n of them: their drawn flags
 * cleared first, then each top object's tree. */
void CobjetList::Draw(int start, int n) {
  Cobjet **p;
  Cobjet *o;
  int i;

  gModelInScratch = 0;
  if (n > 0) {
    i = n;
    p = m_items + start;
    do {
      o = *p;
      if (o && !(o->m_flags & Cobjet::FLAG_FLAT)) {
        o->m_drawn = 0;
      }
      p++;
    } while (--i);
    i = n;
    p = m_items + start;
    do {
      o = *p;
      if (o && o->m_top && !(o->m_flags & Cobjet::FLAG_FLAT)) {
        if (((CobjetModel *)o)->DrawTree(0, 0)) {
          m_drawn++;
        }
      }
      p++;
    } while (--i);
  }
}

/* Makes room for n part numbers. */
int Cobjet::AllocLods(int n) {
  int r = 0;

  if (n > 0) {
    if (m_lods) {
      delete[] m_lods;
      m_lods = 0;
    }
    r = (m_lods = new short[n]) != 0;
    m_lodCount = n;
    m_lod = 0;
  }
  return r;
}

/* The model of the object's current part, or 0. */
Model *Cobjet::GetModel() {
  Model *r = 0;

  if (m_lodCount > 0) {
    r = gModels->m_items[m_lods[m_lod]];
  }
  return r;
}

/* Sets m_3F, through SceneSounds::StopFor and SceneSounds::StartFor; -1 clears
 * it. */
void Cobjet::SetSound(int v) {
  if (v == -1) {
    if (m_sound != v) {
      SceneSounds::StopFor(this);
    }
  } else if (m_sound != v) {
    if (m_sound != -1) {
      SceneSounds::StopFor(this);
    }
    m_sound = v;
    SceneSounds::StartFor(this);
  }
}

void Cobjet::StartSound() { SetSound(m_startSound); }

/* Clears m_2C on the object's linked entries with that id (-1: all). */
void Cobjet::StopAnims(int id) {
  CobjetLink *l;

  for (l = m_links; l; l = l->m_next) {
    CanimBase *e = gCobjetAnims->m_items[l->m_index];

    if (e && (id == -1 || e->m_id == id)) {
      e->m_nextKey = 0;
    }
  }
}

/* Restarts the object's linked entries with that id (-1: all). */
void Cobjet::RestartAnims(int id) {
  CobjetLink *l;

  for (l = m_links; l; l = l->m_next) {
    CanimBase *e = gCobjetAnims->m_items[l->m_index];

    if (e && (id == -1 || e->m_id == id)) {
      e->Seek(0, 0, 0);
      e->ApplyKey();
      e->Start(0, 0, 1, -1);
    }
  }
}

/* Applies a linked entry to the object once (flags 0xF000 force it, 0xF00
 * holds it back): for types 3 to 5, on an object without a matrix, its
 * position and Cobjet::SetAngles. */
int Cobjet::ApplyAnim(CanimMove *e) {
  int r = 0;
  int ok;
  /* A workaround: the frame's 0x20 bytes of locals (docs/decomp.md,
   * "Steering that stays") */
  int unused[8] UNUSED;

  if (!(e->m_flags & 0xF00)) {
    gCobjetAnimated = this;
    if (e->m_flags & 0xF000) {
      m_flags |= FLAG_MOVED;
      ok = 1;
    } else {
      ok = e->Update();
    }
    if (ok) {
      switch (e->m_id) {
      case CanimBase::KIND_MOVE:
      case CanimBase::KIND_MOVE_CAMERA:
      case 5: // another CanimMove kind, none set in this game
        if (!m_matp) {
          Vector3 *p = &e->m_pos;

          if ((e->m_path.m_flags << 16) >> 28) { /* bits 12-15, signed */
            m_flags |= FLAG_MOVED;
            m_matp->t[0] = p->vx;
            m_matp->t[1] = p->vy;
            m_matp->t[2] = p->vz;
          }
          if (e->m_turnFlags << 8) { /* bits 0-23 */
            SetAngles(&e->m_ang);
            m_flags |= FLAG_MOVED;
          }
        }
        break;
      default:
        m_flags |= FLAG_MOVED;
        break;
      }
      e->m_flags &= ~0xF000;
      r = 1;
    }
  }
  return r;
}

/* Puts an object in the list's slot i, the one there removed first. */
int CobjetList::Set(int i, Cobjet *o) {
  int r = 0;

  if (m_items && i >= 0 && i < m_count) {
    DeleteAt(i);
    r = 1;
    m_items[i] = o;
  }
  return r;
}

/* Deletes the object in the list's slot i. */
void CobjetList::DeleteAt(int i) {
  if (m_items && i >= 0 && i < m_count && m_items[i]) {
    delete m_items[i];
    m_items[i] = 0;
  }
}

/* The list's object of that name, or 0. */
Cobjet *CobjetList::Find(const char *name, int len) {
  Cobjet *r = 0;
  int i = FindIndex(name, len);

  if (i != -1) {
    r = m_items[i];
  }
  return r;
}

/* The slot of the list's last object of that name (lower-cased, at most
 * len characters; -1: whole), or -1. */
int CobjetList::FindIndex(const char *name, int len) {
  char buf[32];
  int r = -1;
  int count = m_count;
  int n;
  int i;
  char *p;
  u8 c;
  Cobjet **o;
  const char *q;

  if (name && count > 0) {
    p = buf;
    q = name;
    n = 31;
    if (len > 0 && n < len) {
      n = len;
    }
    c = *name;
    *p = c;
    goto lower;
  next:
    q++;
    c = *q;
    if (!*(s8 *)q) {
      goto end;
    }
    *p = c;
  lower:
    if (c >= 'A' && c <= 'Z') {
      *p = c + 0x20;
    }
    p++;
    if (--n > 0) {
      goto next;
    }
  end:
    i = count - 1;
    *p = 0;
    o = &m_items[i];
    if (o) {
      if (len != -1) {
        do {
          if (*o && (*o)->Equals(buf, len, 1)) {
            r = i;
            break;
          }
          i--;
          o--;
        } while (i >= 0);
      } else {
        do {
          if (*o && (*o)->Equals(buf, 0x20, 1)) {
            r = i;
            break;
          }
          i--;
          o--;
        } while (i >= 0);
      }
    }
  }
  return r;
}

/* The list's first free slot, or -1: a for (;;) whose test and continue
 * loop.c leaves unrotated (a while (i < m_count) is rotated, the original
 * isn't), the -1 hoisted into a register of its own. */
int CobjetList::FreeSlot() {
  int r = -1;

  if (m_items) {
    int i = 0;

    for (;;) {
      if (i < m_count) {
        if (!m_items[i]) {
          r = i;
        }
        i++;
        if (r == -1) {
          continue;
        }
      }
      break;
    }
  }
  return r;
}

/* The list's object whose tree has child first or next
 * (CobjetList::FindParentIndex). */
Cobjet *CobjetList::FindParent(Cobjet *child, int *first) {
  int i = FindParentIndex(child, first);
  Cobjet *r = 0;

  if (i >= 0) {
    r = m_items[i];
  }
  return r;
}

/* The slot of the list's object whose tree has child as its first child
 * (*first = 1) or next sibling (*first = 0), or -1. */
int CobjetList::FindParentIndex(Cobjet *child, int *first) {
  int r = -1;
  int i;

  *first = 1;
  if (child && m_items) {
    int one;
    int none;

    i = 0;
    one = 1;
    none = -1;
  top:
    if (i < m_count) {
      Cobjet *o = m_items[i];

      if (o && o->m_tree) {
        if (o->m_tree->m_first == child) {
          r = i;
          *first = one;
        } else if (o->m_tree->m_next == child) {
          r = i;
          *first = 0;
        }
      }
      i++;
      if (r == none) {
        goto top;
      }
    }
  }
  return r;
}

/* CobjetCameraMotion's constructor: no target. */
CobjetCameraMotion::CobjetCameraMotion() { m_target = -1; }

/* CobjetLightMotion's constructor. */
CobjetLightMotion::CobjetLightMotion() { m_unused54 = -1; }

/* CobjetInterface's constructor: a tree of its own. */
CobjetInterface::CobjetInterface() {
  CobjetTree *t;

  m_ownTree.m_first = 0;
  m_ownTree.m_next = 0;
  t = (CobjetTree *)__builtin_new(sizeof(CobjetTree));
  t->m_first = 0;
  t->m_next = 0;
  m_tree = t;
  m_following = 0;
  m_after = 0;
  m_isFirst = 0;
}

/* CobjetInterface's destructor. */
CobjetInterface::~CobjetInterface() {
  if (m_tree) {
    __builtin_delete(m_tree);
    m_tree = 0;
  }
}

/* Puts g in the list's tree in front of c: g takes c's place and c
 * becomes g's first child. */
void CobjetList::InsertInterface(CobjetInterface *g, Cobjet *c) {
  int first;
  Cobjet *parent;
  Cobjet *last;
  Cobjet *prev;
  int n;

  if (g && c) {
    parent = FindParent(c, &first);
    last = c;
    prev = parent;
    if (first) {
      prev = 0;
    }
    while (Next(last)) {
      prev = last;
      last = Next(last);
    }
    if (!last->m_tree) {
      last->m_tree = &g->m_ownTree;
    }
    if (first) {
      n = c->CountNext();
      if (n >= 2) {
        if (parent) {
          parent->m_tree->m_first = last;
        }
        last->m_tree->m_next = Next(c);
        prev->m_tree->m_next = g;
        c->m_tree->m_next = First(g);
        g->m_tree->m_first = c;
        g->m_after = prev;
        g->m_isFirst = 0;
      } else if (n == 1) {
        if (parent) {
          parent->m_tree->m_first = last;
        }
        last->m_tree->m_next = g;
        c->m_tree->m_next = First(g);
        g->m_tree->m_first = c;
        g->m_after = last;
        g->m_isFirst = 0;
      } else {
        if (parent) {
          parent->m_tree->m_first = g;
        }
        c->m_tree->m_next = g->m_following;
        g->m_tree->m_first = c;
        g->m_after = parent;
        g->m_isFirst = 1;
      }
    } else {
      g->m_isFirst = 0;
      if (parent) {
        parent->m_tree->m_next = last;
      }
      if (c == prev) {
        last->m_tree->m_next = g;
        g->m_after = last;
      } else {
        last->m_tree->m_next = Next(c);
        prev->m_tree->m_next = g;
        g->m_after = prev;
      }
      g->m_tree->m_first = c;
      c->m_tree->m_next = g->m_following;
    }
  }
  FindTops();
}

/* Next, computed into a local first */
static inline Cobjet *NextOf(Cobjet *o) {
  Cobjet *n = 0;

  if (o->m_tree) {
    n = o->m_tree->m_next;
  }
  return n;
}

/* Takes g out of the list's tree again (CobjetList::InsertInterface's undo). */
void CobjetList::RemoveInterface(CobjetInterface *g) {
  Cobjet *o;
  Cobjet *next;
  int found;

  if (g) {
    if (g->m_after) {
      if (g->m_isFirst) {
        Cobjet *c = g->m_tree->m_first;

        c->m_tree->m_next = 0;
        g->m_after->m_tree->m_first = c;
      } else {
        g->m_after->m_tree->m_next = g->m_tree->m_first;
      }
    }
    o = g->m_tree->m_first;
    if (o) {
      next = NextOf(o);
      found = 0;
      if (g->m_following && next) {
      loop:
        if (!o) {
          goto out;
        }
        if (next == g->m_following) {
          found = 1;
          o->m_tree->m_next = 0;
        } else {
          o = next;
          if (next) {
            next = NextOf(next);
          }
        }
        if (found) {
          goto out;
        }
        if (next) {
          goto loop;
        }
      }
    }
  out:
    g->m_tree->m_first = g->m_following;
    g->m_after = 0;
  }
  FindTops();
}

/* Sets and clears flags on the list's objects from..to. */
void CobjetList::SetFlags(int set, int clear, int from, int to) {
  Cobjet **p = m_items + from;
  int n;

  if (to >= m_count) {
    to = m_count - 1;
  }
  n = to - from + 1;
  if (n > 0) {
    do {
      if (*p) {
        (*p)->m_flags = ((*p)->m_flags | set) & ~clear;
      }
      p++;
    } while (--n);
  }
}

/* Resolves the texture blocks of the list's models and prims once ("BLKS"
 * blocks become addresses), and the 2D item lists' (UiList::Resolve). */
void CobjetList::ResolveTextures() {
  int i;

  for (i = 0; i < m_count; i++) {
    int done = 0x20000000;
    int magic = 0x534B4C42;

    Cobjet *o = m_items[i];
    CobjetText *prim;

    if (!o) {
      continue;
    }
    /* A workaround: a do { } while (0) around the rest (its continues the
     * for's), for its loop weight on the registers (found by the permuter;
     * docs/decomp.md, "Steering that stays") */
    do {
      if (o->m_flags & Cobjet::FLAG_FLAT) {
        if (!(o->m_flags & Cobjet::FLAG_PRIM)) {
          continue;
        }
        prim = ((Cobjet2dVFonts *)o)->m_text;
      } else if (o->m_flags & Cobjet::FLAG_ENV_MAPPED) {
        VrmChunk *b = Vrm::FindChunk(((CobjetModel *)o)->m_texture);

        if (b && b->m_tag == magic) {
          ((CobjetModel *)o)->m_texture = (int)(gVrmData + b->m_offset);
        }
        continue;
      } else if (o->m_flags & Cobjet::FLAG_PRIM) {
        prim = ((CobjetModel *)o)->m_prim;
      } else {
        continue;
      }
      if ((prim->m_flags & CobjetText::KIND_MASK) == CobjetText::KIND_SPRITE) {
        if (gVrmChunks && !(prim->m_flags & done)) {
          VrmChunk *b = Vrm::FindChunk(prim->m_sprite);

          if (b && b->m_tag == magic) {
            prim->m_sprite = (int)(gVrmData + b->m_offset);
          }
          prim->m_flags |= done;
        }
      } else if ((prim->m_flags & CobjetText::KIND_MASK) ==
                 CobjetText::KIND_LIST) {
        prim->m_list->Resolve();
      }
    } while (0);
  }
}
