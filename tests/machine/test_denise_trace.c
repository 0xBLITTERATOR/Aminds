/*
 * test_denise_trace.c - R0446 (ADR-0054 D5) - THE DENISE TRACE ORACLE.
 *
 * The research oracle of research/Denise_Cost cycle 2
 * (research/denise-s2-defer:research/Denise_Cost/tools/denise_trace.c)
 * promoted to a host test, because the exactness claim it proved on a
 * scratch branch is the claim R0446 SHIPS: the deferred Denise runs
 * den_tick's per-clock work at the first observation after its clock
 * rather than at the clock itself, and NOTHING a program can see may
 * differ.
 *
 * WHAT IT TRACES - everything Denise PUBLISHES or a program can OBSERVE,
 * over three real guests:
 *
 *   L <cck> <vpos> <units> <hash>   one record per completed display
 *                                   line, taken the step after vpos
 *                                   changes: FNV-1a over the published
 *                                   Display Representation (colour[],
 *                                   code[], sprites[], units, vpos).
 *   S <step> <cck> <clxdat> <hash>  every 997 steps: CLXDAT read through
 *                                   the read-and-clear path, then FNV-1a
 *                                   over the whole Denise + sprite
 *                                   converter state.
 *   END steps=.. cck=.. lines=.. samples=..
 *
 * WHY THIS SHAPE, AND WHY IT NEEDS NO am_chipset_denise_sync CALL. Both
 * observation points are flush points of the shipped model itself, which
 * is the point: the test observes the way a PROGRAM observes, not the way
 * a white-box harness does.
 *
 *   - The S record's CLXDAT read goes through
 *     am_chipset_custom_read_effect, which ADR-0054 D1 makes a flush
 *     site (it is the one CPU-readable pipeline output, ADR-0039 C-CX3),
 *     so the state hashed immediately after it is a SETTLED state.
 *   - The L record is read after the hpos == 0 tick that published the
 *     line, and that tick flushes the previous line's pending run before
 *     publishing (ADR-0054 D1 site 4). den_done_units/den_done_vpos and
 *     the completed buffer are therefore final the instant the boundary
 *     passes, whatever is pending for the new line.
 *
 * The 997-step sampling is deliberately SPARSE (a prime, so it does not
 * lock to any line or frame period): a dense sample would flush at every
 * step and prove nothing about the batched path. Between two samples the
 * deferred engine runs whole runs of clocks unflushed, which is exactly
 * the path under test.
 *
 * THE GOLDENS WERE GENERATED FROM THE PRE-CHANGE ENGINE, in their own
 * commit, exactly as ADR-0042's per-clock goldens were and for the same
 * reason: a golden generated from the engine it is meant to check is not
 * an oracle. Regenerate them only from an engine you are prepared to
 * defend as correct - and never as part of making this test pass.
 *
 * PRE-DECLARED NON-DEGENERACY (ADR-0054 D5). A trace of a guest that
 * crashed into a tight loop after fifty steps would also reproduce byte
 * for byte, so the counts are floored - scaled down from the research's
 * own 8,000,000-step figures:
 *
 *   >= 40,000 published lines   (the research measured ~44,169)
 *   >= 2,000 samples            (2,000,000 / 997 = 2,006 - THE BINDING
 *                                floor: it is what detects a guest that
 *                                stops early, since the run ends at
 *                                cpu.stopped)
 *   >= 312 distinct line hashes (a full PAL field's line numbers; the
 *                                hash covers vpos, so this asserts that
 *                                a WHOLE FIELD was published, not that
 *                                the content varies. 313 was rulez's
 *                                observed value and would leave no
 *                                headroom.)
 *
 * The floors are asserted in BOTH modes: a generation that misses them
 * is not a golden.
 *
 *   ./test_denise_trace                 check against the frozen goldens
 *   ./test_denise_trace --generate DIR  write DIR/denise_trace_<g>.golden
 *
 * THE GUESTS ARE FROZEN BINARIES, not build products (R-1 in the Gate 3
 * notes): `verify` must run on a clean checkout with no m68k cross
 * toolchain (the CMakeLists says so at every m68k target), and a golden
 * is meaningless without the exact guest image it was taken from. rulez
 * uses tests/execution/frozen/rulez68k.bin, already frozen since R0378
 * for tools/check_rpi4_boot_image.sh; busy and busy_real are frozen
 * beside the goldens by that same precedent, with their sha256 files.
 *
 * No dynamic allocation: every buffer here is static or automatic
 * (ADR-0016 C10's discipline, kept in the test layer too).
 */
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#ifndef AM_SOURCE_DIR
#define AM_SOURCE_DIR "."
#endif

