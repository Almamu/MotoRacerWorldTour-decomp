#include "langimg/cobjet.h"
#include "langimg/strutil.h"
#include <string.h>

/* A name kept as a copy of its string (CName) and the base of named objects
 * (CNamed): the head of the Cobjet file's original object, after the UI
 * list's file, before Cobjet's code (cobjet.cpp)
 * (docs/matching/issue-3-langimg-chunk02.md). */

CName::CName() { m_str = 0; }

CName::~CName() {
  if (m_str) {
    delete m_str;
    m_str = 0;
  }
}

void CName::Set(const char *str) {
  if (str) {
    if (m_str) {
      delete m_str;
      m_str = 0;
    }
    int len = strlen(str) + 1;
    m_str = new char[len];
    strncpy(m_str, str, len);
    m_str[len - 1] = 0;
  }
}

char *CName::Get() { return m_str; }

int CName::Equals(const char *str, int len, int unused) {
  return strnicmp(str, m_str, len) == 0;
}

CNamed::CNamed() { m_flags = 0; }
