/*
 * am_dma_rpi4.c - R0440 (ADR-0048 D1/D2): the BCM2711 DMA channel that
 * copies one converted scan line into the VideoCore framebuffer, so that
 * Core 0 stops paying for the framebuffer's DRAM working set.
 *
 * SOURCES (No Magic, §7.2; No Fabricated Knowledge, §6.4): every register
 * offset, bit and address below is the "BCM2711 ARM Peripherals" datasheet's
 * chapter 4 ("DMA Controller") and §1.2.4, as extracted and stored in
 * releases/R0440_Display_DMA_Line_Copy/docs/sources/, and carries the Gate 0
 * finding (F-DMn, that release's docs/research_gate0.md) it comes from. The
 * cache-maintenance idioms (`dc cvac` by virtual address to the Point of
 * Coherency, the 64-byte line stride, `dsb sy`) are the Arm Architecture
 * Reference Manual's (DDI 0487, §4.3.1 as amended 2026-08-25, cited by
 * mmu.c) and are used exactly as R0436 used - and VERIFIED on the board -
 * them in am_fb_rpi4_flush.
 *
 * NOT HARDWARE-VALIDATED (§34.5). See am_dma_rpi4.h's header for what the
 * board must confirm; the arithmetic below is proven host-side by this
 * release's tests/host/test_dma_arith.c, inside `verify`.
 */
#include "am_dma_rpi4.h"
#include <stddef.h>

/*
 * The peripheral window. The shipped cross build never defines this macro
 * and therefore compiles the datasheet's own address; it exists so that the
 * host arithmetic check can point the driver at a plain .bss array and read
 * back the exact words the silicon would latch (the alternative - no host
 * evidence at all for a driver whose only runtime is Francesco's board -
 * was judged worse). No other behaviour depends on it.
 */
#ifndef AM_DMA_RPI4_PERIPHERAL_BASE
/* BCM2711 low-peripheral mode: legacy 0x7Enn_nnnn is ARM 0xFEnn_nnnn
 * (datasheet §1.2.4, F-DM9) - the same 0xFE000000 uart0.c, am_fb_rpi4.c and
 * am_audio_rpi4.c already derive their windows from. */
#define AM_DMA_RPI4_PERIPHERAL_BASE 0xFE000000u
#endif

/* The controller: legacy 0x7e007000 -> ARM 0xFE007000 (Table 33, F-DM2). */
#define DMA_BASE       (AM_DMA_RPI4_PERIPHERAL_BASE + 0x7000u)
/* "DMA Channel 0 is located at the address of 0x7e007000, Channel 1 at
 * 0x7e007100 ... adjacent DMA Channels are offset by 0x100" (F-DM2).
 * Channel 15 lives elsewhere and is the VPU's; this driver uses 0-6. */
#define DMA_CH_STRIDE  0x100u
/*
 * The two global registers at the top of the map (Table 33, F-DM8).
 * INT_STATUS is defined for the completeness of the register map and is
 * deliberately NOT read: the DMA IRQ is masked at the interrupt controller
 * and the diagnostic line prints DEBUG and CS instead (ADR-0048 D4 item 2),
 * which are the channel's own error record. Stated, so that an unused
 * address is not left looking like an oversight (§7.2).
 */
#define DMA_INT_STATUS (DMA_BASE + 0xFE0u)
#define DMA_ENABLE     (DMA_BASE + 0xFF0u)   /* "Global enable bits ..."     */

/* Per-channel register offsets (F-DM4). Only CS, CONBLK_AD and DEBUG are
 * writable; TI/SOURCE_AD/DEST_AD/TXFR_LEN/STRIDE/NEXTCONBK are loaded from
 * the control block and read back for status. */
#define DMA_CS          0x00u
#define DMA_CONBLK_AD   0x04u
#define DMA_TI          0x08u
#define DMA_SOURCE_AD   0x0Cu
#define DMA_DEST_AD     0x10u
#define DMA_TXFR_LEN    0x14u
#define DMA_STRIDE      0x18u
#define DMA_NEXTCONBK   0x1Cu
#define DMA_DEBUG       0x20u

/* CS bits (F-DM5, the datasheet's CS register table). */
#define DMA_CS_ACTIVE   (1u << 0)    /* RW: start; cleared at the end of the
                                      * COMPLETE transfer, "i.e. after a
                                      * NEXTCONBK = 0x0000_0000 has been
                                      * loaded" - so it is the CHANNEL's flag */
