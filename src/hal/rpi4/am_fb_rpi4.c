/*
 * am_fb_rpi4.c - R0436 (ADR-0044 D3/D5): the BCM2711 VideoCore mailbox
 * framebuffer and its Display-Representation draw.
 *
 * R0440 (ADR-0048 D1/D3/D6) amends the DRAW PATH, and only that: on_line
 * now converts each line into one of two cache-resident staging buffers and
 * a BCM2711 DMA channel copies it into the framebuffer, so the ~6 % of the
 * busy run that was Core 0's DRAM traffic becomes the engine's. The buffer
 * policy (single-buffered, tear on scan-out, no swap), the ADR-0044 D5
 * colour mapping and the geometry are UNCHANGED. The R0436 per-pixel draw
 * survives verbatim as the fallback, taken when the firmware offers no full
 * channel, when a buffer lies outside the engines' 1 GB window, or when a
 * bounded wait expires mid-run.
 *
 * SOURCES (No Magic, §7.2): the mailbox register offsets and the channel
 * numbering are the "BCM2711 ARM Peripherals" datasheet's VideoCore
 * mailbox section; the property tags and their argument layouts are the
 * Raspberry Pi firmware "Mailbox property interface" documentation
 * (github.com/raspberrypi/firmware/wiki/Mailbox-property-interface). Both
 * are Authorized Technical Ground Truth for the reference platform
 * (§1.5). Every constant below cites which one it comes from; none is a
 * carried-over guess. Emu68/WinUAE were not consulted (ADR-0044 ground
 * truth line).
 *
 * NOT HARDWARE-VALIDATED. This code builds in the cross toolchain; the
 * returned base/pitch/geometry and the cache/bus-address coherency are
 * Francesco's Bare-Metal Target Validation (ADR-0044 D4, §34.5). The
 * exact tag sequence is written from the documentation, and the board is
 * the arbiter.
 */
#include "am_fb_rpi4.h"
#include <stddef.h>

#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

/*
 * BCM2711 low-peripheral-mode base, the same 0xFE000000 uart0.c derives
 * its 0xFE201000 PL011 window from (datasheet §1.2.4 "ARM addresses").
 * The VideoCore mailbox sits at base + 0xB880 (datasheet, "Mailbox").
 */
#define PERIPHERAL_BASE 0xFE000000u
#define MBOX_BASE       (PERIPHERAL_BASE + 0xB880u)

#define MBOX_READ    (MBOX_BASE + 0x00u)
#define MBOX_STATUS  (MBOX_BASE + 0x18u)
#define MBOX_WRITE   (MBOX_BASE + 0x20u)

#define MBOX_STATUS_FULL  0x80000000u   /* bit 31: outbound mailbox full  */
#define MBOX_STATUS_EMPTY 0x40000000u   /* bit 30: inbound mailbox empty  */

/* The ARM->VideoCore property channel (firmware property-interface doc). */
#define MBOX_CHANNEL_PROP 8u

/* Property-interface framing (firmware property-interface doc). */
#define MBOX_CODE_REQUEST      0x00000000u
#define MBOX_CODE_RESP_SUCCESS 0x80000000u
#define MBOX_TAG_END           0x00000000u

/* Framebuffer property tags (firmware property-interface doc). */
#define TAG_SET_PHYS_WH   0x00048003u   /* set physical (display) width/height */
#define TAG_SET_VIRT_WH   0x00048004u   /* set virtual (buffer)  width/height  */
#define TAG_SET_DEPTH     0x00048005u   /* set bits per pixel                  */
#define TAG_SET_PIXORDER  0x00048006u   /* 0 = BGR, 1 = RGB                    */
#define TAG_ALLOCATE_FB   0x00040001u   /* in: alignment; out: base, size      */
#define TAG_GET_PITCH     0x00040008u   /* out: bytes per row                  */

/*
 * R0440 (ADR-0048 D2): which DMA channels the firmware leaves to us
 * (firmware property-interface doc, "Get DMA channels"): request length 0,
 * response one u32, "Bits 0-15: DMA channels 0-15 (0=do not use, 1=usable)".
 * "Caller assumes that the VC has enabled all the usable DMA channels" -
 * which is why the driver's ENABLE write is idempotent if that holds and
 * load-bearing if it does not.
 */
#define TAG_GET_DMA_CHANNELS 0x00060001u

#define PIXORDER_RGB 1u

