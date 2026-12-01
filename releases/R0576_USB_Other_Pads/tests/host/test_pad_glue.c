/*
 * test_pad_glue.c - R0576 Gate 3 (specs/usb_other_pads.md revision 5, OP-15.1 T-PADGLUE, T-WIRE-PAD, T-CELLS-PA; ADR-0090 A5 and ADR-0093 A2, RATIFIED 2026-11-30): the pad glue (usb_ptr.c under
 * AM_CORES_USB_PAD), the E15 call and the PADCLS record (usb_enum.c), the printer (usb_boot.c, through the fake's transcript), against R0568's fake xHCI AS R0574 EXTENDED IT (fake_xhc_p.c,
 * fake_hub_p.c, fake_p.h: R0574's files, NOT edited) with R0576's copy of the device model (fake_dev_x.c: one more kind, DK_XPAD, typed report descriptors). Built -DUSBH_HOST_FAKE=1
 * -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -DAM_CORES_USB_PAD=1. Core 0's side is R0574's: a drain of at most 16 bytes a step into the REAL am_input_bridge and the REAL pointing model.
 *   test_pad_glue glue    T-PADGLUE   the slot at E15, pk 2 through pm, the scratch map, the ID check, the OR, the deferral, unmounts, the pool, the named device through a slot, DEAD, pad_off,
 *                                     the stall and skip rows, several collections, refused interfaces, a never-mounted pipe, the PADCLS record and its order after the dump
 *   test_pad_glue wire    T-WIRE-PAD  one pad on the pool path against the RP2040's order of calls (the bare walk's map into am_pad_report_to_sw, a frame on change), and several pads against
 *                                     the OR computed by the test
 *   test_pad_glue cells   T-CELLS-PA  the deferral and the flush in every interleaving of the whole entry points with core 0's drain: every free level of the ring 0..14, three resume points
 * Expected frames are written by hand from the decoder's rules (am_pad_report.c, unedited) and SPEC OP-7; the PADCLS lines from OP-11.1's table (the same lines T-SEL types).
 * Frame tokens as R0574's T-PTR: W<hex> SW_STATE, D<hex> DEV_STATUS, ... ; core_frames() drops nothing a pad sends (the pad has no floor and no repeat).
 */
#include "fake_x.h"
#include "usb_host.h"
#include "usb_cells.h"
#include "pads_iface.h"
#include "aminds/am_packet.h"
#include "aminds/am_input_bridge.h"
#include "aminds/am_pointing_model.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_descriptor.h"
#include "am_pad_report.h"
#include "am_pad_quirk.h"
#include "am_packetizer.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#if !defined(AM_CORES_USB_PAD) || !defined(AM_CORES_USB_PTR) || !defined(AM_CORES_USB_KBD)
#error "T-PADGLUE is built with -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -DAM_CORES_USB_PAD=1"
#endif

#define S usbh_state
#define KB(i) (S.kb.kb[i])
#define PT(i) (S.ptr.pt[i])

void (*usbp_seam)(int where);                 /* R0574's seam (usb_ptr.c, host builds only): unused here */

static char tx[1u << 20];
static int g_checks, g_bad, g_scn_bad;
static const char *g_name = "";

static void chk(int ok, const char *fmt, ...)
{
    va_list ap;
    g_checks++;
    if (ok) return;
    g_bad++; g_scn_bad++;
    printf("  [FAIL] %s: ", g_name);
    va_start(ap, fmt); vprintf(fmt, ap); va_end(ap);
    printf("\n");
}
#define CHK(c, ...) chk((c) ? 1 : 0, __VA_ARGS__)

/* ---- core 0's side (R0574 T-PTR's, unchanged in substance) --------------------------------------------------------------------------------------- */
static uint8_t wire_buf[1u << 16];
static size_t wire_n;
static am_input_bridge_t br;
static am_pointing_model_t pm;
static char dummy_chipset[8];
static int drain_on, drain_max;

static void on_event(void *ctx, am_kbd_event_t ev) { (void)ctx; (void)ev; }
static void on_reset(void *ctx) { (void)ctx; }
static void on_host(void *ctx, uint8_t fn) { (void)ctx; (void)fn; }
static void on_pointing(void *ctx, am_pointing_event_t ev) { (void)ctx; (void)am_pointing_post(&pm, ev); }

static void core0_start(void)
{
    am_input_bridge_init(&br, on_event, on_reset, on_pointing, on_host, NULL);
    am_pointing_model_init(&pm);
    pm.chipset = (struct am_chipset *)(void *)dummy_chipset;
}
static void core0_drain(uint32_t max)
{
    usb_cells_t *c = fk_cells();
    uint32_t rd = __atomic_load_n(&c->kbr.rd, __ATOMIC_RELAXED), wr = __atomic_load_n(&c->kbw.wr, __ATOMIC_ACQUIRE), n = wr - rd, i;
    if (n > max) n = max;
    for (i = 0u; i < n; i++) {
        uint8_t b = c->kbw.data[(rd + i) & (USB_KBW_N - 1u)];
        if (wire_n < sizeof wire_buf) wire_buf[wire_n++] = b;
        am_input_bridge_byte(&br, b);
    }
    if (n != 0u) __atomic_store_n(&c->kbr.rd, rd + n, __ATOMIC_RELEASE);
}
static uint32_t room(void) { usb_cells_t *c = fk_cells(); return USB_KBW_N - (c->kbw.wr - c->kbr.rd); }
static void finish_drain(void) { while ((fk_cells()->kbw.wr - fk_cells()->kbr.rd) != 0u) core0_drain(16); }

static char *frames(char *out, size_t cap)
{
    size_t i, k = 0u;
    out[0] = '\0';
    for (i = 0u; i + AM_PKT_LEN <= wire_n; i += AM_PKT_LEN) {
        const uint8_t *f = wire_buf + i;
        char one[16];
        if (!am_pkt_valid(f)) snprintf(one, sizeof one, "?? ");
        else if (f[2] == AM_PKT_SW_STATE) snprintf(one, sizeof one, "W%02X ", f[3]);
        else if (f[2] == AM_PKT_DEV_STATUS) snprintf(one, sizeof one, "D%02X ", f[3]);
        else if (f[2] == AM_PKT_PTR_DX) continue;                      /* the room scenarios' filler frames (prefill_to) */
        else snprintf(one, sizeof one, "t%u:%02X ", f[2], f[3]);
        if (k + strlen(one) + 1u < cap) { memcpy(out + k, one, strlen(one) + 1u); k += strlen(one); }
    }
    if (k > 0u) out[k - 1u] = '\0';
    return out;
}
static void check_frames(const char *want)
{
    static char got[1u << 15];
    finish_drain();
    frames(got, sizeof got);
    CHK(strcmp(got, want) == 0, "frames\n      got:  %s\n      want: %s", got, want);
}

/* ---- the script (R0574 T-PTR's form) ------------------------------------------------------------------------------------------------------------- */
enum { ST_REP, ST_UNPLUG, ST_FN, ST_WAIT, ST_DRAIN };
typedef struct { int t, kind, spec, ep; const uint8_t *rp; int len; int (*pred)(void); void (*fn)(void); } step_t;
static step_t *script;
static int script_n, script_i, ready_seen, want_pads, want_ndev;
static uint64_t t0, ready_ms;
static void (*per_step)(uint64_t);

static int npk2_up(void)
{
    uint32_t w, k; int n = 0;
    for (w = 0u; w < USBH_SLOTS; w++) for (k = 0u; k < USBH_PIPES; k++) {
        const usbh_pipe_t *p = &S.s[w].p[k];
        if (S.s[w].used && p->dci != 0u && p->pk == 2u && (p->armed || p->held)) n++;
    }
    return n;
}
static int ready(void) { return S.cur.kind == J_NONE && S.qn == 0u && npk2_up() >= want_pads && (int)S.ndev >= want_ndev; }

static void hook(uint64_t ms)
{
    if (drain_on) core0_drain(drain_max);
    if (per_step != NULL) per_step(ms);
    if (script == NULL) return;
    if (!ready_seen) {
        if (ready_ms != 0u ? ms < ready_ms : !ready()) return;
        ready_seen = 1;
        t0 = ms;
    }
    while (script_i < script_n) {
        step_t *s = &script[script_i];
        if (s->kind != ST_WAIT && ms < t0 + (uint64_t)s->t) break;
        switch (s->kind) {
        case ST_REP: fk_report(s->spec, s->ep, s->rp, s->len); break;
        case ST_UNPLUG: fk_unplug(s->spec); break;
        case ST_FN: s->fn(); break;
        case ST_DRAIN: drain_on = s->spec; break;
        case ST_WAIT: if (!s->pred()) return; t0 = ms; break;
        }
        script_i++;
    }
}

