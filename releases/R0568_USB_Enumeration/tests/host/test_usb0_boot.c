/*
 * test_usb0_boot.c - R0568 Gate 3, T-BOOT (spec revision 5, 6.1, 6.12, 11.1 "CORE 0's DISABLE", 11.2a B5; AT-5). Model in force: Opus 5.5.
 *
 * Core 0's part, usb_boot.c, run against R0567's T-SEQ fake of the PCIe path - releases/R0567_USB_Board_Probe/tests/host/fake_xhc.c BY
 * INCLUSION, as merged, NOT EDITED (B5) - and usb_boot.c itself by inclusion (his G3-F3 "a: i test includono usb_boot.c (Recommended)").
 * usb0_prop is bound to R0568's OWN mailbox fake (below, REV C-6): on a recognised reply it forwards the message to R0567's property model
 * (fake_xhc.c's usbp_prop), so the handler's 0x146 is set as at S1/S1b; its field `unrec` makes it answer form A, form B or both
 * unrecognised WITHOUT forwarding. Each scenario has ONE mechanism (REV2 N-6).
 *
 * The status-line harness (spec 11.1, C-10): a status line is usb0_status_field() (inside the line), the line's newline, then
 * usb0_after_status() (just after it: spec 3.3 (e), his G3-F1 "a: subito dopo la riga di stato (Recommended)"). The fake late area's fault
 * word, the stat cell and the link are the scenario's (the link through the included fake's own g_link_dead).
 *
 * Each scenario: its transcript (the fake's usbp_hw_puts) compared with its pinned golden (golden_boot/<name>.txt, reviewed by hand against
 * spec 6.1, 6.12, 7.1 and pinned in golden_boot/SHA256SUMS), plus the assertions of B5 and C-10: no violation of R0567's fake; no core-0
 * access to XB; start; ctl filled on start = 1; R0567's end rule (fake_end_check) ONLY where a disable is due; the device's Command
 * register at the end (read through the fake's configuration space): 0x0006 on a start = 1 scenario with none due, else 0; the disable's
 * Command write made exactly once, only with the link up, with "> D disable" printed before it; the pending line at most once.
 * Usage: test_usb0_boot <golden dir> [--gen] [scenario]
 */
#include "usb_boot.c"
#include "fake_xhc.c"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

usb_cells_t g_usb_cells;

/* ---- R0568's mailbox fake (B5, REV C-6) ------------------------------------------------------------------------------------ */
static int g_unrec;                    /* 0 none, 'A' or 'B' that form unrecognised, 3 both */
static uint32_t g_mb_calls;
int usb0_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word, uint32_t *value_out)
{
    char form = req_word == 0u ? 'A' : 'B';
    g_mb_calls++;
    if (g_unrec == 3 || g_unrec == form) {   /* answered, the tag not recognised (the response bit clear), not forwarded */
        *code = 0x80000000u;
        *tag_word = req_word;
        *value_out = value_in;
        return 1;
    }
    return usbp_prop(tag, req_word, value_in, code, tag_word, value_out);
}

/* ---- the status-line seams (spec 11.1, C-10) ----------------------------------------------------------------------------- */
static uint32_t g_fault;
uint32_t usb0_hw_tx_room(void) { return 4096u; }
uint32_t usb0_hw_core3_fault(void) { return g_fault; }
uint32_t usb0_hw_stack_hw(void) { return 1024u; }

static int cmd_now(void)
{
    return (int)(g_cfg_cmd & 0xFFFFu);
}

/* one status line: the field inside it, the newline, then the whole lines after it */
static void status_line(void)
{
    usbp_hw_puts("STATUS t=5");
    usb0_status_field();
    usbp_hw_puts(" aw: fields=250\n");
    usb0_after_status();   /* a configuration access with the link down is R0567's fake's own violation ("a bus-1 access without link") */
}

static void stat_set(uint32_t state, uint32_t polls)
{
    g_usb_cells.stat.seq = (g_usb_cells.stat.seq & ~1u) + 2u;   /* even: stable (a torn line sets it odd for that line only) */
    g_usb_cells.stat.state = state;
    g_usb_cells.stat.polls = polls;
}

/* ---- the scenarios ----------------------------------------------------------------------------------------------------- */
typedef struct {
    const char *name;
    void (*script)(fake_script_t *s);
    int unrec;
    int start;                 /* the expected start word */
    int due;                   /* a disable is due at the end (R0567's end rule applies) */
    int lines;                 /* status lines run after usb_boot_run */
    void (*line_hook)(int k);  /* before status line k (0-based) */
    const char *why;           /* the disable's why, or NULL for none */
} scen_t;

