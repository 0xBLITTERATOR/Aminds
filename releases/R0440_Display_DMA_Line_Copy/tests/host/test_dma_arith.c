/*
 * test_dma_arith.c - R0440 (ADR-0048) Gate 3 acceptance test, HOST SIDE.
 *
 * WHY THIS FILE EXISTS. The DMA line copy's only runtime is the board, and
 * the board is Francesco's alone (Manifest §34.5). `specs/dma_line_copy.md`
 * §4 states that a host unit test of the control-block arithmetic "is not
 * owed" because the CB is four constants and two per-line words. That is a
 * statement about how SMALL the arithmetic is, not that it is unowed
 * evidence: the same arithmetic decides whether the engine reads the right
 * bytes and writes them over the right framebuffer row, and a wrong DEST_AD
 * on the board is a corrupted 1 GB window, not a failed assertion. This test
 * is therefore ADDITIVE host evidence, wired into `verify` through
 * tools/check_rpi4_driver_syntax.sh (the file ADR-0048 D6 already lists).
 *
 * HOW IT WORKS, with no hardware. It compiles the two shipped drivers as ONE
 * translation unit with the DMA driver's peripheral window redirected at a
 * plain .bss array (AM_DMA_RPI4_PERIPHERAL_BASE, the driver's one testability
 * hook - the cross build never defines it, so the shipped image carries the
 * datasheet's 0xFE007000 and nothing else). Every "register" the driver
 * writes is then a word in that array, and the test reads back exactly the
 * words the silicon would latch. The framebuffer base used below is the
 * SYNTHETIC 0x3EADD000 the board actually granted (research_gate0.md,
 * ADR-0048 D2) - `fb_on_line` never dereferences fb->base on the DMA path
 * (that is the whole point of the release), so a synthetic base is safe and
 * makes every expected address a hand-computable constant.
 *
 * WHAT IT PROVES (assertions, in order below):
 *   1. the control blocks and the staging buffers are 64-byte aligned and
 *      share no cache line (ADR-0048 D1);
 *   2. TI == 0x00000330 exactly, derived from the datasheet's bit positions;
 *   3. the channel choice from the firmware's mask (0x7FFF -> 0, 0x7FFE -> 1,
 *      0x0080 -> none) - the lowest FULL channel, Lite channels excluded;
 *   4. the below-1 GB check (F-DM15) rejects a range whose last byte is
 *      0x40000000 and accepts one ending at 0x3FFFFFFF, on both ranges;
 *   5. ENABLE is a READ-MODIFY-WRITE: PAGE/PAGELITE and the other channels'
 *      enable bits survive it (ADR-0048 D2 - "Disabling whilst the DMA is
 *      operating will be fatal");
 *   6. CS.RESET and the DEBUG W1C error clear are actually issued at init,
 *      and the whole init is idempotent (it runs twice in the shipped image);
 *   7. per line: TXFR_LEN == n * 4 with n = min(units, width,
 *      AM_FB_RPI4_REQ_WIDTH), DEST_AD == the legacy bus address of
 *      base + vpos * pitch, SOURCE_AD == the staging buffer's, the CS write
 *      == ACTIVE|END|INT == 0x00000007, and the ping-pong alternates;
 *   8. the ADR-0044 D5 colour mapping is unchanged by the staging detour;
 *   9. the two spellings of the legacy-address transform (am_dma_rpi4.h's
 *      AM_DMA_RPI4_BUS and am_fb_rpi4.c's ARM_TO_VC_BUS) agree - the
 *      anti-drift guard for the one formula this release duplicates.
 *
 * WHAT IT CANNOT PROVE, stated rather than implied (§6.4):
 *   - the BUSY/timeout path of am_dma_rpi4_wait_idle. Its bound is the ARM
 *     generic timer, and CNTFRQ_EL0/CNTPCT_EL0 trap at EL0 under this host's
 *     kernel (measured: SIGILL), so the test exercises only the idle path -
 *     which is the expected one on the board. The timeout path's evidence is
 *     the `timeouts` counter printed on the target (ADR-0048 D4 item 4).
 *   - that a `dc cvac` to the Point of Coherency is sufficient for THIS bus
 *     master. That is ADR-0048 D4's VERIFY and the bands capture's job; no
 *     host program can answer it.
 *   - that the firmware grants a channel at all, that 0xC000_0000 is the
 *     alias this engine wants, or any timing. All three are the board's.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

/*
 * The fake peripheral window. The DMA controller occupies
 * PERIPHERAL_BASE + 0x7000 .. + 0x7FF0 (channel 0..14 at 0x100 each, then
 * INT_STATUS 0xFE0 and ENABLE 0xFF0), so 32 KiB covers it with room to
 * spare. 64-byte aligned so the driver's word accesses are naturally
 * aligned, exactly as MMIO would be.
 */
