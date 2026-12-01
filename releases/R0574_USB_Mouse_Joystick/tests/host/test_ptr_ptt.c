/*
 * test_ptr_ptt.c - R0574 Gate 3 (tests first), T-PTT (spec revision 3, MJ-13.1 T-PTT, MJ-4.2-4.7, MJ-10.1, MJ-7.8, MJ-12.2):
 * the pad's table (the cell ptt) and its protocol, on the REAL core-0 code and the REAL core-3 init.
 *
 *  (L) THE LAYOUT (MJ-4.2, MJ-4.7): ptt at 10,368, 128 bytes, magic 0 / state 4 / vid 8 / pid 10 / maplen 12 / map 16; the block 10,496 bytes; stat.pt[29] at 176, stat stays 384; the magic 0x50545431.
 *  (A) CORE 0'S ORDER (MJ-4.3, MJ-10.1): usb_boot_run (R0568's T-BOOT harness BY INCLUSION, as R0573's test_usbk_boot.c does: usb_boot.c, R0567's fake of the PCIe path and R0568's scenarios,
 *      none edited) with every __atomic_store_n of usb_boot.c a hook. On the success path: at the store-release of ptt.magic the state is 1, the identity is 0x0079:0x181C, maplen is
 *      sizeof(am_pad_map_t) and the map's FIELDS are those of the stored 123-byte descriptor (TYPED from MJ-7.8: hat {16, 4} 0..7, buttons {0,1} {1,1}, X {24,8} 0..255, Y {32,8} 0..255, report id 0), and
 *      ptt.magic is stored BEFORE ctl.start's store-release. On every FAIL path (start 2) no table is built and the magic is never stored.
 *  (B) stat.pt's SEQLOCK (MJ-4.7, MJ-12.2): the real writer usbh_publish copies the glue's 29 counters into stat.pt through the same seqlock as the others; a writer thread against the real reader (usb0_read_stat).
 *  (C) CORE 3'S INIT (MJ-4.3, MJ-4.5, MJ-8.1): usbh_ptr_init against the cell: a good cell enables the pad (pd_map 1) and copies the map BYTE BY BYTE (MJ-4.6) into the state; a wrong magic, a wrong maplen
 *      DISABLE the pad (pd_map 0) with one note (what=ptt, n = the value read / 0xFFFF0000 | maplen) and the mouse is unaffected; state 2 (the walk failed) = pd_map 2 (the refused pad), no note;
 *      a wrong kbt magic (R0573's) disables the whole glue, the mouse too (MJ-8.1).
 * Built -DUSBH_HOST_FAKE -DUSBP_HOST_FAKE -DAM_CORES_USB_KBD -DAM_CORES_USB_PTR with the worker units (usbh_publish), usb_kbd.c, usb_ptr.c, the unit objects and pcie_rpi4.c.
 * NOT YET COMPILED: the interface it assumes is tests/host/INTERFACE_NOTES_A.txt.
 */
#include "usb_host.h"
#include "usb_cells.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_descriptor.h"
#include "am_pad_quirk.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>

/* ---- the hook on usb_boot.c's store-releases: the ORDER of core 0's stores ---------------------------------------------------- */
extern usb_cells_t g_usb_cells;
static int g_seq_ev;
static int g_ev_magic, g_ev_start;
static int g_magic_ok, g_start_magic_ok, g_start_kbt_ok;
static am_pad_map_t g_seen_map;
static uint32_t g_seen_state, g_seen_maplen;
static uint16_t g_seen_vid, g_seen_pid;
static void bk_st(uint32_t *p, uint32_t v, int mo)
{
    if (p == &g_usb_cells.ptt.magic) {
        g_ev_magic = ++g_seq_ev;
        g_seen_state = g_usb_cells.ptt.state;
        g_seen_vid = g_usb_cells.ptt.vid;
        g_seen_pid = g_usb_cells.ptt.pid;
        g_seen_maplen = g_usb_cells.ptt.maplen;
        memset(&g_seen_map, 0, sizeof g_seen_map);
        if (g_seen_maplen <= sizeof g_seen_map) memcpy(&g_seen_map, g_usb_cells.ptt.map, g_seen_maplen);
        g_magic_ok = (v == 0x50545431u);
    } else if (p == &g_usb_cells.ctl.start) {
        g_ev_start = ++g_seq_ev;
        g_start_magic_ok = g_usb_cells.ptt.magic == 0x50545431u;
        g_start_kbt_ok = g_usb_cells.kbt.magic == 0x4B425431u;     /* R0573's table, still before start */
    }
    __atomic_store(p, &v, mo);
}
#define __atomic_store_n(p, v, mo) bk_st((uint32_t *)(p), (v), (mo))

