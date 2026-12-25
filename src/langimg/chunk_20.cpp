#include "common.h"
#include "langimg/script.h"
#include "langimg/strutil.h"
#include "langimg/menu.h"
#include "langimg/frustum.h"
#include "langimg/vrm.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-21-langimg-chunk20.md). */

extern "C" {

void *memcpy(void *d, const void *s, unsigned int n);
// memcpy as SceneBegin calls it: declared void (as the original's
// prototype must have been), its result unused
void memcpy20(void *d, const void *s, unsigned int n) asm("memcpy");
int atoi(const char *s);
}

static inline void func_800394D8_find(SceneBindings *t, const char *name, SceneAction **f) {
    int j;

    for (j = 0; j < t->m_actionCount; j++) {
        if (!stricmp(t->m_actions[j].m_name, name)) {
            *f = &t->m_actions[j];
            break;
        }
    }
}

/* The group's cursor moved back to the previous menu that can be chosen (as its mode says at
 * the start); the old menu's handler called with 1, the new one's with 0. Matched in group 3ai
 * by porting chunk_19's WidgetListFocusNext (the cursor moved on): the slot's flags read into a local,
 * the state a short, the old menu unchosen before the cursor's copy, the table read once for the
 * new menu's name. */
static inline ScenePage *View20Of(Scene *s) {
    ScenePage *x;

    if (s->m_state == 1 || s->m_state == 4) {
        x = s->m_prev;
    } else {
        x = s->m_page;
    }
    return x;
}

void WidgetListFocusPrev(WidgetList *p, Scene *s) {
    ScenePage *x = View20Of(s);
    int done = 0;
    int n = 0;
    short start = p->m_focus;
    SceneAction *f;

    if (!p->m_count) {
        return;
    }
    for (;;) {
        if (p->m_wrap != -1) {
            p->m_focus--;
        }
        if (p->m_focus < 0) {
            switch (p->m_wrap) {
            case 0:
                p->m_focus = p->m_count - 1;
                break;
            case 1:
                p->m_focus = 0;
                done = 1;
                break;
            case 2:
                p->m_focus = 0;
                break;
            }
        }
        if (p->m_count < n) {
            done = 1;
        }
        if (done) {
            break;
        }
        Cobjet *e = p->m_widgets[p->m_focus]->m_object;
        int fl = e->m_flags;
        short v;

        if (fl & 1) {
            v = 0;
        } else {
            v = *e->m_lods;
        }
        n++;
        if (p->m_widgets[p->m_focus]->m_flags & 0xF && (fl & 2 || v == -1)) {
            break;
        }
    }
    if (!done) {
        Widget **items;
        short cur;

        ScenePlaySound(s, 7, p->m_widgets[p->m_focus]->m_sounds[7]);
        f = 0;
        func_800394D8_find(s->m_bindings, p->m_widgets[start]->m_name, &f);
        if (f && f->m_fn) {
            f->m_fn(s, 1, p->m_widgets[start]);
        }
        if (start != p->m_focus) {
            WidgetSelectInit(p->m_widgets[start], 1);
        }
        cur = p->m_focus;
        p->m_focus = start;
        WidgetControlsLeave(p->m_widgets[start], x, p, -1);
        p->m_focus = cur;
        items = p->m_widgets;
        f = 0;
        func_800394D8_find(s->m_bindings, items[cur]->m_name, &f);
        if (f && f->m_fn) {
            f->m_fn(s, 0, p->m_widgets[p->m_focus]);
        }
        if (start != p->m_focus) {
            WidgetSelectInit(p->m_widgets[p->m_focus], 0);
        }
        WidgetControlsFocus(p->m_widgets[p->m_focus], x, p, -1, 0);
    }
    if (p->m_widgets[p->m_focus]->m_action == 4) {
        WidgetStepperDown((WidgetStepper *)p->m_widgets[p->m_focus], s, p->m_wrap);
    }
}

