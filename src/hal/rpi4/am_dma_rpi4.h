/*
 * am_dma_rpi4.h - R0440 (ADR-0048 D1/D2): one BCM2711 DMA channel, driven
 * from the Pi 4 display sink so that the framebuffer copy leaves Core 0.
 *
 * WHAT THIS IS. A minimal driver for ONE "full" DMA channel (0-6) of the
 * BCM2711 DMA controller: pick the channel the firmware offers, enable it,
 * reset it, arm a single 8-word control block per line, and poll for
 * completion. No chaining, no interrupt, no 2D mode, no DREQ - a
 * memory-to-memory copy of one scan line, armed once per published
 * Display-Representation line and awaited before the next arm (ADR-0048 D1
 * step 3: CS.ACTIVE == 0 before EVERY CONBLK_AD write).
 *
 * WHAT IT IS NOT. It is not a general DMA service: there is one channel,
 * one client (am_fb_rpi4.c) and one shape of transfer. ADR-0048's
 * Consequences note that a later HAL need may reuse it; nothing here is
 * generalised in advance for that (§6.5).
 *
 * SOURCES (No Magic, §7.2; No Fabricated Knowledge, §6.4). Every register
 * offset, bit position and address below is the "BCM2711 ARM Peripherals"
 * datasheet's, chapter 4 ("DMA Controller") and §1.2.4 ("Legacy master
 * addresses"), as extracted and stored in this release's own
 * docs/sources/, and is tagged with the Gate 0 finding (F-DMn,
 * releases/R0440_Display_DMA_Line_Copy/docs/research_gate0.md) that carries
 * it. The usable-channel mask is the firmware's own (Mailbox property
 * interface, "Get DMA channels" 0x00060001) and is READ at boot, never
 * assumed. Emu68/WinUAE were not consulted (ADR-0048's ground-truth line).
 *
 * NOT HARDWARE-VALIDATED. This code builds in the cross toolchain and its
 * arithmetic is proven host-side (this release's tests/host/test_dma_arith.c,
 * inside `verify`). That the firmware offers a channel on this board, that
 * the engine accepts the 0xC000_0000 alias for a .bss buffer and for the
 * granted framebuffer, and above all THAT AN ARM CLEAN TO THE POINT OF
 * COHERENCY IS SUFFICIENT FOR THIS BUS MASTER, are Francesco's Bare-Metal
 * Target Validation (ADR-0048 D4, §34.5). The datasheet is silent on the
 * ARM's caches; ADR-0048 records that non-coherence is an INFERENCE and the
 * bands capture is its proof.
 *
 * Per ADR-0008 this is a CONCRETE Pi 4 driver, confined to src/hal/rpi4/
 * and never included from src/machine/.
 */
#ifndef AMINDS_HAL_RPI4_AM_DMA_RPI4_H
#define AMINDS_HAL_RPI4_AM_DMA_RPI4_H

#include <stdint.h>

/*
 * ARM physical -> VideoCore LEGACY MASTER address (datasheet §1.2.4,
 * F-DM9): "Software accessing RAM using the DMA engines must use legacy
 * addresses (between 0xC000_0000 and 0xFFFF_FFFF)". The transform is the
 * physical address's low 30 bits OR 0xC000_0000 - the same one
 * am_fb_rpi4.c's ARM_TO_VC_BUS already spells for the mailbox, and the
 * same alias the framebuffer allocate returns. It is written here as well,
 * rather than shared, so that this driver depends on no other file
 * (§6.5: am_fb_rpi4.c's macro is R0436's and is not moved); the host check
 * asserts the two spellings agree, which is what keeps them from drifting.
 *
 * THE 1 GB BOUND that makes the mask safe (F-DM15): channels 0-6 are "the
 * 30-bit DMA engines (DMA0-6)" and reach RAM through the window ENABLE.PAGE
 * (bits 27:24, reset 0) positions - "( page<<30 | addr[29:0] )". With PAGE
 * at 0 the window is the first gigabyte, so an address at or above
 * 0x4000_0000 would silently ALIAS rather than fault. am_dma_rpi4_init
 * checks both ranges and refuses (the sink then falls back to the direct
 * draw); PAGE itself is never written.
 */
