/* libc2 SPRINTF: sprintf, with its default format (.data) and its digits and
 * jump table (.rdata).
 *
 * Adapted from psy-q-decomp's src/c/sprintf.c (libc's)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: libc2's 4.3 form only
 * (the versions' switches gone: the sign as 4.0's, %c's argument an int);
 * va_arg reads the argument, then steps (the release's stdarg); %#s's
 * length an unsigned char; the '0' flag compared with a variable set
 * there and %L's flag set from one (decomp-permuter: they change which
 * constants the loop optimizer keeps in registers, and the saved registers'
 * order). Built with the pre970318 cc1, padded by MODULE_PAD16. */

#include "../types.h"

typedef char *va_list;
#define va_start(ap, last) (ap = (char *)&(last) + sizeof(last))
#define va_arg(ap, t) (*((t *)(ap))++)

#define LOH(x) (*(s16 *)&(x))

int strlen(const char *);
void *memchr(const void *, int, u32);
void *memmove(void *, const void *, u32);

typedef struct {
    bool leftJustified : 1;
    bool prependPlus : 1;
    bool alternativeForm : 1;
    bool leadingZeros : 1;
    bool usePrecision : 1;
    bool isHalf : 1;
    bool isLong : 1;
    bool isLongLong : 1;
    char leadingChar;
    s32 width;
    s32 precision;
} printf_info;

static printf_info default_format = {0};

