#include "common.h"
#include "langimg/font.h"
#include "langimg/script.h"
#include "langimg/cobjet.h"
#include "langimg/seq.h"
#include "psyq.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/menu.h"
#include "langimg/frustum.h"

/* A scene (chunk_23's named object with its items): the items' history,
 * found by name, and its buffers (docs/matching/issue-22-langimg-chunk21.md).
 */

extern "C" {
// What CobjetGetModel gives for an object: its model
struct Model21 {
    u8 m_00[0x14];
    int m_14; // its radius
};
struct Ref21 {
    u8 m_00[4];
    Model21 *m_04;
};
extern char gEndMenuName[], gGoBackName[]; // two names
void *__builtin_vec_new(unsigned int n);
void __builtin_vec_delete(void *p);
void *memset(void *p, int c, unsigned int n);
void *memcpy(void *d, const void *s, unsigned int n);
extern char gCurALSelectName[], gCurALUnSelectName[];
char *strcpy(char *d, const char *s);
extern char D_800C4E0C[];
void func_800A22F8(int a);
int sprintf(char *s, const char *f, ...);
unsigned int strlen(const char *s);

extern char gCamMotionName[];
extern int D_800C4D88;
extern int D_800C4988;
void func_8007857C(Camera *v);
void func_800788D8(Camera *v);
void CobjetListSetFlags(CobjetList *l, int a, int b, int c, int d);
void func_8008C884(SceneLayer *z);
void func_8008C7E8(SceneLayer *c, int a, int b, int d, int e);
void func_8008C808(SceneLayer *c, int mode, int *a, int *b, int *d, int *e);
}

void SceneSetState(Scene *s, int *src, unsigned int size, unsigned int size2, int reuse, int copy) {
    int n;

    if (size2 != -1 && !reuse) {
        s->m_localWords = size2 >> 2;
    }
    s->m_sharedWords = size >> 2;
    n = s->m_sharedWords + s->m_localWords + 2;
    if (!reuse) {
        s->m_varBuf = (u8 *)__builtin_vec_new(n * 4);
        memset(s->m_varBuf, 0, (s->m_sharedWords + s->m_localWords + 2) * 4);
        s->m_varSaved = (int *)__builtin_vec_new(n * 4);
        memset(s->m_varSaved, 0, (s->m_sharedWords + s->m_localWords + 2) * 4);
    }
    s->m_shared = (int *)((u8 *)s->m_varBuf + (s->m_localWords + 2) * 4);
    if (!reuse || copy) {
        memcpy(s->m_shared, src, s->m_sharedWords * 4);
    }
    memcpy((u8 *)s->m_varSaved + ((s->m_localWords + 2) << 2), s->m_shared, s->m_sharedWords << 2);
}

void SceneFree(Scene *s, int a, int copy) {
    if (!(s->m_flags & 0x10)) {
        s->m_flags |= 0x10;
        if (copy) {
            SceneSaveState(s);
        }
        if (s->m_148) {
            __builtin_vec_delete(s->m_148);
            s->m_148 = 0;
        }
        if (s->m_38) {
            FrustumDelete(s->m_38, 3);
            s->m_38 = 0;
        }
    }
}

void SceneSaveState(Scene *s) {
    memcpy(s->m_sharedSrc, s->m_shared, s->m_sharedWords * 4);
}

SceneList *SceneFindList(Scene *s, const char *name) {
    SceneList *r = 0;
    SceneList *l;

    for (l = s->m_lists; l; l = l->m_next) {
        if (!stricmp(l->m_name, name)) {
            r = l;
            break;
        }
    }
    return r;
}

#define VCALL21(o, i, a) \
    (((void *(*)(void *, int))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta, a))

