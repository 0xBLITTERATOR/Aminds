/*
 * run_audiotap.c - R0495 Gate 0 instrument (host, research): boot the ROM
 * with an ADF in DF0, attach an audio sink, and over [FROM_FRAME, END_FRAME)
 * record EVERY mixed stereo pair the machine hands the sink (the same
 * boundary the board's ring is fed through, ADR-0046 D2) together with
 * Paula's per-channel state at that sample, so a gap the board hears can be
 * looked for in the machine's own output, with the platform absent.
 *
 * Output: <out>.raw  - int16 LE interleaved L,R at the tap rate (3,546,895/64
 *                      = 55,420.2 pairs/s), playable/plottable;
 *         <out>.evt  - text, one line per sample where something CHANGED in
 *                      Paula's audible state: per channel dmaen, vol, per,
 *                      len, state, plus the tap's cck and frame;
 *         stdout     - the dropout scan: runs of >= HOLD_MS ms during which
 *                      the mixed pair did not change at all, and runs where
 *                      both sides read exactly 0, each with its frame, cck
 *                      and length in ms, plus the totals.
 * Invocation: run_audiotap <rom> <adf> <END_FRAME> <FROM_FRAME> <out> [HOLD_MS]
 * Same boot as R0490's run_chipdep (reset, insert, step); no swap, no reset
 * gesture: the demo boots from its own ADF at power-on, so its frame count
 * is the board's post-rewind t= times 50.08.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_audio_sink.h"

static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];
static FILE *fraw, *fevt;
static uint32_t from_frame, end_frame;
static int in_window;
static uint64_t taps, taps_win;
static int16_t last_l, last_r; static uint64_t same_run, zero_run, same_run_start_cck, zero_run_start_cck;
static uint32_t same_run_start_frame, zero_run_start_frame;
static double hold_ms = 20.0;
static uint64_t hold_taps;
static uint64_t n_hold_runs, n_zero_runs, longest_hold_taps, longest_zero_taps;
static uint16_t s_dma, s_vol[4], s_per[4], s_len[4], s_intena, s_intreq; static uint8_t s_state[4];
static uint64_t aud_irq_rises[4]; static uint16_t p_intreq;
static const double TAP_HZ = 3546895.0 / 64.0;

static void report_run(const char *kind, uint32_t f0, uint64_t c0, uint64_t n)
{
    printf("%s frame=%u cck=%llu len_taps=%llu len_ms=%.1f\n", kind, f0, (unsigned long long)c0,
           (unsigned long long)n, (double)n * 1000.0 / TAP_HZ);
}

static void on_sample(void *ctx, int16_t l, int16_t r)
{
    (void)ctx;
    taps++;
    if (!in_window) { last_l = l; last_r = r; return; }
    taps_win++;
    if (fraw) { int16_t p[2]; p[0] = l; p[1] = r; fwrite(p, sizeof p, 1, fraw); }
    /* the hold run: identical pair to the previous tap */
    if (taps_win > 1 && l == last_l && r == last_r) {
        if (same_run == 0) { same_run_start_cck = m.timing.cck; same_run_start_frame = m.timing.frame; }
        same_run++;
    } else {
        if (same_run >= hold_taps) { n_hold_runs++; if (same_run > longest_hold_taps) longest_hold_taps = same_run; report_run("HOLD", same_run_start_frame, same_run_start_cck, same_run); }
        same_run = 0;
    }
    if (l == 0 && r == 0) {
        if (zero_run == 0) { zero_run_start_cck = m.timing.cck; zero_run_start_frame = m.timing.frame; }
        zero_run++;
    } else {
        if (zero_run >= hold_taps) { n_zero_runs++; if (zero_run > longest_zero_taps) longest_zero_taps = zero_run; report_run("ZERO", zero_run_start_frame, zero_run_start_cck, zero_run); }
        zero_run = 0;
    }
    last_l = l; last_r = r;
    /* the state event log */
    {
        uint16_t dma = (uint16_t)(m.chipset.dmacon & 0x020Fu);
        uint16_t ie = (uint16_t)(m.chipset.intena & 0x4780u);   /* INTEN + AUD0..3 */
        uint16_t ir = (uint16_t)(m.chipset.intreq & 0x0780u);   /* AUD0..3 requests */
        int changed = (dma != s_dma) || (ie != s_intena) || (ir != s_intreq);
        unsigned ch;
        for (ch = 0; ch < 4; ch++) {
            if (m.chipset.aud_vol[ch] != s_vol[ch] || m.chipset.aud_per[ch] != s_per[ch]
                || m.chipset.aud_len[ch] != s_len[ch] || m.chipset.aud_state[ch] != s_state[ch]) changed = 1;
        }
        if (changed && fevt) {
            fprintf(fevt, "frame=%u cck=%llu tap=%llu dmacon_aud=%04X intena=%04X intreq_aud=%04X", m.timing.frame,
                    (unsigned long long)m.timing.cck, (unsigned long long)taps_win, dma, ie, ir);
            for (ch = 0; ch < 4; ch++)
                fprintf(fevt, " ch%u[st=%u vol=%u per=%u len=%u]", ch, m.chipset.aud_state[ch],
                        m.chipset.aud_vol[ch], m.chipset.aud_per[ch], m.chipset.aud_len[ch]);
            fprintf(fevt, " L=%d R=%d\n", l, r);
            s_dma = dma; s_intena = ie; s_intreq = ir;
            for (ch = 0; ch < 4; ch++) { s_vol[ch] = m.chipset.aud_vol[ch]; s_per[ch] = m.chipset.aud_per[ch]; s_len[ch] = m.chipset.aud_len[ch]; s_state[ch] = m.chipset.aud_state[ch]; }
        }
    }
}

