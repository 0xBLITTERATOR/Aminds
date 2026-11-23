/*
 * am_hostmap.c - R0564 (ADR-0086 D1.1): the usage -> host function table.
 * See am_hostmap.h.
 */
#include "am_hostmap.h"
#include "am_hid_report.h"   /* AM_HOST_NONE */

void am_hostmap_build(uint8_t map[256])
{
    unsigned i;

    if (map == (void *)0) {
        return;
    }
    for (i = 0u; i < 256u; i++) {
        map[i] = AM_HOST_NONE;
    }
    map[HID_USAGE_F12] = AM_PKT_HOST_MENU;
}
