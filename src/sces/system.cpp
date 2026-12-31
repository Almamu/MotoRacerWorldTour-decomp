#include "common.h"
#include "sces/boot.h"
#include "sces/movie.h"
#include <libapi.h>
#include <libcd.h>
#include <libetc.h>
#include <libgpu.h>
#include <libgte.h>
#include <libsnd.h>
#include <libspu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The file's data (0x8019D480-0x8019DB74), in the original's order. Every
 * global has an initialiser: GCC writes those without one after the rest,
 * in the order they were first declared (boot.h's, not the address order).
 * The words nothing reads are named by their address. */
Archive *Archive::s_main = 0;
int D_8019D484 = 0;
int D_8019D488 = 1;
void (**Cd::s_readHook)(void *buf) = 0;
/* A lower-casing table (A-Z and 0xC1-0xDA): nothing reads it. */
u8 D_8019D490[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
    0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23,
    0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B,
    0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67,
    0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73,
    0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B,
    0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77,
    0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83,
    0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B,
    0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
    0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2, 0xB3,
    0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB,
    0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7,
    0xF8, 0xF9, 0xFA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0xE3,
    0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB,
    0xFC, 0xFD, 0xFE, 0xFF,
};
/* CRC-32 (the reflected 0x04C11DB7) */
u32 Crc32Table[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F,
    0xE963A535, 0x9E6495A3, 0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
    0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91, 0x1DB71064, 0x6AB020F2,
    0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9,
    0xFA0F3D63, 0x8D080DF5, 0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
    0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B, 0x35B5A8FA, 0x42B2986C,
    0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423,
    0xCFBA9599, 0xB8BDA50F, 0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924,
    0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D, 0x76DC4190, 0x01DB7106,
    0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D,
    0x91646C97, 0xE6635C01, 0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
    0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457, 0x65B0D9C6, 0x12B7E950,
    0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7,
    0xA4D1C46D, 0xD3D6F4FB, 0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
    0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9, 0x5005713C, 0x270241AA,
    0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81,
    0xB7BD5C3B, 0xC0BA6CAD, 0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A,
    0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683, 0xE3630B12, 0x94643B84,
    0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB,
    0x196C3671, 0x6E6B06E7, 0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC,
    0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5, 0xD6D6A3E8, 0xA1D1937E,
    0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55,
    0x316E8EEF, 0x4669BE79, 0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236,
    0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F, 0xC5BA3BBE, 0xB2BD0B28,
    0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F,
    0x72076785, 0x05005713, 0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38,
    0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21, 0x86D3D2D4, 0xF1D4E242,
    0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69,
    0x616BFFD3, 0x166CCF45, 0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2,
    0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB, 0xAED16A4A, 0xD9D65ADC,
    0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693,
    0x54DE5729, 0x23D967BF, 0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94,
    0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};
short Sound::s_menuVab = 0;
char Sound::s_seqTable[0xB0] = {0}; /* SS_SEQ_TABSIZ for one sequence */
int D_8019DA44 = 1;
int D_8019DA48 = 100;
int D_8019DA4C = 0;
int Graphics::s_drawStartTime = 0;
int Graphics::s_drawSyncTime = 0;
int D_8019DA58 = 0;
volatile int Graphics::s_bufferId = 0;
int D_8019DA60 = 0;
int D_8019DA64 = 0;
int D_8019DA68 = 0;
int D_8019DA6C = 0;
void *D_8019DA70 = 0;
int D_8019DA74[3] = {0};
DRAWENV Graphics::s_drawEnv[2] = {};
DISPENV Graphics::s_dispEnv[2] = {};
int Graphics::s_interlaced = 0;
void *Graphics::s_otBuf = 0;
void *Graphics::s_primBuf = 0;
int Graphics::s_otSize = 0;
int Cd::s_reading = 0;

/* The game's CdAudio::ReadToc (cdaudio.cpp), empty in this build; the caller
 * (Cd::Start) tests what it returns: whatever $v0 holds, as the original has no
 * return statement (the file is built with -Wno-return-type). */
int CdAudio::ReadToc(void) {}

/* Empty in this build; the caller (Cd::Start) tests what it returns (no return
 * statement either). */
int Cd::ReadVolume(void) {}

/* The game's CdAudio::Start (cdaudio.cpp, its argument the error callback),
 * empty in this build. */
void CdAudio::Start(void (*errorCallback)(int)) {}

/* Undoes MR3.DAT's LZSS: a flag byte per 8 items, a set bit is a literal
 * byte, a clear one a 16-bit (offset 12 bits, length 4 bits + 3) copy from
 * the output. Offset 0 ends the stream. Copies are word-wide when the
 * source is at least 4 bytes behind. */
void LzssDecompress(u8 *src, u8 *dst) {
  int bits = 0;
  int flags = 0;
  int offset;
  int length;
  int count;
  u8 *from;
  u32 word;

  do {
    flags >>= 1;
    if (bits == 0) {
      bits = 8;
      flags = *src++;
    }
    bits--;
    if (flags & 1) {
      *dst++ = *src++;
      offset = 1;
    } else {
      length = src[0] | (src[1] << 8);
      offset = length & 0xFFF;
      src += 2;
      if (offset == 0) {
        return;
      }
      length = (length >> 12) + 3;
      from = dst - offset;
      count = (u32)from & 3;
      if (count) {
        count = 4 - count;
        length -= count;
        do {
          *dst++ = *from++;
        } while (--count);
      }
      count = length;
      if (offset >= 5) {
        count &= 3;
        length >>= 2;
        while (length) {
          word = *(u32 *)from;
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
  } while (offset);
}

/* Reads a file of MR3.DAT into dest, or into a new block when dest is 0, and
 * undoes LZSS. The packed data is read to the end of the buffer (moved there
 * first when dest is given) and decompressed towards its start. */
u8 *Archive::LoadFile(const char *name, u8 *dest, u32 *sizeOut) {
  int allocated;
  ArchiveEntry *entry;
  u32 size;
  u32 unpacked;
  u32 avail;
  u8 *buffer;
  u8 *packed, *from, *to;
  u32 count;

  entry = s_main->FindEntry(name);
  allocated = 0;
  size = entry->size;
  if (dest == 0) {
    allocated = 1;
    avail = HeapLargestFree() - 0x10;
    buffer = (u8 *)malloc(avail);
    dest = (u8 *)((u32)(buffer + avail - size - 0x800) & ~3);
  }
  s_main->LoadEntry(name, dest, 0);
  if (*(u32 *)dest == LZSS_MAGIC) {
    if (allocated) {
      size = ((u32 *)dest)[1];
      LzssDecompress(dest + LZSS_HEADER_SIZE, buffer);
    } else {
      count = size;
      from = dest + size;
      unpacked = ((u32 *)dest)[1];
      /* The packed data is moved to end 0x1400 bytes past where the
       * unpacked data will, so decompressing never overtakes it */
      {
        u32 margin = size - 0x1400;
        packed = dest + ((unpacked - margin) & ~3);
      }
      to = packed + size;
      for (; count != 0; count--) {
        *--to = *--from;
      }
      LzssDecompress(packed + LZSS_HEADER_SIZE, dest);
      size = unpacked;
    }
  } else if (allocated) {
    memcpy(buffer, dest, size);
  }
  if (allocated) {
    buffer = (u8 *)realloc(buffer, size);
  }
  if (sizeOut) {
    *sizeOut = size;
  }
  return buffer;
}

/* Reads size bytes at loc into dest (allocated when 0), at double speed,
 * retrying twice on a disc error. READ_ARCHIVE reads an archive's header: its
 * first sector gives the entry table's size, which is what gets read. Then
 * the hook s_readHook, if set, sees the data. */
void *Cd::ReadSectors(int mode, CdlLOC *loc, u32 size, void *dest) {
  u_char param[8];
  CdlLOC pos;
  int allocated = 0;
  u32 sectors;
  int retries;
  int left;
  u8 *out;
  int status;
  u32 entrySize;

  pos = *loc;
  s_reading = 1;
  VSync(0);
  sectors = (size + CD_SECTOR_SIZE - 1) >> CD_SECTOR_SHIFT;
  if (dest == 0) {
    dest = (void *)malloc(sectors << CD_SECTOR_SHIFT);
    allocated = 1;
    if (dest == 0) {
      goto end;
    }
  }
  retries = 2;
retry:
  left = sectors;
  out = (u8 *)dest;
  param[0] = CdlModeSpeed;
  CdControlB(CdlSetmode, param, 0);
  CdControl(CdlReadN, (u_char *)&pos, 0);
  while (--left != -1) {
    status = CdReady(0, 0);
    if (status == CdlDiskError) {
    error:
      if (retries == 0) {
        break;
      }
      CdControlB(CdlPause, 0, 0);
      retries--;
      goto retry;
    }
    if (status == CdlDataReady) {
      if (CdGetSector(out, CD_SECTOR_SIZE / 4) != status) {
        goto error;
      }
      if (mode == READ_ARCHIVE && out == dest) {
        entrySize = 0;
        if (dest) {
          entrySize = ((Archive *)dest)->entrySize;
          if (entrySize == 0) {
            entrySize = ARCHIVE_ENTRY_SIZE_DEFAULT;
          }
        }
        size = ((Archive *)dest)->count * entrySize + ARCHIVE_HEADER_SIZE;
        sectors = (size + CD_SECTOR_SIZE - 1) >> CD_SECTOR_SHIFT;
        if (allocated) {
          realloc(dest, sectors << CD_SECTOR_SHIFT);
        }
        out = (u8 *)dest;
        left = sectors - 1;
      }
      out += CD_SECTOR_SIZE;
    }
  }
  CdControlB(CdlPause, 0, 0);
  if (s_readHook) {
    (*s_readHook)(dest);
  }
  if (allocated) {
    dest = (void *)realloc(dest, size);
  }
end:
  s_reading = 0;
  VSync(0);
  return dest;
}

/* Looks an entry up by name: a leading backslash dropped, upper-cased,
 * CRC-32 hashed, then a binary search when the entries are sorted. */
ArchiveEntry *Archive::FindEntry(const char *name) {
  char upper[512]; // a name's copy
  ArchiveEntry *found = 0;
  ArchiveEntry *entry;
  ArchiveEntry *probe;
  u32 left;
  u32 size;
  u32 stride;
  u32 hash;
  u32 low;
  u32 high;
  u32 mid;

  if (this) {
    size = entrySize;
    entry = entries;
    if (size == 0) {
      size = ARCHIVE_ENTRY_SIZE_DEFAULT;
    }
    stride = size;
    left = count;
    if (*name == '\\') {
      name++;
    }
    if (left) {
      strcpy(upper, name);
      StrUpper(upper);
      hash = Crc32((u8 *)upper, strlen(name), 0);
      if (flags & ARCHIVE_FLAG_SORTED) {
        high = left - 1;
        low = 0;
        probe = (ArchiveEntry *)((u8 *)entry + high * size);
        if (hash >= entry->hash && probe->hash >= hash) {
          mid = high >> 1;
          probe = (ArchiveEntry *)((u8 *)entry + mid * size);
          for (;;) {
            if (hash == probe->hash) {
              found = probe;
              break;
            }
            if (probe->hash < hash) {
              low = mid + 1;
            } else {
              high = mid - 1;
            }
            if (high < low) {
              goto end;
            }
            mid = low + ((high - low) >> 1);
            probe = (ArchiveEntry *)((u8 *)entry + mid * stride);
          }
        }
      } else {
        for (;;) {
          if (hash == entry->hash) {
            found = entry;
            break;
          }
          if (--left == 0) {
            break;
          }
          entry = (ArchiveEntry *)((u8 *)entry + size);
        }
      }
    }
  }
end:
  return found;
}

/* Reads an archive's header sector and turns each entry's byte offset into
 * a CdlLOC. */
Archive *Archive::Open(char *path, void *dest) {
  CdlFILE file;
  CdlFILE *filePtr = &file;
  Archive *arc = 0;
  int tries;
  CdlFILE *found;
  u32 entrySize;
  u32 i;
  ArchiveEntry *entry;

  Cd::s_reading = 1;
  VSync(0);
  tries = 2;
  do {
    found = CdSearchFile(filePtr, path);
    tries--;
  } while (found == 0 && tries != 0);
  Cd::s_reading = 0;
  VSync(0);
  if (found) {
    arc = (Archive *)Cd::ReadSectors(Cd::READ_ARCHIVE, &file.pos,
                                     CD_SECTOR_SIZE, dest);
    entrySize = 0;
    entry = arc->entries;
    if (arc) {
      entrySize = arc->entrySize;
      if (entrySize == 0) {
        entrySize = ARCHIVE_ENTRY_SIZE_DEFAULT;
      }
    }
    for (i = 0; i < arc->count; i++) {
      CdIntToPos(CdPosToInt(&file.pos) +
                     ((entry->loc + CD_SECTOR_SIZE - 1) >> CD_SECTOR_SHIFT),
                 (CdlLOC *)&entry->loc);
      entry = (ArchiveEntry *)((u8 *)entry + entrySize);
    }
  }
  if (arc) {
    arc->reserved[0] = 0;
  }
  return arc;
}

/* Reads an entry into dest (allocated when 0), checking its CRC;
 * one retry. */
void *Archive::LoadEntry(const char *name, void *dest, u32 *size) {
  ArchiveEntry *entry;
  int retries;
  int allocated;

  entry = FindEntry(name);
  retries = 1;
  if (entry) {
    allocated = dest == 0;
  retry:
    dest = Cd::ReadSectors(Cd::READ_DATA, (CdlLOC *)&entry->loc, entry->size,
                           dest);
    if (entry->crc != Crc32((u8 *)dest, entry->size, 0)) {
      if (retries) {
        if (allocated) {
          free(dest);
          dest = 0;
        }
        retries--;
        goto retry;
      }
      printf("Unrecoverable CRC error on block load.\n");
    }
    if (size) {
      *size = entry->size;
    }
  }
  return dest;
}

int Cd::Start(int errorCallback) {
  CdInit();
  CdSetDebug(0);
  CdAudio::Start((void (*)(int))errorCallback);
  if (ReadVolume() == 0) {
    return -1;
  }
  if (CdAudio::ReadToc() == 0) {
    return -1;
  }
  return 1;
}

/* CRC-32 of len bytes at p, continuing from crc: bytes up to a word
 * boundary, then whole words, then the rest of the last word. */
u32 Crc32(u8 *data, s32 len, u32 crc) {
  u32 *table = Crc32Table;
  s32 count;
  s32 word;

  if ((s32)data & 3) {
    count = 4 - ((s32)data & 3);
    while (len != 0) {
      if (count == 0)
        break;
      count--;
      crc = table[(*data++ ^ crc) & 0xFF] ^ (crc >> 8);
      len--;
    }
  }
  count = len & 3;
  len >>= 2;
  while (len != 0) {
    word = *(s32 *)data;
    data += 4;
    len--;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
    word >>= 8;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
    word >>= 8;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
    word >>= 8;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
  }
  if (count != 0) {
    word = *(s32 *)data;
    do {
      crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
      word >>= 8;
    } while (--count);
  }
  return crc;
}

/* Upper-cases s in place. */
char *StrUpper(char *str) {
  char *c = str;

  while (*c) {
    if (*c >= 'a' && *c <= 'z') {
      *c -= 'a' - 'A';
    }
    c++;
  }
  return str;
}

/* Sound off: reverb, master volume, the menu bank, then libsnd. */
void Sound::End(void) {
  SsUtReverbOff();
  SpuClearReverbWorkArea(5);
  SsUtSetReverbType(SS_REV_TYPE_OFF);
  SsUtSetReverbDepth(0, 0);
  SsSetMVol(0, 0);
  if (s_menuVab != -1) {
    SsVabClose(s_menuVab);
  }
  SsEnd();
  SsQuit();
}

// The message MenuVabTransfer prints, in .rodata before Init's literal
// as the original's (a literal in the printf would come after it; a const
// array, GCC 2.91's C++ writes the string out a second time as a literal)
char gVabTransBodyFailedMessage[] __attribute__((section(".rodata"))) =
    "VAB trans body failed\n";

/* libsnd on, reverb off, and the menu sound bank's header opened. */
int Sound::Init(void) {
  SsInit();
  SsUtReverbOff();
  SpuClearReverbWorkArea(5);
  SsUtSetReverbType(SS_REV_TYPE_OFF);
  SsUtSetReverbDepth(0, 0);
  SsSetTableSize(s_seqTable, 1, 1);
  SsSetTickMode(SS_TICK60);
  SsStart();
  s_menuVab = SsVabOpenHead(gMenuVh, -1);
  if (s_menuVab == -1) {
    printf("VAB header open failed\n");
    return -1;
  }
  return 0;
}

/* Master volume to full. */
void Sound::VolumeMax(void) { SsSetMVol(SOUND_VOLUME_MAX, SOUND_VOLUME_MAX); }

/* Reverb on: type 5, depth 32. */
void Sound::ReverbOn(void) {
  SsUtReverbOff();
  SpuClearReverbWorkArea(5);
  SsUtSetReverbType(SS_REV_TYPE_HALL);
  SsUtSetReverbDepth(32, 32);
  SsUtReverbOn();
}

/* Reverb off. */
void Sound::ReverbOff(void) {
  SsUtReverbOff();
  SpuClearReverbWorkArea(5);
  SsUtSetReverbType(SS_REV_TYPE_OFF);
  SsUtSetReverbDepth(0, 0);
}

/* Sends the menu sound bank's body to the SPU; -1 if there's none or it
 * fails. The unused buffer is in the original's stack frame too. */
int Sound::MenuVabTransfer(void) {
  char buf[128] UNUSED;

  if (s_menuVab == -1) {
    return -1;
  }
  if (SsVabTransBody(gMenuVb, s_menuVab) == s_menuVab) {
    SsVabTransCompleted(SS_WAIT_COMPLETED);
    return 0;
  }
  printf(gVabTransBodyFailedMessage);
  return -1;
}

/* Graphics: the double-buffered draw and display environments (one above
 * the other unless h > 256), PAL/NTSC, the screen position (-1: default),
 * then the ordering table and the primitive buffer. 0 if out of memory.
 * The unused RECT is in the original's frame too. */
int Graphics::Init(int x, int y, int width, int height, int mode, int otSize,
                   int primCount, int clear) {
  RECT unused UNUSED;
  DRAWENV *draw;

  ResetGraph(3);
  SetGraphDebug(0);
  EnterCriticalSection();
  VSyncCallback(VSyncCb);
  DrawSyncCallback(DrawSyncCb);
  ExitCriticalSection();
  InitGeom();
  SetGeomScreen(256);
  if (height <= 256) {
    SetDefDrawEnv(&s_drawEnv[0], 0, 0, width, height);
    SetDefDrawEnv(&s_drawEnv[1], 0, 256, width, height);
    SetDefDispEnv(&s_dispEnv[0], 0, 256, width, height);
    SetDefDispEnv(&s_dispEnv[1], 0, 0, width, height);
    s_interlaced = 0;
  } else {
    SetDefDrawEnv(&s_drawEnv[0], 0, 0, width, height);
    SetDefDrawEnv(&s_drawEnv[1], 0, 0, width, height);
    SetDefDispEnv(&s_dispEnv[0], 0, 0, width, height);
    SetDefDispEnv(&s_dispEnv[1], 0, 0, width, height);
    s_interlaced = 1;
  }
  s_drawEnv[0].isbg = s_drawEnv[1].isbg = 0;
  s_drawEnv[0].r0 = 0;
  s_drawEnv[0].g0 = 0;
  s_drawEnv[0].b0 = 0;
  draw = &s_drawEnv[1];
  draw->r0 = 0;
  draw->g0 = 0;
  draw->b0 = 0;
  if (mode & 1) {
    SetVideoMode(MODE_PAL);
    s_dispEnv[0].screen.w = s_dispEnv[1].screen.w = 256;
    s_dispEnv[0].screen.h = s_dispEnv[1].screen.h = 256;
  } else if (mode & 2) {
    SetVideoMode(MODE_NTSC);
  }
  if (x == -1) {
    s_dispEnv[0].screen.x = s_dispEnv[1].screen.x = 0;
  } else {
    s_dispEnv[0].screen.x = s_dispEnv[1].screen.x = x;
  }
  if (y == -1) {
    s_dispEnv[0].screen.y = s_dispEnv[1].screen.y = 14;
  } else {
    s_dispEnv[0].screen.y = s_dispEnv[1].screen.y = y;
  }
  if (clear) {
    ClearVram();
    PutDrawEnv(&s_drawEnv[s_bufferId]);
    PutDispEnv(&s_dispEnv[s_bufferId]);
  }
  SetDispMask(1);
  s_otSize = otSize;
  // malloc called as returning int, as Init was built (with stdlib.h's
  // void * the registers after the two calls differ)
  s_otBuf = (void *)((int (*)(u32))malloc)(otSize * 2);
  if (s_otBuf == 0) {
    return 0;
  }
  D_8019DA70 = s_otBuf;
  s_primBuf = (void *)((int (*)(u32))malloc)(primCount * 20);
  if (s_primBuf == 0) {
    return 0;
  }
  D_8019DA68 = 0;
  return 1;
}

/* Waits for the frame, then shows the buffer just drawn. */
void Graphics::Flip(void) {
  DrawSync(0);
  VSync(0);
  PutDrawEnv(&s_drawEnv[s_bufferId]);
  PutDispEnv(&s_dispEnv[s_bufferId]);
  s_bufferId ^= 1;
}

int Graphics::End(void) {
  EnterCriticalSection();
  VSyncCallback(0);
  DrawSyncCallback(0);
  ExitCriticalSection();
  D_8019DA60 = 0;
  D_8019DA64 = 0;
  D_8019DA68 = 0;
  free(s_otBuf);
  free(s_primBuf);
  return 1;
}

/* Clears VRAM, and copies line 510 to 511. */
void Graphics::ClearVram(void) {
  RECT rect;

  DrawSync(0);
  rect.x = 0;
  rect.y = 0;
  rect.w = 640;
  rect.h = 512;
  ClearImage(&rect, 0, 0, 0);
  rect.x = 0;
  rect.y = 510;
  rect.w = 640;
  rect.h = 1;
  MoveImage(&rect, 0, 511);
  DrawSync(0);
}

/* The frame's drawing time: vblanks since s_drawStartTime. */
void Graphics::DrawSyncCb(void) { s_drawSyncTime = VSync(1) - s_drawStartTime; }

void Graphics::VSyncCb(void) {}
