/*
 * test_usbk_wire.c - R0573 Gate 3, T-WIRE (spec revision 5, KB-14.1, KB-10.2, KB-12.8, KB-6.6): THE WIRE AGAINST THE UART PATH.
 *
 * Two worlds fed the same HID report sequences (written from the spec, scenario by scenario):
 *   REFERENCE  the RP2040's pipeline on the portable units (am_hid_report_feed -> am_kbd_mcu -> am_packetizer: the frames' golden),
 *              its bytes handed to am_input_bridge_byte DIRECTLY, behind the sinks kbd_input.c wires (R0564's filter, the port).
 *   WIRE       (macro ON) the real glue (usb_kbd.c: usbh_kbd_mount / report / unmount, the stage, the publication), the real ring and
 *              the real kbd_input_poll (kbd_input.c #included: the wire body), the real bridge, sinks, menu and port.
 *              (macro OFF) the same bytes through kbd_input_poll's UART body (uart0_getc_nb stubbed to a byte queue): the OFF compile of
 *              this file shows the reference world IS the shipped UART path.
 * Compared: the bytes of the stream; the guest's events in order (usbk_guest.h); every counter of the bridge (packets, bad_sync, bad_frame,
 * bad_version, seq_gaps, host, host_reserved, present, held[]); the port's refusals; the menu's counters; and, with the port's record sink
 * bound, the [BI] records one by one (kind, a, b, result) and their publication fold (ADR-0070 D3: the record is taken after the bridge).
 * Scripted: a drop (ring full), a gap (a frame lost), a STATUS detached (unmount) and its re-attach, the 16-byte bound with a flood
 * (wire_rd lags), poll timing chosen at random (the chunking of the stream is invisible to the guest).
 * Built -DUSBH_HOST_FAKE -DAMINDS_DISK_MENU (and -DAM_CORES_USB_KBD for the wire).
 */
#include "usb_host.h"
#include "usb_cells.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "aminds/am_input_bridge.h"
#include "aminds/am_input_record.h"
#include "usbk_guest.h"
#include "am_disk_menu.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_report.h"
#include "am_hid_mount.h"
#include "am_kbd_state.h"
#include "am_packetizer.h"

static int fails, passes;
#define CHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } else passes++; } while (0)

usb_cells_t g_usb_cells;
#ifdef AM_CORES_USB_KBD
static uint64_t g_now = 1000u;
uint32_t usbh_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbh_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint64_t usbh_hw_now(void) { return g_now; }
uint64_t usbh_hw_freq(void) { return 1000000u; }
void usbh_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbh_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbh_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }
#else
static uint8_t g_uq[1u << 22];
static uint32_t g_uq_r, g_uq_w;
int uart0_getc_nb(void) { return g_uq_r != g_uq_w ? g_uq[g_uq_r++ & ((1u << 22) - 1u)] : -1; }
#endif

#include "kbd_input.c"
#ifdef AM_CORES_USB_KBD
#include "usb_kbd.c"
#endif

/* ================= the record sink: both worlds bind the same one ================================================================ */
#define RECMAX 60000u
typedef struct {
    usbk_ev_t ev[40000]; uint32_t nev;
    am_input_record_t rec[RECMAX]; uint32_t nrec;
    uint64_t fold;
    uint32_t packets, bad_sync, bad_frame, bad_version, seq_gaps, host, host_reserved;
    uint8_t present, held[16];
    uint32_t refused, menu_opens, menu_withheld, menu_released, menu_dropped, menu_orphan, menu_state;
    uint8_t stream[1u << 19]; uint32_t nstream;      /* the bytes the bridge was fed */
} world_t;
static world_t WR, WW;                             /* reference, wire */
static world_t *g_cur;
static void rec_sink(void *ctx, const am_input_record_t *r)
{
    (void)ctx;
    if (g_cur->nrec < RECMAX) g_cur->rec[g_cur->nrec++] = *r;
    g_cur->fold = am_inrec_fold(g_cur->fold ? g_cur->fold : 0xcbf29ce484222325ull, r);
}

/* ================= the reference world: kbd_input.c's wiring, in shape (R0564's harness technique) ================================ */
static am_input_bridge_t rb;
static am_input_port_t rport;
static am_disk_menu_t rmenu;
static void r_event(void *c, am_kbd_event_t ev) { (void)c; if (!am_disk_menu_filter_key(&rmenu, &rport, ev)) return; (void)am_input_port_push_key(&rport, ev); }
static void r_reset(void *c) { (void)c; (void)am_disk_menu_reset(&rmenu, &rport); (void)am_input_port_push_reset(&rport); }
static void r_pointing(void *c, am_pointing_event_t ev) { (void)c; if (!am_disk_menu_filter_pointing(&rmenu, &rport, ev)) return; (void)am_input_port_push_pointing(&rport, ev); }
static void r_host(void *c, uint8_t fn) { (void)c; am_disk_menu_host(&rmenu, &rport, fn); }

