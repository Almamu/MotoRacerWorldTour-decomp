#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "stdarg.h"
#include "langimg/display.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "langimg/timer.h"
#include "langimg/vrm.h"
#include "langimg/sfx.h"

/* The module runner's file (docs/source_files.md): what runs the modules
 * (module.h), from ModuleRunnerInit (the old chunk_24's tail) to
 * ModuleRunnerAcquire, the file's static initializer: the list of modules,
 * their messages and each frame (ModuleRunnerFrame); written as plain
 * functions on structs (docs/matching/issue-27-langimg-chunk26.md). */

// An int that starts at 0: ModuleRunnerSetSlots' new[] of them (a vector new with a
// constructor, so the count is kept before them)
struct Zero26 {
    int m_00;

    Zero26() {
        m_00 = 0;
    }
};

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
// The display's (its vtable is m_vt)
#define VCALLD(o, i) (((int (*)(void *))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta))
#define VCALLV(o, i) \
    (((void (*)(void *))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALLV1(o, i, a) \
    (((void (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

ModuleRunner *ModuleRunnerInit(ModuleRunner *o) {
    ModuleMsg *t = o->m_msgs;
    int i = 7;

    do {
        ModuleMsgInit(t);
        t++;
    } while (--i != -1);
    ModuleSlotsInit(&o->m_slots);
    o->m_frameTime = -1;
    o->m_lastTime = -1;
    o->m_time = -1;
    o->m_startTime = -1;
    o->m_nextId = 0;
    o->m_list = 0;
    o->m_frames = 0;
    return o;
}

void ModuleRunnerDelete(ModuleRunner *o, int flags) {
    ModuleRunnerRemoveKind(o, 0x13);
    ModuleSlotsDelete(&o->m_slots, 2);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

/* The timer ticked, and the frame's time and the first kept. */
void ModuleRunnerTick(ModuleRunner *o, int a) {
    int t;

    if (a) {
        TimerStart((Timer *)&gTimerSmall);
    } else {
        TimerUpdate((Timer *)&gTimerSmall);
    }
    t = o->m_time;
    o->m_lastTime = t;
    o->m_time = gTimerNow.m_t;
    if (t == -1) {
        o->m_lastTime = o->m_time;
    }
    o->m_frameTime = o->m_time - o->m_lastTime;
    if (o->m_startTime == -1) {
        o->m_startTime = o->m_time;
    }
}

ModuleMsg *ModuleMsgInit(ModuleMsg *t) {
    t->m_24 = 0;
    t->m_free = 1;
    return t;
}

/* The first free item of eight, set up: its values by its kind follow. */
ModuleMsg *ModuleRunnerPost(ModuleMsg *p, int a, int b, int kind, ...) {
    ModuleMsg *t = 0;
    va_list ap;
    int i = 0;
    int x;

    while (!t) {
        if (i >= 8) {
            break;
        }
        if (p->m_free == 1) {
            t = p;
        }
        p++;
        i++;
    }
    va_start(ap, kind);
    if (t) {
        t->m_free = 0;
        t->m_what = kind;
        t->m_delay = b;
        t->m_pass = a;
        t->m_postTime = gTimerNow.m_t;
        switch (kind) {
        case 0:
            break;
        case 1:
            t->m_module = (CModule *)va_arg(ap, int);
            break;
        case 2:
            t->m_kind = va_arg(ap, int);
            t->m_subKind = va_arg(ap, int);
            t->m_arg = (int *)va_arg(ap, int);
            t->m_24 = va_arg(ap, int);
            break;
        case 3:
        case 4:
        case 5:
            t->m_module = (CModule *)va_arg(ap, int);
            t->m_arg = (int *)va_arg(ap, int);
            break;
        case 8:
            t->m_slotsOwner = (ModuleSlotsOwner *)va_arg(ap, int);
            t->m_2C = 0;
            if (t->m_slotsOwner) {
                int *q = t->m_30;

            more:
                x = va_arg(ap, int);
                if (x) {
                    *(int *)((char *)q + (t->m_2C++ << 2)) = x;
                    goto more;
                }
            }
            break;
        }
    }
    return t;
}

// The word after its jump table, the end of this file's .rodata

// The pass counter and the made count are in each other's saved registers
// unless three of the made count's uses are in do { } while (0)s: each is a
// loop level for global alloc's priorities (tools/regprio.py), which then puts
// the made count first, with the counters declared and reset made first. The
// owner's vtable call after the pass loop: its object and entry read two
// do { } while (0)s deeper, so their references weigh more than the delta's and
// local alloc gives the object $a0 (tools/localalloc_trace.py; group D11b).

/* The messages run, pass by pass, until none is left in a pass; then the
 * values' lists told. */
int ModuleRunnerRunMessages(ModuleRunner *o) {
    int made = 0;
    int gone = 0;
    int pass = 0;
    int i = 0;

    do {
        int all;

        do {
            for (i = 0; i < 8; i++) {
                ModuleMsg *m = &((ModuleMsg *)o)[i];

                if (m->m_free || m->m_pass != pass) {
                    continue;
                }
                if (m->m_delay != -1 && m->m_postTime + m->m_delay < gTimerNow.m_t) {
                    continue;
                }
                switch (m->m_what) {
                case 0:
                    break;
                case 8:
                    ModuleRunnerSetSlotsV(o, m->m_slotsOwner, m->m_2C, m->m_30);
                    break;
                case 1: {
                    int k = -1;

                    if (o->m_slots.m_00) {
                        ModuleSlots *a = &o->m_slots;
                        CModule *x = m->m_module;
                        int j;

                        for (j = 0; j < a->m_count; j++) {
                            if (x == ((CModule **)a->m_modules)[j]) {
                                k = j;
                                break;
                            }
                        }
                        if (k != -1) {
                            VCALLV(x, 6);
                            m->m_what = 7;
                            m->m_module = 0;
                        }
                    }
                    if (m->m_module) {
                        CModuleClearDisplay(m->m_module);
                        VCALLV(m->m_module, 6);
                        ModuleRunnerRemove(o, m->m_module);
                    }
                    break;
                }
                case 2: {
                    CModule *x;
                    int k;

                    switch (m->m_kind) {
                    case 0x10:
                        x = CModuleMr3Init((CModuleMr3 *)__builtin_new(0xD0C));
                        break;
                    case 0x11:
                        x = CModuleMenuInit((CModuleMenu *)__builtin_new(0xD4));
                        break;
                    case 0x12:
                        x = CModuleGameMenuInit((CModuleGameMenu *)__builtin_new(0x174));
                        break;
                    }
                    k = -1;
                    if (o->m_slots.m_00) {
                        ModuleSlots *a = &o->m_slots;
                        int c = m->m_kind;
                        int j;

                        for (j = 0; j < a->m_count; j++) {
                            if (c == ((int *)a->m_kinds)[j]) {
                                k = j;
                                break;
                            }
                        }
                        if (k >= 0) {
                            if (VCALL1(x, 2, (int)m->m_arg)) {
                                o->m_slots.m_modules[k] = (int)x;
                                x = 0;
                                o->m_slots.m_args[k] = (int)m->m_arg;
                                o->m_slots.m_passes[k] = m->m_pass;
                                o->m_slots.m_14[k] = m->m_24;
                                m->m_what = 6;
                            } else {
                                o->m_slots.m_count--;
                                if (!x) {
                                    break;
                                }
                                VCALLV1(x, 1, 3);
                                x = 0;
                            }
                        }
                    }
                    if (x) {
                        if (VCALL1(x, 2, (int)m->m_arg)) {
                            if (ModuleRunnerAdd((ModuleRunner *)&gModuleRunnerS, x, m->m_subKind,
                                                -1, (int)m->m_arg)) {
                                if (CModuleSetDisplay(x, *m->m_arg)) {
                                    x->m_00 = m->m_24 | 0x80;
                                } else {
                                    ModuleRunnerRemove(o, x);
                                    x = 0;
                                }
                            } else {
                                VCALLV1(x, 1, 3);
                                x = 0;
                            }
                        } else {
                            VCALLV(x, 7);
                        }
                    }
                    break;
                }
                case 6:
                    do {
                        made++;
                    } while (0);
                    m->m_what = 0;
                    break;
                case 7:
                    gone++;
                    m->m_what = 0;
                    break;
                case 3:
                    CModuleSetDisplay(m->m_module, (int)m->m_arg);
                    break;
                case 4:
                    m->m_module->m_sub = (int)m->m_arg;
                    break;
                case 5:
                    m->m_module->m_life = (int)m->m_arg;
                    break;
                }
                if ((u32)(m->m_what - 6) >= 2) {
                    m->m_free = 1;
                }
            }
            {
                ModuleSlotsOwner *l = o->m_slots.m_00;
                int ok = 1;

                if (l) {
                    if (made == o->m_slots.m_count) {
                        if (VCALL(l, 1)) {
                            made = 0;
                            pass = 0;
                            for (; pass < 5; pass++) {
                                for (i = 0; i < o->m_slots.m_count; i++) {
                                    if (o->m_slots.m_passes[i] == pass) {
                                        CModule *x = (CModule *)o->m_slots.m_modules[i];

                                        if (ok && ModuleRunnerAdd((ModuleRunner *)&gModuleRunnerS,
                                                                  x, o->m_slots.m_passes[i], -1,
                                                                  o->m_slots.m_args[i])) {
                                            made++;
                                            if (CModuleSetDisplay(x,
                                                                  *(int *)o->m_slots.m_args[i])) {
                                                x->m_00 = o->m_slots.m_14[i] | 0x80;
                                            } else {
                                                ModuleRunnerRemove(o, x);
                                            }
                                        } else if (x) {
                                            VCALLV1(x, 1, 3);
                                        }
                                    }
                                }
                            }
                            do {
                                if (made == o->m_slots.m_count) {
                                    ModuleSlotsOwner *q;
                                    VtEntry *e;

                                    do {
                                        do {
                                            q = o->m_slots.m_00;
                                            e = &q->m_vtable[2];
                                        } while (0);
                                    } while (0);
                                    e->m_func((char *)q + e->m_delta);
                                }
                            } while (0);
                            do {
                                made = 0;
                            } while (0);
                        }
                    } else if (gone == o->m_slots.m_count) {
                        if (VCALL(l, 3)) {
                            for (i = 0; i < o->m_slots.m_count; i++) {
                                CModuleClearDisplay((CModule *)o->m_slots.m_modules[i]);
                                VCALLV((CModule *)o->m_slots.m_modules[i], 6);
                                ModuleRunnerRemove(o, (CModule *)o->m_slots.m_modules[i]);
                            }
                            gone = 0;
                            VCALL(o->m_slots.m_00, 4);
                            ModuleRunnerSetSlots(o, 0);
                        }
                    }
                }
            }
            for (all = 1, i = 0; all; i++) {
                ModuleMsg *m;

                if (i >= 8) {
                    break;
                }
                m = &((ModuleMsg *)o)[i];
                all &= m->m_free || m->m_pass != pass;
            }
            i = 0;
        } while (!all);
        pass++;
    } while (pass < 5);
    return 1;
}

extern "C" {
extern u8 D_800CAE84; // cleared every frame, read nowhere
}

/* A frame of the named objects: those of the list whose time is up taken out; for every object
 * (gModuleList) its value at 0x64 from InputPoll while bit 2 is set; bit 3 moved to the
 * highest-numbered (0x5C) with bit 4; each other object with bit 3 tested against each one
 * (InputNoneHeld), bit 2 then copied from bit 5 and every bit 4 cleared, the object's bit 2
 * handled (InputReleaseAll) and cleared; the virtual call at 5 of those with bit 0 (bit 7
 * cleared); then the display (gDisplayTable's holder 0's) given the objects from the list's last. The
 * flags' tests are signed 1-bit fields compared with 0 (sll, bgez); written as truth values,
 * GCC tests them with andi. */
int ModuleRunnerFrame(ModuleRunner *o) {
    int i;
    ModuleNode *n;
    ModuleNode *all;
    CModule *x;
    CModule *best;
    int more;

    gModuleAdding = 0;
    D_800CAE84 = 0;
    for (i = 0; i < 1; i++) {
        if (gDisplayTable.m_items[i]) {
            gDisplayTable.m_items[i]->m_14 = 0;
        }
    }
    ModuleRunnerRunMessages(o);
    ModuleRunnerTick(o, 0);
    CanimClocksUpdate();
    if (o->m_list) {
        // A node variable of its own: through n, used by the later loops too, the node and the
        // -1 took each other's saved registers.
        ModuleNode *l = o->m_list;

        do {
            x = l->m_obj;
            if (x->m_life != -1 && o->m_time - x->m_start >= x->m_life) {
                CModuleClearDisplay(x);
                ModuleRunnerRemove(o, x);
            }
        } while ((l = l->m_next));
    }
    all = gModuleList;
    if (all) {
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                gModuleAdding = x;
                if (x->m_f.m_input < 0 && x->m_60) {
                    x->m_64 = InputPoll(x->m_60, x);
                } else {
                    x->m_64 = 0;
                }
                gModuleAdding = 0;
            }
        } while ((n = n->m_next));
        best = 0;
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                if (x->m_f.m_inputAsked < 0 && (!best || best->m_id < x->m_id)) {
                    best = x;
                }
                x->m_f.m_inputLatest = 0;
            }
        } while ((n = n->m_next));
        if (best) {
            best->m_f.m_inputLatest = 1;
        }
        more = 1; // never cleared, but tested at the end of each pass as the original does
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                ModuleNode *m;

                gModuleAdding = x;
                m = all;
                do {
                    CModule *y = m ? m->m_obj : 0;

                    if (y != x && y->m_f.m_inputLatest < 0) {
                        if (InputNoneHeld()) {
                            ModuleNode *k;

                            y->m_f.m_input = y->m_f.m_inputOn;
                            k = all;
                            do {
                                (k ? k->m_obj : 0)->m_f.m_inputAsked = 0;
                            } while ((k = k->m_next));
                            gModuleNextId = 0;
                        }
                        if (x->m_f.m_input < 0) {
                            InputReleaseAll(x->m_60, x);
                            x->m_f.m_input = 0;
                        }
                    }
                } while ((m = m->m_next));
                gModuleAdding = 0;
            }
            if (!more) {
                break;
            }
        } while ((n = n->m_next));
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                int b;

                gModuleAdding = x;
                b = x->m_f.m_active; // read into a local: andi, negu, beqz
                if (b) {
                    VCALL(x, 5);
                    x->m_f.m_b7 = 0;
                }
                gModuleAdding = 0;
            }
        } while ((n = n->m_next));
    }
    i = 0;
    SfxUpdate();
    {
        ModuleNode *last = ModuleRunnerLast(o);
        DisplayHolder *sc = gDisplayTable.m_items[i];

        if (sc) {
            Display *v = sc->m_display;

            gDisplay = v;
            if (v && v->m_1C) {
                ModuleNode *k = last;
                int r = 0;

                VCALLD(v, 5);
                for (; k; k = k->m_prev) {
                    x = k->m_obj;
                    gModuleAdding = x;
                    if (x->m_display == i && !v->m_04 && x->m_f.m_visible < 0) {
                        r = VCALL(x, 4);
                    }
                }
                VCALLD(v, 6);
                if (r) {
                    VCALLD(v, 7);
                }
                v->m_20 = 0;
                VCALLD(v, 8);
            }
            FrameEndHook(0);
        }
    }
    o->m_frames++;
    return 1;
}