void WidgetListShow(WidgetList *p, ScenePage *s, int a, int b, int c, int d, int e) {
    int i;

    if ((p->m_flags & 0x800) && !e) {
        return;
    }
    if (!c && d != -1) {
        p->m_focus = d;
    }
    for (i = 0; i < p->m_count; i++) {
        Widget *o;

        if (p->m_widgets[i]->m_action == 5) {
            WidgetTextSelect((WidgetText *)p->m_widgets[i],
                             ((WidgetText *)p->m_widgets[i])->m_saved, s->m_scene, 0);
        }
        o = p->m_widgets[i];
        if (o->m_action == 4) {
            SceneAction *f = 0;

            func_800394D8_find(s->m_scene->m_bindings, ((WidgetStepper *)o)->m_fn, &f);
            if (f && f->m_fn) {
                f->m_fn(s->m_scene, 3, o);
            }
        }
        if (i == p->m_focus && !b) {
            if (a == 0 || a == 3) {
                WidgetSelectInit(p->m_widgets[i], 0);
                WidgetControlsFocus(p->m_widgets[i], s, p, 0, 0);
            }
        } else if (a == 1 || a == 3) {
            short cur = p->m_focus;

            p->m_focus = i;
            WidgetSelectInit(p->m_widgets[i], 1);
            WidgetControlsLeave(p->m_widgets[i], s, p, 0);
            p->m_focus = cur;
        }
    }
    if (!e) {
        p->m_flags |= 0x800;
    }
}

void PageShowSteppers(ScenePage *s, Scene *a) {
    int i;
    int j;

    for (i = 0; i < (((int)(PAGE_WORD_2C(s) << 2) >> 30) + 1) * 3; i++) {
        for (j = 0; j < s->m_groups[i].m_count; j++) {
            if (s->m_groups[i].m_lists) {
                WidgetListShowSteppers(&s->m_groups[i].m_lists[j], a);
            }
        }
    }
}

CobjetText *PageObjectText(ScenePage *s, const char *name) {
    CobjetText *r = 0;

    if (name) {
        Cobjet *e = CobjetListFind(s->m_objects, name, -1);

        if (e->m_flags & 0x40) {
            if (e->m_flags & 1) {
                r = ((Cobjet2dVFonts *)e)->m_text;
            } else {
                r = ((CobjetVFonts *)e)->m_text;
            }
        }
    }
    return r;
}

void PageRuleRotate(ScenePage *s, PageRule *d, Cobjet *x) {
    int v;

    if (s) {
        SceneList *l = PageFindList(s, (char *)d->m_arg);
        int k = ScriptEval(d->m_value);

        if (!(l->m_24 & 0x3000000)) {
            v = ((int *)l->m_data)[k];
        } else {
            v = atoi((char *)l->m_data + k * 32);
        }
    } else if (d->m_arg[0]) {
        v = atoi((char *)d->m_arg);
    } else {
        v = ScriptEval(d->m_value);
    }
    v = (v << 12) / 360;
    if (d->m_sub == 9) {
        CobjetRotateX(x, v);
    } else if (d->m_sub == 10) {
        CobjetRotateY(x, v);
    } else {
        CobjetRotateZ(x, v);
    }
}

// An entry's picture: by the scene's bits 24-25, the one at 0x10 (flags f & 0x41) or at 0x58 (g, its flag
// 0x40), else unset. The caller takes both from the flags before its switch (the original's andi before the
// first case test; tested here as f & 0x40, it's four instructions short).
static inline CobjetText *PicOf20(ScenePage *s, Cobjet *e, u32 f, u32 g) {
    CobjetText *t;

    if ((int)(PAGE_WORD_2C(s) << 6) >> 30) {
        if (f & 0x41) {
            t = ((Cobjet2dVFonts *)e)->m_text;
        }
    } else if (g) {
        t = ((CobjetVFonts *)e)->m_text;
    }
    return t;
}

// A variable's value by its name
static inline int *VarFind20(ScriptVars *v, const char *name) {
    int j;
    int *p = 0;

    for (j = 0; j < v->m_count; j++) {
        if (v->m_slots[j].m_name && !stricmp(name, v->m_slots[j].m_name)) {
            p = &v->m_values[j];
            break;
        }
    }
    return p;
}

