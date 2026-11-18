/*
 * am_input_bridge.h - the Pi-side packet decoder and event-boundary
 * bridge (R0422, R-c of the Input work; ADR-0034 D2, the frozen packet
 * contract).
 *
 * It turns the RP2040's byte stream into Ordered Input Events. It is
 * PLATFORM-NEUTRAL and host-buildable: bytes go in one at a time
 * (am_input_bridge_byte), and the Ordered Input Events it decodes go
 * out through two caller-bound sinks. The RPi4 platform driver
 * (src/hal/rpi4/) binds the sinks to the R-b keyboard model
 * (am_kbd_post_event / am_kbd_post_reset) and feeds it from uart0_getc;
 * the host test binds them to a recorder and asserts the exact event
 * sequence against the contract's reference codec.
 *
 * WHY A SINK RATHER THAN A DIRECT CALL: it keeps the decoder testable
 * without a machine, and it is the seam where the Deterministic Event
 * Boundary's ordered queue (Exec-Architecture v1.4 §10, still PROPOSED)
 * will sit when that architecture is ratified - the bridge produces the
 * ordered events; who carries them to Core 0 is not this release's
 * decision (§6.3).
 */
#ifndef AM_INPUT_BRIDGE_H
#define AM_INPUT_BRIDGE_H

#include "aminds/am_packet.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include <stdint.h>
#include <stdbool.h>

/* MAKE/BREAK/STATUS events flow through this sink; RESET through the
 * other. The bridge synthesizes BREAKs for held keys on a release-all
 * and delivers them through on_event too. */
typedef void (*am_input_on_event_fn)(void *ctx, am_kbd_event_t ev);
typedef void (*am_input_on_reset_fn)(void *ctx);

/* R0471: pointing and switch traffic leaves through a THIRD SINK on this
 * same bridge - one SEQ stream, one framing path, one resync, and the
 * keyboard's two sinks untouched. A second bridge would have given the two
 * families two independent SEQ spaces over one wire, which is precisely
 * what the gap rule cannot cope with. */
typedef void (*am_input_on_pointing_fn)(void *ctx, am_pointing_event_t ev);

/* R0564 (ADR-0086 D1.4): a HOST packet leaves through a FOURTH SINK: a host
 * function code (AM_PKT_HOST_MENU), never an Ordered Input Event of the
 * guest. It is a constructor parameter like the third, for the same R0470
 * reason (see am_input_bridge_init). */
typedef void (*am_input_on_host_fn)(void *ctx, uint8_t fn);          /* R0564 */

typedef struct am_input_bridge {
    /* frame assembly */
    uint8_t  buf[AM_PKT_LEN];
    uint8_t  count;

    /* sequence tracking (contract §4) */
    uint8_t  last_seq;
    bool     have_seq;

    /* which of the 0x00..0x7F raw codes the Pi believes are held, so a
     * release-all can synthesize the exact BREAKs (contract §3) */
    uint8_t  held[16];          /* 128 bits */
    bool     present;           /* the keyboard is attached */

    /* the sinks */
    am_input_on_event_fn    on_event;
    am_input_on_reset_fn    on_reset;
    am_input_on_pointing_fn on_pointing;   /* R0471; may be NULL */
    am_input_on_host_fn     on_host;       /* R0564; may be NULL */
    void                   *ctx;

    /* counted, reported degradation (contract §6.1 / Exec §6.1) */
    uint32_t bad_sync;          /* bytes dropped while hunting for FRAME_VER */
    uint32_t bad_frame;         /* 5-byte windows that failed validation */
    uint32_t bad_version;       /* well-framed but unknown low-nibble version */
    uint32_t seq_gaps;          /* SEQ discontinuities → release-all issued */
    /*
     * R0474 - VALIDATED FRAMES ACCEPTED. Every other counter here is an
     * ERROR counter, and that is a defect this release found in its own
     * acceptance criterion: "the overrun counter stays at zero" reads
     * identically whether the link is perfect or whether nothing was ever
     * connected. R0470's third sitting spent three board sessions on
     * exactly that ambiguity. With this, zero errors against 19,000
     * packets is a result and zero errors against 0 packets is a null.
     */
    uint32_t packets;
    uint32_t host;            /* R0564: HOST packets accepted (a known function code) */
    uint32_t host_reserved;   /* R0564: HOST packets with a reserved function code: ignored */
} am_input_bridge_t;

/* on_pointing may be NULL for a caller with no pointing model (the R0422
 * smoke stage is one). It is a PARAMETER rather than a later bind call so
 * that an image cannot exist with the sink silently unbound - the R0470
 * failure mode, where kbd_input_init was dead code in every shipped
 * image and nobody noticed for three releases. on_host (R0564) may be NULL
 * likewise (the HOST packet is then counted and dropped); it is the fifth
 * parameter for the same reason, and there is no four-sink constructor. */
void am_input_bridge_init(am_input_bridge_t *b,
                          am_input_on_event_fn on_event,
                          am_input_on_reset_fn on_reset,
                          am_input_on_pointing_fn on_pointing,
                          am_input_on_host_fn on_host,
                          void *ctx);

/* Feed one received byte. Emits Ordered Input Events through the sinks
 * as complete, valid packets are recognised. */
void am_input_bridge_byte(am_input_bridge_t *b, uint8_t byte);

#endif /* AM_INPUT_BRIDGE_H */
