/*
 * test_xd_driver.c - R0571 T-PON, T-SWAP-XD, T-W1 (ADR-0092 D5, D6, D7, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)";
 * W1 "a: tutti entro il campo (Recommended)", C-3 "a: si caricano comunque (Recommended)"; specs/external_drives_board.txt 13.5-13.7):
 * THE BOARD'S OWN DRIVER TEXT, the real machine (aminds_machine_xd) and a fake card. What runs is main.c's text, extracted at build time by
 * extract_xd_driver.sh (ks_storage_load whole, ks_xd_poweron, the XD statics and adapters, ks_disk_swap, the gesture's XD helpers,
 * ks_swap_boundary, ks_xd_field_tail, ks_dm_apply, ks_field's request block and tail), over the REAL am_disk_io.c, am_disk_swap.c,
 * am_disk_select.c, compiled with AM_EXT_DRIVES. The harness supplies what main.c supplies (the recorders for uart0_puts and put_dec,
 * gov_prime, the clock, g_sd, the D8 window, the directory listing) and a fake card per storage record (the real records are T-STOR's):
 * a file is chosen by its name's first letter, case-insensitively as FatFs matches; its identity is (letter + 1) * 1000.
 * DF0's lines are compared with the DEFAULT view of the same extracted ks_storage_load (compiled a second time below without
 * AM_EXT_DRIVES, renamed ks_storage_load_dflt), the first eleven lines of which are the SD part the boot stop now makes.
 *   P  T-PON (13.5)   S  T-SWAP-XD (13.6)   W  T-W1 (13.7)
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include "aminds/am_disk_io.h"
#include "aminds/am_disk_swap.h"
#include "am_storage_rpi4.h"
#include "am_disk_select.h"
#include "am_disk_outcome.h"
#include <ctype.h>

#define AM_KS_FIELD_US   19967u
#define AM_SD_OK         0
#define SECT             512u
#define NFILES           6
#define AM_KS_DISK_IMAGE g_poweron

static int g_fail;
#define TCK(c, ...) do { g_checks++; if (!(c)) { g_failures++; g_fail++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); } } while (0)
#define SECTION(s) printf("--- %s\n", s)

/* ================================================================== what main.c supplies */
static const char *g_poweron = "A.ADF";
static struct {
    uint32_t mbox_base_clock_hz, base_clock_hz, id_clock_hz, data_clock_hz, host_version, ocr, rca;
    int base_clock_from_mailbox;
    uint64_t init_us;
    struct { int code; } last_error;
} g_sd;
static int      g_d8_window_open;
static uint32_t g_d8_window_swaps;
static uint64_t g_now;
static uint32_t g_gov;
static uint32_t g_n_eject[4], g_n_insert[4];
static int      g_inj_ins_refuse_u = -1;
static char     g_out[1u << 17];
static size_t   g_outn;
static void out_clear(void) { g_out[0] = '\0'; g_outn = 0u; }
static void uart0_puts(const char *s)
{
    size_t n = strlen(s);
    if (g_outn + n >= sizeof g_out) { n = sizeof g_out - 1u - g_outn; }
    memcpy(g_out + g_outn, s, n); g_outn += n; g_out[g_outn] = '\0';
}
static void uart0_putc(char c) { char b[2] = { c, 0 }; uart0_puts(b); }
static void put_dec(uint64_t v) { char b[24]; (void)snprintf(b, sizeof b, "%llu", (unsigned long long)v); uart0_puts(b); }
static void put_hex32(uint32_t v) { char b[16]; (void)snprintf(b, sizeof b, "%08x", (unsigned)v); uart0_puts(b); }
static void gov_prime(void) { g_gov++; }
static void ks_line(const char *text) { uart0_puts(AM_STORAGE_LINE_PREFIX); uart0_puts(text); }
static void ks_sd_error(const char *w) { (void)w; uart0_puts("[sd-error]\n"); }
static void ks_put_query(int ok, uint32_t v) { if (ok) put_dec(v); else uart0_puts("failed"); }
static uint64_t ks_now_us(void *ctx) { (void)ctx; return g_now; }
static am_disk_select_t g_sel;
static am_disk_select_t *kbd_input_disk_select(void) { return &g_sel; }
/* the default view's SD part (the boot stop's in an XD image): stubs with fixed answers */
#define AM_SD_RPI4_AS_FOUND_WORDS 64u
#define AM_SD_AS_FOUND_1V8(a) ((a)[0] & 1u)
static int am_fb_rpi4_query_firmware_revision(uint32_t *v) { *v = 7u; return 1; }
static int am_fb_rpi4_query_clock_rate(uint32_t id, uint32_t *v) { (void)id; *v = 100000000u; return 1; }
static int am_fb_rpi4_query_clock_rate_measured(uint32_t id, uint32_t *v) { (void)id; *v = 99999999u; return 1; }
static int am_fb_rpi4_query_power_state(uint32_t id, uint32_t *v) { (void)id; *v = 3u; return 1; }
static void am_sd_rpi4_read_as_found(uint32_t *w) { unsigned i; for (i = 0; i < AM_SD_RPI4_AS_FOUND_WORDS; i++) w[i] = i; }
static int am_sd_rpi4_init(void *sd) { (void)sd; return AM_SD_OK; }
#define AM_KS_MBOX_CLOCK_EMMC2 0x0000000Cu
#define AM_KS_MBOX_POWER_SD    0x00000000u

