/*
 * test_fr_rows.c - R0575 T-FR-ROWS (ADR-0086 Amendment A5.4; specs/menu_frame.txt 12.3, 14.5), the composer at AM_DM_COLS = 78, BOTH SHAPES (built twice by run_fr_tests.sh: -DT_EXT with
 * -DAM_EXT_DRIVES, the shipped image's; and without, R0573's images'), against the PINNED composer O of main 77355793 (ref/base/am_disk_menu.{c,h}, 80 cells, through ref_base_wrap.c).
 *   (b) a seeded fuzz of states and names: every row related to O's by the declared differences of 12.3 (fr_rel.h), attribute and span equal;
 *   (c) the sweep of EVERY dm_put3 call site, name length 0..255 each: N equals an ORACLE written from the spec (fr_put3: whole iff lp + ln + lq <= W, else the first W - lp - lq - 1 name bytes, the
 *       substitute, the post) at W = 78 and O equals it at W = 80, and the relation holds;
 *   (d) the position count a/b ends at cell 76 for 0/0, 1/1, 14/14, 115/256, 256/256 and cell 77 is blank;
 *   (e) the help row (72 and 59 cells) fits unchanged, and no cell 78 or 79 is ever written (a canary).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_disk_menu.h"
#include "fr_rel.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); fails++; } } while (0)

unsigned r0575_base_row_text(const void *hv, const void *v, unsigned answered, unsigned aux, const void *names, unsigned row, char out[80], unsigned span[2]);
/* the menu unit's calls into the input port: stubs (the composer never drives the filter) */
bool am_input_port_push_key(am_input_port_t *port, am_kbd_event_t ev) { (void)port; (void)ev; return true; }
bool am_input_port_push_pointing(am_input_port_t *port, am_pointing_event_t ev) { (void)port; (void)ev; return true; }
unsigned am_input_port_release_held(am_input_port_t *port, uint8_t keep, uint8_t out_codes[16]) { (void)port; (void)keep; memset(out_codes, 0, 16); return 0; }
bool am_input_port_key_down(const am_input_port_t *port, uint8_t code) { (void)port; (void)code; return false; }

static char g_names[300][300];
static char g_foreign[300];
static const char *entry(void *ctx, unsigned i) { (void)ctx; return g_names[i % 300u]; }
static am_dm_names_t g_n = { entry, NULL, g_foreign };

static unsigned new_row(const am_dm_hostview_t *hv, const am_dm_view_t *v, unsigned ans, unsigned aux, unsigned row, char out[80], unsigned span[2])
{
    unsigned a;
    memset(out, ' ', 80);
#ifdef T_EXT
    {   am_dm_span_t sp; sp.c0 = sp.c1 = 0xEEu;
        a = am_dm_row_text(hv, v, (am_dm_outcome_t)ans, aux, &g_n, row, out, &sp); span[0] = sp.c0; span[1] = sp.c1; }
#else
    a = am_dm_row_text(hv, v, (am_dm_outcome_t)ans, &g_n, row, out); span[0] = span[1] = 0u; (void)aux;
#endif
    return a;
}
static unsigned old_row(const am_dm_hostview_t *hv, const am_dm_view_t *v, unsigned ans, unsigned aux, unsigned row, char out[80], unsigned span[2])
{
    memset(out, ' ', 80);
    return r0575_base_row_text(hv, v, ans, aux, &g_n, row, out, span);
}

/* the ORACLE (12.3), a function of (pre, name, post, W) written from the spec's text, not a copy of dm_put3 */
static void fr_put3(char *out, unsigned W, const char *pre, const char *name, const char *post)
{
    unsigned lp = (unsigned)strlen(pre), ln = (unsigned)strlen(name), lq = (unsigned)strlen(post), at = 0, i;
    memset(out, ' ', 80);
    for (i = 0; i < lp && at < W; i++) out[at++] = pre[i];
    if (lp + ln + lq <= W) { for (i = 0; i < ln; i++) out[at++] = name[i]; }
    else if (lp + lq < W) {
        unsigned room = W - lp - lq;
        for (i = 0; i + 1u < room; i++) out[at++] = name[i];
        out[at++] = (char)AM_DM_CELL_CUT;
    }
    for (i = 0; i < lq && at < W; i++) out[at++] = post[i];
}

static void mkname(char *d, unsigned idx, unsigned L)
{
    unsigned k;
    for (k = 0; k < L; k++) { unsigned c = 0x21u + ((k * 5u + idx * 11u + L) % 90u); if (c == 0x7Fu) c = 0x41u; d[k] = (char)c; }
    d[L] = '\0';
}
static void fill_names(unsigned L) { unsigned i; for (i = 0; i < 300u; i++) mkname(g_names[i], i, L); mkname(g_foreign, 31u, L); }

