/*
 * scale.c — the LISTENING guest (R0447, Platform Output audio VERIFY).
 *
 * A number can say that every produced sample reached the PWM (R0447's
 * counters do); only an ear can say the result is clean. This guest plays a
 * C-major scale — C4 D4 E4 F4 G4 A4 B4 C5, half a second each, forever — on
 * AUD0, so Francesco can judge pitch, continuity and artefacts through the
 * whole R0447 path (tap -> ring -> elastic -> PWM) with the machine paced to
 * real time by the governor. It opens no display and prints nothing: audio is
 * the only thing it does. busy.c's skeleton (same crt0, link.ld, runtime,
 * chip-RAM map), so it runs under the same loader.
 *
 * THE WAVEFORM: one period of a sine, 16 samples, 8 words of two's-complement
 * bytes at $30000 (Paula plays bytes; volume 64 = full). With L = 16 samples
 * per cycle the Paula period for a note of frequency f is
 * 3,546,895 / (16 * f) colour clocks: C4 261.63 Hz -> 847, D4 293.66 -> 755,
 * E4 329.63 -> 672, F4 349.23 -> 635, G4 392.00 -> 565, A4 440.00 -> 504,
 * B4 493.88 -> 449, C5 523.25 -> 424 — all above Paula's minimum of 124.
 * AUD0PER is rewritten between notes; the channel keeps looping the sample
 * (ADR-0045: a new period takes effect at the next period boundary).
 *
 * TIMING: busy.c's counted-cycle delay; a quarter of rulez.c's two-second
 * calibration (708276 / 4) is ~0.5 s of Amiga time on the idle machine,
 * which is what this guest is between register writes. Exactness of the
 * note length is not the point; the ear is.
 */
#include <stdint.h>

#define CUSTOM      0xDFF000u
#define REG(off)    (*(volatile uint16_t *)(uintptr_t)(CUSTOM + (off)))
#define DMACON      0x096u
#define AUD0LCH     0x0A0u
#define AUD0LCL     0x0A2u
#define AUD0LEN     0x0A4u
#define AUD0PER     0x0A6u
#define AUD0VOL     0x0A8u
#define DMAF_SETCLR 0x8000u
#define DMAF_DMAEN  0x0200u
#define DMAF_AUD0   0x0001u
#define AUDIO_SAMP  0x00030000u
#define NOTE_DELAY  (708276u / 4u)

static void poke(uint32_t addr, uint16_t value)
{
    *(volatile uint16_t *)(uintptr_t)addr = value;
}

/* 16-sample sine, amplitude 100 (of 127), two's-complement bytes. */
static const int8_t k_sine[16] = {
      0,  38,  71,  92, 100,  92,  71,  38,
      0, -38, -71, -92, -100, -92, -71, -38
};

static const uint16_t k_periods[8] = { 847u, 755u, 672u, 635u, 565u, 504u, 449u, 424u };

static void build_sample(void)
{
    uint32_t p = AUDIO_SAMP;
    unsigned i;

    for (i = 0u; i < 16u; i += 2u) {
        poke(p, (uint16_t)(((uint16_t)(uint8_t)k_sine[i] << 8) | (uint8_t)k_sine[i + 1u]));
        p += 2u;
    }
}

static void delay(uint32_t n)
{
    __asm__ volatile ("1: subq.l #1,%0\n\t"
                      "   bne 1b\n"
                      : "+d"(n) : : "cc");
}

int main(void)
{
    unsigned note = 0u;

    build_sample();
    REG(AUD0LCH) = (uint16_t)(AUDIO_SAMP >> 16);
    REG(AUD0LCL) = (uint16_t)(AUDIO_SAMP & 0xFFFFu);
    REG(AUD0LEN) = 8u;                 /* 8 words = 16 samples */
    REG(AUD0PER) = k_periods[0];
    REG(AUD0VOL) = 64u;
    REG(DMACON)  = (uint16_t)(DMAF_SETCLR | DMAF_DMAEN | DMAF_AUD0);

    for (;;) {
        REG(AUD0PER) = k_periods[note];
        note = (note + 1u) & 7u;
        delay(NOTE_DELAY);
    }
    return 0;
}
