# R0422 — Input HAL Bridge — Implementation Specification

Authority: below the Manifest and the Release Document, above the
tests. No new ADR — implements ADR-0034 D2 and the frozen packet
contract.

## 1. The shared header (`include/aminds/am_packet.h`)

The contract §6 reference codec VERBATIM, shared by R-c (decode) and
R-d (encode) so the codebases interoperate. `am_pkt_encode`,
`am_pkt_valid`, the type enum, FRAME_VER, the STATUS args. Neither
release may fork it.

## 2. The decoder (`src/hal/am_input_bridge.c`, platform-neutral)

A streaming FSM, one byte at a time (`am_input_bridge_byte`):

- **Frame start only on FRAME_VER.** A byte received while the buffer
  is empty and not equal to `0xA1` is dropped and counted `bad_sync`
  (contract §2 — the fixed marker makes a floating line detectably
  invalid).
- **At five bytes, validate** (`am_pkt_valid`). Valid → process, clear.
  Invalid → count (`bad_version` if well-framed with a good checksum
  but low nibble ≠ 1, else `bad_frame`), then **resync**: drop `buf[0]`
  and slide to the next FRAME_VER among the remaining bytes (contract
  §4). The slide is a left-shift, written as a forward loop — the
  freestanding RPi4 environment has memset/memcpy but not memmove.
- **SEQ gap** (a validated packet whose seq ≠ last+1): release-all,
  count `seq_gaps`, then apply the packet. First packet sets the
  sequence with no gap check. `0xFF→0x00` is contiguous.
- **Held-key set** (128 bits): MAKE sets, BREAK clears; **release-all**
  synthesizes a BREAK for every held code in **ascending order**
  (deterministic, replayable) and clears the set.
- **STATUS** attached → fresh state, present; detached → release-all,
  absent. Both emit the STATUS event.

Events leave through two caller-bound sinks; RESET through its own. The
bridge holds no machine reference — it is testable in isolation.

## 3. The RPi4 driver (`src/hal/rpi4/kbd_input.c`)

Binds the sinks to the R-b model (`am_kbd_post_event`/
`am_kbd_post_reset`), drains `uart0_getc_nb` into the decoder. Confined
to `src/hal/rpi4/` (ADR-0008); never included from `src/machine/`. Adds
`uart0_rx_ready`/`uart0_getc_nb` (non-blocking RX) to the concrete
PL011 driver — within it, not an abstraction of it.

## 4. Acceptance — `tests/machine/test_input_bridge.c`

Round-trip (encode→decode) basic; all 128 codes both directions;
byte-wise resync over garbage; corrupt-frame recovery; SEQ-gap
release-all in ascending order; detach release-all + absent; SEQ wrap.
Host-only. The RPi4 UART ingest is validated on hardware by Francesco.
