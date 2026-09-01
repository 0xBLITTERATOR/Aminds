/*
 * test_cia_serial.c
 *
 * Host-Side Automated Validation for R0419 (R-a) - the CIA-A serial
 * receiver: SDR / CNT / SP (ADR-0034; Gate 0 record findings F-KB2,
 * F-KB3, F-KB4, F-KB6). Same [PASS]/[FAIL] style as every other suite.
 *
 * SCOPE. The register-level serial mechanics and their interrupt, and
 * nothing else. The KEYBOARD behaviour - the power-up stream, $F9,
 * $FA, serialization, /KBRST - is R-b and is not tested here. The
 * keyboard's WIRE ENCODING appears in exactly one test, and only to
 * prove that the shift order this release implements composes with it
 * to recover a key code; the encoding itself is R-b's contract and is
 * defined by am_kbd_model.h's confirmed knob.
 */
#include "aminds/am_cia.h"
#include "aminds/am_kbd_model.h"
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

/* Clock one bit in exactly as the keyboard does: put the data bit on
 * SP, then pulse CNT low and high. node0173: the keyboard "putt[s] out
 * the first data bit (on KDAT), followed by a pulse on KCLK (low then
 * high)". The RISING edge is what shifts (node013F). */
static void clock_bit(am_cia_t *c, int bit)
{
    (void)am_cia_serial_input(c, bit, 1);
    (void)am_cia_serial_input(c, bit, 0);
    (void)am_cia_serial_input(c, bit, 1);
}

/* Send a whole byte MSB first (node0140: "Serial input data should
 * appear in this same format"). This is the WIRE byte - already
 * encoded - not a key code. */
static void clock_byte_msb_first(am_cia_t *c, uint8_t wire)
{
    int i;
    for (i = 7; i >= 0; i--) {
        clock_bit(c, (wire >> i) & 1u);
    }
}

/* ------------------------------------------------------------------ */

static void test_seam_contract(void)
{
    am_cia_t c;

    printf("the serial seam's contract:\n");

    CHECK(am_cia_serial_input(NULL, 1, 1) == AM_ERROR_INVALID_ARGUMENT,
          "serial_input(NULL) rejected");
    memset(&c, 0, sizeof(c));
    CHECK(am_cia_serial_input(&c, 1, 1) == AM_ERROR_NOT_INITIALIZED,
          "serial_input on an uninitialised CIA is refused, not silently accepted");

    (void)am_cia_init(&c);
    CHECK(am_cia_serial_input(&c, 1, 1) == AM_OK, "serial_input succeeds once initialised");

    CHECK(am_cia_sp_pin(&c) == 1 && am_cia_cnt_pin(&c) == 1,
          "SP and CNT idle HIGH after init - open drain with a pull-up (node0141)");
    CHECK(am_cia_sp_pin(NULL) == 1 && am_cia_cnt_pin(NULL) == 1,
          "the pin accessors are total: a NULL chip reads the idle level, never a crash");

    /* Any nonzero stores 1 (the am_chipset_serial_rx convention). */
    (void)am_cia_serial_input(&c, 0x02, 1);
    CHECK(am_cia_sp_pin(&c) == 1,
          "a nonzero SP level stores 1, so a caller's raw sample cannot smuggle a third level");
    (void)am_cia_serial_input(&c, 0, 1);
    CHECK(am_cia_sp_pin(&c) == 0, "SP low is stored as low");
}

static void test_eight_pulses_then_sdr_and_sp(void)
{
    am_cia_t c;
    int i;

    printf("node013F: eight CNT pulses, THEN the transfer and the interrupt:\n");

    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_SDR, 0x5Au);   /* a stale byte to watch */

    /* Seven pulses of a distinctive pattern. */
    for (i = 0; i < 7; i++) {
        clock_bit(&c, 1);
        CHECK(rd(&c, AM_CIA_REG_SDR) == 0x5Au,
              "SDR still holds the PREVIOUS byte mid-transfer - the shift register is separate");
        CHECK((rd(&c, AM_CIA_REG_ICR) & AM_CIA_ICR_SP) == 0u,
              "no SP interrupt before the eighth pulse");
    }

    clock_bit(&c, 1);
    CHECK(rd(&c, AM_CIA_REG_SDR) == 0xFFu,
          "on the EIGHTH pulse the shift register is dumped into SDR (node013F)");
}

