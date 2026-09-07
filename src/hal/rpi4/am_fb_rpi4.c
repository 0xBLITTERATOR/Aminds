/*
 * am_fb_rpi4.c - R0436 (ADR-0044 D3/D5): the BCM2711 VideoCore mailbox
 * framebuffer and its Display-Representation draw.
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

#define PIXORDER_RGB 1u

/*
 * ARM physical -> VideoCore bus address (datasheet §1.2.4). The GPU sees
 * ARM RAM through its own bus aliases; 0xC0000000 selects the L2-cache
 * -bypassing ("uncached") alias, the standard choice for a message
 * buffer the ARM and GPU must both see coherently. The low-1GB mask is
 * safe because the mailbox message buffer is a small .bss object in low
 * RAM. WHICH alias the firmware in this configuration wants is a VERIFY
 * item (D4).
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
/*
 * R0441 (ADR-0049 C-2/D2): the SET-DEPTH and SET-PIXORDER value words the
 * firmware overwrites with the GRANTED depth and order ("the response may
 * not be the same as the request so it must be checked" - the stored
 * mailbox source, tags 0x48005/0x48006). Fixed offsets: a request always
 * begins at word 2 (mbox_begin), and put_config_tags lays its four tags
 * first and in a fixed order - phys W/H (words 2-6), virt W/H (7-11),
 * depth (tag 12, len 13, req 14, VALUE 15), pixorder (tag 16, len 17,
 * req 18, VALUE 19). Both the combined (attempt 1) and the config-only
 * (attempt 2) messages start with these tags, so both indices hold. */
#define MBOX_DEPTH_IDX  15u
#define MBOX_ORDER_IDX  19u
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

int am_fb_rpi4_init(am_fb_rpi4_t *fb)
{
    uint32_t i;
    uint32_t base_idx = 0u;
    uint32_t pitch_idx = 0u;
    uint32_t granted_w = 0u;
    uint32_t granted_h = 0u;
    uint32_t granted_depth = 0u;
    uint32_t granted_order = 0u;

    if (fb == NULL) {
        return 1;
    }
    fb->base = NULL;
    fb->pitch = 0u;
    fb->width = 0u;
    fb->height = 0u;
    fb->depth = 0u;
    fb->order = 0u;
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
        granted_depth = g_mbox[MBOX_DEPTH_IDX];
        granted_order = g_mbox[MBOX_ORDER_IDX];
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
        granted_depth = g_mbox[MBOX_DEPTH_IDX];
        granted_order = g_mbox[MBOX_ORDER_IDX];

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
    /*
     * R0441 (ADR-0049 C-2/D2): the GRANTED depth and pixel order, read
     * back from the firmware's own response words - not the request
     * constant. Set-depth "may be the previous depth or 0 for
     * unsupported" (the stored mailbox source), so 16 is not assured; the
     * draw path branches on THIS value. If the firmware granted neither
     * 16 (RGB565) nor 32 (the XRGB8888 fallback, C-1) the response is
     * unusable and we refuse rather than draw a format we cannot emit.
     */
    fb->depth = granted_depth;
    fb->order = granted_order;

    if (fb->base == NULL || fb->pitch == 0u
        || (fb->depth != 16u && fb->depth != 32u)) {
        return 3;   /* implausible response - do not draw into it */
    }
    fb->ready = 1;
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
 * R0441 (ADR-0049 D1): the 12-bit OCS 4:4:4 -> RGB565 expansion, by bit
 * replication - the 4->8 (c | c<<4) idiom of expand_12_to_xrgb8888
 * generalised to 5 and 6 bits (the high bits replicated into the vacated
 * low bits), stated so it is not magic (§7.2):
 *   r5 = (r4<<1)|(r4>>3);  g6 = (g4<<2)|(g4>>2);  b5 = (b4<<1)|(b4>>3);
 * 0x0 -> 0 and 0xF -> the per-channel max in every channel. Each channel
 * expansion is injective and the fields are disjoint (R 15:11, G 10:5,
 * B 4:0), so the 4096 OCS colours map to 4096 distinct RGB565 words - no
 * colour is lost or merged (F-16-2, asserted host-side in test_rgb565.c).
 *
 * The in-memory byte/bit order the firmware grants is a bring-up VERIFY
 * (D2 item 3): the DEFAULT ships the RGB565 packing (R in 15:11);
 * AM_FB_RPI4_RGB565_SWAP selects BGR565 if the eight-band capture shows
 * a red band as blue, exactly as R0436's 32-bpp R-in-low-byte was a
 * one-line fact.
 */
static uint16_t expand_12_to_rgb565(uint16_t c)
{
    uint32_t r4 = (uint32_t)((c >> 8) & 0xFu);
    uint32_t g4 = (uint32_t)((c >> 4) & 0xFu);
    uint32_t b4 = (uint32_t)(c & 0xFu);
    uint32_t r5 = (r4 << 1) | (r4 >> 3);
    uint32_t g6 = (g4 << 2) | (g4 >> 2);
    uint32_t b5 = (b4 << 1) | (b4 >> 3);
#ifndef AM_FB_RPI4_RGB565_SWAP
    return (uint16_t)((r5 << 11) | (g6 << 5) | b5);   /* RGB565 */
#else
    return (uint16_t)((b5 << 11) | (g6 << 5) | r5);   /* BGR565 */
#endif
}

/*
 * on_line: draw one completed Display-Representation line. Single-
 * buffered, straight into the one framebuffer as it arrives (ADR-0044
 * D3), tearing on scan-out by design. Geometry maps units -> columns and
 * the line's own vpos -> row (D5), clamped to the granted framebuffer so
 * a longer line or a taller field never writes out of bounds. Progressive
 * for now - interlace field alternation reaches rows at the pacing
 * release (D5).
 */
static void fb_on_line(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    volatile uint8_t *row;
    uint32_t x;
    uint32_t n;

    if (fb == NULL || !fb->ready || line == NULL) {
        return;
    }
    if (line->vpos >= fb->height) {
        return;   /* off the bottom of the granted buffer */
    }
    n = line->units;
    if (n > fb->width) {
        n = fb->width;
    }
    row = (volatile uint8_t *)fb->base + (uintptr_t)line->vpos * fb->pitch;
    /*
     * R0441 (ADR-0049 D1/C-1): select the expansion AND the store width on
     * the GRANTED depth - 16 -> RGB565, a 2-byte store at stride x*2;
     * otherwise the kept XRGB8888 expansion, a 4-byte store at x*4 (the
     * fallback, reached when the firmware refused 16). fb->depth is
     * read back in am_fb_rpi4_init and is guaranteed 16 or 32 there.
     * `row` is base + vpos*pitch using the GRANTED pitch, so the byte
     * stride is correct at either depth.
     */
    if (fb->depth == 16u) {
        for (x = 0u; x < n; x++) {
            volatile uint16_t *px = (volatile uint16_t *)(row + (uintptr_t)x * 2u);
            *px = expand_12_to_rgb565(line->colour[x]);
        }
    } else {
        for (x = 0u; x < n; x++) {
            volatile uint32_t *px = (volatile uint32_t *)(row + (uintptr_t)x * 4u);
            *px = expand_12_to_xrgb8888(line->colour[x]);
        }
    }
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
 */
void am_fb_rpi4_flush(const am_fb_rpi4_t *fb)
{
    uintptr_t p;
    uintptr_t end;

    if (fb == NULL || !fb->ready || fb->base == NULL) {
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