/* the virtual keyboard MCU on the portable units: the RP2040's pipeline */
static struct { am_hid_report_t rep; am_kbd_mcu_t mcu; am_packetizer_t pk; uint8_t km[256], hm[256]; am_hid_host_sink_t hs; uint8_t buf[1u << 19]; uint32_t n; } U;
static void u_tx(void *c, uint8_t b) { (void)c; if (U.n < sizeof U.buf) U.buf[U.n++] = b; }
static void u_emit(void *c, am_kbd_out_t o) { (void)c; am_packetizer_send(&U.pk, o); }
static void u_key(void *c, uint8_t code, bool down) { (void)c; am_kbd_mcu_key(&U.mcu, code, down); }
static void u_host(void *c, uint8_t fn, bool down) { (void)c; am_kbd_mcu_host(&U.mcu, fn, down); }
static void u_init(void)
{
    memset(&U, 0, sizeof U);
    am_keymap_build(U.km, AM_KEYMAP_ISO);
    am_hostmap_build(U.hm);
    am_hid_report_init(&U.rep);
    am_kbd_mcu_init(&U.mcu, u_emit, NULL);
    am_packetizer_init(&U.pk, u_tx, NULL);
    U.hs.map = U.hm; U.hs.on_host = u_host; U.hs.ctx = NULL;
}
static void u_attach(void) { am_hid_report_init(&U.rep); am_kbd_mcu_attached(&U.mcu); }
static void u_detach(void) { am_hid_report_init(&U.rep); am_kbd_mcu_detached(&U.mcu); }
static void u_report(const uint8_t r[8]) { am_hid_report_feed(&U.rep, r, 8, U.km, u_key, NULL, &U.hs); }

/* ---- the worlds' common ends ---------------------------------------------------------------------------------------------------- */
static void world_open_ref(void)
{
    memset(&WR, 0, sizeof WR);
    g_cur = &WR;
    usbk_guest_clear();
    am_input_port_init(&rport, (am_kbd_model_t *)&WR, (am_pointing_model_t *)&WR);
    rport.record = rec_sink;
    am_input_bridge_init(&rb, r_event, r_reset, r_pointing, r_host, NULL);
    am_disk_menu_init(&rmenu);
    u_init();
}
static void ref_poll(void) { am_disk_menu_host_step(&rmenu, &rport); }
static void ref_feed(const uint8_t *b, uint32_t n)
{
    uint32_t i;
    for (i = 0u; i < n; i++) { am_input_bridge_byte(&rb, b[i]); if (g_cur->nstream < sizeof g_cur->stream) g_cur->stream[g_cur->nstream++] = b[i]; }
    ref_poll();
}
static void boundary(am_input_port_t *p) { (void)am_input_port_boundary(p, NULL, 1, 20000u); }
static void world_close(const am_input_bridge_t *b, const am_input_port_t *p, const am_disk_menu_t *m)
{
    g_cur->nev = g_gev_n > 40000u ? 40000u : g_gev_n;
    memcpy(g_cur->ev, g_gev, g_cur->nev * sizeof g_gev[0]);
    g_cur->packets = b->packets; g_cur->bad_sync = b->bad_sync; g_cur->bad_frame = b->bad_frame; g_cur->bad_version = b->bad_version;
    g_cur->seq_gaps = b->seq_gaps; g_cur->host = b->host; g_cur->host_reserved = b->host_reserved; g_cur->present = b->present;
    memcpy(g_cur->held, b->held, 16);
    g_cur->refused = p->refused;
    g_cur->menu_opens = m->opens; g_cur->menu_withheld = m->withheld; g_cur->menu_released = m->released; g_cur->menu_dropped = m->dropped;
    g_cur->menu_orphan = m->orphan; g_cur->menu_state = m->state;
}

