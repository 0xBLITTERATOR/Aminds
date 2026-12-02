/*
 * test_wire_h.c - R0577 Gate 3, T-WIRE-H (specs/usb_default_switch.md revision 2b, DS-8.5, DS-5.6, DS-5.15; ADR-0090 A6.6 (B); RATIFIED by Francesco 2026-12-01,
 * "a: ratifico (Recommended)"): THE HASH IMAGE'S RECORD IS TRANSPORT-BLIND. The same HID reports reach the bridge once through kbd_input_poll's UART body (the bytes the
 * RP2040 would send, made by the portable units in the Pico's order of calls) and once through its WIRE body (the real core-3 glue, usb_kbd.c and usb_ptr.c, publishing
 * into the real ring); in BOTH builds the hash image's own record path is the one under test: kbd_input.c compiled with AMINDS_BOARD_HASH, whose record_sink formats each
 * model call with the shared unit src/hal/am_input_record.c (am_inrec_format) and appends it with the board's own src/hal/rpi4/board_hash.c (bh_append: the span's
 * bi_count and bi_digest; bh_barrier / bh_barriers_done: the [BH] lines; bh_drain: the bytes onto the UART). The UART's bytes are captured and written to a file; the two
 * builds' files are compared BYTE FOR BYTE by compare_wire_h.py ([BI] lines and [BH] lines, the fold included).
 *
 * ONE source, compiled twice (R0573's T-WIRE technique: its test_usbk_wire.c is #included with `main` renamed, its worlds and helpers reused, NOT edited):
 *   r0577_test_wire_h       -DAM_CORES_USB_KBD -DAM_CORES_USB_PTR -DAM_CORES_USB_PAD -DAMINDS_BOARD_HASH -DAMINDS_DISK_MENU -DUSBH_HOST_FAKE  (the H+U image's input path)
 *   r0577_test_wire_h_uart  -DAMINDS_BOARD_HASH -DAMINDS_DISK_MENU                                                     (the H image's input path: the UART body)
 * The reports: the keyboard's scenarios of R0573's T-WIRE (its SC[] table, read from the #included file); the mouse's and the Competition Pro's of R0574's T-WIRE-P
 * (test_ptr_wire.c's sp_mouse, sp_pad, sp_three: typed here with the same bytes, that file being wire-only); a standard gamepad of R0576's corpus (test_pad_glue.c's GPD and
 * its reports G_*, the same bytes); the mouse's two timed duties (the floor every 8 ms, the repeat every second: MJ-6.5, DS-5.12's idle lines); a lost SEQ; and 60 random
 * sequences of all four device kinds (one pad at a time: the Pico's one-map model), with random poll timing on the wire.
 * A typed golden (the first scenario) pins the grammar and the [BH] accounting by hand, so that "both files empty" or "both wrong the same way" cannot pass.
 * Usage: r0577_test_wire_h <capture file>      (prints a summary; exit 0 unless the typed golden or a count check fails)
 */
#define main r0573_wire_main
#include "test_usbk_wire.c"
#undef main
#include "board_hash.h"
#include "am_mouse_report.h"
#include "am_pad_report.h"
#include "am_hid_descriptor.h"
#include "am_pad_quirk.h"
#ifdef AM_CORES_USB_PTR
#include "ptr_common.inc"
#else
#define FLOOR_TICKS 8000u              /* the same periods as ptr_common.inc: 8 ms and 1 s at the fake 1 MHz counter */
#define STAT_TICKS  1000000u
#endif

/* ================= the UART: board_hash.c's four seams, captured =================================================================== */
static char g_cap[1u << 25];
static size_t g_capn;
void uart0_putc(char c) { if (g_capn < sizeof g_cap) g_cap[g_capn++] = c; }
uint32_t uart0_tx_room(void) { return 1u << 20; }
uint32_t uart0_tx_drain(void) { return 0u; }
void uart0_tx_flush(void) { }
static void cap_puts(const char *s) { while (*s) uart0_putc(*s++); }

/* ================= the guest's two seams of the record sink (kbd_input.c, AMINDS_BOARD_HASH) ======================================= */
static am_line_t g_line;
static uint64_t g_key_field;
static uint16_t g_key_line;
am_line_t *guest_line_terms(void) { return &g_line; }
void guest_boundary_key(uint64_t *field, uint16_t *line) { *field = g_key_field; *line = g_key_line; }

