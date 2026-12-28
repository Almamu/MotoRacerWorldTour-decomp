#include "common.h"
#include "match.h"
#include "sces/boot.h"
#include "sces/movie.h"

/* The file's data (0x8019D480-0x8019DB74), in the original's order. Every
 * global has an initialiser: GCC writes those without one after the rest,
 * in the order they were first declared (boot.h's, not the address order).
 * The words nothing reads are named by their address. */
Archive *gArchive = 0;
int D_8019D484 = 0;
int D_8019D488 = 1;
void (**gCdReadHook)(void *buf) = 0;
/* A lower-casing table (A-Z and 0xC1-0xDA): nothing reads it. */
u8 D_8019D490[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
};
/* CRC-32 (the reflected 0x04C11DB7) */
u32 Crc32Table[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988, 0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172, 0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924, 0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E, 0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0, 0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A, 0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC, 0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236, 0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38, 0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2, 0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94, 0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};
short gMenuVab = 0;
char gSeqTable[0xB0] = {0}; /* SS_SEQ_TABSIZ for one sequence */
int D_8019DA44 = 1;
int D_8019DA48 = 100;
int D_8019DA4C = 0;
int D_8019DA50 = 0;
int gDrawSyncTime = 0;
int D_8019DA58 = 0;
volatile int gBufferId = 0;
int D_8019DA60 = 0;
int D_8019DA64 = 0;
int D_8019DA68 = 0;
int D_8019DA6C = 0;
void *D_8019DA70 = 0;
int D_8019DA74[3] = {0};
DRAWENV gDrawEnv[2] = {};
DISPENV gDispEnv[2] = {};
int gInterlaced = 0;
void *gOtBuf = 0;
void *gPrimBuf = 0;
int gOtSize = 0;
int gCdReading = 0;

/* The game's CD audio's CdDaReadToc (lib/cdaudio), empty in this build; the
 * caller (CdStart) tests what it returns. */
int CdDaReadToc(void) {
    RETURN_V0();
}

/* Empty in this build; the caller (CdStart) tests what it returns. */
int CdReadVolume(void) {
    RETURN_V0();
}

/* The game's CD audio's CdDaStart (lib/cdaudio, its argument the error
 * callback), empty in this build. */
void CdDaStart(int arg) {
}

/* Undoes MR3.DAT's LZSS: a flag byte per 8 items, a set bit is a literal
 * byte, a clear one a 16-bit (offset 12 bits, length 4 bits + 3) copy from
 * the output. Offset 0 ends the stream. Copies are word-wide when the
 * source is at least 4 bytes behind. */
void LzssDecompress(u8 *src, u8 *dst) {
    int bits = 0;
    int flags = 0;
    int off;
    int len;
    int k;
    u8 *from;
    u32 w;

    do {
        flags >>= 1;
        if (bits == 0) {
            bits = 8;
            flags = *src++;
        }
        bits--;
        if (flags & 1) {
            *dst++ = *src++;
            off = 1;
        } else {
            len = src[0] | (src[1] << 8);
            off = len & 0xFFF;
            src += 2;
            if (off == 0) {
                return;
            }
            len = (len >> 12) + 3;
            from = dst - off;
            k = (u32)from & 3;
            if (k) {
                k = 4 - k;
                len -= k;
                do {
                    *dst++ = *from++;
                } while (--k);
            }
            k = len;
            if (off >= 5) {
                k &= 3;
                len >>= 2;
                while (len) {
                    w = *(u32 *)from;
                    from += 4;
                    /* in C, GCC decrements len before the store */
                    STORE_UNALIGNED(dst, w);
                    dst += 4;
                    len--;
                }
            }
            while (k) {
                *dst++ = *from++;
                k--;
            }
        }
    } while (off);
}

/* Reads a file of MR3.DAT into dest, or into a new block when dest is 0, and
 * undoes LZSS. The packed data is read to the end of the buffer (moved there
 * first when dest is given) and decompressed towards its start. */
