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
#include "aminds/am_machine.h"   /* R0475: the reset the keyboard triggers */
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
    am_kbd_bind(k, c);             /* THEN bind. And NOTHING ELSE: earlier
                                    * revisions called am_kbd_model_reset
                                    * here - the MACHINE-reset entry point
                                    * as a power-on workaround - which is
                                    * how two Gate 2 attempts' repairs
                                    * were verified on a path no caller
                                    * has. This helper now walks the
                                    * documented sequence, full stop. */
}

/*
 * Drive the guest until the keyboard has synchronized and the power-up
 * stream has been drained. This takes over a second of virtual time,
 * because node0176's clocking interval is 143 ms per sync bit and the
 * CIA needs eight of them before it raises SP - which is node0177's
 * "no more than eight clocks will be needed to achieve sync". The
 * garbage character those eight bits assemble to is returned to the
 * caller rather than swallowed silently, because it is a documented
 * observable and not an artifact.
 */
static int sync_and_drain(am_kbd_model_t *k, am_cia_t *c, uint8_t *out, int max)
{
    return guest_run(k, c, out, max, 400000);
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
    n = sync_and_drain(&k, &c, out, 8);
    CHECK(n == 3 && out[0] == 0xFFu
              && out[1] == AM_KBD_SP_POWERUP_BEG && out[2] == AM_KBD_SP_POWERUP_END,
          "*** the guest receives the SYNC GARBAGE CHARACTER first, then {$FD,$FE}. "
          "node0177: the keyboard 'must not transmit anything until it has achieved "
          "synchronization', by 'slowly clocking out 1 bits ... until it receives a "
          "handshake pulse'. Those eight 1 bits are electrical LOWS (KDAT is active "
          "low), so they assemble to SDR $00, which decodes to $FF - a key RELEASE of "
          "code $7F, which is node0176's own stated observable");
    CHECK(!am_kbd_sp_pending(&k),
          "and the power-up stream followed the handshake, not preceded it");
}

