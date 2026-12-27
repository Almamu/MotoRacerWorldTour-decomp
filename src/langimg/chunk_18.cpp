#include "common.h"
#include "psyq.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/seq.h"
#include "langimg/menu.h"
#include "match.h"
#include "langimg/font.h"
#include "langimg/strutil.h"
#include "langimg/script.h"
#include "langimg/frustum.h"
#include "langimg/vrm.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/picture.h"

/* The scene's file (docs/source_files.md), up to its records: the controls,
 * the widgets, the pages and the scene, from ControlListStep (after
 * MatRotationSV_18, which ends the file before) to SceneGetKey. Each family
 * runs across the old 8 KB cuts (ControlListStep/WidgetControlsPress,
 * WidgetListFocusNext/Prev, SceneBegin/SceneSetState, SceneBackKey/SceneDisp,
 * SceneGetKey/SceneBindPages), and nothing marks a file's end before
 * CModule's vtable (chunk_23). Its other objects, for their flags: chunk_22b
 * (the records, -fno-gcse) and chunk_23. GCC 2.91.66, split addresses,
 * -fmove-all-movables -fwritable-strings (docs/matching/issue-19-langimg-chunk18.md). */

void ControlListStep(WidgetControl *o, ScenePage *s, int dir, Widget *it) {
    int wrapped = 0;
    int back = 0;

    if (dir) {
        SceneList *p = PageFindList(s, o->m_name);

        if (p) {
            if (o->m_own) {
                o->m_index = it->m_04[0];
            } else if (dir > 0) {
                int last;

                o->m_index++;
                o->m_scroll++;
                switch (o->m_listWrap) {
                case 0:
                    if (o->m_scroll >= p->m_n.m_count) {
                        o->m_scroll = 0;
                    }
                    break;
                case 1:
                case 2:
                    if (p->m_n.m_count < o->m_scroll) {
                        o->m_scroll = p->m_n.m_count;
                    }
                    break;
                }
                if (o->m_scrollIsIndex) {
                    int d = o->m_prevIndex;

                    if (d != -1 && o->m_backwards) {
                        o->m_index = d;
                    }
                }
                o->m_backwards = 0;
                last = p->m_n.m_count - 1;
                if (last < o->m_index) {
                    if (o->m_listWrap) {
                        if (o->m_listWrap > 0) {
                            switch (o->m_listWrap) {
                            case 1:
                                o->m_index = last;
                                wrapped = 1;
                                break;
                            case 2:
                                o->m_index = last;
                                break;
                            }
                        }
                    } else {
                        o->m_index = 0;
                    }
                }
            } else if (dir < 0) {
                o->m_index--;
                o->m_scroll--;
                if (o->m_scroll < 0) {
                    switch (o->m_listWrap) {
                    case 0:
                        o->m_scroll = p->m_n.m_count - 1;
                        break;
                    case 1:
                    case 2:
                        o->m_scroll = 0;
                        break;
                    }
                }
                if (o->m_scrollIsIndex) {
                    int d = o->m_prevIndex;

                    back = 1;
                    if (d != -1 && !o->m_backwards) {
                        o->m_index = d;
                    }
                }
                o->m_backwards = 1;
                if (o->m_index < 0) {
                    switch (o->m_listWrap) {
                    case -1: // an empty case for the compare tree: 0 first, then 1 and 2
                        break;
                    case 0:
                        o->m_index = p->m_n.m_count - 1;
                        break;
                    case 1:
                        o->m_index = 0;
                        wrapped = 1;
                        break;
                    case 2:
                        o->m_index = 0;
                        break;
                    }
                }
            }
            if (!wrapped) {
                PageEvent *e = PageFindEventSeq(s, (char *)p->m_data + o->m_index * 32);
                int f;

                if (!back) {
                    f = e->m_back;
                } else {
                    f = !e->m_back;
                }
                if (e) {
                    SeqStart(e->m_seq, e->m_cont, f, -1);
                }
            }
        }
    }
    o->m_prevIndex = o->m_index;
}

/* The old chunk_19, from WidgetControlsPress: the widgets (docs/matching/issue-20-langimg-
 * chunk19.md). */
extern "C" {
int sprintf(char *s, const char *f, ...);
}

// A menu's items for the player: a kind 5 item steps into the group it names, passing the group itself on as the
// reference (as WidgetControlsFocus does).
void WidgetControlsPress(Widget *n, ScenePage *x, WidgetList *r, int a) {
    WidgetControl *it;

    for (it = n->m_controls; it; it = it->m_next) {
        if (it->m_trigger != 2) {
            continue;
        }
        switch (it->m_type) {
        case 1:
            if (n->m_object->m_flags & 0x40) {
                ((CobjetVFonts *)n->m_object)->m_colour = it->m_col.m_value;
            }
            break;
        case 2: {
            Cobjet *h = CobjetListFind(x->m_objects, it->m_name, strlen(it->m_name));

            CobjetInterfaceRemove(x->m_objects, (CobjetInterface *)h);
            CobjetInterfaceInsert(x->m_objects, (CobjetInterface *)h, n->m_object);
            CobjetRestartAnims(h, -1);
            break;
        }
        case 3:
            ControlListStep(it, x, a, n);
            break;
        case 5: {
            WidgetList *g = x->m_groups[it->m_forward[1]].m_lists;

            if (g) {
                WidgetList *e = &g[it->m_forward[0]];

                WidgetControlsPress(e->m_widgets[r->m_focus], x, e, a);
            }
            break;
        }
        default:
            if (n->m_object->m_flags & 0x40) {
                ((CobjetVFonts *)n->m_object)->m_colour = 0xFF0000;
            }
            break;
        }
    }
}

