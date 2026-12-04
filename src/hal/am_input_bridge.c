/*
 * am_input_bridge.c - the Pi-side packet decoder (R0422, R-c).
 *
 * Platform-neutral: byte stream in, Ordered Input Events out. Every
 * behaviour here is the frozen packet contract's, cited by section.
 */
#include "aminds/am_input_bridge.h"
#include <string.h>

static void held_set(am_input_bridge_t *b, uint8_t code, bool down)
{
    uint8_t i = (uint8_t)((code & 0x7Fu) >> 3);
    uint8_t m = (uint8_t)(1u << (code & 0x07u));

    if (down) {
        b->held[i] = (uint8_t)(b->held[i] | m);
    } else {
        b->held[i] = (uint8_t)(b->held[i] & ~m);
    }
}

static bool held_is(const am_input_bridge_t *b, uint8_t code)
{
    return (b->held[(code & 0x7Fu) >> 3] & (uint8_t)(1u << (code & 0x07u))) != 0u;
}

static void emit_event(am_input_bridge_t *b, am_kbd_ev_kind_t kind, uint8_t code)
{
    if (b->on_event != NULL) {
        am_kbd_event_t ev;
        ev.kind = kind;
        ev.code = code;
        b->on_event(b->ctx, ev);
    }
}

static void emit_pointing(am_input_bridge_t *b, am_pointing_ev_kind_t kind, uint8_t arg)
{
    if (b->on_pointing != NULL) {
        am_pointing_event_t ev;
        ev.kind = kind;
        ev.arg  = arg;
        b->on_pointing(b->ctx, ev);
    }
}

/*
 * R0471: the pointing families' half of a recovery. It clears the BUTTON
 * and SWITCH words and says nothing about motion - no displacement is ever
 * synthesised, because a lost DX is a lost inch, not a stuck pin, and
 * inventing one would move the guest's pointer on its own.
 */
static void clear_pointing(am_input_bridge_t *b)
{
    emit_pointing(b, AM_PTR_EV_BTN, 0u);
    emit_pointing(b, AM_PTR_EV_SW,  0u);
#ifdef AM_CORES_USB_PAD2
    emit_pointing(b, AM_PTR_EV_SW,  AM_PKT_SW_P2);   /* R0578 (ADR-0068 A3.3; TP-6.1): player 2's word too; the owner `p2` is NOT touched (TP-5.11) */
#endif
}

/*
 * RELEASE-ALL (contract §3 detach, §4 SEQ gap). Synthesize a BREAK for
 * every raw code the Pi believes is held, in ascending code order so
 * the sequence is deterministic and replayable, and clear the held set.
 * A missed BREAK on the wire can no longer strand a key down.
 */
static void release_all(am_input_bridge_t *b)
{
    uint16_t code;

    for (code = 0u; code < 128u; code++) {
        if (held_is(b, (uint8_t)code)) {
            held_set(b, (uint8_t)code, false);
            emit_event(b, AM_KBD_EV_BREAK, (uint8_t)code);
        }
    }
}

