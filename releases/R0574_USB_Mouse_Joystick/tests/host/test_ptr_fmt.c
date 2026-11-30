/*
 * test_ptr_fmt.c - R0574 Gate 3 (I1): THE READER AGAINST THE REAL PRINTER. Core 0's real printers (usb_boot.c: usb0_status_field with its " kb:" " pt:" " pd:" tokens, usb0_format_rec through the drain:
 * the hid rd=named and rdlen records, the rdesc dump, the notes ptt, ptrproto, ptstage, the dead why=ptr, the dev and port records) run on the host (usb_boot.c BY INCLUSION through R0568's
 * test_usb0_boot.c, as test_ptr_ptt.c does) over synthetic stat words and records; the lines are written to stdout. tests/host/check_reader_fmt.py feeds them to read_s3b.py's own parsers and
 * compares every value: a mismatch is a defect of the reader's regexes or of the printer, found here and not at the sitting. No board; no image.
 */
#include "usb_host.h"
#include "usb_cells.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_descriptor.h"
#include "am_pad_quirk.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>

#define main r0568_boot_main
#include "test_usb0_boot.c"
#undef main

/* the chipset accessors the linked worker range needs (as test_ptr_ptt.c's, the same host stubs) */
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

static void emit_hex_rdesc(uint8_t slot, uint32_t ifn, const uint8_t *d, uint32_t len)
{
    uint32_t k, j, w[4];
    uint32_t n = (len > 256u ? 256u : len);
    for (k = 0u; k * 16u < n; k++) {
        for (j = 0u; j < 4u; j++) {
            uint32_t v = 0u, q;
            for (q = 0u; q < 4u; q++) {
                uint32_t idx = k * 16u + j * 4u + q;
                v |= (idx < len ? (uint32_t)d[idx] : 0u) << (8u * q);
            }
            w[j] = v;
        }
        rec(USBH_REC_RDESC, slot, (uint16_t)((ifn << 8) | k), len, w[0], w[1], w[2], w[3]);
    }
}

int main(void)
{
    uint32_t i;
    uint8_t d20[20];
    uint32_t sum = 0u;

    printf("FMT-BEGIN\n");
    for (i = 0u; i < 20u; i++) { d20[i] = (uint8_t)(0x10u + 7u * i); sum += d20[i]; }
    __atomic_store_n(&g_usb_cells.ctl.start, 1u, __ATOMIC_RELEASE);
    g_usb_cells.stat.seq = 2u; g_usb_cells.stat.state = USB_ST_RUN; g_usb_cells.stat.polls = 77u; g_usb_cells.stat.ndev = 4u; g_usb_cells.stat.nhub = 1u;
    for (i = 0u; i < 21u; i++) g_usb_cells.stat.kb[i] = 100u + i;
    for (i = 0u; i < 29u; i++) g_usb_cells.stat.pt[i] = 1000u + 3u * i;
    /* the records, in the order a boot writes them */
    rec(USBH_REC_HUB, 0, 4u, 0x00E0u, 3u | (100u << 8), 1u | (11u << 8), 1u | (1u << 8), 0);
    rec(USBH_REC_PORT, 0xFF, (uint16_t)(0x8000u | (0u << 8) | 4u), 0x0101u, 0x0001u, (uint32_t)USBH_PEV_CONNECT | ((uint32_t)USBH_SPD_FS << 8), 0, 0);
    rec(USBH_REC_HID, 3, 0, USBH_HID_NAMED, 0, 0, 0, 0);
    rec(USBH_REC_DEV, 3, 0x0079u, 0x181Cu | (0x0100u << 16), ((uint32_t)USBH_SPD_FS << 20) | 0x00004u | (1u << 24), (4u << 24) | (4u << 16) | 0u | (4u << 8), 0, 64u | (1u << 8) | (41u << 16));
    rec(USBH_REC_HID, 4, 1, USBH_HID_LEN, 20u, sum, 0, 0);
    emit_hex_rdesc(4, 1u, d20, 20u);
    rec(USBH_REC_HID, 4, 0, USBH_HID_SKIP, 0, 0, 0, 0);
    rec(USBH_REC_NOTE, 0xFF, USBH_NOTE_PTT, 0xFFFF0030u, 0, 0, 0, 0);
    rec(USBH_REC_NOTE, 0xFF, USBH_NOTE_PTRPROTO, 2u, 0, 0, 0, 0);
    rec(USBH_REC_NOTE, 0xFF, USBH_NOTE_PTSTAGE, 130u, 0, 0, 0, 0);
    rec(USBH_REC_DEAD, 0xFF, USBH_WHY_PTR, 0, 0, 0, 0, 0);
    usb0_kb_capture();
    usbp_hw_puts("FMT-STATUS [R0449 KS] t=5s frame=249");
    usb0_status_field();
    usbp_hw_puts(" aw: kbd_present=true wire_rd=15\n");
    for (i = 0u; i < 12u; i++) usb0_after_status();
    printf("%s", g_tx);
    printf("FMT-END sum=%u\n", sum);
    return 0;
}