static am_status_t t_ins(am_machine_t *m, am_disk_medium_t *md)
{
    g_n_insert[0]++;
    if (g_inj_ins_refuse_u == 0) { g_inj_ins_refuse_u = -1; return AM_ERROR_INVALID_ARGUMENT; }
    g_now += 4809u;
    return am_machine_disk_insert(m, md);
}
static am_status_t t_ins_u(am_machine_t *m, unsigned u, am_disk_medium_t *md)
{
    g_n_insert[u & 3u]++;
    if (g_inj_ins_refuse_u == (int)u) { g_inj_ins_refuse_u = -1; return AM_ERROR_INVALID_ARGUMENT; }
    g_now += 4809u;
    return am_machine_disk_insert_unit(m, u, md);
}
static am_status_t t_ej(am_machine_t *m) { g_n_eject[0]++; return am_machine_disk_eject(m); }
static am_status_t t_ej_u(am_machine_t *m, unsigned u) { g_n_eject[u & 3u]++; return am_machine_disk_eject_unit(m, u); }
#define am_machine_disk_insert      t_ins
#define am_machine_disk_insert_unit t_ins_u
#define am_machine_disk_eject       t_ej
#define am_machine_disk_eject_unit  t_ej_u

/* ================================================================== the fake card: one current file per storage record */
static struct {
    uint8_t  file[NFILES][AM_DISK_MEDIUM_BYTES];
    int      rec_cur[4];
    int      load_fail_at;        /* the n-th load (1-based) fails; 0 = none */
    unsigned nloads;
    int      ident_fail;          /* identify fails while set */
    int      fail_rec[4];         /* writes through the record fail while set */
    uint32_t nwrites;
    struct { int rec; uint32_t first, count; uint32_t frame; } log[256];
    unsigned nlog;
} card;
static const char *g_dir[16];
static unsigned g_ndir;
static am_storage_blockdev_t g_ks_bd;
static am_storage_env_t g_ks_env;
static int file_of(const char *name) { int f = toupper((unsigned char)name[0]) - 'A'; return (f >= 0 && f < NFILES) ? f : -1; }
static int t_write_rec(const am_storage_blockdev_t *bd, unsigned rec, const am_storage_medium_view_t *v, uint32_t first, uint32_t count)
{
    (void)bd;
    if (card.nlog < 256u) { card.log[card.nlog].rec = (int)rec; card.log[card.nlog].first = first; card.log[card.nlog].count = count;
                            card.log[card.nlog].frame = g_machine.timing.frame; card.nlog++; }
    g_now += 300u + 40u * count;
    if (rec > 3u || card.fail_rec[rec] || card.rec_cur[rec] < 0) { g_now += 9000u; return 5; }
    card.nwrites++;
    memcpy(&card.file[card.rec_cur[rec]][(size_t)first * SECT], v->bytes + (size_t)first * SECT, (size_t)count * SECT);
    return AM_STORAGE_OK;
}
static int t_write(const am_storage_blockdev_t *bd, const am_storage_medium_view_t *v, uint32_t first, uint32_t count) { return t_write_rec(bd, 0u, v, first, count); }
static int t_load_rec(const am_storage_blockdev_t *bd, const am_storage_env_t *env, unsigned rec, const char *name,
                      const am_storage_medium_view_t *v, uint64_t t)
{
    int f = file_of(name);
    (void)bd; (void)env; (void)t;
    g_now += 700000u;
    if (rec > 3u) return AM_STORAGE_ERR_ARGUMENT;
    card.rec_cur[rec] = -1;
    card.nloads++;
    if ((card.load_fail_at != 0 && card.nloads == (unsigned)card.load_fail_at) || f < 0) {
        memset(v->bytes, 0, AM_DISK_MEDIUM_BYTES);
        g_sd.last_error.code = 3;
        return 7;
    }
    card.rec_cur[rec] = f;
    memcpy(v->bytes, card.file[f], AM_DISK_MEDIUM_BYTES);
    return AM_STORAGE_OK;
}
static int t_load(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name, const am_storage_medium_view_t *v, uint64_t t)
{ return t_load_rec(bd, env, 0u, name, v, t); }
static unsigned g_n_identify;
static int t_identify(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name, uint32_t *out)
{
    int f = file_of(name);
    (void)bd; (void)env;
    g_n_identify++;
    *out = 0u;
    g_now += 1200u;
    if (card.ident_fail || f < 0) return AM_STORAGE_ERR_OPEN;
    *out = 1000u * (uint32_t)(f + 1);
    return AM_STORAGE_OK;
}
static uint32_t t_rec_identity(unsigned rec) { return (rec < 4u && card.rec_cur[rec] >= 0) ? 1000u * (uint32_t)(card.rec_cur[rec] + 1) : 0u; }
static int t_list_each(const am_storage_blockdev_t *bd, const am_storage_env_t *env, void (*entry)(void *, const char *, int), void *ctx)
{
    unsigned i;
    (void)bd; (void)env;
    for (i = 0; i < g_ndir; i++) entry(ctx, g_dir[i], 0);
    return 0;
}
#define am_storage_write_sectors     t_write
#define am_storage_write_sectors_rec t_write_rec
#define am_storage_load              t_load
#define am_storage_load_rec          t_load_rec
#define am_storage_identify          t_identify
#define am_storage_rec_identity      t_rec_identity
#define am_storage_list_each         t_list_each