/* A validated 5-byte frame. Apply the SEQ-gap rule, then its semantics. */
static void process(am_input_bridge_t *b, const uint8_t f[AM_PKT_LEN])
{
    uint8_t seq  = f[1];
    uint8_t type = f[2];
    uint8_t arg  = f[3];

    /*
     * SEQ gap (contract §4): a packet was lost. Because a lost BREAK
     * would strand a key down, release-all on any gap, conservatively,
     * BEFORE applying this packet. The first packet establishes the
     * sequence with no gap check.
     */
    if (b->have_seq && seq != (uint8_t)(b->last_seq + 1u)) {
        b->seq_gaps++;
        release_all(b);
        /*
         * R0471, A1.2(12): the gap rule is FAMILY-INDEPENDENT. The gap is
         * detected on the packet AFTER the loss and nothing records what
         * the lost one carried, so which family it belonged to is not
         * merely unknown - it is unknowable. Both families recover.
         */
        clear_pointing(b);
    }
    b->last_seq = seq;
    b->have_seq = true;

    switch (type) {
    case AM_PKT_MAKE:
        held_set(b, arg, true);
        emit_event(b, AM_KBD_EV_MAKE, (uint8_t)(arg & 0x7Fu));
        break;
    case AM_PKT_BREAK:
        held_set(b, arg, false);
        emit_event(b, AM_KBD_EV_BREAK, (uint8_t)(arg & 0x7Fu));
        break;
    case AM_PKT_RESET:
        if (b->on_reset != NULL) {
            b->on_reset(b->ctx);
        }
        break;
    case AM_PKT_STATUS:
        if (arg == AM_PKT_STATUS_DETACHED) {
            /* release-all, then mark absent (contract §3): stops the
             * Amiga latching a phantom key when the USB keyboard is
             * unplugged. */
            release_all(b);
            b->present = false;
            emit_event(b, AM_KBD_EV_STATUS, AM_PKT_STATUS_DETACHED);
        } else {
            /* attached: fresh state, mark present. */
            memset(b->held, 0, sizeof(b->held));
            b->present = true;
            emit_event(b, AM_KBD_EV_STATUS, AM_PKT_STATUS_ATTACHED);
        }
        break;
    case AM_PKT_PTR_DX:
        emit_pointing(b, AM_PTR_EV_DX, arg);
        break;
    case AM_PKT_PTR_DY:
        emit_pointing(b, AM_PTR_EV_DY, arg);
        break;
    case AM_PKT_PTR_BTN:
        emit_pointing(b, AM_PTR_EV_BTN, arg);
        break;
    case AM_PKT_SW_STATE:
        emit_pointing(b, AM_PTR_EV_SW, arg);
        break;
    case AM_PKT_DEV_STATUS:
        /*
         * NOT the keyboard's STATUS: this one is scoped to the controller
         * -port devices (A1.2(2), C-11), and the keyboard's own presence
         * still travels as AM_PKT_STATUS above, unchanged. The five cases
         * here touch neither held[] nor present nor release_all - the
         * keyboard's recovery state stays the keyboard's.
         */
        emit_pointing(b, AM_PTR_EV_DEV_STATUS, arg);
        break;
    case AM_PKT_HOST:
        /*
         * R0564 (ADR-0086 D1.4): a host function, never a guest event. Like
         * DEV_STATUS it touches neither held[] nor present nor release_all;
         * the gap rule above already ran, family-independent. A reserved
         * code is ignored and counted (D1.2).
         */
        if (arg == AM_PKT_HOST_MENU) {
            b->host++;
            if (b->on_host != NULL) {
                b->on_host(b->ctx, arg);
            }
        } else {
            b->host_reserved++;
        }
        break;
    default:
        break;   /* am_pkt_valid already excluded this */
    }
}

/*
 * Slide the frame window forward after a failed validation: drop buf[0]
 * and hunt for the next FRAME_VER among the bytes that remain (contract
 * §4, "drop one byte, hunt forward for the next 0xA1"). Leaves the
 * buffer starting at a FRAME_VER, or empty.
 */
static void resync(am_input_bridge_t *b)
{
    uint8_t i;

    for (i = 1u; i < b->count; i++) {
        if (b->buf[i] == AM_PKT_FRAME_VER) {
            uint8_t n = (uint8_t)(b->count - i);
            uint8_t j;

            /* A left shift: dest < src, so a forward copy is
             * overlap-safe. Written as a loop rather than memmove
             * because the freestanding RPi4 environment provides
             * memset and memcpy but not memmove (freestanding.c). */
            for (j = 0u; j < n; j++) {
                b->buf[j] = b->buf[i + j];
            }
            b->count = n;
            return;
        }
    }
    b->count = 0u;
}

void am_input_bridge_init(am_input_bridge_t *b,
                          am_input_on_event_fn on_event,
                          am_input_on_reset_fn on_reset,
                          am_input_on_pointing_fn on_pointing,
                          am_input_on_host_fn on_host,
                          void *ctx)
{
    if (b == NULL) {
        return;
    }
    memset(b, 0, sizeof(*b));
    b->on_event    = on_event;
    b->on_reset    = on_reset;
    b->on_pointing = on_pointing;
    b->on_host     = on_host;
    b->ctx         = ctx;
}

void am_input_bridge_byte(am_input_bridge_t *b, uint8_t byte)
{
    if (b == NULL) {
        return;
    }

    /*
     * Never start a frame on anything but FRAME_VER. A fixed non-zero
     * marker makes a silent/floating line (0x00/0xFF runs) detectably
     * invalid and is the resync anchor (contract §2).
     */
    if (b->count == 0u && byte != AM_PKT_FRAME_VER) {
        b->bad_sync++;
        return;
    }

    b->buf[b->count++] = byte;
    if (b->count < AM_PKT_LEN) {
        return;
    }

    if (am_pkt_valid(b->buf)) {
        b->packets++;           /* R0474: the one counter that is not an error */
        process(b, b->buf);
        b->count = 0u;
        return;
    }

    /*
     * The frame failed validation - count it and resync.
     *
     * The contract's "unknown version -> ignore, log" case (§4) is
     * UNREACHABLE under this framing, and that is worth stating rather
     * than coding a branch that can never fire (Gate 2, C2): the
     * version nibble and the frame marker are the SAME byte (FRAME_VER
     * = 0xA1, low nibble = version 1). A frame with a different version
     * has a first byte != 0xA1, which the start gate above already
     * rejected as bad_sync at the marker. So an unknown version is
     * indistinguishable from a bad marker here and is counted there;
     * bad_version is reserved for a future framing that separates the
     * two, and is never incremented in v1.
     */
    b->bad_frame++;
    resync(b);
}