/* ---- the wire world ------------------------------------------------------------------------------------------------------------- */
static uint8_t g_fed[1u << 19];
static uint32_t g_fed_n;
static void world_open_wire(void)
{
    memset(&WW, 0, sizeof WW);
    g_cur = &WW;
    usbk_guest_clear();
    memset(&g_usb_cells, 0, sizeof g_usb_cells);
#ifdef AM_CORES_USB_KBD
    memset(&usbh_state, 0, sizeof usbh_state);
    usbh_state.cells = &g_usb_cells;
    usbh_state.freq = 1000000u;
    usbh_state.t0 = g_now;
    am_keymap_build(g_usb_cells.kbt.keymap, AM_KEYMAP_ISO);        /* core 0's part of the boot (KB-10.1) */
    am_hostmap_build(g_usb_cells.kbt.hostmap);
    g_usb_cells.kbt.form = (uint32_t)AM_KEYMAP_ISO;
    g_usb_cells.kbt.magic = USB_KBT_MAGIC;
    usbh_kbd_init();
    usbh_state.s[0].used = 1u; usbh_state.s[0].p[0].dci = 3u; usbh_state.s[0].p[0].hid = 1u; usbh_state.s[0].p[0].kbd = 1u;
    usbh_state.s[1].used = 1u; usbh_state.s[1].p[0].dci = 3u; usbh_state.s[1].p[0].hid = 1u; usbh_state.s[1].p[0].kbd = 1u;
    g_wire_rd = 0u;
#else
    g_uq_r = g_uq_w = 0u;
    u_init();
#endif
    kbd_input_init((am_kbd_model_t *)&WW);
    kbd_input_bind_pointing((am_pointing_model_t *)&WW);
    kbd_input_port()->record = rec_sink;
    kbd_input_port()->record_ctx = NULL;
    g_fed_n = 0u;
}
/* the stream's bytes as the wire world's consumer saw them: the ring's data, copied at each poll (the same bytes the bridge gets) */
static uint32_t wpoll(void)
{
#ifdef AM_CORES_USB_KBD
    uint32_t r = g_usb_cells.kbr.rd, w = g_usb_cells.kbw.wr, n = w - r, i;
    if (n > 16u) n = 16u;
    for (i = 0u; i < n; i++) if (g_fed_n < sizeof g_fed) g_fed[g_fed_n++] = g_usb_cells.kbw.data[(r + i) & 511u];
#else
    uint32_t i, n = g_uq_w - g_uq_r;
    for (i = 0u; i < n; i++) if (g_fed_n < sizeof g_fed) g_fed[g_fed_n++] = g_uq[(g_uq_r + i) & ((1u << 22) - 1u)];
#endif
    kbd_input_poll();
    return n;
}
static void wdrain(void) { int k; for (k = 0; k < 100000 && wpoll() != 0u; k++) { } }

/* one HID report into the wire world: ON: the real glue; OFF: the units' frames into the UART's queue */
static void w_report(const uint8_t r[8])
{
#ifdef AM_CORES_USB_KBD
    uint32_t i;
    for (i = 0u; i < 8u; i++) ((volatile uint8_t *)usbh_pg(USBH_PG_SLOT0 + 0u * USBH_SLOT_PAGES + USBH_SPG_BUF))[USBH_BUF_RING(0u) + i] = r[i];
    usbh_kbd_report(0u, 0u, 8u);
#else
    uint32_t b0 = U.n, i;
    u_report(r);
    for (i = b0; i < U.n; i++) g_uq[g_uq_w++ & ((1u << 22) - 1u)] = U.buf[i];
#endif
}
static void w_mount(void)
{
#ifdef AM_CORES_USB_KBD
    usbh_kbd_mount(0u, 0u);
#else
    uint32_t b0 = U.n, i;
    u_attach();
    for (i = b0; i < U.n; i++) g_uq[g_uq_w++ & ((1u << 22) - 1u)] = U.buf[i];
#endif
}
static void w_unmount(void)
{
#ifdef AM_CORES_USB_KBD
    usbh_kbd_unmount(0u, 0u);
#else
    uint32_t b0 = U.n, i;
    u_detach();
    for (i = b0; i < U.n; i++) g_uq[g_uq_w++ & ((1u << 22) - 1u)] = U.buf[i];
#endif
}
static void w_loseseq(void)                 /* one SEQ spent on a frame that never reaches the wire (a lost packet) */
{
#ifdef AM_CORES_USB_KBD
    K.pk.seq = (uint8_t)(K.pk.seq + 1u);
#else
    U.pk.seq = (uint8_t)(U.pk.seq + 1u);
#endif
}

/* ================= the scenarios ============================================================================================================= */
enum { O_REPORT, O_MOUNT, O_UNMOUNT, O_LOSE, O_BOUNDARY, O_POLL, O_END };
typedef struct { int op; uint8_t r[8]; } step_t;
#define REP(m, a, b, c, d, e, f) { O_REPORT, { (m), 0, (a), (b), (c), (d), (e), (f) } }
#define NOP(o) { (o), { 0, 0, 0, 0, 0, 0, 0, 0 } }
#define H_A 0x04u
#define H_B 0x05u
#define H_C 0x06u
#define H_F12 0x45u
#define H_CAPS 0x39u
#define H_APP 0x65u