/* one boundary as the hash image runs it: the barrier of the NEW field first (it closes the previous field's partition: its [BH] carries that field's span), then the
 * port's boundary with the key captured at entry (the record sink fires inside it), then the [BK] rule, then the drain onto the UART */
#define KEY_LINE 17u
static uint64_t g_fieldno;
static uint64_t bar_hash(uint64_t f) { return f * 0x9E3779B97F4A7C15ull + 0x1234u; }
static void hb(void)
{
    g_fieldno++;
    bh_barrier((uint32_t)g_fieldno, g_fieldno * 313u, bar_hash(g_fieldno));
    bh_barriers_done();
    wdrain();
    g_key_field = g_fieldno;
    g_key_line = (uint16_t)KEY_LINE;
    (void)am_input_port_boundary(kbd_input_port(), NULL, 1, 20000u);
    bh_boundary_key(g_fieldno, (uint16_t)KEY_LINE);
    bh_drain();
}

/* ================= the device side: the Pico's order (UART build) or the core-3 glue (wire build) ================================= */
#define SLOT_G 4u                       /* the standard pad's slot on the wire */
static const uint8_t GPD[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01,                          /* R0576 test_pad_glue.c's GPD, byte for byte: a Game Pad, a hat 0..7 and two buttons */
    0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x75, 0x04, 0x95, 0x01, 0x81, 0x01,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0x75, 0x06, 0x95, 0x01, 0x81, 0x01, 0xC0 };
enum { PADK_NONE, PADK_CPRO, PADK_GPD };

#ifndef AM_CORES_USB_PTR
/* the RP2040's order (R0574's T-WIRE-P reference, MJ-1.5; firmware/rp2040/src/main.c): one packetizer for the three families (U.pk, the keyboard's units'), DEV_STATUS at the
 * mounts (mouse 0x01/0x00, pad 0x03/0x02, no SW_STATE(0) at the pad's unmount), the pad's descriptor walked into ONE map, a SW_STATE frame ON CHANGE, the floor and the repeat */
static struct { am_mouse_report_t m; int mcount, first; uint64_t nf, ns, now; int pkind; uint8_t sw; am_pad_map_t map; } R;
static void r_send(uint8_t type, uint8_t arg) { am_kbd_out_t o; o.type = type; o.arg = arg; am_packetizer_send(&U.pk, o); }
static void r_out(void *c, uint8_t type, uint8_t arg) { (void)c; r_send(type, arg); }
static void r_flush(uint32_t b0) { uint32_t i; for (i = b0; i < U.n; i++) g_uq[g_uq_w++ & ((1u << 22) - 1u)] = U.buf[i]; }
#endif

static void dev_open(void)
{
#ifdef AM_CORES_USB_PTR
    uint32_t i;
    wp_open();                                            /* R0574's: world_open_wire, the named device's table, usbh_ptr_init, the mouse's and the Competition Pro's pipes */
    usbh_state.s[SLOT_G].used = 1u; usbh_state.s[SLOT_G].p[0].dci = 3u; usbh_state.s[SLOT_G].p[0].hid = 1u; usbh_state.s[SLOT_G].p[0].pk = 0u;
    usbh_state.s[SLOT_G].p[0].mps = 8u;
    for (i = 0u; i < sizeof GPD; i++) ((volatile uint8_t *)usbh_pg(USBH_PG_SLOT0 + SLOT_G * USBH_SLOT_PAGES + USBH_SPG_BUF))[USBH_BUF_CTL + i] = GPD[i];
#else
    world_open_wire();                                    /* R0573's: the UART queue, the units, kbd_input_init */
    memset(&R, 0, sizeof R);
    am_mouse_report_init(&R.m);
    R.now = 10u * STAT_TICKS;
#endif
    kbd_input_bind_record();                              /* the HASH IMAGE's record sink (kbd_input.c), in place of R0573's test sink */
}
static void d_kmount(void) { w_mount(); }
static void d_kunmount(void) { w_unmount(); }
static void d_krep(const uint8_t r[8])
{
#ifdef AM_CORES_USB_PTR
    while (ring_free() < 100u) (void)wpoll();             /* KB-6.9 */
#endif
    w_report(r);
}
static void d_mmount(void)
{
#ifdef AM_CORES_USB_PTR
    usbh_ptr_mount(SLOT_M, 0u);
#else
    uint32_t b0 = U.n;
    if (R.mcount++ == 0) { am_mouse_report_init(&R.m); r_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED); R.first = 1; }
    r_flush(b0);
