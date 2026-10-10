/*
 * smp_lprof.c -- R0537 (ADR-0076; specs/line_profile.md 2.3). The line profile, core 0 only. Compiled -fno-lto (as smp_bar.c is) so
 * that tests/check_line_profile.sh reads real machine code. Only with AMINDS_LINE_PROFILE.
 *
 * The model's two stamp sites (src/machine/am_bus.c, the exception E-LPROF) call am_lprof_den_begin/_end around Denise's replay and
 * am_lprof_span_begin/_end around Paula's process; the HAL calls the span functions around the display sink's callbacks and
 * around drain(). Between the replays of two consecutive lines is one INTERVAL; the quantities of ADR-0076 D4 are taken from it.
 */
#include <stdint.h>
#include <stddef.h>
#include "uart0.h"
#include "am_pmu_rpi4.h"
#include "smp_lprof.h"

#ifndef LP_HOST_SEAM
static inline uint64_t lp_cyc(void) { return am_pmu_rpi4_cycles_sync(); }
#endif

typedef struct { uint64_t n, i, d, p, r, h, np, nr, nh; } lp_cs_t;                 /* per class: lines, interval, D', P', R', H', span pairs */
typedef struct { uint64_t sn, snw, mxn, mxnw, ro, pr, neg; } lp_xs_t;              /* pooled: record sizes, reset-only, paired, negative B */
typedef struct {
    uint32_t e[LP_NG][LP_E_NB];
    uint32_t eu_n[LP_NG], eo_n[LP_NG];
    uint64_t eu_s[LP_NG], eo_s[LP_NG];                                              /* the underflow bin's sum of |e|, the overflow bin's sum of e */
    uint32_t mb[LP_M_NB + 1u], md[LP_M_NB + 1u];
} lp_hist_t;
typedef struct { lp_cs_t cs; lp_xs_t xs; lp_hist_t h; } lp_pend_t;                  /* one field's lines, class not yet known */
typedef struct { lp_cs_t cs[LP_NCLS]; lp_xs_t xs; lp_hist_t h; } lp_win_t;          /* the window: histograms of the OFF classes pooled */

static struct {
    int      on;
    int64_t  d_in, d_out, s_in, s_out;                  /* the calibration (zero while calibrating) */
    uint64_t tb, te_prev, serial_prev;                  /* the stamps: the begin read, the previous replay's end read and serial */
    int64_t  d_prev;                                    /* the previous line's calibrated D */
    unsigned have_te, have_d, open_d, bad;
    uint64_t t_span[LP_NSPAN], sp_acc[LP_NSPAN], sp_n[LP_NSPAN];
    unsigned open_s[LP_NSPAN];
    uint64_t last_d;                                    /* the raw D' of the last line (the calibration reads it) */
    uint64_t cal_merge, cal_dtot, cal_stot, cal_dmin, cal_dmax, cal_smin, cal_smax;
    int64_t  cal_din_mean, cal_sin_mean;
    const am_display_sink_t *orig;
} g_lp;
static lp_pend_t g_pend;
static lp_win_t  g_win;
static am_display_sink_t g_lp_disp;

/* ---- the stamps ---------------------------------------------------------------------------------------------------- */
/* The begin stamp is the LAST thing its function does and the end stamp the FIRST: what lies between the two reads is the call, the
 * bracketed code, and the two calls' edges, which the calibration measures empty (d_in, s_in). Everything else - the pairing, the
 * sums, the histograms - runs after the end read and so lands in the next interval, where the calibration (d_out, s_out) takes it. */
void am_lprof_den_begin(void)
{
    if (!g_lp.on) { return; }
    if (g_lp.open_d) { g_lp.bad++; }
    g_lp.open_d = 1u;
    g_lp.tb = lp_cyc();
}

static unsigned lp_ebin(int64_t e)                      /* 0 .. LP_E_NB-1 inside the range; LP_E_NB = overflow, LP_E_NB+1 = underflow */
{
    if (e < -(int64_t)LP_E_LO) { return LP_E_NB + 1u; }
    if (e >= (int64_t)((LP_E_NB << LP_E_SH)) - (int64_t)LP_E_LO) { return LP_E_NB; }
    return (unsigned)((e + (int64_t)LP_E_LO) >> LP_E_SH);
}