int main(int argc, char **argv)
{
    FILE *f; am_audio_sink_t sink; char path[1024];
    if (argc < 6) { fprintf(stderr, "usage: run_audiotap <rom> <adf> <END_FRAME> <FROM_FRAME> <out> [HOLD_MS]\n"); return 1; }
    f = fopen(argv[1], "rb"); if (!f) return 2; if (fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f) return 2; if (fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    end_frame = (uint32_t)atol(argv[3]); from_frame = (uint32_t)atol(argv[4]);
    if (argc > 6) hold_ms = atof(argv[6]);
    hold_taps = (uint64_t)(hold_ms * TAP_HZ / 1000.0);
    snprintf(path, sizeof path, "%s.raw", argv[5]); fraw = fopen(path, "wb");
    snprintf(path, sizeof path, "%s.evt", argv[5]); fevt = fopen(path, "w");
    if (!fraw || !fevt) return 2;
    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    sink.on_sample = on_sample; sink.ctx = NULL;
    if (am_machine_attach_audio_sink(&m, &sink) != AM_OK) return 3;
    while (m.timing.frame < end_frame) {
        in_window = (m.timing.frame >= from_frame);
        if (am_machine_step(&m) != AM_OK) return 4;
    }
    if (same_run >= hold_taps) { n_hold_runs++; report_run("HOLD(open)", same_run_start_frame, same_run_start_cck, same_run); }
    if (zero_run >= hold_taps) { n_zero_runs++; report_run("ZERO(open)", zero_run_start_frame, zero_run_start_cck, zero_run); }
    printf("frames %u-%u: taps_in_window=%llu (%.1f s at %.1f pairs/s) hold_threshold_ms=%.1f hold_runs=%llu longest_hold_ms=%.1f zero_runs=%llu longest_zero_ms=%.1f\n",
           from_frame, end_frame, (unsigned long long)taps_win, (double)taps_win / TAP_HZ, TAP_HZ, hold_ms,
           (unsigned long long)n_hold_runs, (double)longest_hold_taps * 1000.0 / TAP_HZ,
           (unsigned long long)n_zero_runs, (double)longest_zero_taps * 1000.0 / TAP_HZ);
    fclose(fraw); fclose(fevt);
    return 0;
}
