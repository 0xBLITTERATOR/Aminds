/*
 * am_kbd_model.c - the Virtual CIA-A keyboard-receive model.
 *
 * R0420 (R-b) of the Input milestone, against ADR-0034 D3 (RATIFIED
 * 2026-08-29) and R0419's Gate 0 findings F-KB1..F-KB11.
 *
 * THIS IS THE REAL MODEL, and since Gate 2 attempt 2/3 the ONLY
 * implementation under test: the supplied golden reference was retired
 * (it predates three ratified D9 clauses) and survives as-supplied
 * under the release's tests/host/. What makes
 * this one real rather than a second reference: it lives in the
 * production tree, it carries the SOURCED ten-keycode depth, and it
 * can be BOUND TO A CIA (am_kbd_bind), after which presenting a byte
 * clocks it bit by bit through R0419's serial receiver and the
 * handshake is detected from the SP pin the guest actually drives -
 * so the wire encoding is applied once, at the keyboard, exactly
 * where hardware applies it.
 *
 * WHAT IS NOT HERE, and why: the physical KCLK/KDAT wire and its
 * 60 us/bit timing (ADR-0034's accuracy classification - the guest
 * cannot observe it, and the Deterministic Event Boundary would
 * re-quantize it away); Caps Lock locking and the Ctrl-Amiga-Amiga
 * combo (keyboard-side, R-d - and node0175 CONFIRMS that placement);
 * anything about $78 or the A1000/A2000 reset sequence (F-KB10: the
 * AHRM documents NO A500 reset path, so none is invented).
 */
#include "aminds/am_kbd_model.h"
#include "aminds/am_cia.h"
#include <string.h>

static void handshake_ack(am_kbd_model_t *m);
static void enter_sync(am_kbd_model_t *m);

/* --- the queue. Ten entries, SOURCED (node0198), in a 16-slot ring - */
static uint32_t fifo_count(const am_kbd_model_t *m)
{
    return (m->head - m->tail) & AM_KBD_FIFO_MASK;
}

static bool fifo_push(am_kbd_model_t *m, uint8_t b)
{
    uint32_t next = (m->head + 1u) & AM_KBD_FIFO_MASK;

    if (next == m->tail || fifo_count(m) >= AM_KBD_FIFO_DEPTH) {
        return false;
    }
    m->fifo[m->head] = b;
    m->head = next;
    return true;
}

static bool fifo_push_front(am_kbd_model_t *m, uint8_t b)
{
    /*
     * BOUNDED BY THE RING (15), NOT BY AM_KBD_FIFO_DEPTH - and that is
     * a decision, not an oversight (Gate 2 attempt 4, C-9): node0198's
     * ten-keycode limit is the TYPE-AHEAD buffer, the queue of keys
     * not yet accepted. What comes through here is the transmit
     * machinery's own traffic - a retransmit of a byte that had
     * already LEFT the buffer, and $F9, a status code - neither of
     * which the type-ahead limit describes. Two stacked timeouts can
     * therefore briefly hold depth+2 entries, which is the transmit
     * state riding the same storage, not an eleventh key.
     */
    uint32_t prev = (m->tail - 1u) & AM_KBD_FIFO_MASK;

    if (prev == m->head) {
        return false;
    }
    m->fifo[prev] = b;
    m->tail = prev;
    return true;
}

static bool fifo_pop(am_kbd_model_t *m, uint8_t *b)
{
    if (m->tail == m->head) {
        return false;
    }
    *b = m->fifo[m->tail];
    m->tail = (m->tail + 1u) & AM_KBD_FIFO_MASK;
    return true;
}

static bool fifo_empty(const am_kbd_model_t *m)
{
    return m->head == m->tail;
}

/*
 * PRESENT ONE BYTE. The wire encoding is applied HERE and nowhere
 * else - F-KB2's confirmed knob, SDR = ~rol(code,1), whose three
 * legs are node0173's transmitted order 6-5-4-3-2-1-0-7, node0140's
 * MSB-first framing for input, and node0173's active-low KDAT wired
 * to the CIA's SP pin (node0197). Special codes go through the same
 * knob: "there is no up/down flag associated with them. However, the
 * transmission bit order is the same as previously described"
 * (node017B, F-KB5).
 */
