/*
 * test_hal_boundary.c - R0520's machine-side suite (ADR-0068 D1, D2, D5, D6;
 * specs/hal_boundary.md Sec 6).
 *
 *   T1  sprites 0 and 2 overlapping on every line: a step-only driver (the
 *       board's shape, no line attached) and the line loop give the same
 *       CLXDAT after every boundary, bit 9 set (R-DN9's regression: before
 *       R0520 the step-only driver read 0000).
 *   T2  20,000 lines step-only: AM_OK and the closed-record FIFO empty
 *       throughout; with a line attached, the FIFO forced full fails the step
 *       with AM_ERROR_CAPACITY at the refused push's clock, Denise's and
 *       Paula's cursors past the record; the three line calls refuse a line
 *       that is not the machine's attached line.
 *   T6  a second am_line_attach while a line holds the taps is refused; the
 *       detach matches the owner pointer, even after a memset of the machine.
 *   T7  the line watch: LINE exactly at serial changes, FIELD exactly at frame
 *       changes; a machine reset inside the field callback, then the rebase:
 *       no spurious boundary (without the rebase there would be one).
 *   T8  the new-machine exporter against the Reference exporter on one script
 *       (an event at 0:0, at a field's line 0, a SKIPPED-late, a disk insert,
 *       a type-ahead overflow, an event due at (fields, 0), a late event
 *       pending at the end): identical E and F lines and counts.
 *   T9  direct steps between line calls with a line attached: CLXDAT merged
 *       at the step, the mask OR-accumulated, hashed by the next call's first
 *       barrier only; a RESET instruction and a machine reset clear it.
 *   T10 a reset before am_line_attach leaves no record for the first barrier;
 *       a reset after it is hashed by the first barrier; a detach between the
 *       two phases then a re-attach: the FIFO is emptied and the new barriers
 *       hash only new records.
 *   T12 a k-line step across the wrap gives exactly one FIELD from the watch.
 */
#define _POSIX_C_SOURCE 200809L
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

static am_machine_t g_a, g_b;

static void w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }
/* [R0555 / ADR-0085 D2 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): collision bits enter CLXDAT at the read, so the test's read
 * is the memory dispatch's two calls - the bus's sync (lines <= den_serial - 2), then the read effect. Amended where it lives. Was: the
 * read effect alone, the merge having run at the step's boundary.] */
static uint16_t clx_read(am_machine_t *m) { uint16_t v = 0xEEEEu; am_bus_clx_read_sync(&m->bus); (void)am_chipset_custom_read_effect(&m->chipset, AM_CHIPSET_CUSTOM_CLXDAT, &v); return v; }
static void sprite(am_machine_t *m, unsigned n, uint16_t pos, int arm)
{
    uint16_t b = (uint16_t)(0x140 + 8u * n);
    reg(m, (uint16_t)(b + 2u), 0u);           /* SPRxCTL: disarms */
    if (!arm) return;
    reg(m, b, pos); reg(m, (uint16_t)(b + 6u), 0xFFFFu); reg(m, (uint16_t)(b + 4u), 0xFFFFu);   /* POS, DATB, DATA (arms) */
}
/* the programme of R0518's suite and R0520's Gate 0 experiment: the 68000 in
 * BRA.S * at $0F00 (RESET ; BRA.S * at $0F10), an empty Copper list */
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&m->memory, 0);
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2's sort; ADR-0037 A3 C-DN13/C-DN15 and the ADR-0039 annotation N2, RATIFIED 2026-12-04; Gate 3 finding
     * G3-F2: this file is not in RE-10.2's named list): was no DIWSTRT write, the reset window (DIWSTRT = DIWSTOP = 0: HSTART 0, HSTOP 256), OPEN under
     * the old interval and CLOSED under the flip-flop (HSTART 0 never matches Denise's counter 2..455), so the sprite-sprite collisions this suite
     * reads at the boundaries never registered (C-CX1: only inside the window). HSTART = AM_DEN_PICTURE_END_P with DIWSTOP still 0 gives the old
     * horizontal span from the picture end to 256 (the gate's clear and the HSTART match on the same position, the clear first) and the old vertical 0..255. */
    reg(m, 0x08E, (uint16_t)AM_DEN_PICTURE_END_P);
    w16(m, 0x0F00u, 0x60FEu);
    w16(m, 0x0F10u, 0x4E70u); w16(m, 0x0F12u, 0x60FEu);
    w16(m, 0x2F00u, 0xFFFFu); w16(m, 0x2F02u, 0xFFFEu);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    m->cpu.pc = 0x0F00u;
    return 1;
}
static void resume(am_machine_t *m) { (void)am_memory_set_overlay(&m->memory, 0); m->cpu.pc = 0x0F00u; }
/* steps until the watch reports a closed line; returns the watch's bits, 0 on failure */
static unsigned step_to_boundary(am_machine_t *m, am_line_watch_t *w, am_status_t *st)
{
    unsigned long g;
    for (g = 0; g < 200000ul; g++) {
        unsigned r;
        *st = am_machine_step(m);
        if (*st != AM_OK) return 0u;
        r = am_line_watch_step(w, m);
        if (r & AM_LINE_WATCH_LINE) return r;
    }
    return 0u;
}

#define HN 1024
typedef struct { unsigned n; uint64_t h[HN]; uint64_t li[HN]; } bars_t;
static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h)
{
    bars_t *b = (bars_t *)ctx; (void)f; (void)v;
    if (b->n < HN) { b->h[b->n] = h; b->li[b->n] = li; b->n++; }
}
static bars_t g_b1, g_b2;

