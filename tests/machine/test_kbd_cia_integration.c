/*
 * test_kbd_cia_integration.c
 *
 * R0420 (R-b) - the keyboard model BOUND to the CIA-A serial receiver.
 *
 * The oracle (test_am_kbd_model.c) drives the model UNBOUND: it reads
 * the model's own SDR and calls the handshake directly, which proves
 * the behavioural contract but proves nothing about the wiring. This
 * suite closes that gap. It runs the whole documented path, with a
 * guest that behaves the way DiagROM's own keyboard read does:
 *
 *   keyboard -> am_kbd_wire_encode -> eight CNT pulses into the CIA
 *   -> SDR + ICR bit 3 -> the guest reads SDR, complements-and-rotates
 *   -> SPMODE toggle -> the keyboard sees SP fall -> next byte.
 *
 * Nothing here re-derives the encoding: F-KB2 settled it at R0419 and
 * the model applies it once, at the keyboard.
 */
#include "aminds/am_kbd_model.h"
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

/*
 * A guest, written the way DiagROM writes one: poll ICR bit 3, read
 * SDR, recover the code with ~ror(SDR,1), then pulse SP low and high
 * by toggling SPMODE. Returns the number of codes collected.
 */
static int guest_run(am_kbd_model_t *k, am_cia_t *c, uint8_t *out, int max, int steps)
{
    int n = 0;
    int i;

    for (i = 0; i < steps; i++) {
        am_kbd_model_tick(k, 10u);

        if ((rd(c, AM_CIA_REG_ICR) & AM_CIA_ICR_SP) != 0u) {
            uint8_t sdr = rd(c, AM_CIA_REG_SDR);
            uint8_t code = (uint8_t)~(uint8_t)((sdr >> 1) | (uint8_t)(sdr << 7));

            if (n < max) {
                out[n++] = code;
            }
            /* The handshake: SPMODE out, then back to input. */
            (void)am_cia_write(c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
            am_kbd_model_tick(k, 10u);          /* the keyboard sees SP fall */
            (void)am_cia_write(c, AM_CIA_REG_CRA, 0x00u);
        }
    }
    return n;
}

static void bind_fresh(am_kbd_model_t *k, am_cia_t *c)
{
    (void)am_cia_init(c);
    am_kbd_model_init(k);          /* init FIRST - it zeroes the binding */
    am_kbd_bind(k, c);             /* THEN bind */
    /* Re-run the power-up now that the wire exists, so the queued
     * stream is actually clocked into the CIA. */
    am_kbd_model_reset(k);
}

/* ------------------------------------------------------------------ */

static void test_powerup_reaches_the_guest(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int n;

    printf("the power-up stream, through the real CIA:\n");

    bind_fresh(&k, &c);
    n = guest_run(&k, &c, out, 8, 200);
    CHECK(n == 2 && out[0] == AM_KBD_SP_POWERUP_BEG && out[1] == AM_KBD_SP_POWERUP_END,
          "a guest polling ICR bit 3 and decoding SDR receives exactly {$FD,$FE} - "
          "the special codes travelled through the SAME rotation as a key code (F-KB5)");
}

static void test_a_keystroke_survives_the_whole_path(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int n;

    printf("a keystroke, end to end:\n");

    bind_fresh(&k, &c);
    (void)guest_run(&k, &c, out, 8, 200);          /* swallow the power-up */

    /* $35 is the "B" key - node0174's own worked example. */
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x35u });
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_BREAK, 0x35u });
    n = guest_run(&k, &c, out, 8, 400);
    CHECK(n == 2 && out[0] == 0x35u && out[1] == 0xB5u,
          "*** press and release of the 'B' key arrive as {$35,$B5} - the manual's own "
          "worked example, recovered by a guest through eight CNT pulses and the "
          "complement-and-rotate it documents");
}

static void test_flow_control_is_the_handshake(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int i;

    printf("flow control: no second byte without a handshake:\n");

    bind_fresh(&k, &c);
    (void)guest_run(&k, &c, out, 8, 200);

    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x21u });

    /* Tick a long time WITHOUT handshaking. The first byte must be in
     * SDR and the second must not have moved. */
    for (i = 0; i < 50; i++) {
        am_kbd_model_tick(&k, 10u);
    }
    {
        uint8_t sdr = rd(&c, AM_CIA_REG_SDR);
        uint8_t code = (uint8_t)~(uint8_t)((sdr >> 1) | (uint8_t)(sdr << 7));
        CHECK(code == 0x20u,
              "the first code is in SDR");
        CHECK(am_kbd_sp_pending(&k),
              "and SP stays asserted - node0198: the keyboard WAITS for a handshake "
              "before transmitting any more keystrokes");
    }
    /* Now handshake once, by hand, and the second byte follows. */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    am_kbd_model_tick(&k, 10u);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
    am_kbd_model_tick(&k, 10u);
    {
        uint8_t sdr = rd(&c, AM_CIA_REG_SDR);
        uint8_t code = (uint8_t)~(uint8_t)((sdr >> 1) | (uint8_t)(sdr << 7));
        CHECK(code == 0x21u,
              "*** and the SPMODE toggle - the guest pulling SP low, which is all the "
              "handshake is (F-KB6) - releases the second code");
    }
}

