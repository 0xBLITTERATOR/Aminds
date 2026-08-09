# Technical Specification — NOT.L Semantics
Release: R0006_CPU_Register_Direct_Instructions

## Objective
Define NOT.L's documented MC68000 behavior — the ground truth this
Release validates against, per Manifest Sec 4.3.1/20.2.

## Encoding

`0100 0110 10 000 rrr` — bits 15-8 fixed at `0100 0110` (`0x46`), bits
7-6 size (`10`=long, only size implemented), bits 5-3 mode (`000`=Dn
direct, only mode implemented), bits 2-0 register.

**Confidence note**: same posture as `clr_semantics.md` — CCR effect
web-cross-checked this session; exact bit encoding is high-confidence
established knowledge, internally cross-checked via the same
byte→word→long progression applied to NOT's own prefix byte
(`NOT.B`=`0x4600`, `NOT.W`=`0x4640`, `NOT.L`=`0x4680`), not
independently re-fetched from a single primary source this session.
An earlier draft of this value during planning incorrectly computed
`0x46C0` (which would imply an invalid `ss=11` size field) — caught
and corrected via this same cross-check before implementation.

## Documented effect

Bitwise-complements every bit of the destination data register
(`Dn = ~Dn`), in place.

## Condition codes

- **N** — set if the complemented result's bit 31 is set, clear
  otherwise (data-dependent, unlike CLR.L).
- **Z** — set if the complemented result is exactly 0, clear otherwise.
- **V** — always cleared.
- **C** — always cleared.
- **X** — not affected.

## No extension words

`pc` advances by exactly 2.

## What this Release does not implement

`.B`/`.W` size variants (see `register_only_l_only_scope.md`) and any
memory-destination form (Dn-direct only, same restriction as CLR.L —
NOT does not have CLR's memory-destination phantom-read nuance
specifically, but sharing the Dn-only restriction keeps this Release's
scope uniform across both instructions).
