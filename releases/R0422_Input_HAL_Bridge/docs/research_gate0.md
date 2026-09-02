# R0422 (R-c) — Gate 0 record — the Pi input HAL bridge

**Date:** 2026-09-02. **Ground truth: the frozen packet contract**
(`specs/packet_contract_rp2040_pi.md`) plus ADR-0034 D2. **No AHRM
sweep, and that is correct, not a shortcut:** the packet framing is
**our own invention, explicitly not Amiga ground truth** (the contract
says so in its own header — "the framing is our own invention... so it
can be frozen now and is not itself a [G0] item"). There is therefore
no primary-source hardware behaviour to confirm; the contract IS the
specification, and it is pinned and round-trip host-tested outright.

## What R-c consumes, and from where

| Source | What R-c takes |
|---|---|
| Packet contract §2 | the 5-byte frame; FRAME_VER `0xA1` as the resync anchor |
| §3 | the packet→Ordered-Input-Event mapping (MAKE/BREAK/RESET/STATUS), and that STATUS-attached is the RP2040's first packet |
| §4 | the recovery rules: bad CHK/FRAME_VER → drop one byte, hunt for `0xA1`; unknown version → ignore, log; SEQ gap → release-all |
| §5 | what is NOT carried: Amiga special codes (model-generated), Caps Lock as a concept, timing |
| §6 | the reference codec, shared VERBATIM as `include/aminds/am_packet.h` |
| ADR-0034 D2 | the path — HAL → Ordered Input Event → boundary → CIA-A model; the invariant "No physical input driver directly changes CIA state" |

## The one architectural judgement, made and bounded

The Deterministic Event Boundary's ordered multi-core queue
(Exec-Architecture v1.4 §10, Core 3 producer → Core 0 consumer) is
still **PROPOSED**, not ratified. R-c does **not** build it (§6.3 —
core architecture and HAL boundaries are never modified unilaterally).
R-c produces the Ordered Input Events and delivers them into the R-b
model directly (correct for single-core bring-up); the two sinks
(`am_input_on_event_fn`, `am_input_on_reset_fn`) are the seam that
queue slots into when it is ratified. This is recorded so the boundary
release inherits a producing point, not a rebuild.

## What is host-verifiable, and what is the hand-off

Everything except the physical UART ingest. The decoder, the resync,
the SEQ-gap release-all, the detach release-all, the mapping — all
proven by `tests/machine/test_input_bridge.c` against the contract's
own `am_pkt_encode`. The RPi4 platform driver (`kbd_input.c`) is a thin
loop over `uart0_getc_nb`; **the on-hardware check that uart0 delivers
the RP2040's bytes is Francesco's**, on the board
(`host/validation_report.md`).