#endif
}
static void d_munmount(void)
{
#ifdef AM_CORES_USB_PTR
    usbh_ptr_unmount(SLOT_M, 0u);
#else
    uint32_t b0 = U.n;
    if (R.mcount > 0 && --R.mcount == 0) { am_mouse_report_init(&R.m); r_send(AM_PKT_DEV_STATUS, 0x00u); }
    r_flush(b0);
#endif
}
static void d_mrep(const uint8_t *r, uint8_t len)
{
#ifdef AM_CORES_USB_PTR
    while (ring_free() < 15u) (void)wpoll();              /* MJ-8.2 */
    put_report(SLOT_M, r, len);
    usbh_ptr_report(SLOT_M, 0u, len);
#else
    uint32_t b0 = U.n;
    if (R.mcount > 0) am_mouse_report_feed(&R.m, r, len > 8u ? 8u : len, r_out, NULL);
    r_flush(b0);
#endif
}
static int g_pkind, g_plast;                              /* the pad mounted (one at a time); the last one mounted (a report after its unmount goes to its pipe) */
static void d_pmount(int kind)
{
#ifdef AM_CORES_USB_PTR
    if (kind == PADK_CPRO) usbh_ptr_mount(SLOT_P, 0u);
    else {
        usbh_padres_t res;
        uint32_t v = usbh_ptr_pad_walk(SLOT_G, 0u, (uint32_t)sizeof GPD, &res);    /* E15: the selection into a slot of the pool (OP-6.2) */
        if (v == AM_HID_SEL_DRIVEN) usbh_state.s[SLOT_G].p[0].pk = 2u;              /* E16: the driven pipe (usb_enum.c, OP-7.1 (b)) */
        usbh_ptr_mount(SLOT_G, 0u);
    }
#else
    uint32_t b0 = U.n;
    if (kind == PADK_CPRO) (void)am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &R.map);
    else (void)am_hid_descriptor_walk(GPD, (uint16_t)sizeof GPD, &R.map);
    R.sw = 0u;
    r_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));
    r_flush(b0);
#endif
    g_pkind = kind;
    g_plast = kind;
}
static void d_punmount(void)
{
#ifdef AM_CORES_USB_PTR
    if (g_pkind == PADK_CPRO) usbh_ptr_unmount(SLOT_P, 0u);
    else { usbh_ptr_unmount(SLOT_G, 0u); usbh_state.s[SLOT_G].p[0].pk = 0u; }
#else
    uint32_t b0 = U.n;
    R.sw = 0u;
    r_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);
    r_flush(b0);
#endif
    g_pkind = PADK_NONE;
}
static void d_prep(const uint8_t *r, uint8_t len)
{
#ifdef AM_CORES_USB_PTR
    uint32_t ws = g_plast == PADK_GPD ? SLOT_G : SLOT_P;
    while (ring_free() < 5u) (void)wpoll();
    put_report(ws, r, len);
    usbh_ptr_report(ws, 0u, len);
#else
    uint32_t b0 = U.n;
    uint8_t sw;
    if (g_pkind != PADK_NONE && len != 0u) {             /* the Pico's rule: a report of no mounted pad is ignored (R0574's r5_preport: pcount == 0) */
        sw = am_pad_report_to_sw(&R.map, r, len > 64u ? 64u : len);
        if (sw != R.sw) { R.sw = sw; r_send(AM_PKT_SW_STATE, sw); }
    }
    r_flush(b0);
#endif
}
static void d_tick(uint32_t n)
{
    uint32_t k;
    for (k = 0u; k < n; k++) {
#ifdef AM_CORES_USB_PTR
        g_pnow += FLOOR_TICKS;
        usbh_ptr_tick(g_pnow);
#else
        uint32_t b0 = U.n;
        R.now += FLOOR_TICKS;
        if (R.mcount > 0) {
            if (R.first) { R.first = 0; R.nf = R.now + FLOOR_TICKS; R.ns = R.now + STAT_TICKS; }
            else {
                if ((int64_t)(R.now - R.nf) >= 0) { am_mouse_report_floor(&R.m, r_out, NULL); R.nf = R.now + FLOOR_TICKS; }
                if ((int64_t)(R.now - R.ns) >= 0) { r_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED); R.ns = R.now + STAT_TICKS; }
            }
        }
        r_flush(b0);
#endif
        wdrain();
    }
}

