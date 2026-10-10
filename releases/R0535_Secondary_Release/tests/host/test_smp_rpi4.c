/*
 * test_smp_rpi4.c - R0535 (specs/secondary_release.md 5.3), the host unit test T1-T18 of core 0's side of the secondary release.
 *
 * It #includes smp_rpi4.c itself with SMP_HOST_SEAM defined, so the file under test IS smp_rpi4.c in its HOST form: smp_fetch is
 * composed from the separate seams smp_dc_civac / smp_dsb_sy / smp_rd64, so the event log shows the protocol (the TARGET form, one asm
 * block, is checked on the real objects by tests/check_smp_release.sh R3).  Every seam is a fake defined here, BEFORE the include, and
 * every seam call appends to an EVENT LOG; the console (uart0_puts) writes into a buffer.  Memory is a fake: addresses below 0x1000 are a
 * fake low-memory array (the spin words), everything else is the real host arrays g_smp_rec, g_smp_param, g_smp_stack.  A FAKE
 * SECONDARY, run by the fake smp_sev, fills the released core's record as smp_entry.S would, with DISTINCT synthetic values per field so
 * a printed field cannot be mistaken for its neighbour.  smp_halt_forever longjmps back.  The goldens come from gen_golden.py, which is
 * written from the specification, not from this file or the C under test.
 *
 * Usage: test_smp_rpi4 <golden-dir> <capture-output-dir>      (the captures feed check_log_grammar.sh: T17)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <setjmp.h>
#include "uart0.h"
#include "smp_rpi4.h"

static int g_checks, g_fail;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("  [FAIL] " __VA_ARGS__); printf("\n"); } } while (0)

/* ---- the fake machine ----------------------------------------------------------------------------------------------- */
#define F_TTBR0 0x0000000000123000ull
#define F_MAIR  0x00000000000004FFull
#define F_TCR   0x0000000200803519ull
#define F_ENTRY 0x0000000000111490ull
#define F_SCTLR_ON 0x0000000030D01805ull          /* SMP_SCTLR_EL1_INIT | SMP_SCTLR_MCI: core 0 after mmu_enable */

char smp_vectors_el1[2048] __attribute__((aligned(2048)));
char smp_vectors_el2[2048] __attribute__((aligned(2048)));

static uint64_t g_low[0x1000 / 8];
static uint64_t g_cnt, g_cnt_step, g_freq_val, g_sctlr_val;
static int g_out_at_flush, g_halts;
static jmp_buf g_jmp;

enum { M_ARRIVE = 0, M_NEVER, M_SPIN_NONZERO };
static int g_mode[4];
static unsigned g_released_core;                  /* the core whose spin word was stored last */
static uint64_t g_t0_seen[4];                     /* the counter value the fake secondary saw as t0 */
static void (*g_tweak)(unsigned n, smp_rec_t *r);

#define MAXEV 400000
static char *g_ev[MAXEV];
static int g_nev, g_nev_total;
static char g_out[1 << 16];
static int g_outn;