u8 *LoadFile(const char *name, u8 *dest, u32 *sizeOut) {
    int allocated;
    ArchiveEntry *e;
    u32 size;
    u32 unpacked;
    u32 avail;
    u8 *buf;
    u8 *d, *s, *to;
    u32 n;

    e = FindEntry(gArchive, name);
    allocated = 0;
    size = e->size;
    if (dest == 0) {
        allocated = 1;
        avail = HeapLargestFree() - 0x10;
        buf = (u8 *)BootMalloc(avail);
        dest = (u8 *)((u32)(buf + avail - size - 0x800) & ~3);
    }
    LoadEntry(gArchive, name, dest, 0);
    if (*(u32 *)dest == 0x53535A4C) {
        if (allocated) {
            size = ((u32 *)dest)[1];
            LzssDecompress(dest + 8, buf);
        } else {
            n = size;
            s = dest + size;
            unpacked = ((u32 *)dest)[1];
            /* The packed data is moved to end 0x1400 bytes past where the
             * unpacked data will, so decompressing never overtakes it */
            {
                u32 margin = size - 0x1400;
                d = dest + ((unpacked - margin) & ~3);
            }
            to = d + size;
            for (; n != 0; n--) {
                *--to = *--s;
            }
            LzssDecompress(d + 8, dest);
            size = unpacked;
        }
    } else if (allocated) {
        memcpy(buf, dest, size);
    }
    if (allocated) {
        buf = (u8 *)BootRealloc(buf, size);
    }
    if (sizeOut) {
        *sizeOut = size;
    }
    return buf;
}

/* Reads size bytes at loc into dest (allocated when 0), at double speed,
 * retrying twice on a disc error. Mode 2 reads an archive's header: its
 * first sector gives the entry table's size, which is what gets read. Then
 * the hook gCdReadHook, if set, sees the data. */
void *CdReadSectors(int mode, CdlLOC *loc, u32 size, void *dest) {
    u_char param[8];
    CdlLOC pos;
    int allocated = 0;
    u32 sectors;
    int retries;
    int n;
    u8 *p;
    int r;
    u32 esize;

    pos = *loc;
    gCdReading = 1;
    VSync(0);
    sectors = (size + 0x7FF) >> 11;
    if (dest == 0) {
        dest = (void *)BootMalloc(sectors << 11);
        allocated = 1;
        if (dest == 0) {
            goto end;
        }
    }
    retries = 2;
retry:
    n = sectors;
    p = (u8 *)dest;
    param[0] = 0x80;
    CdControlB(0x0E, param, 0);
    CdControl(0x06, (u_char *)&pos, 0);
    while (--n != -1) {
        r = CdReady(0, 0);
        if (r == 5) {
        error:
            if (retries == 0) {
                break;
            }
            CdControlB(0x09, 0, 0);
            retries--;
            goto retry;
        }
        if (r == 1) {
            if (CdGetSector(p, 0x200) != r) {
                goto error;
            }
            if (mode == 2 && p == dest) {
                esize = 0;
                if (dest) {
                    esize = ((Archive *)dest)->entrySize;
                    if (esize == 0) {
                        esize = 0x30;
                    }
                }
                size = ((Archive *)dest)->count * esize + 0x10;
                sectors = (size + 0x7FF) >> 11;
                if (allocated) {
                    BootRealloc(dest, sectors << 11);
                }
                p = (u8 *)dest;
                n = sectors - 1;
            }
            p += 0x800;
        }
    }
    CdControlB(0x09, 0, 0);
    if (gCdReadHook) {
        (*gCdReadHook)(dest);
    }
    if (allocated) {
        dest = (void *)BootRealloc(dest, size);
    }
end:
    gCdReading = 0;
    VSync(0);
    return dest;
}

/* Looks an entry up by name: a leading backslash dropped, upper-cased,
 * CRC-32 hashed, then a binary search when the entries are sorted. */