int WidgetControlsFocus(Widget *n, ScenePage *x, WidgetList *r, int a, int b) {
    int found = 0;
    WidgetControl *it = n->m_controls;

    if (!b && a) {
        ScenePlaySound(x->m_scene, 0, n->m_sounds[0]);
    }
    for (; it; it = it->m_next) {
        if (it->m_trigger != 0) {
            continue;
        }
        switch (it->m_type) {
        case 1: {
            int nm;
            int xm;
            int c;
            Cobjet *sl;

            if (b) {
                found = 1;
                break;
            }
            nm = ((WidgetWord *)n)->m_greyed;
            c = it->m_col.m_value;
            if (nm) {
                c = n->m_grey;
            }
            xm = x->m_flat;
            sl = n->m_object;
            if (xm) {
                if (!(sl->m_flags & 0x41)) {
                    break;
                }
                ((Cobjet2dVFonts *)sl)->m_colour = c;
                ((Cobjet2dVFonts *)sl)->m_text->m_bits.m_page = it->m_col.m_page;
            } else {
                if (!(sl->m_flags & 0x40)) {
                    break;
                }
                ((CobjetVFonts *)sl)->m_colour = c;
                ((CobjetVFonts *)n->m_object)->m_text->m_bits.m_page = it->m_col.m_page;
            }
            break;
        }
        case 2: {
            Cobjet *h;

            if (b) {
                found = 1;
                break;
            }
            h = CobjetListFind(x->m_objects, it->m_name, strlen(it->m_name));
            CobjetInterfaceRemove(x->m_objects, (CobjetInterface *)h);
            CobjetInterfaceInsert(x->m_objects, (CobjetInterface *)h, n->m_object);
            CobjetRestartAnims(h, -1);
            break;
        }
        case 3:
            if (b) {
                found = 1;
                break;
            }
            ControlListStep(it, x, a, n);
            if (a) {
                ScenePlaySound(x->m_scene, 1, n->m_sounds[1]);
            }
            break;
        case 4:
            if (b) {
                found = 1;
                break;
            }
            if (!a) {
                if (it->m_num.m_script) {
                    PageGroupShow(x, it->m_num.m_row, 1, 0, 1, -1, 1);
                    x->m_groups[it->m_num.m_row].m_value = ScriptEval(it->m_num.m_script);
                    PageGroupShow(x, it->m_num.m_row, 0, 0, 1, -1, 1);
                }
            } else {
                int v = x->m_groups[it->m_num.m_row].m_value;
                WidgetList *e;

                if (it->m_num.m_lo == it->m_num.m_hi) {
                    v = it->m_num.m_lo;
                } else if (a > 0) {
                    v++;
                    if (it->m_num.m_hi < v) {
                        switch (it->m_num.m_wrap) {
                        case 0:
                            v = it->m_num.m_lo;
                            break;
                        case 1:
                        case 2:
                            v = it->m_num.m_hi;
                            break;
                        }
                    }
                } else {
                    v--;
                    if (v < it->m_num.m_lo) {
                        switch (it->m_num.m_wrap) {
                        case 0:
                            v = it->m_num.m_hi;
                            break;
                        case 1:
                        case 2:
                            v = it->m_num.m_lo;
                            break;
                        }
                    }
                }
                e = PageGroupShow(x, it->m_num.m_row, 1, it->m_num.m_0F, 0, -1, 1);
                x->m_groups[it->m_num.m_row].m_value = v;
                PageRunRules(x, 8);
                PageGroupShow(x, it->m_num.m_row, 0, 0, !it->m_num.m_0E, e->m_focus, 1);
                ScenePlaySound(x->m_scene, 5, n->m_sounds[5]);
            }
            break;
        case 5:
            if (b) {
                found = 1;
                break;
            } else {
                WidgetList *g = x->m_groups[it->m_num.m_row].m_lists;

                if (g) {
                    WidgetList *e = &g[it->m_col.m_value];

                    e->m_focus = r->m_focus;
                    WidgetControlsFocus(e->m_widgets[r->m_focus], x, e, a, 0);
                }
            }
            break;
        }
    }
    return found;
}

int WidgetSelected(Widget *m) {
    int r = 0;
    WidgetControl *p;

    for (p = m->m_controls; p; p = p->m_next) {
        if (p->m_trigger == 0 && p->m_type == 3) {
            if (p->m_scrollIsIndex) {
                r = p->m_scroll;
            } else {
                r = p->m_index;
            }
            break;
        }
    }
    return r;
}

int WidgetUnselected(Widget *m) {
    int r = 0;
    WidgetControl *p;

    for (p = m->m_controls; p; p = p->m_next) {
        if (p->m_trigger == 1 && p->m_type == 3) {
            r = p->m_index;
            break;
        }
    }
    return r;
}

int WidgetSetSelected(Widget *m, int v) {
    WidgetControl *p = m->m_controls;
    int r = 0;

    for (; p; p = p->m_next) {
        if (p->m_trigger == 0 && p->m_type == 3) {
            if (p->m_scrollIsIndex) {
                p->m_scroll = v;
            } else {
                p->m_index = v;
            }
            r = 1;
            break;
        }
    }
    return r;
}

char *WidgetSelectedName(Widget *m, ScenePage *v) {
    char *r = 0;
    WidgetControl *p;

    for (p = m->m_controls; p; p = p->m_next) {
        if (p->m_trigger == 0 && p->m_type == 3) {
            SceneList *x = PageFindList(v, p->m_name);

            if (x) {
                r = (char *)x->m_data + p->m_index * 32;
                break;
            }
        }
    }
    return r;
}

void WidgetControlsLeave(Widget *n, ScenePage *x, WidgetList *r, int a) {
    WidgetControl *it = n->m_controls;

    if (it) {
        WidgetControl *head = it;
        WidgetControl *first = 0;

        for (; it; it = it->m_next) {
            if (it->m_trigger == 0 && it->m_type == 3) {
                first = it;
                break;
            }
        }
        for (it = head; it; it = it->m_next) {
            if (it->m_trigger != 1) {
                continue;
            }
            switch (it->m_type) {
            case 1: {
                int nm;
                int xm;
                int c;
                Cobjet *sl;

                nm = ((WidgetWord *)n)->m_greyed;
                c = it->m_col.m_value;
                if (nm) {
                    c = n->m_grey;
                }
                xm = x->m_flat;
                sl = n->m_object;
                if (xm) {
                    if (!(sl->m_flags & 0x41)) {
                        break;
                    }
                    ((Cobjet2dVFonts *)sl)->m_colour = c;
                    ((Cobjet2dVFonts *)sl)->m_text->m_bits.m_page = it->m_col.m_page;
                } else {
                    if (!(sl->m_flags & 0x40)) {
                        break;
                    }
                    ((CobjetVFonts *)sl)->m_colour = c;
                    ((CobjetVFonts *)n->m_object)->m_text->m_bits.m_page = it->m_col.m_page;
                }
                break;
            }
            case 2:
                if (a) {
                    Cobjet *h = CobjetListFind(x->m_objects, it->m_name, strlen(it->m_name));

                    CobjetInterfaceRemove(x->m_objects, (CobjetInterface *)h);
                }
                break;
            case 3:
                if (!first) {
                    break;
                }
                if (it->m_own) {
                    ControlListStep(it, x, a, n);
                } else {
                    SceneList *pg = PageFindList(x, it->m_name);

                    if (pg && first->m_index != -1) {
                        PageEvent *e = PageFindEventSeq(
                            x, (const char *)((char *)pg->m_data + first->m_index * 32));

                        if (e) {
                            SeqSetStart(&x->m_seqs, e->m_seq, e->m_cont, e->m_back, -1);
                        }
                    }
                }
                break;
            case 5: {
                WidgetList *g = x->m_groups[it->m_num.m_row].m_lists;

                if (g) {
                    WidgetList *e = &g[it->m_col.m_value];

                    WidgetControlsLeave(e->m_widgets[r->m_focus], x, e, a);
                }
                break;
            }
            }
        }
    }
}

