# R0571: blind Gate 2 review of revision 2, attempt 2 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5).
- **Input:** `r0571-gate0` at `ce2aacfd`; the diff read is `8c83b9d9..ce2aacfd`, against the disposition `docs/gate2/response_1.md`.
- **What was re-read:** every changed line, and each new anchor:
  - main.c `:1995`, `:2096-2139`, `:2921`, `:3026-3030`, `:3099-3102`, `:3123`, `:3605-3706`;
  - am_storage_rpi4.c `:786-864`;
  - am_machine.c `:61-200`, `:935-967`;
  - am_bus_init;
  - PLATFORM_INPUT `:296-300`;
  - ADR-0059 A2.3/A3;
  - ADR-0071 D3 (5), `:88-90`;
  - ADR-0086 D7.2/D7.6 `:188-219`;
  - check_board_hash.sh `:295-317`;
  - the R0463 bite check `:167-172`;
  - check_component_observation.sh `:2205-2211`.
- **Nothing written, built or run.**
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

**Recommendation: PASS WITH CONDITIONS.** B-1 and B-2 are resolved. One new consistency problem (C2-1) appeared, three attempt-1 conditions are only partly met (C2-2, C2-3, C2-4), and the rest is mechanical. This is a recommendation for his decision, not a gate pass.

## Attempt 1, as disposed

| Finding | Outcome |
|---|---|
| B-1 | Resolved. The figures match `:296-297`. |
| B-2 | Resolved. |
| C-1 | Applied, with one gap (C2-1). |
| C-2 | Resolved. |
| C-3 | Put to him; the sheet omits (a)'s unknown (C2-3). |
| C-4 | Partly resolved (C2-2). |
| C-5 | Resolved. |
| C-6 | O3's reasoning is fixed; T-LIFE and X31 are not (C2-4). |
| C-7 | Resolved; the pins are real. |
| C-8 | Resolved (N2-3). |
| C-9 | Resolved, subject to C2-1 and C2-3. |
| C-10 | Resolved. |
| N-1..N-12 | Applied. |

## CONDITIONS

**C2-1. A gesture refused while DF1's swap runs breaks ADR-0086's restore rule, which the sheet calls untouched.**
- ADR-0086 D7.6 (`0086:219`) keeps D6's restore for REFUSED_PENDING "in every image" (main.c:3079). Its D7.2 row (`:194`) gives "empty, the incoming pending", with `current` set to the incoming diskette.
- Spec 7.2a and D7.1a return REFUSED_PENDING with DF0 still holding its diskette and `current` back on `prev`. That is a new XD-only reading.
- The Amends table (`:169`), D12.6 and the sheet (`ratifica.txt:47`, "l'ADR-0086 non si tocca") say ADR-0086 is untouched.
- **Fix:** annotate ADR-0086 D7.6/D7.2 for XD images, in the table and in question 4, and add the menu row to P3's obligations (`:173`). Alternatively, use a separate outcome name.

**C2-2. The read-route clause does not name `am_storage_read_config` or `am_storage_identify`** (spec 11.5, ADR D11; check_rpi4_boot_image.sh:447-460).
- **Fix:** pin `read_config` to one call in the boot stop, and `identify` to the power-on loop and the gesture block. Extend X28 to "a third identify call site".

**C2-3. C-3's question omits (a)'s unknown** (`ratifica.txt:21-28`).
- The Gaps list (`:214`) says "what Kickstart 1.3 does with DF1 loaded and DF0 empty" has never been run.
- **Fix:**
  - add this to (a)'s cost;
  - better, have Gate 3 settle it on the host by R0570's Kickstart method (`kickstart_r0570.sh`) and record the result;
  - name the mutant for (b).

**C2-4. T-LIFE does not reproduce the board's sequence, and X31 cannot be killed.**
- **The sequence:** the self-test loads a synthetic ROM and resets before the shutdown (main.c:3622-3632).
- **Why X31 has no effect:** `am_machine_shutdown` unwires nothing; `am_bus_init` memsets the whole bus; init re-initialises all three external units whatever the profile (am_machine.c:185-190); and the first composition (a500_pal) wires none.
- **Fix:**
  - replicate the ROM load and reset, and the Kickstart-sized load after recomposing;
  - add the reverse order (df1_df3, shutdown, a500_pal), stepping a few fields and comparing barrier hashes with a fresh composition;
  - redefine X31 (for example, `am_bus_init`'s memset removed, in a scratch copy) or declare it equivalent with the argument.

**C2-5. Three anchors still do not carry their claim.**
- Context 10 (`:36`): the long-first-stop attribution is at PLATFORM_INPUT **:300**, and it is conditional. Cite it and grade it as that row's own inference.
- D7.4 and spec 7.4 cite "ADR-0071 D8 as annotated": the counting is in ADR-0071 "What does not change" (`0071:88`), annotated by ADR-0086 row 14a (`0071:90`; `0086:265`).
- D5.4 and spec 6.1: the `return` is at **:2138**, not :2139.

**C2-6. The dated note in risposte.md and ADR D1 misplace the wrong cost.**
- The 70 ms was in the question only (`risposte.md:38`); option a's text gives no cost.
- **Fix:** say "the W1 part of the question" in both places. His answers are unchanged.

## NOTES

- **N2-1.** Question 1 should say that the 181-333 ms first stop after idle already happens today with DF0 alone. (a) adds to it only if the stop is per file.
- **N2-2.** The long stops also include "two unrecorded" and one of 50,682 µs (`:296`). Make Context 10 the reference.
- **N2-3.** `g.mark` and `has_mark` are set on a successful load (am_storage_rpi4.c:863-864): say "set and reset".
- **N2-4.** The Alternatives (`:186`) say about 14.4 KB; D4.1 says 14.1 KB.
- **N2-5.** The spec's line 1 still says "draft revision 1".
- **N2-6.** `ks_dm_entry` (main.c:3123) is compiled only with AMINDS_DISK_MENU. It is a pattern only; the loop must not call it.
- **N2-7.** Under C-3 (a), an XD hash capture with DF0's load failed has no DF0 `[BM]` line, and board_compare.sh refuses it at :359 (correct). Add a selftest case.

## Checks that passed

- **W1 figures:** they match `:296-297` and ADR-0059 A3.2 (1) and (4).
- **Earlier conditions:**
  - the B-2 corrections;
  - C-1's rules, with X23-X26 killers in T-SWAP-XD;
  - the catalogue loop;
  - the eight-member record, its API, and the write-backs staying with record 0;
  - 11.5a and X30;
  - ADR-0084 D3.5's placed text, in ADR-0089's form.
- **Amends and obligations:** the Amends table and P3's obligations are there, apart from C2-1.
- **Mutants:** every mutant has a named killer except X31.
- **Register and research rows:** R-XD-USBXD; R-XD-BOOTORDER marked proposed; the sintesi superseded.
- **His answers:** unchanged.
- **The sheet:** questions 2 and 3 are otherwise neutral, and question 4's lists are present.
- **Carried over from attempt 1:** D10 (off by default, byte-identical), D13 and §4.4 still hold.

## Not verified

- No build, run or mutant execution.
- T-LIFE's byte equality.
- The R0570 gate4 items behind N-5.
- R0568's final text.
- The board.
