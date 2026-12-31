#include "langimg/archive.h"
#include "common.h"
#include "langimg/cdaudio.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/strutil.h"
#include "langimg/vrm.h"
#include <libcd.h>
#include <libetc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The CD reader and MR3.DAT (-G0; archive.h) (docs/source_files.md;
 * docs/matching/issue-73-langimg-chunk72.md) */

void Cd::ReadingBegin(void) { s_reading[0] = 1; }

void Cd::ReadingEnd(void) { s_reading[0] = 0; }

/* The archive's entries' size, ARCHIVE_ENTRY_SIZE_DEFAULT when it gives none.
 */
int Archive::EntrySize() {
  int size = 0;

  if (this) {
    size = m_entrySize;
    if (!size) {
      size = ARCHIVE_ENTRY_SIZE_DEFAULT;
    }
  }
  return size;
}

int Cd::Start(int errorCallback) {
  CdInit();
  CdSetDebug(0);
  CdAudio::Start((void (*)(int))errorCallback);
  if (!ReadVolume()) {
    return -1;
  }
  if (!CdAudio::ReadToc()) {
    return -1;
  }
  return 1;
}

/* A file looked for on the CD, twice. */
CdlFILE *Cd::FindFile(CdlFILE *fp, char *name) {
  int tries;
  CdlFILE *found;

  ReadingBegin();
  VSync(0);
  tries = CD_FIND_TRIES;
  do {
    found = CdSearchFile(fp, name);
  } while (!found && --tries);
  ReadingEnd();
  VSync(0);
  return found;
}

/* size bytes read from loc into buf (allocated if none is given), the sector
 * read again twice on an error. Cd::READ_ARCHIVE reads an archive's header: its
 * first sector gives its size. */
void *Cd::ReadSectors(int mode, CdlLOC *loc, int size, void *buf) {
  u_char param[8];
  CdlLOC pos = *loc;
  int ours = 0;
  int sectors;
  int tries;
  int sectorsLeft;
  int status;
  u8 *dest;

  ReadingBegin();
  VSync(0);
  sectors = (u32)(size + CD_SECTOR_SIZE - 1) >> CD_SECTOR_SHIFT;
  if (!buf) {
    buf = malloc(sectors << CD_SECTOR_SHIFT);
    ours = 1;
    if (!buf) {
      goto out;
    }
  }
  tries = CD_SECTOR_RETRIES;
retry:
  sectorsLeft = sectors;
  dest = (u8 *)buf;
  param[0] = CdlModeSpeed;
  CdControlB(CdlSetmode, param, 0);
  CdControl(CdlReadN, (u_char *)&pos, 0);
  for (sectorsLeft--; sectorsLeft != -1; sectorsLeft--) {
    status = CdReady(0, 0);
    if (status == CdlDiskError) {
    fail:
      if (!tries) {
        break;
      }
      CdControlB(CdlPause, 0, 0);
      tries--;
      goto retry;
    }
    if (status == CdlDataReady) {
      if (CdGetSector(dest, CD_SECTOR_WORDS) != status) {
        goto fail;
      }
      if (mode == READ_ARCHIVE && dest == buf) {
        int len = ((Archive *)buf)->m_count * ((Archive *)buf)->EntrySize();

        size = len + ARCHIVE_HEADER_SIZE;
        sectors = (u32)(len + (ARCHIVE_HEADER_SIZE + CD_SECTOR_SIZE - 1)) >>
                  CD_SECTOR_SHIFT;
        if (ours) {
          realloc(buf, sectors << CD_SECTOR_SHIFT);
        }
        dest = (u8 *)buf;
        sectorsLeft = sectors - 1;
      }
      dest += CD_SECTOR_SIZE;
    }
  }
  CdControlB(CdlPause, 0, 0);
  if (s_readHook[0]) {
    (*s_readHook[0])(buf);
  }
  if (ours) {
    buf = realloc(buf, size);
  }
out:
  ReadingEnd();
  VSync(0);
  return buf;
}

/* The result (found) is set where each search finds it (inside the binary
 * search's loop, its first probe's else and the linear search's loop): set
 * there, its references count at the loops' depth and global alloc gives it
 * $s3 ahead of high and the step. The last entry's address is taken before
 * the first test (last), as the original multiplies it first. Each probe's
 * hash is read into a variable of its own and copied into probeHash
 * (nextHash = probe->m_hash; probeHash = nextHash; if (hash == nextHash) ...),
 * the original's copy in the loop's delay slot: the exit test uses nextHash
 * after the copy, so it lives past it and combine can't merge the load into
 * it. The first probe goes straight into probeHash and the loop is an if
 * around a for (;;). */