/* The am68k_timed_check boot contract, verbatim: the same three
 * constants every guest in this repository is loaded and entered with. */
#define BOOT_SSP         0x00078000u
#define LOAD_ADDRESS     0x00000FFCu
#define ENTRY_ADDRESS    0x00001000u

#define SAMPLE_EVERY     997ull
#define TRACE_STEPS      2000000ull

#define MIN_LINES        40000ull
#define MIN_SAMPLES      2000ull
#define MIN_DISTINCT     312ull

#define RECORD_MAX       128

/*
 * The distinct-line-hash counter. Open addressing over a power-of-two
 * table with a `used` bitmap beside it, so that a hash of zero is not
 * mistaken for an empty slot. 131,072 slots against the ~44,000 lines a
 * 2,000,000-step run publishes is a load factor of 0.34 - the table
 * cannot fill, and the insert loop cannot spin.
 */
#define HTAB_BITS        17u
#define HTAB_SIZE        (1u << HTAB_BITS)

static am_machine_t g_machine;
static uint64_t g_htab[HTAB_SIZE];
static uint8_t g_htab_used[HTAB_SIZE];
static char g_record[RECORD_MAX];
static char g_golden_line[RECORD_MAX];

static int g_failures;

static void fail(const char *what)
{
    printf("  [FAIL] %s\n", what);
    g_failures++;
}

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    size_t i;

    for (i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

static uint64_t hash_line(const am_display_line_t *l)
{
    uint64_t h = 0xCBF29CE484222325ull;

    h = fnv(h, l->colour, (size_t)l->units * sizeof(uint16_t));
    h = fnv(h, l->code, (size_t)l->units);
    h = fnv(h, l->sprites, (size_t)l->units);
    h = fnv(h, &l->units, sizeof(l->units));
    h = fnv(h, &l->vpos, sizeof(l->vpos));
    return h;
}

/*
 * The whole Denise pipeline plus the sprite converters - the state a
 * deferred clock has not yet computed. Field for field the research
 * oracle's list, unchanged: the serialisers, the window/colour outputs,
 * the two quiescence flags, the collision register and the eight sprite
 * converters. The pending-run fields themselves are DELIBERATELY absent:
 * they are internal to the deferral and are always empty at a flush
 * point anyway, and hashing them would make the golden un-generable from
 * the pre-change engine.
 */
static uint64_t hash_state(const am_chipset_t *c)
{
    uint64_t h = 0xCBF29CE484222325ull;

    h = fnv(h, c->den_sr, sizeof(c->den_sr));
    h = fnv(h, &c->den_sr_left, sizeof(c->den_sr_left));
    h = fnv(h, &c->den_out, sizeof(c->den_out));
    /* R0551 / ADR-0037 A1 (D7-A1): den_hist is retired (kept unwritten in the Reference, R-DNHIST-REF); the pending-load state that
     * replaced it is hashed in its place - the same 48 bytes, all zero in a guest that never displays a bitplane word */
    h = fnv(h, &c->den_dl, sizeof(c->den_dl));
    h = fnv(h, &c->den_hold, sizeof(c->den_hold));
    h = fnv(h, &c->den_units, sizeof(c->den_units));
    h = fnv(h, &c->den_cur, sizeof(c->den_cur));
    h = fnv(h, &c->den_pf_quiet, sizeof(c->den_pf_quiet));
    h = fnv(h, &c->den_spr_quiet, sizeof(c->den_spr_quiet));
    h = fnv(h, &c->clxdat, sizeof(c->clxdat));
    h = fnv(h, c->spr_sr_a, sizeof(c->spr_sr_a));
    h = fnv(h, c->spr_sr_b, sizeof(c->spr_sr_b));
    h = fnv(h, c->spr_sr_left, sizeof(c->spr_sr_left));
    h = fnv(h, c->spr_out, sizeof(c->spr_out));
    h = fnv(h, c->spr_armed, sizeof(c->spr_armed));
    return h;
}

static void htab_clear(void)
{
    memset(g_htab, 0, sizeof(g_htab));
    memset(g_htab_used, 0, sizeof(g_htab_used));
}

/* Returns 1 if `h` was not seen before in this run. */
static int htab_insert(uint64_t h)
{
    unsigned i = (unsigned)(h >> (64u - HTAB_BITS)) & (HTAB_SIZE - 1u);

    for (;;) {
        if (g_htab_used[i] == 0u) {
            g_htab_used[i] = 1u;
            g_htab[i] = h;
            return 1;
        }
        if (g_htab[i] == h) {
            return 0;
        }
        i = (i + 1u) & (HTAB_SIZE - 1u);
    }
}

typedef struct {
    const char *name;
    const char *guest;          /* absolute, through AM_SOURCE_DIR */
} guest_t;

static const guest_t k_guests[3] = {
    { "busyreal", AM_SOURCE_DIR "/tests/machine/frozen/busyreal68k.bin" },
    { "busy",     AM_SOURCE_DIR "/tests/machine/frozen/busy68k.bin" },
    { "rulez",    AM_SOURCE_DIR "/tests/execution/frozen/rulez68k.bin" },
};

typedef struct {
    FILE *out;                  /* generate mode, else NULL */
    FILE *golden;               /* check mode, else NULL */
    int   golden_ok;
    unsigned long long records;
    unsigned long long first_bad;
    char  got[RECORD_MAX];
    char  want[RECORD_MAX];
} sink_t;

static void trim_newline(char *s)
{
    size_t n = strlen(s);

    while (n > 0u && (s[n - 1u] == '\n' || s[n - 1u] == '\r')) {
        s[--n] = '\0';
    }
}

/*
 * One record out. In generate mode it is written; in check mode it is
 * compared against the golden's next line and the FIRST difference is
 * kept with its record index - a golden diff that reports "line 31,412 of
 * 46,000 differs" is actionable; "the files differ" is not.
 */
static void emit(sink_t *s, const char *record)
{
    s->records++;
    if (s->out != NULL) {
        fprintf(s->out, "%s\n", record);
        return;
    }
    if (s->golden == NULL || !s->golden_ok) {
        return;
    }
    if (fgets(g_golden_line, (int)sizeof(g_golden_line), s->golden) == NULL) {
        s->golden_ok = 0;
        s->first_bad = s->records;
        (void)snprintf(s->got, sizeof(s->got), "%s", record);
        (void)snprintf(s->want, sizeof(s->want), "<end of golden>");
        return;
    }
    trim_newline(g_golden_line);
    if (strcmp(g_golden_line, record) != 0) {
        s->golden_ok = 0;
        s->first_bad = s->records;
        (void)snprintf(s->got, sizeof(s->got), "%s", record);
        (void)snprintf(s->want, sizeof(s->want), "%s", g_golden_line);
    }
}

/* Loads the guest and boots it exactly as am68k_timed_check does. */
static int boot(am_machine_t *m, const char *path)
{
    unsigned char vector_image[8];
    uint32_t address = LOAD_ADDRESS;
    FILE *f;
    int byte;

    /* The three guests share one static machine, so the struct is cleared
     * before each boot: am_machine_init refuses an already-initialized
     * machine (AM_ERROR_ALREADY_INITIALIZED), and there is no teardown
     * entry point to call instead - a machine holds no resource to
     * release, which is the whole point of ADR-0016 C10's no-heap rule. */
    memset(m, 0, sizeof(*m));
    if (am_machine_init(m) != AM_OK) {
        printf("  [FAIL] am_machine_init failed\n");
        return 0;
    }
    f = fopen(path, "rb");
    if (f == NULL) {
        printf("  [FAIL] cannot open guest %s\n", path);
        return 0;
    }
    while ((byte = fgetc(f)) != EOF) {
        if (am_memory_storage_write8(&m->memory, address++, (uint8_t)byte) != AM_OK) {
            fclose(f);
            printf("  [FAIL] cannot load guest %s\n", path);
            return 0;
        }
    }
    fclose(f);
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        printf("  [FAIL] cannot boot guest %s\n", path);
        return 0;
    }
    return 1;
}