/* ================= the scripts ===================================================================================================== */
enum { H_KMOUNT, H_KUNMOUNT, H_KREP, H_MMOUNT, H_MUNMOUNT, H_MREP, H_CMOUNT, H_GMOUNT, H_PUNMOUNT, H_PREP, H_TICK, H_LOSE, H_BOUND, H_END };
typedef struct { int op; uint8_t r[9]; uint8_t len; uint32_t n; } hstep_t;
#define HK(m, a, b) { H_KREP, { (m), 0, (a), (b), 0, 0, 0, 0, 0 }, 8, 0 }
#define HM3(b, x, y) { H_MREP, { (b), (x), (y), 0, 0, 0, 0, 0, 0 }, 3, 0 }
#define HM4(b, x, y, w) { H_MREP, { (b), (x), (y), (w), 0, 0, 0, 0, 0 }, 4, 0 }
#define HC(b0, b2, x, y) { H_PREP, { (b0), 0x00, (b2), (x), (y), 0x80, 0x80, 0x00, 0x00 }, 9, 0 }
#define HG(b0, b1) { H_PREP, { (b0), (b1), 0, 0, 0, 0, 0, 0, 0 }, 2, 0 }
#define HO(o) { (o), { 0 }, 0, 0 }
#define HT(n_) { H_TICK, { 0 }, 0, (n_) }

static void run_step(const hstep_t *s, int chunky, uint32_t *crng)
{
    switch (s->op) {
    case H_KMOUNT: d_kmount(); break;
    case H_KUNMOUNT: d_kunmount(); break;
    case H_KREP: d_krep(s->r); break;
    case H_MMOUNT: d_mmount(); break;
    case H_MUNMOUNT: d_munmount(); break;
    case H_MREP: d_mrep(s->r, s->len); break;
    case H_CMOUNT: d_pmount(PADK_CPRO); break;
    case H_GMOUNT: d_pmount(PADK_GPD); break;
    case H_PUNMOUNT: d_punmount(); break;
    case H_PREP: d_prep(s->r, s->len); break;
    case H_TICK: d_tick(s->n); break;
    case H_LOSE: w_loseseq(); break;
    case H_BOUND: hb(); break;
    default: break;
    }
    if (chunky) {                                         /* the consumer may run at any time between the producer's steps (its own RNG: the scripts are the same in both builds) */
        *crng ^= *crng << 13; *crng ^= *crng >> 17; *crng ^= *crng << 5;
        if (*crng & 1u) (void)wpoll();
    }
}
static void run_script(const char *name, const hstep_t *s, int chunky, uint32_t seed)
{
    uint32_t i, crng = seed * 2654435761u + 1u;
    char lab[128];
    snprintf(lab, sizeof lab, "# scenario %s\n", name);
    cap_puts(lab);
    dev_open();
    g_pkind = g_plast = PADK_NONE;
    for (i = 0u; s[i].op != H_END; i++) run_step(&s[i], chunky, &crng);
    hb();                                                 /* every event of the script popped and recorded */
}

/* a keyboard scenario of R0573's T-WIRE (its SC[] table, read from the #included file) in this script's form */
static void from_r0573(const step_t *k, hstep_t *out)
{
    uint32_t i, n = 0u;
    for (i = 0u; k[i].op != O_END; i++) {
        hstep_t h; memset(&h, 0, sizeof h);
        switch (k[i].op) {
        case O_MOUNT: h.op = H_KMOUNT; break;
        case O_UNMOUNT: h.op = H_KUNMOUNT; break;
        case O_LOSE: h.op = H_LOSE; break;
        case O_BOUNDARY: h.op = H_BOUND; break;
        case O_REPORT: h.op = H_KREP; memcpy(h.r, k[i].r, 8); h.len = 8u; break;
        default: continue;
        }
        out[n++] = h;
    }
    out[n].op = H_END;
}

