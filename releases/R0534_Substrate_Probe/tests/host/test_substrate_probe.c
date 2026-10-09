/*
 * test_substrate_probe.c - R0534 (specs/substrate_probe.md 6.3), the host unit test T1-T12.
 *
 * It #includes the probe's own source with SP_HOST_SEAM defined, so the file under test IS substrate_probe.c: the six hardware
 * seams (system-register read, the one CSSELR write, 32/64-bit memory reads) and the four uart0 entry points are supplied here as
 * fakes that log an EVENT for everything the probe does.  The accessors the fakes replace (the `mrs`/`ldr`/`msr` of the real
 * seams) are checked by tests/check_substrate_probe.sh R2, R2b and R9, not here (spec 6.2 R2b).
 *
 * The canned register file holds DISTINCT synthetic values (not specs 3.2's predictions) so a printed field cannot be mistaken for
 * its neighbour; the goldens come from gen_golden.py, which is written from the specification and not from the C.
 *
 * Usage: test_substrate_probe <golden-dir> <expected-digests.txt> <actual-output-file>
 * Compile (run_unit_tests.sh): cc -DSP_HOST_SEAM -DAMINDS_IMAGE_NAME=... -DAMINDS_IMAGE_CONFIG=... [-DAM_SP_SKIP_X=1 -DSP_T3_TOKEN=x]
 * Without SP_T3_TOKEN/SP_T3_ALL the default build runs T1, T2, T4-T12; with one of them, T1/T2 against that build's golden and T3.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "substrate_probe.c"

static int g_checks, g_fail;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("  [FAIL] " __VA_ARGS__); printf("\n"); } } while (0)

/* ---- the canned machine ------------------------------------------------------------------------------------------------ */
#define CLOCK_STEP 400000u
static uint64_t g_csselr, g_csselr_initial, g_clock, g_cntfrq;
static const uint64_t g_ccsidr[3] = { 0x701FE00Aull, 0x201FE012ull, 0x707FE07Aull };
static const char *const g_regname[] = { "MIDR", "MPIDR", "CNTFRQ", "CNTPCT", "SCTLR_EL2", "HCR_EL2", "CPTR_EL2", "ACTLR_EL2",
    "CPACR_EL1", "CLIDR", "CCSIDR", "CBAR", "CSSELR", "CPUECTLR", "CPUACTLR", "L2CTLR" };

#define MAXEV 4096
static char *g_ev[MAXEV];
static int g_nev;
static char g_out[1 << 15];
static size_t g_outn;
static char g_line[1024];
static size_t g_linen;
static uint64_t g_wr[16];
static int g_nwr;
static uint32_t g_rd32[1024];
static int g_nrd32;
static uint32_t g_rd64[16];
static int g_nrd64;
static uint64_t g_tick_first, g_tick_last;
static int g_ticks_after_flush;