void WidgetSelectInit(Widget *m, int k) {
    WidgetControl *p;

    for (p = m->m_controls; p; p = p->m_next) {
        if (p->m_trigger == k && p->m_type == 3) {
            if (!p->m_init) {
                return;
            }
            if (p->m_scrollIsIndex) {
                int v = ScriptEval(p->m_init);

                p->m_scroll = v;
                p->m_index = v;
                p->m_backwards = 1;
            } else {
                p->m_index = ScriptEval(p->m_init);
            }
            return;
        }
    }
}

/* The letter stepped up, from 'A' to 'g'. */
void WidgetLetterUp(Widget *o) {
    Cobjet *s = o->m_object;
    CobjetText *c;

    if (s->m_flags & 1) {
        c = ((Cobjet2dVFonts *)s)->m_text;
    } else {
        c = ((CobjetVFonts *)s)->m_text;
    }
    if ((c->m_flags & 0x40007) == 1) {
        if (++c->m_letter >= 0x68) {
            c->m_letter = 0x41;
        }
    }
}

/* The letter stepped down. */
void WidgetLetterDown(Widget *o) {
    Cobjet *s = o->m_object;
    CobjetText *c;

    if (s->m_flags & 1) {
        c = ((Cobjet2dVFonts *)s)->m_text;
    } else {
        c = ((CobjetVFonts *)s)->m_text;
    }
    if ((c->m_flags & 0x40007) == 1) {
        if (--c->m_letter < 0x41) {
            c->m_letter = 0x67;
        }
    }
}

void WidgetTextNext(WidgetText *m, Scene *a) {
    m->m_which++;
    ScenePlaySound(a, 2, m->m_sounds[2]);
    {
        int i = m->m_which;

        if (i >= m->m_count) {
            i = -1;
        }
        WidgetTextSelect(m, i, a, 0);
    }
}

void WidgetTextPrev(WidgetText *m, Scene *a) {
    if (--m->m_which >= 0) {
        WidgetTextSelect(m, m->m_which, a, 0);
        ScenePlaySound(a, 3, m->m_sounds[3]);
    } else {
        m->m_which = 0;
    }
}

/* Choice i of the menu shown (or none, for -1). */
void WidgetTextSelect(WidgetText *m, int i, Scene *g, ScenePage *it) {
    Cobjet *s = m->m_object;
    CobjetText *c;

    if (s->m_flags & 1) {
        c = ((Cobjet2dVFonts *)s)->m_text;
    } else {
        c = ((CobjetVFonts *)s)->m_text;
    }
    if (i != -1) {
        if (!g) {
            return;
        }
        if (g->m_state != 0 && g->m_state != 2 && g->m_state != 5) {
            return;
        }
        m->m_which = i;
        if (it) {
            it->m_state = 5;
        } else {
            g->m_page->m_state = 5;
        }
        c->m_flags |= 0x800000;
        c->m_which = i;
        c->m_13 = m->m_58;
        c->m_letter = FontToSymbol(c->m_letters[i]);
    } else if (c->m_flags & 0x800000) {
        if (it) {
            it->m_state = 0;
        } else if (g) {
            g->m_page->m_state = 0;
        }
        c->m_flags &= ~0x800000;
        c->m_which = 0;
        c->m_11 = 0;
        m->m_which = -1;
    }
}

// The scene's current view
static inline ScenePage *View19Of(Scene *g) {
    ScenePage *v;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    return v;
}

/* The slider's value written into its character's letters, and its
 * view's sequence (its name and the slider's suffix) started at the
 * value's place along it. */
void WidgetStepperShow(WidgetStepper *e, Scene *g) {
    ScenePage *v;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    if (g->m_state) {
        return;
    }
    if (e->m_object->m_flags & 0x40) {
        Cobjet *s = e->m_object;
        CobjetText *c;

        if ((int)(PAGE_WORD_2C(v) << 6) >> 30) {
            if (s->m_flags & 0x41) {
                c = ((Cobjet2dVFonts *)s)->m_text;
            }
        } else {
            c = ((CobjetVFonts *)s)->m_text;
        }
        if (!(c->m_flags & 0x40000) && c->m_letters) {
            sprintf(c->m_letters, "%d", *e->m_var);
        }
    }
    if (e->m_seq[0]) {
        char buf[0x100];
        PageEvent *r;

        v = View19Of(g);
        sprintf(buf, "%s_%s", v->m_name, (char *)e->m_seq);
        r = PageFindEventSeq(v, buf);
        if (r) {
            Seq *q = r->m_seq;

            SeqSetStart(&v->m_seqs, r->m_seq, 1, r->m_back,
                        q->m_14 * (*e->m_var - e->m_min) / (e->m_max + 1 - e->m_min));
            SeqStep(q);
            SeqResetLinks(q, -1);
        }
    }
}

// The handler named name, or none
static inline void Find19(SceneBindings *t, const char *name, SceneAction **f) {
    int j;

    for (j = 0; j < t->m_actionCount; j++) {
        if (!stricmp(t->m_actions[j].m_name, name)) {
            *f = &t->m_actions[j];
            break;
        }
    }
}

/* The slider stepped up: past its highest, back to its lowest (mode 0),
 * stopped there (1, nothing else done) or held (2); then the sound and the
 * entry's handler called with 3. */
void WidgetStepperUp(WidgetStepper *m, Scene *g, int mode) {
    int stop = 0;
    int *v = m->m_var;

    if (v) {
        int x = *v + m->m_step;
        int hi = m->m_max;

        if (hi < x) {
            switch (mode) {
            case 0:
                x = m->m_min;
                break;
            case 1:
                stop = 1;
            case 2:
                x = hi;
                break;
            }
        }
        *v = x;
        if (!stop) {
            SceneAction *f;

            ScenePlaySound(g, 0, m->m_sounds[0]);
            f = 0;
            Find19(g->m_bindings, m->m_fn, &f);
            if (f && f->m_fn) {
                f->m_fn(g, 3, m);
            }
        }
    }
}

/* The slider stepped down, as WidgetStepperUp. */
void WidgetStepperDown(WidgetStepper *m, Scene *g, int mode) {
    int stop = 0;
    int *v = m->m_var;

    if (v) {
        int x = *v - m->m_step;
        int lo = m->m_min;

        if (x < lo) {
            switch (mode) {
            case 0:
                x = m->m_max;
                break;
            case 1:
                stop = 1;
            case 2:
                x = lo;
                break;
            }
        }
        *v = x;
        if (!stop) {
            SceneAction *f;

            ScenePlaySound(g, 0, m->m_sounds[0]);
            f = 0;
            Find19(g->m_bindings, m->m_fn, &f);
            if (f && f->m_fn) {
                f->m_fn(g, 3, m);
            }
        }
    }
}

/* How many of the table's enabled entries are active: those
 * WidgetControlsFocus says are, of kind 4, or letter entries (kind 5, only with
 * flag) whose character has bit 22 and a value at 0x50. */