/*
 * ARM physical -> VideoCore bus address (datasheet §1.2.4). The GPU sees
 * ARM RAM through its own bus aliases; 0xC0000000 selects the RAM window
 * the datasheet calls "the 1G uncached range C000_0000->ffff_ffff"
 * (chapter 4's ENABLE PAGE/PAGELITE descriptions) and whose bus addresses
 * §1.2.3 maps "onto the uncached bus address range on the VideoCore
 * starting at 0x0_0000_0000". R0440 (ADR-0048's Gate 2, attempt 2)
 * reconciles the earlier wording here - "the L2-cache-bypassing
 * ('uncached') alias" - to the source's: UNCACHED IS SAID OF THE
 * VIDEOCORE'S caches, not the ARM's, about which the datasheet says
 * nothing at all. The ARM's caches remain the ARM's to maintain, which is
 * what the cleans in this file and in am_dma_rpi4.c do. It is the standard
 * choice for a message buffer the ARM and GPU must both see coherently,
 * and (R0440) it is the address form the DMA engines require for RAM
 * (§1.2.4, F-DM9). The low-1GB mask is safe because the mailbox message
 * buffer is a small .bss object in low RAM - and, for the DMA path, because
 * am_dma_rpi4_init CHECKS both ranges against 0x4000_0000 rather than
 * trusting it. WHICH alias the firmware in this configuration wants is a
 * VERIFY item (D4).
 */
#define ARM_TO_VC_BUS(p) ((((uint32_t)(uintptr_t)(p)) & 0x3FFFFFFFu) | 0xC0000000u)

/*
 * The message buffer: 16-byte aligned (the low four bits of the address
 * carry the channel number, so the buffer must not use them - firmware
 * property-interface doc). Static, per ADR-0016 C10 (no heap on target).
 * One word slot count generous enough for the six tags below plus their
 * headers and the end tag.
 */
#define MBOX_BUF_WORDS 36u
static volatile uint32_t g_mbox[MBOX_BUF_WORDS] __attribute__((aligned(16)));

/*
 * R0440 (ADR-0048 D1): the two STAGING LINE BUFFERS and their control
 * blocks. Static and in .bss, per ADR-0016 C10 (no heap on target), and
 * 64-BYTE ALIGNED: one staging line is AM_FB_RPI4_REQ_WIDTH x 4 = 3,648
 * bytes = 57 x 64, so neither staging line nor control block shares a
 * Cortex-A72 cache line with its neighbour - the ARM cleans one while the
 * engine may be reading the other.
 *
 * WHY TWO. The wait for the channel sits AFTER the conversion and the clean
 * and immediately before the arm, so line N's conversion overlaps line N-1's
 * copy; that overlap is the second buffer's only reason (with the wait
 * before the conversion, one buffer would be exactly as safe and the second
 * would be state without a reason, §7.2). Reuse is safe by construction: the
 * buffer being converted now was armed two lines ago and its transfer
 * completed before the previous line's arm - this same wait.
 *
 * They are sized by the REQUESTED width, not the granted one, because they
 * are .bss objects fixed at link time; `n` is clamped to both (the sink
 * boundary promises no bound on `units`).
 */
static uint32_t g_stage[2][AM_FB_RPI4_REQ_WIDTH] __attribute__((aligned(64)));
static am_dma_cb_t g_cb[2];
static unsigned g_next;   /* which staging buffer the next line uses: 0 or 1 */

/*
 * Cache maintenance for the message buffer. main.c enables the MMU and
 * D-cache, so the ARM's writes to g_mbox may sit in cache where the GPU
 * (reading the uncached alias) would not see them, and the GPU's written
 * response would not be seen by a stale cached read. `dc civac` cleans
 * and invalidates one cache line by virtual address; we sweep the whole
 * buffer. VERIFY (D4): whether this, an uncached mapping, or nothing at
 * all is what the board actually needs.
 */
