/*
 * ptr_common.inc - R0574 Gate 3 (tests first): the wire world's P5 part shared by T-WIRE-P and T-CELLS-P. Included AFTER R0573's test_usbk_wire.c
 * (renamed main), whose statics it uses: world_open_wire, g_usb_cells, usbh_state, K, usbh_pg. NOT YET COMPILED (INTERFACE_NOTES_A.txt).
 */
#ifndef R0574_PTR_COMMON_INC
#define R0574_PTR_COMMON_INC
#include "am_hid_descriptor.h"
#include "am_pad_quirk.h"

#define FLOOR_TICKS 8000u              /* 8 ms at the fake 1 MHz counter (usbh_hw_freq above) */
#define STAT_TICKS  1000000u           /* 1 s */

#define SLOT_M 2u
#define SLOT_P 3u
static uint64_t g_pnow;
static void wp_open(void)
{
    am_pad_map_t m;
    unsigned i;
    world_open_wire();                                   /* R0573's: the cells, usbh_kbd_init, two keyboard pipes, kbd_input_init, the record sink */
    (void)am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &m);
    g_usb_cells.ptt.state = 1u;                          /* core 0's table, as usb_boot.c stores it (MJ-10.1) */
    g_usb_cells.ptt.vid = AM_PAD_QUIRK_CPRO_VID; g_usb_cells.ptt.pid = AM_PAD_QUIRK_CPRO_PID;
    g_usb_cells.ptt.maplen = (uint32_t)sizeof m;
    for (i = 0u; i < sizeof m; i++) g_usb_cells.ptt.map[i] = ((const uint8_t *)&m)[i];
    g_usb_cells.ptt.magic = USB_PTT_MAGIC;
    usbh_ptr_init(FLOOR_TICKS, STAT_TICKS);
    usbh_state.s[SLOT_M].used = 1u; usbh_state.s[SLOT_M].p[0].dci = 3u; usbh_state.s[SLOT_M].p[0].hid = 1u; usbh_state.s[SLOT_M].p[0].pk = 1u;
    usbh_state.s[SLOT_P].used = 1u; usbh_state.s[SLOT_P].p[0].dci = 3u; usbh_state.s[SLOT_P].p[0].hid = 1u; usbh_state.s[SLOT_P].p[0].pk = 2u;
    g_pnow = 10u * STAT_TICKS;
}
static void put_report(uint32_t ws, const uint8_t *r, uint32_t len)
{
    uint32_t i;
    for (i = 0u; i < len; i++) ((volatile uint8_t *)usbh_pg(USBH_PG_SLOT0 + ws * USBH_SLOT_PAGES + USBH_SPG_BUF))[USBH_BUF_RING(0u) + i] = r[i];
}
static uint32_t ring_free(void) { return USB_KBW_N - (g_usb_cells.kbw.wr - g_usb_cells.kbr.rd); }

#endif
