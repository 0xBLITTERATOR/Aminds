/*
 * test_usbh_mmu.c - R0568 Gate 3, T-MMU-U (spec revision 5, 11.2; 10.7, R-SMP-MAPCOUPLE; AT-7). Model in force: Opus 5.5.
 * R0567's method (releases/R0567_USB_Board_Probe/tests/host/test_usbp_mmu.c and extract_mmu_tables.sh, used by path): the harness includes
 * mmu.h and, when the probe or the USB host is defined, pcie_rpi4.h before mmu.c's extracted text, as mmu.c does under its widened directive;
 * built three times by run_usbh_mmu.sh (no option, -DAM_USB_PROBE, -DAM_CORES_USB). Each build runs build_tables and prints both tables, one
 * entry per line ("L1 <i> <hex>", "L2 <i> <hex>"; g_level1[3], the table pointer, as its offset from g_level2_top plus the type bits), and
 * asserts g_level1[0] = normal_block(0) and g_level1[64] = 0 (R-SMP-MAPCOUPLE); the runner compares the dumps.
 */
#include "mmu.h"
#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)
#include "pcie_rpi4.h"
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include R0568_MMU_INC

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
    if (g_level1[0] != normal_block(0)) { fprintf(stderr, "  [FAIL] g_level1[0] is not normal_block(0)\n"); bad = 1; }
    if (g_level1[64] != 0u) { fprintf(stderr, "  [FAIL] g_level1[64] is not invalid (the fault test's entry)\n"); bad = 1; }
    return bad;
}
