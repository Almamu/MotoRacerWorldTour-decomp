#include "langimg/sdf.h"
#include "common.h"
#include "langimg/archive.h"
#include "langimg/loading.h"
#include "langimg/module.h"
#include "langimg/strutil.h"
#include <stdlib.h>
#include <string.h>

/* Small helpers: strings, relocations, a global object
 * (docs/matching/issue-75-langimg-chunk74.md) */

void Game::FrameEndHook(int unused) {}

/* Relocates: each offset's word gets the base added. */
int Sdf::Relocate(u8 *base, int *offsets, int count) {
  int i;

  for (i = 0; i < count; i++) {
    *(int *)(base + *offsets++) += (int)base;
  }
  return 1;
}

/* A module loaded and linked: its exports given out, its relocations done,
 * its imports looked up by name, and its entry points given out; 0 when any
 * of it fails. */
int Sdf::Load(const char *name, void **out, int rootCount, SdfClass *classes,
              int classCount, SdfExport *exports, int unused) {
  int loaded = 0;
  u8 *base = 0;
  int *cursor;
  int exportCount, i;
  int relocCount, importCount, nameCount;
  int size;
  int *file;
  int *relocs, *imports;
  char *names;
  int *roots;

  file = (int *)Archive::LoadFile(name, 0, 0);
  if (file && !bcmp(file, "SDF0", SDF_MAGIC_LENGTH)) {
    int exportIndex;

    base = (u8 *)(file + SDF_HEADER_WORDS);
    size = file[1];
    cursor = (int *)(base + size);
    exportCount = *cursor++;
    for (exportIndex = 0; exportIndex < exportCount; exportIndex++) {
      *exports[exportIndex].m_ptr = base + *cursor++;
    }
    for (exportIndex = 0; exportIndex < exportCount; exportIndex++) {
      *exports[exportIndex].m_size = *cursor++;
    }
    relocCount = *cursor++;
    importCount = *cursor++;
    nameCount = *cursor++;
    if (*cursor++ == rootCount) {
      relocs = cursor;
      imports = relocs + relocCount;
      names = (char *)(imports + importCount);
      roots = (int *)(names + nameCount * SDF_CLASS_NAME_LENGTH);
      loaded = (int)file;
    }
  }
  if (loaded) {
    Relocate(base, relocs, relocCount);
    for (i = 0; i < importCount; i++) {
      int found = 0;
      int nameIndex = *(int *)(base + imports[i]);
      int j;

      for (j = 0; j < classCount; j++) {
        if (!strcmp(names + nameIndex * SDF_CLASS_NAME_LENGTH,
                    classes[j].m_name)) {
          found = 1;
          *(int *)(base + imports[i]) = classes[j].m_vtable;
          break;
        }
      }
      if (!found) {
        loaded = 0;
        break;
      }
    }
    if (loaded) {
      for (i = 0; i < rootCount; i++) {
        if (roots[i] != -1) {
          *(u8 **)out[i] = base + roots[i];
        } else {
          *(u8 **)out[i] = 0;
        }
      }
      loaded = (int)realloc(file, size + SDF_HEADER_WORDS * sizeof(int));
    }
  }
  return loaded;
}