s32 sprintf(char *out, char *f, ...) {
    char buf[0x200] __attribute__((unused));
    printf_info info;
    va_list args;
    char *hexChars;
    int on;
    s32 written;
    s32 num;
    s32 len;
    char *bufPtr;
    u32 ch;
    int zero;

    va_start(args, f);
    ch = *f;
    written = 0;
    for (; ch = *f, ch != 0; ++f) {
        if (ch != '%') {
            out[written++] = ch;
            continue;
        }
        info = default_format;

        while (true) {
            ch = *++f;
            if (ch == '-') {
                info.leftJustified = true;
            } else if (ch == '+') {
                info.prependPlus = true;
            } else if (ch == ' ') {
                info.leadingChar = ' ';
            } else if (ch == '#') {
                info.alternativeForm = true;
            } else {
                zero = '0';
                if (ch == (u32)zero) {
                    info.leadingZeros = true;
                } else {
                    break;
                }
            }
        }

        if (ch == '*') {
            info.width = va_arg(args, s32);
            if (info.width < 0) {
                info.width = -info.width;
                info.leftJustified = true;
            }
            ch = *++f;
        } else {
            while (ch >= '0' && ch <= '9') {
                info.width = (info.width * 10) + (ch - '0');
                ch = *++f;
            }
        }
        if (ch == '.') {
            ch = *++f;
            if (ch == '*') {
                info.precision = va_arg(args, s32);
                ch = *++f;
            } else {
                while (ch >= '0' && ch <= '9') {
                    info.precision = (info.precision * 10) + (ch - '0');
                    ch = *++f;
                }
            }
            if (info.precision >= 0) {
                info.usePrecision = true;
            }
        }

        bufPtr = (char *)&args - sizeof(info) - 4;

        if (info.leftJustified) {
            info.leadingZeros = false;
        }

    loop_30:
        switch (ch) {
        case 'h':
            info.isHalf = true;
            ch = *++f;
            goto loop_30;

        case 'l':
            info.isLong = true;
            ch = *++f;
            goto loop_30;

        case 'L':
            on = true;
            info.isLongLong = on;
            ch = *++f;
            goto loop_30;

        case 'd':
        case 'i':
            num = va_arg(args, int);
            do {
                if (info.isHalf) {
                    num = (s16)num;
                }
            } while (0);
            if (num < 0) {
                num = -num;
                info.leadingChar = '-';
            } else {
                if (info.prependPlus) {
                    info.leadingChar = '+';
                }
            }
            goto printDec;

        case 'u':
            num = va_arg(args, unsigned int);
            do {
                if (info.isHalf) {
                    num = (u16)num;
                }
            } while (0);
            info.leadingChar = '\0';
        printDec:
            if (!info.usePrecision) {
                if (info.leadingZeros) {
                    info.precision = info.width;
                    if (info.leadingChar != '\0') {
                        info.precision = info.width - 1;
                    }
                }
                if (info.precision <= 0) {
                    info.precision = 1;
                }
            }
            len = 0;
            while (num != 0) {
                *--bufPtr = (num % 10U) + '0';
                num /= 10U;
                len++;
            }
            while (len < info.precision) {
                *--bufPtr = '0';
                len++;
            }
            if (info.leadingChar != '\0') {
                *--bufPtr = info.leadingChar;
                len++;
            }
            break;

        case 'o':
            num = va_arg(args, unsigned int);
            do {
                if (info.isHalf) {
                    num = (u16)num;
                }
            } while (0);
            if (!info.usePrecision) {
                if (info.leadingZeros) {
                    info.precision = info.width;
                }
                if (info.precision <= 0) {
                    info.precision = 1;
                }
            }
            len = 0;
            while (num != 0) {
                *--bufPtr = (num % 8U) + '0';
                num /= 8U;
                len++;
            }
            if (info.alternativeForm && (len != 0) && (*bufPtr != '0')) {
                *--bufPtr = '0';
                len++;
            }
            while (len < info.precision) {
                *--bufPtr = '0';
                len++;
            }
            break;

        case 'p':
            info.precision = 8;
            info.usePrecision = true;
            info.isLong = true;

        case 'X':
            hexChars = "0123456789ABCDEF";
            goto printHex;
        case 'x':
            hexChars = "0123456789abcdef";
        printHex:
            num = va_arg(args, unsigned int);
            do {
                if (info.isHalf) {
                    num = (u16)num;
                }
            } while (0);
            if (!info.usePrecision) {
                if (info.leadingZeros) {
                    info.precision = info.width;
                    if (info.alternativeForm) {
                        info.precision = info.width - 2;
                    }
                }
                if (info.precision <= 0) {
                    info.precision = 1;
                }
            }
            len = 0;
            while (num != 0) {
                *--bufPtr = hexChars[num % 16U];
                num /= 16U;
                len++;
            }
            while (len < info.precision) {
                *--bufPtr = '0';
                len++;
            }
            if (info.alternativeForm) {
                *--bufPtr = ch;
                *--bufPtr = '0';
                len += 2;
            }
            break;

        case 'c':
            *--bufPtr = va_arg(args, int);
            len = 1;
            break;

        case 's':
            bufPtr = va_arg(args, char *);
            if (info.alternativeForm) {
                len = *(u8 *)bufPtr++;
                if (info.usePrecision) {
                    if (info.precision < len) {
                        len = info.precision;
                    }
                }
            } else if (!info.usePrecision) {
                len = strlen(bufPtr);
            } else {
                char *ptr = memchr(bufPtr, 0, info.precision);
                len = ptr - bufPtr;
                if (ptr == NULL) {
                    len = info.precision;
                }
            }
            break;

        case 'n':
            bufPtr = (char *)va_arg(args, s32 *);
            if (info.isHalf) {
                LOH(*bufPtr) = written;
            } else if (info.isLong) {
                *(long *)bufPtr = written;
            } else {
                *(int *)bufPtr = written;
            }
            continue;

        default:
            if (ch == '%') {
                out[written++] = ch;
                continue;
            } else {
                goto end;
            }
        }
        if (len < info.width && !info.leftJustified) {
            while (len < info.width) {
                out[written++] = ' ';
                info.width--;
            }
        }
        memmove(&out[written], bufPtr, len);
        written += len;
        while (len < info.width) {
            out[written++] = ' ';
            len++;
        }
    }
end:
    out[written] = 0;
    return written;
}
