#include "common.h"
#include "langimg/strutil.h"
#include "langimg/seq.h"
#include "langimg/menu.h"

extern "C" {
int func_800804B8(s8 c);
int sprintf(char *s, const char *f, ...);
extern char D_800C4D7C[];
extern char D_800C4D80[];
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
                ((CobjetVFonts *)n->m_object)->m_colour = it->m_0Ci[0];
            }
            break;
        case 2: {
            Cobjet *h = CobjetListFind(x->m_objects, it->m_0C, strlen(it->m_0C));

            CobjetInterfaceRemove(x->m_objects, (CobjetInterface *)h);
            CobjetInterfaceInsert(x->m_objects, (CobjetInterface *)h, n->m_object);
            CobjetRestartAnims(h, -1);
            break;
        }
        case 3:
            ControlListStep(it, x, a, n);
            break;
        case 5: {
            WidgetList *g = x->m_groups[it->m_0Ci[1]].m_lists;

            if (g) {
                WidgetList *e = &g[it->m_0Ci[0]];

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
            h = CobjetListFind(x->m_objects, it->m_0C, strlen(it->m_0C));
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
            if (p->m_31) {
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
            if (p->m_31) {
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
            SceneList *x = PageFindList(v, p->m_0C);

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
                    Cobjet *h = CobjetListFind(x->m_objects, it->m_0C, strlen(it->m_0C));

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
                    SceneList *pg = PageFindList(x, it->m_0C);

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
            if (p->m_31) {
                int v = ScriptEval(p->m_init);

                p->m_scroll = v;
                p->m_index = v;
                p->m_32 = 1;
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
        c->m_letter = func_800804B8(c->m_letters[i]);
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
            sprintf(c->m_letters, D_800C4D7C, *e->m_var);
        }
    }
    if (e->m_seq[0]) {
        char buf[0x100];
        PageEvent *r;

        v = View19Of(g);
        sprintf(buf, D_800C4D80, v->m_name, (char *)e->m_seq);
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