static unsigned lp_mbin(int64_t v)
{
    if (v < 0) { return 0u; }
    return (v >> LP_M_SH) < (int64_t)LP_M_NB ? (unsigned)(v >> LP_M_SH) : LP_M_NB;
}

static void lp_e_add(lp_hist_t *h, unsigned g, int64_t e)
{
    const unsigned b = lp_ebin(e);

    if (b == LP_E_NB + 1u)      { h->eu_n[g]++; h->eu_s[g] += (uint64_t)(-e); }
    else if (b == LP_E_NB)      { h->eo_n[g]++; h->eo_s[g] += (uint64_t)e; }
    else                        { h->e[g][b]++; }
}

static void lp_line(uint64_t te, unsigned reset_only, unsigned n, unsigned nw, uint64_t serial)
{
    lp_pend_t *const q = &g_pend;
    const uint64_t d_raw = te - g_lp.tb;
    unsigned k;

    g_lp.last_d = d_raw;
    if (!g_lp.open_d) { g_lp.bad++; }
    g_lp.open_d = 0u;
    for (k = 0u; k < LP_NSPAN; k++) {
        if (g_lp.open_s[k]) { g_lp.bad++; }
    }
    if (reset_only) {                                   /* not a line: the replay did not run; the next pairing is void */
        q->xs.ro++;
        g_lp.have_d = 0u;
    } else {
        const int64_t dc = (int64_t)d_raw - g_lp.d_in;

        q->cs.n++;
        q->cs.d += d_raw;
        q->xs.sn += n;
        q->xs.snw += nw;
        if (n > q->xs.mxn) { q->xs.mxn = n; }
        if (nw > q->xs.mxnw) { q->xs.mxnw = nw; }
        q->h.md[lp_mbin(dc)]++;
        if (g_lp.have_te) {
            const uint64_t iv = g_lp.tb - g_lp.te_prev;
            const uint64_t np = g_lp.sp_n[LP_SPAN_PAULA], nr = g_lp.sp_n[LP_SPAN_PRES], nh = g_lp.sp_n[LP_SPAN_DRAIN];
            const uint64_t pr = g_lp.sp_acc[LP_SPAN_PAULA], rr = g_lp.sp_acc[LP_SPAN_PRES], hr = g_lp.sp_acc[LP_SPAN_DRAIN];
            const int64_t bc = (int64_t)iv - (int64_t)(pr + rr + hr) - g_lp.d_out - (int64_t)(np + nr + nh) * g_lp.s_out;

            q->cs.i += iv; q->cs.p += pr; q->cs.r += rr; q->cs.h += hr; q->cs.np += np; q->cs.nr += nr; q->cs.nh += nh;
            q->h.mb[lp_mbin(bc)]++;
            if (bc < 0) { q->xs.neg++; }
            if (g_lp.have_d && serial == g_lp.serial_prev + 1u) {
                const int64_t e1 = g_lp.d_prev - bc;
                const int64_t e2 = e1 + (int64_t)pr - (int64_t)np * g_lp.s_in;
                const int64_t e3 = e2 + (int64_t)rr - (int64_t)nr * g_lp.s_in;
                const int64_t e4 = e3 + (int64_t)hr - (int64_t)nh * g_lp.s_in;

                lp_e_add(&q->h, 0u, e1); lp_e_add(&q->h, 1u, e2); lp_e_add(&q->h, 2u, e3); lp_e_add(&q->h, 3u, e4);
                q->xs.pr++;
            }
        }
        g_lp.d_prev = dc;
        g_lp.have_d = 1u;
        g_lp.serial_prev = serial;
    }
    for (k = 0u; k < LP_NSPAN; k++) { g_lp.sp_acc[k] = 0u; g_lp.sp_n[k] = 0u; }
    g_lp.te_prev = te;
    g_lp.have_te = 1u;
}

void am_lprof_den_end(unsigned reset_only, unsigned n, unsigned n_words, uint64_t serial)
{
    const uint64_t te = lp_cyc();

    if (!g_lp.on) { return; }
    lp_line(te, reset_only, n, n_words, serial);
}

void am_lprof_span_begin(unsigned kind)
{
    if (!g_lp.on) { return; }
    if (kind >= LP_NSPAN) { g_lp.bad++; return; }
    if (g_lp.open_s[kind]) { g_lp.bad++; }
    g_lp.open_s[kind] = 1u;
    g_lp.t_span[kind] = lp_cyc();
}

