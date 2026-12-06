/*
 * flip_cal.c - R0546 (ADR-0084 D9, D10, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
 * specs/flip_core.md 9.1, 9.2): THE CALIBRATION IMAGE, CORE 0'S HALF. Contract: flip_cal.h. Core 2's half is the worker's mode CAL
 * (smp_flip_worker_main.c): step 0 (the six offsets 0 ... 2,560, 2 s each, twice) and Phase A (steps 1-20, 6 s each, buffer 0 at the target and
 * buffer 1 2,000 us after its issue, every period, phi_1 = -10,000 + 1,000 (step - 1) us), looping until power-off.
 *
 * [R0550 (ADR-0058 A3), annotation only: the calibration image is a frozen instrument and keeps its 640-wide patterns; in a 672-wide buffer they occupy columns 0..639 and the rest stays as the boot clear left it (zero). It is not rebuilt for the sitting.]
 * [R0579 (ADR-0058 A5, RATIFIED by Francesco 2026-12-04), annotation only: the patterns are drawn to the GRANTED width (cal_fill's loops and cal_rect read g_cal_fb->width), so in a 784-wide buffer the stripes and the black of buffers 2-5 reach column 783 and the ruler, box and digits keep their 640-wide positions (R0550's note above said the rest stays zero: the stripes' loop says otherwise; noted, the code unchanged). The image is not rebuilt for R0579's sitting.]
 * [R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; spec FH-10.1), annotation only: the calibration image keeps the ladder's 512 rung (FB_FIRST_RUNG is 3 only in a flip image WITHOUT AM_CORES_FLIP_CAL, am_fb_rpi4.c), so its buffers stay 512 rows tall and step 0's six offsets 0 ... 2,560 (the y values printed below) are the 512 frame's; the tall frame's 572-row offsets are not calibrated by it (recorded as Gate 3's D-1). The image is not rebuilt for R0581's sitting.]
 * THE PATTERNS (SPEC 9.1), 640 x 512 XRGB8888 with R in the low byte (am_fb_rpi4.c's expand_12_to_xrgb8888), clipped to the granted geometry:
 *   buffers 0 and 1  vertical stripes of 32 columns, white where (c / 32) % 2 == 0 (buffer 0) or ((c + 32) / 32) % 2 == 0 (buffer 1);
 *                    the RULER, identical in both: columns 0-47 black, a white tick (rows r, r + 1, columns 24-47) at every 32nd row and the row number
 *                    in 8x8 digits scaled x2 at rows r + 3 ... r + 18 every 64 rows; the STEP LABEL, identical in both, columns 48-239, rows 0-47 black
 *                    with "STEP nn" at 3x scale (redrawn into both at each step boundary: it may tear while drawn, it adds no boundary); the BOX,
 *                    columns 240-399, rows 192-319 black, a white "A" (buffer 0) or "B" (buffer 1) at 8x scale in its middle
 *   buffers 2-5      a full-screen digit "2" ... "5" (white on black, 8x8 at 56x), shown by step 0 only
 * The 8x8 glyphs below are this file's own drawing (plain block letters; no font was copied). Every buffer is cleaned to RAM after it is drawn (dc
 * cvac at CTR_EL0's line size, dsb sy: ADR-0052 A1's contract, nothing the display reads is dirty in a cache).
 *
 * THE LINES (SPEC 9.2; the only core-0 output after the start; read by releases/R0546_Flip_Core/tests/host/flip_cal_reading.py):
 *   [R0546 CAL] grant virt_h=<rows> buffers=<n> height=<h> pitch=<bytes>[ rerequest=1024]
 *   [R0546 CAL] started (buffers=<n> mode=CAL)
 *   [R0546 CAL] anchored period_us=<N> r12=<ticks>            or   [R0546 CAL] anchor refused period_us=<N> (the configured period)
 *   [R0546 CAL] step 0 round <r>/2 y=0:<echo> y=512:<echo> ... y=2560:<echo>      (<echo> the echoed y, or "failed")
 *   [R0546 CAL] step <N>/20 phi=<us> fl=<n> fskew=<min>/<p50>/<p99>/<max> frt=<min>/<p50>/<p99>/<max> hrt=<min>/<max> fL=<us> fanc=<us>
 *               fsync=<n> fsp=<median>/<max> fmis=<n> hfail=<n> hage_ms=<ms> throttled=0x<8 hex> temp_mC=<n>
 *   [R0546 CAL] table begin sweep=<k> ... [R0546 CAL] table step <N>/20 <the step's fields> ... [R0546 CAL] table end      (after step 20)
 *   fl, fsync, fmis and hfail are the step's own counts (differences of the cumulative counters); the other fields are the step's window. The
 *   health fields (beyond SPEC 9.2's list) are there for validity rule VA2 (`throttled` = 0 throughout the capture) and the reading's age.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>
#include "flip_cal.h"
#include "smp_flip_ctx.h"
#include "uart0.h"

#define CAL_WHITE 0x00FFFFFFu
#define CAL_BLACK 0x00000000u

static const uint8_t k_glyph_digit[10][8] = {
    {0x3C, 0x66, 0x6E, 0x76, 0x66, 0x66, 0x3C, 0x00}, {0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00},
    {0x3C, 0x66, 0x06, 0x0C, 0x30, 0x60, 0x7E, 0x00}, {0x3C, 0x66, 0x06, 0x1C, 0x06, 0x66, 0x3C, 0x00},
    {0x0C, 0x1C, 0x3C, 0x6C, 0x7E, 0x0C, 0x0C, 0x00}, {0x7E, 0x60, 0x7C, 0x06, 0x06, 0x66, 0x3C, 0x00},
    {0x3C, 0x60, 0x7C, 0x66, 0x66, 0x66, 0x3C, 0x00}, {0x7E, 0x06, 0x0C, 0x18, 0x30, 0x30, 0x30, 0x00},
    {0x3C, 0x66, 0x66, 0x3C, 0x66, 0x66, 0x3C, 0x00}, {0x3C, 0x66, 0x66, 0x3E, 0x06, 0x0C, 0x38, 0x00}};
static const uint8_t k_glyph_A[8] = {0x18, 0x3C, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x00};
static const uint8_t k_glyph_B[8] = {0x7C, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x7C, 0x00};
static const uint8_t k_glyph_S[8] = {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C, 0x00};
static const uint8_t k_glyph_T[8] = {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00};
static const uint8_t k_glyph_E[8] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E, 0x00};
static const uint8_t k_glyph_P[8] = {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60, 0x00};

static am_fb_rpi4_t *g_cal_fb;
static uint32_t g_cal_nbuf;

/* ---- printing (core 0 owns the UART; uart0_tx_drain sends the ring) ---- */
static void cal_dec(uint64_t v)
{
    char b[24]; int i = 0;
    do { b[i++] = (char)('0' + (v % 10u)); v /= 10u; } while (v != 0u && i < 23);
    while (i > 0) uart0_putc(b[--i]);
}
static void cal_sdec(int64_t v) { if (v < 0) { uart0_putc('-'); cal_dec((uint64_t)(-v)); } else cal_dec((uint64_t)v); }
static void cal_hex32(uint32_t v)
{
    static const char d[] = "0123456789abcdef"; int s;
    for (s = 28; s >= 0; s -= 4) uart0_putc(d[(v >> s) & 0xFu]);
}

