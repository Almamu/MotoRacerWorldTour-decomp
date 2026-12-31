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
#include <inline_c.h>
#include <libgte.h>
#include <stdarg.h>
#include <string.h>

/* The Cobjet file (docs/source_files.md): Cobjet, the angle cache and
 * the matrix stack, to GCC's static initializer and
 * Matrix::Rotation, its deferred inline (CName, the original object's head, is
 * cname.cpp). The angle cache (CobjetAngles), the models' drawing
 * (CobjetModel) and the list of objects (CobjetList) sit between Cobjet's
 * methods and stay here: Cobjet's vtable ends the file's data, the angle
 * cache's and stack's tables are read on both sides, and the copy of
 * Matrix::Rotation at the end is called by Cobjet's SetRotation* (any part but
 * the last would get a copy of its own). Once three objects for their flags
 * (the old chunk_02a and 02b, chunk_02c's CobjetAngles::Cache, chunk_02d and
 * chunk_03's head); one with the game's flags, the angle cache's and matrix
 * stack's tables reached through their small declarations (cobjet.h) where the
 * original builds an entry's address with one la
 * (docs/matching/issue-3-langimg-chunk02.md). */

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

static inline void ClearParts(Cobjet *object) {
  object->m_lods = 0;
  object->m_lodCount = 0;
}

/* The object reset: position, its own identity matrix (row by row: the
 * diagonal, the translation, then the other two, the later first), its
 * parts and links cleared, colour MODEL_COLOUR_NEUTRAL. */
void Cobjet::Init() {
  m_pos.Zero();
  m_matp = 0;
  m_mat.Identity();
  // the parts cleared here and again by ClearParts (the original stores
  // both twice)
  m_lods = 0;
  m_lodCount = 0;
  m_lod = COBJET_LOD_NONE;
  m_sound = COBJET_SOUND_NONE;
  m_startSound = COBJET_SOUND_NONE;
  m_links = 0;
  m_unused = 0;
  m_drawn = 0;
  m_top = TOP_CHILD;
  ClearParts(this);
  m_palette = 0;
  m_color = MODEL_COLOUR_NEUTRAL;
  m_tree = 0;
}

/* Functions on Cobjet with C linkage, built with GCC 2.91.66 like the
 * game's other plain functions (docs/matching/issue-3-langimg-chunk02.md). */

/* Sets up the object's parts (Cobjet::AllocLods) and the count part numbers
 * that follow; m_lod is the first that isn't COBJET_LOD_NONE. The position and
 * rotation given aren't read. */
int Cobjet::SetLods(Vector3 *pos, SVector *rot, int count, ...) {
  int ok = 0;
  int i;
  int j;
  int end;

  m_matp = 0;
  if (AllocLods(count)) {
    if (m_lods) {
      va_list ap;

      va_start(ap, count);
      for (i = 0; i < count; i++) {
        m_lods[i] = va_arg(ap, int);
      }
      va_end(ap);
    }
    j = 0;
    end = count;
    m_lod = COBJET_LOD_NONE;
  /* the test of j at the top, of m_lod at the bottom: a goto */
  top:
    if (j < end) {
      if (m_lods[j] != COBJET_LOD_NONE) {
        m_lod = j;
      }
      j++;
      if (m_lod == COBJET_LOD_NONE) {
        goto top;
      }
    }
    ok = 1;
  }
  return ok;
}

/* Points the object at a matrix; FLAG_SHARED_MATRIX when it isn't its own. */
void Cobjet::SetMatrix(Matrix *matrix, int own) {
  if (own) {
    m_flags &= ~FLAG_SHARED_MATRIX;
  } else {
    m_flags |= FLAG_SHARED_MATRIX;
  }
  m_matp = matrix;
}

// The rotation, x, then y, then z: its matrices are the inline's locals, so
// their addresses are computed anew for each call, as the original's
static inline void RotateXYZ(Cobjet *object, SVector *rot) {
  Matrix rotX;
  SVector angles;
  Matrix rotY;
  Matrix rotZ;
  Matrix result;
  Matrix partial;
  Matrix *dest;

  angles.Set(rot->vx, 0, 0);
  rotX.RotationNoTrans(&angles);
  angles.Set(0, rot->vy, 0);
  rotY.RotationNoTrans(&angles);
  angles.Set(0, 0, rot->vz);
  rotZ.RotationNoTrans(&angles);
  dest = object->m_matp;
  rotY.Mul(&rotX, &partial);
  rotX.Trans()->RotateGte((Vector3 *)partial.t);
  *partial.Trans() += *rotY.Trans();
  partial.Mul(&rotZ, &result);
  rotZ.Trans()->RotateGte((Vector3 *)result.t);
  *result.Trans() += *partial.Trans();
  *dest = result;
}

/* Sets the object's rotation (x, then y, then z) and position; with no
 * position it keeps its own. */
void Cobjet::SetRotationXYZ(SVector *rot, Vector3 *pos) {
  Vector3 position;

  if (!m_matp) {
    UseOwnMatrix();
  }
  if (!pos) {
    GetPosition(&position);
  }
  if (rot) {
    RotateXYZ(this, rot);
  }
  if (pos) {
    m_matp->SetTrans(*pos);
  } else if (rot) {
    m_matp->SetTrans(position);
  }
}