#define DMA_CS_END      (1u << 1)    /* W1C: transfer complete               */
#define DMA_CS_INT      (1u << 2)    /* W1C: interrupt status                */
#define DMA_CS_ERROR    (1u << 8)    /* RO: OR of the DEBUG error flags      */
#define DMA_CS_RESET    (1u << 31)   /* W1SC: "reset the DMA ... self clear" */

/* The TI bits live in am_dma_rpi4.h: the control block's words are the
 * client's to fill (spec §2.2 prefills TI in am_fb_rpi4.c), so they are the
 * one part of the register map that crosses this file's boundary. */

/*
 * The DEBUG register's three latched error flags, all write-1-to-clear
 * (§4.4, F-DM12): READ_LAST_NOT_SET_ERROR (0), FIFO_ERROR (1), READ_ERROR
 * (2). "The error bits are logically OR-ed together and presented as a
 * general ERROR bit in the CS register." They are cleared once at init so
 * that a previous user's latched error is not reported as this release's.
 */
#define DMA_DEBUG_ERR_MASK 0x00000007u

/*
 * The full channels are 0-6 - Table 34's control block, and the datasheet's
 * own "the 30-bit DMA engines (DMA0-6)" (F-DM10/F-DM15). Bits 7-10 of the
 * firmware's mask are Lite channels (no STRIDE), 11-14 are DMA4 channels (a
 * different, 40-bit control block) and 15 is the VPU's; none is used.
 */
#define DMA_FULL_CHANNEL_MASK 0x7Fu

/*
 * A bound, not a latency claim (§6.4). CS.RESET is self-clearing and no
 * stored source states how long it takes; this loop exists only so that a
 * wedged channel cannot hang the one target session. The expected exit is
 * the first iteration.
 */
#define DMA_RESET_SPINS 1000u

/*
 * The bounded wait's length: ~1 ms, several lines' worth of a model line's
 * 227 colour clocks (≈51 µs of wall time at 1.25x - F-DM12). It is expressed
 * in ARM generic-timer ticks READ FROM THE TIMER rather than as an iteration
 * count, because an iteration count would have to assume a peripheral-read
 * latency that no stored source gives (§6.4). On the reference board
 * CNTFRQ_EL0 reads 54,000,000, so the cap is 54,000 ticks; the divisor
 * below, not the tick count, is what is written in the code. If CNTFRQ_EL0
 * ever read 0 the cap would be 0 ticks and the FIRST busy poll would time
 * out - the sink then drops one line, resets the channel and continues on
 * the direct draw, with `timeouts` printed. Degraded, bounded, visible.
 */
#define DMA_WAIT_DIVISOR 1000u   /* 1/1000 second */

/* ------------------------------------------------------------------ */

/* One channel register, as a volatile word (the only way this file touches
 * the peripheral - datasheet §1.3's ordering rules apply to these). */
static volatile uint32_t *dma_reg(int channel, uint32_t offset)
{
    uintptr_t addr = (uintptr_t)DMA_BASE
                     + (uintptr_t)((uint32_t)channel * DMA_CH_STRIDE)
                     + (uintptr_t)offset;

    return (volatile uint32_t *)addr;
}

static volatile uint32_t *dma_global(uintptr_t addr)
{
    return (volatile uint32_t *)addr;
}

/* The ARM generic timer, the same source guest.c times the R0375 run with
 * and main.c paces the R0438 bring-up tone with. Read only on the STALL
 * path, so the expected per-line cost stays exactly one CS read. */
static uint64_t dma_timer_now(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v));
    return v;
}

