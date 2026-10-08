/* R0532 T-MEMCPY (ADR-0072 A1.D4; specification section 5): the board's tiered memcpy of src/hal/rpi4/freestanding.c, compiled by
 * run_memcpy.sh with its symbols renamed (-Dmemcpy=fs_memcpy ...) and linked into this host test. For every source offset 0..15 x
 * destination offset 0..15 and every length 0..80 and in {912, 1280, 1816, 1824, 3648, 4095, 4096, 4097, 65537, 262144, 524287}
 * (23,552 cases): the returned pointer is dest; the destination equals a byte reference; 64 guard bytes either side of the
 * destination and the whole source are unchanged. fs_memset is exercised the same way (same object, unchanged: it guards the
 * rename harness). Run under -fsanitize=alignment by run_memcpy.sh, which traps any access through the word types at an address
 * that is not naturally aligned. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
void *fs_memcpy(void *dest, const void *src, size_t n);
void *fs_memset(void *dest, int c, size_t n);
#define MAXN 524287u
#define GUARD 64u
static unsigned char SRC[MAXN + 16u + 8u], DST[MAXN + 16u + 2u * GUARD + 8u], REF[MAXN + 16u + 2u * GUARD + 8u], SRC0[MAXN + 16u + 8u];
int main(void)
{
    static const size_t big[] = {912, 1280, 1816, 1824, 3648, 4095, 4096, 4097, 65537, 262144, 524287};
    unsigned long cases = 0, fail = 0, mfail = 0;
    size_t so, dof, n, k, i;
    uint32_t x = 12345u;
    for (i = 0; i < sizeof SRC; i++) { x = x * 1664525u + 1013904223u; SRC[i] = (unsigned char)(x >> 24); }
    memcpy(SRC0, SRC, sizeof SRC);
    for (so = 0; so < 16u; so++) for (dof = 0; dof < 16u; dof++) {
        for (k = 0; k < 81u + sizeof big / sizeof big[0]; k++) {
            unsigned char *d = DST + GUARD + dof;
            n = k < 81u ? k : big[k - 81u];
            memset(DST, 0xEE, sizeof DST); memset(REF, 0xEE, sizeof REF);
            memcpy(REF + GUARD + dof, SRC + so, n);
            cases++;
            if (fs_memcpy(d, SRC + so, n) != (void *)d || memcmp(DST, REF, GUARD + dof + n + GUARD) != 0 ||
                memcmp(SRC, SRC0, sizeof SRC) != 0) {
                if (fail++ < 5) printf("  FAIL memcpy src+%zu dst+%zu n=%zu\n", so, dof, n);
            }
            /* memset on the same geometry (guards the rename harness) */
            memset(DST, 0xEE, sizeof DST); memset(REF, 0xEE, sizeof REF);
            memset(REF + GUARD + dof, 0x5C, n);
            if (fs_memset(d, 0x5C, n) != (void *)d || memcmp(DST, REF, GUARD + dof + n + GUARD) != 0) mfail++;
        }
    }
    printf("memcpy: cases=%lu fail=%lu   memset: fail=%lu\n", cases, fail, mfail);
    return (fail || mfail) ? 1 : 0;
}
