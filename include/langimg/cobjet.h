#ifndef COBJET_H
#define COBJET_H

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"
#include "langimg/camera.h"
#include "langimg/vecmath.h"

// The vtables live in the disassembled data for now (docs/decomp.md, "Data
// sections"); this keeps GCC from emitting them here.
#pragma interface

// Only Cobjet's name is known (from the game's class table); CName, CNamed
// and CobjetLink are placeholders.

// A heap copy of a string.
class CName {
public:
    char *m_str;

    CName();
    ~CName();
    void Set(const char *str);
    char *Get();
    // The first n characters, case folded; x is passed along unused (the
    // name finder, func_80017E64, passes 1)
    int Equals(const char *str, int n, int x);
};

class CNamed : public CName {
public:
    int m_04;

    CNamed();
};

// Node of the list at Cobjet + 0x4C.
class CobjetLink {
public:
    CobjetLink *m_next;
    int m_index;

    ~CobjetLink();
};

// Every object of a scene (docs/formats/sdf.md, 0x54 bytes).
class Cobjet;

// What Cobjet::m_40 points to: its first child and its next sibling?
struct CobjetTree {
    Cobjet *m_first;
    Cobjet *m_next;
};

class Cobjet : public CNamed {
public:
    Vector3 m_pos;  // 0x08
    MATRIX m_mat;   // 0x14
    MATRIX *m_matp; // 0x34: m_mat, or another object's
    short *m_38;
    s8 m_3C;
    s8 m_3D;
    s8 m_3E;
    s8 m_3F;
    CobjetTree *m_40;
    s8 m_44;
    u8 m_45;
    s8 m_46; // drawn this frame
    u8 m_47;
    int m_color; // 0x48
    CobjetLink *m_links;
    // vtable pointer at 0x50

    Cobjet();
    virtual ~Cobjet();
    void Init();
};

// An object with a model to draw: Cobjet's subclasses' first fields
class CobjetModel : public Cobjet {
public:
    int m_54;    // the texture page, or 0 for the prim's own?
    int *m_prim; // 0x58: flags (& 7: its kind), then the page
    u8 m_5C[0xC];
    Vector3 m_68; // an offset for the child's child's position
};

// What a text object draws (CobjetVFonts::m_text, Cobjet2dVFonts::m_text): a
// model, a sprite or letters, and the letter typed in
struct CobjetTextBits {
    unsigned m_lo : 25;
    unsigned m_page : 4; // the colour page
    unsigned m_hi : 3;
};
struct CobjetText {
    union {
        int m_flags; // & 7: its kind (1 letters), 0x400000 typed into, 0x800000 being typed
        CobjetTextBits m_bits;
    };
    u8 m_04[4];
    union {
        short m_model; // a draw item's index
        int m_sprite;  // a sprite's texture
    };
    char *m_letters; // 0x0C
    u8 m_which;      // 0x10: the letter typed
    u8 m_11;
    u8 m_letter; // 0x12
    u8 m_13;
};

// A text in a menu scene (0x5C bytes, its flags' 0x40): its colour and what it draws
class CobjetVFonts : public Cobjet {
public:
    int m_colour;       // 0x54
    CobjetText *m_text; // 0x58
};

// A flat text (0x14 bytes, its flags' bit 0: a level's 2D menus): not a Cobjet past
// its name and flags. Its vtable pointer is at 0x08, before its own fields (so it
// comes from a base class of its own, not modelled here)
class Cobjet2dVFonts : public CNamed {
public:
    void *m_vtable;     // 0x08
    int m_colour;       // 0x0C
    CobjetText *m_text; // 0x10
};

struct ModelTable {
    int **m_items;
};

// A list of objects (a scene's?)
struct CobjetList {
    Cobjet **m_items;
    int m_04;
    int m_count;
    int m_0C;
    int m_drawn; // 0x10: how many were drawn this frame
};

// What an object's links (Cobjet::m_links) index: a class with virtual
// functions (its vtable pointer at 0x34)
class CobjetLinked {
public:
    int m_id; // its type, 3 to 5 for some
    int m_04;
    int m_08;
    int m_flags; // 0x0C: bits 0-3 a direction, 8-11 and 12-15 holds
    u8 m_10[0x1C];
    int m_2C;
    int m_30;
    // vtable pointer at 0x34

    virtual void v08();
    virtual void v10();
    virtual int v18();
    virtual void v20();
    virtual void v28();
    virtual void v30(int a, int b, int c, int d);
};

