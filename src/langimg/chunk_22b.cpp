#include "common.h"
#include "langimg/strutil.h"
#include "langimg/scene.h"

/* chunk_22's last function, built with -fno-gcse
 * (docs/matching/issue-23-langimg-chunk22.md). */

extern char gCallbackHandleFormat[];
extern char gCallbackDrawFormat[];
extern char gCallbackEndDrawFormat[];
extern char gCallbackDispFormat[];

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
}

// The page data named so, or 0
static inline void FindA22(SceneBindings *t, char *name, SceneNamed **out) {
    int i;

    for (i = 0; i < t->m_dataCount; i++) {
        if (!stricmp(t->m_data[i].m_name, name)) {
            *out = &t->m_data[i];
            break;
        }
    }
}

// The frame callback named so, or 0
static inline void FindB22(SceneBindings *t, char *name, SceneNamed **out) {
    int i;

    for (i = 0; i < t->m_callbackCount; i++) {
        if (!stricmp(t->m_callbacks[i].m_name, name)) {
            *out = &t->m_callbacks[i];
            break;
        }
    }
}

/* Each of the scene's pages given its data, bound by its name, and its four
 * frame callbacks, bound by %sHANDLE, %sDRAW, %sENDDRAW and %sDISP. */
void SceneBindPages(Scene *s) {
    int i;

    if (!s->m_bindings) {
        return;
    }
    for (i = 0; i < s->m_pageCount; i++) {
        char buf[0x40];
        SceneNamed *e = 0;
        SceneNamed *f;

        FindA22(s->m_bindings, s->m_pages[i].m_name, &e);
        if (e) {
            s->m_pages[i].m_data = e->m_value;
        }
        sprintf(buf, gCallbackHandleFormat, s->m_pages[i].m_name);
        f = 0;
        FindB22(s->m_bindings, buf, &f);
        if (f) {
            s->m_pages[i].m_onHandle = (void (*)(Scene *))f->m_value;
        }
        sprintf(buf, gCallbackDrawFormat, s->m_pages[i].m_name);
        f = 0;
        FindB22(s->m_bindings, buf, &f);
        if (f) {
            s->m_pages[i].m_onDraw = (void (*)(Scene *))f->m_value;
        }
        sprintf(buf, gCallbackEndDrawFormat, s->m_pages[i].m_name);
        f = 0;
        FindB22(s->m_bindings, buf, &f);
        if (f) {
            s->m_pages[i].m_onEndDraw = (void (*)(Scene *))f->m_value;
        }
        sprintf(buf, gCallbackDispFormat, s->m_pages[i].m_name);
        f = 0;
        FindB22(s->m_bindings, buf, &f);
        if (f) {
            s->m_pages[i].m_onDisp = (void (*)(Scene *))f->m_value;
        }
    }
}