void am_lprof_span_end(unsigned kind)
{
    const uint64_t t = lp_cyc();

    if (!g_lp.on) { return; }
    if (kind >= LP_NSPAN || !g_lp.open_s[kind]) { g_lp.bad++; return; }
    g_lp.open_s[kind] = 0u;
    g_lp.sp_acc[kind] += t - g_lp.t_span[kind];
    g_lp.sp_n[kind]++;
}

/* ---- the field merge ----------------------------------------------------------------------------------------------- */
static void lp_cs_add(lp_cs_t *a, const lp_cs_t *b)
{
    a->n += b->n; a->i += b->i; a->d += b->d; a->p += b->p; a->r += b->r; a->h += b->h;
    a->np += b->np; a->nr += b->nr; a->nh += b->nh;
}

static void lp_zero_pend(void) { __builtin_memset(&g_pend, 0, sizeof g_pend); }
static void lp_zero_win(void) { __builtin_memset(&g_win, 0, sizeof g_win); }

/* A field's lines go into the window of their class if the field is counted (smp_bar.c's own rule: `counted`), and are dropped if not;
 * the pending set is always emptied. The e and marginal histograms are the OFF classes' (A, B); the ON classes' sums are kept. */
void smp_lprof_field(unsigned cls, unsigned counted)
{
    if (counted && cls < LP_NCLS) {
        lp_xs_t *const x = &g_win.xs;
        unsigned g, i;

        lp_cs_add(&g_win.cs[cls], &g_pend.cs);
        x->sn += g_pend.xs.sn; x->snw += g_pend.xs.snw; x->ro += g_pend.xs.ro; x->pr += g_pend.xs.pr; x->neg += g_pend.xs.neg;
        if (g_pend.xs.mxn > x->mxn) { x->mxn = g_pend.xs.mxn; }
        if (g_pend.xs.mxnw > x->mxnw) { x->mxnw = g_pend.xs.mxnw; }
        if (cls < LP_OFF_CLASSES) {
            for (g = 0u; g < LP_NG; g++) {
                for (i = 0u; i < LP_E_NB; i++) { g_win.h.e[g][i] += g_pend.h.e[g][i]; }
                g_win.h.eu_n[g] += g_pend.h.eu_n[g]; g_win.h.eo_n[g] += g_pend.h.eo_n[g];
                g_win.h.eu_s[g] += g_pend.h.eu_s[g]; g_win.h.eo_s[g] += g_pend.h.eo_s[g];
            }
            for (i = 0u; i <= LP_M_NB; i++) { g_win.h.mb[i] += g_pend.h.mb[i]; g_win.h.md[i] += g_pend.h.md[i]; }
        }
    }
    lp_zero_pend();
}

/* ---- formatting ---------------------------------------------------------------------------------------------------- */
static void lp_put_dec(uint64_t v)
{
    char b[21];
    unsigned i = sizeof b - 1u;

    b[i] = '\0';
    do { b[--i] = (char)('0' + (v % 10u)); v /= 10u; } while (v != 0u);
    uart0_puts(&b[i]);
}

static void lp_put_kv(const char *k, uint64_t v) { uart0_puts(k); lp_put_dec(v); }

static void lp_put_cs(const char *tag, const lp_cs_t *c)
{
    uart0_puts(tag);
    lp_put_dec(c->n);  uart0_puts("/"); lp_put_dec(c->i);  uart0_puts("/"); lp_put_dec(c->d);  uart0_puts("/");
    lp_put_dec(c->p);  uart0_puts("/"); lp_put_dec(c->r);  uart0_puts("/"); lp_put_dec(c->h);  uart0_puts("/");
    lp_put_dec(c->np); uart0_puts("/"); lp_put_dec(c->nr); uart0_puts("/"); lp_put_dec(c->nh);
}

void smp_lprof_status_field(void)
{
    if (!g_lp.on) {
        uart0_puts(" lp=void");
        return;
    }
    lp_put_cs(" lp: A=", &g_win.cs[0]);
    lp_put_cs(" B=", &g_win.cs[1]);
    lp_put_cs(" 1=", &g_win.cs[2]);
    lp_put_cs(" 3=", &g_win.cs[3]);
    uart0_puts(" rec="); lp_put_dec(g_win.xs.sn); uart0_puts("/"); lp_put_dec(g_win.xs.snw);
    uart0_puts("/"); lp_put_dec(g_win.xs.mxn); uart0_puts("/"); lp_put_dec(g_win.xs.mxnw);
    lp_put_kv(" ro=", g_win.xs.ro);
    lp_put_kv(" pr=", g_win.xs.pr);
    lp_put_kv(" neg=", g_win.xs.neg);
    lp_put_kv(" bad=", g_lp.bad);
}

