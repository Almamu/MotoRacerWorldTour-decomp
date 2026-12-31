#include "langimg/sdf.h"
#include "common.h"
#include "langimg/archive.h"
#include "langimg/display.h"
#include "langimg/keyseq.h"
#include "langimg/loading.h"
#include "langimg/module.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/* Small helpers: strings, relocations, a global object
 * (docs/matching/issue-75-langimg-chunk74.md) */

void Game::FrameEndHook(int a) {}

/* Relocates: each offset's word gets the base added. */
int Sdf::Relocate(u8 *base, int *offs, int n) {
  int i;

  for (i = 0; i < n; i++) {
    *(int *)(base + *offs++) += (int)base;
  }
  return 1;
}

/* A module loaded and linked: its exports given out, its relocations done,
 * its imports looked up by name, and its entry points given out; 0 when any
 * of it fails. */
int Sdf::Load(const char *name, void **out, int n, SdfClass *syms, int nsyms,
              SdfExport *exps, int unused) {
  int ok = 0;
  u8 *base = 0;
  int *p;
  int cnt, i;
  int nrel, nimp, nstr;
  int size;
  int *buf;
  int *rel, *imp;
  char *strs;
  int *ents;

  buf = (int *)Archive::LoadFile(name, 0, 0);
  if (buf && !bcmp(buf, "SDF0", 4)) {
    int e;

    base = (u8 *)(buf + 2);
    size = buf[1];
    p = (int *)(base + size);
    cnt = *p++;
    for (e = 0; e < cnt; e++) {
      *exps[e].m_ptr = base + *p++;
    }
    for (e = 0; e < cnt; e++) {
      *exps[e].m_size = *p++;
    }
    nrel = *p++;
    nimp = *p++;
    nstr = *p++;
    if (*p++ == n) {
      rel = p;
      imp = rel + nrel;
      strs = (char *)(imp + nimp);
      ents = (int *)(strs + nstr * SdfClass::NAME_LENGTH);
      ok = (int)buf;
    }
  }
  if (ok) {
    Relocate(base, rel, nrel);
    for (i = 0; i < nimp; i++) {
      int found = 0;
      int k = *(int *)(base + imp[i]);
      int j;

      for (j = 0; j < nsyms; j++) {
        if (!strcmp(strs + k * SdfClass::NAME_LENGTH, syms[j].m_name)) {
          found = 1;
          *(int *)(base + imp[i]) = syms[j].m_vtable;
          break;
        }
      }
      if (!found) {
        ok = 0;
        break;
      }
    }
    if (ok) {
      for (i = 0; i < n; i++) {
        if (ents[i] != -1) {
          *(u8 **)out[i] = base + ents[i];
        } else {
          *(u8 **)out[i] = 0;
        }
      }
      ok = (int)realloc(buf, size + 8);
    }
  }
  return ok;
}