static const step_t sc_abc[] = { NOP(O_MOUNT), REP(0, H_A, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY),
    REP(0, H_B, H_C, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_END) };
static const step_t sc_shift[] = { NOP(O_MOUNT), REP(0x02, 0, 0, 0, 0, 0, 0), REP(0x02, H_A, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0x02, 0, 0, 0, 0, 0, 0),
    REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0x22, H_B, 0, 0, 0, 0, 0), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_END) };
static const step_t sc_caps[] = { NOP(O_MOUNT), REP(0, H_CAPS, 0, 0, 0, 0, 0), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, H_CAPS, 0, 0, 0, 0, 0),
    REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, H_CAPS, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_END) };
static const step_t sc_f12[] = { NOP(O_MOUNT), REP(0, H_A, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, H_A, H_F12, 0, 0, 0, 0), NOP(O_BOUNDARY),
    REP(0, H_A, 0, 0, 0, 0, 0), REP(0, H_A, H_B, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, 0, 0, 0, 0, 0, 0), REP(0, H_F12, 0, 0, 0, 0, 0), NOP(O_BOUNDARY),
    REP(0, 0, 0, 0, 0, 0, 0), REP(0, H_C, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_END) };
static const step_t sc_reset[] = { NOP(O_MOUNT), REP(0x01, 0, 0, 0, 0, 0, 0), REP(0x09, 0, 0, 0, 0, 0, 0), REP(0x09, H_APP, 0, 0, 0, 0, 0), NOP(O_BOUNDARY),
    REP(0x09, 0, 0, 0, 0, 0, 0), REP(0x01, 0, 0, 0, 0, 0, 0), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY),
    REP(0x09, H_APP, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_END) };
static const step_t sc_roll[] = { NOP(O_MOUNT), REP(0, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09), NOP(O_BOUNDARY), REP(0, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01),
    NOP(O_BOUNDARY), REP(0, 0x04, 0x05, 0, 0, 0, 0), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_END) };
static const step_t sc_unmount[] = { NOP(O_MOUNT), REP(0, H_A, H_B, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_UNMOUNT), NOP(O_BOUNDARY), NOP(O_MOUNT),
    REP(0, H_A, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_END) };
static const step_t sc_lose[] = { NOP(O_MOUNT), REP(0, H_A, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_LOSE), REP(0, H_A, H_B, 0, 0, 0, 0), NOP(O_BOUNDARY),
    REP(0, H_B, 0, 0, 0, 0, 0), REP(0, 0, 0, 0, 0, 0, 0), NOP(O_BOUNDARY), NOP(O_END) };

typedef struct { const char *name; const step_t *s; } scen_t;
static const scen_t SC[] = { { "abc", sc_abc }, { "shift", sc_shift }, { "caps", sc_caps }, { "f12_menu", sc_f12 }, { "reset_combo", sc_reset },
                             { "rollover", sc_roll }, { "unmount_remount", sc_unmount }, { "lost_frame", sc_lose } };

/* run one scenario through BOTH worlds and compare; optional: poll chunking at random (seed != 0) */
static void world_compare(const char *name, const world_t *a, const world_t *b)
{
    uint32_t i, bad = 0u;
    CHECK(a->nstream == g_fed_n && memcmp(a->stream, g_fed, a->nstream) == 0, "%s: the byte stream is the units' golden (%u bytes vs %u)", name, a->nstream, g_fed_n);
    CHECK(a->nev == b->nev && memcmp(a->ev, b->ev, a->nev * sizeof a->ev[0]) == 0, "%s: the guest's events are identical (%u vs %u)", name, a->nev, b->nev);
    if (a->nev != b->nev || memcmp(a->ev, b->ev, a->nev * sizeof a->ev[0]) != 0)
        for (i = 0u; i < a->nev && i < b->nev && bad < 3u; i++)
            if (memcmp(&a->ev[i], &b->ev[i], sizeof a->ev[0]) != 0) { printf("    first difference at event %u: ref %u/%u/%u wire %u/%u/%u\n", i, a->ev[i].fam, a->ev[i].kind, a->ev[i].arg, b->ev[i].fam, b->ev[i].kind, b->ev[i].arg); bad++; }
    CHECK(a->packets == b->packets && a->bad_sync == b->bad_sync && a->bad_frame == b->bad_frame && a->bad_version == b->bad_version
          && a->seq_gaps == b->seq_gaps && a->host == b->host && a->host_reserved == b->host_reserved && a->present == b->present
          && memcmp(a->held, b->held, 16) == 0, "%s: the bridge's counters are identical (packets %u/%u gaps %u/%u host %u/%u)", name, a->packets, b->packets, a->seq_gaps, b->seq_gaps, a->host, b->host);
    CHECK(a->refused == b->refused && a->menu_opens == b->menu_opens && a->menu_withheld == b->menu_withheld && a->menu_released == b->menu_released
          && a->menu_dropped == b->menu_dropped && a->menu_orphan == b->menu_orphan && a->menu_state == b->menu_state, "%s: the port's and the menu's counters are identical", name);
    CHECK(a->nrec == b->nrec && memcmp(a->rec, b->rec, a->nrec * sizeof a->rec[0]) == 0 && a->fold == b->fold, "%s: the [BI] records are identical (%u records, fold %016llx)", name, a->nrec, (unsigned long long)a->fold);
}

