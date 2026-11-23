/*
 * test_usbp_mmu.c - R0567 Gate 3, T-MMU (spec 11, 10.6; AT-6). Model in force: Opus 5.5.
 * The harness includes mmu.h and (in the probe build) pcie_rpi4.h before mmu.c's extracted text (extract_mmu_tables.sh), as mmu.c does
 * under the option (Gate 2 N-6); built twice by run_usbp_mmu.sh, -DAM_USB_PROBE and without. Each build runs build_tables and prints both
 * tables, one entry per line ("L1 <i> <hex>", "L2 <i> <hex>"; g_level1[3], the table pointer, printed as its offset from g_level2_top
 * plus the type bits, since the host's address is not the board's). The probe build also asserts spec 3's two values and
 * R-SMP-MAPCOUPLE's two entries; the runner compares the two dumps (only g_level2_top[490] and g_level1[24] may differ).
 */
#include "mmu.h"
#ifdef AM_USB_PROBE
#include "pcie_rpi4.h"
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include R0567_MMU_INC

int main(void)
{
    unsigned i;
    int bad = 0;

    build_tables();
    for (i = 0; i < ENTRIES; i++) {
        uint64_t v = g_level1[i];
        if (i == 3u) v -= (uint64_t)(uintptr_t)g_level2_top;
        printf("L1 %u %016llx\n", i, (unsigned long long)v);
    }
    for (i = 0; i < ENTRIES; i++) printf("L2 %u %016llx\n", i, (unsigned long long)g_level2_top[i]);
    if (g_level1[0] != normal_block(0)) { fprintf(stderr, "  [FAIL] g_level1[0] is not normal_block(0) (the spin line 0xC0's block)\n"); bad = 1; }
    if (g_level1[64] != 0u) { fprintf(stderr, "  [FAIL] g_level1[64] is not invalid (the fault test's entry)\n"); bad = 1; }
    if ((g_level1[0] & (3ull << 8)) != (3ull << 8) || ((g_level1[0] >> 2) & 7u) != 1u) { fprintf(stderr, "  [FAIL] g_level1[0] is not Normal Inner Shareable\n"); bad = 1; }
#ifdef AM_USB_PROBE
    if (g_level2_top[490] != 0x00600000FD400421ull) { fprintf(stderr, "  [FAIL] g_level2_top[490] = %016llx, want 0x0060_0000_FD40_0421\n", (unsigned long long)g_level2_top[490]); bad = 1; }
    if (g_level1[24] != 0x0060000600000421ull) { fprintf(stderr, "  [FAIL] g_level1[24] = %016llx, want 0x0060_0006_0000_0421\n", (unsigned long long)g_level1[24]); bad = 1; }
    if (!bad) fprintf(stderr, "  [PASS] probe build: g_level2_top[490] = 0x0060_0000_FD40_0421, g_level1[24] = 0x0060_0006_0000_0421, g_level1[0] = normal_block(0), g_level1[64] = 0\n");
#else
    if (!bad) fprintf(stderr, "  [PASS] default build: g_level1[0] = normal_block(0), g_level1[64] = 0\n");
#endif
    return bad;
}
