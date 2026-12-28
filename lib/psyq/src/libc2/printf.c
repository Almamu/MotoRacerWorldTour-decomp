/* libc2 PRINTF: printf.
 *
 * Adapted from dcb_decomp's src/main/psyq/libc2_printf.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is Copyright (c) 2026
 * ReGame Labs, MIT licence (lib/psyq/LICENSES/dcb_decomp.txt).
 * Changes: the types here; the object's padding from MODULE_PAD16. */

typedef unsigned char u_char;

int prnt(void *unused, u_char *fmt0, char *argp);

/* Not variadic: the three register arguments after fmt are spilled into
   their home slots so prnt can walk them as an argument list. */
int printf(char *fmt, long arg1, long arg2, long arg3) {
    char **fmtp = &fmt;
    long *args = &arg1;

    args[1] = arg2;
    args[2] = arg3;
    return prnt((void *)1, *fmtp, (char *)args);
}