/* core 0's tables before ctl.start (R0573 KB-10.1, R0574 MJ-10.1) */
enum { PTT_GOOD = 0, PTT_ABSENT, PTT_STATE2 };
static int ptt_mode;
static void prestart(usb_cells_t *c)
{
    am_pad_map_t map;
    uint32_t i;
    am_keymap_build(c->kbt.keymap, AM_KEYMAP_ISO);
    am_hostmap_build(c->kbt.hostmap);
    c->kbt.form = (uint32_t)AM_KEYMAP_ISO;
    __atomic_store_n(&c->kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);
    if (ptt_mode == PTT_ABSENT) return;
    memset(&map, 0, sizeof map);
    c->ptt.state = am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &map) && ptt_mode != PTT_STATE2 ? 1u : 2u;
    c->ptt.vid = AM_PAD_QUIRK_CPRO_VID;
    c->ptt.pid = AM_PAD_QUIRK_CPRO_PID;
    c->ptt.maplen = (uint32_t)sizeof map;
    for (i = 0u; i < (uint32_t)sizeof map; i++) c->ptt.map[i] = ((const uint8_t *)&map)[i];
    __atomic_store_n(&c->ptt.magic, USB_PTT_MAGIC, __ATOMIC_RELEASE);
}

static void base(fu_scenario_t *s)
{
    memset(s, 0, sizeof *s);
    s->psic = 1; s->psi[0] = 0x01E00023u; s->psi[1] = 0u; s->next_dw = 8; s->ppc = 1; s->run_ms = 5000; s->ndev = 0;
    memset(fx, 0, sizeof fx);
}
static int add(fu_scenario_t *s, int kind, int port, int at_ms)
{
    int i = s->ndev++;
    s->dev[i] = (fu_devspec_t){ kind, 0, port, at_ms, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    return i;
}
static int xadd(fu_scenario_t *s, int port, int at_ms, uint16_t vid, uint16_t pid)       /* a DK_XPAD device; its interfaces by xif() */
{
    int i = add(s, DK_XPAD, port, at_ms);
    fx[i].vid = vid; fx[i].pid = pid; fx[i].nif = 0;
    return i;
}
static void xif(int dev, int c1, int c2, const uint8_t *d, int len, int mps)
{
    fx_if_t *f = &fx[dev].ifs[fx[dev].nif++];
    f->cls[0] = 3u; f->cls[1] = (uint8_t)c1; f->cls[2] = (uint8_t)c2; f->desc = d; f->len = len; f->mps = mps; f->rd_stall = 0; f->drop_at_rd = 0;
}

static void run(fu_scenario_t *sc, step_t *st, int n)
{
    memset(wire_buf, 0, sizeof wire_buf); wire_n = 0u;
    core0_start();
    script = st; script_n = n; script_i = 0; ready_seen = 0; t0 = 0u;
    drain_on = 1; drain_max = 16;
    fk_prestart = prestart;
    fk_hook = hook;
    fu_run(sc, tx, sizeof tx);
}
static int has(const char *s) { return strstr(tx, s) != NULL; }
static int count(const char *s) { int n = 0; const char *p = tx; while ((p = strstr(p, s)) != NULL) { n++; p += strlen(s); } return n; }
static int ntok(const char *h, const char *t) { int n = 0; const char *p = h; size_t l = strlen(t); while ((p = strstr(p, t)) != NULL) { if ((p == h || p[-1] == ' ') && (p[l] == ' ' || p[l] == 0)) n++; p += l; } return n; }

#define REPB(t_, sp, ep_, arr) { (t_), ST_REP, (sp), (ep_), (arr), (int)sizeof(arr), NULL, NULL }
#define UNPLUG(t_, sp) { (t_), ST_UNPLUG, (sp), 0, NULL, 0, NULL, NULL }
#define FN(t_, f_) { (t_), ST_FN, 0, 0, NULL, 0, NULL, (f_) }
#define WAIT(p_) { 0, ST_WAIT, 0, 0, NULL, 0, (p_), NULL }
#define DRAIN(t_, on) { (t_), ST_DRAIN, (on), 0, NULL, 0, NULL, NULL }
#define NSTEP(a) ((int)(sizeof(a) / sizeof((a)[0])))

static void no_violations(void) { CHK(fu_violations()[0] == '\0', "violations:\n%s", fu_violations()); }

/* the wire's identity IP1 over the live counters (R0574 MJ-12.4; under the option the flush and the recompute frames are counted in pd_chg, OP-11.4) */
static void ip1_live(void)
{
    uint32_t sum = KB(KB_FR) + PT(PT_FR) + PT(PT_FLOOR) + PT(PT_STAT) + PT(PT_MOUNT) + PT(PT_UNMOUNT) + PT(PD_CHG) + PT(PD_MOUNT) + PT(PD_UNMOUNT) + PT(PD_UNSUP);
    CHK(KB(KB_WR) == 5u * sum, "IP1: kb_wr %u != 5 * %u", KB(KB_WR), sum);
}
/* IPX1-IPX5 (OP-11.4) on the live words, and the PADCLS records of the transcript = px_walk (OP-11.5) */
static void ipx(void)
{
    CHK(PX(TX_WALK) == PX(TX_DRV) + PX(TX_NOTJOY) + PX(TX_STRUCT) + PX(TX_OTHER) + PX(TX_FULL), "IPX1: walk %u drv %u notjoy %u struct %u other %u full %u", PX(TX_WALK), PX(TX_DRV),
        PX(TX_NOTJOY), PX(TX_STRUCT), PX(TX_OTHER), PX(TX_FULL));
    CHK(PX(TX_MOUNT) >= PX(TX_UNMOUNT) && PX(TX_MOUNT) - PX(TX_UNMOUNT) <= 8u, "IPX2: mount %u unmount %u", PX(TX_MOUNT), PX(TX_UNMOUNT));
    CHK(PT(PD_CHG) <= PT(PD_REP) + PX(TX_FLUSH) + PX(TX_UNMOUNT), "IPX3: pd_chg %u pd_rep %u flush %u unmount %u", PT(PD_CHG), PT(PD_REP), PX(TX_FLUSH), PX(TX_UNMOUNT));
    CHK(PX(TX_OR) <= PT(PD_CHG), "IPX4: or %u pd_chg %u", PX(TX_OR), PT(PD_CHG));
    CHK(PX(TX_FLUSH) <= PX(TX_DEFER), "IPX5: flush %u defer %u", PX(TX_FLUSH), PX(TX_DEFER));
    CHK(count("[USBH] padcls ") == (int)PX(TX_WALK), "PADCLS records %d != px_walk %u", count("[USBH] padcls "), PX(TX_WALK));
}
static void healthy(void)
{
    usb_cells_t *c = fk_cells();
    finish_drain();
    CHK(c->kbw.wr == KB(KB_WR), "wr %u != kb_wr %u", c->kbw.wr, KB(KB_WR));
    ip1_live();
    ipx();
    CHK(br.bad_frame == 0u && br.bad_sync == 0u && br.seq_gaps == 0u, "bridge bad_frame %u bad_sync %u seq_gaps %u", br.bad_frame, br.bad_sync, br.seq_gaps);
    CHK(PT(PD_DROP) == 0u && PT(PD_LOST) == 0u && PT(PD_UNSUP) == 0u, "pd_drop %u pd_lost %u pd_unsup %u", PT(PD_DROP), PT(PD_LOST), PT(PD_UNSUP));
}
static int slots_used(void) { int i, n = 0; for (i = 0; i < NSLOTS; i++) n += SLOT_USED(i) ? 1 : 0; return n; }
static usbh_pipe_t *pipe_if(int ws_dev_kind_unused, uint32_t ifn)       /* the first configured pipe of interface ifn of any device with pk 2 or pm != 0 */
{
    uint32_t w, k;
    (void)ws_dev_kind_unused;
    for (w = 0u; w < USBH_SLOTS; w++) for (k = 0u; k < USBH_PIPES; k++)
        if (S.s[w].used && S.s[w].p[k].dci != 0u && S.s[w].p[k].ifn == ifn && (S.s[w].p[k].pk == 2u || S.s[w].p[k].pm != 0u)) return &S.s[w].p[k];
    return NULL;
}
/* the PADCLS line of interface `ifn`, from " coll=" to " dt=" exclusive, and its dt ticks */
static int padcls_of(int nth, char *out, size_t cap, uint32_t *ticks)
{
    const char *p = tx, *q, *e;
    int k = 0;
    while ((p = strstr(p, "[USBH] padcls ")) != NULL) {
        if (k++ == nth) {
            q = strstr(p, " coll=");
            e = strstr(p, " dt=");
            if (q == NULL || e == NULL) return 0;
            snprintf(out, cap, "%.*s", (int)(e - q - 1), q + 1);
            if (ticks != NULL) *ticks = (uint32_t)strtoul(e + 4, NULL, 10);
            return 1;
        }
        p++;
    }
    return 0;
}
static int padcls_rest(int nth, char *out, size_t cap)         /* the part after dt=<ticks>/<us> : " f=0x.." */
{
    const char *p = tx, *e;
    int k = 0;
    while ((p = strstr(p, "[USBH] padcls ")) != NULL) {
        if (k++ == nth) {
            e = strstr(p, " f=");
            if (e == NULL) return 0;
            snprintf(out, cap, "%.6s", e + 1);
            return 1;
        }
        p++;
    }
    return 0;
}
static void want_padcls(int nth, const char *want_no_f, const char *want_f)
{
    char got[256], f[16];
    uint32_t tk = 0u;
    CHK(padcls_of(nth, got, sizeof got, &tk) && strcmp(got, want_no_f) == 0, "PADCLS #%d\n      got:  %s\n      want: %s", nth, got, want_no_f);
    CHK(padcls_rest(nth, f, sizeof f) && strcmp(f, want_f) == 0, "PADCLS #%d f: %s want %s", nth, f, want_f);
    CHK(tk <= PX(TX_DTMAX), "PADCLS #%d dt %u above px_dt_max %u", nth, tk, PX(TX_DTMAX));
}

/* ---- the corpus (typed; the same bytes as T-SEL's entries of the same name) ---------------------------------------------------------------------- */
#define GPT 0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x75, 0x04, 0x95, 0x01, 0x81, 0x01
#define BT2 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0x75, 0x06, 0x95, 0x01, 0x81, 0x01
static const uint8_t GPD[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, GPT, BT2, 0xC0 };                       /* 49 bytes: byte 0 hat (0..7) + 4 const, byte 1 buttons at bits 8, 9 */
static const uint8_t GPD1[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x85, 0x01, GPT, BT2, 0xC0 };         /* 51 bytes: the same under Report ID 1 */
static const uint8_t TWOID[] = { 0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x85, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0x95, 0x06,
    0x81, 0x01, 0x85, 0x02, 0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x75, 0x04, 0x81, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01,
    0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0xC0 };                                                            /* 65 bytes: report 1 = [01 btn], report 2 = [02 hat btn] */
static const uint8_t TWOCOLL[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x85, 0x01, 0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x05, 0x09, 0x19, 0x01,
    0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0xC0, 0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x85, 0x02, 0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x75, 0x04,
    0x95, 0x01, 0x81, 0x42, 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0xC0 };   /* 78 bytes: collection 0 (ID 1: hat 0-3, buttons 4, 5) driven, collection 1 (ID 2) counted */
static const uint8_t RECV1[] = {                                                                          /* the receiver's if1, 177 bytes, typed from logs/r0574_s3b_f.log */
    0x05,0x0c,0x09,0x01,0xa1,0x01,0x85,0x03,0x19,0x00,0x2a,0x3c,0x03,0x15,0x00,0x26,0x3c,0x03,0x95,0x01,0x75,0x10,0x81,0x00,0xc0,0x05,0x01,0x09,0x80,0xa1,0x01,0x85,0x02,0x05,0x01,0x19,0x81,
    0x29,0x83,0x15,0x00,0x25,0x01,0x95,0x03,0x75,0x01,0x81,0x02,0x95,0x01,0x75,0x05,0x81,0x01,0xc0,0x05,0x01,0x09,0x06,0xa1,0x01,0x85,0x01,0x05,0x07,0x15,0x00,0x25,0x01,0x19,0x00,0x29,0x77,
    0x95,0x78,0x75,0x01,0x81,0x02,0xc0,0x05,0x01,0x09,0x02,0xa1,0x01,0x85,0x06,0x09,0x01,0xa1,0x00,0x05,0x09,0x15,0x00,0x25,0x01,0x19,0x01,0x29,0x05,0x75,0x01,0x95,0x05,0x81,0x02,0x95,0x03,
    0x81,0x01,0x05,0x01,0x16,0x01,0x80,0x26,0xff,0x7f,0x09,0x30,0x09,0x31,0x75,0x10,0x95,0x02,0x81,0x06,0x15,0x81,0x25,0x7f,0x09,0x38,0x75,0x08,0x95,0x01,0x81,0x06,0x05,0x0c,0x0a,0x38,0x02,
    0x95,0x01,0x81,0x06,0xc0,0xc0,0x06,0xff,0xff,0x09,0x01,0xa1,0x01,0x85,0x05,0x09,0x01,0x15,0x00,0x26,0xff,0x00,0x75,0x08,0x95,0x03,0x81,0x02,0xc0 };
static const uint8_t RECV2[] = { 0x06,0xff,0xff,0x09,0x02,0xa1,0x01,0x09,0x02,0x15,0x80,0x25,0x7f,0x95,0x40,0x75,0x08,0xb1,0x02,0xc0 };   /* the receiver's if2, 20 bytes */
static const uint8_t MPKT[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x85, 0x01, GPT, BT2, 0xC0, 0x06, 0x00, 0xFF, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x02, 0x09, 0x01, 0x15, 0x00, 0x26, 0xFF, 0x00,
    0x75, 0x08, 0x95, 0x64, 0x81, 0x02, 0xC0 };                                                            /* probe C: a vendor report ID 2 of 101 bytes beside the gamepad ID 1: MULTIPKT rid=2 at MPS 64 */
static const uint8_t FBIG[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x06, 0x00, 0xFF, 0x09, 0x01, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x96, 0x00, 0x01, 0x81, 0x02, GPT, BT2, 0xC0 };   /* count 256: FIELDBIG */
static const uint8_t XY8[] = { 0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x09, 0x30, 0x09, 0x31, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02, BT2, 0xC0 };   /* X/Y 0..255 at 0, 8; buttons 16, 17 */
static const uint8_t S16[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x01, 0x80, 0x26, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02, BT2, 0xC0 };    /* signed 16-bit X/Y */
static const uint8_t H18[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x09, 0x39, 0x15, 0x01, 0x25, 0x08, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00,
    0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0x75, 0x02, 0x95, 0x01, 0x81, 0x01, 0xC0 };            /* a hat 1..8 at 0-3, buttons 4, 5 */

/* GPD's reports: byte 0 the hat (8 = outside the range: centred), byte 1 the buttons */
static const uint8_t G_N[] = { 0x08, 0x00 }, G_F[] = { 0x00, 0x00 }, G_R[] = { 0x02, 0x00 }, G_L[] = { 0x06, 0x00 }, G_B1[] = { 0x08, 0x01 }, G_LB1[] = { 0x06, 0x01 };
/* GPD1's (with the ID byte 1) and TWOID's */
static const uint8_t G1_F[] = { 0x01, 0x00, 0x00 }, G1_N[] = { 0x01, 0x08, 0x00 };
static const uint8_t T_ID1[] = { 0x01, 0x03 }, T_ID2_F3[] = { 0x02, 0x00, 0x03 }, T_ID2_N[] = { 0x02, 0x08, 0x00 }, T_ID3[] = { 0x03, 0x00, 0x03 };
/* TWOCOLL's: report 1 = [01, hat(0-3) | buttons (4, 5)], report 2 = [02, ...] */
static const uint8_t C_ID1_F3[] = { 0x01, 0x30 }, C_ID1_N[] = { 0x01, 0x08 }, C_ID2_F3[] = { 0x02, 0x30 };
/* the Competition Pro's (MJ-7.8) */
static const uint8_t PL[] = { 0x00, 0x00, 0x0F, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00 }, PN[] = { 0x00, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t RX[] = { 0x55, 0x66, 0x77, 0x00, 0x11, 0x22, 0x33, 0x44 };                           /* a receiver interface's report (any bytes: never decoded) */

static void arm_guard(void) { S.guard = 1u; }
#define VID_X 0x1209u                         /* the fake's own VID (R0568's convention), NOT the named device's */

/* ================================================================== T-PADGLUE ================================================================== */
/* one generic pad: E15 dumps then walks (one PADCLS after the rdesc records), the slot, pk 2 through pm, the first mount 0x03, a frame on change only, the unplug 0x02 and no SW_STATE(0) */
static uint32_t snap_pm;
static int snap_slot;
static void snap(void) { usbh_pipe_t *p = pipe_if(0, 0u); snap_pm = p != NULL ? p->pm : 0u; snap_slot = slots_used(); }
static void scn_one(void)
{
    fu_scenario_t sc; int d;
    step_t st[] = { FN(0, snap), REPB(20, 0, 1, G_N), REPB(40, 0, 1, G_F), REPB(60, 0, 1, G_B1), REPB(80, 0, 1, G_LB1), REPB(100, 0, 1, G_N), REPB(120, 0, 1, G_R), UNPLUG(300, 0) };
    const char *pr, *pc;
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); want_pads = 1; want_ndev = 1;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W01 W10 W14 W00 W08 D02");
    want_padcls(0, "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=49/70 mps=8", "f=0x19");
    pr = strstr(tx, "[USBH] rdesc "); pc = strstr(tx, "[USBH] padcls ");
    CHK(pr != NULL && pc != NULL && pr < pc && strstr(pc, "[USBH] rdesc ") == NULL, "E15's order: the rdesc dump, then the PADCLS record (OP-6.2)");
    CHK(snap_pm == 1u && snap_slot == 1, "at the first report: pm %u (want slot 0 + 1), slots used %d", snap_pm, snap_slot);
    CHK(PX(TX_WALK) == 1u && PX(TX_DRV) == 1u && PX(TX_MOUNT) == 1u && PX(TX_UNMOUNT) == 1u && PX(TX_RID) == 0u && PX(TX_DEFER) == 0u, "px walk %u drv %u mount %u unmount %u",
        PX(TX_WALK), PX(TX_DRV), PX(TX_MOUNT), PX(TX_UNMOUNT));
    CHK(PT(PD_REP) == 6u && PT(PD_CHG) == 5u && PT(PD_MOUNT) == 1u && PT(PD_UNMOUNT) == 1u && PT(PD_OTHER) == 0u, "pd rep %u chg %u mount %u unmount %u other %u (want 6 5 1 1 0)",
        PT(PD_REP), PT(PD_CHG), PT(PD_MOUNT), PT(PD_UNMOUNT), PT(PD_OTHER));
    CHK(slots_used() == 0 && COMB() == 0u && SENT() == 0u && DIRTY() == 0u, "after the unplug: slots %d comb %u sent %u dirty %u", slots_used(), COMB(), SENT(), DIRTY());
    CHK(!pm.sw_present && pm.sw == 0u, "model after 0x02: present %d sw %u", (int)pm.sw_present, pm.sw);
    CHK(fu_rd_requests(DK_XPAD) == 1, "report-descriptor requests %d", fu_rd_requests(DK_XPAD));
}

/* the receiver-like interfaces (the real 177 and 20 bytes, mps 16 and 8): NOTJOY twice, pk 0, pd_other, armed, counted and dropped, NO frame (not even 0x06) */
static void scn_recv(void)
{
    fu_scenario_t sc; int d;
    step_t st[] = { REPB(20, 0, 1, RX), REPB(40, 0, 2, RX), REPB(60, 0, 1, RX) };
    base(&sc); d = xadd(&sc, 3, 300, 0x3151u, 0x4011u); xif(d, 0, 0, RECV1, (int)sizeof RECV1, 16); xif(d, 0, 0, RECV2, (int)sizeof RECV2, 8);
    want_pads = 0; want_ndev = 1; ready_ms = 2500u;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("");
    want_padcls(0, "coll=0/0 verdict=notjoy app=c:1 rid=0 cand=0 extra=0 len=177/0 mps=16", "f=0x00");
    want_padcls(1, "coll=0/0 verdict=notjoy app=ffff:2 rid=0 cand=0 extra=0 len=20/0 mps=8", "f=0x00");
    CHK(PX(TX_WALK) == 2u && PX(TX_NOTJOY) == 2u && PX(TX_MOUNT) == 0u && PT(PD_OTHER) == 2u && slots_used() == 0, "walk %u notjoy %u mount %u other %u slots %d",
        PX(TX_WALK), PX(TX_NOTJOY), PX(TX_MOUNT), PT(PD_OTHER), slots_used());
}

/* OP-6.3: a driven pad mounted, then a receiver-like device walked and refused: the pad's slot and decode unchanged (the walk's target is the scratch map). The receiver-like interfaces are NOTJOY
 * (refused before any walk); the third interface, a joystick collection whose cross is four D-pad usages (STRUCT: the walk RUNS and fails), is the case that reaches the walk - added after the
 * first mutant run (G01, the walk into slot 0, survived on the NOTJOY interfaces alone) */
static const uint8_t DPADS[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x05, 0x01, 0x09, 0x90, 0x09, 0x91, 0x09, 0x92, 0x09, 0x93, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x04, 0x81, 0x02, BT2, 0xC0 };
static uint8_t map_before[sizeof(am_pad_map_t)];
static void keep_map(void) { memcpy(map_before, &SLOT_MAP(0), sizeof map_before); }
static void scn_scratch(void)
{
    fu_scenario_t sc; int d, r;
    step_t st[] = { REPB(20, 0, 1, G_L), FN(30, keep_map), REPB(2500, 0, 1, G_LB1) };
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8);
    r = xadd(&sc, 3, 1200, 0x3151u, 0x4011u); xif(r, 0, 0, RECV1, (int)sizeof RECV1, 16); xif(r, 0, 0, RECV2, (int)sizeof RECV2, 8); xif(r, 0, 0, DPADS, (int)sizeof DPADS, 8);
    want_pads = 1; want_ndev = 1; sc.run_ms = 6000;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W04 W14");
    CHK(memcmp(map_before, &SLOT_MAP(0), sizeof map_before) == 0, "the pad's slot map changed while another interface was walked");
    CHK(PX(TX_WALK) == 4u && PX(TX_DRV) == 1u && PX(TX_NOTJOY) == 2u && PX(TX_STRUCT) == 1u && pm.sw == 0x14u, "walk %u drv %u notjoy %u struct %u model sw %u", PX(TX_WALK), PX(TX_DRV),
        PX(TX_NOTJOY), PX(TX_STRUCT), pm.sw);
}

