#ifndef LANGIMG_SHADOW_H
#define LANGIMG_SHADOW_H

// chunk_56's shadows (by the look of them: a grey, semi-transparent textured patch laid on the
// ground under a racer, two per RaceEntry at its 0x54 and 0xC8): a mesh of four quads on nine
// points (gVrmTable[37]'s texture split in two each way), turned to the racer's heading and
// sized to its box, its points set on the collision surface's height under them, drawn just in
// front of the ground for each screen that sees it. Plain names: no class is known.

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"
#include "langimg/collision.h"
#include "langimg/mesh.h"

extern "C" {

// A shadow (0x74 bytes)
struct Shadow {
    MATRIX m_mat;     // where it is, turned to the heading
    CollPos m_coll;   // 0x20: where it is on the collision surface
    ModelMesh m_mesh; // 0x40: its points (SVECTORs) and quads (ShadowQuads)
    int m_visible[2]; // 0x6C: seen by each player's screen
};

// Its quads and points as new[] makes them (their constructors empty, as the original's)
struct ShadowQuad : MeshFace {
    ShadowQuad() {
    }
};
struct ShadowPoint : SVECTOR {
    ShadowPoint() {
    }
};

// Made at p in grey n (its mesh; 0 when out of memory), its mesh freed, placed at p unturned,
// turned to m and sized to the box lo..hi when a screen sees it, its points set on the ground,
// drawn for screen i
int ShadowInit(Shadow *c, Vector3 *p, int n);
void ShadowFree(Shadow *o);
void ShadowPlace(Shadow *c, Vector3 *p);
void ShadowUpdate(Shadow *c, MATRIX *m, Vector3 *lo, Vector3 *hi);
void ShadowFitGround(Shadow *c);
void ShadowDraw(Shadow *d, int i);
}

#endif
