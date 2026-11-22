# R0566: response to the blind Gate 2 review, attempt 1 (BLOCKED)

**Review:** `docs/gate2/blind_review_1.md` (subagent `gate-architecture-review`, Opus 5.5, on `b39f2562`, recorded at `864677c4`).
**Revision 2:** ADR-0034 A2 (`docs/adr_0034_a2_draft.md`), ADR-0088 (`docs/adr_0088_draft.md`) and the spec (`specs/usbhid_move.md`). Line numbers below are as of revision 2.
**Written by:** the session on Opus 5.5. This document work is Gate 1's, so this is a recorded rule-14 deviation, as Gate 1 was.
**Coordinator's instructions, as received:**
- apply all of B-1 to B-3, C-1 to C-8 and N-1 to N-9;
- for B-3, take the smaller fix, drop both clauses, and propose neither as a new rule;
- for B-1, add the overlap note to R0561's row in `SIMD_PATHS_MILESTONE_STATE.md`;
- change none of his decisions.

**His decisions: none changed.** Q1-Q10, N1-N7, D1 a and D2 a stand as recorded. Every fix below is a text correction, a narrowing, or a disposition. Two points are reported to him as facts, not questions:
- the R0561 overlap (B-1). The integration order stays his;
- the mailbox wiki's source (C-4). It is admitted by the Roadmap he approved, not by his Q3 3c.

## Blocking

### B-1: the full verify fails after the move (AT-8). APPLIED.

- **(1) The two rows, amended where they live.**
  - Spec §2.6 (`specs/usbhid_move.md:124-136`) amends `tests/check_audio_lazy_structure.sh` row (d):
    - `want_d` (`:297-353`) gains `src/hal/usbhid/am_keymap.c am_keymap_build 1 O` and `src/hal/usbhid/am_keymap.c am_keymap_validate 1 Z`;
    - the `expect` count at `:362` goes from "57 rows since R0564" to "59 rows since R0566";
    - a bracketed note goes above `got_d=` (`:356`).
  - The dispositions:
    - **O** for `am_keymap_build`, which fills the caller's table with `AM_KEY_NONE` (`am_keymap.c:125`): a HAL table, not a zeroing;
    - **Z** for `am_keymap_validate`, which zeroes its own local `seen` before reading (`:151`).
  - The check's third sweep (`:376-418`) reads the moved tests too. No row is owed there, per the review's simulation; Gate 3 re-checks it.
- **(2) The file is added to the file set.** Spec §2.8 (`:145-147`) and P-3 (b) (`:215`) now list `tests/check_audio_lazy_structure.sh`. The old §2.6 is §2.8, and every reference was renumbered (`:177`, `:234`).
- **(3) The overlap is restated.**
  - Spec §2.7 (`:138-143`) declares the overlap with R0561 and the rule: the release that integrates second re-amends. If R0566 integrates first, R0561's rebase owes the two rows in both lists, `check_audio_lazy_structure.sh` and its own `check_cia_lazy_structure.sh` (row (d) at `:430-436` on `r0561-gate3`). R0565 touches neither file (checked on `origin/r0565-gate3`).
  - Dated corrections ("Fixed, not worked around") were added where the Gate 0 records claimed disjointness: `docs/gate0_research.md:152`, `docs/gate0/move_plan.md:113`, and the Release Document `:45`.
  - Notes were added to `SIMD_PATHS_MILESTONE_STATE.md:88`, at the end of R0561's row as instructed, and to `NATIVE_USB_INPUT_MILESTONE_STATE.md:14`.
- **(4) A Gate 3 step.**
  - Spec §5's order of work (`:241`) now starts with a directory-sweep step after AT-1: every check `verify` runs that reads `src/`, `tests/` or `firmware/` by directory is listed by name in `docs/gate3/directory_sweeps.txt`, together with its sweeping line.
  - Each listed check is run on the moved tree before the code commit. One that fails is amended where it lives and joins §2.8 with a dated note.

### B-2: the H image cannot be cmp-identical under same-clone builds. APPLIED.

- Spec §4's definitions (`:178`): B and R are now each extracted by `git archive` into one fixed directory outside every repository, built in turn into the same build paths. The script first checks that no directory from the extract up to `/` holds a `.git`, as `build_shipped_r0563.sh` does.
- The reason is stated with its citations:
  - `AM_BUILD_ID` comes from `git rev-parse HEAD`, plus `-dirty` (`tools/build_identity.cmake:19-33`; `src/hal/rpi4/CMakeLists.txt:1015-1029`; `main.c:3520`);
  - in a non-repository it reads `unknown-dirty` for both trees.