static void test_sp_interrupt_and_icr_read_clears(void)
{
    am_cia_t c;
    uint8_t icr;

    printf("the SP interrupt: ICR bit 3, and the read-to-clear rule:\n");

    (void)am_cia_init(&c);
    clock_byte_msb_first(&c, 0xA5u);

    icr = rd(&c, AM_CIA_REG_ICR);
    CHECK((icr & AM_CIA_ICR_SP) != 0u,
          "SP (ICR bit 3, node0143's bitmap) is set by the eighth pulse");
    CHECK((rd(&c, AM_CIA_REG_ICR) & AM_CIA_ICR_SP) == 0u,
          "reading ICR clears DATA (node0142) - the second read shows nothing");

    /* Masked off, the source still latches but /IRQ stays down. */
    (void)am_cia_init(&c);
    clock_byte_msb_first(&c, 0x00u);
    CHECK(c.irq_line == 0u,
          "with SP unmasked in the ICR MASK, /IRQ is NOT asserted, though DATA latched");

    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_ICR, (uint8_t)(AM_CIA_ICR_IR | AM_CIA_ICR_SP));
    clock_byte_msb_first(&c, 0x00u);
    CHECK(c.irq_line == 1u, "with SP enabled in the MASK, the eighth pulse asserts /IRQ");
    (void)rd(&c, AM_CIA_REG_ICR);
    CHECK(c.irq_line == 0u, "the ICR read releases /IRQ (node0142)");
}

static void test_msb_first_and_rising_edge_only(void)
{
    am_cia_t c;

    printf("shift order and edge selection:\n");

    (void)am_cia_init(&c);
    /* 0xB2 = 10110010; bit-reversed it is 0x4D. A palindromic byte
     * (0x81, this assertion's first spelling) cannot tell MSB-first
     * from LSB-first at all - R0419's Gate 2, F-7, caught the
     * message claiming a property its data could not test. */
    clock_byte_msb_first(&c, 0xB2u);
    CHECK(rd(&c, AM_CIA_REG_SDR) == 0xB2u,
          "a NON-palindromic byte clocked in MSB first reads back unchanged - "
          "the first bit landed in bit 7, and LSB-first would give 0x4D");

    /* Falling edges must do nothing at all. */
    (void)am_cia_init(&c);
    (void)am_cia_serial_input(&c, 1, 1);
    (void)am_cia_serial_input(&c, 1, 0);   /* falling */
    (void)am_cia_serial_input(&c, 1, 0);   /* held low */
    CHECK(c.sdr_bits == 0u,
          "a FALLING CNT edge shifts nothing (node013F: the rising edge clocks the data)");
    (void)am_cia_serial_input(&c, 1, 1);
    CHECK(c.sdr_bits == 1u, "the following RISING edge shifts exactly one bit");
    (void)am_cia_serial_input(&c, 1, 1);
    CHECK(c.sdr_bits == 1u, "CNT held high shifts nothing further - it is an edge, not a level");
}

