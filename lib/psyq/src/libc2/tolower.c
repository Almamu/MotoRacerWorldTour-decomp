/* libc2 CTYPE_2: tolower, by libc2's character table (_ctype_, bit 0 an
 * upper case letter). Written here from the SDK object's disassembly
 * (4.6's: the executables have its padding but for the last word). */

typedef unsigned char u_char;

extern u_char _ctype_[];

char tolower(char c) {
    if ((_ctype_ + 1)[(u_char)c] & 1) {
        c += 0x20;
    }
    return c;
}

/* The object's .text is padded to 16 bytes; the executables lack its last nop. */
__asm__(".text\n\t.word\t0, 0");