#define main r0568_boot_main
#include "test_usb0_boot.c"
#undef main

/* ---- the worker's seam (usbh_publish lives in usb_worker.c) ---------------------------------------------------------------- */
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

/* the map's fields, TYPED from MJ-7.8 (not computed): the 123 bytes declare these */
static int map_is_cpro(const am_pad_map_t *m)
{
    return m->ok && m->report_id == 0u
        && m->hat.found && m->hat.bit_offset == 16u && m->hat.bit_size == 4u && m->hat_logical_min == 0 && m->hat_logical_max == 7
        && m->button[0].found && m->button[0].bit_offset == 0u && m->button[0].bit_size == 1u
        && m->button[1].found && m->button[1].bit_offset == 1u && m->button[1].bit_size == 1u
        && m->axis_x.found && m->axis_x.bit_offset == 24u && m->axis_x.bit_size == 8u && m->x_logical_min == 0 && m->x_logical_max == 255
        && m->axis_y.found && m->axis_y.bit_offset == 32u && m->axis_y.bit_size == 8u && m->y_logical_min == 0 && m->y_logical_max == 255;
}

/* ---- (L) the layout ---------------------------------------------------------------------------------------------------------- */
_Static_assert(offsetof(usb_cells_t, ptt) == 10368u, "MJ-4.2: ptt at 10,368");
_Static_assert(sizeof(usb_ptt_t) == 128u, "MJ-4.2: ptt is 128 bytes");
_Static_assert(offsetof(usb_ptt_t, magic) == 0u && offsetof(usb_ptt_t, state) == 4u && offsetof(usb_ptt_t, vid) == 8u && offsetof(usb_ptt_t, pid) == 10u
               && offsetof(usb_ptt_t, maplen) == 12u && offsetof(usb_ptt_t, map) == 16u, "MJ-4.2: magic 0, state 4, vid 8, pid 10, maplen 12, map 16");
_Static_assert(sizeof(((usb_ptt_t *)0)->map) == 64u, "MJ-4.2: map[64]");
_Static_assert(sizeof(usb_cells_t) == 10496u, "MJ-4.2: the block is 10,496 bytes");
_Static_assert(offsetof(usb_stat_t, pt) == 176u && sizeof(usb_stat_t) == 384u && USB_PT_N == 29u, "MJ-4.7: stat.pt[29] at 176 (92 + 84), stat stays 384");
_Static_assert(offsetof(usb_stat_t, pt) + 4u * USB_PT_N <= sizeof(usb_stat_t), "MJ-4.7: the 29 words fit");
_Static_assert(USB_PTT_MAGIC == 0x50545431u, "MJ-4.3: 'PTT1'");
_Static_assert(sizeof(am_pad_map_t) <= 64u, "MJ-4.5: the map fits the cell's map[64]");
_Static_assert(PT_REP == 0 && PT_SHORT == 1 && PT_LOST == 2 && PT_FR == 3 && PT_FLOOR == 4 && PT_STAT == 5 && PT_DEFER == 6 && PT_DROP == 7 && PT_HOLD == 8
               && PT_PROT_OK == 9 && PT_PROT_STALL == 10 && PT_PROT_FAIL == 11 && PT_MOUNT == 12 && PT_UNMOUNT == 13 && PT_SKIP == 14 && PD_REP == 15 && PD_CHG == 16
               && PD_LOST == 17 && PD_DROP == 18 && PD_HOLD == 19 && PD_MOUNT == 20 && PD_UNMOUNT == 21 && PD_UNSUP == 22 && PD_NAMED == 23 && PD_OTHER == 24
               && PD_MAP == 25 && PT_PARK == 26 && PT_UNPARK == 27 && PT_PDROP == 28, "MJ-12.2: the stat.pt indices");

