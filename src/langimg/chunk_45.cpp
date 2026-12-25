#include "common.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"
#include "langimg/hud.h"

/* (docs/matching/issue-46-langimg-chunk45.md) */

extern "C" {
// An animation channel (0x1C bytes)
struct AnimChan {
    int m_00, m_04;
    int m_08, m_0C; // 0x3AE, 0x333 to start with
    int m_10;
    int m_14, m_18;
};

// A value eased towards a target
struct Ease45 {
    int m_00; // the value, within -0x1000..0x1000
    int m_04; // the target
    int m_08; // the rate
    int m_0C; // how far back from the value the ease starts (/4096)
    int m_10; // the target last seen
    int m_14; // the ease's start
    int m_18; // its end
};

// A list's node
struct Node45 {
    u8 *m_data; // 8 bytes of an entry's data
    u8 m_04[4];
    Node45 *m_next; // 0x08
    short m_0C;
    u8 m_0E[0x1A];
    u8 m_28;
    u8 m_29[0x17];
};

// Three values packed into a word
struct Packed45 {
    u32 m_a : 13;
    u32 m_b : 5;
    u32 m_c : 14;
};

// A table's settings (12 bytes), read from a bit stream
struct Settings45 {
    u16 m_00;
    u8 m_02;
    s8 m_03;
    s8 m_04, m_05, m_06; // three bytes compared as one: a colour?
    s8 m_07;             // the parity of a vector's bits
    s8 m_08, m_09, m_0A;
    u8 m_0B;
};

// The same 12 bytes as words
struct Words3 {
    int m_00, m_04, m_08;
};

// A table of packed entries with a cursor, and a sound object at 0x42C
struct Table45 {
    u32 m_00;
    u32 m_04;
    int m_08;
    Packed45 m_items[0x100]; // 0x0C
    u32 m_40C;               // the cursor
    u32 m_410;               // the count
    Settings45 m_cur;        // 0x414
    Settings45 m_prev;       // 0x420, what the next settings are read against
    u8 m_42C[0x28];
    int m_454;
};

// What a table's settings are read from
struct Info45 {
    short m_00;
    u8 m_02[2];
    u8 m_04, m_05, m_06, m_07;
    u8 m_08, m_09, m_0A, m_0B;
    u8 m_0C, m_0D;
};

// A list's context
struct Ctx45 {
    int m_00;
    int m_04; // flags
    u8 m_08[0x37];
    s8 m_3F; // its entry's index
};

struct Entry45;

// Something with a vector at 0x64
struct Src45 {
    u8 m_00[0x64];
    Vector3 m_64;
};

// A list's head (0xC bytes)
struct Head45 {
    Ctx45 *m_ctx;
    Entry45 *m_entry;
    Node45 *m_next;
};

// A bank (0x4C0 bytes): 16 lists
struct Bank45 {
    Node45 m_nodes[16];
    Head45 m_lists[16];
};

// An entry of 12 bytes
struct Entry45 {
    int m_00;
    short m_04; // its nodes' count
    u16 m_06;   // flags
    u8 *m_data; // 8 bytes for each node
};

// What the two banks share
// A group of ids and their handles (0x40 bytes)
struct Group45 {
    int m_00;
    int *m_04;   // the ids
    short *m_08; // their handles
    s8 m_0C;     // the count
    u8 m_0D[0x33];
};

struct Shared45 {
    Group45 *m_groups;
    Entry45 *m_04;
    short m_08; // the groups' count
    short m_0A; // the entries' count
};

// Two banks and what they share
struct Banks45 {
    Bank45 m_banks[2];
    Shared45 *m_980;
    int m_984;
    short *m_988;
};

// A sound's settings (12 bytes)
// A sound bank's names and ids
struct SndName {
    char *m_name;
    int m_id;
};

struct SndDef {
    int m_00;
    s8 m_04, m_05, m_06;
    u8 m_07;       // the bank's count
    SndName *m_08; // the bank
};

// A scene's music (5 bytes)
struct Music45 {
    u8 m_00;
    s8 m_01, m_02, m_03, m_04;
};

int func_8006C140(Table45 *t);
void func_80014B74(int *a, int id);
void func_800966DC(void *p);
void func_8006D4B0(Node45 *n);
void func_8006D7E4(Node45 *n);
int func_8009674C(void *p, int a, int b, int c, int d, int e);
void func_80096724(void *p);

int func_8006C110(Table45 *t);
void func_8006C82C(void);
void func_8006CB38(int id);
Table45 *func_8006BDDC(Table45 *o);
void func_8006D2E0(Bank45 *b, int a, int i);
void func_8006CE24(Head45 *h);
void func_8006CE68(Head45 *h);
void func_8006CF48(Bank45 *b);
void func_8006CF8C(Bank45 *b);
void func_8006D1EC(Bank45 *b);
void func_8006D230(Bank45 *b);
int func_8006BE7C(Table45 *o, int a, int b, int c, int d, int e);
extern char D_800C7F30[];
extern SndName D_800C7DD8[]; // 13 names
int func_80014724(int *a, char *b);
void func_80013DE0(int *a, int n, SndName *t);
void func_80011DA8(int a, int b);
void func_8006CC40(Shared45 *s, int *a);
int func_80096884(void *p);
void func_8009682C(void *p);
void __builtin_delete(void *p);
int func_8006CFD0(Bank45 *b, Ctx45 *s, Entry45 *e);

void func_8006C644(Table45 *t, Src45 *s);
void func_8006C7CC(void);
void func_8006D12C(Bank45 *b, int a);
void func_8006D18C(Banks45 *o, int *a);
int func_8006BD78(Packed45 *out, u32 a, u32 b, u32 c);
void func_8006CDA0(Head45 *h);
void func_8006BE10(Table45 *o, int flags);
int func_8006C5D8(Vector3 v);
int func_8006D274(Banks45 *o, Ctx45 *s, int i);
extern int D_800C7764;
// A word of flags
struct Flags45 {
    u32 m_b0 : 1;
    u32 m_b1 : 1;
};
extern Flags45 D_800D5FD8;
void *memset(void *p, int c, size_t n);
void func_80096918(void *p, int a);
void func_8006D844(Node45 *n, int f, void *d, int a);

void func_8006CED8(Head45 *h, int a);
void func_8006D0BC(Bank45 *b, Ctx45 *c);
void func_8006BF4C(Table45 *t);
int func_8006D314(Banks45 *o, Ctx45 *s);
int func_8006BFEC(Table45 *t, u32 b, u32 c);
int func_8006C094(Table45 *t, int a, Info45 *d);
extern SndDef D_800C7E94[];

void func_8006BECC(Table45 *t);
SndDef *func_8006C85C(int a, int b, int c);
void func_8006CD00(Shared45 *s, Bank45 *b);
void func_8006D420(Banks45 *b, int id);
int func_80014A98(int *a, int id, int b);
void func_80014368(int *a, int h, int b);
void func_80014B18(int *a, int h);
short func_80013E64(int *a, int id);

int func_8006CA84(int id, int a);
int func_8006C694(Table45 *t, Src45 *s);
int func_800B6318(void);

int func_8006CB68(int vol, int a, int b, int c, int d, int e);
extern char D_800C7F48[];
extern SndName D_800C79F8[]; // 94 names
extern int D_800D13D8;
extern u8 D_800C7F2E;
extern u8 D_800C7F2C;
extern int D_800CB84C;
extern int D_800CB5D0;
extern int D_800CB5D4;
extern Music45 D_800C7F5C[];
int sprintf(char *s, const char *f, ...);
void func_8006FAF8(int a, int b);
void func_8005F380(Info45 *d);
int func_8006C330(Table45 *t);

int func_8006C4A0(Table45 *t, Info45 *d, u16 *out);
void func_8006C8EC(int a, int b, int c);
int func_80096B74(void *p, int n);
int func_800968B0(void *p);
void func_80096ACC(void *p, int n, int v);
int func_800968D4(void *p);
extern int D_800CC030[];
short func_800803C4(int a, int b);

int func_8006BBC4(Ease45 *o, int dt);
extern u8 D_800C7F2D;
extern Banks45 *D_800C7F28;
extern int D_800D11D0[]; // a sound channel set
void func_8001480C(int *a);
void func_80014774(int *a);
void func_800146EC(int *a);
void func_80015438(int a);
void func_80013F38(int *a, int b);

AnimChan *func_8006BB70(AnimChan *c);
void func_8006BB9C(AnimChan *c, int a);
Packed45 *func_8006BFC0(Table45 *t);
int func_8006C064(Table45 *t, short s);
void func_8006C750(void);
void func_8006C77C(void);
void func_8006C7A0(void);
void func_8006CA50(void);
void func_8006CA78(u8 c);
void func_8006CD90(Head45 *h);
void func_8006CE08(Head45 *h, Ctx45 *c, Entry45 *e, Node45 *n);
int func_8006CE18(Head45 *h);
void func_8006CEAC(Head45 *h);
}

