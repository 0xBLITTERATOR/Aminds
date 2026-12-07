/*
 * test_input_port.c - R0520's suite for the input port (ADR-0068 D3, D4;
 * specs/hal_boundary.md Sec 2, Sec 6), src/hal/am_input_port.c, against the
 * real keyboard and pointing models and a composed machine.
 *
 *   T3  the port's order: a key queued before a field-closing boundary
 *       reaches CIA-A after the keyboard tick and the pointing hook; a
 *       pointer event popped there reaches the next field's hook; a RESET
 *       queued at a field-closing boundary takes the machine reset at that
 *       boundary, machine before model; at a line boundary it waits for the
 *       next field-closing one (/KBRST stays field-granular).
 *   T4  /KBRST through the port on two machines driven identically, one
 *       after the other, each with its line attached: identical barrier
 *       hash streams.
 *   T5  refusals: a held key's BREAK, a MAKE and its later BREAK, a RESET,
 *       motion; then a boundary: the models receive a BREAK for the held key
 *       and none for the refused-MAKE key, BTN 0, SW 0 and the RESET; the
 *       queue reopens. More than 10 key events at one boundary: the
 *       type-ahead's $FA behaviour is today's (identical to direct posts),
 *       and the residual case (R-0068-TA) is shown. A refused MAKE, a STATUS
 *       ATTACHED, then the same key's MAKE and BREAK accepted: the BREAK
 *       reaches the model.
 *   T11 a push from a port callback during the recovery re-arms it; a refused
 *       DEV_STATUS is applied at the recovery; a refused RESET recovered at a
 *       field-closing boundary is taken at that boundary.
 *   T13 the failure path: a machine whose reset fails (not initialised):
 *       on_machine_reset not called, the model still reset, the status
 *       returned.
 */
#include "aminds/am_input_port.h"
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_cia.h"
#include <stdio.h>
#include <string.h>

/*
 * R0561 (ADR-0022 Amendment A1 D8 T1, 2026-11-15; RATIFIED with his "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"):
 * a chipset's CIAs AS STORED are exact only when the deferred E ticks are paid, so this suite's reads of
 * a chipset CIA's deferred quantities (CRA, SDR and ICR, read and written) are made through the exact view, am_chipset_cia_exact,
 * and its accesses through the chipset's entries; the assertions are unchanged. Amended where they live.
 */

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

static am_machine_t g_m;
static am_input_port_t g_port;
static am_kbd_model_t g_kbd, g_kbd2;
static am_pointing_model_t g_ptr;

#define FIELD_US 19967u   /* AM_KS_FIELD_US (main.c): one PAL frame */

static void w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&m->memory, 0);
    w16(m, 0x0F00u, 0x60FEu);
    w16(m, 0x2F00u, 0xFFFFu); w16(m, 0x2F02u, 0xFFFEu);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    m->cpu.pc = 0x0F00u;
    return 1;
}
static void resume(am_machine_t *m) { (void)am_memory_set_overlay(&m->memory, 0); m->cpu.pc = 0x0F00u; }
/* models bound as the board binds them (ADR-0034 D9: init, then bind) */
static void models(am_machine_t *m)
{
    am_kbd_model_init(&g_kbd); am_kbd_bind(&g_kbd, &m->chipset.cia_a);
    am_pointing_model_init(&g_ptr); am_pointing_bind(&g_ptr, &m->chipset, AM_PTR_PORT, AM_SW_PORT);
    am_input_port_init(&g_port, &g_kbd, &g_ptr);
}
/* the guest's handshake: SPMODE set, then cleared (node0173's pulse on KDAT) */
static void handshake(am_machine_t *m)
{
    uint8_t cra = 0;
    (void)am_chipset_cia_read(&m->chipset, 0u, AM_CIA_REG_CRA, &cra);
    (void)am_chipset_cia_write(&m->chipset, 0u, AM_CIA_REG_CRA, (uint8_t)(cra | AM_CIA_CRA_SPMODE));
    (void)am_chipset_cia_write(&m->chipset, 0u, AM_CIA_REG_CRA, (uint8_t)(cra & (uint8_t)~AM_CIA_CRA_SPMODE));
}