/* An object added to the list, before the first of its sub-kind or
 * higher. */
int ModuleRunnerAdd(ModuleRunner *o, CModule *x, int sub, int s, int a) {
    int r;

    gModuleAdding = x;
    r = ModuleRunnerStart(o, x, s, a);
    if (r) {
        int found = 0;
        int head;
        ModuleNode *n;
        ModuleNode *m;
        ModuleNode *first;
        ModuleNode *prev;

        if (sub == 5) {
            sub = 4;
        }
        x->m_sub = sub;
        n = o->m_list;
        head = 0;
        first = n;
        if (n) {
            while (!found && n) {
                if (n->m_obj->m_sub >= sub) {
                    found = 1;
                    if (n == first) {
                        head = 1;
                    }
                } else {
                    prev = n;
                    n = n->m_next;
                }
            }
            if (found) {
                m = (ModuleNode *)__builtin_new(sizeof(ModuleNode));
                if (m) {
                    ModuleNode *p;

                    m->m_obj = x;
                    p = n->m_prev;
                    m->m_next = n;
                    m->m_prev = p;
                    if (p) {
                        p->m_next = m;
                    }
                    n->m_prev = m;
                    if (head) {
                        o->m_list = m;
                    }
                }
            } else {
                m = (ModuleNode *)__builtin_new(sizeof(ModuleNode));
                if (m) {
                    m->m_obj = x;
                    m->m_prev = prev;
                    m->m_next = 0;
                    prev->m_next = m;
                } else {
                    r = 0;
                }
            }
        } else {
            m = (ModuleNode *)__builtin_new(sizeof(ModuleNode));
            if (m) {
                o->m_list = m;
                m->m_obj = x;
                m->m_prev = 0;
                m->m_next = 0;
            } else {
                r = 0;
            }
        }
    }
    gModuleAdding = 0;
    return r;
}