/* A shown text past its time: it slides down and out, the ones after it move up into its place. */
void HudFeedSlotShown(HudFeed *o, HudFeedSlot *s, int x) {
    HudText *v;
    HudFeedSlot *p;

    HUD_VCALLV1(s->m_item, 2, x);
    v = s->m_item;
    if (v->m_added + v->m_life < x) {
        s->m_state = 3;
        HudItemMoveTo(v, v->m_x, v->m_y + 30, 0, 150);
        for (p = s->m_next; p; p = p->m_next) {
            if ((u32)(p->m_state - 1) < 2) {
                HudText *w = p->m_item;

                p->m_x = p->m_x - (10 + s->m_10);
                HudItemMoveTo(p->m_item, p->m_x, w->m_y, 0, 90);
            }
        }
        if (s == o->m_last && s == o->m_first) {
            o->m_nextX = 0;
        } else {
            o->m_nextX = o->m_nextX - (10 + s->m_10);
        }
    }
}

void HudFeedSlotOut(HudFeed *o, HudFeedSlot *s, int a) {
    HUD_VCALLV1(s->m_item, 2, a);
    if (s->m_item->m_moveEnd == s->m_item->m_moveStart) {
        HudFeedRemove(o, s);
    }
}

/* Each slot updated by its state. */
void HudFeedUpdate(HudFeed *o) {
    int n = o->m_count;
    HudFeedSlot *p;
    int x;

    if (n > 0) {
        p = o->m_slots;
        x = gTimerRunTime;
        do {
            switch (p->m_state) {
            case 0: // free
                break;
            case 1:
                HudFeedSlotIn(o, p, x);
                break;
            case 2:
                HudFeedSlotShown(o, p, x);
                break;
            case 3:
                HudFeedSlotOut(o, p, x);
                break;
            }
            p++;
        } while (--n);
    }
}

