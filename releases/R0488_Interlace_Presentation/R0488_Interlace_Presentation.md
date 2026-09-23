# R0488 — Interlaced fields woven into the 512 rows (ADR-0058 Amendment A2)

**OPENED 2026-09-22** under Manifest §28.3 (a validated machine behaviour's
*presentation* changes; a Platform Output convention is amended) on
Francesco's report the same day: the demo's opening pictures *"ballano"* on
Aminds and stand still on Amiberry. Owner: Platform Output. Register:
**R-VID1**.

## Gate 0 — what was found

Reproduced on the host before any explanation was written: with the display
sink attached and every published line hashed (`tools/run_frames.c`),
Capricorn One at frames 2236–2247 (`bplcon0=$C004`, LACE set) shows **every
field identical to the field two back and 122 lines different from the
field one back** — an interlaced picture, correctly produced. The board's
sink draws every field at rows `2·(vpos−44)` and `+1` (`fb_on_line`,
progressive by D3), so the two fields overwrite each other at 50 Hz.
**ADR-0058 D6.3's trigger — "interlaced software in scope" — has fired.**

## Gate 1 — the decision

`docs/adr/0058-display-fidelity-mapping.md`, **Amendment A2**: under LACE a
line goes to one row, `2·(vpos−44) + parity`, parity 0 for the long field
(`lof = 1`, the odd field, the picture's line 1 — AHRM node0074/005C/0069 +
node02CD/018A, F-IP1 — the host figure is a model↔demo self-consistency
check only, not a corroboration, A2.2) and 1 for the short; the
parity reaches the sink once per field from the timing's flop read after
the wrap; **the double buffer under LACE is Francesco's choice between (a)
both halves written, flip per field (amends ADR-0052 A1.1, an invariant) and
(b) flip once per field pair (amends ADR-0052 D2/A1's per-field flip and
clean cadence under LACE; A1.1 intact; 25 Hz for laced content) — (b)
recommended**;
LACE clear keeps today's doubling. **RATIFIED 2026-09-23 ("ratifico R0488"), revision 21; option (b) as
recommended, the message naming none — recorded in the ADR.**

## Gate 2 — blind review

`docs/gate2_blind_review.md`.

## Gates 3–5 — after ratification

`am_fb_rpi4.c`: `am_fb_rpi4_set_field`, `am_fb_rpi4_init`'s explicit `lace = 0` /
parity 0, the per-line test at the top of `fb_on_line` selecting one of two
loop bodies (A2.D2, Amends), and the parity row under LACE — plus,
under option (a), the second store into the front half, or, under the
recommended option (b), nothing more in the sink; `main.c`: the per-field
read of `timing.lace/lof` at the governor boundary and, under (b), the split
of `gov_present_and_track` so that the flip and the parity toggle are gated
by A2.D3's three cases while the elastic audio controller runs every field;
the R0461 test's square-pixel assertion amended in place; a comment at the
two R-PO replicas and the in-place annotations the Amends list names
(ADR-0052 D2 and A1.6, ADR-0044 D1/D5, `am_fb_rpi4.h:35/:45–49`,
`am_display_sink.h:60–64`, `main.c:336`, ADR-0056 C-AD1/A3.1, ADR-0052 M1, the latency ANNEX `:62`). Host, per A2.D5's two clauses:
(i) a CTest-registered test in this release's `tests/host/` — the row
mapping over both LACE states and both parities, the transitions, the flip
gating of (b) and the short-grant guard, no ROM and no disk; (ii) an
instrument in the same `tests/host/`, ROM and ADF as `argv`, run by the
session at Gate 4 with its output committed to `docs/` — the frame dumper
through the sink's mapping, field-to-field stability and the weave-energy
criterion; not part of `ctest`. Board: Francesco's sitting — one boot of the
Kickstart image (the pictures stand still; the demo's heaviest-phase ratio
read again, 98 expected) and one boot of the R-PO stage image (capacity and
busy+output, D4's bars, expected unchanged within ±1).

## Status

ADR-0058 A2 drafted; revision 21 after nineteen blind Gate 2 FAILs and one PASS WITH CONDITIONS (2 B / 8 C /
5 M; 3 B / 6 C / 8 M; 3 B / 5 C / 4 M; 2 B / 4 C / 5 M; 2 B / 5 C / 3 M;
1 B / 4 C / 3 M; 2 B / 4 C / 3 M; 2 B / 6 C / 4 M; 1 B / 2 C / 3 M; 1 B /
2 C / 4 M; 3 B / 2 C / 5 M; 1 B / 5 C / 6 M; 1 B / 2 C / 6 M; 2 B / 1 C / 3 M; 2 B / 3 C / 1 M; 2 B / 2 C / 2 M; 2 B / 1 C / 1 M; 2 B / 2 C / 1 M; 2 B / 3 C / 3 M; attempt 20: 0 B / 1 C / 6 M), every finding verified at the source and applied; attempt 8's
C-6 produced `docs/amends_sweep.md`, the sweep's scope and per-hit record;
attempt 9's B-1 corrected A2.D3's rank-2 comparison (both options amend
ADR-0052 — (a) an invariant, (b) a cadence); attempt 10's B-1 gave the
sweep a cadence term family (35 hits, six of them amended, ADR-0056 C-AD1's
A/V-offset estimate among them); attempt 11's B-1 corrected that estimate's
direction (the offset closes for the long field and is asymmetric within
the pair — not doubled), and its B-2/B-3 added a third family (ADR-0056
A3.1's sample point, ADR-0052 M1's judder figure, the latency ANNEX).
Attempt 12's B-1 corrected the `q_dl` statement (the gated field's missing
work cancels in `q_dl` and shows in raw `fill`/`rs_step` only, so A3.5's
zones stand) and its C-3 added a fourth class, derived aggregates (the
ANNEX's sums). Attempt 13's B-1 corrected A2.D4's LACE 1→0 transient (the comb is against
the short field of the pair before LAST, traced through the flip). Attempt 14's B-1 found that the R-PO stage draws through the shipped
`fb_on_line` (not the replicas), so D4's capacity and RTF-3 bars are re-owed
in form and read in the same sitting — one extra boot of the stage image;
its B-2 added a fifth class (the ANNEXes' budget/objective). Attempt 15's B-1 found the ADR's own ratified header repeating the "does
not draw through the shipped sink" claim (now in the Amends); its B-2 made
A2.D2 state the sink's field state on the three R-PO paths and the bands
stage that have no `on_field` (`am_fb_rpi4_init` sets `lace = 0`, parity 0);
its C-3 fixed the `lace` test's placement (one per line, two loop bodies).
Attempt 16 re-classified A2.D2 by governor rather than by drawing (seven
draw paths, five flip paths — the two audio stages flip without drawing).
Attempt 17 split a three-site gloss into three and added the seventh class
— ADR-0052's tear-freeness statements, amended under option (a) only.
Attempt 18 added the header twin `am_fb_rpi4.h:91–94` (a wrapped "each
field" the line grep missed) and, under (a), A1.6's two triggers. Attempt 19 found D4 `:207–211` restating the header's R-PO premise (the
ADR's own body now on the end-to-end list), option (a) silent on the
single-buffer fallback (now stated), and no (a)-side residual (R-IP2
added). **Attempt 20 returned PASS WITH CONDITIONS** (D7's fallback
attributed to (b) alone; six minors); the condition and the minors are
applied as revision 21, which is the revision handed to Francesco for
ratification. **Gate 2 closed 2026-09-23.**
