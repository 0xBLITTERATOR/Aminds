/*
 * am_packet.h - the RP2040 -> Pi keyboard event packet.
 *
 * THE FROZEN CONTRACT (docs/adr/packet_contract_rp2040_pi.md), shared
 * VERBATIM by R0422 (the Pi decoder, R-c) and R0424 (the RP2040
 * encoder, R-d) so the two codebases interoperate across independent
 * releases. The framing is OUR invention, not Amiga ground truth, so
 * it is pinned and round-trip host-tested outright ([G0]-free); nothing
 * here is a decision a release makes, it is an input both consume.
 *
 * 5 fixed bytes: FRAME_VER, SEQ, TYPE, ARG, CHK = xor of the first four.
 * The packet carries WHAT a key did, never WHEN (the Deterministic
 * Event Boundary and the CIA-A model own all timing) and never an Amiga
 * special code (those are model-generated, ADR-0034 D2).
 */
#ifndef AM_PACKET_H
#define AM_PACKET_H

#include <stdint.h>
#include <stdbool.h>

enum { AM_PKT_MAKE = 0x01, AM_PKT_BREAK = 0x02,
       AM_PKT_RESET = 0x03, AM_PKT_STATUS = 0x04 };

#define AM_PKT_FRAME_VER  0xA1u   /* high nibble A = marker, low nibble 1 = ver */
#define AM_PKT_VER_MASK   0x0Fu
#define AM_PKT_VER        0x01u
#define AM_PKT_LEN        5u

/* STATUS arg values (contract §3). */
#define AM_PKT_STATUS_DETACHED 0x00u
#define AM_PKT_STATUS_ATTACHED 0x01u

/* RP2040 side: fill a 5-byte frame. `seq` is the caller's running
 * counter (contract §6, verbatim). */
static inline void am_pkt_encode(uint8_t out[AM_PKT_LEN],
                                 uint8_t seq, uint8_t type, uint8_t arg)
{
    out[0] = AM_PKT_FRAME_VER;
    out[1] = seq;
    out[2] = type;
    out[3] = arg;
    out[4] = (uint8_t)(out[0] ^ out[1] ^ out[2] ^ out[3]);
}

/* Pi side: validate a candidate 5-byte frame (contract §6, verbatim). */
static inline bool am_pkt_valid(const uint8_t f[AM_PKT_LEN])
{
    return f[0] == AM_PKT_FRAME_VER
        && (uint8_t)(f[0] ^ f[1] ^ f[2] ^ f[3]) == f[4]
        && f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_STATUS;
}

#endif /* AM_PACKET_H */