#define AM_DMA_RPI4_BUS(p) \
    ((((uint32_t)(uintptr_t)(p)) & 0x3FFFFFFFu) | 0xC0000000u)

/* The first address the 30-bit engines cannot reach with PAGE = 0. */
#define AM_DMA_RPI4_RAM_LIMIT 0x40000000u

/*
 * Transfer Information bits (F-DM6, the datasheet's TI register table).
 * These are the CONTROL BLOCK's word 0, so they are the client's to set -
 * the only part of the DMA register map this header exposes; the channel's
 * own registers stay inside am_dma_rpi4.c.
 *
 * For a memory-to-memory line copy: both addresses INCREMENT and both
 * widths are 128-bit ("1 = Use 128-bit source read width"; "the address
 * will increment by 4, if DEST_WIDTH=0 else by 32"), which is
 * SRC_INC | SRC_WIDTH | DEST_INC | DEST_WIDTH = 0x00000330. INTEN is clear
 * (the completion is polled, not interrupted), TDMODE is clear (linear
 * mode: TXFR_LEN is one length in bytes), WAIT_RESP is clear (nothing
 * depends on write landing order - the ARM never reads the framebuffer and
 * successive lines target different rows, ADR-0048 D1), no DREQ bit is set
 * (an unpaced memory-to-memory transfer) and BURST_LENGTH is left at the
 * datasheet's default 0.
 */
#define AM_DMA_RPI4_TI_INTEN      (1u << 0)
#define AM_DMA_RPI4_TI_TDMODE     (1u << 1)
#define AM_DMA_RPI4_TI_WAIT_RESP  (1u << 3)
#define AM_DMA_RPI4_TI_DEST_INC   (1u << 4)
#define AM_DMA_RPI4_TI_DEST_WIDTH (1u << 5)
#define AM_DMA_RPI4_TI_SRC_INC    (1u << 8)
#define AM_DMA_RPI4_TI_SRC_WIDTH  (1u << 9)

/*
 * The control block (Table 34, F-DM3): "Control Blocks (CB) are 8 words
 * (256 bits) in length and must start at a 256-bit aligned address". The
 * datasheet's requirement is 32 bytes; 64 is used here so that no control
 * block shares a Cortex-A72 cache line with another object - the ARM writes
 * it and cleans it to the Point of Coherency while the engine may be
 * reading a neighbouring one (ADR-0048 D1).
 */
typedef struct am_dma_cb {
    uint32_t ti;          /* word 0: Transfer Information                  */
    uint32_t source_ad;   /* word 1: source, a legacy master address       */
    uint32_t dest_ad;     /* word 2: destination, a legacy master address  */
    uint32_t txfr_len;    /* word 3: length in bytes (linear mode)         */
    uint32_t stride;      /* word 4: 2D stride - unused, 0                 */
    uint32_t nextconbk;   /* word 5: next CB - none, 0                     */
    uint32_t reserved0;   /* words 6-7: "Reserved - set to zero."          */
    uint32_t reserved1;
} __attribute__((aligned(64))) am_dma_cb_t;

/*
 * The channel's own state. Everything but `channel` is diagnostic: the
 * bring-up VERIFY list (ADR-0048 D4) is printed from these fields, and the
 * three counters are the completeness detector the bands capture cannot be
 * (a dropped line is invisible in a static picture - D4 item 3).
 */
