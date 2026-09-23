# R0488 — ADR-0058 Amendment A2's history: drafted, twenty blind reviews, ratified, implemented

*Written at Gate 3 (2026-09-23) for the Gate 5 move: when R0488 freezes, the
attempt-history block at the head of Amendment A2 in
`docs/adr/0058-display-fidelity-mapping.md` is replaced by a pointer to this
file, and the ratified text keeps its decisions, alternatives and
consequences only (the clean-ADR rule).*

**What it decides.** 2026-09-22/23. How an interlaced picture is presented on
the 640 × 512 buffer ADR-0058 D3 chose: **A2.D1** under LACE a field's line
goes to ONE row, `2·(vpos − 44) + parity`, parity 0 for the long field (LOF
= 1, the odd field, the picture's line 1) and 1 for the short — nothing is
doubled, the 512 rows hold a 512-line picture at ×1; **A2.D2** the field's
parity reaches the sink once per field, from the timing's flop read AFTER
the wrap, through the HAL's own hand-off (`am_fb_rpi4_set_field`) — the
`on_frame` extension ADR-0044 D1 had named as accepted rework declined;
paths without a governor present progressively by the init state;
**A2.D3** the double buffer under LACE: Francesco's one choice between (a)
each laced line into both halves, flip per field, 50 Hz, amending ADR-0052
A1.1's coherency invariant and re-opening the stale-row class, and **(b)
flip once per field pair**, A1.1 intact, laced content at 25 Hz, amending
ADR-0052's per-field flip-and-clean cadence — (b) recommended and, the
ratification naming no option, taken; **A2.D4** the two transitions bounded
(LACE 1 → 0 shows one field of comb against the short field of the pair
before last); **A2.D5** acceptance in two host clauses (a CTest test; an
instrument run with the ROM and the ADF) and one board sitting of two boots.

## Why it was drafted

Francesco reported from the board (2026-09-22) that Capricorn One's opening
pictures *"ballano"* on Aminds and stand still on Amiberry. A frame dumper
over the host machine (`tools/run_frames.c`) showed every field identical
to the field two back and 122 lines different from the field one back — a
genuine interlaced picture, the model alternating its fields as ADR-0040
says — while the sink drew every field into the same rows: the dance was
the presentation's, not the model's. ADR-0058 D6.3's residual ("the
presentation is progressive and takes one field … trigger: interlaced
software in scope") had fired; its diagnosis was corrected ("takes every
field into the same rows") and its landing kept.

## What the ground truth said, and what it did not

The AHRM (ADCD 2.1 rendering, nodes 0074, 005C, 0069) sources leg 1 of
**F-IP1**: the odd field is the upper line. Leg 2 — that the long frame,
LOF = 1, IS that field — is derived from node02CD's Copper-list idiom with
node018A's premise; no node states it outright, so F-IP1 stayed an
inference with an owner and a trigger (a hardware capture of an interlaced
picture's first line against LOF). The host weave energies (76,608 vs
116,790 over the changed region; 76,644 vs 116,952 over the window) were
first written up as corroboration and then — attempt 5's finding — recast
as a model↔demo self-consistency check only, because the demo reads VPOSR
once per field and so inherits the model's own LOF.

## The twenty blind reviews

Twenty independent reviewers, one fresh per attempt, each rebuilding the
frame dumper and reproducing the capture byte for byte (all twenty did),
returned nineteen FAILs and one PASS WITH CONDITIONS (attempt 20, on
revision 20; the condition and six minors applied as revision 21). The
findings, all verified at the source before being applied, are in
`gate2_blind_review.md`. The ones that changed the decision rather than its
wording:

- **the writer of the front half violates A1.1** (attempt 3) — the first
  draft wrote both halves per field; that became option (a), with its cost
  named, and option (b) was drafted and recommended;
- **the host figure is not a corroboration** (attempts 4–5) — recast as
  self-consistency;
- **both options amend ADR-0052** (attempt 9) — (b) had been described as
  "changing no ratified rule"; it amends a cadence (D2's "one mailbox
  message per field", A1's per-field clean, A1.3(ii)'s 150 µs), and the
  rank-2 comparison was re-derived as invariant against cadence;
- **the A/V consequence was stated backwards** (attempt 11) — C-AD1's
  offset is audio latency minus video latency, so under (b) the long field's
  offset closes to ≈ 2 ms while the short's stays ≈ 22 ms: asymmetric within
  the pair, not doubled; and ADR-0056 A3.1's sample point moves on the
  gated field, alternating `rs_step` by ≈ 5–21 units at 25 Hz while `q_dl`
  is invariant (attempt 12 corrected the first statement of that);
- **the R-PO stage draws through the shipped sink** (attempts 14–15) —
  ADR-0058's own header and D4 had said it did not; D4's capacity and RTF-3
  bars are therefore re-owed in form and read in the same sitting;
- **the sink's field state on paths without a governor** (attempts 15–16):
  seven draw paths, five flip paths (two audio stages flip without
  drawing), the init state rules the bare ones;
- **the LACE 1 → 0 comb is against the pair before LAST** (attempt 13);
- **the Amends sweep needed a scope and a per-hit record** (attempt 8) —
  `amends_sweep.md`, which grew three term families, a wrapped-phrase run
  and seven classes as later attempts found statements the terms did not
  reach (cadence, order/work content/Hz, derived aggregates, budgets,
  flip-only paths, tear-freeness).

## Ratified, implemented

Ratified 2026-09-23 ("ratifico R0488"); option (b) taken as the
recommended form and recorded in the ADR with a one-line veto offered.
Gate 3 the same day: the sink, the gated governor, the host test (23
checks, three mutations caught), the gating check, the instrument capture
(the mapped picture unchanged field to field over frames 2236–2247, weave
energy 76,644 — F-IP1's, not the inverse's), the in-place annotations the
Amends list names. Gate 4: Francesco's sitting, two boots. Gate 5: D6.3
and ADR-0052 D6 C4 close; this file replaces the attempt block in the ADR.
