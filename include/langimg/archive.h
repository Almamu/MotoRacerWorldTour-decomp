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
    u32 m_crc;    // CRC-32 of the stored data
    int m_size;   // the stored size
    CdlLOC m_loc; // its offset in the archive; once opened, its place on the CD
    u32 m_hash;   // its upper-cased name's CRC-32
};

// An archive's header; its entries from 0x10, each ArchiveEntrySize bytes
struct Archive {
    u32 m_count;
    u16 m_flags;     // 8: the entries sorted by hash
    u16 m_entrySize; // 0: 0x30
    int m_08;
    int m_0C;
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
// twice on an error; mode 2 reads an archive's header, sized by its first
// sector
void *CdReadSectors(int mode, CdlLOC *loc, int size, void *buf);

// The entries' size (0x30 when the header gives none)
int ArchiveEntrySize(Archive *a);
// The entry with this name (any case), by its hash
ArchiveEntry *FindEntry(Archive *a, char *name);
// An archive's header read, its entries' offsets made places on the CD
Archive *OpenArchive(char *name, void *buf);
// An entry read into buf (allocated if none is given), read again once if
// its CRC is wrong; its size to *out
void *LoadEntryData(Archive *a, ArchiveEntry *e, void *buf, int *out);
// The same, by name
void *LoadEntry(Archive *a, char *name, void *buf, int *out);

// chunk_66's direct reads of the CD's sectors (CdControlB), and its volume
// descriptor (ISO 9660: sector 16), read once at start-up (chunk_72)

// A sector (alignment unknown, so copied as bytes)
struct CdSector {
    u8 m_00[0x800];
};

extern CdSector gCdVolumeSectors; // sectors 16 and 17 read (0x1000 bytes), then the root's
                                  // directory record (0x35 bytes)
extern CdSector gCdVolume;        // the volume descriptor kept
extern s8 gCdVolumeRoot[];        // its root's directory record (gCdVolume + 0x9C)
extern char gCdPath[];            // the path, after the directory record
extern const char gCdRootPath[];  // "\\"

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
// LZSS data unpacked
void LzssDecompress(u8 *src, u8 *dst);
// n bytes copied backwards (the packed data moved up to unpack in place)
void MemCopyBack(u8 *d, u8 *s, int n);

#ifdef __cplusplus
}
#endif

#endif
