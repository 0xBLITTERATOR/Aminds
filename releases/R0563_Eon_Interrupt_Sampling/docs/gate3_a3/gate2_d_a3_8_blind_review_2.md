# D-A3.8 revision 2: blind Gate 2 review, attempt 2 (verbatim)

**Gate 2 Architecture Review, attempt 2: ADR-0023 A3 addendum D-A3.8, revision 2 (head e710b012)**

Configured model: Opus 5.5. No fallback seen. I edited, committed and built nothing in the repo, and ran nothing on the board. Scratch work is in `/home/francesco/aminds-build/r0563-d-a3-8-review2/`.

## Verdict: PASS WITH CONDITIONS (C-1 to C-5)

This is a recommendation for Francesco's approval, not a gate-pass.

The design holds:
- **Priority order (§7.3):** it gives up Maintainability (4th) for Performance (3rd), with Historical Fidelity untouched. The host shows the same machine, Oracle at ε = 0.
- **Boundaries:** it crosses no HAL boundary and adds no state, coupling or barrier input. Scanline determinism is unaffected.
- **Size (§6.5):** it changes one function's text.
- **No Magic (§7.2):** the reason is disclosed, and what is not established is stated.
- **ADR form:** no new ADR is needed. The addendum to A3 is the record, in the project's own form (A3 §0).

## Independent checks (all agree with the text)

- **Rule L figures.** I re-ran `rule_l_reader.py` on the four logs:
  - x1: 76 windows, 0 fail; t=10 -2,545 (47 late), t=120 -4,388 (71 late).
  - A3 boot 1: -39,498 (79) / -10,525 (78).
  - R0564's two boots: -2,258 (46) / -2,860 (69) and -2,261 (44) / -3,106 (70).
  - x1: banner `r0563v2a-f`, `throttled=0` in all 76 status lines, no FATAL or WARNING.
- **Identity (B-2), reproduced.** I took a clean clone of 7e87c2d9, applied item 5's two drafted comments word for word, and checked the result is comment-only. Built with the research recipe (`r0563v2a-f`, `spooky_town_fixed.adf`), `kernel8.img` is **3eb38e99…, identical to the sat image**.
- **Text.** derive_ipl in 7e87c2d9 equals main's (821139e1) exactly.
- **Evidence.** `evidence/investigation/SHA256SUMS.txt` verifies and matches the scratch originals. 357b3311 is R0564's boot 1 and 4 kernel (`gate5_freeze.md:32,35`). The ADR-0041:413 quote holds.

## Attempt 1's findings: all resolved in the text

- **B-1:** the annotation targets are right (ADR :716, :812, :1100; spec_rev2 :27, :46; the .txt twin is cmp-identical). The contradiction is stated at addendum:33-36.
- **B-2:** addendum:147-169 and Q1(a) now make the weaker, true claim, and the cmp is mandatory.
- **C-1 to C-8 and N-1 to N-3:** each one is present where the response says (spot-checked: addendum:113-129, 185-195, 81-107, 47-76, 200-210; `sitting_notes.md:35`; the `check_cck_structure.sh` header :31-35).

## Conditions

**C-1. Ratified text that D-A3.8 changes is missing from item 2's annotation list.**
- Addendum:178-179 says "check_cck_structure.sh is the criterion from D-A3.8 on". That changes:
  - ADR-0023 A3.5, `docs/adr/0023-interrupt-backbone.md:1075`: "The static count is the acceptance criterion; the board's PMU and rule L are the reading".
  - A3.10 item 6 (:1205).
  - `spec_delta.md:255` ("5.1 … (the acceptance criterion)") and :264.
- Item 4(h) moves the base only with a board reading. `spec_delta.md:259` says "A release merged first … then moves the base and not the criterion". Name that difference.
- `spec_delta.md` 3.4 (:104-124) defines what `check_ipl_text.sh` holds; the fourth exception extends it.
- Annotate all of these. Only `gate3_record` is annotated now.