/* R0574's T-WIRE-P scenarios, the same bytes (test_ptr_wire.c's sp_mouse, sp_repeat, sp_pad, sp_three, sp_lose: P_PMOUNT there is the Competition Pro) */
static const hstep_t hs_mouse[] = { HO(H_MMOUNT), HT(3), HM3(0x00, 0, 0), HM3(0x01, 5, 0xFB), HT(1), HM3(0x01, 10, 15), HM3(0x00, 0xF6, 0), HT(2), HM4(0x02, 1, 0, 0xFF), HO(H_BOUND), HM3(0x00, 0, 0), HO(H_BOUND), HO(H_END) };
static const hstep_t hs_repeat[] = { HO(H_MMOUNT), HT(130), HM3(0x03, 0, 0), HT(130), HO(H_BOUND), HO(H_MUNMOUNT), HT(3), HO(H_MMOUNT), HT(5), HO(H_END) };
static const hstep_t hs_cpro[] = { HO(H_CMOUNT), HC(0x00, 0x0F, 0x80, 0x80), HC(0x00, 0x0F, 0x00, 0x80), HC(0x00, 0x0F, 0x00, 0x80), HC(0x01, 0x0F, 0x00, 0x00), HC(0x01, 0x0F, 0x00, 0x00),
                                   HC(0x00, 0x0F, 0x80, 0x80), HO(H_BOUND), HC(0x03, 0x02, 0xFF, 0xFF), HO(H_PUNMOUNT), HC(0x03, 0x02, 0xFF, 0xFF), HO(H_CMOUNT), HC(0x00, 0x0F, 0x80, 0x80), HO(H_BOUND), HO(H_END) };
static const hstep_t hs_three[] = { HO(H_KMOUNT), HO(H_MMOUNT), HO(H_CMOUNT), HK(0, 0x04, 0), HT(2), HM3(0x01, 7, 7), HC(0x10, 0x0F, 0x00, 0x80), HK(0, 0, 0), HT(1), HM3(0x00, 0, 0), HC(0x00, 0x0F, 0x80, 0x80),
                                    HO(H_BOUND), HK(0, 0x05, 0x06), HC(0x02, 0x00, 0x80, 0x80), HM3(0x02, 0xFB, 0xFB), HT(1), HK(0, 0, 0), HO(H_BOUND), HO(H_PUNMOUNT), HO(H_MUNMOUNT), HO(H_KUNMOUNT), HO(H_BOUND), HO(H_END) };
static const hstep_t hs_lose[] = { HO(H_MMOUNT), HO(H_CMOUNT), HT(1), HM3(0x01, 1, 1), HO(H_BOUND), HO(H_LOSE), HC(0x01, 0x0F, 0x80, 0x80), HT(1), HM3(0x00, 0, 0), HO(H_BOUND), HO(H_END) };
/* R0576's standard gamepad (GPD) and its reports (test_pad_glue.c's G_F, G_R, G_LB1, G_N, G_B1, G_L: hat 0 up, 2 right, 6 left, 8 centre; byte 1 the buttons) */
static const hstep_t hs_gpd[] = { HO(H_GMOUNT), HG(0x08, 0x00), HG(0x00, 0x00), HO(H_BOUND), HG(0x02, 0x00), HG(0x06, 0x01), HG(0x08, 0x00), HG(0x08, 0x01), HO(H_BOUND), HG(0x06, 0x00), HO(H_PUNMOUNT), HG(0x00, 0x00),
                                  HO(H_GMOUNT), HG(0x02, 0x01), HO(H_BOUND), HO(H_END) };
