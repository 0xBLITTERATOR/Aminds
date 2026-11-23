/*
 * am_packetizer.c - the RP2040 UART packetizer (R0424, R-d).
 */
#include "am_packetizer.h"

void am_packetizer_init(am_packetizer_t *p, am_pkt_tx_fn tx, void *ctx)
{
    p->seq = 0u;
    p->tx  = tx;
    p->ctx = ctx;
}

void am_packetizer_send(am_packetizer_t *p, am_kbd_out_t out)
{
    uint8_t frame[AM_PKT_LEN];
    unsigned i;

    /* am_pkt_encode is the contract's own codec, shared verbatim with
     * the Pi decoder - the two sides cannot disagree on the framing. */
    am_pkt_encode(frame, p->seq, out.type, out.arg);
    p->seq = (uint8_t)(p->seq + 1u);   /* wraps; the decoder's gap rule handles it */

    if (p->tx != NULL) {
        for (i = 0u; i < AM_PKT_LEN; i++) {
            p->tx(p->ctx, frame[i]);
        }
    }
}
