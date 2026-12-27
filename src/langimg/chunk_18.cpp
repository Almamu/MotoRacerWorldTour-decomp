#include "common.h"
#include "psyq.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/seq.h"
#include "langimg/menu.h"
#include "match.h"

/* The game's code built with GCC 2.91.66 (docs/matching/issue-19-langimg-chunk18.md). */

extern "C" {
// A point of a shape (0x54 bytes)
// A shape placed by its matrix
// Three signed 10-bit values in a word

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
}

void ControlListStep(WidgetControl *o, ScenePage *s, int dir, Widget *it) {
    int wrapped = 0;
    int back = 0;

    if (dir) {
        SceneList *p = PageFindList(s, o->m_0C);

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
                if (o->m_31) {
                    int d = o->m_prevIndex;

                    if (d != -1 && o->m_32) {
                        o->m_index = d;
                    }
                }
                o->m_32 = 0;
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
                if (o->m_31) {
                    int d = o->m_prevIndex;

                    back = 1;
                    if (d != -1 && !o->m_32) {
                        o->m_index = d;
                    }
                }
                o->m_32 = 1;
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
