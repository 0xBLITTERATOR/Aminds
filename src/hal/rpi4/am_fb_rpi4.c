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
#ifdef AMINDS_KICKSTART
#include "am_stop_screen.h"   /* R0592: the stop screen's pure drawing (Kickstart images only: every other image keeps its objects) */
#endif
#ifdef AM_CORES_C0P
#include "core0_probe.h"   /* R0562 (his Q2 a): the core-0 probe, AMINDS_CORE0_PROBE only */
#endif
#include "aminds/am_timing.h"   /* R0550 (ADR-0058 A3.D3): AM_TIMING_LINE_CCK_SHORT - the machine data ends at period 4 x 227 - 1 (the boot line) */
#ifdef AM_CORES_FRAME_HASH
#include "board_hash.h"   /* R0542 (ADR-0081 D8.4): bh_frame_row, bh_frame_end - the hash-cores images H and W only */
#endif
#include <stddef.h>
#ifdef AMINDS_DISK_MENU
#include "am_menu_font.h"  /* R0564 (ADR-0086 D5): the menu's glyphs, generated from am_menu_font.txt */
#endif
#ifdef AM_CORES_FLIP
#include "uart0.h"        /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.3: the one WARNING flip-mbox line of the transport's guard */
#endif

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
 * R0444 (ADR-0052 D2): "set virtual offset" - move the scan-out origin
 * within the (2x-height) virtual framebuffer. Value words are (x, y); the
 * firmware writes back the granted offset (firmware property-interface doc,
 * "Set virtual offset": the response must be checked). This is the page
 * flip: the GPU's scan-out base moves, the ARM copies nothing.
 */
#define TAG_SET_VIRT_OFFSET 0x00048009u
/*
 * R0510-B (Gate 0 probe, 2026-10-02): the firmware's "set vsync" tag. NOT
 * in the firmware wiki's property-interface page (checked 2026-10-02: no
 * vsync tag documented there); named in the Raspberry Pi kernel tree as
 * RPI_FIRMWARE_FRAMEBUFFER_SET_VSYNC = 0x0004800e
 * (include/soc/bcm2835/raspberrypi-firmware.h, rpi-6.6.y) and used by
 * drivers/video/fbdev/bcm2708_fb.c for FBIO_WAITFORVSYNC with a u32
 * argument of 0 - a hypothesis-grade cross-check: what the firmware does
 * with it (block until the vertical blank? return at once? refuse?) is
 * what the probe below measures on the board. Nothing in the image acts on
 * it until that measurement is read.
 */
#define TAG_SET_VSYNC       0x0004800Eu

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
static void (*g_wait_hook)(void *);
static void *g_wait_hook_ctx;
#ifdef AM_CORES_FLIP
/* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.2, D3.3, D4.1; SPEC 3.4, 4.3): the handover's flag (am_fb_rpi4.h), the
 * guard's once-only print, and the virtual height the next configure requests (3,072 rows; 1,024 - today's - on the one re-request) */
volatile int g_fb_mbox_closed;
static int g_fb_mbox_warned;
static uint32_t g_fc_virt_req = AM_FB_RPI4_WIDE_ROWS;   /* R0550 (ADR-0058 A3.D5): the wide request first; set again at the top of every am_fb_rpi4_init */
#endif
/* R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; spec VA-5.1): the rung of the request about to be made.
 * 2 = the WIDE request (784), 1 = the MID one (672, A3's rectangle), 0 = the standard window's (640). A non-flip image requests the WIDE width once
 * and never changes it. Set to 2 at the top of every am_fb_rpi4_init (R0550's MA21 lesson). (R0550's g_req_wide, 1 = 672 / 0 = 640, is replaced.) */
static unsigned g_req_rung;   /* zero-initialised on purpose (.bss, no new .data): am_fb_rpi4_init sets it to 2 first, before any request is made */
/* R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; A6.D5; spec FH-5.2,
 * FH-10.1): rung 3 = the TALL request (784 x 572, 3,432 rows), the first rung of every init in a flip-core Kickstart image; a non-flip image requests the
 * WIDE rung (784 x 512) once, as A5 did, and so does the calibration image, which keeps 512 (FH-10.1: its step labels are in units of 512). */
#if defined(AM_CORES_FLIP) && !defined(AM_CORES_FLIP_CAL)
#define FB_FIRST_RUNG 3u
#else
#define FB_FIRST_RUNG 2u
#endif

void am_fb_rpi4_set_wait_hook(void (*hook)(void *), void *ctx)
{
    g_wait_hook = hook;
    g_wait_hook_ctx = ctx;
}

/*
 * R0456 (ADR-0052 Amendment A1.1/A1.2): the cache-clean line stride, in
 * bytes, used by the presenting/clearing clean below. R0436's flush used
 * a hardcoded 64 (the Cortex-A72's line size); this is DERIVED instead
 * (No Magic, §7.2) from CTR_EL0.DminLine - "the log2 of the number of
 * (4-byte) words in the smallest data cache line" (Arm Architecture
 * Reference Manual DDI 0487, Manifest §4.3.1, the same source mmu.c:5-8
 * already cites) - read once, in am_fb_rpi4_init. 64u is a safe default
 * before the first init ever runs.
 */
static uint32_t g_clean_stride = 64u;

/*
 * R0456 (ADR-0052 Amendment A1.1/A1.2): clean [addr, addr+len) out of the
 * ARM D-cache to RAM, one g_clean_stride-byte line at a time (`dc cvac`
 * cleans without invalidating - R0436's am_fb_rpi4_flush already
 * establishes this is the right op for a write-back mapping the GPU must
 * see). Bracketed by `dsb sy`. Calls the driver's wait hook every 1,024
 * lines (A1.1: "64 KiB, 18 calls per field" at the 64-byte stride - per
 * PRESENT; under LACE a present is once per field pair, R0488, ADR-0058
 * A2.D3 option (b)) so a
 * stage with audio already running (the hook set to the drain, R0447)
 * keeps its FIFO fed during the clean instead of starving across it.
 * Shared by am_fb_rpi4_init's whole-allocation clear and am_fb_rpi4_flip's
 * per-present clean - the two A1 call sites, not a general-purpose export.
 */
static void fb_clean_lines(uintptr_t addr, uintptr_t len)
{
    uintptr_t p = addr;
    uintptr_t end = addr + len;
    uint32_t since_wait = 0u;

    __asm__ volatile("dsb sy" ::: "memory");
    for (; p < end; p += g_clean_stride) {
        __asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
        since_wait++;
        if (since_wait >= 1024u) {
            since_wait = 0u;
            if (g_wait_hook != NULL) {
                g_wait_hook(g_wait_hook_ctx);
            }
        }
    }
    __asm__ volatile("dsb sy" ::: "memory");
}
/*
 * R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md CC-3.1): fb_clean_lines_nohook
 * (R0546 part C, B1-HANG: the publication's clean without the wait hook, under AM_CORES_FLIP_CUT) is REMOVED - its one caller, the publication, cleans
 * nothing now: the flip worker on core 2 cleans each publication (fw_clean, smp_flip_worker_main.c). An unused static function would fail
 * -Wunused-function -Werror; the declared function list (releases/R0582_Clean_Core2/tests/target/declared_functions_r0582.txt) names it.
 */