int WidgetListActive(WidgetList *t, int flag) {
    int i;
    int n = 0;

    for (i = 0; i < t->m_count; i++) {
        Widget *e = t->m_widgets[i];

        if (e->m_flags & 0xF && e->m_object->m_flags & 2) {
            int ok = 1;
            CobjetText *c;

            if (e->m_action == 5) {
                if (e->m_object->m_flags & 1) {
                    c = ((Cobjet2dVFonts *)e->m_object)->m_text;
                } else {
                    c = ((CobjetVFonts *)e->m_object)->m_text;
                }
                if (!flag) {
                    ok = 0;
                }
            }
            if (WidgetControlsFocus(e, 0, 0, 0, 1) || e->m_action == 4 ||
                (e->m_action == 5 && c->m_flags & 0x400000 && ((WidgetText *)e)->m_which != -1)) {
                if (ok) {
                    n++;
                }
            }
        }
    }
    return n;
}

void WidgetListShowSteppers(WidgetList *t, Scene *a) {
    int i;

    for (i = 0; i < t->m_count; i++) {
        Widget *e = t->m_widgets[i];

        if (e->m_action == 4) {
            WidgetStepperShow((WidgetStepper *)e, a);
        }
    }
}

void WidgetListTextNext(WidgetList *t, Scene *g) {
    int i;

    for (i = 0; i < t->m_count; i++) {
        Widget *e = t->m_widgets[i];

        if (e->m_flags & 0xF && e->m_action == 5) {
            Cobjet *s = e->m_object;
            CobjetText *c;

            if (s->m_flags & 1) {
                c = ((Cobjet2dVFonts *)s)->m_text;
            } else {
                c = ((CobjetVFonts *)s)->m_text;
            }
            if (e->m_object->m_flags & 2 && c->m_flags & 0x400000 &&
                ((WidgetText *)e)->m_which != -1) {
                WidgetTextNext((WidgetText *)e, g);
            }
        }
    }
}

void WidgetListTextPrev(WidgetList *t, Scene *g) {
    int i;

    for (i = 0; i < t->m_count; i++) {
        Widget *e = t->m_widgets[i];

        if (e->m_flags & 0xF && e->m_action == 5) {
            Cobjet *s = e->m_object;
            CobjetText *c;

            if (s->m_flags & 1) {
                c = ((Cobjet2dVFonts *)s)->m_text;
            } else {
                c = ((CobjetVFonts *)s)->m_text;
            }
            if (e->m_object->m_flags & 2 && c->m_flags & 0x400000 &&
                ((WidgetText *)e)->m_which != -1) {
                WidgetTextPrev((WidgetText *)e, g);
            }
        }
    }
}

/* The table's letter entries (kind 5, flagged): each one's letter stepped
 * up, then the sound ScenePlaySound(g, -1, 8). */
void WidgetListLetterUp(WidgetList *t, Scene *g) {
    int i;

    for (i = 0; i < t->m_count; i++) {
        Widget *e = t->m_widgets[i];

        if (e->m_flags & 0xF && e->m_action == 5) {
            Cobjet *s = e->m_object;
            CobjetText *c;

            if (s->m_flags & 1) {
                c = ((Cobjet2dVFonts *)s)->m_text;
            } else {
                c = ((CobjetVFonts *)s)->m_text;
            }
            if (e->m_object->m_flags & 2 && c->m_flags & 0x400000 &&
                ((WidgetText *)e)->m_which != -1) {
                WidgetLetterUp(e);
                ScenePlaySound(g, -1, 8);
            }
        }
    }
}

/* The same, stepped down. */
void WidgetListLetterDown(WidgetList *t, Scene *g) {
    int i;

    for (i = 0; i < t->m_count; i++) {
        Widget *e = t->m_widgets[i];

        if (e->m_flags & 0xF && e->m_action == 5) {
            Cobjet *s = e->m_object;
            CobjetText *c;

            if (s->m_flags & 1) {
                c = ((Cobjet2dVFonts *)s)->m_text;
            } else {
                c = ((CobjetVFonts *)s)->m_text;
            }
            if (e->m_object->m_flags & 2 && c->m_flags & 0x400000 &&
                ((WidgetText *)e)->m_which != -1) {
                WidgetLetterDown(e);
                ScenePlaySound(g, -1, 8);
            }
        }
    }
}

/* The group's cursor moved on to the next menu that can be chosen (as its
 * mode says at the end); then the old menu's handler called with 1 and it
 * drawn unchosen, the new one's with 0 and it drawn chosen. A slider then
 * chosen is stepped up. */
void WidgetListFocusNext(WidgetList *t, Scene *g) {
    ScenePage *v = View19Of(g);
    int stop = 0;
    int n = 0;
    short old = t->m_focus;
    SceneAction *f;

    if (!t->m_count) {
        return;
    }
    for (;;) {
        if (t->m_wrap != -1) {
            t->m_focus++;
        }
        if (t->m_focus > t->m_count - 1) {
            switch (t->m_wrap) {
            case 0:
                t->m_focus = 0;
                break;
            case 1:
                stop = 1;
                t->m_focus = t->m_count - 1;
                break;
            case 2:
                t->m_focus = t->m_count - 1;
                break;
            }
        }
        if (t->m_count < n) {
            stop = 1;
        }
        if (stop) {
            break;
        }
        Cobjet *sl = t->m_widgets[t->m_focus]->m_object;
        int fl = sl->m_flags;
        short st;

        if (fl & 1) {
            st = 0;
        } else {
            st = *sl->m_lods;
        }
        n++;
        if (t->m_widgets[t->m_focus]->m_flags & 0xF && (fl & 2 || st == -1)) {
            break;
        }
    }
    if (!stop) {
        Widget **items;
        short cur;

        ScenePlaySound(g, 7, t->m_widgets[t->m_focus]->m_sounds[7]);
        f = 0;
        Find19(g->m_bindings, (char *)t->m_widgets[old]->m_04 + 4, &f);
        if (f && f->m_fn) {
            f->m_fn(g, 1, t->m_widgets[old]);
        }
        if (old != t->m_focus) {
            WidgetSelectInit(t->m_widgets[old], 0);
        }
        cur = t->m_focus;
        t->m_focus = old;
        WidgetControlsLeave(t->m_widgets[old], v, t, 1);
        t->m_focus = cur;
        items = t->m_widgets;
        f = 0;
        Find19(g->m_bindings, (char *)items[cur]->m_04 + 4, &f);
        if (f && f->m_fn) {
            f->m_fn(g, 0, t->m_widgets[t->m_focus]);
        }
        if (old != t->m_focus) {
            WidgetSelectInit(t->m_widgets[t->m_focus], 0);
        }
        WidgetControlsFocus(t->m_widgets[t->m_focus], v, t, 1, 0);
    }
    if (t->m_widgets[t->m_focus]->m_action == 4) {
        WidgetStepperUp((WidgetStepper *)t->m_widgets[t->m_focus], g, t->m_wrap);
    }
}

