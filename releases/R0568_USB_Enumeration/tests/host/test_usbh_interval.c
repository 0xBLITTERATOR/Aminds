/*
 * test_usbh_interval.c - R0568 Gate 3, T-INTV (spec revision 5, 6.9, 11.2): usbh_ival against the hand table and the whole 1..255
 * sweep (FS/LS: floor(log2(8b)) clamped to [3, 10]; HS: clamp(b, 1, 16) - 1; a HS hub status endpoint with 0xFF reads 12 first).
 * Model in force: Opus 5.5.
 */
#include "usb_host.h"

#include <stdio.h>

int main(void)
{
    static const unsigned fsb[] = { 1, 2, 3, 4, 8, 10, 16, 32, 64, 128, 255 }, fsw[] = { 3, 4, 4, 5, 6, 6, 7, 8, 9, 10, 10 };
    static const unsigned hsb[] = { 1, 4, 12, 16 }, hsw[] = { 0, 3, 11, 15 };
    unsigned i, b, v, l, want, fails = 0;

    for (i = 0; i < sizeof fsb / sizeof fsb[0]; i++) {
        if (usbh_ival(USBH_SPD_FS, fsb[i], 0) != fsw[i] || usbh_ival(USBH_SPD_LS, fsb[i], 0) != fsw[i]) {
            printf("[FAIL] FS/LS %u -> %u, want %u\n", fsb[i], usbh_ival(USBH_SPD_FS, fsb[i], 0), fsw[i]);
            fails++;
        }
    }
    for (i = 0; i < sizeof hsb / sizeof hsb[0]; i++) {
        if (usbh_ival(USBH_SPD_HS, hsb[i], 0) != hsw[i]) { printf("[FAIL] HS %u\n", hsb[i]); fails++; }
    }
    if (usbh_ival(USBH_SPD_HS, 0xFFu, 1) != 11u) { printf("[FAIL] HS hub 0xFF -> %u, want 11\n", usbh_ival(USBH_SPD_HS, 0xFFu, 1)); fails++; }
    if (usbh_ival(USBH_SPD_HS, 0x10u, 1) != 15u) { printf("[FAIL] HS hub 0x10\n"); fails++; }
    if (usbh_ival(USBH_SPD_HS, 0x0Cu, 1) != 11u) { printf("[FAIL] HS hub 0x0C\n"); fails++; }
    for (b = 1; b <= 255; b++) {
        v = 8u * b;
        for (l = 0; (v >> (l + 1)) != 0u; l++) {
        }
        want = l < 3u ? 3u : (l > 10u ? 10u : l);
        if (usbh_ival(USBH_SPD_FS, b, 0) != want) { printf("[FAIL] sweep %u\n", b); fails++; }
    }
    printf("T-INTV: %u failures\n", fails);
    return fails == 0u ? 0 : 1;
}
