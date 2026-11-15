/*
 * test_digest_skip.c - R0562 proposal A, Gate 3 (ADR-0066 Amendment A2 [the draft's letter], RATIFIED by Francesco 2026-11-16,
 * "R0562 A: ratifico"; releases/R0562_Core0_HAL/docs/adr_0066_a2_digest_draft.md revision 3, "Proofs owed"). Written BEFORE the code.
 *
 * The amendment: bus_rec_close computes the Denise and Paula record digests only while a line is attached (bus->den_retain); otherwise it
 * seals the record (closed = 1) through am_den_record_seal. Nothing the machine computes changes.
 *
 *   usage: test_digest_skip skip                      T-SKIP, synthetic ROM (no input file): what the pool records hold, with no line, with a line,
 *                                                     across an attach, a detach and a machine reset (Decision 2, 4)
 *          test_digest_skip chain [--golden FILE | --record FILE]   T-CHAIN, synthetic ROM: the barrier-hash chain of a line-attached run B
 *          test_digest_skip diff <0|1|2> <fields> [--golden FILE | --record FILE]
 *                                                     T-DIFF, one title (0 State of the Art, 1 Capricorn One, 2 Workbench 1.3; the Kickstart ROM and
 *                                                     the diskette read IN PLACE) for <fields> fields: the run with NO line against the run WITH a line
 *                                                     attached (Decision 3; Proofs owed, "The differential")
 *
 * T-DIFF compares, between the two arms: R0542's F-line digest (a FNV over every F line's frame_hash, audio_hash, rows_hash, samples and
 * lines - releases/R0542_Denise_Core1_Board/tests/host/test_den_worker_asm.c:115-160 - with the row chain, the line count and the sample
 * count), the number of F lines and of steps, then the end state by memcmp: the 68000 (m.cpu), the timing, and the chipset with its two
 * BY-DESIGN differences excluded (the wiring pointer den_rec, am_chipset_state_equal's own exclusion, and clx_merged, which the line's first
 * barrier clears while a no-line run lets it accumulate and nothing reads it; both arms are run on the SAME static machine, so every other
 * pointer the structs hold is the same address and compares equal). The ring slots' digest and pa_digest differ by design (0 against a
 * value) and are NEVER part of a whole-struct comparison. The chip RAM and the drive are compared by a FNV over their bytes.
 * The line arm also chains every barrier hash (the whole machine's hash at every line, group 0..7, the exporter's driver) and, given a
 * golden file recorded by the UNCHANGED machine, requires the chain to equal it: that is the per-line hash being the unchanged machine's.
 *
 * The inputs are read in place, never copied; a missing input FAILS (it is never a skip). C17.
 */
#define _GNU_SOURCE
#include "cores_harness.h"
#include "aminds/am_denise.h"
#include "aminds/am_bus.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_disk_medium_t MED;
static hx_rec_t REC;
static am_line_t LINE;
static uint64_t g_bar_chain, g_bar_n;

static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t line_index, uint64_t hash)
{
    (void)ctx; (void)frame; (void)vpos; (void)line_index;
    g_bar_chain = hx_fnv64(g_bar_chain, hash);
    g_bar_n++;
}
static int line_on(void)
{
    memset(&LINE, 0, sizeof LINE);
    LINE.on_barrier = on_barrier;
    return am_line_attach(&M, &LINE) == AM_OK;
}
static void line_off(void) { (void)am_line_detach(&M, &LINE); }

/* one step, and (line attached) its barriers: the host schedule's am_machine_line is exactly this loop (am_machine_line_advance steps until
 * the open serial changes, am_machine_line_barriers hashes what closed); a barrier after every step is the same sequence */
static int step_once(int with_line)
{
    if (am_machine_step(&M) != AM_OK) return 0;
    if (with_line && am_machine_line_barriers(&M, &LINE) != AM_OK) return 0;
    return 1;
}