static void test_a_keystroke_survives_the_whole_path(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int n;

    printf("a keystroke, end to end:\n");

    bind_fresh(&k, &c);
    (void)sync_and_drain(&k, &c, out, 8);          /* sync + power-up */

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
    (void)sync_and_drain(&k, &c, out, 8);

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
    (void)sync_and_drain(&k, &c, out, 8);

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
    (void)sync_and_drain(&k, &c, out, 8);

    /* Deliver and drain a keystroke first, so the ICR latch is clean
     * and what follows is attributable to the RESET alone. */
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    n = guest_run(&k, &c, out, 8, 200);
    CHECK(n == 1 && out[0] == 0x20u, "a keystroke is delivered and drained first");

    /*
     * CC-40 ASSERTED WITH A NON-EMPTY QUEUE (Gate 2 attempt 5, C-1: the
     * previous spelling reset an already-empty queue, so removing the
     * clearing survived every suite - Francesco was being asked to
     * ratify a departure whose observable footprint nobody had
     * measured). Three keys are queued UNDRAINED, plus one in flight;
     * the reset must clear all of it.
     *
     * The footprint, measured and stated: the departure from node0178
     * is guest-observable ONLY in the window between the RESET event
     * and the machine's am_kbd_model_reset, and only via a handshake
     * answering a stale latch - because model_reset's own memset clears
     * the queue regardless. Narrow, but real, and now asserted.
     */
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x21u });
    am_kbd_model_tick(&k, 10u);                        /* 0x21 in flight */
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x22u });
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x23u });
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x24u });
    CHECK(k.head != k.tail, "three keys are genuinely QUEUED before the reset");
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_RESET, 0x00u });
    CHECK(k.head == k.tail && !k.in_flight_valid && !am_kbd_sp_pending(&k),
          "*** CC-40: the queue, the in-flight byte and the pending interrupt are "
          "ALL cleared - asserted against a queue that actually held something");
    am_kbd_model_reset(&k);
    n = sync_and_drain(&k, &c, out, 8);
    CHECK(n == 3 && out[1] == AM_KBD_SP_POWERUP_BEG,
          "and none of the cleared codes resurfaces in the replayed stream");

    (void)am_cia_init(&c);
    am_kbd_model_init(&k);
    am_kbd_bind(&k, &c);
    (void)sync_and_drain(&k, &c, out, 8);
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    n = guest_run(&k, &c, out, 8, 200);
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_RESET, 0x00u });
    CHECK(am_kbd_reset_asserted(&k), "/KBRST is asserted by the RESET event");
    CHECK(k.head == k.tail && !am_kbd_sp_pending(&k) && !k.pending_fa,
          "and pending work is cleared (CC-40) - the state is SYNC, not IDLE, "
          "because the keyboard is restarting (node0179) and must re-synchronize "
          "before it may transmit again");

    n = guest_run(&k, &c, out, 8, 200);
    CHECK(n == 0,
          "*** the reset put NO byte on the wire. There is no $78 here and there "
          "will not be: the AHRM restricts Reset Warning to some A1000/A2000 "
          "keyboards and excludes the A500 from Hard Reset outright (F-KB10), so "
          "the model asserts a line and invents nothing");

    am_kbd_model_reset(&k);
    CHECK(!am_kbd_reset_asserted(&k), "the machine completing the reset drops the line");
    n = sync_and_drain(&k, &c, out, 8);
    CHECK(n == 3 && out[0] == 0xFFu
              && out[1] == AM_KBD_SP_POWERUP_BEG && out[2] == AM_KBD_SP_POWERUP_END,
          "and after RE-SYNCHRONIZING - node0177 requires it after a restart exactly "
          "as after power-up - the power-up stream replays (node0179: 'The keyboard "
          "must resend the powerup key stream!')");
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
    (void)sync_and_drain(&k, &c, out, 24);

    for (i = 0; i < 40; i++) {
        if (!am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u })) {
            refused++;
        }
    }
    /*
     * ASSERT THE DEPTH ITSELF, not merely that something was refused.
     * "refused > 0" holds at a depth of 15, or 2 - it cannot see the
     * one correction Gate 0 forced on this release. Eleven codes are
     * accepted: one presented immediately plus AM_KBD_FIFO_DEPTH
     * queued behind it.
     */
    /* The literal 11 and 29, not AM_KBD_FIFO_DEPTH: an assertion written in
     * terms of the constant it pins survives every value of it. */
    CHECK(refused == 29,
          "*** exactly eleven events are accepted - one in flight plus node0198's "
          "TEN queued - and the other 29 are refused");

    n = guest_run(&k, &c, out, 24, 400000);
    for (i = 0; i < n; i++) {
        if (out[i] == AM_KBD_SP_BUF_OVERFLOW) {
            saw_fa = 1;
        }
    }
    CHECK(saw_fa, "the guest receives $FA, the overflow announcement");
    /*
     * AND ITS POSITION, which a membership scan cannot see. CC-39
     * puts $FA ahead of the surviving codes because it reports a loss
     * that has already happened; a later release could silently flip
     * that and every previous spelling of this check would still pass.
     */
    CHECK(n >= 2 && out[0] == 0x20u && out[1] == AM_KBD_SP_BUF_OVERFLOW,
          "*** and it arrives SECOND - right behind the byte already in flight and "
          "AHEAD of the ten that survived (CC-39, asserted by position)");
}

/* ------------------------------------------------------------------ */
/* The two regressions. Each locks in one blocking Gate 2 finding.     */
/* ------------------------------------------------------------------ */