static void present(am_kbd_model_t *m, uint8_t logical)
{
    m->current_sdr = am_kbd_wire_encode(logical);
    m->in_flight = logical;
    m->in_flight_valid = true;
    m->sp_pending = true;
    m->present_us = m->now_us;
    m->state = AM_KBD_WAIT_HS;

    if (m->cia != NULL) {
        /*
         * THE ALIGNMENT OBLIGATION (D9.4 as amended - option (a),
         * ratified by Francesco 2026-09-02). "Achieving sync" MEANS
         * the receiver's byte framing is established: node0177's own
         * hot-plug sentence - "no more than eight clocks will be
         * needed to achieve sync" - is only true of a mechanism that
         * ends at a byte boundary. On a slow cold boot the guest
         * answers a STALE SP latch while sync bits kept arriving, so
         * the receiver can be mid-character here; without this
         * padding every subsequent byte lands torn, permanently -
         * at 2.1 s of boot silence an ordinary keypress reached the
         * guest as $FA (Gate 2 attempt 3, reproduced).
         *
         * The model can guarantee the property without reaching into
         * the CIA, because D9.1 makes it the pin's ONLY driver: its
         * own count of clocked bits IS the receiver's phase. The
         * padding bits are sync 1s (electrical low); the character
         * they complete is overwritten by the real byte below before
         * the guest can observe it, so the ONLY observable of this
         * loop is the guarantee itself.
         */
        /*
         * MECHANISM (amended after Gate 2 attempt 4): pad against the
         * RECEIVER'S OWN phase, read through am_cia_serial_phase - not
         * against a model-side mirror. The first mechanism kept its
         * own count and reasoned that D9.1's sole-driver rule made the
         * mirror safe; attempt 4 found the two ways it drifts (bits
         * counted while unbound; a model reset zeroing the mirror
         * while the receiver kept its phase), and either one tore
         * every subsequent byte permanently. Asking the owner cannot
         * drift through ANY path, including ones nobody has thought
         * of yet - which is the lesson of four attempts.
         */
        {
            uint8_t guard = 0u;

            while (am_cia_serial_phase(m->cia) != 0u && guard++ < 8u) {
                (void)am_cia_serial_input(m->cia, 0, 1);
                (void)am_cia_serial_input(m->cia, 0, 0);
                (void)am_cia_serial_input(m->cia, 0, 1);
            }
        }

        /*
         * BOUND: clock the encoded byte through R0419's receiver, MSB
         * first, one CNT pulse per bit exactly as node0173 describes
         * the keyboard doing it ("the keyboard starts the transmission
         * by putting out the first data bit (on KDAT), followed by a
         * pulse on KCLK (low then high)"). The eighth pulse is what
         * transfers to SDR and raises the SP interrupt - this function
         * never writes SDR itself, because the CIA owns that.
         *
         * The bits are clocked with no time between them: the 60 us/bit
         * wire timing is the one thing ADR-0034 declares unmodelled.
         */
        int bit;

        for (bit = 7; bit >= 0; bit--) {
            int level = (int)((m->current_sdr >> bit) & 1u);

            (void)am_cia_serial_input(m->cia, level, 1);
            (void)am_cia_serial_input(m->cia, level, 0);
            (void)am_cia_serial_input(m->cia, level, 1);
        }

        /*
         * THEN RELEASE THE LINE HIGH. node0173, and it is the last
         * sentence of its transmission paragraph: "After the end of
         * the last KCLK pulse, the keyboard pulls KDAT high again."
         *
         * This is not housekeeping. KDAT is the SP pin, and the
         * handshake that follows is the guest pulling that same line
         * LOW - so the keyboard can only see the handshake as a
         * falling edge if it first let the line go high. Leaving SP
         * at the last data bit's level, which an earlier draft did,
         * makes the handshake invisible whenever that bit was 0 - and
         * $FD encodes to $04, so the very first byte of the power-up
         * stream ends in a 0 and the machine wedges before the guest
         * has done anything at all. Found by the CIA integration
         * suite; the fix is the manual's own sentence.
         */
        (void)am_cia_serial_input(m->cia, 1, 1);
        /*
         * SAMPLED, NEVER ASSUMED (D9.3).
         *
         * UNREACHABLE TODAY, and kept deliberately - the idiom
         * am_cia.c uses for its own sp_drive_low term. present() is
         * reachable only through try_present, which requires
         * line_is_free(), and nothing between that check and this
         * sample can lower the pin: so the guest cannot be holding SP
         * low here, and this always reads 1. MUTATION-CONFIRMED
         * unreachable at Gate 2 attempt 2 - restoring rev 1's constant
         * survives all three suites, because D9.2's precondition
         * already eliminates the hazard rev 1's comment described.
         *
         * It stays because D9.3 is written absolutely and because the
         * day a second presentation path appears - one that does not
         * go through try_present - the assumption becomes false
         * silently. Naming the invariant is what keeps that from
         * happening quietly.
         */
    }
}