static void layout(void)
{
    KCHECK(sizeof(usb_cells_t) == 10496u, "the block is 10,496 bytes (the asserts above are the proof; this line is the witness)");
    KCHECK(((uintptr_t)&g_usb_cells.ptt % 128u) == 0u, "ptt is 128-byte aligned in the real cell");
    KCHECK(sizeof(am_pad_map_t) <= 64u, "sizeof(am_pad_map_t) = %zu (expected 48 by hand count: MJ-4.5; at most 64)", sizeof(am_pad_map_t));
}

/* ---- (A) core 0's order ---------------------------------------------------------------------------------------------------- */
static void order(void)
{
    unsigned i;
    int ran = 0;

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
        g_magic_ok = g_start_magic_ok = g_start_kbt_ok = 0;
        g_seen_state = 0u; g_seen_vid = g_seen_pid = 0u; g_seen_maplen = 0u;
        memset(&g_seen_map, 0, sizeof g_seen_map);
        usb_boot_run();
        ran++;
        if (c->start == 1) {
            KCHECK(g_ev_magic != 0 && g_ev_start != 0 && g_ev_magic < g_ev_start, "%s: stlr ptt.magic (event %d) BEFORE stlr ctl.start (event %d)", c->name, g_ev_magic, g_ev_start);
            KCHECK(g_magic_ok, "%s: the value stored is 0x50545431", c->name);
            KCHECK(g_seen_state == 1u, "%s: at the magic's store ptt.state was already 1 (the walk succeeded; got %u)", c->name, g_seen_state);
            KCHECK(g_seen_vid == 0x0079u && g_seen_pid == 0x181Cu, "%s: at the magic's store vid:pid were already 0x0079:0x181C (got %04X:%04X)", c->name, g_seen_vid, g_seen_pid);
            KCHECK(g_seen_maplen == (uint32_t)sizeof(am_pad_map_t), "%s: at the magic's store maplen was already sizeof(am_pad_map_t) = %zu (got %u)", c->name, sizeof(am_pad_map_t), g_seen_maplen);
            KCHECK(map_is_cpro(&g_seen_map), "%s: at the magic's store the map's fields were already those of the 123-byte descriptor (MJ-7.8)", c->name);
            KCHECK(g_start_magic_ok && g_start_kbt_ok, "%s: at ctl.start's store ptt.magic and R0573's kbt.magic were set", c->name);
            KCHECK(g_usb_cells.ptt.magic == 0x50545431u && g_usb_cells.ptt.state == 1u && g_usb_cells.ptt.vid == 0x0079u && g_usb_cells.ptt.pid == 0x181Cu,
                   "%s: at the end the cell holds the magic, state 1, 0079:181C", c->name);
            KCHECK(is_zero(g_usb_cells.ptt.map + sizeof(am_pad_map_t), 64u - (unsigned)sizeof(am_pad_map_t)) && is_zero(g_usb_cells.ptt.rsv, sizeof g_usb_cells.ptt.rsv),
                   "%s: the map's tail and the reserved bytes of the cell are zero", c->name);
        } else {
            KCHECK(g_ev_magic == 0 && g_usb_cells.ptt.magic == 0u && g_usb_cells.ptt.state == 0u && g_usb_cells.ptt.vid == 0u && g_usb_cells.ptt.pid == 0u
                   && g_usb_cells.ptt.maplen == 0u && is_zero(g_usb_cells.ptt.map, 64u),
                   "%s: a FAIL path (start %u): no table built, the magic never stored", c->name, g_usb_cells.ctl.start);
        }
    }
    KCHECK(ran == (int)NSC && ran >= 10, "%d scenarios of R0568's T-BOOT run", ran);
}

