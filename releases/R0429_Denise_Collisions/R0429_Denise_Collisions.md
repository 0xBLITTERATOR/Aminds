# R0429 — Denise, part 3: collision detection (CLXCON / CLXDAT)

**Status:** **FROZEN (Gate 5), 2026-09-04.** Gates 0–5 complete. CLXCON
and CLXDAT are live per ADR-0039 D1–D4, merged to main at 32efb6b, full
verify green (28,096 assertions, 0 failures; `test_denise_collisions` 95
checks). Host-side only; no bare-metal step. The Denise phase's third and
last release: ADR-0028's F-SP11 list is closed and Annex A.1's condition
1 is discharged in the machine. ADR-0039 ratified 2026-09-04
("continua"). **Date opened:** 2026-09-03. Written at kickoff.
**Milestone:** Custom Chipset. **ADR:** a new ADR (Gate 1), blind-reviewed
(Gate 2), ratified before implementation (§4.1, §6.3). **Model policy:**
decided once by Gate 0's dependency analysis (below): Opus for Gates 2
and 3 — the machine's first pixel-derived, software-readable state and
its first read-and-clear register in the Denise window. **Ground truth:**
AHRM chapter 7's collision nodes (015A–015D), Appendix A (0025, 0026),
Appendix B (0060), node0157, the glossary; no figure exists for
collision (node01AD).

## Objective

Make the planar overlap of playfields and sprites software-visible as
the hardware does: CLXCON selects which bitplanes take part in the
playfield "presence" test and with what polarity, and whether odd
sprites join their pair; CLXDAT accumulates the fifteen pairwise
collision bits per pixel position and clears on read. Computed in the
machine, per hires period, from R0427's planar codes and R0428's sprite
presence — the authoritative-domain computation Exec §18.3 and Annex
A.1 condition 1 require.

## Scope

IN: CLXCON ($098, WRITE) and CLXDAT ($00E, READ with a read effect —
the DSKBYTR class); the playfield presence test (odd/even enabled
planes, match values, the all-disabled "continuous" rule); the sprite
pair presence (even always, odd if ENSPx); the fifteen bits; per-period
evaluation inside `den_tick` after the sprite phase; the Copper's
inability to read CLXDAT; reset.

## Exclusions

Priority (R0428's, done); interlace timing (its own release); ECS/AGA;
light pen; genlock; physical output; bare-metal validation (none).

## Constraints

As R0427/R0428 (§7.3, §6.4, §7.2, §6.5: `den_tick` extended at one
point after `den_sprites`; nothing else refactored);
determinism (two u16 scalars); invariance: every pre-R0429 suite green
and unmodified except the claim corrections ADR-0039 D5 lists (three
suites, four assertions/sentences — *Gate 2 attempt 2, C5* corrected a
stale "D8" pointer).

## Expected behaviour

With all bitplanes disabled in CLXCON — which is the RESET state, so an
unprogrammed machine reads CLXDAT = $0001 from reset onward — bit 0
(PF1–PF2) sets on every in-window period — BPU = 0 included, "displayed
pixel" or not ("continuous"; *Gate 2 attempt 3, C9*); with ENBP1 set and MVBP1 = 1, a
playfield-1 collision with sprite 0 registers exactly where plane 1 is 1
under a non-transparent sprite-0 pixel; odd sprites join only under
ENSPx; CLXDAT reads its accumulated bits and reads 0 immediately after;
dual-playfield mode changes nothing; a Copper MOVE cannot reach CLXDAT.

## Completion criteria

Gate 0 record (this release's, complete); ADR proposed, reviewed,
ratified; Gate 3 within bounds; Gate 4 on CLXDAT reads; Gate 5 freeze
closing the Denise phase's F-SP11 list.

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-03, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-03, complete):** ADR-0039 drafted.
- **Gate 2 (2026-09-03, in progress):** attempt 1 blind Opus — FAIL with
  bounded remediation (B1 the site list enumerated not swept — two live
  assertions in the R0427/R0428 suites; B2 the reset-state $0001;
  C1–C10), all applied. Attempt 2 blind Opus — FAIL with bounded
  remediation (B1 the sweep still incomplete — a phantom quote, the
  second decode-table site, `test_ports.c`, ADR-0028's C-13, the
  168-hit CPU "collision" false-positive family unnamed; B2 the $0001
  fact not propagated — both frozen suites go red, four "bit not set"
  oracles need clearing reads; C1–C7), all applied. Attempt 3 blind
  Opus — PASS WITH CONDITIONS, zero blockers, eleven text conditions (C1
  obligations 4/8's oracles; C2 C-CX3 as a granularity convention; C3
  the sweep's terms widened and the header re-read rule, three more
  sites; C4/C5 true DSKBYTR claims kept; C6 the record's A-iv-ter
  method; C7 residual hits and a second false-positive family; C8 the
  "exhaustive" heading; C9 this document's "displayed pixel"; C10 the
  per-playfield vacuous case as C-CX8; C11 C-CX1 vs Annex A.1's
  rectangle test), applied. ADR-0039 RATIFIED 2026-09-04.
- **Gate 3 (2026-09-04, complete):** Opus on `release/r0429-denise-collisions`:
  specification, the 95-check suite (ten groups), three structural
  checks, the implementation inside D5's bounds; the sweep re-run (872
  hits under the widened command — D-1; a third false-positive family,
  the addressing-mode "side effect" — D-2; eight residual hits left as
  written — D-3); renderings R-1–R-6 (R-5: untimed bracketing reads
  through the read-effect entry point); sixteen mutations all caught;
  four test-authoring bugs recorded. Notes:
  `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-04, complete):** independent re-run of full
  `verify`: 28,096 pass, 0 fail; every obligation mapped; bounds audited
  by diff; no departure. Report: `tests/host/validation_report.md`.
- **Gate 5 (2026-09-04):** FROZEN. Merged to main (32efb6b). The
  chipset component order (CIA A → CIA B → Agnus → Copper → Paula →
  Blitter → Denise) is complete; the interlace-timing release remains.