// One with a position (CobjetLinked's subclass)
class CobjetLinkedPos : public CobjetLinked {
public:
    u8 m_38[0xC];
    Vector3 m_44;
    u8 m_50[0x24];
    Vector3 m_74;
    u8 m_80[0x14];
    int m_94; // bits 12-15: a signed field
    int m_98; // bits 0-23
};

struct CobjetLinkedTable {
    CobjetLinked **m_items;
};

// A model part
struct CobjetPart {
    u8 m_00[8];
    int m_size; // 0x08, << 8
    short m_0C;
    short m_0E;
};

struct CobjetPartList {
    CobjetPart **m_items;
    int m_count;
};

extern "C" {
extern Cobjet *D_800CA750[10]; // objects whose angles are cached
extern SVECTOR D_800CA780[10]; // and their angles
extern int D_800C493C;         // the cache's last entry

int func_80016144(Cobjet *o, int a, int b, int n, ...);
void func_80016234(Cobjet *o, MATRIX *m, int own);
void func_80016798(Cobjet *o);
void func_800167B8(Cobjet *o, Vector3 *out);
void func_800167F8(Cobjet *o, SVECTOR *out);
void func_8001687C(void);
void func_800168A8(Cobjet *o, SVECTOR *v);
int func_80016914(Cobjet *o, SVECTOR *out);
void func_80016998(Cobjet *o, Vector3 *v);
// What a rule (chunk_20) rotates an object by, in 4096ths of a turn, about x, y or
// z: empty
void func_800169A0(Cobjet *o, int angle);
void func_800169A8(Cobjet *o, int angle);
void func_800169B0(Cobjet *o, int angle);
void func_800169B8(Cobjet *o, int v, int force);
int func_80016A38(Cobjet *o);
int func_800178DC(Cobjet *o, int n);
void func_800177E8(CobjetList *l, int start, int n);
int *func_80017948(Cobjet *o);
void func_8001798C(Cobjet *o, int v);
void func_80017A0C(Cobjet *o);
void func_80017A30(Cobjet *o, int id);
void SceneSoundStart(Cobjet *o);
void SceneSoundStop(Cobjet *o);
extern int D_800C8904;
extern Cobjet *D_800C8740;
int func_80017CF0(CobjetList *l, int i, Cobjet *o);
void func_80017D74(CobjetList *l, int i);
Cobjet *func_80017E10(CobjetList *l, const char *name, int len);
int func_80017E64(CobjetList *l, const char *name, int len);
int func_80017FB4(CobjetList *l);
Cobjet *func_80018008(CobjetList *l, Cobjet *child, int *first);
int func_80018048(CobjetList *l, Cobjet *child, int *first);
Cobjet *func_800180F4(Cobjet *o);
Cobjet *func_80018130(Cobjet *o);
void func_8001885C(Cobjet *o, int flags);
void func_8001887C(Cobjet *o, int flags);
int func_800188CC(int *item);
void *__builtin_new(size_t n);
void __builtin_delete(void *p);
void func_80017A9C(Cobjet *o, int id);
int func_80017B88(Cobjet *o, CobjetLinkedPos *e);
void func_800747A8(CobjetLinked *e, int dir, int *p, int c);
extern CobjetLinkedTable *D_800C873C;
void func_80017574(CobjetList *l, CobjetPartList *parts, int a, int b, int kind);
void func_80017730(CobjetList *l);
void *memset(void *p, int c, size_t n);
void func_80016268(Cobjet *o, SVECTOR *rot, Vector3 *pos);
void func_80016434(Cobjet *o, SVECTOR *rot, Vector3 *pos);
void func_80016600(Cobjet *o, SVECTOR *rot, Vector3 *pos);
void func_80016A8C(CobjetModel *o, MATRIX *m);
void func_80016C3C(CobjetModel *o, MATRIX *m);
extern int D_800C8900;
extern ModelTable *gModels;
extern int D_800CBCA0;
extern int D_800CBCA4;
void func_8007C354(int *model, MATRIX *m);
int func_80016E34(CobjetModel *o, MATRIX *parent, int hidden);
extern int D_800C4944;      // the matrix stack's depth
extern MATRIX D_800CA350[]; // the matrix stack
extern int D_800C88FC;
void func_80079DC0(int *model, MATRIX *m);
void func_8007A198(int *model, MATRIX *m);
void func_80018AEC(int *prim, int page, int x, int y);
void func_80019114(int *prim, int page, int x, int y);
void func_8001889C(MATRIX *m, SVECTOR *rot); // a rotation matrix
}

#endif
