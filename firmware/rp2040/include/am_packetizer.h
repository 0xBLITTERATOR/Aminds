/*
 * am_packetizer.h - the RP2040 UART packetizer (R0424, R-d).
 *
 * Frames the keyboard state machine's output events into the 5-byte
 * packets of the FROZEN contract, using include/aminds/am_packet.h's
 * am_pkt_encode VERBATIM (shared with the Pi decoder, R-c), with a
 * running SEQ. Host-buildable: the actual UART/PIO byte transmit is a
 * caller-bound sink so the framing is tested without hardware.
 */
#ifndef AM_PACKETIZER_H
#define AM_PACKETIZER_H

#include "aminds/am_packet.h"
#include "am_kbd_state.h"
#include <stddef.h>
#include <stdint.h>

/* The byte sink: on hardware, this writes to the UART/PIO. */
typedef void (*am_pkt_tx_fn)(void *ctx, uint8_t byte);

typedef struct am_packetizer {
    uint8_t      seq;
    am_pkt_tx_fn tx;
    void        *ctx;
} am_packetizer_t;

void am_packetizer_init(am_packetizer_t *p, am_pkt_tx_fn tx, void *ctx);

/* Frame one state-machine output event and send its five bytes. This is
 * the am_kbd_emit_fn the state machine is bound to (via a small
 * adapter), so a key transition flows: HID -> keymap -> state machine
 * -> packetizer -> UART. */
void am_packetizer_send(am_packetizer_t *p, am_kbd_out_t out);

#endif /* AM_PACKETIZER_H */