/* ---------------------------------------------------------------- T-SKIP */
static int digests_of(const am_den_record_t *r, uint64_t *d, uint64_t *p)
{
    am_den_record_t *c = (am_den_record_t *)malloc(sizeof *c);
    if (!c) return 0;
    *c = *r;
    am_den_record_close(c); am_pa_record_close(c);
    *d = c->digest; *p = c->pa_digest;
    free(c);
    return 1;
}
/* classify every CLOSED pool record: digested (both digests equal their recompute, and non-zero) or absent (both 0) */
typedef struct { unsigned closed, digested, absent, other, open_nonzero; } pool_t;
static void pool_scan(pool_t *o, uint64_t lo_serial, uint64_t hi_serial, int expect_digested)
{
    unsigned i;
    for (i = 0; i < M.bus.den_n; i++) {
        const am_den_record_t *r = &M.bus.den_recs[i];
        uint64_t d = 0, p = 0;
        if (!r->closed) { if (r->digest != 0u || r->pa_digest != 0u) o->open_nonzero++; continue; }
        if (r->serial < lo_serial || r->serial >= hi_serial) {   /* outside the window the caller names: the other expectation */
            if (r->digest == 0u && r->pa_digest == 0u) o->absent++; else o->other++;
            o->closed++;
            continue;
        }
        o->closed++;
        if (!digests_of(r, &d, &p)) { o->other++; continue; }
        if (expect_digested) { if (r->digest == d && r->pa_digest == p && d != 0u && p != 0u) o->digested++; else o->other++; }
        else { if (r->digest == 0u && r->pa_digest == 0u) o->absent++; else o->other++; }
    }
}
static int boot_run_b(void) { rom_run_b(ROM); return hx_boot(&M, ROM, sizeof ROM, NULL); }

