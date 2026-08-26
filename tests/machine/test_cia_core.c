/*
 * test_cia_core.c
 *
 * Host-Side Automated Validation for R0406 - Custom Chipset: the 8520
 * CIA chip core (ADR-0022). Same tiny, dependency-free [PASS]/[FAIL]
 * style as every other test file in this project.
 *
 * These tests were written against R0404's research record PLUS the
 * five Appendix F leaves fetched at R0405's Gate 2 (nodes 014F-0153,
 * including node0153's documented reset state) and ADR-0022 rev 2
 * (conventions CC-1..CC-3, CC-5). The chip is tested HERE as a pure component:
 * two independent instances of one model, register file semantics,
 * timers, TOD, ICR, ports, and the OVL read point. What is NOT here,
 * per ADR-0022 D7 and the release's own scope: the memory window
 * routing (CC-1 lives in the router's own suite once the wiring
 * release lands), INTENA/INTREQ, E-synchronized access timing, and
 * every external pin driver.
 */
#include "aminds/am_cia.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

static uint8_t rd(am_cia_t *c, uint8_t reg)
{
    uint8_t v = 0xEEu;
    (void)am_cia_read(c, reg, &v);
    return v;
}

/* ------------------------------------------------------------------ */

static void test_lifecycle_and_reset_state(void)
{
    am_cia_t c;
    uint8_t v;

    printf("lifecycle and the node0153 reset state:\n");

    CHECK(am_cia_init(NULL) == AM_ERROR_INVALID_ARGUMENT, "init(NULL) rejected");
    CHECK(am_cia_init(&c) == AM_OK, "init succeeds");

    memset(&v, 0, sizeof(v));
    CHECK(am_cia_read(NULL, 0u, &v) == AM_ERROR_INVALID_ARGUMENT, "read(NULL cia) rejected");
    CHECK(am_cia_read(&c, 0u, NULL) == AM_ERROR_INVALID_ARGUMENT, "read(NULL out) rejected");
    CHECK(am_cia_read(&c, 0x10u, &v) == AM_ERROR_INVALID_ARGUMENT,
          "register select above 15 is the caller's routing defect: rejected, not masked");
    CHECK(am_cia_write(&c, 0x10u, 0u) == AM_ERROR_INVALID_ARGUMENT,
          "same rejection on the write side");

    /* node0153, transcribed: "port pins are set as inputs and port
     * registers to zero (although a read of the ports will return all
     * highs because of passive pull-ups). The timer control registers
     * are set to zero and the timer latches to all ones. All other
     * registers are reset to zero." */
    CHECK(rd(&c, AM_CIA_REG_DDRA) == 0x00u, "reset: DDRA all-input");
    CHECK(rd(&c, AM_CIA_REG_DDRB) == 0x00u, "reset: DDRB all-input");
    CHECK(rd(&c, AM_CIA_REG_PRA) == 0xFFu,
          "reset: port A reads its pulled-up idle (all bits input)");
    CHECK(rd(&c, AM_CIA_REG_PRB) == 0xFFu, "reset: port B reads pulled-up idle");
    CHECK(rd(&c, AM_CIA_REG_CRA) == 0x00u, "reset: CRA zero (timers stopped)");
    CHECK(rd(&c, AM_CIA_REG_CRB) == 0x00u, "reset: CRB zero");
    CHECK(rd(&c, AM_CIA_REG_ICR) == 0x00u, "reset: no interrupt data pending");
    CHECK(rd(&c, AM_CIA_REG_TODHI) == 0x00u && rd(&c, AM_CIA_REG_TODMID) == 0x00u
              && rd(&c, AM_CIA_REG_TODLO) == 0x00u,
          "reset: TOD reads zero");
    CHECK(c.tod_running == 1u,
          "reset: TOD is RUNNING (inference from node013C: stopping is a "
          "consequence of a time write, and none has occurred)");
    CHECK(c.ta.latch == 0xFFFFu && c.tb.latch == 0xFFFFu,
          "reset: 'the timer latches to all ones' (node0153) - NOT zero");
    CHECK(rd(&c, AM_CIA_REG_TAHI) == 0x00u && rd(&c, AM_CIA_REG_TALO) == 0x00u,
          "reset: the readable counter is ZERO (interpretation I-2: 'all other "
          "registers are reset to zero' covers the readable file)");
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_LOAD);
    CHECK(rd(&c, AM_CIA_REG_TAHI) == 0xFFu && rd(&c, AM_CIA_REG_TALO) == 0xFFu,
          "reset latch observable: a LOAD strobe alone loads $FFFF into the counter");
    (void)am_cia_reset(&c);
    /* I-2's full observable: started with no period write -> first E
     * step underflows at once, then 65536-E periods from $FFFF */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START);
    (void)am_cia_e_tick(&c);
    CHECK((c.icr_data & AM_CIA_ICR_TA) != 0u
              && rd(&c, AM_CIA_REG_TAHI) == 0xFFu && rd(&c, AM_CIA_REG_TALO) == 0xFFu,
          "I-2 observable: started without a period, the FIRST E step underflows "
          "and reloads $FFFF");
    (void)am_cia_reset(&c);
    CHECK(c.irq_line == 0u, "reset: /IRQ negated");

    /* the load-bearing consequence ADR-0022 D6 designs for */
    CHECK(am_cia_port_a_pin(&c, 0u) == 1,
          "reset: port A bit 0 reads 1 - the OVL wire sees overlay ASSERTED (ADR-0016 D4 derived)");

    CHECK(am_cia_reset(&c) == AM_OK, "reset() returns to the same state");
    CHECK(rd(&c, AM_CIA_REG_PRA) == 0xFFu, "post-reset port A idle again");

    memset(&c, 0, sizeof(c));
    CHECK(am_cia_read(&c, 0u, &v) == AM_ERROR_NOT_INITIALIZED,
          "an uninitialized instance is refused");
    CHECK(am_cia_port_a_pin(&c, 0u) == 1,
          "pin read of an uninitialized instance returns the pulled-up level, never crashes");
}