static uint32_t g_rng = 1u;
static uint32_t rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }

/* the same step list in both worlds; the wire world's polls are at random if `chunky` */
static void run_world_pair(const char *name, const step_t *s, int chunky, int check)
{
    uint32_t i;
    static uint8_t mark[1];
    (void)mark;
    /* REFERENCE */
    world_open_ref();
    for (i = 0u; s[i].op != O_END; i++) {
        uint32_t b0 = U.n;
        switch (s[i].op) {
        case O_MOUNT: u_attach(); break;
        case O_UNMOUNT: u_detach(); break;
        case O_LOSE: U.pk.seq = (uint8_t)(U.pk.seq + 1u); break;
        case O_REPORT: u_report(s[i].r); break;
        case O_BOUNDARY: boundary(&rport); break;
        default: break;
        }
        if (U.n != b0) { ref_feed(U.buf + b0, U.n - b0); }
    }
    boundary(&rport);
    world_close(&rb, &rport, &rmenu);
    /* WIRE */
    world_open_wire();
    for (i = 0u; s[i].op != O_END; i++) {
        switch (s[i].op) {
        case O_MOUNT: w_mount(); break;
        case O_UNMOUNT: w_unmount(); break;
        case O_LOSE: w_loseseq(); break;
        case O_REPORT:
#ifdef AM_CORES_USB_KBD
            while (USB_KBW_N - (g_usb_cells.kbw.wr - g_usb_cells.kbr.rd) < 100u) (void)wpoll();   /* KB-6.9: the pipe is armed only with 100 bytes of room: the report waits */
#endif
            w_report(s[i].r); break;
        case O_BOUNDARY: wdrain(); boundary(kbd_input_port()); break;
        default: break;
        }
        if (chunky && (rnd() & 1u)) (void)wpoll();           /* the consumer may run at any time between the producer's steps */
    }
    wdrain();
    boundary(kbd_input_port());
    world_close(kbd_input_bridge(), kbd_input_port(), kbd_input_disk_menu());
    if (check) world_compare(name, &WR, &WW);
}

/* ================= a recorded golden: the frames of a scripted HID sequence, typed ================================================== */
static void golden(void)
{
    /* mount, 'a' down, 'a' up: KB-6.3 (STATUS attached first), the ISO table's a -> $20, seq 0, 1, 2; chk = xor of the first four */
    static const uint8_t want[] = { 0xA1, 0x00, 0x04, 0x01, 0xA4,      /* STATUS attached */
                                    0xA1, 0x01, 0x01, 0x20, 0x81,      /* MAKE $20 */
                                    0xA1, 0x02, 0x02, 0x20, 0x81 };    /* BREAK $20 */
    world_open_ref();
    u_attach();
    { uint8_t r1[8] = { 0, 0, H_A, 0, 0, 0, 0, 0 }, r2[8] = { 0 }; u_report(r1); u_report(r2); }
    CHECK(U.n == sizeof want && memcmp(U.buf, want, sizeof want) == 0, "the units' frames for mount, 'a' down, 'a' up are the typed golden (%u bytes)", U.n);
    world_open_wire();
    w_mount();
    { uint8_t r1[8] = { 0, 0, H_A, 0, 0, 0, 0, 0 }, r2[8] = { 0 }; w_report(r1); w_report(r2); }
    wdrain();
    CHECK(g_fed_n == sizeof want && memcmp(g_fed, want, sizeof want) == 0, "the bytes that cross the wire for the same sequence are the same golden (%u bytes)", g_fed_n);
    boundary(kbd_input_port());
    CHECK(g_gev_n == 3u && g_gev[0].fam == 1u && g_gev[0].kind == AM_KBD_EV_STATUS && g_gev[0].arg == 1u
          && g_gev[1].kind == AM_KBD_EV_MAKE && g_gev[1].arg == 0x20u && g_gev[2].kind == AM_KBD_EV_BREAK && g_gev[2].arg == 0x20u,
          "the guest sees STATUS attached, MAKE $20, BREAK $20 (%u events)", g_gev_n);
    CHECK(kbd_input_bridge()->packets == 3u && kbd_input_bridge()->bad_frame == 0u && kbd_input_bridge()->seq_gaps == 0u && kbd_input_bridge()->present,
          "bridge: 3 packets, no bad frame, no gap, keyboard present");
}

