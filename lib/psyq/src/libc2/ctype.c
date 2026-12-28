/* libc2 CTYPE_0: the character table, _ctype_ (data only: 4.6's module of
 * libc2's CTYPE, whose toupper and tolower are CTYPE_1 and CTYPE_2), the
 * end of file's entry, then the 128 characters'. Written here from the SDK
 * object; padded to 16 bytes by MODULE_PAD16. */

#define _U 0x01 /* upper case */
#define _L 0x02 /* lower case */
#define _N 0x04 /* digit */
#define _S 0x08 /* white space */
#define _P 0x10 /* punctuation */
#define _C 0x20 /* control */
#define _X 0x40 /* hexadecimal digit */

/* clang-format off */
char _ctype_[] = {
    0,
    /* 0x00 */ _C, _C, _C, _C, _C, _C, _C, _C,
    /* 0x08 */ _C, _S, _S, _S, _S, _S, _C, _C,
    /* 0x10 */ _C, _C, _C, _C, _C, _C, _C, _C,
    /* 0x18 */ _C, _C, _C, _C, _C, _C, _C, _C,
    /* 0x20 */ _S | _P, _P, _P, _P, _P, _P, _P, _P,
    /* 0x28 */ _P, _P, _P, _P, _P, _P, _P, _P,
    /* 0x30 */ _N, _N, _N, _N, _N, _N, _N, _N,
    /* 0x38 */ _N, _N, _P, _P, _P, _P, _P, _P,
    /* 0x40 */ _P, _U | _X, _U | _X, _U | _X, _U | _X, _U | _X, _U | _X, _U,
    /* 0x48 */ _U, _U, _U, _U, _U, _U, _U, _U,
    /* 0x50 */ _U, _U, _U, _U, _U, _U, _U, _U,
    /* 0x58 */ _U, _U, _U, _P, _P, _P, _P, _P,
    /* 0x60 */ _P, _L | _X, _L | _X, _L | _X, _L | _X, _L | _X, _L | _X, _L,
    /* 0x68 */ _L, _L, _L, _L, _L, _L, _L, _L,
    /* 0x70 */ _L, _L, _L, _L, _L, _L, _L, _L,
    /* 0x78 */ _L, _L, _L, _P, _P, _P, _P, _C,
};
/* clang-format on */