/* The entry with this name (any case), by its hash. */
ArchiveEntry *Archive::FindEntry(const char *name) {
  char upperName[0x200];
  ArchiveEntry *found = 0;

  if (this) {
    u8 *entryBytes = (u8 *)m_entries;
    int step = EntrySize();
    u32 left = m_count;
    u32 hash;

    if (*(const s8 *)name == '\\') {
      name++;
    }
    if (left) {
      strcpy(upperName, name);
      strupr(upperName);
      hash = Crc32(upperName, strlen(name), 0);
      if (m_flags & ARCHIVE_FLAG_SORTED) {
        u32 high = left - 1;
        u32 low = 0;
        u32 middle;
        u32 probeHash;
        ArchiveEntry *probe;

        {
          ArchiveEntry *last = (ArchiveEntry *)(entryBytes + high * step);

          if (hash < ((ArchiveEntry *)entryBytes)->m_hash) {
            goto out;
          }
          if (last->m_hash < hash) {
            goto out;
          }
        }
        middle = high >> 1;
        probe = (ArchiveEntry *)(entryBytes + middle * step);
        probeHash = probe->m_hash;
        if (hash != probeHash) {
          for (;;) {
            u32 nextHash;

            if (probeHash < hash) {
              low = middle + 1;
            } else {
              high = middle - 1;
            }
            if (high < low) {
              goto out;
            }
            middle = low + ((high - low) >> 1);
            probe = (ArchiveEntry *)(entryBytes + middle * step);
            nextHash = probe->m_hash;
            probeHash = nextHash;
            if (hash == nextHash) {
              found = probe;
              break;
            }
          }
        } else {
          found = probe;
        }
      } else {
        for (;;) {
          if (hash == ((ArchiveEntry *)entryBytes)->m_hash) {
            found = (ArchiveEntry *)entryBytes;
            break;
          }
          if (!--left) {
            goto out;
          }
          entryBytes += step;
        }
      }
    }
  }
out:
  return found;
}

/* A file's header read; its entries' sectors made positions on the CD. */
Archive *Archive::Open(char *name, void *buf) {
  CdlFILE file;
  Archive *archive = 0;
  u32 i;

  if (Cd::FindFile(&file, name)) {
    int step;
    u8 *entryBytes;

    archive = (Archive *)Cd::ReadSectors(Cd::READ_ARCHIVE, &file.pos,
                                         CD_SECTOR_SIZE, buf);
    step = archive->EntrySize();
    i = 0;
    if (archive->m_count) {
      entryBytes = (u8 *)archive->m_entries;
      do {
        ArchiveEntry *entry = (ArchiveEntry *)entryBytes;

        CdIntToPos(
            CdPosToInt(&file.pos) +
                ((entry->m_offset + CD_SECTOR_SIZE - 1) >> CD_SECTOR_SHIFT),
            &entry->m_loc);
        entryBytes += step;
        i++;
      } while (i < archive->m_count);
    }
  }
  if (archive) {
    archive->m_reserved[0] = 0;
  }
  return archive;
}

/* An entry read into buf (allocated if none is given), read again once if its
 * CRC is wrong; its size to *size. */
void *Archive::LoadEntryData(ArchiveEntry *entry, void *buf, int *size) {
  int tries = 1;
  int ours = buf == 0;
  u32 crc;

again:
  buf = Cd::ReadSectors(Cd::READ_DATA, &entry->m_loc, entry->m_size, buf);
  CrcTableToScratchpad();
  crc = Crc32(buf, entry->m_size, 0);
  CrcTableReset();
  if (entry->m_crc != crc) {
    if (tries) {
      if (ours) {
        free(buf);
        buf = 0;
      }
      tries--;
      goto again;
    }
    printf("Unrecoverable CRC error on block load.\n");
  }
  if (size) {
    *size = entry->m_size;
  }
  return buf;
}

void *Archive::LoadEntry(const char *name, void *buf, int *size) {
  ArchiveEntry *entry = FindEntry(name);

  if (entry) {
    buf = LoadEntryData(entry, buf, size);
  }
  return buf;
}

int Cd::MusicPlay(int *tracks, int count, int mode) {
  return CdAudio::Play(tracks, count, mode);
}

int Cd::MusicStop(int wait) { return CdAudio::Stop(wait); }

int Cd::MusicPrepare(int unused) { return 1; }

void Cd::MusicUpdate(void) { CdAudio::Update(); }

/* The CD reader's file, built with -G0 as the original was (no $gp in its
 * code): its uninitialized globals in .bss (0x800D6000; docs/data_map.md,
 * ".bss"). */
CdReadHook *Cd::s_readHook[1]; // called on what Cd::ReadSectors read
int gUnreadCdWord;             // nothing reads it