static int mbox_call(void)
{
#ifdef AM_CORES_FLIP
    /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.3: THE GUARD, first - after the handover core 2 owns the mailbox; a core-0
     * call touches nothing, says so once, and fails (no interleaving of two cores' transactions is possible) */
    if (g_fb_mbox_closed) {
        if (!g_fb_mbox_warned) {
            g_fb_mbox_warned = 1;
            uart0_puts("WARNING flip-mbox: core 0 call after the handover\n");
        }
        return 0;
    }
#endif
    uint32_t addr = ARM_TO_VC_BUS(g_mbox);
    uint32_t msg = (addr & ~0xFu) | (MBOX_CHANNEL_PROP & 0xFu);
    uint32_t got;

    mbox_buf_clean_invalidate();

    /* Wait for room, then post the message. */
    while (MMIO32(MBOX_STATUS) & MBOX_STATUS_FULL) {
        if (g_wait_hook != NULL) {
            g_wait_hook(g_wait_hook_ctx);   /* R0447 boot 10: feed the audio FIFO while spinning */
        }
    }
    MMIO32(MBOX_WRITE) = msg;

    /* Wait for and drain OUR channel's reply. */
    for (;;) {
        while (MMIO32(MBOX_STATUS) & MBOX_STATUS_EMPTY) {
            if (g_wait_hook != NULL) {
                g_wait_hook(g_wait_hook_ctx);
            }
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
 * R0444 (ADR-0052 D2/§1.1): the VIRTUAL W/H value words sit at fixed
 * offsets for the same reason the physical ones do - a request always
 * begins at word 2 and this tag is always second, so after the five words
 * of the physical tag (2..6) the virtual tag is TAG(7) size(8) code(9)
 * W(10) H(11). The firmware overwrites the virtual-H word with the GRANTED
 * virtual height, which am_fb_rpi4_init reads back to decide whether a real
 * 2x back buffer was allocated (double buffering) or the single-buffer
 * fallback applies.
 */
#define MBOX_VIRT_W_IDX 10u
#define MBOX_VIRT_H_IDX 11u
static uint32_t put_config_tags(uint32_t i)
{
    g_mbox[i++] = TAG_SET_PHYS_WH;
    g_mbox[i++] = 8u;
    g_mbox[i++] = 0u;
    g_mbox[i++] = am_fb_rpi4_req_width(g_req_rung);    /* word MBOX_PHYS_W_IDX - R0579 (ADR-0058 A5.D5): 784, then 672, then 640 down the ladder */
    g_mbox[i++] = am_fb_rpi4_req_height(g_req_rung);   /* word MBOX_PHYS_H_IDX - R0581 (ADR-0058 A6.D5): 572 at the tall rung, else 512 */

    g_mbox[i++] = TAG_SET_VIRT_WH;
    g_mbox[i++] = 8u;
    g_mbox[i++] = 0u;
    g_mbox[i++] = am_fb_rpi4_req_width(g_req_rung);         /* word MBOX_VIRT_W_IDX */
    /*
     * R0444 (ADR-0052 D2/§1.1): request TWICE the physical height as the
     * VIRTUAL height, so the allocation holds two stacked field buffers and
     * the flip pages between them. The physical (displayed) height is
     * unchanged above. If the firmware grants less than 2x, init falls back
     * to single buffer.
     */
#ifdef AM_CORES_FLIP
    g_mbox[i++] = g_fc_virt_req;                 /* word MBOX_VIRT_H_IDX - R0546 (ADR-0084 D4.1): 3,072 rows, or 1,024 on the re-request (D3.8); R0550 (A3.D5, D4 (a)): AM_FB_RPI4_WIDE_ROWS (3,072) for the wide request; R0579 (A5.D5): and for the MID one; R0581 (A6.D5): AM_FB_RPI4_TALL_ROWS (3,432) for the tall one */
#else
    g_mbox[i++] = 2u * AM_FB_RPI4_REQ_HEIGHT;   /* word MBOX_VIRT_H_IDX */
#endif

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
 * R0444 (ADR-0052 D2/§1.1), factored out at R0456 so am_fb_rpi4_init can
 * also use it (ADR-0052 Amendment A1.1): post the "set virtual offset"
 * mailbox request (tag 0x00048009) moving the GPU's scan-out base to
 * y = parity * height, read back the granted offset (the firmware doc
 * requires the response be checked), and record the parity presented.
 * Callable before fb->ready is set (am_fb_rpi4_init's own reset to y=0),
 * unlike the public am_fb_rpi4_flip - it does no NULL/ready/double-
 * buffered check of its own; both callers already know it is safe to call.
 */
static void fb_post_virt_offset(am_fb_rpi4_t *fb, unsigned parity)
{
    uint32_t i;
    uint32_t yoff_idx;

    i = mbox_begin();
    g_mbox[i++] = TAG_SET_VIRT_OFFSET;
    g_mbox[i++] = 8u;                       /* value buffer: two words (x, y) */
    g_mbox[i++] = 0u;                       /* request code                   */
    g_mbox[i++] = 0u;                       /* x offset = 0                   */
    yoff_idx = i;
    g_mbox[i++] = parity * fb->height;      /* y offset = parity * height     */
    (void)mbox_post(i);

    fb->flip_resp = g_mbox[1];
    fb->flip_yoff = g_mbox[yoff_idx];
    fb->last_flip_parity = parity & 1u;
}

/*
 * R0442 (ADR-0050 D1): precomputed 12-bit-OCS -> 32-bit XRGB8888 table.
 * 4096 entries (the whole 0x0RGB domain), 16 KB in BSS (no heap,
 * ADR-0016 C10), filled once in am_fb_rpi4_init from expand_12_to_xrgb8888
 * (the mapping arithmetic stays the single source of truth; the table is
 * derived at init, not a magic blob - No Magic, ADR-0044 D5 unchanged). The
 * per-pixel draw (fb_on_line) then does ONE L1-cached indexed load in place
 * of the ~10-op inline conversion; output is byte-identical (D2). The
 * generator is defined below, so it is forward-declared here.
 */
/* R0510-B probe: post TAG_SET_VSYNC once; returns the response code word
 * (bit 31 = request processed) and the value word the firmware returned. */
uint32_t am_fb_rpi4_set_vsync_once(uint32_t *value_out)
{
    uint32_t i = mbox_begin();
    uint32_t vidx;
    g_mbox[i++] = TAG_SET_VSYNC;
    g_mbox[i++] = 4u;
    g_mbox[i++] = 0u;
    vidx = i;
    g_mbox[i++] = 0u;
    (void)mbox_post(i);
    if (value_out) *value_out = g_mbox[vidx];
    return g_mbox[1];
}

static uint32_t g_xrgb_lut[4096];
static uint32_t expand_12_to_xrgb8888(uint16_t c);

/* R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"), A5.D5, spec VA-1.4, VA-5.1: the decision functions, pure (no
 * mailbox, no state), so the host tests call them. (R0550's two-rung versions are replaced.) */
unsigned am_fb_rpi4_margin_for_width(uint32_t granted_w)
{
    return (granted_w >= AM_FB_RPI4_PRES_PERIODS) ? AM_FB_RPI4_PRES_MARGIN_PERIODS
         : (granted_w >= AM_FB_RPI4_MID_PERIODS) ? AM_FB_RPI4_MID_MARGIN_PERIODS : 0u;
}

uint32_t am_fb_rpi4_req_width(unsigned rung)
{
    return (rung >= 2u) ? AM_FB_RPI4_REQ_WIDTH : (rung == 1u) ? AM_FB_RPI4_REQ_WIDTH_MID : AM_FB_RPI4_REQ_WIDTH_STD;
}

/* R0581 (ADR-0058 A6.D5; spec FH-1.3, FH-1.4): the vertical mode from the GRANTED height, and the height asked per rung. Pure. */
unsigned am_fb_rpi4_tall_for_height(uint32_t granted_h)
{
    return (granted_h >= AM_FB_RPI4_TALL_HEIGHT) ? 1u : 0u;
}

uint32_t am_fb_rpi4_req_height(unsigned rung)
{
    return (rung >= 3u) ? AM_FB_RPI4_TALL_HEIGHT : AM_FB_RPI4_REQ_HEIGHT;
}

#ifdef AM_CORES_FLIP
int am_fb_rpi4_request_next(unsigned rung, uint32_t virt_rows, int ev, unsigned *rung_out, uint32_t *rows_out)
{
    unsigned g = 0u;
    uint32_t r = 0u;

    if (ev != AM_FB_EV_REFUSED && ev != AM_FB_EV_UNDERGRANT && ev != AM_FB_EV_SHORTH) {
        return 0;
    }
    if (rung == 3u && virt_rows == AM_FB_RPI4_TALL_ROWS) {
        /* R0581 (ADR-0058 A6.D5, NEW; his 3 a "resta 256 righe"): the TALL request refused, granted below five buffers, or granted five with a height
         * below 572 - one rule for "the tall frame cannot be presented": today's frame, 784 x 512 with its 3,072 rows */
        g = 2u;
        r = AM_FB_RPI4_WIDE_ROWS;
    } else if (ev == AM_FB_EV_SHORTH) {
        return 0;   /* SHORTH is the tall rung's event only (FH-5.2) */
    } else if (rung == 2u && virt_rows == AM_FB_RPI4_WIDE_ROWS) {
        /* R0579 (A5.D5, NEW): the WIDE request refused, or granted below five buffers: today's rectangle (672) with its 3,072 rows */
        g = 1u;
        r = AM_FB_RPI4_WIDE_ROWS;
    } else if (rung == 1u && virt_rows == AM_FB_RPI4_WIDE_ROWS) {
        /* A3.D5's rows, one rung down: the standard window with 3,072 rows, before the 1,024-row re-request, so the flip core is kept */
        g = 0u;
        r = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT;
    } else if (rung == 0u && virt_rows == AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT && ev == AM_FB_EV_REFUSED) {
        /* ADR-0084 D3.8 row 1, unchanged: one re-request with today's 1,024-row geometry */
        g = 0u;
        r = 2u * AM_FB_RPI4_REQ_HEIGHT;
    } else {
        /* (0, NREQ * H) granted short: ADR-0084 D3.8 row 2, the flip core is not started; (0, 2 * H): exhausted; anything else unreachable */
        return 0;
    }
    if (rung_out != NULL) {
        *rung_out = g;
    }
    if (rows_out != NULL) {
        *rows_out = r;
    }
    return 1;
}
#endif

/* R0579 (ADR-0058 A5.D5; spec VA-6.1, VA-6.2): the boot line's pieces. The rectangle's numbers are printed from the constants that define it, so the
 * line cannot disagree with the code and no window number is spelled twice (ADR-0058 D6.8, A3.D10); the GRANT'S numbers are printed from the struct
 * fields init wrote, in every form (M3; MV35). (R0550's `[R0550]` pieces are replaced.)
 * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; A6.D5; spec FH-6.1,
 * FH-6.2): the prefix `[R0581]`; the frame's height and lines in the rectangle (572 and lines 29..312 on the tall frame); the grant's HEIGHT beside its
 * width and pitch in every form; the tall request's cause in front of the fell-back forms, with that grant's own digits. */
static void gp_range(void (*puts)(const char *), void (*putu)(uint32_t), uint32_t a, uint32_t b)
{
    putu(a);
    puts("..");
    putu(b);
}
static void gp_area_h(void (*puts)(const char *), void (*putu)(uint32_t), uint32_t w, uint32_t h)
{
    putu(w);
    puts(" x ");
    putu(h);
}
static void gp_area(void (*puts)(const char *), void (*putu)(uint32_t), uint32_t w)
{
    gp_area_h(puts, putu, w, AM_FB_RPI4_REQ_HEIGHT);
}
static void gp_head(void (*puts)(const char *))
{
    puts("[R0581] presented area: ");
}
/* ", lines 44..299" on the 512 frames; ", lines 29..312 and 2 black lines" on the tall frame (FH-6.2) */
static void gp_lines(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t))
{
    puts(", lines ");
    gp_range(puts, putu, am_fb_rpi4_first_line(fb), am_fb_rpi4_first_line(fb) + am_fb_rpi4_lines(fb) - 1u);
    if (am_fb_rpi4_tall(fb)) {
        puts(" and ");
        putu(AM_FB_RPI4_TALL_BLACK_LINES);
        puts(" black lines");
    }
}
/* "granted width=<w>, height=<h>, pitch=<p>" (a grant that was taken; every form, FH-6.2) */
static void gp_grant(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t))
{
    puts("granted width=");
    putu(fb->width);
    puts(", height=");
    putu(fb->height);
    puts(", pitch=");
    putu(fb->pitch);
}
/* "the firmware granted width=<w> for the <W> x <H> request; granted width=<w>, height=<h>, pitch=<p>" (a grant narrower than its request, five
 * buffers: no second request) */
static void gp_narrow(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t), uint32_t req_w, uint32_t req_h)
{
    puts("the firmware granted width=");
    putu(fb->width);
    puts(" for the ");
    gp_area_h(puts, putu, req_w, req_h);
    puts(" request; ");
    gp_grant(fb, puts, putu);
}
/* one cause: 2 "the firmware granted virt_h=<v> for <W> x 512, <n> buffers"; 1 "the <W> x 512 request was refused" */
static void gp_cause(void (*puts)(const char *), void (*putu)(uint32_t), uint32_t cause, uint32_t req_w, uint32_t virt_h, uint32_t nbuf)
{
    if (cause == 2u) {
        puts("the firmware granted virt_h=");
        putu(virt_h);
        puts(" for ");
        gp_area(puts, putu, req_w);
        puts(", ");
        putu(nbuf);
        puts(" buffers");
    } else {
        puts("the ");
        gp_area(puts, putu, req_w);
        puts(" request was refused");
    }
}
/* "; <W> x 512 requested again; granted width=<w>, height=<h>, pitch=<p>" */
static void gp_again(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t), uint32_t req_w)
{
    puts("; ");
    gp_area(puts, putu, req_w);
    puts(" requested again; ");
    gp_grant(fb, puts, putu);
}
/* R0581 (FH-6.2): the tall request's cause, with THAT grant's digits (geom_tall_*): "the 784 x 572 request " then 1 "was refused", 2 "was granted
 * virt_h=<v>, <n> buffers" (", height=<h>" appended when that grant's height was not 572, m-R2-2), 3 "was granted height=<h>, a frame shorter than 572
 * rows (virt_h=<v>, <n> buffers)" (MA-5) */
static void gp_tall_cause(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t))
{
    puts("the ");
    gp_area_h(puts, putu, AM_FB_RPI4_REQ_WIDTH, AM_FB_RPI4_TALL_HEIGHT);
    puts(" request was ");
    if (fb->geom_tall == 3u) {
        puts("granted height=");
        putu(fb->geom_tall_h);
        puts(", a frame shorter than ");
        putu(AM_FB_RPI4_TALL_HEIGHT);
        puts(" rows (virt_h=");
        putu(fb->geom_tall_virt_h);
        puts(", ");
        putu(fb->geom_tall_nbuf);
        puts(" buffers)");
    } else if (fb->geom_tall == 2u) {
        puts("granted virt_h=");
        putu(fb->geom_tall_virt_h);
        puts(", ");
        putu(fb->geom_tall_nbuf);
        puts(" buffers");
        if (fb->geom_tall_h != AM_FB_RPI4_TALL_HEIGHT) {
            puts(", height=");
            putu(fb->geom_tall_h);
        }
    } else {
        puts("refused");
    }
}

void am_fb_rpi4_geom_print(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t))
{
    uint32_t m;
    uint32_t tall;
    uint32_t rq_h;   /* the height of the 784-wide request that stayed: the tall one when nothing left rung 3, else 512 */

    if (fb == NULL || puts == NULL || putu == NULL) {
        return;
    }
    m = am_fb_rpi4_margin(fb);
    tall = am_fb_rpi4_tall(fb);
    rq_h = (FB_FIRST_RUNG == 3u && fb->geom_tall == 0u) ? AM_FB_RPI4_TALL_HEIGHT : AM_FB_RPI4_REQ_HEIGHT;
    gp_head(puts);
    if (m == AM_FB_RPI4_PRES_MARGIN_PERIODS) {
        /* the WIDE forms: the band, the tail, the pad; on the tall frame the lines 29..312, line 312's missing tail and the vertical blanking; then the grant */
        gp_area_h(puts, putu, AM_FB_RPI4_PRES_PERIODS, tall ? AM_FB_RPI4_TALL_HEIGHT : AM_FB_RPI4_REQ_HEIGHT);
        puts(" (periods ");
        gp_range(puts, putu, AM_FB_RPI4_PRES_FIRST_PERIOD, AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS - 1u);
        gp_lines(fb, puts, putu);
        puts(tall ? "; machine data to period " : "; the AHRM's unblanked band (node004C), the standard window centred; machine data to period ");
        putu(AM_FB_RPI4_LINE_PERIODS - 1u);
        puts(", then the next row's periods ");
        gp_range(puts, putu, 0u, am_fb_rpi4_tail_cols(fb) - 1u);
        puts(", periods ");
        gp_range(puts, putu, AM_FB_RPI4_BLANK_START_PERIOD, AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS - 1u);
        puts(" black: horizontal blanking, AHRM node004C");
        if (tall) {
            puts("; line ");
            putu(AM_FB_RPI4_FIELD_LINES_LONG - 1u);
            puts(" has no tail: no row follows it in its field; vertical blanking above line ");
            putu(AM_FB_RPI4_TALL_FIRST_LINE);
            puts(", AHRM node0085");
        }
        if (fb->geom_tall != 0u) {
            puts("): ");
            gp_tall_cause(fb, puts, putu);
            gp_again(fb, puts, putu, AM_FB_RPI4_REQ_WIDTH);
        } else {
            puts("); ");
            gp_grant(fb, puts, putu);
        }
    } else if (m == AM_FB_RPI4_MID_MARGIN_PERIODS) {
        /* the MID form: today's rectangle, after the WIDE request fell (a short grant, a refusal) or was granted narrower than asked */
        gp_area_h(puts, putu, AM_FB_RPI4_MID_PERIODS, tall ? AM_FB_RPI4_TALL_HEIGHT : AM_FB_RPI4_REQ_HEIGHT);
        puts(" (periods ");
        gp_range(puts, putu, AM_FB_RPI4_MID_FIRST_PERIOD, AM_FB_RPI4_MID_FIRST_PERIOD + AM_FB_RPI4_MID_PERIODS - 1u);
        gp_lines(fb, puts, putu);
        puts("; the previous rectangle, ADR-0058 A3): ");
        if (fb->geom_tall != 0u) {
            gp_tall_cause(fb, puts, putu);
            puts("; ");
        }
        if (fb->geom_fallback != 0u) {
            gp_cause(puts, putu, fb->geom_fallback, AM_FB_RPI4_REQ_WIDTH, fb->geom_wide_virt_h, fb->geom_wide_nbuf);
            gp_again(fb, puts, putu, AM_FB_RPI4_REQ_WIDTH_MID);
        } else {
            gp_narrow(fb, puts, putu, AM_FB_RPI4_REQ_WIDTH, rq_h);
        }
    } else {
        /* the STD form: the standard window, after the ladder fell twice, or a narrow grant */
        gp_area_h(puts, putu, AM_FB_RPI4_REQ_WIDTH_STD, tall ? AM_FB_RPI4_TALL_HEIGHT : AM_FB_RPI4_REQ_HEIGHT);
        puts(" (periods ");
        gp_range(puts, putu, AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD,
                 AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD + AM_CHIPSET_PAL_STD_WINDOW_PERIODS - 1u);
        if (tall) {
            gp_lines(fb, puts, putu);
            puts("; the standard window's columns only): ");
        } else {
            puts(", the standard window only): ");
        }
        if (fb->geom_tall != 0u) {
            gp_tall_cause(fb, puts, putu);
            puts("; ");
        }
        if (fb->geom_fallback == 0u) {
            gp_narrow(fb, puts, putu, AM_FB_RPI4_REQ_WIDTH, rq_h);
        } else {
            gp_cause(puts, putu, fb->geom_fallback, AM_FB_RPI4_REQ_WIDTH, fb->geom_wide_virt_h, fb->geom_wide_nbuf);
            puts("; ");
            if (fb->geom_second != 0u) {
                gp_cause(puts, putu, fb->geom_second, AM_FB_RPI4_REQ_WIDTH_MID, fb->geom_mid_virt_h, fb->geom_mid_nbuf);
                gp_again(fb, puts, putu, AM_FB_RPI4_REQ_WIDTH_STD);
            } else {
                gp_narrow(fb, puts, putu, AM_FB_RPI4_REQ_WIDTH_MID, AM_FB_RPI4_REQ_HEIGHT);
            }
        }
    }
#ifdef AM_CORES_FLIP
    if (fb->fc_rerequest) {
        puts("; the ");
        gp_area(puts, putu, AM_FB_RPI4_REQ_WIDTH_STD);
        puts(", ");
        putu(AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT);
        puts("-row request was also refused, ");
        putu(2u * AM_FB_RPI4_REQ_HEIGHT);
        puts(" rows requested");
    }
    puts("; in force: virt_h=");
    putu(fb->fc_virt_h);
    puts(", ");
    putu(fb->fc_nbuf);
    puts(" buffers");
#endif
    puts("\n");
}

