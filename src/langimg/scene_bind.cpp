#include "common.h"
#include "langimg/scene.h"
#include "langimg/strutil.h"
#include <stdio.h>

/* chunk_22's last function, built with -fno-gcse
 * (docs/matching/issue-23-langimg-chunk22.md). */

inline void SceneBindings::FindData(const char *name, SceneNamed **out) {
  int i;

  for (i = 0; i < m_dataCount; i++) {
    if (!stricmp(m_data[i].m_name, name)) {
      *out = &m_data[i];
      break;
    }
  }
}

inline void SceneBindings::FindCallback(const char *name, SceneCallback **out) {
  int i;

  for (i = 0; i < m_callbackCount; i++) {
    if (!stricmp(m_callbacks[i].m_name, name)) {
      *out = &m_callbacks[i];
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
    SceneCallback *f;

    m_bindings->FindData(m_pages[i].m_name, &e);
    if (e) {
      m_pages[i].m_data = e->m_value;
    }
    sprintf(buf, "%sHANDLE", m_pages[i].m_name);
    f = 0;
    m_bindings->FindCallback(buf, &f);
    if (f) {
      m_pages[i].m_onHandle = f->m_fn;
    }
    sprintf(buf, "%sDRAW", m_pages[i].m_name);
    f = 0;
    m_bindings->FindCallback(buf, &f);
    if (f) {
      m_pages[i].m_onDraw = f->m_fn;
    }
    sprintf(buf, "%sENDDRAW", m_pages[i].m_name);
    f = 0;
    m_bindings->FindCallback(buf, &f);
    if (f) {
      m_pages[i].m_onEndDraw = f->m_fn;
    }
    sprintf(buf, "%sDISP", m_pages[i].m_name);
    f = 0;
    m_bindings->FindCallback(buf, &f);
    if (f) {
      m_pages[i].m_onDisp = f->m_fn;
    }
  }
}
