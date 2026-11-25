/*
 * test_usbh_cells.c - R0568 Gate 3, T-CELLS (spec revision 5, 4.3, 7.3, 11.2; AT-5). Model in force: Opus 5.5.
 *
 * (1) usb_cells.h's layout: ctl 0/128, stat 128/384, logw 512/8,320 (head in its own 128 bytes, rec at +128), logr 8,832/128, total 8,960;
 *     every cell 128-aligned (also _Static_assert'ed in the header; checked here at run time on a real object).
 * (2) THE LOG RING with the real producer (usb_worker.c's usbh_log) and the real consumer (usb_boot.c's static usb0_drain, reached by
 *     #including usb_boot.c, his G3-F3 "a: i test includono usb_boot.c (Recommended)"): every order of three producer steps and three
 *     consumer steps (20 orders), each ending with a final drain, prints the three records once each, in order; the ring full (300 records
 *     with no drain: 256 kept, lost 44, the 256 drained in order); the wrap of head mod 2^32 (head = tail = 0xFFFFFFF0, 40 records).
 * (3) THE DRAIN'S BOUNDS (spec 7.3; K29): a UART model whose room falls with every byte put; the drain never puts a line that would leave
 *     less than 1,024 bytes free (the model's "synchronous drain" counter stays 0 - uart0's ring would otherwise drain synchronously,
 *     uart0.c:112-117), at most 16 records and 512 bytes a call.
 * (4) THE STAT SEQLOCK: the real reader (usb_boot.c's usb0_read_stat) accepts a stable cell, and with an odd seq gives up after 8 tries;
 *     the real writer (usbh_publish) leaves seq even and the fields published. And a MODEL of the protocol in the code's own load and store
 *     order (the reader: seq, the fields, seq; the writer's six stores: seq odd, four fields, seq even), every interleaving (924): a read
 *     the reader accepts is never torn (all fields old or all new). The model is not the code; it states the order the code uses.
 * Built -DUSBH_HOST_FAKE -DUSBP_HOST_FAKE; this file defines both seams (no device is touched).
 */
#include "usb_boot.c"
#include "usb_host.h"
#include "usb_host_hw.h"

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

/* ---- the seams ------------------------------------------------------------------------------------------------------------ */
usb_cells_t g_usb_cells;
static uint64_t g_now = 1000u;
static char g_out[1u << 20];
static size_t g_outn;
static uint32_t g_room = 4096u, g_sync_drains, g_puts_bytes;

/* the UART model: a 4,096-byte ring that the test empties between calls; a put of more than the room is a synchronous drain */
void usbp_hw_puts(const char *s)
{
    size_t n = strlen(s);
    if (n > g_room) g_sync_drains++;
    g_room = n > g_room ? 0u : g_room - (uint32_t)n;
    g_puts_bytes += (uint32_t)n;
    if (g_outn + n + 1u < sizeof g_out) { memcpy(g_out + g_outn, s, n + 1u); g_outn += n; }
}
void usbp_hw_flush(void) {}
uint64_t usbp_hw_now(void) { return g_now++; }
uint64_t usbp_hw_now_sync(void) { return g_now++; }
uint64_t usbp_hw_freq(void) { return 1000000u; }
uint32_t usbp_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbp_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint32_t usbp_hw_isr(void) { return 0u; }
void usbp_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbp_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbp_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbp_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }
int usbp_prop(uint32_t tag, uint32_t r, uint32_t v, uint32_t *c, uint32_t *t, uint32_t *o) { (void)tag; (void)r; (void)v; *c = 0; *t = 0; *o = 0; return 1; }
int usb0_prop(uint32_t tag, uint32_t r, uint32_t v, uint32_t *c, uint32_t *t, uint32_t *o) { return usbp_prop(tag, r, v, c, t, o); }
uint32_t usb0_hw_tx_room(void) { return g_room; }
uint32_t usb0_hw_core3_fault(void) { return 0u; }
uint32_t usb0_hw_stack_hw(void) { return 0u; }
/* the worker's seam: never reached by these cases but for the clock */
uint32_t usbh_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbh_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint64_t usbh_hw_now(void) { return g_now; }
uint64_t usbh_hw_freq(void) { return 1000000u; }
void usbh_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbh_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbh_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }

static void ring_reset(uint32_t at)
{
    memset(&g_usb_cells, 0, sizeof g_usb_cells);
    memset(&usbh_state, 0, sizeof usbh_state);
    usbh_state.cells = &g_usb_cells;
    usbh_state.freq = 1000000u;
    usbh_state.t0 = g_now;
    g_usb_cells.logw.head = at;
    g_usb_cells.logr.tail = at;
    g_outn = 0u; g_out[0] = '\0';
    g_room = 4096u; g_sync_drains = 0u;
}