static uint32_t g_seed;
static uint32_t rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return g_seed >> 8; }

#ifdef T_EXT
#define NSTATUS 11u
#else
#define NSTATUS 9u
#endif

static void mkstate(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux)
{
    static const unsigned counts[] = { 0u, 1u, 7u, 12u, 256u };
    unsigned k, c = counts[rnd() % 5u];
    memset(hv, 0, sizeof *hv); memset(v, 0, sizeof *v);
    v->count = (uint16_t)c;
    v->place = (uint16_t)(c ? rnd() % c : 0u); v->current = (uint16_t)(c ? rnd() % c : 0u);
    v->drive = (uint8_t)(rnd() % 3u); v->busy = (uint8_t)(rnd() % 2u);
    hv->state = AM_DM_OPEN; hv->status = (uint8_t)(rnd() % NSTATUS); hv->awaiting = (uint8_t)(rnd() % 2u);
    hv->cursor = (uint16_t)(c ? rnd() % c : 0u); hv->req_index_plus1 = (uint16_t)(c ? rnd() % (c + 1u) : 0u);
    *ans = (rnd() % 3u == 0u) ? (rnd() % 9u) : 0u; *aux = rnd() % 4u;
#ifdef T_EXT
    hv->tab = (uint8_t)(rnd() % 4u); hv->req_unit = (uint8_t)(rnd() % 4u);
    v->pend_unit = (uint8_t)((rnd() % 3u == 0u) ? (rnd() % 4u) : 0xFFu);
    for (k = 0; k < 4u; k++) { v->u[k].conn = (uint8_t)(rnd() % 2u); v->u[k].drive = (uint8_t)(rnd() % 2u); v->u[k].light = (uint8_t)(rnd() % 3u); v->u[k].idx = (uint16_t)(c ? rnd() % c : 0u); v->u[k].place = v->u[k].idx; }
    if (v->drive == 2u && (rnd() % 2u)) v->drive = 1u;
#else
    (void)k;
#endif
}

static void t_fuzz(void)
{
    static const unsigned lens[] = { 0u, 1u, 12u, 40u, 60u, 65u, 66u, 67u, 70u, 73u, 74u, 75u, 76u, 77u, 78u, 79u, 80u, 100u, 255u };
    unsigned it, r, bad = 0, n = 0;
    printf("--- T-FR-ROWS (b): a seeded fuzz, every row related to the pinned composer's by spec 12.3\n");
    g_seed = 0x0575u;
    for (it = 0; it < 40000u; it++) {
        am_dm_hostview_t hv; am_dm_view_t v; unsigned ans, aux, L = lens[rnd() % (sizeof lens / sizeof lens[0])];
        if (it % 50u == 0u) fill_names(L);
        mkstate(&hv, &v, &ans, &aux);
        for (r = 0; r < 16u; r++) {
            char a[80], b[80]; unsigned sa[2], sb[2], xa, xb;
            xa = new_row(&hv, &v, ans, aux, r, a, sa); xb = old_row(&hv, &v, ans, aux, r, b, sb);
            n++;
            if (xa != xb || sa[0] != sb[0] || sa[1] != sb[1] || !fr_rel(a, b, r, ' ')) {
                if (bad++ < 3u) { printf("    state %u row %u (L %u): a='%.80s' b='%.80s'\n", it, r, L, a, b); }
            }
        }
    }
    CHECK(bad == 0u, "%u rows of 40,000 seeded states: attribute, span and cells related to the pinned composer's by 12.3 (%u differ)", n, bad);
}

