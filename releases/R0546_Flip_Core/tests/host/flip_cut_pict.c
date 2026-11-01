/*
 * flip_cut_pict.c - R0546 Gate 3 part B, T-CUT (ADR-0084 D6, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b;
 * A-Q6 b"; specs/flip_core.md 6.3): THE CUT AT THE FIELD MARKER, hosted, over the three titles' real field streams.
 *
 * The REAL driver (a scratch copy of src/hal/rpi4/am_fb_rpi4.c, included as R0528's pict.c includes it; run_flip_cut_tests.sh makes the one
 * counter substitution this host needs) with AM_CORES_FLIP and, in the cut build, AM_CORES_FLIP_CUT; the REAL ks_cut, extracted from
 * src/hal/rpi4/main.c by the runner (ks_cut_extracted.h; the runner refuses to build if main.c does not hold exactly one ks_cut); the REAL protocol
 * (smp_flip_cells.h). The machine is the host library (libaminds_machine.a) with a presentation log, the field work at the FIELD hook after the
 * step with the log's parity - the board's wiring (R0528's Form H harness, pict.c, MODE_FORMH). What the harness spells literally, as R0528's did:
 * the governor's started-mode work (cut off: fc0_cut then am_fb_rpi4_fc_publish_closing - main.c's fc_cut_publish; cut on: the publication only -
 * gov_present_gated's AM_CORES_FLIP_CUT branch) and an IDEALISED core 2: after each publication it takes the newest buffer at once and releases
 * the one that left the screen at once (no hold, no beat: T-CUT tests the cut, not the cadence - the explorer and the timed model test the
 * protocol; so cdrop is 0 by construction here, and the run asserts it).
 *
 * THE ORACLES, independent of the code under test:
 *   REF  a second driver instance, single-buffered and never started (R0543's draw path), fed every line and handed each field's parity at each
 *        marker by the harness from the log: at each marker that opens a presentation unit (a field, or a long field under LACE: the gate of
 *        ADR-0084 D6.1) its buffer holds exactly the unit that just ended. The harness snapshots it then. A published buffer of the cut build must
 *        equal, row by row, the snapshot of the unit its cut closed: "every published buffer holds window rows of exactly one field".
 *   SPAN an independent counter over the stream: the steps in which a marker is followed by at least one window line (vpos 44..299) before the
 *        step ends - the wrap-spanning steps (R0528 X10: 1,074 on State of the Art's 12,800 fields, 0 on the other two titles). With the cut off,
 *        `mix` must equal it; with the cut on, `mix` must be 0.
 *   CHAIN the per-publication hash chain (pict.c's hash, over the 512 x 640 buffer) of the cut build must equal R0528's Form C chain (ADR-0072
 *        Context 12 / Alternatives 13): State of the Art 6eae654487e52c53 (12,800 flips), Capricorn One 864df0cdceb7dd1d (11,265 of 12,000 fields),
 *        Workbench 1.3 94c8e9d2640d11e7 (6,000).
 *        [R0549 / ADR-0036 A3: on the corrected machine 2a9480095c4b757f, c73ac2db51a730b5 and 3add5292f4a0cca3; the wrap-spanning
 *        steps of State of the Art 1,000 (was 1,074) - run_flip_cut_tests.sh holds the values.]
 *
 * usage: flip_cut_pict <rom> <adf> <fields> <nbuf>       prints one line `fields= flips= chain= mix= span= cdrop= cuts= mismatch= markers=`
 *        flip_cut_pict --unit                            the synthetic cases (no machine): not started; the parity at the marker
 * Exit 0 always for a run (the runner judges the printed line), 4 on a failed step, 2 on usage; --unit exits 1 on a failed case.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_present.h"
#include "am_fb_rpi4.c"                       /* the runner's scratch copy of the real driver (one counter substitution) */

void uart0_puts(const char *s) { (void)s; }   /* the driver's WARNING flip-mbox line (no mailbox call is reached here) */

#define W 640u
#define H 512u
#define FRAME_WORDS ((size_t)H * W)

/* the globals ks_cut names (main.c's, in this harness) */
static int g_fc_active;
static am_present_log_t g_pres_log;
static fc_shared_t g_flip_shared;
static am_fb_rpi4_t g_fb;
#include "ks_cut_extracted.h"                 /* the runner's extraction of main.c's ks_cut, byte for byte */