/* the sitting's boot 2 in small (DS-10.5): the three attached before power, a quiet phase of idle lines (the floor and the repeat), typing, the mouse, the joystick */
static const hstep_t hs_boot2[] = { HO(H_KMOUNT), HO(H_MMOUNT), HO(H_CMOUNT), HT(140), HO(H_BOUND), HT(140), HO(H_BOUND), HK(0, 0x04, 0), HK(0, 0, 0), HK(0x02, 0x05, 0), HK(0, 0, 0), HK(0, 0x39, 0), HK(0, 0, 0), HT(3),
                                    HO(H_BOUND), HM3(0x00, 10, 0), HT(1), HM3(0x00, 0, 0xF0), HM3(0x01, 0, 0), HM3(0x00, 0, 0), HM3(0x02, 0, 0), HM3(0x00, 0, 0), HT(2), HO(H_BOUND), HC(0x00, 0x0F, 0x00, 0x80), HC(0x00, 0x0F, 0x80, 0x80),
                                    HC(0x10, 0x0F, 0x80, 0x80), HC(0x00, 0x0F, 0x80, 0x80), HC(0x00, 0x0F, 0x80, 0xFF), HC(0x00, 0x0F, 0x80, 0x80), HT(250), HO(H_BOUND), HO(H_END) };

/* ================= the typed golden: the grammar and the [BH] accounting, by hand ================================================== */
static int g_fails;
#define GCHK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); g_fails++; } else printf("  [PASS] " __VA_ARGS__), printf("\n"); } while (0)
static const hstep_t hs_golden[] = { HO(H_KMOUNT), HK(0, 0x04, 0), HO(H_BOUND), HK(0, 0, 0), HO(H_MMOUNT), HT(1), HT(1), HM3(0x01, 5, 0xFB), HO(H_CMOUNT), HC(0x00, 0x0F, 0x00, 0x80), HO(H_END) };
static void golden_h(void)
{
    /* field 1: the keyboard's mount (STATUS attached: key status 1) and 'a' down (ISO $20); field 2: 'a' up, the mouse's mount (DEV_STATUS 1: pad status 1), its first tick
     * (nothing: MJ-6.5's first run), its second (the floor: mouse btn 0), a report (button 1, then dx and dy as R0574's typed golden frames say: PTR_DX 0x01, PTR_DY 0xFF),
     * the Competition Pro's mount (DEV_STATUS 3: pad status 3) and left (SW_STATE 4: joy sw 4). The [BH] of field 1 is emitted at field 2's barrier, the [BH] of field 2
     * at the closing boundary (field 3), whose span is empty. */
    static const char *f1[] = { "[BI] 1:17 key status 1", "[BI] 1:17 key make 20" };
    static const char *f2[] = { "[BI] 2:17 key break 20", "[BI] 2:17 pad status 1", "[BI] 2:17 mouse btn 0", "[BI] 2:17 mouse btn 1", "[BI] 2:17 mouse dx 1", "[BI] 2:17 mouse dy -1",
                                "[BI] 2:17 pad status 3", "[BI] 2:17 joy sw 4" };
    char want[8192], line[AM_INREC_LINE_MAX];
    size_t wn = 0u;
    uint64_t dg;
    unsigned i;
    am_bh_t b;
    const char *got;
    want[0] = '\0';
#define APP(s_) do { size_t l_ = strlen(s_); memcpy(want + wn, (s_), l_); wn += l_; want[wn++] = '\r'; want[wn++] = '\n'; want[wn] = '\0'; } while (0)
    APP("# scenario golden");
    want[wn - 2] = '\n'; wn--; want[wn] = '\0';           /* the label is the test's own line: no '\r' */
    for (i = 0u; i < 2u; i++) APP(f1[i]);
    memset(&b, 0, sizeof b);
    dg = AM_INREC_FNV_INIT; for (i = 0u; i < 2u; i++) dg = am_inrec_line_digest(dg, f1[i]);
    b.index = 0u; b.frame = 1u; b.first_serial = 313u; b.barriers = 1u; b.bi_count = 2u; b.bi_digest = dg; b.bk_count = 0u; b.drops = 0u; b.fold = am_inrec_bh_fold(AM_INREC_FNV_INIT, bar_hash(1u));
    (void)am_inrec_bh_format(line, sizeof line, &b); APP(line);
    for (i = 0u; i < 8u; i++) APP(f2[i]);
    dg = AM_INREC_FNV_INIT; for (i = 0u; i < 8u; i++) dg = am_inrec_line_digest(dg, f2[i]);
    b.index = 1u; b.frame = 2u; b.first_serial = 626u; b.bi_count = 8u; b.bi_digest = dg; b.fold = am_inrec_bh_fold(AM_INREC_FNV_INIT, bar_hash(2u));
    (void)am_inrec_bh_format(line, sizeof line, &b); APP(line);
#undef APP
    run_script("golden", hs_golden, 0, 0u);
    hb();                                                 /* field 3, empty: its barrier closes field 2's partition, whose [BH] is the second typed line */
    bh_drain();
    got = g_cap;
    GCHK(g_capn == wn && memcmp(got, want, wn) == 0, "the typed golden: the [BI] lines of fields 1-2 and their two [BH] lines (bi_count 2 and 8, the digests over the typed lines, the fold over one barrier), %zu bytes", wn);
    if (!(g_capn == wn && memcmp(got, want, wn) == 0)) printf("    got (%zu bytes):\n%.*s\n    want (%zu bytes):\n%s\n", g_capn, (int)g_capn, got, wn, want);
}

