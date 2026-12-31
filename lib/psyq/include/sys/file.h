/* The modes of libapi's open (the BIOS's files). Written from their use and
 * the SDK's documentation: lib/psyq/include/ holds no Sony header. */
#ifndef _SYS_FILE_H
#define _SYS_FILE_H

#define FREAD 0x0001
#define FWRITE 0x0002
#define FCREAT 0x0200
#define FNBUF 0x4000  /* unbuffered */
#define FASYNC 0x8000 /* asynchronous: the call returns at once */

#define O_RDONLY FREAD
#define O_WRONLY FWRITE
#define O_RDWR (FREAD | FWRITE)
#define O_CREAT FCREAT
#define O_NOBUF FNBUF
#define O_NOWAIT FASYNC

/* lseek's origins */
#define SEEK_SET 0 /* from the file's start */
#define SEEK_CUR 1 /* from the position */

#endif