int am_fb_rpi4_init(am_fb_rpi4_t *fb)
{
    uint32_t i;
    uint32_t base_idx = 0u;
    uint32_t pitch_idx = 0u;
    uint32_t granted_w = 0u;
    uint32_t granted_h = 0u;
    uint32_t granted_virt_h = 0u;
#ifdef AM_CORES_FLIP
    uint32_t fc_i;
    uint32_t fc_n;   /* R0550: the buffers the grant holds (granted rows / height), kept to function scope for the wide grant's saved readback */
#endif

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
    fb->virt_height = 0u;
    fb->double_buffered = 0;
    fb->back_parity = 0u;
    fb->flip_resp = 0u;
    fb->flip_yoff = 0u;
    fb->last_flip_parity = 0u;
    fb->lace = 0u;            /* R0488 (ADR-0058 A2.D2): progressive until a governor says otherwise */
    fb->field_parity = 0u;
    fb->margin_periods = 0u;  /* R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the standard window until the GRANTED width says otherwise */
    fb->geom_fallback = 0u;
    fb->geom_wide_w = 0u;
    fb->geom_wide_virt_h = 0u;
    fb->geom_wide_nbuf = 0u;
    fb->geom_second = 0u;     /* R0579 (ADR-0058 A5.D5; spec VA-5.3): the second cause and the MID grant's digits */
    fb->geom_mid_virt_h = 0u;
    fb->geom_mid_nbuf = 0u;
    fb->tall = 0u;            /* R0581 (ADR-0058 A6.D5; spec FH-1.3, FH-5.4): the 512 frame until the GRANTED height says otherwise; the tall request's cause and digits */
    fb->geom_tall = 0u;
    fb->geom_tall_virt_h = 0u;
    fb->geom_tall_nbuf = 0u;
    fb->geom_tall_h = 0u;
    g_req_rung = FB_FIRST_RUNG;   /* R0579: the first request on EVERY init (a second init in one boot must not start where the last one stopped); R0581 (FH-5.2, MA21's lesson): rung 3, the TALL request, in a flip-core Kickstart image; 2 otherwise */
#ifdef AM_CORES_FLIP
    /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.8, D4.1: not started until fc_start; the 3,072-row request first */
    fb->fc_virt_h = 0u;
    fb->fc_nbuf = 0u;
    fb->fc_rerequest = 0u;
    fb->fc_on = 0;
    fb->fc.head = 0u;
    fb->fc.d = 0u;
    fb->fc.nclosing = 0u;
    fb->fc.nbuf = 0u;
    fb->fc.cdrop = 0u;
    fb->fc.fcut = 0u;
    for (fc_i = 0u; fc_i < FC_MAXBUF; fc_i++) {
        fb->fc_rows_after_marker[fc_i] = 0u;   /* R0546 part B (D6.4) */
    }
    fb->fc_mix = 0u;
    fb->fc_cut_hook = NULL;                     /* R0546 part B (D6.1): no hook until fc_start installs it */
    fb->fc_cut_ctx = NULL;
    g_fc_virt_req = (g_req_rung == 3u) ? AM_FB_RPI4_TALL_ROWS : AM_FB_RPI4_WIDE_ROWS;   /* R0581 (FH-5.1, FH-5.2): the tall request asks 6 x 572 = 3,432 rows */
fc_request:
#endif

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
        granted_virt_h = g_mbox[MBOX_VIRT_H_IDX];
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
        granted_virt_h = g_mbox[MBOX_VIRT_H_IDX];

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
#ifdef AM_CORES_FLIP
        /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.8 row 1: the 3,072-row request refused in both shapes - ONE re-request
         * with today's 1,024-row geometry; if that fails too, today's failure */
        /* R0550 (ADR-0058 A3.D5, ratification D4 (a)): the ladder is am_fb_rpi4_request_next's. R0579 (A5.D5; spec VA-5.1, VA-5.3): the WIDE request
         * refused: 672 x 512 with 3,072 rows first; that refused: 640 x 512 with 3,072 rows; that refused: ADR-0084 D3.8 row 1's 1,024 rows; that refused:
         * today's failure. The FIRST cause (the WIDE request's) is kept in geom_fallback, the second (the MID request's) in geom_second; neither is overwritten. */
        {
            unsigned from = g_req_rung;

            if (am_fb_rpi4_request_next(g_req_rung, g_fc_virt_req, AM_FB_EV_REFUSED, &g_req_rung, &g_fc_virt_req)) {
                if (from == 3u) {
                    if (fb->geom_tall == 0u) {
                        fb->geom_tall = 1u;   /* R0581 (FH-5.4): the tall request refused in both shapes; the first cause, never overwritten */
                    }
                } else if (from == 2u) {
                    if (fb->geom_fallback == 0u) {
                        fb->geom_fallback = 1u;
                    }
                } else if (from == 1u) {
                    if (fb->geom_second == 0u) {
                        fb->geom_second = 1u;
                    }
                }
                fb->fc_rerequest = (g_fc_virt_req == 2u * AM_FB_RPI4_REQ_HEIGHT) ? 1u : 0u;
                goto fc_request;
            }
        }
#endif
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
    fb->width = (granted_w != 0u) ? granted_w : am_fb_rpi4_req_width(g_req_rung);   /* R0550 (Gate 2 C3): a zero readback takes the width of the request JUST MADE (R0579: of its rung) */
    fb->margin_periods = am_fb_rpi4_margin_for_width(fb->width);                   /* R0550 (A3.D5), R0579 (A5.D5, VA-5.4): from the GRANTED width, never from the request */
    fb->height = (granted_h != 0u) ? granted_h : am_fb_rpi4_req_height(g_req_rung);   /* R0581 (FH-1.3; R0550 Gate 2 C3's lesson): a zero readback takes the height of the request JUST MADE */
    fb->tall = am_fb_rpi4_tall_for_height(fb->height);                              /* R0581 (A6.D5, FH-1.3, FH-5.5): from the GRANTED height, never from the request */
    fb->depth = AM_FB_RPI4_REQ_DEPTH;

    if (fb->base == NULL || fb->pitch == 0u) {
        return 3;   /* implausible response - do not draw into it */
    }

    /*
     * R0456 ground truth (ADR-0052 Amendment A1.1): the returned bus
     * address's alias bits must read 0b11 (bus>>30==3) - the datasheet's
     * uncached 1G range (chapter 4, Table 62, ENABLE's PAGE/PAGELITE
     * fields) the GPU's scan-out is verified to read coherently (R0436
     * F-TGT2; R0449 boot 3). The raw word is already captured above in
     * fb->base_combined/base_split for the caller to print; if the alias
     * is wrong, init fails HERE rather than presenting through a mapping
     * nothing has verified.
     */
    if (((g_mbox[base_idx] >> 30) & 0x3u) != 0x3u) {
        return 4;
    }

    /*
     * R0444 (ADR-0052 D2/§1.1): decide double buffering from the GRANTED
     * virtual height. Only when the firmware gave at least 2x the physical
     * height is the second half a real back buffer; otherwise fall back to
     * single buffer (flip becomes a no-op, main.c records it on the UART).
     * Fall back to the requested 2x only if the firmware left the readback 0.
     */
    fb->virt_height = (granted_virt_h != 0u) ? granted_virt_h
                                             : (2u * AM_FB_RPI4_REQ_HEIGHT);
    fb->double_buffered = (fb->virt_height >= 2u * fb->height) ? 1 : 0;
    fb->back_parity = 0u;
#ifdef AM_CORES_FLIP
    /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.8, D4.1; SPEC 3.4): N from a NON-ZERO readback only (the requested value
     * is never assumed for N; a readback of 0 behaves as today above: 1,024 rows, double-buffered); below five buffers the flip core is not
     * started and R0543's double buffer stands */
    fb->fc_virt_h = granted_virt_h;
    {
        uint32_t n = (granted_virt_h != 0u && fb->height != 0u) ? granted_virt_h / fb->height : 0u;

        fc_n = n;   /* R0550: the grant's own count, before the N_max cap and the minimum */
        if (n > AM_FB_RPI4_FC_NMAX) {
            n = AM_FB_RPI4_FC_NMAX;
        }
        fb->fc_nbuf = (n >= AM_FB_RPI4_FC_NMIN) ? n : 0u;
    }
    /*
     * R0550 (ADR-0058 A3.D5, ratification D4 (a)): the wide grant has fewer than five buffers (a readback of 0 included): save ITS digits, then ask
     * once more. Placed after fc_nbuf and before the boot clear, so the clear covers the grant that stays. The first cause is kept.
     * R0579 (ADR-0058 A5.D5; spec VA-5.1, VA-5.3): the ladder has one rung more - a short WIDE grant saves its digits in geom_wide_* and asks for
     * 672 x 512 with 3,072 rows; a short MID grant saves its digits in geom_mid_* and asks for 640 x 512 with 3,072 rows; a short grant of that
     * request is ADR-0084 D3.8 row 2 (am_fb_rpi4_request_next answers 0: the flip core is not started). At most four requests a boot.
     */
    /*
     * R0581 (ADR-0058 A6.D5; spec FH-5.2, FH-5.3, FH-5.4, MA-5): the tall rung's two failures of a grant, tested after the readback - fewer than five
     * buffers (UNDERGRANT, a readback of 0 included: his 3 a, the old-config case) or five with a granted HEIGHT below 572 (SHORTH, rung 3 only; a zero
     * height readback took 572 above and is not SHORTH). Either saves THAT grant's digits in geom_tall_* (height included) and asks for 784 x 512 with
     * 3,072 rows: today's frame. The first cause is kept.
     */
    if (fb->fc_nbuf < AM_FB_RPI4_FC_NMIN
        || (g_req_rung == 3u && !am_fb_rpi4_tall_for_height(fb->height))) {
        unsigned from = g_req_rung;
        int ev = (fb->fc_nbuf < AM_FB_RPI4_FC_NMIN) ? AM_FB_EV_UNDERGRANT : AM_FB_EV_SHORTH;

        if (am_fb_rpi4_request_next(g_req_rung, g_fc_virt_req, ev, &g_req_rung, &g_fc_virt_req)) {
            if (from == 3u) {
                fb->geom_tall_virt_h = fb->fc_virt_h;
                fb->geom_tall_nbuf = fc_n;
                fb->geom_tall_h = fb->height;
                if (fb->geom_tall == 0u) {
                    fb->geom_tall = (ev == AM_FB_EV_UNDERGRANT) ? 2u : 3u;
                }
            } else if (from == 2u) {
                fb->geom_wide_w = fb->width;
                fb->geom_wide_virt_h = fb->fc_virt_h;
                fb->geom_wide_nbuf = fc_n;
                if (fb->geom_fallback == 0u) {
                    fb->geom_fallback = 2u;
                }
            } else {
                fb->geom_mid_virt_h = fb->fc_virt_h;
                fb->geom_mid_nbuf = fc_n;
                if (fb->geom_second == 0u) {
                    fb->geom_second = 2u;
                }
            }
            fb->attempt = 0;
            fb->resp_combined = 0u;
            fb->base_combined = 0u;
            fb->pitch_combined = 0u;
            fb->resp_cfg = 0u;
            fb->resp_alloc = 0u;
            fb->base_split = 0u;
            fb->pitch_split = 0u;
            goto fc_request;
        }
    }