/* The first in the list of a kind (0x13: any) and a sub-kind (5: any). */
CModule *ModuleRunnerFind(ModuleRunner *o, int kind, int sub) {
    CModule *r = 0;
    ModuleNode *n = o->m_list;

    while (n && !r) {
        CModule *x = n->m_obj;

        if ((kind == 0x13 || x->m_kind == kind) && (sub == 5 || x->m_sub == sub)) {
            r = x;
        } else {
            n = n->m_next;
        }
    }
    return r;
}

/* The last in the list. */
ModuleNode *ModuleRunnerLast(ModuleRunner *o) {
    ModuleNode *n = o->m_list;

    if (n) {
        while (n->m_next) {
            n = n->m_next;
        }
    }
    return n;
}

/* An object taken out of the list and deleted. */
int ModuleRunnerRemove(ModuleRunner *o, CModule *x) {
    ModuleNode *n = o->m_list;

    if (x && n) {
        if (x == n->m_obj) {
            ModuleNode *next = n->m_next;

            o->m_list = next;
            if (next) {
                next->m_prev = 0;
            }
        } else {
            int found = 0;

            n = n->m_next;
            while (!found && n) {
                ModuleNode *next = n->m_next;

                if (x == n->m_obj) {
                    ModuleNode *prev = n->m_prev;

                    found = 1;
                    if (prev) {
                        prev->m_next = next;
                    }
                    if (next) {
                        next->m_prev = prev;
                    }
                } else {
                    n = next;
                }
            }
        }
        n->m_obj = 0;
        VCALLV(x, 7);
        if (n) {
            __builtin_delete(n);
        }
        if (x) {
            VCALLV1(x, 1, 3);
        }
    }
    return 1;
}