static void lp_put_bins(const uint32_t *b, unsigned nb)    /* the non-zero bins, ascending: index:count, comma-separated */
{
    unsigned i, first = 1u;

    uart0_puts(" b=");
    for (i = 0u; i < nb; i++) {
        if (b[i] != 0u) {
            if (!first) { uart0_puts(","); }
            lp_put_dec(i); uart0_puts(":"); lp_put_dec(b[i]);
            first = 0u;
        }
    }
    if (first) { uart0_puts("-"); }
}

void smp_lprof_after_status(uint64_t secs)
{
    unsigned g;
    uint64_t total;
    unsigned i;
    static const char k_e[LP_NG][4] = { "e1", "e2", "e3", "e4" };

    if (!g_lp.on) {
        return;
    }
    for (g = 0u; g < LP_NG; g++) {
        total = (uint64_t)g_win.h.eu_n[g] + g_win.h.eo_n[g];
        for (i = 0u; i < LP_E_NB; i++) { total += g_win.h.e[g][i]; }
        uart0_puts("[LP] t="); lp_put_dec(secs); uart0_puts("s "); uart0_puts(k_e[g]);
        lp_put_kv(" n=", total);
        uart0_puts(" u="); lp_put_dec(g_win.h.eu_n[g]); uart0_puts("/"); lp_put_dec(g_win.h.eu_s[g]);
        uart0_puts(" o="); lp_put_dec(g_win.h.eo_n[g]); uart0_puts("/"); lp_put_dec(g_win.h.eo_s[g]);
        lp_put_bins(g_win.h.e[g], LP_E_NB);
        uart0_puts("\n");
    }
    for (g = 0u; g < 2u; g++) {
        const uint32_t *const m = g == 0u ? g_win.h.mb : g_win.h.md;

        total = 0u;
        for (i = 0u; i <= LP_M_NB; i++) { total += m[i]; }
        uart0_puts("[LP] t="); lp_put_dec(secs); uart0_puts(g == 0u ? "s mb" : "s md");
        lp_put_kv(" n=", total);
        lp_put_kv(" o=", m[LP_M_NB]);
        lp_put_bins(m, LP_M_NB);
        uart0_puts("\n");
    }
    lp_zero_win();
}

/* ---- the display sink's wrapper: the presentation span (R) ---------------------------------------------------------- */
static void lp_on_line(void *ctx, const am_display_line_t *line)
{
    (void)ctx;
    am_lprof_span_begin(LP_SPAN_PRES);
    g_lp.orig->on_line(g_lp.orig->ctx, line);
    am_lprof_span_end(LP_SPAN_PRES);
}

static void lp_on_frame(void *ctx)
{
    (void)ctx;
    am_lprof_span_begin(LP_SPAN_PRES);
    g_lp.orig->on_frame(g_lp.orig->ctx);
    am_lprof_span_end(LP_SPAN_PRES);
}

const am_display_sink_t *smp_lprof_wrap_display(const am_display_sink_t *d)
{
    if (d == NULL || !g_lp.on) {
        return d;
    }
    g_lp.orig = d;
    g_lp_disp.on_line = (d->on_line != NULL) ? lp_on_line : NULL;
    g_lp_disp.on_frame = (d->on_frame != NULL) ? lp_on_frame : NULL;
    g_lp_disp.ctx = NULL;
    return &g_lp_disp;
}

/* ---- the calibration (Francesco's Q5 (a)): the profile's own cost, measured on the board before the machine exists ---------- */
static void lp_reset_state(void)
{
    unsigned k;

    g_lp.have_te = g_lp.have_d = g_lp.open_d = 0u;
    for (k = 0u; k < LP_NSPAN; k++) { g_lp.open_s[k] = 0u; g_lp.sp_acc[k] = 0u; g_lp.sp_n[k] = 0u; }
    lp_zero_pend();
    lp_zero_win();
}

