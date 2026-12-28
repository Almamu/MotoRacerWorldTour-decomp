/* libc2 PUTCHAR: _putchar, which buffers a character for write (a tab as
 * spaces to the next column of 8, a newline after a carriage return), and
 * _putchar_flash, which writes the buffer out. The executables' module has
 * no putchar (the release's has it after). Its column and count are .data,
 * its buffer .bss.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_putchar.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: the statics by name, the character table by libc2's (_ctype_), no
 * putchar; the module that includes this can keep its .data in the data
 * disassembly (PUTCHAR_EXTERN_DATA, column and count its names). */

typedef unsigned char u_char;

extern char _ctype_[];
int write(int fd, char *buf, int n);

#ifdef PUTCHAR_EXTERN_DATA
extern int column;
extern int count;
#else
static int column = 0;
static int count = 0;
#endif
static char buf[32];

void _putchar(char c) {
    switch (c) {
    case '\n':
        _putchar('\r');
        column = 0;
        break;
    case '\t':
        do {
            _putchar(' ');
        } while (column & 7);
        return;
    default:
        if ((_ctype_ + 1)[(u_char)c] & 0x97) {
            column++;
        }
        break;
    }
    if (count >= 0x20) {
        write(1, buf, count);
        count = 0;
    }
    buf[count++] = c;
}

void _putchar_flash(void) {
    if (count > 0) {
        write(1, buf, count);
        count = 0;
    }
}

#ifndef PUTCHAR_EXTERN_DATA
#include "sdkpad.h"

/* The release's object's .data is padded to 16 bytes. */
SDK_PAD(".data", 8);
#endif
