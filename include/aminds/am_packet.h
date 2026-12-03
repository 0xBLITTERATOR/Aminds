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

/*
 * R0471 (ADR-0034 Amendment A1, ratified 2026-09-19) adds five types
 * INSIDE the frozen v1 frame: the offload now carries pointing and switch
 * devices as well as the keyboard. The framing, the checksum, the SEQ
 * machinery and am_packetizer.c are untouched - which is why this is an
 * extension of the type set and not a packet v2 (declined; the version
 * nibble stays in reserve for a change that needs a new frame shape).
 */
enum { AM_PKT_MAKE = 0x01, AM_PKT_BREAK = 0x02,
       AM_PKT_RESET = 0x03, AM_PKT_STATUS = 0x04,
       AM_PKT_PTR_DX = 0x05, AM_PKT_PTR_DY = 0x06,
       AM_PKT_PTR_BTN = 0x07, AM_PKT_SW_STATE = 0x08,
       AM_PKT_DEV_STATUS = 0x09,
       AM_PKT_HOST = 0x0A };   /* R0564 (ADR-0086 D1): a host function key; never a key of the guest */

#define AM_PKT_FRAME_VER  0xA1u   /* high nibble A = marker, low nibble 1 = ver */
#define AM_PKT_VER_MASK   0x0Fu
#define AM_PKT_VER        0x01u
#define AM_PKT_LEN        5u

/* STATUS arg values (contract §3). */
#define AM_PKT_STATUS_DETACHED 0x00u
#define AM_PKT_STATUS_ATTACHED 0x01u

/* DEV_STATUS arg bits (R0471). Named rather than spelled as literals in
 * two codebases, which is the magic Sec 7.2 forbids and which the two
 * STATUS constants above already set the precedent against. */
#define AM_PKT_DEV_ATTACHED    0x01u   /* bit0: 1 = attached            */
#define AM_PKT_DEV_SWITCH      0x02u   /* bit1: 0 = pointing, 1 = switch */

/* R0578 (ADR-0034 Amendment A3, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt TP-4.1, TP-4.2, TP-4.7): PLAYER 2,
 * inside the existing frames. SW_STATE ARG bit 6 set = player 2's word (bits 0-5 as player 1's; bit 7 stays reserved). DEV_STATUS ARG bit 3 WITH bit 1 =
 * player 2's switch (0x0B attached, 0x0A detached); with bit 1 clear bit 3 is ignored (the pointing class). Constants only, no code: the firmware compiles
 * this header and never sets either bit (A3.4); only the virtual MCU of an image built with AMINDS_USB_PAD2 emits them, and only a consumer built with
 * AM_CORES_USB_PAD2 reads them. An older consumer does NOT ignore them harmlessly (A3.4): producer and consumer ship in one image. */
#define AM_PKT_SW_P2           0x40u   /* SW_STATE bit6: player 2's word            */
#define AM_PKT_DEV_P2          0x08u   /* DEV_STATUS bit3 (with bit1): player 2     */

/* HOST arg values (R0564, ADR-0086 D1.2). The ARG of a HOST packet is a project-defined host function code: never a HID
 * usage, never an Amiga raw code. Every value but the one below is RESERVED: ignored on receipt and counted. 0x00..0x0F are
 * never assigned (ADR-0086 Context 6: on an image that does not know type 0x0A each of them makes the old bridge deliver a
 * phantom event); 0x11..0x7F are for later functions; bit 7 is reserved for a later release edge. */
#define AM_PKT_HOST_MENU  0x10u   /* F12: the disk menu */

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
        && f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_HOST;
}

#endif /* AM_PACKET_H */