/* ================= random sequences of the four device kinds ======================================================================= */
static uint32_t g_r;
static uint32_t rr(void) { g_r ^= g_r << 13; g_r ^= g_r >> 17; g_r ^= g_r << 5; return g_r; }
static void random_script(uint32_t seed, hstep_t *rs)
{
    uint32_t i, n = 0u, j;
    int km = 0, mm = 0, pk = PADK_NONE;
    g_r = seed * 2246822519u + 13u;
    for (i = 0u; i < 300u; i++) {
        uint32_t r = rr() % 100u;
        hstep_t st; memset(&st, 0, sizeof st);
        if (r < 6u) { st.op = km ? H_KUNMOUNT : H_KMOUNT; km = !km; }
        else if (r < 12u) { st.op = mm ? H_MUNMOUNT : H_MMOUNT; mm = !mm; }
        else if (r < 18u) { if (pk != PADK_NONE) { st.op = H_PUNMOUNT; pk = PADK_NONE; } else if (rr() & 1u) { st.op = H_CMOUNT; pk = PADK_CPRO; } else { st.op = H_GMOUNT; pk = PADK_GPD; } }
        else if (r < 40u && !km) { st.op = H_KMOUNT; km = 1; }
        else if (r < 40u) { st.op = H_KREP; st.len = 8u; if (rr() % 4u == 0u) st.r[0] = (uint8_t)(rr() & 0x23u); for (j = 0u; j < 3u; j++) if (rr() % 3u == 0u) st.r[2u + j] = (uint8_t)(0x04u + rr() % 54u); }
        else if (r < 58u) { st.op = H_MREP; st.len = (uint8_t)(3u + rr() % 3u); st.r[0] = (uint8_t)(rr() % 8u); st.r[1] = (uint8_t)rr(); st.r[2] = (uint8_t)rr(); st.r[3] = (uint8_t)rr(); st.r[4] = (uint8_t)rr(); if (rr() % 6u == 0u) st.len = (uint8_t)(rr() % 3u); }
        else if (r < 76u && pk == PADK_CPRO) { st.op = H_PREP; st.len = (rr() % 10u == 0u) ? (uint8_t)(1u + rr() % 8u) : 9u; st.r[0] = (uint8_t)(rr() % 4u); st.r[2] = (rr() % 3u == 0u) ? (uint8_t)(rr() % 9u) : 0x0Fu; for (j = 3u; j < 7u; j++) st.r[j] = (rr() % 3u == 0u) ? (uint8_t)rr() : 0x80u; }
        else if (r < 76u && pk == PADK_GPD) { st.op = H_PREP; st.len = 2u; st.r[0] = (uint8_t)(rr() % 9u); st.r[1] = (uint8_t)(rr() % 4u); }
        else if (r < 76u) { st.op = H_TICK; st.n = 1u; }
        else if (r < 90u) { st.op = H_TICK; st.n = 1u + rr() % 40u; }
        else if (r < 97u) st.op = H_BOUND;
        else st.op = H_LOSE;
        rs[n++] = st;
    }
    rs[n].op = H_END;
}

