#ifndef LANGIMG_ENVMAP_H
#define LANGIMG_ENVMAP_H

// chunk_54c's environment map: a texture laid over a model ("Env" faces, the
// lit drawing of anim.h's Anim::DrawKind1Lit), its UVs from the model's normals
// as seen from a light. The scenes set its texture and light (chunk_18: the
// page's light, the "LightMotion" object's position), the race the bikes' and
// the cockpit's; an object's model can bring its own texture (chunk_02a's
// CobjetModel). Plain names: no class is known for the map itself; the
// scenes' object that carries it is CobjetEnvMap (the class table's name).

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/vector.h"
#include "langimg/vrm.h"
#include "psyq.h"

#ifdef __cplusplus
#include "langimg/cobjet.h"

// A menu scene's environment-mapped object (0x58 bytes, the class table's
// "CobjetEnvMap", which CModuleMenu::Start makes): a Cobjet and a word of its
// own. No virtual function of its own: GCC writes its vtable and destructor
// in the file that makes it (modulemenu.cpp)
class CobjetEnvMap : public Cobjet {
public:
  int m_54;
};

// The map's state (0x38 bytes)
struct EnvMap {
  int m_index; // 0x00: its texture's gVrmTable index, -1 when not from it
               // (nothing reads it)
  VrmTexture *m_texture; // 0x04: the texture
  Vector3 m_light;       // 0x08: the light's position
  Matrix *m_model; // 0x14: the model's matrix (its translation where it is)
  // 0x18: EnvMapSetMatrix's: rows 0 and 1 turn a normal into the texture's u
  // and v (the GTE's light matrix), t the texture's centre
  Matrix m_uv;

  // Empty: gEnvMap's static initializer (draw_colour.cpp) is its sentry's count
  EnvMap() {}
};

extern EnvMap gEnvMap; // the one the models are drawn with (draw_colour.cpp)

extern "C" {
#endif

// gEnvMap's fields by names of their own (draw_colour.cpp's second names), for
// racebikes.cpp's CModuleMr3::BikeDraw. At its -G5956 (or -G56) the field form
// (gEnvMap.m_index = 0x9E; gEnvMap.m_texture = ...; spr = &gEnvMap) gives the
// original's instructions but for one swap: the texture takes $a0 and the 0x9E
// $v1 (sched1 puts the texture's load first, so the 0x9E's shorter life wins
// local alloc). Tried (#1617): ~60 forms (statement orders, spr before or
// after, through spr, the texture or the index in a local of every integer
// type, an index variable reused from the function, an inline
// EnvMap::SetTexture(int), the do-whiles kept, which add a nop) and the
// permuter for 55 min on a reduced copy (its only score 0 reused the colour's
// switch variable, which in BikeDraw changes nothing)
extern int gEnvMapIndex;           // m_index
extern VrmTexture *gEnvMapTexture; // m_texture
extern Matrix *gEnvMapModel;       // m_model

// The map's m_uv from its light and m_model, for the texture's size
void EnvMapSetMatrix(EnvMap *o);

#ifdef __cplusplus
}
#endif

#endif
