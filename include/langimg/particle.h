#ifndef LANGIMG_PARTICLE_H
#define LANGIMG_PARTICLE_H

#include "common.h"
#include "langimg/cobjet.h"
#include <stdlib.h>

// The particles (chunk_07 emits, moves and draws them): the
// set of them, gParticles, of the kinds in gParticleDefs, spread by the table
// of random fractions. Particles is a placeholder name.
extern "C" {

// What a particle is
struct ParticleDef {
  short m_00;     // no use as a field (only its place in the struct)
  short m_sprite; // 0x02: its sprite (gVrmTable's index)
  s8 m_blend;     // the sprite's blend mode (its tpage's bits 5-6)
  s8 m_double;    // drawn twice, the second with the next blend mode
  short m_rate;   // 0x06: how many a step, 4.12 of the strength
  short m_step;   // 0x08: the distance between two
  short m_0A;     // no use as a field (only its place in the struct)
  int m_gravity;  // 0x0C
  int m_drag;
  short m_speed;  // 0x14
  short m_spread; // 0x16: of the direction
  short m_scaleMin,
      m_scaleMax;    // 0x18: its size, a range (the depth cue's scale)
  short m_a[3];      // 0x1C: a ramp's three values
  short m_b[3];      // 0x22: another's
  short m_mid;       // 0x28: where the ramps turn, 4.12 of the life
  short m_life[2];   // 0x2A: a range
  short m_2E;        // no use as a field (only its place in the struct)
  short m_posSpread; // 0x30
  short m_32;        // no use as a field (only its place in the struct)
  int m_colour;      // 0x34: the colour (and code) depth-cued from
  int m_farColour;   // the far colour, 8 bits each
  u8 m_3C[4];
};

// A particle (0x60 bytes)
struct Particle {
  ParticleDef *m_def;
  Vector3 m_pos;  // 0x04
  Vector3 m_prev; // 0x10
  Vector3 m_vel;  // 0x1C
  short m_sprite; // 0x28: its def's
  short m_life;   // 0x2A
  struct Ramp {
    int m_step[2]; // by part, 16.16 a life's 4.12
    int m_shift[2];
  } m_a, m_b;    // 0x2C, 0x3C
  short m_alpha; // 0x4C
  short m_4E;    // no use as a field (only its place in the struct)
  int m_fade;    // 0x50
  u8 m_54[4];
  short m_scale; // 0x58: from its def's range
  int m_colour;  // 0x5C: its def's

  // Empty: gParticles' static initializer (raceplaces.cpp) loops over its two
  // arrays with nothing in the loops
  Particle() {}
};
struct Particles {
  enum {
    LINE_COUNT = 100, // m_lines' size
    ITEM_COUNT = 100  // m_items'
  };

  Particle m_lines[LINE_COUNT]; // lines queued for the frame (their two
                                // positions)
  int m_nlines;
  Particle m_items[ITEM_COUNT];
  short m_next;  // 0x4B04: the slot the next one goes in
  short m_4B06;  // no use as a field (only its place in the struct)
  int m_streaks; // 0x4B08: drawn as streaks (Particles::DrawStreaks) too
  short m_live;  // 0x4B0C
  short m_drawn; // 0x4B0E: how many were drawn

  void Reset(); // none live, no lines queued
  // Particles of a kind along a segment: a step apart, as many a step as the
  // strength gives, spread around it and moving at a velocity
  void Emit(int kind, Vector3 *to, Vector3 *from, Vector3 *vel, int strength);
  void Step(); // moved, slowed, aged and faded
  // Drawn through the camera: as sprites, as streaks from their last position
  // (LINE_F2), and the lines queued for the frame (emptied)
  void Draw();
  void DrawStreaks();
  void DrawLines();
};

extern Particles gParticles;
extern ParticleDef gParticleDefs[]; // the particles' kinds
extern u16 gRandomFractionNext;     // the next random fraction taken
}

// 256 random 4.12 fractions, made by its constructor (gRandomFractions, built
// by particle.cpp's static initializer)
struct RandomFractions {
  short m_values[256];

  RandomFractions() {
    for (u32 i = 0; i < 256; i++) {
      m_values[i] = (rand() << 12) / 32767;
    }
  }
};

extern RandomFractions gRandomFractions;

#endif
