/*
 * busy_real.c - the REPRESENTATIVE busy-machine timed guest (Research,
 * RTF / ADR-0049 D6). Lever B's (Q-DN-COST) pre-code prerequisite.
 *
 * WHY THIS EXISTS. busy.c (busy68k) opens a display but writes
 * BPL1MOD = 0, so its single bitplane pointer ADVANCES 40 bytes per
 * lores line and is never rewound; from the fifth open line the fetches
 * read zeroed chip RAM, so the displayed playfield is UNIFORM COLOR00
 * (code 0) and Denise's colour shortcut (den_pf_quiet) is active for
 * most in-window periods (R0439 Gate 3, F-2). Every den_tick cost
 * measured on busy68k - including the 194 cyc/CCK Lever B is scoped
 * against - was therefore measured on a DEGENERATE playfield and
 * UNDERSTATES a real bitmap.
 *
 * THE FIX (ADR-0049 D6). This guest is busy.c's sibling, IDENTICAL in
 * every timing-relevant respect - the same one-bitplane display, the
 * same $2C81/$2CC1 window and $38/$D0 fetch, the same Copper colour
 * list, the same audio channel, the same counted-cycle delay loop and
 * the same twenty-line / two-second output contract under the identical
 * am68k_timed_check harness - EXCEPT that it writes
 *
 *     BPL1MOD = -40   (0xFFD8, two's complement)
 *
 * A lores line fetches 40 bytes (DDF $38..$D0 = 20 words), so a modulo
 * of -40 REWINDS the pointer by exactly one line's fetch every line:
 * every open line re-fetches the SAME 40 real bytes of build_bitplane's
 * pattern instead of running into zeroed RAM. The playfield is now a
 * genuine, NON-UNIFORM bitmap on every line, den_pf_quiet does NOT
 * engage for in-window periods, and Denise pays its real per-clock
 * playfield cost - which is exactly the workload Lever B's in-window
 * den_tick re-measure needs.
 *
 * TIMING IS UNCHANGED BY CONSTRUCTION. BPL1MOD changes only the fetch
 * ADDRESS, never which bus slots the bitplane DMA steals: the fetch
 * timing, the CPU slot contention and therefore the modelled
 * colour-clock timeline are identical to busy68k. den_pf_quiet is a
 * HOST-CPU shortcut, not a timing difference - it never changes the CCK
 * count. So this guest's golden CCK values match busy68k's for the same
 * DELAY_CAL; what differs, and what Lever B measures on the board, is
 * the host cycles Denise burns per colour clock. (Verified empirically
 * at authoring: see research/Representative_Busy_Guest/calibration.md.)
 *
 * DETERMINISM and MEMORY MAP: exactly busy.c's - fixed register writes,
 * a fixed Copper list and sample and bitplane in chip RAM at fixed
 * addresses ($10000 Copper, $20000 bitplane, $30000 sample), the same
 * counted-cycle delay. The twenty colour-clock readings are a function
 * of the model alone and are the committed golden.
 */
#include <stdint.h>

#define ITERATIONS_DECLARED 60u
#define STOP_AT             20u
#define DELAY_ITERATIONS    DELAY_CAL   /* -D from the build; busy68k's 707470 */

#ifndef DELAY_CAL
#define DELAY_CAL           707470u     /* placeholder; the build passes the measured value */
#endif

/* Custom-chip registers (offsets from $DFF000). */
#define CUSTOM      0xDFF000u
#define REG(off)    (*(volatile uint16_t *)(uintptr_t)(CUSTOM + (off)))
#define DMACON      0x096u
#define INTENA      0x09Au
#define COP1LCH     0x080u
#define COP1LCL     0x082u
#define COPJMP1     0x088u
#define DIWSTRT     0x08Eu
#define DIWSTOP     0x090u
#define DDFSTRT     0x092u
#define DDFSTOP     0x094u
#define BPLCON0     0x100u
#define BPLCON1     0x102u
#define BPL1MOD     0x108u
#define BPL1PTH     0x0E0u
#define BPL1PTL     0x0E2u
#define COLOR00     0x180u
#define COLOR01     0x182u
#define AUD0LCH     0x0A0u
#define AUD0LCL     0x0A2u
#define AUD0LEN     0x0A4u
#define AUD0PER     0x0A6u
#define AUD0VOL     0x0A8u

/* DMACON bits (write with bit 15 SET to turn on). */
#define DMAF_SETCLR 0x8000u
#define DMAF_DMAEN  0x0200u
#define DMAF_BPLEN  0x0100u
#define DMAF_COPEN  0x0080u
#define DMAF_AUD0   0x0001u

#define COPPER_LIST 0x00010000u
#define BITPLANE    0x00020000u
#define AUDIO_SAMP  0x00030000u

/* The I/O channel: TRAP #15 with the character in D0 (R0359). */
static void putc68k(char c)
{
    register char d0 __asm__("%d0") = c;
    __asm__ volatile ("trap #15" : : "d"(d0) : "memory");
}

static void print(const char *s)
{
    while (*s) {
        putc68k(*s++);
    }
}

static void poke(uint32_t addr, uint16_t value)
{
    *(volatile uint16_t *)(uintptr_t)addr = value;
}