/* ================= a drop, scripted ================================================================================================= */
#ifdef AM_CORES_USB_KBD
static void drop_case(void)
{
    uint8_t held[8] = { 0, 0, H_A, 0, 0, 0, 0, 0 };
    uint32_t i, drops_before;
    const am_input_bridge_t *br;
    uint8_t guest_down[128];

    /* the physical state: 'a' held for the whole run; the other modifier toggles make frames; the consumer is silent until the ring is full */
    world_open_wire();
    w_mount();
    w_report(held);
    CHECK(g_usb_cells.kbw.wr == 10u, "mount + press: 2 frames (10 bytes)");
    for (i = 0u; g_usb_cells.kbw.wr - g_usb_cells.kbr.rd + 100u <= 512u + 100u && i < 400u; i++) {     /* toggle left shift with 'a' held: 1 frame a report */
        uint8_t r[8] = { (uint8_t)((i & 1u) ? 0x02u : 0x00u), 0, H_A, 0, 0, 0, 0, 0 };
        uint32_t d0 = K.kb[KB_DROP];
        w_report(r);
        if (K.kb[KB_DROP] != d0) break;
    }
    drops_before = K.kb[KB_DROP];
    CHECK(drops_before >= 1u, "a group was DROPPED when the ring filled (kb_drop %u)", drops_before);
    CHECK(K.rep.have_previous == false, "the unit's previous report was forgotten with the drop (KB-6.6)");
    CHECK(g_usb_cells.kbw.wr - g_usb_cells.kbr.rd <= 512u, "the ring never holds more than 512 bytes");
    /* the consumer wakes up: it drains everything; then the keyboard sends a report with 'a' STILL held */
    wdrain();
    boundary(kbd_input_port());
    {   /* what the guest holds now (replayed from the log): the drop was a gap for the bridge only at the NEXT packet */
        uint32_t n0 = g_gev_n;
        uint8_t r[8] = { 0, 0, H_A, 0, 0, 0, 0, 0 };
        w_report(r);
        wdrain();
        boundary(kbd_input_port());
        br = kbd_input_bridge();
        CHECK(br->seq_gaps >= 1u, "the dropped group is a SEQ gap for the bridge (seq_gaps %u)", br->seq_gaps);
        CHECK(g_gev_n > n0, "the report after the drop produced events (the release-all, then a MAKE for the key still held)");
        memset(guest_down, 0, sizeof guest_down);
        for (i = 0u; i < g_gev_n; i++) {
            if (g_gev[i].fam != 1u) continue;
            if (g_gev[i].kind == AM_KBD_EV_MAKE) guest_down[g_gev[i].arg & 0x7Fu] = 1u;
            if (g_gev[i].kind == AM_KBD_EV_BREAK) guest_down[g_gev[i].arg & 0x7Fu] = 0u;
        }
        CHECK(guest_down[0x20] == 1u, "after the resync the guest holds $20, as the physical keyboard does (not a stuck BREAK, not a lost key)");
        CHECK(kbd_input_bridge()->bad_frame == 0u && kbd_input_bridge()->bad_sync == 0u, "no bad frame, no bad sync: the drop cut no frame");
        /* the drop and its resync, key released: the guest ends with nothing held */
        { uint8_t z[8] = { 0 }; w_report(z); wdrain(); boundary(kbd_input_port()); }
        memset(guest_down, 0, sizeof guest_down);
        for (i = 0u; i < g_gev_n; i++) {
            if (g_gev[i].fam != 1u) continue;
            if (g_gev[i].kind == AM_KBD_EV_MAKE) guest_down[g_gev[i].arg & 0x7Fu] = 1u;
            if (g_gev[i].kind == AM_KBD_EV_BREAK) guest_down[g_gev[i].arg & 0x7Fu] = 0u;
        }
        for (i = 0u; i < 128u; i++) if (guest_down[i]) break;
        CHECK(i == 128u, "after the release no key is left down in the guest");
    }
    /* and the same bytes through the UART-style direct path give the same events: compare with the published stream fed directly */
    {
        static world_t keep;
        uint32_t k;
        world_close(kbd_input_bridge(), kbd_input_port(), kbd_input_disk_menu());
        keep = WW;
        world_open_ref();
        ref_feed(g_fed, g_fed_n < sizeof g_fed ? g_fed_n : sizeof g_fed);
        boundary(&rport);
        world_close(&rb, &rport, &rmenu);
        CHECK(WR.nev == keep.nev && memcmp(WR.ev, keep.ev, keep.nev * sizeof keep.ev[0]) == 0 && WR.seq_gaps == keep.seq_gaps && WR.packets == keep.packets,
              "the drop case: the bytes the consumer got, fed straight to am_input_bridge_byte, give the same events and counters (%u packets, %u gaps)", WR.packets, WR.seq_gaps);
        (void)k;
    }
}

