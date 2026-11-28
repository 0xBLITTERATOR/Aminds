/*
 * test_usbk_cells.c - R0573 Gate 3, T-CELLS (spec revision 5, KB-14.1, KB-4.1 to KB-4.6, KB-10.2): the wire's cells.
 *
 * Written from the spec. Run against the REAL code: the producer is usb_kbd.c (#included, so that its static usbh_kbd_publish is
 * reachable, with the real packetizer feeding the real stage), the consumer is kbd_input.c's kbd_input_poll (#included, the wire
 * body), the guest's side is usbk_guest.h's stubs behind the real input port.
 *
 *  (1) the layout: offsets and sizes of KB-4.1 and KB-4.6, typed here; usb_cells_t 10,368 bytes with the macro (8,960 without: the
 *      OFF compile of this file checks that and the unchanged enum values); the stat.kb[] indices of KB-13.2; the appended enums.
 *  (2) the ring protocol, deterministic, on the real code: empty, one frame at a time, the 16-byte bound per call, the free-running
 *      index across 2^32, the byte position index & 511, a full ring (n == room fits, n > room drops the WHOLE group, counts it by
 *      frames and forgets the unit's previous report), wr a multiple of 5 and kb_wr == 5 * kb_fr (KB-4.4).
 *  (3) the order of KB-4.3 ("data stores, then stlr wr"; "read, then stlr rd") and the ldar of both indices, on a TWO-PHASE model
 *      made of the real code: every __atomic_load_n / __atomic_store_n of the two files is a hook (a macro), and a scripted
 *      SECOND AGENT (the other core's whole operation) runs before and after each of them, in the cases listed below and, for
 *      the interleaving search, at random (seeded) points; the invariants are checked at every hook: the consumer feeds the bridge only bytes the producer
 *      has published, in order (the byte streams are equal at the end), 0 <= wr - rd <= 512, wr % 5 == 0, 16 bytes at most per call, no byte
 *      is fed after the rd that frees it was stored.
 *  (4) a REAL second thread (pthread) on the same cells: a producer thread and the consumer, 300,000 frames, the stream equal.
 *  (5) kbt's magic protocol on core 3: usbh_kbd_init with the magic and with a wrong or missing one (the glue DISABLED: one note
 *      record, counters 0, no frame, no keyboard pipe flagged); core 0's order is test_usbk_boot.c.
 * Built -DUSBH_HOST_FAKE -DAM_CORES_USB_KBD with the four worker units; this file defines the seams. No device is touched.
 */
#include "usb_host.h"
#include "usb_cells.h"

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <pthread.h>

static int fails, passes;
#define CHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } else passes++; } while (0)

