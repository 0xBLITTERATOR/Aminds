/*
 * test_ptr_named.c - R0574 Gate 3 (tests first), T-PTT's usbh_named clause (spec revision 3, MJ-7.2, MJ-4.4, MJ-13.1 T-PTT "usbh_named true for 0x0079:0x181C and for nothing else,
 * false when the magic is wrong"): the static function of usb_enum.c, reached by INCLUDING usb_enum.c in this translation unit (the precedent: R0573's test_usbk_wire.c includes usb_kbd.c).
 *   usbh_named(vidpid) is true iff ptt.magic == 0x50545431 and vidpid == (ptt.vid << 16 | ptt.pid), the cell read through S.cells; no VID:PID literal is spelled in the worker's range
 *   (the identity has ONE source, am_pad_quirk.h, published by core 0 in the cell: the test fills the cell from AM_PAD_QUIRK_CPRO_VID / _PID).
 * Every other VID:PID is false: the second identity 0x0738:0x2217 (the switch, FP21), the neighbouring PID, the swapped halves, a zero vidpid, all ones, one bit flipped in each of the 32 bits.
 * Built -DUSBH_HOST_FAKE -DAM_CORES_USB_KBD -DAM_CORES_USB_PTR with usb_worker.c, usb_xhci.c, usb_hub.c, usb_kbd.c, usb_ptr.c and the units (NOT usb_enum.c: it is included here).
 * NOT YET COMPILED: the seam is INTERFACE_NOTES_A.txt item 6.
 */
#include "usb_host.h"
#include "usb_cells.h"
#include "am_pad_quirk.h"
#include <stdio.h>
#include <string.h>

uint32_t usbh_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbh_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint64_t usbh_hw_now(void) { return 1000u; }
uint64_t usbh_hw_freq(void) { return 1000000u; }
void usbh_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbh_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbh_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }

usb_cells_t g_usb_cells;
#include "usb_enum.c"

static int fails, passes;
#define CHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } else passes++; } while (0)

int main(void)
{
    uint32_t id = ((uint32_t)AM_PAD_QUIRK_CPRO_VID << 16) | AM_PAD_QUIRK_CPRO_PID, b;
    int f0;

    printf("=== R0574 T-PTT (usbh_named): the named identity of ADR-0090 A4.1 ===\n");
    memset(&g_usb_cells, 0, sizeof g_usb_cells);
    memset(&usbh_state, 0, sizeof usbh_state);
    usbh_state.cells = &g_usb_cells;

    f0 = fails;
    CHECK(id == 0x0079181Cu, "the named identity is 0x0079:0x181C (am_pad_quirk.h)");
    /* the magic absent: nothing is named, not even the named device (MJ-7.2's last sentence; MJ-4.3) */
    g_usb_cells.ptt.vid = AM_PAD_QUIRK_CPRO_VID; g_usb_cells.ptt.pid = AM_PAD_QUIRK_CPRO_PID;
    g_usb_cells.ptt.magic = 0u;
    CHECK(!usbh_named(id), "magic 0: the Competition Pro is NOT named (the rule is consulted only when ptt carries its magic)");
    g_usb_cells.ptt.magic = 0x50545430u;
    CHECK(!usbh_named(id), "a wrong magic (0x50545430): not named");
    g_usb_cells.ptt.magic = 0x31545450u;
    CHECK(!usbh_named(id), "a byte-swapped magic: not named");
    g_usb_cells.ptt.magic = 0x50545431u;
    CHECK(usbh_named(id), "with the magic: 0x0079181C is named");
    CHECK(!usbh_named(0x0738u << 16 | 0x2217u), "0x0738:0x2217 (the second identity) is not named");
    CHECK(!usbh_named(0x0079u << 16 | 0x181Du) && !usbh_named(0x0079u << 16 | 0x181Bu), "the neighbouring PIDs are not named");
    CHECK(!usbh_named(0x181Cu << 16 | 0x0079u), "the swapped halves are not named");
    CHECK(!usbh_named(0u) && !usbh_named(0xFFFFFFFFu), "vidpid 0 and all ones are not named");
    for (b = 0u; b < 32u; b++) CHECK(!usbh_named(id ^ (1u << b)), "one bit flipped (bit %u): not named", b);
    /* the cell is the one source: a cell carrying another identity names THAT identity, and not the Competition Pro */
    g_usb_cells.ptt.vid = 0x1234u; g_usb_cells.ptt.pid = 0x5678u;
    CHECK(usbh_named(0x12345678u) && !usbh_named(id), "the identity is read from the cell (vid << 16 | pid), not spelled in the worker's range");
    /* the magic is read for EVERY call (the cell may be written late by core 0 before start only, but the function holds no copy) */
    g_usb_cells.ptt.magic = 0u;
    CHECK(!usbh_named(0x12345678u), "the magic withdrawn: nothing named again (no cached answer)");
    printf("  [%s] usbh_named\n", fails > f0 ? "FAIL" : "PASS");
    printf("T-PTT (usbh_named): %d checks, %d PASS, %d FAIL\n[%s] T-PTT (usbh_named)\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