static int t_skip(void)
{
    uint64_t steps, a_serial, d_serial; pool_t pn; pool_t pl; pool_t pm; unsigned ck_nonzero = 0, ck_closed = 0, i;
    printf("=== R0562 A T-SKIP: the record's digests with no line, with a line, across an attach, a detach and a reset (synthetic ROM, run B) ===\n");

    /* S1: NO line - every closed pool record has closed = 1 and both digests ABSENT (0); the recompute of the same record is non-zero, so the zero
     * is not a property of the record */
    hx_rec_init(&REC, 0);
    HX_CHECK(boot_run_b() && hx_attach(&M, &REC, &LOG), "S1: boot run B, sinks and the presentation log attached, NO line");
    steps = 0; memset(&pn, 0, sizeof pn);
    while (M.bus.fields_closed < 6u && steps < 5000000u) {
        if (!step_once(0)) { HX_CHECK(0, "S1: step %llu failed", (unsigned long long)steps); break; }
        pool_scan(&pn, 0u, UINT64_MAX, 0);
        for (i = 0; i < M.bus.den_n; i++) {
            const am_den_record_t *r = &M.bus.den_recs[i]; uint64_t d, p;
            if (r->closed && digests_of(r, &d, &p)) { ck_closed++; if (d != 0u && p != 0u) ck_nonzero++; }
        }
        steps++;
    }
    HX_CHECK(pn.closed > 100u && pn.other == 0u && pn.digested == 0u && pn.open_nonzero == 0u,
             "S1: with NO line, %u closed pool records seen over %llu steps: every one has digest = 0 and pa_digest = 0 (other %u), no open record holds a digest (%u)",
             pn.closed, (unsigned long long)steps, pn.other, pn.open_nonzero);
    HX_CHECK(ck_closed > 100u && ck_nonzero == ck_closed, "S1: the recompute of each of those %u closed records is non-zero in both digests (%u): the zero is the skip's", ck_closed, ck_nonzero);
    HX_CHECK(M.bus.den_retain == 0u && M.bus.den_closed_head == M.bus.den_closed_tail, "S1: den_retain = 0 and the closed FIFO empty (no record retained)");
    HX_CHECK(hx_detach(&M), "S1: sinks detached");

    /* S2: a line attached from the start - every closed record's digests equal their recompute (non-zero), at every step */
    hx_rec_init(&REC, 0);
    g_bar_chain = HX_FNV; g_bar_n = 0;
    HX_CHECK(boot_run_b() && hx_attach(&M, &REC, &LOG) && line_on(), "S2: boot run B, sinks, presentation log and a LINE attached");
    steps = 0; memset(&pl, 0, sizeof pl); a_serial = M.bus.den_serial;
    while (M.bus.fields_closed < 6u && steps < 5000000u) {
        if (!step_once(1)) { HX_CHECK(0, "S2: step %llu failed", (unsigned long long)steps); break; }
        pool_scan(&pl, a_serial, UINT64_MAX, 1);   /* a record closed before the attach (the boot's) stays in the pool until reused: it is outside the window, absent */
        steps++;
    }
    HX_CHECK(pl.closed > 100u && pl.other == 0u && pl.digested > 100u && pl.absent <= 200u,
             "S2: with a line attached from serial %llu, %u closed pool records seen: every one from the attach on holds both digests, equal to their recompute, non-zero (digested %u, wrong %u); %u sightings of the boot's older records, absent as they must be",
             (unsigned long long)a_serial, pl.closed, pl.digested, pl.other, pl.absent);
    HX_CHECK(g_bar_n > 1000u, "S2: %llu barriers ran", (unsigned long long)g_bar_n);
    line_off();
    HX_CHECK(hx_detach(&M), "S2: line and sinks detached");

    /* S3: attach after 2 fields, detach after 5: a record that closes after the attach (including the one open at the attach) is digested, a
     * record closed before the attach or closing after the detach (including the one open at the detach) is absent */
    hx_rec_init(&REC, 0);
    HX_CHECK(boot_run_b() && hx_attach(&M, &REC, &LOG), "S3: boot run B, sinks and presentation log, no line");
    steps = 0; a_serial = 0; d_serial = UINT64_MAX; memset(&pm, 0, sizeof pm);
    {   int attached = 0, detached = 0; int ok = 1;
        while (M.bus.fields_closed < 8u && steps < 5000000u) {
            if (!attached && M.bus.fields_closed >= 2u) { a_serial = M.bus.den_serial; attached = line_on(); ok = ok && attached; }
            if (attached && !detached && M.bus.fields_closed >= 5u) { d_serial = M.bus.den_serial; line_off(); detached = 1; }
            if (!step_once(attached && !detached)) { ok = 0; break; }
            /* the window [a_serial, d_serial) is the digested one; everything else absent: scan twice with the window and its complement */
            {   unsigned k;
                for (k = 0; k < M.bus.den_n; k++) {
                    const am_den_record_t *r = &M.bus.den_recs[k]; uint64_t d, p;
                    if (!r->closed) continue;
                    pm.closed++;
                    if (r->serial >= a_serial && r->serial < d_serial && attached) {
                        if (digests_of(r, &d, &p) && r->digest == d && r->pa_digest == p && d != 0u && p != 0u) pm.digested++; else pm.other++;
                    } else {
                        if (r->digest == 0u && r->pa_digest == 0u) pm.absent++; else pm.other++;
                    }
                }
            }
            steps++;
        }
        HX_CHECK(ok && attached && detached && a_serial > 0u && d_serial > a_serial, "S3: the run attached at serial %llu and detached at serial %llu", (unsigned long long)a_serial, (unsigned long long)d_serial);
    }
    HX_CHECK(pm.other == 0u && pm.digested > 100u && pm.absent > 100u,
             "S3: the attach/detach window: %u records seen digested inside it, %u absent outside it, %u wrong", pm.digested, pm.absent, pm.other);
    HX_CHECK(hx_detach(&M), "S3: sinks detached");

    /* S4: a machine reset with a line attached closes a reset-only record through bus_rec_close too (am_bus_den_machine_reset_begin): its digests
     * are computed and pushed (non-zero); with no line the same reset leaves the record's digests absent and the FIFO empty */
    hx_rec_init(&REC, 0);
    HX_CHECK(boot_run_b() && hx_attach(&M, &REC, &LOG) && line_on(), "S4: boot run B with a line");
    steps = 0;
    while (M.bus.fields_closed < 2u && steps < 5000000u && step_once(1)) steps++;
    {   unsigned before = am_bus_den_closed_count(&M.bus); am_den_closed_t c; int got;
        HX_CHECK(before == 0u, "S4: the FIFO is empty before the reset (the barriers drained it)");
        HX_CHECK(am_machine_reset(&M) == AM_OK, "S4: am_machine_reset with the line attached");
        got = am_bus_den_closed_count(&M.bus) != 0u;
        HX_CHECK(got, "S4: the reset's closed records reached the FIFO");
        if (got) {
            unsigned n_reset = 0, n_ok = 0;
            while (am_bus_den_closed_pop(&M.bus, &c)) { if (c.reset_only) { n_reset++; if (c.digest != 0u && c.paula_digest != 0u) n_ok++; } else if (c.digest != 0u && c.paula_digest != 0u) { /* an ordinary record too */ } }
            HX_CHECK(n_reset >= 1u && n_ok == n_reset, "S4: %u reset-only record(s) in the FIFO, %u with both digests non-zero (the reset's digest enters the next barrier's hash)", n_reset, n_ok);
        }
    }
    line_off();
    HX_CHECK(hx_detach(&M), "S4: line and sinks detached");
    hx_rec_init(&REC, 0);
    HX_CHECK(boot_run_b() && hx_attach(&M, &REC, &LOG), "S4b: boot run B, NO line");
    steps = 0;
    while (M.bus.fields_closed < 2u && steps < 5000000u && step_once(0)) steps++;
    HX_CHECK(am_machine_reset(&M) == AM_OK && am_bus_den_closed_count(&M.bus) == 0u, "S4b: am_machine_reset with no line: nothing retained");
    {   unsigned k, ro = 0, ro_absent = 0;
        for (k = 0; k < M.bus.den_n; k++) { const am_den_record_t *r = &M.bus.den_recs[k]; if (r->closed && r->reset_only) { ro++; if (r->digest == 0u && r->pa_digest == 0u) ro_absent++; } }
        HX_CHECK(ro >= 1u && ro_absent == ro, "S4b: %u closed reset-only record(s) in the pool, %u with both digests absent", ro, ro_absent);
    }
    HX_CHECK(hx_detach(&M), "S4b: sinks detached");
    return hx_finish("T-SKIP");
}

