/* libc2 PUTS: puts.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_puts.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: the builds' version stamps (.data, by VERSION), padded to 16
 * bytes as the release's object. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

void _putchar(char c);
void _putchar_flash(void);

#if VERSION == 43
static long __ps_libinfo__[2] __attribute__((unused)) = {0x25027350, 0x0043529B};
#elif VERSION == 44
static long __ps_libinfo__[2] __attribute__((unused)) = {0x00027350, 0x00440000};
#endif

void puts(char *s) {
    char c;

    if (s == NULL) {
        s = "<NULL>";
    }
    while ((c = *s++) != 0) {
        _putchar(c);
    }
    _putchar_flash();
}