/* ---- (c) the call sites. A site builds a state whose row `row` shows pre + NAME + post; returns NAME ---- */
typedef struct { const char *label; unsigned row; const char *pre; const char *post; const char *(*setup)(am_dm_hostview_t *, am_dm_view_t *, unsigned *, unsigned *); } site_t;
static void base_state(am_dm_hostview_t *hv, am_dm_view_t *v) { memset(hv, 0, sizeof *hv); memset(v, 0, sizeof *v); hv->state = AM_DM_OPEN; v->count = 12;
#ifdef T_EXT
    v->pend_unit = 0xFFu; v->u[0].conn = 1;
#endif
}
static const char *s_list(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->cursor = 0; *ans = 0; *aux = 0; return g_names[4]; }          /* row 7 */
static const char *s_drive_cat(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); v->drive = AM_DM_DRIVE_CATALOGUED; v->current = 2; *ans = 0; *aux = 0; return g_names[2]; }
static const char *s_drive_foreign(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); v->drive = AM_DM_DRIVE_FOREIGN; *ans = 0; *aux = 0; return g_foreign; }
static const char *s_drive_ins(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); v->busy = 1; v->current = 2; *ans = 0; *aux = 0; return g_names[2]; }
static const char *s_st_ins(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->status = AM_DM_ST_INSERTING; hv->req_index_plus1 = 7; *ans = 0; *aux = 0; return g_names[6]; }
static const char *s_st_pend(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->status = AM_DM_ST_REFUSED_PENDING; v->drive = AM_DM_DRIVE_CATALOGUED; v->current = 3; *ans = 0; *aux = 0; return g_names[3]; }
static const char *s_st_eject(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->status = AM_DM_ST_REFUSED_EJECT; v->drive = AM_DM_DRIVE_CATALOGUED; v->current = 3; *ans = 0; *aux = 0; return g_names[3]; }
#ifdef T_EXT
static const char *s_list_mark(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); v->u[1].conn = 1; v->u[1].drive = AM_DM_DRIVE_CATALOGUED; v->u[1].idx = 4; *ans = 0; *aux = 0; return g_names[4]; }
static const char *s_drive_cat2(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->tab = 2; v->u[2].conn = 1; v->u[2].drive = AM_DM_DRIVE_CATALOGUED; v->u[2].idx = 5; *ans = 0; *aux = 0; return g_names[5]; }
static const char *s_drive_ins1(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->tab = 1; v->u[1].conn = 1; v->pend_unit = 1; v->u[1].idx = 5; *ans = 0; *aux = 0; return g_names[5]; }
static const char *s_st_indrive(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->status = AM_DM_ST_REFUSED_INDRIVE; hv->req_index_plus1 = 9; *ans = 0; *aux = 1; return g_names[8]; }
static const char *s_st_ident(am_dm_hostview_t *hv, am_dm_view_t *v, unsigned *ans, unsigned *aux) { base_state(hv, v); hv->status = AM_DM_ST_REFUSED_IDENT; hv->req_index_plus1 = 9; *ans = 0; *aux = 0; return g_names[8]; }
#endif

static void t_sites(void)
{
    static const site_t sites[] = {
        { "list row", 7, "  ", "", s_list },
        { "catalogued drive row", 1, "DF0: ", "", s_drive_cat },
        { "foreign drive row", 1, "DF0: ", " (not in the catalogue)", s_drive_foreign },
        { "inserting drive row", 1, "DF0: empty - ", " is being inserted", s_drive_ins },
        { "status Inserting", 14, "Inserting ", "", s_st_ins },
        { "status REFUSED_PENDING", 14, "DF0: empty - ", " is being inserted", s_st_pend },
        { "status REFUSED_EJECT", 14, "eject refused: ", " stays in", s_st_eject },
#ifdef T_EXT
        { "list row with the mark", 7, "  ", "  (in DF1)", s_list_mark },
        { "catalogued drive row DF2", 1, "DF2: ", "", s_drive_cat2 },
        { "inserting drive row DF1", 1, "DF1: empty - ", " is being inserted", s_drive_ins1 },
        { "status REFUSED_INDRIVE", 14, "", " is in DF1", s_st_indrive },
        { "status REFUSED_IDENT", 14, "cannot read ", " on the card", s_st_ident },
#endif
    };
    unsigned si, L;
    printf("--- T-FR-ROWS (c): every dm_put3 call site, names of 0..255 characters\n");
    for (si = 0; si < sizeof sites / sizeof sites[0]; si++) {
        unsigned bad_n = 0, bad_o = 0, bad_rel = 0, thr = 0, first_cut = 0;
        for (L = 0; L <= 255u; L++) {
            am_dm_hostview_t hv; am_dm_view_t v; unsigned ans, aux, sa[2], sb[2], lp, lq; const char *name;
            char a[80], b[80], wa[80], wb[80];
            fill_names(L);
            name = sites[si].setup(&hv, &v, &ans, &aux);
            (void)new_row(&hv, &v, ans, aux, sites[si].row, a, sa); (void)old_row(&hv, &v, ans, aux, sites[si].row, b, sb);
            fr_put3(wa, 78u, sites[si].pre, name, sites[si].post); fr_put3(wb, 80u, sites[si].pre, name, sites[si].post);
            if (memcmp(a, wa, 80) != 0) { if (bad_n++ < 2u) printf("    %s L %u: new '%.80s' want '%.80s'\n", sites[si].label, L, a, wa); }
            if (memcmp(b, wb, 80) != 0) { if (bad_o++ < 2u) printf("    %s L %u: OLD '%.80s' want '%.80s'\n", sites[si].label, L, b, wb); }
            if (!fr_rel(a, b, sites[si].row, ' ')) bad_rel++;
            lp = (unsigned)strlen(sites[si].pre); lq = (unsigned)strlen(sites[si].post);
            if (!first_cut && lp + L + lq > 78u) first_cut = L;     /* the first length cut at 78 cells */
            (void)thr;
        }
        CHECK(bad_n == 0u && bad_o == 0u && bad_rel == 0u, "%s: lengths 0..255: the new row equals the oracle at 78 cells (%u differ), the pinned row the oracle at 80 (%u), the relation of 12.3 holds (%u); whole to %u, cut from %u",
              sites[si].label, bad_n, bad_o, bad_rel, first_cut - 1u, first_cut);
    }
}

