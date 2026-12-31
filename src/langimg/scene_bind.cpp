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
    char name[0x40];
    SceneNamed *data = 0;
    SceneCallback *callback;

    m_bindings->FindData(m_pages[i].m_name, &data);
    if (data) {
      m_pages[i].m_data = data->m_value;
    }
    sprintf(name, "%sHANDLE", m_pages[i].m_name);
    callback = 0;
    m_bindings->FindCallback(name, &callback);
    if (callback) {
      m_pages[i].m_onHandle = callback->m_fn;
    }
    sprintf(name, "%sDRAW", m_pages[i].m_name);
    callback = 0;
    m_bindings->FindCallback(name, &callback);
    if (callback) {
      m_pages[i].m_onDraw = callback->m_fn;
    }
    sprintf(name, "%sENDDRAW", m_pages[i].m_name);
    callback = 0;
    m_bindings->FindCallback(name, &callback);
    if (callback) {
      m_pages[i].m_onEndDraw = callback->m_fn;
    }
    sprintf(name, "%sDISP", m_pages[i].m_name);
    callback = 0;
    m_bindings->FindCallback(name, &callback);
    if (callback) {
      m_pages[i].m_onDisp = callback->m_fn;
    }
  }
}
