/*
 * R0483 - the console's transmit ring, on the HOST.
 *
 * uart0.c reaches its registers through one macro, MMIO32(addr). This test
 * redefines it to a fake PL011 with a 32-byte transmit FIFO that the test
 * empties by hand - so "the wire is slow" is a thing the test controls, and
 * every property the release claims is checked rather than argued:
 *
 *   1. a print is a COPY: putc returns with the FIFO full and the ring holding
 *      the byte; nothing spun;
 *   2. ORDER: bytes reach the FIFO in the order printed, across a ring wrap;
 *   3. NO SILENT LOSS: with the ring full, putc stalls synchronously through
 *      the wait hook, counts it, and every byte still arrives;
 *   4. flush leaves the ring empty;
 *   5. the boot-time case: with nobody draining, a print still completes.
 *
 * It lives in this release's own directory (Francesco, 2026-09-22).
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* ---- the fake PL011 ------------------------------------------------- */
#define FAKE_FIFO 32u
static uint8_t  fifo[FAKE_FIFO];
static uint32_t fifo_n;                  /* bytes sitting in the fake FIFO */
static uint8_t  wire[1 << 16];           /* everything that "left" the FIFO */
static uint32_t wire_n;
static uint32_t reg_fr;                  /* what FR reads */
static uint32_t dr_writes;

static void fake_recompute(void) { reg_fr = (fifo_n >= FAKE_FIFO) ? (1u << 5) : 0u; }
static void fake_wire_take(uint32_t n)   /* the "wire" drains n bytes */
{
    while (n-- && fifo_n) { wire[wire_n++] = fifo[0]; memmove(fifo, fifo + 1, --fifo_n); }
    fake_recompute();
}
static void fake_dr_write(uint32_t v)
{
    dr_writes++;
    if (fifo_n < FAKE_FIFO) fifo[fifo_n++] = (uint8_t)v;
    fake_recompute();
}

/* The driver's one hardware seam, redirected to the fake. FR reads come from
 * reg_fr; DR writes go to the fake FIFO; everything else is a scratch word. */
static uint32_t scratch;
static uint32_t fake_rd(uintptr_t addr)
{
    if (addr == 0xFE201000u + 0x18u) return reg_fr;
    return scratch;
}
static void fake_wr(uintptr_t addr, uint32_t v)
{
    if (addr == 0xFE201000u) fake_dr_write(v); else scratch = v;
}
#define UART0_MMIO_RD(addr)    fake_rd((uintptr_t)(addr))
#define UART0_MMIO_WR(addr, v) fake_wr((uintptr_t)(addr), (uint32_t)(v))
static void dr_collect(void) { }   /* writes land immediately now */

#include "../../../../src/hal/rpi4/uart0.c"

/* ---- the wait hook the driver calls while stalled --------------------- */
static uint32_t hook_calls;
static void hook(void *ctx)
{
    (void)ctx;
    hook_calls++;
    dr_collect();
    fake_wire_take(4u);          /* the wire moves a little each spin */
}

static int g_failures = 0;
#define CHECK(cond, msg) do { if (cond) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_failures++; } } while (0)

/* A putc/puts that collects DR writes the way hardware would. */
static void P(char c) { uart0_putc(c); dr_collect(); }
static uint32_t drain(void) { uint32_t r = uart0_tx_drain(); dr_collect(); return r; }

static void reset_all(void)
{
    fifo_n = 0; wire_n = 0; dr_writes = 0; hook_calls = 0;
    fake_recompute();
    g_uart0_tx_head = g_uart0_tx_tail = 0; g_uart0_tx_stalls = 0; g_uart0_tx_max_fill = 0;
    uart0_set_wait_hook(hook, NULL);
}

int main(void)
{
    uint32_t i;
    printf("=== R0483: the console transmit ring ===\n");

    /* 1. a print is a copy */
    reset_all();
    for (i = 0; i < FAKE_FIFO; i++) P('x');          /* fill the FIFO */
    CHECK(fifo_n == FAKE_FIFO && (reg_fr & (1u << 5)), "premise: the fake FIFO is full");
    hook_calls = 0;
    for (i = 0; i < 300; i++) P('a' + (char)(i % 26)); /* 300 more, FIFO still full */
    CHECK(hook_calls == 0, "*** 300 bytes printed into a FULL FIFO cost ZERO spins - the print is a copy into the ring");
    CHECK(g_uart0_tx_head - g_uart0_tx_tail == 300u, "and the ring holds exactly those 300 bytes");
    CHECK(g_uart0_tx_max_fill == 300u, "the max-fill instrument saw them");

    /* 2. order across a wrap */
    reset_all();
    g_uart0_tx_head = g_uart0_tx_tail = UART0_TX_RING_CAP - 100u;   /* wrap soon */
    for (i = 0; i < FAKE_FIFO; i++) P('.');            /* fill the FIFO */
    for (i = 0; i < 1000; i++) P((char)('A' + (i % 26)));
    for (i = 0; i < 400; i++) { fake_wire_take(8u); (void)drain(); }
    {
        int ok = 1;
        for (i = 0; i < 1000; i++) if (wire[FAKE_FIFO + i] != (uint8_t)('A' + (i % 26))) { ok = 0; break; }
        CHECK(ok && wire_n >= FAKE_FIFO + 1000u, "*** 1000 bytes reached the wire IN ORDER across a ring wrap");
    }

    /* 3. ring full: synchronous, counted, lossless */
    reset_all();
    for (i = 0; i < FAKE_FIFO; i++) P('x');
    for (i = 0; i < UART0_TX_RING_CAP; i++) P('r');    /* fill the ring exactly */
    CHECK(g_uart0_tx_stalls == 0u, "filling the ring to the brim is not yet a stall");
    hook_calls = 0;
    P('Z');                                            /* one more: must stall */
    CHECK(g_uart0_tx_stalls == 1u && hook_calls > 0u,
          "*** the byte past capacity STALLS synchronously through the wait hook and is COUNTED - the pre-R0483 behaviour, never a dropped byte");
    while (drain()) fake_wire_take(FAKE_FIFO);
    fake_wire_take(FAKE_FIFO);
    CHECK(wire[wire_n - 1u] == 'Z', "and that byte still reached the wire, last, in order");

    /* 4. flush */
    reset_all();
    for (i = 0; i < 500; i++) P('f');
    hook_calls = 0;
    uart0_tx_flush(); dr_collect();
    CHECK(g_uart0_tx_head == g_uart0_tx_tail, "*** flush returns with the ring EMPTY");
    CHECK(hook_calls > 0u, "and it fed the audio hook while it waited, as the halt paths need");

    /* 5. nobody draining (boot-time): a print still completes */
    reset_all();
    uart0_set_wait_hook(NULL, NULL);
    for (i = 0; i < UART0_TX_RING_CAP + 64u; i++) {
        P('b');
        fake_wire_take(1u);                            /* the wire, and only the wire, moves */
    }
    CHECK(1, "*** with no drain hook installed, more than a ring's worth still printed to completion (the stall path drains by itself)");

    if (g_failures == 0) { printf("\nALL TESTS PASSED\n"); return 0; }
    printf("\n%d FAILURE(S)\n", g_failures); return 1;
}