/* ---- drawing ---- */
static volatile uint32_t *cal_buf(uint32_t i) { return (volatile uint32_t *)((uintptr_t)g_cal_fb->base + (uintptr_t)i * g_cal_fb->height * g_cal_fb->pitch); }
static void cal_rect(uint32_t b, uint32_t x0, uint32_t y0, uint32_t w, uint32_t h, uint32_t colour)
{
    uint32_t x, y;
    volatile uint32_t *base = cal_buf(b);
    for (y = y0; y < y0 + h && y < g_cal_fb->height; y++)
        for (x = x0; x < x0 + w && x < g_cal_fb->width; x++)
            *(volatile uint32_t *)((uintptr_t)base + (uintptr_t)y * g_cal_fb->pitch + (uintptr_t)x * 4u) = colour;
}
static void cal_glyph(uint32_t b, const uint8_t *g, uint32_t x0, uint32_t y0, uint32_t scale)
{
    uint32_t r, c;
    for (r = 0u; r < 8u; r++)
        for (c = 0u; c < 8u; c++)
            if (g[r] & (0x80u >> c)) cal_rect(b, x0 + c * scale, y0 + r * scale, scale, scale, CAL_WHITE);
}
static void cal_clean(uint32_t b, uint32_t y0, uint32_t rows)
{
    uint64_t ctr; uintptr_t p, end, stride;
    __asm__ volatile("mrs %0, ctr_el0" : "=r"(ctr));
    stride = (uintptr_t)4u << ((uint32_t)(ctr >> 16) & 0xFu);           /* CTR_EL0.DminLine, as am_fb_rpi4.c derives it */
    p = (uintptr_t)cal_buf(b) + (uintptr_t)y0 * g_cal_fb->pitch;
    end = p + (uintptr_t)rows * g_cal_fb->pitch;
    __asm__ volatile("dsb sy" ::: "memory");
    for (p &= ~(stride - 1u); p < end; p += stride) __asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");
    __asm__ volatile("dsb sy" ::: "memory");
}
/* the step label, "STEP nn", identically into buffers 0 and 1, then cleaned */
static void cal_label(uint32_t step)
{
    uint32_t b;
    for (b = 0u; b < 2u; b++) {
        cal_rect(b, 48u, 0u, 192u, 48u, CAL_BLACK);
        cal_glyph(b, k_glyph_S, 60u, 12u, 3u); cal_glyph(b, k_glyph_T, 84u, 12u, 3u); cal_glyph(b, k_glyph_E, 108u, 12u, 3u); cal_glyph(b, k_glyph_P, 132u, 12u, 3u);
        cal_glyph(b, k_glyph_digit[(step / 10u) % 10u], 180u, 12u, 3u); cal_glyph(b, k_glyph_digit[step % 10u], 204u, 12u, 3u);
        cal_clean(b, 0u, 48u);
    }
}
static void cal_fill(void)
{
    uint32_t b, x, y, r;
    for (b = 0u; b < 2u && b < g_cal_nbuf; b++) {
        volatile uint32_t *base = cal_buf(b);
        for (y = 0u; y < g_cal_fb->height; y++)
            for (x = 0u; x < g_cal_fb->width; x++)
                *(volatile uint32_t *)((uintptr_t)base + (uintptr_t)y * g_cal_fb->pitch + (uintptr_t)x * 4u) =
                    ((((x + 32u * b) / 32u) % 2u) == 0u) ? CAL_WHITE : CAL_BLACK;
        cal_rect(b, 0u, 0u, 48u, g_cal_fb->height, CAL_BLACK);                     /* the ruler */
        for (r = 0u; r < g_cal_fb->height; r += 32u) cal_rect(b, 24u, r, 24u, 2u, CAL_WHITE);
        for (r = 0u; r + 19u <= g_cal_fb->height; r += 64u) {
            cal_glyph(b, k_glyph_digit[(r / 100u) % 10u], 0u, r + 3u, 2u);
            cal_glyph(b, k_glyph_digit[(r / 10u) % 10u], 16u, r + 3u, 2u);
            cal_glyph(b, k_glyph_digit[r % 10u], 32u, r + 3u, 2u);
        }
        cal_rect(b, 240u, 192u, 160u, 128u, CAL_BLACK);                           /* the box and its letter */
        cal_glyph(b, b == 0u ? k_glyph_A : k_glyph_B, 288u, 224u, 8u);
        cal_clean(b, 0u, g_cal_fb->height);
    }
    for (b = 2u; b < g_cal_nbuf; b++) {                                            /* buffers 2-5: a full-screen digit */
        cal_rect(b, 0u, 0u, g_cal_fb->width, g_cal_fb->height, CAL_BLACK);
        cal_glyph(b, k_glyph_digit[b], 96u, 32u, 56u);
        cal_clean(b, 0u, g_cal_fb->height);
    }
    cal_label(0u);
}