/* the observer: every key event the port applied, in order */
typedef struct { unsigned n; am_kbd_event_t ev[512]; int rearm; } obs_t;
static obs_t g_obs;
static void observe(void *ctx, am_kbd_event_t ev)
{
    obs_t *o = (obs_t *)ctx;
    if (o->n < 512u) o->ev[o->n++] = ev;
    if (o->rearm && ev.kind == AM_KBD_EV_BREAK) {
        /* T11: a decode inside a wait hook during a recovery callback: enough
         * pushes to fill the reopened queue, and one more */
        unsigned i;
        am_pointing_event_t dx = { AM_PTR_EV_DX, 0u };
        o->rearm = 0;
        for (i = 0; i <= AM_INPUT_PORT_CAP; i++) (void)am_input_port_push_pointing(&g_port, dx);
    }
}
/* on_machine_reset: what the board's gov_prime sees */
typedef struct { unsigned calls; int kbd_asserted; uint64_t cck; uint32_t frame; } rst_t;
static rst_t g_rst;
static void on_reset(void *ctx)
{
    rst_t *r = (rst_t *)ctx;
    r->calls++;
    r->kbd_asserted = am_kbd_reset_asserted(&g_kbd);
    r->cck = g_m.timing.cck;
    r->frame = g_m.timing.frame;
}
static void fill(am_input_port_t *p)
{
    am_pointing_event_t dx = { AM_PTR_EV_DX, 0u };
    while (p->count < AM_INPUT_PORT_CAP) (void)am_input_port_push_pointing(p, dx);
}
/* the model's ring: written at head, read at tail (am_kbd_model.c fifo_push/fifo_pop) */
static int model_has(const am_kbd_model_t *k, uint8_t logical)
{
    uint32_t i;
    for (i = k->tail; i != k->head; i = (i + 1u) & AM_KBD_FIFO_MASK) if (k->fifo[i] == logical) return 1;
    return 0;
}
static uint32_t model_count(const am_kbd_model_t *k) { return (k->head - k->tail) & AM_KBD_FIFO_MASK; }
static am_kbd_event_t KEV(am_kbd_ev_kind_t k, uint8_t c) { am_kbd_event_t e; e.kind = k; e.code = c; return e; }
static am_pointing_event_t PEV(am_pointing_ev_kind_t k, uint8_t a) { am_pointing_event_t e; e.kind = k; e.arg = a; return e; }

#define HN 4096
typedef struct { unsigned n; uint64_t h[HN]; } bars_t;
static bars_t g_ba, g_bb;
static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h) { bars_t *b = (bars_t *)ctx; (void)f; (void)v; (void)li; if (b->n < HN) b->h[b->n++] = h; }

/* T4's run: the exporter's shape (advance, the HAL-side steps through the
 * port, barriers) on a machine stepping its own programme, with a key at line
 * 50 and a RESET at line 400 */
