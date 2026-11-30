/*
 * test_dm_swap.c - R0564 T-SWAP (ADR-0086 Acceptance 11, D7; spec revision 3, 4.5, 10.2): THE BOARD'S OWN REQUEST PATH, the real machine
 * and a fake card. What runs is main.c's text, extracted at build time by extract_menu_driver.sh (the R0529 set, the boot's catalogue
 * functions, the restore rule ks_dm_apply, the menu's driver step ks_menu_step and its helpers, and ks_field's request block), over the REAL
 * am_disk_io.c, am_disk_swap.c, am_disk_select.c, am_disk_menu.c, am_input_port.c and machine layer. The harness supplies what main.c
 * supplies (the recorders for uart0_puts and put_dec, gov_prime, the clock, g_sd, the D8 window, the directory listing), R0529's fake card
 * under the extracted adapters, and STUBS of the panel's functions of am_fb_rpi4.c (they record the text rows; the publication is told).
 *
 * Built twice: without AMINDS_BOARD_HASH (the F image's path) and with it (the hash image's: no g_swap is defined here, so the build itself
 * shows that the hash form names none, C-4). Both with AMINDS_DISK_MENU.
 *
 * The boot is ks_storage_load's order (pinned in main.c by tests/check_component_observation.sh row (13) R10 (r)): ks_catalogue_boot, the
 * load, the lookup, the insert, ks_catalogue_boot_drive after the insert's success test - the two functions are the extracted ones, the
 * order between them is this harness's transcription. A field is ks_field's statements: ks_swap_boundary, the request block, the
 * publication, ks_persist (R10 (f), (p)).
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include "aminds/am_disk_io.h"
#include "aminds/am_disk_swap.h"
#include "aminds/am_input_port.h"
#include "aminds/am_packet.h"
#include "am_storage_rpi4.h"
#include "am_disk_select.h"
#include "am_disk_menu.h"
#include "am_disk_outcome.h"
#include "am_fb_rpi4.h"
#include <ctype.h>

#define AM_KS_FIELD_US   19967u
#define AM_SD_OK         0
#define SECT             512u
#define NFILES           4
#define AM_KS_DISK_IMAGE g_poweron

/* ================================================================== the checks */
static int g_fail;
#define TCK(c, ...) do { g_checks++; if (!(c)) { g_failures++; g_fail++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); } } while (0)
#define SECTION(s) printf("--- %s\n", s)

/* ================================================================== what main.c supplies */
static const char *g_poweron = "A.ADF";
static struct { struct { int code; } last_error; } g_sd;
static int      g_d8_window_open;
static uint32_t g_d8_window_swaps;
static uint64_t g_now;
static uint32_t g_gov;
static uint32_t g_n_eject_calls, g_n_insert_calls, g_n_loads;
static int      g_inj_ins_refuse, g_inj_eject_refuse;
static char     g_out[1u << 16];
static size_t   g_outn;
static void out_clear(void) { g_out[0] = '\0'; g_outn = 0u; }
static void uart0_puts(const char *s)
{
    size_t n = strlen(s);
    if (g_outn + n >= sizeof g_out) { n = sizeof g_out - 1u - g_outn; }
    memcpy(g_out + g_outn, s, n); g_outn += n; g_out[g_outn] = '\0';
}
static void put_dec(uint64_t v) { char b[24]; (void)snprintf(b, sizeof b, "%llu", (unsigned long long)v); uart0_puts(b); }
static void gov_prime(void) { g_gov++; }
static void ks_sd_error(const char *w) { (void)w; uart0_puts("[sd-error]\n"); }
static uint64_t ks_now_us(void *ctx) { (void)ctx; return g_now; }
static am_disk_select_t g_sel;
static am_disk_select_t *kbd_input_disk_select(void) { return &g_sel; }
static am_disk_menu_t g_menu;
static am_disk_menu_t *kbd_input_disk_menu(void) { return &g_menu; }
static am_input_port_t g_port;
static am_fb_rpi4_t g_fb;
static int g_published;
static unsigned g_renders;