static inline void VecCopyL21(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The file's data, each piece before the first function that reads it. The
// strings are named: SceneFrame reads "" and "NULL" twice each, and the data
// has them once (the file's literals aren't merged). The extern declarations
// above come first, so GCC doesn't take the short ones for small data.
int D_800C4D88 = 1;
char gCamMotionName[] = "CamMotion";

void SceneDraw(Scene *s, int state) {
    Display *ot;

    if (s->m_flags & 0x10) {
        return;
    }
    ot = DisplayTableGetDisplay(&gDisplayTable, state);
    if (ot) {
        Screen *cam = (Screen *)VCALL21(gDisplay, 14, s->m_screen);
        Camera *v = cam->m_camera;
        ScenePage *it;

        if (s->m_state == 1 || s->m_state == 4) {
            it = s->m_prev;
        } else {
            it = s->m_page;
        }
        if (it && v) {
            CobjetCameraMotion *p =
                (CobjetCameraMotion *)CobjetListFind(it->m_objects, gCamMotionName, 9);
            Cobjet *q;
            CobjetList *l;
            Vector3 *fp;
            int d;

            FrustumSetLens(s->m_38, &cam->m_lens);
            q = p;
            FrustumSetView(s->m_38, s->m_fog << 12, p->m_54 * 326 / 4096, 0x800, 0);
            ScreenUpdateLens(cam);
            if (p->m_matp) {
                Vector3 t;

                v->m_00 = *p->m_matp;
                {
                    MATRIX *mp = p->m_matp;
                    int x = mp->t[0];
                    int y = mp->t[1];
                    int z = mp->t[2];

                    t.vx = x;
                    t.vy = y;
                    t.vz = z;
                }
                fp = &v->m_pos;
                VecCopyL21(fp, &t);
            } else {
                SVECTOR r;
                Vector3 t;

                CobjetGetAngles(q, &r);
                MatRotationV(&v->m_00, &r);
                t = (q)->m_pos;
                fp = &v->m_pos;
                VecCopyL21(fp, &t);
            }
            func_8007857C(v);
            func_800788D8(v);
            {
                MATRIX m = v->m_20;

                VecCopyL21((Vector3 *)m.t, &v->m_pos);
                FrustumTransform(s->m_38, &m);
            }
            if (it->m_onDraw) {
                it->m_onDraw(s);
            }
            VCALL21(gDisplay, 14, s->m_screen);
            l = it->m_objects;
            d = it->m_flat;
            if (d) {
                int n = (l)->m_count;
                Cobjet **o = (l)->m_items;

                if (n > 0) {
                    do {
                        if (*o && ((*o)->m_flags & 0x41)) {
                            Cobjet2dVFontsDraw((Cobjet2dVFonts *)*o);
                        }
                        n--;
                        o++;
                    } while (n);
                }
            }
            if ((s->m_page)->m_fog >= 0) {
                int n = (l)->m_count;
                Cobjet **oo = (l)->m_items;

                if (n > 0) {
                    do {
                        Cobjet *o = *oo;

                        if (o && !(o->m_flags & 1)) {
                            Ref21 *e = (Ref21 *)CobjetGetModel(o);

                            if (e) {
                                Model21 *m = e->m_04;

                                if (m) {
                                    Vector3 pos = o->m_pos;
                                    int depth;

                                    if (!FrustumContains(s->m_38, &pos, m->m_14, s->m_fog << 12,
                                                         &depth)) {
                                        o->m_flags &= ~0x10;
                                        goto next;
                                    }
                                }
                                o->m_flags |= 0x10;
                            }
                        }
                    next:
                        n--;
                        oo++;
                    } while (n);
                }
            } else {
                CobjetListSetFlags(l, 0x10, 0, 0, 0x10000);
            }
            CobjetListDraw(l, 0, (l)->m_count);
            if (it->m_onEndDraw) {
                it->m_onEndDraw(s);
            }
            if (s->m_overlay && D_800C4D88 && s->m_overlay->m_count) {
                CobjetListSetFlags(s->m_overlay, 0x10, 0, 0, 0x10000);
                CobjetListDraw(s->m_overlay, 0, s->m_overlay->m_count);
            }
        }
    }
    func_8008C884(&s->m_layer);
    VCALL21(ot, 14, 0);
    SceneDrawButtons(s);
    D_800C4988 += gTimerElapsed;
}

/* The colour zone off (0), set from the table (1) or fading (2, 3). */
void SceneSetLayer(Scene *s, int mode, SceneLayerSet *p) {
    SceneLayer *k;

    switch (mode) {
    case 0:
        s->m_layer.m_00 = 0;
        break;
    case 1:
        if (s->m_148) {
            int a = 0;
            int b = 0;
            int c = 0;
            int d = 0;

            if (p->m_10 >= 0 && p->m_10 < s->m_14C) {
                a = s->m_148[p->m_10];
            }
            if (p->m_14 >= 0 && p->m_14 < s->m_14C) {
                b = s->m_148[p->m_14];
            }
            if (p->m_18 >= 0 && p->m_18 < s->m_14C) {
                c = s->m_148[p->m_18];
            }
            if (p->m_1C >= 0 && p->m_1C < s->m_14C) {
                d = s->m_148[p->m_1C];
            }
            k = &s->m_layer;
            func_8008C7E8(k, a, b, c, d);
            {
                int x = p->m_00;
                int y = p->m_04;

                k->m_08 = x;
                k->m_0C = y;
            }
        }
        break;
    case 2:
    case 3: {
        int v[4];

        v[0] = p->m_10;
        v[1] = p->m_14;
        v[2] = p->m_18;
        v[3] = p->m_1C;
        k = &s->m_layer;
        func_8008C808(k, mode, &v[0], &v[1], &v[2], &v[3]);
        {
            int a = p->m_00;
            int b = p->m_04;

            k->m_08 = a;
            k->m_0C = b;
            {
                int x = p->m_08;
                int y = p->m_0C;

                k->m_18 = x;
                k->m_1C = y;
            }
        }
        break;
    }
    }
}
// and item in each other's registers.
extern "C" {
void func_8008CE34(SceneLayer *z);
void CobjetAnglesClear(void);
void func_8008C83C(SceneLayer *z, int *a, int *b, int *c, int *d);
extern int gSceneKeyTaken;
extern int D_800C4D9C; // gSceneKeyTaken[1]
extern int D_800CBCA0;
extern int D_800CBCA4;
extern int D_800CBCA8; // the light's position (three words, to 0x800CBCB0)
extern int D_800CC030[];
extern char gLightMotionName[];   // "LightMotion"
extern char gHookCloseFormat[];   // "%sCLOSE"
extern s8 D_800C4DB4[];           // ""
extern char D_800C4DB8[];         // "NULL"
extern char gHookPreOpenFormat[]; // "%sPREOPEN"
extern char gHookOpenFormat[];    // "%sOPEN"
extern char gHookStartFormat[];   // "%sSTART"
}

#define CUR21(s) ((s)->m_page)
#define NEXT21(s) ((s)->m_prev)

static inline int Bit21(int n) {
    return 1 << n;
}

// The hook named name into *out, if there is one
static inline void FindHook21(SceneBindings *t, const char *name, SceneHook **out) {
    int i;

    for (i = 0; i < t->m_hookCount; i++) {
        if (!stricmp(t->m_hooks[i].m_name, name)) {
            *out = &t->m_hooks[i];
            break;
        }
    }
}

// A hook's name: an item's and its step's (in the inline's frame, used by the
// statements after)
static inline char *HookName21(const char *fmt, const char *item) {
    char name[0x40];

    sprintf(name, fmt, item);
    return name;
}

static inline int ZoneOf21(ScenePage *t) {
    return t->m_layer;
}

// The scene's frame: the light's motion, then the items' change (close the
// next, open the current, start it) and the current item's hooks and sequences
int gSceneKeyTaken = 0;
int D_800C4D9C = 0;
char gLightMotionName[] = "LightMotion";
char gHookCloseFormat[] = "%sCLOSE";
s8 D_800C4DB4[] = "";
char D_800C4DB8[] = "NULL";
char gHookPreOpenFormat[] = "%sPREOPEN";
char gHookOpenFormat[] = "%sOPEN";
char gHookStartFormat[] = "%sSTART";

void SceneFrame(Scene *s) {
    ScenePage *it;
    SceneLayer *k;
    ScenePage *cur;
    int started;
    int opened;

    if (s->m_flags & 0x10) {
        return;
    }
    if (s->m_state == 1) {
        it = NEXT21(s);
    } else {
        it = CUR21(s);
    }
    if (s->m_state == 0) {
        PageRunRules(s->m_page, 0);
    }
    PageShowSteppers(s->m_page, s);
    gSceneKeyTaken = 0;
    D_800C4D9C = 0;
    if (*s->m_sharedSrc != *s->m_shared) {
        *s->m_sharedSrc = *s->m_shared;
    }
    k = &s->m_layer;
    func_8008CE34(k);
    FontBlinkUpdate();
    switch (s->m_state) {
    case 0:
    case 5:
        if (s->m_page == s->m_prev) {
            s->m_state = it->m_state;
        }
        break;
    case 6:
    case 7:
        break;
    }
    if (s->m_timeLimit != -1) {
        if (s->m_04 == 0) {
            s->m_time += gTimerElapsed;
        } else {
            s->m_time = 0;
        }
        if (s->m_time > s->m_timeLimit) {
            s->m_flags |= 8;
        }
    }
    if (s->m_light != -1) {
        Cobjet *e = CobjetListFind(it->m_objects, gLightMotionName, 11);
        Vector3 p;

        {
            int i = s->m_light;

            D_800CBCA0 = i;
            D_800CBCA4 = D_800CC030[i];
        }
        p = e->m_pos;
        VecCopyL21((Vector3 *)&D_800CBCA8, &p);
    }
    cur = s->m_page;
    if (cur != s->m_prev || (s->m_flags & 0xC)) {
        switch (s->m_state) {
        case 0: {
            s->m_state = 1;
            PageRunRules(cur, 1);
            started = 0;
            if (s->m_prev) {
                int kind;
                const s8 *name;
                PageEvent *el;

                SeqResetLinks(SeqSetFind(&NEXT21(s)->m_seqs, NEXT21(s)->m_name), -1);
                char n[0x40];
                SceneHook *h;

                sprintf(n, gHookCloseFormat, NEXT21(s)->m_name);
                h = 0;
                FindHook21(s->m_bindings, n, &h);
                if (h && h->m_fn) {
                    h->m_fn(s, (s->m_flags ^ 1) & 1);
                }
                if ((s->m_flags & 1) == 0) {
                    kind = 2;
                    name = NEXT21(s)->m_caller;
                } else {
                    kind = 4;
                    name = NEXT21(s)->m_caller;
                }
                el = PageFindEvent(s->m_prev, kind, name);
                if (!el) {
                    el = PageFindEvent(s->m_prev, kind, D_800C4DB4);
                }
                s->m_flags &= ~0x20;
                if (el && stricmp(el->m_seq->Get(), D_800C4DB8)) {
                    SeqSetStart(&NEXT21(s)->m_seqs, el->m_seq, el->m_cont, el->m_back, -1);
                    started = 1;
                    SeqStep(el->m_seq);
                    s->m_flags |= 0x20;
                }
                if ((u32)(NEXT21(s)->m_layer - 2) < 2 && el) {
                    int a, b, c, d;

                    k->m_54 = el->m_seq->m_14;
                    k->m_58 = 0;
                    a = NEXT21(s)->m_layerSet->m_10;
                    b = NEXT21(s)->m_layerSet->m_14;
                    c = NEXT21(s)->m_layerSet->m_18;
                    d = NEXT21(s)->m_layerSet->m_1C;
                    func_8008C83C(k, &a, &b, &c, &d);
                }
                if (s->m_prev && !ZoneOf21(NEXT21(s))) {
                    SceneSetLayer(s, 0, NEXT21(s)->m_layerSet);
                }
                PageRunRules(s->m_page, 6);
                if ((s->m_flags & 1) == 0) {
                    PageRunRules(s->m_page, 2);
                } else {
                    PageRunRules(s->m_page, 3);
                }
                if (started) {
                    break;
                }
            } else {
                SceneSetLayer(s, 0, 0);
            }
        }
        case 1: {
            PageEvent *el;
            SceneHook *h;

            if (s->m_prev && NEXT21(s)->m_seqs.m_08) {
                break;
            }
            opened = 0;
            if (CUR21(s)->m_fog) {
                s->m_fog = CUR21(s)->m_fog;
            } else {
                s->m_fog = 0xBE;
            }
            s->m_state = 2;
            if (!(s->m_flags & 4)) {
                PageGroupsInit(s->m_page);
            }
            if (s->m_prev && NEXT21(s)->m_seqName) {
                Seq *q = SeqSetFind(&s->m_seqs, NEXT21(s)->m_seqName);

                SeqTurnLinks(q, 1, -1);
                SeqFlagObjects(q, 0x180000, 0);
            }
            CobjetAnglesClear();
            {
                char *n = HookName21(gHookPreOpenFormat, CUR21(s)->m_name);

                h = 0;
                FindHook21(s->m_bindings, n, &h);
                if (h && h->m_fn) {
                    h->m_fn(s, (s->m_flags ^ 1) & 1);
                }
            }
            if (CUR21(s)->m_seqName) {
                SeqSetStartNamed(&s->m_seqs, CUR21(s)->m_seqName, 0, 0, -1);
            }
            el = 0;
            if (!(s->m_flags & 4)) {
                const s8 *name = 0;
                int kind;

                if ((s->m_flags & 1) == 0) {
                    kind = 1;
                    if (s->m_prev) {
                        name = NEXT21(s)->m_caller;
                    }
                } else {
                    kind = 3;
                    name = CUR21(s)->m_caller;
                }
                if (s->m_page) {
                    el = PageFindEvent(s->m_page, kind, name);
                }
                if (!el) {
                    el = PageFindEvent(s->m_page, kind, D_800C4DB4);
                }
                s->m_flags &= ~0x20;
                if (el && stricmp(el->m_seq->Get(), D_800C4DB8)) {
                    SeqSetStart(&CUR21(s)->m_seqs, el->m_seq, el->m_cont, el->m_back, -1);
                    opened = 1;
                    SeqStep(el->m_seq);
                    s->m_flags |= 0x20;
                }
            }
            PageRunRules(s->m_page, 7);
            if (s->m_page && (u32)(CUR21(s)->m_layer - 2) < 2 && el) {
                int a, b, c, d;

                k->m_54 = el->m_seq->m_14;
                k->m_58 = 0;
                a = CUR21(s)->m_layerSet->m_10;
                b = CUR21(s)->m_layerSet->m_14;
                c = CUR21(s)->m_layerSet->m_18;
                d = CUR21(s)->m_layerSet->m_1C;
                func_8008C83C(k, &a, &b, &c, &d);
            }
            if (!ZoneOf21(CUR21(s))) {
                SceneSetLayer(s, 0, CUR21(s)->m_layerSet);
            }
            if ((s->m_flags & 1) == 0) {
                PageRunRules(s->m_page, 4);
            } else {
                PageRunRules(s->m_page, 5);
            }
            {
                char *n = HookName21(gHookOpenFormat, CUR21(s)->m_name);

                h = 0;
                FindHook21(s->m_bindings, n, &h);
                if (h && h->m_fn) {
                    h->m_fn(s, (s->m_flags ^ 1) & 1);
                }
            }
            if (opened) {
                break;
            }
        }
        case 2:
            if (!CUR21(s)->m_seqs.m_08) {
                s->m_state = 4;
            }
            break;
        case 3:
            s->m_prev = cur;
            if (s->m_flags & 4) {
                s->m_state = 6;
            } else if (s->m_flags & 8) {
                s->m_state = 7;
            } else {
                s->m_state = 0;
            }
            SceneSetLayer(s, CUR21(s)->m_layer, CUR21(s)->m_layerSet);
            SeqSetStart(&CUR21(s)->m_seqs, SeqSetFind(&CUR21(s)->m_seqs, CUR21(s)->m_name), 1, 0,
                        -1);
            if ((s->m_flags & 1) == 0) {
                ScenePushHistory(s);
                memcpy(s->m_varSaved, s->m_varBuf, (s->m_sharedWords + s->m_localWords + 2) * 4);
            } else {
                memcpy(s->m_varBuf, s->m_varSaved, (s->m_sharedWords + s->m_localWords + 2) * 4);
            }
            s->m_flags = (s->m_flags & ~0x200) | (CUR21(s)->m_noBack << 9);
            {
                char *n = HookName21(gHookStartFormat, CUR21(s)->m_name);
                SceneHook *h;

                h = 0;
                FindHook21(s->m_bindings, n, &h);
                if (h && h->m_fn) {
                    h->m_fn(s, (s->m_flags ^ 1) & 1);
                }
            }
            s->m_flags = s->m_flags & ~Bit21(3) & ~Bit21(2) & ~Bit21(1) & ~Bit21(0);
            break;
        }
    }
    {
        ScenePage *t;

        if (s->m_state == 1 || s->m_state == 4) {
            t = NEXT21(s);
        } else {
            t = CUR21(s);
        }
        if (t && t->m_onHandle) {
            t->m_onHandle(s);
        }
    }
    if (s->m_state == 1) {
        it = NEXT21(s);
    } else {
        it = CUR21(s);
    }
    if (it) {
        SeqSetStep(&it->m_seqs);
    }
    SeqSetStep(&s->m_seqs);
}

ScenePage *SceneFindPage(Scene *s, const char *name) {
    int i = 0;
    ScenePage *it = s->m_pages;

    do {
        if (!stricmp(it->m_name, name)) {
            return it;
        }
        i++;
        it++;
    } while (i < s->m_pageCount);
    return 0;
}

/* An item made current by name; two names go back instead. */
char gEndMenuName[] = "EndMenu"; // chunk_23's too
char gGoBackName[] = "GoBack";

ScenePage *SceneOpenPage(Scene *s, const char *name, int dec) {
    ScenePage *r = 0;

    if (!stricmp(name, gEndMenuName)) {
        s->m_flags |= 4;
    } else if (!stricmp(name, gGoBackName)) {
        SceneBack(s, 1);
    } else {
        r = SceneFindPage(s, name);
        if (dec) {
            s->m_depth--;
        }
        if (r) {
            ScenePlaySound(s, 4, s->m_pageSound);
            s->m_pageSound = -1;
            s->m_page = r;
        }
    }
    return r;
}

ScenePage *SceneSetPage(Scene *s, ScenePage *it, int dec) {
    if (dec) {
        s->m_depth--;
    }
    s->m_page = it;
    return it;
}

/* Back n items in the history. */
void SceneBack(Scene *s, int n) {
    if (!(s->m_flags & 2)) {
        ScenePlaySound(s, 6, s->m_backSound);
        s->m_backSound = -1;
        s->m_depth -= n;
        if (s->m_depth > 0) {
            s->m_page = s->m_history[s->m_depth - 1];
            s->m_flags = (s->m_flags & ~1) | 2;
        } else {
            s->m_depth = 1;
        }
    }
}

void SceneClearHistory(Scene *s) {
    s->m_depth = 0;
}

/* The current item kept in the history. */
void ScenePushHistory(Scene *s) {
    if (!(s->m_flags & 2) && s->m_depth < s->m_pageCount + 1) {
        s->m_history[s->m_depth++] = s->m_page;
    }
}

/* Back one item. */
void SceneBackOne(Scene *s) {
    if (s->m_flags & 1) {
        return;
    }
    if (--s->m_depth > 0) {
        s->m_page = s->m_history[s->m_depth - 1];
        s->m_flags = (s->m_flags | 1) & ~2;
    } else {
        s->m_depth = 1;
    }
}

// The value named name, or 0
char gCurALSelectName[] = "_CurALSelect";
char gCurALUnSelectName[] = "_CurALUnSelect";
char D_800C4E0C[] = "%s@%s";

static inline int *Find21(ScriptVars *t, const char *name) {
    int *r = 0;
    int i;

    for (i = 0; i < t->m_count; i++) {
        if (t->m_slots[i].m_name && !stricmp(name, t->m_slots[i].m_name)) {
            r = &t->m_values[i];
            break;
        }
    }
    return r;
}

// The value marked as used
static inline void Use21(ScriptVars *t, int *p) {
    ScriptSlot *e = 0;

    if (p >= t->m_values && p < t->m_values + t->m_count) {
        e = &t->m_slots[p - t->m_values];
    }
    e->m_set = 1;
}

// The handler named name into *out, if there is one
static inline void FindFn21(SceneBindings *t, const char *name, SceneAction **out) {
    int i;

    for (i = 0; i < t->m_actionCount; i++) {
        if (!stricmp(t->m_actions[i].m_name, name)) {
            *out = &t->m_actions[i];
            break;
        }
    }
}

void ScenePress(Scene *s, WidgetList *e) {
    ScenePage *cur;
    Widget *m;
    int *p;
    int i;

    if (s->m_state == 1 || s->m_state == 4) {
        cur = s->m_prev;
    } else {
        cur = s->m_page;
    }
    func_800A22F8(2);
    if (!e || !e->m_count) {
        return;
    }
    m = e->m_widgets[e->m_focus];
    if ((m->m_flags & 0xF) != 1) {
        return;
    }
    s->m_pageSound = m->m_sounds[4];
    s->m_backSound = m->m_sounds[6];
    WidgetControlsPress(m, cur, e, 1);
    p = Find21(&s->m_vars, gCurALSelectName);
    Use21(&s->m_vars, p);
    *p = WidgetSelected(m);
    p = Find21(&s->m_vars, gCurALUnSelectName);
    Use21(&s->m_vars, p);
    *p = WidgetUnselected(m);
    s->m_flags &= ~0x100;
    if (m->m_scripts) {
        for (i = 0; i < m->m_scriptCount; i++) {
            ScriptEval(&m->m_scripts[i]);
        }
    }
    {
        SceneAction *h = 0;

        FindFn21(s->m_bindings, m->m_name, &h);
        if (h && h->m_fn) {
            h->m_fn(s, 2, m);
        }
    }
    if (m->m_action != -1 && m->m_action != 4) {
        ScenePlaySound(s, 2, m->m_sounds[2]);
    }
    switch (m->m_action) {
    case 0:
        if (!cur->m_30_0) {
            strcpy((char *)cur->m_caller, m->m_name);
        } else {
            strcpy((char *)cur->m_caller, WidgetSelectedName(m, cur));
        }
        if (((WidgetPage *)m)->m_suffix) {
            char buf[0x40];

            for (i = 0; i < strlen((char *)cur->m_caller); i++) {
                if (cur->m_caller[i] == '_') {
                    break;
                }
            }
            sprintf(buf, D_800C4E0C, ((WidgetPage *)m)->m_page, cur->m_caller + i + 1);
            SceneOpenPage(s, buf, ((WidgetPage *)m)->m_replace);
        } else {
            SceneOpenPage(s, ((WidgetPage *)m)->m_page, ((WidgetPage *)m)->m_replace);
        }
        break;
    case 1:
        PageGroupShow(cur, ((WidgetSet *)m)->m_4C, 1, 0, 1, -1, 1);
        PageRunRules(cur, 8);
        cur->m_groups[((WidgetSet *)m)->m_48].m_value = ((WidgetSet *)m)->m_48;
        PageGroupShow(cur, ((WidgetSet *)m)->m_4C, 0, 0, 1, -1, 1);
        ScenePlaySound(s, 5, m->m_sounds[5]);
        break;
    case 2:
        SceneBack(s, ((WidgetBack *)m)->m_count);
        break;
    case 3:
        s->m_flags |= 4;
        break;
    }
}

void SceneBackKey(Scene *s, WidgetList *e) {
    ScenePage *cur;
    Widget *m;
    int *p;

    if (s->m_state == 1 || s->m_state == 4) {
        cur = s->m_prev;
    } else {
        cur = s->m_page;
    }
    if (!e || !e->m_count || !(m = e->m_widgets[e->m_focus])) {
        return;
    }
    if (s->m_depth >= 2) {
        ScenePlaySound(s, 3, m->m_sounds[3]);
    }
    p = Find21(&s->m_vars, gCurALSelectName);
    Use21(&s->m_vars, p);
    *p = WidgetSelected(m);
    p = Find21(&s->m_vars, gCurALUnSelectName);
    Use21(&s->m_vars, p);
    *p = WidgetUnselected(m);
    switch (m->m_action) {
    case -1:
    case 0:
    case 2:
    case 3:
        SceneBackOne(s);
        if (!cur->m_30_0) {
            strcpy((char *)cur->m_caller, m->m_name);
        } else {
            strcpy((char *)cur->m_caller, WidgetSelectedName(m, cur));
        }
        break;
    case 1:
        break;
    }
}

// The word after its jump table, the end of this file's .rodata
extern "C" const int D_800B73DC __attribute__((section(".rodata"))) = 0;