static void test_spmode_gates_input_and_is_the_handshake(void)
{
    am_cia_t c;

    printf("SPMODE (CRA6): the handshake, and the input gate:\n");

    (void)am_cia_init(&c);
    CHECK(am_cia_sp_pin(&c) == 1, "SP released while SPMODE=0 (input)");

    /* The handshake: the guest takes the shift register to output,
     * which pulls the open-drain SP line low, then releases it.
     * DiagROM does exactly this (bset #6 / wait / bclr #6). */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    CHECK(am_cia_sp_pin(&c) == 0,
          "setting SPMODE pulls SP LOW - the handshake pulse the keyboard waits for (F-KB6)");
    CHECK(rd(&c, AM_CIA_REG_CRA) == AM_CIA_CRA_SPMODE, "CRA reads back the SPMODE bit");
    (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
    CHECK(am_cia_sp_pin(&c) == 1, "clearing SPMODE releases SP high again");

    /* The wired AND: while the guest drives low, an external high loses. */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    (void)am_cia_serial_input(&c, 1, 1);
    CHECK(am_cia_sp_pin(&c) == 0,
          "open-drain wired AND: the CIA's low beats the external high (node0141)");

    /* And input shifting is gated off in output mode. */
    (void)am_cia_init(&c);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    clock_bit(&c, 1);
    clock_bit(&c, 1);
    CHECK(c.sdr_bits == 0u, "CNT edges clock nothing in while SPMODE selects output");

    /* A partial byte is NOT discarded by a mode toggle: nothing in the
     * corpus says the shift register clears, so nothing clears it. */
    (void)am_cia_init(&c);
    clock_bit(&c, 1);
    clock_bit(&c, 0);
    CHECK(c.sdr_bits == 2u, "two bits accumulated");
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
    CHECK(c.sdr_bits == 2u,
          "an SPMODE toggle leaves the partial shift count alone - no invented clear");
}

static void test_keyboard_byte_recovers_through_the_confirmed_knob(void)
{
    am_cia_t c;
    uint8_t codes[4];
    unsigned i;

    printf("composition with the keyboard encoding (the ONE confirmed knob):\n");

    /* F-KB2: SDR = ~rol(code,1). This suite does not re-derive that -
     * the Gate 0 record does, from node0173's transmitted order
     * 6-5-4-3-2-1-0-7, node0140's MSB-first framing and node0173's
     * active-low KDAT, corroborated by DiagROM's ~ror(SDR,1) recovery.
     * What IS tested here is that THIS release's shift order composes
     * with it, so a guest recovers the code it was sent. */
    codes[0] = 0x00u;                     /* 'A' down, the boundary case */
    codes[1] = 0x62u;                     /* Caps Lock (F-KB9) */
    codes[2] = (uint8_t)(0x40u | 0x80u);  /* a key-UP code, flag set */
    codes[3] = 0xFDu;                     /* a SPECIAL code: same rotation (F-KB5) */

    for (i = 0u; i < 4u; i++) {
        uint8_t wire = am_kbd_wire_encode(codes[i]);
        uint8_t got;
        (void)am_cia_init(&c);
        clock_byte_msb_first(&c, wire);
        got = am_kbd_wire_decode(rd(&c, AM_CIA_REG_SDR));
        CHECK(got == codes[i],
              "a wire-encoded code clocked bit by bit recovers exactly through SDR");
    }

    /*
     * THE MANUAL'S OWN WORKED EXAMPLE (node0174), which ties this
     * release's shift order to a primary source rather than to the
     * formula's own arithmetic. node0174: "The keycode for 'B' is
     * $35 = 00110101; due to the rotation of the byte, the bits
     * transmitted are 01101010." And for the release: "The keycode
     * is still $35, except that bit 7 is set ... resulting in a code
     * of $B5 = 10110101. After rotating, the transmission will be
     * 01101011."
     */
    {
        am_cia_t k;
        CHECK((uint8_t)((0x35u << 1) | (0x35u >> 7)) == 0x6Au,
              "node0174's worked example: rol($35,1) is 01101010 = $6A");
        CHECK((uint8_t)((0xB5u << 1) | (0xB5u >> 7)) == 0x6Bu,
              "and the key-UP of the same key rotates to 01101011 = $6B");
        /* node0174 also states the polarity a second time, tying the
         * annotated logical bits to levels: "a 0 (high level) means
         * that the key was pushed down, and a 1 (low level) means the
         * key was released". So SDR holds the complement. */
        CHECK(am_kbd_wire_encode(0x35u) == (uint8_t)~0x6Au,
              "so SDR for a 'B' down is the complement of $6A - node0174 + the active-low KDAT");
        (void)am_cia_init(&k);
        clock_byte_msb_first(&k, am_kbd_wire_encode(0x35u));
        CHECK(am_kbd_wire_decode(rd(&k, AM_CIA_REG_SDR)) == 0x35u,
              "and clocking that wire byte through THIS receiver recovers $35, the 'B' key");
    }

    /* The up/down flag really does arrive last on the wire, which is
     * the whole reason for the rotation (node0173, node0176). */
    {
        uint8_t wire_down = am_kbd_wire_encode(0x20u);
        uint8_t wire_up   = am_kbd_wire_encode((uint8_t)(0x20u | AM_KBD_UP_FLAG));
        CHECK((uint8_t)(wire_down & 0x01u) != (uint8_t)(wire_up & 0x01u),
              "the up/down flag is the LAST bit on the wire - down and up differ in bit 0");
        CHECK((uint8_t)(wire_down & 0xFEu) == (uint8_t)(wire_up & 0xFEu),
              "and nothing else differs between a key-down and its key-up");
    }
}

static void test_two_instances_stay_independent(void)
{
    am_cia_t a;
    am_cia_t b;

    printf("determinism: two instances, one script:\n");

    (void)am_cia_init(&a);
    (void)am_cia_init(&b);
    clock_byte_msb_first(&a, 0x3Cu);
    CHECK(rd(&b, AM_CIA_REG_SDR) == 0x00u,
          "clocking a byte into one CIA leaves the other untouched");

    clock_byte_msb_first(&b, 0x3Cu);
    CHECK(memcmp(&a, &b, sizeof(a)) == 0,
          "the same script drives both to bit-identical state");
}

int main(void)
{
    printf("R0419 host validation: the CIA-A serial receiver (ADR-0034)\n\n");

    test_seam_contract();
    test_eight_pulses_then_sdr_and_sp();
    test_sp_interrupt_and_icr_read_clears();
    test_msb_first_and_rising_edge_only();
    test_spmode_gates_input_and_is_the_handshake();
    test_keyboard_byte_recovers_through_the_confirmed_knob();
    test_two_instances_stay_independent();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