/* the panel's functions of am_fb_rpi4.c, as stubs: they keep the text rows the driver composes */
void am_fb_panel_show(am_fb_panel_t *p) { memset(p->cell, ' ', sizeof p->cell); p->want = 1u; }
void am_fb_panel_hide(am_fb_panel_t *p) { p->want = 0u; }
/* R0575 (ADR-0086 A5.4): the panel's cell rows are AM_FB_PANEL_COLS (78) wide; was [80] / 80. */
void am_fb_panel_set_row(am_fb_panel_t *p, unsigned r, const char cells[AM_FB_PANEL_COLS], unsigned attr) { memcpy(p->cell[r], cells, AM_FB_PANEL_COLS); p->attr[r] = (uint8_t)attr; }
unsigned am_fb_panel_render(am_fb_panel_t *p) { p->rseq++; g_renders++; return 16u; }
void am_fb_panel_mark(am_fb_panel_t *p) { p->mark_seq++; }
int am_fb_rpi4_panel_row_published(const am_fb_rpi4_t *fb) { (void)fb; return g_published; }

static am_status_t t_machine_insert(am_machine_t *m, am_disk_medium_t *md)
{
    g_n_insert_calls++;
    if (g_inj_ins_refuse) { g_inj_ins_refuse = 0; return AM_ERROR_INVALID_ARGUMENT; }
    g_now += 4809u;
    return am_machine_disk_insert(m, md);
}
static am_status_t t_machine_eject(am_machine_t *m)
{
    g_n_eject_calls++;
    if (g_inj_eject_refuse) { g_inj_eject_refuse = 0; return AM_ERROR_INVALID_ARGUMENT; }
    return am_machine_disk_eject(m);
}
#define am_machine_disk_insert t_machine_insert
#define am_machine_disk_eject  t_machine_eject

/* ================================================================== the fake card and the directory */
static struct {
    uint8_t  file[NFILES][AM_DISK_MEDIUM_BYTES];
    int      cur;
    uint32_t nwrites;
    int      fail_all;
    int      load_fail;
} card;
static const char *g_dir[300];
static unsigned g_ndir;
static am_storage_blockdev_t g_ks_bd;
static am_storage_env_t g_ks_env;
static int t_write_sectors(const am_storage_blockdev_t *bd, const am_storage_medium_view_t *v, uint32_t first, uint32_t count)
{
    (void)bd;
    card.nwrites++;
    g_now += 300u + 40u * count;
    if (card.fail_all || card.cur < 0) { g_now += 9000u; return 5; }
    memcpy(&card.file[card.cur][(size_t)first * SECT], v->bytes + (size_t)first * SECT, (size_t)count * SECT);
    return AM_STORAGE_OK;
}
static char g_last_load_name[300];   /* R0569: the name the card was last asked for (T-LN-SWAP: the full long name reaches the load) */
static int t_load(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name, const am_storage_medium_view_t *v, uint64_t t)
{
    int f = toupper((unsigned char)name[0]) - 'A';   /* FatFs's long-name match is case-insensitive (ADR-0086 Context 13) */
    (void)bd; (void)env; (void)t;
    snprintf(g_last_load_name, sizeof g_last_load_name, "%s", name);
    g_n_loads++;
    g_now += 700000u;
    if (card.load_fail || f < 0 || f >= NFILES) {
        card.load_fail = 0;
        memset(v->bytes, 0, AM_DISK_MEDIUM_BYTES);
        card.cur = -1;
        g_sd.last_error.code = 3;
        return 7;
    }
    card.cur = f;
    memcpy(v->bytes, card.file[f], AM_DISK_MEDIUM_BYTES);
    return AM_STORAGE_OK;
}
static int t_list_each(const am_storage_blockdev_t *bd, const am_storage_env_t *env, void (*entry)(void *, const char *, int), void *ctx)
{
    unsigned i;
    (void)bd; (void)env;
    for (i = 0; i < g_ndir; i++) entry(ctx, g_dir[i], 0);
    return 0;
}
#define am_storage_write_sectors t_write_sectors
#define am_storage_load          t_load
#define am_storage_list_each     t_list_each

