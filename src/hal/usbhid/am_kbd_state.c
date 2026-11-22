/*
 * am_kbd_state.c - the RP2040 keyboard state machine (R0424, R-d).
 */
#include "am_kbd_state.h"

static void emit(am_kbd_mcu_t *s, uint8_t type, uint8_t arg)
{
    if (s->emit != NULL) {
        am_kbd_out_t o;
        o.type = type;
        o.arg  = arg;
        s->emit(s->ctx, o);
    }
}

void am_kbd_mcu_init(am_kbd_mcu_t *s, am_kbd_emit_fn emit_fn, void *ctx)
{
    s->caps_locked = false;
    s->combo_held  = 0u;
    s->reset_sent  = false;
    s->emit        = emit_fn;
    s->ctx         = ctx;
}

void am_kbd_mcu_attached(am_kbd_mcu_t *s)
{
    emit(s, AM_PKT_STATUS, AM_PKT_STATUS_ATTACHED);
}

void am_kbd_mcu_detached(am_kbd_mcu_t *s)
{
    emit(s, AM_PKT_STATUS, AM_PKT_STATUS_DETACHED);
}

static void combo_bit(am_kbd_mcu_t *s, uint8_t code, bool down)
{
    uint8_t bit;
    switch (code) {
    case AM_KEY_CTRL:        bit = 0x01u; break;
    case AM_KEY_LEFT_AMIGA:  bit = 0x02u; break;
    case AM_KEY_RIGHT_AMIGA: bit = 0x04u; break;
    default: return;
    }
    if (down) {
        s->combo_held = (uint8_t)(s->combo_held | bit);
    } else {
        s->combo_held = (uint8_t)(s->combo_held & ~bit);
        s->reset_sent = false;   /* releasing any qualifier re-arms the combo */
    }
}

void am_kbd_mcu_key(am_kbd_mcu_t *s, uint8_t amiga_code, bool down)
{
    uint8_t code = (uint8_t)(amiga_code & 0x7Fu);

    /* Track the three reset qualifiers, and fire once when all are held.
     * The combo is detected KEYBOARD-SIDE and emits a distinct RESET
     * event, never an SDR byte (ADR-0034 D3.6). node0179's reset combo
     * is Ctrl + both Amiga keys. */
    if (code == AM_KEY_CTRL || code == AM_KEY_LEFT_AMIGA
            || code == AM_KEY_RIGHT_AMIGA) {
        combo_bit(s, code, down);
        if (s->combo_held == 0x07u && !s->reset_sent) {
            s->reset_sent = true;
            emit(s, AM_PKT_RESET, 0x00u);
        }
        /* The qualifiers still transmit as ordinary make/break too - a
         * guest can use Ctrl and the Amiga keys normally; only all
         * three together additionally reset. */
    }

    /*
     * CAPS LOCK LOCKING (node0175, R0419 F-KB9): the key "generates a
     * keycode only when it is pushed down, never when it is released.
     * However, the up/down bit is still used. When pushing Caps Lock
     * turns ON the LED, the up/down bit will be 0 [MAKE]; when pushing
     * it shuts OFF the LED, the up/down bit will be 1 [BREAK]." So the
     * MCU flips its lock on each physical PRESS and emits MAKE (lock on)
     * or BREAK (lock off); the physical RELEASE emits nothing. This is
     * the MCU owning the lock - the CIA-A model just receives the code.
     */
    if (code == AM_KEY_CAPS_LOCK) {
        if (down) {
            s->caps_locked = !s->caps_locked;
            emit(s, s->caps_locked ? AM_PKT_MAKE : AM_PKT_BREAK, AM_KEY_CAPS_LOCK);
        }
        return;   /* the release is swallowed */
    }

    /* Every other key: an ordinary make/break of its Amiga raw code. */
    emit(s, down ? AM_PKT_MAKE : AM_PKT_BREAK, code);
}

/* R0564 (ADR-0086 D1.1, D1.3): a host function (F12 -> MENU) leaves as a
 * distinct packet type, never as key data - the chord precedent above.
 * Press only: the Pi toggles, so a release carries nothing. */
void am_kbd_mcu_host(am_kbd_mcu_t *s, uint8_t host_fn, bool down)
{
    if (!down) {
        return;
    }
    emit(s, AM_PKT_HOST, host_fn);
}