static void test_two_instances_are_independent(void)
{
    am_cia_t a, b;

    printf("one model, two instances (ADR-0022 D1):\n");

    (void)am_cia_init(&a);
    (void)am_cia_init(&b);
    (void)am_cia_write(&a, AM_CIA_REG_DDRA, 0xFFu);
    (void)am_cia_write(&a, AM_CIA_REG_PRA, 0x5Au);
    CHECK(rd(&a, AM_CIA_REG_PRA) == 0x5Au, "instance A holds its own port state");
    CHECK(rd(&b, AM_CIA_REG_PRA) == 0xFFu, "instance B is untouched by A's writes");
}

static void test_ports_and_ovl(void)
{
    am_cia_t c;

    printf("ports: DDR gating, latch/input mix, the OVL read point (D6):\n");

    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_PRA, 0x00u);
    CHECK(rd(&c, AM_CIA_REG_PRA) == 0xFFu,
          "latch written 0 but DDR all-input: read still shows the pulled-up inputs");
    CHECK(am_cia_port_a_pin(&c, 0u) == 1,
          "OVL read point: DDR input + pull-up = 1 even with latch bit 0 written 0");

    (void)am_cia_write(&c, AM_CIA_REG_DDRA, 0x01u);
    CHECK(am_cia_port_a_pin(&c, 0u) == 0,
          "DDRA bit0 output + latch 0: OVL read point now 0 (overlay released - the Kickstart sequence)");
    CHECK(rd(&c, AM_CIA_REG_PRA) == 0xFEu,
          "register read mixes: bit0 from latch (0), bits 7-1 from pulled-up inputs");

    (void)am_cia_write(&c, AM_CIA_REG_PRA, 0x01u);
    CHECK(am_cia_port_a_pin(&c, 0u) == 1, "latch bit0 back to 1: pin follows");

    c.port_a_input = 0x7Fu; /* wiring data: something external pulls bit 7 low */
    CHECK(rd(&c, AM_CIA_REG_PRA) == 0x7Fu,
          "an input-direction bit reads the wired input level, not the latch");
    CHECK(am_cia_port_a_pin(&c, 8u) == 1, "bit above 7 reads as a floating pulled-up line");
}

