/* R0551 Gate 1 scratch: scenario runner over the existing latch-driven harness (not committed to src/tests). */
#define main tdp_main
#include "tree/tests/machine/test_denise_playfield.c"
#undef main
#include <stdlib.h>
/* usage: scen HIRES BPU init_bplcon1 ev... ; ev = h:W:p1[:p2]  |  h:C:value   (hex values) */
int main(int argc, char **argv)
{
    am_machine_t m;
    int hires = atoi(argv[1]); unsigned bpu = (unsigned)atoi(argv[2]);
    unsigned init1 = (unsigned)strtoul(argv[3], 0, 16);
    int i; unsigned h;
    uint16_t bplcon0 = (uint16_t)(BPU(bpu) | (hires ? BPLCON0_HIRES : 0));
    if (!stage(&m, bplcon0)) { printf("stage fail\n"); return 1; }
    chip_write(&m, AM_CHIPSET_CUSTOM_BPLCON1, (uint16_t)init1);
    for (i = 4; i < argc; i++) {
        unsigned hp; char t; unsigned v1 = 0, v2 = 0; int n;
        n = sscanf(argv[i], "%u:%c:%x:%x", &hp, &t, &v1, &v2);
        if (n < 3) { printf("bad ev %s\n", argv[i]); return 1; }
        if (!drive_to_hpos(&m, (uint16_t)hp)) { printf("drive fail\n"); return 1; }
        if (t == 'W') {
            if (n >= 4) chip_write(&m, AM_CHIPSET_CUSTOM_BPL2DAT, (uint16_t)v2);
            chip_write(&m, AM_CHIPSET_CUSTOM_BPL1DAT, (uint16_t)v1);
        } else if (t == 'C') {
            chip_write(&m, AM_CHIPSET_CUSTOM_BPLCON1, (uint16_t)v1);
        } else if (t == 'B') {   /* BPLCON0: v1 = 1 sets HIRES, 0 clears it, BPU kept */
            chip_write(&m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(BPU(bpu) | (v1 ? BPLCON0_HIRES : 0)));
        }
    }
    (void)h;
    if (!finish_line(&m)) { printf("finish fail\n"); return 1; }
    am_display_line_t line = line_of(&m);
    /* print planar codes per period 0..line.units-1 */
    for (unsigned k = 0; k < line.units; k++) printf("%x", (unsigned)(line.code[k] & 15));
    if (getenv("SCEN_TWO")) {      /* the following line too, '|' between: a pending word carried across hpos 0 */
        if (!finish_line(&m)) { printf("finish2 fail\n"); return 1; }
        line = line_of(&m); printf("|");
        for (unsigned k = 0; k < line.units; k++) printf("%x", (unsigned)(line.code[k] & 15));
    }
    printf("\n");
    return 0;
}
