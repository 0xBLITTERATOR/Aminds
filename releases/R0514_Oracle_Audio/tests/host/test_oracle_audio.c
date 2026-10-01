/*
 * test_oracle_audio.c - R0514's suite, on synthetic streams (two tones,
 * 440 Hz and 3,520 Hz, 24 fields of 1,107 samples):
 *   T1 a stream against itself: exact, spectral worst 0 dB, PASS.
 *   T2 one sample changed, no events: FAIL exact.
 *   T3 the same change with an `A` event on its line: admitted, PASS.
 *   T4 the stream 1 % slow (detune): FAIL - exact everywhere, and spectral
 *      above 1 dB (the 3.5 kHz partial moves 35 Hz, a band is 6 % wide).
 *   T5 the stream at -0.5 dB: exact fails (samples differ), spectral within
 *      1 dB - and at -2 dB spectral fails too (the tolerance is the JND).
 *   T6 band spectrum: the two tones land in their 1/12-octave bands.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <unistd.h>
#include "oracle.h"
static int g_fail = 0, g_pass = 0;
#define CHECK(c, msg) do { if (c) { g_pass++; printf("  [PASS] %s\n", msg); } else { g_fail++; printf("  [FAIL] *** %s\n", msg); } } while (0)
#define FIELDS 24
#define N 1107
static int16_t sample(double t, double gain, double rate_scale) { double v = 0.4 * sin(2 * M_PI * 440.0 * t * rate_scale) + 0.2 * sin(2 * M_PI * 3520.0 * t * rate_scale); return (int16_t)(v * gain * 32767.0); }
static void write_pcm(const char *path, double gain, double rate_scale, long poke_index) {
    FILE *o = fopen(path, "wb"); long i;
    for (i = 0; i < (long)FIELDS * N; i++) { int16_t s = sample((double)i / AO_TAP_HZ, gain, rate_scale); if (i == poke_index) s = (int16_t)(s + 2000); unsigned char b[4] = { (unsigned char)(s & 255), (unsigned char)((uint16_t)s >> 8), (unsigned char)(s & 255), (unsigned char)((uint16_t)s >> 8) }; fwrite(b, 1, 4, o); }
    fclose(o);
}
static void write_manifest(const char *path) { FILE *o = fopen(path, "w"); int f; fputs("# synthetic\n", o); for (f = 0; f < FIELDS; f++) fprintf(o, "F %d 0 0 %d 312 0\n", f, N); fclose(o); }
static int run(const char *r, const char *n, const char *m, const char *e, double tol, ao_audio_report_t *rep) { FILE *o = tmpfile(); int rc = ao_audio_run(r, n, m, e, tol, -60.0, 1, 0xFFFFFFFFu, o, rep); fclose(o); return rc; }
int main(void) {
    char R[] = "/tmp/aoa_ref_XXXXXX", Nn[] = "/tmp/aoa_new_XXXXXX", M[] = "/tmp/aoa_man_XXXXXX", E[] = "/tmp/aoa_ev_XXXXXX"; ao_audio_report_t rep; int rc;
    close(mkstemp(R)); close(mkstemp(Nn)); close(mkstemp(M)); close(mkstemp(E));
    write_pcm(R, 1.0, 1.0, -1); write_manifest(M);
    printf("T1 self\n"); write_pcm(Nn, 1.0, 1.0, -1); rc = run(R, Nn, M, NULL, 1.0, &rep);
    CHECK(rc == 0 && rep.fields_exact == FIELDS && rep.worst_band_db == 0.0, "a stream against itself: every field exact, worst band 0 dB, PASS");
    printf("T2 one sample\n"); write_pcm(Nn, 1.0, 1.0, 5L * N + 500); rc = run(R, Nn, M, NULL, 1.0, &rep);
    CHECK(rc == 1 && rep.fields_failed_exact == 1 && rep.samples_rejected == 1, "one changed sample without an event: FAIL exact at one field");
    printf("T3 admitted by an event\n"); { FILE *o = fopen(E, "w"); fprintf(o, "A 5 %d\n", (int)(500.0 * 312.0 / N)); fclose(o); } rc = run(R, Nn, M, E, 1.0, &rep);
    CHECK(rc == 0 && rep.samples_admitted == 1 && rep.fields_admitted == 1, "the same sample with an A event on its line: admitted, PASS");
    printf("T4 detune 1 %%\n"); write_pcm(Nn, 1.0, 0.99, -1); rc = run(R, Nn, M, NULL, 1.0, &rep);
    CHECK(rc == 1 && rep.fields_failed_exact > 0, "1 % slow: FAIL exact");
    CHECK(rep.worst_band_db > 1.0, "1 % slow: a band moves more than 1 dB (worst printed below)");
    printf("      worst band %.2f dB at %.0f Hz\n", rep.worst_band_db, rep.worst_band_hz);
    printf("T5 level\n"); write_pcm(Nn, pow(10.0, -0.5 / 20.0), 1.0, -1); rc = run(R, Nn, M, NULL, 1.0, &rep);
    CHECK(rc == 1 && rep.fields_failed_spectral == 0 && rep.worst_band_db < 1.0, "-0.5 dB: exact fails, spectral within the 1 dB tolerance");
    write_pcm(Nn, pow(10.0, -2.0 / 20.0), 1.0, -1); rc = run(R, Nn, M, NULL, 1.0, &rep);
    CHECK(rc == 1 && rep.fields_failed_spectral == FIELDS && rep.worst_band_db > 1.5, "-2 dB: spectral fails every field");
    printf("T6 bands\n"); { static int16_t buf[2 * N]; double bands[AO_AUDIO_BANDS]; int i, k440 = (int)floor(12 * log2(440.0 / 100.0)), k3520 = (int)floor(12 * log2(3520.0 / 100.0)), kmax = 0, kmax2 = 0; double m1 = -300, m2 = -300;
      for (i = 0; i < N; i++) { int16_t s = sample((double)i / AO_TAP_HZ, 1.0, 1.0); buf[2 * i] = s; buf[2 * i + 1] = s; }
      ao_band_spectrum(buf, N, bands);
      { int klo = 0, khi = 0; double mlo = -300, mhi = -300; (void)kmax2; (void)m2; (void)kmax; (void)m1;
        for (i = 0; i < 40; i++) if (bands[i] > mlo) { mlo = bands[i]; klo = i; }        /* below 1 kHz: 100*2^(40/12) = 1,007 Hz */
        for (i = 40; i < AO_AUDIO_BANDS; i++) if (bands[i] > mhi) { mhi = bands[i]; khi = i; }
        CHECK(abs(klo - k440) <= 1 && abs(khi - k3520) <= 1, "each tone is the loudest band of its own region, within one band of leakage"); } }
    unlink(R); unlink(Nn); unlink(M); unlink(E);
    printf("\n%d passed, %d failed\n", g_pass, g_fail); printf(g_fail ? "%d TEST(S) FAILED\n" : "ALL TESTS PASSED\n", g_fail); return g_fail ? 1 : 0;
}