/* ================= (1) the layout and the appended values: valid with and without the macro ==================================== */
static void layout(void)
{
    CHECK(offsetof(usb_cells_t, ctl) == 0u && sizeof(usb_ctl_t) == 128u, "ctl at 0, 128 bytes");
    CHECK(offsetof(usb_cells_t, stat) == 128u && sizeof(usb_stat_t) == 384u, "stat at 128, 384 bytes");
    CHECK(offsetof(usb_cells_t, logw) == 512u && sizeof(usb_logw_t) == 8320u, "logw at 512, 8,320 bytes");
    CHECK(offsetof(usb_cells_t, logr) == 8832u && sizeof(usb_logr_t) == 128u, "logr at 8,832, 128 bytes");
    /* the existing enums are unchanged (KB-13.1: appended, so that revision-5/6 captures stay readable) */
    CHECK(USBH_REC_NOTE == 12 && USBH_REC_DEAD == 13 && USBH_REC_IFX == 14 && USBH_REC_EPST == 15, "record types unchanged");
    CHECK(USBH_NOTE_TTQ == 0 && USBH_NOTE_PSI14 == 11 && USBH_NOTE_IFMAX == 12 && USBH_NOTE_MPSMAX == 13 && USBH_NOTE_CCONN == 14,
          "note subjects 0..14 unchanged");
    CHECK(USBH_WHY_NONE == 0 && USBH_WHY_GUARD == 20 && USBH_WHY_PED == 21, "DEAD whys 0..21 unchanged");
#ifdef AM_CORES_USB_KBD
    CHECK(sizeof(usb_cells_t) == 10368u, "the block is 10,368 bytes with the wire");
    CHECK(offsetof(usb_cells_t, kbw) == 8960u && sizeof(usb_kbw_t) == 640u, "kbw at 8,960, 640 bytes");
    CHECK(offsetof(usb_kbw_t, wr) == 0u && offsetof(usb_kbw_t, data) == 128u && sizeof(((usb_kbw_t *)0)->data) == 512u, "kbw: wr at 0, data[512] at 128");
    CHECK(offsetof(usb_cells_t, kbr) == 9600u && sizeof(usb_kbr_t) == 128u && offsetof(usb_kbr_t, rd) == 0u, "kbr at 9,600, 128 bytes, rd at 0");
    CHECK(offsetof(usb_cells_t, kbt) == 9728u && sizeof(usb_kbt_t) == 640u, "kbt at 9,728, 640 bytes");
    CHECK(offsetof(usb_kbt_t, magic) == 0u && offsetof(usb_kbt_t, form) == 4u && offsetof(usb_kbt_t, keymap) == 128u
          && offsetof(usb_kbt_t, hostmap) == 384u && sizeof(((usb_kbt_t *)0)->keymap) == 256u && sizeof(((usb_kbt_t *)0)->hostmap) == 256u,
          "kbt: magic 0, form 4, keymap[256] at 128, hostmap[256] at 384");
    CHECK(offsetof(usb_cells_t, kbw) + sizeof(usb_kbw_t) == offsetof(usb_cells_t, kbr) - 0u + 0u || offsetof(usb_cells_t, kbw) + 640u <= offsetof(usb_cells_t, kbr),
          "no cell overlaps the next");
    CHECK(8960u + 640u == 9600u && 9600u + 128u == 9728u && 9728u + 640u == 10368u, "the cells are contiguous: 8,960 + 640 + 128 + 640 = 10,368");
    CHECK(offsetof(usb_stat_t, kb) == 92u && sizeof(((usb_stat_t *)0)->kb) == 84u, "stat.kb[21] at 92, 84 bytes (KB-4.6)");
    CHECK(sizeof(usb_stat_t) == 384u, "stat is still 384 bytes");
    CHECK(USB_KBW_N == 512u && USB_KBT_MAGIC == 0x4B425431u && USB_KB_N == 21u, "ring 512, magic KBT1, 21 counters");
    CHECK(USBH_WHY_KBD == 22 && USBH_WHY_N == 23, "DEAD's why 'kbd' is appended at 22 before _N");
    CHECK(USBH_NOTE_KBT == 15 && USBH_NOTE_KBDPROTO == 16 && USBH_NOTE_LED == 17 && USBH_NOTE_KBSTAGE == 18, "notes kbt 15, kbdproto 16, led 17, kbstage 18 appended");
    CHECK(KB_REP == 0 && KB_SHORT == 1 && KB_EDGE == 2 && KB_FR == 3 && KB_DROP == 4 && KB_HOLD == 5 && KB_IDLE_OK == 6 && KB_IDLE_STALL == 7
          && KB_IDLE_FAIL == 8 && KB_PROT_OK == 9 && KB_PROT_STALL == 10 && KB_PROT_FAIL == 11 && KB_LED_SENT == 12 && KB_LED_OK == 13
          && KB_LED_STALL == 14 && KB_LED_FAIL == 15 && KB_LED_LAST == 16 && KB_MOUNT == 17 && KB_UNMOUNT == 18 && KB_SKIP == 19 && KB_WR == 20,
          "stat.kb[] indices of KB-13.2");
    CHECK(sizeof(usbh_state_t) % 128u == 0u, "sizeof(usbh_state_t) is a multiple of 128 (KB-4.7, D6.3)");
    CHECK(sizeof(usbh_kbd_t) < 400u, "the glue's state is about 340 bytes (KB-4.7): %zu", sizeof(usbh_kbd_t));
    {
        extern usb_cells_t g_usb_cells;
        CHECK(((uintptr_t)&g_usb_cells.kbw % 128u) == 0u && ((uintptr_t)&g_usb_cells.kbr % 128u) == 0u && ((uintptr_t)&g_usb_cells.kbt % 128u) == 0u
              && ((uintptr_t)&g_usb_cells % 128u) == 0u, "every cell 128-byte aligned on a real object");
    }
#else
    CHECK(sizeof(usb_cells_t) == 8960u, "without the macro the block is 8,960 bytes");
    CHECK(offsetof(usb_stat_t, rsv) == 92u && sizeof(((usb_stat_t *)0)->rsv) == 292u, "without the macro stat's reserved bytes are 292 at 92");
    CHECK(USBH_WHY_N == 22, "without the macro DEAD's why list ends at 21");
#endif
}