/* the OR of two pads (his D3 a), both mount orders; one 0x03 for both */
static void scn_or2(int reverse)
{
    fu_scenario_t sc; int a, b;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_B1), REPB(60, 0, 1, G_N), REPB(80, 1, 1, G_N), REPB(100, 1, 1, G_R), REPB(120, 0, 1, G_L) };
    base(&sc);
    a = xadd(&sc, 1, reverse ? 900 : 300, VID_X, 0x0001u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, reverse ? 300 : 900, VID_X, 0x0002u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    want_pads = 2; want_ndev = 2;
    run(&sc, st, NSTEP(st)); healthy();
    /* A fwd 01 -> 01; B fire -> 11 (OR: px_or); A centre -> 10 (OR: B's fire); B centre -> 00; B right -> 08; A left -> 0C (OR) */
    check_frames("D03 W01 W11 W10 W00 W08 W0C");
    CHK(PX(TX_MOUNT) == 2u && PT(PD_MOUNT) == 1u && PX(TX_OR) == 3u, "mount %u pd_mount %u (one 0x03 for two pads) px_or %u (want 3)", PX(TX_MOUNT), PT(PD_MOUNT), PX(TX_OR));
    CHK(pm.sw == 0x0Cu, "model sw %u", pm.sw);
}
static void scn_or2_ab(void) { scn_or2(0); }
static void scn_or2_ba(void) { scn_or2(1); }

