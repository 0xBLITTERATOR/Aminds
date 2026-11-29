/*
 * test_usbk_boot.c - R0573 Gate 3, T-CELLS' remaining clauses (spec revision 5, KB-14.1 T-CELLS; KB-4.5, KB-10.1, KB-4.6, KB-13.3):
 * core 0's side of kbt's magic protocol and stat.kb's seqlock, on the REAL core-0 code.
 *
 *  (A) CORE 0'S ORDER (KB-4.5, KB-10.1): usb_boot_run (R0568's T-BOOT harness BY INCLUSION: usb_boot.c, R0567's fake of the PCIe path
 *      and R0568's scenarios, none edited) with every __atomic_store_n of usb_boot.c a hook. On the success path: keymap[] and
 *      hostmap[] are the units' tables (am_keymap_build(ISO), am_hostmap_build) and form is stored at the time of the magic's
 *      store-release, which is BEFORE ctl.start's store-release (and ctl is filled before that). On every FAIL path (start 2) no table is
 *      built and the magic is never stored.
 *  (B) stat.kb's SEQLOCK (KB-4.6, KB-13.2): the real writer usbh_publish copies the glue's 21 counters, kb_wr (index 20) included, into
 *      stat.kb through the same seqlock as the other counters; the real reader (usb0_read_stat) accepts a stable cell and gives up on an
 *      odd sequence; with a writer THREAD and a reader thread every accepted snapshot is whole (all counters of one publication).
 * Built -DUSBH_HOST_FAKE -DUSBP_HOST_FAKE -DAM_CORES_USB_KBD with the worker units (for usbh_publish) and pcie_rpi4.c.
 */
#include "usb_host.h"
#include "usb_cells.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>

/* ---- the hook on usb_boot.c's store-releases: the ORDER of core 0's stores ------------------------------------------------------ */
extern usb_cells_t g_usb_cells;
static int g_seq_ev;                         /* a running event number */
static int g_ev_magic, g_ev_start;           /* the event numbers of the two stores (0: never) */
static int g_magic_tables_ok, g_magic_form_ok, g_start_magic_ok, g_start_filled_ok;
static uint8_t g_want_km[256], g_want_hm[256];
static void bk_st(uint32_t *p, uint32_t v, int mo)
{
    if (p == &g_usb_cells.kbt.magic) {
        g_ev_magic = ++g_seq_ev;
        g_magic_tables_ok = memcmp(g_usb_cells.kbt.keymap, g_want_km, 256) == 0 && memcmp(g_usb_cells.kbt.hostmap, g_want_hm, 256) == 0;
        g_magic_form_ok = g_usb_cells.kbt.form == (uint32_t)AM_KEYMAP_ISO;
        if (v != 0x4B425431u) g_magic_tables_ok = 0;
    } else if (p == &g_usb_cells.ctl.start) {
        g_ev_start = ++g_seq_ev;
        g_start_magic_ok = g_usb_cells.kbt.magic == 0x4B425431u;
        g_start_filled_ok = g_usb_cells.ctl.xhci_cpu_base != 0u && g_usb_cells.ctl.bar_size != 0u && g_usb_cells.ctl.form != 0u && v == 1u;
    }
    __atomic_store(p, &v, mo);
}
#define __atomic_store_n(p, v, mo) bk_st((uint32_t *)(p), (v), (mo))

#define main r0568_boot_main
#include "test_usb0_boot.c"
#undef main

/* ---- the worker's seam (usbh_publish lives in usb_worker.c) ----------------------------------------------------------------- */
uint32_t usbh_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbh_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint64_t usbh_hw_now(void) { return 1000u; }
uint64_t usbh_hw_freq(void) { return 1000000u; }
void usbh_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbh_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbh_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }

static int kfails, kpass;
#define KCHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); kfails++; } else kpass++; } while (0)

static int is_zero(const uint8_t *p, unsigned n) { unsigned i; for (i = 0u; i < n; i++) if (p[i]) return 0; return 1; }

static void order(void)
{
    unsigned i;
    int ran = 0;

    am_keymap_build(g_want_km, AM_KEYMAP_ISO);
    am_hostmap_build(g_want_hm);
    KCHECK(!is_zero(g_want_km, 256) && !is_zero(g_want_hm, 256), "the reference tables are not empty");
    for (i = 0u; i < NSC; i++) {
        fake_script_t s;
        const scen_t *c = &SC[i];
        c->script(&s);
        fake_reset(&s);
        memset(&g_usb_cells, 0, sizeof g_usb_cells);
        memset(&usb0, 0, sizeof usb0);
        usb0_ln_n = 0u;
        g_unrec = c->unrec; g_mb_calls = 0u; g_fault = 0u;
        g_seq_ev = g_ev_magic = g_ev_start = 0;
        g_magic_tables_ok = g_magic_form_ok = g_start_magic_ok = g_start_filled_ok = 0;
        usb_boot_run();
        ran++;
        if (c->start == 1) {
            KCHECK(g_ev_magic != 0 && g_ev_start != 0 && g_ev_magic < g_ev_start,
                   "%s: stlr kbt.magic (event %d) BEFORE stlr ctl.start (event %d)", c->name, g_ev_magic, g_ev_start);
            KCHECK(g_magic_tables_ok, "%s: at the magic's store both tables were already built (keymap, hostmap = the units' ISO tables)", c->name);
            KCHECK(g_magic_form_ok, "%s: at the magic's store kbt.form was already stored (ISO)", c->name);
            KCHECK(g_start_magic_ok && g_start_filled_ok, "%s: at ctl.start's store the magic was set and ctl was filled", c->name);
            KCHECK(g_usb_cells.kbt.magic == 0x4B425431u && memcmp(g_usb_cells.kbt.keymap, g_want_km, 256) == 0
                   && memcmp(g_usb_cells.kbt.hostmap, g_want_hm, 256) == 0, "%s: at the end the cell holds the magic and the two tables", c->name);
        } else {
            KCHECK(g_ev_magic == 0 && g_usb_cells.kbt.magic == 0u && is_zero(g_usb_cells.kbt.keymap, 256) && is_zero(g_usb_cells.kbt.hostmap, 256)
                   && g_usb_cells.kbt.form == 0u, "%s: a FAIL path (start %u): no table built, the magic never stored", c->name, g_usb_cells.ctl.start);
        }
    }
    KCHECK(ran == (int)NSC && ran >= 10, "%d scenarios of R0568's T-BOOT run", ran);
}