/*
 * THE TRANSMIT PRECONDITION (ADR-0034 D9.2, RATIFIED 2026-08-29). A byte may be
 * presented only into a line the guest has released. It is enforced
 * HERE, in the one function every presentation path goes through -
 * rev 1 guarded only the tick, and the two unguarded paths
 * (am_kbd_post_event, am_kbd_model_reset) silently lost a keystroke
 * posted inside the guest's 85 us handshake pulse. The pulse spans at
 * least one scanline boundary, so an event landing inside it is the
 * ordinary type-ahead case, not a corner.
 */
static int line_is_free(const am_kbd_model_t *m)
{
    return (m->cia == NULL) || (am_cia_sp_pin(m->cia) != 0);
}

/* If idle AND the line is free, start the next transmission. */
static void try_present(am_kbd_model_t *m)
{
    uint8_t b;

    if (m->state != AM_KBD_IDLE || !line_is_free(m)) {
        return;
    }
    if (m->pending_fa) {
        /*
         * CC-39: $FA goes AHEAD of the queue. The corpus states the
         * depth (node0198) and the code (node017B) and never states
         * the discard order; $FA is a status announcement about a loss
         * that has ALREADY happened, and a guest learns nothing from
         * being told after the codes that survived it.
         */
        m->pending_fa = false;
        present(m, AM_KBD_SP_BUF_OVERFLOW);
        return;
    }
    if (fifo_pop(m, &b)) {
        present(m, b);
    }
}

static void queue_powerup(am_kbd_model_t *m)
{
    /*
     * node0177: after a successful self-test the keyboard sends $FD,
     * "followed by the key codes of all depressed keys", then $FE.
     * No key can be down at power-on in this model - keys arrive as
     * events and none has arrived - so the stream is exactly the two
     * codes, which is also the manual's own summary: "the usual
     * sequence of events will therefore be: power-up; synchronize;
     * transmit $FD; transmit $FE".
     */
    (void)fifo_push(m, AM_KBD_SP_POWERUP_BEG);
    (void)fifo_push(m, AM_KBD_SP_POWERUP_END);
}

/* --- lifecycle ---------------------------------------------------- */
void am_kbd_model_init(am_kbd_model_t *m)
{
    if (m == NULL) {
        return;
    }
    /*
     * INIT ZEROES EVERYTHING, THE BINDING INCLUDED - and that is a
     * decision, not an omission. An earlier draft preserved `cia`
     * across the memset so that a binding would survive a
     * re-initialisation. It is unsafe for the one case that matters:
     * init is what a caller runs on a FRESH `am_kbd_model_t`, whose
     * `cia` is whatever the stack held, and preserving it means
     * `present()` clocks bits through a garbage pointer. The contract
     * is therefore the plain one - init first, THEN am_kbd_bind - and
     * am_kbd_model_reset, which by construction runs on a model that
     * is already live, is the one that preserves the binding.
     * (Caught by the oracle, which declares its model on the stack.)
     */
    memset(m, 0, sizeof(*m));
    m->state = AM_KBD_IDLE;
    queue_powerup(m);
    enter_sync(m);
}