/* OP-7.6: a non-last unmount recomputes (a held fire of the pad that left is released); the last sends 0x02 and NO SW_STATE(0); both unmount orders */
static void scn_unplug_order(int b_first)
{
    fu_scenario_t sc; int a, b;
    step_t st1[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_B1), UNPLUG(200, 0), UNPLUG(600, 1) };
    step_t st2[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_B1), UNPLUG(200, 1), UNPLUG(600, 0) };
    base(&sc);
    a = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, 300, VID_X, 0x0002u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    want_pads = 2; want_ndev = 2;
    if (b_first) run(&sc, st2, NSTEP(st2)); else run(&sc, st1, NSTEP(st1));
    healthy();
    check_frames(b_first ? "D03 W01 W11 W01 D02" : "D03 W01 W11 W10 D02");
    CHK(PX(TX_UNMOUNT) == 2u && PT(PD_UNMOUNT) == 1u && slots_used() == 0, "unmount %u pd_unmount %u slots %d", PX(TX_UNMOUNT), PT(PD_UNMOUNT), slots_used());
    CHK(!pm.sw_present && pm.sw == 0u, "model present %d sw %u", (int)pm.sw_present, pm.sw);
}
static void scn_unplug_ab(void) { scn_unplug_order(0); }
static void scn_unplug_ba(void) { scn_unplug_order(1); }

/* three pads, every interface of one device a pad: the OR and the unmounts B, A, C */
static void scn_or3(void)
{
    fu_scenario_t sc; int a, b, c;
    step_t st[] = { REPB(20, 0, 1, G_L), REPB(40, 1, 1, G_F), REPB(60, 2, 1, G_B1), UNPLUG(200, 1), UNPLUG(500, 0), UNPLUG(800, 2) };
    base(&sc);
    a = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, 300, VID_X, 0x0002u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    c = xadd(&sc, 3, 300, VID_X, 0x0003u); xif(c, 0, 0, GPD, (int)sizeof GPD, 8);
    want_pads = 3; want_ndev = 3;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W04 W05 W15 W14 W10 D02");
    CHK(PX(TX_MOUNT) == 3u && PX(TX_UNMOUNT) == 3u && slots_used() == 0, "mount %u unmount %u slots %d", PX(TX_MOUNT), PX(TX_UNMOUNT), slots_used());
}