// The variable a value of the scene's variables is at
static inline ScriptSlot *VarOf20(ScriptVars *v, int *p) {
    ScriptSlot *r = 0;

    if (p >= v->m_values && p < v->m_values + v->m_count) {
        r = &v->m_slots[p - v->m_values];
    }
    return r;
}

// The scene's rules for event a: each whose condition holds sets an entry's flags, picture or value, an
// object's fields, a variable, or starts a sequence
void PageRunRules(ScenePage *s, int a) {
    int i;

    if (s->m_rules) {
        for (i = 0; i < s->m_ruleCount; i++) {
            PageRule *d = &s->m_rules[i];

            if (d->m_phase != a || (d->m_cond && !ScriptEval(d->m_cond))) {
                continue;
            }
            switch (d->m_kind) {
            case 0: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));

                switch (d->m_sub) {
                case 0:
                    e->m_lods[0] = -1;
                    e->m_flags = (e->m_flags | 2) & ~0x2000000;
                    break;
                case 3:
                    e->m_flags &= ~2;
                    break;
                case 4:
                    e->m_flags |= 2;
                    break;
                case 5:
                    if (ScriptEval(s->m_rules[i].m_value)) {
                        e->m_flags |= 2;
                    } else {
                        e->m_flags &= ~2;
                    }
                    break;
                case 9:
                    PageRuleRotate(0, d, e);
                    break;
                case 10:
                    PageRuleRotate(0, d, e);
                    break;
                case 11:
                    PageRuleRotate(0, d, e);
                    break;
                }
                break;
            }
            case 1: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));

                switch (d->m_sub) {
                case 0:
                    PageFindList(s, (char *)d->m_arg);
                    ScriptEval(d->m_value);
                    e->m_lods[0] = -1;
                    e->m_flags = (e->m_flags | 2) & ~0x2000000;
                    break;
                case 3:
                    e->m_flags &= ~2;
                    break;
                case 4:
                    e->m_flags |= 2;
                    break;
                case 9:
                case 10:
                case 11:
                    PageRuleRotate(s, d, e);
                    break;
                }
                break;
            }
            case 2:
                if (d->m_sub == 1) {
                    PageEvent *el = PageFindEventSeq(s, (char *)d->m_arg);

                    if (el) {
                        SeqStart(el->m_seq, el->m_cont, el->m_back, -1);
                    }
                }
                break;
            case 3:
                if (d->m_sub == 1) {
                    SceneList *l = PageFindList(s, (char *)d->m_arg);
                    PageEvent *el =
                        PageFindEventSeq(s, (char *)l->m_data + ScriptEval(d->m_value) * 32);

                    if (el) {
                        SeqStart(el->m_seq, el->m_cont, el->m_back, -1);
                    }
                }
                break;
            case 4: {
                Widget *o = PageFindWidget(s, d->m_object);

                switch (d->m_sub) {
                case 0:
                    break;
                case 2: {
                    int *p = VarFind20(&s->m_scene->m_vars, (char *)d->m_arg);

                    VarOf20(&s->m_scene->m_vars, p)->m_set = 1;
                    *p = WidgetSelected(o);
                    break;
                }
                case 3:
                    *(u32 *)o &= 0xFFF0FFFF;
                    break;
                case 4:
                    *(u32 *)o = (*(u32 *)o & 0xFFF0FFFF) | 0x10000;
                    break;
                case 6:
                    *(u32 *)o = (*(u32 *)o & 0xFFCFFFFF) | 0x100000;
                    break;
                case 7:
                    *(u32 *)o &= 0xFFCFFFFF;
                    break;
                case 8: {
                    u32 w =
                        (*(u32 *)o & 0xFFCFFFFF) | ((ScriptEval(s->m_rules[i].m_value) & 3) << 20);

                    *(u32 *)o = w;
                    if ((int)(PAGE_WORD_2C(s) << 6) >> 30) {
                        if (o->m_object->m_flags & 0x41) {
                            if ((int)(w << 10) >> 30) {
                                ((Cobjet2dVFonts *)o->m_object)->m_colour = o->m_grey;
                            } else {
                                ((Cobjet2dVFonts *)o->m_object)->m_colour = 0xFFFFFF;
                            }
                        }
                    } else if (o->m_object->m_flags & 0x40) {
                        if ((int)(w << 10) >> 30) {
                            ((CobjetVFonts *)o->m_object)->m_colour = o->m_grey;
                        } else {
                            ((CobjetVFonts *)o->m_object)->m_colour = 0xFFFFFF;
                        }
                    }
                    break;
                }
                }
                break;
            }
            case 5:
                ScriptEval(d->m_value);
                break;
            case 6: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));
                u32 f = e->m_flags;
                u32 g = f & 0x40;

                switch (d->m_sub) {
                case 0:
                    PicOf20(s, e, f, g)->m_model = d->m_argi;
                    break;
                case 3:
                    e->m_flags = f & ~2;
                    break;
                case 4:
                    e->m_flags = f | 2;
                    break;
                }
                break;
            }
            case 7: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));
                u32 f = e->m_flags;
                u32 g = f & 0x40;

                switch (d->m_sub) {
                case 0: {
                    CobjetText *t = PicOf20(s, e, f, g);
                    SceneList *l = PageFindList(s, (char *)d->m_arg);

                    t->m_model = ((int *)l->m_data)[ScriptEval(d->m_value)];
                    break;
                }
                case 3:
                    e->m_flags = f & ~2;
                    break;
                case 4:
                    e->m_flags = f | 2;
                    break;
                }
                break;
            }
            case 8: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));
                u32 f = e->m_flags;
                u32 g = f & 0x40;

                switch (d->m_sub) {
                case 0:
                    PicOf20(s, e, f, g)->m_letters = (char *)d->m_arg;
                    break;
                case 3:
                    e->m_flags = f & ~2;
                    break;
                case 4:
                    e->m_flags = f | 2;
                    break;
                }
                break;
            }
            case 9: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));
                u32 f = e->m_flags;
                u32 g = f & 0x40;

                switch (d->m_sub) {
                case 0: {
                    CobjetText *t = PicOf20(s, e, f, g);
                    SceneList *l = PageFindList(s, (char *)d->m_arg);

                    t->m_letters = (char *)l->m_data + ScriptEval(d->m_value) * 32;
                    break;
                }
                case 3:
                    e->m_flags = f & ~2;
                    break;
                case 4:
                    e->m_flags = f | 2;
                    break;
                }
                break;
            }
            case 10: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));

                if (d->m_sub == 0) {
                    ((CobjetVFonts *)e)->m_colour = ScriptEval(d->m_value);
                }
                break;
            }
            case 11: {
                Cobjet *e = CobjetListFind(s->m_objects, d->m_object, strlen(d->m_object));

                if (d->m_sub == 0) {
                    SceneList *l = PageFindList(s, (char *)d->m_arg);

                    ((CobjetVFonts *)e)->m_colour = ((int *)l->m_data)[ScriptEval(d->m_value)];
                }
                break;
            }
            case 12:
                if (d->m_sub == 0) {
                    PageSetSpriteNamed(s, d->m_object, d->m_argi);
                }
                break;
            case 13:
                if (d->m_sub == 0) {
                    SceneList *l = PageFindList(s, (char *)d->m_arg);

                    PageSetSpriteNamed(s, d->m_object, ((int *)l->m_data)[ScriptEval(d->m_value)]);
                }
                break;
            }
        }
    }
}