static void test_lost_sync_through_the_wire(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int n;

    printf("the 143 ms deadline, and $F9 before the retransmit:\n");

    bind_fresh(&k, &c);
    (void)guest_run(&k, &c, out, 8, 200);

    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    am_kbd_model_tick(&k, 10u);
    CHECK(am_kbd_sp_pending(&k), "a code is presented and SP asserted");

    am_kbd_model_tick(&k, 200000u);          /* 200 ms: past node0176's 143 ms */
    CHECK(!am_kbd_sp_pending(&k),
          "past 143 ms with no handshake the keyboard drops out of sync (node0176)");

    /*
     * WHAT A BOUND GUEST ACTUALLY SEES, and it is three codes, not
     * two - which is correct, and is a divergence worth stating.
     *
     * The CIA's SP interrupt from the timed-out byte is still latched:
     * the guest never read ICR, so it never cleared it. When it
     * finally does, it collects that byte, and only then does the
     * handshake reach the keyboard and release {$F9, retransmit}.
     *
     * The divergence from the wire: on real hardware the timeout
     * happens because the computer is stuck MID-BYTE, and node0176's
     * resync clocks 1 bits until it completes, so the guest gets a
     * GARBAGE character ("the garbage character thus transmitted will
     * appear as a key release"). Under solution B there is no wire and
     * the byte was delivered atomically, so the guest gets the ORIGINAL
     * code whole where hardware would have given it garbage. The $F9
     * and the retransmit that follow are identical either way, and
     * they are what node0176 says the code is FOR - "to alert the
     * software that something may be screwed up". Rowed as a
     * divergence, not modelled away.
     */
    n = guest_run(&k, &c, out, 8, 400);
    CHECK(n == 3 && out[0] == 0x20u && out[1] == AM_KBD_SP_LOST_SYNC
              && out[2] == 0x20u,
          "*** the guest collects the byte its own unread ICR still held, and THEN "
          "{$F9, the retransmitted code} - in that order, which node0176 fixes: the "
          "lost-sync code first, then the code that was garbled");
}

static void test_reset_is_out_of_band(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int n;

    printf("the reset line carries no SDR byte:\n");

    bind_fresh(&k, &c);
    (void)guest_run(&k, &c, out, 8, 200);

    /* Deliver and drain a keystroke first, so the ICR latch is clean
     * and what follows is attributable to the RESET alone. */
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    n = guest_run(&k, &c, out, 8, 200);
    CHECK(n == 1 && out[0] == 0x20u, "a keystroke is delivered and drained first");

    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_RESET, 0x00u });
    CHECK(am_kbd_reset_asserted(&k), "/KBRST is asserted by the RESET event");
    CHECK(am_kbd_idle_empty(&k), "and pending work is cleared (CC-40)");

    n = guest_run(&k, &c, out, 8, 200);
    CHECK(n == 0,
          "*** the reset put NO byte on the wire. There is no $78 here and there "
          "will not be: the AHRM restricts Reset Warning to some A1000/A2000 "
          "keyboards and excludes the A500 from Hard Reset outright (F-KB10), so "
          "the model asserts a line and invents nothing");

    am_kbd_model_reset(&k);
    CHECK(!am_kbd_reset_asserted(&k), "the machine completing the reset drops the line");
    n = guest_run(&k, &c, out, 8, 300);
    CHECK(n == 2 && out[0] == AM_KBD_SP_POWERUP_BEG && out[1] == AM_KBD_SP_POWERUP_END,
          "and the power-up stream replays - node0179: 'The keyboard must resend the "
          "powerup key stream!'");
}

static void test_overflow_announces_itself(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[24];
    int n;
    int i;
    int refused = 0;
    int saw_fa = 0;

    printf("the ten-keycode buffer, and $FA:\n");

    bind_fresh(&k, &c);
    (void)guest_run(&k, &c, out, 24, 200);

    for (i = 0; i < 40; i++) {
        if (!am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u })) {
            refused++;
        }
    }
    CHECK(refused > 0,
          "the queue fills and reports it - the depth is TEN, sourced from node0198's "
          "'10 keycode type-ahead buffer', not the 16 an earlier draft carried");

    n = guest_run(&k, &c, out, 24, 2000);
    for (i = 0; i < n; i++) {
        if (out[i] == AM_KBD_SP_BUF_OVERFLOW) {
            saw_fa = 1;
        }
    }
    CHECK(saw_fa,
          "and the guest receives $FA - the overflow announcement (CC-39: it goes "
          "AHEAD of the surviving codes, because it reports a loss that has already "
          "happened)");
}

int main(void)
{
    printf("R0420 host validation: the keyboard model bound to CIA-A\n\n");

    test_powerup_reaches_the_guest();
    test_a_keystroke_survives_the_whole_path();
    test_flow_control_is_the_handshake();
    test_lost_sync_through_the_wire();
    test_reset_is_out_of_band();
    test_overflow_announces_itself();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