ArchiveEntry *FindEntry(Archive *arc, const char *name) {
    char buf[512];
    ArchiveEntry *found = 0;
    ArchiveEntry *e;
    ArchiveEntry *p;
    u32 count;
    u32 esize;
    u32 stride;
    u32 hash;
    u32 lo;
    u32 hi;
    u32 mid;

    if (arc) {
        esize = arc->entrySize;
        e = arc->entries;
        if (esize == 0) {
            esize = 0x30;
        }
        stride = esize;
        count = arc->count;
        if (*name == '\\') {
            name++;
        }
        if (count) {
            strcpy(buf, name);
            StrUpper(buf);
            hash = Crc32((u8 *)buf, strlen(name), 0);
            if (arc->flags & 8) {
                hi = count - 1;
                lo = 0;
                p = (ArchiveEntry *)((u8 *)e + hi * esize);
                if (hash >= e->hash && p->hash >= hash) {
                    mid = hi >> 1;
                    p = (ArchiveEntry *)((u8 *)e + mid * esize);
                    for (;;) {
                        if (hash == p->hash) {
                            found = p;
                            break;
                        }
                        if (p->hash < hash) {
                            lo = mid + 1;
                        } else {
                            hi = mid - 1;
                        }
                        if (hi < lo) {
                            goto end;
                        }
                        mid = lo + ((hi - lo) >> 1);
                        p = (ArchiveEntry *)((u8 *)e + mid * stride);
                    }
                }
            } else {
                for (;;) {
                    if (hash == e->hash) {
                        found = e;
                        break;
                    }
                    if (--count == 0) {
                        break;
                    }
                    e = (ArchiveEntry *)((u8 *)e + esize);
                }
            }
        }
    }
end:
    return found;
}

/* Reads an archive's header sector and turns each entry's byte offset into
 * a CdlLOC. */
Archive *OpenArchive(char *path, void *dest) {
    CdlFILE file;
    CdlFILE *fp = &file;
    Archive *arc = 0;
    int tries;
    CdlFILE *found;
    u32 esize;
    u32 i;
    ArchiveEntry *e;

    gCdReading = 1;
    VSync(0);
    tries = 2;
    do {
        found = CdSearchFile(fp, path);
        tries--;
    } while (found == 0 && tries != 0);
    gCdReading = 0;
    VSync(0);
    if (found) {
        arc = (Archive *)CdReadSectors(2, &file.pos, 0x800, dest);
        esize = 0;
        e = arc->entries;
        if (arc) {
            esize = arc->entrySize;
            if (esize == 0) {
                esize = 0x30;
            }
        }
        for (i = 0; i < arc->count; i++) {
            CdIntToPos(CdPosToInt(&file.pos) + ((e->loc + 0x7FF) >> 11), (CdlLOC *)&e->loc);
            e = (ArchiveEntry *)((u8 *)e + esize);
        }
    }
    if (arc) {
        arc->unk8 = 0;
    }
    return arc;
}

/* Reads an entry of arc into dest (allocated when 0), checking its CRC;
 * one retry. */
void *LoadEntry(Archive *arc, const char *name, void *dest, u32 *size) {
    ArchiveEntry *e;
    int retries;
    int allocated;

    e = FindEntry(arc, name);
    retries = 1;
    if (e) {
        allocated = dest == 0;
    retry:
        dest = CdReadSectors(0, (CdlLOC *)&e->loc, e->size, dest);
        if (e->crc != Crc32((u8 *)dest, e->size, 0)) {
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
            *size = e->size;
        }
    }
    return dest;
}

int CdStart(int arg) {
    CdInit();
    CdSetDebug(0);
    CdDaStart(arg);
    if (CdReadVolume() == 0) {
        return -1;
    }
    if (CdDaReadToc() == 0) {
        return -1;
    }
    return 1;
}

/* CRC-32 of len bytes at p, continuing from crc: bytes up to a word
 * boundary, then whole words, then the rest of the last word. */