/* the Report ID check (OP-7.3 (d)): a report of another ID is counted px_rid and nothing else; the slot's own ID is decoded */
static void scn_rid(void)
{
    fu_scenario_t sc; int d;
    step_t st[] = { REPB(20, 0, 1, T_ID1), REPB(40, 0, 1, T_ID2_F3), REPB(60, 0, 1, T_ID1), REPB(80, 0, 1, T_ID3), REPB(100, 0, 1, T_ID2_N) };
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0004u); xif(d, 0, 0, TWOID, (int)sizeof TWOID, 8); want_pads = 1; want_ndev = 1;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W31 W00");
    want_padcls(0, "coll=0/1 verdict=driven app=1:4 rid=2 cand=2 extra=0 len=65/84 mps=8", "f=0x19");
    CHK(PX(TX_RID) == 3u && PT(PD_REP) == 2u, "px_rid %u pd_rep %u (want 3 foreign reports, 2 decoded)", PX(TX_RID), PT(PD_REP));
    CHK(PX(TX_PRJ) == 1u, "px_prj %u (the projection rewrote report 1's Inputs)", PX(TX_PRJ));
}

/* several joystick collections in one interface (OP-4.5, his Domanda 7 b): ONE record, extra 1, px_coll 1; collection 0's reports decoded, collection 1's counted px_rid */
static void scn_multicoll(void)
{
    fu_scenario_t sc; int d;
    step_t st[] = { REPB(20, 0, 1, C_ID2_F3), REPB(40, 0, 1, C_ID1_F3), REPB(60, 0, 1, C_ID1_N) };
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0005u); xif(d, 0, 0, TWOCOLL, (int)sizeof TWOCOLL, 8); want_pads = 1; want_ndev = 1;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W31 W00");
    want_padcls(0, "coll=0/2 verdict=driven app=1:5 rid=1 cand=1 extra=1 len=78/60 mps=8", "f=0x19");
    CHK(PX(TX_COLL) == 1u && PX(TX_RID) == 1u && count("[USBH] padcls ") == 1, "px_coll %u px_rid %u records %d", PX(TX_COLL), PX(TX_RID), count("[USBH] padcls "));
}

/* refused interfaces (MULTIPKT for a report longer than the MPS, FIELDBIG) are never mounted and never armed as pads: pk 0, pd_other, no frame */
static void scn_refused(void)
{
    fu_scenario_t sc; int d;
    step_t st[] = { REPB(20, 0, 1, G1_F), REPB(40, 0, 2, G_F) };
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0006u); xif(d, 0, 0, MPKT, (int)sizeof MPKT, 64); xif(d, 0, 0, FBIG, (int)sizeof FBIG, 64);
    want_pads = 0; want_ndev = 1; ready_ms = 2500u;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("");
    want_padcls(0, "coll=0/1 verdict=multipkt app=1:5 rid=2 cand=1 extra=0 len=74/0 mps=64", "f=0x00");
    want_padcls(1, "coll=0/1 verdict=fieldbig app=1:5 rid=0 cand=1 extra=0 len=65/0 mps=64", "f=0x00");      /* this fixture carries GPT and BT2 (65 bytes), not T-SEL count256 (53) */
    CHK(PX(TX_OTHER) == 2u && PX(TX_MOUNT) == 0u && PT(PD_OTHER) == 2u && slots_used() == 0 && PT(PD_REP) == 0u, "other %u mount %u pd_other %u slots %d pd_rep %u",
        PX(TX_OTHER), PX(TX_MOUNT), PT(PD_OTHER), slots_used(), PT(PD_REP));
}

/* the DEFERRAL (OP-7.5): the ring held at every free level 0..4 (less than one 5-byte frame), the word stored, no frame, dirty; a release while held is not stuck; flushed by hold_poll */
static uint32_t pre_level;
static void put_filler(void)
{
    usb_cells_t *c = fk_cells();
    uint8_t f[AM_PKT_LEN];
    uint32_t wr = KB(KB_WR), i;
    am_pkt_encode(f, S.kb.pk.seq, AM_PKT_PTR_DX, 0u);               /* a valid PTR_DX(0) with the packetizer's own SEQ: no gap, no change in the model */
    S.kb.pk.seq = (uint8_t)(S.kb.pk.seq + 1u);
    for (i = 0u; i < AM_PKT_LEN; i++) c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = f[i];
    KB(KB_WR) = wr + AM_PKT_LEN;
    __atomic_store_n(&c->kbw.wr, wr + AM_PKT_LEN, __ATOMIC_RELEASE);
}
/* the ring's free bytes made EXACTLY free_target while core 0 is stopped: whole filler frames (the producer's), and core 0 reading 1-4 bytes where a whole frame would overshoot
 * (a partial read is ordinary for the bridge's byte stream) */
static void prefill_to(uint32_t free_target)
{
    while (room() > free_target && room() >= AM_PKT_LEN) put_filler();
    if (room() > free_target) {                                         /* free_target < room < 5: read L + 5 - room bytes, then one more frame */
        core0_drain(free_target + AM_PKT_LEN - room());
        put_filler();
    }
    if (room() < free_target) core0_drain(free_target - room());
}
static void fill(void) { prefill_to(pre_level); }
static int still_held_seen, defer_at_release;
static void watch_defer(uint64_t ms) { (void)ms; if (DIRTY()) still_held_seen = 1; }
static void note_defer(void) { defer_at_release = (int)PX(TX_DEFER); }
static void scn_defer_level(uint32_t level, int release)
{
    fu_scenario_t sc; int d;
    step_t st1[] = { DRAIN(0, 0), FN(10, fill), REPB(20, 0, 1, G_F), FN(60, note_defer), REPB(80, 0, 1, G_N), DRAIN(200, 1) };
    step_t st2[] = { DRAIN(0, 0), FN(10, fill), REPB(20, 0, 1, G_F), FN(60, note_defer), DRAIN(200, 1) };
    static char f[4096];
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); want_pads = 1; want_ndev = 1;
    pre_level = level; still_held_seen = 0; per_step = watch_defer;
    if (release) run(&sc, st1, NSTEP(st1)); else run(&sc, st2, NSTEP(st2));
    finish_drain();
    frames(f, sizeof f);
    CHK(still_held_seen, "level %u: the dirty flag was never seen set", level);
    CHK(defer_at_release == 1 && PX(TX_DEFER) == 1u && PX(TX_FLUSH) == 1u && DIRTY() == 0u, "level %u: defer %u (at the release %d) flush %u dirty %u (want 1 1 1 0)", level, PX(TX_DEFER),
        defer_at_release, PX(TX_FLUSH), DIRTY());
    if (release) {
        CHK(strcmp(f, "D03 W01 W00") == 0 && pm.sw == 0u, "level %u, a press deferred then a release: frames %s model sw %u (want D03 W01 W00: the pad pipe was held, the press flushed BEFORE the re-arm, then the release)",
            level, f, pm.sw);
    } else {
        CHK(strcmp(f, "D03 W01") == 0 && pm.sw == 0x01u, "level %u, a deferred press: frames %s model sw %u (want D03 W01, flushed)", level, f, pm.sw);
    }
    CHK(PT(PD_LOST) == 0u && PT(PD_DROP) == 0u && br.seq_gaps == 0u, "level %u: lost %u drop %u seq gaps %u (no report discarded, no SEQ spent without room)", level, PT(PD_LOST),
        PT(PD_DROP), br.seq_gaps);
    ipx();
}
static void scn_defer(void) { uint32_t l; for (l = 0u; l <= 4u; l++) { scn_defer_level(l, 0); scn_defer_level(l, 1); } }

/* a deferred word that RETURNS to last_sent before the flush sends nothing (px_flush counts the clearing, N2-7): pad A pressed while the ring is full (deferred, dirty), then A leaves while B
 * stays (a non-last unmount: the combined word recomputed, B's 0 = last sent); hold_poll clears dirty, no frame; the guest never saw the press */
