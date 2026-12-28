/* libc2 TODIGIT: the value of a digit in bases up to 36 (by libc2's character
 * table: bit 2 a decimal digit, bits 0 and 1 a letter), 9999999 for anything
 * else. Written here from the SDK object's disassembly. */

typedef unsigned char u_char;

extern u_char _ctype_[];
char tolower(char c);

int todigit(char c) {
    int r;

    if ((_ctype_ + 1)[(u_char)c] & 4) {
        r = c - '0';
    } else if ((_ctype_ + 1)[(u_char)c] & 3) {
        r = tolower(c) - 'a' + 10;
    } else {
        r = 9999999;
    }
    return r;
}
