/*
 * usbk_guest.h - R0573 Gate 3 (T-CELLS, T-WIRE): the guest as the host tests see it. Stubs of the models' entry points that
 * am_input_port.c calls at the boundary, recording what the models would receive (the family, the kind, the argument), exactly as
 * R0564's test_dm_filter.c does (releases/R0564_Disk_Menu/tests/host/test_dm_filter.c, "the guest: stubs of the model entry
 * points"). Header-only; included ONCE per test executable (the stubs are external functions).
 */
#ifndef R0573_USBK_GUEST_H
#define R0573_USBK_GUEST_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "aminds/am_input_port.h"
#include "aminds/am_packet.h"

typedef struct { uint8_t fam, kind, arg; } usbk_ev_t;   /* fam: 1 keyboard event, 2 reset, 3 pointing */
#define USBK_EVMAX 400000u
static usbk_ev_t g_gev[USBK_EVMAX];
static uint32_t  g_gev_n;

static void usbk_guest_clear(void) { g_gev_n = 0u; }
static void usbk_gpush(uint8_t f, uint8_t k, uint8_t a)
{
    if (g_gev_n < USBK_EVMAX) { g_gev[g_gev_n].fam = f; g_gev[g_gev_n].kind = k; g_gev[g_gev_n].arg = a; g_gev_n++; }
}

bool am_kbd_post_event(am_kbd_model_t *m, am_kbd_event_t ev) { (void)m; usbk_gpush(1u, (uint8_t)ev.kind, ev.code); return true; }
void am_kbd_post_reset(am_kbd_model_t *m) { (void)m; usbk_gpush(2u, 0u, 0u); }
void am_kbd_model_tick(am_kbd_model_t *m, uint32_t us) { (void)m; (void)us; }
bool am_kbd_reset_asserted(const am_kbd_model_t *m) { (void)m; return false; }
void am_kbd_model_reset(am_kbd_model_t *m) { (void)m; }
bool am_pointing_post(am_pointing_model_t *m, am_pointing_event_t ev) { (void)m; usbk_gpush(3u, (uint8_t)ev.kind, ev.arg); return true; }
void am_pointing_model_field(am_pointing_model_t *m) { (void)m; }
am_status_t am_machine_reset(am_machine_t *machine) { (void)machine; return AM_OK; }

#endif
