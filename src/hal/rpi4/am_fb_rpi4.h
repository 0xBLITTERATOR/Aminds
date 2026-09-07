/*
 * am_fb_rpi4.h - R0436 (ADR-0044 D3/D5): the Raspberry Pi 4 VideoCore
 * mailbox framebuffer, the Physical Display end of the §21.3 pipeline.
 *
 * This is the platform's implementation of the HAL display sink
 * (am_display_sink_t): it allocates a linear framebuffer through the
 * BCM2711 VideoCore mailbox property interface (channel 8) and its
 * on_line callback converts each completed Display-Representation line
 * into a staging buffer, from which a DMA channel copies it into the
 * framebuffer, lagging the model by up to one line (R0440, ADR-0048 D1 -
 * this clause is ADR-0048's amendment of ADR-0044 D3's draw path, dated
 * 2026-09-07; ADR-0048 D6 names this header). The BUFFER policy is
 * unchanged: single-buffered and free-running (ADR-0044 D3 - no governor,
 * tear on scan-out; the pacing release decides double-buffering).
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
#include "am_dma_rpi4.h"   /* R0440 (ADR-0048): the channel that does the copy */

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
     * R0440 (ADR-0048 D1/D2): the DMA line copy. `dma_path` is 1 while the
     * channel owns the framebuffer and 0 on the direct-draw fallback - no
     * usable full channel, a range the 30-bit engines cannot reach, or a
     * bounded wait that expired mid-run (the channel is reset first, D3).
     * `lines_dma` counts the lines actually armed: one per published line,
     * so `height` per field, and the ONLY completeness detector - the bands
     * capture cannot show a dropped line (D4 item 3).
     */
    am_dma_rpi4_t dma;
    int           dma_path;
    uint32_t      lines_dma;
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
 * Clean the drawn framebuffer out of the ARM D-cache so the GPU scans out
 * every written pixel (D4 coherency VERIFY). Call after drawing when the
 * framebuffer is mapped cacheable. No-op if the framebuffer is not ready.
 *
 * R0440 (ADR-0048 D3/D6) CHANGES THIS CONTRACT, and says so rather than
 * changing it quietly: on the DMA path (`dma_path` != 0) this is a NO-OP,
 * because the ARM no longer writes the framebuffer at all and holds no
 * dirty line of it - the engine writes RAM through the 0xC000_0000 window
 * the VideoCore scans out. It keeps its R0436 meaning, exactly, on the
 * direct-draw FALLBACK. Callers need not know which: calling it after a
 * field is correct on both paths.
 */
void am_fb_rpi4_flush(const am_fb_rpi4_t *fb);

/*
 * R-PO diagnostics: the SoC's own core temperature (milli-degrees C) and
 * throttle flags (get-throttled: bit1 ARM-freq-capped, bit2 currently
 * throttled, bit3 soft-temp-limit; bits 16-19 = occurred-since-boot).
 * Returns non-zero on success. The primary-source thermal answer.
 */
int am_fb_rpi4_query_health(uint32_t *out_temp_mC, uint32_t *out_throttled);

#endif /* AMINDS_HAL_RPI4_AM_FB_RPI4_H */