#endif

    /*
     * R0456 (ADR-0052 Amendment A1.2): every presenting stage starts from
     * a clean slate, BY CONSTRUCTION - zero the WHOLE allocation (both
     * halves when double-buffered, one buffer otherwise) so no stage can
     * ever present another stage's pixels, or a byte no line ever reaches,
     * and clean it to RAM so the GPU's first scan-out reads real zeros.
     * The stride is derived HERE from CTR_EL0.DminLine (4 << DminLine
     * bytes - the Arm ARM, Manifest §4.3.1), not R0436's hardcoded 64.
     */
    {
        uint64_t ctr;
        uintptr_t zero_len;
        volatile uint8_t *zp = (volatile uint8_t *)fb->base;
        uintptr_t z;

        __asm__ volatile("mrs %0, ctr_el0" : "=r"(ctr));
        g_clean_stride = 4u << ((uint32_t)(ctr >> 16) & 0xFu);

#ifdef AM_CORES_FLIP
        /* R0546 (ADR-0084 SPEC 3.4): all N buffers of a grant the flip core may use, else what R0543 zeroes */
        zero_len = (uintptr_t)(fb->fc_nbuf ? fb->fc_nbuf * fb->height
                                           : (fb->double_buffered ? 2u * fb->height : fb->height))
                 * (uintptr_t)fb->pitch;
#else
        zero_len = (uintptr_t)(fb->double_buffered ? 2u * fb->height : fb->height)
                 * (uintptr_t)fb->pitch;
#endif
        for (z = 0u; z < zero_len; z++) {
            zp[z] = 0u;
        }
        fb_clean_lines((uintptr_t)fb->base, zero_len);
    }

    /*
     * R0456 (ADR-0052 Amendment A1.1): reset the scan-out to y=0 and match
     * fb->last_flip_parity to it, so main.c's gov_prime ("start on the
     * OTHER half") is correct on every re-init, not just the first. The
     * single-buffer fallback has no offset to post; the record still
     * resets to 0.
     */
    fb->last_flip_parity = 0u;
    if (fb->double_buffered) {
        fb_post_virt_offset(fb, 0u);
    }

    /* R0442 (ADR-0050 D1): fill the colour LUT once, before any line is
     * drawn. 4096 iterations at boot; the table is derived from the mapping
     * function so the arithmetic remains the single source of truth. */
    {
        uint32_t c;
        for (c = 0u; c < 4096u; c++) {
            g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c);
        }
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
 * R0581 Gate 3 ROUND 2 (Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)": the lightening of core 0's draw,
 * every pixel identical; releases/R0581_Full_Height/docs/gate3/round2_design.txt). THE HEAD IN QUADS: four columns of the head make one 16-byte
 * store (an stp of two 64-bit registers - general registers only, no NEON; R-FLIP-SCAN untouched) in place of four 4-byte stores. Each pixel is
 * the same g_xrgb_lut[colour & 0x0FFF] word round 1 stores, at the same address: column x's 32-bit word is bits 32*(x mod 4) .. +31 of the quad,
 * which the little-endian store puts at byte 4*x of the row (the _Static_assert below holds the byte order this rests on). Taken only when every
 * row the body writes starts on a 16-byte boundary (the shipped grants: base page-aligned, pitch 3136 or 2560/2688/3200, all multiples of 16) -
 * the stp then never crosses a cache line; otherwise 0 is returned and round 1's loop draws the whole head, unchanged. The return is the number of
 * columns drawn, n rounded down to 4: the caller's loop draws columns [that, n) exactly as round 1 did. The reads are round 1's reads (one 16-bit
 * colour word a column, the & 0x0FFF bound, the table), in column order; nothing outside columns [0, n) is touched.
 */
_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "fb_head_quads: column x's word must land at byte 4x of the quad");

static inline uint32_t fb_head_quads1(volatile uint8_t *row, const uint16_t *src, uint32_t n)
{
    const uint16_t *s = src;
    const uint16_t *e = src + (n & ~3u);
    volatile uint8_t *d = row;

    if (((uintptr_t)row & 15u) != 0u) {
        return 0u;
    }
    while (s != e) {
        uint64_t a = (uint64_t)g_xrgb_lut[s[0] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[1] & 0x0FFFu] << 32);
        uint64_t b = (uint64_t)g_xrgb_lut[s[2] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[3] & 0x0FFFu] << 32);

        *(volatile unsigned __int128 *)d = (unsigned __int128)a | ((unsigned __int128)b << 64);
        s += 4;
        d += 16;
    }
    return n & ~3u;
}

/* The LACE-clear body's form: the same quad stored to both rows of the line (round 1 stores each pixel to row and row2). */
static inline uint32_t fb_head_quads2(volatile uint8_t *row, volatile uint8_t *row2, const uint16_t *src, uint32_t n)
{
    const uint16_t *s = src;
    const uint16_t *e = src + (n & ~3u);
    volatile uint8_t *d = row;
    volatile uint8_t *d2 = row2;

    if ((((uintptr_t)row | (uintptr_t)row2) & 15u) != 0u) {
        return 0u;
    }
    while (s != e) {
        uint64_t a = (uint64_t)g_xrgb_lut[s[0] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[1] & 0x0FFFu] << 32);
        uint64_t b = (uint64_t)g_xrgb_lut[s[2] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[3] & 0x0FFFu] << 32);
        unsigned __int128 q = (unsigned __int128)a | ((unsigned __int128)b << 64);

        *(volatile unsigned __int128 *)d = q;
        *(volatile unsigned __int128 *)d2 = q;
        s += 4;
        d += 16;
        d2 += 16;
    }
    return n & ~3u;
}

/*
 * on_line: draw one completed Display-Representation line. Single-
 * buffered, straight into the one framebuffer as it arrives (ADR-0044
 * D3), tearing on scan-out by design. Geometry maps units -> columns and
 * the line's own vpos -> row (D5), clamped to the granted framebuffer so
 * a longer line or a taller field never writes out of bounds. Progressive
 * with LACE clear, woven with LACE set (R0488, ADR-0058 A2 - the field
 * alternation reaches rows through am_fb_rpi4_set_field, once per field,
 * from the governor; D5's "progressive for now" is closed).
 * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06): the rows
 * come from first_line / lines / tall - lines 29..312 on the tall frame
 * (row 2*(vpos-29)), 44..299 on the 512 frames; on the tall frame line 312
 * has no tail and the arrival of vpos 311 blacks line 311's tail and line
 * 312's head, which row 312 then overwrites (FH-2.3b).
 */