/*
 * Enter the power-up synchronization phase (D9.4) - UNCONDITIONALLY.
 *
 * rev 2 made this conditional on a binding, which could never fire on
 * the sequence D9.1 mandates: init runs FIRST and bind runs after, so
 * `cia` is NULL at init by contract and the phase was entered only by
 * am_kbd_model_reset. The documented power-on path therefore presented
 * $FD at t=0, timed out 143 ms later, and emitted $F9 - the one code
 * node0177 forbids in terms on this path: "The keyboard must not
 * transmit a 'lost sync' code after re-synchronizing due to a power-up
 * or restart; only after re-synchronizing due to a handshake
 * time-out." The suite missed it because its own helper called
 * am_kbd_model_reset - the MACHINE-reset entry point - as a power-on
 * workaround, so the tests walked a path no caller has.
 *
 * The phase is binding-independent because the deadlock it prevents is
 * binding-independent: see the sync clocking in am_kbd_model_tick.
 */
static void enter_sync(am_kbd_model_t *m)
{
    m->state = AM_KBD_SYNC;
    m->sync_us = m->now_us;
    m->sync_bits = 0u;
}

void am_kbd_model_reset(am_kbd_model_t *m)
{
    struct am_cia *cia;
    uint64_t now;

    if (m == NULL) {
        return;
    }
    /*
     * The machine has finished its /KBRST pulse. node0179 is explicit
     * about what follows, and it is the one part of the reset path the
     * corpus DOES source: "The keyboard must resend the powerup key
     * stream!" The virtual clock survives, because time did not stop.
     */
    cia = m->cia;
    now = m->now_us;
    memset(m, 0, sizeof(*m));
    m->cia = cia;
    m->now_us = now;
    m->state = AM_KBD_IDLE;
    queue_powerup(m);
    enter_sync(m);
}

void am_kbd_bind(am_kbd_model_t *m, struct am_cia *cia)
{
    if (m != NULL) {
        m->cia = cia;
    }
}

/* --- inputs ------------------------------------------------------- */
bool am_kbd_post_event(am_kbd_model_t *m, am_kbd_event_t ev)
{
    uint8_t logical;

    if (m == NULL) {
        return false;
    }
    switch (ev.kind) {
    case AM_KBD_EV_MAKE:
        logical = (uint8_t)(ev.code & 0x7Fu);
        break;
    case AM_KBD_EV_BREAK:
        /* node0199: "An upstroke of the key transmits this value plus
         * $80." The flag is bit 7, and the rotation sends it LAST -
         * which is node0173's whole reason for rotating. */
        logical = (uint8_t)((ev.code & 0x7Fu) | AM_KBD_UP_FLAG);
        break;
    case AM_KBD_EV_RESET:
        am_kbd_post_reset(m);
        return true;
    case AM_KBD_EV_STATUS:
        /*
         * Attach/detach. This model holds no key-state table - it is
         * transport-agnostic and receives already-serialized events -
         * so there is nothing here to release on a detach. Whether
         * release-all is the event boundary's job or a later model's
         * is R-c's decision, and is left to it rather than guessed.
         */
        return true;
    default:
        return false;
    }

    if (!fifo_push(m, logical)) {
        /*
         * CC-39, the drop half: the ARRIVING event is lost and the
         * queue keeps what it already accepted. node0198 gives the
         * depth and node017B the code; neither states which entry
         * goes, so this is the convention and it is rowed.
         */
        m->pending_fa = true;
        try_present(m);
        return false;
    }
    try_present(m);
    return true;
}