static void t_count(void)
{
    static const unsigned cases[][2] = { { 0, 0 }, { 1, 1 }, { 14, 14 }, { 115, 256 }, { 256, 256 } };
    unsigned i, x, ok;
    printf("--- T-FR-ROWS (d): the position count ends at cell 76\n");
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        am_dm_hostview_t hv; am_dm_view_t v; unsigned ans = 0, aux = 0, sa[2]; char a[80], text[16], want[80]; size_t len;
        base_state(&hv, &v); v.count = (uint16_t)cases[i][1]; hv.cursor = (uint16_t)(cases[i][0] ? cases[i][0] - 1u : 0u);
        (void)new_row(&hv, &v, ans, aux, 0u, a, sa);
        snprintf(text, sizeof text, "%u/%u", cases[i][0], cases[i][1]); len = strlen(text);
        ok = 1;
        for (x = 0; x < len; x++) if (a[76 - (len - 1u - x)] != text[x]) ok = 0;
        (void)want;
        CHECK(ok && a[77] == ' ' && a[78] == ' ' && a[79] == ' ', "the count %s ends at cell 76, cell 77 blank", text);
    }
}

static void t_help(void)
{
    am_dm_hostview_t hv; am_dm_view_t v; unsigned ans = 0, aux = 0, sa[2], i; char a[80];
    printf("--- T-FR-ROWS (e): the help row fits and is unchanged; cells 78 and 79 are never written\n");
    base_state(&hv, &v);
    (void)new_row(&hv, &v, ans, aux, 15u, a, sa);
#ifdef T_EXT
    CHECK(memcmp(a, "F1-F4 drive  Up/Down move  Left/Right page  Return insert  Esc/F12 close", 72) == 0 && a[72] == ' ', "the help row (72 cells) fits in 78 and is unchanged");
#else
    CHECK(memcmp(a, "Up/Down move  Left/Right page  Return insert  Esc/F12 close", 59) == 0 && a[59] == ' ', "the help row (59 cells) fits in 78 and is unchanged");
#endif
    {   /* every row of a seeded set of states, the out buffer pre-filled with a canary in cells 78 and 79 */
        unsigned it, r, bad = 0;
        g_seed = 0xCAFEu;
        for (it = 0; it < 4000u; it++) {
            am_dm_hostview_t h2; am_dm_view_t v2; unsigned an2, ax2, sp[2];
            if (it % 100u == 0u) fill_names((unsigned)(rnd() % 256u));
            mkstate(&h2, &v2, &an2, &ax2);
            for (r = 0; r < 16u; r++) {
                char out[80];
#ifdef T_EXT
                am_dm_span_t s2;
                memset(out, 0x55, 80); (void)am_dm_row_text(&h2, &v2, (am_dm_outcome_t)an2, ax2, &g_n, r, out, &s2); (void)sp;
#else
                memset(out, 0x55, 80); (void)am_dm_row_text(&h2, &v2, (am_dm_outcome_t)an2, &g_n, r, out); (void)sp; (void)ax2;
#endif
                if (out[78] != 0x55 || out[79] != 0x55) bad++;
            }
        }
        CHECK(bad == 0u, "no cell 78 or 79 was ever written, 64,000 rows (%u violations)", bad);
    }
    (void)i;
}

int main(void)
{
    t_fuzz();
    t_sites();
    t_count();
    t_help();
#ifdef T_EXT
    printf("test_fr_rows (EXT shape): %d checks, %d failures\n[%s] R0575 T-FR-ROWS (EXT)\n", checks, fails, fails ? "FAIL" : "PASS");
#else
    printf("test_fr_rows (non-EXT shape): %d checks, %d failures\n[%s] R0575 T-FR-ROWS (non-EXT)\n", checks, fails, fails ? "FAIL" : "PASS");
#endif
    return fails ? 1 : 0;
}
