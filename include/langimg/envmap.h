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

extern "C" {
#endif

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
};

// The one the models are drawn with, chunk_54c's .sbss at 0x800CBCA0, read and
// written field by field by names of their own (m_index, an int, is reached
// through $gp where the whole wouldn't be); the whole is gEnvMap (or (EnvMap
// *)&gEnvMapIndex).
extern EnvMap gEnvMap asm("gEnvMapIndex");
extern int gEnvMapIndex;           // m_index
extern VrmTexture *gEnvMapTexture; // m_texture
extern Vector3 gEnvMapLight;       // m_light
// gEnvMapLight declared small (an int), so its address is one la (chunks 18,
// 54c)
extern int gEnvMapLightSmall asm("gEnvMapLight");
extern Matrix *gEnvMapModel; // m_model
// m_uv's words chunk_62's lit drawing copies to the scratchpad, by names of
// their own (through one symbol GCC shares the address's lui and the loads come
// out in another order)
extern int gEnvMapUV00; // m[0][0] and m[0][1]
extern int gEnvMapUV02; // m[0][2] and m[1][0]
extern int gEnvMapUV11; // m[1][1] and m[1][2]
extern u16 gEnvMapUVTx; // t[0]'s low half
extern u16 gEnvMapUVTy; // t[1]'s low half

// The map's m_uv from its light and m_model, for the texture's size
void EnvMapSetMatrix(EnvMap *o);

#ifdef __cplusplus
}
#endif

#endif
