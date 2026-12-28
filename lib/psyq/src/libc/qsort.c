/* libc QSORT: qsort, a quicksort that partitions around the middle element
 * (swapped to the front), then sorts both sides by recursion; two elements
 * are compared and swapped directly. Its swap is a static of its own, after
 * it. Written here from the SDK object's disassembly; built with the
 * pre970318 cc1 (970404's allocates the partition's index and last element
 * the other way around), padded by MODULE_PAD16. */

static void qs_swap(char *a, char *b, unsigned int size);

void qsort(void *base0, unsigned int nel, unsigned int width,
           int (*compar)(const void *, const void *)) {
    char *base = base0;
    unsigned int i;
    char *last;
    char *p = base + width;
    unsigned int n = 0;

    if (nel < 2) {
        return;
    }
    if (nel == 2) {
        if (compar(base, p) > 0) {
            qs_swap(base, p, width);
        }
        return;
    }
    qs_swap(base, base + (nel >> 1) * width, width);
    last = base;
    for (i = 1; i < nel; i++, p += width) {
        if (compar(p, base) < 0) {
            last += width;
            n++;
            if (p != last) {
                qs_swap(p, last, width);
            }
        }
    }
    if (last != base) {
        qs_swap(base, last, width);
    }
    qsort(base, n, width, compar);
    qsort(last + width, nel - n - 1, width, compar);
}

static void qs_swap(char *a, char *b, unsigned int size) {
    unsigned int i;
    char t;

    for (i = 0; i < size; i++) {
        t = a[i];
        a[i] = b[i];
        b[i] = t;
    }
}
