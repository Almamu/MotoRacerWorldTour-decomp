#ifndef LANGIMG_SCENE_H
#define LANGIMG_SCENE_H

#include "common.h"
#include "langimg/cobjet.h"

// The scene a module shows (CModuleGameMenu's m_A0, CModuleMenu's and
// CModuleMr3's m_A4: module.h), made from a file by chunks 19-23: its items,
// the one shown, and its script's handlers. These are the fields the modules
// (chunks 23-27) use; chunks 19-22 still declare their own views of it
// (chunk_21's Scene21 is the fullest), whose sub-objects aren't merged yet.

extern "C" {
// An item of the scene (0x74 bytes): a view it shows, with its objects
struct SceneItem {
    char *m_name;
    u8 m_04[0x2A];
    u8 m_2E;
    u8 m_2F[9];
    CobjetList *m_38; // its objects
    u8 m_3C[0x10];
    void *m_4C;
    u8 m_50[0x24];
};

// A script's handler by name (0x2C bytes): the function and its context
struct SceneHandler {
    char m_00[0x20];
    void *m_20;
    void *m_24;
    u8 m_28[4];
};
struct SceneHandlers {
    u8 m_00[8];
    SceneHandler *m_08;
    u8 m_0C[0xC];
    int m_18; // how many
};

struct Scene {
    u8 m_00[4];
    int m_04;
    int m_08; // its view's index
    u8 m_0C[0x68];
    SceneHandlers m_74; // its script's handlers
    int m_90;           // the images (the stage sets them from the race's settings)
    int m_94[9];
    int m_B8, m_BC;
    int *m_C0;
    u8 m_C4[4];
    int m_C8, m_CC, m_D0; // x's
    int m_D4;             // y
    u8 m_D8[4];
    int m_DC;
    u8 m_E0[0x4C];
    int m_12C;
    u8 m_130[2];
    short m_132;
    u8 m_134[0x14];
    int *m_148;
    int m_14C;
    int m_150;
    u8 m_154[8];
    int *m_15C;
    int *m_160;
    u8 m_164[0x90C];
    int m_count; // 0xA70: how many items
    u8 m_A74[8];
    SceneItem *m_items; // 0xA7C
    SceneItem *m_A80;   // the one shown
    SceneItem *m_A84;
    u8 m_A88[8];
    int m_A90; // its state
    int m_A94; // flags
    void *m_A98;
    u8 *m_A9C;
};
}

#endif
