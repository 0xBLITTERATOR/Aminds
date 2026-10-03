/* Gate 0 experiment: a step-only driver (as the board) vs am_machine_line,
 * sprites 0 and 2 overlapping on every line, CLXDAT read after 20 lines. */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stdio.h>
#include <string.h>
static am_machine_t g;
static void w16(uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&g.memory, a, v); }
static void reg(uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&g.chipset, off, v); }
static uint16_t clx(void) { uint16_t v = 0xEEEE; (void)am_chipset_custom_read_effect(&g.chipset, AM_CHIPSET_CUSTOM_CLXDAT, &v); return v; }
static void setup(void) {
    memset(&g, 0, sizeof g); am_machine_init(&g); am_machine_reset(&g);
    am_memory_set_overlay(&g.memory, 0);
    w16(0x0F00, 0x60FE); g.cpu.pc = 0x0F00;
    w16(0x2F00, 0xFFFF); w16(0x2F02, 0xFFFE); reg(0x080, 0); reg(0x082, 0x2F00); reg(0x088, 0);
    for (unsigned n = 0; n <= 2; n += 2) { uint16_t b = 0x140 + 8*n; reg(b+2, 0); reg(b, 0x3040); reg(b+6, 0xFFFF); reg(b+4, 0xFFFF); }
}
int main(void) {
    setup(); (void)clx();
    for (unsigned long i = 0; i < 20UL*227/4; i++) am_machine_step(&g);   /* ~20 lines of BRA.S steps */
    { uint16_t v = clx(); printf("step-only driver: CLXDAT=%04x bit9=%s\n", v, (v & 0x0200) ? "set" : "clear"); }
    { unsigned long i; am_status_t st = AM_OK; for (i = 0; i < 5000UL*227/5 && st == AM_OK; i++) st = am_machine_step(&g);
      printf("after ~5000 more lines of steps: status=%d den_closed_overflow=%u fifo_count=%u\n", (int)st, (unsigned)g.bus.den_closed_overflow, am_bus_den_closed_count(&g.bus)); }
    setup(); (void)clx();
    { am_line_t l; memset(&l, 0, sizeof l); am_line_attach(&g, &l); for (int i = 0; i < 20; i++) am_machine_line(&g, &l); am_line_detach(&g, &l); }
    { uint16_t v = clx(); printf("line driver:      CLXDAT=%04x bit9=%s\n", v, (v & 0x0200) ? "set" : "clear"); }
    return 0;
}