// The word after its jump tables, the end of this file's .rodata
extern "C" const int D_800B73C4 __attribute__((section(".rodata"))) = 0;

void PageSetSprite(ScenePage *s, Cobjet *e, int id) {
    CobjetText *t;
    VrmChunk *b;

    if (e) {
        t = 0;
        if ((int)(PAGE_WORD_2C(s) << 6) >> 30) {
            if (e->m_flags & 0x41) {
                t = ((Cobjet2dVFonts *)e)->m_text;
            }
        } else if (e->m_flags & 0x40) {
            t = ((CobjetVFonts *)e)->m_text;
        }
        b = VrmFindChunk(id);
        if (b && b->m_tag == VRM_TAG_BLKS) {
            t->m_sprite = (int)(gVrmData + b->m_offset);
        }
    }
}

void PageSetSpriteNamed(ScenePage *s, const char *name, int id) {
    PageSetSprite(s, CobjetListFind(s->m_objects, name, strlen(name)), id);
}

Widget *PageFindWidget(ScenePage *s, const char *name) {
    int i;
    int j;
    int k;
    Widget *r = 0;

    for (i = 0; i < (((int)(PAGE_WORD_2C(s) << 2) >> 30) + 1) * 3; i++) {
        if (r) {
            break;
        }
        for (j = 0; j < s->m_groups[i].m_count; j++) {
            if (s->m_groups[i].m_lists) {
                WidgetList *t = &s->m_groups[i].m_lists[j];

                for (k = 0; k < t->m_count; k++) {
                    if (!stricmp(t->m_widgets[k]->m_name, name)) {
                        r = t->m_widgets[k];
                        break;
                    }
                }
            }
        }
    }
    return r;
}

