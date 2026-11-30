/*
 * test_ptr_epreset.c - R0574 N-4 (R-USB-EPRESET-IDX), T-EPRESET: a halted interrupt IN on pipe 2 or pipe 3 is reset, disarmed, unmounted and re-armed ON THAT PIPE.
 * usbh_epreset_run indexed the pipe with C.pref & 1u after R0568 ADR-0090 A2 raised USBH_PIPES from 2 to 4: pipe 2 acted as pipe 0, pipe 3 as pipe 1, and the
 * halted pipe was never recovered. The fake gives ONE endpoint Transaction Errors (ep_err_*, fake_dev_p.c); the real worker, the real usb_enum.c, usb_kbd.c and
 * usb_ptr.c run unchanged. Each case asserts, per pipe, nreset and disarmed (3 and 1 on the halted pipe, 0 and 0 on every other), the unmount of the kbd or pointer
 * mount on the halted pipe (and no other), and the re-arm decision (a held pipe after a reset with the ring short of room).
 * Built with -DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 (the configuration of T-PTR).
 */
#include "fake_p.h"
#include "usb_host.h"
#include "usb_cells.h"
#include "usbp_iface.h"
#include "aminds/am_packet.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_packetizer.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#if !defined(AM_CORES_USB_PTR) || !defined(AM_CORES_USB_KBD)
#error "T-EPRESET is built with -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1"
#endif

#define S usbh_state
#define KB(i) (S.kb.kb[i])

void (*usbp_seam)(int where);                 /* the seam of usbp_iface.h (usb_ptr.c calls it under USBH_HOST_FAKE) */

static char tx[1u << 20];
static int g_checks, g_bad;
static const char *g_name = "";
static void chk(int ok, const char *what, long a, long b)
{
    g_checks++;
    if (!ok) { g_bad++; printf("  [FAIL] %s: %s (%ld, want %ld)\n", g_name, what, a, b); }
}
#define EQ(what, got, want) chk((long)(got) == (long)(want), what, (long)(got), (long)(want))

static uint64_t prefill_ms;                   /* 0: core 0 drains for ever; else the ring is filled to free 12 at this time and never drained again */
static int drain_off;
static int forge_pref, forge_done;          /* >0: at 1500 ms a J_EPRESET job whose pipe index is this (4..7: no such pipe) is pushed by hand */

static void prestart(usb_cells_t *c)
{
    am_keymap_build(c->kbt.keymap, AM_KEYMAP_ISO);
    am_hostmap_build(c->kbt.hostmap);
    c->kbt.form = (uint32_t)AM_KEYMAP_ISO;
    __atomic_store_n(&c->kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);
}
static uint32_t room(void) { usb_cells_t *c = fk_cells(); return USB_KBW_N - (c->kbw.wr - c->kbr.rd); }
static void fill_to(uint32_t free_target)     /* valid PTR_DX(0) filler frames with the packetizer's own SEQ values (as T-PTR's prefill_to) */
{
    usb_cells_t *c = fk_cells();
    while (room() > free_target && room() >= 5u + 2u) {
        uint8_t f[AM_PKT_LEN];
        uint32_t wr = KB(KB_WR), i;
        am_pkt_encode(f, S.kb.pk.seq, AM_PKT_PTR_DX, 0u);
        S.kb.pk.seq = (uint8_t)(S.kb.pk.seq + 1u);
        for (i = 0u; i < AM_PKT_LEN; i++) c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = f[i];
        KB(KB_WR) = wr + AM_PKT_LEN;
        __atomic_store_n(&c->kbw.wr, wr + AM_PKT_LEN, __ATOMIC_RELEASE);
    }
}
static void hook(uint64_t ms)
{
    usb_cells_t *c = fk_cells();
    if (forge_pref > 0 && !forge_done && ms >= 1500u) {
        uint32_t w;
        for (w = 0u; w < USBH_SLOTS; w++) {
            if (S.s[w].used && !S.s[w].is_hub) { usbh_job_push(J_EPRESET, w, (uint32_t)forge_pref, CC_TRANSACTION); forge_done = 1; break; }
        }
    }
    if (prefill_ms != 0u && ms >= prefill_ms) {
        if (!drain_off) { drain_off = 1; fill_to(12u); }
        return;                                /* never drained again */
    }
    __atomic_store_n(&c->kbr.rd, c->kbw.wr, __ATOMIC_RELEASE);   /* core 0 drains everything each step */
}

