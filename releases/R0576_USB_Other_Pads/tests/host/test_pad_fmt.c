/*
 * test_pad_fmt.c - R0576 Gate 3 (T-READER, the reader against the REAL printer; R0574's test_ptr_fmt.c is the precedent, not edited): core 0's real printers (usb_boot.c built with
 * AM_CORES_USB_PAD, BY INCLUSION through R0568's test_usb0_boot.c: usb0_format_rec's PADCLS record of SPEC OP-11.1 and usb0_status_field's " px:" token of OP-11.3) run on the host over synthetic
 * records and stat words; the lines go to stdout and tests/host/check_reader_fmt_pad.py feeds them to tests/target/read_s4.py's OWN parsers (PADCLS, PX) and compares every value. One PADCLS
 * record per verdict of OP-4.6 (0..10), the extremes of each field (page and usage 0xFFFF, the NOAPP word "none", ncoll 255, mps 2,047, dt near 2^32), a status line with sixteen distinct px words,
 * and a torn snapshot (" px: -"). No board; no image. The fake counter's frequency is R0567's 1,000,000 (fake_xhc.c): the record's microseconds equal its ticks there.
 */
#include "usb_host.h"
#include "usb_cells.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_descriptor.h"
#include "am_pad_quirk.h"
#include "am_hid_select.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>

#if !defined(AM_CORES_USB_PAD)
#error "test_pad_fmt is built with -DAM_CORES_USB_PAD=1"
#endif

#define main r0568_boot_main
#include "test_usb0_boot.c"
#undef main

uint32_t usbh_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbh_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint64_t usbh_hw_now(void) { return 1000u; }
uint64_t usbh_hw_freq(void) { return 1000000u; }
void usbh_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbh_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbh_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }

static void rec(uint8_t type, uint8_t slot, uint16_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f)
{
    uint32_t h = g_usb_cells.logw.head;
    usb_rec_t *r = &g_usb_cells.logw.rec[h % USB_LOG_N];
    r->seq = h; r->t_ms = 100u + h; r->type = type; r->slot = slot; r->a = a; r->b = b; r->c = c; r->d = d; r->e = e; r->f = f;
    __atomic_store_n(&g_usb_cells.logw.head, h + 1u, __ATOMIC_RELEASE);
}

/* the record exactly as usb_enum.c's usbh_padcls writes it (OP-11.1's payload) */
static void padcls(uint8_t slot, uint32_t ifn, uint32_t v, uint32_t app, uint32_t rid, uint32_t ncand, uint32_t ncoll, uint32_t slen, uint32_t plen, uint32_t dt, uint32_t f, uint32_t mps)
{
    uint32_t extra = ncoll > 1u ? ncoll - 1u : 0u;
    rec(USBH_REC_PADCLS, slot, (uint16_t)(ifn << 8 | v), app, rid | ncand << 8 | extra << 16, slen | plen << 16, dt, f | ncoll << 8 | mps << 16);
    printf("FMT-WANT slot=%u if=%u ncoll=%u v=%u app=%08x rid=%u cand=%u extra=%u slen=%u plen=%u mps=%u dt=%u f=%u\n", slot, ifn, ncoll, v, app, rid, ncand, extra, slen, plen, mps, dt, f);
}

int main(int argc, char **argv)
{
    uint32_t i, torn = argc > 1;

    (void)argv;

    printf("FMT-BEGIN\n");
    __atomic_store_n(&g_usb_cells.ctl.start, 1u, __ATOMIC_RELEASE);
    g_usb_cells.stat.seq = torn ? 3u : 2u;                                          /* an odd seq: the snapshot reads as torn (usb0_read_stat's seqlock) */
    g_usb_cells.stat.state = USB_ST_RUN; g_usb_cells.stat.polls = 77u; g_usb_cells.stat.ndev = 4u; g_usb_cells.stat.nhub = 1u;
    for (i = 0u; i < 21u; i++) g_usb_cells.stat.kb[i] = 100u + i;
    for (i = 0u; i < 29u; i++) g_usb_cells.stat.pt[i] = 1000u + 3u * i;
    for (i = 0u; i < USB_PX_N; i++) g_usb_cells.stat.px[i] = 5000u + 7u * i;        /* sixteen distinct words: an order error cannot read back equal */
    if (!torn) {
        padcls(2, 1, AM_HID_SEL_NOTJOY, 0x000C0001u, 0, 0, 0, 177, 0, 162, 0, 16);
        padcls(2, 2, AM_HID_SEL_NOTJOY, 0xFFFF0002u, 0, 0, 0, 20, 0, 54, 0, 8);
        padcls(3, 0, AM_HID_SEL_DRIVEN, 0x00010005u, 0, 1, 1, 49, 70, 270, 0x19, 8);
        padcls(3, 1, AM_HID_SEL_STRUCT, 0x00010004u, 0, 4, 8, 328, 0, 900, 0, 64);
        padcls(3, 2, AM_HID_SEL_LONG, AM_HID_SEL_NOAPP, 0, 0, 0, 1025, 0, 3, 0, 64);
        padcls(3, 3, AM_HID_SEL_MALFORMED, AM_HID_SEL_NOAPP, 0, 0, 0, 11, 0, 2, 0, 64);
        padcls(4, 0, AM_HID_SEL_PUSHDEEP, AM_HID_SEL_NOAPP, 0, 0, 0, 59, 0, 4, 0, 2047);
        padcls(4, 1, AM_HID_SEL_EXTUSAGE, 0x00010005u, 0, 0, 2, 96, 0, 5, 0, 64);
        padcls(4, 2, AM_HID_SEL_FIELDBIG, 0x00010005u, 1, 2, 1, 69, 0, 6, 0, 512);
        padcls(4, 3, AM_HID_SEL_MULTIPKT, 0x00010005u, 2, 1, 1, 74, 0, 7, 0, 64);
        padcls(5, 0, AM_HID_SEL_POOLFULL, 0x00010005u, 0, 1, 1, 49, 70, 8, 0x1F, 8);
        padcls(5, 1, AM_HID_SEL_TOORID, 0x00010005u, 0, 0, 255, 31, 0, 4294967295u, 0, 64);
        padcls(5, 2, AM_HID_SEL_NOTJOY, 0xFFFFFFFEu, 0, 0, 0, 5, 0, 0, 0, 1);
    }
    usb0_kb_capture();                                                              /* torn mode: the capture (odd seq) tears ... */
    if (argc > 2) {
        g_usb_cells.stat.seq = 4u;                                                  /* ... and the status read does not: " kb: - pt: - pd: - px: -" (argv "torn" "kbonly") */
    }
    usbp_hw_puts("FMT-STATUS [R0449 KS] t=5s frame=249");
    usb0_status_field();
    usbp_hw_puts(" aw: kbd_present=true wire_rd=15\n");
    for (i = 0u; i < 16u; i++) usb0_after_status();
    printf("%s", g_tx);
    printf("FMT-END torn=%u\n", torn);
    return 0;
}