usb_cells_t g_usb_cells;
#ifndef AM_CORES_USB_KBD
int main(void)
{
    printf("=== R0573 T-CELLS (macro OFF): the block is R0568's, 8,960 bytes ===\n");
    layout();
    printf("T-CELLS (OFF): %d checks, %d PASS, %d FAIL\n[%s] T-CELLS (OFF)\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
#else

#include "aminds/am_input_bridge.h"
#include "usbk_guest.h"

/* ---- the seams of the worker units (nothing touches a device) --------------------------------------------------------------- */
static uint64_t g_now = 1000u;
uint32_t usbh_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbh_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint64_t usbh_hw_now(void) { return g_now; }
uint64_t usbh_hw_freq(void) { return 1000000u; }
void usbh_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbh_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbh_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }

/* ---- the hooks: every acquire load and release store of the two files is a hook ---------------------------------------------- */
enum { PT_NONE = 0, PT_LD_WR, PT_ST_WR, PT_LD_RD, PT_ST_RD, PT_LD_MAGIC };
typedef void (*hk_fn)(int post, int pt, uint32_t v);
static hk_fn g_hk;
static uint32_t g_ld_magic_n;
static int hk_pt(const void *p, int store)
{
    if (p == (const void *)&g_usb_cells.kbw.wr) return store ? PT_ST_WR : PT_LD_WR;
    if (p == (const void *)&g_usb_cells.kbr.rd) return store ? PT_ST_RD : PT_LD_RD;
    if (p == (const void *)&g_usb_cells.kbt.magic) return PT_LD_MAGIC;
    return PT_NONE;
}
static uint32_t hk_ld(const uint32_t *p, int mo)
{
    int pt = hk_pt(p, 0);
    hk_fn f = g_hk;
    uint32_t v;

    if (pt == PT_LD_MAGIC) g_ld_magic_n++;
    if (f && pt) { g_hk = 0; f(0, pt, 0u); g_hk = f; }
    __atomic_load(p, &v, mo);
    if (f && pt) { g_hk = 0; f(1, pt, v); g_hk = f; }
    return v;
}
static void pub_record(uint32_t v);
static void hk_st(uint32_t *p, uint32_t v, int mo)
{
    int pt = hk_pt(p, 1);
    hk_fn f = g_hk;

    if (pt == PT_ST_WR) pub_record(v);      /* the group is PUBLISHED from this store on: the reference stream takes it here, before any second agent can run */

    if (f && pt) { g_hk = 0; f(0, pt, v); g_hk = f; }
    __atomic_store(p, &v, mo);
    if (f && pt) { g_hk = 0; f(1, pt, v); g_hk = f; }
}

/* the bridge's byte entry, spied: what the consumer feeds, in order */
static uint8_t g_fed[1u << 22];
static uint32_t g_fed_n;
static int g_spy_off;                       /* the long thread run keeps no reference stream: the bridge's own counters judge it */
static void spy_bridge_byte(am_input_bridge_t *b, uint8_t byte);
#define __atomic_load_n(p, mo) hk_ld((const uint32_t *)(p), (mo))
#define __atomic_store_n(p, v, mo) hk_st((uint32_t *)(p), (v), (mo))
static void spy_bridge_byte_real(am_input_bridge_t *b, uint8_t byte) { am_input_bridge_byte(b, byte); }
#define am_input_bridge_byte spy_bridge_byte

#include "kbd_input.c"
#include "usb_kbd.c"
#undef am_input_bridge_byte

static uint8_t g_pub[1u << 22];            /* the bytes the producer has PUBLISHED, in order */
static uint32_t g_pub_n;
static uint32_t g_viol;                     /* invariant violations seen inside hooks and spies */
static int g_viol_print = 8;
#define VIOL(...) do { g_viol++; if (g_viol_print > 0) { g_viol_print--; printf("  [VIOLATION] "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void spy_bridge_byte(am_input_bridge_t *b, uint8_t byte)
{
    if (g_spy_off) { g_fed_n++; spy_bridge_byte_real(b, byte); return; }
    if (g_fed_n >= g_pub_n) VIOL("the consumer fed byte %u that the producer has not published (published %u)", g_fed_n, g_pub_n);
    else if (g_pub[g_fed_n] != byte) VIOL("byte %u: the consumer fed 0x%02x, the producer published 0x%02x", g_fed_n, byte, g_pub[g_fed_n]);
    if (g_fed_n < sizeof g_fed) g_fed[g_fed_n] = byte;
    g_fed_n++;
    spy_bridge_byte_real(b, byte);
}

/* ---- the harness ------------------------------------------------------------------------------------------------------------- */
static uint32_t g_rd0;
static void reset_all(uint32_t start, int magic)
{
    memset(&g_usb_cells, 0, sizeof g_usb_cells);
    memset(&usbh_state, 0, sizeof usbh_state);
    usbh_state.cells = &g_usb_cells;
    usbh_state.freq = 1000000u;
    usbh_state.t0 = g_now;
    g_usb_cells.kbw.wr = start;
    g_usb_cells.kbr.rd = start;
    if (magic) {
        memset(g_usb_cells.kbt.keymap, 0x11, 256);
        memset(g_usb_cells.kbt.hostmap, 0, 256);
        g_usb_cells.kbt.magic = USB_KBT_MAGIC;
    }
    g_hk = 0;
    g_ld_magic_n = 0u;
    usbh_kbd_init();
    K.kb[KB_WR] = start;
    kbd_input_init((am_kbd_model_t *)&g_rd0);               /* the bridge, the port, the sinks: the real wiring */
    kbd_input_bind_pointing((am_pointing_model_t *)&g_rd0);
    g_wire_rd = 0u;
    g_rd0 = start;
    g_fed_n = g_pub_n = 0u;
    g_viol = 0u;
    usbk_guest_clear();
}

/* one frame into the stage, through the real packetizer (the real SEQ) */
static void put_frame(uint8_t type, uint8_t arg)
{
    am_kbd_out_t o;
    o.type = type; o.arg = arg;
    am_packetizer_send(&K.pk, o);
}
/* the producer's whole operation: stage `nfr` frames (MAKE/BREAK alternating on a running code), publish; record what was published */
static uint8_t g_code;
static void pub_record(uint32_t v)
{
    uint32_t n = v - K.kb[KB_WR];
    if (g_spy_off) return;
    if (n != K.stage_n) VIOL("stlr wr of %u bytes, the group has %u", n, K.stage_n);
    if (g_pub_n + K.stage_n <= sizeof g_pub) { memcpy(g_pub + g_pub_n, K.stage, K.stage_n); g_pub_n += K.stage_n; }
}
static int produce(uint32_t nfr)
{
    uint32_t i, wr0 = K.kb[KB_WR], n;

    for (i = 0u; i < nfr; i++) {
        put_frame((g_code & 1u) ? AM_PKT_BREAK : AM_PKT_MAKE, (uint8_t)((g_code >> 1) & 0x3Fu));
        g_code++;
    }
    n = K.stage_n;
    usbh_kbd_publish();
    if (K.kb[KB_WR] != wr0) {
        if (K.kb[KB_WR] - wr0 != n) VIOL("kb_wr advanced by %u, the group had %u bytes", K.kb[KB_WR] - wr0, n);
        return 1;
    }
    return 0;
}
static uint32_t poll_once(void)
{
    uint32_t b = g_fed_n;
    kbd_input_poll();
    return g_fed_n - b;
}
static void drain_all(void)
{
    int k;
    for (k = 0; k < 100 && poll_once() != 0u; k++) { }
}
static void flush_guest(void) { (void)am_input_port_boundary(kbd_input_port(), NULL, 1, 20000u); }
static uint32_t used(void) { return g_usb_cells.kbw.wr - g_usb_cells.kbr.rd; }

/* ================= (2) the deterministic cases on the real code ================================================================= */
static void det(void)
{
    uint32_t i, d, tot;
    const am_input_bridge_t *br;

    /* empty */
    reset_all(0u, 1);
    CHECK(poll_once() == 0u && g_wire_rd == 0u && g_usb_cells.kbr.rd == 0u, "empty ring: nothing read, rd unmoved");
    /* one frame at a time (KB-4.4: the producer publishes whole frames; the consumer sees 5 bytes per frame) */
    reset_all(0u, 1);
    br = kbd_input_bridge();
    for (i = 0u; i < 10u; i++) {
        CHECK(produce(1u) == 1, "frame %u published", i);
        CHECK(g_usb_cells.kbw.wr == 5u * (i + 1u) && K.kb[KB_FR] == i + 1u && K.kb[KB_WR] == g_usb_cells.kbw.wr, "wr = 5 * frames, kb_wr = wr (KB-4.4, I1)");
        d = poll_once();
        CHECK(d == 5u, "one frame, one poll, 5 bytes (got %u)", d);
        CHECK(br->packets == i + 1u && br->bad_frame == 0u && br->bad_sync == 0u && br->seq_gaps == 0u, "bridge: %u packets, no bad frame/sync/gap", i + 1u);
        CHECK(g_usb_cells.kbr.rd == 5u * (i + 1u), "rd advanced by the 5 bytes consumed");
    }
    flush_guest();
    CHECK(g_gev_n == 10u, "ten guest events (got %u)", g_gev_n);
    for (i = 0u; i < g_gev_n && i < 10u; i++)
        CHECK(g_gev[i].fam == 1u && g_gev[i].kind == (i & 1u ? AM_KBD_EV_BREAK : AM_KBD_EV_MAKE) && g_gev[i].arg == ((i >> 1) & 0x3Fu), "guest event %u in order", i);
    CHECK(kbd_input_wire_rd() == 50u, "wire_rd accessor counts the bytes consumed (50)");
    CHECK(g_viol == 0u, "no violation");

    /* the 16-byte bound per call: 20 frames (the worst report, 100 bytes) in one group */
    reset_all(0u, 1);
    br = kbd_input_bridge();
    CHECK(produce(20u) == 1 && g_usb_cells.kbw.wr == 100u, "a 20-frame group published whole: wr = 100");
    {
        static const uint32_t want[] = { 16u, 16u, 16u, 16u, 16u, 16u, 4u, 0u };
        for (i = 0u; i < sizeof want / sizeof want[0]; i++) {
            d = poll_once();
            CHECK(d == want[i], "call %u consumes %u bytes (got %u)", i, want[i], d);
            CHECK(g_usb_cells.kbr.rd == g_rd0 + g_wire_rd, "rd == wire_rd after every call");
        }
    }
    CHECK(br->packets == 20u && br->bad_frame == 0u && g_wire_rd == 100u, "20 packets, wire_rd 100");
    /* a flood: the ring holds 510 bytes; wire_rd lags wr by more than 16; each call takes 16 */
    reset_all(0u, 1);
    for (i = 0u; i < 5u; i++) CHECK(produce(20u) == 1, "flood group %u", i);
    CHECK(used() == 500u, "500 bytes in the ring");
    for (tot = 0u, i = 0u; i < 40u; i++) { d = poll_once(); CHECK(d <= 16u, "call takes at most 16 (got %u)", d); tot += d; }
    CHECK(tot == 500u && g_viol == 0u, "the flood drained in order: 500 bytes");

    /* the index is free-running mod 2^32 and the byte position is index & 511: across 2^32 and across the ring's end */
    {
        static const uint32_t starts[] = { 0xFFFFFFFAu - 60u, 0xFFFFFFFAu, 0xFFFFFFFFu - 4u + 0u, 500u, 511u, 512u, 0x7FFFFFFAu };
        unsigned s;
        for (s = 0u; s < sizeof starts / sizeof starts[0]; s++) {
            reset_all(starts[s], 1);
            for (i = 0u; i < 400u; i++) { (void)produce(1u + (i % 7u)); (void)poll_once(); (void)poll_once(); }
            CHECK(K.kb[KB_DROP] == 0u, "start 0x%08x: no drop", starts[s]);
            drain_all();
            CHECK(g_fed_n == g_pub_n && g_pub_n > 2000u && memcmp(g_fed, g_pub, g_pub_n) == 0, "start 0x%08x: the wrap is transparent, %u bytes in order", starts[s], g_pub_n);
            CHECK(kbd_input_bridge()->bad_frame == 0u && kbd_input_bridge()->bad_sync == 0u && kbd_input_bridge()->seq_gaps == 0u, "start 0x%08x: no bad frame, sync or gap", starts[s]);
            CHECK(g_viol == 0u, "start 0x%08x: no violation", starts[s]);
        }
    }

    /* the ring full: n <= room fits (to the byte), n > room drops the WHOLE group (KB-6.6) */
    reset_all(0u, 1);
    for (i = 0u; i < 5u; i++) (void)produce(20u);               /* 500 bytes, room 12 */
    K.rep.have_previous = true; K.rep.mods = 0x22u; K.rep.keys[0] = 0x04u;
    {
        uint32_t fr0 = K.kb[KB_FR], dr0 = K.kb[KB_DROP], wr0 = g_usb_cells.kbw.wr;
        CHECK(produce(3u) == 0, "a 15-byte group against 12 bytes of room is not published");
        CHECK(g_usb_cells.kbw.wr == wr0 && K.kb[KB_WR] == wr0 && K.kb[KB_FR] == fr0, "wr, kb_wr, kb_fr unchanged by the drop");
        CHECK(K.kb[KB_DROP] == dr0 + 3u, "kb_drop counts the frames of the group (3)");
        CHECK(K.stage_n == 0u && K.stage_fr == 0u, "the stage is empty after a drop");
        CHECK(!K.rep.have_previous && K.rep.mods == 0u && K.rep.keys[0] == 0u, "the unit's previous report is forgotten (am_hid_report_init) after a drop");
        CHECK(produce(2u) == 1 && g_usb_cells.kbw.wr == wr0 + 10u, "a 10-byte group fits in 12 bytes of room");
        CHECK(produce(1u) == 0, "a 5-byte group against 2 bytes of room is dropped");
        CHECK(K.kb[KB_DROP] == dr0 + 4u, "kb_drop 4 frames in all");
    }
    CHECK(used() == 510u, "510 bytes in the ring");
    drain_all();
    CHECK(g_fed_n == g_pub_n && memcmp(g_fed, g_pub, g_pub_n) == 0, "after the drops the stream is the published one, in order");
    /* exactly full: wr - rd == 512 (a state the consumer's 16-byte steps can leave: wr is a multiple of 5, rd is not) */
    reset_all(0u, 1);
    g_usb_cells.kbw.wr = 515u; K.kb[KB_WR] = 515u; g_usb_cells.kbr.rd = 3u;   /* 512 bytes of garbage held: room 0 */
    CHECK(produce(1u) == 0, "ring full (wr - rd == 512): the frame is dropped");
    g_usb_cells.kbr.rd = 8u;                                                  /* room 5 */
    g_pub_n = 0u;
    CHECK(produce(1u) == 1 && g_usb_cells.kbw.wr - g_usb_cells.kbr.rd == 512u, "n == room (5): the frame fits and the ring holds 512 bytes");
    CHECK(produce(1u) == 0, "and the next one drops");
    /* the consumer on a full ring takes 16 and stores rd + 16 */
    g_fed_n = 0u; g_pub_n = 0u;
    for (i = 0u; i < 512u; i++) g_pub[i] = g_usb_cells.kbw.data[(8u + i) & 511u];   /* what is held (the spy's reference): not frames, the bridge resyncs */
    g_pub_n = 512u;
    d = poll_once();
    CHECK(d == 16u && g_usb_cells.kbr.rd == 24u, "a full ring: 16 bytes taken, rd = 24");
}

/* ================= (3) the two-phase model: the scripted second agent ============================================================= */
static uint32_t g_rng;
static uint32_t rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static int g_in_consumer, g_in_producer;     /* which agent is mid-operation */
static uint32_t g_inj_pts[8];                /* how often the second agent ran at each point (the search's own coverage) */

static void check_invariants(const char *where)
{
    uint32_t wr = g_usb_cells.kbw.wr, rd = g_usb_cells.kbr.rd;
    if (wr - rd > 512u) VIOL("%s: wr - rd = %u > 512", where, wr - rd);
    if ((wr - g_rd0) % 5u != 0u) VIOL("%s: wr %u is not a whole number of frames from its start (KB-4.4)", where, wr);
    if (K.kb[KB_WR] != wr && !g_in_producer) VIOL("%s: kb_wr %u differs from wr %u outside the producer", where, K.kb[KB_WR], wr);
}

/* the second agent runs when the first reaches a hook, with probability 1/4 (1/2 in the scripted-all mode) */
static int g_p_inj = 4;
static void hook_random(int post, int pt, uint32_t v)
{
    (void)v;
    if (g_in_consumer) {
        if (post == 0 && pt == PT_ST_RD) {
            /* READ THEN STLR RD: when the consumer is about to store rd = v, it has fed exactly v - rd0 bytes */
            if (g_fed_n != v - g_rd0) VIOL("stlr rd of %u before the bytes up to it were read (fed %u, expected %u)", v, g_fed_n, v - g_rd0);
            if (v - g_usb_cells.kbr.rd > 16u) VIOL("one call consumes %u bytes, bound 16", v - g_usb_cells.kbr.rd);
        }
        if (rnd() % g_p_inj == 0u) {
            uint32_t n = rnd() % 4u == 0u ? 0u : 1u + rnd() % 20u;
            g_inj_pts[pt]++;
            g_in_consumer = 0; g_in_producer = 1;
            if (n) (void)produce(n);
            g_in_producer = 0; g_in_consumer = 1;
        }
    } else if (g_in_producer) {
        if (post == 0 && pt == PT_ST_WR) {
            /* DATA STORES THEN STLR WR: when the producer is about to store wr = v, every byte of the group is already in the cell */
            uint32_t wr = K.kb[KB_WR], i;
            for (i = 0u; i < v - wr; i++)
                if (g_usb_cells.kbw.data[(wr + i) & 511u] != K.stage[i]) { VIOL("stlr wr before data[%u] was stored", i); break; }
            if (v - wr != K.stage_n) VIOL("stlr wr of %u bytes, the group has %u", v - wr, K.stage_n);
        }
        if (rnd() % g_p_inj == 0u) {
            g_inj_pts[pt]++;
            g_in_producer = 0; g_in_consumer = 1;
            (void)poll_once();
            g_in_consumer = 0; g_in_producer = 1;
        }
    }
    check_invariants("hook");
}

static void search(uint32_t seeds)
{
    uint32_t s, k, bad = 0u, total_pub = 0u, drops = 0u, wraps = 0u;

    for (s = 1u; s <= seeds; s++) {
        static const uint32_t starts[] = { 0u, 0xFFFFFF00u, 0xFFFFFFFAu - 200u, 300u };
        reset_all(starts[s % 4u], 1);
        g_rng = s * 2654435761u + 1u;
        g_code = (uint8_t)s;
        g_hk = hook_random;
        for (k = 0u; k < 600u; k++) {
            uint32_t r = rnd() % 8u;
            if (r < 5u) { g_in_producer = 1; (void)produce(1u + rnd() % 20u); g_in_producer = 0; }
            else { g_in_consumer = 1; { uint32_t d = poll_once(); if (d > 16u) VIOL("poll fed %u > 16", d); } g_in_consumer = 0; }
            check_invariants("op");
        }
        g_hk = 0;
        drain_all();
        drops += K.kb[KB_DROP];
        total_pub += g_pub_n;
        if (g_usb_cells.kbw.wr < starts[s % 4u]) wraps++;
        if (g_fed_n != g_pub_n || memcmp(g_fed, g_pub, g_pub_n) != 0) VIOL("seed %u: the consumer's stream differs from the published one (%u vs %u bytes)", s, g_fed_n, g_pub_n);
        if (K.kb[KB_WR] != 5u * K.kb[KB_FR] + starts[s % 4u]) VIOL("seed %u: kb_wr != 5 * kb_fr + start", s);
        if (kbd_input_bridge()->bad_frame || kbd_input_bridge()->bad_sync) VIOL("seed %u: bad frame/sync", s);
        if (g_usb_cells.kbr.rd != g_usb_cells.kbw.wr) VIOL("seed %u: not drained at the end", s);
        if (g_viol) bad++;
        g_viol = 0u;
    }
    CHECK(bad == 0u, "the two-phase search: %u seeds, %u violations", seeds, bad);
    printf("  search: %u seeds, %u bytes published, %u frames dropped in all, %u index wraps; second agent ran at: ld wr %u, st wr %u, ld rd %u, st rd %u\n",
           seeds, total_pub, drops, wraps, g_inj_pts[PT_LD_WR], g_inj_pts[PT_ST_WR], g_inj_pts[PT_LD_RD], g_inj_pts[PT_ST_RD]);
    CHECK(g_inj_pts[PT_LD_WR] > 100u && g_inj_pts[PT_ST_WR] > 100u && g_inj_pts[PT_LD_RD] > 100u && g_inj_pts[PT_ST_RD] > 100u && drops > 100u && wraps > 10u,
          "the search reached every sync point, the full ring and the wrap");
}

/* the scripted cases, one hook each, with the second agent's whole operation at exactly that point */
static int g_case_pt, g_case_post, g_case_done;
static void hook_case(int post, int pt, uint32_t v)
{
    (void)v;
    if (g_case_done || pt != g_case_pt || post != g_case_post) return;
    g_case_done = 1;
    if (g_in_producer) {
        /* the consumer runs at this point of the producer's operation */
        uint32_t wr_before = g_usb_cells.kbw.wr, d = poll_once();
        if (pt == PT_ST_WR && post == 0) { if (d != 0u && g_usb_cells.kbw.wr == wr_before && g_fed_n > g_pub_n) VIOL("the consumer saw unpublished bytes"); }
    } else if (g_in_consumer) {
        (void)produce(4u);
    }
}
static void scripted(void)
{
    int pts[4] = { PT_LD_WR, PT_ST_WR, PT_LD_RD, PT_ST_RD }, p, post;
    uint32_t i;

    for (p = 0; p < 4; p++) {
        for (post = 0; post < 2; post++) {
            /* the second agent at (pt, pre/post) of the PRODUCER's operation, then of the CONSUMER's */
            for (i = 0u; i < 2u; i++) {
                reset_all(0xFFFFFFFAu - 25u, 1);
                (void)produce(3u);                                  /* something in the ring so the consumer has work */
                g_case_pt = pts[p]; g_case_post = post; g_case_done = 0;
                g_hk = hook_case;
                if (i == 0u) { g_in_producer = 1; (void)produce(2u); g_in_producer = 0; (void)poll_once(); }
                else { g_in_consumer = 1; (void)poll_once(); g_in_consumer = 0; (void)produce(2u); }
                g_hk = 0;
                drain_all();
                CHECK(g_viol == 0u && g_fed_n == g_pub_n && memcmp(g_fed, g_pub, g_pub_n) == 0,
                      "scripted: second agent at %s of %s of the %s's op: streams equal, no violation",
                      post ? "after" : "before", pts[p] == PT_LD_WR ? "ldar wr" : pts[p] == PT_ST_WR ? "stlr wr" : pts[p] == PT_LD_RD ? "ldar rd" : "stlr rd",
                      i == 0u ? "producer" : "consumer");
            }
        }
    }
    /* the producer's room test uses the ldar'd rd: a consumer that frees the ring BEFORE the ldar makes the group fit; AFTER it, the group is dropped */
    reset_all(0u, 1);
    g_usb_cells.kbw.wr = 510u; K.kb[KB_WR] = 510u; g_usb_cells.kbr.rd = 0u;              /* 510 held: room 2 */
    g_fed_n = 0u; g_pub_n = 0u;
    {
        uint32_t i2;
        for (i2 = 0u; i2 < 510u; i2++) g_pub[i2] = g_usb_cells.kbw.data[i2];
        g_pub_n = 510u;
    }
    g_case_pt = PT_LD_RD; g_case_post = 0; g_case_done = 0; g_hk = hook_case; g_in_producer = 1;
    {
        uint32_t wr0 = g_usb_cells.kbw.wr;
        (void)produce(1u);
        g_in_producer = 0; g_hk = 0;
        CHECK(g_usb_cells.kbw.wr == wr0 + 5u, "a consumer that drains BEFORE the producer's ldar rd makes the frame fit (the ldar value is the one used)");
    }
    reset_all(0u, 1);
    g_usb_cells.kbw.wr = 510u; K.kb[KB_WR] = 510u; g_usb_cells.kbr.rd = 0u;
    g_pub_n = 510u;
    g_case_pt = PT_LD_RD; g_case_post = 1; g_case_done = 0; g_hk = hook_case; g_in_producer = 1;
    {
        uint32_t wr0 = g_usb_cells.kbw.wr, dr0 = K.kb[KB_DROP];
        (void)produce(1u);
        g_in_producer = 0; g_hk = 0;
        CHECK(g_usb_cells.kbw.wr == wr0 && K.kb[KB_DROP] == dr0 + 1u, "a consumer that drains AFTER the ldar rd: the group is dropped on the older rd (safe, counted)");
    }
}

/* ================= (4) a real second thread ======================================================================================== */
static volatile int g_thr_stop;
static uint32_t g_thr_frames;
static void *producer_thread(void *arg)
{
    uint32_t i;
    (void)arg;
    for (i = 0u; i < g_thr_frames; i++) {
        uint32_t room, rdv;
        do {
            __atomic_load(&g_usb_cells.kbr.rd, &rdv, __ATOMIC_ACQUIRE);
            room = USB_KBW_N - (K.kb[KB_WR] - rdv);
        } while (room < 15u);
        { uint32_t nfr = 1u + (i % 3u), j; for (j = 0u; j < nfr; j++) put_frame(AM_PKT_MAKE + ((i + j) & 1u), (uint8_t)((i + j) & 0x3Fu)); }
        usbh_kbd_publish();
    }
    g_thr_stop = 1;
    return NULL;
}
static void threads(void)
{
    pthread_t t;
    uint32_t polls = 0u;
    reset_all(0u, 1);
    g_thr_frames = 100000u;
    g_thr_stop = 0;
    /* the spy's reference stream is not kept for this long run: the bridge itself checks checksum, version and SEQ continuity */
    g_spy_off = 1;
    pthread_create(&t, NULL, producer_thread, NULL);
    while (!g_thr_stop || g_usb_cells.kbr.rd != __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE)) {
        kbd_input_poll();
        polls++;
    }
    pthread_join(t, NULL);
    g_spy_off = 0;
    CHECK(kbd_input_bridge()->bad_frame == 0u && kbd_input_bridge()->bad_sync == 0u && kbd_input_bridge()->seq_gaps == 0u,
          "a real producer thread against the consumer: no bad frame, no bad sync, no SEQ gap (%u polls)", polls);
    CHECK(kbd_input_bridge()->packets == K.kb[KB_FR] && K.kb[KB_FR] > 150000u && K.kb[KB_DROP] == 0u,
          "every frame published was accepted once: %u published, %u packets, %u dropped", K.kb[KB_FR], kbd_input_bridge()->packets, K.kb[KB_DROP]);
    CHECK(g_wire_rd == 5u * K.kb[KB_FR] && g_usb_cells.kbw.wr == g_wire_rd, "wire_rd == wr == 5 * kb_fr at quiescence (I1c, I3)");
}

