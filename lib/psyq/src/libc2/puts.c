/* libc2 PUTS: puts.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_puts.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: the release's version stamp (.data) from the module including it
 * (PUTS_LIBINFO), padded to 16 bytes as the release's object. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

void _putchar(char c);
void _putchar_flash(void);

#ifdef PUTS_LIBINFO
static long __ps_libinfo__[2] __attribute__((unused)) = {PUTS_LIBINFO};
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