/* ---- (B) stat.pt's seqlock ---------------------------------------------------------------------------------------------------- */
static volatile int g_wstop;
static void *writer_thread(void *a)
{
    uint32_t v = 0u, i;
    (void)a;
    while (!g_wstop) {
        v++;
        for (i = 0u; i < USB_PT_N; i++) usbh_state.ptr.pt[i] = v * 64u + i;
        usbh_state.polls = v;
        usbh_state.events = ~v;
        usbh_publish();
        for (i = 0u; i < 300u; i++) __asm__ volatile("" ::: "memory");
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
    for (i = 0u; i < USB_PT_N; i++) usbh_state.ptr.pt[i] = 5000u + 11u * i;
    for (i = 0u; i < USB_KB_N; i++) usbh_state.kb.kb[i] = 1000u + 7u * i;
    s0 = g_usb_cells.stat.seq;
    usbh_publish();
    KCHECK((g_usb_cells.stat.seq & 1u) == 0u && g_usb_cells.stat.seq == s0 + 2u, "usbh_publish leaves seq even, advanced by 2");
    for (i = 0u; i < USB_PT_N; i++) KCHECK(g_usb_cells.stat.pt[i] == 5000u + 11u * i, "stat.pt[%u] is the glue's counter %u", i, i);
    for (i = 0u; i < USB_KB_N; i++) KCHECK(g_usb_cells.stat.kb[i] == 1000u + 7u * i, "stat.kb[%u] is still the keyboard's counter %u (R0573 unchanged)", i, i);
    memset(&o, 0, sizeof o);
    KCHECK(usb0_read_stat(&o) == 1, "the real reader accepts a stable cell");
    for (i = 0u; i < USB_PT_N; i++) if (o.pt[i] != 5000u + 11u * i) { KCHECK(0, "the reader's pt[%u] = %u", i, o.pt[i]); break; }
    g_usb_cells.stat.seq |= 1u;
    KCHECK(usb0_read_stat(&o) == 0, "the reader gives up on an odd sequence");
    g_usb_cells.stat.seq &= ~1u;
    for (i = 0u; i < USB_PT_N; i++) usbh_state.ptr.pt[i] = i;
    for (i = 0u; i < USB_KB_N; i++) usbh_state.kb.kb[i] = i;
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
            for (j = 0u; j < USB_PT_N; j++) if (o.pt[j] != v * 64u + j) { torn++; break; }
        } else rejected++;
    }
    g_wstop = 1;
    pthread_join(t, NULL);
    KCHECK(reads > 1000u && torn == 0u, "the reader against a writer thread: %u snapshots accepted (%u retried out), %u torn", reads, rejected, torn);
}