static void fb_on_line(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    volatile uint8_t *row;
    volatile uint8_t *row2;
    uintptr_t back_off;
    uint32_t x;
    uint32_t n;
    uint32_t win_row;
    uint32_t top;
    uint32_t first;
    uint32_t head;
    uint32_t tail;
    uint32_t fl;
    uint32_t nl;
    uint32_t tall;
    unsigned woven;

#ifdef AM_CORES_FRAME_HASH
    /* R0542 (ADR-0081 D8.4, RATIFIED by Francesco 2026-10-12): the frame hash of the H and W images, the FIRST statement - before the ready
     * and window returns, so every delivered row is folded, as the exporter's on_line folds it. It prints nothing and calls only the hash. */
    if (line != NULL) {
        bh_frame_row(line->vpos, line->units, line->flags, line->colour);
    }
#endif
    if (fb == NULL || !fb->ready || line == NULL) {
        return;
    }
    /*
     * R0488 (ADR-0058 Amendment A2, RATIFIED 2026-09-23): ONE test per
     * line, here, selecting the row rule and the loop bodies below - never
     * a per-pixel predicate inside a store loop (A2's Amends: 256 tests a
     * field against 1,280 stores a line on the LACE-clear workload the R-PO
     * bars are read on). Under LACE a field's line goes to ONE row,
     * 2*(vpos-44) + field_parity, and nothing is doubled: the 512-row
     * buffer holds a 512-line picture at x1 (A2.D1). With LACE clear the
     * line is doubled exactly as D3 says.
     */
    woven = fb->lace & 1u;
    /*
     * R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; A5.D2; spec VA-2.1 .. VA-2.8): A PRESENTED ROW IS
     * COMPOSED FROM TWO MACHINE ROWS. Column c of line v's presented row is the machine's period u = first + c: u < 908 is period u of row v (the
     * HEAD, written by row v's own arrival); 908 <= u < 938 is period u - 908 of row v+1 (the TAIL, written ONCE, by row v+1's arrival: the AHRM's
     * picture line continues past the counter's wrap, node004C); u >= 938 is written by no sink (the PAD: black from the boot clear, the manual's
     * blanking). So the arrival of row w writes line w-1's tail (w in 45..300, when the rung has one) and line w's head (w in 44..299), and
     * nothing else; the two touch different rows and the sink keeps NO state between rows (A5.D2: the rule is keyed on the arriving row's own
     * vpos). Until row v+1 arrives line v's tail holds the buffer's previous content; if it never arrives it keeps it, as line v+1 itself does
     * (VA-2.5). The MID rung (A3's rectangle) has a tail of 6 (its six black columns of C-PA1 are now the next row's periods 0..5); the STD rung
     * none, and its arrival w = 300 writes nothing.
     *
     * R0550 (ADR-0058 A3, RATIFIED 2026-11-02) and R0461 (ADR-0058 D1/D3, RATIFIED 2026-09-12): the window's lines are 44..299; inside it, with
     * LACE clear a line goes to rows 2*(vpos - 44) and +1, which makes a lores pixel two columns by two rows - square, the aspect Commodore
     * published for PAL lores. With LACE set (R0488, ADR-0058 A2.D1) the line goes to the ONE row 2*(vpos - 44) + field_parity: two columns by
     * one row, the interlaced picture's own aspect on the tube. A2's "ONE test per line" discipline stands: the dispatch below is per arrival,
     * never a per-pixel predicate inside a store loop.
     *
     * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; A6.D1, A6.D2; spec
     * FH-2.1 .. FH-2.7): THE FRAME'S LINES COME FROM THE HELPERS - first line fl and lines nl: 29 and 284 on the TALL frame (the lines the machine sends,
     * node0085's first displayable line to the model's long field's last, 312), 44 and 256 on the 512 frames. A line v is rows 2 (v - fl) and +1 (LACE
     * clear) or the one row 2 (v - fl) + parity (woven). A row with vpos < fl writes nothing (vertical blanking above, node0085). On the 512 frames the row
     * win_row == nl still writes its last line's tail (R0579); on the TALL frame no row writes past win_row nl - 1: its last line is the field's last and no
     * row follows it in its field, so line 312's tail is never written (black, with the pad: A6.D2), and the next field's row 0 has vpos 0 < fl. The four
     * rows 568..571 are written by no sink (black from the boot clear: the lines 313 and 314 a field does not have, C-PA4).
     */
    fl = am_fb_rpi4_first_line(fb);
    nl = am_fb_rpi4_lines(fb);
    tall = am_fb_rpi4_tall(fb);
    if (line->vpos < fl) {
        return;
    }
    win_row = (uint32_t)(line->vpos - fl);
    first = am_fb_rpi4_pres_first(fb);
    head = am_fb_rpi4_head_cols(fb);
    tail = am_fb_rpi4_tail_cols(fb);
    if (win_row > nl || (win_row == nl && (tail == 0u || tall))) {
        return;   /* below the frame's lines: on a 512 rung with a tail only the row after the last line still writes, its tail; on the tall frame nothing */
    }
    /*
     * R0444 (ADR-0052 D2/§1.3): draw into the BACK buffer's half. When
     * double-buffered the governor toggles back_parity at each flip - every
     * field with LACE clear, once per field PAIR with LACE set (R0488,
     * ADR-0058 A2.D3 option (b): the gated field draws its parity rows into
     * the same half as its partner, and the pair is presented together) -
     * so a field, or a pair, is composed off-screen and presented by the
     * flip; when single-
     * buffered back_parity is forced 0 and this is the one buffer, exactly
     * as before this release. R0579 (A5.D2; spec VA-3.2): the tail of line w-1 goes into the buffer row w's head would go to.
     */
#ifdef AM_CORES_FLIP
    /* R0546 (ADR-0084 D4.3; SPEC 3.3): in the started mode the draw buffer is D (fc.d), which is none of busy, reserved, closing; in the
     * not-started mode it is back_parity's half, exactly as R0543 draws. R0546 part B (D6.4): a window row drawn into D in the started mode
     * counts in D's fc_rows_after_marker (the `mix` instrument; fb_on_frame zeroes it at the marker). R0579 (A5.7, ADR-0084 D6.4 annotated; spec
     * VA-2.7): once per arrival that writes into D - vpos 44..299, and vpos 300 when the rung has a tail. R0581 (A6.7, ADR-0084 D6.4 annotated; spec FH-2.6):
     * vpos 29..312 on the tall frame. */
    if (fb->fc_on) {
        fb->fc_rows_after_marker[fb->fc.d]++;
    }
    back_off = fb->fc_on
             ? (uintptr_t)fb->fc.d * (uintptr_t)fb->height * (uintptr_t)fb->pitch
             : (fb->double_buffered
                ? (uintptr_t)(fb->back_parity & 1u) * (uintptr_t)fb->height
                  * (uintptr_t)fb->pitch
                : 0u);
#else
    back_off = fb->double_buffered
             ? (uintptr_t)(fb->back_parity & 1u) * (uintptr_t)fb->height
               * (uintptr_t)fb->pitch
             : 0u;
#endif
    /*
     * THE TAIL (R0579, A5.D2; spec VA-2.3, VA-2.6): row w writes, into the rows of line w-1, columns head + x for x in [0, tail) and head + x below
     * the granted width: its own period x if x < units, else black (C-PC1, a short row). The guard of A2.D1 applies to the TARGET rows (a short
     * grant refuses them and writes nothing). It reads only colour[0 .. tail-1] of the arriving row.
     */
    if (tail != 0u && win_row != 0u) {
        uint32_t ttop = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);

        if (ttop + (woven ? 0u : 1u) < fb->height) {
            uint32_t nt = tail;
            uint32_t nu;
            volatile uint8_t *trow = (volatile uint8_t *)fb->base + back_off + (uintptr_t)ttop * fb->pitch + (uintptr_t)head * 4u;

            if (head + nt > fb->width) {
                nt = (fb->width > head) ? fb->width - head : 0u;
            }
            nu = (line->units < nt) ? line->units : nt;
            if (woven) {
                for (x = 0u; x < nu; x++) {
                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = g_xrgb_lut[line->colour[x] & 0x0FFFu];
                }
                for (; x < nt; x++) {
                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = 0u;
                }
            } else {
                volatile uint8_t *trow2 = trow + fb->pitch;

                for (x = 0u; x < nu; x++) {
                    uint32_t v = g_xrgb_lut[line->colour[x] & 0x0FFFu];

                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = v;
                    *(volatile uint32_t *)(trow2 + (uintptr_t)x * 4u) = v;   /* D3: x2 (LACE clear) */
                }
                for (; x < nt; x++) {
                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = 0u;
                    *(volatile uint32_t *)(trow2 + (uintptr_t)x * 4u) = 0u;
                }
            }
        }
    }
    if (win_row >= nl) {
        return;   /* the row after the last line (row 300 on a 512 rung): the tail only */
    }
    /*
     * R0581 (ADR-0058 A6.D2 as revised, MA-R2-1; spec FH-2.3b): THE LAST TWO LINES ARE ALWAYS BLACKED FIRST. On the TALL frame only, at the arrival of the
     * row with vpos 311 (the field's last line but one: FIELD_LINES_LONG - 2), in EVERY field, the sink writes BLACK where line 311's tail and line 312's
     * head would go - progressive rows 564..567 (1,504 stores at the WIDE margin), woven row 564 + parity's tail and row 566 + parity's head (752). When row
     * 312 arrives it overwrites both; when it never arrives (a short field: the first 105 fields of a boot, the first field after every reset, every second
     * field interlaced, a VPOSW that clears LOF) they stay black: "the field has ended there", the same reason as rows 568..571. Keyed on the arriving
     * row's own vpos alone - stateless, no parity word (the parity is the field's LOF at its START; its length is decided at its END). The guards of
     * A2.D1 apply to the target rows.
     */
    if (tall && line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u) {
        uint32_t btop = (win_row + 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);   /* line 312's row(s) */
        uint32_t ttop = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);          /* line 311's row(s) */
        uint32_t nt = tail;
        uint32_t nh = (head < fb->width) ? head : fb->width;

        if (head + nt > fb->width) {
            nt = (fb->width > head) ? fb->width - head : 0u;
        }
        if (ttop + (woven ? 0u : 1u) < fb->height) {
            volatile uint8_t *trow = (volatile uint8_t *)fb->base + back_off + (uintptr_t)ttop * fb->pitch + (uintptr_t)head * 4u;

            if (woven) {
                for (x = 0u; x < nt; x++) {
                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = 0u;
                }
            } else {
                volatile uint8_t *trow2 = trow + fb->pitch;

                for (x = 0u; x < nt; x++) {
                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = 0u;
                    *(volatile uint32_t *)(trow2 + (uintptr_t)x * 4u) = 0u;
                }
            }
        }
        if (btop + (woven ? 0u : 1u) < fb->height) {
            volatile uint8_t *brow = (volatile uint8_t *)fb->base + back_off + (uintptr_t)btop * fb->pitch;

            if (woven) {
                for (x = 0u; x < nh; x++) {
                    *(volatile uint32_t *)(brow + (uintptr_t)x * 4u) = 0u;
                }
            } else {
                volatile uint8_t *brow2 = brow + fb->pitch;

                for (x = 0u; x < nh; x++) {
                    *(volatile uint32_t *)(brow + (uintptr_t)x * 4u) = 0u;
                    *(volatile uint32_t *)(brow2 + (uintptr_t)x * 4u) = 0u;
                }
            }
        }
    }
    /*
     * THE HEAD (R0579, A5.D2; spec VA-2.1, VA-2.2; A3.D3's rule with the line's end at period 908): columns [0, n) from the row's own periods
     * first .. first + n - 1, n = units - first capped by the head's columns (the line ends at 908) and by the granted width; columns [n, head) of
     * a short row black, by C-PC1 (ADR-0052: leaving them would show the field-before-last's pixels, because this is the back buffer). The
     * columns [head, cols) are NOT written here: the tail is the next row's, the pad nobody's.
     */
    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {
        return;   /* the firmware granted fewer rows than the frame needs (A2.D1's short-grant guard) */
    }
    n = 0u;
    if (line->units > first) {
        n = line->units - first;
    }
    if (n > head) {
        n = head;
    }
    if (n > fb->width) {
        n = fb->width;
    }
    row = (volatile uint8_t *)fb->base + back_off
        + (uintptr_t)top * fb->pitch;
    if (woven) {
        /* R0488 (ADR-0058 A2.D1): the woven body - one row, one store. R0581 round 2: the quads first, this loop the rest (or all, unaligned). */
        x = fb_head_quads1(row, line->colour + first, n);
        for (; x < n; x++) {
            uint32_t v = g_xrgb_lut[line->colour[x + first] & 0x0FFFu];

            *(volatile uint32_t *)(row + (uintptr_t)x * 4u) = v;
        }
        /* A short line's unfillable columns: black (C-PC1), this row only. */
        for (; x < head && x < fb->width; x++) {
            *(volatile uint32_t *)(row + (uintptr_t)x * 4u) = 0u;
        }
        return;
    }
    row2 = row + fb->pitch;
    x = fb_head_quads2(row, row2, line->colour + first, n);   /* R0581 round 2: the quads first, this loop the rest (or all, unaligned) */
    for (; x < n; x++) {
        volatile uint32_t *px = (volatile uint32_t *)(row + (uintptr_t)x * 4u);
        /* R0442 (ADR-0050 D1/D2): one L1-cached indexed load replaces the
         * ~10-op inline expand_12_to_xrgb8888(line->colour[x]); byte-
         * identical. The & 0x0FFF bounds the index to the 4096-entry table
         * (defensive - a stale source word can never index past it; and
         * identity holds anyway, expand reads only the low 12 bits). */
        uint32_t v = g_xrgb_lut[line->colour[x + first] & 0x0FFFu];

        *px = v;
        *(volatile uint32_t *)(row2 + (uintptr_t)x * 4u) = v;   /* D3: x2 (LACE clear) */
    }
    /* A short line's unfillable columns: black, not last-but-one field
     * (under LACE, the other field of the pair or the pair before last -
     * the woven body above blacks its one row; A2's Amends). */
    for (; x < head && x < fb->width; x++) {
        *(volatile uint32_t *)(row + (uintptr_t)x * 4u) = 0u;
        *(volatile uint32_t *)(row2 + (uintptr_t)x * 4u) = 0u;
    }
}

#ifdef AMINDS_DISK_MENU
/*
 * R0564 (ADR-0086 Amendment A1, RATIFIED by Francesco 2026-11-18, "a: ratifico (Recommended)"; A1.1; spec revision 3, 6.2): THE PANEL'S
 * LINE FUNCTION. fb_on_line above is NOT edited (T-ID proves it word for word against the shipped image). This function is the sink's
 * on_line only while the panel is shown (the latch switches it, am_fb_rpi4_panel_latch). It draws the line through the base function,
 * reached ONLY through the pointer saved at wiring (fb->panel_base, never by name, so that fb_on_line keeps no direct caller), then
 * overwrites columns [px0, px1) of the row or rows the base just drew with the panel's index row through the panel's palette: one row
 * under LACE, two with LACE clear (the base's own row rule). The base drew Denise's columns [0, n) and black over [n, min(cols, width));
 * with px1 <= width (`fits`) the result is ADR-0086 D4.1's five ranges exactly. The frame hash is the base's first statement, so it runs
 * before every panel store. Never a per-pixel predicate.
 */
static void fb_on_line_panel(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    const am_fb_panel_t *p;
    uint32_t win_row, top, cols, px0, x;
    uintptr_t back_off;
    volatile uint8_t *row;
    const uint8_t *src;

    if (fb == NULL) {
        return;   /* UNREACHABLE (spec 6.2, N-4): the sink's ctx is the driver; the one path that would skip the base's hash tap */
    }
    fb->panel_base(ctx, line);   /* the base, through the pointer only (A1.1; T-ID (e)) */
    p = fb->panel;
    /* R0581 (ADR-0058 A6.D9; spec FH-8.3): the frame's first line and lines through the helpers (29 / 284 on the tall frame) */
    if (!fb->ready || line == NULL || p == NULL || line->vpos < am_fb_rpi4_first_line(fb)) {
        return;
    }
    win_row = (uint32_t)(line->vpos - am_fb_rpi4_first_line(fb));
    if (win_row >= am_fb_rpi4_lines(fb)) {
        return;
    }
    top = win_row * 2u + ((fb->lace & 1u) ? (fb->field_parity & 1u) : 0u);
    if ((top - (fb->panel_top_x ^ AM_FB_PANEL_SHOWN_X)) >= AM_FB_PANEL_H) {
        return;   /* not a panel row */
    }
    /* the buffer the base drew into, as fb_on_line computes it - WITHOUT the started mode's fc_rows_after_marker count (the base made it) */
#ifdef AM_CORES_FLIP
    back_off = fb->fc_on
             ? (uintptr_t)fb->fc.d * (uintptr_t)fb->height * (uintptr_t)fb->pitch
             : (fb->double_buffered
                ? (uintptr_t)(fb->back_parity & 1u) * (uintptr_t)fb->height * (uintptr_t)fb->pitch
                : 0u);
#else
    back_off = fb->double_buffered
             ? (uintptr_t)(fb->back_parity & 1u) * (uintptr_t)fb->height * (uintptr_t)fb->pitch
             : 0u;
#endif
    row = (volatile uint8_t *)fb->base + back_off + (uintptr_t)top * fb->pitch;
    cols = am_fb_rpi4_pres_cols(fb);
    px0 = (cols - AM_FB_PANEL_W) / 2u;
    src = p->buf[fb->panel_buf & 1u] + (uintptr_t)((top - am_fb_rpi4_panel_top(fb)) >> 1) * AM_FB_PANEL_W;   /* R0581 (FH-8.3): 150 on the tall frame, 120 on the 512 frames */
    if (fb->lace & 1u) {
        /* the woven variant: one row */
        for (x = 0u; x < AM_FB_PANEL_W; x++) {
            *(volatile uint32_t *)(row + (uintptr_t)(px0 + x) * 4u) = p->pal[src[x] & 15u];
        }
    } else {
        /* the doubled variant: two rows */
        volatile uint8_t *row2 = row + fb->pitch;
        for (x = 0u; x < AM_FB_PANEL_W; x++) {
            uint32_t v = p->pal[src[x] & 15u];
            *(volatile uint32_t *)(row + (uintptr_t)(px0 + x) * 4u) = v;
            *(volatile uint32_t *)(row2 + (uintptr_t)(px0 + x) * 4u) = v;
        }
    }
}
#endif

