# R0445 — ADR-0053 history: the Denise pipeline hoists, proposed, reviewed, ratified, shipped

**2026-09-09.** ADR-0053 consolidated the two exact per-colour-clock hoists
the Denise-cost research (cycle 1, `research/Denise_Cost/findings.md`
§4–§8) had prototyped on scratch branches: **S1** — ADR-0037 D3's steps 1–3
(the six-plane serialiser and history shift registers) computed once per
colour clock for its four periods (`den_shift_cck`); **S1b** — `den_colour`'s
colour-path decode hoisted to once per colour clock (`den_cpath`, PF2PRI).
An implementation-only amendment of ADR-0037 D3/D4 and of four ratified
sentences about that implementation (ADR-0042 D3 + its sketch, ADR-0037
rendering R-4, ADR-0037's R0433 annotation, ADR-0047's lineage sentence);
bit-identical at every colour clock. Francesco's mandate: "ok procediamo con
S1+S1b" (2026-09-09).

## Gate 2 — two blind Opus reviews

- **Attempt 1 — FAIL** (`gate2_review_attempt1.md`; 1 BLOCKING, 10
  conditions, 5 minor; all applied). **B1:** the ADR attributed the 1.15×
  criterion to "Manifest §4.5.1 as corrected 2026-09-08" — the Manifest's
  §4.5.1 carries no number and was last edited 2026-08-25; the 1.15× is
  Francesco's decision under §4.5.1. Blocking by his 2026-09-06 ruling on
  misattributed citations, regardless of consequence; fixed to ADR-0052's
  phrasing. Conditions: C1 the D1 reference cannot be "retained verbatim"
  (it was never a function) — extracted mechanically from `main` with a
  recorded diff; C2 the `cpath` decode must be one spelling the test drives
  (→ `den_cpath`); C3 the goldens record `den_out`/`den_sr_left` but not
  `den_sr`/`den_hist` — the test is the only direct check and must run ≥ 2
  consecutive clocks; C4 the D2 domain pinned against aliasing; C5 the A72
  revert rule must be numeric; C6 the comparison confounded by R0444 and
  silent on a null result → two arms differing by R0445 alone, null defined;
  C7 F-DH5 omitted ADR-0037 R-4 and the R0433 annotation; C8 ADR-0042 D3's
  sketch stale; C9 Amiga-speed multiples + referent guests; C10 the ~1.21×
  arithmetic. The reviewer re-derived D1 over 6,893,568 clock comparisons
  and D2 over all 65,536 BPLCON0 (0 differences), ran the structural checks
  and reproduced the goldens.
- **Attempt 2 — PASS WITH CONDITIONS** (`gate2_review_attempt2.md`; 0
  blocking; B1 and C1–C10 verified closed; 7 conditions, 6 minor; all
  applied). **C11:** the extraction range ended on a comment opener
  (7627–7762 → 7627–7760) and needed a named third edit — the eight
  tail-only locals fail `-Werror=unused-variable` — and the wrapper must
  supply `unsigned q`. **C12:** the arms named a nonexistent flag
  (`AM_RESEARCH_PMU` → `-DAMINDS_ENGINE_PROFILE=ON`), and must pin the
  busy_real guest swap on both arms and a `--no-ff` merge. **C13:** the 2%
  threshold's reason mixed whole-run % with per-slot % (`den:window` is
  30.66% of the run) → restated as ≥ 7% of the slot ≈ 2% of the run, a full
  transfer being ≈ 14%. **C14:** the revert branch pre-declared in full
  (annotations keep a dated closing note, the ADR's status, the test
  retires). **C15:** the load-bearing §16.3 coupling (the tail writes none
  of the block's inputs) had no guard → the sixteenth structural check.
  **C16:** F-DH5 omitted ADR-0047:240-243. **C17:** the headline was the
  prototype's; Gate 4 must re-measure the shipped helper-split form. Minors:
  the sketch also stale for the `den_colour` signature; cite
  `am_chipset.h:2545-2549` for the push order; move in-body attributions
  here at Gate 5; the state file must not say "shipped"; no check owed for
  `den_cpath`'s call site (recorded); optional within-boot repeat. The
  reviewer re-derived D1 over 4,456,448 clock comparisons (4 consecutive
  clocks), built a simulated Gate-3 source with both helpers and both
  references and ran the structural checks on it (exit 0), and reproduced
  the goldens.

## Ratification

**RATIFIED by Francesco 2026-09-09 — "Ratifico"**, on the summary that put
two things to him beside the ratification: D4's disposition (ship on the
host evidence, A72 two-arm confirmation batched — recommended) and the 7%
`den:window` threshold. Neither was changed; both are recorded as confirmed
as proposed.

## Gates 3–4 (2026-09-09)

Gate 3 on the release branch: the two helpers, the two preserved references
(diffs recorded in the test header), `test_denise_hoists` (D1 2,506,752
clocks × 3 consecutive; D2 all 65,536 BPLCON0 + 50,331,648 end-to-end
cases), the sixteenth structural check (mutation-verified), five in-place
annotations. Gate 4 (`gate4_result.md`): bit-identical on every oracle;
shipped form busy_real −4.3% (7.43× → 7.76×), busy −2.7% (7.56× → 7.77×),
host — passes D4(a–d). The clean ratified text is what `docs/adr/0053` now
carries; the in-body "Gate 2 attempt 1" attributions (alternative (F), D5's
Gate 3 model judgement) were generalised at Gate 5 with their reasons kept.