// The rotation, x, then z, then y
static inline void RotateXZY(Cobjet *object, SVector *rot) {
  Matrix rotX;
  SVector angles;
  Matrix rotY;
  Matrix rotZ;
  Matrix result;
  Matrix partial;
  Matrix *dest;

  angles.Set(rot->vx, 0, 0);
  rotX.RotationNoTrans(&angles);
  angles.Set(0, rot->vy, 0);
  rotY.RotationNoTrans(&angles);
  angles.Set(0, 0, rot->vz);
  rotZ.RotationNoTrans(&angles);
  dest = object->m_matp;
  rotZ.Mul(&rotX, &partial);
  rotX.Trans()->RotateGte((Vector3 *)partial.t);
  *partial.Trans() += *rotZ.Trans();
  partial.Mul(&rotY, &result);
  rotY.Trans()->RotateGte((Vector3 *)result.t);
  *result.Trans() += *partial.Trans();
  *dest = result;
}

/* As Cobjet::SetRotationXYZ, the rotation in the order x, z, y. */
void Cobjet::SetRotationXZY(SVector *rot, Vector3 *pos) {
  Vector3 position;

  if (!m_matp) {
    UseOwnMatrix();
  }
  if (!pos) {
    GetPosition(&position);
  }
  if (rot) {
    RotateXZY(this, rot);
  }
  if (pos) {
    m_matp->SetTrans(*pos);
  } else if (rot) {
    m_matp->SetTrans(position);
  }
}

// The rotation, z then y then x, into the caller's rotX: a parameter, so its
// address stays in a saved register as the original's
static inline void RotateZYX(Cobjet *object, SVector *rot, Matrix *rotX) {
  SVector angles;
  Matrix rotY;
  Matrix rotZ;
  Matrix result;
  Matrix partial;
  Matrix *dest;

  angles.Set(rot->vx, 0, 0);
  rotX->RotationNoTrans(&angles);
  angles.Set(0, rot->vy, 0);
  rotY.RotationNoTrans(&angles);
  angles.Set(0, 0, rot->vz);
  rotZ.RotationNoTrans(&angles);
  dest = object->m_matp;
  rotY.Mul(&rotZ, &partial);
  rotZ.Trans()->RotateGte((Vector3 *)partial.t);
  *partial.Trans() += *rotY.Trans();
  partial.Mul(rotX, &result);
  rotX->Trans()->RotateGte((Vector3 *)result.t);
  *result.Trans() += *partial.Trans();
  *dest = result;
}

/* Sets the object's rotation (in the order z, y, x) and, if given, its
 * position. */
void Cobjet::SetRotationZYX(SVector *rot, Vector3 *pos) {
  Matrix rotX;

  if (!m_matp) {
    UseOwnMatrix();
  }
  if (rot) {
    RotateZYX(this, rot, &rotX);
  }
  if (pos) {
    m_matp->SetTrans(*pos);
  }
}

// The old chunk_02b ends here. Matrix::Rotation's body after its callers: they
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
 * arms (merged again by the jump pass) put `this` in a register of its own,
 * as the original's copy to $a2 shows; written once, `this` stays in $a0. */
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
    SVector copy;
    SVector angles;

    m_matp->AnglesYXZ(&angles);
    copy = angles;
    *out = copy;
  }
}

/* The file's tables, in .sbss at 0x800CA350 (docs/data_map.md, ".bss"): the
 * matrix stack (static) and the angle cache's objects and angles. Their
 * element types' empty constructors are GCC's static initializer, the file's
 * last function before the synthesized destructors: the cache's angles, a
 * common symbol under -fconserve-space (Makefile), counted by their sentry
 * (__sngCobjetAngles), then the stack's. */
CobjetAngles gCobjetAngles[COBJET_ANGLE_CACHE_SIZE];
static CobjetStackMatrix gCobjetMatrixStack[COBJET_MATRIX_STACK_DEPTH];
Cobjet *gCobjetAngleObjectList[COBJET_ANGLE_CACHE_SIZE];

/* Empties the angle cache. */
void CobjetAngles::Clear() {
  int i;

  for (i = COBJET_ANGLE_CACHE_SIZE - 1; i >= 0; i--) {
    gCobjetAngleObjectList[i] = 0;
  }
  gCobjetAngleLast = -1;
}

/* Caches an object's angles, over the oldest entry. */
void CobjetAngles::Cache(Cobjet *object, SVector *angles) {
  Cobjet **slot;

  if (++gCobjetAngleLast >= COBJET_ANGLE_CACHE_SIZE) {
    gCobjetAngleLast = 0;
  }
  slot = &gCobjetAngleObjectList[gCobjetAngleLast];
  gCobjetAngles[gCobjetAngleLast] = *angles;
  *slot = object;
}

/* The angle cache's last entry and the matrix stack's depth, the file's .data
 * (0x800C493C), and between them a word nothing reads (0x5F6D, "m_" in
 * ASCII) */
int gCobjetAngleLast = 0;
int gCobjetUnusedWord = 0x5F6D;
int gCobjetMatrixDepth = -1;