static void mbox_buf_clean_invalidate(void)
{
    uintptr_t p = (uintptr_t)g_mbox;
    uintptr_t end = p + sizeof(g_mbox);
    __asm__ volatile("dsb sy" ::: "memory");
    for (; p < end; p += 64u) {   /* 64-byte cache line, Cortex-A72 */
        __asm__ volatile("dc civac, %0" :: "r"(p) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
    __asm__ volatile("isb" ::: "memory");
}

/*
 * One property-interface mailbox call: hand the GPU the message buffer's
 * bus address on channel 8, spin until it replies, and report whether
 * the firmware set the success code. Polling, no interrupts - the same
 * posture as uart0.c.
 */
static int mbox_call(void)
{
    uint32_t addr = ARM_TO_VC_BUS(g_mbox);
    uint32_t msg = (addr & ~0xFu) | (MBOX_CHANNEL_PROP & 0xFu);
    uint32_t got;

    mbox_buf_clean_invalidate();

    /* Wait for room, then post the message. */
    while (MMIO32(MBOX_STATUS) & MBOX_STATUS_FULL) {
        /* spin */
    }
    MMIO32(MBOX_WRITE) = msg;

    /* Wait for and drain OUR channel's reply. */
    for (;;) {
        while (MMIO32(MBOX_STATUS) & MBOX_STATUS_EMPTY) {
            /* spin */
        }
        got = MMIO32(MBOX_READ);
        if ((got & 0xFu) == (MBOX_CHANNEL_PROP & 0xFu)) {
            break;
        }
    }

    mbox_buf_clean_invalidate();
    return g_mbox[1] == MBOX_CODE_RESP_SUCCESS;
}

/*
 * The set-config tags (physical + virtual W/H, depth, pixel order), laid
 * out from word 2. The physical-W/H VALUE words are the first tag's, at a
 * fixed offset (word 5 and 6, because a request always begins at word 2 and
 * this tag is always first): the firmware overwrites them with the GRANTED
 * size, which am_fb_rpi4_init reads back. Returns the next free index.
 */
#define MBOX_PHYS_W_IDX 5u
#define MBOX_PHYS_H_IDX 6u
static uint32_t put_config_tags(uint32_t i)
{
    g_mbox[i++] = TAG_SET_PHYS_WH;
    g_mbox[i++] = 8u;
    g_mbox[i++] = 0u;
    g_mbox[i++] = AM_FB_RPI4_REQ_WIDTH;    /* word MBOX_PHYS_W_IDX */
    g_mbox[i++] = AM_FB_RPI4_REQ_HEIGHT;   /* word MBOX_PHYS_H_IDX */

    g_mbox[i++] = TAG_SET_VIRT_WH;
    g_mbox[i++] = 8u;
    g_mbox[i++] = 0u;
    g_mbox[i++] = AM_FB_RPI4_REQ_WIDTH;
    g_mbox[i++] = AM_FB_RPI4_REQ_HEIGHT;

    g_mbox[i++] = TAG_SET_DEPTH;
    g_mbox[i++] = 4u;
    g_mbox[i++] = 0u;
    g_mbox[i++] = AM_FB_RPI4_REQ_DEPTH;

    g_mbox[i++] = TAG_SET_PIXORDER;
    g_mbox[i++] = 4u;
    g_mbox[i++] = 0u;
    g_mbox[i++] = PIXORDER_RGB;
    return i;
}

/*
 * The allocate + get-pitch tags. Reports the indices of the base and pitch
 * output words (the firmware overwrites them). Returns the next free index.
 */
static uint32_t put_alloc_tags(uint32_t i, uint32_t *base_idx, uint32_t *pitch_idx)
{
    g_mbox[i++] = TAG_ALLOCATE_FB;
    g_mbox[i++] = 8u;
    g_mbox[i++] = 0u;
    *base_idx = i;
    g_mbox[i++] = 16u;                      /* alignment in; base out here */
    g_mbox[i++] = 0u;                       /* size out here               */

    g_mbox[i++] = TAG_GET_PITCH;
    g_mbox[i++] = 4u;
    g_mbox[i++] = 0u;
    *pitch_idx = i;
    g_mbox[i++] = 0u;                       /* pitch out here */
    return i;
}

/* Open a fresh property request in g_mbox (header words 0/1). */
static uint32_t mbox_begin(void)
{
    g_mbox[1] = MBOX_CODE_REQUEST;
    return 2u;
}

/* Close a request (end tag + total-size header) and post it. */
static int mbox_post(uint32_t i)
{
    g_mbox[i++] = MBOX_TAG_END;
    g_mbox[0] = i * (uint32_t)sizeof(uint32_t);
    return mbox_call();
}

/* A raw output word holds a usable framebuffer base once its low-1GB bits
 * are non-zero (the alias bits alone are not an address). */
static int base_usable(uint32_t raw_base, uint32_t raw_pitch)
{
    return (raw_base & 0x3FFFFFFFu) != 0u && raw_pitch != 0u;
}

/*
 * R0440 (ADR-0048 D2): ask the firmware which DMA channels are ours.
 *
 * THE ORDERING IS LOAD-BEARING (§16.3, stated so it is not discovered):
 * g_mbox is ONE static message buffer, and am_fb_rpi4_init reads the
 * granted geometry, base and pitch OUT of it after the allocate. This
 * second message overwrites those words, so it runs only after they have
 * been latched into am_fb_rpi4_t - never between the allocate and its
 * readback. That is why the call site is at the very END of
 * am_fb_rpi4_init. Returns 1 and the mask on success, 0 on a mailbox
 * failure (the sink then falls back to the direct draw).
 */
static int query_dma_mask(uint32_t *out_mask)
{
    uint32_t i;
    uint32_t mask_idx;

    g_mbox[1] = MBOX_CODE_REQUEST;
    i = 2u;
    g_mbox[i++] = TAG_GET_DMA_CHANNELS;
    g_mbox[i++] = 4u;   /* value buffer: one u32 (request length 0)  */
    g_mbox[i++] = 0u;   /* request/response indicator                */
    mask_idx = i;
    g_mbox[i++] = 0u;   /* the mask, written back here               */
    g_mbox[i++] = MBOX_TAG_END;
    g_mbox[0] = i * (uint32_t)sizeof(uint32_t);

    if (!mbox_call()) {
        return 0;
    }
    if (out_mask != NULL) {
        *out_mask = g_mbox[mask_idx];
    }
    return 1;
}

/*
 * The union of two address ranges, ORDER-INDEPENDENT. It is its own
 * function because that property - that it does not care which range comes
 * first - is exactly what has to be tested, and it can be tested with plain
 * values instead of with whatever addresses a particular linker chose (on
 * the host the two objects below land in declaration order, so asserting on
 * their addresses alone would not catch an implementation that assumed it).
 */
static void range_union(uintptr_t a_first, uintptr_t a_last,
                        uintptr_t b_first, uintptr_t b_last,
                        uintptr_t *first, uintptr_t *last)
{
    *first = (a_first < b_first) ? a_first : b_first;
    *last = (a_last > b_last) ? a_last : b_last;
}

/*
 * R0440 (ADR-0048 D2): the extent of everything in .bss that the ENGINE
 * reads - the two control blocks and the two staging buffers - as one
 * range, for the below-1 GB check (F-DM15).
 *
 * THE LINK ORDER IS NOT ASSUMED, because it is not the source order: in the
 * R0440 image the linker placed g_cb at 0x0010_0040 and g_stage at
 * 0x0010_7040, seven pages apart and in the OPPOSITE order to their
 * declaration here. A range built as "g_stage[0] .. end of g_cb[1]" - the
 * first draft of this code, caught by reading the linked image - was
 * therefore inverted and would have checked nothing. The union is a
 * conservative superset: it may span unrelated .bss objects, which is
 * harmless for a bound whose whole content is "everything the engine
 * touches lies below 0x4000_0000".
 */
static void staging_block_extent(uintptr_t *first, uintptr_t *last)
{
    range_union((uintptr_t)&g_cb[0],
                (uintptr_t)&g_cb[1] + sizeof g_cb[1] - 1u,
                (uintptr_t)&g_stage[0][0],
                (uintptr_t)&g_stage[1][0] + sizeof g_stage[1] - 1u,
                first, last);
}

/*
 * R0440 (ADR-0048 D1): the two control blocks' CONSTANT words. Only
 * dest_ad and txfr_len change per line. Re-run on every am_fb_rpi4_init
 * (the shipped image inits twice) - idempotent by construction.
 */
static void dma_prefill_cbs(void)
{
    unsigned i;

    for (i = 0u; i < 2u; i++) {
        g_cb[i].ti = AM_DMA_RPI4_TI_SRC_INC | AM_DMA_RPI4_TI_SRC_WIDTH
                     | AM_DMA_RPI4_TI_DEST_INC | AM_DMA_RPI4_TI_DEST_WIDTH;
        g_cb[i].source_ad = AM_DMA_RPI4_BUS(&g_stage[i][0]);
        g_cb[i].dest_ad = 0u;     /* per line */
        g_cb[i].txfr_len = 0u;    /* per line */
        g_cb[i].stride = 0u;      /* linear mode: no stride */
        g_cb[i].nextconbk = 0u;   /* no chain: ACTIVE clears at the end     */
        g_cb[i].reserved0 = 0u;   /* Table 34: "Reserved - set to zero."    */
        g_cb[i].reserved1 = 0u;
    }
    g_next = 0u;
}

/*
 * R0440 (ADR-0048 D3): once the channel owns the copy, the ARM must hold no
 * dirty line of the framebuffer - one could otherwise be evicted later over
 * a pixel the engine had already written. `dc civac` cleans AND invalidates
 * one line by virtual address; the same idiom, and the same 64-byte
 * Cortex-A72 stride, mbox_buf_clean_invalidate and am_fb_rpi4_flush already
 * use. Run once per init, over the whole granted buffer, and never again:
 * on the DMA path the ARM does not write these bytes at all.
 */
static void fb_clean_invalidate(const am_fb_rpi4_t *fb)
{
    uintptr_t p = (uintptr_t)fb->base;
    uintptr_t end = p + (uintptr_t)fb->height * (uintptr_t)fb->pitch;

    __asm__ volatile("dsb sy" ::: "memory");
    for (; p < end; p += 64u) {
        __asm__ volatile("dc civac, %0" :: "r"(p) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

int am_fb_rpi4_init(am_fb_rpi4_t *fb)
{
    uint32_t i;
    uint32_t base_idx = 0u;
    uint32_t pitch_idx = 0u;
    uint32_t granted_w = 0u;
    uint32_t granted_h = 0u;

    if (fb == NULL) {
        return 1;
    }
    fb->base = NULL;
    fb->pitch = 0u;
    fb->width = 0u;
    fb->height = 0u;
    fb->depth = 0u;
    fb->ready = 0;
    fb->resp_combined = 0u;
    fb->base_combined = 0u;
    fb->pitch_combined = 0u;
    fb->resp_cfg = 0u;
    fb->resp_alloc = 0u;
    fb->base_split = 0u;
    fb->pitch_split = 0u;
    fb->attempt = 0;

    /*
     * ATTEMPT 1 - set the mode and allocate in ONE property message, the
     * shape most bare-metal Pi 4 code uses.
     */
    i = mbox_begin();
    i = put_config_tags(i);
    i = put_alloc_tags(i, &base_idx, &pitch_idx);
    (void)mbox_post(i);
    fb->resp_combined = g_mbox[1];
    fb->base_combined = g_mbox[base_idx];
    fb->pitch_combined = g_mbox[pitch_idx];
    if (g_mbox[1] == MBOX_CODE_RESP_SUCCESS
        && base_usable(g_mbox[base_idx], g_mbox[pitch_idx])) {
        fb->attempt = 1;
        granted_w = g_mbox[MBOX_PHYS_W_IDX];
        granted_h = g_mbox[MBOX_PHYS_H_IDX];
    } else {
        /*
         * ATTEMPT 2 - set the mode in one message, then allocate + get
         * pitch in a SECOND message. Some firmware refuses to allocate in
         * the same message that sets the mode; this is the D4 VERIFY of
         * which shape this board's firmware wants.
         */
        i = mbox_begin();
        i = put_config_tags(i);
        (void)mbox_post(i);
        fb->resp_cfg = g_mbox[1];
        granted_w = g_mbox[MBOX_PHYS_W_IDX];
        granted_h = g_mbox[MBOX_PHYS_H_IDX];

        i = mbox_begin();
        i = put_alloc_tags(i, &base_idx, &pitch_idx);
        (void)mbox_post(i);
        fb->resp_alloc = g_mbox[1];
        fb->base_split = g_mbox[base_idx];
        fb->pitch_split = g_mbox[pitch_idx];
        if (g_mbox[1] == MBOX_CODE_RESP_SUCCESS
            && base_usable(g_mbox[base_idx], g_mbox[pitch_idx])) {
            fb->attempt = 2;
        }
    }

    if (fb->attempt == 0) {
        /*
         * Both shapes failed. The firmware's own response codes and raw
         * output words are in fb->resp_*, fb->base_*, fb->pitch_* for
         * main.c to print - the D4 capture, not a bare "failed".
         */
        return 2;
    }

    /*
     * The allocate tag returns the framebuffer's VideoCore BUS address;
     * convert to an ARM-visible address by clearing the alias bits
     * (datasheet §1.2.4). WHICH alias and whether the ARM must map it
     * uncached to draw coherently remains a VERIFY item (D4).
     */
    {
        uint32_t fb_bus = g_mbox[base_idx];
        uintptr_t fb_arm = (uintptr_t)(fb_bus & 0x3FFFFFFFu);
        fb->base = (volatile uint32_t *)fb_arm;
    }
    fb->pitch = g_mbox[pitch_idx];
    /* The GRANTED geometry, read back from the firmware, not the request;
     * fall back to the requested values only if the firmware left them 0. */
    fb->width = (granted_w != 0u) ? granted_w : AM_FB_RPI4_REQ_WIDTH;
    fb->height = (granted_h != 0u) ? granted_h : AM_FB_RPI4_REQ_HEIGHT;
    fb->depth = AM_FB_RPI4_REQ_DEPTH;

    if (fb->base == NULL || fb->pitch == 0u) {
        return 3;   /* implausible response - do not draw into it */
    }
    fb->ready = 1;

    /*
     * R0440 (ADR-0048 D1/D2/D3) - THE DMA LINE COPY, set up last.
     *
     * Last for the g_mbox reason above: every word this function reads out
     * of the message buffer has been latched into `fb` by now, so the mask
     * query may safely overwrite it. On any failure - the mailbox refusing
     * the query, no usable FULL channel, or either range outside the 30-bit
     * engines' 1 GB window - dma_path stays 0 and on_line is R0436's direct
     * draw, unchanged; main.c prints which path is live, so no capture can
     * misattribute a measurement.
     *
     * Idempotent by construction: main.c calls am_fb_rpi4_init twice (the
     * bands stage and the R-PO stage), so the query, the ENABLE
     * read-modify-write, CS.RESET, the DEBUG clear and this prefill all
     * repeat harmlessly - and the second CS.RESET aborts any transfer still
     * in flight from the previous stage, which is intended.
     */
    /*
     * If a PREVIOUS init left the channel live, stop it before anything
     * else. The init below resets the channel again on the path where it
     * succeeds (D2's intended abort), but not on the paths where it does
     * not - and a second init that failed after a first that succeeded
     * would otherwise leave the engine running while the fallback started
     * drawing, which is exactly the one thing ADR-0048 D3 forbids. Costs
     * one CS write on the second init and nothing on the first (`channel`
     * is -1 there, and the call returns immediately).
     */
    if (fb->dma_path) {
        am_dma_rpi4_stop(&fb->dma);
    }
    fb->dma_path = 0;
    fb->lines_dma = 0u;
    {
        uint32_t mask = 0u;
        uintptr_t stage_first = 0u;
        uintptr_t stage_last = 0u;
        uintptr_t fb_first = (uintptr_t)fb->base;
        uintptr_t fb_last = fb_first
                            + (uintptr_t)fb->height * (uintptr_t)fb->pitch - 1u;

        /* The staging block checked as ONE range: everything in .bss the
         * ENGINE reads. The link map puts .bss at the low load address (well
         * below 1 GB on this board), but that is checked, not assumed - and
         * the addresses are printed either way. */
        staging_block_extent(&stage_first, &stage_last);

        /* A failed query is a mask of 0 - no usable channel - so that
         * am_dma_rpi4_init runs either way and the struct is never left at
         * its .bss zeros, where `channel` 0 would read as a VALID channel.
         * main.c's line says what a zero mask means. */
        if (!query_dma_mask(&mask)) {
            mask = 0u;
        }
        if (am_dma_rpi4_init(&fb->dma, mask, stage_first, stage_last,
                             fb_first, fb_last) == 0) {
            fb->dma_path = 1;
        }
        if (fb->dma_path) {
            fb_clean_invalidate(fb);
            dma_prefill_cbs();
        }
    }
    return 0;
}

/*
 * The 12-bit-RGB (4:4:4) -> 32-bit XRGB8888 expansion, ADR-0044 D5,
 * stated so it is not magic: each 4-bit component is replicated to 8 bits
 * as (c | c << 4), so 0x0 -> 0x00 and 0xF -> 0xFF, an even spread. The
 * Amiga colour word is 0x0RGB: R in bits 11..8, G in 7..4, B in 3..0.
 */
static uint32_t expand_12_to_xrgb8888(uint16_t c)
{
    uint32_t r4 = (uint32_t)((c >> 8) & 0xFu);
    uint32_t g4 = (uint32_t)((c >> 4) & 0xFu);
    uint32_t b4 = (uint32_t)(c & 0xFu);
    uint32_t r8 = r4 | (r4 << 4);
    uint32_t g8 = g4 | (g4 << 4);
    uint32_t b8 = b4 | (b4 << 4);
    /*
     * Byte order in the granted framebuffer, VERIFIED on the board (D4):
     * despite requesting pixel order RGB (tag 0x48006 = 1), the firmware
     * lays a 32-bpp pixel out as [R, G, B, X] with R in the LOW byte. The
     * first bring-up wrote R into the HIGH colour byte ((r8<<16)|...), so
     * every colour came out with red and blue swapped (a red band showed
     * blue, yellow showed cyan). Little-endian: to put R in byte 0, R must
     * be the low bits of the word. Confirmed by the eight-band capture.
     */
    return r8 | (g8 << 8) | (b8 << 16);
}

/*
 * on_line: place one completed Display-Representation line into the
 * framebuffer. Single-buffered, tearing on scan-out by design (ADR-0044
 * D3). Geometry maps units -> columns and the line's own vpos -> row (D5),
 * clamped to the granted framebuffer so a longer line or a taller field
 * never writes out of bounds. Progressive for now - interlace field
 * alternation reaches rows at the pacing release (D5).
 *
 * R0440 (ADR-0048 D1) amends HOW it gets there, and nothing else: the line
 * is converted into the free one of two cache-resident staging buffers,
 * that buffer is cleaned to the Point of Coherency, and a DMA channel is
 * armed to copy it into the row - so Core 0 pays 912 cache-resident stores,
 * a 57-line clean and three peripheral accesses instead of 3,648 bytes of
 * DRAM traffic. The framebuffer therefore LAGS the model by up to one line
 * (the transfer armed for line N-1 is only guaranteed complete at line N's
 * arm) and the field's last line is armed but not awaited - immaterial
 * under D3's ratified tear-on-scan-out policy, and stated rather than
 * discovered.
 */
static void fb_on_line(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    volatile uint8_t *row;
    uint32_t x;
    uint32_t n;
    unsigned i;
    uintptr_t p;
    uintptr_t end;

    if (fb == NULL || !fb->ready || line == NULL) {
        return;
    }
    if (line->vpos >= fb->height) {
        return;   /* off the bottom of the granted buffer */
    }

    if (!fb->dma_path) {
        /*
         * THE FALLBACK - R0436's draw, verbatim: no usable full channel, a
         * buffer outside the engines' 1 GB window, or a bounded wait that
         * expired mid-run (the channel was reset first, so the ARM is the
         * only master here - ADR-0048 D3).
         */
        n = line->units;
        if (n > fb->width) {
            n = fb->width;
        }
        row = (volatile uint8_t *)fb->base + (uintptr_t)line->vpos * fb->pitch;
        for (x = 0u; x < n; x++) {
            volatile uint32_t *px =
                (volatile uint32_t *)(row + (uintptr_t)x * 4u);
            *px = expand_12_to_xrgb8888(line->colour[x]);
        }
        return;
    }

    /* Clamped to the granted width AND to the staging buffers' own size:
     * the sink boundary promises no bound on `units`, and a wider granted
     * mode must not overrun .bss (ADR-0048 D1, condition C-8). */
    n = line->units;
    if (n > fb->width) {
        n = fb->width;
    }
    if (n > AM_FB_RPI4_REQ_WIDTH) {
        n = AM_FB_RPI4_REQ_WIDTH;
    }
    if (n == 0u) {
        return;   /* the bus never delivers an empty line (am_bus.c guards
                   * units > 0) and the full-channel table is silent on a
                   * zero length: guarded, not guessed (F-DM7) */
    }

    i = g_next;
    g_next ^= 1u;   /* the buffer the PREVIOUS line did not use */

    /* Plain stores into a 3.6 KB buffer expected - an engineering
     * expectation, not a sourced fact (ADR-0048's Context) - to stay
     * cache-resident. This conversion OVERLAPS the previous line's copy. */
    for (x = 0u; x < n; x++) {
        g_stage[i][x] = expand_12_to_xrgb8888(line->colour[x]);
    }

    /* Clean exactly the converted bytes to the Point of Coherency: the
     * engine reads them from RAM (64-byte Cortex-A72 line; the buffer is
     * 64-byte aligned, so this covers [0, n*4) and nothing else). */
    p = (uintptr_t)&g_stage[i][0];
    end = p + (uintptr_t)n * 4u;
    for (; p < end; p += 64u) {
        __asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");

    /* The two per-line words. The ARM cleans the control block inside the
     * arm, not here (one clean, not two). */
    g_cb[i].dest_ad = AM_DMA_RPI4_BUS((volatile uint8_t *)fb->base
                                      + (uintptr_t)line->vpos * fb->pitch);
    g_cb[i].txfr_len = n * 4u;

    /*
     * THE ARM'S INVARIANT (ADR-0048 D1 step 3): the channel idle before
     * every CONBLK_AD write. CS.ACTIVE is the CHANNEL's, so this waits for
     * the PREVIOUS line's transfer - which has had the model's whole line
     * time plus this line's conversion to complete. On expiry the channel is
     * RESET FIRST (never two masters on the framebuffer, D3), this line is
     * dropped, and the rest of the run is the direct draw; the `timeouts`
     * counter is what the capture reports, so the path cannot be
     * misattributed.
     */
    if (am_dma_rpi4_wait_idle(&fb->dma) != 0) {
        am_dma_rpi4_stop(&fb->dma);
        fb->dma_path = 0;
        return;
    }

    /*
     * The DEBUG/CS readback ADR-0048 D4 item 2 asks for, taken ONCE - after
     * the first transfer has been waited to completion, which is here, on
     * the second line. It is the only line of the run that costs a fourth
     * peripheral access; every other line costs exactly three (the poll's CS
     * read, the CONBLK_AD write, the CS write).
     */
    if (fb->lines_dma == 1u) {
        am_dma_rpi4_sample_debug(&fb->dma);
    }

    am_dma_rpi4_arm(&fb->dma, &g_cb[i]);
    fb->lines_dma++;
}

/*
 * on_frame: single-buffered, so the buffer boundary is a no-op this
 * release (ADR-0044 D3). Present is continuous scan-out; the field wrap
 * carries no swap. Double-buffering and its swap policy are the pacing
 * release's, decided by its measurement.
 */
static void fb_on_frame(void *ctx)
{
    (void)ctx;
}

am_display_sink_t am_fb_rpi4_sink(am_fb_rpi4_t *fb)
{
    am_display_sink_t s;
    s.on_line = fb_on_line;
    s.on_frame = fb_on_frame;
    s.ctx = fb;
    return s;
}

/*
 * Flush the framebuffer to the RAM the GPU scans out. VERIFIED on the
 * board (D4): main.c draws through the MMU's cached mapping, so pixels sit
 * in the ARM D-cache and only some lines are naturally evicted before
 * scan-out - the first bring-up showed clean bands where eviction had
 * happened and torn/stale streaks where it had not. `dc cvac` cleans (but
 * does not invalidate) each cache line by virtual address, pushing every
 * written pixel to RAM; a 64-byte line stride covers the Cortex-A72.
 * Continuous-display coherency (this per-frame clean vs. mapping the
 * framebuffer non-cacheable / write-combining) is the pacing release's
 * decision; for the single one-shot draw this explicit flush is enough.
 *
 * R0440 (ADR-0048 D3/D6): A NO-OP ON THE DMA PATH. The ARM writes no
 * framebuffer pixel there and holds no dirty line of it (am_fb_rpi4_init
 * cleaned-and-invalidated the whole range once); the engine writes RAM
 * through the window the VideoCore scans out. Cleaning here would be work
 * with nothing to clean - and the contract change is stated in the header
 * rather than left for a caller to discover. On the FALLBACK it keeps its
 * R0436 meaning exactly, which is why main.c still calls it.
 */
void am_fb_rpi4_flush(const am_fb_rpi4_t *fb)
{
    uintptr_t p;
    uintptr_t end;

    if (fb == NULL || !fb->ready || fb->base == NULL) {
        return;
    }
    if (fb->dma_path) {
        return;
    }
    p = (uintptr_t)fb->base;
    end = p + (uintptr_t)fb->height * (uintptr_t)fb->pitch;
    __asm__ volatile("dsb sy" ::: "memory");
    for (; p < end; p += 64u) {
        __asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}


/*
 * R-PO (Research): ask the SoC its own core temperature (mC) and throttle
 * flags, via the VideoCore mailbox (tags 0x00030006 GET_TEMPERATURE and
 * 0x00030046 GET_THROTTLED). This is the primary-source answer to
 * "thermal or not": get-throttled bit 2 = currently throttled, bit 1 = ARM
 * frequency capped, bit 3 = soft temperature limit active; bits 18/17/19 =
 * the same having-occurred since boot. Returns 1 on success. Reuses the
 * framebuffer mailbox machinery above (No Magic: tags per the firmware
 * property-interface doc).
 */
int am_fb_rpi4_query_health(uint32_t *out_temp_mC, uint32_t *out_throttled)
{
    uint32_t i = 0u;
    uint32_t temp_idx;
    uint32_t thr_idx;

    g_mbox[1] = MBOX_CODE_REQUEST;
    i = 2u;
    g_mbox[i++] = 0x00030006u;   /* GET_TEMPERATURE */
    g_mbox[i++] = 8u;
    g_mbox[i++] = 0u;
    g_mbox[i++] = 0u;            /* temp id */
    temp_idx = i;
    g_mbox[i++] = 0u;            /* temperature out (mC) */
    g_mbox[i++] = 0x00030046u;   /* GET_THROTTLED */
    g_mbox[i++] = 4u;
    g_mbox[i++] = 0u;
    thr_idx = i;
    g_mbox[i++] = 0u;            /* throttled bits out */
    g_mbox[i++] = MBOX_TAG_END;
    g_mbox[0] = i * (uint32_t)sizeof(uint32_t);

    if (!mbox_call()) {
        return 0;
    }
    if (out_temp_mC != NULL) {
        *out_temp_mC = g_mbox[temp_idx];
    }
    if (out_throttled != NULL) {
        *out_throttled = g_mbox[thr_idx];
    }
    return 1;
}
