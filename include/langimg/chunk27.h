#ifndef LANGIMG_CHUNK27_H
#define LANGIMG_CHUNK27_H

// chunk_27's types and declarations, shared with chunk_27b (cut off for its
// unsplit addresses).

extern "C" {
// A GCC 2 vtable entry
struct VtEntry27 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

struct Stage27;

// chunk_59's grid of tiles (0x38 bytes)
struct Grid27 {
    u8 m_00[4];
    int m_04; // the first tile's id
    int m_08; // the ids' stride per player
    int m_0C; // how many tiles
    u8 m_10[0x18];
    int m_28; // the stage's index
    u8 m_2C[0xC];
};

// Another named object, found by its state
struct Peer27 {
    u8 m_00[8];
    int m_08;
    u8 m_0C[0x24];
    Grid27 m_30;         // 0x30, its m_28 at 0x58
    VtEntry27 *m_vtable; // 0x68
    u8 m_6C[0x30];
    void *m_9C;
    u8 m_A0[0xC0];
    int m_160;
    int m_164;
    u8 m_168[4];
    int m_16C;
    u8 m_170[4];
    void (*m_174)(void);
    Stage27 *m_178;
    int m_17C;
    int m_180;
};

// A tile (chunk_66's object): a racer's slot at 0xA0
struct Tile27 {
    u8 m_00[0x9C];
    void *m_9C;
    u8 m_A0[0x50];
    int m_F0;
    int m_F4;
};

// The race's settings (what its m_10 points at)
struct Hold27 {
    u8 m_00[0x4E8];
    int m_4E8;
    int m_4EC[4]; // per stage
    int m_4FC[4];
    int m_50C[4];
    int m_51C[4];
    u8 m_52C[4];
    int m_530;
};

// The race (what m_378 points at)
struct Race27 {
    int m_00; // flags
    u8 m_04[0xC];
    Hold27 *m_10;
    u8 m_14[0x1E28];
    void *m_1E3C;
};

// A racer (chunk_05's, 0x184 bytes)
struct Elem27 {
    u8 m_00[0x184];
};

// What m_A4 points at: a stage
struct Stage27b {
    u8 m_00[0xFC];
    int m_FC;
    int m_100;
};
struct Stage27c {
    u8 m_00[0x1C];
    int m_1C;
};
struct Stage27 {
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

// The object
// Two bytes set to -1, in a 12-byte entry
struct Pair27 {
    s8 m_00;
    s8 m_01;
    u8 m_02[10];
};

// A 0x4C-byte member (chunk_44's func_8006A7D8 makes it)
struct Part27 {
    u8 m_00[0x4C];
};

struct Obj27 {
    u8 m_00[0x10];
    int m_10;
    u8 m_14[4];
    int m_state; // 0x18
    u8 m_1C[0x44];
    int m_60;
    int m_64;
    VtEntry27 *m_vtable; // 0x68
    int m_6C;
    int m_70, m_74;
    struct Set27 *m_78; // chunk_59's voices
    int m_7C, m_80;
    u8 m_84[0x18];
    u8 m_9C[4];
    void *m_A0;
    Stage27 *m_A4;
    void *m_A8;
    int m_AC;
    int m_B0;
    int m_B4;
    int m_B8;
    int m_BC[2]; // the players' tiles
    int m_C4[2]; // and the others'
    int m_CC[2];
    int m_D4[2];
    int m_DC[2];
    u8 m_E4[0xC];
    u8 m_F0[0x200];
    void *m_2F0;
    int m_2F4;
    u8 m_2F8[4];
    int m_2FC;
    u8 m_300[4];
    int m_304;
    void *m_308;
    u8 m_30C[4];
    void *m_310[2];
    u8 m_318[0x30];
    int m_348;
    int m_34C;
    u8 m_350[4];
    int m_354;
    int m_358;
    int m_35C;
    Pair27 m_360[2];
    Race27 *m_378;
    int m_37C;
    u8 m_380[4];
    int m_384, m_388, m_38C, m_390, m_394, m_398;
    u8 m_39C[0x44];
    int m_3E0, m_3E4, m_3E8, m_3EC, m_3F0, m_3F4;
    int m_3F8[2];
    int m_400[2];
    int m_408[2];
    int m_410[2];
    int m_418[2];
    int m_420[2];
    int m_428[2];
    int m_430[2];
    u8 m_438[4];
    void *m_43C[2];
    void *m_444[3];
    int m_450;
    int m_454;
    int m_458, m_45C, m_460, m_464;
    u8 m_468[0xC];
    int m_474[2];
    int m_47C;
    int m_480;
    int m_484;
    u8 m_488[0xC];
    int m_494;
    u8 m_498[4];
    Elem27 m_49C[2];
    Elem27 m_7A4[3];
    u8 m_C30[0x2C]; // chunk_56's object
    int m_C5C;
    void *m_C60;
    u8 m_C64[4];
    int m_C68;
    u8 m_C6C[4];
    struct Cam27 *m_C70;
    Part27 m_C74[2];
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
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

extern int D_800CBC94[1];
extern int D_800CABC0;
extern u8 D_800C5CC8[]; // vtables
extern VtEntry27 D_800C5E50[];
extern int D_800D5F6C;
extern int D_800D5F40;
extern int D_800D5FC8;
extern int D_800D4898;
void CobjetDtor27(void *o, int f) asm("_._6Cobjet");
void __builtin_vec_delete(void *p);
Peer27 *func_80078FC4(int *list, int s);
int func_8003FE1C(Obj27 *o);
void func_8003FCF8(Obj27 *o, int f);
int func_80044DB8(Obj27 *o);
void func_80044F34(Obj27 *o);
void func_8003B850(void *a, int s);
void func_8003B734(void *a, int b, int c);
int func_80045168(void *a, int b, int c, int d, ...);
void DisplayApplySettings(Peer27 *p);
void func_8001D180(Elem27 *e, int f);
void func_800816B4(void *p, int f);
void func_8006BE10(void *p, int f);
void func_800A0248(void *p);
void func_80050850(Race27 *r, int a);
void func_800A12C4(int *a);
int func_800A0D48(int *a);
int func_8004B900(Obj27 *o, int a);
int func_8004B844(Obj27 *o, int a);
int func_80044F9C(Obj27 *o, int a, int b, ...);
void func_80087900(struct Set27 *s, int a, int b);
int func_800B5A1C(void);
int func_800A5DA4(const char *fmt, ...);
void func_8003D60C(void);
extern char D_800C5BDC[];
int func_80048824(Obj27 *o);
void func_800481E0(Obj27 *o);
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
extern void *D_800D6098;
extern int D_800C89E8;
extern Peer27 *gDisplay;
extern int D_800D5FCC[2]; // and D_800D5FD0
extern int D_800C873C, D_800C4938, gModels, D_800CBE90, D_800CBE94;
extern char D_800C5BB8[], D_800C5BC8[];
void func_800A67E8(int a);
void func_8006C82C(void);
void func_80086EC0(void *b);
void func_80086E7C(void *b, int f);
void __builtin_delete(void *p);
void free(void *p);
void func_800AFC0C(int a, Obj27 *o);
void func_8008107C(int a, int b);
void func_8004BA04(int a);
void func_8009D3B8(void);
int func_800963BC(void);
void func_800A6650(char *name);
int func_80048EC4(Obj27 *o);
void func_8001D1C4(Elem27 *e, void *slot);
Tile27 *func_800891E8(void *g, int i);
extern Elem27 D_800CA7D8;
int func_800480EC(Obj27 *o);
int func_8004818C(Obj27 *o);
int func_8004845C(Obj27 *o);
void func_800487D0(Obj27 *o);
void func_80048980(Obj27 *o);
void func_800489E4(Obj27b *o, int f);
void func_80048A04(Obj27b *o, int f);
void func_80048CF4(int a, int b, int *p, int v);
void func_80048CFC(Obj27 *o);
void func_80048DD0(Obj27 *o, int f);
int func_800490C8(Obj27 *o);
struct Hd27 {
    u8 m_00[0x14];
    int m_14;
};
extern int D_800D5F64, D_800D5F68, D_800D49EC, D_800D49E8;
extern int D_800D496C, D_800D4970, D_800D5F50, D_800D5F54;
extern int D_800C57EC[], D_800C57F8[];
extern int D_800CB2C0;
void func_80044DFC(Obj27 *o);
void func_8003BF0C(Stage27 *s);
void func_8003E3AC(Stage27 *s);
int func_8004AC78(int a);
void func_8004AEDC(void);
int func_8004B480(void);
Hd27 *func_80078FE8(int *list, int s);
int func_80048494(Obj27 *o);
void *__builtin_new(int n);
void *func_8006AFEC(void *p);
void func_8006B098(void *o, int n);
void func_8006B128(void *o, int a);
void func_8001D760(Elem27 *e, int a, int b, int c, int d, int e2, int f, int g, int h, int i,
                   int j);
void BackdropSetView(void *v, int i, Tile27 *t, int a);
void func_8008264C(void);
void DisplaySetVSyncHook(Peer27 *p, void (*f)(void), int a);
void func_80069A88(void *p);
void func_80069B24(void);
extern s8 D_800C9D74;
extern int D_800D49A0, D_800D49A4;
int func_8004911C(Obj27 *o, int f);
}

#endif