void smp_lprof_calibrate(int bar_on)
{
    uint64_t t0, t1, a0, v, dsum = 0u, ssum = 0u;
    uint64_t dmin = ~0ull, dmax = 0u, smin = ~0ull, smax = 0u;
    unsigned i;

    if (!bar_on) {
        uart0_puts("[LP] void reason=bar\n");
        return;
    }
    g_lp.d_in = g_lp.d_out = g_lp.s_in = g_lp.s_out = 0;
    g_lp.bad = 0u;
    lp_reset_state();
    g_lp.on = 1;                                                      /* the stamps run from here, calibrated at the end */
    t0 = lp_cyc();                                                    /* the pair, back to back: its whole cost */
    for (i = 0u; i < LP_CAL_N; i++) { am_lprof_den_begin(); am_lprof_den_end(0u, 0u, 0u, (uint64_t)i + 1u); }
    t1 = lp_cyc();
    g_lp.cal_dtot = (t1 - t0) / LP_CAL_N;
    for (i = 0u; i < LP_CAL_N; i++) {                                  /* the same pair, its inside part: what lies between the two reads */
        am_lprof_den_begin(); am_lprof_den_end(0u, 0u, 0u, (uint64_t)i + 1u + LP_CAL_N);
        v = g_lp.last_d; dsum += v;
        if (v < dmin) { dmin = v; }
        if (v > dmax) { dmax = v; }
    }
    t0 = lp_cyc();
    for (i = 0u; i < LP_CAL_N; i++) { am_lprof_span_begin(LP_SPAN_PAULA); am_lprof_span_end(LP_SPAN_PAULA); }
    t1 = lp_cyc();
    g_lp.cal_stot = (t1 - t0) / LP_CAL_N;
    for (i = 0u; i < LP_CAL_N; i++) {
        a0 = g_lp.sp_acc[LP_SPAN_PAULA];
        am_lprof_span_begin(LP_SPAN_PAULA); am_lprof_span_end(LP_SPAN_PAULA);
        v = g_lp.sp_acc[LP_SPAN_PAULA] - a0; ssum += v;
        if (v < smin) { smin = v; }
        if (v > smax) { smax = v; }
    }
    t0 = lp_cyc();
    for (i = 0u; i < 64u; i++) { smp_lprof_field(0u, 1u); }
    t1 = lp_cyc();
    g_lp.cal_merge = (t1 - t0) / 64u;
    g_lp.cal_dmin = dmin; g_lp.cal_dmax = dmax; g_lp.cal_smin = smin; g_lp.cal_smax = smax;
    g_lp.cal_din_mean = (int64_t)(dsum / LP_CAL_N);
    g_lp.cal_sin_mean = (int64_t)(ssum / LP_CAL_N);
    g_lp.d_in = g_lp.cal_din_mean;
    g_lp.d_out = (int64_t)g_lp.cal_dtot > g_lp.d_in ? (int64_t)g_lp.cal_dtot - g_lp.d_in : 0;
    g_lp.s_in = g_lp.cal_sin_mean;
    g_lp.s_out = (int64_t)g_lp.cal_stot > g_lp.s_in ? (int64_t)g_lp.cal_stot - g_lp.s_in : 0;
    lp_reset_state();
    g_lp.bad = 0u;
    uart0_puts("[LP] cal");
    lp_put_kv(" n=", LP_CAL_N);
    lp_put_kv(" d_in=", g_lp.cal_dmin); lp_put_kv("/", (uint64_t)g_lp.cal_din_mean); lp_put_kv("/", g_lp.cal_dmax);
    lp_put_kv(" d_tot=", g_lp.cal_dtot);
    lp_put_kv(" s_in=", g_lp.cal_smin); lp_put_kv("/", (uint64_t)g_lp.cal_sin_mean); lp_put_kv("/", g_lp.cal_smax);
    lp_put_kv(" s_tot=", g_lp.cal_stot);
    lp_put_kv(" merge=", g_lp.cal_merge);
    uart0_puts("\n[LP] begin elo=-"); lp_put_dec(LP_E_LO);
    lp_put_kv(" esh=", LP_E_SH); lp_put_kv(" enb=", LP_E_NB);
    lp_put_kv(" msh=", LP_M_SH); lp_put_kv(" mnb=", LP_M_NB);
    lp_put_kv(" groups=", LP_NG);
    uart0_puts("\n");
    uart0_tx_flush();
}
