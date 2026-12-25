#ifndef LANGIMG_RACE_H
#define LANGIMG_RACE_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/timer.h"

extern "C" {

// A race entry (0x568 bytes; Race::m_entries)
struct RaceEntry;
struct TrackSection;

// An entry's place on the track
struct RacePos {
    RaceEntry *m_next; // around the ring of racing entries, by distance
    RaceEntry *m_prev;
    RaceEntry *m_last; // m_prev last frame
    int m_0C;
    RaceEntry *m_chain; // 0x10: the next along another chain
    Vector3 m_n1;       // 0x14: the plane of the point behind (its heading)
    int m_d1;           // 0x20: and its distance
    int m_s1;           // 0x24: how far past it
    int m_frac;         // 0x28: between the two points (4.12)
    Vector3 m_n2;       // 0x2C: the plane of the point ahead
    int m_d2;           // 0x38
    int m_s2;           // 0x3C: how far before it
    int m_sec1, m_pt1;  // 0x40: the point behind's section and index
    int m_sec2, m_pt2;  // 0x48: the point ahead's
    int m_50;           // the last frame's m_dist
    int m_dist;         // 0x54: along the track
    u8 m_58[8];
    int m_60; // 0x60: its place (how far it is)
    int m_64; // its place among its kind
    int m_68; // its place found on the track
};

struct RaceEntryX {
    u8 m_00[0x64];
    Vector3 m_64; // its position
    u8 m_70[0x104];
    Vector3 m_174;
    Vector3 m_180;
    Vector3 m_18C;
    int m_198;
    u8 m_19C[0x18];
    RacePos m_pos; // 0x1B4
    u8 m_220[0x254];
    int m_474; // its kind's index
};
struct RaceEntry {
    union {
        int m_flags; // & 0x7E: its kind
        struct {
            unsigned m_b0 : 1;
            int m_kind5 : 5;
            unsigned m_on : 1; // bit 6: to step
        } m_bits;
    };
    u8 m_04[0xC];
    int m_10; // its lap's progress
    u8 m_14[0x1C];
    RaceEntryX *m_30;
    u8 m_34[0xC];
    s8 m_40; // its lap
    u8 m_41[0x4EF];
    int m_530; // when its neighbour last changed
    int m_534;
    u8 m_538[0x30];
};
// The race's settings (what its m_10 points at)
struct RaceSettings {
    u8 m_00[0x4E8];
    int m_4E8;
    int m_4EC[4]; // per stage
    int m_4FC[4];
    int m_50C[4];
    int m_51C[4];
    u8 m_52C[4];
    int m_530;
};
struct Race {
    int m_00; // flags
    int m_04; // the laps
    u8 m_08[8];
    RaceSettings *m_10;
    u8 m_14[2];
    short m_16; // the entries racing
    u8 m_18[0x14];
    int m_2C[5]; // the entries by place
    int m_40[5]; // the places by entry
    u8 m_54[0x294];
    RaceEntry m_entries[5];
    u8 m_1DF0[0x4C];
    void *m_1E3C;
};
// The race's module (mr3.h)
struct CModuleMr3;
// The race's entries of kind 0x44 sorted by their m_474, 5 per kind
struct RaceSort {
    int m_00;
    u8 m_04[0x20];
    int m_24;           // the track's sections
    TrackSection *m_28; // and the sections
    int m_2C;           // a lap's length
    u8 m_30[4];
    int m_34;
    u8 m_38[0x3C];
    RaceEntry *m_74; // the ring's first
    int m_78;        // the highest kind index along the chain
    int m_7C;
    int m_80;
    int m_84;
    int m_88;
    int m_kinds;            // 0x8C
    int m_count[7];         // 0x90
    RaceEntryX *m_by[7][5]; // 0xAC
    u8 m_138[0x48];
    int m_180;
    int m_184; // how near a rival counts
};

// A point of a track section's line (0x14 bytes)
struct TrackPoint {
    Vector3 m_pos;
    int m_0C;
    u16 m_angle; // 0x10: its heading (low 12 bits)
    u8 m_12[2];
};

// A point of a lane (0x20 bytes)
struct TrackLane {
    u8 m_00[7];
    s8 m_width; // 0x07
    u8 m_08[0x18];
};

// A section of track (0x14 bytes)
struct TrackSection {
    int m_count;         // its points
    TrackPoint *m_pts;   // 0x04
    TrackLane **m_lanes; // 0x08: per lane
    int m_0C;
    int m_next; // 0x10: the point the next section starts at
};

struct Track {
    u8 m_00[0x28];
    TrackSection *m_sections; // 0x28
    int m_len;                // a lap's length
};

// What a racer's m_180 points at
struct RacerSlot {
    int m_00;
    int m_04;
    u8 m_08[8];
    int m_10;
    u8 m_14[0x20];
    int m_34;
    int m_38;
    u8 m_3C[8];
    int m_44;
};

// A plane: its normal (4.12... << 2) and distance
struct RacePlane {
    Vector3 *m_n;
    long m_d : 31;
    unsigned m_flag : 1;
};

// A racer
struct Racer {
    int *m_00;
    int *m_04;
    int m_08;
    int m_0C;
    u8 m_10[0xC];
    int m_1C;
    int m_20;
    int m_24;
    int m_28; // 0x28: counts func_8001EAF4 adds to
    int m_2C;
    int m_30;
    Vector3 m_34; // 0x34: its frame's three axes and three points
    Vector3 m_40;
    Vector3 m_4C;
    Vector3 m_58;
    Vector3 m_64;
    Vector3 m_70;
    Vector3 m_7C;
    Vector3 m_88;
    Vector3 m_94[3];        // 0x94: the planes' normals
    struct RacePlane *m_B8; // 0xB8: 3 planes
    u8 m_BC[4];
    Vector3 m_C0;
    Vector3 m_pts[9]; // 0xCC: an outline on the ground (x, z)
    int m_138;
    int m_13C;
    int m_140;
    int m_144;
    int m_148;
    int m_14C;
    int m_150;
    int m_154;
    int m_158;
    int m_15C;
    u8 m_160[4];
    int m_164;
    int m_168;
    int m_16C;
    int m_170;
    int m_174;
    int m_178;
    int m_17C;
    RacerSlot *m_180;
};

// A camera's state, initialised with 0xCDCDCDCD
struct RaceCam {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    int m_10;
    Vector3 m_14;
    Vector3 m_20;
    Vector3 m_2C;
    Vector3 m_38;
    Vector3 m_44;
    int m_50;
    int m_54;
    int m_58;
    int m_5C;
    int m_60;
    int m_64;
    int m_68;
};
void func_8001B6B4(RaceSort *t, CModuleMr3 *w);
void func_8001B778(RaceSort *t, CModuleMr3 *w);
void func_8001CBA0(RaceSort *t, RaceEntry *e);
void func_8001B84C(RaceSort *t, CModuleMr3 *w);
void func_8001B974(RaceSort *t, int i, CModuleMr3 *w, int a);
RaceEntry *func_8001CC14(RaceSort *t, CModuleMr3 *w);
void func_8001CF34(RaceSort *t);
extern int D_800CB42C;
int func_8001D018(Track *t, RacePos *a, RacePos *b);
void func_8001D07C(RaceCam *c);
Racer *func_8001D108(Racer *r);
void func_8001D180(Racer *r, int flags);
void func_8001D1C4(Racer *r, RacerSlot *s);
void func_8001D23C(Racer *r, int a, int b, int c, int d);
void func_8001D99C(Racer *r);
}

static inline RaceEntry *RaceGetEntry(Race *r, int i) {
    return i < 0 ? 0 : &r->m_entries[i];
}

#endif
