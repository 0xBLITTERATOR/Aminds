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

    /*
     * R0436 D4 VERIFY diagnostics - the firmware's OWN response words,
     * captured whether the sequence succeeds or fails, so one bare-metal
     * session is conclusive rather than reporting a bare "failed" (main.c
     * prints them). resp_* are g_mbox[1] response codes: 0x80000000 =
     * success, 0x80000001 = "error parsing request buffer" (partial).
     * The base_ and pitch_ fields are the raw allocate-base and pitch
     * output words the firmware wrote back.
     */
    uint32_t resp_combined;    /* one-message attempt: response code       */
    uint32_t base_combined;    /* one-message attempt: raw base word        */
    uint32_t pitch_combined;   /* one-message attempt: raw pitch word       */
    uint32_t resp_cfg;         /* split attempt: config message response    */
    uint32_t resp_alloc;       /* split attempt: allocate message response  */
    uint32_t base_split;       /* split attempt: raw base word              */
    uint32_t pitch_split;      /* split attempt: raw pitch word             */
    int      attempt;          /* which attempt gave a usable FB: 1, 2, 0=none */

    /*
     * R0444 (ADR-0052 D2): the double-buffer + zero-copy-flip state.
     * `virt_height` is the VIRTUAL height the firmware granted (the request
     * is 2x physical, §1.1); `double_buffered` is set only when the grant is
     * >= 2x physical, so the second half is a real back buffer. If the
     * firmware refuses 2x, double_buffered stays 0 and am_fb_rpi4_flip is a
     * no-op - the single-buffer fallback (D2 alternative B, recorded on the
     * UART). `back_parity` is the half fb_on_line draws into (0 = the low
     * half, 1 = the high half at y = height); the governor toggles it each
     * field and the flip presents the other half. Single-buffered runs leave
     * back_parity 0 and draw into the one buffer, as before this release.
     */
    uint32_t virt_height;      /* virtual height granted (2x physical wanted) */
    int      double_buffered;  /* non-zero once a real 2x back buffer exists   */
    unsigned back_parity;      /* the half fb_on_line draws into: 0 or 1       */
    uint32_t flip_resp;        /* D4 VERIFY: last set-virtual-offset response  */
    uint32_t flip_yoff;        /* D4 VERIFY: granted y offset read back        */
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

/*
 * R0444 (ADR-0052 D2): present the field by a ZERO-COPY page flip. Issues
 * one VideoCore "set virtual offset" mailbox request (tag 0x00048009) to
 * move the GPU's scan-out base to y = parity * height - no CPU copy. The
 * granted offset is read back into fb->flip_yoff (the source requires the
 * response to be checked). No-op (and no mailbox traffic) when the buffer
 * is not double-buffered - the single-buffer fallback presents by continuous
 * scan-out, as before this release. `parity` selects which half to display
 * (0 = low half, 1 = high half at y = height).
 */
void am_fb_rpi4_flip(am_fb_rpi4_t *fb, unsigned parity);

/*
 * R0447 (boot 10): a hook the driver calls while it SPINS on the mailbox
 * (waiting for room, waiting for the reply). The flip's round-trip blocks
 * the core for longer than the PWM FIFO's 144 us, which boot 9 heard as
 * crackles on every field with the flip and on none without it; with the
 * audio drain installed here the wait feeds the FIFO exactly as the
 * governor's throttle wait does since boot 3. The driver knows nothing of
 * audio - it runs whatever is installed, or nothing. NULL uninstalls.
 */
void am_fb_rpi4_set_wait_hook(void (*hook)(void *), void *ctx);

/*
 * Clean the drawn framebuffer out of the ARM D-cache so the GPU scans out
 * every written pixel (D4 coherency VERIFY). Call after drawing when the
 * framebuffer is mapped cacheable. Cleans only the CURRENT back buffer's
 * half (height * pitch from the back base, R0444 §1.3), not the whole 2x
 * allocation. No-op if the framebuffer is not ready.
 */
void am_fb_rpi4_flush(const am_fb_rpi4_t *fb);

/*
 * R-PO diagnostics: the SoC's own core temperature (milli-degrees C) and
 * throttle flags (get-throttled: bit1 ARM-freq-capped, bit2 currently
 * throttled, bit3 soft-temp-limit; bits 16-19 = occurred-since-boot).
 * Returns non-zero on success. The primary-source thermal answer.
 */
int am_fb_rpi4_query_health(uint32_t *out_temp_mC, uint32_t *out_throttled);

/*
 * R0454 (ADR-0056 D1): the firmware's usable-DMA-channel mask (property tag
 * 0x00060001, bits 0-15 = channels 0-15, 1 = usable). One mailbox round
 * trip through this driver's single message buffer, so the CALLER orders it:
 * once per boot, after am_fb_rpi4_init, never concurrently with another
 * message. Returns 1 and *out_mask on success, 0 on a mailbox failure.
 */
int am_fb_rpi4_query_dma_mask(uint32_t *out_mask);

#endif /* AMINDS_HAL_RPI4_AM_FB_RPI4_H */