static int t4_run(bars_t *b, unsigned *resets, uint32_t *lines_after)
{
    am_line_t l; am_line_watch_t w; unsigned call;
    if (!setup(&g_m)) return 0;
    models(&g_m);
    memset(&g_rst, 0, sizeof g_rst);
    g_port.on_machine_reset = on_reset; g_port.reset_ctx = &g_rst;
    memset(&l, 0, sizeof l); memset(b, 0, sizeof *b);
    l.on_barrier = on_bar; l.on_barrier_ctx = b;
    if (am_line_attach(&g_m, &l) != AM_OK) return 0;
    am_line_watch_init(&w, &g_m);
    for (call = 0; call < 1200u; call++) {
        unsigned r;
        if (am_machine_line_advance(&g_m, &l) != AM_OK) { (void)am_line_detach(&g_m, &l); return 0; }
        r = am_line_watch_step(&w, &g_m);
        if (call == 50u) (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x33u));
        if (call == 400u) (void)am_input_port_push_reset(&g_port);
        if (am_input_port_boundary(&g_port, &g_m, (r & AM_LINE_WATCH_FIELD) != 0u, FIELD_US) != AM_OK) { (void)am_line_detach(&g_m, &l); return 0; }
        if (g_rst.calls == 1u && *lines_after == 0u) { resume(&g_m); *lines_after = call; }
        am_line_watch_rebase(&w, &g_m);
        if (am_machine_line_barriers(&g_m, &l) != AM_OK) { (void)am_line_detach(&g_m, &l); return 0; }
    }
    (void)am_line_detach(&g_m, &l);
    *resets = g_rst.calls;
    return 1;
}

