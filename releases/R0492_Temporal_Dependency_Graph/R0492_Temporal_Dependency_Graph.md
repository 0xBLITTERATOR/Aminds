# R0492 — DTP Research Release F: the unified temporal dependency graph

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter F), after
R0491 froze. Research only: no `src/` change, no ADR touched, no board
step. Owner: the DTP track.

## Objective (brief §10, §17 F)

Draw the conceptual dependency graph of the whole machine — producers,
consumers, state, temporal ordering, observation / invalidation /
synchronisation / publication points — integrating CPU, memory, chipset,
HAL and execution platform, and classify every edge into the brief's five
categories (immediate causal; deferrable; parallelizable deferrable;
conditionally parallelizable; non-parallelizable) with its limiting factor
(historical / architectural / HAL-execution / unresolved). Consolidate the
§9 questions across candidates and fix the worst-case slack §11's costs
will be set against in G.

## Gate 0

No new measurement: F integrates A–E. Every figure is a frozen release's,
cited by file and line: R0485 (`:154`, `:163–165`, `:181–197`, `:231–246`, `:496–522`), R0486
(`:96–172`, `:185–219`, `:229–231`, `:262–290`), R0487 (`:220–283`,
`:434–466`), R0490 (§3.1–3.11 with the flush sets `:574–695`, `:759–770`,
`:780–784`, `:833–837`, F-D1–F-D7 `:916–965`, `:991–1025`), R0491 (§0,
§1, §2, §3, §4, §5);
`boot.S:24–32`; ADR-0037 D5 (`0037:467, 500–508`), ADR-0046 D2, ADR-0034
D2/A1, ADR-0059 A2/D3, ADR-0052 D2, ADR-0056 C-AD1; the execution
document Sec. 6, 6.1, 10 as R0491 §4.3 read them, Sec. 7/18.2 as its §3.8,
Sec. 21.1 as its §4.1–4.2, Sec. 13 as its §4.4. Model
in force: Fable, recorded.

## Gates 1–3 — the analysis

`docs/temporal_dependency_graph.md`, revision 7 (revisions 1–5 failed
attempts 1–5; revision 6 PASS WITH CONDITIONS at attempt 6, applied as
revision 7 — `docs/gate2_blind_review.md`). Citation pass (DTP-3,
DTP-6, DTP-9) over revision 7: every line above re-read at HEAD on 2026-09-23,
plus R0485 `:154`, `:186–187`, `:195–197`; R0487 `:214`, `:216`,
`:438–443`, `:461`; R0490 `:409`, `:452`, `:465–466`, `:474–475`, `:504`,
`:806–816`, `:827–841`, `:854–864`, `:890–891`, `:898–900`, `:907–909`;
R0491 §4.4's console-path paragraph; added at revision 3: R0485 `:163–165`,
`:194`, `:508–510` (superseded at revision 5 by `:512–514`); R0487 `:436`; R0490 `:366–367`, `:728–729`, `:869–873`;
`guest.c:139`, `:365`, `:480`; `am_sd_rpi4.c:959`; added at revision 4:
R0485 `:189`; R0486 `:217`; R0487 `:217`; R0490 `:495`, `:520`, `:539–554`;
`guest.c:600`; `main.c:2859–2880`; added at revision 5: R0485 `:142–153`,
`:512–514`; R0487 `:446`; R0490 `:354`, `:367–368` (widened to `:367–375` at revision 6); R0491 `:205`, `:232–239`; added at revision 6: R0485 `:185`; R0490
`:369–375`; added at revision 7: R0490 `:861`, `:880–881`;
`main.c:2881–2883`; every sentence of the analysis that names a figure grepped
for its source release's line.

## Gate 2 — blind review

`docs/gate2_blind_review.md`: attempt 1 FAIL on revision 1 (7 B / 10 C /
5 M, all applied — two distances reversed against R0487 `:214–216`, F-D1
quoted without "to the display", the disk's and serial's Class B edges
missing, the register file's architectural rendering flattened to
"historical", three pointers a line off); attempt 2 FAIL on revision 2 (2 B / 4 C / 10 M, all applied — F-D1's
scope had reached §0 but not §2.3, a DTP-9 mirror miss recorded as done;
the ADF load is a writer of the medium, not of chip RAM); attempt 3 FAIL on revision 3 (1 B / 4 C / 6 M, all applied — §0 had
given Denise's conditional edge the SMP boundary and the compute-or-adopt
shape that belong to the blitter's and audio's; the blitter's slot stream
added as a Class A row; the R0438 stage's chip-RAM writes in B9); attempt
4 FAIL on revision 4 (2 B / 2 C / 4 M, all applied — §5 called B9 "the
single" inward platform node, forgetting B3's seams, reset and DSKCHANGE
that the document's own §1–§2 carry; the grant's writers and readers
restated from R0485 §3's table); attempt 5 FAIL on revision 5 (1 B / 4 C / 7 M, all applied — the
matrix-fields citation introduced at attempt 4 spanned two lines of nine;
the header's failure history re-sequenced); attempt 6 PASS WITH CONDITIONS on revision 6 (2 C / 6 M — the IPL's
derivation points as R0490's fourth "classed otherwise" note; the
execution/unresolved conditions on Denise's conditional row; the CIAs
among the declined; audio's and the CPU's row-14 cells; the DMACON enable
line), applied as revision 7.
DTP-8's owner item ("Release F carries the corrected class") is discharged
by §2.2. The
reviewer's brief carries DTP-9's rule: each repair is verified by grep in
the analysis, this document and the state file before the next attempt.

## Gate 5 — FROZEN 2026-09-23

Research release, no `src/` change (verified: `git diff 6f828619^..HEAD
-- src` is empty), no ADR touched, no board step. What it establishes is
in `docs/temporal_dependency_graph.md` §6; what it hands to G, H and I is
at its end. Six blind attempts, five FAIL. The graph's shape — one centre,
three sparse-observer deferrable edges, an empty parallelizable category,
four conditional edges, the rest historical — never moved; the failures
were reversed distances and dropped scopes carried over from the sources
(attempts 1–2), a classification mis-assigned in §0 (3), an inventory
miss and a table misread (4), and a one-pointer citation (5) — the
DTP-9 classes, caught in five attempts rather than R0491's seventeen
because each repair was grepped for in its mirrors before the next
attempt. DTP-8's owner item is discharged; DTP-7 stands for H.

## Status

**FROZEN 2026-09-23.** Next: Research Release G (the parallelism
candidate analysis, classes A–E).