/* ---------------------------------------------------------------- T-DIFF */
typedef struct {
    uint64_t digest, chain, n_line, n_sample, nfl, steps, bar_chain, bar_n, mem_h, drv_h;
    unsigned char cpu[sizeof(M.cpu)], timing[sizeof(M.timing)], chipset[sizeof(M.chipset)];
    int ok;
} arm_t;
static arm_t ARM[2];

static int run_arm(int title, uint64_t fields, int with_line, arm_t *a)
{
    uint64_t steps = 0; size_t i;
    memset(a, 0, sizeof *a);
    hx_rec_init(&REC, 0);
    g_bar_chain = HX_FNV; g_bar_n = 0;
    if (title < 0) { if (!boot_run_b() || !hx_attach(&M, &REC, &LOG)) return 0; }          /* the synthetic ROM: no input file */
    else if (!hx_load_adf(title, &MED) || !hx_boot(&M, hx_rom, hx_rom_len, &MED) || !hx_attach(&M, &REC, &LOG)) return 0;
    if (with_line && !line_on()) return 0;
    while (M.bus.fields_closed < fields && steps < HX_STEP_CAP) {
        REC.step = steps;
        if (!step_once(with_line)) { printf("  step %llu failed\n", (unsigned long long)steps); return 0; }
        hx_after_step(&REC);
        steps++;
    }
    if (M.bus.fields_closed < fields) return 0;
    if (with_line) line_off();
    if (!hx_detach(&M)) return 0;
    hx_after_step(&REC);
    a->digest = HX_FNV;
    for (i = 0; i < REC.nfl; i++) {
        const hx_fline_t *f = &REC.fl[i];
        a->digest = hx_fnvb(a->digest, &f->frame_hash, 8); a->digest = hx_fnvb(a->digest, &f->audio_hash, 8); a->digest = hx_fnvb(a->digest, &f->rows_hash, 8);
        a->digest = hx_fnvb(a->digest, &f->samples, 4); a->digest = hx_fnvb(a->digest, &f->lines, 4);
    }
    a->chain = REC.chain; a->n_line = REC.n_line; a->n_sample = REC.n_sample; a->nfl = REC.nfl; a->steps = steps;
    a->bar_chain = g_bar_chain; a->bar_n = g_bar_n;
    memcpy(a->cpu, &M.cpu, sizeof a->cpu); memcpy(a->timing, &M.timing, sizeof a->timing); memcpy(a->chipset, &M.chipset, sizeof a->chipset);
    a->mem_h = hx_fnvb(HX_FNV, &M.memory, sizeof M.memory);
    a->drv_h = hx_fnvb(HX_FNV, &M.drive, sizeof M.drive);
    a->ok = 1;
    return 1;
}
/* the two chipset snapshots equal but for the wiring pointer den_rec and the line driver's mask clx_merged (see the header) */
static int chipset_equal(const unsigned char *x, const unsigned char *y)
{
    am_chipset_t *a = (am_chipset_t *)malloc(sizeof *a), *b = (am_chipset_t *)malloc(sizeof *b); int r;
    if (!a || !b) return 0;
    memcpy(a, x, sizeof *a); memcpy(b, y, sizeof *b);
    a->clx_merged = 0u; b->clx_merged = 0u;
    r = am_chipset_state_equal(a, b);
    free(a); free(b);
    return r;
}