u32 Crc32(u8 *p, s32 len, u32 crc) {
    u32 *table = Crc32Table;
    s32 n;
    s32 w;

    if ((s32)p & 3) {
        n = 4 - ((s32)p & 3);
        while (len != 0) {
            if (n == 0)
                break;
            n--;
            crc = table[(*p++ ^ crc) & 0xFF] ^ (crc >> 8);
            len--;
        }
    }
    n = len & 3;
    len >>= 2;
    while (len != 0) {
        w = *(s32 *)p;
        p += 4;
        len--;
        crc = table[(crc ^ w) & 0xFF] ^ (crc >> 8);
        w >>= 8;
        crc = table[(crc ^ w) & 0xFF] ^ (crc >> 8);
        w >>= 8;
        crc = table[(crc ^ w) & 0xFF] ^ (crc >> 8);
        w >>= 8;
        crc = table[(crc ^ w) & 0xFF] ^ (crc >> 8);
    }
    if (n != 0) {
        w = *(s32 *)p;
        do {
            crc = table[(crc ^ w) & 0xFF] ^ (crc >> 8);
            w >>= 8;
        } while (--n);
    }
    return crc;
}

/* Upper-cases s in place. */
char *StrUpper(char *s) {
    char *p = s;

    while (*p) {
        if (*p >= 'a' && *p <= 'z') {
            *p -= 0x20;
        }
        p++;
    }
    return s;
}

/* Sound off: reverb, master volume, the menu bank, then libsnd. */
void SoundEnd(void) {
    SsUtReverbOff();
    SpuClearReverbWorkArea(5);
    SsUtSetReverbType(0);
    SsUtSetReverbDepth(0, 0);
    SsSetMVol(0, 0);
    if (gMenuVab != -1) {
        SsVabClose(gMenuVab);
    }
    SsEnd();
    SsQuit();
}

// The message the next function prints
char gVabTransBodyFailedMessage_def[] asm("gVabTransBodyFailedMessage")
    __attribute__((section(".rodata"))) = "VAB trans body failed\n";

/* libsnd on, reverb off, and the menu sound bank's header opened. */
int SoundInit(void) {
    SsInit();
    SsUtReverbOff();
    SpuClearReverbWorkArea(5);
    SsUtSetReverbType(0);
    SsUtSetReverbDepth(0, 0);
    SsSetTableSize(gSeqTable, 1, 1);
    SsSetTickMode(1);
    SsStart();
    gMenuVab = SsVabOpenHead(gMenuVh, -1);
    if (gMenuVab == -1) {
        printf("VAB header open failed\n");
        return -1;
    }
    return 0;
}

/* Master volume to full. */
void SoundVolumeMax(void) {
    SsSetMVol(127, 127);
}

/* Reverb on: type 5, depth 32. */
void ReverbOn(void) {
    SsUtReverbOff();
    SpuClearReverbWorkArea(5);
    SsUtSetReverbType(5);
    SsUtSetReverbDepth(32, 32);
    SsUtReverbOn();
}

/* Reverb off. */
void ReverbOff(void) {
    SsUtReverbOff();
    SpuClearReverbWorkArea(5);
    SsUtSetReverbType(0);
    SsUtSetReverbDepth(0, 0);
}

/* Sends the menu sound bank's body to the SPU; -1 if there's none or it
 * fails. The unused buffer is in the original's stack frame too. */
int MenuVabTransfer(void) {
    char buf[128] UNUSED;

    if (gMenuVab == -1) {
        return -1;
    }
    if (SsVabTransBody(gMenuVb, gMenuVab) == gMenuVab) {
        SsVabTransCompleted(1);
        return 0;
    }
    printf(gVabTransBodyFailedMessage);
    return -1;
}

/* Graphics: the double-buffered draw and display environments (one above
 * the other unless h > 256), PAL/NTSC, the screen position (-1: default),
 * then the ordering table and the primitive buffer. 0 if out of memory.
 * The unused RECT is in the original's frame too. */