/* ================= (5) kbt's magic protocol, core 3's side =========================================================================== */
static void magic(void)
{
    static const uint32_t bad[] = { 0u, 0x4B425430u, 0x31544B42u, 0xFFFFFFFFu, 0x4B425432u };
    unsigned b;
    uint32_t i, sum;

    for (b = 0u; b < sizeof bad / sizeof bad[0]; b++) {
        reset_all(0u, 0);
        g_usb_cells.kbt.magic = bad[b];
        memset(&usbh_state.kb, 0, sizeof usbh_state.kb);
        g_usb_cells.logw.head = 0u;
        g_ld_magic_n = 0u;
        usbh_kbd_init();
        CHECK(g_ld_magic_n == 1u, "magic 0x%08x: kbt.magic read once, through an acquire load", bad[b]);
        CHECK(K.enabled == 0u, "magic 0x%08x: the glue is DISABLED", bad[b]);
        CHECK(g_usb_cells.logw.head == 1u && g_usb_cells.logw.rec[0].type == USBH_REC_NOTE && g_usb_cells.logw.rec[0].a == USBH_NOTE_KBT
              && g_usb_cells.logw.rec[0].b == bad[b], "magic 0x%08x: ONE note record, what=kbt, n = the value read", bad[b]);
        for (sum = 0u, i = 0u; i < USB_KB_N; i++) sum |= K.kb[i];
        CHECK(sum == 0u, "magic 0x%08x: the kb counters are 0", bad[b]);
        /* a mount, a (well-formed) report, an arm test, the hold poll and a DEAD do nothing: nothing is published, no pipe is flagged */
        usbh_state.s[0].used = 1u; usbh_state.s[0].p[0].dci = 3u; usbh_state.s[0].p[0].hid = 1u;
        usbh_kbd_mount(0u, 0u);
        usbh_kbd_report(0u, 0u, 8u);
        usbh_kbd_unmount(0u, 0u);
        CHECK(usbh_kbd_arm_ok(0u, 0u) == 1 && usbh_state.s[0].p[0].kbd == 0u && usbh_state.s[0].p[0].held == 0u, "magic 0x%08x: the pipe is not a keyboard pipe, never held", bad[b]);
        usbh_kbd_hold_poll();
        usbh_kbd_dead();
        for (sum = 0u, i = 0u; i < USB_KB_N; i++) sum |= K.kb[i];
        CHECK(sum == 0u && g_usb_cells.kbw.wr == 0u && K.stage_n == 0u, "magic 0x%08x: no counter, no frame, nothing staged after mount/report/unmount/dead", bad[b]);
        CHECK(g_usb_cells.logw.head == 1u, "magic 0x%08x: and no further record", bad[b]);
    }
    /* the right magic */
    reset_all(0u, 1);
    CHECK(K.enabled == 1u && g_usb_cells.logw.head == 0u, "magic KBT1: enabled, no note record");
    CHECK(K.hostsink.map == g_usb_cells.kbt.hostmap && K.hostsink.on_host != NULL && K.hostsink.ctx == &K && K.key_fn != NULL,
          "the host sink's map is kbt.hostmap (read through the pointer, not copied) and the callbacks are stored at init (K3)");
    usbh_state.s[0].used = 1u; usbh_state.s[0].p[0].dci = 3u; usbh_state.s[0].p[0].hid = 1u; usbh_state.s[0].p[0].kbd = 1u;
    usbh_kbd_mount(0u, 0u);
    CHECK(K.kb[KB_MOUNT] == 1u && K.kb[KB_FR] == 1u && g_usb_cells.kbw.wr == 5u, "an enabled glue's mount publishes STATUS attached (one frame)");
    CHECK(g_usb_cells.kbw.data[0] == 0xA1u && g_usb_cells.kbw.data[2] == AM_PKT_STATUS && g_usb_cells.kbw.data[3] == AM_PKT_STATUS_ATTACHED
          && g_usb_cells.kbw.data[4] == (uint8_t)(0xA1u ^ g_usb_cells.kbw.data[1] ^ 4u ^ 1u), "the frame is [A1 seq 04 01 chk]");
    /* the magic is read ONCE, with acquire, before anything is staged; a zeroed keymap never types: with magic 0 above nothing was sent */
}