static void test_timer_basic_and_latch_reload(void)
{
    am_cia_t c;
    int i;

    printf("timer A: count, underflow, the three latch-reload rules (node0139):\n");

    (void)am_cia_init(&c);

    /* rule: high-byte write WHILE STOPPED loads counter from latch */
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x03u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x03u && rd(&c, AM_CIA_REG_TAHI) == 0x00u,
          "high-byte write while stopped: counter := latch (0x0003)");

    /* continuous mode, E input: start and count down */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START);
    (void)am_cia_e_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x02u, "one E tick: 3 -> 2");
    (void)am_cia_e_tick(&c);
    (void)am_cia_e_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x00u, "two more: at zero");

    /* rule: underflow reloads counter := latch, raises ICR TA */
    (void)am_cia_e_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x03u,
          "underflow: 'The timer latch is loaded into the timer on any timer underflow'");
    CHECK((c.icr_data & AM_CIA_ICR_TA) != 0u, "underflow set ICR DATA bit TA");
    CHECK(c.irq_line == 0u, "MASK clear: DATA set but /IRQ stays negated (node0142)");
    CHECK((rd(&c, AM_CIA_REG_CRA) & AM_CIA_CR_START) != 0u,
          "continuous mode: still running after underflow");

    /* rule: high-byte write while RUNNING loads the latch only */
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x01u);
    CHECK(rd(&c, AM_CIA_REG_TAHI) == 0x00u,
          "'If the timer is running, a write to the high byte will load the timer latch but not the counter'");
    CHECK(c.ta.latch == 0x0103u, "the latch itself took the write");

    /* rule: force-load strobe - CRA bit 4, never stored */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START | AM_CIA_CR_LOAD);
    CHECK(rd(&c, AM_CIA_REG_TAHI) == 0x01u && rd(&c, AM_CIA_REG_TALO) == 0x03u,
          "LOAD strobe: counter := latch immediately, even while running");
    CHECK((rd(&c, AM_CIA_REG_CRA) & AM_CIA_CR_LOAD) == 0u,
          "the strobe bit is not stored: CRA reads back without bit 4");

    /* one-shot: stops on underflow */
    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x01u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START | AM_CIA_CR_RUNMODE);
    (void)am_cia_e_tick(&c); /* 1 -> 0 */
    (void)am_cia_e_tick(&c); /* underflow */
    CHECK((rd(&c, AM_CIA_REG_CRA) & AM_CIA_CR_START) == 0u,
          "one-shot (RUNMODE=1): START cleared on underflow");
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x01u, "and the reload still happened");
    for (i = 0; i < 5; i++) {
        (void)am_cia_e_tick(&c);
    }
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x01u, "stopped: further E ticks do not count");

    /* CNT input mode: no driver this milestone, so no counting */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START | AM_CIA_CRA_INMODE);
    (void)am_cia_e_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x01u,
          "INMODE=CNT with no CNT driver: the timer holds (a floating input)");
}

static void test_timer_b_chains_on_timer_a(void)
{
    am_cia_t c;
    int i;

    printf("timer B: E mode, and INMODE=10 counting timer A underflows (node0149):\n");

    (void)am_cia_init(&c);
    /* A: period 2 (latch 1), continuous. B: count 2 A-underflows. */
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x01u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_TBLO, 0x01u);
    (void)am_cia_write(&c, AM_CIA_REG_TBHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_CRB, AM_CIA_CR_START | AM_CIA_CRB_INMODE_TA);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START);

    /* A (latch 1) underflows every 2nd E tick; B (latch 1) needs two
     * A-underflows to reach its own underflow */
    for (i = 0; i < 2; i++) {
        (void)am_cia_e_tick(&c);
    }
    CHECK((c.icr_data & AM_CIA_ICR_TA) != 0u, "timer A has underflowed (tick 2)");
    CHECK((c.icr_data & AM_CIA_ICR_TB) == 0u, "timer B not yet: it counted 1 -> 0");
    CHECK(rd(&c, AM_CIA_REG_TBLO) == 0x00u, "B sits at 0 after one A-underflow");
    for (i = 0; i < 2; i++) {
        (void)am_cia_e_tick(&c);
    }
    CHECK((c.icr_data & AM_CIA_ICR_TB) != 0u,
          "the second A-underflow underflows B: 'Timer B can count ... timer A underflow pulses'");

    /* INMODE=11 - "Timer A underflow pulses while CNT pin is held
     * high" (node0148): a LEVEL gate, and CNT idles high, so it fires
     * exactly as mode 10 (Gate 2 re-attempt condition 2). */
    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x01u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_TBLO, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_TBHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_CRB, AM_CIA_CR_START | AM_CIA_CRB_INMODE_CNT_TA);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START);
    for (i = 0; i < 2; i++) {
        (void)am_cia_e_tick(&c);
    }
    CHECK((c.icr_data & AM_CIA_ICR_TB) != 0u,
          "INMODE=11 fires as mode 10: CNT is held high at idle (node0148's level gate)");
}