static int golden_cmp(const char *golden, const char *name, uint64_t fields, uint64_t bn, uint64_t bc, uint64_t dg);
static int t_diff(int title, uint64_t fields, const char *golden, const char *record)
{
    char name[32];
    snprintf(name, sizeof name, "%s", title < 0 ? "run_b_diff" : hx_title_name(title));
    printf("=== R0562 A T-DIFF: %s, %llu fields, NO line against a line attached ===\n", name, (unsigned long long)fields);
    if (title >= 0 && !hx_load_rom()) { HX_CHECK(0, "the Kickstart ROM is required (a missing input fails)"); return hx_finish("T-DIFF"); }
    HX_CHECK(run_arm(title, fields, 0, &ARM[0]), "arm 0 (no line): %llu steps, %llu F lines, digest %016llx", (unsigned long long)ARM[0].steps, (unsigned long long)ARM[0].nfl, (unsigned long long)ARM[0].digest);
    HX_CHECK(run_arm(title, fields, 1, &ARM[1]), "arm 1 (line attached): %llu steps, %llu F lines, digest %016llx, %llu barriers, chain %016llx",
             (unsigned long long)ARM[1].steps, (unsigned long long)ARM[1].nfl, (unsigned long long)ARM[1].digest, (unsigned long long)ARM[1].bar_n, (unsigned long long)ARM[1].bar_chain);
    if (!ARM[0].ok || !ARM[1].ok) return hx_finish("T-DIFF");
    HX_CHECK(ARM[0].steps == ARM[1].steps && ARM[0].nfl == ARM[1].nfl && ARM[0].nfl >= fields - 1u, "the same number of steps (%llu) and of F lines (%llu)", (unsigned long long)ARM[0].steps, (unsigned long long)ARM[0].nfl);
    HX_CHECK(ARM[0].digest == ARM[1].digest, "R0542's F-line digest equal (%016llx)", (unsigned long long)ARM[0].digest);
    HX_CHECK(ARM[0].chain == ARM[1].chain && ARM[0].n_line == ARM[1].n_line && ARM[0].n_sample == ARM[1].n_sample && ARM[0].n_line > 0u && ARM[0].n_sample > 0u,
             "the row chain (%016llx), the line count (%llu) and the sample count (%llu) equal", (unsigned long long)ARM[0].chain, (unsigned long long)ARM[0].n_line, (unsigned long long)ARM[0].n_sample);
    HX_CHECK(memcmp(ARM[0].cpu, ARM[1].cpu, sizeof ARM[0].cpu) == 0, "memcmp of the 68000 state (%zu bytes) equal", sizeof ARM[0].cpu);
    HX_CHECK(memcmp(ARM[0].timing, ARM[1].timing, sizeof ARM[0].timing) == 0, "memcmp of the timing state (%zu bytes) equal", sizeof ARM[0].timing);
    HX_CHECK(chipset_equal(ARM[0].chipset, ARM[1].chipset), "memcmp of the chipset (%zu bytes, but den_rec and clx_merged) equal", sizeof ARM[0].chipset);
    HX_CHECK(ARM[0].mem_h == ARM[1].mem_h && ARM[0].drv_h == ARM[1].drv_h, "the memory and the drive equal by their byte FNV (%016llx, %016llx)", (unsigned long long)ARM[0].mem_h, (unsigned long long)ARM[0].drv_h);
    HX_CHECK(ARM[1].bar_n > fields * 200u, "the line arm hashed the whole machine at %llu barriers (chain %016llx)", (unsigned long long)ARM[1].bar_n, (unsigned long long)ARM[1].bar_chain);
    if (record) {
        FILE *f = fopen(record, "a");
        HX_CHECK(f != NULL, "the golden file %s opened for appending", record);
        if (f) { fprintf(f, "%s %llu %llu %016llx %016llx\n", name, (unsigned long long)fields, (unsigned long long)ARM[1].bar_n, (unsigned long long)ARM[1].bar_chain, (unsigned long long)ARM[1].digest); fclose(f); }
    }
    if (golden) HX_CHECK(golden_cmp(golden, name, fields, ARM[1].bar_n, ARM[1].bar_chain, ARM[1].digest),
                         "the line arm's barrier count, barrier-hash chain and F-line digest equal the golden recorded by the UNCHANGED machine (%s: %s %llu fields)", golden, name, (unsigned long long)fields);
    return hx_finish("T-DIFF");
}