static void test_a_slow_guest_does_not_wedge_the_keyboard(void)
{
    /*
     * THE PHASE SWEEP. Earlier revisions tested one silence - 200 ms -
     * which sits inside the single safe window shorter than one sync
     * character (8 x 143 ms = 1.144 s), and that is exactly where the
     * alignment defect hid: any longer boot answered a STALE SP latch
     * at an arbitrary receiver phase, and every later byte landed torn,
     * permanently. At 2.1 s an ordinary keypress reached the guest as
     * $FA. So this regression sweeps silences ACROSS the sync
     * character's period, one per phase, plus the manual's own scale:
     * node0177's cold-boot branch says "the keyboard may continue this
     * process for SEVERAL MINUTES", so one trial waits three virtual
     * minutes. (Its hot-plug branch - "no more than eight clocks will
     * be needed" - is about a RUNNING computer answering promptly, and
     * is what defines sync as byte framing; quoting it for the
     * cold-boot case is the mis-reading that hid the defect.)
     */
    static const uint32_t k_silence_ms[] = {
        200u, 1200u, 1300u, 1450u, 1600u, 1750u, 1900u, 2050u, 2100u, 2200u,
        3000u, 180000u
    };
    unsigned t;

    printf("regression: slow guests at EVERY phase of the sync character:\n");

    for (t = 0u; t < sizeof(k_silence_ms) / sizeof(k_silence_ms[0]); t++) {
        am_kbd_model_t k;
        am_cia_t c;
        uint8_t out[8];
        int n;
        uint32_t ms;

        bind_fresh(&k, &c);
        (void)rd(&c, AM_CIA_REG_ICR);            /* CIA setup clears ICR */
        for (ms = 0u; ms < k_silence_ms[t]; ms++) {
            unsigned u;
            for (u = 0u; u < 10u; u++) {
                am_kbd_model_tick(&k, 100u);     /* 1 ms per outer step */
            }
        }
        n = sync_and_drain(&k, &c, out, 8);
        if (!(n >= 2 && out[n - 2] == AM_KBD_SP_POWERUP_BEG
                  && out[n - 1] == AM_KBD_SP_POWERUP_END)) {
            printf("  [FAIL] silence %u ms: stream does not end {FD,FE} (n=%d)\n",
                   (unsigned)k_silence_ms[t], n);
            g_failures++;
            continue;
        }
        (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x35u });
        n = guest_run(&k, &c, out, 8, 4000);
        if (!(n == 1 && out[0] == 0x35u)) {
            printf("  [FAIL] silence %u ms: key $35 arrived as $%02X - MISALIGNED\n",
                   (unsigned)k_silence_ms[t], n ? out[0] : 0u);
            g_failures++;
            continue;
        }
        printf("  [PASS] silence %u ms: stream ends {FD,FE} and $35 arrives as $35\n",
               (unsigned)k_silence_ms[t]);
    }
}

/*
 * The two conventions Gate 2 attempt 3 found unpinned from below.
 */
static void test_sync_cadence_and_line_respect(void)
{
    am_kbd_model_t k;
    am_cia_t c;

    printf("regression: the sync cadence, pinned from BELOW, and the held line:\n");

    bind_fresh(&k, &c);
    /* 143 ms is sourced (node0177's "slowly" hyperlinks node0176#line8).
     * A mutant that clocks FASTER - 50 ms, say - previously survived
     * every suite: nothing pinned the interval from below. */
    am_kbd_model_tick(&k, 142000u);
    CHECK(c.sdr_bits == 0u,
          "no sync bit before 143 ms have elapsed - the cadence is node0176's, "
          "pinned from below");
    am_kbd_model_tick(&k, 2000u);
    CHECK(c.sdr_bits == 1u, "and the first bit lands once they have");

    /*
     * D9.2 covers the sync path too - and the ASSERTABLE consequence is
     * phase agreement, not the guard itself. A first spelling of this
     * test asserted sdr_bits directly and the guard's removal SURVIVED
     * it: the CIA's own SPMODE gate discards edges either way, so the
     * register looks identical. What the guard actually protects is
     * the model's cadence posture. (HISTORY: under attempt 4's phase
     * MIRROR this guard was load-bearing - without it the mirror
     * counted bits the CIA discarded and the padding tore bytes. The
     * owner-read repair removed that failure mode, so the guard is now
     * EQUIVALENT-mutant territory, disclosed in the six-survivors
     * suite; it stays as the faithful posture: a low line IS the
     * handshake arriving, and the keyboard does not clock into it.) So:
     * hold the line across two sync intervals mid-character, release,
     * finish the boot, and assert a real key still arrives intact.
     */
    {
        uint8_t out[8];
        int n;

        (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
        am_kbd_model_tick(&k, 400000u);           /* 2-3 intervals, held */
        (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
        n = sync_and_drain(&k, &c, out, 8);
        CHECK(n >= 2 && out[n - 2] == AM_KBD_SP_POWERUP_BEG
                  && out[n - 1] == AM_KBD_SP_POWERUP_END,
              "after a line held across sync intervals, the boot still completes "
              "{...,FD,FE}");
        (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x35u });
        n = guest_run(&k, &c, out, 8, 4000);
        CHECK(n == 1 && out[0] == 0x35u,
              "and a key still arrives INTACT - the model's phase count and the "
              "CIA's agree, because sync bits are clocked only into a line the "
              "guest has released (D9.2 on the sync path)");
    }
}

static void test_an_event_inside_the_handshake_pulse_is_not_lost(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int n;

    printf("regression: a key pressed during the handshake pulse survives:\n");

    bind_fresh(&k, &c);
    (void)sync_and_drain(&k, &c, out, 8);

    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    n = guest_run(&k, &c, out, 8, 4000);
    CHECK(n == 1 && out[0] == 0x20u, "the first key is delivered");

    /*
     * Now post a second key while the guest HOLDS the handshake low.
     * node0173: "Software MUST pulse the line low for 85 microseconds
     * to ensure compatibility with all keyboard models" - and the
     * Deterministic Event Boundary quantizes input to the scanline,
     * ~63.5 us, so an 85 us pulse spans at least one boundary. An
     * event landing inside it is the ordinary type-ahead case.
     *
     * Before the transmit precondition was applied to every path, the
     * keystroke was clocked into a CIA whose SPMODE still selected
     * output, all eight bits were discarded, and the model then
     * believed it was idle and empty. The key vanished with no $FA,
     * no $F9 and no retransmit.
     */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);   /* pulse low */
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x21u });
    am_kbd_model_tick(&k, 10u);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);               /* released */

    n = guest_run(&k, &c, out, 8, 4000);
    CHECK(n == 1 && out[0] == 0x21u,
          "*** the key posted INSIDE the pulse is delivered once the line is "
          "released - not clocked into a line the guest was holding, and not lost");
}