/* ================================================================== the units and the board's own driver text */
#include "hal/am_disk_swap.c"
#include "hal/am_disk_io.c"
static am_disk_io_t g_disk_io;
static am_disk_medium_t g_disk_medium;
#ifndef AMINDS_BOARD_HASH
static am_disk_swap_t g_swap;
#endif
#include MENU_DRIVER_INC

/* ================================================================== the harness's field (ks_field's statements, R10 (f), (p)) */
static void field(void)
{
    g_machine.timing.frame++;
#ifndef AMINDS_BOARD_HASH
    ks_swap_boundary(&g_machine);
#endif
    ks_field_requests();                         /* the gesture's take and restore, then ks_menu_step: main.c's block */
    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
    am_disk_menu_host_step(&g_menu, &g_port);    /* kbd_input_poll's step, at the next drain */
}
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
static void key(uint8_t c) { am_kbd_event_t e; e.kind = AM_KBD_EV_MAKE; e.code = c; (void)am_disk_menu_filter_key(&g_menu, &g_port, e); e.kind = AM_KBD_EV_BREAK; (void)am_disk_menu_filter_key(&g_menu, &g_port, e); }
static void f12(void) { am_disk_menu_host(&g_menu, &g_port, AM_PKT_HOST_MENU); }
static void open_menu(void) { f12(); field(); }                         /* F12, then a field: the first view is read */
static void down(unsigned n) { while (n--) key(AM_DM_KEY_DOWN); }
static int status_is(const char *s) { return strncmp(g_panel.cell[14], s, strlen(s)) == 0; }
static int drive_row_is(const char *s) { return strncmp(g_panel.cell[1], s, strlen(s)) == 0; }
static int drive_empty(void) { return g_machine.drive.medium == NULL; }
static int out_has(const char *s) { return strstr(g_out, s) != NULL; }
static int current_is(const char *n) { return strcmp(g_sel.name[g_sel.current], n) == 0; }

/* ================================================================== the boot: ks_storage_load's order with the extracted functions */
static void card_reset(void)
{
    int f; uint32_t i;
    memset(&card, 0, sizeof card);
    card.cur = -1;
    for (f = 0; f < NFILES; f++) for (i = 0; i < AM_DISK_MEDIUM_BYTES; i++) card.file[f][i] = (uint8_t)(i * 7u + (uint32_t)f * 131u + (i >> 9) * 13u);
}
static void boot(const char *poweron, int load_fail, uint32_t interval)
{
    int rc, found;
    TCK(compose(&g_machine, &am_machine_profile_a500_pal), "a PAL machine");
    memset(&g_disk_medium, 0, sizeof g_disk_medium);
    card_reset();
    memset(&g_disk_io, 0, sizeof g_disk_io);
#ifndef AMINDS_BOARD_HASH
    memset(&g_swap, 0, sizeof g_swap);
    if (interval != 0u) (void)am_disk_swap_init(&g_swap, interval);
#else
    (void)interval;
#endif
    memset(&g_sd, 0, sizeof g_sd);
    g_now = 0; g_gov = 0; g_n_eject_calls = g_n_insert_calls = g_n_loads = 0u; g_inj_ins_refuse = g_inj_eject_refuse = 0;
    g_d8_window_open = 1; g_d8_window_swaps = 0u;
    g_df0_drive = 0u; g_dm_first_field = 0u; g_dm_fields = 0u; g_dm_take_late = 0u;
    memset(&g_panel, 0, sizeof g_panel); g_published = 0; g_renders = 0u;
    am_input_port_init(&g_port, NULL, NULL);
    am_disk_menu_init(&g_menu);
    g_poweron = poweron;
    out_clear();
    am_disk_io_init(&g_disk_io, &g_disk_medium, &g_ks_card, (uint64_t)AM_KS_FIELD_US);
    ks_catalogue_boot();
    if (load_fail) card.load_fail = 1;
    rc = am_disk_io_load(&g_disk_io, poweron, 0u);
    if (rc != 0) return;                                   /* no diskette; the drive word stays EMPTY */
    found = am_disk_select_set_current(&g_sel, poweron);
    if (am_disk_io_insert(&g_disk_io, &g_machine) != AM_OK) return;
    ks_catalogue_boot_drive(found);                        /* after the insert's success test only */
    g_machine.timing.frame = 0u;
}
static const char *k_dir[] = { "C.ADF", "._A.ADF", "A.ADF", "readme.txt", "B.ADF", "D.ADF" };
static void dir_default(void) { unsigned i; g_ndir = 0; for (i = 0; i < sizeof k_dir / sizeof k_dir[0]; i++) g_dir[g_ndir++] = k_dir[i]; }
/* Return on the cursor's entry, then fields until the request is taken (publication told at the first field) */
static void request(unsigned index_from_place)
{
    down(index_from_place);
    key(AM_DM_KEY_RETURN);
}

