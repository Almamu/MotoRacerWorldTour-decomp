#ifndef LANGIMG_MODULE_H
#define LANGIMG_MODULE_H

#include "common.h"

// The modules (chunks 23-27): CModule, their base (chunk_23), and the game's
// modules on it (CModuleGameMenu, CModuleMenu, CModuleMr3). The names are
// the game's: each constructor names its object after its class (CModule's
// default name is "CModule"), and the class table lists them.
//
// They're written as plain functions on structs, so the vtable is a member
// (m_vtable, at 0x68 after CModule's fields, where GCC 2 puts it), and the
// constructors, destructors and vtables get their mangled names through
// asm() (docs/decomp.md, "Headers").
//
// A module is on display m_display (gDisplayTable's index, display.h), or
// none (-1). Each frame (chunk_26) a module that's m_active gets its
// virtual call 5, and one that's m_visible on the display its call 4 (it
// draws); the display then shows the frame.
//
// chunk_26 makes them by kind, all three on CModuleKeep: 0x10 CModuleMr3
// (0xD0C bytes, the race's: mr3.h), 0x11 CModuleMenu (0xD4) and 0x12
// CModuleGameMenu (0x174). Their vtables have 24 entries (CModuleGameMenu's
// and CModuleMr3's add more): 1 the destructor; 2 the setup, given the
// message's argument (a module that returns 0 is deleted); 4 and 5, drawn
// and each frame; 6 before it's deleted; 18 and 19 when it's started on a
// display and stopped (func_8003FD5C, func_8003FDD4); 22 and 23 SetActive
// and SetVisible; 24 func_8003FE78.

extern "C" {
// An entry of a module's vtable (GCC 2's: the adjustment of this, then the
// function)
struct ModuleVtEntry {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

// The flags at 0x00, as signed 1-bit fields (chunk_26 tests them with sll,
// bgez)
struct CModuleFlags {
    int m_active : 1;  // bit 0: called each frame (virtual call 5)
    int m_visible : 1; // bit 1: drawn (virtual call 4)
    int m_b2 : 1;      // m_64 read from m_60 (func_800AFD38) while set
    int m_b3 : 1;      // given to the highest-numbered (m_id) with bit 4
    int m_b4 : 1;
    int m_b5 : 1;
    int m_b6 : 1;
    int m_b7 : 1; // set when made and started, cleared after its call 5
};

// The base (0x6C bytes)
struct CModule {
    union {
        int m_00;
        u8 m_00b; // its low byte (bit 7 is m_b7)
        CModuleFlags m_f;
    };
    int m_04;
    int m_start;       // 0x08: when it started
    int m_life;        // 0x0C: how long it lasts, or -1
    int m_kind;        // 0x10
    int m_sub;         // 0x14: its sub-kind
    int m_display;     // 0x18: the display it's on, or -1
    char m_name[0x40]; // 0x1C
    int m_id;          // 0x5C: numbered by func_8003FE78 (from D_800CAE60)
    void *m_60;
    int m_64;
    ModuleVtEntry *m_vtable; // 0x68
};

// chunk_25's class on CModule (its vtable gCModuleKeepVtable; no name is
// known): it keeps its own copies of five globals (the models' among them)
// and puts them back when it runs
struct CModuleKeep : CModule {
    u8 m_6C[4];
    struct CobjetLinkedTable *m_70; // D_800C873C's (cobjet.h)
    int m_74;                       // D_800C4938's
    struct ModelTable *m_78;        // gModels' (cobjet.h)
    int m_7C;                       // D_800CBE90's
    int m_80;                       // D_800CBE94's
};

// The scene a module shows (chunks 19-23's, made from a file: its items,
// views and scripts). It has no header yet: each chunk declares the fields
// it uses
struct Scene;
// The race's module (mr3.h)
struct CModuleMr3;

// What a key starts (CModuleGameMenu's m_B0, by m_130)
struct GameMenuKey {
    int m_00; // a name
    int m_04;
    int m_08;
    int m_0C; // a sound, or -1
    int m_10; // flags
};

// The game menu's module (CModuleGameMenu, 0x174 bytes, kind 0x12: chunks
// 23-25)
struct CModuleGameMenu : CModuleKeep {
    u8 m_84[0x18];
    void *m_9C; // func_80078244's (0x194 bytes)
    Scene *m_A0;
    int m_A4;
    u8 m_A8[4]; // a list (chunk_25's)
    int m_AC;
    GameMenuKey m_B0[4];
    u8 m_100[0x30];
    int m_130;
    CModuleGameMenu *m_134;
    CModuleMr3 *m_138; // the race's module
    int m_13C;
    s8 m_140;
    s8 m_141;
    u8 m_142[2];
    int *m_144;
    int m_148;
    int m_14C;
    int m_150;
    int m_154;
    int m_158;
    int m_15C;
    int m_160;
    int m_164;
    int m_168;
    int m_16C;
    int m_170;
};

// The menu's module (CModuleMenu, 0xD4 bytes, kind 0x11: chunks 26-27)
struct CModuleMenu : CModuleKeep {
    u8 m_84[0x18];
    u8 m_9C[4]; // a word its script sets
    void *m_A0; // func_80078244's (0x194 bytes): the screen's camera
    Scene *m_A4;
    void *m_A8; // its script's data (func_800A5530's)
    int m_AC;
    int m_B0;
    int m_B4;
    int m_B8;
    int m_BC[2];
    int m_C4[2];
    int m_CC[2];
};

extern ModuleVtEntry gCModuleVtable[] __asm__("_vt.7CModule");
extern ModuleVtEntry gCModuleKeepVtable[];
extern int D_800CAE60; // the next m_id

CModule *CModuleInit(CModule *o) __asm__("__7CModule");
void CModuleDelete(CModule *o, int flags) __asm__("_._7CModule");
void CModuleSetName(CModule *o, const char *name) __asm__("SetName__7CModulePCc");
int func_8003FD2C(CModule *o);
int func_8003FD4C(CModule *o, int a);
void func_8003FD54(CModule *o);
int func_8003FD5C(CModule *o, int s);
int func_8003FDD4(CModule *o);
int func_8003FE1C(CModule *o);
void CModuleSetActive(CModule *o, int on) __asm__("SetActive__7CModulei");
void func_8003FE78(CModule *o, int on);
void CModuleSetVisible(CModule *o, int on) __asm__("SetVisible__7CModulei");

CModuleKeep *CModuleKeepInit(CModuleKeep *o);
void CModuleKeepDelete(CModuleKeep *o, int flags);

// The modules' constructors, destructors and vtables, under their mangled
// names
extern ModuleVtEntry gCModuleGameMenuVtable[] __asm__("_vt.15CModuleGameMenu");
CModuleGameMenu *CModuleGameMenuInit(CModuleGameMenu *o) __asm__("__15CModuleGameMenu");
void CModuleGameMenuDelete(CModuleGameMenu *o, int flags) __asm__("_._15CModuleGameMenu");
extern ModuleVtEntry gCModuleMenuVtable[] __asm__("_vt.11CModuleMenu");
CModuleMenu *CModuleMenuInit(CModuleMenu *o) __asm__("__11CModuleMenu");
void CModuleMenuDelete(CModuleMenu *o, int flags) __asm__("_._11CModuleMenu");
extern ModuleVtEntry gCModuleMr3Vtable[] __asm__("_vt.10CModuleMr3");
CModuleMr3 *CModuleMr3Init(CModuleMr3 *o) __asm__("__10CModuleMr3");
void CModuleMr3Delete(CModuleMr3 *o, int flags) __asm__("_._10CModuleMr3");
}

#endif