/*
 * Build the Copper list at $10000: for each of a dozen scan lines,
 * WAIT that line then MOVE a new COLOR00; end with the "wait forever"
 * pair, so the list runs to the frame's end and the model reloads
 * COP1LC at the next vertical blank (cop_tick's own restart). Identical
 * to busy.c.
 */
static void build_copper(void)
{
    uint32_t p = COPPER_LIST;
    uint16_t line;
    uint16_t colour = 0x0123u;

    for (line = 0x40u; line <= 0xF0u; line += 0x10u) {
        poke(p, (uint16_t)((line << 8) | 0x0001u)); p += 2u;  /* WAIT vpos=line, hpos=0 */
        poke(p, 0xFFFEu);                            p += 2u;  /* ...mask: any hpos */
        poke(p, (uint16_t)COLOR00);                  p += 2u;  /* MOVE COLOR00, ... */
        poke(p, colour);                             p += 2u;
        colour = (uint16_t)((colour + 0x0111u) & 0x0FFFu);
    }
    poke(p, 0xFFFFu); p += 2u;   /* WAIT vp=$FF, hp=$7F ... */
    poke(p, 0xFFFEu);            /* ...never satisfied: run to frame end */
}

/*
 * A small looped audio sample at $30000 - identical to busy.c. Content
 * is irrelevant to timing; what matters is that the channel plays.
 */
static void build_sample(void)
{
    uint32_t p = AUDIO_SAMP;
    uint16_t i;

    for (i = 0u; i < 20u; i++) {
        poke(p, (i & 1u) ? 0x8080u : 0x7F7Fu);
        p += 2u;
    }
}

/*
 * One bitplane of REAL data at $20000 - identical bytes to busy.c's
 * build_bitplane (a fixed non-trivial pattern, 64 words). The
 * difference from busy.c is not the data but the modulo: with
 * BPL1MOD = -40 (open_display below) the pointer rewinds one line's
 * fetch every line, so all 20 fetched words are this real pattern on
 * EVERY open line - a non-uniform playfield that keeps den_pf_quiet
 * disengaged, unlike busy.c where the pointer runs off into zeroed RAM.
 */
static void build_bitplane(void)
{
    uint32_t p = BITPLANE;
    uint16_t i;

    for (i = 0u; i < 64u; i++) {
        poke(p, (uint16_t)(0xF00Fu ^ (uint16_t)(i * 0x1111u)));
        p += 2u;
    }
}

static void open_display(void)
{
    build_copper();
    build_sample();
    build_bitplane();

    /* Display window and data fetch: the chapter-3 standard values. */
    REG(DIWSTRT) = 0x2C81u;
    REG(DIWSTOP) = 0x2CC1u;
    REG(DDFSTRT) = 0x0038u;
    REG(DDFSTOP) = 0x00D0u;

    /* One low-resolution bitplane, no scroll. */
    REG(BPLCON0) = 0x1200u;   /* BPU = 1 (bits 14-12 = 001), COLOR on (bit 9) */
    REG(BPLCON1) = 0x0000u;
    /*
     * ADR-0049 D6: BPL1MOD = -40 (0xFFD8). A lores line fetches 40 bytes
     * (DDF $38..$D0 = 20 words); a modulo of -40 rewinds the pointer by
     * exactly one line every line, so every open line re-fetches the same
     * 40 REAL bytes of build_bitplane's pattern instead of advancing into
     * zeroed RAM (busy.c's F-2 flaw). The playfield is non-uniform on
     * every line and den_pf_quiet stays disengaged. Timing is unchanged:
     * the modulo alters the fetch address, never the fetch slot.
     */
    REG(BPL1MOD) = 0xFFD8u;   /* -40, two's complement (ADR-0049 D6) */
    REG(BPL1PTH) = (uint16_t)(BITPLANE >> 16);
    REG(BPL1PTL) = (uint16_t)(BITPLANE & 0xFFFFu);

    REG(COLOR00) = 0x0000u;
    REG(COLOR01) = 0x0FFFu;

    /* Audio channel 0: the sample, its length, a mid-range period and
     * full volume - identical to busy.c. */
    REG(AUD0LCH) = (uint16_t)(AUDIO_SAMP >> 16);
    REG(AUD0LCL) = (uint16_t)(AUDIO_SAMP & 0xFFFFu);
    REG(AUD0LEN) = 20u;
    REG(AUD0PER) = 300u;
    REG(AUD0VOL) = 64u;

    /* Point the Copper at its list and strobe it to start. */
    REG(COP1LCH) = (uint16_t)(COPPER_LIST >> 16);
    REG(COP1LCL) = (uint16_t)(COPPER_LIST & 0xFFFFu);
    REG(COPJMP1) = 0x0000u;

    /* Turn on master DMA and the four channels that make the machine
     * busy: bitplane, Copper and audio 0. */
    REG(DMACON) = (uint16_t)(DMAF_SETCLR | DMAF_DMAEN | DMAF_BPLEN
                             | DMAF_COPEN | DMAF_AUD0);
}

static void delay(uint32_t n)
{
    __asm__ volatile ("1: subq.l #1,%0\n\t"
                      "   bne 1b\n"
                      : "+d"(n) : : "cc");
}

int main(void)
{
    uint32_t i;

    open_display();

    for (i = 1u; i <= ITERATIONS_DECLARED; i++) {
        print("Amind Busy!!\n");
        if (i == STOP_AT) {
            break;
        }
        delay(DELAY_ITERATIONS);
    }
    return 0;
}