/* the printed records' sequence numbers, in order */
static int seqs(uint32_t *out, int max)
{
    int n = 0;
    const char *p = g_out;
    while ((p = strstr(p, " #")) != NULL && n < max) { out[n++] = (uint32_t)strtoul(p + 2, NULL, 10); p += 2; }
    return n;
}

static void produce(void) { usbh_log(USBH_REC_NOTE, 0xFFu, USBH_NOTE_DEBOUNCE, 1u, 0u, 0u, 0u, 0u); }
static void consume(void) { g_room = 4096u; usb0_drain(); }

int main(void)
{
    uint32_t s[400];
    int n, i, k;

    printf("=== R0568 T-CELLS: the shared cells, the log ring, the drain's bounds, the stat seqlock (spec 4.3, 7.3) ===\n");
    /* (1) */
    CHECK(offsetof(usb_cells_t, ctl) == 0u && sizeof(usb_ctl_t) == 128u, "ctl at 0, 128 bytes");
    CHECK(offsetof(usb_cells_t, stat) == 128u && sizeof(usb_stat_t) == 384u, "stat at 128, 384 bytes");
    CHECK(offsetof(usb_cells_t, logw) == 512u && sizeof(usb_logw_t) == 8320u && offsetof(usb_logw_t, rec) == 128u, "logw at 512, 8,320 bytes, rec at +128");
    CHECK(offsetof(usb_cells_t, logr) == 8832u && sizeof(usb_logr_t) == 128u, "logr at 8,832, 128 bytes");
    CHECK(sizeof(usb_cells_t) == 8960u && sizeof(usb_rec_t) == 32u, "the block is 8,960 bytes, a record 32");
    CHECK(((uintptr_t)&g_usb_cells.ctl % 128u) == 0u && ((uintptr_t)&g_usb_cells.stat % 128u) == 0u && ((uintptr_t)&g_usb_cells.logw % 128u) == 0u
          && ((uintptr_t)&g_usb_cells.logr % 128u) == 0u, "every cell 128-aligned");
    CHECK(USB_CTL_START == 0, "USB_CTL_START = 0");
    printf("  [%s] (1) the layout: ctl 0/128, stat 128/384, logw 512/8,320, logr 8,832/128, total 8,960; every cell 128-aligned\n", fails ? "FAIL" : "PASS");

    /* (2) every order of three P and three C (C(6,3) = 20), then a final drain */
    k = fails;
    for (int m = 0; m < 64; m++) {
        if (__builtin_popcount((unsigned)m) != 3) continue;
        ring_reset(0u);
        for (i = 0; i < 6; i++) { if (m & (1 << i)) produce(); else consume(); }
        consume();
        n = seqs(s, 8);
        CHECK(n == 3 && s[0] == 1u && s[1] == 2u && s[2] == 3u, "order 0x%02x: printed %d records (%u %u %u), want 1 2 3", m, n, s[0], s[1], s[2]);
        CHECK(g_usb_cells.logr.tail == g_usb_cells.logw.head && g_usb_cells.logw.head == 3u, "order 0x%02x: tail %u head %u", m, g_usb_cells.logr.tail, g_usb_cells.logw.head);
    }
    printf("  [%s] (2a) the 20 orders of three producer and three consumer steps: each record printed once, in order\n", fails > k ? "FAIL" : "PASS");
    k = fails;
    ring_reset(0u);
    for (i = 0; i < 300; i++) produce();
    CHECK(g_usb_cells.logw.head == 256u && usbh_state.lost_seen == 44u, "the ring full: head %u lost %u, want 256 and 44", g_usb_cells.logw.head, usbh_state.lost_seen);
    for (i = 0; i < 40; i++) consume();
    n = seqs(s, 400);
    CHECK(n == 256, "the full ring drained %d records, want 256", n);
    for (i = 0; i < n; i++) if (s[i] != (uint32_t)(i + 1)) { CHECK(0, "the full ring: record %d has seq %u", i, s[i]); break; }
    printf("  [%s] (2b) the ring full: 300 records with no drain keep 256, lost 44; the 256 drain in order\n", fails > k ? "FAIL" : "PASS");
    k = fails;
    ring_reset(0xFFFFFFF0u);
    for (i = 0; i < 40; i++) { produce(); if ((i % 7) == 6) consume(); }
    for (i = 0; i < 8; i++) consume();
    n = seqs(s, 400);
    CHECK(n == 40 && g_usb_cells.logw.head == 0xFFFFFFF0u + 40u && g_usb_cells.logr.tail == g_usb_cells.logw.head, "the wrap: %d records, head 0x%08x", n, g_usb_cells.logw.head);
    for (i = 0; i < n; i++) if (s[i] != (uint32_t)(i + 1)) { CHECK(0, "the wrap: record %d has seq %u", i, s[i]); break; }
    printf("  [%s] (2c) the wrap of head mod 2^32 (from 0xFFFFFFF0, 40 records): in order, none lost\n", fails > k ? "FAIL" : "PASS");

    /* (3) the drain's bounds */
    k = fails;
    ring_reset(0u);
    for (i = 0; i < 200; i++) produce();
    {
        uint32_t calls = 0u, before;
        while (g_usb_cells.logr.tail != g_usb_cells.logw.head && calls < 400u) {
            uint32_t t0 = g_usb_cells.logr.tail;
            g_room = (calls % 3u == 0u) ? 1100u : (calls % 3u == 1u) ? 1023u : 4096u;   /* little room, none to spare, all */
            before = g_puts_bytes;
            usb0_drain();
            CHECK(g_usb_cells.logr.tail - t0 <= 16u, "call %u drained %u records (more than 16)", calls, g_usb_cells.logr.tail - t0);
            CHECK(g_puts_bytes - before <= 512u, "call %u put %u bytes (more than 512)", calls, g_puts_bytes - before);
            CHECK(g_room >= 1024u || g_puts_bytes == before, "call %u left %u bytes of room after putting", calls, g_room);
            calls++;
        }
        CHECK(g_usb_cells.logr.tail == g_usb_cells.logw.head, "the 200 records were not all drained in 400 calls");
        CHECK(g_sync_drains == 0u, "the UART model drained synchronously %u times", g_sync_drains);
    }
    printf("  [%s] (3) the drain: never below 1,024 bytes of room (no synchronous drain), at most 16 records and 512 bytes a call\n", fails > k ? "FAIL" : "PASS");

    /* (4) the stat seqlock: the real reader and writer */
    k = fails;
    {
        usb_stat_t o;
        memset(&g_usb_cells, 0, sizeof g_usb_cells);
        g_usb_cells.stat.seq = 4u; g_usb_cells.stat.polls = 77u; g_usb_cells.stat.state = USB_ST_RUN;
        CHECK(usb0_read_stat(&o) == 1 && o.polls == 77u && o.state == USB_ST_RUN, "the reader does not accept a stable cell");
        g_usb_cells.stat.seq = 5u;
        CHECK(usb0_read_stat(&o) == 0, "the reader accepts an odd seq (it must give up after 8 tries)");
        memset(&usbh_state, 0, sizeof usbh_state);
        usbh_state.cells = &g_usb_cells; g_usb_cells.stat.seq = 6u;
        usbh_state.polls = 123u; usbh_state.phase = USB_ST_RUN; usbh_state.ndev = 3u;
        usbh_publish();
        CHECK(g_usb_cells.stat.seq == 8u && g_usb_cells.stat.polls == 123u && g_usb_cells.stat.ndev == 3u, "the writer: seq %u polls %u", g_usb_cells.stat.seq, g_usb_cells.stat.polls);
    }
    /* the model: writer W0 seq=odd, W1..W4 fields := new, W5 seq=even; reader R0 seq, R1..R4 fields, R5 seq; every interleaving */
    {
        int acc = 0, total = 0, torn = 0;
        for (unsigned m = 0; m < (1u << 12); m++) {
            if (__builtin_popcount(m) != 6) continue;
            uint32_t seq = 2u, f[4] = { 0, 0, 0, 0 }, r0 = 0, rf[4] = { 0 }, r5;
            int wi = 0, ri = 0, ok = 1;
            total++;
            for (int b = 0; b < 12; b++) {
                if (m & (1u << b)) {          /* a writer store */
                    if (wi == 0) seq = 3u; else if (wi <= 4) f[wi - 1] = 1u; else seq = 4u;
                    wi++;
                } else {                      /* a reader load */
                    if (ri == 0) { r0 = seq; if (r0 & 1u) ok = 0; }
                    else if (ri <= 4) rf[ri - 1] = f[ri - 1];
                    else { r5 = seq; if (r5 != r0) ok = 0; }
                    ri++;
                }
            }
            if (ok) {
                acc++;
                if (!((rf[0] == rf[1] && rf[1] == rf[2] && rf[2] == rf[3]))) torn++;
            }
        }
        CHECK(total == 924 && torn == 0 && acc > 0, "the model: %d interleavings, %d accepted, %d of them torn", total, acc, torn);
        printf("  [%s] (4) the seqlock: the real reader accepts a stable cell and gives up on an odd seq; the real writer publishes with seq even; the model: %d interleavings of the six stores, %d accepted reads, none torn\n",
               fails > k ? "FAIL" : "PASS", total, acc);
    }
    printf("T-CELLS: %s (%d failure%s)\n", fails ? "FAIL" : "PASS", fails, fails == 1 ? "" : "s");
    return fails ? 1 : 0;
}