static void base(fake_script_t *s)
{
    memset(s, 0, sizeof *s);
    s->fw_form = 'A';
    s->w50_pre = 0x00000000u;
    s->w50_post = 0x000138C3u;
    s->bar_type = 2;
    s->psc_events = 1;
}
static void s_nominal(fake_script_t *s) { base(s); }
static void s_noev(fake_script_t *s) { base(s); s->w50_still = 1; s->w50_pre = 0x00000000u; }
static void s_linkdown(fake_script_t *s) { base(s); s->link_lost_after_notify = 1; }
static void s_barsize(fake_script_t *s) { base(s); s->bar_size = 0x08000000u; }
static void s_bridge(fake_script_t *s) { base(s); s->bridge_stuck = 1; }
static void s_noid(fake_script_t *s) { base(s); s->id_delay_us = -1; }

static void h_run(int k) { stat_set(USB_ST_RUN, 100u + (uint32_t)k); }
static void h_dead(int k) { stat_set(k >= 1 ? USB_ST_DEAD : USB_ST_RUN, 100u + (uint32_t)k); }
static void h_fault(int k) { stat_set(USB_ST_RUN, 100u + (uint32_t)k); g_fault = k >= 1; }
static void h_stall(int k) { stat_set(USB_ST_RUN, 7u); (void)k; }
static void h_torn(int k) { stat_set(USB_ST_RUN, 7u); if (k == 1) g_usb_cells.stat.seq |= 1u; }
static void h_dead_link(int k) { stat_set(USB_ST_DEAD, 9u); g_link_dead = k < 2; }
static void h_relink(int k) { g_link_dead = k < 1; }   /* the link returns before the second status line */
static void h_frozen(int k) { stat_set(USB_ST_START, 0u); (void)k; }
static void h_lost(int k) { stat_set(USB_ST_RUN, 100u + (uint32_t)k); g_usb_cells.stat.lost = k >= 1 ? 3u : 0u; }

static const scen_t SC[] = {
    { "nominal", s_nominal, 0, 1, 0, 4, h_run, NULL },
    { "b6_no_evidence", s_noev, 0, 2, 1, 1, NULL, "start2" },
    { "b6_both_unrecognised", s_nominal, 3, 2, 1, 1, NULL, "start2" },
    { "b6_link_down", s_linkdown, 0, 2, 1, 3, h_relink, "start2" },
    { "b7_bar_size", s_barsize, 0, 2, 1, 1, NULL, "start2" },
    { "b1_bridge_reset", s_bridge, 0, 2, 0, 4, h_frozen, NULL },
    { "b5_no_device", s_noid, 0, 2, 0, 4, h_frozen, NULL },
    { "st_dead", s_nominal, 0, 1, 1, 3, h_dead, "dead" },
    { "st_fault", s_nominal, 0, 1, 1, 3, h_fault, "fault" },
    { "st_stalled", s_nominal, 0, 1, 1, 4, h_stall, "stalled" },
    { "st_stalled_torn", s_nominal, 0, 1, 1, 5, h_torn, "stalled" },
    { "st_dead_link_down", s_nominal, 0, 1, 1, 4, h_dead_link, "dead" },
    { "st_lost", s_nominal, 0, 1, 0, 3, h_lost, NULL },
};
#define NSC ((int)(sizeof SC / sizeof SC[0]))

#define F(...) do { printf("  [FAIL] %s: ", c->name); printf(__VA_ARGS__); printf("\n"); bad = 1; } while (0)

static int count(const char *hay, const char *needle)
{
    int n = 0;
    for (const char *p = hay; (p = strstr(p, needle)) != NULL; p += strlen(needle)) n++;
    return n;
}

