/*
 * xd_menu_prologue.h - R0572 T-XD-TAKE: what main.c supplies to the menu's driver text and R0571's harness does not: the menu object, the panel's
 * functions as stubs (they keep the rows, the spans and the render count), the published-row word, and a counting wrapper of the light entry.
 * Included BEFORE test_xd_driver.c (R0571's harness, reused by inclusion with its main renamed).
 */
#ifndef R0572_XD_MENU_PROLOGUE_H
#define R0572_XD_MENU_PROLOGUE_H
#include <string.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_input_port.h"
#include "aminds/am_packet.h"
#include "am_disk_menu.h"
/* am_fb_rpi4.h declares the firmware queries that R0571's harness defines as statics of its own: the header's declarations take other names here */
#define am_fb_rpi4_query_firmware_revision      hdr_am_fb_rpi4_query_firmware_revision
#define am_fb_rpi4_query_power_state            hdr_am_fb_rpi4_query_power_state
#define am_fb_rpi4_query_clock_rate             hdr_am_fb_rpi4_query_clock_rate
#define am_fb_rpi4_query_clock_rate_measured    hdr_am_fb_rpi4_query_clock_rate_measured
#include "am_fb_rpi4.h"
#undef am_fb_rpi4_query_firmware_revision
#undef am_fb_rpi4_query_power_state
#undef am_fb_rpi4_query_clock_rate
#undef am_fb_rpi4_query_clock_rate_measured

static am_disk_menu_t g_menu;
static am_disk_menu_t *kbd_input_disk_menu(void) { return &g_menu; }
static am_input_port_t g_port;
static am_fb_rpi4_t g_fb;
static int g_published;
static unsigned g_renders;
static unsigned g_light_calls;
static unsigned g_set_rows;

void am_fb_panel_show(am_fb_panel_t *p) { memset(p->cell, ' ', sizeof p->cell); memset(p->attr, 0, sizeof p->attr); memset(p->span, 0, sizeof p->span); p->want = 1u; }
void am_fb_panel_hide(am_fb_panel_t *p) { p->want = 0u; }
/* R0575 (ADR-0086 A5.4): the panel's cell rows are AM_FB_PANEL_COLS (78) wide; was cells[80], memcpy 80 */
void am_fb_panel_set_row_span(am_fb_panel_t *p, unsigned r, const char cells[AM_FB_PANEL_COLS], unsigned attr, unsigned c0, unsigned c1)
{ memcpy(p->cell[r], cells, AM_FB_PANEL_COLS); p->attr[r] = (uint8_t)attr; p->span[r][0] = (uint8_t)c0; p->span[r][1] = (uint8_t)c1; g_set_rows++; }
void am_fb_panel_set_row(am_fb_panel_t *p, unsigned r, const char cells[AM_FB_PANEL_COLS], unsigned attr) { am_fb_panel_set_row_span(p, r, cells, attr, 0u, 0u); }
unsigned am_fb_panel_render(am_fb_panel_t *p) { p->rseq++; g_renders++; return 16u; }
void am_fb_panel_mark(am_fb_panel_t *p) { p->mark_seq++; }
int am_fb_rpi4_panel_row_published(const am_fb_rpi4_t *fb) { (void)fb; return g_published; }

static am_status_t (*const g_real_light)(const am_machine_t *, unsigned, am_drive_light_t *) = am_machine_drive_light_unit;
static am_status_t t_light(const am_machine_t *m, unsigned u, am_drive_light_t *o) { g_light_calls++; return g_real_light(m, u, o); }
#define am_machine_drive_light_unit t_light
#ifdef AMINDS_BOARD_HASH
/* the hash image's view: main.c compiles g_swap_unit and ks_xd_tag only without AMINDS_BOARD_HASH, but R0571's extracted swap text (which this harness compiles whole, as R0571's
 * does) names them; the stand-ins let it compile - the hash branch of ks_dm_take never reaches them */
static uint8_t g_swap_unit;
static void uart0_puts(const char *s);
static void put_dec(uint64_t v);
static void ks_xd_tag(const char *tag, uint8_t unit);
#endif
#endif