static char *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb"); char *b; long sz;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc((size_t)sz + 1u);
    if (!b || fread(b, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); free(b); return NULL; }
    fclose(f); b[sz] = 0; *n = (size_t)sz;
    return b;
}
/* the lines of a manifest that start with `pfx`, concatenated */
static char *lines_with(const char *text, const char *pfx, unsigned *count)
{
    size_t cap = strlen(text) + 1u, o = 0; char *out = malloc(cap); const char *p = text;
    *count = 0;
    if (!out) return NULL;
    while (*p) {
        const char *e = strchr(p, '\n'); size_t len = e ? (size_t)(e - p) + 1u : strlen(p);
        if (strncmp(p, pfx, strlen(pfx)) == 0) { memcpy(out + o, p, len); o += len; (*count)++; }
        p += len;
    }
    out[o] = 0;
    return out;
}

int main(void)
{
    printf("R0520 - the boundary in every step, the two phases, the line watch\n");

    printf("T1 a step-only driver and the line loop: CLXDAT after every boundary\n");
    {
        am_line_t lb; am_line_watch_t wa; am_status_t st = AM_OK;
        unsigned i, equal = 0, bit9 = 0, fifo_a = 0, fifo_b = 0, same_clock = 0;
        if (!setup(&g_a) || !setup(&g_b)) return 2;
        sprite(&g_a, 0u, 0x3040u, 1); sprite(&g_a, 2u, 0x3040u, 1);
        sprite(&g_b, 0u, 0x3040u, 1); sprite(&g_b, 2u, 0x3040u, 1);
        (void)clx_read(&g_a); (void)clx_read(&g_b);
        memset(&lb, 0, sizeof lb);
        CHECK(am_line_attach(&g_b, &lb) == AM_OK, "the line-loop machine attaches its line; the step-only machine has none");
        am_line_watch_init(&wa, &g_a);
        for (i = 0; i < 40u; i++) {
            uint16_t va, vb;
            if (am_machine_line(&g_b, &lb) != AM_OK) break;
            if ((step_to_boundary(&g_a, &wa, &st) & AM_LINE_WATCH_LINE) == 0u) break;
            if (g_a.timing.cck == g_b.timing.cck) same_clock++;
            if (am_bus_den_closed_count(&g_a.bus) == 0u) fifo_a++;
            if (am_bus_den_closed_count(&g_b.bus) == 0u) fifo_b++;
            va = clx_read(&g_a); vb = clx_read(&g_b);
            if (va == vb) equal++;
            if (i >= 2u && (va & 0x0200u)) bit9++;
        }
        (void)am_line_detach(&g_b, &lb);
        CHECK(i == 40u && same_clock == 40u, "40 boundaries each, at the same step boundary (the same colour clock)");
        CHECK(equal == 40u, "*** CLXDAT equal after every one of the 40 boundaries");
        CHECK(bit9 == 38u, "*** bit 9 (sprite 0 against sprite 2) set after every boundary from the third on, on both (before R0520 the step-only driver read 0000 - R-DN9)");
        CHECK(fifo_a == 40u && fifo_b == 40u, "the step-only machine retains no closed record (no line attached); the line loop's barriers consumed every one");
    }

    printf("T2 capacity: step-only never fills; attached, a full FIFO fails the step\n");
    {
        am_line_watch_t w; am_status_t st = AM_OK; unsigned long lines = 0, bad_fifo = 0;
        am_line_t la, lx; unsigned long steps = 0;
        uint64_t s_attach, refused;
        if (!setup(&g_a)) return 2;
        am_line_watch_init(&w, &g_a);
        while (lines < 20000ul) {
            st = am_machine_step(&g_a);
            if (st != AM_OK) break;
            if (am_line_watch_step(&w, &g_a) & AM_LINE_WATCH_LINE) {
                lines++;
                if (am_bus_den_closed_count(&g_a.bus) != 0u) bad_fifo++;
            }
        }
        CHECK(st == AM_OK && lines == 20000ul, "*** 20,000 lines driven by am_machine_step alone: every step AM_OK");
        CHECK(bad_fifo == 0u && !g_a.bus.den_closed_overflow && !g_a.chipset.den_record_overflow,
              "*** the FIFO stayed empty at every boundary and never overflowed (before R0520: full after ~4,095 lines, dropping records silently)");
        memset(&la, 0, sizeof la);
        CHECK(am_line_attach(&g_a, &la) == AM_OK, "a line attached: the bus retains closed records from here");
        s_attach = g_a.bus.den_serial;
        do { st = am_machine_step(&g_a); steps++; } while (st == AM_OK && steps < 2000000ul);
        refused = g_a.bus.den_serial - 1u;
        CHECK(st == AM_ERROR_CAPACITY, "*** with the barriers never run, a step fails with AM_ERROR_CAPACITY");
        CHECK(g_a.timing.hpos == 0u && am_bus_den_closed_count(&g_a.bus) == g_a.bus.den_closed_cap - 1u
              && g_a.chipset.den_record_overflow && g_a.bus.den_closed_overflow && refused == s_attach + (g_a.bus.den_closed_cap - 1u),
              "*** at the refused push's clock (hpos 0, the line's close): 4,095 records retained, the 4,096th refused - never a dropped record");
        CHECK(g_a.denise.replayed_serial == refused && g_a.paula.cursor.serial > refused,
              "*** Denise and Paula still processed the refused record (Denise's cursor at it, Paula's past it); only its barrier is lost");
        memset(&lx, 0, sizeof lx);
        CHECK(am_machine_line(&g_a, &lx) == AM_ERROR_INVALID_ARGUMENT && am_machine_line_advance(&g_a, &lx) == AM_ERROR_INVALID_ARGUMENT
              && am_machine_line_barriers(&g_a, &lx) == AM_ERROR_INVALID_ARGUMENT,
              "*** the three line calls refuse a line that is not the machine's attached line");
        if (!setup(&g_b)) return 2;
        CHECK(am_machine_line(&g_b, &la) == AM_ERROR_INVALID_ARGUMENT && am_machine_line_advance(&g_b, &la) == AM_ERROR_INVALID_ARGUMENT
              && am_machine_line_barriers(&g_b, &la) == AM_ERROR_INVALID_ARGUMENT && g_b.bus.den_serial == 2u,
              "*** and refuse the attached line on a machine it is not attached to (no step taken)");
        CHECK(am_line_detach(&g_a, &la) == AM_OK && !g_a.line_attached && !g_a.bus.den_retain, "detached: the machine's two flags cleared");
    }

    printf("T6 one line per process\n");
    {
        am_line_t la, lb;
        if (!setup(&g_a) || !setup(&g_b)) return 2;
        memset(&la, 0, sizeof la); memset(&lb, 0, sizeof lb);
        CHECK(am_line_attach(&g_a, &la) == AM_OK && g_a.line_attached && g_a.bus.den_retain, "A attaches its line");
        CHECK(am_line_attach(&g_b, &lb) == AM_ERROR_INVALID_ARGUMENT && !g_b.line_attached, "*** a second attach on another machine is refused while A's line holds the taps");
        CHECK(am_line_attach(&g_a, &lb) == AM_ERROR_INVALID_ARGUMENT && am_line_attach(&g_a, &la) == AM_ERROR_INVALID_ARGUMENT,
              "*** and on the same machine, with another line or the same one");
        CHECK(am_line_detach(&g_b, &lb) == AM_ERROR_INVALID_ARGUMENT, "a line that does not hold the taps cannot be detached");
        CHECK(am_line_detach(&g_a, &la) == AM_OK && am_line_attach(&g_b, &lb) == AM_OK, "after A's detach, B attaches");
        memset(&g_b, 0, sizeof g_b);
        CHECK(am_line_detach(&g_b, &lb) == AM_OK, "*** B cleared by memset with its line attached: the detach matches the taps' owner and succeeds");
        CHECK(am_line_attach(&g_a, &la) == AM_OK && am_line_detach(&g_a, &la) == AM_OK, "and the process is not wedged: a new attach succeeds");
    }

    printf("T7 the line watch\n");
    {
        am_line_watch_t w, w2; unsigned long i; unsigned bad = 0, lines = 0, fields = 0, after_bad = 0, spurious_w2 = 0, fired = 0;
        if (!setup(&g_a)) return 2;
        am_line_watch_init(&w, &g_a);
        for (i = 0; i < 1000ul; i++) {
            uint64_t s0 = g_a.bus.den_serial; uint32_t f0 = g_a.timing.frame; unsigned r;
            if (am_machine_step(&g_a) != AM_OK) { bad++; break; }
            r = am_line_watch_step(&w, &g_a);
            if (((r & AM_LINE_WATCH_LINE) != 0u) != (g_a.bus.den_serial != s0)) bad++;
            if (((r & AM_LINE_WATCH_FIELD) != 0u) != (g_a.timing.frame != f0)) bad++;
            if (r & AM_LINE_WATCH_LINE) lines++;
        }
        CHECK(bad == 0u && lines >= 15u, "*** over 1,000 steps, LINE exactly at the steps that changed the serial, FIELD exactly where the frame changed");
        /* on to a field: the callback takes a machine reset, as ks_field takes /KBRST */
        bad = 0;
        while (fields < 2u && !fired) {
            uint64_t s0 = g_a.bus.den_serial; uint32_t f0 = g_a.timing.frame; unsigned r;
            if (am_machine_step(&g_a) != AM_OK) { bad++; break; }
            r = am_line_watch_step(&w, &g_a);
            if (((r & AM_LINE_WATCH_LINE) != 0u) != (g_a.bus.den_serial != s0) || ((r & AM_LINE_WATCH_FIELD) != 0u) != (g_a.timing.frame != f0)) bad++;
            if (r & AM_LINE_WATCH_FIELD) {
                fields++;
                if (fields == 2u) {
                    CHECK(am_machine_reset(&g_a) == AM_OK, "a machine reset inside the field callback");
                    resume(&g_a);
                    w2 = w;                       /* a watch NOT rebased, for contrast */
                    am_line_watch_rebase(&w, &g_a);
                    fired = 1;
                }
            }
        }
        CHECK(bad == 0u && fired, "the watch reports the field boundaries where the frame changes");
        for (i = 0; i < 20ul; i++) {
            uint64_t s0 = g_a.bus.den_serial; unsigned r, r2;
            if (am_machine_step(&g_a) != AM_OK) break;
            r = am_line_watch_step(&w, &g_a);
            r2 = am_line_watch_step(&w2, &g_a);
            if (((r & AM_LINE_WATCH_LINE) != 0u) != (g_a.bus.den_serial != s0)) after_bad++;
            if (i == 0u && (r2 & AM_LINE_WATCH_LINE) && g_a.bus.den_serial == s0) spurious_w2 = 1;
        }
        CHECK(after_bad == 0u, "*** after the rebase: no spurious boundary - LINE only where a step changed the serial");
        CHECK(spurious_w2 == 1u, "*** (without the rebase the next step would have reported a boundary that did not happen: the reset's reset-only close)");
    }

    printf("T8 the new-machine exporter against the Reference exporter, one script\n");
    {
        char sp[] = "/tmp/r0520_t8_script_XXXXXX", ap[] = "/tmp/r0520_t8_adf_XXXXXX", mr[] = "/tmp/r0520_t8_ref_XXXXXX", mn[] = "/tmp/r0520_t8_new_XXXXXX", bp[] = "/tmp/r0520_t8_bar_XXXXXX";
        int fs = mkstemp(sp), fa = mkstemp(ap), f1 = mkstemp(mr), f2 = mkstemp(mn), f3 = mkstemp(bp);
        FILE *f; unsigned i, ne_r = 0, ne_n = 0, nf_r = 0, nf_n = 0, nd_r = 0, nd_n = 0;
        char cmd[2048]; size_t n1 = 0, n2 = 0; char *t1, *t2, *e1, *e2, *x1, *x2, *d1, *d2; int rc1, rc2;
        if (fs < 0 || fa < 0 || f1 < 0 || f2 < 0 || f3 < 0) return 2;
        close(fs); close(fa); close(f1); close(f2); close(f3);
        /* a synthetic medium: 901,120 bytes of a pattern (no disk content) */
        f = fopen(ap, "wb"); if (!f) return 2;
        for (i = 0; i < 901120u; i++) fputc((int)((i * 131u + 7u) & 0xFFu), f);
        fclose(f);
        f = fopen(sp, "w"); if (!f) return 2;
        fprintf(f, "# R0520 T8 (specs/hal_boundary.md Sec 6)\n");
        fprintf(f, "0:0 key make 45\n0:0 mouse dx 3\n");                  /* events at 0:0 */
        fprintf(f, "2:0 key break 45\n2:0 mouse btn 1\n2:0 joy sw 16\n");  /* at a field's line 0 */
        fprintf(f, "3:400 key make 20\n");                                 /* line 400 never comes: SKIPPED-late at field 4 */
        fprintf(f, "4:10 disk insert %s\n", ap);                            /* a disk insert */
        for (i = 0; i < 14u; i++) fprintf(f, "5:50 key make %x\n", 0x10u + i);   /* the type-ahead overflows: REFUSED lines */
        /* "6 disk eject", frame-only: rx_parse_event rejects "F:L disk eject"
         * as malformed (its four-token fallback consumes ":L" first) - a
         * pre-existing grammar quirk, recorded in Gate 3's notes, not changed */
        fprintf(f, "6 disk eject\n6:100 mouse dy -4\n");
        fprintf(f, "8:0 key make 30\n");                                   /* due at (fields, 0): never applied */
        fprintf(f, "9:5 key make 31\n");                                   /* late, still pending at the end */
        fclose(f);
        snprintf(cmd, sizeof cmd, "%s --fields 8 --title r0520-t8 --script %s --out %s > /dev/null 2>&1", R0520_REFEXPORT_REF, sp, mr);
        rc1 = system(cmd);
        snprintf(cmd, sizeof cmd, "%s --fields 8 --title r0520-t8 --script %s --out %s --barriers %s > /dev/null 2>&1", R0520_REFEXPORT_NEW, sp, mn, bp);
        rc2 = system(cmd);
        t1 = slurp(mr, &n1); t2 = slurp(mn, &n2);
        CHECK(rc1 == 0 && rc2 == 0 && t1 && t2, "both exporters ran the script (no ROM, a synthetic medium inserted by the script)");
        if (t1 && t2) {
            e1 = lines_with(t1, "E ", &ne_r); e2 = lines_with(t2, "E ", &ne_n);
            x1 = lines_with(t1, "F ", &nf_r); x2 = lines_with(t2, "F ", &nf_n);
            d1 = lines_with(t1, "END ", &nd_r); d2 = lines_with(t2, "END ", &nd_n);
            CHECK(ne_r == ne_n && ne_r == 23u && e1 && e2 && strcmp(e1, e2) == 0,
                  "*** identical E lines, in order, and the same count (23: 2 at 0:0, 3 at 2:0, the SKIPPED-late, the insert, 14 type-ahead, the eject and the dy; none for 8:0 or 9:5)");
            CHECK(e1 && strstr(e1, "SKIPPED-late") && strstr(e1, "REFUSED") && strstr(e1, "applied /tmp/r0520_t8_adf_"),
                  "the script's cases all occurred: a SKIPPED-late line, REFUSED type-ahead events, the disk insert applied");
            CHECK(nf_r == 8u && nf_n == 8u && x1 && x2 && strcmp(x1, x2) == 0, "*** identical F lines (frames, audio, samples, lines) for all 8 fields");
            CHECK(nd_r == 1u && nd_n == 1u && strcmp(d1, d2) == 0, "and the identical END line (the footer hash over the F lines)");
            free(e1); free(e2); free(x1); free(x2); free(d1); free(d2);
        }
        free(t1); free(t2);
        {
            size_t nb = 0; char *b = slurp(bp, &nb);
            CHECK(b && nb > 8u && (nb - 8u) % 24u == 0u && (nb - 8u) / 24u >= 8u * 312u, "the new machine's AMBAR1 stream carries a barrier per line of the 8 fields");
            free(b);
        }
        unlink(sp); unlink(ap); unlink(mr); unlink(mn); unlink(bp);
    }

    printf("T9 direct steps between line calls, a line attached\n");
    {
        am_line_t l; am_line_watch_t w; am_status_t st = AM_OK; unsigned i, k, accum_ok = 0, steps_merged = 0;
        uint16_t orv = 0, r[4];
        if (!setup(&g_a)) return 2;
        sprite(&g_a, 0u, 0x3040u, 1); sprite(&g_a, 2u, 0x3040u, 1);
        memset(&l, 0, sizeof l); l.on_barrier = on_bar; l.on_barrier_ctx = &g_b1; memset(&g_b1, 0, sizeof g_b1);
        (void)am_line_attach(&g_a, &l);
        for (i = 0; i < 4u; i++) (void)am_machine_line(&g_a, &l);
        (void)clx_read(&g_a);
        am_line_watch_init(&w, &g_a);
        for (k = 0; k < 4u; k++) {
            if (k == 2u) { sprite(&g_a, 2u, 0u, 0); sprite(&g_a, 4u, 0x3040u, 1); }   /* sprite 4 instead of 2 from here */
            if ((step_to_boundary(&g_a, &w, &st) & AM_LINE_WATCH_LINE) == 0u) break;
            r[k] = clx_read(&g_a);                /* what this step's merge ORed into CLXDAT (read-clear) */
            if (r[k] != 0u) steps_merged++;
            orv = (uint16_t)(orv | r[k]);
            if (g_a.chipset.clx_merged == orv) accum_ok++;
        }
        CHECK(k == 4u && steps_merged == 4u, "*** four direct steps closed four lines and a read after each returned that boundary's lines (<= den_serial - 2, ADR-0085 D2), before any line call");
        CHECK(accum_ok == 4u && r[0] != r[3] && (orv & 0x0200u), "*** the mask OR-accumulates across them (chipset.clx_merged = the OR of the four merges, two different collision pairs) and a CLXDAT read does not clear it");
        st = am_machine_line_advance(&g_a, &l);
        CHECK(st == AM_OK && (g_a.chipset.clx_merged & orv) == orv, "the next advance merges once more; the accumulated mask still waits for a barrier");
        CHECK(am_machine_line_barriers(&g_a, &l) == AM_OK && l.lines_ended == 5u && g_a.chipset.clx_merged == 0u,
              "*** its barriers (five: the four direct lines and the advance's) - the first hashed the mask and cleared it");
        (void)am_line_detach(&g_a, &l);
        /* the mask enters the hash at the first barrier only: a twin run with it zeroed between the phases */
        {
            unsigned run, call, diff_first = 0, diff_other = 0, idx_first[2] = {0, 0};
            for (run = 0; run < 2u; run++) {
                bars_t *b = run ? &g_b2 : &g_b1;
                if (!setup(&g_a)) return 2;
                sprite(&g_a, 0u, 0x3040u, 1); sprite(&g_a, 2u, 0x3040u, 1);
                memset(b, 0, sizeof *b); memset(&l, 0, sizeof l); l.on_barrier = on_bar; l.on_barrier_ctx = b;
                (void)am_line_attach(&g_a, &l);
                for (call = 0; call < 80u; call++) {
                    (void)am_machine_line_advance(&g_a, &l);
                    (void)clx_read(&g_a);   /* [R0555 / ADR-0085 D2.5: the mask accumulates the reads' merges - a read after each advance] */
                    if (call == 60u) { idx_first[run] = b->n; if (run == 1u) g_a.chipset.clx_merged = 0u; }
                    (void)am_machine_line_barriers(&g_a, &l);
                }
                (void)am_line_detach(&g_a, &l);
            }
            for (i = 0; i < g_b1.n && i < g_b2.n; i++) {
                if (g_b1.h[i] != g_b2.h[i]) { if (i == idx_first[0]) diff_first++; else diff_other++; }
            }
            CHECK(g_b1.n == g_b2.n && idx_first[0] == idx_first[1] && diff_first == 1u && diff_other == 0u,
                  "*** a twin run whose accumulated mask is zeroed between the phases of one call differs at that call's first barrier and nowhere else");
        }
        /* a RESET instruction, and a machine reset, clear it */
        {
            uint16_t before;
            if (!setup(&g_a)) return 2;
            sprite(&g_a, 0u, 0x3040u, 1); sprite(&g_a, 2u, 0x3040u, 1);
            memset(&l, 0, sizeof l); (void)am_line_attach(&g_a, &l);
            for (i = 0; i < 4u; i++) (void)am_machine_line(&g_a, &l);
            am_line_watch_init(&w, &g_a);
            (void)step_to_boundary(&g_a, &w, &st);
            (void)clx_read(&g_a);   /* [R0555 / ADR-0085 D2.5: a read merges into the accumulated mask; was: the boundary's merge] */
            before = g_a.chipset.clx_merged;
            while (g_a.timing.hpos < 100u) (void)am_machine_step(&g_a);
            g_a.cpu.pc = 0x0F10u;                    /* RESET ; BRA.S * */
            st = am_machine_step(&g_a);
            CHECK(before != 0u && st == AM_OK && am_line_watch_step(&w, &g_a) == 0u && g_a.chipset.clx_merged == 0u && g_a.chipset.clxdat == 0u,
                  "*** a RESET instruction (am_chipset_reset, from inside the CPU's step) clears the accumulated mask with CLXDAT");
            g_a.cpu.pc = 0x0F00u;
            /* R0580 FIXTURE (G3-F2, as in setup): the RESET instruction reset DIWSTRT to 0, which no longer leaves the window open. Reopened as setup
             * does; the write lands past the RESET line's HSTART, so the window opens from the next line, and a read merges lines <= den_serial - 2
             * (ADR-0085 D2): ONE MORE boundary than before is stepped so that the reopened line is merged. Was: two boundaries, the continuous PF1-PF2
             * bit of the reset window (open under the old interval) already in the RESET line. */
            reg(&g_a, 0x08E, (uint16_t)AM_DEN_PICTURE_END_P);
            (void)step_to_boundary(&g_a, &w, &st);
            (void)step_to_boundary(&g_a, &w, &st);
            (void)step_to_boundary(&g_a, &w, &st);
            (void)clx_read(&g_a);   /* [R0555 / ADR-0085 D2.5, as above] */
            before = g_a.chipset.clx_merged;
            CHECK(before != 0u && am_machine_reset(&g_a) == AM_OK && g_a.chipset.clx_merged == 0u, "*** and so does a machine reset");
            (void)am_line_detach(&g_a, &l);
        }
    }

    printf("T10 attach, reset, detach: what the first barrier hashes\n");
    {
        am_line_t l; unsigned q, n_ro;
        /* (a) the reset before the attach */
        if (!setup(&g_a)) return 2;                  /* init, then reset: no line attached */
        memset(&l, 0, sizeof l);
        (void)am_line_attach(&g_a, &l);
        CHECK(am_bus_den_closed_count(&g_a.bus) == 0u && g_a.n_reset_digests == 0u, "*** a reset before am_line_attach: no closed record retained, so none reaches the first barrier");
        (void)am_machine_line_advance(&g_a, &l);
        n_ro = 0; for (q = 0; q < am_bus_den_closed_count(&g_a.bus); q++) if (g_a.bus.den_closed[(g_a.bus.den_closed_head + q) % g_a.bus.den_closed_cap].reset_only) n_ro++;
        CHECK(n_ro == 0u && am_bus_den_closed_count(&g_a.bus) == 1u, "the first advance closes one line and no reset-only record");
        (void)am_machine_line_barriers(&g_a, &l);
        (void)am_line_detach(&g_a, &l);
        /* (b) the reset after the attach (the exporter's order, D6) */
        memset(&g_a, 0, sizeof g_a);
        if (am_machine_init(&g_a) != AM_OK) return 2;
        memset(&l, 0, sizeof l);
        (void)am_line_attach(&g_a, &l);
        CHECK(am_machine_reset(&g_a) == AM_OK && am_bus_den_closed_count(&g_a.bus) == 1u && g_a.bus.den_closed[g_a.bus.den_closed_head].reset_only,
              "*** a reset after am_line_attach: its reset-only record is retained");
        resume(&g_a); w16(&g_a, 0x0F00u, 0x60FEu);
        CHECK(am_machine_line_advance(&g_a, &l) == AM_OK && am_machine_line_barriers(&g_a, &l) == AM_OK && l.lines_ended == 1u
              && g_a.n_reset_digests == 0u && am_bus_den_closed_count(&g_a.bus) == 0u,
              "*** and hashed by the first barrier (its two digests consumed there)");
        (void)am_line_detach(&g_a, &l);
        /* (c) a detach between the phases, then a re-attach */
        {
            uint64_t old_serial; am_line_watch_t w; am_status_t st; unsigned i;
            if (!setup(&g_a)) return 2;
            memset(&l, 0, sizeof l); memset(&g_b1, 0, sizeof g_b1); l.on_barrier = on_bar; l.on_barrier_ctx = &g_b1;
            (void)am_line_attach(&g_a, &l);
            (void)am_machine_line_advance(&g_a, &l);
            old_serial = g_a.bus.den_closed[g_a.bus.den_closed_head].serial;
            (void)am_line_detach(&g_a, &l);
            CHECK(am_bus_den_closed_count(&g_a.bus) == 1u, "a detach between the two phases leaves the advance's record in the FIFO");
            am_line_watch_init(&w, &g_a);
            for (i = 0; i < 3u; i++) (void)step_to_boundary(&g_a, &w, &st);
            CHECK(am_bus_den_closed_count(&g_a.bus) == 1u, "three lines stepped with no line attached: nothing more retained");
            (void)am_line_attach(&g_a, &l);
            CHECK(am_bus_den_closed_count(&g_a.bus) == 0u && g_a.n_reset_digests == 0u && g_a.chipset.clx_merged == 0u,
                  "*** the re-attach empties the FIFO, the reset-only digest list and the mask");
            CHECK(am_machine_line(&g_a, &l) == AM_OK && l.lines_ended == 1u && g_b1.n == 1u && g_b1.li[0] == g_a.bus.den_serial - 1u && g_b1.li[0] > old_serial + 3u,
                  "*** the new attachment's barriers hash only records closed while it is attached");
            (void)am_line_detach(&g_a, &l);
        }
    }

    printf("T12 a k-line step across the wrap\n");
    {
        am_line_watch_t w; unsigned long g = 0; unsigned fields = 0, frame_changes = 0, big_field = 0, big_k = 0;
        if (!setup(&g_a)) return 2;
        am_line_watch_init(&w, &g_a);
        while (g_a.timing.vpos != 280u && g++ < 500000ul) { (void)am_machine_step(&g_a); (void)am_line_watch_step(&w, &g_a); }
        reg(&g_a, 0x096, 0x8000u | 0x0400u | 0x0200u | 0x0040u);   /* DMACON: SET, BLTPRI (nasty), DMAEN, BLTEN */
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTCON0, 0x09F0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTCON1, 0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAMOD, 0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTDMOD, 0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0001u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAPTL, 0x0000u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTDPTH, 0x0002u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTDPTL, 0x0000u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((256u << 6) | 32u));
        for (g = 0; g < 200000ul && fields < 2u; g++) {
            uint64_t s0 = g_a.bus.den_serial; uint32_t f0 = g_a.timing.frame; unsigned r;
            if (am_machine_step(&g_a) != AM_OK) break;
            r = am_line_watch_step(&w, &g_a);
            if (g_a.timing.frame != f0) frame_changes++;
            if (r & AM_LINE_WATCH_FIELD) {
                fields++;
                if (g_a.bus.den_serial - s0 >= 2u && big_k == 0u) { big_field++; big_k = (unsigned)(g_a.bus.den_serial - s0); }
            }
        }
        printf("       the blit-held step closed %u lines across the wrap\n", big_k);
        CHECK(big_field == 1u && big_k >= 2u, "*** one step spanned several line ends, the field's last line among them: the watch reported FIELD once for it");
        CHECK(fields == frame_changes && fields == 2u, "*** and over two fields, exactly one FIELD per frame change");
    }

    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