typedef struct {
    const char *name;
    int kind;                                  /* the device */
    int ep;                                    /* the endpoint NUMBER that is halted (1..4): pipe = ep - 1 */
    int nerr;                                  /* Transaction Errors given (1000: until the endpoint is disarmed) */
    int fill_ms, err_ms;                       /* the ring filled to free 12 at fill_ms (0: not), the errors from err_ms */
    int kbd_pipe, mouse_pipe;                  /* where the keyboard and the mouse sit (-1: none) */
    int want_reset;                            /* nreset of the halted pipe: 3 (then disarmed) or 1 (one reset, re-armed or held) */
    int want_hold;                             /* the re-armed pipe is HELD (the ring short of room): kbd 1, mouse 2, 0 neither */
    int forge;                                 /* >0: a hand-pushed J_EPRESET job with this pipe index (4..7); nothing may happen (the bound guard) */
} cs_t;

static void run_case(const cs_t *c)
{
    fu_scenario_t sc;
    uint32_t w, i, halted = c->ep > 0 ? (uint32_t)c->ep - 1u : 99u, seen = 0u;
    int base_bad = g_bad;
    int found = 0;

    g_name = c->name;
    memset(&sc, 0, sizeof sc);
    sc.psic = 1; sc.psi[0] = 0x01E00023u; sc.next_dw = 8; sc.ppc = 1; sc.run_ms = 4000; sc.ndev = 1;
    sc.dev[0] = (fu_devspec_t){ c->kind, 0, 1, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    if (c->kind == DK_RECV) sc.dev[0].keys_if = 1;
    sc.ep_err_kind = c->kind; sc.ep_err_ep = c->ep; sc.ep_err_n = c->nerr; sc.ep_err_ms = c->err_ms;
    prefill_ms = (uint64_t)c->fill_ms; drain_off = 0; forge_pref = c->forge; forge_done = 0;
    fk_prestart = prestart; fk_hook = hook; fk_reset();
    fu_run(&sc, tx, sizeof tx);
    for (w = 0u; w < USBH_SLOTS; w++) {
        if (!S.s[w].used || S.s[w].is_hub) continue;
        found = 1;
        for (i = 0u; i < USBH_PIPES; i++) {
            usbh_pipe_t *p = &S.s[w].p[i];
            if (p->dci == 0u) continue;
            seen++;
            if (i == halted) {
                EQ("halted pipe: nreset", p->nreset, c->want_reset);
                EQ("halted pipe: disarmed", p->disarmed, c->want_reset == 3 ? 1 : 0);
                if (c->want_hold == 0 && c->want_reset == 1) EQ("halted pipe: re-armed", p->armed, 1);
                if (c->want_hold != 0) { EQ("halted pipe: held", p->held, 1); EQ("halted pipe: not armed", p->armed, 0); }
                if (c->want_reset == 3 && (int)i == c->kbd_pipe) { EQ("disarmed keyboard pipe: kbd cleared", p->kbd, 0); EQ("disarmed keyboard pipe: held cleared", p->held, 0); }
                if (c->want_reset == 3 && (int)i == c->mouse_pipe) { EQ("disarmed mouse pipe: pk cleared", p->pk, 0); EQ("disarmed mouse pipe: held cleared", p->held, 0); }
            } else {
                EQ("other pipe: nreset", p->nreset, 0);
                EQ("other pipe: disarmed", p->disarmed, 0);
                if (c->want_reset == 3 && (int)i == c->kbd_pipe) EQ("other keyboard pipe stays mounted", p->kbd, 1);
                if (c->want_reset == 3 && (int)i == c->mouse_pipe) EQ("other mouse pipe stays mounted", p->pk, 1);
                if (c->want_hold != 0) EQ("other pipe: not held by the halted pipe's reset", p->held && c->want_hold == 1 && (int)i == c->kbd_pipe, 0);
            }
        }
    }
    EQ("a device was enumerated", found, 1);
    if (c->forge > 0) {
        const char *q = tx; int n = 0;
        while ((q = strstr(q, "act=")) != NULL) { n++; q += 4; }
        EQ("the forged job was pushed", forge_done, 1);
        EQ("bound guard: no reset, disarm or err record for a pipe that does not exist", n, 0);
        EQ("bound guard: the job ended (the worker is not stuck on it)", S.cur.kind == J_NONE && S.qn == 0u, 1);
    }
    chk(seen >= 3u, "pipes with an endpoint", (long)seen, 3);
    if (c->want_reset == 3) {                  /* the unmount frames: exactly the halted pipe's mount */
        EQ("kb_unmount", KB(KB_UNMOUNT), (int)halted == c->kbd_pipe ? 1 : 0);
        EQ("pt_unmount", S.ptr.pt[TP_UNMOUNT], (int)halted == c->mouse_pipe ? 1 : 0);
    }
    if (c->want_hold == 1) { EQ("kb_hold: the re-arm of the keyboard pipe asked the ring", KB(KB_HOLD) >= 1, 1); }
    if (c->want_hold == 2) { EQ("pt_hold: the re-arm of the mouse pipe asked the ring", S.ptr.pt[TP_HOLD] >= 1, 1); }
    EQ("no model violation", fu_violations()[0], 0);
    if (fu_violations()[0]) printf("%s\n", fu_violations());
    printf("[%s] %s\n", g_bad == base_bad ? "PASS" : "FAIL", c->name);
}

int main(void)
{
    static const cs_t cases[] = {
        /* name                                           kind      ep nerr  fill err kbd mouse reset hold */
        { "recv 3/1/1,3/0/0,3/0/0: pipe 1 (ep 2) control",  DK_RECV,  2, 1000,    0, 2000, -1, -1, 3, 0, 0 },
        { "recv 3/1/1,3/0/0,3/0/0: pipe 2 (ep 3)",          DK_RECV,  3, 1000,    0, 2000, -1, -1, 3, 0, 0 },
        { "hid5 (four pipes): pipe 2 (ep 3)",               DK_HID5,  3, 1000,    0, 2000, -1, -1, 3, 0, 0 },
        { "hid5 (four pipes): pipe 3 (ep 4)",               DK_HID5,  4, 1000,    0, 2000, -1, -1, 3, 0, 0 },
        { "kbd at 2, mouse at 3: the keyboard pipe (ep 3)", DK_MIXKP, 3, 1000,    0, 2000, 2, 3, 3, 0, 0 },
        { "kbd at 2, mouse at 3: the mouse pipe (ep 4)",    DK_MIXKP, 4, 1000,    0, 2000, 2, 3, 3, 0, 0 },
        { "mouse at 2, kbd at 3: the mouse pipe (ep 3)",    DK_MIXPK, 3, 1000,    0, 2000, 3, 2, 3, 0, 0 },
        { "mouse at 2, kbd at 3: the keyboard pipe (ep 4)", DK_MIXPK, 4, 1000,    0, 2000, 3, 2, 3, 0, 0 },
        { "re-arm, keyboard pipe 2, ring short: held",      DK_MIXKP, 3,    1, 1200, 1300, 2, 3, 1, 1, 0 },
        { "re-arm, keyboard pipe 3, ring short: held",      DK_MIXPK, 4,    1, 1200, 1300, 3, 2, 1, 1, 0 },
        { "re-arm, mouse pipe 3, ring short: held",         DK_MIXKP, 4,    1, 1200, 1300, 2, 3, 1, 2, 0 },
        { "re-arm, mouse pipe 2, ring short: held",         DK_MIXPK, 3,    1, 1200, 1300, 3, 2, 1, 2, 0 },
        { "re-arm, 3/0/0 pipe 3, ring short: re-armed",     DK_HID5,  4,    1, 1200, 1300, -1, -1, 1, 0, 0 },
        { "bound guard: J_EPRESET pipe 4",                  DK_HID5,  0,    0,    0,    0, -1, -1, 0, 0, 4 },
        { "bound guard: J_EPRESET pipe 5",                  DK_HID5,  0,    0,    0,    0, -1, -1, 0, 0, 5 },
        { "bound guard: J_EPRESET pipe 6",                  DK_MIXKP, 0,    0,    0,    0, 2, 3, 0, 0, 6 },
        { "bound guard: J_EPRESET pipe 7",                  DK_MIXKP, 0,    0,    0,    0, 2, 3, 0, 0, 7 },
    };
    size_t k;

    for (k = 0u; k < sizeof cases / sizeof cases[0]; k++) run_case(&cases[k]);
    printf("T-EPRESET: %d of %d checks held\n", g_checks - g_bad, g_checks);
    return g_bad == 0 && g_checks > 0 ? 0 : 1;
}