int PageWidgetTextSelect(ScenePage *s, const char *name, int a, int b) {
    int r = 0;
    Widget *p = PageFindWidget(s, name);

    if (p && p->m_action == 5) {
        int v = 0;

        if (!a) {
            v = -1;
        }
        WidgetTextSelect((WidgetText *)p, v, s->m_scene, s);
        if (b) {
            ((WidgetText *)p)->m_saved = v;
        }
        r = 1;
    }
    return r;
}

SceneList *PageFindList(ScenePage *s, const char *name) {
    SceneList *r = 0;
    SceneList *l;

    for (l = s->m_lists; l; l = l->m_next) {
        if (!stricmp(l->m_name, name)) {
            r = l;
            break;
        }
    }
    if (!r) {
        r = SceneFindList(s->m_scene, name);
    }
    return r;
}

WidgetList *PageGroupShow(ScenePage *s, int g, int a, int b, int c, int d, int e) {
    WidgetList *p = PageGroupList(s, g, 0);
    int j;

    for (j = 0; j < s->m_groups[g].m_count; j++) {
        if (c) {
            s->m_groups[g].m_lists[j].m_focus = ScriptEval(&s->m_groups[g].m_lists[j].m_init);
        }
        if (s->m_groups[g].m_lists && p == &s->m_groups[g].m_lists[j]) {
            WidgetListShow(p, s, a, b, c, d, e);
        }
    }
    return p;
}

void PageGroupsInit(ScenePage *s) {
    int i;
    int j;
    int k;

    for (i = 0; i < (((int)(PAGE_WORD_2C(s) << 2) >> 30) + 1) * 3; i++) {
        s->m_groups[i].m_value = 0;
        if (s->m_groups[i].m_lists) {
            for (j = 0; j < s->m_groups[i].m_count; j++) {
                WidgetList *t = &s->m_groups[i].m_lists[j];

                if (t) {
                    for (k = 0; k < t->m_count; k++) {
                        short cur = t->m_focus;

                        t->m_focus = k;
                        WidgetControlsLeave(t->m_widgets[k], s, t, 0);
                        t->m_focus = cur;
                    }
                }
            }
        }
    }
    for (i = 0; i < (((int)(PAGE_WORD_2C(s) << 2) >> 30) + 1) * 3; i++) {
        if (s->m_groups[i].m_lists) {
            for (j = 0; j < s->m_groups[i].m_count; j++) {
                WidgetList *t = &s->m_groups[i].m_lists[j];
                int one = 1;
                int none = -1;

                if (t && (t->m_flags & 0x400)) {
                    s->m_groups[i].m_value = j;
                    t->m_focus = ScriptEval(&t->m_init);
                    WidgetListShow(t, s, 0, 0, one, none, 0);
                }
            }
        }
    }
    for (i = 0; i < (((int)(PAGE_WORD_2C(s) << 2) >> 30) + 1) * 3; i++) {
        PageGroupShow(s, i, 0, 0, 1, -1, 0);
    }
    for (i = 0; i < (((int)(PAGE_WORD_2C(s) << 2) >> 30) + 1) * 3; i++) {
        if (s->m_groups[i].m_lists) {
            for (j = 0; j < s->m_groups[i].m_count; j++) {
                WidgetList *t = &s->m_groups[i].m_lists[j];

                if (t) {
                    t->m_flags &= ~0x800;
                }
            }
        }
    }
}