/* ================================================================== the units and the board's own driver text */
#include "hal/am_disk_swap.c"
#include "hal/am_disk_io.c"
static am_disk_io_t g_disk_io;
static am_disk_medium_t g_disk_medium;
static am_disk_swap_t g_swap;
/* 2026-11-28, the Release-build fix: at -O2 GCC inlines ks_swap_boundary into field() and cannot bound g_swap_unit (uint8_t),
 * so -Werror=array-bounds fires on g_xd_ident[g_swap_unit]. On the board the unit is 0..3 by construction: ks_disk_swap is
 * called with 0u or hv->req_unit = DM_REQ_UNIT(w) = (w >> 14) & 3u (am_disk_menu.c:24), the only writer of g_swap_unit.
 * Silenced for the extracted driver text only; main.c is not changed (the shipped image's bytes stay). */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
#include XD_DRIVER_INC
#pragma GCC diagnostic pop
/* the DEFAULT view of the same ks_storage_load, for DF0's lines (the machine's layout is the XD one throughout; this text names none of it) */
#undef AM_EXT_DRIVES
#define ks_storage_load ks_storage_load_dflt
#include XD_LOAD_INC
#undef ks_storage_load
#define AM_EXT_DRIVES 1

/* ================================================================== the harness's field (ks_field's statements after /KBRST) */
static void field(void)
{
    g_machine.timing.frame++;
    ks_swap_boundary(&g_machine);
    ks_field_requests();
    ks_field_tail();
}
static void fields(unsigned n) { while (n--) field(); }
static void gesture(void)
{
    am_kbd_event_t e;
    e.kind = AM_KBD_EV_BREAK; e.code = AM_DISK_SELECT_CTRL; (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LALT; (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LAMIGA; (void)am_disk_select_event(&g_sel, e);
    e.kind = AM_KBD_EV_MAKE; e.code = AM_DISK_SELECT_CTRL; (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LALT; (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LAMIGA; (void)am_disk_select_event(&g_sel, e);
}
static int out_has(const char *s) { return strstr(g_out, s) != NULL; }
static int current_is(const char *n) { return g_sel.current < g_sel.count && strcmp(g_sel.name[g_sel.current], n) == 0; }
static int df_holds(unsigned u, int f)   /* the machine's drive u holds the medium loaded from file f (by content) */
{
    const am_drive_t *d = (u == 0u) ? &g_machine.drive : &g_machine.ext[u - 1u];
    return d->medium != NULL && memcmp(d->medium->bytes, card.file[f], 4096u) == 0;
}
static int df_empty(unsigned u) { const am_drive_t *d = (u == 0u) ? &g_machine.drive : &g_machine.ext[u - 1u]; return d->medium == NULL; }

static void card_reset(void)
{
    int f; uint32_t i;
    memset(&card, 0, sizeof card);
    for (i = 0; i < 4u; i++) card.rec_cur[i] = -1;
    for (f = 0; f < NFILES; f++) for (i = 0; i < AM_DISK_MEDIUM_BYTES; i++) card.file[f][i] = (uint8_t)(i * 7u + (uint32_t)f * 131u + (i >> 9) * 13u);
}
static const char *k_dir[] = { "C.ADF", "A.ADF", "readme.txt", "B.ADF", "E.ADF", "D.ADF" };
static void dir_default(void) { unsigned i; g_ndir = 0; for (i = 0; i < sizeof k_dir / sizeof k_dir[0]; i++) g_dir[g_ndir++] = k_dir[i]; }

/* the boot: the state before kernel_main's stop (all .bss), the configuration as the boot stop leaves it, the machine composed with its
 * profile, then the board's own ks_storage_load (XD view; or the default view with dflt) */
static int g_next_load_fail_at;   /* applied by the next boot, after its card reset */
static void boot(const am_machine_profile_t *p, const char *poweron, unsigned n, const char *d1, const char *d2, const char *d3, int dflt)
{
    TCK(compose(&g_machine, p), "a machine composed with the profile");
    memset(&g_disk_medium, 0, sizeof g_disk_medium); memset(g_xd_medium, 0, sizeof g_xd_medium);
    memset(&g_disk_io, 0, sizeof g_disk_io); memset(g_xd_io, 0, sizeof g_xd_io);
    memset(&g_swap, 0, sizeof g_swap); g_swap_unit = 0u; memset(g_xd_ident, 0, sizeof g_xd_ident);
    card_reset();
    card.load_fail_at = g_next_load_fail_at; g_next_load_fail_at = 0;
    memset(&g_sd, 0, sizeof g_sd);
    g_now = 0; g_gov = 0; memset(g_n_eject, 0, sizeof g_n_eject); memset(g_n_insert, 0, sizeof g_n_insert); g_n_identify = 0u;
    g_d8_window_open = 1; g_d8_window_swaps = 0u; g_df0_drive = 0u;
    memset(&g_xd_cfg, 0, sizeof g_xd_cfg);
    snprintf(g_xd_cfg.name[0], sizeof g_xd_cfg.name[0], "%s", d1 ? d1 : "");
    snprintf(g_xd_cfg.name[1], sizeof g_xd_cfg.name[1], "%s", d2 ? d2 : "");
    snprintf(g_xd_cfg.name[2], sizeof g_xd_cfg.name[2], "%s", d3 ? d3 : "");
    g_xd_cfg.ext = (uint8_t)n; g_xd_n = (uint8_t)n; g_xd_sd_ok = 1;
    g_poweron = poweron;
    out_clear();
    if (dflt) ks_storage_load_dflt(&g_machine); else ks_storage_load(&g_machine);
    g_machine.timing.frame = 0u;
}
/* the output without its first `skip` lines */
static const char *after_lines(const char *s, unsigned skip) { while (skip && *s) { if (*s++ == '\n') skip--; } return s; }
/* the output's lines that are DF0's: every line but the [XD] lines and `sd: inserted df1..3` */
static void df0_lines(const char *in, char *out, size_t cap)
{
    size_t o = 0;
    while (*in) {
        const char *e = strchr(in, '\n'); size_t n = e ? (size_t)(e - in) + 1u : strlen(in);
        int xd = (strncmp(in, "[XD] ", 5) == 0) || (strncmp(in, "[R0463] sd: inserted df", 23) == 0 && in[23] != '0');
        if (!xd && o + n < cap) { memcpy(out + o, in, n); o += n; }
        in += n;
    }
    out[o] = '\0';
}

int main(void)
{
    static char dfl[1u << 17], xdl[1u << 16];   /* dfl as large as g_out (2026-11-28: -Werror=format-truncation at -O2) */
    const am_machine_profile_t *P1 = &am_machine_profile_a500_pal_df1, *P2 = &am_machine_profile_a500_pal_df1_df2;

    printf("=== R0571 T-PON / T-SWAP-XD / T-W1: the board's driver text with DF1-DF3 (spec 13.5-13.7) ===\n");

    SECTION("P: DF0's path and lines byte-identical to the default text's (N = 0, N = 1, a DF0 failure)");
    {
        static const struct { const char *pw; unsigned n; const char *d1; int loadfail; } c[] = {
            { "A.ADF", 0u, NULL, 0 }, { "A.ADF", 1u, "B.ADF", 0 }, { "a.adf", 1u, "C.ADF", 0 }, { "A.ADF", 1u, "B.ADF", 1 } };
        unsigned k;
        for (k = 0; k < sizeof c / sizeof c[0]; k++) {
            dir_default();
            g_next_load_fail_at = c[k].loadfail;
            boot(&am_machine_profile_a500_pal, c[k].pw, 0u, NULL, NULL, NULL, 1);
            /* [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15, KS-6.1/KS-6.2: the SD part (the read-backs, the dump, the initialisation) is ks_card_stop's, in EVERY image, before
             *  the composition; the default view of ks_storage_load no longer makes it either, so there is nothing to skip and the row says it is absent (it was: "the first line is the SD part"). */
            snprintf(dfl, sizeof dfl, "%s", after_lines(g_out, 0u));
            TCK(strstr(g_out, "sd: fw=") == NULL, "case %u: the default view makes no SD part either (ks_card_stop made it)", k);
            g_next_load_fail_at = c[k].loadfail;               /* DF0's load is the first in both views */
            boot(P1, c[k].pw, c[k].n, c[k].d1, NULL, NULL, 0);
            df0_lines(g_out, xdl, sizeof xdl);
            TCK(strcmp(dfl, xdl) == 0, "case %u: DF0's lines equal the default text's\n--- default:\n%s--- xd:\n%s", k, dfl, xdl);
            TCK(strstr(g_out, "sd: fw=") == NULL, "case %u: the XD view makes no SD part (the boot stop made it)", k);
        }
    }

    SECTION("P: DF1 named and present: inserted, its identity set, its lines; the profile unchanged");
    dir_default();
    boot(P1, "A.ADF", 1u, "B.ADF", NULL, NULL, 0);
    TCK(df_holds(0, 0) && df_holds(1, 1), "DF0 holds A, DF1 holds B");
    TCK(g_xd_ident[0] == 1000u && g_xd_ident[1] == 2000u, "the identities: DF0 A, DF1 B");
    TCK(out_has("[XD] df1 power-on: B.ADF inserted\n[R0463] sd: inserted df1 generation="), "DF1's lines");
    TCK(g_machine.profile == P1, "the profile is the composed one");
    TCK(current_is("A.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED, "DF0's menu state is DF0's (current A, CATALOGUED)");
    TCK(g_n_insert[1] == 1u, "one DF1 insert");

    SECTION("P: the refusals leave DF1 connected and empty with one line");
    dir_default();
    boot(P1, "A.ADF", 1u, "Q.ADF", NULL, NULL, 0);
    TCK(df_empty(1) && out_has("[XD] df1 power-on: Q.ADF not in the catalogue\n") && g_xd_ident[1] == 0u, "not in the catalogue");
    boot(P1, "A.ADF", 1u, "b.adf", NULL, NULL, 0);
    TCK(df_empty(1) && out_has("[XD] df1 power-on: b.adf not in the catalogue\n"), "a case variant is not an exact catalogue name");
    dir_default();
    g_next_load_fail_at = 2;                                  /* DF0's load is the first, DF1's the second */
    boot(P1, "A.ADF", 1u, "B.ADF", NULL, NULL, 0);
    TCK(df_holds(0, 0) && df_empty(1) && out_has("[XD] df1 power-on: B.ADF load failed\n") && g_xd_ident[1] == 0u, "a load failure");
    g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = "B.ADF";
    g_inj_ins_refuse_u = 1;
    boot(P1, "A.ADF", 1u, "B.ADF", NULL, NULL, 0);
    TCK(df_empty(1) && out_has("[XD] df1 power-on: B.ADF insert refused\n") && g_xd_ident[1] == 0u, "an insert refusal");
    dir_default();
    boot(P1, "A.ADF", 1u, "A.ADF", NULL, NULL, 0);
    TCK(df_empty(1) && out_has("[XD] df1 power-on: A.ADF in DF0\n"), "DF1 named with DF0's image (exact): in DF0");
    g_ndir = 0; g_dir[g_ndir++] = "a.adf"; g_dir[g_ndir++] = "B.ADF";
    boot(P1, "A.ADF", 1u, "a.adf", NULL, NULL, 0);
    TCK(df_holds(0, 0) && df_empty(1) && out_has("[XD] df1 power-on: a.adf in DF0\n"), "DF1 named with a case variant of DF0's image: in DF0");
    dir_default();
    boot(P2, "A.ADF", 2u, "B.ADF", "B.ADF", NULL, 0);
    TCK(df_holds(1, 1) && df_empty(2) && out_has("[XD] df2 power-on: B.ADF in DF1\n"), "DF2 named with DF1's image: in DF1");
    TCK(g_machine.profile == P2, "the profile unchanged");
    boot(P2, "A.ADF", 2u, NULL, "C.ADF", NULL, 0);
    TCK(df_empty(1) && df_holds(2, 2) && !out_has("[XD] df1"), "an unnamed DF1 is connected and empty, silently; DF2 loads");

    SECTION("P: C-3 a - DF0's power-on failing leaves DF1-DF3's loads");
    dir_default();
    boot(P1, "Z.ADF", 1u, "B.ADF", NULL, NULL, 0);            /* Z is no file: DF0's load fails */
    TCK(df_empty(0) && df_holds(1, 1) && g_xd_ident[0] == 0u && g_xd_ident[1] == 2000u, "DF0's load failed: DF1 still loaded");
    g_inj_ins_refuse_u = 0;
    boot(P1, "A.ADF", 1u, "B.ADF", NULL, NULL, 0);
    TCK(df_empty(0) && df_holds(1, 1) && out_has("sd: insert refused status="), "DF0's insert refused: DF1 still loaded");
    TCK(g_df0_drive == AM_DM_DRIVE_EMPTY, "DF0's drive word EMPTY after its refused insert");
    TCK(g_machine.profile == P1, "the profile unchanged");

    SECTION("S: the DF0 gesture landing on an image DF1 holds: refused before any eject, current restored");
    dir_default();
    boot(P1, "B.ADF", 1u, "C.ADF", NULL, NULL, 0);            /* catalogue A B C D E; DF0 B (index 1), DF1 C */
    TCK(df_holds(0, 1) && df_holds(1, 2) && current_is("B.ADF"), "DF0 B, DF1 C, current B");
    out_clear(); gesture(); field();
    TCK(out_has("[R0571] disk change NOT taken: C.ADF is in DF1\n"), "refused: C.ADF is in DF1");
    TCK(!out_has("[R0479] disk change requested"), "ks_disk_swap not called");
    TCK(df_holds(0, 1) && g_n_eject[0] == 0u && current_is("B.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED, "DF0 unchanged, current back on B, drive word unchanged");
    TCK(g_d8_window_swaps == 0u, "the refused change is not a taken request (D8 window count)");
    card.ident_fail = 1;
    out_clear(); gesture(); field();
    TCK(out_has("[R0571] disk change NOT taken: C.ADF - cannot identify\n") && df_holds(0, 1) && g_n_eject[0] == 0u && current_is("B.ADF"),
        "identify failing: refused, DF0 unchanged, current back");
    card.ident_fail = 0;

    SECTION("S: the gesture landing on an image in no drive: today's swap, byte for byte");
    dir_default();
    boot(P1, "A.ADF", 1u, "C.ADF", NULL, NULL, 0);            /* DF0 A, DF1 C: the gesture lands on B */
    out_clear(); gesture(); field();
    TCK(strncmp(g_out, "\n[R0479] disk change requested: B.ADF\n[R0529] eject at field ", 61) == 0
        && out_has("\n[R0529] the drive stays empty for 100 fields: B.ADF is inserted at field ") && !out_has("df1") && !out_has("[R0571]"),
        "today's lines (got '%s')", g_out);
    TCK(df_empty(0) && am_disk_swap_busy(&g_swap) && g_swap_unit == 0u && g_xd_ident[0] == 2000u, "DF0 empty, the countdown runs for DF0, the incoming's identity");
    out_clear();
    TCK(ks_disk_swap(&g_machine, 1u, "D.ADF") == AM_DM_OUT_REFUSED_PENDING, "S1 a: a request for DF1 while DF0's countdown runs is refused");
    TCK(out_has("\n[R0529] disk change NOT taken at field ") && out_has("; requested D.ADF\n") && df_holds(1, 2) && g_n_eject[1] == 0u,
        "its line, and DF1 not ejected");
    fields(100u);
    TCK(df_holds(0, 1) && current_is("B.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED && out_has("\n[R0529] insert at field ")
        && out_has(": B.ADF (100 fields empty) insert_us="), "the insert at +100, today's line");

    SECTION("S: a swap targeted at DF1 (host only): one countdown, df1 lines, DF0's menu state untouched, nothing written while empty");
    g_ndir = 0; g_dir[g_ndir++] = "B.ADF"; g_dir[g_ndir++] = "C.ADF"; g_dir[g_ndir++] = "D.ADF";
    boot(P1, "a.adf", 1u, "C.ADF", NULL, NULL, 0);            /* DF0 a.adf: FOREIGN (not an entry); DF1 C */
    TCK(g_df0_drive == AM_DM_DRIVE_FOREIGN && df_holds(0, 0) && df_holds(1, 2), "DF0 FOREIGN, DF1 C");
    {
        uint32_t cur0 = g_sel.current, nw = card.nwrites, nl = card.nlog;
        am_dm_outcome_t o;
        out_clear();
        o = ks_disk_swap(&g_machine, 1u, "D.ADF");
        TCK(o == AM_DM_OUT_ARMED && g_swap_unit == 1u && df_empty(1) && df_holds(0, 0), "DF1 ejected and armed; DF0 untouched");
        TCK(out_has("\n[R0479] df1 disk change requested: D.ADF\n[R0529] df1 eject at field ")
            && out_has("\n[R0529] df1 the drive stays empty for 100 fields: D.ADF is inserted at field "), "the df1 lines (got '%s')", g_out);
        TCK(g_xd_ident[1] == 4000u, "DF1's word: the incoming's identity");
        TCK(g_sel.current == cur0 && g_df0_drive == AM_DM_DRIVE_FOREIGN, "the arm wrote neither current nor g_df0_drive");
        out_clear(); fields(40u);
        (void)am_machine_reset(&g_machine);                    /* /KBRST inside the interval */
        g_sel.current = cur0;
        gesture(); field();                                   /* a DF0 gesture during DF1's countdown */
        TCK(out_has("\n[R0529] df1 disk change NOT taken at field ") && g_sel.current == cur0 && df_holds(0, 0) && g_n_eject[0] == 0u,
            "a DF0 gesture during DF1's countdown: refused, its line names df1, current back on prev, DF0 untouched");
        out_clear();
        TCK(ks_disk_swap(&g_machine, 0u, "B.ADF") == AM_DM_OUT_REFUSED_PENDING && g_sel.current == cur0,
            "ks_disk_swap itself, for DF0 during DF1's countdown: REFUSED_PENDING and no D6 restore (current stays on prev, not DF1's incoming)");
        fields(58u);
        TCK(df_empty(1) && card.nwrites == nw && card.nlog == nl, "nothing reached the card while DF1 was empty (G9)");
        out_clear(); field();
        TCK(df_holds(1, 3) && out_has("[R0529] df1 insert at field ") && out_has(": D.ADF (100 fields empty)") && out_has("[R0479] df1 inserted: D.ADF"),
            "the insert at +100 with its df1 lines");
        TCK(g_sel.current == cur0 && g_df0_drive == AM_DM_DRIVE_FOREIGN, "the insert wrote neither current nor g_df0_drive");
        TCK(g_xd_ident[1] == 4000u && !am_disk_swap_busy(&g_swap), "DF1's word D; the countdown idle");
    }
    {   /* a DF1 insert refused at the boundary: DF1 empty, its word 0, DF0's word untouched */
        (void)ks_disk_swap(&g_machine, 1u, "B.ADF");
        g_inj_ins_refuse_u = 1;
        out_clear(); fields(100u);
        TCK(df_empty(1) && g_xd_ident[1] == 0u && g_df0_drive == AM_DM_DRIVE_FOREIGN && out_has("[R0479] df1 insert refused\n[R0529] df1 the drive stays EMPTY\n"),
            "a refused DF1 insert: empty, its word 0, DF0's word untouched");
        boot(P1, "a.adf", 1u, "C.ADF", NULL, NULL, 0);
        out_clear();
        TCK(ks_disk_swap(&g_machine, 1u, "Z.ADF") == AM_DM_OUT_EMPTY_LOAD && g_xd_ident[1] == 0u && df_empty(1) && out_has("[R0479] df1 load failed"),
            "DF1's failed load after its eject: EMPTY_LOAD, its word 0");
        TCK(g_df0_drive == AM_DM_DRIVE_FOREIGN && df_holds(0, 0), "DF1's EMPTY_LOAD never reaches DF0's drive or drive word");
    }

    SECTION("W: two drives committed in one field reach the card in that field, DF0 first; a DF1 failure retries on its own cadence");
    dir_default();
    boot(P1, "A.ADF", 1u, "B.ADF", NULL, NULL, 0);
    fields(2u);
    {
        unsigned i, n0 = card.nlog;
        int first0 = -1, first1 = -1;
        memset(g_disk_medium.bytes + 22u * 11u * SECT, 0xE1, 11u * SECT); g_disk_medium.generation++;
        memset(g_xd_medium[0].bytes + 40u * 11u * SECT, 0xD2, 11u * SECT); g_xd_medium[0].generation++;
        field();
        for (i = n0; i < card.nlog; i++) { if (card.log[i].rec == 0 && first0 < 0) first0 = (int)i; if (card.log[i].rec == 1 && first1 < 0) first1 = (int)i; }
        TCK(first0 >= 0 && first1 >= 0 && first0 < first1, "both written in that field, DF0's before DF1's (log %d, %d)", first0, first1);
        TCK(memcmp(card.file[0] + 22u * 11u * SECT, g_disk_medium.bytes + 22u * 11u * SECT, 11u * SECT) == 0, "DF0's track on A's file");
        TCK(memcmp(card.file[1] + 40u * 11u * SECT, g_xd_medium[0].bytes + 40u * 11u * SECT, 11u * SECT) == 0, "DF1's track on B's file");
        TCK(card.file[0][40u * 11u * SECT] != 0xD2 && card.file[1][22u * 11u * SECT] != 0xE1, "neither track on the other drive's file");
        card.fail_rec[1] = 1;
        memset(g_xd_medium[0].bytes + 50u * 11u * SECT, 0x5D, SECT); g_xd_medium[0].generation++;
        memset(g_disk_medium.bytes + 60u * 11u * SECT, 0x6E, SECT); g_disk_medium.generation++;
        field();
        TCK(am_disk_io_retry_pending(&g_xd_io[0]) && !am_disk_io_retry_pending(&g_disk_io), "DF1's write failed and is pending; DF0's is not");
        TCK(card.file[0][60u * 11u * SECT] == 0x6E, "DF0's commit unaffected by DF1's failure");
        card.fail_rec[1] = 0;
        fields(10u);
        TCK(card.file[1][50u * 11u * SECT] != 0x5D, "no retry before the cadence");
        fields(AM_DISK_IO_RETRY_FIELDS);
        TCK(card.file[1][50u * 11u * SECT] == 0x5D && !am_disk_io_retry_pending(&g_xd_io[0]), "DF1 retried on its cadence and reached the card");
    }

    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf("  [%s] R0571 T-PON, T-SWAP-XD, T-W1: the board's driver text with DF1-DF3\n", g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