static uint32_t *g_mem;                       /* nbuf frames */
static uint32_t g_refmem[FRAME_WORDS];
static am_fb_rpi4_t g_ref;
static am_display_sink_t g_real;              /* am_fb_rpi4_sink(&g_fb) */
static am_display_sink_t g_refsink;           /* am_fb_rpi4_sink(&g_ref) */
static fc2_t g_s2;
static uint32_t g_cur;                        /* the buffer the idealised core 2 shows */
static uint64_t g_chain = 1469598103934665603ull, g_flips, g_mismatch, g_markers, g_span;
static int g_marker_this_step, g_rows_after_marker_this_step;
#define QMAX 8u
static uint32_t *g_snap[QMAX];
static unsigned g_snap_n;

static uint64_t hash_frame(const uint32_t *f)  /* pict.c's hash_half, over one 512 x 640 frame */
{
    const uint64_t *w = (const uint64_t *)f; size_t i, n = FRAME_WORDS / 2u; uint64_t h = 1469598103934665603ull;
    for (i = 0; i < n; i++) { h ^= w[i]; h *= 1099511628211ull; }
    return h;
}

static void on_line(void *c, const am_display_line_t *line)
{
    (void)c;
    if (g_marker_this_step && line->vpos >= AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE
        && line->vpos < AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE + AM_CHIPSET_PAL_STD_WINDOW_LINES) {
        g_rows_after_marker_this_step = 1;    /* SPAN: a window line after this step's marker */
    }
    g_refsink.on_line(g_refsink.ctx, line);   /* REF: R0543's draw path, one buffer */
    g_real.on_line(g_real.ctx, line);         /* the code under test */
}

static void on_frame(void *c)
{
    unsigned lace = g_pres_log.field_lace & 1u, lof = g_pres_log.field_lof & 1u;

    (void)c;
    g_markers++;
    g_marker_this_step = 1;
    g_rows_after_marker_this_step = 0;
    if (!lace || lof) {                       /* REF: a unit ended here; snapshot it (the queue holds the units not yet published) */
        if (g_snap_n < QMAX) { memcpy(g_snap[g_snap_n], g_refmem, sizeof g_refmem); g_snap_n++; }
    }
    am_fb_rpi4_set_field(&g_ref, lace, lof);  /* REF: the next field's parity, at the marker */
    g_real.on_frame(g_real.ctx);              /* the code under test: zero D's count; with the cut, the hook (ks_cut) */
}

static void consume(void)                     /* the idealised core 2: take the newest at once, release the old screen at once */
{
    uint32_t idx = fc2_take(&g_s2, &g_flip_shared.pub, &g_flip_shared.back);
    if (idx != FC_NONE && idx != g_cur) {
        uint32_t old = g_cur;
        g_cur = idx;
        fc2_release(&g_s2, &g_flip_shared.back, old);
    }
}

static void governor(void)                    /* the started-mode field work, spelled literally (main.c gov_present_gated) */
{
    uint64_t h0 = g_fb.fc.head, i;
#ifdef AM_CORES_FLIP_CUT
    am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);           /* the cut ran at the marker (ks_cut) */
#else
    unsigned lace = g_pres_log.field_lace & 1u, lof = g_pres_log.field_lof & 1u;
    am_fb_rpi4_set_field(&g_fb, lace, lof);
    if (!lace || lof) {
        (void)fc0_cut(&g_fb.fc, &g_flip_shared.pub, &g_flip_shared.back);   /* main.c fc_cut_publish */
        am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);
    }
#endif
    for (i = h0; i < g_fb.fc.head; i++) {     /* every publication: hash it; with the cut, compare it with its unit's snapshot */
        uint32_t b = g_flip_shared.pub.slot_idx[i % FC_Q];
        const uint32_t *f = g_mem + (size_t)b * FRAME_WORDS;
        uint64_t h = hash_frame(f);
        g_chain ^= h; g_chain *= 1099511628211ull; g_flips++;
#ifdef AM_CORES_FLIP_CUT
        if (g_snap_n == 0u || memcmp(f, g_snap[0], sizeof g_refmem) != 0) g_mismatch++;
        if (g_snap_n) { uint32_t *t = g_snap[0]; unsigned k; for (k = 1; k < g_snap_n; k++) g_snap[k - 1] = g_snap[k]; g_snap[g_snap_n - 1] = t; g_snap_n--; }
#endif
    }
#ifndef AM_CORES_FLIP_CUT
    g_snap_n = 0u;                            /* the cut-off build compares nothing (it differs by construction, SPEC 6.3) */