void am_kbd_post_reset(am_kbd_model_t *m)
{
    if (m == NULL) {
        return;
    }
    /*
     * CC-40. The RESET event is out of band and is never an SDR byte
     * (ADR-0034 D3.6). What it does to work in flight is NOT sourced -
     * node0179 sources only the power-up replay afterwards - so
     * clearing the queue, the in-flight byte and the pending interrupt
     * is a stated DEPARTURE from node0178's "syncing up any pending
     * transmit operations" - a sentence that DOES apply (the A500
     * carve-out covers the Reset Warning feature, not its
     * queue-handling sentence; the release's own record rebutted the
     * carve-out ground and this comment now agrees with it). The
     * ground is conservatism: a code that survived a user-requested
     * reset would be a stale keystroke delivered into the reborn
     * machine. Owner: Francesco - departing from the only adjacent
     * Family-A evidence is an Architectural-Authority call (Sec 6.3).
     *
     * Nothing here touches $78 or the two-warning-code sequence: the
     * AHRM restricts Reset Warning to "some A1000 and A2000 keyboards"
     * and excludes the A500 from Hard Reset outright (F-KB10).
     */
    m->reset_asserted = true;
    m->head = 0u;
    m->tail = 0u;
    m->in_flight_valid = false;
    m->retransmit_valid = false;
    m->pending_fa = false;
    m->sp_pending = false;
    /*
     * NOT IDLE (Gate 2 attempt 4, C-8): between this event and the
     * machine's am_kbd_model_reset, the keyboard is restarting -
     * node0179: "the keyboard jumps to its start-up code (internal
     * RESET). This will initialize the keyboard in the same way as
     * cold power-on" - and D9.4 forbids transmitting before sync. A
     * key posted in that window queues; it does not transmit.
     */
    enter_sync(m);
}