static uint8_t g_periph[0x8000] __attribute__((aligned(64)));
#define AM_DMA_RPI4_PERIPHERAL_BASE ((uintptr_t)g_periph)

#include "am_dma_rpi4.c"
#include "am_fb_rpi4.c"

/* ------------------------------------------------------------------ */

static int g_pass;
static int g_fail;

static void check(int cond, const char *what)
{
    if (cond) {
        g_pass++;
        printf("  [PASS] %s\n", what);
    } else {
        g_fail++;
        printf("  [FAIL] %s\n", what);
    }
}

static void check_u32(uint32_t got, uint32_t want, const char *what)
{
    if (got == want) {
        g_pass++;
        printf("  [PASS] %s = 0x%08lX\n", what, (unsigned long)got);
    } else {
        g_fail++;
        printf("  [FAIL] %s = 0x%08lX, want 0x%08lX\n", what,
               (unsigned long)got, (unsigned long)want);
    }
}

/* The fake register file, read the way the engine would. */
static uint32_t reg(uint32_t off)
{
    return *(volatile uint32_t *)(uintptr_t)(AM_DMA_RPI4_PERIPHERAL_BASE
                                             + 0x7000u + off);
}

static void set_reg(uint32_t off, uint32_t v)
{
    *(volatile uint32_t *)(uintptr_t)(AM_DMA_RPI4_PERIPHERAL_BASE
                                      + 0x7000u + off) = v;
}

static void clear_periph(void)
{
    size_t i;

    for (i = 0u; i < sizeof g_periph; i++) {
        g_periph[i] = 0u;
    }
}

/*
 * The board's own numbers (research_gate0.md; the R0436 capture): the granted
 * framebuffer at 0x3EADD000, pitch 3,648 = 912 x 4, 313 rows.
 */
#define FB_BASE_ADDR  0x3EADD000u
#define FB_PITCH      3648u
#define FB_HEIGHT     313u
#define FB_WIDTH      912u

static am_fb_rpi4_t g_test_fb;
static am_display_line_t g_test_line;
static uint16_t g_test_colour[AM_FB_RPI4_REQ_WIDTH + 8u];

static void fb_setup(void)
{
    size_t i;

    for (i = 0u; i < sizeof g_test_fb; i++) {
        ((uint8_t *)&g_test_fb)[i] = 0u;
    }
    g_test_fb.base = (volatile uint32_t *)(uintptr_t)FB_BASE_ADDR;
    g_test_fb.pitch = FB_PITCH;
    g_test_fb.width = FB_WIDTH;
    g_test_fb.height = FB_HEIGHT;
    g_test_fb.depth = 32u;
    g_test_fb.ready = 1;
    g_test_fb.dma_path = 1;
    g_test_fb.lines_dma = 0u;
    g_next = 0u;
}

/* One published Display-Representation line, as am_bus.c would hand it over. */
static const am_display_line_t *line_of(uint32_t vpos, uint32_t units,
                                        uint16_t first_colour)
{
    uint32_t x;

    for (x = 0u; x < (AM_FB_RPI4_REQ_WIDTH + 8u); x++) {
        g_test_colour[x] = (uint16_t)((first_colour + x) & 0x0FFFu);
    }
    g_test_line.colour = g_test_colour;
    g_test_line.code = NULL;
    g_test_line.sprites = NULL;
    g_test_line.units = (uint16_t)units;
    g_test_line.vpos = (uint16_t)vpos;
    return &g_test_line;
}