/* the golden file's lines: `<name> <fields> <barriers> <barrier chain> <F-line digest>`; looked up by name and field count */
static int golden_cmp(const char *golden, const char *name, uint64_t fields, uint64_t bn, uint64_t bc, uint64_t dg)
{
    FILE *f = fopen(golden, "r"); char l[256], n[64]; unsigned long long fl, b, c, d; int found = 0, eq = 0;
    if (f) {
        while (fgets(l, sizeof l, f)) {
            if (sscanf(l, "%63s %llu %llu %llx %llx", n, &fl, &b, &c, &d) == 5 && !strcmp(n, name) && fl == fields) { found = 1; eq = (b == bn && c == bc && d == dg); }
        }
        fclose(f);
    }
    return found && eq;
}
/* T-CHAIN: run B (synthetic ROM, no input file), 12 fields, a line attached: the barrier count, the chain of every barrier hash and the F-line digest equal the golden
 * recorded by the UNCHANGED machine - the cheap instrument of the mutants (the titles' chains are T-DIFF's) */
static int t_chain(const char *golden, const char *record)
{
    uint64_t steps = 0, digest; size_t i;
    printf("=== R0562 A T-CHAIN: run B, 12 fields, a line attached: the whole-machine hash at every line against the unchanged machine's golden ===\n");
    hx_rec_init(&REC, 0); g_bar_chain = HX_FNV; g_bar_n = 0;
    HX_CHECK(boot_run_b() && hx_attach(&M, &REC, &LOG) && line_on(), "boot run B, sinks, presentation log and a line");
    while (M.bus.fields_closed < 12u && steps < HX_STEP_CAP) { REC.step = steps; if (!step_once(1)) break; hx_after_step(&REC); steps++; }
    line_off(); HX_CHECK(M.bus.fields_closed >= 12u && hx_detach(&M), "12 fields run, line and sinks detached");
    hx_after_step(&REC);
    digest = HX_FNV;
    for (i = 0; i < REC.nfl; i++) { const hx_fline_t *f = &REC.fl[i]; digest = hx_fnvb(digest, &f->frame_hash, 8); digest = hx_fnvb(digest, &f->audio_hash, 8); digest = hx_fnvb(digest, &f->rows_hash, 8); digest = hx_fnvb(digest, &f->samples, 4); digest = hx_fnvb(digest, &f->lines, 4); }
    HX_CHECK(g_bar_n > 1000u, "%llu barriers, chain %016llx, F-line digest %016llx", (unsigned long long)g_bar_n, (unsigned long long)g_bar_chain, (unsigned long long)digest);
    if (record) { FILE *f = fopen(record, "a"); if (f) { fprintf(f, "run_b 12 %llu %016llx %016llx\n", (unsigned long long)g_bar_n, (unsigned long long)g_bar_chain, (unsigned long long)digest); fclose(f); } HX_CHECK(f != NULL, "recorded to %s", record); }
    if (golden) HX_CHECK(golden_cmp(golden, "run_b", 12u, g_bar_n, g_bar_chain, digest), "the barrier count, the chain and the F-line digest equal the golden recorded by the UNCHANGED machine (%s)", golden);
    return hx_finish("T-CHAIN");
}

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "chain")) {
        const char *golden = NULL, *record = NULL; int i;
        for (i = 2; i + 1 < argc; i += 2) { if (!strcmp(argv[i], "--golden")) golden = argv[i + 1]; else if (!strcmp(argv[i], "--record")) record = argv[i + 1]; }
        return t_chain(golden, record);
    }
    if (argc >= 2 && !strcmp(argv[1], "skip")) return t_skip();
    if (argc >= 4 && !strcmp(argv[1], "diff")) {
        const char *golden = NULL, *record = NULL; int i;
        for (i = 4; i + 1 < argc; i += 2) { if (!strcmp(argv[i], "--golden")) golden = argv[i + 1]; else if (!strcmp(argv[i], "--record")) record = argv[i + 1]; }
        return t_diff(atoi(argv[2]), (uint64_t)atoll(argv[3]), golden, record);
    }
    puts("usage: test_digest_skip skip | chain | diff <-1|0|1|2> <fields> [--golden FILE | --record FILE]");
    return 2;
}