- The precedent is named: R0539's `offbuild_identity.sh:4-5`, and R0541's and R0543's.
- The repository itself is now used only for `git archive` and for P-3's diffs.

### B-3: ADR-0088 S7's citation does not carry its claim. APPLIED: both clauses dropped, nothing proposed in their place.

- S1 (`docs/adr_0088_draft.md:47`) now ends "Revision 1.0 itself was not located." The clause pre-admitting it is gone.
- S7 (`:113`) now reads "A source is cited at its pin." The sentence on later revisions and its ADR-0073 A2 citation are gone.
- No rule on later revisions is proposed. A later revision of a source is therefore handled as any other source not named: it needs asking, under S5.

## Conditions

### C-1: the duties the RP2040 glue carries. APPLIED.

- A2.2 (3) (`adr_0034_a2_draft.md:74-80`) adds "Duties of the virtual keyboard MCU that its producer's glue realises, not a unit". Each duty carries its citation:
  - the `DEV_STATUS` repeat (A1.2 (13), `0034:809-815`; `main.c:447-470`);
  - the 8 ms floor (A1.2 (16), `0034:833-836`);
  - `DEV_STATUS` at mount and unmount, and the unsupported-device signal (`main.c:96-124`, `:215`, `:336`, `:350`, `:369-373`);
  - keyboard `STATUS` (`am_kbd_state.c:27`, `:32`);
  - the Competition Pro driver (`main.c:156-274`, the driver and its registration hook; the review cited `:156-246`, and the close and the hook run to `:274`).
- A2.4 gains a row (`:117`) naming A1.2 (13) and (16) and these duties for P4 (the keyboard) and P5 (the rest, or P4 if P5 merges into it).
- **The re-sweep was done with "firmware" and "UART".** Its results are recorded in A2.8's sweep paragraph (`:169`).

### C-2: lines the sweep missed, and D4's heading. APPLIED.

- `0034:281-282` (D4's "the keymap having run on the RP2040") is reworded in A2.2 (4) (`:87`) and Amends row 7 (`:158`).
- `0034:279` ("over UART (baseline) or SPI") is named for P4, in A2.2 (4) (`:87`) and in A2.4's ADR-0068 row.
- `0034:509-511` (*Consequences*, "the two codebases ... a second firmware codebase") gets the new Amends row 7b (`:160`), an annotation: the second codebase is the RP2040's glue.
- **D4's heading:** A2.2 (4) states that it covers the heading (`:83`). The heading (`0034:275`) is annotated, not rewritten, and is read as the boundary between producers and consumer.
- The re-sweep's other new hits are dispositioned as history in row 12 (`:165`): `0034:97`, `:103` and `:322`.

### C-3: P2-P4 shapes stated before their releases. APPLIED: labelled and reduced.

- A2.4's column now reads "what the Roadmap plans there (v2.3 §9B: a plan, binding nothing until that release's own text is ratified)" (`:107`). Its cells are reduced to names:
  - the VL805 notify;
  - the PCIe mappings and the DMA memory;
  - core 3's worker and its rule set;
  - the in-memory link;
  - core 0's drain of it.
- Alternative D (`:46`) keeps only what his Q2 a says, core 3 and "a memory link". How core 0 reads the link is now "the Roadmap's plan ... binds nothing here (A2.4)".
- D2's path (`:58`) states that its boxes name parts, not their shapes. "core 3 calling the input port's pushes" is cited to the Roadmap's *Out of scope* list, a rejection the approved Roadmap makes, not a shape this text decides.

### C-4: the mailbox wiki's admission. APPLIED.

- S3's wiki row (`adr_0088_draft.md:77`) now states that it is admitted by the approved Roadmap (`Aminds_Strategic_Roadmap_v2.3.md:411`), not by Q3 3c, which named the documentation and rpi-eeprom only.
- The status line's list of session proposals (`:9`) says the same.
- `docs/gate1/ratifica.md` item 2 now names the wiki and each session addition: the subject boundaries, Intel's guards, N-7's independence rule, and C-5's four files.

### C-5: four USB 2.0 package files are on chapter 9/11 subjects. APPLIED.

- `docs/gate0/sources_r0566.md:153-167` is corrected with a dated note. The four files carry full sha256 hashes, computed on 2026-11-22 from the package's members:
  - `USB2_LinkPowerMangement_ECN[final].pdf` `9774dc93…bd75d`;
  - `USB2-LPM-Errata-final.pdf` `824c06e7…205f7`;
  - `InterfaceAssociationDescriptor_ecn.pdf` `49423925…c08a7`;
  - `ECN for Core Spec TEST_MODE selector values.pdf` `12fe237a…cc68b`.