/* The list's objects of a kind (0x13: all) stopped and deleted. */
int ModuleRunnerRemoveKind(ModuleRunner *o, int kind) {
    ModuleNode *n = o->m_list;

    while (n) {
        ModuleNode *next = n->m_next;

        if (kind == 0x13 || n->m_obj->m_kind == kind) {
            CModuleClearDisplay(n->m_obj);
            VCALLV(n->m_obj, 6);
            ModuleRunnerRemove(o, n->m_obj);
        }
        n = next;
    }
    o->m_list = 0;
    return 1;
}

int ModuleRunnerStart(ModuleRunner *o, CModule *x, int s, int a) {
    int r = 0;

    if (x) {
        r = VCALL1(x, 3, a);
        if (!r) {
            VCALLV(x, 6);
            x = 0;
        }
        if (s != -1) {
            x->m_life = s;
        }
    }
    return r;
}

ModuleSlots *ModuleSlotsInit(ModuleSlots *a) {
    a->m_00 = 0;
    a->m_kinds = 0;
    a->m_modules = 0;
    a->m_args = 0;
    a->m_passes = 0;
    a->m_14 = 0;
    a->m_count = 0;
    return a;
}

void ModuleSlotsDelete(ModuleSlots *a, int f) {
    if (a->m_kinds) {
        __builtin_vec_delete(a->m_kinds);
        a->m_kinds = 0;
    }
    if (a->m_modules) {
        __builtin_vec_delete(a->m_modules);
        a->m_modules = 0;
    }
    if (a->m_args) {
        __builtin_vec_delete(a->m_args);
        a->m_args = 0;
    }
    if (a->m_passes) {
        __builtin_vec_delete(a->m_passes);
        a->m_passes = 0;
    }
    if (a->m_14) {
        __builtin_vec_delete(a->m_14);
        a->m_14 = 0;
    }
    a->m_count = 0;
    if (f & 1) {
        __builtin_delete(a);
    }
}