static void scn_defer_return(void)
{
    fu_scenario_t sc; int a, b;
    step_t st[] = { DRAIN(0, 0), FN(10, fill), REPB(20, 0, 1, G_F), UNPLUG(60, 0), DRAIN(400, 1) };
    base(&sc);
    a = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, 300, VID_X, 0x0002u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    want_pads = 2; want_ndev = 2; pre_level = 2u;
    run(&sc, st, NSTEP(st));
    finish_drain();
    check_frames("D03");
    CHK(PX(TX_DEFER) == 1u && PX(TX_FLUSH) == 1u && DIRTY() == 0u && PX(TX_UNMOUNT) == 1u && pm.sw == 0u, "defer %u flush %u dirty %u unmount %u model sw %u (want 1 1 0 1 0)",
        PX(TX_DEFER), PX(TX_FLUSH), DIRTY(), PX(TX_UNMOUNT), pm.sw);
    ipx();
}

/* the named device through a slot: never asked, never walked, the same frames as R0574 */
static void scn_named(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, PL), REPB(40, 0, 1, PN) };
    base(&sc); add(&sc, DK_PRO, 4, 300); want_pads = 1; want_ndev = 1;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W04 W00");
    CHK(has("rd=named") && !has("[USBH] padcls ") && fu_rd_requests(DK_PRO) == 0, "named: rd=named, no PADCLS, no request");
    CHK(PX(TX_WALK) == 0u && PX(TX_MOUNT) == 1u && PT(PD_NAMED) == 1u && PT(PD_MAP) == 1u, "walk %u mount %u named %u map %u", PX(TX_WALK), PX(TX_MOUNT), PT(PD_NAMED), PT(PD_MAP));
}
static int named_slot_seen;
static void watch_named(uint64_t ms) { usbh_pipe_t *p; uint32_t w, k; (void)ms; for (w = 0u; w < USBH_SLOTS; w++) for (k = 0u; k < USBH_PIPES; k++) { p = &S.s[w].p[k]; if (S.s[w].used && p->pk == 2u && p->pm != 0u) named_slot_seen = 1; } }
static void scn_named_slot(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, PL) };
    base(&sc); add(&sc, DK_PRO, 4, 300); want_pads = 1; want_ndev = 1; named_slot_seen = 0; per_step = watch_named;
    run(&sc, st, NSTEP(st)); healthy();
    CHK(named_slot_seen && slots_used() == 1, "the named device's pipe takes a slot at E16 (pm != 0): seen %d slots %d", named_slot_seen, slots_used());
}

/* OP-7.10 (N-3): the named device REFUSED (ptt state 2) while a generic pad is mounted: 0x06 is NOT sent (it would clear the pad's state), px_mfull; without a generic pad: 0x06 as R0574 */
static void scn_named_refused(int with_generic)
{
    fu_scenario_t sc; int d;
    step_t st[] = { REPB(20, 0, 1, G_L), REPB(2600, 0, 1, G_LB1) };
    step_t st0[] = { FN(20, keep_map) };
    base(&sc); ptt_mode = PTT_STATE2;
    if (with_generic) {
        d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); add(&sc, DK_PRO, 4, 1500); want_pads = 1; want_ndev = 1; sc.run_ms = 6000;
        run(&sc, st, NSTEP(st));
        finish_drain();
        check_frames("D03 W04 W14");
        CHK(PT(PD_UNSUP) == 0u && PX(TX_MFULL) == 1u && pm.sw == 0x14u, "unsup %u mfull %u model sw %u (want 0 1 0x14)", PT(PD_UNSUP), PX(TX_MFULL), pm.sw);
    } else {
        add(&sc, DK_PRO, 4, 300); want_pads = 0; want_ndev = 1; ready_ms = 2500u;
        run(&sc, st0, NSTEP(st0));
        finish_drain();
        check_frames("D06");
        CHK(PT(PD_UNSUP) == 1u && PX(TX_MFULL) == 0u, "unsup %u mfull %u", PT(PD_UNSUP), PX(TX_MFULL));
    }
    ipx();
}
static void scn_named_refused_g(void) { scn_named_refused(1); }
static void scn_named_refused_0(void) { scn_named_refused(0); }

/* THE POOL: nine pad interfaces (three devices of three), eight DRIVEN, the ninth POOLFULL (pk 0, armed and dropped as any non-pad, pd_other); unplug a device of three and replug it:
 * its three pads take the freed slots (no leak) */
static void scn_poolfull(void)
{
    fu_scenario_t sc; int a, b, c;
    step_t st[] = { REPB(20, 0, 1, G_L), REPB(40, 2, 3, G_B1), UNPLUG(200, 0) };
    base(&sc);
    a = xadd(&sc, 1, 300, VID_X, 0x0011u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8); xif(a, 0, 0, GPD, (int)sizeof GPD, 8); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, 300, VID_X, 0x0012u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8); xif(b, 0, 0, GPD, (int)sizeof GPD, 8); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    c = xadd(&sc, 3, 300, VID_X, 0x0013u); xif(c, 0, 0, GPD, (int)sizeof GPD, 8); xif(c, 0, 0, GPD, (int)sizeof GPD, 8); xif(c, 0, 0, GPD, (int)sizeof GPD, 8);
    sc.dev[a].reconnect_ms = 300;
    want_pads = 8; want_ndev = 3; sc.run_ms = 7000;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W04 W00");                                       /* the POOLFULL interface's report (spec 2, ep 3) reaches no pad; a, holding left, leaves (non-last): W00 */
    CHK(PX(TX_WALK) == 12u && PX(TX_DRV) == 11u && PX(TX_FULL) == 1u, "walk %u drv %u full %u (want 12: nine, then three again; eleven driven; one POOLFULL)", PX(TX_WALK), PX(TX_DRV),
        PX(TX_FULL));
    CHK(count("verdict=poolfull") == 1 && count("verdict=driven") == 11, "records: poolfull %d driven %d", count("verdict=poolfull"), count("verdict=driven"));
    { char got[256]; int k, found = 0; for (k = 0; k < 12; k++) if (padcls_of(k, got, sizeof got, NULL) && strstr(got, "verdict=poolfull") != NULL) {
        found = 1; CHK(strcmp(got, "coll=0/1 verdict=poolfull app=1:5 rid=0 cand=1 extra=0 len=49/70 mps=8") == 0, "the POOLFULL line (OP-11.1's first row): %s", got); }
      CHK(found, "no POOLFULL record"); }
    CHK(PX(TX_MOUNT) == 11u && PX(TX_UNMOUNT) == 3u && slots_used() == 8 && PT(PD_OTHER) == 1u, "mount %u unmount %u slots %d pd_other %u", PX(TX_MOUNT), PX(TX_UNMOUNT), slots_used(),
        PT(PD_OTHER));
}

/* the named device when the pool is full (eight generic pads): refused at mount (px_mfull, OP-11.2), pk 0, not a walk verdict (IPX1 holds) */
static void scn_named_poolfull(void)
{
    fu_scenario_t sc; int a, b, c;
    step_t st[] = { REPB(20, 0, 1, G_R) };
    base(&sc);
    a = xadd(&sc, 1, 300, VID_X, 0x0011u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8); xif(a, 0, 0, GPD, (int)sizeof GPD, 8); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, 300, VID_X, 0x0012u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8); xif(b, 0, 0, GPD, (int)sizeof GPD, 8); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    c = xadd(&sc, 3, 300, VID_X, 0x0013u); xif(c, 0, 0, GPD, (int)sizeof GPD, 8); xif(c, 0, 0, GPD, (int)sizeof GPD, 8);
    add(&sc, DK_PRO, 4, 1500);
    want_pads = 8; want_ndev = 4; sc.run_ms = 6000;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W08");
    CHK(PX(TX_MFULL) == 1u && PX(TX_MOUNT) == 8u && PT(PD_NAMED) == 1u && PX(TX_WALK) == 8u, "mfull %u mount %u named %u walk %u", PX(TX_MFULL), PX(TX_MOUNT), PT(PD_NAMED), PX(TX_WALK));
}

/* DEAD with several pads (MJ-8.8, N-2): ONE DEV_STATUS 0x02, no recompute frames; every slot free */
static void scn_dead(void)
{
    fu_scenario_t sc; int a, b;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_B1), FN(300, arm_guard) };
    static char f[4096];
    base(&sc);
    a = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, 300, VID_X, 0x0002u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    want_pads = 2; want_ndev = 2;
    run(&sc, st, NSTEP(st));
    finish_drain();
    frames(f, sizeof f);
    CHK(S.phase == USB_ST_DEAD, "not DEAD");
    CHK(strcmp(f, "D03 W01 W11 D02") == 0, "frames at DEAD: %s (want D03 W01 W11 D02: one 0x02, no recompute)", f);
    CHK(slots_used() == 0 && PX(TX_UNMOUNT) == 2u, "slots %d unmount %u", slots_used(), PX(TX_UNMOUNT));
}