/* --- time / service ----------------------------------------------- */
void am_kbd_model_tick(am_kbd_model_t *m, uint32_t us)
{
    if (m == NULL) {
        return;
    }
    m->now_us += us;

    /*
     * THE SYNC CLOCKING (D9.4/D9.5), and it runs in BOTH configurations
     * because the deadlock it prevents exists in both. rev 2 put it
     * inside the bound branch, so unbound - the configuration ADR-0034
     * D6 designates as the Gate 4 correctness signal, and the one both
     * oracles run in - RESYNC stayed a terminal state and a guest whose
     * first poll came late was dead forever.
     *
     * node0176's mechanism, and node0177 points AT it: its "slowly
     * clocking out 1 bits" is hyperlinked to node0176#line8, the
     * paragraph that gives the 143 ms interval. The cadence is
     * therefore the manual's own by cross-reference, not a convention.
     *
     * A logical 1 is an electrical LOW (KDAT is active low), so eight
     * of them assemble to SDR $00, which the guest's own
     * complement-and-rotate turns into $FF - a key RELEASE, which is
     * node0176's stated class of observable: "the garbage character
     * thus transmitted will appear as a key release, which is less
     * dangerous than a key hit."
     */
    if ((m->state == AM_KBD_SYNC || m->state == AM_KBD_RESYNC)
            && line_is_free(m)
            && (m->now_us - m->sync_us) >= AM_KBD_HANDSHAKE_TIMEOUT_US) {
        m->sync_us = m->now_us;
        if (m->cia != NULL) {
            /*
             * BOUND: the character-complete instant is the RECEIVER's,
             * read from the owner - phase 0 after a clocked bit means
             * the eighth pulse just transferred and the CIA raised its
             * own SP. sync_bits plays no part here; it is UNBOUND-ONLY
             * state (below), which is what makes bind-at-any-time and
             * reset-in-any-order safe: bound alignment never depends
             * on model-side memory.
             */
            (void)am_cia_serial_input(m->cia, 0, 1);
            (void)am_cia_serial_input(m->cia, 0, 0);
            (void)am_cia_serial_input(m->cia, 0, 1);
            (void)am_cia_serial_input(m->cia, 1, 1);   /* release, node0173 */
            if (am_cia_serial_phase(m->cia) == 0u) {
                m->current_sdr = 0x00u;
                m->sp_pending = true;
            }
        } else {
            /* UNBOUND: there is no receiver, so the model's own
             * counter is not a mirror of anything - it IS the only
             * counter, and it delivers the garbage character to the
             * caller-as-guest. */
            m->sync_bits = (uint8_t)(m->sync_bits + 1u);
            if (m->sync_bits >= 8u) {
                m->sync_bits = 0u;
                m->current_sdr = 0x00u;
                m->sp_pending = true;
            }
        }
    }

    if (m->state == AM_KBD_WAIT_HS
            && (m->now_us - m->present_us) > AM_KBD_HANDSHAKE_TIMEOUT_US) {
        /* Only a PRESENTED byte can time out. SYNC and RESYNC have no
         * deadline - they wait "for however long is necessary"
         * (node0177) - which is what the state test above enforces. */
        /*
         * node0176: "If the handshake pulse does not arrive within
         * 143 ms of the last clock of the transmission, the keyboard
         * will assume that the computer is still waiting ... and is
         * therefore out of sync."
         *
         * The wire resync - clocking out single 1 bits and waiting
         * 143 ms between each - is not modelled under solution B,
         * because there is no wire. What the GUEST observes on
         * recovery is $F9 followed by the retransmit, and that is
         * reproduced exactly: the byte is held, and the recovery is
         * driven by the late handshake.
         */
        if (m->in_flight_valid) {
            m->retransmit = m->in_flight;
            m->retransmit_valid = true;
        }
        m->in_flight_valid = false;
        m->sp_pending = false;
        m->state = AM_KBD_RESYNC;
        m->sync_us = m->now_us;      /* start clocking 1 bits (D9.5) */
        m->sync_bits = 0u;
    }

    /*
     * BOUND: the guest's handshake is the SPMODE toggle driving SP
     * low (F-KB6). Sample the pin and treat a HIGH-to-LOW edge as the
     * acknowledgement - the pulse's leading edge, since node0173 says
     * the computer "must pulse KDAT low for at least 1 microsecond"
     * and the keyboard's own detection "will typically use a hardware
     * latch", i.e. it latches the edge rather than measuring the
     * width. The model does not enforce the 85 us minimum: that is a
     * compatibility floor across keyboard MODELS, not a behaviour of
     * any one of them.
     */
    if (m->cia != NULL) {
        /*
         * THE HANDSHAKE, TAKEN FROM THE OWNER'S LATCH (D9.7). node0173
         * makes 1 us the floor the keyboard must detect, and a sampled
         * edge - four revisions of this model - lost anything narrower
         * than a tick, deadlocking the keyboard when a guest's two CRA
         * writes were adjacent. am_cia owns the pin and sees every
         * write; this takes its latch, however narrow the pulse.
         */
        if (am_cia_sp_pulse_take(m->cia)) {
            handshake_ack(m);
        }

        /*
         * THE SYNC CLOCKING (D9.4/D9.5), and it is node0176 and
         * node0177's own mechanism rather than a substitute for it.
         * In both SYNC (power-up) and RESYNC (handshake timeout) the
         * keyboard "clocks out a 1 and waits for a handshake pulse.
         * If none arrives within 143 ms, it clocks out another 1 and
         * waits again. This process will continue until a handshake
         * pulse arrives" (node0176).
         *
         * A logical 1 is an electrical LOW, because KDAT is active
         * low (node0173) - so the bit clocked here is 0, and eight of
         * them assemble to SDR $00, which the guest's own
         * complement-and-rotate turns into $FF: a key RELEASE of code
         * $7F. That is node0176's stated observable, exactly: "Since
         * the keyboard clocks out 1's to restore sync, the garbage
         * character thus transmitted will appear as a key release,
         * which is less dangerous than a key hit."
         *
         * THIS IS WHAT MAKES RECOVERY GUEST-INITIABLE. rev 1 modelled
         * the decision to enter resync and none of the behaviour that
         * leaves it, so a guest that was merely slow - node0177
         * allows MINUTES - never received another interrupt and the
         * keyboard was dead for the rest of the session.
         */
        try_present(m);
        return;
    }

    try_present(m);
}

/* --- guest-observable outputs ------------------------------------- */
bool am_kbd_sp_pending(const am_kbd_model_t *m)
{
    return (m != NULL) ? m->sp_pending : false;
}

uint8_t am_kbd_read_sdr(const am_kbd_model_t *m)
{
    return (m != NULL) ? m->current_sdr : 0u;
}

bool am_kbd_reset_asserted(const am_kbd_model_t *m)
{
    return (m != NULL) ? m->reset_asserted : false;
}

