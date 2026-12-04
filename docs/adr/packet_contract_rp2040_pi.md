# Interface Contract — RP2040 → Pi keyboard event packet (Solution B, v1)

*Companion to ADR-0034 D4. DRAFT / pre-Gate-0 for the codes it references,
but the **framing is our own invention**, not Amiga ground truth — so it can be
frozen now and is not itself a [G0] item. Frozen for real at R-d; R-c consumes
it.*

This is the one new architectural surface Solution B introduces: the boundary
between the two codebases (RP2040 firmware, Pi HAL). Freezing it lets the two
evolve independently. It carries **what a key did** — never keyboard-internal
decisions and never Amiga keyboard special codes (those are model-generated;
ADR-0034 D2).

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 Amends row "title and preamble"; words W1) The title's '(Solution B, v1)' and the preamble's 'the boundary between the two codebases (RP2040 firmware, Pi HAL)' name the contract that binds BOTH producers of the packet - the RP2040 firmware (B) and the Pi's virtual keyboard MCU on core 3 (D) - and the one consumer, the Pi's bridge (ADR-0034 A2.2 (4)). The frame, its fields and its codes are unchanged." W2 (packet contract section 1, 'Link layer'; amendment): "A THIRD LINK, for variant-D images (ADR-0093 D3). 'Baseline: UART' and 'SPI' describe the links of producer B. An image whose producer is the Pi's virtual keyboard MCU (build option AMINDS_USB_KBD) carries the same 5-byte frames, byte for byte, over an IN-MEMORY WIRE: a single-producer single-consumer byte ring in the shared cells, core 3 writing whole frames and core 0 draining them into the same bridge; one input source per image. 'No flow-control is needed' is the UART's rationale; on the wire the consumer's index (kbr.rd) is FLOW CONTROL for the producer (a keyboard pipe is armed only when a worst-case report fits). It is NOT the 'reverse channel' reserved above, which stays reserved and unused: under D a keyboard LED is a USB request issued by core 3 from its own state, and nothing travels from core 0 to the producer but the consumer's index." W3 (packet contract section 3, the last paragraph; amendment): "'The RP2040 sends STATUS attached as its first packet on link bring-up' and 'the RP2040 owns the lock' read, for a variant-D image: the virtual keyboard MCU sends STATUS attached once, at the FIRST KEYBOARD MOUNT (not at link bring-up: with no keyboard no frame is produced and the Pi's keyboard stays absent); STATUS detached at the LAST keyboard unmount, at a keyboard pipe's disarm and, best effort (a frame is published only if the ring has room), when the USB worker dies; and the virtual keyboard MCU owns the lock: the lock moves on core 3 and the LED follows it. The semantics of STATUS, of release-all and of the SEQ-gap rule are unchanged." W4 (packet contract section 6, the comment '// RP2040 side: fill a 5-byte frame'; annotation of a comment): "'// RP2040 side: fill a 5-byte frame' reads '// producer side: fill a 5-byte frame': the producer's glue is the RP2040's main.c or the Pi's usb_kbd.c, through am_packetizer. am_pkt_encode and the code are not changed." W5 (ADR-0034 D4, ':279' 'over UART (baseline) or SPI'; annotation): "'over UART (baseline) or SPI' names the link of producer B; the link of a variant-D image is the in-memory wire of ADR-0093 D3. Nothing else of D4 changes." W6 (ADR-0068 A1.D3, ':876'; ONE DATED LINE, no edit of the text): "In an image built with the virtual wire the drain that feeds the bridge reads the wire's cells (kbd_input_poll's wire body); the dispatch described here (the take loop, port_key / port_reset / port_pointing) is unchanged." W7 (ADR-0068 D4, ':277'; annotation): "In an image built with the virtual wire the decode's source is the wire's cells (ADR-0093 D12); the bridge, the sinks and the queue are unchanged.

---

## 1. Link layer

- **Baseline: UART, unidirectional RP2040 TX → Pi RX, 115200 8N1.**
  Rationale: even fast human typing is a few tens of events/second; at 5 bytes
  per event that is well under 1% of a 115200 line, so there is enormous
  headroom and no flow-control is needed. A reverse channel (e.g. a future
  keyboard-LED write) is **reserved, out of scope for v1**.
- **SPI is an admitted alternative**, deferred to R-d and chosen by measurement
  (§13 discipline) — it changes only the link layer, not the packet below.
- The link is a short, reliable on-board trace. The error handling in §4 is
  belt-and-suspenders, not a design load.

> **[Amended by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D3; words W2) A THIRD LINK, for variant-D images (ADR-0093 D3). 'Baseline: UART' and 'SPI' describe the links of producer B. An image whose producer is the Pi's virtual keyboard MCU (build option AMINDS_USB_KBD) carries the same 5-byte frames, byte for byte, over an IN-MEMORY WIRE: a single-producer single-consumer byte ring in the shared cells, core 3 writing whole frames and core 0 draining them into the same bridge; one input source per image. 'No flow-control is needed' is the UART's rationale; on the wire the consumer's index (kbr.rd) is FLOW CONTROL for the producer (a keyboard pipe is armed only when a worst-case report fits). It is NOT the 'reverse channel' reserved above, which stays reserved and unused: under D a keyboard LED is a USB request issued by core 3 from its own state, and nothing travels from core 0 to the producer but the consumer's index." W3 (packet contract section 3, the last paragraph; amendment): "'The RP2040 sends STATUS attached as its first packet on link bring-up' and 'the RP2040 owns the lock' read, for a variant-D image: the virtual keyboard MCU sends STATUS attached once, at the FIRST KEYBOARD MOUNT (not at link bring-up: with no keyboard no frame is produced and the Pi's keyboard stays absent); STATUS detached at the LAST keyboard unmount, at a keyboard pipe's disarm and, best effort (a frame is published only if the ring has room), when the USB worker dies; and the virtual keyboard MCU owns the lock: the lock moves on core 3 and the LED follows it. The semantics of STATUS, of release-all and of the SEQ-gap rule are unchanged." W4 (packet contract section 6, the comment '// RP2040 side: fill a 5-byte frame'; annotation of a comment): "'// RP2040 side: fill a 5-byte frame' reads '// producer side: fill a 5-byte frame': the producer's glue is the RP2040's main.c or the Pi's usb_kbd.c, through am_packetizer. am_pkt_encode and the code are not changed." W5 (ADR-0034 D4, ':279' 'over UART (baseline) or SPI'; annotation): "'over UART (baseline) or SPI' names the link of producer B; the link of a variant-D image is the in-memory wire of ADR-0093 D3. Nothing else of D4 changes." W6 (ADR-0068 A1.D3, ':876'; ONE DATED LINE, no edit of the text): "In an image built with the virtual wire the drain that feeds the bridge reads the wire's cells (kbd_input_poll's wire body); the dispatch described here (the take loop, port_key / port_reset / port_pointing) is unchanged." W7 (ADR-0068 D4, ':277'; annotation): "In an image built with the virtual wire the decode's source is the wire's cells (ADR-0093 D12); the bridge, the sinks and the queue are unchanged.

---

## 2. Packet — fixed 5 bytes, no inter-byte gaps assumed

| Byte | Name       | Value |
|------|------------|-------|
| 0 | `FRAME_VER` | `0xA1` — high nibble `0xA` = frame marker, low nibble `0x1` = protocol version. A fixed non-zero marker makes a silent/floating line (`0x00`/`0xFF` runs) detectably invalid and gives a resync anchor. |
| 1 | `SEQ`       | `0x00..0xFF`, increments per packet, wraps. Gap detection only. |
| 2 | `TYPE`      | `0x01`=MAKE, `0x02`=BREAK, `0x03`=RESET, `0x04`=STATUS; **R0471 adds** `0x05`=PTR_DX, `0x06`=PTR_DY, `0x07`=PTR_BTN, `0x08`=SW_STATE, `0x09`=DEV_STATUS. (`0x00` is never a valid type, so an all-zero frame is rejected.) **R0564 adds** `0x0A`=HOST. |
| 3 | `ARG`       | MAKE/BREAK → **Amiga raw key code** `0x00..0x7F` (keymap already applied on the RP2040, ADR-0034 D5) — never a HID usage. RESET → `0x00`. STATUS → `0x01` attached, `0x00` detached. **PTR_DX/PTR_DY → int8 two's complement displacement in AMIGA COUNTS** (200/inch; the CPI conversion runs on the RP2040, beside the keymap, and the payload saturates at ±127 rather than wrapping). **PTR_BTN →** bit0 left, bit1 right, bit2 middle, 1 = pressed, bits 3-7 reserved. **SW_STATE →** bit0 forward, bit1 back, bit2 left, bit3 right, bit4 button 1, bit5 button 2, 1 = closed, bits 6-7 reserved. **DEV_STATUS →** bit0 1 = attached, bit1 0 = pointing / 1 = switch, bits 2-7 reserved. Reserved bits are IGNORED on receipt. **HOST → host function code**: `0x10` = MENU (the F12 key). Every other value is RESERVED and ignored on receipt (counted); `0x00..0x0F` are never assigned, `0x11..0x7F` are for later functions, bit 7 is reserved. ARG is never a HID usage. |
| 4 | `CHK`       | `FRAME_VER ^ SEQ ^ TYPE ^ ARG`. |

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The HOST row** (ADR-0086 D1.2, D1.7; Amends row 6): `TYPE` gains `0x0A`=HOST; for HOST, `ARG` is a host function code, MENU = `0x10`; codes `0x00..0x0F` are never assigned. The table text is edited at R0564's Gate 3.

> **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (ADR-0034 A2.2 (5); A2.8 row 9) In the ARG row, "keymap already applied on the RP2040" and "the CPI conversion runs on the RP2040, beside the keymap" read **in the virtual keyboard MCU** (the portable units of `src/hal/usbhid/`; the RP2040 is its only producer until P4). §1, §3 and §6 are not annotated here (A2.4, P4).

> **[Amended by ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.1, A3.2, A3.4, A3.8; SPEC TP-4.1, TP-4.2, TP-4.7; A3 Amends row "packet contract section 2, the ARG row") SW_STATE: ARG bit 6 is ASSIGNED, 1 = player 2's word (bits 0-5 as before, `AM_PKT_SW_P2` 0x40); bit 7 stays reserved. DEV_STATUS: bit 3 is ASSIGNED: with bit 1 set, bit 3 set is player 2's switch (`AM_PKT_DEV_P2` 0x08: 0x0B attached, 0x0A detached), bit 3 clear player 1's (0x02, 0x03 and the refused 0x06, as before); with bit 1 clear bit 3 is ignored; bits 2 and 4-7 stay reserved and ignored (0x0E and 0x0F read as 0x0A and 0x0B). Only the virtual MCU of an image built with AM_CORES_USB_PAD2 produces the two bits; the RP2040's firmware emits neither (T-FWBITS). The two bits are no longer "IGNORED on receipt": an older consumer (R0577's) would read a bit-6 word as player 1's and 0x0A as player 1's detach; no image pairs that consumer with this producer (A3.4). No new type (A3.3). The text above is not removed.

---

## 3. Semantics (how the Pi maps each packet to an Ordered Input Event)

- **MAKE(code)** → `am_kbd_post_event({AM_KBD_EV_MAKE, code})`.
- **BREAK(code)** → `am_kbd_post_event({AM_KBD_EV_BREAK, code})`.
- **RESET** → `am_kbd_post_reset()` (the `/KBRST` request; ADR-0034 D3.6).
- **STATUS detached** → release-all (synthesize BREAKs for every key the Pi
  believes is held) and mark the keyboard absent; **attached** → mark present,
  fresh state. Detach recovery is what keeps the Amiga from latching a phantom
  key when the USB keyboard is unplugged.

- **PTR_DX(d) / PTR_DY(d)** → the pointing model accumulates `d` Amiga counts
  and expands them into quadrature phase steps at the next field tick.
- **PTR_BTN(b) / SW_STATE(b)** → the pointing model presents the button and
  switch state on its three surfaces (CIA-A PA6/PA7, the two pot pins, the four
  direction pins).
- **DEV_STATUS(a)** → attach/detach of a CONTROLLER-PORT device, scoped to those
  devices alone: the keyboard's own presence still travels as STATUS above. The
  attached flag gates nothing (a lost attach costs no input); a detach clears
  that device class's held buttons so an unplugged mouse cannot strand one.
- **HOST(fn)** → the Pi's host-function sink (the disk menu), never an Ordered Input Event of the guest. It touches no held key, no keyboard presence and no recovery state. The SEQ-gap rule before it is unchanged (a gap before a HOST packet still releases the keys).

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **HOST(fn)** (ADR-0086 D1.4, D2; Amends row 6) → the board's disk menu (MENU toggles it), **never an Ordered Input Event of the guest**. A NULL host sink drops the packet. The text is edited at R0564's Gate 3.

**No packet type carries motion timing or a phase.** The link says what a device
did, never when, and never in the machine's own units — the same rule that keeps
the Amiga keyboard's special codes off the wire.

The RP2040 sends **STATUS attached** as its first packet on link bring-up. Caps
Lock is transmitted as ordinary MAKE/BREAK of code `0x62` (the RP2040 owns the
lock; ADR-0034 D3.5).

> **[Amended by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D1 item 3, D11; words W3) 'The RP2040 sends STATUS attached as its first packet on link bring-up' and 'the RP2040 owns the lock' read, for a variant-D image: the virtual keyboard MCU sends STATUS attached once, at the FIRST KEYBOARD MOUNT (not at link bring-up: with no keyboard no frame is produced and the Pi's keyboard stays absent); STATUS detached at the LAST keyboard unmount, at a keyboard pipe's disarm and, best effort (a frame is published only if the ring has room), when the USB worker dies; and the virtual keyboard MCU owns the lock: the lock moves on core 3 and the LED follows it. The semantics of STATUS, of release-all and of the SEQ-gap rule are unchanged." W4 (packet contract section 6, the comment '// RP2040 side: fill a 5-byte frame'; annotation of a comment): "'// RP2040 side: fill a 5-byte frame' reads '// producer side: fill a 5-byte frame': the producer's glue is the RP2040's main.c or the Pi's usb_kbd.c, through am_packetizer. am_pkt_encode and the code are not changed." W5 (ADR-0034 D4, ':279' 'over UART (baseline) or SPI'; annotation): "'over UART (baseline) or SPI' names the link of producer B; the link of a variant-D image is the in-memory wire of ADR-0093 D3. Nothing else of D4 changes." W6 (ADR-0068 A1.D3, ':876'; ONE DATED LINE, no edit of the text): "In an image built with the virtual wire the drain that feeds the bridge reads the wire's cells (kbd_input_poll's wire body); the dispatch described here (the take loop, port_key / port_reset / port_pointing) is unchanged." W7 (ADR-0068 D4, ':277'; annotation): "In an image built with the virtual wire the decode's source is the wire's cells (ADR-0093 D12); the bridge, the sinks and the queue are unchanged.

> **[Amended by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29.]** (ADR-0093 A1.5; words W9) DEV_STATUS, for a variant-D image: the virtual MCU sends DEV_STATUS attached (ARG 0x01) at the FIRST MOUSE MOUNT, again once a second while a mouse is mounted, and detached (ARG 0x00) at the last mouse unmount, at a mouse pipe's disarm and, best effort, when the USB worker dies; it sends DEV_STATUS 0x03 at the first mount of the switch device and 0x02 at its last unmount, a disarm or, best effort, the worker's death, and 0x06 (switch, refused: reserved bit 2, ignored on receipt) once for a refused switch device. The semantics of DEV_STATUS, of the SEQ-gap rule and of the reserved bits are unchanged.

> **[Annotated by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01.]** (ADR-0093 A2.1, A2.2; Amends row "packet contract section 3") NOT changed: DEV_STATUS and SW_STATE keep their semantics. Under a variant-D image built with AMINDS_USB_PAD several pads share the one switch device and its one SW_STATE word, which carries the bitwise OR of the mounted pads' words (DEV_STATUS 0x03 at the first pad's mount, 0x02 at the last pad's unmount); two players are not served (R-USB-TWOPLAYER).

> **[Amended by ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.1, A3.2, A3.5, A3.6; SPEC TP-5.1-5.11; A3 Amends row "packet contract section 3") In an image built with AM_CORES_USB_PAD2: SW_STATE(b) with bit 6 set stores player 2's word (b & 0x3F), presented on the FIRST port while player 2 owns it; DEV_STATUS 0x0B makes player 2 the owner of the first port, a joystick presented there instead of the pointing device (idempotent); 0x0A clears player 2's word, presents one release field (all open) and returns the port to the pointing device. The pointing device's attach EDGE (0x01 after 0x00, not its repeat) also releases the port to it. Player 2's presence is the ONE attached flag that gates (A1.2 (13)'s note): a port cannot have two presenters. A producer treats its view of player 2 as unknown until it has sent the frame that settles it, and resends (A3.6). Without AM_CORES_USB_PAD2 (and on the RP2040 path), as written. The text above is not removed.

---

## 4. Integrity and recovery (reliable link ⇒ rare, but specified)

- **Bad `CHK` or bad `FRAME_VER`** → drop one byte, hunt forward for the next
  `0xA1`, resync on the next good checksum. Count it (§6.1 counters).
- **Unknown version** (low nibble ≠ `0x1`) → ignore the packet, log; do not
  guess a layout.
- **`SEQ` gap** → a packet was lost. Because a lost BREAK would strand a key
  down, the Pi issues **release-all** on any gap and logs it — a documented,
  conservative recovery (a missed MAKE simply never registers; a missed BREAK
  can no longer strand a key).
- **A type above the receiving image's bound** → fails validation: a bad frame, the resync of the first row, and the SEQ it consumed shows as a gap at the next good packet, i.e. a release-all. So a new type's ARG, and any later HOST code, must satisfy (ADR-0086 D1.2): on an image whose valid types are `0x01..V`, a frame of type T and ARG A needs A not in `0x01..V`, ((T xor A) + 1) mod 256 not in `0x01..V`, and T ≠ `0xA1`, and the old-bridge probe is re-run for it. A reserved HOST code is ignored and counted.

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **A row for an unknown type** (ADR-0086 D1.2, D1.7; Amends row 6a): a type above the receiving image's bound fails validation - a bad frame, the resync of the first row, then a SEQ gap at the next packet, so a release-all. **A new type's or a new HOST code's ARG must not make that resync complete a valid frame:** in an aligned stream an old bridge with valid types `0x01..V` can phantom only if ARG is in `0x01..V`, or ((TYPE ^ ARG) + 1) mod 256 is in `0x01..V`, or TYPE = `0xA1` (ADR-0086 Context 6). The text is edited at R0564's Gate 3.

> **[Annotated by ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.3, A3.9; SPEC TP-4.3, TP-4.5; A3 Amends row "packet contract section 4, the unknown-type row") No new type: player 2 travels in two bits of existing types; the frame, the checksum, the SEQ rule and am_pkt_valid's bound (0x0A) are unchanged, so this row has no new subject. The text above is not removed.

---

## 5. What this contract deliberately does NOT carry

- **Amiga keyboard special codes** `$FD/$FE/$F9/$FA/$78` — generated inside the
  CIA-A model (ADR-0034 D2), never transported.
- **Caps Lock lock state / LED** as a concept — it rides as plain MAKE/BREAK.
- **Timing** — no timestamps; the Deterministic Event Boundary and the CIA-A
  model own all timing. The packet says *what*, never *when*.
- **A host key** (F12) never reaches the guest: it travels as HOST, not as MAKE or BREAK.

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **A host key never reaches the guest** (ADR-0086 D1, Amends row 6): HOST carries a host function, not a key. The text is edited at R0564's Gate 3.

---

## 6. Reference codec (our contract, host-testable, [G0]-free)

Because the framing is ours, it can be pinned and round-trip tested outright
(unlike the Amiga wire encoding). Suggested shared header for R-c/R-d:

```c
enum { AM_PKT_MAKE=0x01, AM_PKT_BREAK=0x02, AM_PKT_RESET=0x03, AM_PKT_STATUS=0x04,
       AM_PKT_PTR_DX=0x05, AM_PKT_PTR_DY=0x06, AM_PKT_PTR_BTN=0x07,
       AM_PKT_SW_STATE=0x08, AM_PKT_DEV_STATUS=0x09,     // R0471
       AM_PKT_HOST=0x0A };                               // R0564
#define AM_PKT_HOST_MENU 0x10u                           // R0564
#define AM_PKT_FRAME_VER 0xA1u
#define AM_PKT_LEN 5

// RP2040 side: fill a 5-byte frame. seq is the caller's running counter.
static inline void am_pkt_encode(uint8_t out[AM_PKT_LEN],
                                 uint8_t seq, uint8_t type, uint8_t arg) {
    out[0]=AM_PKT_FRAME_VER; out[1]=seq; out[2]=type; out[3]=arg;
    out[4]=(uint8_t)(out[0]^out[1]^out[2]^out[3]);
}
// Pi side: validate a candidate 5-byte frame. Returns true if well-formed.
static inline bool am_pkt_valid(const uint8_t f[AM_PKT_LEN]) {
    return f[0]==AM_PKT_FRAME_VER &&
           (uint8_t)(f[0]^f[1]^f[2]^f[3])==f[4] &&
           f[2]>=AM_PKT_MAKE && f[2]<=AM_PKT_HOST;   // R0564
}
```

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D1; words W4; an annotation of the comment in the header above) '// RP2040 side: fill a 5-byte frame' reads '// producer side: fill a 5-byte frame': the producer's glue is the RP2040's main.c or the Pi's usb_kbd.c, through am_packetizer. am_pkt_encode and the code are not changed." W5 (ADR-0034 D4, ':279' 'over UART (baseline) or SPI'; annotation): "'over UART (baseline) or SPI' names the link of producer B; the link of a variant-D image is the in-memory wire of ADR-0093 D3. Nothing else of D4 changes." W6 (ADR-0068 A1.D3, ':876'; ONE DATED LINE, no edit of the text): "In an image built with the virtual wire the drain that feeds the bridge reads the wire's cells (kbd_input_poll's wire body); the dispatch described here (the take loop, port_key / port_reset / port_pointing) is unchanged." W7 (ADR-0068 D4, ':277'; annotation): "In an image built with the virtual wire the decode's source is the wire's cells (ADR-0093 D12); the bridge, the sinks and the queue are unchanged.

R-c and R-d must share exactly this header and a round-trip host test
(`encode` then byte-wise resync+`valid`+decode), the same pass/fail discipline
as the other oracles.

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The codec copy gains HOST** (ADR-0086 D1.7, Amends row 6): `AM_PKT_HOST=0x0A` in the enum, the bound `f[2]<=AM_PKT_HOST`, and `AM_PKT_HOST_MENU 0x10u`. "Share exactly this header" stands. The text is edited at R0564's Gate 3; the frozen releases' `specs/` copies are not edited (A1.1's rule).

**Where the normative spelling lives (R0471).** `include/aminds/am_packet.h` is
the one copy that binds; this document tracks it. The codec is also spelled in
**three frozen release `specs/` copies** — R0419, R0422 and R0424 — which are
**historical and stay byte-identical**: §10.1 and §36.2 forbid rewriting a frozen
release, and "align every copy" was rejected at this amendment's second blind
Gate 2 for exactly that reason. A reader comparing them should expect the frozen
three to show the four-type set as it stood when each was frozen.

---

## Feeding the Aminds Claude agent with this contract

Land this file where **both** releases that use it will auto-see it: as an
ADR-0034 companion under `docs/adr/` (or copied into each of R-c's and R-d's
`specs/`). Then in the R-c and R-d briefs, the agent's instruction is "implement
the decoder/encoder **against this frozen contract**, share the header verbatim,
and prove it with the round-trip host test" — never "design a link protocol".
The contract is an **input** the agent consumes, not a decision it makes; that
is what keeps the two codebases interoperable across independent releases.
