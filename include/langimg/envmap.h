#ifndef LANGIMG_ENVMAP_H
#define LANGIMG_ENVMAP_H

// chunk_54c's environment map: a texture laid over a model ("Env" faces, the
// lit drawing of anim.h's AnimDrawKind1Lit), its UVs from the model's normals
// as seen from a light. The scenes set its texture and light (chunk_18: the
// page's light, the "LightMotion" object's position), the race the bikes' and
// the cockpit's; an object's model can bring its own texture (chunk_02a's
// CobjetModel). Plain names: no class is known.

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"
#include "langimg/vrm.h"

#ifdef __cplusplus
extern "C" {
#endif

// The map's state (0x38 bytes)
struct EnvMap {
    int m_index; // 0x00: its texture's gVrmTable index, -1 when not from it (nothing reads it)
    VrmTexture *m_texture; // 0x04: the texture
    Vector3 m_light;       // 0x08: the light's position
    MATRIX *m_model;       // 0x14: the model's matrix (its translation where it is)
    // 0x18: EnvMapSetMatrix's: rows 0 and 1 turn a normal into the texture's u and v (the
    // GTE's light matrix), t the texture's centre
    MATRIX m_uv;
};

// The one the models are drawn with, chunk_54c's .sbss at 0x800CBCA0, read and written
// field by field by names of their own (m_index, an int, is reached through $gp where the
// whole wouldn't be); the whole is (EnvMap *)&gEnvMapIndex. chunk_62 reads m_uv by
// placeholders (D_800CBCB8 ...).
extern int gEnvMapIndex;           // m_index
extern VrmTexture *gEnvMapTexture; // m_texture
extern Vector3 gEnvMapLight;       // m_light
// gEnvMapLight declared small (an int), so its address is one la (chunks 18, 54c)
extern int gEnvMapLightSmall asm("gEnvMapLight");
extern MATRIX *gEnvMapModel; // m_model

// The map's m_uv from its light and m_model, for the texture's size
void EnvMapSetMatrix(EnvMap *o);

#ifdef __cplusplus
}
#endif

#endif