/* An object's angles from the cache, newest first; 0 if not there. */
int CobjetAngles::Cached(Cobjet *object, SVector *out) {
  int i = gCobjetAngleLast;
  int start = i;

  if (i >= 0) {
    do {
      if (gCobjetAngleObjectList[i] == object) {
        *out = gCobjetAngles[i];
        return 1;
      }
      if (--i < 0) {
        i = COBJET_ANGLE_CACHE_SIZE - 1;
      }
    } while (i != start);
  }
  return 0;
}

void Cobjet::SetAngles(SVector *angles) {}

void Cobjet::RotateX(int angle) {}

void Cobjet::RotateY(int angle) {}

void Cobjet::RotateZ(int angle) {}

/* Sets m_top on the object and, unless already set, its subtree. */
void Cobjet::SetTop(int top, int force) {
  if (force || m_top == TOP_UNKNOWN) {
    m_top = top;
    if (m_tree) {
      if (m_tree->m_first) {
        m_tree->m_first->SetTop(TOP_CHILD, 1);
      }
      if (m_tree->m_next) {
        m_tree->m_next->SetTop(TOP_CHILD, 1);
      }
    }
  }
}

/* How many objects follow this one along m_tree->m_next. */
int Cobjet::CountNext() {
  int count = 0;
  Cobjet *next = m_tree ? m_tree->m_next : 0;

  while (next) {
    count++;
    next = next->m_tree ? next->m_tree->m_next : 0;
  }
  return count;
}

/* The level of detail for a point: its distance to the camera, scaled
 * (0 to 3). */
inline int Camera::Lod(Vector3 *pos) {
  CameraLens *lens;
  int x, y, z, largest, lod;

  Vector3 offset = *pos - m_pos;
  lens = m_lens;
  x = offset.vx;
  y = offset.vy;
  z = offset.vz;
  if (x < 0) {
    x = -x;
  }
  if (y < 0) {
    y = -y;
  }
  if (z < 0) {
    z = -z;
  }
  largest = x;
  if (largest < y) {
    largest = y;
  }
  if (largest < z) {
    largest = z;
  }
  lod = (((largest * 2 + x + y + z) * lens->m_lodScale) >> 8) * 4 /
        ((lens->m_curFar << 12) * 3);
  if ((u32)lod > 3) {
    lod = 3;
  }
  return lod;
}

/* Draws the object's model, its level of detail chosen by its distance to
 * the camera. */