/* pad_off (the named device's template unusable, OP-7.10, N-5): the generic path runs regardless */
static void scn_padoff(void)
{
    fu_scenario_t sc; int d;
    step_t st[] = { REPB(20, 0, 1, G_F) };
    base(&sc); ptt_mode = PTT_ABSENT; d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); want_pads = 1; want_ndev = 1;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W01");
    CHK(S.ptr.pad_off == 1u && PX(TX_DRV) == 1u, "pad_off %u drv %u", S.ptr.pad_off, PX(TX_DRV));
}

/* C-11 a: an interface whose request STALLed (rd=stall) is not walked; a device in the learned list (rd=skip) is not walked; px_walk counts the LEN records only */
static void scn_stall_skip(void)
{
    fu_scenario_t sc; int d, e;
    base(&sc);
    d = xadd(&sc, 1, 300, VID_X, 0x0021u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); fx[d].ifs[0].rd_stall = 1;
    e = xadd(&sc, 2, 300, VID_X, 0x0022u); xif(e, 0, 0, GPD, (int)sizeof GPD, 8); fx[e].ifs[0].drop_at_rd = 1; sc.dev[e].reconnect_ms = 300;
    want_pads = 0; want_ndev = 2; ready_ms = 4000u; sc.run_ms = 5000;
    run(&sc, NULL, 0); healthy();
    CHK(has("rd=stall") && has("rd=skip"), "the stall and the skip records");
    CHK(PX(TX_WALK) == 0u && count("[USBH] padcls ") == 0 && count("rdlen=") == 0, "walk %u records %d LEN %d (no LEN record, no walk)", PX(TX_WALK), count("[USBH] padcls "), count("rdlen="));
    CHK(slots_used() == 0, "slots %d", slots_used());
}

/* OP-6.4: a pipe CLASSIFIED (its slot taken at E15) and never mounted - the device leaves during E15 of its next interface - frees its slot at removal */
static void scn_never_mounted(void)
{
    fu_scenario_t sc; int d;
    base(&sc);
    d = xadd(&sc, 1, 300, VID_X, 0x0031u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); fx[d].ifs[1].drop_at_rd = 1;
    want_pads = 0; want_ndev = 0; ready_ms = 3000u; sc.run_ms = 3500;
    run(&sc, NULL, 0); healthy();
    CHK(PX(TX_WALK) == 1u && PX(TX_DRV) == 1u && PX(TX_MOUNT) == 0u, "walk %u drv %u mount %u (if0 driven at E15, never mounted)", PX(TX_WALK), PX(TX_DRV), PX(TX_MOUNT));
    CHK(slots_used() == 0, "a classified pipe that never mounted leaked its slot: %d used", slots_used());
    check_frames("");
}

/* OP-5.4 IN THE GLUE: candidates are tried in order of first appearance - two drivable candidates (IDs 1 and 2, each a complete gamepad): the FIRST is driven (rid 1); two refused candidates (ID 1
 * FIELDBIG, ID 2 MULTIPKT for the 64-byte copy at MPS 512): the verdict names the FIRST candidate's refusal (fieldbig rid 1) - the order of the glue's loop, not only of T-SEL's (test-side) loop */
static const uint8_t TWOGOOD[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x85, 0x01, GPT, BT2, 0x85, 0x02, GPT, BT2, 0xC0 };
static const uint8_t TWOBAD[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x85, 0x01, 0x06, 0x00, 0xFF, 0x09, 0x01, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x96, 0x00, 0x01, 0x81, 0x02, 0x85, 0x02,
    0x09, 0x01, 0x75, 0x08, 0x95, 0x50, 0x81, 0x02, 0xC0 };                                               /* T-SEL all_refused_first_named */
static void scn_cand_order(void)
{
    fu_scenario_t sc; int d;
    step_t st[] = { REPB(20, 0, 1, G1_F) };
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0051u); xif(d, 0, 0, TWOGOOD, (int)sizeof TWOGOOD, 8); xif(d, 0, 0, TWOBAD, (int)sizeof TWOBAD, 512);
    want_pads = 1; want_ndev = 1;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W01");
    want_padcls(0, "coll=0/1 verdict=driven app=1:5 rid=1 cand=2 extra=0 len=95/114 mps=8", "f=0x19");     /* 95 bytes; 25 + 2 + 87 */
    want_padcls(1, "coll=0/1 verdict=fieldbig app=1:5 rid=1 cand=2 extra=0 len=35/0 mps=512", "f=0x00");
}

/* OP-6.2 (1): a descriptor over 1,024 bytes (1,100: a gamepad followed by Feature items at depth 0) is LONG - one record coll=0/0 app=none, len=1100/0, nothing mounted; the dump carries its first 256
 * bytes (16 records). Added after the first mutant run (no glue scenario had a descriptor over the bound). */
static uint8_t LONGD[1100];
static void scn_long(void)
{
    fu_scenario_t sc; int d, k;
    memcpy(LONGD, GPD, sizeof GPD);
    for (k = (int)sizeof GPD; k + 1 < (int)sizeof LONGD; k += 2) { LONGD[k] = 0xB1; LONGD[k + 1] = 0x02; }     /* Feature items at depth 0 */
    LONGD[sizeof LONGD - 1] = 0xB0;
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0061u); xif(d, 0, 0, LONGD, (int)sizeof LONGD, 8);
    want_pads = 0; want_ndev = 1; ready_ms = 2500u;
    run(&sc, NULL, 0); healthy();
    check_frames("");
    want_padcls(0, "coll=0/0 verdict=long app=none rid=0 cand=0 extra=0 len=1100/0 mps=8", "f=0x00");
    CHK(PX(TX_OTHER) == 1u && slots_used() == 0 && count("[USBH] rdesc ") == 16, "other %u slots %d rdesc records %d (want 1 0 16)", PX(TX_OTHER), slots_used(), count("[USBH] rdesc "));
}

/* a driven interface that delivers nothing (OP-7.9): information, pd_rep 0; the pad is mounted (0x03) */
static void scn_silent(void)
{
    fu_scenario_t sc; int d;
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); want_pads = 1; want_ndev = 1;
    run(&sc, NULL, 0); healthy();
    check_frames("D03");
    CHK(PT(PD_REP) == 0u && PX(TX_MOUNT) == 1u, "pd_rep %u mount %u", PT(PD_REP), PX(TX_MOUNT));
}

/* the stat snapshot carries px[16] (OP-11.2) in the same seqlock as pt[] */
static void scn_snapshot(void)
{
    fu_scenario_t sc; int d, i, ok = 1;
    step_t st[] = { REPB(20, 0, 1, G_F) };
    usb_cells_t *c = fk_cells();
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); want_pads = 1; want_ndev = 1; sc.run_ms = 4500;
    run(&sc, st, NSTEP(st)); healthy();
    for (i = 0; i < TX_N; i++) if (c->stat.px[i] != PX(i) && i != TX_DTMAX) ok = 0;
    CHK(ok && c->stat.px[TX_WALK] == 1u && c->stat.px[TX_MOUNT] == 1u, "stat.px equals the live words (walk %u mount %u)", c->stat.px[TX_WALK], c->stat.px[TX_MOUNT]);
}

/* ================================================================== T-WIRE-PAD ================================================================== */
/* the RP2040's order of calls for one pad (firmware/rp2040/src/main.c:347, :404): the walk of the descriptor into ONE map, then for each report am_pad_report_to_sw and a SW_STATE frame on
 * change; the Pi's frames for the same pad and reports on the pool path must be the same (the Pi equals the Pico where the Pico is right: OP-1.4) */