int main(void)
{
#ifndef AMINDS_BOARD_HASH
    printf("=== R0564 T-SWAP (the F image's path) ===\n");

    SECTION("the boot: the sort, the print, the lookup, the drive word (C-8)");
    dir_default();
    boot("A.ADF", 0, 100u);
    TCK(g_sel.count == 4u && strcmp(g_sel.name[0], "A.ADF") == 0 && strcmp(g_sel.name[3], "D.ADF") == 0, "the catalogue is sorted A B C D (._ forks and non-.adf skipped)");
    TCK(out_has("[R0564] catalogue 1: A.ADF\n[R0564] catalogue 2: B.ADF\n[R0564] catalogue 3: C.ADF\n[R0564] catalogue 4: D.ADF\n"), "the sorted catalogue printed once, 1-based");
    TCK(g_df0_drive == AM_DM_DRIVE_CATALOGUED && current_is("A.ADF"), "the power-on diskette is an entry: CATALOGUED, current on it");
    boot("C.ADF", 0, 100u);
    TCK(current_is("C.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED, "an unsorted card whose power-on diskette is not first: current on it (the sort ran before the lookup)");
    boot("A.ADF", 1, 100u);
    TCK(g_df0_drive == AM_DM_DRIVE_EMPTY && drive_empty() && g_sel.current == 0u, "a failed boot load: EMPTY, current 0");
    g_inj_ins_refuse = 0;
    {
        static const char *cases[] = { "a.adf", "D.ADF" };   /* the card holds files A-D (the fake card maps a name by its first letter) */
        unsigned k;
        for (k = 0; k < 2u; k++) {
            g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = "B.ADF";
            boot(cases[k], 0, 100u);
            TCK(g_df0_drive == AM_DM_DRIVE_FOREIGN, "the power-on name %s is not an entry: FOREIGN", cases[k]);
        }
    }
    {   /* past the bound; a 256-character name (R0569: it was 64 characters at R0564, the bound of the day); the refusal prints */
        static char names[300][80];
        static char longn[300];
        unsigned i;
        g_ndir = 0;
        for (i = 0; i < 257u; i++) { snprintf(names[i], sizeof names[i], "%c%03u.adf", 'A', i); g_dir[g_ndir++] = names[i]; }
        names[257][0] = 'A'; memset(names[257] + 1, 'L', 59); strcpy(names[257] + 60, ".adf"); g_dir[g_ndir++] = names[257];   /* 64 characters; 'A' so the fake card loads it */
        longn[0] = 'A'; memset(longn + 1, 'L', 251); strcpy(longn + 252, ".adf");   /* 256 characters (R0569) */
        boot(names[256], 0, 100u);
        TCK(g_sel.count == 256u && g_df0_drive == AM_DM_DRIVE_FOREIGN, "the 257th in walk order is past the bound: FOREIGN");
        TCK(out_has("[R0564] not in the catalogue: A256.adf (full)\n"), "the bound's refusal prints (full)");
        TCK(out_has(" (full)\n"), "the long name past the bound reports full first");
        g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = names[257];
        boot(names[257], 0, 100u);
        TCK(g_df0_drive == AM_DM_DRIVE_CATALOGUED && g_sel.count == 2u && current_is(names[257]) && !out_has("name too long"), "a 64-character name is an entry (ADR-0086 A2.1): CATALOGUED, current on it, no refusal print");
        g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = longn;
        boot(longn, 0, 100u);
        TCK(g_df0_drive == AM_DM_DRIVE_FOREIGN && g_sel.count == 1u && out_has(" (name too long)\n"), "a 256-character name: refused (name too long), FOREIGN");
        g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = "B.IMG";
        boot("B.IMG", 0, 100u);
        TCK(g_df0_drive == AM_DM_DRIVE_FOREIGN && g_sel.count == 1u, "no .adf suffix: not an entry, FOREIGN");
    }

    SECTION("ARMED from the menu: the publication wait, the take, the eject, the countdown, the insert; the menu closes");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu();
    TCK(g_menu.awaiting_view == 0u && g_menu.cursor == 0u && drive_row_is("DF0: A.ADF"), "the first view: the cursor on the drive's entry, the drive row");
    request(1);                                              /* B.ADF */
    field();                                                 /* first sight: renders Inserting, waits */
    TCK(status_is("Inserting B.ADF") && g_panel.mark_seq == 1u && g_n_eject_calls == 0u, "first sight: Inserting B.ADF drawn and marked, nothing taken yet");
    g_published = 1;
    field();                                                 /* published: taken */
    TCK(g_n_eject_calls == 1u && drive_empty() && am_disk_swap_busy(&g_swap) && current_is("B.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED, "ARMED: ejected, the countdown runs, current B, CATALOGUED");
    TCK(g_menu.state == AM_DM_CLOSED, "the menu closed on ARMED (host_step)");
    TCK(g_dm_take_late == 0u, "taken by the publication, not the bound");
    TCK(out_has("[R0479] disk change requested: B.ADF\n"), "today's prints");
    {
        unsigned n; for (n = 0; n < 100u; n++) field();
        TCK(!drive_empty() && !am_disk_swap_busy(&g_swap) && current_is("B.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED, "the insert at +100: B in, CATALOGUED");
    }
    g_published = 0;

    SECTION("SAME at first sight: Return on the diskette in the drive closes the menu with no swap, no Inserting drawn (C-1)");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(0); field();
    TCK(g_menu.state == AM_DM_CLOSED && g_n_eject_calls == 0u && g_panel.mark_seq == 0u, "SAME: closed, no eject, no mark");
    TCK(!out_has("Inserting"), "no Inserting row");

    SECTION("SAME at the take (the re-check on the take's own facts)");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(1); field();
    TCK(g_menu.state == AM_DM_INSERTING && g_dm_first_field != 0u, "waiting");
    (void)am_disk_select_set_current(&g_sel, "B.ADF");      /* as if B were now in the drive (the take re-tests live facts) */
    g_published = 1; field(); g_published = 0;
    TCK(g_menu.state == AM_DM_CLOSED && g_n_eject_calls == 0u, "the take found SAME: no swap, closed");

    SECTION("REFUSED_PENDING: a request seen while the interval runs is taken at once, refused, the menu stays open (C-1: no Inserting)");
    dir_default(); boot("A.ADF", 0, 100u);
    gesture(); field();                                       /* the gesture arms a swap to B */
    TCK(am_disk_swap_busy(&g_swap) && current_is("B.ADF"), "the gesture armed B");
    open_menu(); request(1);                                  /* C */
    {
        uint32_t mark = g_panel.mark_seq;
        field();
        TCK(g_menu.state == AM_DM_OPEN && g_menu.status == AM_DM_ST_REFUSED_PENDING && status_is("DF0: empty - B.ADF is being inserted"), "REFUSED_PENDING, its text");
        TCK(current_is("B.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED && g_panel.mark_seq == mark, "current back on the incoming (D6), CATALOGUED, no mark");
    }

    SECTION("REFUSED_EJECT: the eject refused, current back on prev, the drive word unchanged, the menu open");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(2); field();
    g_inj_eject_refuse = 1; g_published = 1; field(); g_published = 0;
    TCK(g_menu.state == AM_DM_OPEN && status_is("eject refused: A.ADF stays in") && current_is("A.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED,
        "REFUSED_EJECT: open, its text, current A, CATALOGUED");
    TCK(g_menu.cursor == 2u, "the cursor stays on the entry asked for");

    SECTION("REFUSED_KEPT: sectors outstanding, re-inserted, current back on prev");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(1); field();
    card.fail_all = 1;
    g_disk_medium.bytes[0] ^= 1u; g_disk_medium.generation++;  /* a committed track the card refuses */
    g_published = 1; field(); g_published = 0;
    TCK(g_menu.state == AM_DM_OPEN && status_is("kept: not saved to the card") && current_is("A.ADF") && !drive_empty(), "REFUSED_KEPT: open, its text, current A, A back in");
    card.fail_all = 0;

    SECTION("EMPTY_LOAD: the load failed, DF0 EMPTY, current on the incoming; a request on the same entry then swaps (D5's recovery)");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(1); field();
    card.load_fail = 1; g_published = 1; field(); g_published = 0;
    TCK(g_menu.state == AM_DM_OPEN && status_is("load failed: DF0 is empty") && drive_empty() && current_is("B.ADF") && g_df0_drive == AM_DM_DRIVE_EMPTY,
        "EMPTY_LOAD: open, its text, DF0 empty, current B, EMPTY");
    TCK(drive_row_is("DF0: empty"), "the drive row says empty");
    key(AM_DM_KEY_RETURN); field(); g_published = 1; field(); g_published = 0;
    TCK(am_disk_swap_busy(&g_swap) && g_df0_drive == AM_DM_DRIVE_CATALOGUED && g_menu.state == AM_DM_CLOSED, "Return on B again (EMPTY: no SAME): the swap goes ahead, ARMED");

    SECTION("EMPTY_ARM: am_disk_swap_begin refused (an unwired countdown), DF0 EMPTY");
    dir_default(); boot("A.ADF", 0, 0u);
    open_menu(); request(1); field(); g_published = 1; field(); g_published = 0;
    TCK(g_menu.state == AM_DM_OPEN && status_is("swap refused: DF0 is empty") && drive_empty() && g_df0_drive == AM_DM_DRIVE_EMPTY, "EMPTY_ARM: open, its text, EMPTY");

    SECTION("the 6-field bound: no publication carries the row; dm_take_late counted; the bound counts g_dm_fields");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(1);
    {
        unsigned n, first = 0;
        for (n = 0; n < 6u && g_n_eject_calls == 0u; n++) { field(); if (n == 0u) first = g_dm_fields; }
        TCK(g_n_eject_calls == 0u, "not taken within the first 6 fields' first five (got an eject after %u)", n);
        field();
        TCK(g_n_eject_calls == 1u && g_dm_take_late == 1u && g_dm_fields - first == AM_DM_TAKE_BOUND_FIELDS, "taken at the 6th field after first sight, counted late");
    }

    SECTION("C-5 (b): a request still pending when RESET closed the menu is taken at first sight, swaps, dm_take_late stays 0");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(1);
    (void)am_disk_menu_reset(&g_menu, &g_port);
    TCK(g_menu.state == AM_DM_CLOSED, "RESET closed it with the request posted");
    field();
    TCK(g_n_eject_calls == 1u && am_disk_swap_busy(&g_swap) && g_dm_take_late == 0u && g_menu.seen == 1u, "taken at first sight, swapped, not late; the outcome consumed while closed");

    SECTION("both requesters reach ks_disk_swap; a gesture taken first in the same field overtakes the menu's request (REFUSED_PENDING)");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); request(2); field();                         /* C waits */
    gesture();                                                /* the gesture, latched before the take */
    g_published = 1; field(); g_published = 0;
    TCK(g_n_eject_calls == 1u && am_disk_swap_busy(&g_swap) && current_is("B.ADF"), "the gesture's swap (A -> B) ran first");
    TCK(g_menu.status == AM_DM_ST_REFUSED_PENDING && g_menu.state == AM_DM_OPEN, "the menu's request, re-tested at the take: REFUSED_PENDING");
    TCK(g_d8_window_swaps == 1u, "D8's window counts the one taken request");

    SECTION("the restore rule for the gesture too (Question 15 a): a refused eject leaves current on the diskette in the drive");
    dir_default(); boot("A.ADF", 0, 100u);
    gesture(); g_inj_eject_refuse = 1; field();
    TCK(current_is("A.ADF") && g_df0_drive == AM_DM_DRIVE_CATALOGUED && !drive_empty(), "the gesture's REFUSED_EJECT: current back on A");
    gesture(); field();
    TCK(am_disk_swap_busy(&g_swap) && current_is("B.ADF"), "the next gesture offers B again (not C)");

    SECTION("FOREIGN: the drive row shows the power-on name; Return on entry 0 swaps (no SAME); a refused eject leaves FOREIGN");
    g_ndir = 0; g_dir[g_ndir++] = "A.ADF"; g_dir[g_ndir++] = "B.ADF";
    boot("a.adf", 0, 100u);
    open_menu();
    TCK(drive_row_is("DF0: a.adf (not in the catalogue)") && g_menu.cursor == 0u, "the drive row; the cursor on the first entry");
    request(0); field();
    g_inj_eject_refuse = 1; g_published = 1; field(); g_published = 0;
    TCK(g_df0_drive == AM_DM_DRIVE_FOREIGN && status_is("eject refused: a.adf stays in") && g_menu.state == AM_DM_OPEN, "a refused eject from FOREIGN: FOREIGN, its text");
    key(AM_DM_KEY_RETURN); field(); g_published = 1; field(); g_published = 0;
    TCK(g_n_eject_calls == 2u && am_disk_swap_busy(&g_swap) && g_df0_drive == AM_DM_DRIVE_CATALOGUED && current_is("A.ADF"), "Return on entry 0 from FOREIGN swaps (no SAME): CATALOGUED");

    SECTION("the menu's prints: opened and closed at a field");
    dir_default(); boot("A.ADF", 0, 100u);
    open_menu(); f12(); field();
    TCK(out_has("[R0564] menu opened at field 1\n") && out_has("[R0564] menu closed at field 2\n"), "the two prints with g_dm_fields");
    TCK(g_panel.want == 0u, "hidden after the close");
#else
    printf("=== R0564 T-SWAP (the hash image's path: AMINDS_BOARD_HASH, no g_swap compiled) ===\n");
    dir_default(); boot("A.ADF", 0, 0u);
    SECTION("C-4: SAME first; every other request REFUSED_HASH at first sight, no wait, no bound; no Inserting (C-1)");
    open_menu(); request(0); field();
    TCK(g_menu.state == AM_DM_CLOSED && g_n_eject_calls == 0u, "SAME on the drive's entry: closed, nothing ejected");
    open_menu(); request(2); field();
    TCK(g_menu.state == AM_DM_OPEN && g_menu.status == AM_DM_ST_REFUSED_HASH && status_is("this image keeps its diskette"), "REFUSED_HASH at first sight, its text");
    TCK(g_panel.mark_seq == 0u && g_dm_take_late == 0u && g_n_eject_calls == 0u, "no mark, no bound, no eject");
    TCK(out_has("[R0522] disk change NOT taken - the hash image keeps the power-on diskette (ADR-0070 D1): C.ADF\n"), "ADR-0070 D1's print, naming the requested entry");
    TCK(current_is("A.ADF"), "current back on prev after the menu's refusal");
    SECTION("the hash image's gesture: refused, and current back on prev (Question 15 a, Amends 14b)");
    f12(); field();
    gesture(); field();
    TCK(current_is("A.ADF") && out_has(": B.ADF\n"), "the gesture's refusal names B, current back on A");
    out_clear(); gesture(); field();
    TCK(current_is("A.ADF") && out_has(": B.ADF\n"), "the next gesture names B again (it no longer walks the catalogue)");
#endif
    printf("T-SWAP: %d checks, %d FAIL\n", g_checks, g_failures);
    printf("[%s] T-SWAP\n", g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