#ifdef AM_CORES_C0P
/* R0562 (specs/core0_probe.md section 4): fb_on_line behind the draw's bracket; its call counts toward the present bracket's exclusion (c0p_end_inner) */
static void fb_on_line_c0p(void *ctx, const am_display_line_t *line)
{
    uint64_t t0 = c0p_begin();

    fb_on_line(ctx, line);
    c0p_end_inner(C0P_DRAW, t0);
}
#ifdef AMINDS_DISK_MENU
/* R0564 (ADR-0086 A1.4): the panel's line function behind the same bracket, so C0P_DRAW counts one bracket a line with the menu closed or
 * open; the panel function's base pointer is the UNBRACKETED fb_on_line (am_fb_rpi4_panel_attach). */
static void fb_on_line_panel_c0p(void *ctx, const am_display_line_t *line)
{
    uint64_t t0 = c0p_begin();

    fb_on_line_panel(ctx, line);
    c0p_end_inner(C0P_DRAW, t0);
}
#endif
#endif
#ifdef AMINDS_DISK_MENU
#ifdef AM_CORES_FLIP
/* R0564 (ADR-0086 D4.3; spec 6.4): flip started (core 0's own word). Only flip images have the cells, so only they ask. */
static int fb_flip_started(const am_fb_rpi4_t *fb)
{
    return fb->fc_on != 0;
}
#endif

/* R0564 (spec 6.4): see am_fb_rpi4.h. Wiring. */
void am_fb_rpi4_panel_attach(am_fb_rpi4_t *fb, am_fb_panel_t *p, am_display_sink_t *sink)
{
    static const uint16_t rgb12[4] = AM_FB_PANEL_RGB12;
    uint32_t cols, px0;
    unsigned i;

    if (fb == NULL || p == NULL) {
        return;
    }
    for (i = 0u; i < 16u; i++) {
        p->pal[i] = expand_12_to_xrgb8888(rgb12[(i < 4u) ? i : 0u]);
    }
    cols = am_fb_rpi4_pres_cols(fb);
    px0 = (cols >= AM_FB_PANEL_W) ? (cols - AM_FB_PANEL_W) / 2u : 0u;
    p->fits = (uint8_t)(cols >= AM_FB_PANEL_W && fb->width >= px0 + AM_FB_PANEL_W
                        && fb->height >= am_fb_rpi4_panel_top(fb) + AM_FB_PANEL_H);   /* R0581 (FH-8.3): the frame's own panel top */
    fb->panel = p;
    /* R0564 (ADR-0086 A1.3, A1.4; spec revision 3, 6.4): the switch's four pointers, once */
    fb->panel_sink = sink;
    fb->panel_line_closed = (sink != NULL) ? sink->on_line : NULL;
#ifdef AM_CORES_C0P
    fb->panel_line_open = fb_on_line_panel_c0p;
#else
    fb->panel_line_open = fb_on_line_panel;
#endif
    fb->panel_base = fb_on_line;
}

/* R0564 (ADR-0086 D4.3; spec 6.4): see am_fb_rpi4.h. */
void am_fb_rpi4_panel_latch(am_fb_rpi4_t *fb)
{
    am_fb_panel_t *p;

    if (fb == NULL || fb->panel == NULL) {
        return;
    }
    p = fb->panel;
    if (p->rseq != p->lseq) {                       /* a render completed since the last latch: swap */
        p->back ^= 1u;
        p->lseq = p->rseq;
    }
    fb->panel_top_x = (p->want && p->fits) ? (am_fb_rpi4_panel_top(fb) ^ AM_FB_PANEL_SHOWN_X) : 0u;   /* the two words of ADR-0086 D4.3; R0581 (FH-8.3): the frame's own top */
    fb->panel_buf = (uint32_t)(p->back ^ 1u);
    if (fb->panel_sink != NULL && fb->panel_line_closed != NULL) {   /* the switch (A1.3): the on_line member only, never NULL */
        fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;
    }
    if (p->mark_seq != p->latched_mark && fb->panel_top_x != 0u) {   /* the first latch that carries a new Inserting row */
        p->latched_mark = p->mark_seq;
        p->carried = 1u;
        p->published_nf = 0u;
#ifdef AM_CORES_FLIP
        p->row_latch_head = fb_flip_started(fb) ? fb->fc.head : 0u;  /* one load of core 0's own word, one store */
#else
        p->row_latch_head = 0u;
#endif
    } else if (p->carried) {
        p->published_nf = 1u;                        /* a later latch point */
    }
}

/* R0564 (ADR-0086 D7.3; spec 6.4): see am_fb_rpi4.h. */
int am_fb_rpi4_panel_row_published(const am_fb_rpi4_t *fb)
{
    const am_fb_panel_t *p;

    if (fb == NULL || fb->panel == NULL) {
        return 0;
    }
    p = fb->panel;
    if (!p->carried || p->latched_mark != p->mark_seq) {
        return 0;
    }
#ifdef AM_CORES_FLIP
    if (fb_flip_started(fb)) {
        return (fb->fc.head - p->row_latch_head) >= 2u;
    }
#endif
    return p->published_nf != 0u;
}

#ifdef AM_EXT_DRIVES
/* R0572 (ADR-0086 A3.5; spec 7.1): see am_fb_rpi4.h. A row is stale when its cells, its attribute OR its span differ (a selection move changes only the span). */
void am_fb_panel_set_row_span(am_fb_panel_t *p, unsigned text_row, const char cells[AM_FB_PANEL_COLS], unsigned attr, unsigned c0, unsigned c1)
{
    unsigned i, diff;

    if (p == NULL || text_row >= AM_FB_PANEL_ROWS) {
        return;
    }
    diff = (p->attr[text_row] != (uint8_t)attr) || (p->span[text_row][0] != (uint8_t)c0) || (p->span[text_row][1] != (uint8_t)c1);
    for (i = 0u; i < AM_FB_PANEL_COLS; i++) {
        if (p->cell[text_row][i] != cells[i]) {
            p->cell[text_row][i] = cells[i];
            diff = 1u;
        }
    }
    p->attr[text_row] = (uint8_t)attr;
    p->span[text_row][0] = (uint8_t)c0;
    p->span[text_row][1] = (uint8_t)c1;
    if (diff) {
        p->stale[0] = (uint16_t)(p->stale[0] | (1u << text_row));
        p->stale[1] = (uint16_t)(p->stale[1] | (1u << text_row));
    }
}

void am_fb_panel_set_row(am_fb_panel_t *p, unsigned text_row, const char cells[AM_FB_PANEL_COLS], unsigned attr)
{
    am_fb_panel_set_row_span(p, text_row, cells, attr, 0u, 0u);
}
#else
/* R0564 (spec 6.5): see am_fb_rpi4.h. */
void am_fb_panel_set_row(am_fb_panel_t *p, unsigned text_row, const char cells[AM_FB_PANEL_COLS], unsigned attr)
{
    unsigned i, diff;

    if (p == NULL || text_row >= AM_FB_PANEL_ROWS) {
        return;
    }
    diff = (p->attr[text_row] != (uint8_t)attr);
    for (i = 0u; i < AM_FB_PANEL_COLS; i++) {
        if (p->cell[text_row][i] != cells[i]) {
            p->cell[text_row][i] = cells[i];
            diff = 1u;
        }
    }
    p->attr[text_row] = (uint8_t)attr;
    if (diff) {
        /* changed: both buffers lack it (the back one is drawn now; the other at the first render after the next swap) */
        p->stale[0] = (uint16_t)(p->stale[0] | (1u << text_row));
        p->stale[1] = (uint16_t)(p->stale[1] | (1u << text_row));
    }
}

#endif /* AM_EXT_DRIVES */

/* R0575 (ADR-0086 A5.3; spec 3.1): THE FRAME'S ROWS. An index row of the panel is AM_FB_PANEL_W bytes: [0, BORDER) the border, [BORDER, PAD) the margin, [PAD, PAD + TEXT_W)
 * the text grid, [PAD + TEXT_W, W - BORDER) the margin, [W - BORDER, W) the border. fb_panel_side_cols writes the two sides and the two margins of one index row (the text grid's
 * columns are left to the caller); fb_panel_frame_rows writes `n` index rows that carry no text: all border (`full`) or margin with its two borders. Pure writes into the row. */
static void fb_panel_side_cols(uint8_t *d)
{
    unsigned x;

    for (x = 0u; x < AM_FB_PANEL_BORDER; x++) {
        d[x] = AM_FB_PANEL_FRAME;
        d[AM_FB_PANEL_W - 1u - x] = AM_FB_PANEL_FRAME;
    }
    for (x = AM_FB_PANEL_BORDER; x < AM_FB_PANEL_PAD; x++) {
        d[x] = AM_FB_PANEL_BG;
        d[AM_FB_PANEL_W - 1u - x] = AM_FB_PANEL_BG;
    }
}

static void fb_panel_frame_rows(uint8_t *dst, unsigned first_ir, unsigned n_border, unsigned n_margin)
{
    unsigned ir, x;

    for (ir = 0u; ir < n_border; ir++) {
        uint8_t *d = dst + (uintptr_t)(first_ir + ir) * AM_FB_PANEL_W;
        for (x = 0u; x < AM_FB_PANEL_W; x++) {
            d[x] = AM_FB_PANEL_FRAME;
        }
    }
    for (ir = 0u; ir < n_margin; ir++) {
        uint8_t *d = dst + (uintptr_t)(first_ir + n_border + ir) * AM_FB_PANEL_W;
        for (x = AM_FB_PANEL_PAD; x < AM_FB_PANEL_W - AM_FB_PANEL_PAD; x++) {
            d[x] = AM_FB_PANEL_BG;
        }
        fb_panel_side_cols(d);
    }
}

#ifdef AM_EXT_DRIVES
/* One text row into buffer b: the 8 index rows it owns x AM_FB_PANEL_W bytes (spec 6.5; R0575 spec 3.1: text row 0 also owns the 4 index rows above the text grid, text row 15 the 4 below). R0572 (ADR-0086 A3.5; spec 7.2, 7.4): a cell is drawn in
 * the bar's colours (ink 0 on paper 3) when the row is a BAR row or the cell lies in the row's span [c0, c1); else the write form's glyphs (codes 0x05, 0x06) draw their ink in index 3
 * (COLOR03, the Workbench 1.3 orange) on index 0; every other cell is ink 1 on paper 0 as before. The AM_FB_PANEL_COLS ink and paper indices are computed ONCE, before
 * the loop over the glyph rows. fb_on_line is not touched. */
