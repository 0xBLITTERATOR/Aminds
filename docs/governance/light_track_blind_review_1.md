# Light-track proposal: blind review, attempt 1

- **Input:** `process-light-track` at `7d25d99e`, from a `git archive`.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-25.

Reviewer: Claude Opus 5.5 (claude-opus-5-5). Read-only, blind: I did not write the texts. Nothing was written, built or committed.

**What I read**
- Under review: `docs/governance/light_track_proposal.txt` (631 lines), `docs/governance/light_track_ratifica.txt` (173 lines) and `docs/process_improvements_2026-11-25.md`, all in the archived tree.
- Manifest v2.2, read in full at §9, §28–§35 and at :94, :102, :965, :998. I grepped it for "blind", "independent", "review", "approval" and "Gate".
- `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` (all) and `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (framing and closing sections).
- The three milestone state files at the cited rows, ADR-0034 A2.4 and ADR-0086 at the cited lines, `check_cck_structure.sh`, `src/hal/rpi4/config.txt`, the machine library targets in `CMakeLists.txt`, and the include graph of `include/aminds`.
- About 60 citations, re-read on 8b0c125b and on origin/r0568-gate0, origin/r0571-gate0 and origin/r0572-gate0.
- Appendix A re-run in full. I used 8b0c125b in place of `origin/main`, which has since moved to a304b13e.
- The file lists of the R0566, R0567, R0568 and R0571 diffs, checked against LT-1.

**Recommendation: BLOCKED**

## BLOCKING

**B-1. As written, LT-1 (A3) admits none of the releases the evidence counts, and it does not admit the trial release P4.**
- A3 (proposal :89-96) forbids amending the packet contract, ADR-0034 and ADR-0084. The CRP text (:501) also lists ADR-0070, ADR-0080 and ADR-0085. Item 5 of the always-out list (:160-163) excludes board_compare.sh and check_board_hash.sh. A1 excludes tools/refexport.
- What each release actually touched:
  - **R0566** (merge 4f7530d6): `packet_contract_rp2040_pi.md`, ADR-0034, firmware/rp2040.
  - **R0567** (merge 2b1a3c27): ADR-0034, ADR-0084, and three checks (tests/check_cores_default.sh, check_flip_mbox.sh, r0542_frozen_view.py).
  - **R0568** (origin/r0568-gate0): ADR-0034 and ADR-0084, both amended by ADR-0090.
  - **R0571** (origin/r0571-gate0): ADR-0070, ADR-0084, tools/refexport/*, tools/board_compare.sh, tests/check_board_hash.sh and src/hal/am_input_record.c.
- So §4.4's "R0571 is the one candidate … through B1" (:408-412) is false, and so is "R0566-R0568 … each would have been closed by a fresh mechanical check" (:419-421). Not one of the seven releases would have entered.
- P4, the trial, is planned to amend:
  - the packet contract §1, §3 and §6;
  - ADR-0068 D4 ("core 0's drain of the in-memory link");
  - ADR-0086 D1.6 and D2.5-D2.9;
  - three input-boundary checks (tests/check_component_observation.sh, check_input_integration.sh, check_uart_overrun.sh).
  
  The source is `docs/adr/0034-keyboard-serial-input-and-external-input-offload.md`, the A2.4 table (rows marked **P4**, around :1121-1132). That fails A3 and item 5.
- Sheet L-ix (:144-146) and proposal §6.1 (:586-596) tell him P4 enters by B1. That is a wrong premise put to him.
- Fix: decide which way to go and put it to him as a graded choice with "Se rifiuti:".
  - (i) Narrow A3 and item 5 by a mechanical rule. For example: allowed only if every amended clause is scoped "in images built with AMINDS_X", with X off in the shipped image, and every changed check keeps its shipped-configuration assertions byte-identical.
  - (ii) Keep A3, state that no release read and not P4 would be admitted, and pick another trial (or none).
  - Either way, redo §4.4, §6 and the sheet's §4 and L-ix.

**B-2. B1 compares only kernel8.img, so core 0's time can change while the release is still admitted.**
- `src/hal/rpi4/config.txt` sets `force_turbo=1`, the clocks and the scan-out. It is in B2(c) (:130) but not in B1 (:100-109) and not in A1.
- The shipped delivery also includes the GPU firmware (start4.elf and fixup4.dat, under /home/francesco/aminds-target-images/fw-2026-10-06) and the RP2040 image (aminds_kbd-r0564.uf2, source in firmware/rp2040/). Neither is covered by A1 or B1.
- Any card file the shipped image reads (R0571's /aminds/drives.txt) is not covered either.
- A config.txt change to the CPU clock leaves kernel8.img cmp-identical and passes LT-1.
- Fix:
  - B1 compares the whole shipped delivery set: kernel8.img, config.txt, the firmware files, and the RP2040 uf2 built by its pinned recipe.
  - Add src/hal/rpi4/config.txt and firmware/rp2040 to A1, or to the always-out list.
  - Correct the sheet's §2 "il core 0 esegue lo stesso codice" to name these files.

**B-3. The sheet misstates what may be lost (ratifica :81-82, :97; proposal :422-424).**
- "il binario leggero avrebbe tolto un solo passaggio" counts agents, not blind reviews. Under LT-5 every blind re-review that followed a textual block becomes a mechanical check of the changed lines.
- On the proposal's own counterfactual that is 8 of today's blind reviews:
  - R0566 attempt 2;
  - R0567 Gate 2 attempts 2 and 3;
  - R0567 A1 attempt 3;
  - R0568 Gate 2 attempts 2 and 3;
  - R0568 A1 attempt 2;
  - R0568 A2 attempt 2.
- R0568's rule-changing B3-1 was found by one of these (origin/r0568-gate0 blind_review_3.md:16, :25).
- With B-1, the true reading is that nothing would have entered at all.
- Fix: state both facts plainly on the sheet, graded. For example: "con l'A3 com'è scritta nessuna delle sette sarebbe entrata; con l'A3 allargata, 8 revisioni cieche sarebbero diventate controlli meccanici, e una di quelle aveva trovato una regola sbagliata (R0568 B3-1)".

## CONDITIONS

- **C-1. `<base>` at Gate 5 is undefined (proposal :72, :271-272; CRP text :497).** On the merge commit, the fork point includes other releases' merges, so A1 and B1 fail falsely. Fix: at Gate 5, `<base>` is the merge's first parent.
- **C-2. A1's header list is not the dependency closure.**
  - am_status.h (included by 10 machine headers) and am_disk_medium.h (included by 2) are not among the 17.
  - src/hal/am_input_record.c is linked into the Oracle's exporters (CMakeLists.txt:2221, :3910, :4276, :4284) and is outside A1. R0571 changes it.
  - The grep runs on whichever tree is checked out.
  - Fix: compute the closure with the compiler (`-MM`) over the sources of aminds_machine*, refexport_core* and oracle_core, at both `<base>` and `<head>`, and take the union.
- **C-3. The instruments and the verify are not pinned.**
  - A2 relies on tests/verify_repository.sh and CMakeLists.txt's 393 add_test entries. A light-track release can edit or drop them; R0570 retired check_xd_hunks.sh from the verify list.
  - tests/check_input_boundary.sh, check_bus_discipline.sh and check_component_observation.sh are not on item 5's list.
  - The board-side instruments are missing: src/hal/rpi4/board_hash.c, core0_probe.c (rule L's probe) and flip_cal.c, and their image recipes.
  - Fix, as a mechanical rule:
    - no existing file under tests/, golden/, tools/ or releases/*/tests is modified or removed (additions only), and no add_test or verify entry is removed;
    - the H, probe and calibration images are B1-identical too;
    - item 5 gives full paths (releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py, releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh).
- **C-4. The checks can be judged by tools the release itself changes.**
  - Run the identity script and the A1 command at `<base>`'s version.
  - In B1, build each image by its own commit's recipe, and put the recipe files under A1.
- **C-5. (C) is not decidable (proposal :143-146).** (A) is a property of a diff, not of an image. The machine's build options are set from the build files, not from src/machine: 63 `#ifdef AM_CORES`, 50 `#ifdef AM_EXT_DRIVES`, and `#ifndef AM_PRES_ROWS`. Fix: every sat image is built from `<head>` with the machine's compile definitions equal to a named frozen configuration, recorded from compile_commands.json.
- **C-6. A3 is open-ended ("This includes:", :89).**
  - ADR-0068 (the HAL models at the barrier) is missing.
  - ADR-0034 is in the proposal's list but not in the CRP's (:501).
  - Item 3's "machine-side ADR" is unlisted.
  - Fix: give an exhaustive list of ADR files, or an allowlist.