static uint64_t dma_timer_hz(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

/* Clean ONE 64-byte cache line to the Point of Coherency (DDI 0487; the
 * Cortex-A72's line size, the stride R0436 verified on the board). */
static void dma_clean_line(const void *p)
{
    __asm__ volatile("dc cvac, %0" :: "r"((uintptr_t)p) : "memory");
}

/* A bounded spin on CS.ACTIVE with no timer - used only around CS.RESET,
 * where the channel is being torn down rather than awaited. */
static void dma_spin_reset(volatile uint32_t *cs)
{
    uint32_t i;

    for (i = 0u; i < DMA_RESET_SPINS; i++) {
        if ((*cs & DMA_CS_ACTIVE) == 0u) {
            break;
        }
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

/*
 * The lowest set bit of the firmware's mask among the FULL channels.
 * Lowest-first on purpose: "DMA channel 0 and 15 are fitted with an external
 * 128-bit 8 word read FIFO. This enables efficient memory to memory
 * transfers to be performed" (§4.3, F-DM10) - and channel 15 is the VPU's,
 * so channel 0 is the one worth preferring. A mask without bit 0 costs that
 * FIFO; that is recorded, not treated as a failure.
 */
static int dma_pick_channel(uint32_t mask)
{
    uint32_t usable = mask & DMA_FULL_CHANNEL_MASK;
    int ch;

    for (ch = 0; ch < 7; ch++) {
        if ((usable & (1u << ch)) != 0u) {
            return ch;
        }
    }
    return -1;
}

/* ------------------------------------------------------------------ */

int am_dma_rpi4_init(am_dma_rpi4_t *d, uint32_t mask,
                     uintptr_t stage_first, uintptr_t stage_last,
                     uintptr_t fb_first, uintptr_t fb_last)
{
    volatile uint32_t *cs;
    int channel;

    if (d == NULL) {
        return -1;
    }
    d->mask = mask;
    d->channel = -1;
    d->debug0 = 0u;
    d->cs_err = 0u;
    d->stalls = 0u;
    d->timeouts = 0u;
    d->errors = 0u;
    /* Recorded whatever happens next: ADR-0048 D4 item 1 prints both, and a
     * refusal is exactly the case where they must be readable. */
    d->bus_stage = AM_DMA_RPI4_BUS(stage_first);
    d->bus_fb = AM_DMA_RPI4_BUS(fb_first);

    /*
     * The 1 GB bound (F-DM15). `*_last` is the LAST byte of each range, so
     * this is ADR-0048 D2's "base + height x pitch <= 0x40000000" and the
     * staging block's end, in one comparison each. Above it ARM_TO_VC_BUS
     * would alias into the wrong gigabyte rather than fault, which is why
     * this is checked and not assumed.
     */
    d->range_ok = (stage_last < AM_DMA_RPI4_RAM_LIMIT
                   && fb_last < AM_DMA_RPI4_RAM_LIMIT) ? 1 : 0;
    if (!d->range_ok) {
        return -1;
    }

    channel = dma_pick_channel(mask);
    if (channel < 0) {
        return -1;
    }
    d->channel = channel;

    /*
     * ENABLE is READ-MODIFY-WRITTEN (F-DM8/F-DM15): bits 31:28 PAGELITE and
     * 27:24 PAGE position the Lite and 30-bit engines' 1 GB RAM windows, and
     * the low bits are the other channels' enables - "Disabling whilst the
     * DMA is operating will be fatal". The firmware "has enabled all the
     * usable DMA channels", so this write is idempotent if that holds and
     * load-bearing if it does not; PAGE is left at its reset 0, which is the
     * whole basis of the bound checked above.
     */
    {
        volatile uint32_t *enable = dma_global(DMA_ENABLE);

        __asm__ volatile("dsb sy" ::: "memory");
        *enable = *enable | (1u << channel);
    }

    /* Reset the channel: a known state, and (on the second init of the
     * shipped image) an abort of anything still in flight - ADR-0048 D2. */
    cs = dma_reg(channel, DMA_CS);
    *cs = DMA_CS_RESET;
    dma_spin_reset(cs);

    /* Clear the three latched DEBUG error flags (W1C) once, so a previous
     * user's error does not print as ours (§4.4). */
    *dma_reg(channel, DMA_DEBUG) = DMA_DEBUG_ERR_MASK;
    __asm__ volatile("dsb sy" ::: "memory");
    return 0;
}

void am_dma_rpi4_arm(const am_dma_rpi4_t *d, const am_dma_cb_t *cb)
{
    if (d == NULL || cb == NULL || d->channel < 0) {
        return;
    }
    /*
     * The engine reads the control block from RAM by its legacy address, so
     * the ARM's writes to it must have reached the Point of Coherency first.
     * The CB is 64-byte aligned and 64 bytes long: exactly one line. The arm
     * owns this clean - the caller does not repeat it.
     */
    dma_clean_line(cb);
    __asm__ volatile("dsb sy" ::: "memory");

    /*
     * The datasheet's start protocol, in its order: "writing the address of
     * a CB structure into the CONBLK_AD register ... and then setting the
     * ACTIVE bit". END and INT are write-1-to-clear, so writing them here
     * clears the previous transfer's flags; INT is included because §4.4's
     * error path generates an interrupt regardless of TI.INTEN (the DMA IRQ
     * stays masked at the interrupt controller - its reset state, untouched
     * by this release). A plain write is correct: every other RW field of CS
     * - PRIORITY, PANIC_PRIORITY, WAIT_FOR_OUTSTANDING_WRITES, DISDEBUG - is
     * wanted at its reset 0 ("Zero is the lowest priority"; the transfer has
     * a whole line time and nothing contends).
     */
    *dma_reg(d->channel, DMA_CONBLK_AD) = AM_DMA_RPI4_BUS(cb);
    *dma_reg(d->channel, DMA_CS) = DMA_CS_ACTIVE | DMA_CS_END | DMA_CS_INT;
}

int am_dma_rpi4_busy(const am_dma_rpi4_t *d)
{
    if (d == NULL || d->channel < 0) {
        return 0;
    }
    return (*dma_reg(d->channel, DMA_CS) & DMA_CS_ACTIVE) != 0u;
}

int am_dma_rpi4_wait_idle(am_dma_rpi4_t *d)
{
    volatile uint32_t *cs;
    uint32_t v;
    uint64_t deadline;

    if (d == NULL || d->channel < 0) {
        return 0;
    }
    cs = dma_reg(d->channel, DMA_CS);

    /*
     * THE ARM'S INVARIANT (ADR-0048 D1 step 3): CS.ACTIVE == 0 before every
     * CONBLK_AD write. ACTIVE belongs to the CHANNEL, so this wait is for
     * the PREVIOUS line's transfer, which has had the model's whole line
     * time plus this line's conversion to finish. In the expected case that
     * is ONE peripheral read, and this function performs no other.
     */
    v = *cs;
    if ((v & DMA_CS_ERROR) != 0u) {
        d->errors++;   /* §4.4: an errored transfer clears ACTIVE, so a
                        * failed line is invisible without this sample */
    }
    if ((v & DMA_CS_ACTIVE) == 0u) {
        __asm__ volatile("dsb sy" ::: "memory");   /* §1.3: the read barrier
                                                    * before RAM stores */
        return 0;
    }

    d->stalls++;
    deadline = dma_timer_now() + (dma_timer_hz() / DMA_WAIT_DIVISOR);
    for (;;) {
        v = *cs;
        if ((v & DMA_CS_ERROR) != 0u) {
            d->errors++;
        }
        if ((v & DMA_CS_ACTIVE) == 0u) {
            __asm__ volatile("dsb sy" ::: "memory");
            return 0;
        }
        if (dma_timer_now() >= deadline) {
            d->timeouts++;
            __asm__ volatile("dsb sy" ::: "memory");
            return -1;
        }
    }
}

void am_dma_rpi4_stop(am_dma_rpi4_t *d)
{
    volatile uint32_t *cs;

    if (d == NULL || d->channel < 0) {
        return;
    }
    /* §4.4's licensed recoveries are a restart or an abort; a reset is the
     * unconditional one, and the point here is that the engine must be off
     * the framebuffer BEFORE the ARM starts drawing into it again
     * (ADR-0048 D3: never two masters at once). */
    cs = dma_reg(d->channel, DMA_CS);
    *cs = DMA_CS_RESET;
    dma_spin_reset(cs);
}

void am_dma_rpi4_sample_debug(am_dma_rpi4_t *d)
{
    if (d == NULL || d->channel < 0) {
        return;
    }
    d->debug0 = *dma_reg(d->channel, DMA_DEBUG);
    d->cs_err = *dma_reg(d->channel, DMA_CS);
    __asm__ volatile("dsb sy" ::: "memory");
}

void am_dma_rpi4_reset_counters(am_dma_rpi4_t *d)
{
    if (d == NULL) {
        return;
    }
    d->stalls = 0u;
    d->timeouts = 0u;
    d->errors = 0u;
}
