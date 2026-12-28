/* The fixed-size types psy-q-decomp's sources use.
 *
 * Adapted from psy-q-decomp's src/types.h
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: what libspu_40.h defines
 * left to it, the _MSC_VER types gone. */

#ifndef TYPES_H
#define TYPES_H

typedef char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long long int64_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;
/* libspu_40.h (lib/psyq/src/libspu/) has these already. */
#ifndef LIBSPU_40_H
typedef unsigned long u_long;
typedef unsigned char u_char;
typedef unsigned short u_short;

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef signed long long s64;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef signed char byte;
typedef enum { false, true } bool;
#endif

#ifndef NULL
#define NULL (0)
#endif

typedef union {
    s32 val;
    struct {
        s16 lo;
        s16 hi;
    } i;
} f32;

#endif