#endif
    if (g_fb.fc.head != h0) consume();
}

static void setup(uint32_t nbuf)
{
    uint32_t c; unsigned k;
    g_mem = aligned_alloc(64, (size_t)nbuf * FRAME_WORDS * 4u);
    if (!g_mem) exit(2);
    memset(g_mem, 0, (size_t)nbuf * FRAME_WORDS * 4u);
    for (k = 0; k < QMAX; k++) { g_snap[k] = malloc(sizeof g_refmem); if (!g_snap[k]) exit(2); }
    for (c = 0u; c < 4096u; c++) g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c);
    memset(&g_fb, 0, sizeof g_fb);
    g_fb.base = (volatile uint32_t *)g_mem; g_fb.pitch = W * 4u; g_fb.width = W; g_fb.height = H; g_fb.virt_height = nbuf * H;
    g_fb.double_buffered = 1; g_fb.ready = 1; g_fb.fc_nbuf = nbuf; g_fb.flip_resp = MBOX_CODE_RESP_SUCCESS; g_fb.flip_yoff = 0u;
    memset(&g_ref, 0, sizeof g_ref);
    g_ref.base = (volatile uint32_t *)g_refmem; g_ref.pitch = W * 4u; g_ref.width = W; g_ref.height = H; g_ref.virt_height = H;
    g_ref.double_buffered = 0; g_ref.ready = 1;
    memset(&g_flip_shared, 0, sizeof g_flip_shared);
    /* main.c fc_start's order: shown from the checked echo, back's initial value, the driver's started mode, g_fc_active, the hook */
    g_cur = am_fb_rpi4_fc_shown(&g_fb);
    atomic_store_explicit(&g_flip_shared.back.back, fc_pack(0u, 1u << g_cur), memory_order_relaxed);
    am_fb_rpi4_fc_start(&g_fb, g_cur);
    g_fc_active = 1;
#ifdef AM_CORES_FLIP_CUT
    am_fb_rpi4_set_cut_hook(&g_fb, ks_cut, &g_fb);
#endif
    memset(&g_s2, 0, sizeof g_s2);
    g_s2.nbuf = nbuf; g_s2.busy = 1u << g_cur;
}

static int unit(void)                         /* the synthetic cases (SPEC 6.3 "not started" and the parity at the marker) */
{
    int bad = 0;
    static am_display_line_t line;
    static uint16_t colour[912];
    uint32_t d0;
    setup(5u);
    line.colour = colour; line.vpos = AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE; line.units = 908u;
#define U(cond, ...) do { if (cond) printf("  [PASS] "); else { printf("  [FAIL] "); bad = 1; } printf(__VA_ARGS__); printf("\n"); } while (0)
    /* NOT STARTED: g_fc_active 0 - a direct call of ks_cut changes nothing (no set_field, no fc0_cut, D unmoved) */
    g_fc_active = 0; d0 = g_fb.fc.d; g_fb.lace = 0u; g_fb.field_parity = 0u;
    g_pres_log.field_lace = 1u; g_pres_log.field_lof = 1u;
    ks_cut(&g_fb);
    U(g_fb.fc.d == d0 && g_fb.fc.nclosing == 0u && g_fb.fc.cdrop == 0u && g_fb.lace == 0u && g_fb.field_parity == 0u,
      "not started: ks_cut returns at once (D %u unmoved, nothing closing, no drop, the sink's field state untouched)", (unsigned)g_fb.fc.d);
    {
        am_fb_rpi4_t z; memset(&z, 0, sizeof z); z.fc_nbuf = 5u; z.height = H;
        am_fb_rpi4_fc_start(&z, 0u);
        U(z.fc_cut_hook == NULL, "not started / started: am_fb_rpi4_fc_start installs no hook (only am_fb_rpi4_set_cut_hook does, from fc_start; M8 pins the one site)");
    }
    g_fc_active = 1;
    /* THE PARITY AT THE MARKER: LACE set, a short field's marker then a window line in the same step: the line lands on row 1 (parity 1) of D */
    {
        uint32_t *rowbuf; uint32_t d;
        g_pres_log.field_lace = 1u; g_pres_log.field_lof = 1u;  g_real.on_frame(g_real.ctx);   /* a long field opens a unit: cut */
        g_pres_log.field_lace = 1u; g_pres_log.field_lof = 0u;  g_real.on_frame(g_real.ctx);   /* the short field: no cut, parity 1 */
        d = g_fb.fc.d;
        memset(colour, 0, sizeof colour); colour[AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD] = 0x0FFFu;
        rowbuf = g_mem + (size_t)d * FRAME_WORDS;
        rowbuf[0] = 0u; rowbuf[W] = 0u;
        g_real.on_line(g_real.ctx, &line);
        U(rowbuf[W] != 0u && rowbuf[0] == 0u, "the parity at the marker: after a short laced field's marker the next line lands on row 1 of D (row 0 untouched)");
        U(g_fb.fc.nclosing == 1u, "the lace gate: the long field's marker cut once, the short field's did not (closing %u)", (unsigned)g_fb.fc.nclosing);
    }
    /* THE CLOSING BUFFER IS NOT DRAWN INTO: after a cut, a line lands in the new D only */
    {
        uint32_t closed, *cb, *db;
        am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub); consume();
        g_pres_log.field_lace = 0u; g_pres_log.field_lof = 1u; g_real.on_frame(g_real.ctx);
        closed = g_fb.fc.closing[0];
        cb = g_mem + (size_t)closed * FRAME_WORDS; db = g_mem + (size_t)g_fb.fc.d * FRAME_WORDS;
        cb[0] = 0x12345678u; db[0] = 0u;
        g_real.on_line(g_real.ctx, &line);
        U(cb[0] == 0x12345678u && db[0] != 0u && closed != g_fb.fc.d, "after the cut the next field's line lands in the new D (%u), never in the closing buffer (%u)", (unsigned)g_fb.fc.d, (unsigned)closed);
        g_fb.fc_rows_after_marker[closed] = 0u;
        U(g_fb.fc_rows_after_marker[g_fb.fc.d] == 1u, "the after-marker count of D counts the window line drawn after the marker");
    }
    printf("flip_cut_pict --unit: %s\n", bad ? "FAILURES above" : "every case holds");
    return bad;
}