static void test_tod_stop_start_latch_alarm(void)
{
    am_cia_t c;
    int i;

    printf("TOD: stop-on-write / start-on-LSB, latch-on-MSB-read, alarm (node013C):\n");

    (void)am_cia_init(&c);
    for (i = 0; i < 5; i++) {
        (void)am_cia_tod_tick(&c);
    }
    CHECK(rd(&c, AM_CIA_REG_TODLO) == 0x05u, "TOD runs from reset (inference I-1): 5 ticks = 5");

    (void)am_cia_write(&c, AM_CIA_REG_TODHI, 0x00u);
    (void)am_cia_tod_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TODLO) == 0x05u,
          "'TOD is automatically stopped whenever a write to the register occurs'");
    (void)am_cia_write(&c, AM_CIA_REG_TODMID, 0x00u);
    (void)am_cia_tod_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TODLO) == 0x05u, "still stopped after the MID write");
    (void)am_cia_write(&c, AM_CIA_REG_TODLO, 0x10u);
    (void)am_cia_tod_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TODLO) == 0x11u,
          "'will not start again until after a write to the LSB' - and it did, from 0x10");

    /* latch protocol: MSB read latches, LSB read releases, count continues */
    c.tod = 0x000102FFu & 0x00FFFFFFu;
    CHECK(rd(&c, AM_CIA_REG_TODHI) == 0x01u, "MSB read returns the high byte and latches");
    (void)am_cia_tod_tick(&c);
    (void)am_cia_tod_tick(&c);
    CHECK(rd(&c, AM_CIA_REG_TODMID) == 0x02u,
          "MID read is served from the LATCH though the counter moved on");
    CHECK(rd(&c, AM_CIA_REG_TODLO) == 0xFFu, "LSB read completes the latched triple");
    CHECK(rd(&c, AM_CIA_REG_TODLO) == 0x01u,
          "after the LSB read the latch is released: reads follow the live counter again "
          "('continues to count when the output registers are latched')");

    /* alarm: CRB7=1 routes TOD-address writes to the alarm */
    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_CRB, AM_CIA_CRB_ALARM);
    (void)am_cia_write(&c, AM_CIA_REG_TODHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_TODMID, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_TODLO, 0x03u);
    CHECK(rd(&c, AM_CIA_REG_TODLO) == 0x00u,
          "alarm writes did not touch TOD ('any read of a TOD address will read time')");
    CHECK(c.tod_running == 1u,
          "alarm writes did not stop the clock (the stop rule is TIME's setting protocol)");
    for (i = 0; i < 3; i++) {
        (void)am_cia_tod_tick(&c);
    }
    CHECK((c.icr_data & AM_CIA_ICR_ALARM) != 0u, "TOD reaching the alarm raised ICR ALARM");
}

static void test_icr_protocol(void)
{
    am_cia_t c;
    uint8_t v;

    printf("ICR: read-clears DATA, set/clear MASK, /IRQ (node0142):\n");

    (void)am_cia_init(&c);
    /* raise TA with the mask CLEAR */
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START);
    (void)am_cia_e_tick(&c); /* immediate underflow: latch 0 */
    CHECK(c.irq_line == 0u, "DATA set, MASK clear: /IRQ negated");

    /* enabling the mask for an ALREADY-pending source asserts /IRQ */
    (void)am_cia_write(&c, AM_CIA_REG_ICR, AM_CIA_ICR_IR | AM_CIA_ICR_TA);
    CHECK(c.irq_line == 1u,
          "SETCLR=1 write enabling TA: pending source now enabled, /IRQ asserts");

    v = rd(&c, AM_CIA_REG_ICR);
    CHECK((v & AM_CIA_ICR_TA) != 0u && (v & AM_CIA_ICR_IR) != 0u,
          "ICR read shows the source bit AND IR set");
    CHECK((v & (0x20u | 0x40u)) == 0u, "bits 5-6 read zero (no such sources on the 8520)");
    CHECK(rd(&c, AM_CIA_REG_ICR) == 0x00u,
          "'When you read the DATA register, its contents are cleared'");
    CHECK(c.irq_line == 0u, "'and the IRQ line returns to a high state'");

    /* set/clear protocol on the mask */
    (void)am_cia_write(&c, AM_CIA_REG_ICR, AM_CIA_ICR_IR | AM_CIA_ICR_TB);
    CHECK(c.icr_mask == (AM_CIA_ICR_TA | AM_CIA_ICR_TB),
          "SETCLR=1: written 1-bits set, unwritten bits UNCHANGED");
    (void)am_cia_write(&c, AM_CIA_REG_ICR, AM_CIA_ICR_TA);
    CHECK(c.icr_mask == AM_CIA_ICR_TB,
          "SETCLR=0: written 1-bits clear, unwritten bits unchanged");
    (void)am_cia_write(&c, AM_CIA_REG_ICR, AM_CIA_ICR_IR | 0x60u);
    CHECK(c.icr_mask == AM_CIA_ICR_TB, "mask bits 5-6 cannot be set: write-ignored");
}