- **C-7. LT-5 says nothing about a mechanical check that finds defects (proposal :249-251; CRP :535).** That includes a "textual" fix that changes a rule, the B3-1 case. Fix: spell out the loop and its bound, route any design or premise finding to the narrow blind review, and define "narrow".
- **C-8. LT-3 conflicts with Manifest §30.3 (:2918) and with itself.**
  - A move to the full track changes the Release Document's admission statement, which §30.3 says needs explicit review and approval.
  - "told to him in one line … a question only if the scope changes" (:183-184) contradicts its own step 2 (:180).
  - Fix: put the Release Document change to him for approval. It can be a one-line question.
- **C-9. The CRP amendment text has gaps.**
  - CRP rule 1 (:13-17) says "Nothing in this protocol alters governance, validation, ADR, or documentation requirements". The new section does exactly that, so amend rule 1.
  - The trial restriction (§6.2, "no other release opens on the light track") is missing from the verbatim text. LT-9 is cited but not placed, and LT-8 does not exist.
  - The sheet check in the CRP's LT-5 drops "every factual sentence graded or cited", which §2.2(ii) has.
- **C-10. The sheet fails its own check (ii).**
  - These statements carry no grade: "ce ne sono 12" (:75), the "sette difetti" list (:82-87), and "In R0570 la seconda revisione ne ha trovato uno (C2-2)" (:94-95).
  - L-iii's "Se rifiuti: … con i controlli a mano descritti nel testo" (:118) points to a manual procedure the text does not describe. B2 exists only through the tool (:112).