int main(int argc, char **argv)
{
    static hstep_t ks[64], rs[400];
    unsigned s;
    uint32_t seed;
    FILE *f;
    size_t i, nbi = 0u, nbh = 0u, kinds[9] = { 0 };
    static const char *kn[9] = { " key make ", " key break ", " key status ", " mouse dx ", " mouse dy ", " mouse btn 0", " mouse btn ", " joy sw ", " pad status " };
    const char *p, *e;

    if (argc != 2) { fprintf(stderr, "usage: %s <capture file>\n", argv[0]); return 4; }
#ifdef AM_CORES_USB_KBD
    printf("=== R0577 T-WIRE-H (the WIRE body: the core-3 glue, the ring, kbd_input_poll's wire body; the hash image's record sink and board_hash.c) ===\n");
#else
    printf("=== R0577 T-WIRE-H (the UART body: the Pico's units, uart0_getc_nb, kbd_input_poll's UART body; the hash image's record sink and board_hash.c) ===\n");
#endif
    golden_h();
    for (s = 0u; s < sizeof SC / sizeof SC[0]; s++) { from_r0573(SC[s].s, ks); run_script(SC[s].name, ks, 0, 0u); }
    run_script("r0574_mouse", hs_mouse, 0, 0u);
    run_script("r0574_repeat_1s", hs_repeat, 0, 0u);
    run_script("r0574_cpro", hs_cpro, 0, 0u);
    run_script("r0574_three_families", hs_three, 0, 0u);
    run_script("r0574_lost_seq", hs_lose, 0, 0u);
    run_script("r0576_gamepad", hs_gpd, 0, 0u);
    run_script("boot2_small", hs_boot2, 0, 0u);
    for (seed = 1u; seed <= 60u; seed++) {
        char nm[32];
        random_script(seed, rs);
        snprintf(nm, sizeof nm, "random_%u", seed);
        run_script(nm, rs, 1, seed);
    }
    bh_flush();
    f = fopen(argv[1], "wb");
    if (f == NULL || fwrite(g_cap, 1u, g_capn, f) != g_capn) { fprintf(stderr, "cannot write %s\n", argv[1]); return 2; }
    fclose(f);
    /* the counts: every kind of record the sitting's boot 2 makes must be exercised, or an empty comparison could pass */
    for (p = g_cap, e = g_cap + g_capn; p < e; ) {
        const char *q = memchr(p, '\n', (size_t)(e - p));
        size_t l = q ? (size_t)(q - p) : (size_t)(e - p);
        char ln[AM_INREC_LINE_MAX + 8];
        if (l >= sizeof ln) l = sizeof ln - 1u;
        memcpy(ln, p, l); ln[l] = '\0';
        if (l > 0u && ln[l - 1u] == '\r') ln[--l] = '\0';
        if (strncmp(ln, "[BI] ", 5u) == 0) {
            nbi++;
            if (strstr(ln, kn[0])) kinds[0]++;
            else if (strstr(ln, kn[1])) kinds[1]++;
            else if (strstr(ln, kn[2])) kinds[2]++;
            else if (strstr(ln, kn[3])) kinds[3]++;
            else if (strstr(ln, kn[4])) kinds[4]++;
            else if (l > strlen(kn[5]) && strcmp(ln + l - strlen(kn[5]), kn[5]) == 0) kinds[5]++;
            else if (strstr(ln, kn[6])) kinds[6]++;
            else if (strstr(ln, kn[7])) kinds[7]++;
            else if (strstr(ln, kn[8])) kinds[8]++;
        } else if (strncmp(ln, "[BH] ", 5u) == 0) nbh++;
        p = q ? q + 1 : e;
    }
    printf("  [INFO] capture %zu bytes: %zu [BI] lines, %zu [BH] lines; key make %zu, key break %zu, key status %zu, mouse dx %zu, mouse dy %zu, mouse btn 0 %zu, mouse btn n %zu, joy sw %zu, pad status %zu\n",
           g_capn, nbi, nbh, kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], kinds[5], kinds[6], kinds[7], kinds[8]);
    GCHK(nbi >= 5000u && nbh >= 500u, "the capture holds at least 5,000 [BI] and 500 [BH] lines (%zu, %zu)", nbi, nbh);
    for (i = 0u; i < 9u; i++) GCHK(kinds[i] >= 20u, "at least 20 [BI] lines of kind '%s' (%zu)", kn[i], kinds[i]);
    printf("[%s] T-WIRE-H capture (%d failure(s))\n", g_fails ? "FAIL" : "PASS", g_fails);
    return g_fails ? 1 : 0;
}