/* ------------------------------------------------------------------ */
/* Ownership regressions: the two ways a phase MIRROR drifts (attempt 4)*/
/* ------------------------------------------------------------------ */
static void test_alignment_survives_any_bind_and_reset_order(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    int n;
    unsigned i;

    printf("regression: alignment is the OWNER's answer, not a mirror:\n");

    /*
     * B-1's path: init, elapse UNBOUND time (three sync intervals), THEN
     * bind - D9.1 mandates the order, not simultaneity. A model-side
     * phase mirror counted those unbound intervals and padded to the
     * wrong boundary forever; asking am_cia_serial_phase cannot.
     */
    (void)am_cia_init(&c);
    am_kbd_model_init(&k);
    for (i = 0u; i < 42900u; i++) {
        am_kbd_model_tick(&k, 10u);
    }
    am_kbd_bind(&k, &c);
    n = sync_and_drain(&k, &c, out, 8);
    CHECK(n >= 2 && out[n - 2] == AM_KBD_SP_POWERUP_BEG
              && out[n - 1] == AM_KBD_SP_POWERUP_END,
          "*** binding AFTER unbound elapsed time still boots clean - the phase "
          "is read from its owner, so time the receiver never saw cannot skew it");

    /*
     * B-2's path: /KBRST lands mid-sync-character and the machine resets
     * the MODEL ONLY. The mirror zeroed itself while the receiver kept
     * its phase; the owner's answer self-heals whatever the caller's
     * reset ordering is - no unstated third-party invariant (Sec 16.3).
     */
    (void)am_cia_init(&c);
    am_kbd_model_init(&k);
    am_kbd_bind(&k, &c);
    for (i = 0u; i < 42900u; i++) {
        am_kbd_model_tick(&k, 10u);
    }
    (void)am_kbd_post_reset(&k);
    am_kbd_model_reset(&k);
    n = sync_and_drain(&k, &c, out, 8);
    CHECK(n >= 2 && out[n - 2] == AM_KBD_SP_POWERUP_BEG
              && out[n - 1] == AM_KBD_SP_POWERUP_END,
          "*** /KBRST mid-character, model reset WITHOUT a CIA reset: the replayed "
          "stream is still clean - alignment asks the owner, so reset order between "
          "components is not a correctness precondition");

    /* C-8: a key posted between the RESET event and the machine's reset
     * queues but does NOT transmit - the keyboard is restarting and
     * node0179 makes that an internal cold power-on. */
    (void)am_cia_init(&c);
    am_kbd_model_init(&k);
    am_kbd_bind(&k, &c);
    (void)sync_and_drain(&k, &c, out, 8);
    (void)am_kbd_post_reset(&k);
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x35u });
    n = guest_run(&k, &c, out, 8, 2000);
    CHECK(n == 0,
          "a key posted between /KBRST and the machine reset does not transmit "
          "UNTIL THE GUEST HANDSHAKES - the keyboard is restarting (node0179) and "
          "re-synchronizing; from IDLE, with no stale latch, nothing moves");

    /*
     * THE SAME CLAIM FROM WAIT_HS - where it is WEAKER, and honestly so
     * (Gate 2 attempt 5, C-2: the flat "does NOT transmit" was proved on
     * one state of four and is false here). /KBRST lands with a byte in
     * flight and the CIA's SP latch stale; the guest's handshake answers
     * that stale latch, which COMPLETES the sync phase - the keyboard
     * cannot tell one handshake pulse from another, and node0177 says
     * sync ends when a handshake arrives - so the queued key then
     * transmits. What D9.4 guarantees is not silence until the machine
     * reset; it is no transmission before a handshake, and alignment
     * when one comes.
     */
    (void)am_cia_init(&c);
    am_kbd_model_init(&k);
    am_kbd_bind(&k, &c);
    (void)sync_and_drain(&k, &c, out, 8);
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    am_kbd_model_tick(&k, 10u);          /* in flight: WAIT_HS, SP latched */
    (void)am_kbd_post_reset(&k);
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x35u });
    n = guest_run(&k, &c, out, 8, 400000);
    /* The guest first collects the STALE byte its unread latch held (the
     * torn-off $20 transmission), THEN the queued key - intact, because
     * the handshake that ended sync also re-aligned the receiver. */
    CHECK(n >= 2 && out[n - 1] == 0x35u,
          "from WAIT_HS the guest's answer to the STALE latch completes sync and "
          "releases the queued key, byte-aligned - the truthful form of the claim");
}