**C-2. One sentence is false as written (addendum:157).** It says "The only build-time string is AMINDS_IMAGE_NAME (src/hal/rpi4/CMakeLists.txt:366-476)". The cited range itself defines a second compiled-in string, `AMINDS_DISK_IMAGE` (:461-474), plus the configuration string `_img_cfg` (:469).
- The intended claim is true and measured: the name is the only string that differs between x1's recipe and the release recipe's F image (evidence/d_a3_8_rev2_identity_checks.txt §3, 6 bytes).
- Because the next sentences measure the disk-name case anyway, I rate this a condition rather than BLOCKING. Restate it that way.

**C-3. The rebase clause misses some build inputs (addendum:167).** It names "src/, include/ or src/hal/". The board image also depends on `tools/rpi4-baremetal.toolchain.cmake` and `third_party/fatfs` (CMakeLists.txt:915-916, :1060).
- Fix: widen the clause, or require the cmp on the commit that actually lands on `main`, which covers everything.
- None of these inputs has changed on `main` today: I checked with `git diff b44ecff7 main -- src include tools third_party`, which is empty.

**C-4. The runs outside verify are not in Gate 3's list.** CMakeLists.txt:2571 says the Oracle and the Eon check run outside ctest, so "Full verify … any other failure" (addendum:181-182) does not cover them.
- V2a has only the serial Oracle (`v2a_research_host_and_image.txt` §2).
- The cores Oracle ran only on A3, baa3af27 (`oracle_cores_*.txt`).
- Item 6 must list the cores Oracle on four titles and the Eon check at the Gate 3 commit, recorded. If they are argued as carried over from 7e87c2d9 instead, state that argument.

**C-5. The permanent reach of item 4(h) must be put to Francesco plainly** (Q2 at `domande_a3_8.md:256-261`, and item 7). From D-A3.8 on, any release that reshapes `enter_one_cck.part.0` or an SC2 function fails verify until Francesco sits a Spooky Town board boot. That includes most chipset or bus releases (R0561 when rebased, for example) and any compiler change.
- Every verify run also builds two more board images.
- R0559's check, the cited precedent, has no pinned base and no such reach.

## Notes

- **N-1.** Item 8 could also offer:
  - more evidence before ratifying: the investigation's options B (a V0r control boot) and C (L1I counters), `board_investigation.md:218-226`;
  - a repeat boot of 3eb38e99. The t=120 margin is 612 µs, read on one boot. The only spread measure, 246 µs, comes from a pair whose boot 4 had the menu open (`gate5_freeze.md:35`), so it is not a clean repeat.
- **N-2.** Addendum:64: `body()` includes the signature, so `intena` occurs three times in the compared text (S1 rewrites the signature). Harmless.
- **N-3.** Addendum:18: the second R0564 boot's late count at t=120 (70) is missing.
- **N-4.** Revision 1's spec (`spec.md`/`.txt` :25, :43) also prescribes the split. ADR-0023:560 already redirects readers to spec_rev2, so annotating it is optional.
- **N-5.** "D-A3.8" sits beside A3's existing section "A3.8: Scanline determinism" (ADR:1173). Consider writing "D-A3.8 (A3.3)" in the annotations.

## Files

- Under review: `/home/francesco/aminds-build/r0563-gate3-a3-wt/releases/R0563_Eon_Interrupt_Sampling/docs/gate3_a3/adr0023_a3_addendum_d_a3_8.md` and `domande_a3_8.md`
- ADR: `/home/francesco/aminds-build/r0563-gate3-a3-wt/docs/adr/0023-interrupt-backbone.md`
- Spec: `/home/francesco/aminds-build/r0563-gate3-a3-wt/releases/R0563_Eon_Interrupt_Sampling/docs/gate1_rev3/spec_delta.md`
- Rule L readings: `/home/francesco/aminds-build/r0563-d-a3-8-review2/*.rl.txt`
- Identity rebuild: `/home/francesco/aminds-build/r0563-d-a3-8-review2/b1/kernel8.img`; edit script `/home/francesco/aminds-build/r0563-d-a3-8-review2/tools/edit.py`