int GraphicsInit(int x, int y, int w, int h, int mode, int otSize, int primCount, int clear) {
    RECT unused UNUSED;
    DRAWENV *draw;

    ResetGraph(3);
    SetGraphDebug(0);
    EnterCriticalSection();
    VSyncCallback(GraphicsVSyncCb);
    DrawSyncCallback(GraphicsDrawSyncCb);
    ExitCriticalSection();
    InitGeom();
    SetGeomScreen(256);
    if (h <= 256) {
        SetDefDrawEnv(&gDrawEnv[0], 0, 0, w, h);
        SetDefDrawEnv(&gDrawEnv[1], 0, 256, w, h);
        SetDefDispEnv(&gDispEnv[0], 0, 256, w, h);
        SetDefDispEnv(&gDispEnv[1], 0, 0, w, h);
        gInterlaced = 0;
    } else {
        SetDefDrawEnv(&gDrawEnv[0], 0, 0, w, h);
        SetDefDrawEnv(&gDrawEnv[1], 0, 0, w, h);
        SetDefDispEnv(&gDispEnv[0], 0, 0, w, h);
        SetDefDispEnv(&gDispEnv[1], 0, 0, w, h);
        gInterlaced = 1;
    }
    gDrawEnv[0].isbg = gDrawEnv[1].isbg = 0;
    gDrawEnv[0].r0 = 0;
    gDrawEnv[0].g0 = 0;
    gDrawEnv[0].b0 = 0;
    draw = &gDrawEnv[1];
    draw->r0 = 0;
    draw->g0 = 0;
    draw->b0 = 0;
    if (mode & 1) {
        SetVideoMode(1);
        gDispEnv[0].screen.w = gDispEnv[1].screen.w = 256;
        gDispEnv[0].screen.h = gDispEnv[1].screen.h = 256;
    } else if (mode & 2) {
        SetVideoMode(0);
    }
    if (x == -1) {
        gDispEnv[0].screen.x = gDispEnv[1].screen.x = 0;
    } else {
        gDispEnv[0].screen.x = gDispEnv[1].screen.x = x;
    }
    if (y == -1) {
        gDispEnv[0].screen.y = gDispEnv[1].screen.y = 14;
    } else {
        gDispEnv[0].screen.y = gDispEnv[1].screen.y = y;
    }
    if (clear) {
        VramClear();
        PutDrawEnv(&gDrawEnv[gBufferId]);
        PutDispEnv(&gDispEnv[gBufferId]);
    }
    SetDispMask(1);
    gOtSize = otSize;
    gOtBuf = (void *)BootMalloc(otSize * 2);
    if (gOtBuf == 0) {
        return 0;
    }
    D_8019DA70 = gOtBuf;
    gPrimBuf = (void *)BootMalloc(primCount * 20);
    if (gPrimBuf == 0) {
        return 0;
    }
    D_8019DA68 = 0;
    return 1;
}

/* Waits for the frame, then shows the buffer just drawn. */
void GraphicsFlip(void) {
    DrawSync(0);
    VSync(0);
    PutDrawEnv(&gDrawEnv[gBufferId]);
    PutDispEnv(&gDispEnv[gBufferId]);
    gBufferId ^= 1;
}

int GraphicsEnd(void) {
    EnterCriticalSection();
    VSyncCallback(0);
    DrawSyncCallback(0);
    ExitCriticalSection();
    D_8019DA60 = 0;
    D_8019DA64 = 0;
    D_8019DA68 = 0;
    free(gOtBuf);
    free(gPrimBuf);
    return 1;
}

/* Clears VRAM, and copies line 510 to 511. */
void VramClear(void) {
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

/* Vblanks since D_8019DA50. */
void GraphicsDrawSyncCb(void) {
    gDrawSyncTime = VSync(1) - D_8019DA50;
}

void GraphicsVSyncCb(void) {
}