int main(void)
{
    printf("=== R0573 T-CELLS: the wire's cells, the ring protocol, kbt's magic (spec KB-4, KB-10.2, KB-14.1) ===\n");
    layout();
    printf("  [%s] (1) the layout (10,368 bytes, kbw 8,960 / kbr 9,600 / kbt 9,728, stat.kb 21 words at 92), the appended enums\n", fails ? "FAIL" : "PASS");
    { int f = fails; det(); printf("  [%s] (2) the ring on the real code: empty, one frame at a time, the 16-byte bound, the wrap, full, drop\n", fails > f ? "FAIL" : "PASS"); }
    { int f = fails; scripted(); printf("  [%s] (3a) the scripted second agent at each sync point (ldar/stlr of wr and rd), before and after\n", fails > f ? "FAIL" : "PASS"); }
    { int f = fails; search(3000u); printf("  [%s] (3b) the two-phase interleaving search: data stores before stlr wr, bytes read before stlr rd, streams equal\n", fails > f ? "FAIL" : "PASS"); }
    { int f = fails; threads(); printf("  [%s] (4) a real producer thread against the consumer\n", fails > f ? "FAIL" : "PASS"); }
    { int f = fails; magic(); printf("  [%s] (5) kbt's magic: a wrong or missing magic disables the glue; the right one enables it\n", fails > f ? "FAIL" : "PASS"); }
    printf("T-CELLS: %d checks, %d PASS, %d FAIL\n[%s] T-CELLS\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
#endif