/*
 * ACKNOWLEDGE ONLY - the state transition, without starting the next
 * transmission. The two are separated because on a real wire they
 * happen at different instants: node0173 has the computer PULSE KDAT
 * low, and the keyboard latches that pulse ("the handshake detection
 * on the keyboard end will typically use a hardware latch"), but it
 * cannot begin sending the next code until the computer lets the line
 * go again - KDAT is the same wire in both directions. Presenting on
 * the falling edge would have the keyboard clock eight bits into a
 * line the guest is still holding, and the CIA - correctly, since
 * SPMODE still selects output - would ignore every one of them.
 */
static void handshake_ack(am_kbd_model_t *m)
{
    if (m->state == AM_KBD_SYNC) {
        /*
         * SYNC ACHIEVED (D9.4). The guest has proved it is listening,
         * so the keyboard may transmit for the first time. node0177 is
         * explicit that NO lost-sync code follows this: "The keyboard
         * must not transmit a 'lost sync' code after re-synchronizing
         * due to a power-up or restart; only after re-synchronizing
         * due to a handshake time-out." Nothing here queues $F9 -
         * that is the RESYNC branch's business alone.
         */
        m->sp_pending = false;
        m->state = AM_KBD_IDLE;
        return;
    }
    if (m->state == AM_KBD_WAIT_HS) {
        /* Acknowledged. node0198: "The keyboard waits for a handshake
         * signal from the system before transmitting any more
         * keystrokes" - so the next byte leaves only now. */
        m->in_flight_valid = false;
        m->sp_pending = false;
        m->state = AM_KBD_IDLE;
    } else if (m->state == AM_KBD_RESYNC) {
        /*
         * The late handshake restores sync. node0176 fixes the ORDER:
         * the keyboard "does this by transmitting a 'lost sync' code
         * (value $F9 ...) to the computer. THEN it retransmits the
         * code that had been garbled." So $F9 must leave first - it is
         * pushed to the front last.
         */
        if (m->retransmit_valid) {
            (void)fifo_push_front(m, m->retransmit);
            (void)fifo_push_front(m, AM_KBD_SP_LOST_SYNC);
            m->retransmit_valid = false;
        }
        m->sp_pending = false;
        m->state = AM_KBD_IDLE;
    }
    /* A handshake while IDLE has no byte to acknowledge and is
     * ignored - the guest quirk, not a state transition. */
}

void am_kbd_guest_handshake(am_kbd_model_t *m)
{
    if (m == NULL) {
        return;
    }
    /*
     * The UNBOUND entry point, which the oracle calls directly: with
     * no wire there is no pulse to wait out, so acknowledging and
     * presenting collapse into one step. Bound, the tick drives the
     * two halves separately from the SP pin itself.
     */
    handshake_ack(m);
    try_present(m);
}

bool am_kbd_idle_empty(const am_kbd_model_t *m)
{
    if (m == NULL) {
        return true;
    }
    return m->state == AM_KBD_IDLE && fifo_empty(m) && !m->pending_fa;
}

/* --- R0521 (ADR-0069 D5): the model's state for the barrier hash ---------- */
static uint64_t kbd_fnv1a64(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    size_t i;
    for (i = 0u; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001b3ull;   /* the barrier's FNV-1a 64 (am_line_fnv1a64) */
    }
    return h;
}

uint64_t am_kbd_model_hash(const am_kbd_model_t *k, uint64_t h)
{
#define LH(x)  h = kbd_fnv1a64(h, &(x), sizeof (x))
#define LHW(x) do { uint32_t w_ = (uint32_t)(x); h = kbd_fnv1a64(h, &w_, sizeof w_); } while (0)
    if (k == NULL) {
        return h;
    }
    LH(k->fifo); LH(k->head); LH(k->tail); LHW(k->state);
    LH(k->now_us); LH(k->present_us);
    LH(k->in_flight); LHW(k->in_flight_valid); LH(k->current_sdr); LHW(k->sp_pending);
    LH(k->retransmit); LHW(k->retransmit_valid); LHW(k->pending_fa); LHW(k->reset_asserted);
    LH(k->sync_us); LH(k->sync_bits);
#undef LH
#undef LHW
    return h;
}
