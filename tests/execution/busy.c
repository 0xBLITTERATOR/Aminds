/*
 * busy.c — the BUSY-machine timed guest (Research, RTF: the missing
 * instrument attribution.md §9.5 names).
 *
 * The R0362 guest (rulez.c) opens no display, arms no sprite, plays no
 * sound and leaves DMACON at its reset value, so every quiescence gate
 * (R0432 audio, R0433 Denise, R0434 serial) engages throughout its run:
 * it measures the IDLE machine. That is the wrong workload for the
 * question the fidelity work exists to answer — whether the machine
 * holds real time while it is DOING something — and it is why every
 * target figure so far is the idle guest's.
 *
 * This guest is rulez.c's sibling with the same skeleton and the same
 * output contract (twenty lines, one every two seconds of MODELLED
 * Amiga time, then STOP), so it runs under the identical
 * am68k_timed_check harness and produces its own committed golden. What
 * it adds before the timing loop is a WORKING Amiga display: one
 * bitplane fetched by DMA every line, a Copper list that rewrites
 * COLOR00 down the frame and reloads itself at every vertical blank,
 * and one audio channel playing a looped sample. With those live,
 * bpl_tick fetches, den_tick generates pixels (den_pf_quiet = 0),
 * cop_tick executes, and aud_tick's state machine cycles — none of the
 * gates engage, and the per-colour-clock cost is the BUSY machine's.
 *
 * DETERMINISM. Everything here is deterministic in the model: fixed
 * register writes, a fixed Copper list and sample built into chip RAM
 * at fixed addresses, and the same counted-cycle delay rulez.c uses.
 * The output — the twenty colour-clock readings — is therefore a
 * function of the model alone and is the golden.
 *
 * CALIBRATION. The delay is re-measured against THIS machine, exactly
 * as rulez.c's was against the idle one: with bitplane DMA stealing the
 * CPU's even slots inside the display window, each SUBQ.L/BNE iteration
 * costs more colour clocks than the idle 10.015, so DELAY_ITERATIONS is
 * smaller than rulez.c's 708276. The value below was measured on the
 * model (see the Research notes), targeting the same 7,093,790-CCK line
 * spacing so the twenty-line total matches rulez.c's 134,782,603 CCK —
 * the same Amiga time, so a wall-clock ratio against the idle guest is
 * a like-for-like busy/idle comparison.
 *
 * MEMORY MAP (chip RAM, clear of the guest's own code at $1000 and
 * stack at $78000): the Copper list at $10000, the bitplane at $20000,
 * the audio sample at $30000.
 */
#include <stdint.h>

#define ITERATIONS_DECLARED 60u
#define STOP_AT             20u
#define DELAY_ITERATIONS    DELAY_CAL   /* -D from the build; calibrated 707470 */

#ifndef DELAY_CAL
#define DELAY_CAL           708276u     /* placeholder; the build passes the measured value */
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
 * COP1LC at the next vertical blank (cop_tick's own restart). The list
 * therefore executes every frame for the whole run.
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
 * A small looped audio sample at $30000 — a square wave, twenty words
 * (forty bytes, two 2's-complement samples each). Content is irrelevant
 * to the timing; what matters is that the channel plays, so aud_tick's
 * state machine cycles instead of resting.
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
 * One bitplane of data at $20000 — a fixed pattern, enough words for
 * one displayed line's worth of fetches to have something to serialize;
 * BPL1MOD = 0 makes every line re-fetch the same data, which keeps the
 * fetch engine and Denise busy without needing a full frame of RAM.
 *
 * ERRATUM 2026-09-06 (R0439 Gate 3, F-2 — comment only; the binary,
 * the golden and the measurements are untouched): the sentence above is
 * wrong about the hardware. A lores line fetches 40 bytes, so re-fetching
 * the same words needs the modulo to REWIND by 40 (BPL1MOD = -40); with
 * 0 the pointer simply advances ($030000, $030028, $030050 ...), nothing
 * rewrites BPL1PT, and from the fifth open line the fetches read zeroed
 * chip RAM. The fetch DMA traffic is real every line regardless, but the
 * displayed playfield is uniform (COLOR00, code 0) from line 48 on, and
 * Denise's colour shortcut (den_pf_quiet) is therefore active for most
 * in-window periods. Every figure measured on this guest (R0435, R-PO,
 * the per-class PMU profile) is the figure of THIS behaviour - a frozen
 * instrument is not changed to match its comment; the register row
 * "busy-guest representativeness" carries the consequence.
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

    /* One low-resolution bitplane, no scroll, no modulo. */
    REG(BPLCON0) = 0x1200u;   /* BPU = 1 (bits 14-12 = 001), COLOR on (bit 9) */
    REG(BPLCON1) = 0x0000u;
    REG(BPL1MOD) = 0x0000u;
    REG(BPL1PTH) = (uint16_t)(BITPLANE >> 16);
    REG(BPL1PTL) = (uint16_t)(BITPLANE & 0xFFFFu);

    REG(COLOR00) = 0x0000u;
    REG(COLOR01) = 0x0FFFu;

    /* Audio channel 0: the sample, its length, a mid-range period and
     * full volume. */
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