static void ev(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void ev(const char *fmt, ...)
{
    char b[1200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    if (g_nev < MAXEV) g_ev[g_nev++] = strdup(b);
}

static void reset_machine(uint64_t cntfrq)
{
    int i;
    for (i = 0; i < g_nev; i++) free(g_ev[i]);
    g_nev = 0; g_outn = 0; g_linen = 0; g_nwr = 0; g_nrd32 = 0; g_nrd64 = 0;
    g_csselr_initial = 3u; g_csselr = g_csselr_initial; g_clock = 1000u; g_cntfrq = cntfrq;
    g_tick_first = 0; g_tick_last = 0; g_ticks_after_flush = 0;
    memset(g_out, 0, sizeof g_out);
}

void uart0_init(void) { ev("INIT"); }
void uart0_putc(char c)
{
    if (g_outn + 1 < sizeof g_out) g_out[g_outn++] = c;
    if (c == '\n') { g_line[g_linen] = 0; ev("L %s", g_line); g_linen = 0; }
    else if (g_linen + 1 < sizeof g_line) g_line[g_linen++] = c;
}
void uart0_puts(const char *s) { while (*s) uart0_putc(*s++); }
void uart0_tx_flush(void) { ev("FLUSH"); }
uint32_t uart0_tx_drain(void) { return 0; }

uint64_t sp_rd_sysreg(sp_reg_t r)
{
    uint64_t v = 0;
    switch (r) {
    case SP_MIDR:      v = 0x000000004A5B6C7Dull; break;
    case SP_MPIDR:     v = 0x000000008E9FA0B1ull; break;
    case SP_CNTFRQ:    v = g_cntfrq; break;
    case SP_CNTPCT:    v = g_clock; g_clock += CLOCK_STEP; if (!g_tick_first) g_tick_first = v; g_tick_last = v; break;
    case SP_SCTLR_EL2: v = 0x0000000011D2E3F4ull; break;
    case SP_HCR_EL2:   v = 0x80000000A1B2C3D5ull; break;
    case SP_CPTR_EL2:  v = 0x13572468ull; break;
    case SP_ACTLR_EL2: v = 0x0000000000C0DE77ull; break;
    case SP_CPACR_EL1: v = 0x24681357ull; break;
    case SP_CLIDR:     v = 0x00000000089A0B1Cull; break;
    case SP_CCSIDR:    v = g_csselr < 3 ? g_ccsidr[g_csselr] : 0; break;
    case SP_CBAR:      v = 0x0000000FEDCBA980ull; break;
    case SP_CSSELR:    v = g_csselr; break;
    case SP_CPUECTLR:  v = 0x0000000000001F2Eull; break;
    case SP_CPUACTLR:  v = 0x00000000400A0B1Dull; break;
    case SP_L2CTLR:    v = 0x07654321ull; break;
    }
    ev("R %s", g_regname[r]);
    return v;
}
void sp_wr_csselr(uint64_t v)
{
    g_csselr = v;
    if (g_nwr < 16) g_wr[g_nwr++] = v;
    ev("W CSSELR 0x%016llX", (unsigned long long)v);
}
static uint32_t canned32(uintptr_t a)
{
    switch (a) {
    case 0xFF841000u: return 0x0000AA01u; case 0xFF841004u: return 0x0000BB02u; case 0xFF841008u: return 0x0000CC03u;
    case 0xFF842000u: return 0x0000DD04u; case 0xFF842004u: return 0x0000EE05u; case 0xFF8420FCu: return 0x0000FF06u;
    default: return a < 0x200u ? (0xA5000000u | (uint32_t)a) : 0u;
    }
}
uint32_t sp_rd32(uintptr_t a)
{
    if (g_nrd32 < 1024) g_rd32[g_nrd32++] = (uint32_t)a;
    ev("M32 0x%08X", (unsigned)a);
    return canned32(a);
}
uint64_t sp_rd64(uintptr_t a)
{
    if (g_nrd64 < 16) g_rd64[g_nrd64++] = (uint32_t)a;
    ev("M64 0x%08X", (unsigned)a);
    return (uint64_t)canned32(a) | ((uint64_t)canned32(a + 4) << 32);
}

/* ---- helpers ------------------------------------------------------------------------------------------------------------- */
__attribute__((unused)) static char *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    char *b;
    long sz;
    if (!f) { printf("  [FAIL] cannot open %s\n", path); g_fail++; return NULL; }
    fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc((size_t)sz + 1);
    if (fread(b, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); free(b); return NULL; }
    b[sz] = 0; fclose(f);
    if (n) *n = (size_t)sz;
    return b;
}
__attribute__((unused)) static int has_ev(const char *s) { int i; for (i = 0; i < g_nev; i++) if (!strcmp(g_ev[i], s)) return 1; return 0; }
__attribute__((unused)) static int has_ev_prefix(const char *p) { int i; for (i = 0; i < g_nev; i++) if (!strncmp(g_ev[i], p, strlen(p))) return 1; return 0; }
__attribute__((unused)) static int ev_index_prefix(const char *p) { int i; for (i = 0; i < g_nev; i++) if (!strncmp(g_ev[i], p, strlen(p))) return i; return -1; }
__attribute__((unused)) static char *events_text(void)
{
    size_t total = 1; int i; char *t;
    for (i = 0; i < g_nev; i++) total += strlen(g_ev[i]) + 1;
    t = malloc(total); t[0] = 0;
    for (i = 0; i < g_nev; i++) { strcat(t, g_ev[i]); strcat(t, "\n"); }
    return t;
}
__attribute__((unused)) static void first_diff(const char *what, const char *a, const char *b)
{
    size_t i = 0, line = 1;
    while (a[i] && a[i] == b[i]) { if (a[i] == '\n') line++; i++; }
    printf("    %s differs at line %zu, byte %zu: got '%.40s' expected '%.40s'\n", what, line, i, a + i, b + i);
}
__attribute__((unused)) static void run(uint64_t el, uint64_t cntfrq) { reset_machine(cntfrq); substrate_probe(el); g_out[g_outn] = 0; }

__attribute__((unused)) static void compare_golden(const char *dir, const char *oname, const char *ename, const char *label)
{
    char p[512]; char *go, *ge, *ae;
    snprintf(p, sizeof p, "%s/%s", dir, oname); go = slurp(p, NULL);
    snprintf(p, sizeof p, "%s/%s", dir, ename); ge = slurp(p, NULL);
    ae = events_text();
    if (go) { int ok = !strcmp(g_out, go); CHECK(ok, "%s: output differs from %s", label, oname); if (!ok) first_diff("output", g_out, go); }
    if (ge) { int ok = !strcmp(ae, ge); CHECK(ok, "%s: event order differs from %s", label, ename); if (!ok) first_diff("events", ae, ge); }
    free(go); free(ge); free(ae);
}

#if defined(SP_T3_TOKEN) || defined(SP_T3_ALL)
#define T3_BUILD 1
#endif

int main(int argc, char **argv)
{
    const char *gdir, *dig_file, *actual;
    if (argc != 4) { printf("usage: %s <golden-dir> <expected-digests.txt> <actual-output-file>\n", argv[0]); return 2; }
    gdir = argv[1]; dig_file = argv[2]; actual = argv[3];
#ifdef T3_BUILD
    (void)dig_file; (void)actual;
#endif

#ifdef T3_BUILD
    /* ---- T3: this build has skip token(s); the goldens are generated for it ---------------------------------------------- */
#ifdef SP_T3_ALL
    run(2, 62500000u);
    compare_golden(gdir, "golden_skip_all_output.txt", "golden_skip_all_events.txt", "T3 all eight skipped");
    CHECK(!has_ev_prefix("R CPTR_EL2") && !has_ev_prefix("R CPACR_EL1") && !has_ev_prefix("R CBAR") && !has_ev_prefix("R CPUECTLR")
          && !has_ev_prefix("R CPUACTLR") && !has_ev_prefix("R L2CTLR") && !has_ev_prefix("M32 0xFF84"),
          "T3: with all eight skip tokens there is a Class B read");
    CHECK(strstr(g_out, "skipped: GICD (build option)") && strstr(g_out, "skipped: L2CTLR_EL1 (build option)"), "T3: skipped lines missing");
#else
    {
        char on[64], en[64];
        snprintf(on, sizeof on, "golden_skip_%s_output.txt", SP_T3_TOKEN);
        snprintf(en, sizeof en, "golden_skip_%s_events.txt", SP_T3_TOKEN);
        run(2, 62500000u);
        compare_golden(gdir, on, en, "T3 " SP_T3_TOKEN);
        /* "the read callback is never called for that register" */
        if (!strcmp(SP_T3_TOKEN, "cbar")) CHECK(!has_ev("R CBAR"), "T3: CBAR read although skipped");
        if (!strcmp(SP_T3_TOKEN, "cpuectlr")) CHECK(!has_ev("R CPUECTLR"), "T3: CPUECTLR read although skipped");
        if (!strcmp(SP_T3_TOKEN, "cpuactlr")) CHECK(!has_ev("R CPUACTLR"), "T3: CPUACTLR read although skipped");
        if (!strcmp(SP_T3_TOKEN, "l2ctlr")) CHECK(!has_ev("R L2CTLR"), "T3: L2CTLR read although skipped");
        if (!strcmp(SP_T3_TOKEN, "cptr")) CHECK(!has_ev("R CPTR_EL2"), "T3: CPTR_EL2 read although skipped");
        if (!strcmp(SP_T3_TOKEN, "cpacr")) CHECK(!has_ev("R CPACR_EL1"), "T3: CPACR_EL1 read although skipped");
        if (!strcmp(SP_T3_TOKEN, "gicd")) CHECK(!has_ev_prefix("M32 0xFF8410"), "T3: GICD read although skipped");
        if (!strcmp(SP_T3_TOKEN, "gicc")) CHECK(!has_ev_prefix("M32 0xFF8420"), "T3: GICC read although skipped");
    }
#endif
    printf("T3 (%s): %d checks, %d failed\n",
#ifdef SP_T3_ALL
           "all",
#else
           SP_T3_TOKEN,
#endif
           g_checks, g_fail);
    return g_fail ? 1 : 0;
#else
    /* ---- the default build ------------------------------------------------------------------------------------------------ */
    {
        int i; size_t n; char *exp; uint64_t h;
        const unsigned long long allowed_hi[] = { 0 };
        (void)allowed_hi;

        /* T1 + T2: output and whole event sequence at entry EL=2 */
        run(2, 62500000u);
        {   FILE *f = fopen(actual, "wb"); if (f) { fwrite(g_out, 1, g_outn, f); fclose(f); } }
        compare_golden(gdir, "golden_probe_output.txt", "golden_event_order.txt", "T1/T2");

        /* T5: the only write is CSSELR, four times: 0, 1, 2, then the value read at the start */
        CHECK(g_nwr == 4 && g_wr[0] == 0 && g_wr[1] == 1 && g_wr[2] == 2 && g_wr[3] == g_csselr_initial,
              "T5: CSSELR writes are %d (want 0,1,2,restore %llu)", g_nwr, (unsigned long long)g_csselr_initial);
        for (i = 0; i < g_nev; i++) CHECK(g_ev[i][0] != 'W' || !strncmp(g_ev[i], "W CSSELR", 8), "T5: a write other than CSSELR: %s", g_ev[i]);

        /* T6: the memory addresses read are exactly the set the specification names */
        {
            int seen32[0x200 / 4]; int bad = 0; unsigned a;
            memset(seen32, 0, sizeof seen32);
            for (i = 0; i < g_nrd32; i++) {
                uint32_t x = g_rd32[i];
                if (x >= 0xFF841000u) continue;                 /* GIC words: T7 */
                if (x >= 0x200u || (x & 3u)) { bad++; continue; }
                seen32[x / 4]++;
            }
            for (a = 0; a < 0x200; a += 4) {
                int want = (a <= 0xD4) || (a == 0xF8) || (a == 0xFC) || (a >= 0x100);
                if ((seen32[a / 4] != 0) != want) bad++;
                if (seen32[a / 4] > 1) bad++;
            }
            CHECK(bad == 0, "T6: the 32-bit memory read set is not {0x000..0x0D4, 0xF8, 0xFC, 0x100..0x1FC} (%d wrong)", bad);
            CHECK(g_nrd64 == 4 && g_rd64[0] == 0xD8 && g_rd64[1] == 0xE0 && g_rd64[2] == 0xE8 && g_rd64[3] == 0xF0,
                  "T6: the 64-bit reads are not {0xD8,0xE0,0xE8,0xF0}");
        }
        /* T7: exactly six GIC addresses */
        {
            static const uint32_t want[6] = { 0xFF841000u, 0xFF841004u, 0xFF841008u, 0xFF842000u, 0xFF842004u, 0xFF8420FCu };
            int found[6] = {0}, extra = 0, k;
            for (i = 0; i < g_nrd32; i++) {
                if (g_rd32[i] < 0xFF000000u) continue;
                for (k = 0; k < 6; k++) if (g_rd32[i] == want[k]) { found[k]++; break; }
                if (k == 6) extra++;
            }
            for (k = 0; k < 6; k++) CHECK(found[k] == 1, "T7: GIC address %08X read %d times", (unsigned)want[k], found[k]);
            CHECK(extra == 0, "T7: %d GIC-window read(s) outside the six", extra);
        }
        /* T12: only the words 0xD8..0xFF are printed raw; no line carries more than the grammar's fields */
        {
            const char *p = g_out; int bad = 0, seen_d8 = 0;
            while ((p = strstr(p, "A50000")) != NULL) {
                unsigned lo;
                if (sscanf(p + 6, "%2x", &lo) == 1) {
                    if (lo >= 0xD8 && lo <= 0xFF) { if (lo == 0xD8) seen_d8++; } else bad++;
                }
                p += 6;
            }
            CHECK(bad == 0, "T12: %d printed word(s) of addresses outside 0xD8-0xFF", bad);
            CHECK(strstr(g_out, "d8=0xA50000DCA50000D8") && strstr(g_out, "e0=0xA50000E4A50000E0") && strstr(g_out, "e8=0xA50000ECA50000E8")
                  && strstr(g_out, "f0=0xA50000F4A50000F0") && strstr(g_out, "f8=0xA50000F8 ") && strstr(g_out, "fc=0xA50000FC\n"),
                  "T12: an approved word is not printed");
            {   /* every line: at most four 0x-numbers (the spin line), no line of eight words */
                char *copy = strdup(g_out), *l = copy, *nl; int worst = 0;
                while ((nl = strchr(l, '\n')) != NULL) {
                    int c = 0; char *q = l; *nl = 0;
                    while ((q = strstr(q, "0x")) != NULL) { c++; q += 2; }
                    if (c > worst) worst = c;
                    l = nl + 1;
                }
                free(copy);
                CHECK(worst <= 4, "T12: a line carries %d hexadecimal numbers (the grammar's maximum is 4)", worst);
            }
        }
        /* T8: hex width and case */
        {
            reset_machine(1);
            sp_hex(1, 16); uart0_putc('|'); sp_hex(1, 8); uart0_putc('|'); sp_hex(0xABCDEFu, 8); uart0_putc('|'); sp_dec(0); uart0_putc('|'); sp_dec(54000000u);
            g_out[g_outn] = 0;
            CHECK(!strcmp(g_out, "0x0000000000000001|0x00000001|0x00ABCDEF|0|54000000"), "T8: formatting is '%s'", g_out);
        }
        /* T9: after the last flush the fake clock advances >= 20 ms; with CNTFRQ = 0 the 54 MHz default is used */
        {
            run(2, 62500000u);
            CHECK(g_tick_last - g_tick_first >= 62500000u / 50u, "T9: the clock advanced %llu ticks, want >= %u",
                  (unsigned long long)(g_tick_last - g_tick_first), 62500000u / 50u);
            CHECK(strcmp(g_ev[g_nev - 6], "FLUSH") == 0, "T9: the wait does not follow the last flush");
            run(2, 0);
            CHECK(g_tick_last - g_tick_first >= 54000000u / 50u, "T9: with CNTFRQ=0 the clock advanced %llu ticks, want >= %u",
                  (unsigned long long)(g_tick_last - g_tick_first), 54000000u / 50u);
            CHECK(g_tick_last - g_tick_first < 54000000u / 50u + CLOCK_STEP, "T9: with CNTFRQ=0 the wait overshoots (not 54 MHz)");
        }
        /* T10: kib arithmetic on the three Table 4-37 encodings */
        CHECK(sp_ccsidr_kib(0x701FE00Aull) == 32 && sp_ccsidr_kib(0x201FE012ull) == 48 && sp_ccsidr_kib(0x707FE07Aull) == 1024,
              "T10: kib is %llu/%llu/%llu", (unsigned long long)sp_ccsidr_kib(0x701FE00Aull), (unsigned long long)sp_ccsidr_kib(0x201FE012ull),
              (unsigned long long)sp_ccsidr_kib(0x707FE07Aull));
        /* T11: the published FNV-1a 64 vectors through the unit's own byte loop; the canned windows against fnv_check.py */
        {
            static const char *const in[3] = { "", "a", "foobar" };
            static const uint64_t want[3] = { 0xCBF29CE484222325ull, 0xAF63DC4C8601EC8Cull, 0x85944171F73967E8ull };
            for (i = 0; i < 3; i++) {
                const char *s = in[i]; h = SP_FNV_BASIS;
                while (*s) h = sp_fnv1a_byte(h, (uint8_t)*s++);
                CHECK(h == want[i], "T11: vector %d is %016llX", i, (unsigned long long)h);
            }
            exp = slurp(dig_file, &n);
            if (exp) {
                char *p = exp;
                reset_machine(1);
                for (i = 0; i < 15; i++) {
                    unsigned long long e = strtoull(p, &p, 16);
                    h = sp_digest_window(sp_win_start((unsigned)i), sp_win_len((unsigned)i));
                    CHECK(h == e, "T11: window %d digest %016llX, independent %016llX", i, (unsigned long long)h, e);
                }
                free(exp);
            }
        }
        /* T4: entry EL=1 */
        run(1, 62500000u);
        compare_golden(gdir, "golden_el1_output.txt", "golden_el1_events.txt", "T4 (EL=1)");
        {
            static const char *const nope[] = { "R SCTLR_EL2", "R HCR_EL2", "R CPTR_EL2", "R ACTLR_EL2", "R CPUECTLR", "R CPUACTLR", "R L2CTLR" };
            unsigned k;
            for (k = 0; k < sizeof nope / sizeof nope[0]; k++) CHECK(!has_ev(nope[k]), "T4: '%s' at entry EL=1", nope[k]);
            CHECK(strstr(g_out, "el2: not read (entry EL=1)") && strstr(g_out, "cptr_el2: not read (entry EL=1)") && strstr(g_out, "cpu: not read (entry EL=1)"),
                  "T4: a 'not read' line is missing");
            for (k = 0; k < 2; k++) {
                const char *reg = k ? "R CBAR" : "R CPACR_EL1";
                const char *mark = k ? "L [SUBSTRATE] reading CBAR_EL1 " : "L [SUBSTRATE] reading CPACR_EL1 ";
                int r = ev_index_prefix(reg);
                CHECK(r >= 2 && !strcmp(g_ev[r - 1], "FLUSH") && !strncmp(g_ev[r - 2], mark, strlen(mark)), "T4: %s is not preceded by its marker and a flush", reg);
            }
        }
        /* T2, the clause the golden cannot state on its own: before each Class B read, marker then flush, nothing between */
        run(2, 62500000u);
        {
            static const char *const classb[] = { "R CPTR_EL2", "R CPACR_EL1", "R CBAR", "R CPUECTLR", "R CPUACTLR", "R L2CTLR", "M32 0xFF841000", "M32 0xFF842000" };
            unsigned k;
            for (k = 0; k < sizeof classb / sizeof classb[0]; k++) {
                int r = ev_index_prefix(classb[k]);
                CHECK(r >= 2 && !strcmp(g_ev[r - 1], "FLUSH") && !strncmp(g_ev[r - 2], "L [SUBSTRATE] reading ", 22), "T2: %s is not directly after marker+flush", classb[k]);
            }
        }
    }
    printf("T1-T12 (default build): %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
#endif
}