/* the 16-byte bound with a flood, at the bridge: wire_rd lags wr, each call hands the bridge at most 16 bytes, the guest cannot tell */
static void flood_case(void)
{
    uint32_t i, calls = 0u, maxd = 0u, d;
    uint8_t r1[8] = { 0, 0, H_A, H_B, H_C, 0, 0, 0 };
    uint8_t r0[8] = { 0 };

    world_open_wire();
    w_mount();
    for (i = 0u; i < 12u; i++) {                          /* 12 reports: 3 presses, 3 releases... a few hundred bytes with the consumer silent */
        w_report(i & 1u ? r0 : r1);
    }
    CHECK(g_usb_cells.kbw.wr - g_usb_cells.kbr.rd > 16u * 3u, "the flood: wire_rd lags wr by %u bytes", g_usb_cells.kbw.wr - g_usb_cells.kbr.rd);
    while ((d = wpoll()) != 0u) { calls++; if (d > maxd) maxd = d; }
    CHECK(maxd == 16u && calls >= 4u, "every call handed the bridge at most 16 bytes (max %u, %u calls)", maxd, calls);
    boundary(kbd_input_port());
    {
        static world_t keep;
        world_close(kbd_input_bridge(), kbd_input_port(), kbd_input_disk_menu());
        keep = WW;
        world_open_ref();
        ref_feed(g_fed, g_fed_n);
        boundary(&rport);
        world_close(&rb, &rport, &rmenu);
        CHECK(WR.nev == keep.nev && memcmp(WR.ev, keep.ev, keep.nev * sizeof keep.ev[0]) == 0 && WR.packets == keep.packets && WR.bad_frame == 0u && keep.bad_frame == 0u,
              "the flood fed in 16-byte calls gives the events of the whole stream fed at once (%u events, %u packets)", WR.nev, WR.packets);
    }
}
#endif