/* The arguments up to a 0 (and it) passed on as an array. */
void ModuleRunnerSetSlots(ModuleRunner *o, ModuleSlotsOwner *first, ...) {
    int rest[8];
    int n;
    int v;
    int *p;
    va_list ap;

    if (!first) {
        ModuleRunnerSetSlotsV(o, 0, 0, 0);
        return;
    }
    va_start(ap, first);
    n = 0;
    p = rest;
    do {
        v = va_arg(ap, int);
        n++;
        *p++ = v;
    } while (v);
    ModuleRunnerSetSlotsV(o, first, n, rest);
}

/* The values' arrays freed (no lists) or made for n values. */
void ModuleRunnerSetSlotsV(ModuleRunner *o, ModuleSlotsOwner *first, int n, int *rest) {
    o->m_slots.m_00 = first;
    if (!first) {
        if (o->m_slots.m_kinds) {
            __builtin_vec_delete(o->m_slots.m_kinds);
            o->m_slots.m_kinds = 0;
        }
        if (o->m_slots.m_modules) {
            __builtin_vec_delete(o->m_slots.m_modules);
            o->m_slots.m_modules = 0;
        }
        if (o->m_slots.m_args) {
            __builtin_vec_delete(o->m_slots.m_args);
            o->m_slots.m_args = 0;
        }
        if (o->m_slots.m_passes) {
            __builtin_vec_delete(o->m_slots.m_passes);
            o->m_slots.m_passes = 0;
        }
        if (o->m_slots.m_14) {
            __builtin_vec_delete(o->m_slots.m_14);
            o->m_slots.m_14 = 0;
        }
        o->m_slots.m_count = 0;
    } else {
        int sz = n * 4;
        int i;
        int *q;

        o->m_slots.m_kinds = (int *)__builtin_vec_new(sz);
        o->m_slots.m_modules = (int *)__builtin_vec_new(sz);
        memset(o->m_slots.m_modules, 0, sz);
        o->m_slots.m_args = (int *)__builtin_vec_new(sz);
        memset(o->m_slots.m_args, 0, sz);
        o->m_slots.m_passes = (int *)__builtin_vec_new(sz);
        memset(o->m_slots.m_passes, 0, sz);
        q = (int *)new Zero26[n];
        o->m_slots.m_14 = q;
        memset(q, 0, sz);
        o->m_slots.m_00->m_count = n;
        o->m_slots.m_00->m_args = o->m_slots.m_args;
        o->m_slots.m_00->m_modules = o->m_slots.m_modules;
        o->m_slots.m_count = n;
        for (i = 0; i < n; i++) {
            o->m_slots.m_kinds[i] = rest[i];
        }
    }
}