- ADR-0088 S1's USB 2.0 row (`:41`) records them as **owed before P3's Gate 2**.
- R-USB-SRC closes with that residual moved to P3. This is recorded in ADR-0088's register (`:147-148`), the Release Document (`:76`) and the milestone state file (`NATIVE_USB_INPUT_MILESTONE_STATE.md:86`).

### C-6: M6 coverage, matching, and M3's unparsed includes. APPLIED.

- **M3** (spec `:159`) now also fails any line matching `^\s*#\s*include` that its pattern does not parse. New mutant MU3c: `#include AM_EXTRA_HEADER`.
- **M5 (a)** (`:161`) and **M6 (b)** (`:162`) match an include target's basename against the twenty names, and any `usbhid` path component.
- **M6 (b)** now also sweeps `src/hal/*.{c,h}`. New mutant MU6c: `#include "usbhid/am_hid_report.h"` in `src/hal/am_input_bridge.c`.
- `--selftest` (`:165`) copies `src/hal/*.{c,h}` and lists every mutant. AT-6 (`:234`) reads "every mutant of §3 killed".

### C-7: MU7 depends on D4 a. APPLIED.

MU7 (`:163`) now removes the compile line of `am_keymap.c`, a line that exists whatever his D4.

### C-8: P-2 (b)'s precondition. APPLIED.

P-2 (b) (`:206`) now requires `git diff df26962e B -- firmware include/aminds/am_packet.h` to be empty, because the header is compiled into the firmware. Checked: it is empty at `50b54669`.

## Notes

- **N-1. APPLIED.** `docs/gate0/risposte.md:25` now reads A2.3, with a dated note.
- **N-2. APPLIED.** Spec §7 (`:263`) dispositions the four scripts as history, none of them run by `verify`: `docs/research/osd_hal/citations.sh`, `docs/research/osd_hal/unmapped_hid_keys.py`, `releases/R0564_Disk_Menu/docs/gate0/citations.sh` and `releases/R0564_Disk_Menu/specs/verify_citations_gate1.sh`.
- **N-3. APPLIED.**
  - ADR-0088 Amends row 4 (`:140`) is now a single-sentence pointer that restates no grade and no term. Its text: "Native USB Input's sources ... are graded by ADR-0088 (Francesco's rulings of 2026-11-21 and 2026-11-22)."
  - Question 2 is reworded to match.
  - `ratifica.md`'s D3 says "solo un rinvio".
- **N-4. RECORDED.** Spec §2.4 (3) (`:110`) records the review's confirmation under both compilers. `ratifica.md`'s D4 says it too.
- **N-5. RECORDED.** Spec §1.3 (`:59`): Gate 2 kept the comment, and the "may strike" sentence is removed.
- **N-6. RECORDED.** Spec §8 item 3 (`:269`).
- **N-7. APPLIED.** ADR-0088 S2 (`:61`) adds that independence is not presumed for the tag and the VL805 quirks, citing `GATE0_RESEARCH_PROTOCOL.md:214-216`.
- **N-8. APPLIED.** Release Document `:7` now reads: Opus at Gates 2 and 3 by Q10 a, and at Gate 4 by rule 13.
- **N-9. APPLIED.**
  - A2.2 (1) (`:50`) annotates `0034:120-121`, "B is the only candidate that natively solves USB", as true of A, B and C. D also solves USB natively. The sentence is not rewritten.
  - New Amends row 7a (`:159`).

## Other changes made with this response

- **Status lines and revision logs:**
  - ADR-0034 A2: `:5`, `:190`;
  - ADR-0088: `:3`, `:162`;
  - spec: `:3`, `:275`;
  - Release Document: `:3` and the Gates table.
- **`docs/gate1/ratifica.md`:**
  - a short header says the first Gate 2 blocked and that every fix is applied;
  - item 1 names the glue duties;
  - item 2 lists the session additions (C-4);
  - item 3 names the audio-lazy list's two rows;
  - a new paragraph, "UN FATTO PER L'ORDINE DEI MERGE", states the R0561 overlap as a fact, not a question;
  - D3 reads pointer-only, and D4 notes the second compile.
- **Not done:** no `src/` change, no build, no board step. The host commands were greps, a `unzip`/`sha256` over the local USB package, and `git show` of the R0561 and R0565 branches.

## For the narrow re-review

Check that:
- the changed paragraphs above match their findings;
- §2.6's rows and count are what `check_audio_lazy_structure.sh` needs on the moved tree;
- §4's extract procedure gives two equal H images by construction.
