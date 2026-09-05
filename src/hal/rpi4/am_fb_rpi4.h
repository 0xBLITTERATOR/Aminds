/*
 * am_fb_rpi4.h - R0436 (ADR-0044 D3/D5): the Raspberry Pi 4 VideoCore
 * mailbox framebuffer, the Physical Display end of the §21.3 pipeline.
 *
 * This is the platform's implementation of the HAL display sink
 * (am_display_sink_t): it allocates a linear framebuffer through the
 * BCM2711 VideoCore mailbox property interface (channel 8) and its
 * on_line callback draws each completed Display-Representation line into
 * it, single-buffered and free-running (ADR-0044 D3 - no governor, tear
 * on scan-out; the pacing release decides double-buffering).
 *
 * Per ADR-0008 this is a CONCRETE Pi 4 driver, confined to src/hal/rpi4/
 * and never included from src/machine/. The board-agnostic boundary is
 * am_display_sink.h; this file is one board behind it.
 *
 * BRING-UP VERIFY (ADR-0044 D4, §34.5 - Francesco's alone): the exact
 * mailbox tag sequence, the returned base/pitch/geometry, the cache and
 * bus-address coherency, and whether the firmware yields a linear
 * framebuffer at the requested depth are confirmed ON THE BOARD. The
 * datasheet and the firmware property-interface documentation are the
 * authority; the host mock (tests/machine/test_display_sink.c) proves
 * the model side with no hardware. Nothing here has been run on silicon.
 */
#ifndef AMINDS_HAL_RPI4_AM_FB_RPI4_H
#define AMINDS_HAL_RPI4_AM_FB_RPI4_H

#include <stdint.h>
#include "aminds/am_display_sink.h"

/*
 * The framebuffer geometry requested from the firmware. Width is one
 * historical hires line's worth of periods (the longest, 912 - ADR-0044
 * D5: units periods map to columns) and height one PAL field's lines
 * plus the wrap line. The firmware MAY return different geometry; the
 * draw path clamps to whatever am_fb_rpi4_init records, which is the
 * VERIFY item (D4).
 */
#define AM_FB_RPI4_REQ_WIDTH   912u
#define AM_FB_RPI4_REQ_HEIGHT  313u
#define AM_FB_RPI4_REQ_DEPTH   32u    /* XRGB8888 - the likely bring-up depth */

typedef struct am_fb_rpi4 {
    volatile uint32_t *base;   /* framebuffer base, ARM-visible virtual addr */
    uint32_t pitch;            /* bytes per row, as the firmware returns it  */
    uint32_t width;            /* pixels per row, as granted                 */
    uint32_t height;           /* rows, as granted                           */
    uint32_t depth;            /* bits per pixel, as granted                 */
    int      ready;            /* non-zero once the mailbox sequence succeeded */
} am_fb_rpi4_t;

/*
 * Runs the VideoCore mailbox framebuffer allocate/configure sequence and
 * fills `fb`. Returns 0 on success (fb->ready set), non-zero on a
 * mailbox failure or an implausible response. Idempotent enough to call
 * once at boot. No allocation; `fb` is caller-owned static storage
 * (ADR-0016 C10, the target's no-heap rule).
 */
int am_fb_rpi4_init(am_fb_rpi4_t *fb);

/*
 * The HAL display sink backed by `fb`. on_line draws one line; on_frame
 * is a no-op in this release (single-buffered, ADR-0044 D3). `fb` must
 * outlive the returned sink and should be am_fb_rpi4_init'd first; if it
 * is not ready the callbacks are safe no-ops.
 */
am_display_sink_t am_fb_rpi4_sink(am_fb_rpi4_t *fb);

#endif /* AMINDS_HAL_RPI4_AM_FB_RPI4_H */