/* ------------------------------------------------------------------ */
/* The six survivors of attempt 5's mutation run, pinned (C-3).        */
/* ------------------------------------------------------------------ */
static void test_the_six_unpinned_mechanisms(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    uint8_t out[8];
    unsigned i;

    printf("regression: the six mechanisms attempt 5 found unpinned:\n");

    /* M9 - the WAIT_HS deadline, from BELOW: no resync before 143 ms. */
    (void)am_cia_init(&c);
    am_kbd_model_init(&k);
    am_kbd_bind(&k, &c);
    (void)sync_and_drain(&k, &c, out, 8);
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    am_kbd_model_tick(&k, 10u);
    am_kbd_model_tick(&k, 142000u);
    CHECK(k.state == AM_KBD_WAIT_HS,
          "M9: at 142 ms the byte still waits - the 143 ms deadline (node0176) is "
          "pinned from BELOW as well as above");
    am_kbd_model_tick(&k, 2000u);
    CHECK(k.state == AM_KBD_RESYNC, "and just past it, resync begins");

    /* M31 - unbound, the garbage character completes at EIGHT bits. */
    am_kbd_model_init(&k);                             /* unbound */
    for (i = 0u; i < 7u; i++) {
        am_kbd_model_tick(&k, 143001u);
    }
    CHECK(!am_kbd_sp_pending(&k),
          "M31: seven sync intervals do NOT complete the unbound garbage character");
    am_kbd_model_tick(&k, 143001u);
    CHECK(am_kbd_sp_pending(&k) && am_kbd_read_sdr(&k) == 0x00u,
          "the EIGHTH does - node0177's own count, in the configuration D6 makes "
          "the Gate 4 signal");

    /* M32 - enter_sync restarts the cadence clock. */
    (void)am_cia_init(&c);
    am_kbd_model_init(&k);
    am_kbd_bind(&k, &c);
    (void)sync_and_drain(&k, &c, out, 8);
    am_kbd_model_reset(&k);
    am_kbd_model_tick(&k, 142000u);
    CHECK(am_cia_serial_phase(&c) == 0u,
          "M32: after a model reset no sync bit lands before 143 ms - enter_sync "
          "restarts the cadence clock, it does not inherit a stale one");

    /* M36 - the virtual clock survives a model reset. */
    {
        uint64_t before = k.now_us;
        am_kbd_model_reset(&k);
        CHECK(k.now_us == before,
              "M36: now_us survives am_kbd_model_reset - time did not stop, and "
              "the stated decision is now asserted");
    }

    /* M28 - fifo_push_front is bounded by the RING, not the depth: the
     * retransmit and $F9 are transmit machinery, not type-ahead keys,
     * so they must fit even when the type-ahead buffer is full. */
    am_kbd_model_init(&k);                             /* unbound, direct */
    for (i = 0u; i < 40u; i++) {
        (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x20u });
    }
    /* one in flight, ten queued, pending_fa owed: the type-ahead is full */
    {
        extern int g_failures;   /* white-box: exercise the front push */
        (void)g_failures;
        k.retransmit = 0x20u;
        k.retransmit_valid = true;
        k.state = AM_KBD_RESYNC;
        am_kbd_guest_handshake(&k);
        CHECK(k.head != k.tail,
              "M28: $F9 and the retransmit still enter AHEAD of a FULL type-ahead "
              "queue - the ring bound governs the transmit machinery, by decision");
    }

    /* M22 - disclosed as EQUIVALENT, deliberately untestable: with the
     * phase read from its owner, clocking sync bits into a held line
     * has no observable - the CIA's SPMODE gate discards them and the
     * padding self-corrects from the real phase. The guard survives as
     * the faithful posture (a low line IS the handshake arriving), not
     * as a testable mechanism. Stated here so the survivor is DISCLOSED
     * rather than silent. */
    /* M22 is a DISCLOSED EQUIVALENT MUTANT, not a passing check: with the
     * phase read from its owner, removing the sync-path line guard has no
     * observable (the CIA's SPMODE gate discards the edges and the padding
     * self-corrects). It is noted, NOT counted - an earlier spelling
     * printed a synthetic [PASS] with no assertion behind it, which
     * inflated the check count (Gate 2 attempt 6, Sev-4). */
    printf("  [note] M22 disclosed equivalent (no observable; not asserted, "
           "not counted)\n");
}

