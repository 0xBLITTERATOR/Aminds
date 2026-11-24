/*
 * test_xd_layout.c - R0570 (ADR-0091 D4.1; ADR-0080 D3.3 annotated; spec 3.1): the XD machine's layout, RECORDED - offsetof(am_machine_t,
 * denise) and the sizes in the XD build (aminds_machine_xd) and the XD+cores build (aminds_machine_cores_xd, as test_cores_xd_layout).
 * Pinned by reason, not by figure: ext[3] immediately after `drive` (no other member between), before Denise; under AM_CORES Denise on a
 * 128-byte boundary (the assert "drive, padding to 128, Denise" in am_machine.h is compiled in too).
 */
#include "aminds/am_machine.h"
#include <stdio.h>
#include <stddef.h>

#ifndef AM_EXT_DRIVES
#error "link aminds_machine_xd or aminds_machine_cores_xd"
#endif

int main(void)
{
    int fail = 0;
    size_t drive = offsetof(am_machine_t, drive), ext = offsetof(am_machine_t, ext), den = offsetof(am_machine_t, denise);
#ifdef AM_CORES
    const char *cfg = "AM_CORES AM_EXT_DRIVES";
#else
    const char *cfg = "AM_EXT_DRIVES";
#endif
    printf("R0570 layout (%s): sizeof(am_machine_t) %zu, sizeof(am_drive_t) %zu, sizeof(am_bus_t) %zu, offsetof drive %zu, ext %zu, denise %zu\n",
           cfg, sizeof(am_machine_t), sizeof(am_drive_t), sizeof(am_bus_t), drive, ext, den);
    if (ext != drive + sizeof(am_drive_t)) { printf("  [FAIL] ext[3] does not follow drive immediately\n"); fail = 1; }
    else printf("  [PASS] ext[3] immediately after drive (offset %zu = %zu + %zu)\n", ext, drive, sizeof(am_drive_t));
    if (den < ext + 3u * sizeof(am_drive_t)) { printf("  [FAIL] Denise is not after ext[3]\n"); fail = 1; }
    else printf("  [PASS] Denise after ext[3] (offset %zu >= %zu)\n", den, ext + 3u * sizeof(am_drive_t));
#ifdef AM_CORES
    if (den % 128u != 0u) { printf("  [FAIL] Denise is not 128-aligned under AM_CORES\n"); fail = 1; }
    else printf("  [PASS] Denise 128-aligned under AM_CORES (ADR-0080 D3.3; the assert kept)\n");
#endif
    return fail;
}