// The word after its jump table, the end of this file's .rodata
extern "C" const int D_800B7304 __attribute__((section(".rodata"))) = 0;

/* The old chunk_20, from WidgetListFocusPrev: the widget lists, the pages and the scene's first
 * functions. (docs/matching/issue-21-langimg-chunk20.md) */

extern "C" {

void *memcpy(void *d, const void *s, unsigned int n);
// memcpy as SceneBegin calls it: declared void (as the original's
// prototype must have been), its result unused
void memcpy20(void *d, const void *s, unsigned int n) asm("memcpy");
int atoi(const char *s);
}

static inline void ActionFind20(SceneBindings *t, const char *name, SceneAction **f) {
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
        ActionFind20(s->m_bindings, p->m_widgets[start]->m_name, &f);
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
        ActionFind20(s->m_bindings, items[cur]->m_name, &f);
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

            ActionFind20(s->m_scene->m_bindings, ((WidgetStepper *)o)->m_fn, &f);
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

void SceneSetupEnd(Scene *s) {
}

void SceneInit(Scene *s, SceneKeys *keys, SceneBindings *b, int *src, unsigned int size,
               int reuse) {
    s->m_keys = keys;
    s->m_bindings = b;
    s->m_sharedSrc = src;
    SceneSetState(s, src, size, 0, reuse, 0);
    s->m_frustum = FrustumInit((Frustum *)__builtin_new(0x184));
    FrustumSetup(s->m_frustum, 0, 0, s->m_fog, s->m_fog, 0, 0x50, 0, 0, 0, 0);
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

/* The old chunk_21, from SceneSetState. */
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
void *__builtin_vec_new(unsigned int n);
void __builtin_vec_delete(void *p);
void *memcpy(void *d, const void *s, unsigned int n);
extern char gCurALSelectName[], gCurALUnSelectName[];
char *strcpy(char *d, const char *s);
extern char gPageCallerFormat[];
int sprintf(char *s, const char *f, ...);

extern char gCamMotionName[];
extern int gSceneOverlayOn;
extern int D_800C4988;
void func_8007857C(Camera *v);
void func_800788D8(Camera *v);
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
        if (s->m_colours) {
            __builtin_vec_delete(s->m_colours);
            s->m_colours = 0;
        }
        if (s->m_frustum) {
            FrustumDelete(s->m_frustum, 3);
            s->m_frustum = 0;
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
int gSceneOverlayOn = 1;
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

            FrustumSetLens(s->m_frustum, &cam->m_lens);
            q = p;
            FrustumSetView(s->m_frustum, s->m_fog << 12, p->m_lensAngle * 326 / 4096, 0x800, 0);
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
                FrustumTransform(s->m_frustum, &m);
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

                                    if (!FrustumContains(s->m_frustum, &pos, m->m_14,
                                                         s->m_fog << 12, &depth)) {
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
            if (s->m_overlay && gSceneOverlayOn && s->m_overlay->m_count) {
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
        if (s->m_colours) {
            int a = 0;
            int b = 0;
            int c = 0;
            int d = 0;

            if (p->m_10 >= 0 && p->m_10 < s->m_colourCount) {
                a = s->m_colours[p->m_10];
            }
            if (p->m_14 >= 0 && p->m_14 < s->m_colourCount) {
                b = s->m_colours[p->m_14];
            }
            if (p->m_18 >= 0 && p->m_18 < s->m_colourCount) {
                c = s->m_colours[p->m_18];
            }
            if (p->m_1C >= 0 && p->m_1C < s->m_colourCount) {
                d = s->m_colours[p->m_1C];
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
void func_8008C83C(SceneLayer *z, int *a, int *b, int *c, int *d);
extern int gSceneKeyTaken[2]; // by player: its press or back key handled this frame
extern int D_800CBCA8;        // the light's position (three words, to 0x800CBCB0)
extern int D_800CC030[];
extern char gLightMotionName[];   // "LightMotion"
extern char gHookCloseFormat[];   // "%sCLOSE"
extern s8 gEmptyName[];           // ""
extern char gNullSeqName[];       // "NULL"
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
int gSceneKeyTaken[2] = {0, 0};
char gLightMotionName[] = "LightMotion";
char gHookCloseFormat[] = "%sCLOSE";
s8 gEmptyName[] = "";
char gNullSeqName[] = "NULL";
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
    gSceneKeyTaken[0] = 0;
    gSceneKeyTaken[1] = 0;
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
                    el = PageFindEvent(s->m_prev, kind, gEmptyName);
                }
                s->m_flags &= ~0x20;
                if (el && stricmp(el->m_seq->Get(), gNullSeqName)) {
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
                    el = PageFindEvent(s->m_page, kind, gEmptyName);
                }
                s->m_flags &= ~0x20;
                if (el && stricmp(el->m_seq->Get(), gNullSeqName)) {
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
char gPageCallerFormat[] = "%s@%s";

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
            sprintf(buf, gPageCallerFormat, ((WidgetPage *)m)->m_page, cur->m_caller + i + 1);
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

/* The old chunk_22, from SceneDisp, to the scene's records (chunk_22b, -fno-gcse)
 * (docs/matching/issue-23-langimg-chunk22.md). */
extern int gSceneKeyTaken_22[] asm(
    "gSceneKeyTaken"); // gSceneKeyTaken without its size, not small data: SceneKeyClear
                       // builds its address with lui

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
extern u8 D_800C885C, D_800C885D;
void func_80077BE4(void *img, int a, int x, int y);
}

// ui.h's ADD_PRIM: links packet p in at ordering table entry ot (lwl/swl on the links' 3 bytes)
// The same as a statement expression (as ui.h's ADD_PRIM_E)
#define ADD_PRIM22E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
#define XY22(x, y) (((x) & 0xFFFF) | ((y) << 16))

int SceneDisp(Scene *g) {
    if (g) {
        ScenePage *v;

        if (g->m_state == 1 || g->m_state == 4) {
            v = g->m_prev;
        } else {
            v = g->m_page;
        }
        if (v && v->m_onDisp) {
            v->m_onDisp(g);
        }
    }
    return 1;
}

/* An entry of a named list, by number. */
int ScriptPageDLInt(Scene *g, int *sp) {
    int r = 0;
    ScenePage *v;
    int i;
    char buf[24];
    SceneList *it;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    i = sp[-1];
    sprintf(buf, "TabInt%02d", sp[-2]);
    it = PageFindList(v, buf);
    if (it) {
        r = ((int *)it->m_data)[i];
    }
    return r;
}

int ScriptIf(Scene *g, int *sp) {
    return sp[-3] ? sp[-2] : sp[-1];
}

// Read twice, stored once: a named string, not two literals.
char gPageListName[] = "PAGELIST";

int ScriptChangePage(Scene *g, int *sp) {
    ScenePage *v;
    int f;
    int a;
    int i;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    a = sp[-2];
    i = sp[-1];
    if (!(f & 0x100) && a) {
        g->m_flags = f | 0x100;
        if (i == -1) {
            g->m_flags = f | 0x104;
        } else {
            SceneList *it = PageFindList(v, gPageListName);

            if (it) {
                SceneOpenPage(g, (char *)it->m_data + i * 32, 0);
            }
        }
    }
    return 0;
}

int ScriptCondChangePage(Scene *g, int *sp) {
    ScenePage *v;
    int f;
    int c;
    int i;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    c = sp[-3];
    if (!(f & 0x100)) {
        g->m_flags = f | 0x100;
        if (c) {
            i = sp[-2];
        } else {
            i = sp[-1];
        }
        if (i == -1) {
            g->m_flags |= 4;
        } else {
            SceneList *it = PageFindList(v, gPageListName);

            if (it) {
                SceneOpenPage(g, (char *)it->m_data + i * 32, 0);
            }
        }
    }
    return 0;
}

int ScriptGoBackPage(Scene *g, int *sp) {
    int f = g->m_flags;
    int r = sp[-1];

    if (!(f & 0x100) && r) {
        g->m_flags = f | 0x100;
        SceneBack(g, 1);
    }
    return r;
}

int ScriptEndMenu(Scene *g, int *sp) {
    int r = sp[-1];
    int f = g->m_flags;

    if (!(f & 0x100) && r) {
        g->m_flags = f | 0x104;
    }
    return r;
}

int ScriptPlaySnd(Scene *g, int *sp) {
    int r = sp[-2];

    if (r) {
        ScenePlaySound(g, -1, g->m_sounds[sp[-1]]);
    }
    return r;
}

int ScriptCondPlaySnd(Scene *g, int *sp) {
    int r = sp[-3];

    if (r) {
        ScenePlaySound(g, -1, g->m_sounds[sp[-2]]);
    } else {
        ScenePlaySound(g, -1, g->m_sounds[sp[-1]]);
    }
    return r;
}

void SceneKeyClear(Scene *g, int *sp, int *p) {
    int i = *p;

    // A permuter workaround: the load before the table's address
    do {
    } while (0);
    gSceneKeyTaken_22[i - 1] = 0;
}

/* Once per player (gSceneKeyTaken): with the key 0xFF in mode 5, the view's
 * three entries' letters stepped up; in mode 0, the entries whose number
 * is the key started. */
void SceneKeyPress(int *p, int x, ScenePlayer *c) {
    ScenePlayer *cc = c;
    Scene *g = cc->m_scene;
    ScenePage *v;
    int i;
    int f;
    int k;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    i = 0;
    if (gSceneKeyTaken[cc->m_bit - 1]) {
        return;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 5 && k == 0xFF) {
        for (; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, cc->m_bit);

            if (o) {
                if (!(o->m_key.m_players & cc->m_bit)) {
                    return;
                }
                WidgetListTextNext(o, g);
            }
        }
    } else {
        if (g->m_state) {
            return;
        }
        for (i = 0; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, cc->m_bit);

            if (o) {
                if (!(o->m_key.m_players & cc->m_bit)) {
                    return;
                }
                if (k == o->m_key.m_key) {
                    ScenePress(g, o);
                }
            }
        }
    }
    SceneSetButtonImage(g);
    gSceneKeyTaken[cc->m_bit - 1] = 1;
}

/* As SceneKeyPress, unless the flag 0x200 is set: the letters stepped
 * down, or SceneBackKey for each entry and again for those whose number
 * (0xFE for 0xFF) is the key. */
void SceneKeyBack(int *p, int x, ScenePlayer *c) {
    Scene *g = c->m_scene;
    ScenePage *v;
    int i;
    int f;
    int k;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    i = 0;
    f = g->m_flags;
    k = *p;
    if (f & 0x200) {
        return;
    }
    if (gSceneKeyTaken[c->m_bit - 1]) {
        return;
    }
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 5 && k == 0xFF) {
        for (; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, c->m_bit);

            if (o) {
                if (!(o->m_key.m_players & c->m_bit)) {
                    return;
                }
                WidgetListTextPrev(o, g);
            }
        }
    } else {
        if (g->m_state) {
            return;
        }
        for (i = 0; i < 3; i++) {
            WidgetList *o = PageGroupList(v, i, c->m_bit);

            if (o) {
                int n;

                if (!(o->m_key.m_players & c->m_bit)) {
                    return;
                }
                SceneBackKey(g, o);
                n = o->m_key.m_key;
                if (n == 0xFE) {
                    n = 0xFF;
                }
                if (k == n) {
                    SceneBackKey(g, o);
                }
            }
        }
    }
    SceneSetButtonImage(g);
    gSceneKeyTaken[c->m_bit - 1] = 1;
}

void SceneKeyLeft(int *p, int x, ScenePlayer *c) {
    Scene *g = c->m_scene;
    ScenePage *v;
    int f;
    int k;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 8) {
        return;
    }
    if (g->m_state != 0) {
        return;
    }
    o = PageGroupList(v, 0, c->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & c->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusPrev(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeyRight(int *p, int x, ScenePlayer *c) {
    Scene *g = c->m_scene;
    ScenePage *v;
    int f;
    int k;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    if (g->m_state == 8) {
        return;
    }
    if (g->m_state != 0) {
        return;
    }
    o = PageGroupList(v, 0, c->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & c->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusNext(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeyUp(int *p, int x, ScenePlayer *c) {
    ScenePlayer *cc = c;
    Scene *g = cc->m_scene;
    ScenePage *v;
    int f;
    int k;
    int mode;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    mode = g->m_state;
    if (mode == 5) {
        o = PageGroupList(v, 1, cc->m_bit);
        if (o) {
            int go;

            if (!(o->m_key.m_players & cc->m_bit)) {
                return;
            }
            go = 0;
            switch (k) {
            case 0xFF:
                go = 1;
                g->m_holdTime = gTimerElapsed;
                break;
            case 0xFE:
                if (!g->m_holdTime || g->m_holdTime > 800) {
                    int t = g->m_repeatTime;

                    if (t > 100) {
                        g->m_repeatTime = 0;
                        go = 1;
                        t = 0;
                    }
                    {
                        int n = t + gTimerElapsed;

                        g->m_holdTime = 0;
                        g->m_repeatTime = n;
                    }
                } else {
                    g->m_holdTime += gTimerElapsed;
                }
                break;
            case 0:
                g->m_holdTime = 0;
                break;
            }
            if (go) {
                WidgetListLetterUp(o, g);
                SceneSetButtonImage(g);
            }
        }
    }
    if (mode == 8) {
        return;
    }
    if (mode != 0) {
        return;
    }
    o = PageGroupList(v, 1, cc->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & cc->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusPrev(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeyDown(int *p, int x, ScenePlayer *c) {
    ScenePlayer *cc = c;
    Scene *g = cc->m_scene;
    ScenePage *v;
    int f;
    int k;
    int mode;
    WidgetList *o;

    if (g->m_state == 1 || g->m_state == 4) {
        v = g->m_prev;
    } else {
        v = g->m_page;
    }
    f = g->m_flags;
    k = *p;
    if (f & 0x80) {
        if (k) {
            return;
        }
        g->m_flags = f & ~0x80;
    }
    mode = g->m_state;
    if (mode == 5) {
        o = PageGroupList(v, 1, cc->m_bit);
        if (o) {
            int go;

            if (!(o->m_key.m_players & cc->m_bit)) {
                return;
            }
            go = 0;
            switch (k) {
            case 0xFF:
                go = 1;
                g->m_holdTime = gTimerElapsed;
                break;
            case 0xFE:
                if (!g->m_holdTime || g->m_holdTime > 800) {
                    int t = g->m_repeatTime;

                    if (t > 100) {
                        g->m_repeatTime = 0;
                        go = 1;
                        t = 0;
                    }
                    {
                        int n = t + gTimerElapsed;

                        g->m_holdTime = 0;
                        g->m_repeatTime = n;
                    }
                } else {
                    g->m_holdTime += gTimerElapsed;
                }
                break;
            case 0:
                g->m_holdTime = 0;
                break;
            }
            if (go) {
                WidgetListLetterDown(o, g);
                SceneSetButtonImage(g);
            }
        }
    }
    if (mode == 8) {
        return;
    }
    if (mode != 0) {
        return;
    }
    o = PageGroupList(v, 1, cc->m_bit);
    if (o) {
        int n;

        if (!(o->m_key.m_players & cc->m_bit)) {
            return;
        }
        n = o->m_key.m_key;
        if (!n) {
            n = 0xFF;
        }
        if (k == n) {
            WidgetListFocusNext(o, g);
        }
    }
    SceneSetButtonImage(g);
}

void SceneKeysInit(Scene *g) {
    SceneSetKey(g, 0, 0, 0);
    g->m_players[0].m_bit = 1;
    g->m_players[0].m_scene = g;
    g->m_keys[0].m_player = &g->m_players[0];
    SceneSetKey(g, 1, 0, SceneKeyUp);
    SceneSetKey(g, 2, 0, SceneKeyDown);
    SceneSetKey(g, 4, 0, SceneKeyLeft);
    SceneSetKey(g, 3, 0, SceneKeyRight);
    SceneSetKey(g, 5, 0, SceneKeyPress);
    SceneSetKey(g, 6, 0, SceneKeyBack);
    SceneSetKey(g, 21, 0, (SceneKeyFn)SceneKeyClear);
    SceneSetKey(g, 0, 1, 0);
    g->m_players[1].m_bit = 2;
    g->m_players[1].m_scene = g;
    g->m_keys[1].m_player = &g->m_players[1];
    SceneSetKey(g, 1, 1, SceneKeyUp);
    SceneSetKey(g, 2, 1, SceneKeyDown);
    SceneSetKey(g, 4, 1, SceneKeyLeft);
    SceneSetKey(g, 3, 1, SceneKeyRight);
    SceneSetKey(g, 5, 1, SceneKeyPress);
    SceneSetKey(g, 6, 1, SceneKeyBack);
    SceneSetKey(g, 21, 1, (SceneKeyFn)SceneKeyClear);
    SceneSetButtonImage(g);
}

/* The state from the view's pairs of entries. */
void SceneSetButtonImage(Scene *g) {
    ScenePage *v = g->m_page;
    int i;
    WidgetList *o;

    if (!v) {
        return;
    }
    g->m_image = 0;
    for (i = 0; i < v->m_views + 1; i++) {
        o = PageGroupList(v, 1, i + 1);
        if (o && o->m_wrap != -1 && WidgetListActive(o, 1)) {
            g->m_image = 3;
        }
        o = PageGroupList(v, 0, i + 1);
        if (o && o->m_wrap != -1 && WidgetListActive(o, 0)) {
            if (g->m_image == 3) {
                g->m_image = 1;
            } else {
                g->m_image = 2;
            }
        }
    }
}

// The shape is the original's (the id's two calls merged, the element's state read through it each time); the second packet word's store in a do { } while (0) (tools/sweep.py dowhile) gave the next packets' registers; the draw mode's word in a local before the call put every instruction in place, and the first link as a statement expression (ADD_PRIM22E) gave two of its registers (21 off); left: the first loop's counter and flag zeroed in the other order, and the links' registers (the original's asm outputs come after the pointer and the mode in local alloc's order).
// Group 2i: p's assignment before SetDM22 in a do { } while (0): 21 to 19.
// Group 2m: the second scan's flag a variable of its own (found2): the first loop's flag and
// counter are zeroed in the original's order; and the draw mode packet (an inline before)
// written out (p[6] = tag, p += 6, p[1] = mode),
// the pointer kept in one register as the original: 17 off, no opcode out of place. Left:
// the links' registers and the draw mode packet's pointer ($a1 where the original has $v0).
// Group 3ai: matched with the mode packet written as chunk_44's HudFeedDraw (matched) writes it.
void SceneDrawButtons(Scene *g) {
    int mode = g->m_state;

    if ((mode == 0 || mode == 5) && (g->m_flags & 0x40)) {
        void *img = 0;
        void *font;

        switch (g->m_image) {
        case 0:
            img = g->m_images[0];
            break;
        case 1:
            img = g->m_images[1];
            break;
        case 2:
            img = g->m_images[2];
            break;
        case 3:
            img = g->m_images[3];
            break;
        case 4:
            img = g->m_images[4];
            break;
        case 5:
            img = g->m_images[5];
            break;
        case 6:
            img = g->m_images[6];
            break;
        case 7:
            img = g->m_images[7];
            break;
        }
        font = g->m_font;
        if (font) {
            ScenePage *v;
            char *t;
            int found, i, found2;

            if (mode == 1 || mode == 4) {
                v = g->m_prev;
            } else {
                v = g->m_page;
            }
            gFontFlags = 0x100;
            if (gFontMode || gFontGrey != 0x80) {
                gFontMode = 0;
                gFontGrey = 0x80;
                FontSetColour();
            }
            D_800C885C = 0;
            D_800C885D = 0x80;
            if (img) {
                func_80077BE4(img, 0x120, g->m_okX, g->m_buttonY);
                t = TextsGet(gTexts, g->m_okText);
                if (t) {
                    FontDrawText(font, t, g->m_okX + 5, g->m_buttonY);
                }
            }
            found = 0;
            for (i = 0; i < (v->m_views + 1) * 3; i++) {
                WidgetList *o = PageGroupList(v, i, 0);

                if (o && o->m_count && (o->m_widgets[o->m_focus]->m_flags & 0xF) == 1) {
                    found = 1;
                }
            }
            if (found) {
                if (g->m_images[8]) {
                    func_80077BE4(g->m_images[8], 0x120, g->m_nextX, g->m_buttonY);
                }
                t = TextsGet(gTexts, g->m_nextText);
                if (t) {
                    FontDrawText(font, t, g->m_nextX + 5, g->m_buttonY);
                }
            }
            found2 = 0;
            if (g->m_state == 5) {
                for (i = 0; i < 3; i++) {
                    WidgetList *o = PageGroupList(v, i, 0);

                    if (o) {
                        int j;

                        for (j = 0; j < o->m_count; j++) {
                            Widget *e = o->m_widgets[j];

                            if ((e->m_flags & 0xF) && e->m_action == 5) {
                                Cobjet *st = e->m_object;
                                CobjetText *w;

                                w = (e->m_object->m_flags & 1)
                                        ? ((Cobjet2dVFonts *)e->m_object)->m_text
                                        : ((CobjetVFonts *)e->m_object)->m_text;
                                if ((e->m_object->m_flags & 2) && (w->m_flags & 0x400000) &&
                                    ((WidgetText *)e)->m_which > 0) {
                                    found2 = 1;
                                }
                            }
                        }
                    }
                }
            }
            if ((g->m_depth != 1 || found2) && !(g->m_flags & 0x200)) {
                if (g->m_images[9]) {
                    func_80077BE4(g->m_images[9], 0x120, g->m_backX, g->m_buttonY);
                }
                if (!v->m_30_9) {
                    t = TextsGet(gTexts, v->m_title);
                } else {
                    t = TextsGet(gTexts, g->m_backText);
                }
                if (t) {
                    FontDrawText(font, t, g->m_backX + 5, g->m_buttonY);
                }
            }
            if (g->m_buttonBand) {
                u32 *q = (u32 *)gPacketNext;
                u32 *p;

                q[0] = 0x05000000;
                q[1] = 0x2A101010;
                q[2] = XY22(0, g->m_buttonY - 7);
                q[3] = XY22(0x200, g->m_buttonY - 7);
                q[4] = XY22(0, g->m_buttonY + 7);
                do {
                    q[5] = XY22(0x200, g->m_buttonY + 7);
                } while (0);
                ADD_PRIM22E(gOt + 1, gPacketNext);
                // The mode packet as chunk_44's HudFeedDraw writes it: the pointer copied from the
                // reloaded global, the add through it, its step in a do { } while (0)
                p = (u32 *)gPacketNext;
                p[6] = 0x01000000;
                p += 6;
                p[1] = 0xE1000240;
                gPacketNext = (u8 *)p;
                ADD_PRIM22E(gOt + 1, p);
                do {
                    p += 2;
                } while (0);
                gPacketNext = (u8 *)p;
            }
        }
    }
}

void SceneSetPadTypeKey(Scene *g, int player, SceneKeyFn f) {
    g->m_keys[player].m_padType = f;
}

void SceneSetKey(Scene *g, int i, int set, SceneKeyFn f) {
    switch (i) {
    case 0:
        g->m_keys[set].m_digital[0] = f;
        g->m_keys[set].m_analog[0] = f;
        g->m_keys[set].m_digital[1] = f;
        g->m_keys[set].m_analog[1] = f;
        g->m_keys[set].m_digital[2] = f;
        g->m_keys[set].m_analog[2] = f;
        g->m_keys[set].m_digital[3] = f;
        g->m_keys[set].m_analog[3] = f;
        g->m_keys[set].m_digital[5] = f;
        g->m_keys[set].m_analog[5] = f;
        g->m_keys[set].m_digital[4] = f;
        g->m_keys[set].m_analog[4] = f;
        g->m_keys[set].m_digital[6] = f;
        g->m_keys[set].m_analog[6] = f;
        g->m_keys[set].m_digital[7] = f;
        g->m_keys[set].m_analog[7] = f;
        g->m_keys[set].m_digital[13] = f;
        g->m_keys[set].m_analog[13] = f;
        g->m_keys[set].m_digital[8] = f;
        g->m_keys[set].m_analog[8] = f;
        g->m_keys[set].m_digital[12] = f;
        g->m_keys[set].m_analog[12] = f;
        g->m_keys[set].m_digital[14] = f;
        g->m_keys[set].m_analogAny = f;
        break;
    case 21:
        g->m_keys[set].m_digital[14] = f;
        g->m_keys[set].m_analogAny = f;
        break;
    case 1:
        g->m_keys[set].m_digital[0] = f;
        g->m_keys[set].m_analog[0] = f;
        break;
    case 2:
        g->m_keys[set].m_digital[1] = f;
        g->m_keys[set].m_analog[1] = f;
        break;
    case 3:
        g->m_keys[set].m_digital[3] = f;
        g->m_keys[set].m_analog[3] = f;
        break;
    case 4:
        g->m_keys[set].m_digital[2] = f;
        g->m_keys[set].m_analog[2] = f;
        break;
    case 5:
        g->m_keys[set].m_digital[5] = f;
        g->m_keys[set].m_analog[5] = f;
        break;
    case 6:
        g->m_keys[set].m_digital[4] = f;
        g->m_keys[set].m_analog[4] = f;
        break;
    case 7:
        g->m_keys[set].m_digital[6] = f;
        g->m_keys[set].m_analog[6] = f;
        break;
    case 8:
        g->m_keys[set].m_digital[7] = f;
        g->m_keys[set].m_analog[7] = f;
        break;
    case 10:
        g->m_keys[set].m_digital[8] = f;
        g->m_keys[set].m_analog[8] = f;
        break;
    case 11:
        g->m_keys[set].m_digital[10] = f;
        g->m_keys[set].m_analog[10] = f;
        break;
    case 12:
        g->m_keys[set].m_digital[12] = f;
        g->m_keys[set].m_analog[12] = f;
        break;
    case 9:
    case 13:
        g->m_keys[set].m_digital[13] = f;
        g->m_keys[set].m_analog[13] = f;
        break;
    }
}

int SceneGetKey(Scene *g, int kind, int set) {
    int r = 0;

    switch (kind) {
    case 1:
        r = (int)g->m_keys[set].m_digital[0];
        break;
    case 2:
        r = (int)g->m_keys[set].m_digital[1];
        break;
    case 3:
        r = (int)g->m_keys[set].m_digital[3];
        break;
    case 4:
        r = (int)g->m_keys[set].m_digital[2];
        break;
    case 5:
        r = (int)g->m_keys[set].m_digital[5];
        break;
    case 6:
        r = (int)g->m_keys[set].m_digital[4];
        break;
    case 7:
        r = (int)g->m_keys[set].m_digital[6];
        break;
    case 8:
        r = (int)g->m_keys[set].m_digital[7];
        break;
    case 10:
        r = (int)g->m_keys[set].m_digital[8];
        break;
    case 11:
        r = (int)g->m_keys[set].m_digital[10];
        break;
    case 12:
        r = (int)g->m_keys[set].m_digital[12];
        break;
    case 9:
    case 13:
        r = (int)g->m_keys[set].m_digital[13];
        break;
    }
    return r;
}