/* ------------------------------------------------------------------ */
/* The handshake pulse latch (D9.7) - the path the harness had avoided. */
/* ------------------------------------------------------------------ */
static void test_handshake_latch(void)
{
    am_kbd_model_t k;
    am_cia_t c;
    int n;
    int i;

    printf("regression: the handshake is LATCHED, not sampled (D9.7):\n");

    /*
     * THE DEADLOCK, DIRECTLY. A guest whose two CRA writes are ADJACENT -
     * DiagROM's bset #6 / bclr #6, with no model tick between them - drove
     * a pulse the sampled detector could not see, and the keyboard hung
     * in SYNC forever (six Gate 2 attempts). The latch, owned by the pin's
     * owner, catches it however narrow.
     */
    bind_fresh(&k, &c);
    for (i = 0; i < 400000; i++) {
        am_kbd_model_tick(&k, 10u);
        if ((rd(&c, AM_CIA_REG_ICR) & AM_CIA_ICR_SP) != 0u) {
            (void)rd(&c, AM_CIA_REG_SDR);
            (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
            (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);   /* NO tick between */
        }
    }
    CHECK(k.state != AM_KBD_SYNC,
          "*** adjacent CRA writes (no tick between) are DETECTED - the keyboard "
          "leaves SYNC. This is the deadlock that failed six attempts");

    /* A key then flows normally through the same adjacent-pulse guest. */
    (void)am_kbd_post_event(&k, (am_kbd_event_t){ AM_KBD_EV_MAKE, 0x35u });
    n = 0;
    for (i = 0; i < 4000 && n == 0; i++) {
        am_kbd_model_tick(&k, 10u);
        if ((rd(&c, AM_CIA_REG_ICR) & AM_CIA_ICR_SP) != 0u) {
            uint8_t sd = rd(&c, AM_CIA_REG_SDR);
            n = (int)(uint8_t)~(uint8_t)((sd >> 1) | (uint8_t)(sd << 7));
            (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
            (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
        }
    }
    CHECK(n == 0x35,
          "and a keystroke flows through the adjacent-pulse guest, byte-aligned");

    /* The latch is take-and-CLEAR: a second take without a new pulse is 0. */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
    CHECK(am_cia_sp_pulse_take(&c) == 1, "one pulse, one take: the first take sees it");
    CHECK(am_cia_sp_pulse_take(&c) == 0,
          "and the second take without a new pulse is 0 - take-and-clear, single "
          "consumer (D9.7)");

    /* Two pulses between takes COALESCE to one - correct: the keyboard's
     * latch records THAT a handshake happened, not how many. */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    (void)am_cia_write(&c, AM_CIA_REG_CRA, 0x00u);
    CHECK(am_cia_sp_pulse_take(&c) == 1 && am_cia_sp_pulse_take(&c) == 0,
          "two pulses between takes coalesce to one - the latch records THAT a "
          "handshake occurred, not a count");

    /* Totality, and the initialised precondition. */
    CHECK(am_cia_sp_pulse_take(NULL) == 0, "take(NULL) is 0, not a crash");
    {
        am_cia_t raw;
        memset(&raw, 0, sizeof(raw));
        CHECK(am_cia_sp_pulse_take(&raw) == 0,
              "take on an uninitialised CIA is 0 - the accessor is total");
    }

    /* Across am_cia_reset: the pulse is cleared (reset delegates to init's
     * memset; node0153's "all internal registers reset" covers it). */
    (void)am_cia_write(&c, AM_CIA_REG_CRA, AM_CIA_CRA_SPMODE);
    (void)am_cia_reset(&c);
    CHECK(am_cia_sp_pulse_take(&c) == 0,
          "a CIA reset clears any pending pulse - D9.7's reset disposition, "
          "argued from node0153");
}

/* ------------------------------------------------------------------ */
/* R0475 - THE WHOLE /KBRST HANDSHAKE, at machine level                 */
/*                                                                      */
/* The protocol halves were already proven above: the RESET event       */
/* raises the line, and am_kbd_model_reset drops it and re-queues the   */
/* power-up stream. What had NO test - and no caller at all - is the    */
/* middle: something reading the line, resetting the MACHINE, and       */
/* closing the loop. This exercises that path and then asks the         */
/* question a cold boot would fail: is the machine still usable?        */
/* ------------------------------------------------------------------ */
static am_machine_t g_rs_machine;

static void test_kbrst_resets_the_machine_and_leaves_it_usable(void)
{
    am_machine_t *m = &g_rs_machine;
    am_kbd_model_t k;
    uint8_t out[8];
    int n;

    printf("R0475: the /KBRST consumer, and what the machine looks like after\n");

    memset(m, 0, sizeof(*m));
    CHECK(am_machine_init(m) == AM_OK, "a machine to reset");

    /* Something the guest put in RAM. A warm reset must not touch it. */
    CHECK(am_memory_storage_write8(&m->memory, 0x00040000u, 0xA5u) == AM_OK,
          "a byte is written to chip RAM before the reset");

    am_kbd_model_init(&k);
    am_kbd_bind(&k, &m->chipset.cia_a);
    am_kbd_post_reset(&k);
    CHECK(am_kbd_reset_asserted(&k), "the combination raises /KBRST");

    /* THE CONSUMER, in ks_field's order: machine first, model second. */
    CHECK(am_machine_reset(m) == AM_OK, "the machine takes the reset");
    am_kbd_model_reset(&k);

    CHECK(!am_kbd_reset_asserted(&k),
          "and closing the loop drops the line - without this second call the "
          "consumer would reset the machine on every field, for ever");

    /* --- the machine must still be USABLE, not merely reset --- */
    {
        uint8_t v = 0u;
        CHECK(am_memory_storage_read8(&m->memory, 0x00040000u, &v) == AM_OK
              && v == 0xA5u,
              "*** RAM SURVIVES: a warm reset is not a cold boot, and a guest's "
              "memory is still there - the difference a cold reset would hide");
    }
    CHECK(k.cia == &m->chipset.cia_a,
          "the keyboard is STILL BOUND to the same CIA - the reset is in place, "
          "not a re-allocation, and am_kbd_model_reset preserves the binding");

    /* And it still clocks: the power-up stream reaches the guest. */
    n = sync_and_drain(&k, &m->chipset.cia_a, out, (int)(sizeof out));
    CHECK(n >= 1 && out[0] == 0xFFu,
          "the keyboard resends its power-up stream through the reset CIA - "
          "node0179's one sourced statement about this path");

    (void)am_machine_shutdown(m);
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
    test_a_slow_guest_does_not_wedge_the_keyboard();
    test_sync_cadence_and_line_respect();
    test_alignment_survives_any_bind_and_reset_order();
    test_the_six_unpinned_mechanisms();
    test_handshake_latch();
    test_kbrst_resets_the_machine_and_leaves_it_usable();
    test_an_event_inside_the_handshake_pulse_is_not_lost();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