int main(int argc, char **argv)
{
    static am_machine_t m;
    static am_disk_medium_t med;
    static unsigned char rom[262144];
    FILE *f; am_display_sink_t sink; am_line_watch_t watch; uint32_t nfields, nbuf, fieldsdone = 0;

    if (argc == 2 && strcmp(argv[1], "--unit") == 0) {
        g_real = am_fb_rpi4_sink(&g_fb); g_refsink = am_fb_rpi4_sink(&g_ref);
        return unit();
    }
    if (argc != 5) { fprintf(stderr, "usage: flip_cut_pict <rom> <adf> <fields> <nbuf> | --unit\n"); return 2; }
    f = fopen(argv[1], "rb"); if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f || fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    nfields = (uint32_t)atol(argv[3]); nbuf = (uint32_t)atol(argv[4]);
    if (nbuf < 3u || nbuf > FC_MAXBUF) { fprintf(stderr, "nbuf must be 3..%u\n", FC_MAXBUF); return 2; }
    setup(nbuf);
    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    g_real = am_fb_rpi4_sink(&g_fb); g_refsink = am_fb_rpi4_sink(&g_ref);
    if (g_real.on_frame == NULL) { fprintf(stderr, "the driver's sink has no on_frame\n"); return 5; }
    sink.on_line = on_line; sink.on_frame = on_frame; sink.ctx = NULL;
    if (am_machine_attach_display_sink(&m, &sink) != AM_OK) return 3;
    if (am_machine_present_start(&m, &g_pres_log) != AM_OK) return 3;
    am_line_watch_init(&watch, &m);
    while (fieldsdone < nfields) {
        unsigned b;
        g_marker_this_step = 0; g_rows_after_marker_this_step = 0;
        if (am_machine_step(&m) != AM_OK) { fprintf(stderr, "step failed\n"); return 4; }
        if (g_marker_this_step && g_rows_after_marker_this_step) g_span++;
        b = am_line_watch_step(&watch, &m);
        if (b & AM_LINE_WATCH_FIELD) {
            governor();
            fieldsdone++;
        }
    }
    printf("fields=%u flips=%llu chain=%016llx mix=%llu span=%llu cdrop=%llu cuts=%llu mismatch=%llu markers=%llu\n", fieldsdone,
           (unsigned long long)g_flips, (unsigned long long)g_chain, (unsigned long long)g_fb.fc_mix, (unsigned long long)g_span,
           (unsigned long long)g_fb.fc.cdrop, (unsigned long long)g_fb.fc.fcut, (unsigned long long)g_mismatch, (unsigned long long)g_markers);
    return 0;
}
