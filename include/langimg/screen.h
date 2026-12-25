#ifndef LANGIMG_SCREEN_H
#define LANGIMG_SCREEN_H

#include "common.h"
#include "psyq.h"
#include "langimg/camera.h"
#include "langimg/frame.h"

// A screen (a view drawn to): its rectangle, its ordering tables, its camera
// and the camera's lens (the camera's m_lens points at it). gScreen is the
// one being drawn. Its methods are chunk_66's (0x80095xxx).
struct Screen {
    int x, y;                   // its position
    int w, h;                   // its size
    int m_10, m_14;             // its size
    int m_18, m_1C, m_20, m_24; // its inner edges
    int m_28, m_2C;             // its centre
    int m_30, m_34;             // its inner size
    int m_38;                   // up to date
    int m_3C;
    int m_40, m_44, m_48, m_4C; // the list's entry can be chosen if 0x44 and 0x48 are set
    Screen *m_50;               // the one it's placed after
    int m_54, m_58, m_5C, m_60, m_64, m_68, m_6C, m_70;
    int m_74, m_78, m_7C, m_80, m_84, m_88, m_8C, m_90;
    int m_94;
    OtBuffer *m_ot;    // 0x98
    Camera *m_camera;  // 0x9C
    CameraLens m_lens; // 0xA0 (its m_3C, the focal length, is the GTE's projection distance)
    int m_F0;          // the focal length, << 12
    int m_F4;
    short m_F8, m_FA, m_FC, m_FE;
    int m_100, m_104, m_108, m_10C;
};

extern "C" {
void ScreenInit(Screen *o);   // chunk_66: the constructor (its lens set up before, LensSetup)
void ScreenFreeOt(Screen *o); // chunk_66: its ordering tables deleted
void ScreenDelete(Screen *o); // chunk_60: the destructor (ScreenFreeOt)
}

#endif
