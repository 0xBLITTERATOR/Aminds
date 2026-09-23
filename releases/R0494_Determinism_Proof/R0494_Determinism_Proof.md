# R0494 — DTP Research Release H: the determinism and synchronisation proof

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter H), after
R0493 froze. Research only: no `src/` change, no ADR touched, no board
step. Owner: the DTP track.

## Objective (brief §12, §13, §17 H)

Challenge G's two supported Class D candidates — the blitter's per-slot
work across cores under compute-or-adopt, and the platform's presentation
worker — with the brief's adversarial cases; define the serial model as
the reference semantics and show, item by item through §12's list, how
each candidate preserves it; quantify each candidate's synchronisation
requirement; name what cannot be bounded without a second core and what
can be measured on the host.

## Gate 0

No new measurement: H argues from A–G's [D]/[M] properties. Sources cited
by line: R0493 §2.1/§2.4/§4, R0492 §2.2–2.4/§3, R0491 §3.1/§3.3/§3.8/§4.3,
R0490 `:465–466`, `:503–508`, `:513–515`, `:551–560`, `:574–695`, `:600–614`,
`:704–708`, `:922–989`, `:1007–1015`, R0487 `:242`, `:274–283`, R0486
`:96–120`, §4; ADR-0036 D2, ADR-0037 D5/C3 (`:491–498`), ADR-0046 D2,
ADR-0048 `:22–33`, ADR-0052 D1/D2/A1.1 (`:371–380`), ADR-0058 A2; the
execution document `:662`, `:713–720`, Sec. 7, 13, 18.2, 21.1;
`am_chipset.c:6690–6732`, `:6775–6796`, `:6934–6938`, `:6946–6956`,
`:7252–7254`, `:7339–7349`, `:865–883`; `am_machine.c:163`, `:504`;
`am_memory.c:886–903`; `boot.S:24–32`. Model in force: Fable, recorded.

## Gates 1–3 — the analysis

`docs/determinism_proof.md`, revision 1. Citation pass (DTP-3, DTP-6,
DTP-9) before review: every line above re-read at HEAD on 2026-09-23.

## Gate 2 — blind review

`docs/gate2_blind_review.md`: attempt 1 pending on revision 1.

## Status

Revision 1 written 2026-09-23; blind review pending.