void ModuleRunnerRelease(void) {
    if (--gModuleRunnerUsers == 0) {
        ModuleRunnerDelete((ModuleRunner *)&gModuleRunnerS, 2);
    }
}

void ModuleRunnerAcquire(void) {
    if (++gModuleRunnerUsers == 1) {
        ModuleRunnerInit((ModuleRunner *)&gModuleRunnerS);
    }
}

/* The module runner's .sbss (0x800CABC0-0x800CAE90; docs/data_map.md, ".bss"),
 * after ModuleRunnerAcquire, the file's static initializer, whose users count is
 * gModuleRunnerUsers; under names of their own so the order is theirs.
 * gModuleRunner is 0x2B8 bytes: the names other chunks read three of its
 * fields by (m_nextId, m_time, m_list) are second
 * names. 8 bytes nothing reads follow it. */
extern "C" {
ModuleRunner gModuleRunner_def asm("gModuleRunner");
int D_800CAE78_def[2] asm("D_800CAE78");
CModule *gModuleAdding_def asm("gModuleAdding");
u8 D_800CAE84_def asm("D_800CAE84");
int gModuleRunnerUsers_def asm("gModuleRunnerUsers");
}
__asm__(".globl gModuleNextId, gModuleTime, gModuleList");
SECOND_NAME("gModuleNextId", "gModuleRunner + 0x2A0");
SECOND_NAME("gModuleTime", "gModuleRunner + 0x2AC");
SECOND_NAME("gModuleList", "gModuleRunner + 0x2B4");
