#ifndef LANGIMG_PARTICLE_H
#define LANGIMG_PARTICLE_H

#include "common.h"
#include "langimg/cobjet.h"

// The particles (chunk_06 moves them, chunk_07 draws them)
extern "C" {

// What a particle is
struct ParticleDef {
    short m_00;
    short m_02;
    s8 m_04;      // the sprite's blend mode (its tpage's bits 5-6)
    s8 m_05;      // drawn twice, the second with the next blend mode
    short m_rate; // 0x06: how many a step, 4.12 of the strength
    short m_step; // 0x08: the distance between two
    short m_0A;
    int m_gravity; // 0x0C
    int m_drag;
    short m_speed;    // 0x14
    short m_spread;   // 0x16: of the direction
    short m_18, m_1A; // a range
    short m_a[3];     // 0x1C: a ramp's three values
    short m_b[3];     // 0x22: another's
    short m_mid;      // 0x28: where the ramps turn, 4.12 of the life
    short m_life[2];  // 0x2A: a range
    short m_2E;
    short m_posSpread; // 0x30
    short m_32;
    int m_34; // the colour (and code) depth-cued from
    int m_38; // the far colour, 8 bits each
    u8 m_3C[4];
};

// A particle (0x60 bytes)
struct Particle {
    ParticleDef *m_def;
    Vector3 m_pos;  // 0x04
    Vector3 m_prev; // 0x10
    Vector3 m_vel;  // 0x1C
    short m_28;
    short m_life; // 0x2A
    struct Ramp06 {
        int m_step[2]; // by part, 16.16 a life's 4.12
        int m_shift[2];
    } m_a, m_b;    // 0x2C, 0x3C
    short m_alpha; // 0x4C
    short m_4E;
    int m_fade; // 0x50
    u8 m_54[4];
    short m_58;
    int m_5C;
};
struct Particles {
    Particle m_lines[100]; // lines queued for the frame (their two positions)
    int m_nlines;
    Particle m_items[100];
    short m_4B04;
    short m_4B06;
    int m_4B08;
    short m_live; // 0x4B0C
    short m_4B0E; // how many were drawn
};
}

#endif