- **C-11. One Manifest citation is wrong.** "The word 'blind' appears only in the revision history, :13-19" (proposal :457-458) is false. It also appears at :2041 (§17.6) and :2124 (§18.3). Restate: "only in historical notes, never in a requirement".

## NOTES

- **N-1.** Appendix A uses `origin/main`, which has moved to a304b13e. Pin 8b0c125b. The counts still reproduce.
- **N-2.** The class-2 "12 findings" (:392-395) are a hand reading, and Appendix A has no command for them. Grade them as such.
- **N-3.** Manifest §9.1 and §9.3 (:1158-1164) put Acceptance Test Definition after the Architecture Review. LT-4 writes the tests and mutants before Gate 2. That is not a breach (they still come before code, as in today's specs), but §5.1 should say so.
- **N-4.** The GATE0 amendment is redundant ("A-iv-bis to A-iv-quinquies, A-iv-quater", :558). ADR-0088's corpus covers only Native USB (GATE0:237).
- **N-5.** L-vii cannot fire while L-iii holds, because no changed shipped image is admitted. The sheet should say so.
- **N-6.** B2(b)'s function list (:124) leaves out other per-line core-0 work, such as the audio sink and the input drain. Derive it by call graph in LT-2.
- **N-7.** The CRP still says it is scoped to the CPU Architecture milestone and expires with it (:1-6, :102-105). LT-6 cites rule 4 from that expired extension. The problem predates this proposal, but the new section inherits it.
- **N-8.** Writing ADRs in place on concurrent branches (R0567 and R0568 both annotated ADR-0034 and ADR-0084) turns today's draft-copy conflicts into merge conflicts. State how they are resolved.
- **N-9.** Manifest §31.6 requires Bare-Metal Target Validation. Say how Gate 4 meets it for a release with no sitting, like P4. Zero-sitting releases are an existing practice.
- **N-10.** The sheet should mark "un solo controllo cieco" as a departure from his words: a second blind review is kept for design and premise blocks.
- **N-11.** The cite gate3_record.md:221 should be :224-227 (V2, the excluded `ext`).

## Checks that passed

- Appendix A reproduces every file count (32/49/43/19/41/121/208) and every finding count in §4.2.
- 25 independent passes, 15 BLOCKED, 10 of them on text and 5 on design or premise: each matches the cited verdict lines and quotations.
- The 17 directly included headers reproduce.
- A sample of about 60 citations carry their claims, including main.c:3276/3366, ADR-0086 :61/:152/:298, NATIVE_USB :51-76, EXTERNAL_DRIVES :55-87, check_cck_structure.sh :5-14/:35-37/:73/:137-139, R0569's records, R0570 blind_review_2 :13-43, the R0571 and R0572 review lines, R0571's commits, e5b46df5:…:21, and Roadmap v2.4:864.
- **The central Manifest claim holds.** §28 and §30–§35 define what each Gate verifies (§31.2-31.7), the Release Document (§30.3), the directory layout (§30.2) and Gate traceability (§31.9). Nothing in them requires separate per-Gate documents, a number of reviews, or independent or blind reviews. The light track keeps ratification before code and a recorded verdict per Gate. Nothing found is BLOCKING on the Manifest; C-8 and N-3 are the only friction.
- The sheet states plainly that the request's premise is wrong (§1). L-i to L-ix each carry a grade and a "Se rifiuti:" line.

## Not verified

- No build was run, so B1 and the differential method were not executed.
- I did not read every citation.
- I did not hand-audit the 12-finding class-2 count.
- I did not check whether the shipped kernel8.img embeds AM_BUILD_ID: R0572's C-2 implies it does, while the differential method neutralises it.
- I did not read R0566's or R0567's reviews beyond their verdict lines.