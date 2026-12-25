#include "common.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"
#include "langimg/sfx.h"
#include "langimg/bike.h"
#include "langimg/replay.h"
#include "cdaudio.h"

/* (docs/matching/issue-46-langimg-chunk45.md) */

extern "C" {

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

// A list's context
struct Ctx45 {
    int m_00;
    int m_04; // flags
    u8 m_08[0x37];
    s8 m_3F; // its entry's index
};

struct Entry45;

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

void func_800966DC(void *p);
void func_8006D4B0(Node45 *n);
void func_8006D7E4(Node45 *n);
int func_8009674C(void *p, int a, int b, int c, int d, int e);
void func_80096724(void *p);

void func_8006D2E0(Bank45 *b, int a, int i);
void func_8006CE24(Head45 *h);
void func_8006CE68(Head45 *h);
void func_8006CF48(Bank45 *b);
void func_8006CF8C(Bank45 *b);
void func_8006D1EC(Bank45 *b);
void func_8006D230(Bank45 *b);
extern char D_800C7F30[];
void func_8006CC40(Shared45 *s, SfxWorld *a);
int func_80096884(void *p);
void func_8009682C(void *p);
void __builtin_delete(void *p);
int func_8006CFD0(Bank45 *b, Ctx45 *s, Entry45 *e);

void func_8006D12C(Bank45 *b, int a);
void func_8006D18C(Banks45 *o, SfxWorld *a);
void func_8006CDA0(Head45 *h);
int func_8006D274(Banks45 *o, Ctx45 *s, int i);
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
int func_8006D314(Banks45 *o, Ctx45 *s);

void func_8006CD00(Shared45 *s, Bank45 *b);
void func_8006D420(Banks45 *b, int id);

int func_800B6318(void);

extern char D_800C7F48[];
extern int D_800D13D8;
extern u8 D_800C7F2E;
extern u8 D_800C7F2C;
int sprintf(char *s, const char *f, ...);
void func_8005F380(ReplayControls *d);

int func_80096B74(void *p, int n);
int func_800968B0(void *p);
void func_80096ACC(void *p, int n, int v);
int func_800968D4(void *p);
extern int D_800CC030[];
short func_800803C4(int a, int b);

extern u8 D_800C7F2D;
extern Banks45 *D_800C7F28;

int func_8006C064(ReplayInput *t, short s);
void func_8006CA78(u8 c);
void func_8006CD90(Head45 *h);
void func_8006CE08(Head45 *h, Ctx45 *c, Entry45 *e, Node45 *n);
int func_8006CE18(Head45 *h);
void func_8006CEAC(Head45 *h);
}

/* Three values packed into a word: 13 bits, 5 and 14 (-1 is 0x3FFF). */
int ReplayEventSet(ReplayEvent *out, u32 a, u32 b, u32 c) {
    int r = 0;

    if (a < 8000) {
        if (c == (u32)-1) {
            c = 0x3FFF;
        }
        if (a < 0x2000 && b < 0x20 && c < 0x4000) {
            out->m_a = a;
            out->m_b = b;
            out->m_c = c;
            r = 1;
        }
    }
    return r;
}

ReplayInput *ReplayInputInit(ReplayInput *o) {
    func_800966DC(o->m_stream);
    ReplayInputClear(o);
    return o;
}

