#ifndef LANGIMG_CHUNK27_H
#define LANGIMG_CHUNK27_H

// chunk_27's types and declarations, shared with chunk_27b (cut off for its
// unsplit addresses).

#include "langimg/display.h"
#include "langimg/mr3.h"
#include "langimg/screen.h"

extern "C" {
// A GCC 2 vtable entry
struct VtEntry27 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

// The scene (module.h) the modules show, what their m_A4 points at, and two
// of its members
struct Stage27b {
    u8 m_00[0xFC];
    int m_FC;
    int m_100;
};
struct Stage27c {
    u8 m_00[0x1C];
    int m_1C;
};
struct Scene {
    u8 m_00[4];
    int m_04;
    int m_08;
    u8 m_0C[0x120];
    int m_12C;
    u8 m_130[2];
    short m_132;
    u8 m_134[0x28];
    int *m_15C;
    int *m_160;
    u8 m_164[0x92C];
    int m_A90; // the stage's state
    u8 m_A94[4];
    Stage27b *m_A98;
    Stage27c *m_A9C;
};

// What the object's m_C70 points at
struct Cam27 {
    u8 m_00[4];
    int m_04;
    int m_08;
    u8 m_0C[4];
    int m_10;
    u8 m_14[0x4C];
    struct {
        u8 m_00[4];
        short m_04;
    } *m_60;
};

// A tile's racer slot (at its 0xA0)
struct Slot27 {
    u8 m_00[0x44];
    int m_44;
};

// An object on Cobjet: its vtable at 0x50
struct Obj27b {
    u8 m_00[0x50];
    void *m_50;
};

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
// The display's (its vtable is m_vt)
#define VCALLD1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta, a))
#define VCALLD(o, i) (((int (*)(void *))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

extern u8 D_800C5CC8[]; // vtables
extern int D_800D5F6C;
extern int D_800D5F40;
extern int D_800D5FC8;
extern int D_800D4898;
void CobjetDtor27(void *o, int f) asm("_._6Cobjet");
void __builtin_vec_delete(void *p);
int func_80044DB8(CModuleKeep *o);
void func_80044F34(CModuleKeep *o);
void func_8003B850(void *a, int s);
void func_8003B734(void *a, int b, int c);
// module.h's gModuleRunner declared small (an int), as chunk_26 does
extern int gModuleRunnerS __asm__("gModuleRunner");
void func_800816B4(void *p, int f);
void func_8006BE10(void *p, int f);
void func_800A0248(void *p);
void func_80050850(Race *r, int a);
void func_800A12C4(int *a);
int func_800A0D48(int *a);
int func_8004B900(CModuleMr3 *o, int a);
int func_8004B844(CModuleMr3 *o, int a);
int func_80044F9C(CModuleKeep *o, int a, int b, ...);
void func_80087900(struct Set27 *s, int a, int b);
int func_800B5A1C(void);
int printf(const char *fmt, ...);
int func_8003D60C(void *a); // the display's hook, given the stage (chunk_22's)
extern char D_800C5BDC[];
int func_80048824(CModuleMenu *o);
void func_800481E0(CModuleMenu *o);
struct Buf27; // chunk_58's buffer
// What D_800C9CEC points at: a buffer at 0x120
struct Snd27 {
    void *m_00[18];
    void *m_48[18];
    void *m_90[18];
    void *m_D8[18];
    u8 m_120[0xC];
    int m_12C, m_130, m_134, m_138;
    int m_13C;
    int m_140;
};
extern Snd27 *D_800C9CEC;
extern void *D_800C5868;
extern int D_800C89E8;
extern int D_800D5FCC[2]; // and D_800D5FD0
extern int D_800C4938, D_800CBE90, D_800CBE94;
extern char D_800C5BB8[], D_800C5BC8[];
void func_800A67E8(int a);
void func_8006C82C(void);
void func_80086EC0(void *b);
void func_80086E7C(void *b, int f);
void __builtin_delete(void *p);
void func_800AFC0C(int a, CModule *o);
void func_8008107C(int a, int b);
void func_8004BA04(int a);
void func_8009D3B8(void);
int func_800963BC(void);
int func_80048EC4(CModuleMr3 *o);
extern Racer D_800CA7D8;
int func_800480EC(CModuleMenu *o);
int func_8004818C(CModuleMenu *o);
int func_8004845C(CModuleMenu *o);
void func_800487D0(CModuleMenu *o);
void func_80048980(CModuleMenu *o);
void func_800489E4(Obj27b *o, int f);
void func_80048A04(Obj27b *o, int f);
void func_80048CF4(int a, int b, int *p, int v);
void func_80048CFC(CModuleMr3 *o);
int func_800490C8(CModuleMr3 *o);
extern int D_800D5F64, D_800D5F68, D_800D49EC, D_800D49E8;
extern int D_800D496C, D_800D4970, D_800D5F50, D_800D5F54;
extern int D_800C57EC[], D_800C57F8[];
extern int D_800CB2C0;
void func_80044DFC(CModuleKeep *o);
void func_8003BF0C(Scene *s);
void func_8003E3AC(Scene *s);
int func_8004AC78(int a);
void func_8004AEDC(void);
int func_8004B480(void);
int func_80048494(CModuleMenu *o);
void *func_8006AFEC(void *p);
void func_8006B098(void *o, int n);
void func_8006B128(void *o, int a);
void func_8001D760(Racer *e, int a, int b, int c, int d, int e2, int f, int g, int h, int i, int j);
void BackdropSetView(void *v, int i, Screen *t, int a);
void func_8008264C(void);
void func_80069A88(void *p);
void func_80069B24(void);
extern s8 D_800C9D74;
extern int D_800D49A0, D_800D49A4;
int func_8004911C(CModuleMr3 *o, int f);
}

#endif