/* ---- the stat cell (seqlock reader, as main.c's fc_read_stat) ---- */
static int cal_read(uint64_t *v)
{
    unsigned tries, i;
    for (tries = 0u; tries < 8u; tries++) {
        uint64_t s0 = atomic_load_explicit(&g_flip_shared.stat.seq, memory_order_acquire), s1;
        if (s0 & 1u) continue;
        for (i = 0u; i < (unsigned)FS_NV; i++) v[i] = ((const volatile uint64_t *)g_flip_shared.stat.v)[i];
        atomic_thread_fence(memory_order_acquire);
        s1 = atomic_load_explicit(&g_flip_shared.stat.seq, memory_order_relaxed);
        if (s0 == s1) return 1;
    }
    return 0;
}

/* one step's fields, as the step line and the table print them */
typedef struct { uint64_t fl, sk[4], rt[4], hrt[2], fL, fanc, fsync, sp[2], fmis, hfail, hage, thr, temp; int64_t phi; } cal_step_t;
static cal_step_t g_cal_table[21];
static void cal_put_step(uint32_t step, const cal_step_t *s)
{
    uart0_puts(" "); cal_dec(step); uart0_puts("/20 phi="); cal_sdec(s->phi);
    uart0_puts(" fl="); cal_dec(s->fl);
    uart0_puts(" fskew="); cal_sdec((int64_t)s->sk[0]); uart0_puts("/"); cal_sdec((int64_t)s->sk[1]); uart0_puts("/"); cal_sdec((int64_t)s->sk[2]); uart0_puts("/"); cal_sdec((int64_t)s->sk[3]);
    uart0_puts(" frt="); cal_dec(s->rt[0]); uart0_puts("/"); cal_dec(s->rt[1]); uart0_puts("/"); cal_dec(s->rt[2]); uart0_puts("/"); cal_dec(s->rt[3]);
    uart0_puts(" hrt="); cal_dec(s->hrt[0]); uart0_puts("/"); cal_dec(s->hrt[1]);
    uart0_puts(" fL="); cal_dec(s->fL); uart0_puts(" fanc="); cal_dec(s->fanc); uart0_puts(" fsync="); cal_dec(s->fsync);
    uart0_puts(" fsp="); cal_dec(s->sp[0]); uart0_puts("/"); cal_dec(s->sp[1]);
    uart0_puts(" fmis="); cal_dec(s->fmis); uart0_puts(" hfail="); cal_dec(s->hfail); uart0_puts(" hage_ms="); cal_dec(s->hage);
    uart0_puts(" throttled=0x"); cal_hex32((uint32_t)s->thr); uart0_puts(" temp_mC="); cal_dec(s->temp);
    uart0_puts("\n");
}