static int run_one(const scen_t *c, const char *dir, int gen)
{
    fake_script_t s;
    char path[512], why[128];
    int bad = 0, k;

    c->script(&s);
    fake_reset(&s);
    memset(&g_usb_cells, 0, sizeof g_usb_cells);
    memset(&usb0, 0, sizeof usb0);
    usb0_ln_n = 0u;
    g_unrec = c->unrec; g_mb_calls = 0u; g_fault = 0u;
    usb_boot_run();
    for (k = 0; k < c->lines; k++) {
        if (c->line_hook) c->line_hook(k);
        status_line();
    }
    const char *tx = fake_transcript(), *v = fake_violations();
    snprintf(path, sizeof path, "%s/%s.txt", dir, c->name);
    if (gen) {
        FILE *f = fopen(path, "w");
        if (!f) { printf("  [FAIL] %s: cannot write %s\n", c->name, path); return 0; }
        fputs(tx, f); fclose(f);
        printf("  [GEN ] %s (%zu bytes)\n", c->name, strlen(tx));
    } else {
        FILE *f = fopen(path, "r");
        if (!f) F("no golden %s", path);
        else {
            static char want[1u << 21];
            size_t n = fread(want, 1u, sizeof want - 1u, f);
            fclose(f); want[n] = '\0';
            if (strcmp(want, tx) != 0) {
                const char *a = want, *b = tx;
                while (*a && *a == *b) { a++; b++; }
                while (a > want && a[-1] != '\n') { a--; b--; }
                F("the transcript differs from its golden at:\n    want: %.150s\n    got:  %.150s", a, b);
            }
        }
    }
    if (v[0]) F("R0567's fake recorded violations: %s", v);
    if (fake_xb_accesses() != 0) F("core 0 made %d accesses to XB", fake_xb_accesses());
    if ((int)g_usb_cells.ctl.start != c->start) F("start = %u, want %d", g_usb_cells.ctl.start, c->start);
    if (c->start == 1 && (g_usb_cells.ctl.xhci_cpu_base != PCIE_RPI4_OUT_CPU || g_usb_cells.ctl.bar_size != 0x10000u || g_usb_cells.ctl.form != 1u
                          || g_usb_cells.ctl.w50 != 0x000138C3u))
        F("ctl not filled (xb 0x%llx size 0x%llx form %u w50 0x%x)", (unsigned long long)g_usb_cells.ctl.xhci_cpu_base,
          (unsigned long long)g_usb_cells.ctl.bar_size, g_usb_cells.ctl.form, g_usb_cells.ctl.w50);
    if (c->due) {
        if (!fake_end_check(why, sizeof why)) F("R0567's end rule: %s", why);
        if (cmd_now() != 0) F("the device's Command is 0x%04x at the end, want 0", cmd_now());
    } else if (c->start == 1) {
        if (cmd_now() != 0x0006) F("the device's Command is 0x%04x at the end, want 0x0006 (memory space, bus master)", cmd_now());
    } else if (cmd_now() != 0) F("the device's Command is 0x%04x, want 0 (nothing ever written)", cmd_now());
    /* the disable's lines: once, with "> D disable" immediately before it; the pending line at most once */
    {
        int nd = count(tx, "[USBH] boot disable cmd="), nm = count(tx, "[USBH] > D disable\n"), np = count(tx, "[USBH] boot disable pending");
        if (c->why) {
            char want_line[96];
            snprintf(want_line, sizeof want_line, "[USBH] > D disable\n[USBH] boot disable cmd=0x00000000 why=%s\n", c->why);
            if (nd != 1 || nm != 1 || !strstr(tx, want_line)) F("the disable: %d line(s), %d marker(s); want exactly '%s'", nd, nm, want_line);
        } else if (nd || nm || np) F("a disable or pending line where none is due (%d, %d, %d)", nd, nm, np);
        if (np > 1) F("the pending line printed %d times", np);
    }
    /* no [USBH] line inside a status line: every line holding " usb:" ends the line it opened ("STATUS t=5 ... aw: ...") */
    for (const char *p = tx; (p = strstr(p, "STATUS t=5")) != NULL; p++) {
        const char *e = strchr(p, '\n');
        if (!e || memchr(p, '[', (size_t)(e - p)) != NULL || !strstr(p, " aw: fields=250") || strstr(p, " aw: fields=250") > e) { F("a status line is split"); break; }
    }
    if (c->unrec == 3 && g_mb_calls != 2u) F("the mailbox fake saw %u messages, want the two forms", g_mb_calls);
    if (!bad) printf("  [PASS] %s\n", c->name);
    return !bad;
}

int main(int argc, char **argv)
{
    int gen = 0, i, n = 0, pass = 0;
    const char *only = NULL;

    if (argc < 2) { fprintf(stderr, "usage: %s <golden dir> [--gen] [scenario]\n", argv[0]); return 2; }
    for (i = 2; i < argc; i++) { if (!strcmp(argv[i], "--gen")) gen = 1; else only = argv[i]; }
    printf("=== R0568 T-BOOT: core 0's boot B1-B9 and its status-line disable against R0567's fake (spec 6.1, 6.12, 11.2a B5) ===\n");
    for (i = 0; i < NSC; i++) {
        if (only && strcmp(only, SC[i].name)) continue;
        n++;
        pass += run_one(&SC[i], argv[1], gen);
    }
    printf("T-BOOT: %d of %d scenarios %s\n", pass, n, gen ? "generated (review by hand before pinning)" : "as expected");
    return pass == n ? 0 : 1;
}