static void fb_panel_draw_row(am_fb_panel_t *p, unsigned b, unsigned r)
{
    uint8_t *buf = p->buf[b & 1u];
    uint8_t *dst = buf + (uintptr_t)(AM_FB_PANEL_TEXT_IDX0 + r * AM_FB_PANEL_ROWPX) * AM_FB_PANEL_W;
    unsigned attr = p->attr[r], ir, c, k;
    unsigned c0 = p->span[r][0], c1 = p->span[r][1];
    uint8_t ink[AM_FB_PANEL_COLS], paper[AM_FB_PANEL_COLS];

    if (r == 0u) {
        fb_panel_frame_rows(buf, 0u, AM_FB_PANEL_BORDER / 2u, AM_FB_PANEL_MARGIN / 2u);
    }
    if (attr != AM_FB_PANEL_ATTR_RULE) {
        for (c = 0u; c < AM_FB_PANEL_COLS; c++) {
            uint8_t code = (uint8_t)p->cell[r][c];

            if (attr == AM_FB_PANEL_ATTR_BAR || (c >= c0 && c < c1)) {
                ink[c] = AM_FB_PANEL_BG;                                           /* the bar's colours: index 0 on 3 */
                paper[c] = AM_FB_PANEL_BAR;
            } else {
                ink[c] = (code == 0x05u || code == 0x06u) ? AM_FB_PANEL_BAR : AM_FB_PANEL_FG;   /* the write form: orange ink */
                paper[c] = AM_FB_PANEL_BG;
            }
        }
    }
    for (ir = 0u; ir < AM_FB_PANEL_ROWPX; ir++) {
        uint8_t *d = dst + (uintptr_t)ir * AM_FB_PANEL_W;
        fb_panel_side_cols(d);
        if (attr == AM_FB_PANEL_ATTR_RULE) {
            uint8_t v = (ir == AM_FB_PANEL_RULE_IR0 || ir == AM_FB_PANEL_RULE_IR1) ? AM_FB_PANEL_RULE : AM_FB_PANEL_BG;
            for (c = 0u; c < AM_FB_PANEL_TEXT_W; c++) {
                d[AM_FB_PANEL_PAD + c] = v;
            }
            continue;
        }
        for (c = 0u; c < AM_FB_PANEL_COLS; c++) {
            uint8_t bits = am_menu_font_glyph((uint8_t)p->cell[r][c])[ir];
            for (k = 0u; k < AM_FB_PANEL_CELL_W; k++) {
                d[AM_FB_PANEL_PAD + c * AM_FB_PANEL_CELL_W + k] = ((bits >> (7u - k)) & 1u) ? ink[c] : paper[c];   /* bit 7 is the leftmost column */
            }
        }
    }
    if (r == AM_FB_PANEL_ROWS - 1u) {
        fb_panel_frame_rows(buf, AM_FB_PANEL_TEXT_IDX0 + AM_FB_PANEL_ROWS * AM_FB_PANEL_ROWPX, 0u, AM_FB_PANEL_MARGIN / 2u);
        fb_panel_frame_rows(buf, AM_FB_PANEL_IDX_H - AM_FB_PANEL_BORDER / 2u, AM_FB_PANEL_BORDER / 2u, 0u);
    }
}
#else
/* One text row into buffer b: the index rows it owns (spec 6.5; R0575 spec 3.1: text row 0 also owns the 4 index rows above the text grid, text row 15 the 4 below). */
static void fb_panel_draw_row(am_fb_panel_t *p, unsigned b, unsigned r)
{
    uint8_t *buf = p->buf[b & 1u];
    uint8_t *dst = buf + (uintptr_t)(AM_FB_PANEL_TEXT_IDX0 + r * AM_FB_PANEL_ROWPX) * AM_FB_PANEL_W;
    unsigned attr = p->attr[r], ir, c, k;

    if (r == 0u) {
        fb_panel_frame_rows(buf, 0u, AM_FB_PANEL_BORDER / 2u, AM_FB_PANEL_MARGIN / 2u);
    }
    for (ir = 0u; ir < AM_FB_PANEL_ROWPX; ir++) {
        uint8_t *d = dst + (uintptr_t)ir * AM_FB_PANEL_W;
        fb_panel_side_cols(d);
        if (attr == AM_FB_PANEL_ATTR_RULE) {
            uint8_t v = (ir == AM_FB_PANEL_RULE_IR0 || ir == AM_FB_PANEL_RULE_IR1) ? AM_FB_PANEL_RULE : AM_FB_PANEL_BG;
            for (c = 0u; c < AM_FB_PANEL_TEXT_W; c++) {
                d[AM_FB_PANEL_PAD + c] = v;
            }
            continue;
        }
        for (c = 0u; c < AM_FB_PANEL_COLS; c++) {
            uint8_t bits = am_menu_font_glyph((uint8_t)p->cell[r][c])[ir];
            uint8_t fg = (attr == AM_FB_PANEL_ATTR_BAR) ? AM_FB_PANEL_BG : AM_FB_PANEL_FG;    /* the bar: index 0 on 3 */
            uint8_t bg = (attr == AM_FB_PANEL_ATTR_BAR) ? AM_FB_PANEL_BAR : AM_FB_PANEL_BG;
            for (k = 0u; k < AM_FB_PANEL_CELL_W; k++) {
                d[AM_FB_PANEL_PAD + c * AM_FB_PANEL_CELL_W + k] = ((bits >> (7u - k)) & 1u) ? fg : bg;   /* bit 7 is the leftmost column */
            }
        }
    }
    if (r == AM_FB_PANEL_ROWS - 1u) {
        fb_panel_frame_rows(buf, AM_FB_PANEL_TEXT_IDX0 + AM_FB_PANEL_ROWS * AM_FB_PANEL_ROWPX, 0u, AM_FB_PANEL_MARGIN / 2u);
        fb_panel_frame_rows(buf, AM_FB_PANEL_IDX_H - AM_FB_PANEL_BORDER / 2u, AM_FB_PANEL_BORDER / 2u, 0u);
    }
}
#endif /* AM_EXT_DRIVES */

/* R0564 (spec 6.5): see am_fb_rpi4.h. */
unsigned am_fb_panel_render(am_fb_panel_t *p)
{
    unsigned b, r, drawn = 0u;
    uint16_t m;

    if (p == NULL) {
        return 0u;
    }
    b = p->back & 1u;
    m = p->stale[b];
    for (r = 0u; r < AM_FB_PANEL_ROWS; r++) {
        if ((m >> r) & 1u) {
            fb_panel_draw_row(p, b, r);
            drawn++;
        }
    }
    p->stale[b] = 0u;
    if (drawn != 0u) {
        p->rseq++;
    }
    return drawn;
}

/* R0564 (spec 6.5): see am_fb_rpi4.h. */
void am_fb_panel_show(am_fb_panel_t *p)
{
    unsigned r, c;

    if (p == NULL) {
        return;
    }
    for (r = 0u; r < AM_FB_PANEL_ROWS; r++) {
        for (c = 0u; c < AM_FB_PANEL_COLS; c++) {
            p->cell[r][c] = ' ';
        }
        p->attr[r] = 0u;
#ifdef AM_EXT_DRIVES
        p->span[r][0] = 0u;
        p->span[r][1] = 0u;
#endif
    }
    p->stale[0] = 0xFFFFu;
    p->stale[1] = 0xFFFFu;
    p->want = 1u;
}

/* R0564 (spec revision 3, 6.5 and section 14 item 3): a render drew a new Inserting row. */
void am_fb_panel_mark(am_fb_panel_t *p)
{
    if (p != NULL) {
        p->mark_seq++;
    }
}

void am_fb_panel_hide(am_fb_panel_t *p)
{
    if (p != NULL) {
        p->want = 0u;
    }
}
#endif

/* R0488 (ADR-0058 A2.D2): see am_fb_rpi4.h. Pure bookkeeping. */
void am_fb_rpi4_set_field(am_fb_rpi4_t *fb, unsigned lace, unsigned lof)
{
    if (fb == NULL) {
        return;
    }
    fb->lace = lace & 1u;
    fb->field_parity = (lof & 1u) ? 0u : 1u;   /* the long field (LOF = 1) is the odd field, row parity 0 */
}

/*
 * on_frame: single-buffered, so the buffer boundary is a no-op this
 * release (ADR-0044 D3). Present is continuous scan-out; the field wrap
 * carries no swap. Double-buffering and its swap policy are the pacing
 * release's, decided by its measurement.
 */
static void fb_on_frame(void *ctx)
{
#ifdef AM_CORES_FLIP
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
#else
    (void)ctx;
#endif
#ifdef AM_CORES_FRAME_HASH
    bh_frame_end();   /* R0542 (ADR-0081 D8.4): the flag the stage tests after each step; [BF] is emitted there */
#endif
#ifdef AM_CORES_FLIP
    /*
     * R0546 Gate 3 part B (ADR-0084 D6.1, D6.4; SPEC 6.1): THE FIELD MARKER. The drain calls this immediately after the marker row's on_line,
     * in log order. In the started mode D's after-marker count starts again here (the rows that follow belong to the next field); with the cut
     * (AM_CORES_FLIP_CUT) the hook fc_start installed - main.c's ks_cut: set_field and the cut of D4.3, non-blocking, no machine object - then
     * closes D, so the rows that follow go to a new buffer. No hook exists until fc_start installs it; this function names no machine object.
     */
    if (fb != NULL && fb->fc_on) {
        fb->fc_rows_after_marker[fb->fc.d] = 0u;
    }
#ifdef AM_CORES_FLIP_CUT
    if (fb != NULL && fb->fc_cut_hook != NULL) {
        fb->fc_cut_hook(fb->fc_cut_ctx);
    }
#endif
#endif
}