WidgetList *PageGroupList(ScenePage *s, int g, int a) {
    WidgetList *r = 0;
    int k = (int)(PAGE_WORD_2C(s) << 2) >> 30;
    int i;
    int j;

    a--;
    if (!k) {
        a = -1;
    }
    if (a >= 0) {
        g += a * 3;
    }
    if (s->m_groups[g].m_lists) {
        if (s->m_groups[g].m_value >= 0) {
            for (i = 0; i < (k + 1) * 3; i++) {
                int any;
                int same;

                if (i == g) {
                    continue;
                }
                any = 0;
                same = 0;
                if (s->m_groups[i].m_lists && s->m_groups[i].m_value >= 0) {
                    for (j = 0; j < s->m_groups[g].m_count; j++) {
                        if (s->m_groups[g].m_lists[j].m_04 != -1 &&
                            s->m_groups[g].m_lists[j].m_06 == s->m_groups[i].m_value) {
                            any = 1;
                            if (s->m_groups[g].m_lists[j].m_04 ==
                                s->m_groups[i].m_lists[s->m_groups[g].m_lists[j].m_06].m_focus) {
                                same = 1;
                                break;
                            }
                        }
                    }
                }
                if (!any) {
                    r = &s->m_groups[g].m_lists[s->m_groups[g].m_value];
                } else if (same) {
                    r = &s->m_groups[g].m_lists[j];
                }
            }
        }
    }
    return r;
}

PageEvent *PageFindEvent(ScenePage *s, int kind, const s8 *name) {
    PageEvent *r = 0;
    int i;

    if (name) {
        if (kind != 5) {
            if (!name[0]) {
                for (i = 0; i < s->m_eventCount; i++) {
                    if (!s->m_events[i].m_name[0] && s->m_events[i].m_type == kind &&
                        s->m_events[i].m_cond && ScriptEval(s->m_events[i].m_cond)) {
                        r = &s->m_events[i];
                        break;
                    }
                }
            }
            if (!r) {
                for (i = 0; i < s->m_eventCount; i++) {
                    if (!stricmp((char *)s->m_events[i].m_name, (const char *)name) &&
                        s->m_events[i].m_type == kind) {
                        r = &s->m_events[i];
                        break;
                    }
                }
            }
        } else {
            r = PageFindEventSeq(s, (const char *)name);
        }
    }
    return r;
}

PageEvent *PageFindEventSeq(ScenePage *s, const char *name) {
    int i;
    PageEvent *r = 0;

    for (i = 0; i < s->m_eventCount; i++) {
        if (s->m_events[i].m_seq && !stricmp(s->m_events[i].m_seq->Get(), name)) {
            r = &s->m_events[i];
            break;
        }
    }
    return r;
}

void func_8003B47C(Scene *s) {
}

void SceneInit(Scene *s, SceneKeys *keys, SceneBindings *b, int *src, unsigned int size,
               int reuse) {
    s->m_keys = keys;
    s->m_bindings = b;
    s->m_sharedSrc = src;
    SceneSetState(s, src, size, 0, reuse, 0);
    s->m_38 = FrustumInit((Frustum *)__builtin_new(0x184));
    FrustumSetup(s->m_38, 0, 0, s->m_fog, s->m_fog, 0, 0x50, 0, 0, 0, 0);
}

void SceneBegin(Scene *s, int *src, unsigned int size, int c) {
    int i;

    if (src) {
        SceneSetState(s, src, size, -1, 1, 1);
    }
    if (c) {
        for (i = 0; i < s->m_startCount; i++) {
            if (ScriptEval(s->m_starts[i].m_cond)) {
                s->m_page = s->m_starts[i].m_page;
                memcpy20(s->m_history, s->m_starts[i].m_history, s->m_starts[i].m_depth * 4 - 1);
                s->m_depth = s->m_starts[i].m_depth - 1;
                return;
            }
        }
    }
}
