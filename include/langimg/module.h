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
    int m_70; // D_800C873C's
    int m_74; // D_800C4938's
    int m_78; // gModels'
    int m_7C; // D_800CBE90's
    int m_80; // D_800CBE94's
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
void func_8003FE5C(CModule *o, int on);
void func_8003FE78(CModule *o, int on);
void func_8003FEC4(CModule *o, int on);

CModuleKeep *CModuleKeepInit(CModuleKeep *o);
void CModuleKeepDelete(CModuleKeep *o, int flags);
}

#endif
