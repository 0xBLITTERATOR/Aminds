# Spec — Virtual CIA-A Keyboard-Receive Model (Solution B)

*Executable specification accompanying ADR-0034. Maps to R-a (R0419) and
R-b (R0420, this release); neither is frozen yet.*

> **ANNOTATED IN PLACE, 2026-08-29 — this document was written PRE-GATE-0 and
> three of its statements have since been settled or superseded.** It is kept
> because §1, §3 and §5 are still right and §5's mapping is what R0420
> implements (§2's FSM list needed one state added — see correction 4); it is annotated because §11.1 ranks Approved Specifications
> above the acceptance tests, so a stale spec is a hazard rather than a
> curiosity. Where this document and ratified ADR-0034 disagree, **the ADR
> wins**.
>
> 1. **§4's "[G0] knob is provisional" is SETTLED.** R0419's Gate 0 confirmed
>    `am_kbd_wire_encode` UNCHANGED (finding F-KB2): rotation transcribed from
>    node0173's transmitted order 6-5-4-3-2-1-0-7, MSB-first framing from
>    node0140, polarity derived from node0173's active-low KDAT plus node0197's
>    KDAT→SP wiring — and corroborated by DiagROM's independent `~ror(SDR,1)`.
>    node0174 then supplied the manual's OWN worked example ($35 → 01101010).
>    The oracle now asserts the ABSOLUTE values, not just the round trip.
> 2. **§2's "or a special code as-is" is NARROWED, not superseded.**
>    *(Corrected at R0420's Gate 2: revision 1 of this annotation marked the
>    whole sentence SUPERSEDED, which was over-broad in the hazardous
>    direction — the sentence is still load-bearing and the model still does
>    exactly what it says.)* `queue_powerup` pushes `$FD`/`$FE` as-is,
>    `fifo_push_front` pushes `$F9` as-is, and `try_present` presents `$FA`
>    as-is, all through the same rotation (node017B, F-KB5). What actually
>    changes is narrower: **strike `0x78` from §2's list** — D3.6 refuses to
>    model it for the A500 — and note that the `AM_KBD_EV_SPECIAL` *event
>    kind* (which §2's sentence does not describe) was removed at R0419's Gate
>    2 as a transport contradicting ratified D2.
> 2b. **§3 row 7 is INCOMPLETE, and this is where R0420 rev 1's worst defect
>    came from.** "Power-up stream `$FD … $FE` (empty at cold start)" omits
>    node0177's mandatory pre-transmission synchronization phase: the keyboard
>    "must not transmit anything until it has achieved synchronization with the
>    computer". Building to this row as written produced a model that presented
>    `$FD` at t=0 and deadlocked permanently on any guest slower than 143 ms.
>    **ADR-0034 D9.4 (ratified 2026-08-29) now carries the phase**; row 7 is
>    read as "sync, THEN `$FD` … `$FE`".
> 3. **§3 row 8's A500 `/KBRST` [G0] does NOT close, and will not here.**
>    The AHRM documents no A500 reset path at all: node0178 restricts Reset
>    Warning to "some A1000 and A2000 keyboards" and node0179 says Hard Reset is
>    "Valid for all keyboards except the Amiga 500" (F-KB10). RESET stays an
>    out-of-band event asserting a line, which is the shape that survives the
>    gap. Owner: Francesco.
>
>  4. **§2's FSM list was INCOMPLETE.** ADR-0034 D9.4 (ratified) adds
>     `AM_KBD_SYNC`: after power-on or restart the keyboard transmits nothing
>     until the guest has acknowledged once. Building to the three-state list
>     produced a model that deadlocked the keyboard permanently on any boot
>     slower than 143 ms. The list above is corrected in place.
>
> Two further Gate-0 results this document could not have: the type-ahead buffer
> is **ten** keycodes (node0198), not the 16 the header carried; and §4's last
> bullet — the handshake↔next-byte interaction — is CLOSED, by node0198's "The
> keyboard waits for a handshake signal from the system before transmitting any
> more keystrokes".

This document plus the host-buildable oracle kit (`am_kbd_model.h`,
`test_am_kbd_model.c`, and the retired reference preserved as
`am_kbd_model_ref.as_supplied.c`) are the artifact ADR-0034 D3/D6
call for: the guest-observable contract of the keyboard, and the host oracle
that decides pass/fail without hardware.

---

## 1. What this model is (and is not)

It is the **serial-receive seam on CIA-A** — the keyboard as the *guest*
(Kickstart/AmigaOS) observes it: the byte in SDR, the SP interrupt, the
handshake flow-control, the power-up / lost-sync / overflow special stream, and
the `/KBRST` line. It is **transport-agnostic**: nothing in it samples
KCLK/KDAT. That is the whole point of Solution B — indistinguishability lives
here, below which the transport is invisible (and is re-quantized at the
Deterministic Event Boundary regardless), so the model is fed **Ordered Input
Events**, not a bit stream.

It deliberately does **not** contain: the HID→Amiga keymap (RP2040 side, reuse
`am_keymap.*`); the physical wire (unmodelled, per the ADR accuracy note); and —
a **placement refinement of ADR-0034 D3.5/D3.6 to fold back** — Caps Lock
locking and the Ctrl-Amiga-Amiga combo detection, which belong on the RP2040
(historically the keyboard MCU owns both). This model simply transmits the
codes it is handed and receives a **distinct RESET event**; Caps Lock arrives as
ordinary make/break of `0x62` with the lock state in the up/down flag.

---

## 2. State (the model struct)

A small ring FIFO of **logical bytes** awaiting transmission, plus the
transmit/handshake state machine (`IDLE`, `WAIT_HS`, `SYNC`, `RESYNC`), a virtual clock
(`now_us`/`present_us` — host-testable time, no wall clock), the in-flight byte,
the guest-visible `current_sdr`/`sp_pending`, a held byte for lost-sync resend,
an overflow-owed flag, and the `/KBRST` line. Full layout in `am_kbd_model.h`.

A **logical byte** is: an Amiga raw key code `0x00..0x7F` for a make; the same
`| 0x80` for a break; or a special code (`0xF9/0xFA/0xFD/0xFE` — `0x78` struck: D3.6 refuses it for the A500) as-is. The
value the guest sees in SDR is `am_kbd_wire_encode(logical)`.

---

## 3. Guest-observable behaviours (the contract) → oracle traceability

| # | Behaviour (ADR-0034 D3) | Oracle scenario | [G0]? |
|---|---|---|---|
| 1 | **SDR value** = a real CIA's shifted-in byte: transmission-order rotation + active-low inversion; the guest recovers via its own de-rotate/complement | S8 (round-trip, make/break, injectivity) | **yes** — the exact transform |
| 2 | **SP interrupt** raised per presented byte | S1, S3 | timing: yes |
| 3 | **Handshake flow-control**: no next byte until the current is acknowledged | S3/S4 | — |
| 4 | **Multi-key serialization**: simultaneous keys leave one-per-handshake, in order | S3 | — |
| 5 | **Lost-sync recovery**: no handshake within 143 ms → on the late handshake, `$F9` then the retransmit | S5 | 143 ms + $F9: yes |
| 6 | **Buffer overflow** → `$FA`; the overflowing event is dropped | S6 | drop-policy: yes |
| 7 | **Power-up stream** `$FD … $FE` (empty at cold start) | S0 | codes: yes |
| 8 | **Reset**: `/KBRST` asserted out-of-band (not an SDR byte); after the machine resets, the power-up stream replays | S7 | A500 `/KBRST` path: yes |

Every `[G0]` row is an assertion whose **structure** the oracle already checks
and whose **absolute value** waits on the Gate 0 primary-source record. The one
ground-truth knob for SDR (row 1) is isolated in `am_kbd_wire_encode/decode` in
the header: Gate 0 corrects exactly that pair and every SDR assertion follows.

---

## 4. The single [G0] knob and the open Gate-0 questions

`am_kbd_wire_encode/decode` are **provisional**, taken from the supplied
proposal's `am_encode_byte` (rotation) plus the KDAT active-low inversion the
proposal handled physically. They are defined as mutual inverses so the oracle
tests the **round trip**, not an unverified absolute. Gate 0 must fetch and
confirm, from the **Authorized Technical Ground Truth**:

- **AHRM App. G (keyboard):** exact SDR transform (rotation + polarity), SP
  timing, handshake sequence and the 143 ms limit, the special codes, whether
  the special/power-up codes travel through the same rotation, and the
  **A500-specific reset** (`/KBRST`) — the proposal itself flags that the
  keep-KCLK-low path is *not* the A500's.
- **AHRM App. F (CIA leaves the model already names):** `node013E` (serial line
  in input mode), `node0140` (SDR-out→CNT loop), `node0142` (ICR/SP),
  `node0147/0149` (CRA/CRB, SPMODE), `node0141` (CNT/SP open-drain).
- The overflow trigger condition and the exact interaction between the guest's
  handshake (the SPMODE toggle) and the model's readiness to present the next
  byte.

---

## 5. How this maps onto the real releases

- **R-a — CIA-A serial shift.** Implements the SDR/CNT/SP mechanics in
  `am_cia.c` (discharging ADR-0022's deferred "SDR shifting"). The abstract
  outputs here — `am_kbd_sp_pending` ↔ ICR bit 3; `am_kbd_read_sdr` ↔ the SDR
  register read; `am_kbd_guest_handshake` ↔ the guest's CRA SPMODE toggle;
  `am_kbd_model_tick` ↔ the machine time feed — become the real CIA register
  semantics (ICR read clears SP, etc.).
- **R-b — keyboard receive model.** Implements the FIFO + state machine +
  special stream behind the event boundary, fed by Ordered Input Events.
  *(Updated at Gate 2 attempt 3: the reference was RETIRED — it predates
  three ratified D9 clauses and had become a mirror. The real model's
  acceptance is the oracle plus the CIA-bound integration suite. The
  reference survives as-supplied beside this spec, as history.)*

---

## 6. Build & run (no Pico SDK, no Pi SDK)

```
cc -std=c11 -Wall -Wextra test_am_kbd_model.c am_kbd_model_ref.as_supplied.c -o am_kbd_model_test
./am_kbd_model_test
```

Clean under `-Wall -Wextra`; prints `All keyboard-model oracle tests passed.`
The keymap oracle from the supplied proposal (`test_am_keymap.c`) stays as the
RP2040-side test; this oracle is the CIA-side complement.