typedef struct am_dma_rpi4 {
    uint32_t mask;       /* the firmware's usable-channel mask, as returned  */
    int      channel;    /* the chosen full channel 0..6, or -1 = fall back  */
    int      range_ok;   /* 1 = both ranges below 1 GB (F-DM15), 0 = refused */
    uint32_t bus_stage;  /* the staging block's legacy bus address (printed) */
    uint32_t bus_fb;     /* the framebuffer's legacy bus address  (printed)  */
    uint32_t debug0;     /* DEBUG readback after the first transfer          */
    uint32_t cs_err;     /* the CS word sampled with it                      */
    uint32_t stalls;     /* polls that found the PREVIOUS line still ACTIVE  */
    uint32_t timeouts;   /* bounded waits that expired: line dropped, fallback */
    uint32_t errors;     /* CS.ERROR seen on a poll (§4.4 clears ACTIVE too)  */
} am_dma_rpi4_t;

/*
 * Choose, enable and reset the channel. `mask` is the firmware's
 * usable-channel mask (tag 0x00060001), read by the CALLER - the mailbox
 * helper has one static message buffer and the framebuffer geometry must be
 * latched out of it first (ADR-0048 D2, the g_mbox ordering constraint), so
 * the query is the sink's and the mask arrives here as a value.
 *
 * The two ranges are given as FIRST and LAST byte addresses (inclusive), so
 * that `last <= 0x3FFF_FFFF` is exactly ADR-0048 D2's "base + height x pitch
 * <= 0x40000000". Returns 0 with `channel` set, or -1 (no usable full
 * channel, or a range the 30-bit engines cannot reach) - on -1 the caller
 * must fall back to the direct draw. Idempotent: the shipped image calls it
 * twice (ADR-0048 D2), and the second CS.RESET aborts any transfer still in
 * flight from the previous stage, which is intended.
 */
int am_dma_rpi4_init(am_dma_rpi4_t *d, uint32_t mask,
                     uintptr_t stage_first, uintptr_t stage_last,
                     uintptr_t fb_first, uintptr_t fb_last);

/*
 * Arm the channel on `cb`: clean the control block's one cache line to the
 * Point of Coherency, barrier, write CONBLK_AD, then CS = ACTIVE|END|INT.
 * THE CALLER MUST HAVE SEEN CS.ACTIVE == 0 (am_dma_rpi4_wait_idle) - the
 * datasheet licenses a CONBLK_AD write only when the channel is not running.
 * Completion is not awaited here; the next line's wait is where it lands.
 */
void am_dma_rpi4_arm(const am_dma_rpi4_t *d, const am_dma_cb_t *cb);

/* CS.ACTIVE != 0 - one peripheral read. */
int am_dma_rpi4_busy(const am_dma_rpi4_t *d);

/*
 * Spin until the channel is idle, BOUNDED (~1 ms of the ARM generic timer).
 * Returns 0 when idle, -1 on expiry (with `timeouts` incremented - the
 * caller then stops the channel and abandons the DMA path). Counts a stall
 * when the first poll finds the previous line's transfer still running, and
 * samples CS.ERROR on every poll (§4.4: an errored transfer clears ACTIVE,
 * so without the sample a failed line would be invisible). Issues a `dsb`
 * after the last CS read, before the caller's next RAM stores (§1.3).
 */
int am_dma_rpi4_wait_idle(am_dma_rpi4_t *d);

/*
 * Stop the channel: CS = RESET, then a brief bounded re-poll. Called before
 * the sink abandons the DMA path, so that the engine and the ARM are never
 * both live on the framebuffer (ADR-0048 D3).
 */
void am_dma_rpi4_stop(am_dma_rpi4_t *d);

/* Sample DEBUG and CS once, into the diagnostic fields (D4 item 2). NOT on
 * the per-line path: the sink calls it once, after the first transfer. */
void am_dma_rpi4_sample_debug(am_dma_rpi4_t *d);

/* stalls/timeouts/errors = 0. Per RUN, so each measured configuration
 * reports its own (ADR-0048 D4 item 4). */
void am_dma_rpi4_reset_counters(am_dma_rpi4_t *d);

#endif /* AMINDS_HAL_RPI4_AM_DMA_RPI4_H */