static void test_pb_timer_outputs(void)
{
    am_cia_t c;

    printf("PB6/PB7 timer outputs: PBON, toggle vs pulse (node0147/0149):\n");

    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x01u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    /* toggle mode on PB6 */
    CHECK((rd(&c, AM_CIA_REG_PRB) & 0x80u) != 0u,
          "before start, with PBON clear, PB7 reads its pulled-up input");
    (void)am_cia_write(&c, AM_CIA_REG_CRA,
                       AM_CIA_CR_START | AM_CIA_CR_PBON | AM_CIA_CR_OUTMODE);
    CHECK((rd(&c, AM_CIA_REG_PRB) & 0x40u) != 0u,
          "'The toggle output is set high whenever the timer is started' (node0136)");
    (void)am_cia_e_tick(&c); /* 1 -> 0 */
    (void)am_cia_e_tick(&c); /* underflow: toggle */
    CHECK((rd(&c, AM_CIA_REG_PRB) & 0x40u) == 0u, "first underflow: PB6 toggles low");
    (void)am_cia_e_tick(&c);
    (void)am_cia_e_tick(&c);
    CHECK((rd(&c, AM_CIA_REG_PRB) & 0x40u) != 0u, "second underflow: PB6 toggles back high");

    /* pulse mode: high for the one E period after underflow */
    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x01u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START | AM_CIA_CR_PBON);
    (void)am_cia_e_tick(&c); /* 1 -> 0 */
    (void)am_cia_e_tick(&c); /* underflow: pulse */
    CHECK((rd(&c, AM_CIA_REG_PRB) & 0x40u) != 0u, "pulse: PB6 high right after underflow");
    (void)am_cia_e_tick(&c);
    CHECK((rd(&c, AM_CIA_REG_PRB) & 0x40u) == 0u, "and low again one E period later");
}

static void test_one_shot_auto_start(void)
{
    am_cia_t c;

    printf("one-shot auto-start on high-byte write (node0137, node02E1's idiom):\n");

    (void)am_cia_init(&c);
    /* Commodore's own 8520_timing.asm: set RUNMODE, never START,
     * write TALO then TAHI - the timer must start by itself. */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_RUNMODE);
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x02u);
    CHECK((rd(&c, AM_CIA_REG_CRA) & AM_CIA_CR_START) == 0u,
          "the low-byte write alone does not start anything");
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    CHECK((rd(&c, AM_CIA_REG_CRA) & AM_CIA_CR_START) != 0u,
          "'a write to timer-high will transfer the timer latch to the counter "
          "and initiate counting regardless of the start bit'");
    CHECK(rd(&c, AM_CIA_REG_TALO) == 0x02u, "and the counter took the latch");
    (void)am_cia_e_tick(&c);
    (void)am_cia_e_tick(&c);
    (void)am_cia_e_tick(&c); /* 2 -> 1 -> 0 -> underflow */
    CHECK((c.icr_data & AM_CIA_ICR_TA) != 0u, "it counted to underflow");
    CHECK((rd(&c, AM_CIA_REG_CRA) & AM_CIA_CR_START) == 0u,
          "one-shot underflow auto-cleared START (node0146, register-visible)");

    /* continuous mode keeps node0139's rule unchanged: running -> latch only */
    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_TALO, 0x05u);
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CR_START); /* continuous, running */
    (void)am_cia_write(&c, AM_CIA_REG_TAHI, 0x01u);
    CHECK(rd(&c, AM_CIA_REG_TAHI) == 0x00u,
          "continuous+running: the high-byte write loads the latch, not the counter");
}

static void test_unused_register_and_sdr(void)
{
    am_cia_t c;

    printf("register $B (unused) and SDR storage:\n");

    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_UNUSED, 0xFFu);
    CHECK(rd(&c, AM_CIA_REG_UNUSED) == 0x00u,
          "register $B: 'not used' in both node012E maps - write ignored, reads 0");
    (void)am_cia_write(&c, AM_CIA_REG_SDR, 0xA5u);
    CHECK(rd(&c, AM_CIA_REG_SDR) == 0xA5u,
          "SDR stores and reads back (no shift clock modelled this release - D7 scope)");
}

int main(void)
{
    printf("R0406 host validation: the 8520 CIA chip core (ADR-0022)\n\n");

    test_lifecycle_and_reset_state();
    test_two_instances_are_independent();
    test_ports_and_ovl();
    test_timer_basic_and_latch_reload();
    test_timer_b_chains_on_timer_a();
    test_tod_stop_start_latch_alarm();
    test_icr_protocol();
    test_pb_timer_outputs();
    test_one_shot_auto_start();
    test_unused_register_and_sdr();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
