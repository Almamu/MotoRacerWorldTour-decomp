#include "langimg/vrm.h"
#include "langimg/archive.h"
#include "langimg/font.h"
#include "langimg/ui.h"
#include <stdlib.h>

/* The texture bank (Vrm: a pack's chunks found, loaded, freed), the end of
 * the world's renderer's original object (render_world.cpp, screen.cpp before
 * it), with that object's data. */

/* The entry with this id, or 0. */
VrmChunk *Vrm::FindChunk(int hash) {
  int i;
  VrmChunk *chunk = 0;

  for (i = 0; i < gVrmChunkCount; i++) {
    if (gVrmChunks[i].m_hash == hash) {
      chunk = &gVrmChunks[i];
      break;
    }
  }
  return chunk;
}

/* A pack loaded: its entries, an image sent to VRAM, the rest freed; the
 * LPAL entries' pointers made absolute. The count's and the entries'
 * stores are volatile so they keep their order, the entries' after file[1]'s
 * load, as the original's (for GCC the loads through file never alias the
 * globals, since file's base is the call's $v0). The entries' pointer entries
 * is set
 * only once: as a pseudo set once, sched1 raises its priority, and it goes
 * under DrawSync's $a0 = 0 as the original's. */
int Vrm::Load(const char *name) {
  int size;
  int *file = (int *)Archive::LoadFile(name, 0, &size);
  char *rect;
  int offset;
  char *pixels;
  int i;
  int count;
  int imageEnd;
  int entries; // the entries
  int entriesSize;
  int data;
  int remaining;
  int fileSize;
  int imageStart;
  int tableSize;

  entries = (int)(file + 2);
  gVrm = file;
  count = file[0];
  *(volatile int *)&gVrmChunkCount = count;
  /* The size cut to the image's end: size - (size - (imageStart + 16)),
   * which the original computes. Written as one expression it folds to
   * imageStart + 16; with the inner size updated in place (remaining) and the
   * outer a copy (fileSize), combine can't substitute the copy across
   * remaining's update. */
  remaining = size;
  imageEnd = file[1];
  *(VrmChunk *volatile *)&gVrmChunks = (VrmChunk *)entries;
  entriesSize = count * sizeof(VrmChunk);
  data = entries + entriesSize;
  gVrmData = (char *)data;
  fileSize = remaining;
  imageStart = imageEnd + entriesSize;
  offset = imageStart + 8;
  rect = (char *)file + offset;
  offset = imageStart + 16;
  pixels = (char *)file + offset;
  tableSize = entriesSize + 16;
  imageEnd += tableSize;
  remaining -= imageEnd;
  size = fileSize - remaining;
  DrawSync(0);
  LoadImage((RECT *)rect, (u_long *)pixels);
  DrawSync(0);
  gVrm = realloc(gVrm, size);
  for (i = 0; i < gVrmChunkCount; i++) {
    if (gVrmChunks[i].m_tag == VRM_TAG_LPAL) {
      int *palette = (int *)(gVrmData + gVrmChunks[i].m_offset);

      palette[2] = (int)gVrmData + palette[2];
    }
  }
  return 1;
}

int Vrm::Free() {
  if (gVrm) {
    free(gVrm);
    gVrm = 0;
  }
  return 1;
}

/* The original object's data (0x800C8D8C): the kerning tables (font.h),
 * the screen drawn to (screen.cpp's) and the texture bank */
struct KernTables *KernTables::s_instance = 0;
Screen *gScreen = 0;
void *gVrm = 0;