typedef struct { const char *name; const uint8_t *d; int len, mps; const uint8_t *reps[8]; int rlen; } wcase_t;
static void wire_one(const wcase_t *w)
{
    fu_scenario_t sc; int d, k, n = 0;
    step_t st[8];
    am_pad_map_t m;
    char want[256] = "D03";
    uint8_t last = 0u;
    static char f[4096];
    am_hid_descriptor_walk(w->d, (uint16_t)w->len, &m);              /* the Pico's reading (identity precondition: the Pico is right here) */
    for (k = 0; k < 8 && w->reps[k] != NULL; k++) {
        uint8_t sw = am_pad_report_to_sw(&m, w->reps[k], (uint16_t)w->rlen);
        if (sw != last) { char t[8]; snprintf(t, sizeof t, " W%02X", sw); strcat(want, t); last = sw; }
        st[n++] = (step_t){ 20 * (k + 1), ST_REP, 0, 1, w->reps[k], w->rlen, NULL, NULL };
    }
    base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0041u); xif(d, 0, 0, w->d, w->len, w->mps); want_pads = 1; want_ndev = 1;
    g_name = w->name;
    run(&sc, st, n); healthy();
    finish_drain();
    frames(f, sizeof f);
    CHK(strcmp(f, want) == 0, "T-WIRE-PAD %s: the Pi %s, the RP2040's order %s", w->name, f, want);
}
static void scn_wire(void)
{
    static const uint8_t x0[] = { 0x00, 0x80, 0x00 }, x1[] = { 0xFF, 0x80, 0x01 }, x2[] = { 0x80, 0x00, 0x02 }, x3[] = { 0x80, 0x80, 0x00 }, x4[] = { 0x40, 0xC0, 0x03 };
    static const uint8_t s0[] = { 0x00, 0xC0, 0x00, 0x00, 0x00 }, s1[] = { 0x00, 0x00, 0xFF, 0x7F, 0x01 }, s2[] = { 0x01, 0xC0, 0x00, 0x40, 0x02 }, s3[] = { 0x00, 0x00, 0x00, 0x00, 0x00 };
    static const uint8_t h0[] = { 0x01 }, h1[] = { 0x13 }, h2[] = { 0x08 }, h3[] = { 0x00 }, h4[] = { 0x25 };
    static const uint8_t c0[] = { 0x00, 0x00, 0x0F, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00 }, c1[] = { 0x03, 0x00, 0x02, 0x80, 0xFF, 0x80, 0x80, 0x00, 0x00 }, c2[] = { 0x00, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
    static const wcase_t W[] = {
        { "wire gamepad", GPD, (int)sizeof GPD, 8, { G_F, G_R, G_LB1, G_N, G_B1, NULL }, 2 },
        { "wire gamepad with ID", GPD1, (int)sizeof GPD1, 8, { G1_F, G1_N, G1_F, NULL }, 3 },
        { "wire X/Y 0..255", XY8, (int)sizeof XY8, 8, { x0, x1, x2, x3, x4, NULL }, 3 },
        { "wire signed 16-bit", S16, (int)sizeof S16, 8, { s0, s1, s2, s3, NULL }, 5 },
        { "wire hat 1..8", H18, (int)sizeof H18, 8, { h0, h1, h2, h3, h4, NULL }, 1 },
        { "wire Competition Pro bytes as a generic pad", am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, 64, { c0, c1, c2, NULL }, 9 } };
    int k;
    for (k = 0; k < (int)(sizeof W / sizeof W[0]); k++) { per_step = NULL; ready_ms = 0u; ptt_mode = PTT_GOOD; wire_one(&W[k]); }
    g_name = "wire";
}
/* several pads against the OR computed by the test: two pads, twelve interleaved reports */
static void scn_wire_or(void)
{
    fu_scenario_t sc; int a, b, k, n = 0;
    static const uint8_t *ra[] = { G_F, G_N, G_L, G_LB1, G_N, G_R }, *rb[] = { G_B1, G_R, G_N, G_F, G_L, G_N };
    step_t st[12];
    am_pad_map_t m;
    uint8_t wa = 0u, wb = 0u, last = 0u;
    char want[256] = "D03";
    am_hid_descriptor_walk(GPD, (uint16_t)sizeof GPD, &m);
    for (k = 0; k < 6; k++) {
        uint8_t o;
        st[n++] = (step_t){ 40 * k + 20, ST_REP, 0, 1, ra[k], 2, NULL, NULL };
        wa = am_pad_report_to_sw(&m, ra[k], 2u); o = (uint8_t)(wa | wb);
        if (o != last) { char t[8]; snprintf(t, sizeof t, " W%02X", o); strcat(want, t); last = o; }
        st[n++] = (step_t){ 40 * k + 40, ST_REP, 1, 1, rb[k], 2, NULL, NULL };
        wb = am_pad_report_to_sw(&m, rb[k], 2u); o = (uint8_t)(wa | wb);
        if (o != last) { char t[8]; snprintf(t, sizeof t, " W%02X", o); strcat(want, t); last = o; }
    }
    base(&sc);
    a = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(a, 0, 0, GPD, (int)sizeof GPD, 8);
    b = xadd(&sc, 2, 300, VID_X, 0x0002u); xif(b, 0, 0, GPD, (int)sizeof GPD, 8);
    want_pads = 2; want_ndev = 2;
    run(&sc, st, n); healthy();
    check_frames(want);
}

/* ================================================================== T-CELLS-PA ================================================================== */
/* the ring with the pad's deferral and flush in every interleaving of the WHOLE entry points (the producer is single-threaded; core 0's drain runs between worker steps): the ring held at
 * every free level 0..14 (below, at and above one frame, at the arm need), a press, a release and a press reported while core 0 is stopped, core 0 resumed at three points; the guest's
 * final word equals the pad's, no SEQ gap, nothing dropped, the identities hold */
static void scn_cells(void)
{
    static const int resume[3] = { 30, 70, 150 };
    uint32_t l;
    int r;
    for (l = 0u; l <= 14u; l++) {
        for (r = 0; r < 3; r++) {
            fu_scenario_t sc; int d;
            step_t st[] = { DRAIN(0, 0), FN(10, fill), REPB(20, 0, 1, G_F), REPB(40, 0, 1, G_N), REPB(60, 0, 1, G_LB1), DRAIN(resume[r], 1), REPB(200, 0, 1, G_L) };
            base(&sc); d = xadd(&sc, 1, 300, VID_X, 0x0001u); xif(d, 0, 0, GPD, (int)sizeof GPD, 8); want_pads = 1; want_ndev = 1; pre_level = l; per_step = NULL;
            run(&sc, st, NSTEP(st));
            finish_drain();
            CHK(pm.sw == 0x04u && br.seq_gaps == 0u && br.bad_frame == 0u && PT(PD_DROP) == 0u && PT(PD_LOST) == 0u && DIRTY() == 0u,
                "level %u resume %d: model sw %u (want 4) gaps %u bad %u drop %u lost %u dirty %u", l, resume[r], pm.sw, br.seq_gaps, br.bad_frame, PT(PD_DROP), PT(PD_LOST), DIRTY());
            CHK(KB(KB_WR) == fk_cells()->kbw.wr, "level %u: wr", l);
            ipx();
        }
    }
}

typedef struct { const char *name, *grp; void (*fn)(void); } scn_t;
static const scn_t SCN[] = {
    { "one_pad", "glue", scn_one }, { "receiver_like", "glue", scn_recv }, { "scratch_map", "glue", scn_scratch }, { "or2_ab", "glue", scn_or2_ab }, { "or2_ba", "glue", scn_or2_ba },
    { "unplug_ab", "glue", scn_unplug_ab }, { "unplug_ba", "glue", scn_unplug_ba }, { "or3", "glue", scn_or3 }, { "report_id", "glue", scn_rid }, { "multicoll", "glue", scn_multicoll },
    { "refused", "glue", scn_refused }, { "defer", "glue", scn_defer }, { "defer_return", "glue", scn_defer_return }, { "named", "glue", scn_named }, { "named_slot", "glue", scn_named_slot },
    { "named_refused_generic", "glue", scn_named_refused_g }, { "named_refused_alone", "glue", scn_named_refused_0 }, { "poolfull", "glue", scn_poolfull },
    { "named_poolfull", "glue", scn_named_poolfull }, { "dead", "glue", scn_dead }, { "pad_off", "glue", scn_padoff }, { "stall_skip", "glue", scn_stall_skip },
    { "never_mounted", "glue", scn_never_mounted }, { "silent", "glue", scn_silent }, { "cand_order", "glue", scn_cand_order }, { "long", "glue", scn_long }, { "snapshot", "glue", scn_snapshot },
    { "wire", "wire", scn_wire }, { "wire_or", "wire", scn_wire_or },
    { "cells", "cells", scn_cells },
    { NULL, NULL, NULL } };

int main(int argc, char **argv)
{
    int i, fails = 0, total = 0;
    const char *grp = argc > 1 ? argv[1] : "glue", *only = argc > 2 ? argv[2] : NULL;

    for (i = 0; SCN[i].name != NULL; i++) {
        if (strcmp(grp, "all") != 0 && strcmp(grp, SCN[i].grp) != 0) continue;
        if (only != NULL && strcmp(only, SCN[i].name) != 0) continue;
        g_name = SCN[i].name; g_scn_bad = 0; per_step = NULL; ready_ms = 0u; ptt_mode = PTT_GOOD; want_pads = 0; want_ndev = 0;
        total++;
        SCN[i].fn();
        no_violations();
        if (getenv("PADS_TX") != NULL) { static char fb[65536]; printf("---- %s ----\n%s\n---- frames: %s\n", SCN[i].name, tx, frames(fb, sizeof fb)); }
        printf("%s %s\n", g_scn_bad == 0 ? "[PASS]" : "[FAIL]", SCN[i].name);
        if (g_scn_bad != 0) fails++;
    }
    printf("T-PADGLUE (%s): %d of %d scenarios passed, %d of %d checks held\n", grp, total - fails, total, g_checks - g_bad, g_checks);
    return fails == 0 && total > 0 ? 0 : 1;
}
