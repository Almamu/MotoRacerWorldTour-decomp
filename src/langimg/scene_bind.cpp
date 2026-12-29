#include "common.h"
#include "langimg/scene.h"
#include "langimg/strutil.h"

/* chunk_22's last function, built with -fno-gcse
 * (docs/matching/issue-23-langimg-chunk22.md). */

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
void Scene::BindPages() {
  int i;

  if (!m_bindings) {
    return;
  }
  for (i = 0; i < m_pageCount; i++) {
    char buf[0x40];
    SceneNamed *e = 0;
    SceneNamed *f;

    FindA22(m_bindings, m_pages[i].m_name, &e);
    if (e) {
      m_pages[i].m_data = e->m_value;
    }
    sprintf(buf, "%sHANDLE", m_pages[i].m_name);
    f = 0;
    FindB22(m_bindings, buf, &f);
    if (f) {
      m_pages[i].m_onHandle = (void (*)(Scene *))f->m_value;
    }
    sprintf(buf, "%sDRAW", m_pages[i].m_name);
    f = 0;
    FindB22(m_bindings, buf, &f);
    if (f) {
      m_pages[i].m_onDraw = (void (*)(Scene *))f->m_value;
    }
    sprintf(buf, "%sENDDRAW", m_pages[i].m_name);
    f = 0;
    FindB22(m_bindings, buf, &f);
    if (f) {
      m_pages[i].m_onEndDraw = (void (*)(Scene *))f->m_value;
    }
    sprintf(buf, "%sDISP", m_pages[i].m_name);
    f = 0;
    FindB22(m_bindings, buf, &f);
    if (f) {
      m_pages[i].m_onDisp = (void (*)(Scene *))f->m_value;
    }
  }
}