/* The destructor. */
void ReplayInputDelete(ReplayInput *o, int flags) {
    if (func_80096884(o->m_stream)) {
        func_8009682C(o->m_stream);
    }
    func_8009682C(o->m_stream);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

int ReplayInputAlloc(ReplayInput *o, int a, int b, int c, int d, int e) {
    int r = func_8009674C(o->m_stream, a, b, c, d, e);

    func_80096724(o->m_stream);
    return r;
}

/* The table emptied. */
void ReplayInputClear(ReplayInput *t) {
    gReplayDesyncs = 0;
    D_800D5FD8.m_b1 = 0;
    t->m_recorded = 0;
    t->m_count = 0;
    t->m_played = 0;
    t->m_cursor = 0;
    t->m_size = 0;
    memset(&t->m_cur, 0, 12);
    memset(&t->m_prev, 0, 12);
    t->m_08 = 0;
    func_80096918(t->m_stream, 2);
}

/* The table reset. */
void ReplayInputRewind(ReplayInput *t) {
    gReplayDesyncs = 0;
    D_800D5FD8.m_b1 = 0;
    t->m_played = 0;
    t->m_cursor = 0;
    t->m_08 = 0;
    memset(&t->m_cur, 0, 12);
    memset(&t->m_prev, 0, 12);
    func_80096918(t->m_stream, 1);
}

/* The entry at the cursor, or 0 past the end. */
ReplayEvent *ReplayInputEvent(ReplayInput *t) {
    ReplayEvent *r = 0;

    if (t->m_cursor < t->m_count) {
        r = &t->m_items[t->m_cursor];
    }
    return r;
}

/* An entry added; its index, or -1. */
int ReplayInputAddEvent(ReplayInput *t, u32 b, u32 c) {
    int r = -1;

    if (t->m_count < 0x100 && ReplayEventSet(&t->m_items[t->m_count], t->m_recorded, b, c)) {
        r = t->m_count++;
    }
    return r;
}

int func_8006C064(ReplayInput *t, short s) {
    if (t->m_recorded >= 8000) {
        return 0;
    }
    t->m_cur.m_02 = s;
    t->m_08 = 0;
    return 1;
}

int ReplayInputSetControls(ReplayInput *t, int a, ReplayControls *d) {
    if (t->m_recorded >= 8000) {
        return 0;
    }
    t->m_cur.m_08 = d->m_08;
    t->m_cur.m_09 = d->m_09;
    t->m_cur.m_00 = a;
    t->m_cur.m_04 = d->m_04;
    t->m_cur.m_05 = d->m_05;
    t->m_cur.m_03 = d->m_0D;
    t->m_cur.m_06 = d->m_07;
    t->m_cur.m_0A = d->m_0A;
    t->m_08 = 1;
    return 1;
}

int ReplayInputRecord(ReplayInput *t) {
    int r = ReplayInputWrite(t);

    t->m_recorded++;
    return r;
}

/* The settings written to the stream, each field after a bit that keeps the
 * last one (as ReplayInputRead reads them). */
int ReplayInputWrite(ReplayInput *t) {
    int r = 0;

    if (!func_800968B0(t->m_stream)) {
        func_80096ACC(t->m_stream, 1, t->m_cur.m_parity);
        func_80096ACC(t->m_stream, 1, t->m_cur.m_08);
        func_80096ACC(t->m_stream, 1, t->m_cur.m_09);
        func_80096ACC(t->m_stream, 1, t->m_cur.m_0A);
        if (t->m_cur.m_02 == t->m_prev.m_02) {
            func_80096ACC(t->m_stream, 1, 0);
        } else {
            func_80096ACC(t->m_stream, 1, 1);
            func_80096ACC(t->m_stream, 8, t->m_cur.m_02);
        }
        if (t->m_cur.m_00 == t->m_prev.m_00) {
            func_80096ACC(t->m_stream, 1, 1);
        } else {
            func_80096ACC(t->m_stream, 1, 0);
            func_80096ACC(t->m_stream, 16, t->m_cur.m_00);
        }
        if (t->m_cur.m_03 == t->m_prev.m_03) {
            func_80096ACC(t->m_stream, 1, 1);
        } else {
            func_80096ACC(t->m_stream, 1, 0);
            func_80096ACC(t->m_stream, 8, t->m_cur.m_03);
        }
        if ((*(u32 *)&t->m_cur.m_04 & 0xFFFFFF) == (*(u32 *)&t->m_prev.m_04 & 0xFFFFFF)) {
            func_80096ACC(t->m_stream, 1, 1);
        } else {
            func_80096ACC(t->m_stream, 1, 0);
            func_80096ACC(t->m_stream, 8, t->m_cur.m_04);
            func_80096ACC(t->m_stream, 8, t->m_cur.m_05);
            func_80096ACC(t->m_stream, 8, t->m_cur.m_06);
        }
        *(ReplayInputWords *)&t->m_prev = *(ReplayInputWords *)&t->m_cur;
        t->m_size = func_800968D4(t->m_stream);
        if (!func_800968B0(t->m_stream)) {
            r = 1;
        }
    }
    return r;
}

/* The next settings read from the stream: each field after a bit that keeps the
 * last one; nonzero if the stream goes on. */
int ReplayInputRead(ReplayInput *t) {
    t->m_cur.m_parity = func_80096B74(t->m_stream, 1);
    t->m_cur.m_08 = func_80096B74(t->m_stream, 1);
    t->m_cur.m_09 = func_80096B74(t->m_stream, 1);
    t->m_cur.m_0A = func_80096B74(t->m_stream, 1);
    if (func_80096B74(t->m_stream, 1)) {
        t->m_cur.m_02 = func_80096B74(t->m_stream, 8);
    }
    if (func_80096B74(t->m_stream, 1)) {
        t->m_cur.m_00 = t->m_prev.m_00;
    } else {
        t->m_cur.m_00 = func_80096B74(t->m_stream, 16);
    }
    if (func_80096B74(t->m_stream, 1)) {
        t->m_cur.m_03 = t->m_prev.m_03;
    } else {
        t->m_cur.m_03 = func_80096B74(t->m_stream, 8);
    }
    if (func_80096B74(t->m_stream, 1)) {
        t->m_cur.m_04 = t->m_prev.m_04;
        t->m_cur.m_05 = t->m_prev.m_05;
        t->m_cur.m_06 = t->m_prev.m_06;
    } else {
        t->m_cur.m_04 = func_80096B74(t->m_stream, 8);
        t->m_cur.m_05 = func_80096B74(t->m_stream, 8);
        t->m_cur.m_06 = func_80096B74(t->m_stream, 8);
    }
    *(ReplayInputWords *)&t->m_prev = *(ReplayInputWords *)&t->m_cur;
    return !func_800968B0(t->m_stream);
}

/* The next entry's settings read back; the cursor past the entries of the
 * same time. */
int ReplayInputPlay(ReplayInput *t, ReplayControls *d, u16 *out) {
    if (t->m_played >= t->m_recorded) {
        return 0;
    }
    if (!ReplayInputRead(t)) {
        return 0;
    }
    *out = t->m_cur.m_02;
    func_8005F380(d);
    d->m_00 = t->m_cur.m_00;
    d->m_04 = t->m_cur.m_04;
    d->m_08 = t->m_cur.m_08 != 0;
    d->m_05 = t->m_cur.m_05;
    d->m_09 = t->m_cur.m_09 != 0;
    d->m_07 = t->m_cur.m_06;
    d->m_0A = t->m_cur.m_0A != 0;
    d->m_0D = t->m_cur.m_03;
    while (t->m_cursor < t->m_count - 1 && (&t->m_items[t->m_cursor])[1].m_a == t->m_played) {
        t->m_cursor++;
    }
    t->m_played++;
    return 1;
}

/* The parity of a vector's bits. */
int VecBitParity(Vector3 v) {
    int n = 0;
    int i;

    for (i = 0; i < 32; i++) {
        if ((v.vx >> i) & 1) {
            n++;
        }
        if ((v.vy >> i) & 1) {
            n++;
        }
        if ((v.vz >> i) & 1) {
            n++;
        }
    }
    return n & 1;
}

void ReplayInputSetParity(ReplayInput *t, CobjetMotoHumain *s) {
    t->m_cur.m_parity = VecBitParity(s->m_pos);
}

int ReplayInputCheckParity(ReplayInput *t, CobjetMotoHumain *s) {
    int r = 0;
    int p;

    if (t->m_played >= t->m_recorded) {
        return 0;
    }
    p = VecBitParity(s->m_pos);
    if ((t->m_cur.m_parity && !p) || (!t->m_cur.m_parity && p)) {
        r = 1;
    }
    if (r) {
        gReplayDesyncs++;
    }
    return r;
}

void SfxInit(void) {
    func_800146EC(&gSndWorld);
    func_80015438(5);
}

void SfxQuit(void) {
    func_8001480C(&gSndWorld);
}

void SfxUpdate(void) {
    func_80013F38(&gSndWorld, gTimerFrameRate);
}

// gSfxMenuNames declared small: its address is one la
extern int gSfxMenuNamesSmall __asm__("gSfxMenuNames");

void SfxLoadMenu(void) {
    if (func_80014724(&gSndWorld, D_800C7F30)) {
        func_80013DE0(&gSndWorld, 13, (SfxName *)&gSfxMenuNamesSmall);
        func_80011DA8(4, 40);
        gSndWorld.m_03 = 1;
    }
}

void SfxUnloadMenu(void) {
    func_80014774(&gSndWorld);
    gSndWorld.m_03 = 0;
}

// The sound table declared small: each address built from it is one la
extern int gSfxBanksSmall __asm__("gSfxBanks");
#define BANKS45 ((SfxBank *)&gSfxBanksSmall)

SfxBank *SfxFindBank(int a, int b, int c) {
    SfxBank *r = 0;
    u32 i;

    for (i = 0; i < 11; i++) {
        if (BANKS45[i].m_kind == a && BANKS45[i].m_bike == b &&
            (BANKS45[i].m_track == -1 || BANKS45[i].m_track == c)) {
            r = &BANKS45[i];
            break;
        }
    }
    return r;
}
#undef BANKS45

extern int D_800D13D8_a[] __asm__("D_800D13D8");
// gSfxRaceNames and gSfxReverbs declared small: their addresses are one la
extern int gSfxRaceNamesSmall __asm__("gSfxRaceNames");
extern int gSfxReverbsSmall __asm__("gSfxReverbs");
#define REVERBS45 ((SfxReverb *)&gSfxReverbsSmall)

void SfxLoadRace(int a, int b, int c) {
    char buf[256];
    SfxBank *d = SfxFindBank(a, b, c);
    u32 i;

    if (d) {
        sprintf(buf, D_800C7F48, d->m_name);
        if (func_80014724(&gSndWorld, buf)) {
            func_80013DE0(&gSndWorld, d->m_count, d->m_names);
            func_80013DE0(&gSndWorld, 0x5E, (SfxName *)&gSfxRaceNamesSmall);
        }
    }
    SfxAddVolume(0, 0);
    D_800D13D8_a[0] = 2;
    D_800C7F2E = 0;
    for (i = 0; i < 10; i++) {
        if (c == REVERBS45[i].m_track || a == REVERBS45[i].m_kind) {
            D_800C7F2E = REVERBS45[i].m_00;
            func_80011DA8(REVERBS45[i].m_type, REVERBS45[i].m_depth);
            break;
        }
    }
    gSfxBike = b;
    gSfxRaceKind = a;
    gSfxTrack = c;
    D_800C7F2C = (u32)(c - 14) < 2;
}
#undef REVERBS45

void SfxUnloadRace(void) {
    D_800C7F28 = 0;
    func_80014774(&gSndWorld);
}

void func_8006CA78(u8 c) {
    D_800C7F2D = c;
}

/* A sound started: on the banks if they have it, else on the channels. */
int SfxPlay(int id, int a) {
    int r = -1;

    if (id != -1) {
        if (D_800C7F28 && D_800C7F28->m_988[id] != -1) {
            func_8006D420(D_800C7F28, id);
        } else {
            r = func_80014A98(&gSndWorld, id, 0);
            func_80014368(&gSndWorld, r, a);
            func_80014B18(&gSndWorld, r);
        }
    }
    return r;
}

void SfxStop(int id) {
    if (id != -1) {
        func_80014B74(&gSndWorld, id);
    }
}

/* One of up to five sounds (the list ends at -1), picked at random. */
int SfxPlayRandom(int vol, int a, int b, int c, int d, int e) {
    short ids[5];
    int n = 0;
    int h;

    ids[0] = a;
    ids[1] = b;
    ids[2] = c;
    ids[3] = d;
    ids[4] = e;
    while (ids[n] != -1) {
        n++;
    }
    vol = (vol * 127) >> 8;
    h = func_80014A98(&gSndWorld, ids[func_800B6318() % n], 0);
    func_80014368(&gSndWorld, h, vol);
    func_80014B18(&gSndWorld, h);
    return h;
}

/* Each group's ids to handles. */
void func_8006CC40(Shared45 *s, SfxWorld *a) {
    int i;
    int j;

    for (i = 0; i < s->m_08; i++) {
        Group45 *g = &s->m_groups[i];

        for (j = 0; j < g->m_0C; j++) {
            g->m_08[j] = func_80013E64(a, g->m_04[j]);
        }
    }
}

void func_8006CD00(Shared45 *s, Bank45 *b) {
    int i;
    int n = s->m_0A;

    for (i = 0; i < n; i++) {
        Entry45 *e = &s->m_04[i];

        if (e->m_06 & 1) {
            func_8006CFD0(b, 0, e);
        }
    }
}

void func_8006CD90(Head45 *h) {
    h->m_ctx = 0;
    h->m_entry = 0;
    h->m_next = 0;
}

void func_8006CDA0(Head45 *h) {
    Node45 *p = h->m_next;
    Node45 *n;

    while (p) {
        n = p->m_next;
        func_8006D7E4(p);
        p->m_data = 0;
        p->m_next = 0;
        p = n;
    }
    func_8006CD90(h);
}

void func_8006CE08(Head45 *h, Ctx45 *c, Entry45 *e, Node45 *n) {
    h->m_ctx = c;
    h->m_entry = e;
    h->m_next = n;
}

int func_8006CE18(Head45 *h) {
    return h->m_next != 0;
}

void func_8006CE24(Head45 *h) {
    Node45 *p;

    for (p = h->m_next; p; p = p->m_next) {
        func_8006D4B0(p);
    }
}

void func_8006CE68(Head45 *h) {
    Node45 *p;

    for (p = h->m_next; p; p = p->m_next) {
        func_8006D7E4(p);
    }
}

void func_8006CEAC(Head45 *h) {
    Node45 *p;

    for (p = h->m_next; p; p = p->m_next) {
        p->m_28 = 2;
    }
}

void func_8006CED8(Head45 *h, int a) {
    Node45 *p = h->m_next;
    Ctx45 *c = h->m_ctx;

    for (; p; p = p->m_next) {
        void *d = 0;
        int f = 1;

        if (c) {
            f = c->m_04 & 2;
            d = c->m_08;
        }
        func_8006D844(p, f, d, a);
    }
}

void func_8006CF48(Bank45 *b) {
    u32 i;

    for (i = 0; i < 16; i++) {
        func_8006CE24(&b->m_lists[i]);
    }
}

void func_8006CF8C(Bank45 *b) {
    u32 i;

    for (i = 0; i < 16; i++) {
        func_8006CE68(&b->m_lists[i]);
    }
}

/* An entry's nodes taken from the free ones into the first empty list; the
 * list's index, or -1. */
int func_8006CFD0(Bank45 *b, Ctx45 *c, Entry45 *e) {
    int r = -1;
    u32 i;
    u32 j;

    for (i = 0; i < 16; i++) {
        if (!func_8006CE18(&b->m_lists[i])) {
            Node45 *nd = b->m_nodes;
            Node45 *prev = 0;
            u8 *d = e->m_data;
            int k = e->m_04;

            for (j = 0; j < 16; j++, nd++) {
                if (!nd->m_data) {
                    nd->m_data = d;
                    d += 8;
                    nd->m_next = prev;
                    nd->m_0C = 0;
                    prev = nd;
                    if (--k == 0) {
                        break;
                    }
                }
            }
            func_8006CE08(&b->m_lists[i], c, e, prev);
            func_8006CE24(&b->m_lists[i]);
            r = i;
            break;
        }
    }
    return r;
}

/* The lists of a context emptied. */
void func_8006D0BC(Bank45 *b, Ctx45 *c) {
    u32 i;

    for (i = 0; i < 16; i++) {
        if (b->m_lists[i].m_ctx == c) {
            func_8006CDA0(&b->m_lists[i]);
        }
    }
}

void func_8006D12C(Bank45 *b, int a) {
    u32 i;

    for (i = 0; i < 16; i++) {
        if (func_8006CE18(&b->m_lists[i])) {
            func_8006CED8(&b->m_lists[i], a);
        }
    }
}

void func_8006D18C(Banks45 *o, SfxWorld *a) {
    u32 i;

    func_8006CC40(o->m_980, a);
    for (i = 0; i < 2; i++) {
        func_8006CD00(o->m_980, &o->m_banks[i]);
    }
}

void func_8006D1EC(Bank45 *b) {
    u32 i;

    for (i = 0; i < 2; i++) {
        func_8006CF48(&b[i]);
    }
}

void func_8006D230(Bank45 *b) {
    u32 i;

    for (i = 0; i < 2; i++) {
        func_8006CF8C(&b[i]);
    }
}

int func_8006D274(Banks45 *o, Ctx45 *s, int i) {
    int r = 0;
    int k = s->m_3F;

    if (k != -1) {
        Entry45 *e = &o->m_980->m_04[k];
        r = func_8006CFD0(&o->m_banks[i], s, e) != -1;
    }
    return r;
}

void func_8006D2E0(Bank45 *b, int a, int i) {
    func_8006D0BC(&b[i], a);
}

/* A sound in both banks. */
int func_8006D314(Banks45 *o, Ctx45 *s) {
    int r = 1;
    u32 i;

    for (i = 0; i < 2; i++) {
        if (!func_8006D274(o, s, i)) {
            r = 0;
            break;
        }
    }
    return r;
}
