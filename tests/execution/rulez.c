/*
 * rulez.c - R0362's timed guest program.
 *
 * A loop written for sixty iterations that stops at the twentieth,
 * printing one line every TWO SECONDS OF MODELLED AMIGA TIME.
 *
 * WHAT "TWO SECONDS" MEANS HERE, stated because it is a design
 * decision and not an implementation detail (Manifest Sec 7.2). It is
 * two seconds of the machine's own clock: 2 x AM_TIMING_CCK_HZ_PAL =
 * 7,093,790 colour clocks. That is the only reading which is
 * historically meaningful, deterministic, and measurable inside the
 * model. It is NOT two seconds of host wall clock, which is a property
 * of whatever computer happens to be running Aminds - see the Release
 * Document for the measured ratio between the two.
 *
 * HOW A 68000 WAITS WITH NO CLOCK TO READ. This model has no timer a
 * program could poll: the CIA windows are decoded placeholders
 * (ADR-0016 H-M3) and no VBlank interrupt exists yet. So the guest
 * does what real Amiga software did before it had a timer - it burns a
 * known number of cycles in a counted loop. The two instructions below
 * were chosen because their cost is exactly measurable and the loop
 * cannot be optimised away.
 *
 * CALIBRATION IS MEASURED, NOT COMPUTED. The arithmetic answer for
 * SUBQ.L + BNE is 9 CCK per iteration (8 + 10 clock periods, 2 clocks
 * per colour clock). The MEASURED cost in this machine is about 10.015
 * CCK, because the published cost of an instruction includes the bus
 * waits it actually incurs (ADR-0013 Decision 2, clause iii) and
 * because a PAL line is 227 colour clocks - an ODD number - so the
 * even-slot grid re-phases once per scanline. DELAY_ITERATIONS below
 * was therefore calibrated against the model itself, not derived from
 * the manual: at 708,276 the measured line-to-line spacing is
 * 7,093,786 to 7,093,789 CCK against a target of 7,093,790, an error
 * of one to four colour clocks in seven million.
 */
#include <stdint.h>

#define ITERATIONS_DECLARED 60u      /* the loop is written for sixty ... */
#define STOP_AT             20u      /* ... and stops at the twentieth    */
#define DELAY_ITERATIONS    708276u  /* measured: 2 s of PAL colour clocks */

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

/*
 * The delay. `volatile` is load-bearing: without it the compiler is
 * entitled to notice the loop computes nothing and delete it, which
 * would silently turn a two-second wait into no wait at all.
 */
static void delay(uint32_t n)
{
    __asm__ volatile ("1: subq.l #1,%0\n\t"
                      "   bne 1b\n"
                      : "+d"(n) : : "cc");
}

int main(void)
{
    uint32_t i;

    for (i = 1u; i <= ITERATIONS_DECLARED; i++) {
        print("Amind Rulez!!\n");
        if (i == STOP_AT) {
            break;   /* the early exit: twenty lines, not sixty */
        }
        delay(DELAY_ITERATIONS);
    }
    return 0;
}
