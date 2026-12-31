#include "langimg/archive.h"
#include <stdlib.h>

/* The archive's packed files: LZSS data unpacked, and Archive::LoadFile, which
 * reads a file of MR3.DAT and unpacks it (in place, when given a buffer). They
 * start the game state's original object, before the game state's own code
 * (gamestate.cpp); Archive's other methods are archive.cpp's
 * (docs/source_files.md). */

/* count bytes copied backwards. */
void MemCopyBack(u8 *dst, u8 *src, int count) {
  dst += count;
  src += count;
  while (count) {
    *--dst = *--src;
    count--;
  }
}

/* LZ data unpacked: 8 flags to a byte, a literal byte or a 12-bit distance
 * and a 4-bit length (+3). */
void LzssDecompress(u8 *src, u8 *dst) {
  int bits = 0;
  int flags = 0;
  int dist;

  do {
    flags >>= 1;
    if (!bits) {
      bits = LZSS_FLAGS_PER_BYTE;
      flags = *src++;
    }
    bits--;
    if (flags & 1) {
      *dst++ = *src++;
      dist = 1;
    } else {
      // the copy's code, then its length
      int length = src[0] | (src[1] << 8);
      u8 *from;
      int count;

      dist = length & LZSS_DISTANCE_MASK;
      src += 2;
      if (!dist) {
        return;
      }
      length = (length >> LZSS_LENGTH_SHIFT) + LZSS_MIN_LENGTH;
      from = dst - dist;
      // bytes up to the source's word, then words (when the copy doesn't
      // overlap within one), then the rest
      count = (u32)from & 3;
      if (count) {
        count = 4 - count;
        length -= count;
        do {
          *dst++ = *from++;
        } while (--count);
      }
      count = length;
      if (dist >= 5) {
        count &= 3;
        length >>= 2;
        while (length) {
          u32 word = *(u32 *)from;

          from += 4;
          STORE_UNALIGNED(dst, word);
          dst += 4;
          length--;
        }
      }
      while (count) {
        *dst++ = *from++;
        count--;
      }
    }
  } while (dist);
}

void Archive::OpenMain(void) { s_main[0] = Open("\\MR3.DAT;1", 0); }

void *Archive::LoadFile(const char *name, void *buf, int *size) {
  u8 *data;
  int fileSize = s_main[0]->FindEntry(name)->m_size;
  int allocated = 0;

  if (!buf) {
    int avail;

    allocated = 1;
    avail = HeapLargestFree() - ARCHIVE_HEAP_SLACK;
    data = (u8 *)malloc(avail);
    // read at the block's end, a sector below it (the read is by sectors)
    buf = (void *)((u32)(data + avail - fileSize - CD_SECTOR_SIZE) & ~3);
  }
  s_main[0]->LoadEntry(name, buf, 0);
  if (*(int *)buf == LZSS_MAGIC) {
    if (allocated) {
      fileSize = ((int *)buf)[1];
      LzssDecompress((u8 *)buf + 8, data);
    } else {
      int unpackedSize = ((int *)buf)[1];
      int packedSpan = fileSize - LZSS_IN_PLACE_SLACK;
      u8 *packed = (u8 *)buf + ((unpackedSize - packedSpan) & ~3);

      MemCopyBack(packed, (u8 *)buf, fileSize);
      LzssDecompress(packed + 8, (u8 *)buf);
      fileSize = unpackedSize;
    }
  } else if (allocated) {
    memcpy(data, buf, fileSize);
  }
  if (allocated) {
    data = (u8 *)realloc(data, fileSize);
  }
  if (size) {
    *size = fileSize;
  }
  return data;
}