am_display_sink_t am_fb_rpi4_sink(am_fb_rpi4_t *fb)
{
    am_display_sink_t s;
#ifdef AM_CORES_C0P
    s.on_line = fb_on_line_c0p;   /* R0562: the draw's bracket (specs/core0_probe.md section 4) */
#else
    s.on_line = fb_on_line;
#endif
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
 * Continuous-display coherency for a CONTINUOUSLY PRESENTED display is
 * DECIDED (R0456, ADR-0052 Amendment A1.1): am_fb_rpi4_flip cleans the
 * presented half on every present. This explicit one-shot flush stays
 * the R0436 bands stage's OWN clean - that stage never flips, so this is
 * its only clean (A1.2).
 */
void am_fb_rpi4_flush(const am_fb_rpi4_t *fb)
{
    uintptr_t p;
    uintptr_t end;
    uintptr_t back_off;

    if (fb == NULL || !fb->ready || fb->base == NULL) {
        return;
    }
    /* R0444 (ADR-0052 §1.3): clean the CURRENT back buffer's half only
     * (height * pitch from the back base), not the whole 2x allocation -
     * the front half is already in RAM and being scanned out. */
    back_off = fb->double_buffered
             ? (uintptr_t)(fb->back_parity & 1u) * (uintptr_t)fb->height
               * (uintptr_t)fb->pitch
             : 0u;
    p = (uintptr_t)fb->base + back_off;
    end = p + (uintptr_t)fb->height * (uintptr_t)fb->pitch;
    __asm__ volatile("dsb sy" ::: "memory");
    for (; p < end; p += 64u) {
        __asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

/*
 * R0444 (ADR-0052 D2), extended by R0456 (ADR-0052 Amendment A1.1):
 * present the field. FIRST, before any early return, clean the `parity`
 * half (the one buffer in the single-buffer fallback) out of the ARM
 * D-cache to RAM - keyed on the `parity` ARGUMENT, never on
 * fb->back_parity, so every caller is correct by construction. Records
 * the presented parity in fb->last_flip_parity either way (so the next
 * gov_prime in main.c starts drawing into the OTHER half - A1.1's
 * field-after-prime fix).
 *
 * THEN, and only when double-buffered, posts one "set virtual offset"
 * mailbox request (tag 0x00048009) moving the GPU's scan-out origin to
 * y = parity * height within the 2x-height virtual framebuffer - the ARM
 * still copies no PIXEL data (the D2 zero-copy property survives; the
 * clean is cache maintenance, not a frame copy), but the flip is no
 * longer an O(1) present - its cost is measured (A1.3). The granted
 * offset is read back (the firmware doc requires the response be
 * checked; whether the flip actually pages the scan-out, and whether the
 * granted geometry allowed the 2x virtual height, are the D4(a) bring-up
 * VERIFY). When the firmware refused 2x (single-buffer fallback) the
 * clean still runs but no mailbox message is posted.
 */
void am_fb_rpi4_flip(am_fb_rpi4_t *fb, unsigned parity)
{
    uintptr_t back_off;

    if (fb == NULL || !fb->ready) {
        return;
    }
    parity &= 1u;

    back_off = fb->double_buffered
             ? (uintptr_t)parity * (uintptr_t)fb->height * (uintptr_t)fb->pitch
             : 0u;
    /* R0581 (ADR-0058 A6.D4, amending ADR-0052 A1.x "height x pitch"; spec FH-3.5): the rows any sink can write - 568 on the tall frame, height on the 512 frames */
    fb_clean_lines((uintptr_t)fb->base + back_off,
                   (uintptr_t)am_fb_rpi4_clean_rows(fb) * (uintptr_t)fb->pitch);

    if (!fb->double_buffered) {
        fb->last_flip_parity = parity;   /* SINGLE-BUFFER FALLBACK (D2 alt B):
                                           * record it, but no mailbox traffic. */
        return;
    }

    fb_post_virt_offset(fb, parity);   /* also sets fb->last_flip_parity */
}


#ifdef AMINDS_KICKSTART
/*
 * R0592 (ADR-0097 D6, KS-8.3; RATIFIED by Francesco 2026-12-15): THE STOP SCREEN - the Aminds logo and the refusal's lines, drawn by the pure unit
 * am_stop_screen.c into the half the machine's first fields would not yet use, then presented through the one present path this unit owns. Called
 * once, before any machine exists (so the flip core is never started and nothing else writes the framebuffer): it reads width, height, pitch and
 * the grant from `fb` AS GRANTED. DOUBLE-BUFFERED grant (every rung, the flip-core grants included: buffers 0 and 1 of the N): draw into
 * p = fb->back_parity and present with am_fb_rpi4_flip(fb, p) - it cleans that half out of the D-cache FIRST, then moves the scan-out to
 * y = p * height. SINGLE-BUFFER fallback: draw into the one buffer and am_fb_rpi4_flush it - no mailbox traffic. No-op if `fb` is not ready.
 */
void am_fb_rpi4_stop_screen(am_fb_rpi4_t *fb, const char *const *lines, const uint8_t *line_accent, unsigned nlines)
{
    unsigned p;

    if (fb == NULL || !fb->ready) {
        return;
    }
    p = fb->double_buffered ? (fb->back_parity & 1u) : 0u;
    am_stop_screen_render(fb->base, fb->pitch, fb->width, fb->height, p, lines, line_accent, nlines);
    if (fb->double_buffered) {
        am_fb_rpi4_flip(fb, p);
    } else {
        am_fb_rpi4_flush(fb);
    }
}
#endif /* AMINDS_KICKSTART */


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

/*
 * R0454 (ADR-0056 D1): which DMA channels the firmware leaves to the ARM -
 * the firmware property interface's "Get DMA channels", tag 0x00060001:
 * request length 0, response one u32, "Bits 0-15: DMA channels 0-15 (0=do
 * not use, 1=usable)"; "Caller assumes that the VC has enabled all the
 * usable DMA channels" (releases/R0440_Display_DMA_Line_Copy/docs/sources/
 * firmware_mailbox_property_interface.md; R0440's query_dma_mask on the
 * unmerged branch e6d3fec6, re-written here as a public call).
 *
 * THE ORDERING IS THE CALLER'S (ADR-0056 D1): g_mbox is this driver's ONE
 * message buffer, and am_fb_rpi4_init reads the granted geometry out of it,
 * so main.c calls this once per boot AFTER am_fb_rpi4_init and never
 * concurrently with another message. Returns 1 and the mask on success, 0
 * on a mailbox failure (the caller then passes 0: no channel, polled audio).
 */
#define TAG_GET_DMA_CHANNELS 0x00060001u

int am_fb_rpi4_query_dma_mask(uint32_t *out_mask)
{
    uint32_t i;
    uint32_t mask_idx;

    i = mbox_begin();
    g_mbox[i++] = TAG_GET_DMA_CHANNELS;
    g_mbox[i++] = 4u;   /* value buffer: one u32 (request length 0) */
    g_mbox[i++] = 0u;   /* request/response indicator               */
    mask_idx = i;
    g_mbox[i++] = 0u;   /* the mask, written back here              */
    if (!mbox_post(i)) {
        return 0;
    }
    if (out_mask != NULL) {
        *out_mask = g_mbox[mask_idx];
    }
    return 1;
}

/*
 * R0463 (ADR-0059 D2, D7.3, D7.4; spec §3.1, §5.1 I-SD16) - THE STORAGE
 * PATH'S MAILBOX READ-BACKS, exported from this file for the reason D2 gives:
 * g_mbox is this driver's ONE message buffer, so every mailbox message in the
 * image is posted from here and ordered by the caller. The EMMC2 block device
 * makes no mailbox call of its own (spec §1.1) - the stage reads the base
 * clock here and hands it in.
 *
 * Tags and buffer shapes are transcribed from the firmware property-interface
 * documentation (releases/R0440_Display_DMA_Line_Copy/docs/sources/
 * firmware_mailbox_property_interface.md), which is also where R0440 and
 * R0454 took theirs:
 *   - 0x00000001 "Get firmware revision": request length 0, response 4,
 *     "u32: firmware revision";
 *   - 0x00020001 "Get power state": request 4 "u32: device id", response 8
 *     "u32: device id / u32: state", "Bit 0: 0=off, 1=on; Bit 1: 0=device
 *     exists, 1=device does not exist";
 *   - 0x00030002 "Get clock rate": request 4 "u32: clock id", response 8
 *     "u32: clock id / u32: rate (in Hz)", "A rate of 0 is returned if the
 *     clock does not exist";
 *   - 0x00030047 "Get clock rate measured": the same shape, "the true/actual
 *     clock rate (instead of the last requested value ...) which respects
 *     clamping, throttling and clock divider limitations".
 *
 * The value buffer is sized to the LARGER of the request and the response, as
 * the property framing requires.
 */
#define TAG_GET_FIRMWARE_REVISION  0x00000001u
#define TAG_GET_POWER_STATE        0x00020001u
#define TAG_GET_CLOCK_RATE         0x00030002u
#define TAG_GET_CLOCK_RATE_MEASURED 0x00030047u

int am_fb_rpi4_query_firmware_revision(uint32_t *out_revision)
{
    uint32_t i;
    uint32_t rev_idx;

    i = mbox_begin();
    g_mbox[i++] = TAG_GET_FIRMWARE_REVISION;
    g_mbox[i++] = 4u;   /* value buffer: one u32 out (request length 0) */
    g_mbox[i++] = 0u;   /* request/response indicator                   */
    rev_idx = i;
    g_mbox[i++] = 0u;   /* the revision, written back here              */
    if (!mbox_post(i)) {
        return 0;
    }
    if (out_revision != NULL) {
        *out_revision = g_mbox[rev_idx];
    }
    return 1;
}
#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 9): the probe or the USB host (usb0_prop) */
/*
 * R0567 (ADR-0089 D6.3, D6.7; RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"; spec 5.2): THE PROBE'S PROPERTY CALL.
 * One tag with a 4-byte value buffer, built from mbox_begin() and posted with mbox_post's framing (g_mbox[0] = size, the end tag):
 * [0x1C, 0, tag, 4, req_word, value_in, 0]. mbox_post reports only success or failure, which would hide the bit the probe must print
 * (the tag's response bit, E2), so words 1, 4 and 5 are copied out whatever mbox_call reported. The transport's refusal after the
 * handover is tested here first (in the flip image mbox_call refuses too, with its one WARNING line): 0 = refused, nothing posted. The
 * probe runs before the handover (tests/check_flip_mbox.sh M9 (c), (d)), so it is never refused there.
 */
int am_fb_rpi4_probe_property(uint32_t tag, uint32_t req_word, uint32_t value_in,
                              uint32_t *out_code, uint32_t *out_tag_word, uint32_t *out_value)
{
    uint32_t i;

#ifdef AM_CORES_FLIP
    if (g_fb_mbox_closed) {
        return 0;
    }
#endif
    i = mbox_begin();
    g_mbox[i++] = tag;
    g_mbox[i++] = 4u;          /* the value buffer: one u32 */
    g_mbox[i++] = req_word;    /* the tag's third word: 0 (form A, every request of this file) or 4 (form B, ADR-0089 D6.2) */
    g_mbox[i++] = value_in;
    (void)mbox_post(i);
    if (out_code != NULL) {
        *out_code = g_mbox[1];
    }
    if (out_tag_word != NULL) {
        *out_tag_word = g_mbox[4];
    }
    if (out_value != NULL) {
        *out_value = g_mbox[5];
    }
    return 1;
}
#endif

/* The three "id in, id and value out" tags above share one shape. */
static int fb_query_id_value(uint32_t tag, uint32_t id, uint32_t *out_value)
{
    uint32_t i;
    uint32_t val_idx;

    i = mbox_begin();
    g_mbox[i++] = tag;
    g_mbox[i++] = 8u;   /* value buffer: max(request 4, response 8) */
    g_mbox[i++] = 0u;   /* request/response indicator               */
    g_mbox[i++] = id;   /* device or clock id in; echoed back here   */
    val_idx = i;
    g_mbox[i++] = 0u;   /* the state or the rate, written back here  */
    if (!mbox_post(i)) {
        return 0;
    }
    if (out_value != NULL) {
        *out_value = g_mbox[val_idx];
    }
    return 1;
}

int am_fb_rpi4_query_power_state(uint32_t device_id, uint32_t *out_state)
{
    return fb_query_id_value(TAG_GET_POWER_STATE, device_id, out_state);
}

int am_fb_rpi4_query_clock_rate(uint32_t clock_id, uint32_t *out_hz)
{
    return fb_query_id_value(TAG_GET_CLOCK_RATE, clock_id, out_hz);
}

int am_fb_rpi4_query_clock_rate_measured(uint32_t clock_id, uint32_t *out_hz)
{
    return fb_query_id_value(TAG_GET_CLOCK_RATE_MEASURED, clock_id, out_hz);
}

#ifdef AM_CORES_FLIP
/*
 * R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.2, D4.3, D4.7; SPEC 3.3, 6.1; Gate 2 attempt 5 C-B5): THE FLIP CORE'S
 * ACCESSORS (contracts: am_fb_rpi4.h). None touches the mailbox.
 *
 * Why am_fb_rpi4_fc_shown's fallback 0 is safe (C-B5, verified from the code): in a flip-core image every "set virtual offset" core 0 posts
 * before fc_start is am_fb_rpi4_init's own y = 0 post (this file, above: "fb_post_virt_offset(fb, 0u)"): main.c calls am_fb_rpi4_init in the
 * short path and again at the Kickstart stage (main.c, the #else branch of #ifdef AMINDS_BRINGUP_STAGES and the #ifdef AMINDS_KICKSTART stage),
 * the R-PO measurement stages that flip parity 1 are compiled out of the Kickstart image (the #else of that #ifdef AMINDS_KICKSTART), the
 * bring-up stages are refused with the flip core (refusal (16)), and gov_present_gated - the run's flip - runs only on a field, after
 * ks_on_start, where fc_start runs. So the only index any post before fc_start ever requested is 0: when the echo of that post was not a
 * success, 0 is still the last index requested and the screen's buffer if the firmware took anything; the "last successfully echoed index"
 * C-B5 asks for as the fallback is therefore 0 too.
 */
uint32_t am_fb_rpi4_fc_shown(const am_fb_rpi4_t *fb)
{
    uint32_t idx;

    if (fb == NULL || fb->height == 0u || fb->flip_resp != MBOX_CODE_RESP_SUCCESS) {
        return 0u;
    }
    if (fb->flip_yoff % fb->height != 0u) {
        return 0u;                        /* not a whole buffer: not an offset this driver posts */
    }
    idx = fb->flip_yoff / fb->height;
    return (idx < fb->fc_nbuf) ? idx : 0u;
}

void am_fb_rpi4_fc_start(am_fb_rpi4_t *fb, uint32_t shown)
{
    uint32_t d = 0u;
    uint32_t b;

    if (fb == NULL) {
        return;
    }
    while (d == shown) {
        d++;                              /* the lowest index other than the one on the screen (SPEC 3.3) */
    }
    fb->fc.head = 0u;
    fb->fc.d = d;
    fb->fc.nclosing = 0u;
    fb->fc.nbuf = fb->fc_nbuf;
    fb->fc.cdrop = 0u;
    fb->fc.fcut = 0u;
    for (b = 0u; b < FC_MAXBUF; b++) {
        fb->fc_rows_after_marker[b] = 0u;   /* R0546 part B (D6.4): the not-started mode counted nothing */
    }
    fb->fc_mix = 0u;
    fb->fc_on = 1;
}

/* R0582 (ADR-0084 Amendment A-4, CC-7.1 [r2, N-2]): the clean's line, for fc_start's filling of ctl.clean_stride (g_clean_stride is static here) */
uint32_t am_fb_rpi4_clean_stride(void)
{
    return g_clean_stride;
}

void am_fb_rpi4_fc_publish_closing(am_fb_rpi4_t *fb, fc_pub_t *P)
{
    uint32_t i;
    uint64_t stamp;

    if (fb == NULL || !fb->ready || fb->fc.nclosing == 0u) {
        return;
    }
    for (i = 0u; i < fb->fc.nclosing; i++) {
        if (fb->fc_rows_after_marker[fb->fc.closing[i]] != 0u) {
            fb->fc_mix++;                 /* R0546 part B (D6.4): a published frame holding rows of the field after its marker (T2) */
        }
    }
    /* R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md CC-3.1, CC-9.5): THE
     * PUBLICATION CLEANS NOTHING - the flip worker on core 2 cleans the newest publication's rows (R0581's range, carried in ctl.clean_len) before it
     * posts it; the cut-off recipe's hooked fb_clean_lines, the cut-on one's fb_clean_lines_nohook and the probe's C0P_CLEAN bracket are gone (the slot
     * stays in the enum and prints 0). ONE dsb sy is KEPT before the stamp: not needed by the protocol (the release-store of head orders every earlier
     * access, B2.6.10), but cheap (one barrier a field) and it keeps the stamp's meaning "after core 0's pixel stores are complete" (CC-3.1, Gate 2 round 1
     * N-10). fage and fph are NOT comparable with R0580's and R0581's captures: the stamp is now about one clean earlier than the clean's end. */
    __asm__ volatile("dsb sy" ::: "memory");   /* R0582 (A-4.D1): core 0's pixel stores complete before the stamp */
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(stamp) :: "memory");   /* after the dsb sy above (R0582; was: after fb_clean_lines' terminal dsb sy, D4.7) */
    fc0_publish(&fb->fc, P, stamp);
}

#ifdef AM_CORES_FLIP_CUT
void am_fb_rpi4_set_cut_hook(am_fb_rpi4_t *fb, void (*fn)(void *), void *ctx)
{
    if (fb == NULL) {
        return;
    }
    fb->fc_cut_ctx = ctx;
    fb->fc_cut_hook = fn;
}
#endif
#endif