static void ev(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void ev(const char *fmt, ...)
{
    char b[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    g_nev_total++;
    if (g_nev < MAXEV) g_ev[g_nev++] = strdup(b);
}

static void clear_log(void)
{
    int i;
    for (i = 0; i < g_nev; i++) free(g_ev[i]);
    g_nev = 0; g_nev_total = 0; g_outn = 0; g_out[0] = 0;
}

/* address -> symbolic label, so the goldens hold no host address */
static const struct { unsigned off; const char *name; } k_fields[] = {
    { SMP_E_STEP, "e_step" }, { SMP_E_ENTRY_X0, "e_entry_x0" }, { SMP_E_CUREL, "e_curel" }, { SMP_E_MIDR, "e_midr" },
    { SMP_E_MPIDR, "e_mpidr" }, { SMP_E_SCTLR_EL2, "e_sctlr_el2" }, { SMP_E_HCR_EL2, "e_hcr_el2" }, { SMP_E_ACTLR_EL2, "e_actlr_el2" },
    { SMP_E_CPUACTLR, "e_cpuactlr" }, { SMP_E_CPUECTLR0, "e_cpuectlr0" }, { SMP_E_CPUECTLR1, "e_cpuectlr1" }, { SMP_E_CNTFRQ, "e_cntfrq" },
    { SMP_E_DAIF, "e_daif" }, { SMP_E_CPTR_EL2, "e_cptr_el2" }, { SMP_E_CPACR_EL1, "e_cpacr_el1" }, { SMP_E_CNTHCTL_EL2, "e_cnthctl_el2" },
    { SMP_E_MDCR_EL2, "e_mdcr_el2" }, { SMP_E_CNTKCTL_EL1, "e_cntkctl_el1" }, { SMP_E_CPTR_AFTER, "e_cptr_after" },
    { SMP_E_CPACR_AFTER, "e_cpacr_after" }, { SMP_E_F_VALID, "e_f_valid" }, { SMP_E_F_VEC, "e_f_vec" }, { SMP_E_F_ESR, "e_f_esr" },
    { SMP_E_F_ELR, "e_f_elr" }, { SMP_E_F_FAR, "e_f_far" }, { SMP_E_F_SPSR, "e_f_spsr" }, { SMP_E_F_CUREL, "e_f_curel" },
    { SMP_LATE_OFF + SMP_L_STATE, "l_state" }, { SMP_LATE_OFF + SMP_L_ARRIVAL, "l_arrival" }, { SMP_LATE_OFF + SMP_L_FPCR, "l_fpcr" },
    { SMP_LATE_OFF + SMP_L_FP_OK, "l_fp_ok" }, { SMP_LATE_OFF + SMP_L_SCTLR_EL1, "l_sctlr_el1" }, { SMP_LATE_OFF + SMP_L_TTBR0, "l_ttbr0" },
    { SMP_LATE_OFF + SMP_L_STEP, "l_step" }, { SMP_LATE_OFF + SMP_L_STK_OK, "l_stk_ok" }, { SMP_LATE_OFF + SMP_L_WAKES, "l_wakes" },
    { SMP_LATE_OFF + SMP_L_F_VALID, "l_f_valid" }, { SMP_LATE_OFF + SMP_L_F_VEC, "l_f_vec" }, { SMP_LATE_OFF + SMP_L_F_ESR, "l_f_esr" },
    { SMP_LATE_OFF + SMP_L_F_ELR, "l_f_elr" }, { SMP_LATE_OFF + SMP_L_F_FAR, "l_f_far" }, { SMP_LATE_OFF + SMP_L_F_SPSR, "l_f_spsr" },
    { SMP_LATE_OFF + SMP_L_F_CUREL, "l_f_curel" }, { SMP_LATE_OFF + SMP_L_SP, "l_sp" },
};
#define NFIELDS ((int)(sizeof k_fields / sizeof k_fields[0]))

static const char *lab(uintptr_t a)
{
    static char b[8][64];
    static int r;
    char *o = b[r++ & 7];
    uintptr_t rec = (uintptr_t)g_smp_rec, par = (uintptr_t)&g_smp_param, stk = (uintptr_t)g_smp_stack;
    int i;

    if (a < 0x1000u) {
        if (a >= SMP_SPIN_BASE && (a - SMP_SPIN_BASE) % 8u == 0 && (a - SMP_SPIN_BASE) / 8u <= 3u)
            snprintf(o, 64, "spin%u", (unsigned)((a - SMP_SPIN_BASE) / 8u));
        else
            snprintf(o, 64, "low+0x%X", (unsigned)a);
    } else if (a >= rec && a < rec + sizeof g_smp_rec) {
        unsigned n = (unsigned)((a - rec) / SMP_REC_SIZE) + 1u, off = (unsigned)((a - rec) % SMP_REC_SIZE);
        snprintf(o, 64, "rec%u+0x%X", n, off);
        for (i = 0; i < NFIELDS; i++)
            if (k_fields[i].off == off) snprintf(o, 64, "rec%u.%s", n, k_fields[i].name);
    } else if (a >= par && a < par + sizeof g_smp_param) {
        unsigned off = (unsigned)(a - par);
        snprintf(o, 64, off == 0 ? "param.ttbr0" : off == 8 ? "param.mair" : off == 16 ? "param.tcr" : "param+0x%X", off);
    } else if (a >= stk && a < stk + sizeof g_smp_stack) {
        unsigned n = (unsigned)((a - stk) / SMP_STACK_SIZE) + 1u, off = (unsigned)((a - stk) % SMP_STACK_SIZE);
        if (off == 0) snprintf(o, 64, "stack%u.canary", n); else snprintf(o, 64, "stack%u+0x%X", n, off);
    } else {
        snprintf(o, 64, "0x%016llX", (unsigned long long)a);
    }
    return o;
}

static uint64_t *mem(uintptr_t a) { return a < 0x1000u ? &g_low[a / 8u] : (uint64_t *)a; }

/* the fake secondary: what smp_entry.S would leave in the record of a core that joined */
static void fill_record(unsigned n)
{
    smp_rec_t *r = &g_smp_rec[n - 1];
    const uint64_t t0 = g_t0_seen[n];

    r->e_step = 18; r->e_entry_x0 = 0x1100u + n; r->e_curel = 2u << 2; r->e_midr = 0x410FD083u; r->e_mpidr = 0x80000000u | n;
    r->e_sctlr_el2 = 0x30C50830u; r->e_hcr_el2 = 0x100u * n; r->e_actlr_el2 = 0x200u + n; r->e_cpuactlr = 0x300u + n;
    r->e_cpuectlr0 = 0x1040u + n; r->e_cpuectlr1 = 0x2040u + n; r->e_cntfrq = 54000000u + n; r->e_daif = 0x3C0u;
    r->e_cptr_el2 = 0x000033FFu | ((uint64_t)n << 16); r->e_cptr_after = 0x000033FFu & ~0x400u; r->e_cptr_after |= (uint64_t)n << 16;
    r->e_cpacr_el1 = (uint64_t)n << 8; r->e_cpacr_after = 0x00300000u | ((uint64_t)n << 8);
    r->e_cnthctl_el2 = 0x500u + n; r->e_mdcr_el2 = 0x600u + n; r->e_cntkctl_el1 = 0x700u + n;
    r->l_state = SMP_ST_JOINED; r->l_arrival = t0 + 5400u * n; r->l_fpcr = 0x800u + n; r->l_fp_ok = 1;
    r->l_sctlr_el1 = F_SCTLR_ON; r->l_ttbr0 = F_TTBR0; r->l_step = 21; r->l_stk_ok = 1; r->l_wakes = 10u * n;
    r->l_sp = (uint64_t)(uintptr_t)g_smp_stack[n - 1] + SMP_STACK_SIZE;
    if (g_tweak) g_tweak(n, r);
}

/* ---- the seams (SMP_HOST_SEAM: smp_rpi4.c calls these) -------------------------------------------------------------- */
static uint64_t smp_rd_counter(void) { uint64_t v = g_cnt; g_cnt += g_cnt_step; ev("CNT"); return v; }
static uint64_t smp_rd_freq(void) { ev("FREQ"); return g_freq_val; }
static uint64_t smp_rd_sysreg(unsigned id)
{
    static const char *const nm[] = { "SCTLR_EL1", "TTBR0_EL1", "MAIR_EL1", "TCR_EL1" };
    static const uint64_t v[] = { 0, F_TTBR0, F_MAIR, F_TCR };
    ev("SYS %s", id < 4u ? nm[id] : "?");
    return id == SMP_SR_SCTLR_EL1 ? g_sctlr_val : (id < 4u ? v[id] : 0u);
}
static void smp_dc_civac(uintptr_t a) { ev("CIVAC %s", lab(a)); }
static void smp_dsb_sy(void) { ev("DSB"); }
static uint64_t smp_rd64(uintptr_t a) { ev("RD %s", lab(a)); return *mem(a); }
static void smp_wr64(uintptr_t a, uint64_t v)
{
    ev("WR %s 0x%016llX", lab(a), (unsigned long long)v);
    *mem(a) = v;
    if (a >= SMP_SPIN_BASE + 8u && a <= SMP_SPIN_BASE + 24u) {
        g_released_core = (unsigned)((a - SMP_SPIN_BASE) / 8u);
        g_t0_seen[g_released_core] = g_cnt - g_cnt_step;     /* the counter read just before the store is t0 */
    }
}
static void smp_dc_cvac(uintptr_t a) { ev("CVAC %s", lab(a)); }
static void smp_sev(void)
{
    ev("SEV");
    if (g_released_core >= 1u && g_released_core <= 3u && g_mode[g_released_core] == M_ARRIVE) fill_record(g_released_core);
    if (g_released_core >= 1u && g_released_core <= 3u && g_mode[g_released_core] == M_NEVER) {
        smp_rec_t *r = &g_smp_rec[g_released_core - 1];     /* a core that stopped at step 7, early area only */
        r->e_step = 7; r->e_curel = 2u << 2; r->e_midr = 0x410FD083u;
        if (g_tweak) g_tweak(g_released_core, r);
    }
}
static void smp_wr_vbar_el1(uint64_t v) { ev("VBAR 0x%016llX", (unsigned long long)v); }
static uint64_t smp_rd_fpcr(void) { ev("FPCR"); return 0; }   /* R0539 (ADR-0078 D3, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the seam of core 0's fpcr proof */
static uintptr_t smp_entry_addr(void) { ev("ENTRY"); return (uintptr_t)F_ENTRY; }
static __attribute__((noreturn)) void smp_halt_forever(void) { ev("HALT"); g_halts++; longjmp(g_jmp, 1); }

void uart0_puts(const char *s)
{
    while (*s && g_outn + 1 < (int)sizeof g_out) g_out[g_outn++] = *s++;
    g_out[g_outn] = 0;
}
void uart0_tx_flush(void) { ev("FLUSH"); g_out_at_flush = g_outn; }

#include "smp_rpi4.c"

/* ---- helpers ----------------------------------------------------------------------------------------------------------- */
static void reset(void)
{
    clear_log();
    memset(&g_smp, 0, sizeof g_smp);
    memset(g_smp_rec, 0, sizeof g_smp_rec);
    memset(&g_smp_param, 0, sizeof g_smp_param);
    memset(g_smp_stack, 0, sizeof g_smp_stack);
    memset(g_low, 0, sizeof g_low);
    memset(g_mode, 0, sizeof g_mode);
    memset(g_t0_seen, 0, sizeof g_t0_seen);
    g_cnt = 1000u; g_cnt_step = 1u; g_freq_val = 54000000u; g_sctlr_val = F_SCTLR_ON;
    g_released_core = 0; g_tweak = NULL; g_halts = 0; g_out_at_flush = -1;
}

static int find_ev(const char *e, int from)
{
    int i;
    for (i = from; i < g_nev; i++) if (strcmp(g_ev[i], e) == 0) return i;
    return -1;
}

static int count_prefix(const char *p)
{
    int i, c = 0;
    for (i = 0; i < g_nev; i++) if (strncmp(g_ev[i], p, strlen(p)) == 0) c++;
    return c;
}

/* the [SMP] line of core n in the output (copied), or "" */
static const char *core_line(unsigned n)
{
    static char b[2048];
    char key[32];
    const char *p, *e;
    snprintf(key, sizeof key, "[SMP] core %u: ", n);
    p = strstr(g_out, key);
    if (!p) return "";
    e = strchr(p, '\n');
    snprintf(b, sizeof b, "%.*s", (int)(e ? e - p : (long)strlen(p)), p);
    return b;
}

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc((size_t)n + 1);
    if (fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(b); return NULL; }
    b[n] = 0; fclose(f);
    return b;
}

static const char *g_capdir;
/* a mini capture for check_log_grammar.sh (T17): banner, marker 4, the release's lines, marker 5, then status lines */
static FILE *cap_open(const char *name, const char *boot_out)
{
    char p[512];
    FILE *f;
    snprintf(p, sizeof p, "%s/%s", g_capdir, name);
    f = fopen(p, "w");
    fprintf(f, "=== Aminds IMAGE: r0535-unit [layout=default kickstart=yes music=on stages=off smp=on disk=r0535-none.adf] ===\n");
    fprintf(f, "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping\n%s", boot_out);
    fprintf(f, "[BOOT] 5 C environment live, machine model linked\n");
    return f;
}
static void cap_status(FILE *f, int t)
{
    g_outn = 0; g_out[0] = 0;
    smp_rpi4_status_field();
    fprintf(f, "[R0449 KS] t=%d ratio=100 pmu: inst=1 cyc=2%s fifo_empty_drains=0\n", t, g_out);
}

static char g_line_expect[2048];
static const char *expect_g1(unsigned n, uint64_t arr_us, uint64_t seen_us)
{
    const smp_rec_t *r = &g_smp_rec[n - 1];
    snprintf(g_line_expect, sizeof g_line_expect,
             "[SMP] core %u: arrived arr_us=%llu seen_us=%llu el=2 midr=0x%016llX mpidr=0x%016llX x0=0x%016llX daif=0x%08llX "
             "sctlr_el2=0x%016llX hcr_el2=0x%016llX actlr_el2=0x%016llX cpuactlr=0x%016llX cpuectlr=0x%016llX/0x%016llX smpen=found "
             "cptr_el2=0x%08llX/0x%08llX cpacr_el1=0x%08llX/0x%08llX cnthctl=0x%08llX mdcr_el2=0x%08llX cntfrq=%llu fpcr=0x%08llX "
             "fp=ok join=ok sctlr_el1=0x%016llX ttbr0=0x%016llX stk=ok sp=0x%016llX hyp=ABC fault=none",
             n, (unsigned long long)arr_us, (unsigned long long)seen_us, (unsigned long long)r->e_midr, (unsigned long long)r->e_mpidr,
             (unsigned long long)r->e_entry_x0, (unsigned long long)r->e_daif, (unsigned long long)r->e_sctlr_el2,
             (unsigned long long)r->e_hcr_el2, (unsigned long long)r->e_actlr_el2, (unsigned long long)r->e_cpuactlr,
             (unsigned long long)r->e_cpuectlr0, (unsigned long long)r->e_cpuectlr1, (unsigned long long)r->e_cptr_el2,
             (unsigned long long)r->e_cptr_after, (unsigned long long)r->e_cpacr_el1, (unsigned long long)r->e_cpacr_after,
             (unsigned long long)r->e_cnthctl_el2, (unsigned long long)r->e_mdcr_el2, (unsigned long long)r->e_cntfrq,
             (unsigned long long)r->l_fpcr, (unsigned long long)r->l_sctlr_el1, (unsigned long long)r->l_ttbr0,
             (unsigned long long)r->l_sp);
    return g_line_expect;
}

/* ---- T1, T7, T8, T9 (stores), T17 (capture), T18 ------------------------------------------------------------------------ */
static void t1(const char *gdir)
{
    char p[512], *gold, *line;
    int i, ok = 1, k = 0;
    FILE *f;

    reset();
    smp_rpi4_release_all();
    /* T1: the whole event sequence equals the golden */
    snprintf(p, sizeof p, "%s/golden_event_order.txt", gdir);
    gold = read_file(p);
    CHECK(gold != NULL, "T1: %s missing", p);
    if (gold) {
        line = strtok(gold, "\n");
        for (i = 0; i < g_nev && line; i++, line = strtok(NULL, "\n")) {
            if (strcmp(line, g_ev[i]) != 0) { ok = 0; printf("    event %d: got '%s', golden '%s'\n", i, g_ev[i], line); break; }
            k++;
        }
        if (ok && (i != g_nev || line != NULL)) { ok = 0; printf("    %d events, golden has %s\n", g_nev, line ? "more" : "fewer"); }
        CHECK(ok, "T1: the event sequence of a three-core all-arrive release differs from golden_event_order.txt (%d matched)", k);
        free(gold);
    }
    /* T1: the three lines, field for field (arr_us = 5400 n ticks at 54 MHz = 100 n us; seen = t0 + 1 tick = 0 us) */
    for (i = 1; i <= 3; i++) {
        const char *want = expect_g1((unsigned)i, 100u * (unsigned)i, 0u);
        CHECK(strcmp(core_line((unsigned)i), want) == 0, "T1: core %d's line\n    got  %s\n    want %s", i, core_line((unsigned)i), want);
    }
    /* T7: no seam call of core n+1's release before core n's last poll fetch (and its snapshot and read-back) */
    for (i = 1; i <= 2; i++) {
        char a[32], b[32];
        int first_next, j, last_n = -1;
        snprintf(a, sizeof a, "CIVAC spin%d", i + 1);
        first_next = find_ev(a, 0);
        snprintf(b, sizeof b, "RD rec%d.l_state", i);
        for (j = 0; j < g_nev; j++) if (strcmp(g_ev[j], b) == 0) last_n = j;
        CHECK(first_next > 0 && last_n > 0 && last_n < first_next, "T7: core %d's release starts before core %d's last poll", i + 1, i);
    }
    /* T8: TTBR0, MAIR, TCR stored once each, then dc cvac of the line, then dsb, all before the first spin store */
    {
        int w1 = find_ev("WR param.ttbr0 0x0000000000123000", 0), w2 = find_ev("WR param.mair 0x00000000000004FF", 0);
        int w3 = find_ev("WR param.tcr 0x0000000200803519", 0), c = find_ev("CVAC param.ttbr0", 0), d = c >= 0 ? find_ev("DSB", c) : -1;
        int s = find_ev("WR spin1 0x0000000000111490", 0);
        CHECK(w1 >= 0 && w1 < w2 && w2 < w3 && w3 < c && d == c + 1 && d < s, "T8: parameter publication order");
        CHECK(count_prefix("WR param.") == 3 && count_prefix("CVAC param.") == 1, "T8: the parameters are stored and cleaned once");
        CHECK(g_smp_param.ttbr0 == F_TTBR0 && g_smp_param.mair == F_MAIR && g_smp_param.tcr == F_TCR, "T8: g_smp_param holds core 0's values");
    }
    /* T9 (stores): the three canaries, SMP_CANARY, before the first release */
    for (i = 1; i <= 3; i++) {
        char a[64];
        snprintf(a, sizeof a, "WR stack%d.canary 0x53544B43414E4152", i);
        CHECK(find_ev(a, 0) >= 0 && find_ev(a, 0) < find_ev("WR spin1 0x0000000000111490", 0), "T9: canary %d stored before the release", i);
    }
    /* T18: the read-set is exactly the spin words, the named fields of the three records and the canaries */
    {
        int bad = 0, nread = 0, j;
        char want[200][40];
        int nw = 0;
        for (i = 1; i <= 3; i++) {
            snprintf(want[nw++], 40, "spin%d", i);
            snprintf(want[nw++], 40, "stack%d.canary", i);
            for (j = 0; j < NFIELDS; j++) snprintf(want[nw++], 40, "rec%d.%s", i, k_fields[j].name);
        }
        for (i = 0; i < g_nev; i++) {
            if (strncmp(g_ev[i], "RD ", 3) != 0) continue;
            nread++;
            for (j = 0; j < nw; j++) if (strcmp(g_ev[i] + 3, want[j]) == 0) break;
            if (j == nw) { bad++; printf("    T18: read outside the set: %s\n", g_ev[i] + 3); }
        }
        for (j = 0; j < nw; j++) {
            char e[64];
            snprintf(e, sizeof e, "RD %.40s", want[j]);
            if (find_ev(e, 0) < 0) { bad++; printf("    T18: never read: %s\n", want[j]); }
        }
        CHECK(bad == 0 && nw == 3 * (2 + 44), "T18: the read-set (%d reads) is exactly {3 spin words} + {3 x 44 named fields} + {3 canaries}", nread);
    }
    /* T17: a capture of this run */
    f = cap_open("t1.log", g_out);
    cap_status(f, 5); cap_status(f, 10);
    fclose(f);
}

/* ---- T2 ---------------------------------------------------------------------------------------------------------------- */
static void t2(void)
{
    int a, b;
    reset();
    g_low[(SMP_SPIN_BASE + 16u) / 8u] = 0xDEADu;   /* core 2's word is non-zero */
    smp_rpi4_release_all();
    a = find_ev("RD spin2", 0);
    b = find_ev("CIVAC spin3", a);
    CHECK(a > 0 && b > a, "T2: core 3 is still released");
    {
        int i, wr = 0, sev = 0;
        for (i = a; i < b; i++) { if (strncmp(g_ev[i], "WR ", 3) == 0) wr++; if (strcmp(g_ev[i], "SEV") == 0) sev++; }
        CHECK(wr == 0 && sev == 0, "T2: a non-zero pre-check stores nothing and sends no sev for that core (%d stores, %d sev)", wr, sev);
    }
    CHECK(count_prefix("SEV") == 2, "T2: two sev in all");
    CHECK(strcmp(core_line(2), "[SMP] core 2: not released spin=0x000000000000DEAD") == 0, "T2: line G3: '%s'", core_line(2));
    CHECK(g_smp.result[2] == SMP_R_SPIN_NONZERO, "T2: result SPIN_NONZERO");
    CHECK(strstr(core_line(1), ": arrived ") && strstr(core_line(3), ": arrived "), "T2: cores 1 and 3 arrive");
}

/* ---- T3 ---------------------------------------------------------------------------------------------------------------- */
static void t3_tweak(unsigned n, smp_rec_t *r) { if (n == 2) { r->e_f_valid = 0; } }
static void t3(void)
{
    static const uint64_t steps[2] = { 1000u, 999u };
    static const int want_polls[2] = { 540, 541 };
    int s;
    for (s = 0; s < 2; s++) {
        int i, polls = 0, a, b;
        char want[512];
        reset();
        g_mode[2] = M_NEVER;
        g_cnt_step = steps[s];
        g_tweak = t3_tweak;
        smp_rpi4_release_all();
        a = find_ev("SEV", find_ev("WR spin2 0x0000000000111490", 0));
        b = find_ev("CIVAC rec2.e_step", a);
        for (i = a; i < b; i++) if (strcmp(g_ev[i], "RD rec2.l_state") == 0) polls++;
        CHECK(g_smp.result[2] == SMP_R_TIMEOUT, "T3: step %llu: result TIMEOUT", (unsigned long long)steps[s]);
        CHECK(polls == want_polls[s], "T3: step %llu: %d polls, want %d (the loop ends when now - t0 >= 540000, not before, not after)",
              (unsigned long long)steps[s], polls, want_polls[s]);
        snprintf(want, sizeof want, "[SMP] core 2: no arrival timeout_ms=10 waited_us=%llu spin=0x0000000000111490 estep=7 lstep=0 el=2 "
                 "midr=0x00000000410FD083 fault=none", (unsigned long long)((steps[s] * (uint64_t)want_polls[s]) / 54u));
        CHECK(strcmp(core_line(2), want) == 0, "T3: G2 line\n    got  %s\n    want %s", core_line(2), want);
        CHECK(find_ev("CIVAC rec2.e_f_curel", 0) > 0 && find_ev("RD spin2", b) > 0, "T3: the snapshot and the spin read-back are read");
        CHECK(strstr(core_line(3), ": arrived ") != NULL, "T3: the next core is still released");
        if (s == 0) {
            FILE *f = cap_open("t3.log", g_out);
            cap_status(f, 5); cap_status(f, 10);
            fclose(f);
        }
    }
}

/* ---- T4 ---------------------------------------------------------------------------------------------------------------- */
static int g_t4;
static void t4_tweak(unsigned n, smp_rec_t *r)
{
    if (n != 1) return;
    switch (g_t4) {
    case 1: r->l_fp_ok = 0; break;
    case 2: r->e_cpacr_after = 0x00100000u; break;
    case 3: r->e_cptr_after |= 0x400u; break;
    case 4: r->l_sctlr_el1 &= ~1ull; break;
    case 5: r->l_sctlr_el1 &= ~4ull; break;
    case 6: r->l_sctlr_el1 &= ~0x1000ull; break;
    case 7: r->l_ttbr0 = F_TTBR0 + 0x1000u; break;
    case 8: r->l_stk_ok = 0; break;
    case 9: r->l_sp += 16u; break;
    case 10: memset(g_smp_stack[0], 0xEE, 8); break;              /* the canary overwritten */
    case 11: r->e_cpuectlr0 = 0x1000u; r->e_cpuectlr1 = 0x1040u; break;    /* SMPEN set by the core */
    case 12: r->e_cpuectlr0 = 0x1000u; r->e_cpuectlr1 = 0x1000u; break;    /* SMPEN still clear */
    case 13: r->e_curel = 1u << 2; break;                           /* EL1: no B, el=1 */
    case 14: r->e_sctlr_el2 |= 1u; break;                           /* MMU on at EL2: no C */
    case 15: r->e_daif = 0; break;                                  /* DAIF unmasked: no C */
    case 16: r->e_curel = 1u << 2; r->e_daif = 0; break;            /* neither */
    default: break;
    }
}
static void t4(void)
{
    static const struct { int c; const char *tok; } k[] = {
        { 0, " fp=ok join=ok " }, { 1, " fp=BAD " }, { 2, " fp=BAD " }, { 3, " fp=BAD " },
        { 4, " join=BAD " }, { 5, " join=BAD " }, { 6, " join=BAD " }, { 7, " join=BAD " },
        { 8, " stk=BAD " }, { 9, " stk=BAD " }, { 10, " stk=BAD " }, { 0, " stk=ok " },
        { 0, " smpen=found " }, { 11, " smpen=set " }, { 12, " smpen=CLEAR " },
        { 0, " hyp=ABC " }, { 13, " hyp=A-C " }, { 14, " hyp=AB- " }, { 15, " hyp=AB- " }, { 16, " hyp=A-- " },
        { 0, " el=2 " }, { 13, " el=1 " },
    };
    size_t i;
    for (i = 0; i < sizeof k / sizeof k[0]; i++) {
        reset();
        g_t4 = k[i].c;
        g_tweak = t4_tweak;
        smp_rpi4_release_all();
        CHECK(strstr(core_line(1), k[i].tok) != NULL, "T4: case %d: '%s' not in core 1's line: %s", k[i].c, k[i].tok, core_line(1));
        CHECK(strstr(core_line(2), " fp=ok join=ok ") && strstr(core_line(2), " stk=ok ") && strstr(core_line(2), " hyp=ABC "),
              "T4: case %d: core 2 is unaffected", k[i].c);
    }
    g_t4 = 0;
}

/* ---- T5, T6 ------------------------------------------------------------------------------------------------------------ */
static void t5_t6(void)
{
    static const uint64_t v[3] = { 0u, 1u, 4u };
    int i;
    reset();
    for (i = 0; i < 3; i++) {
        char want[96];
        clear_log();
        g_sctlr_val = v[i];
        smp_rpi4_release_all();
        snprintf(want, sizeof want, "[SMP] refused: mmu-off sctlr_el1=0x%016llX\n", (unsigned long long)v[i]);
        CHECK(strcmp(g_out, want) == 0, "T5: SCTLR_EL1=%llu prints '%s'", (unsigned long long)v[i], g_out);
        CHECK(g_nev == 1 && strcmp(g_ev[0], "SYS SCTLR_EL1") == 0, "T5: SCTLR_EL1=%llu: no seam call beyond the sysreg read (%d events)",
              (unsigned long long)v[i], g_nev);
    }
    clear_log();
    g_sctlr_val = 5u;
    smp_rpi4_release_all();
    CHECK(count_prefix("SEV") == 3 && strstr(g_out, "[SMP] refused") == NULL, "T5: SCTLR_EL1=5 (M and C) proceeds");
    clear_log();
    smp_rpi4_release_all();
    CHECK(strcmp(g_out, "[SMP] refused: already-released\n") == 0, "T6: a second call prints '%s'", g_out);
    CHECK(g_nev == 0, "T6: a second call calls no seam (%d events)", g_nev);
}

/* ---- T9 (status), T10 -------------------------------------------------------------------------------------------------- */
static void status_into(char *b, size_t n)
{
    g_outn = 0; g_out[0] = 0;
    smp_rpi4_status_field();
    snprintf(b, n, "%s", g_out);
}
static void t9_t10(void)
{
    char s[1024];
    reset();
    g_mode[2] = M_NEVER;
    g_cnt_step = 1000u;                             /* the timeout in 540 polls, not 540,000 */
    smp_rpi4_release_all();
    status_into(s, sizeof s);
    CHECK(strcmp(s, " smp=2/3 wk=10/-/30") == 0, "T10: '%s', want ' smp=2/3 wk=10/-/30'", s);
    g_smp_rec[1].l_state = SMP_ST_JOINED;           /* core 2 arrives late */
    g_smp_rec[1].l_wakes = 20u;
    g_smp_rec[2].l_wakes = 31u;
    status_into(s, sizeof s);
    CHECK(strcmp(s, " smp=3/3 wk=10/20/31") == 0, "T10: a late arrival counts from this call: '%s'", s);
    memset(&g_smp_rec[1], 0, sizeof g_smp_rec[1]);  /* monotone: forgetting the record does not un-arrive it */
    status_into(s, sizeof s);
    CHECK(strcmp(s, " smp=3/3 wk=10/0/31") == 0, "T10: arrival is monotone: '%s'", s);
    /* T9: an overwritten canary prints W2 on this and every later call */
    memset(g_smp_stack[1], 0xEE, 8);
    status_into(s, sizeof s);
    CHECK(strcmp(s, " smp=3/3 wk=10/0/31 WARNING smp: core 2 stack canary overwritten benchmark=void") == 0, "T9: '%s'", s);
    *(uint64_t *)(void *)g_smp_stack[1] = SMP_CANARY;
    status_into(s, sizeof s);
    CHECK(strstr(s, " WARNING smp: core 2 stack canary overwritten benchmark=void") != NULL, "T9: the W2 is latched: '%s'", s);
    CHECK(strstr(s, "core 1 stack") == NULL && strstr(s, "core 3 stack") == NULL, "T9: only core 2");
}

/* ---- T11 --------------------------------------------------------------------------------------------------------------- */
static void t11_tweak(unsigned n, smp_rec_t *r)
{
    if (n != 3) return;
    r->e_step = 15; r->e_curel = 1u << 2;
    r->e_f_vec = 4; r->e_f_esr = 0x1E000000u; r->e_f_elr = 0x333333u; r->e_f_far = 0x333u; r->e_f_spsr = 0x3C5u; r->e_f_curel = 1;
    r->e_f_valid = 1;
}
static void t11(void)
{
    char s[2048];
    const char *w1 = " WARNING smp: core 1 fault esr=0x5A000000 elr=0x0000000000111111 far=0x0000000000000111 el=2 vec=8 benchmark=void";
    const char *w2 = " WARNING smp: core 2 fault esr=0x96000005 elr=0x0000000000222222 far=0x0000001000000000 el=1 vec=4 benchmark=void";
    const char *w3 = " WARNING smp: core 3 fault esr=0x1E000000 elr=0x0000000000333333 far=0x0000000000000333 el=1 vec=4 benchmark=void";
    char want[1024];
    FILE *f;
    smp_rec_t *r;

    reset();
    g_mode[1] = M_NEVER;                            /* core 1 never arrives */
    g_cnt_step = 1000u;
    smp_rpi4_release_all();
    f = cap_open("t11.log", g_out);
    cap_status(f, 5);
    /* faults appear between calls */
    r = &g_smp_rec[0];  r->e_f_vec = 8; r->e_f_esr = 0x5A000000u; r->e_f_elr = 0x111111u; r->e_f_far = 0x111u; r->e_f_spsr = 0x3C9u;
    r->e_f_curel = 2; r->e_f_valid = 1;
    r = &g_smp_rec[1];  r->l_f_vec = 4; r->l_f_esr = 0x96000005u; r->l_f_elr = 0x222222u; r->l_f_far = 0x1000000000ull; r->l_f_spsr = 0x3C5u;
    r->l_f_curel = 1; r->l_f_valid = 1; r->l_state = SMP_ST_FAULT;
    r = &g_smp_rec[2];  r->e_f_vec = 4; r->e_f_esr = 0x1E000000u; r->e_f_elr = 0x333333u; r->e_f_far = 0x333u; r->e_f_spsr = 0x3C5u;
    r->e_f_curel = 1; r->e_f_valid = 1;
    snprintf(want, sizeof want, " smp=2/3 wk=-/20/30%s%s%s", w1, w2, w3);
    status_into(s, sizeof s);
    fprintf(f, "[R0449 KS] t=10 ratio=100 pmu: inst=1 cyc=2%s fifo_empty_drains=0\n", s);
    CHECK(strcmp(s, want) == 0, "T11: the W1s in core order\n    got  %s\n    want %s", s, want);
    memset(g_smp_rec, 0, sizeof g_smp_rec);          /* the records forget; the warnings do not */
    status_into(s, sizeof s);
    fprintf(f, "[R0449 KS] t=15 ratio=100 pmu: inst=1 cyc=2%s fifo_empty_drains=0\n", s);
    CHECK(strstr(s, w1) && strstr(s, w2) && strstr(s, w3) && strstr(s, w1) < strstr(s, w2) && strstr(s, w2) < strstr(s, w3),
          "T11: latched after the records are zeroed: '%s'", s);
    fclose(f);
    /* early wins when both slots are valid */
    reset();
    smp_rpi4_release_all();
    r = &g_smp_rec[1];
    r->l_f_vec = 4; r->l_f_esr = 0x96000005u; r->l_f_elr = 0x222222u; r->l_f_far = 0x1000000000ull; r->l_f_curel = 1; r->l_f_valid = 1;
    r->l_state = SMP_ST_FAULT;
    r->e_f_vec = 8; r->e_f_esr = 0x5A000000u; r->e_f_elr = 0x444444u; r->e_f_far = 0x444u; r->e_f_curel = 2; r->e_f_valid = 1;
    status_into(s, sizeof s);
    CHECK(strstr(s, " WARNING smp: core 2 fault esr=0x5A000000 elr=0x0000000000444444 far=0x0000000000000444 el=2 vec=8 benchmark=void") != NULL
          && strstr(s, "0x96000005") == NULL, "T11: early wins when both slots are valid: '%s'", s);
    /* a fault already in the release's snapshot (a core that faulted before arriving) is printed in its line and latched */
    reset();
    g_mode[3] = M_NEVER;
    g_cnt_step = 1000u;
    g_tweak = t11_tweak;
    smp_rpi4_release_all();
    CHECK(strstr(core_line(3), " fault=early:esr=0x1E000000,elr=0x0000000000333333,far=0x0000000000000333,el=1,vec=4") != NULL,
          "T11: the early fault in core 3's snapshot: '%s'", core_line(3));
    status_into(s, sizeof s);
    CHECK(strstr(s, w3) != NULL, "T11: and latched at the release: '%s'", s);
}

/* ---- T12, T13 ---------------------------------------------------------------------------------------------------------- */
static void t12_t13(void)
{
    static const struct { uint64_t ec; const char *nm; } k[] = {
        { 0x00, "unknown" }, { 0x07, "fp-simd-trap" }, { 0x15, "svc64" }, { 0x16, "hvc64" }, { 0x18, "sysreg-trap" },
        { 0x20, "iabt-lower" }, { 0x21, "iabt-same" }, { 0x22, "pc-align" }, { 0x24, "dabt-lower" }, { 0x25, "dabt-same" },
        { 0x26, "sp-align" },
    };
    size_t i;
    for (i = 0; i < sizeof k / sizeof k[0]; i++)
        CHECK(smp_ec_name(k[i].ec) && strcmp(smp_ec_name(k[i].ec), k[i].nm) == 0, "T12: EC 0x%02llX -> %s", (unsigned long long)k[i].ec, k[i].nm);
    CHECK(smp_ec_name(0x01) == NULL && smp_ec_name(0x3F) == NULL, "T12: unlisted ECs are unnamed");
    reset();
    if (setjmp(g_jmp) == 0) smp_core0_fatal(0xFC000000u, 0, 0, 0, 0);
    CHECK(strstr(g_out, " ec=0x3F halted\n") != NULL, "T12: an unlisted EC prints 0x + two hex digits: '%s'", g_out);
    reset();
    if (setjmp(g_jmp) == 0) smp_core0_fatal(0x04000000u, 0, 0, 0, 0);
    CHECK(strstr(g_out, " ec=0x01 halted\n") != NULL, "T12: EC 0x01 unnamed: '%s'", g_out);
    /* T13 */
    reset(); smp_put_hex(1u, 16);                              CHECK(strcmp(g_out, "0x0000000000000001") == 0, "T13: H16 '%s'", g_out);
    reset(); smp_put_hex(0xabcdef12u, 8);                      CHECK(strcmp(g_out, "0xABCDEF12") == 0, "T13: H8 uppercase '%s'", g_out);
    reset(); smp_put_hex(0x123456789ABCDEF0ull, 8);            CHECK(strcmp(g_out, "0x9ABCDEF0") == 0, "T13: H8 of a 64-bit value '%s'", g_out);
    reset(); smp_put_hex(0xFEDCBA9876543210ull, 16);           CHECK(strcmp(g_out, "0xFEDCBA9876543210") == 0, "T13: H16 '%s'", g_out);
    reset(); smp_put_dec(0u);                                  CHECK(strcmp(g_out, "0") == 0, "T13: D 0 '%s'", g_out);
    reset(); smp_put_dec(54000000u);                           CHECK(strcmp(g_out, "54000000") == 0, "T13: D '%s'", g_out);
    reset(); smp_put_dec(18446744073709551615ull);             CHECK(strcmp(g_out, "18446744073709551615") == 0, "T13: D max '%s'", g_out);
}

/* ---- T14, T15, T16 ----------------------------------------------------------------------------------------------------- */
static void t14_t15_t16(const char *gdir)
{
    char p[512], *gold, want[96];
    int i, fl, ha;

    reset();
    if (setjmp(g_jmp) == 0) smp_core0_fatal(0x96000005u, 0x111234u, 0x1000000000ull, 0x3C5u, 4u);
    snprintf(p, sizeof p, "%s/golden_fatal.txt", gdir);
    gold = read_file(p);
    CHECK(gold && strcmp(g_out, gold) == 0, "T14: the FATAL line equals golden_fatal.txt: '%s'", g_out);
    free(gold);
    fl = find_ev("FLUSH", 0); ha = find_ev("HALT", 0);
    CHECK(fl >= 0 && ha == fl + 1 && g_out_at_flush == g_outn && g_halts == 1, "T14: flush after the whole line, then one halt");
    /* T15 */
    reset();
    smp_rpi4_core0_vectors();
    snprintf(want, sizeof want, "VBAR 0x%016llX", (unsigned long long)(uintptr_t)smp_vectors_el1);
    /* R0539 (ADR-0078 D3, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the vectors, then the proof of boot.S's FP/SIMD enable - one fpcr read, nothing else */
    CHECK(g_nev == 2 && strcmp(g_ev[0], want) == 0 && strcmp(g_ev[1], "FPCR") == 0 && ((uintptr_t)smp_vectors_el1 & 0x7FFu) == 0,
          "T15: VBAR_EL1 <- smp_vectors_el1 (2 KiB aligned), then one fpcr read");
    /* T16: freq 0 -> the 54 MHz default (the timeout is 540,000 ticks) */
    reset();
    g_freq_val = 0;
    g_mode[1] = M_NEVER;
    g_cnt_step = 1000u;
    smp_rpi4_release_all();
    CHECK(strstr(core_line(1), " no arrival timeout_ms=10 waited_us=10000 ") != NULL, "T16: CNTFRQ 0 -> 54 MHz: '%s'", core_line(1));
    /* arr_us and seen_us for known tick counts: arrival 5400 n ticks after t0, the poll's counter 2700 ticks later */
    reset();
    g_cnt_step = 2700u;
    smp_rpi4_release_all();
    for (i = 1; i <= 3; i++) {
        char t[64];
        snprintf(t, sizeof t, " arrived arr_us=%d seen_us=50 ", 100 * i);
        CHECK(strstr(core_line((unsigned)i), t) != NULL, "T16: core %d: '%s' in '%s'", i, t, core_line((unsigned)i));
    }
    CHECK(smp_ticks_us(54000000u, 54000000u) == 1000000u && smp_ticks_us(54000000ull * 1000000ull, 54000000u) == 1000000000000ull
          && smp_ticks_us(53u, 54000000u) == 0u && smp_ticks_us(55u, 54000000u) == 1u, "T16: smp_ticks_us arithmetic, no overflow");
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: %s <golden-dir> <capture-dir>\n", argv[0]); return 2; }
    g_capdir = argv[2];
    t1(argv[1]);
    t2();
    t3();
    t4();
    t5_t6();
    t9_t10();
    t11();
    t12_t13();
    t14_t15_t16(argv[1]);
    clear_log();
    printf("  %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