void flip_cal_run(am_fb_rpi4_t *fb)
{
    fc_ctl_t *c = &g_flip_shared.ctl;
    static uint64_t v[FS_NV];
    uint64_t last_win = 0u, prev_fl = 0u, prev_fsync = 0u, prev_fmis = 0u, prev_hfail = 0u, sweep = 0u, freq, now;
    uint32_t n, shown, j;
    int said_state = 0;

    g_cal_fb = fb;
    n = (fb != NULL && fb->fc_virt_h != 0u && fb->height != 0u) ? fb->fc_virt_h / fb->height : 0u;
    if (n > AM_FB_RPI4_FC_NREQ) n = AM_FB_RPI4_FC_NREQ;   /* step 0 tests every requested buffer (D9.4) */
    g_cal_nbuf = n;
    uart0_puts("[R0546 CAL] grant virt_h="); cal_dec(fb != NULL ? fb->fc_virt_h : 0u); uart0_puts(" buffers="); cal_dec(n);
    uart0_puts(" height="); cal_dec(fb != NULL ? fb->height : 0u); uart0_puts(" pitch="); cal_dec(fb != NULL ? fb->pitch : 0u);
    if (fb != NULL && fb->fc_rerequest) uart0_puts(" rerequest=1024");
    uart0_puts("\n");
    if (fb == NULL || !fb->ready || n < 2u) {
        uart0_puts("[R0546 CAL] fewer than two buffers granted: the calibration cannot run (S1). Halting.\n");
        for (;;) (void)uart0_tx_drain();
    }
    cal_fill();
    shown = am_fb_rpi4_fc_shown(fb);
    c->nbuf = n; c->height = fb->height; c->pitch_bytes = (uint64_t)fb->pitch; c->hold_margin_us = AM_FC_MARGIN_US;
    c->phase_us = 0u; c->mode = FC_MODE_CAL; c->health_ms = AM_FC_HEALTH_MS; c->reanchor0 = AM_FC_N1; c->h_guard_us = AM_FC_CAL_H_GUARD_US;
    c->l_late_us = AM_FC_L_LATE_US; c->win_ms = AM_FC_WIN_MS; c->shown = shown;
    atomic_store_explicit(&g_flip_shared.back.back, fc_pack(0u, 1u << shown), memory_order_relaxed);
    g_fb_mbox_closed = 1;                 /* core 2 owns the property mailbox from here (ADR-0084 D3.2) */
    atomic_store_explicit(&c->start, 1u, memory_order_release);
    uart0_puts("[R0546 CAL] started (buffers="); cal_dec(n); uart0_puts(" mode=CAL)\n");
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    for (;;) {
        (void)uart0_tx_drain();
        if (!cal_read(v)) continue;
        if (!said_state && v[FS_STATE] != FC_STATE_NONE) {
            said_state = 1;
            uart0_puts(v[FS_STATE] == FC_STATE_ANCHORED ? "[R0546 CAL] anchored period_us=" : "[R0546 CAL] anchor refused period_us=");
            cal_dec(v[FS_PERIOD_US]);
            if (v[FS_STATE] == FC_STATE_ANCHORED) { uart0_puts(" r12="); cal_dec(v[FS_R12]); }
            uart0_puts("\n");
        }
        if (v[FS_WIN] == last_win) continue;
        last_win = v[FS_WIN];
        if (v[FS_STEP] == 0u) {
            static const char *const ys[6] = {"0", "512", "1024", "1536", "2048", "2560"};   /* the 512 frame's offsets (R0581: the calibration image keeps rung 2, header note) */
            uart0_puts("[R0546 CAL] step 0 round "); cal_dec(v[FS_S0_ROUND]); uart0_puts("/2");
            for (j = 0u; j < 6u; j++) {
                uart0_puts(" y="); uart0_puts(ys[j]); uart0_puts(":");
                if (v[FS_ECHO0 + j] == 0xFFFFFFFFu) uart0_puts("failed"); else cal_dec(v[FS_ECHO0 + j]);
            }
            uart0_puts("\n");
            if (v[FS_S0_ROUND] >= 2u) cal_label(1u);
        } else {
            uint32_t st = (uint32_t)v[FS_STEP];
            cal_step_t *s = &g_cal_table[st <= 20u ? st : 0u];
            __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(now) :: "memory");
            s->phi = -10000 + 1000 * ((int64_t)st - 1);
            s->fl = v[FS_FL] - prev_fl; s->fsync = v[FS_FSYNC] - prev_fsync; s->fmis = v[FS_FMIS] - prev_fmis; s->hfail = v[FS_HFAIL] - prev_hfail;
            s->sk[0] = v[FS_SK_MIN]; s->sk[1] = v[FS_SK_P50]; s->sk[2] = v[FS_SK_P99]; s->sk[3] = v[FS_SK_MAX];
            s->rt[0] = v[FS_RT_MIN]; s->rt[1] = v[FS_RT_P50]; s->rt[2] = v[FS_RT_P99]; s->rt[3] = v[FS_RT_MAX];
            s->hrt[0] = v[FS_HRT_MIN]; s->hrt[1] = v[FS_HRT_MAX]; s->fL = v[FS_FL_US]; s->fanc = v[FS_FANC_MAX];
            s->sp[0] = v[FS_SP_MED]; s->sp[1] = v[FS_SP_MAX]; s->thr = v[FS_THR]; s->temp = v[FS_TEMP];
            s->hage = ((now - v[FS_TREAD]) * 1000u) / (freq ? freq : 1u);
            uart0_puts("[R0546 CAL] step"); cal_put_step(st, s);
            if (st >= 20u) {
                uint32_t k;
                sweep++;
                uart0_puts("[R0546 CAL] table begin sweep="); cal_dec(sweep); uart0_puts("\n");
                for (k = 1u; k <= 20u; k++) { uart0_puts("[R0546 CAL] table step"); cal_put_step(k, &g_cal_table[k]); (void)uart0_tx_drain(); }
                uart0_puts("[R0546 CAL] table end\n");
            }
            cal_label(st >= 20u ? 1u : st + 1u);
        }
        prev_fl = v[FS_FL]; prev_fsync = v[FS_FSYNC]; prev_fmis = v[FS_FMIS]; prev_hfail = v[FS_HFAIL];
    }
}
