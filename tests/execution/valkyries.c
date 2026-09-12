/*
 * valkyries.c — R0459's four-voice STEREO music guest.
 *
 * Francesco's instruction (2026-09-11): after the scale, the test kernel
 * plays the first 30 seconds of a piece "in stereo with every voice Paula
 * has". The piece is Wagner's "Walkurenritt" (1856, public domain), in
 * this project's own four-voice reduction (tools/valkyries_score.py, which
 * generates valkyries_score.h):
 *
 *   AUD0 (LEFT)   the theme                 16-sample sawtooth
 *   AUD3 (LEFT)   the strings' whirl        16-sample triangle
 *   AUD1 (RIGHT)  the theme an octave down  16-sample pulse
 *   AUD2 (RIGHT)  the bass                  32-sample triangle
 *
 * Paula's own mechanism only: each channel loops its waveform by DMA
 * (AUDxLC/AUDxLEN once, DMACON AUD0-3 on), and a note is a write of
 * AUDxPER (the pitch) and AUDxVOL (0 = silent). The score is a table of
 * (frame, channel|volume, period) events precomputed on the host, so the
 * 68000 does no arithmetic for pitch.
 *
 * TIME: the guest counts PAL frames by the beam (VPOSR/VHPOSR) - one tick
 * per frame, 1500 ticks = 30.0 s of Amiga time exactly, whatever the
 * CPU's speed or the DMA's contention. The last VALK_FADE_FRAMES fade out;
 * then every volume is 0, audio DMA is switched off and main returns
 * (crt0's STOP ends the runner's loop).
 *
 * Layout: busy.c's skeleton (same crt0, link.ld, runtime); the waveforms
 * are copied to chip RAM at $30000, as scale.c's is.
 */
#include <stdint.h>
#include "valkyries_score.h"

#define CUSTOM      0xDFF000u
#define REG(off)    (*(volatile uint16_t *)(uintptr_t)(CUSTOM + (off)))
#define VPOSR       0x004u
#define VHPOSR      0x006u
#define DMACON      0x096u
#define AUD_LCH(c)  (0x0A0u + 16u * (c))
#define AUD_LCL(c)  (0x0A2u + 16u * (c))
#define AUD_LEN(c)  (0x0A4u + 16u * (c))
#define AUD_PER(c)  (0x0A6u + 16u * (c))
#define AUD_VOL(c)  (0x0A8u + 16u * (c))
#define DMAF_SETCLR 0x8000u
#define DMAF_DMAEN  0x0200u
#define DMAF_AUDALL 0x000Fu
#define WAVE_BASE   0x00030000u
#define SYNC_LINE   20u

/* The four waveforms, two's-complement bytes. */
static const int8_t k_saw16[16] = {
    -112, -97, -82, -67, -52, -37, -22, -7, 8, 23, 38, 53, 68, 83, 98, 113
};
static const int8_t k_pulse16[16] = {
    72, 72, 72, 72, 72, 72, 72, 72, -72, -72, -72, -72, -72, -72, -72, -72
};
static const int8_t k_tri16[16] = {
    0, 24, 48, 72, 96, 72, 48, 24, 0, -24, -48, -72, -96, -72, -48, -24
};
static const int8_t k_tri32[32] = {
    0, 14, 28, 41, 55, 69, 83, 96, 110, 96, 83, 69, 55, 41, 28, 14,
    0, -14, -28, -41, -55, -69, -83, -96, -110, -96, -83, -69, -55, -41, -28, -14
};

/* Per channel: the waveform's chip-RAM offset and length in words. */
static const uint16_t k_wave_off[4] = { 0x00u, 0x10u, 0x20u, 0x40u };
static const uint16_t k_wave_words[4] = { 8u, 8u, 16u, 8u };

static void copy_wave(uint32_t at, const int8_t *w, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i += 2u) {
        *(volatile uint16_t *)(uintptr_t)(at + i) =
            (uint16_t)(((uint16_t)(uint8_t)w[i] << 8) | (uint8_t)w[i + 1u]);
    }
}

static uint16_t beam_line(void)
{
    return (uint16_t)(((REG(VPOSR) & 1u) << 8) | (REG(VHPOSR) >> 8));
}

/* One tick per frame: the beam passes SYNC_LINE once per field. */
static void next_frame(void)
{
    while (beam_line() != SYNC_LINE) {
    }
    while (beam_line() == SYNC_LINE) {
    }
}

int main(void)
{
    uint16_t vol[4] = { 0u, 0u, 0u, 0u };
    uint16_t frame = 0u;
    uint16_t ev = 0u;
    unsigned c;

    copy_wave(WAVE_BASE + k_wave_off[0], k_saw16, 16u);    /* AUD0 theme */
    copy_wave(WAVE_BASE + k_wave_off[1], k_pulse16, 16u);  /* AUD1 theme, low */
    copy_wave(WAVE_BASE + k_wave_off[2], k_tri32, 32u);    /* AUD2 bass */
    copy_wave(WAVE_BASE + k_wave_off[3], k_tri16, 16u);    /* AUD3 whirl */
    for (c = 0u; c < 4u; c++) {
        uint32_t at = WAVE_BASE + k_wave_off[c];

        REG(AUD_LCH(c)) = (uint16_t)(at >> 16);
        REG(AUD_LCL(c)) = (uint16_t)(at & 0xFFFFu);
        REG(AUD_LEN(c)) = k_wave_words[c];
        REG(AUD_PER(c)) = 400u;
        REG(AUD_VOL(c)) = 0u;
    }
    REG(DMACON) = (uint16_t)(DMAF_SETCLR | DMAF_DMAEN | DMAF_AUDALL);

    next_frame();
    while (frame < VALK_END_FRAME) {
        while (ev < VALK_EVENTS && k_valk_events[3u * ev] == frame) {
            uint16_t cv = k_valk_events[3u * ev + 1u];
            uint16_t per = k_valk_events[3u * ev + 2u];

            c = (unsigned)(cv >> 8);
            if (per != 0u) {
                REG(AUD_PER(c)) = per;
                vol[c] = (uint16_t)(cv & 0xFFu);
            } else {
                vol[c] = 0u;
            }
            REG(AUD_VOL(c)) = vol[c];
            ev++;
        }
        if (frame >= VALK_END_FRAME - VALK_FADE_FRAMES) {
            uint16_t left = (uint16_t)(VALK_END_FRAME - frame);

            for (c = 0u; c < 4u; c++) {
                REG(AUD_VOL(c)) = (uint16_t)((uint16_t)(vol[c] * left) / VALK_FADE_FRAMES);
            }
        }
        next_frame();
        frame++;
    }
    for (c = 0u; c < 4u; c++) {
        REG(AUD_VOL(c)) = 0u;
    }
    REG(DMACON) = DMAF_AUDALL;   /* clear: audio DMA off */
    return 0;
}