int main(void)
{
    am_display_sink_t sink;
    uint32_t enable_before;
    int rc;

    printf("=== R0440 (ADR-0048) DMA line copy - host arithmetic check ===\n");
    printf("The board is the runtime; this proves the arithmetic that reaches"
           " it.\n");

    /* --- 1. alignment and cache-line separation (ADR-0048 D1) --------- */
    check(sizeof(am_dma_cb_t) == 64u,
          "am_dma_cb_t is 64 bytes (8 words + the 256-bit CB alignment"
          " rounded to the Cortex-A72 cache line)");
    check(((uintptr_t)&g_cb[0] % 64u) == 0u, "g_cb[0] is 64-byte aligned");
    check(((uintptr_t)&g_cb[1] % 64u) == 0u, "g_cb[1] is 64-byte aligned");
    check(((uintptr_t)&g_cb[1] - (uintptr_t)&g_cb[0]) >= 64u,
          "the two control blocks share no cache line");
    check(((uintptr_t)&g_stage[0][0] % 64u) == 0u,
          "g_stage[0] is 64-byte aligned");
    check(((uintptr_t)&g_stage[1][0] % 64u) == 0u,
          "g_stage[1] is 64-byte aligned");
    check((AM_FB_RPI4_REQ_WIDTH * 4u) % 64u == 0u,
          "one staging line is a whole number of cache lines (3,648 = 57 x 64)"
          " so no staging line shares a line with its neighbour");

    /* --- 2. TI, from the datasheet's bit positions (F-DM6) ------------ */
    check_u32(AM_DMA_RPI4_TI_SRC_INC | AM_DMA_RPI4_TI_DEST_INC
              | AM_DMA_RPI4_TI_SRC_WIDTH | AM_DMA_RPI4_TI_DEST_WIDTH,
              0x00000330u,
              "TI = SRC_INC(8) | SRC_WIDTH(9) | DEST_INC(4) | DEST_WIDTH(5)");
    check_u32(DMA_CS_ACTIVE | DMA_CS_END | DMA_CS_INT, 0x00000007u,
              "the arm's CS write = ACTIVE(0) | END(1) | INT(2)");
    check_u32(DMA_CS_RESET, 0x80000000u, "CS.RESET is bit 31");
    check_u32(DMA_DEBUG_ERR_MASK, 0x00000007u,
              "the DEBUG W1C error mask = READ_LAST_NOT_SET(0) | FIFO_ERROR(1)"
              " | READ_ERROR(2)");

    /* --- 3. the channel choice from the firmware's mask (F-DM10) ------ */
    {
        am_dma_rpi4_t d;

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x7FFFu, 0x1000u, 0x1FFFu,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == 0 && d.channel == 0,
              "mask 0x7FFF -> channel 0 (the lowest full channel, and the one"
              " with the 128-bit read FIFO)");

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x7FFEu, 0x1000u, 0x1FFFu,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == 0 && d.channel == 1,
              "mask 0x7FFE -> channel 1 (channel 0 not offered)");

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x0080u, 0x1000u, 0x1FFFu,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == -1 && d.channel == -1,
              "mask 0x0080 -> none: bit 7 is a LITE channel and is not a full"
              " channel (mask & 0x7F == 0) -> the direct-draw fallback");

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x0000u, 0x1000u, 0x1FFFu,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == -1 && d.channel == -1, "mask 0x0000 -> none");
    }

    /* --- 4. the below-1 GB check on both ranges (F-DM15) -------------- */
    {
        am_dma_rpi4_t d;

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x7FFFu, 0x1000u, 0x1FFFu,
                              0x3FFF0000u, 0x3FFFFFFFu);
        check(rc == 0 && d.range_ok == 1 && d.channel == 0,
              "a framebuffer range whose LAST byte is 0x3FFFFFFF is accepted");

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x7FFFu, 0x1000u, 0x1FFFu,
                              0x3FFF0000u, 0x40000000u);
        check(rc == -1 && d.range_ok == 0 && d.channel == -1,
              "a framebuffer range whose LAST byte is 0x40000000 is REJECTED"
              " (the 30-bit engines' PAGE window would alias, not fault)");

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x7FFFu, 0x3FFFF000u, 0x40000000u,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == -1 && d.range_ok == 0 && d.channel == -1,
              "the STAGING range is checked too, by the same rule");

        clear_periph();
        rc = am_dma_rpi4_init(&d, 0x7FFFu, 0x3FFFF000u, 0x3FFFFFFFu,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == 0 && d.range_ok == 1,
              "both ranges below 1 GB -> accepted");
        check_u32(d.bus_stage, 0xFFFFF000u,
                  "the staging block's legacy bus address is recorded");
        check_u32(d.bus_fb, 0xFEADD000u,
                  "the framebuffer's legacy bus address is recorded"
                  " (0x3EADD000 | 0xC0000000)");
    }

    /* --- 5/6. ENABLE read-modify-write, CS.RESET, the DEBUG clear ----- */
    {
        am_dma_rpi4_t d;

        clear_periph();
        /* PAGE = 1, PAGELITE = 2 and every other channel already enabled:
         * exactly the bits a blind ENABLE write would destroy. */
        enable_before = 0x2100FFFEu;
        set_reg(0xFF0u, enable_before);
        rc = am_dma_rpi4_init(&d, 0x7FFFu, 0x1000u, 0x1FFFu,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == 0, "init with a pre-populated ENABLE succeeds");
        check_u32(reg(0xFF0u), enable_before | 1u,
                  "ENABLE is read-modify-written: PAGE, PAGELITE and the other"
                  " channels' bits survive, channel 0's bit is set");
        check_u32(reg(0x00u), DMA_CS_RESET,
                  "CS.RESET was written to the chosen channel");
        check_u32(reg(0x20u), DMA_DEBUG_ERR_MASK,
                  "the DEBUG error flags were cleared (W1C) once");

        /* Idempotence: am_fb_rpi4_init runs twice in the shipped image. */
        set_reg(0x00u, 0u);
        set_reg(0x20u, 0u);
        rc = am_dma_rpi4_init(&d, 0x7FFFu, 0x1000u, 0x1FFFu,
                              FB_BASE_ADDR,
                              FB_BASE_ADDR + FB_HEIGHT * FB_PITCH - 1u);
        check(rc == 0 && d.channel == 0, "the second init chooses the same"
              " channel (idempotent - the shipped image inits twice)");
        check_u32(reg(0xFF0u), enable_before | 1u,
                  "the second ENABLE read-modify-write changes nothing");
        check_u32(reg(0x00u), DMA_CS_RESET,
                  "the second CS.RESET aborts anything still in flight");
    }

    /* --- 7/8. the per-line control block and the arm ------------------ */
    {
        clear_periph();
        fb_setup();
        rc = am_dma_rpi4_init(&g_test_fb.dma, 0x7FFFu,
                              (uintptr_t)&g_stage[0][0],
                              (uintptr_t)&g_stage[1][AM_FB_RPI4_REQ_WIDTH - 1u],
                              0x10000u, 0x1FFFFu);
        /* The staging block is a host .bss object far above 1 GB, so the
         * range check would refuse it; the test forces the driver past that
         * one board-dependent fact - it is asserted on its own above - and
         * exercises the arithmetic. */
        g_test_fb.dma.channel = 0;
        g_test_fb.dma.range_ok = 1;
        dma_prefill_cbs();
        (void)rc;

        check_u32(g_cb[0].ti, 0x00000330u, "CB0.TI prefilled");
        check_u32(g_cb[1].ti, 0x00000330u, "CB1.TI prefilled");
        check_u32(g_cb[0].stride, 0u, "CB0.STRIDE = 0 (linear mode)");
        check_u32(g_cb[0].nextconbk, 0u,
                  "CB0.NEXTCONBK = 0 (no chain - ACTIVE clears at the end)");
        check_u32(g_cb[0].reserved0 | g_cb[0].reserved1, 0u,
                  "CB0's two reserved words are zero (Table 34)");
        check_u32(g_cb[0].source_ad, AM_DMA_RPI4_BUS(&g_stage[0][0]),
                  "CB0.SOURCE_AD = the legacy bus address of staging buffer 0");
        check_u32(g_cb[1].source_ad, AM_DMA_RPI4_BUS(&g_stage[1][0]),
                  "CB1.SOURCE_AD = the legacy bus address of staging buffer 1");
        check((g_cb[0].source_ad & 0xC0000000u) == 0xC0000000u,
              "SOURCE_AD lies in the 0xC000_0000 legacy RAM window (F-DM9)");

        sink = am_fb_rpi4_sink(&g_test_fb);

        /* Line 5, a full 912-unit line. */
        set_reg(0x04u, 0u);
        set_reg(0x00u, 0u);   /* CS = 0: the channel reads idle */
        sink.on_line(sink.ctx, line_of(5u, 912u, 0x0123u));
        check_u32(g_cb[0].txfr_len, 912u * 4u,
                  "TXFR_LEN = n x 4 = 3,648 bytes for a 912-unit line");
        check_u32(g_cb[0].dest_ad, 0xFEAE1740u,
                  "DEST_AD = bus(0x3EADD000 + 5 x 3648) = bus(0x3EAE1740)");
        check_u32(reg(0x04u), AM_DMA_RPI4_BUS(&g_cb[0]),
                  "CONBLK_AD = the legacy bus address of CB0");
        check_u32(reg(0x00u), 0x00000007u,
                  "CS = ACTIVE | END | INT");
        check(g_test_fb.lines_dma == 1u, "lines_dma counts the armed line");
        check(g_test_fb.dma.stalls == 0u,
              "no stall: the channel read idle on the first poll");
        check(g_test_fb.dma.timeouts == 0u && g_test_fb.dma.errors == 0u,
              "no timeout, no CS.ERROR");
        check_u32(g_stage[0][0], expand_12_to_xrgb8888(0x0123u),
                  "the converted pixel is the ADR-0044 D5 mapping, unchanged");
        check_u32(g_stage[0][0], 0x00332211u,
                  "0x0123 -> R 0x11 in the LOW byte, G 0x22, B 0x33");
        check_u32(g_stage[0][911], expand_12_to_xrgb8888(g_test_colour[911]),
                  "the last converted pixel of the line");

        /* Line 6: the OTHER buffer (ping-pong). */
        set_reg(0x04u, 0u);
        set_reg(0x00u, 0u);
        sink.on_line(sink.ctx, line_of(6u, 912u, 0x0456u));
        check_u32(reg(0x04u), AM_DMA_RPI4_BUS(&g_cb[1]),
                  "the next line arms the OTHER control block (ping-pong)");
        check_u32(g_cb[1].dest_ad, 0xFEAE1740u + FB_PITCH,
                  "DEST_AD advances by exactly one pitch");
        check(g_test_fb.lines_dma == 2u, "two lines armed");
        check_u32(g_stage[1][0], expand_12_to_xrgb8888(0x0456u),
                  "line 6 converted into staging buffer 1");
        check_u32(g_stage[0][0], expand_12_to_xrgb8888(0x0123u),
                  "line 5's staging buffer is untouched while its copy runs");

        /*
         * From here on CS is cleared before every line, which is the fake
         * channel's way of saying "the previous transfer finished". The
         * BUSY branch of am_dma_rpi4_wait_idle cannot be exercised on this
         * host at all: its bound is the ARM generic timer and CNTPCT_EL0 /
         * CNTFRQ_EL0 trap at EL0 under this kernel (measured - the first
         * run of this test SIGILL'd on exactly that instruction, which is
         * itself evidence that the stall path is entered when, and only
         * when, CS.ACTIVE is set). The timeout path's evidence is the
         * target's `timeouts` counter (ADR-0048 D4 item 4).
         */

        /*
         * A granted PITCH WIDER THAN THE ROW. The firmware may align the
         * pitch above width x 4 (R0436's own D4 note: the granted geometry
         * is read back, not assumed), and on the measured board it did not -
         * pitch 3,648 = 912 x 4 exactly - so with that geometry alone a row
         * address computed from `width * 4` instead of `pitch` would be
         * indistinguishable. This case separates them: pitch 4,096, so row 3
         * is at 0x3EADD000 + 3 x 4096 = 0x3EAE0000, while the transfer is
         * still 912 x 4 bytes long.
         */
        {
            uint32_t saved_pitch = g_test_fb.pitch;

            g_test_fb.pitch = 4096u;
            set_reg(0x04u, 0u);
            set_reg(0x00u, 0u);
            g_next = 0u;
            sink.on_line(sink.ctx, line_of(3u, 912u, 0x0777u));
            check_u32(g_cb[0].dest_ad, 0xFEAE0000u,
                      "DEST_AD uses the GRANTED PITCH, not width x 4");
            check_u32(g_cb[0].txfr_len, 912u * 4u,
                      "TXFR_LEN is still the row's own length");
            g_test_fb.pitch = saved_pitch;
            g_next = 0u;
        }

        /* A short line: n = units. */
        set_reg(0x04u, 0u);
        set_reg(0x00u, 0u);
        sink.on_line(sink.ctx, line_of(7u, 100u, 0x0FFFu));
        check_u32(g_cb[0].txfr_len, 400u, "TXFR_LEN = 400 for a 100-unit line");

        /* An over-long line: n is clamped to the granted width AND to the
         * staging buffers' own size (C-8 - the boundary promises no bound). */
        set_reg(0x04u, 0u);
        set_reg(0x00u, 0u);
        sink.on_line(sink.ctx, line_of(8u, 5000u, 0x0000u));
        check_u32(g_cb[1].txfr_len, AM_FB_RPI4_REQ_WIDTH * 4u,
                  "a 5,000-unit line is clamped to the staging buffer's own"
                  " size - .bss is never overrun");

        /*
         * A GRANTED WIDTH WIDER THAN THE STAGING BUFFERS. This is the case
         * condition C-8 is about, and the only one in which the second
         * clamp does any work: the staging buffers are .bss objects sized by
         * AM_FB_RPI4_REQ_WIDTH at link time, so a firmware that grants 1,024
         * columns must NOT produce a 1,024-word conversion. With the granted
         * width equal to the requested one (the measured board) the width
         * clamp alone would hide this - the mutation run for these notes
         * found exactly that gap, which is why this case exists.
         */
        {
            uint32_t saved_width = g_test_fb.width;

            g_test_fb.width = 1024u;
            set_reg(0x04u, 0u);
            set_reg(0x00u, 0u);
            g_next = 0u;
            sink.on_line(sink.ctx, line_of(4u, 1024u, 0x0888u));
            check_u32(g_cb[0].txfr_len, AM_FB_RPI4_REQ_WIDTH * 4u,
                      "a granted width of 1,024 is clamped to the staging"
                      " buffers' own 912 - .bss is not overrun (C-8)");
            g_test_fb.width = saved_width;
            g_next = 0u;
        }

        /* The guards. */
        {
            uint32_t before = g_test_fb.lines_dma;

            set_reg(0x04u, 0xDEADBEEFu);
            set_reg(0x00u, 0u);
            sink.on_line(sink.ctx, line_of(FB_HEIGHT, 912u, 0x0111u));
            check(g_test_fb.lines_dma == before
                  && reg(0x04u) == 0xDEADBEEFu,
                  "a line below the granted height is dropped, nothing armed");
            sink.on_line(sink.ctx, line_of(9u, 0u, 0x0111u));
            check(g_test_fb.lines_dma == before
                  && reg(0x04u) == 0xDEADBEEFu,
                  "a zero-length line is dropped, nothing armed (F-DM7)");
            sink.on_line(sink.ctx, NULL);
            sink.on_line(NULL, line_of(9u, 912u, 0x0111u));
            check(g_test_fb.lines_dma == before
                  && reg(0x04u) == 0xDEADBEEFu,
                  "a NULL line and a NULL context are dropped");
        }

        /* The fallback: with dma_path 0 the sink is R0436's direct draw, and
         * it must NOT touch the channel. Drawn into a real host buffer. */
        {
            static uint32_t fake_fb[4u * FB_WIDTH];
            uint32_t before = g_test_fb.lines_dma;

            g_test_fb.dma_path = 0;
            g_test_fb.base = fake_fb;
            g_test_fb.height = 4u;
            set_reg(0x04u, 0xDEADBEEFu);
            sink.on_line(sink.ctx, line_of(2u, 912u, 0x0F00u));
            check(reg(0x04u) == 0xDEADBEEFu
                  && g_test_fb.lines_dma == before,
                  "on the fallback path nothing is armed and no counter moves");
            check_u32(fake_fb[2u * (FB_PITCH / 4u)],
                      expand_12_to_xrgb8888(0x0F00u),
                      "the fallback draws the pixel straight into the"
                      " framebuffer row, unchanged from R0436");
        }
    }

    /* --- 8b. the staging block's extent, whatever the linker did ------ */
    {
        uintptr_t first = 0u;
        uintptr_t last = 0u;
        uintptr_t cb_lo = (uintptr_t)&g_cb[0];
        uintptr_t cb_hi = (uintptr_t)&g_cb[1] + sizeof g_cb[1] - 1u;
        uintptr_t st_lo = (uintptr_t)&g_stage[0][0];
        uintptr_t st_hi = (uintptr_t)&g_stage[1][0] + sizeof g_stage[1] - 1u;

        staging_block_extent(&first, &last);
        check(first <= cb_lo && first <= st_lo && last >= cb_hi
              && last >= st_hi && first < last,
              "the staging block's extent covers BOTH the control blocks and"
              " the staging buffers");

        /*
         * And the property the addresses alone cannot show: the union does
         * not care which range comes first. On THIS host the linker places
         * g_stage below g_cb, so an implementation that simply took
         * (g_stage's first, g_cb's last) would pass the check above - and
         * would be inverted in the cross image, where g_cb comes SEVEN PAGES
         * FIRST. That is the defect this pair of assertions exists for; it
         * was found by reading the linked image, not by the check.
         */
        range_union(100u, 199u, 300u, 399u, &first, &last);
        check(first == 100u && last == 399u,
              "range_union(a, b) with a first -> the whole span");
        range_union(300u, 399u, 100u, 199u, &first, &last);
        check(first == 100u && last == 399u,
              "range_union(b, a) with b first -> the SAME span: the union is"
              " order-independent, so the .bss link order cannot invert it");
    }

    /* --- 9. the anti-drift guard on the one duplicated formula -------- */
    {
        static const uintptr_t k_samples[5] = {
            0x00000000u, 0x00008000u, 0x3EADD000u, 0x3FFFFFFFu, 0x12345678u
        };
        int i;
        int agree = 1;

        for (i = 0; i < 5; i++) {
            if (AM_DMA_RPI4_BUS(k_samples[i])
                != ARM_TO_VC_BUS(k_samples[i])) {
                agree = 0;
            }
        }
        check(agree,
              "am_dma_rpi4.h's AM_DMA_RPI4_BUS and am_fb_rpi4.c's"
              " ARM_TO_VC_BUS are the same transform (§1.2.4)");
        check_u32(AM_DMA_RPI4_BUS(0x3EADD000u), 0xFEADD000u,
                  "the board's own framebuffer base through the transform");
    }

    /* --- the counters reset per run (ADR-0048 D4 item 4) -------------- */
    {
        g_test_fb.dma.stalls = 7u;
        g_test_fb.dma.timeouts = 8u;
        g_test_fb.dma.errors = 9u;
        am_dma_rpi4_reset_counters(&g_test_fb.dma);
        check(g_test_fb.dma.stalls == 0u && g_test_fb.dma.timeouts == 0u
              && g_test_fb.dma.errors == 0u,
              "am_dma_rpi4_reset_counters zeroes stalls, timeouts and errors");
    }

    /* The tally is worded WITHOUT the [FAIL] token on purpose: `verify` is
     * read by counting [PASS] and [FAIL] lines, and a summary line carrying
     * the second one would report a failure that did not happen. */
    printf("  ---- %d checks passed, %d failed ----\n", g_pass, g_fail);
    if (g_fail == 0) {
        printf("  [PASS] R0440 host arithmetic check: the control block, the"
               " channel choice,\n         the 1 GB bound and the per-line"
               " addresses are as ADR-0048 specifies.\n");
        return 0;
    }
    printf("  [FAIL] R0440 host arithmetic check\n");
    return 1;
}