void CobjetModel::DrawModel(Matrix *matrix) {
  Vector3 pos;
  int distanceLod;
  int lod;

  pos = *m_matp->Trans();
  distanceLod = m_lodCount >= 2 ? gCamera->Lod(&pos) : 0;
  lod = distanceLod;
  if (lod >= m_lodCount) {
    lod = m_lodCount - 1;
  }
  m_lod = lod;
  gModelColour = m_color;
  {
    Model *model = gModels->m_items[m_lods[lod]];

    if (m_flags & FLAG_ENV_MAPPED) {
      gEnvMap.m_texture = (VrmTexture *)m_texture;
      gEnvMap.m_index = -1; // not one of Vrm::s_table's
    }
    model->Draw(matrix);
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
void CobjetModel::DrawPrim(Matrix *matrix) {
  Camera *camera = gCamera;
  Matrix toView;
  Matrix *toViewRef = &toView;
  long offset[3];
  long *objectPos;
  long *cameraPos;
  CameraLens *lens;
  CobjetText *prim;
  int page;
  int zsf3, zsf4;
  int tx, ty, tz;
  int gteFlags;
  int facing;
  int screenXY;

  camera->m_view.Mul(matrix, toViewRef);
  {
    long x = matrix->t[0];

    objectPos = matrix->t;
    x -= camera->m_view.t[0];
    cameraPos = camera->m_view.t;
    {
      long y = objectPos[1];
      long z = objectPos[2];

      y -= cameraPos[1];
      z -= cameraPos[2];
      offset[0] = x;
      offset[1] = y;
      offset[2] = z;
    }
  }
  ((Vector3 *)offset)->RotateGte(toView.Trans());
  lens = gCamera->m_lens;
  {
    int numerator = lens->m_otLength << 16;
    int halfFar = lens->m_curFar << 14;

    zsf3 = numerator / ((lens->m_curFar << 15) + halfFar);
    zsf4 = numerator / (lens->m_curFar << 16);
  }
  GTE_CTC2(zsf3, 29);
  GTE_CTC2(zsf4, 30);
  tx = toView.t[0] >> 2;
  ty = toView.t[1] >> 2;
  tz = toView.t[2] >> 2;
  GTE_SET_ROT(toViewRef);
  GTE_CTC2(tx, 5);
  GTE_CTC2(ty, 6);
  GTE_CTC2(tz, 7);
  prim = m_prim;
  page = prim->m_colour;
  if (m_texture) {
    page = m_texture ? m_texture : prim->m_colour;
  }
  // a triangle about the origin, (-256, -256), (0, 256), (256, 0), its
  // facing (NCLIP) the prim's
  GTE_MTC2(0xFF00FF00, 0);
  GTE_MTC2(0, 1);
  GTE_MTC2(0x1000000, 2);
  GTE_MTC2(0, 3);
  GTE_MTC2(0x100, 4);
  GTE_MTC2(0, 5);
  gte_rtpt();
  GTE_CFC2(gteFlags, 31);
  gte_nclip_b();
  GTE_MFC2(facing, 24);
  if (facing > 0) {
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
    gte_rtps();
    GTE_MFC2(screenXY, 14);
    if ((m_prim->m_flags & COBJET_TEXT_KIND_MASK) == CobjetText::KIND_LETTERS) {
      m_prim->DrawLetters(page, (short)screenXY, screenXY >> 16);
    } else {
      m_prim->DrawItem(page, (short)screenXY, screenXY >> 16);
    }
  }
}

// out = this * right, translation included, through a local
inline void Matrix::ComposeTo(Matrix *right, Matrix *out) {
  Matrix result;

  Mul(right, &result);
  right->Trans()->RotateGte((Vector3 *)result.t);
  *result.Trans() += *((Vector3 *)t);
  *out = result;
}

// matrix's translation seen from the camera (gCamera, read again for its
// position as the original's), through a vector of its own
inline void Camera::ViewToWorld(Vector3 *pos, Matrix *matrix) {
  Camera *camera = gCamera;
  Vector3 fromCamera;

  camera->m_inverse.Rotate(matrix->Trans(), &fromCamera);
  fromCamera += *camera->m_inverse.Trans();
  pos->SetSum(gCamera->m_pos, fromCamera);
}

/* The translation copies field by field through locals (Matrix::SetTrans,
 * Vector3::Set), and the vectors of the draw (translation at 0x10, childPos at
 * 0x20) declared once after the matrix, so that the child block's saved matrix
 * and position go above them at 0x30 and 0x50
 * (docs/matching/issue-3-langimg-chunk02.md) */
/* Draws an object and its tree: its matrix put on the matrix stack
 * (composed with its parent's, or the camera's for a camera-attached
 * one), the object drawn as its flags say, then its next sibling and its
 * first child. Returns whether it was drawn. */
int CobjetModel::DrawTree(Matrix *parent, int hidden) {
  int drawn = 0;
  int flags;
  Matrix *matrix;
  int shown;
  int hasModel;

  gCobjetMatrixDepth++;
  flags = m_flags;
  if (!hidden) {
    if (!(flags & FLAG_SHOWN) &&
        (!m_tree || (!m_tree->m_first && !m_tree->m_next))) {
      m_drawn = 1;
    } else if ((flags & (0x100 | FLAG_MOVED)) == 0x100 || (flags & 0x100000)) {
      // bits 0x100 (unless moved) and 0x100000: their meaning isn't known
      m_drawn = 1;
    }
  }
  if (!m_drawn) {
    Camera *camera;

    if ((flags & FLAG_ON_CAMERA) && (camera = gCamera)) {
      Matrix *own = m_matp;

      matrix = &gCobjetMatrixStack[gCobjetMatrixDepth];
      camera->m_inverse.ComposeTo(own, matrix);
      {
        Vector3 pos;
        Vector3 *positionRef = &pos;

        Camera::ViewToWorld(positionRef, m_matp);
        {
          long x = positionRef->vx;
          long y = positionRef->vy;
          long z = positionRef->vz;

          matrix->t[0] = x;
          matrix->t[1] = y;
          matrix->t[2] = z;
        }
      }
      flags |= FLAG_VISIBLE | FLAG_SHOWN;
    } else {
      Matrix *own = m_matp;

      if (parent) {
        matrix = &gCobjetMatrixStack[gCobjetMatrixDepth];
        parent->ComposeTo(own, matrix);
      } else {
        matrix = own;
      }
    }
    Vector3 translation;
    Vector3 childPos;

    shown = 0;
    if (((flags & (FLAG_VISIBLE | FLAG_SHOWN)) == (FLAG_VISIBLE | FLAG_SHOWN) ||
         (flags & FLAG_ALWAYS_DRAWN)) &&
        !hidden) {
      shown = 1;
    }
    hasModel = 0;
    if (m_lods && m_lod != COBJET_LOD_NONE &&
        m_lods[m_lod] != COBJET_LOD_NONE) {
      if (!(flags & FLAG_NO_MODEL)) {
        hasModel = 1;
      }
    }
    if (shown) {
      drawn = 1;
      if (flags & FLAG_PRIM) {
        DrawPrim(matrix);
      } else if (hasModel) {
        if (flags & FLAG_BILLBOARD) {
          if (flags & FLAG_SPRITE) {
            int lod = m_lodCount > 0 ? 0 : m_lodCount - 1;

            m_lod = lod;
            gModels->m_items[m_lods[lod]]->DrawSprite(matrix);
          } else if (flags & FLAG_BILLBOARD_UPRIGHT) {
            {
              long x = matrix->t[0];
              long y = matrix->t[1];
              long z = matrix->t[2];

              translation.vx = x;
              translation.vy = y;
              translation.vz = z;
            }
            gCamera->m_billboardY.SetTrans(translation);
            DrawModel(&gCamera->m_billboardY);
          } else if (flags & FLAG_COPIES) {
            int lod = m_lodCount > 0 ? 0 : m_lodCount - 1;

            m_lod = lod;
            gModels->m_items[m_lods[lod]]->DrawCopies(&gCamera->m_billboardY);
          } else {
            {
              long x = matrix->t[0];
              long y = matrix->t[1];
              long z = matrix->t[2];

              translation.vx = x;
              translation.vy = y;
              translation.vz = z;
            }
            gCamera->m_billboard.SetTrans(translation);
            DrawModel(&gCamera->m_billboard);
          }
        } else {
          gModelPalette = m_palette << 24;
          DrawModel(matrix);
        }
      }
    }
    {
      long x = matrix->t[0];
      long y = matrix->t[1];
      long z = matrix->t[2];

      translation.vx = x;
      translation.vy = y;
      translation.vz = z;
    }
    m_pos.Set(translation);
    if (m_tree) {
      CobjetModel *child;

      if (m_tree->m_next) {
        ((CobjetModel *)m_tree->m_next)->DrawTree(parent, hidden);
      }
      child = (CobjetModel *)m_tree->m_first;
      if (child) {
        if (flags & FLAG_CHILD_OFFSET) {
          Matrix saved = *child->m_matp;
          Vector3 pos;
          Cobjet *follower;

          if (child->m_tree && (follower = child->m_tree->m_next) &&
              follower->m_matp) {
            pos = child->m_pos;
            childPos.SetSum(*(&((CobjetInterface *)this)->m_offset), pos);
            follower->m_matp->SetTrans(childPos);
          }
          pos = *child->m_matp->Trans();
          *child->m_matp = *m_matp;
          child->m_matp->t[0] = pos.vx;
          child->m_matp->t[1] = pos.vy;
          child->m_matp->t[2] = pos.vz;
          child->DrawTree(matrix, hidden);
          pos.Set(*child->m_matp->Trans());
          *child->m_matp = saved;
          child->m_matp->t[0] = pos.vx;
          child->m_matp->t[1] = pos.vy;
          child->m_matp->t[2] = pos.vz;
        } else {
          child->DrawTree(matrix, hidden);
        }
      }
    }
    m_drawn = 1;
    m_flags &= ~FLAG_VISIBLE;
  }
  gCobjetMatrixDepth--;
  return drawn;
}

/* Scales the parts that the list's objects of a kind use. */
void CobjetList::ScaleModels(ModelTable *models, int far, int otLength,
                             int kind) {
  s8 used[256]; // by model (memset over the table's count of them)
  int modelCount;
  int i;

  if (!models) {
    return;
  }
  modelCount = models->m_count;
  memset(used, 0, modelCount);
  for (i = 0; i < m_count; i++) {
    Cobjet *object = m_items[i];

    // and bits 0x800, 0x4000 and 0x20000000, whose meaning isn't known
    if (object &&
        !(object->m_flags &
          (Cobjet::FLAG_FLAT | Cobjet::FLAG_PRIM | 0x800 |
           Cobjet::FLAG_CHILD_OFFSET | 0x4000 | Cobjet::FLAG_SCENE_CAMERA |
           Cobjet::FLAG_COPIES | 0x20000000)) &&
        (object->m_flags & COBJET_KIND_MASK) ==
            (u32)(kind << Cobjet::KIND_SHIFT) &&
        object->m_lods) {
      int k;

      for (k = 0; k < object->m_lodCount; k++) {
        used[object->m_lods[k]] = 1;
      }
    }
  }
  for (i = 0; i < modelCount; i++) {
    if (used[i]) {
      int depth = (models->m_items[i]->m_scale >> 8) * far;

      models->m_items[i]->m_zsf3 = (otLength << 16) / (depth * 3);
      models->m_items[i]->m_zsf4 = (otLength << 16) / (depth * 4);
    }
  }
}

/* Resets m_top on the list's objects, then sets it again down their trees
 * (FLAG_FLAT objects left alone). */
void CobjetList::FindTops() {
  int left;
  Cobjet **slot;
  Cobjet *object;

  left = m_count;
  slot = m_items;
  do {
    object = *slot;
    if (object && !(object->m_flags & Cobjet::FLAG_FLAT)) {
      object->m_top = Cobjet::TOP_UNKNOWN;
    }
    slot++;
  } while (--left);
  left = m_count;
  slot = m_items;
  do {
    object = *slot;
    if (object && !(object->m_flags & Cobjet::FLAG_FLAT)) {
      object->SetTop(Cobjet::TOP_ROOT, 0);
    }
    slot++;
  } while (--left);
}

/* chunk_03's head (docs/matching/issue-4-langimg-chunk03.md) */

/* The subclasses' constructors set the vtable pointer (Cobjet + 0x50)
 * themselves (cobjet.h). */

static inline Cobjet *Next(Cobjet *object) {
  return object->m_tree ? object->m_tree->m_next : 0;
}

static inline Cobjet *First(Cobjet *object) {
  return object->m_tree ? object->m_tree->m_first : 0;
}

/* Draws the list's objects from start on, count of them: their drawn flags
 * cleared first, then each top object's tree. */
void CobjetList::Draw(int start, int count) {
  Cobjet **slot;
  Cobjet *object;
  int i;

  gModelInScratch = 0;
  if (count > 0) {
    i = count;
    slot = m_items + start;
    do {
      object = *slot;
      if (object && !(object->m_flags & Cobjet::FLAG_FLAT)) {
        object->m_drawn = 0;
      }
      slot++;
    } while (--i);
    i = count;
    slot = m_items + start;
    do {
      object = *slot;
      if (object && object->m_top && !(object->m_flags & Cobjet::FLAG_FLAT)) {
        if (((CobjetModel *)object)->DrawTree(0, 0)) {
          m_drawn++;
        }
      }
      slot++;
    } while (--i);
  }
}

/* Makes room for count part numbers. */
int Cobjet::AllocLods(int count) {
  int ok = 0;

  if (count > 0) {
    if (m_lods) {
      delete[] m_lods;
      m_lods = 0;
    }
    ok = (m_lods = new short[count]) != 0;
    m_lodCount = count;
    m_lod = 0;
  }
  return ok;
}

/* The model of the object's current part, or 0. */
Model *Cobjet::GetModel() {
  Model *model = 0;

  if (m_lodCount > 0) {
    model = gModels->m_items[m_lods[m_lod]];
  }
  return model;
}

/* Sets m_sound, through SceneSounds::StopFor and SceneSounds::StartFor;
 * COBJET_SOUND_NONE clears it. */
void Cobjet::SetSound(int sound) {
  if (sound == COBJET_SOUND_NONE) {
    if (m_sound != sound) {
      SceneSounds::StopFor(this);
    }
  } else if (m_sound != sound) {
    if (m_sound != COBJET_SOUND_NONE) {
      SceneSounds::StopFor(this);
    }
    m_sound = sound;
    SceneSounds::StartFor(this);
  }
}

void Cobjet::StartSound() { SetSound(m_startSound); }

/* Stops the object's animations of that kind (CanimBase::KIND_ANY: all), their
 * m_nextKey cleared. */
void Cobjet::StopAnims(int kind) {
  CobjetLink *link;

  for (link = m_links; link; link = link->m_next) {
    CanimBase *anim = gCobjetAnims->m_items[link->m_index];

    if (anim && (kind == CanimBase::KIND_ANY || anim->m_id == kind)) {
      anim->m_nextKey = 0;
    }
  }
}

/* Restarts the object's animations of that kind (CanimBase::KIND_ANY: all). */
void Cobjet::RestartAnims(int kind) {
  CobjetLink *link;

  for (link = m_links; link; link = link->m_next) {
    CanimBase *anim = gCobjetAnims->m_items[link->m_index];

    if (anim && (kind == CanimBase::KIND_ANY || anim->m_id == kind)) {
      anim->Seek(0, 0, 0);
      anim->ApplyKey();
      anim->Start(0, 0, 1, -1); // its key's time and direction, snapped, now
    }
  }
}

/* Applies an animation to the object once (CANIM_BASE_SNAP_MASK's bits force
 * it, CANIM_BASE_HOLD_MASK's hold it back): for CanimMove's kinds, on an object
 * without a matrix, its position and Cobjet::SetAngles. */
int Cobjet::ApplyAnim(CanimMove *anim) {
  int applied = 0;
  int moved;
  /* A workaround: the frame's 0x20 bytes of locals (docs/decomp.md,
   * "Steering that stays") */
  int unused[8] UNUSED;

  if (!(anim->m_flags & CANIM_BASE_HOLD_MASK)) {
    gCobjetAnimated = this;
    if (anim->m_flags & CANIM_BASE_SNAP_MASK) {
      m_flags |= FLAG_MOVED;
      moved = 1;
    } else {
      moved = anim->Update();
    }
    if (moved) {
      switch (anim->m_id) {
      case CanimBase::KIND_MOVE:
      case CanimBase::KIND_MOVE_CAMERA:
      case CanimBase::KIND_MOVE_UNUSED:
        if (!m_matp) {
          Vector3 *pos = &anim->m_pos;

          // m_path.m_bits.m_moved (CANIM_MOVE_PATH_MOVED_MASK), signed
          if ((anim->m_path.m_flags << 16) >> 28) {
            m_flags |= FLAG_MOVED;
            m_matp->t[0] = pos->vx;
            m_matp->t[1] = pos->vy;
            m_matp->t[2] = pos->vz;
          }
          // m_turnBits.m_turned (CANIM_MOVE_TURNED_MASK)
          if (anim->m_turnFlags << 8) {
            SetAngles(&anim->m_ang);
            m_flags |= FLAG_MOVED;
          }
        }
        break;
      default:
        m_flags |= FLAG_MOVED;
        break;
      }
      anim->m_flags &= ~CANIM_BASE_SNAP_MASK;
      applied = 1;
    }
  }
  return applied;
}

/* Puts an object in the list's slot i, the one there removed first. */
int CobjetList::Set(int i, Cobjet *object) {
  int ok = 0;

  if (m_items && i >= 0 && i < m_count) {
    DeleteAt(i);
    ok = 1;
    m_items[i] = object;
  }
  return ok;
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
  Cobjet *object = 0;
  int i = FindIndex(name, len);

  if (i != COBJET_NO_SLOT) {
    object = m_items[i];
  }
  return object;
}

/* The slot of the list's last object of that name (lower-cased, at most
 * len characters; COBJET_NAME_WHOLE: whole), or COBJET_NO_SLOT. */
int CobjetList::FindIndex(const char *name, int len) {
  char lower[32];
  int found = COBJET_NO_SLOT;
  int count = m_count;
  int left;
  int i;
  char *out;
  u8 ch;
  Cobjet **slot;
  const char *in;

  if (name && count > 0) {
    out = lower;
    in = name;
    left = sizeof(lower) - 1;
    if (len > 0 && left < len) {
      left = len;
    }
    ch = *name;
    *out = ch;
    goto lower;
  next:
    in++;
    ch = *in;
    if (!*(s8 *)in) {
      goto end;
    }
    *out = ch;
  lower:
    if (ch >= 'A' && ch <= 'Z') {
      *out = ch + ('a' - 'A');
    }
    out++;
    if (--left > 0) {
      goto next;
    }
  end:
    i = count - 1;
    *out = 0;
    slot = &m_items[i];
    if (slot) {
      if (len != COBJET_NAME_WHOLE) {
        do {
          if (*slot && (*slot)->Equals(lower, len, 1)) {
            found = i;
            break;
          }
          i--;
          slot--;
        } while (i >= 0);
      } else {
        do {
          if (*slot && (*slot)->Equals(lower, sizeof(lower), 1)) {
            found = i;
            break;
          }
          i--;
          slot--;
        } while (i >= 0);
      }
    }
  }
  return found;
}

/* The list's first free slot, or -1: a for (;;) whose test and continue
 * loop.c leaves unrotated (a while (i < m_count) is rotated, the original
 * isn't), the -1 hoisted into a register of its own. */
int CobjetList::FreeSlot() {
  int slot = COBJET_NO_SLOT;

  if (m_items) {
    int i = 0;

    for (;;) {
      if (i < m_count) {
        if (!m_items[i]) {
          slot = i;
        }
        i++;
        if (slot == COBJET_NO_SLOT) {
          continue;
        }
      }
      break;
    }
  }
  return slot;
}

/* The list's object whose tree has child first or next
 * (CobjetList::FindParentIndex). */
Cobjet *CobjetList::FindParent(Cobjet *child, int *first) {
  int i = FindParentIndex(child, first);
  Cobjet *parent = 0;

  if (i >= 0) {
    parent = m_items[i];
  }
  return parent;
}

/* The slot of the list's object whose tree has child as its first child
 * (*first = 1) or next sibling (*first = 0), or -1. */
int CobjetList::FindParentIndex(Cobjet *child, int *first) {
  int slot = COBJET_NO_SLOT;
  int i;

  *first = 1;
  if (child && m_items) {
    int one;
    int none;

    i = 0;
    one = 1;
    none = COBJET_NO_SLOT;
  top:
    if (i < m_count) {
      Cobjet *object = m_items[i];

      if (object && object->m_tree) {
        if (object->m_tree->m_first == child) {
          slot = i;
          *first = one;
        } else if (object->m_tree->m_next == child) {
          slot = i;
          *first = 0;
        }
      }
      i++;
      if (slot == none) {
        goto top;
      }
    }
  }
  return slot;
}

/* Cobjet's subclasses' constructors (and the interface's destructor;
 * cobjetmotion.h), between the list's methods where the original has them: a
 * file of their own would cut the list's code in two. */
/* CobjetCameraMotion's constructor: no target. */
CobjetCameraMotion::CobjetCameraMotion() { m_target = -1; }

/* CobjetLightMotion's constructor. */
CobjetLightMotion::CobjetLightMotion() { m_unused54 = -1; }

/* CobjetInterface's constructor: a tree of its own. */
CobjetInterface::CobjetInterface() {
  CobjetTree *tree;

  m_ownTree.m_first = 0;
  m_ownTree.m_next = 0;
  tree = new CobjetTree;
  tree->m_first = 0;
  tree->m_next = 0;
  m_tree = tree;
  m_following = 0;
  m_after = 0;
  m_isFirst = 0;
}

/* CobjetInterface's destructor. */
CobjetInterface::~CobjetInterface() {
  if (m_tree) {
    delete m_tree;
    m_tree = 0;
  }
}

/* Puts iface in the list's tree in front of object: iface takes object's
 * place and object becomes its first child. */
void CobjetList::InsertInterface(CobjetInterface *iface, Cobjet *object) {
  int first;
  Cobjet *parent;
  Cobjet *last;
  Cobjet *prev;
  int followers;

  if (iface && object) {
    parent = FindParent(object, &first);
    last = object;
    prev = parent;
    if (first) {
      prev = 0;
    }
    while (Next(last)) {
      prev = last;
      last = Next(last);
    }
    if (!last->m_tree) {
      last->m_tree = &iface->m_ownTree;
    }
    if (first) {
      followers = object->CountNext();
      if (followers >= 2) {
        if (parent) {
          parent->m_tree->m_first = last;
        }
        last->m_tree->m_next = Next(object);
        prev->m_tree->m_next = iface;
        object->m_tree->m_next = First(iface);
        iface->m_tree->m_first = object;
        iface->m_after = prev;
        iface->m_isFirst = 0;
      } else if (followers == 1) {
        if (parent) {
          parent->m_tree->m_first = last;
        }
        last->m_tree->m_next = iface;
        object->m_tree->m_next = First(iface);
        iface->m_tree->m_first = object;
        iface->m_after = last;
        iface->m_isFirst = 0;
      } else {
        if (parent) {
          parent->m_tree->m_first = iface;
        }
        object->m_tree->m_next = iface->m_following;
        iface->m_tree->m_first = object;
        iface->m_after = parent;
        iface->m_isFirst = 1;
      }
    } else {
      iface->m_isFirst = 0;
      if (parent) {
        parent->m_tree->m_next = last;
      }
      if (object == prev) {
        last->m_tree->m_next = iface;
        iface->m_after = last;
      } else {
        last->m_tree->m_next = Next(object);
        prev->m_tree->m_next = iface;
        iface->m_after = prev;
      }
      iface->m_tree->m_first = object;
      object->m_tree->m_next = iface->m_following;
    }
  }
  FindTops();
}

/* Next, computed into a local first */
static inline Cobjet *NextOf(Cobjet *object) {
  Cobjet *next = 0;

  if (object->m_tree) {
    next = object->m_tree->m_next;
  }
  return next;
}

/* Takes iface out of the list's tree again (CobjetList::InsertInterface's
 * undo). */
void CobjetList::RemoveInterface(CobjetInterface *iface) {
  Cobjet *object;
  Cobjet *next;
  int found;

  if (iface) {
    if (iface->m_after) {
      if (iface->m_isFirst) {
        Cobjet *first = iface->m_tree->m_first;

        first->m_tree->m_next = 0;
        iface->m_after->m_tree->m_first = first;
      } else {
        iface->m_after->m_tree->m_next = iface->m_tree->m_first;
      }
    }
    object = iface->m_tree->m_first;
    if (object) {
      next = NextOf(object);
      found = 0;
      if (iface->m_following && next) {
      loop:
        if (!object) {
          goto out;
        }
        if (next == iface->m_following) {
          found = 1;
          object->m_tree->m_next = 0;
        } else {
          object = next;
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
    iface->m_tree->m_first = iface->m_following;
    iface->m_after = 0;
  }
  FindTops();
}

/* Sets and clears flags on the list's objects from..to. */
void CobjetList::SetFlags(int set, int clear, int from, int to) {
  Cobjet **slot = m_items + from;
  int count;

  if (to >= m_count) {
    to = m_count - 1;
  }
  count = to - from + 1;
  if (count > 0) {
    do {
      if (*slot) {
        (*slot)->m_flags = ((*slot)->m_flags | set) & ~clear;
      }
      slot++;
    } while (--count);
  }
}

/* Resolves the texture blocks of the list's models and prims once ("BLKS"
 * blocks become addresses), and the 2D item lists' (UiList::Resolve). */
void CobjetList::ResolveTextures() {
  int i;

  for (i = 0; i < m_count; i++) {
    int resolvedFlag = CobjetText::FLAG_RESOLVED;
    int blocksTag = VRM_TAG_BLKS;

    Cobjet *object = m_items[i];
    CobjetText *prim;

    if (!object) {
      continue;
    }
    /* A workaround: a do { } while (0) around the rest (its continues the
     * for's), for its loop weight on the registers (found by the permuter;
     * docs/decomp.md, "Steering that stays") */
    do {
      if (object->m_flags & Cobjet::FLAG_FLAT) {
        if (!(object->m_flags & Cobjet::FLAG_PRIM)) {
          continue;
        }
        prim = ((Cobjet2dVFonts *)object)->m_text;
      } else if (object->m_flags & Cobjet::FLAG_ENV_MAPPED) {
        VrmChunk *chunk = Vrm::FindChunk(((CobjetModel *)object)->m_texture);

        if (chunk && chunk->m_tag == blocksTag) {
          ((CobjetModel *)object)->m_texture =
              (int)(gVrmData + chunk->m_offset);
        }
        continue;
      } else if (object->m_flags & Cobjet::FLAG_PRIM) {
        prim = ((CobjetModel *)object)->m_prim;
      } else {
        continue;
      }
      if ((prim->m_flags & COBJET_TEXT_KIND_MASK) == CobjetText::KIND_SPRITE) {
        if (gVrmChunks && !(prim->m_flags & resolvedFlag)) {
          VrmChunk *chunk = Vrm::FindChunk(prim->m_sprite);

          if (chunk && chunk->m_tag == blocksTag) {
            prim->m_sprite = (int)(gVrmData + chunk->m_offset);
          }
          prim->m_flags |= resolvedFlag;
        }
      } else if ((prim->m_flags & COBJET_TEXT_KIND_MASK) ==
                 CobjetText::KIND_LIST) {
        prim->m_list->Resolve();
      }
    } while (0);
  }
}