int main(void)
{
    unsigned s;
    uint32_t seed;
    int f0;

    printf("=== R0573 T-WIRE: the wire against the UART path (reference: units + am_input_bridge_byte direct) ===\n");
    f0 = fails;
    golden();
    printf("  [%s] the frames of a scripted HID sequence are the typed golden, on the units and across the wire\n", fails > f0 ? "FAIL" : "PASS");
    for (s = 0u; s < sizeof SC / sizeof SC[0]; s++) {
        f0 = fails;
        run_world_pair(SC[s].name, SC[s].s, 0, 1);
        printf("  [%s] scenario %s: identical bytes, events, counters, records\n", fails > f0 ? "FAIL" : "PASS", SC[s].name);
    }
    /* the worked scenario's guest events typed: 'abc' (a = $20, b = $35, c = $33), after the STATUS attached */
    f0 = fails;
    run_world_pair("abc", sc_abc, 0, 0);
    CHECK(WW.nev == 7u && WW.ev[0].kind == AM_KBD_EV_STATUS && WW.ev[1].kind == AM_KBD_EV_MAKE && WW.ev[1].arg == 0x20u && WW.ev[2].kind == AM_KBD_EV_BREAK && WW.ev[2].arg == 0x20u
          && WW.ev[3].kind == AM_KBD_EV_MAKE && WW.ev[3].arg == 0x35u && WW.ev[4].kind == AM_KBD_EV_MAKE && WW.ev[4].arg == 0x33u
          && WW.ev[5].kind == AM_KBD_EV_BREAK && WW.ev[5].arg == 0x35u && WW.ev[6].kind == AM_KBD_EV_BREAK && WW.ev[6].arg == 0x33u,
          "scenario abc: the guest's events typed (STATUS, MAKE a, BREAK a, MAKE b, MAKE c, BREAK b, BREAK c; got %u events)", WW.nev);
    printf("  [%s] the typed events of 'abc'\n", fails > f0 ? "FAIL" : "PASS");
    /* the scripted unmount: STATUS detached, with the release-all of the held keys before it */
    f0 = fails;
    run_world_pair("unmount", sc_unmount, 0, 0);
    {
        uint32_t i, k = 0u, st_det = 0u, brk_before = 0u;
        for (i = 0u; i < WW.nev; i++) {
            if (WW.ev[i].fam == 1u && WW.ev[i].kind == AM_KBD_EV_STATUS && WW.ev[i].arg == 0u) { st_det = 1u; k = i; }
        }
        if (st_det) for (i = 0u; i < k; i++) if (WW.ev[i].kind == AM_KBD_EV_BREAK) brk_before++;
        CHECK(st_det == 1u && brk_before >= 2u, "a STATUS detached reached the guest after the BREAKs of the keys held (2 keys: %u BREAKs before it)", brk_before);
        CHECK(WR.present == WW.present && WW.present == 1u, "the re-mount makes the keyboard present again");
    }
    printf("  [%s] STATUS detached scripted (unmount with two keys held)\n", fails > f0 ? "FAIL" : "PASS");
    /* random reports, random poll timing */
    f0 = fails;
    {
        uint32_t bad = 0u, nsc = 0u;
        for (seed = 1u; seed <= 150u; seed++) {
            static step_t rs[2000];
            uint32_t i, n = 0u, j;
            const world_t *wa, *wb;
            int ok, mounted;
            g_rng = seed * 2246822519u + 7u;
            rs[n].op = O_MOUNT; n++;
            mounted = 1;
            for (i = 0u; i < 300u; i++) {
                uint32_t r = rnd() % 100u;
                step_t st; memset(&st, 0, sizeof st);
                if (!mounted) { st.op = O_MOUNT; mounted = 1; }                  /* mount and unmount alternate (one interface: KB-6.3, KB-6.11) */
                else if (r < 82u) {
                    st.op = O_REPORT;
                    st.r[0] = (rnd() % 4u == 0u) ? (uint8_t)rnd() : 0u;
                    for (j = 0u; j < 6u; j++) if (rnd() % 3u == 0u) st.r[2u + j] = (uint8_t)(rnd() % 4u == 0u ? 0x39u + rnd() % 40u : 0x04u + rnd() % 30u);
                    if (rnd() % 60u == 0u) { st.r[2] = st.r[3] = st.r[4] = st.r[5] = st.r[6] = st.r[7] = 0x01u; }
                    if (rnd() % 50u == 0u) st.r[2] = H_F12;
                } else if (r < 90u) st.op = O_BOUNDARY;
                else if (r < 94u) { st.op = O_UNMOUNT; mounted = 0; }
                else st.op = O_LOSE;
                rs[n++] = st;
            }
            rs[n++].op = O_END;
            run_world_pair("random", rs, 1, 0);
            wa = &WR; wb = &WW;
            ok = wa->nev == wb->nev && memcmp(wa->ev, wb->ev, wa->nev * sizeof wa->ev[0]) == 0 && wa->packets == wb->packets && wa->seq_gaps == wb->seq_gaps
                 && wa->bad_frame == wb->bad_frame && wa->bad_sync == wb->bad_sync && wa->host == wb->host && memcmp(wa->held, wb->held, 16) == 0 && wa->present == wb->present
                 && wa->nrec == wb->nrec && memcmp(wa->rec, wb->rec, wa->nrec * sizeof wa->rec[0]) == 0 && wa->fold == wb->fold
                 && wa->nstream == g_fed_n && memcmp(wa->stream, g_fed, g_fed_n) == 0
                 && wa->menu_opens == wb->menu_opens && wa->menu_withheld == wb->menu_withheld && wa->menu_state == wb->menu_state && wa->refused == wb->refused;
            if (!ok) { bad++; if (bad < 4u) printf("    seed %u differs (events %u/%u, packets %u/%u, stream %u/%u)\n", seed, wa->nev, wb->nev, wa->packets, wb->packets, wa->nstream, g_fed_n); }
            nsc += wa->packets;
        }
        CHECK(bad == 0u, "150 random HID sequences (300 steps each, random poll timing, lost frames, unmounts, F12): %u differ; %u packets in all", bad, nsc);
    }
    printf("  [%s] random scripted sequences: the chunking of the stream is invisible\n", fails > f0 ? "FAIL" : "PASS");
#ifdef AM_CORES_USB_KBD
    f0 = fails; drop_case();
    printf("  [%s] a drop: the group is whole or absent, the bridge sees a gap, the guest resyncs\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; flood_case();
    printf("  [%s] the flood: at most 16 bytes a call, the guest cannot tell\n", fails > f0 ? "FAIL" : "PASS");
#endif
    printf("T-WIRE: %d checks, %d PASS, %d FAIL\n[%s] T-WIRE\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