/* A text added at the end of the feed (its string kept in gHudTexts), sliding in from the
 * screen's right edge over d frames; its number, or -1. */
int HudFeedAdd(HudFeed *o, char *a, int b, int c, int d, int e, int f, int g) {
    int r = -1;
    int i = HudFeedFirstFree(o);
    HudFeedSlot *s;
    HudFeedSlot *p;
    HudText *v;
    int len;
    int x;
    int k;

    if (i != -1) {
        s = &o->m_slots[i];
        len = 0x200;
        x = o->m_nextX;
        if (o->m_view) {
            len = o->m_view->w;
        }
        k = HudTextPoolAdd((HudTextPool *)&gHudTextsSmall, a, -1);
        if (k != -1) {
            v = &gHudTextItems[k];
            v->m_x = len;
            v->m_y = 0;
            v->m_colour = d;
            v->m_life = r;
            v->m_slot = k;
            v->m_font = c;
            v->m_align = e;
            v->m_mask = g;
            s->m_item = v;
            r = o->m_serial++;
            s->m_number = r;
            s->m_x = x;
            s->m_state = 1;
            s->m_life = b;
            s->m_12 = 0;
            s->m_10 = 0;
            s->m_0E = 0;
            s->m_0C = 0;
            s->m_next = 0;
            s->m_prev = o->m_last;
            if (o->m_last) {
                o->m_last->m_next = s;
            }
            o->m_last = s;
            if (!o->m_first) {
                o->m_first = s;
            }
            p = o->m_last;
            if (f < 0) {
                f = 0;
            }
            HudItemMoveTo(s->m_item, x, s->m_item->m_y, 0, (short)f);
            p->m_10 = func_800803C4(D_800CC030[p->m_item->m_font], p->m_item->m_text);
            o->m_nextX = 0;
            if (p) {
                o->m_nextX = p->m_x + p->m_10 + 10;
            }
        }
    }
    return r;
}

