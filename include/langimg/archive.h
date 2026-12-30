#ifndef LANGIMG_ARCHIVE_H
#define LANGIMG_ARCHIVE_H

// The CD reader and MR3.DAT, the archive the game's files are read from
// (chunks 71-72; docs/formats/mr3dat.md). The names follow the boot
// executable's copy of the same code (include/sces/boot.h).

#include "common.h"
#include "psyq.h"

#ifdef __cplusplus
extern "C" {
#endif

// An archive's entry
struct ArchiveEntry {
  u32 m_crc;  // CRC-32 of the stored data
  int m_size; // the stored size
  union {
    u32 m_offset; // its offset in the archive
    CdlLOC m_loc; // once opened (OpenArchive), its place on the CD
  };
  u32 m_hash; // its upper-cased name's CRC-32
};

// An archive's header, then its entries
struct Archive {
  enum { FLAG_SORTED = 8 };           // m_flags: the entries sorted by hash
  enum { ENTRY_SIZE_DEFAULT = 0x30 }; // when m_entrySize is 0

  u32 m_count;
  u16 m_flags;     // FLAG_*
  u16 m_entrySize; // 0: ENTRY_SIZE_DEFAULT
  int m_08;        // only written, never read
  int m_0C;        // no use as a field (only its place in the struct)
  // 0x10: the entries, EntrySize bytes apart (0x30 by default, of which
  // ArchiveEntry is the start)
  ArchiveEntry m_entries[1];

  // The entries' size (0x30 when the header gives none)
  int EntrySize();
  // The entry with this name (any case), by its hash
  ArchiveEntry *FindEntry(char *name);
  // An entry read into buf (allocated if none is given), read again once if
  // its CRC is wrong; its size to *out
  void *LoadEntryData(ArchiveEntry *e, void *buf, int *out);
  // The same, by name
  void *LoadEntry(char *name, void *buf, int *out);
};

typedef void (*CdReadHook)(void *buf);

// Read as arrays of unknown size, used as [0] (their addresses taken apart)
extern int gCdReading[];          // a CD read is going on
extern CdReadHook *gCdReadHook[]; // called on what CdReadSectors read
extern Archive *gArchive[];       // MR3.DAT

void CdReadingBegin(void);
void CdReadingEnd(void);
// name looked for on the CD, twice
CdlFILE *CdFindFile(CdlFILE *fp, char *name);
// size bytes read from loc into buf (allocated if none is given), retried
// twice on an error; CD_READ_ARCHIVE reads an archive's header, sized by its
// first sector
enum { CD_READ_DATA, CD_READ_ARCHIVE = 2 }; // CdReadSectors' mode
void *CdReadSectors(int mode, CdlLOC *loc, int size, void *buf);

// An archive's header read, its entries' offsets made places on the CD
Archive *OpenArchive(char *name, void *buf);

// chunk_65's direct reads of the CD's sectors (CdControlB), and its volume
// descriptor (ISO 9660: sector 16), read once at start-up (chunk_72), kept in
// chunk_65's file statics

extern const char gCdRootPath[]; // "\\"

// The volume descriptor read and kept; the path reset to the root's
int CdReadVolume(void);
int CdShellOpen(void); // the drive's shell is open
// n sectors read from pos at double speed; 0 on a disk error
int CdReadRaw(int pos, u32 *buf, int n);
// The same, tried 20 times: the drive started again when its shell was
// opened, and for the last ten tries
int CdReadRawRetry(int pos, u32 *buf, int n);

// MR3.DAT opened (gArchive)
void OpenMainArchive(void);
// A file of MR3.DAT read and unpacked (LZSS), into buf or a new allocation;
// its size to *size
void *LoadFile(char *name, void *buf, int *size);
// LZSS data unpacked (from after its header: LZSS_MAGIC, the unpacked size)
enum { LZSS_MAGIC = 0x53535A4C }; // "LZSS"
void LzssDecompress(u8 *src, u8 *dst);
// n bytes copied backwards (the packed data moved up to unpack in place)
void MemCopyBack(u8 *d, u8 *s, int n);

#ifdef __cplusplus
}
#endif

#endif