int main(void)
{
    printf("R0520 - the input port: the HAL-side models' machine-facing steps at the boundary\n");

    printf("T3 the order at a field-closing boundary\n");
    {
        uint64_t now0; uint8_t sdr = 0, icr = 0; unsigned i; uint32_t steps0; am_status_t st;
        if (!setup(&g_m)) return 2;
        models(&g_m);
        memset(&g_obs, 0, sizeof g_obs); g_port.observer = observe; g_port.observer_ctx = &g_obs;
        memset(&g_rst, 0, sizeof g_rst); g_port.on_machine_reset = on_reset; g_port.reset_ctx = &g_rst;
        /* the power-up stream: sync, $FD, $FE - each handshake taken by a field's tick */
        for (i = 0; i < 3u; i++) { handshake(&g_m); (void)am_input_port_boundary(&g_port, &g_m, 1, FIELD_US); }
        CHECK(am_kbd_idle_empty(&g_kbd), "the keyboard synchronised and sent its power-up stream through the port's ticks: idle, nothing queued");
        now0 = g_kbd.now_us;
        (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x20u));
        (void)am_input_port_push_pointing(&g_port, PEV(AM_PTR_EV_DX, 5u));
        CHECK(g_port.count == 2u && g_kbd.now_us == now0 && g_ptr.pend[0] == 0, "a key and a pointer event queued: no model touched by the push");
        steps0 = am_pointing_steps(&g_ptr);
        st = am_input_port_boundary(&g_port, &g_m, 1, FIELD_US);
        (void)am_chipset_cia_read(&g_m.chipset, 0u, AM_CIA_REG_SDR, &sdr);
        (void)am_chipset_cia_read(&g_m.chipset, 0u, AM_CIA_REG_ICR, &icr);
        CHECK(st == AM_OK && g_kbd.now_us == now0 + FIELD_US && g_kbd.present_us == g_kbd.now_us && g_kbd.in_flight == 0x20u,
              "*** the key was presented AFTER the keyboard tick (presented at the tick's advanced clock)");
        CHECK(sdr == am_kbd_wire_encode(0x20u) && (icr & 0x08u) != 0u, "*** CIA-A received its eight bits: SDR holds the wire encoding of $20 and ICR SP is set");
        CHECK(g_ptr.pend[0] == 5 && am_pointing_steps(&g_ptr) == steps0, "*** the pointer event was applied AFTER the pointing hook: none of it presented in this field");
        handshake(&g_m);
        (void)am_input_port_boundary(&g_port, &g_m, 1, FIELD_US);
        CHECK(g_ptr.pend[0] == 0 && am_pointing_steps(&g_ptr) == steps0 + 5u, "*** it reaches the NEXT field's hook (ADR-0068 D3, a consequence it states)");
        /* /KBRST: field-granular */
        (void)am_input_port_push_reset(&g_port);
        { uint64_t c0 = g_m.timing.cck; (void)am_machine_step(&g_m);
          st = am_input_port_boundary(&g_port, &g_m, 0, 0u);
          CHECK(st == AM_OK && am_kbd_reset_asserted(&g_kbd) && g_rst.calls == 0u && g_m.timing.cck > c0, "a RESET popped at a line boundary raises /KBRST and waits: no machine reset there"); }
        (void)am_machine_step(&g_m);
        st = am_input_port_boundary(&g_port, &g_m, 1, FIELD_US);
        CHECK(st == AM_OK && g_rst.calls == 1u && g_rst.kbd_asserted && g_rst.cck == 20u && g_rst.frame == 0u,
              "*** taken at the next field-closing boundary: the machine reset first (the callback sees the machine at cck 20, /KBRST still asserted - the model not yet reset)");
        CHECK(!am_kbd_reset_asserted(&g_kbd) && g_kbd.state == AM_KBD_SYNC, "*** then the model's reset: /KBRST cleared, the keyboard restarting (SYNC)");
        resume(&g_m);
        (void)am_input_port_push_reset(&g_port);
        st = am_input_port_boundary(&g_port, &g_m, 1, FIELD_US);
        CHECK(st == AM_OK && g_rst.calls == 2u && !am_kbd_reset_asserted(&g_kbd), "*** a RESET queued for a field-closing boundary is taken at that same boundary");
    }

    printf("T4 /KBRST through the port on two machines, one after the other\n");
    {
        unsigned ra = 0, rb = 0; uint32_t la = 0, lb = 0;
        CHECK(t4_run(&g_ba, &ra, &la), "machine A: 1,200 lines, the port at every boundary, its line attached");
        CHECK(t4_run(&g_bb, &rb, &lb), "machine B: the same, after A's detach");
        CHECK(ra == 1u && rb == 1u && la == lb && la > 400u, "each took exactly one /KBRST machine reset, at the same field-closing boundary");
        CHECK(g_ba.n == g_bb.n && g_ba.n >= 1200u && memcmp(g_ba.h, g_bb.h, g_ba.n * sizeof g_ba.h[0]) == 0, "*** identical barrier hash streams (the reset-only record included)");
    }

    printf("T5 the queue's refusal and the recovery\n");
    {
        unsigned i, hits;
        if (!setup(&g_m)) return 2;
        models(&g_m);
        memset(&g_obs, 0, sizeof g_obs); g_port.observer = observe; g_port.observer_ctx = &g_obs;
        (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x10u));
        (void)am_input_port_push_pointing(&g_port, PEV(AM_PTR_EV_BTN, 1u));
        (void)am_input_port_push_pointing(&g_port, PEV(AM_PTR_EV_SW, 0x10u));
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(g_obs.n == 1u && g_ptr.btn == 1u && g_ptr.sw == 0x10u, "key $10 held, a button and a switch closed: applied at a boundary");
        fill(&g_port);
        CHECK(g_port.count == AM_INPUT_PORT_CAP && g_port.refused == 0u, "the queue filled to 4,096 events, none refused");
        CHECK(!am_input_port_push_key(&g_port, KEV(AM_KBD_EV_BREAK, 0x10u)) && g_port.refused == 1u && g_port.recovering, "*** the held key's BREAK is refused: counted, the queue closes");
        CHECK(!am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x11u)) && g_port.refused == 2u, "a MAKE ($11) refused while closed");
        CHECK(am_input_port_push_key(&g_port, KEV(AM_KBD_EV_BREAK, 0x11u)) && g_port.refused == 2u && g_port.count == AM_INPUT_PORT_CAP,
              "*** its later BREAK is dropped, not refused (the guest never had $11 down)");
        CHECK(!am_input_port_push_reset(&g_port) && g_port.reset_pending && !am_input_port_push_pointing(&g_port, PEV(AM_PTR_EV_DX, 9u)) && g_port.refused == 4u,
              "a RESET refused (remembered) and motion refused (lost)");
        g_obs.n = 0;
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(g_obs.n == 1u && g_obs.ev[0].kind == AM_KBD_EV_BREAK && g_obs.ev[0].code == 0x10u,
              "*** the recovery: a BREAK for the held key $10, and none for $11");
        CHECK(g_ptr.btn == 0u && g_ptr.sw == 0u && g_ptr.pend[0] == 0, "*** the button and switch words 0; the refused motion never synthesised");
        CHECK(am_kbd_reset_asserted(&g_kbd) && !g_port.reset_pending, "*** and the refused RESET applied (/KBRST raised)");
        CHECK(!g_port.recovering && g_port.count == 0u && am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x12u)) && g_port.count == 1u,
              "*** the queue reopens: the next push is accepted");
        /* more than 10 key events at one boundary: the type-ahead as today */
        am_kbd_model_init(&g_kbd); am_kbd_model_init(&g_kbd2);       /* unbound twins */
        am_input_port_init(&g_port, &g_kbd, NULL);
        memset(&g_obs, 0, sizeof g_obs); g_port.observer = observe; g_port.observer_ctx = &g_obs;
        for (i = 0; i < 12u; i++) { (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, (uint8_t)(0x20u + i))); (void)am_kbd_post_event(&g_kbd2, KEV(AM_KBD_EV_MAKE, (uint8_t)(0x20u + i))); }
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(memcmp(&g_kbd, &g_kbd2, sizeof g_kbd) == 0 && g_kbd.pending_fa && model_count(&g_kbd) == AM_KBD_FIFO_DEPTH,
              "*** 12 key events at one boundary: the model's 10-deep type-ahead fills and owes $FA - byte-identical to posting them directly, as the board did before R0520");
        /* the residual case: a refusal now, and the recovery's BREAKs meet a full type-ahead */
        fill(&g_port);
        (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x40u));
        g_obs.n = 0;
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        hits = 0; for (i = 0; i < 12u; i++) if (model_has(&g_kbd, (uint8_t)(0x80u | (0x20u + i)))) hits++;
        CHECK(g_obs.n == 12u && hits == 0u && model_count(&g_kbd) == AM_KBD_FIFO_DEPTH,
              "*** R-0068-TA shown: the recovery posts 12 BREAKs (the observer sees them all) and the full type-ahead drops every one - those keys stay down in the guest until pressed again");
        /* a refused MAKE, a STATUS ATTACHED, then the same key's MAKE and BREAK accepted */
        am_kbd_model_init(&g_kbd);
        am_input_port_init(&g_port, &g_kbd, NULL);
        fill(&g_port);
        (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x22u));
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(!model_has(&g_kbd, 0x22u) && !model_has(&g_kbd, 0xA2u), "a refused MAKE ($22): the recovery releases nothing for it");
        CHECK(am_input_port_push_key(&g_port, KEV(AM_KBD_EV_STATUS, 1u)) && am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x22u))
              && am_input_port_push_key(&g_port, KEV(AM_KBD_EV_BREAK, 0x22u)) && g_port.count == 3u, "a STATUS ATTACHED, then $22's MAKE and BREAK: all three accepted");
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(model_has(&g_kbd, 0x22u) && model_has(&g_kbd, 0xA2u), "*** the BREAK reaches the model");
        /* and the STATUS clears refused_make even when it is itself refused (the bookkeeping is at push) */
        am_kbd_model_init(&g_kbd);
        am_input_port_init(&g_port, &g_kbd, NULL);
        fill(&g_port);
        (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x23u));
        CHECK(!am_input_port_push_key(&g_port, KEV(AM_KBD_EV_STATUS, 1u)), "a refused MAKE ($23), then a STATUS ATTACHED, refused too");
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(am_input_port_push_key(&g_port, KEV(AM_KBD_EV_BREAK, 0x23u)) && g_port.count == 1u, "*** after the recovery $23's BREAK is queued, not dropped: the refused STATUS still cleared refused_make");
    }

    printf("T11 the recovery's remaining cases\n");
    {
        uint32_t ref0;
        /* (a) a push from a callback during the recovery re-arms it */
        if (!setup(&g_m)) return 2;
        models(&g_m);
        memset(&g_obs, 0, sizeof g_obs); g_port.observer = observe; g_port.observer_ctx = &g_obs;
        (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_MAKE, 0x30u));
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        fill(&g_port);
        (void)am_input_port_push_key(&g_port, KEV(AM_KBD_EV_BREAK, 0x30u));   /* refused: recovery pending */
        ref0 = g_port.refused;
        g_obs.rearm = 1;
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(g_obs.rearm == 0 && g_port.recovering && g_port.refused == ref0 + 1u && g_port.count == AM_INPUT_PORT_CAP,
              "*** the observer, called for the recovery's BREAK, pushed 4,097 events: the queue took 4,096 (it had reopened), refused one, and the recovery is re-armed");
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(!g_port.recovering && g_port.count == 0u, "the next boundary drains them and recovers again");
        /* (b) a refused DEV_STATUS is applied at the recovery */
        am_pointing_model_init(&g_ptr); am_pointing_bind(&g_ptr, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
        g_port.ptr = &g_ptr;
        CHECK(!g_ptr.ptr_present && !g_ptr.sw_present, "the pointing model starts with no device attached");
        fill(&g_port);
        CHECK(!am_input_port_push_pointing(&g_port, PEV(AM_PTR_EV_DEV_STATUS, 0x01u)) && !am_input_port_push_pointing(&g_port, PEV(AM_PTR_EV_DEV_STATUS, 0x03u))
              && g_port.dev_pending[0] == 2u && g_port.dev_pending[1] == 4u, "DEV_STATUS 'pointing attached' and 'switch attached' refused: remembered per device");
        (void)am_input_port_boundary(&g_port, &g_m, 0, 0u);
        CHECK(g_ptr.ptr_present && g_ptr.sw_present && g_port.dev_pending[0] == 0u && g_port.dev_pending[1] == 0u, "*** both applied at the recovery");
        /* (c) a refused RESET recovered at a field-closing boundary is taken there */
        memset(&g_rst, 0, sizeof g_rst); g_port.on_machine_reset = on_reset; g_port.reset_ctx = &g_rst;
        (void)am_machine_step(&g_m);
        fill(&g_port);
        (void)am_input_port_push_reset(&g_port);
        CHECK(am_input_port_boundary(&g_port, &g_m, 1, FIELD_US) == AM_OK && g_rst.calls == 1u && g_rst.kbd_asserted && g_rst.cck == 20u && !am_kbd_reset_asserted(&g_kbd),
              "*** a refused RESET, recovered at a field-closing boundary, takes the machine reset at that same boundary");
    }

    printf("T13 the failure path: a machine whose reset fails\n");
    {
        am_status_t st;
        memset(&g_m, 0, sizeof g_m);                 /* never initialised: am_machine_reset refuses */
        am_kbd_model_init(&g_kbd);
        am_input_port_init(&g_port, &g_kbd, NULL);
        memset(&g_rst, 0, sizeof g_rst); g_port.on_machine_reset = on_reset; g_port.reset_ctx = &g_rst;
        (void)am_input_port_push_reset(&g_port);
        st = am_input_port_boundary(&g_port, &g_m, 1, FIELD_US);
        CHECK(st == AM_ERROR_NOT_INITIALIZED, "*** the port returns the machine reset's status");
        CHECK(g_rst.calls == 0u, "*** on_machine_reset (the board's gov_prime) is not called");
        CHECK(!am_kbd_reset_asserted(&g_kbd) && g_kbd.state == AM_KBD_SYNC, "*** the model is still reset: /KBRST cleared, so the line does not stay asserted");
        CHECK(am_input_port_boundary(NULL, &g_m, 1, FIELD_US) == AM_ERROR_INVALID_ARGUMENT, "a NULL port is refused");
    }

    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
