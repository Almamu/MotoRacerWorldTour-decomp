/* libc2 ATOI_0: atoi, which reads a base too (0x, 0b, a leading 0 for
 * octal) and any number of minus signs. Written here from the SDK
 * object's disassembly (4.6's; the executables' lacks the nop that pads
 * it). Built with cygnus-2.7.2-pre970318's cc1 (Makefile): 970404's sets
 * the result for NULL from the count's 0 and schedules its multiply
 * otherwise. */

typedef unsigned char u_char;

extern u_char _ctype_[];
int todigit(char c);

int atoi(char *s) {
    int sign = 1;
    unsigned int base = 10;
    int n = 0;
    unsigned int d;
    int r;

    if (s == 0) {
        r = 0;
    } else {
        while ((_ctype_ + 1)[(u_char)*s++] & 8) { /* spaces */
        }
        s--;
        while (*s == '-') {
            s++;
            sign = -sign;
        }
        if (*s == '0') {
            switch (*++s) {
            case 'X':
            case 'x':
                s++;
                base = 16;
                break;
            case 'B':
            case 'b':
                s++;
                base = 2;
                break;
            default:
                base = 8;
                break;
            }
        }
        while ((d = todigit(*s++)) < base) {
            n *= base;
            n += d;
        }
        r = n * sign;
    }
    return r;
}