/* A slot released and taken out of the list. */
void HudFeedRemove(HudFeed *o, HudFeedSlot *s) {
    if (s->m_state) {
        s->m_state = 0;
        HUD_VCALLV(s->m_item, 5);
        if (s->m_prev) {
            s->m_prev->m_next = s->m_next;
        }
        if (s->m_next) {
            s->m_next->m_prev = s->m_prev;
        }
        if (!s->m_prev) {
            o->m_first = s->m_next;
        }
        if (!s->m_next) {
            o->m_last = s->m_prev;
        }
    }
}

/* Every slot released. */
void HudFeedClear(HudFeed *s) {
    int i;
    int n = s->m_count;
    HudFeedSlot *p;

    if (n > 0) {
        p = s->m_slots;
        i = 0;
        do {
            if (p->m_item) {
                HUD_VCALLV(p->m_item, 5);
            }
            p->m_state = 0;
            i++;
            p++;
        } while (i < n);
    }
    s->m_first = 0;
    s->m_last = 0;
    s->m_nextX = 0;
}

/* The first free slot, or -1. */
int HudFeedFirstFree(HudFeed *s) {
    int i;
    int n = s->m_count;
    HudFeedSlot *p;

    if (n > 0) {
        p = s->m_slots;
        i = 0;
        do {
            if (!p->m_state) {
                return i;
            }
            i++;
            p++;
        } while (i < n);
    }
    return -1;
}

/* The first of n texts not in use (their virtual function 6), or -1. */
int HudTextFirstUnused(HudText *o, int n) {
    int r = -1;
    int i = 0;
    int k = n;
    HudText *p = o;

    if (k > 0) {
        while (HUD_VCALL(p, 6)) {
            i++;
            p++;
            if (--k == 0) {
                goto done;
            }
        }
        r = i;
    }
done:
    return r;
}

/* The last user gone, gHudTexts released. */
void HudStaticFini(void) {
    if (--gHudUsers == 0) {
        HudTextPoolDelete((HudTextPool *)&gHudTextsSmall, 2);
    }
}

void HudStaticInit(void) {
    int i;
    HudSprite *u;

    if (++gHudUsers == 1) {
        HudTextPoolInit((HudTextPool *)&gHudTextsSmall);
    }
    if (++gHudSpriteUsers == 1) {
        for (u = (HudSprite *)&gHudSpritesSmall, i = 3; i != -1; i--, u++) {
            HudSpriteInit(u);
        }
    }
}

int HudSpriteIsUsed(HudSprite *o) {
    return o->m_image != -1;
}

int HudTextIsUsed(HudText *o) {
    return o->m_text != 0;
}

int HudItemIsUsed(void) {
    return 1;
}

/* The channel's constructor. */
AnimChan *func_8006BB70(AnimChan *c) {
    func_8006BB9C(c, 0);
    return c;
}

void func_8006BB9C(AnimChan *c, int a) {
    c->m_00 = a;
    c->m_04 = a;
    c->m_10 = a;
    c->m_14 = 0;
    c->m_18 = 0;
    c->m_08 = 0x3AE;
    c->m_0C = 0x333;
}
