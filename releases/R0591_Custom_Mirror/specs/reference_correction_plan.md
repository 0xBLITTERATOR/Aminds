# R0591 - Gate 1 specification, section E: the Reference correction plan (DRAFT: ONE base-plus-patch, the THIRTEENTH, after R0586's twelfth)

2026-12-14. Sonnet 5.5. Status: PROPOSED with the amendment text and his Q3. Gate 1 writes NOTHING under `reference/`; this is the plan Gate 3 executes.
Procedure: ADR-0023 Amendment A1; `reference/README.md` "The procedure", steps 1-6. Why a patch at all, under which reading of Manifest 2.3.1: the same reading as R0585's plan
(a behaviour the machine's declared convention needs, which the Oracle must be able to compare: without the rule in the Reference the Oracle on Blade Warrior diverges at the first joystick
input - the research's baseline run is Oracle PASS only because BOTH trees lack the rule). The reading is asked of him in Q3 (R0585's Gate 1 Q2 precedent), because the rule is NOT a behaviour shown
wrong against the authorized sources: the sources are silent (docs/gate0_research.txt section 2). It is a declared convention under his Manifest 6.4 waiver.

## 1. The patch
- Name: `reference/corrections/R0591_custom_mirror.patch` (sorts after `R0586_cpu_prefetch_queue.patch`).
- Paths `a/src/machine/am_memory.c` only. ONE file; two hunks (the table row, the decode gate) plus their comments. No header change; no new state.
- Cut against the named commit `8aa205e5` plus R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565, R0580, R0584, R0585 and R0586 applied strictly in order (twelve patches).
- The text is the machine's, statement for statement, with NO declared form difference except the frozen tree's own differences in the surrounding function (the Reference's `cia_for_cycle` still returns a pointer; the two edited lines are untouched by that). Gate 0 verified both trees accept the two edits at the same texts (scratch).

## 2. How it is made (Gate 3, in the order of R0585's plan section 2)
1. Write the change in the Reference tree's working copy, exactly the spec's text.
2. Produce the patch from a clean extract of the named commit with the twelve earlier patches applied; `diff -u`, `a/` `b/` prefixes.
3. Strict application on a second clean extract (`git apply --check`, then `git apply`): equals (1) byte for byte.
4. `reference/src` made equal; `MANIFEST.sha256` regenerated; the README correction table gains one row ("... R0591 (ADR-0016 Amendment A3, CC-52, RATIFIED by Francesco <date>, <his words>; one file
   `src/machine/am_memory.c`, two hunks): the custom registers repeat across $DF0000-$DFFFFF by A8-A1, class ARBITRATED; no new state; cut against the named commit plus ... and R0586 | `frozen-reference-r0591`").
5. `tests/check_reference_frozen.sh verify` passes ("plus 13 correction(s)"); the release check `tests/host/check_reference_correction_r0591.sh` (R0585's harness extended, in this release's own file) asserts the guard passes and FAILS on each tampered copy.
6. Goldens: `specs/goldens_plan.md`, expected UNCHANGED.
7. The older guards' counts (twelve -> thirteen) are amended where they live, each annotated "(R0591: was twelve)"; frozen RECORDS (R0540's reference_identity.out) are not amended.

## 3. The tag and the freeze (Gate 5)
- Tag `frozen-reference-r0591` on the commit that lands on `main`; `frozen-reference` stays at `8aa205e5`.
- "corrected N times" in CLAUDE.md item 1 and STATE_OF_THE_ART_MILESTONE_STATE.md ("twelve" -> "thirteen"), the Reference's residual register.
- Rollback: delete one patch file and its README and manifest lines (the guard asserts the three together).

## 4. Order and dependencies (stated, not assumed)
- Base: `main` e884ae3e (R0586 and R0587 merged; the Reference carries twelve corrections). R0589 (the unpaced instrument) is a HAL mechanism and does not touch `reference/`; R0590 (the final sitting) reads the image of its moment.
  R0591 lands BEFORE R0590 (his answer). If R0589 integrates first nothing here changes; the README and MANIFEST.sha256 lines are appended last (a mechanical conflict only if another correction lands).
- The CC id (CC-52) and the ADR-0016 letter (A3) are re-read at the rebase.