/* ---- (C) core 3's init against the cell ------------------------------------------------------------------------------------- */
static unsigned notes_ptt(uint32_t *n_last)
{
    uint32_t h = g_usb_cells.logw.head, i;
    unsigned k = 0u;
    for (i = 0u; i < h && i < USB_LOG_N; i++) {
        const usb_rec_t *r = &g_usb_cells.logw.rec[i];
        if (r->type == USBH_REC_NOTE && r->a == USBH_NOTE_PTT) { k++; if (n_last) *n_last = r->b; }
    }
    return k;
}
static void cell_fill(uint32_t state, uint32_t maplen, uint32_t magic)
{
    am_pad_map_t m;
    unsigned i;
    memset(&g_usb_cells, 0, sizeof g_usb_cells);
    memset(&usbh_state, 0, sizeof usbh_state);
    usbh_state.cells = &g_usb_cells;
    usbh_state.freq = 1000000u;
    usbh_state.t0 = 1000u;
    am_keymap_build(g_usb_cells.kbt.keymap, AM_KEYMAP_ISO);
    am_hostmap_build(g_usb_cells.kbt.hostmap);
    g_usb_cells.kbt.form = (uint32_t)AM_KEYMAP_ISO;
    g_usb_cells.kbt.magic = USB_KBT_MAGIC;
    (void)am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &m);
    g_usb_cells.ptt.state = state;
    g_usb_cells.ptt.vid = AM_PAD_QUIRK_CPRO_VID;
    g_usb_cells.ptt.pid = AM_PAD_QUIRK_CPRO_PID;
    g_usb_cells.ptt.maplen = maplen;
    for (i = 0u; i < sizeof m && i < 64u; i++) g_usb_cells.ptt.map[i] = ((const uint8_t *)&m)[i];
    g_usb_cells.ptt.magic = magic;
}
static void core3_init(void)
{
    uint32_t n = 0u, i;
    const uint8_t *a, *b;

    /* a good cell */
    cell_fill(1u, (uint32_t)sizeof(am_pad_map_t), 0x50545431u);
    usbh_kbd_init();
    usbh_ptr_init(8000u, 1000000u);
    KCHECK(usbh_state.ptr.enabled == 1u && usbh_state.ptr.pt[PD_MAP] == 1u, "a good cell: the glue is enabled and pd_map is 1");
    KCHECK(notes_ptt(NULL) == 0u, "a good cell: no ptt note");
    KCHECK(map_is_cpro(&usbh_state.ptr.map), "the map copied into the state has the fields of MJ-7.8");
    a = (const uint8_t *)&usbh_state.ptr.map; b = g_usb_cells.ptt.map;
    for (i = 0u; i < (uint32_t)sizeof(am_pad_map_t); i++) if (a[i] != b[i]) break;
    KCHECK(i == (uint32_t)sizeof(am_pad_map_t), "the copy is byte for byte the cell's map (MJ-4.6)");
    /* the mouse mounts and states its attach on a good cell */
    usbh_state.s[2].used = 1u; usbh_state.s[2].p[0].dci = 3u; usbh_state.s[2].p[0].hid = 1u; usbh_state.s[2].p[0].pk = 1u;
    usbh_ptr_mount(2u, 0u);
    KCHECK(g_usb_cells.kbw.wr == 5u && g_usb_cells.kbw.data[2] == 0x09u && g_usb_cells.kbw.data[3] == 0x01u, "the mouse's mount publishes DEV_STATUS(0x01): one frame of 5 bytes (type 9, arg 1)");

    /* a wrong magic: the pad is DISABLED, one note with n = the value read, the mouse unaffected */
    cell_fill(1u, (uint32_t)sizeof(am_pad_map_t), 0x50545430u);
    usbh_kbd_init();
    usbh_ptr_init(8000u, 1000000u);
    KCHECK(usbh_state.ptr.pt[PD_MAP] == 0u, "a wrong magic: pd_map 0 (the pad is disabled)");
    KCHECK(notes_ptt(&n) == 1u && n == 0x50545430u, "a wrong magic: ONE note what=ptt, n = the value read (0x%08X)", n);
    usbh_state.s[2].used = 1u; usbh_state.s[2].p[0].dci = 3u; usbh_state.s[2].p[0].hid = 1u; usbh_state.s[2].p[0].pk = 1u;
    usbh_ptr_mount(2u, 0u);
    KCHECK(g_usb_cells.kbw.wr == 5u, "a wrong ptt magic: the mouse still mounts and states its attach (the mouse is unaffected)");
    /* an unwritten cell reads zeros: the same disabled state, n = 0 */
    cell_fill(0u, 0u, 0u);
    usbh_kbd_init();
    usbh_ptr_init(8000u, 1000000u);
    KCHECK(usbh_state.ptr.pt[PD_MAP] == 0u && notes_ptt(&n) == 1u && n == 0u, "an unwritten cell: pd_map 0, one note with n = 0");

    /* a wrong maplen: disabled, the note says 0xFFFF0000 | maplen */
    cell_fill(1u, (uint32_t)sizeof(am_pad_map_t) + 4u, 0x50545431u);
    usbh_kbd_init();
    usbh_ptr_init(8000u, 1000000u);
    KCHECK(usbh_state.ptr.pt[PD_MAP] == 0u, "a wrong maplen: pd_map 0");
    KCHECK(notes_ptt(&n) == 1u && n == (0xFFFF0000u | ((uint32_t)sizeof(am_pad_map_t) + 4u)), "a wrong maplen: ONE note with n = 0xFFFF0000 | maplen (got 0x%08X)", n);
    cell_fill(1u, (uint32_t)sizeof(am_pad_map_t) - 1u, 0x50545431u);
    usbh_kbd_init();
    usbh_ptr_init(8000u, 1000000u);
    KCHECK(usbh_state.ptr.pt[PD_MAP] == 0u && notes_ptt(&n) == 1u && n == (0xFFFF0000u | ((uint32_t)sizeof(am_pad_map_t) - 1u)), "a maplen one short: disabled, the note carries it");

    /* state 2: the walk failed (a build defect): the pad is REFUSED (pd_map 2), no ptt note */
    cell_fill(2u, (uint32_t)sizeof(am_pad_map_t), 0x50545431u);
    usbh_kbd_init();
    usbh_ptr_init(8000u, 1000000u);
    KCHECK(usbh_state.ptr.pt[PD_MAP] == 2u, "state 2: pd_map 2 (the refused pad)");
    KCHECK(notes_ptt(NULL) == 0u, "state 2: no ptt note (the cell is well-formed; the walk is what failed)");

    /* a wrong kbt magic (R0573's cell): the keyboard glue is disabled and with it the mouse and the pad (MJ-8.1, MJ-4.3 last sentence) */
    cell_fill(1u, (uint32_t)sizeof(am_pad_map_t), 0x50545431u);
    g_usb_cells.kbt.magic = 0u;
    usbh_kbd_init();
    usbh_ptr_init(8000u, 1000000u);
    KCHECK(usbh_state.ptr.enabled == 0u, "a wrong kbt magic disables the pointing glue too");
    usbh_state.s[2].used = 1u; usbh_state.s[2].p[0].dci = 3u; usbh_state.s[2].p[0].hid = 1u; usbh_state.s[2].p[0].pk = 1u;
    usbh_ptr_mount(2u, 0u);
    KCHECK(g_usb_cells.kbw.wr == 0u, "a disabled glue publishes nothing at a mouse mount");
}

int main(void)
{
    int f;
    printf("=== R0574 T-PTT: the pad table (the cell ptt), core 0's order, core 3's reading, stat.pt's seqlock ===\n");
    layout();
    printf("  [%s] (L) the layout: ptt at 10,368, the block 10,496 bytes, stat.pt[29] at 176 (the static asserts hold at compile time)\n", kfails ? "FAIL" : "PASS");
    f = kfails; order();
    printf("  [%s] (A) core 0's order: the table (state, identity, maplen, map), then the magic (stlr), then ctl.start (stlr); nothing on a FAIL path\n", kfails > f ? "FAIL" : "PASS");
    f = kfails; seqlock();
    printf("  [%s] (B) stat.pt through the seqlock: the real writer, the real reader, a writer thread\n", kfails > f ? "FAIL" : "PASS");
    f = kfails; core3_init();
    printf("  [%s] (C) core 3's init: a good cell, a wrong magic, a wrong maplen, state 2, a wrong kbt magic\n", kfails > f ? "FAIL" : "PASS");
    printf("T-PTT: %d checks, %d PASS, %d FAIL\n[%s] T-PTT\n", kpass + kfails, kpass, kfails, kfails ? "FAIL" : "PASS");
    return kfails ? 1 : 0;
}