static void run_guest(const guest_t *g, const char *generate_dir)
{
    am_machine_t *m = &g_machine;
    sink_t s;
    char path[512];
    unsigned long long steps = 0ull;
    unsigned long long lines = 0ull;
    unsigned long long samples = 0ull;
    unsigned long long distinct = 0ull;
    uint16_t last_vpos;

    memset(&s, 0, sizeof(s));
    s.golden_ok = 1;
    htab_clear();

    if (generate_dir != NULL) {
        (void)snprintf(path, sizeof(path), "%s/denise_trace_%s.golden",
                       generate_dir, g->name);
        s.out = fopen(path, "wb");
        if (s.out == NULL) {
            fail("cannot open the golden for writing");
            return;
        }
    } else {
        (void)snprintf(path, sizeof(path),
                       AM_SOURCE_DIR "/tests/machine/frozen/denise_trace_%s.golden",
                       g->name);
        s.golden = fopen(path, "rb");
        if (s.golden == NULL) {
            fail("cannot open the frozen golden");
            printf("         %s\n", path);
            return;
        }
    }

    if (!boot(m, g->guest)) {
        g_failures++;
        if (s.out != NULL) { fclose(s.out); }
        if (s.golden != NULL) { fclose(s.golden); }
        return;
    }
    last_vpos = m->timing.vpos;

    while (!m->cpu.stopped && steps < TRACE_STEPS) {
        if (am_machine_step(m) != AM_OK) {
            fail("am_machine_step failed");
            break;
        }
        steps++;
        if (m->timing.vpos != last_vpos) {
            am_display_line_t l;

            last_vpos = m->timing.vpos;
            if (am_chipset_display_line(&m->chipset, &l) == AM_OK) {
                uint64_t h = hash_line(&l);

                (void)snprintf(g_record, sizeof(g_record), "L %llu %u %u %016llx",
                               (unsigned long long)m->timing.cck,
                               (unsigned)l.vpos, (unsigned)l.units,
                               (unsigned long long)h);
                emit(&s, g_record);
                lines++;
                distinct += (unsigned long long)htab_insert(h);
            }
        }
        if (steps % SAMPLE_EVERY == 0ull) {
            uint16_t clx = 0u;

            (void)am_chipset_custom_read_effect(&m->chipset,
                                                AM_CHIPSET_CUSTOM_CLXDAT, &clx);
            (void)snprintf(g_record, sizeof(g_record), "S %llu %llu %04x %016llx",
                           steps, (unsigned long long)m->timing.cck,
                           (unsigned)clx,
                           (unsigned long long)hash_state(&m->chipset));
            emit(&s, g_record);
            samples++;
        }
    }
    (void)snprintf(g_record, sizeof(g_record),
                   "END steps=%llu cck=%llu lines=%llu samples=%llu",
                   steps, (unsigned long long)m->timing.cck, lines, samples);
    emit(&s, g_record);

    /* A golden with records LEFT OVER is as wrong as one that differs. */
    if (s.golden != NULL && s.golden_ok
            && fgets(g_golden_line, (int)sizeof(g_golden_line), s.golden) != NULL) {
        trim_newline(g_golden_line);
        s.golden_ok = 0;
        s.first_bad = s.records + 1ull;
        (void)snprintf(s.got, sizeof(s.got), "<end of trace>");
        (void)snprintf(s.want, sizeof(s.want), "%s", g_golden_line);
    }

    if (s.out != NULL) { fclose(s.out); }
    if (s.golden != NULL) { fclose(s.golden); }

    printf("  %-9s steps=%llu cck=%llu lines=%llu samples=%llu distinct=%llu records=%llu\n",
           g->name, steps, (unsigned long long)m->timing.cck, lines, samples,
           distinct, s.records);

    if (lines < MIN_LINES) {
        fail("fewer published lines than the pre-declared floor (40,000)");
    }
    if (samples < MIN_SAMPLES) {
        fail("fewer samples than the pre-declared floor (2,000) - the guest"
             " stopped early");
    }
    if (distinct < MIN_DISTINCT) {
        fail("fewer distinct line hashes than the pre-declared floor (312) -"
             " no full PAL field was published");
    }
    if (generate_dir == NULL) {
        if (s.golden_ok) {
            printf("  [PASS] %s: %llu records reproduce the frozen golden byte for byte\n",
                   g->name, s.records);
        } else {
            printf("  [FAIL] %s: record %llu differs from the frozen golden\n",
                   g->name, s.first_bad);
            printf("           got:  %s\n", s.got);
            printf("           want: %s\n", s.want);
            g_failures++;
        }
    }
}

int main(int argc, char **argv)
{
    const char *generate_dir = NULL;
    unsigned i;

    if (argc == 3 && strcmp(argv[1], "--generate") == 0) {
        generate_dir = argv[2];
    } else if (argc != 1) {
        fprintf(stderr, "usage: %s [--generate <dir>]\n", argv[0]);
        return 4;
    }

    printf("=== R0446 - the Denise trace oracle (ADR-0054 D5) ===\n");
    printf("Three guests, %llu steps each; every published line and, every %llu\n",
           TRACE_STEPS, SAMPLE_EVERY);
    printf("steps, a CLXDAT read-and-clear plus the whole Denise state.\n");
    if (generate_dir != NULL) {
        printf("GENERATING into %s - the goldens must come from the PRE-CHANGE\n",
               generate_dir);
        printf("engine, never from the engine they are meant to check.\n");
    }

    for (i = 0u; i < 3u; i++) {
        run_guest(&k_guests[i], generate_dir);
    }

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