/* ---- (B) the seqlock ------------------------------------------------------------------------------------------------------------ */
static volatile int g_wstop;
static void *writer_thread(void *a)
{
    uint32_t v = 0u, i;
    (void)a;
    while (!g_wstop) {
        v++;
        for (i = 0u; i < USB_KB_N; i++) usbh_state.kb.kb[i] = v * 64u + i;
        usbh_state.polls = v;
        usbh_state.events = ~v;
        usbh_publish();
        for (i = 0u; i < 300u; i++) __asm__ volatile("" ::: "memory");     /* a period, so that the reader sometimes finds the cell stable */
    }
    return NULL;
}

static void seqlock(void)
{
    usb_stat_t o;
    uint32_t i, s0, reads = 0u, torn = 0u, rejected = 0u;
    pthread_t t;

    memset(&g_usb_cells, 0, sizeof g_usb_cells);
    memset(&usbh_state, 0, sizeof usbh_state);
    usbh_state.cells = &g_usb_cells;
    usbh_state.freq = 1000000u;
    for (i = 0u; i < USB_KB_N; i++) usbh_state.kb.kb[i] = 1000u + 7u * i;
    s0 = g_usb_cells.stat.seq;
    usbh_publish();
    KCHECK((g_usb_cells.stat.seq & 1u) == 0u && g_usb_cells.stat.seq == s0 + 2u, "usbh_publish leaves seq even, advanced by 2");
    for (i = 0u; i < USB_KB_N; i++) KCHECK(g_usb_cells.stat.kb[i] == 1000u + 7u * i, "stat.kb[%u] is the glue's counter %u", i, i);
    memset(&o, 0, sizeof o);
    KCHECK(usb0_read_stat(&o) == 1, "the real reader accepts a stable cell");
    for (i = 0u; i < USB_KB_N; i++) if (o.kb[i] != 1000u + 7u * i) { KCHECK(0, "the reader's kb[%u] = %u", i, o.kb[i]); break; }
    KCHECK(o.kb[KB_WR] == 1000u + 7u * 20u, "kb_wr (index 20) travels in the same snapshot");
    g_usb_cells.stat.seq |= 1u;
    KCHECK(usb0_read_stat(&o) == 0, "the reader gives up on an odd sequence");
    g_usb_cells.stat.seq &= ~1u;
    /* the writer thread against the reader: an accepted snapshot is of ONE publication */
    for (i = 0u; i < USB_KB_N; i++) usbh_state.kb.kb[i] = i;      /* the state of publication 0: polls 0, events ~0, kb[i] = i */
    usbh_state.polls = 0u;
    usbh_state.events = ~0u;
    usbh_publish();
    g_wstop = 0;
    pthread_create(&t, NULL, writer_thread, NULL);
    for (i = 0u; i < 400000u; i++) {
        if (usb0_read_stat(&o)) {
            uint32_t j, v = o.polls;
            reads++;
            if (o.events != ~v) torn++;
            for (j = 0u; j < USB_KB_N; j++) if (o.kb[j] != v * 64u + j) { torn++; break; }
        } else rejected++;
    }
    g_wstop = 1;
    pthread_join(t, NULL);
    KCHECK(reads > 1000u && torn == 0u, "the reader against a writer thread: %u snapshots accepted (%u retried out), %u torn", reads, rejected, torn);
}

int main(void)
{
    printf("=== R0573 T-CELLS (core 0): kbt's magic order on usb_boot_run, stat.kb's seqlock ===\n");
    order();
    printf("  [%s] (A) core 0's order: tables, form, magic (stlr), ctl, start (stlr); no table on a FAIL path\n", kfails ? "FAIL" : "PASS");
    { int f = kfails; seqlock(); printf("  [%s] (B) stat.kb through the seqlock: the real writer, the real reader, a writer thread\n", kfails > f ? "FAIL" : "PASS"); }
    printf("T-CELLS (core 0): %d checks, %d PASS, %d FAIL\n[%s] T-CELLS (core 0)\n", kpass + kfails, kpass, kfails, kfails ? "FAIL" : "PASS");
    return kfails ? 1 : 0;
}
