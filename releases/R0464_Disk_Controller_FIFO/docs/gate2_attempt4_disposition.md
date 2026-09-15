# R0464 — Gate 2 attempt 4 on ADR-0031 Amendment A1: disposition of every finding

**Verdict.** Attempt 4 (`gate2_review_attempt4.md`, blind, Opus) returned
**FAIL** on revision 4 with one blocker (§6.4), two conditions and eight
minors. The reviewer's own event model confirmed the rule set: 1,223,040
cases with 0 bad, LENGTH 0 clean, 66,000 suspend windows with no duplicate
or reorder. **Revision 5** carries every repair; the rules change only in the
clock's phase at a start (C-1).

**Verified by the session before acceptance:**
- **B-1:** WinUAE `disk.cpp:4665-4671` (pin `9fa67318…`) runs
  `disk_doupdate_write` with `(selected | disabled) == 15`; `selected` starts
  at 15 (`:107`). The session's attempt-3 verification had stopped reading at
  `:4664`. ADR-0061's parallel attempt 3 found the same error (A3-B1).
- **C-1:** A1 revision 4's *"the first one at the start instant itself"*
  (item 6) against item 3's *"it finishes its period"*: a start inside a
  presentation re-phases under the literal reading. Checked by the session's
  own re-arm sweep (below).
- **C-2:** the arithmetic, from the reviewer's 34.5 ns/CCK measurement.
- **m-1:** `disk.cpp:3974-3978` (take), `:3979-3991` (store).
- **m-5:** the ratified signature, `am_status_t
  am_chipset_disk_output(am_chipset_t *chipset, uint16_t *out_word, int
  *out_present)` (`am_chipset.h:3420-3421`).
- **m-7:** `custom.cpp:12539`, `if (currprefs.cpu_memory_cycle_exact)`.

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Repaired across the blast radius.** A1.3 now records that WinUAE agrees (`:4657-4663` and `:4665-4671`), with a correction note; H-F5's grade is "vAmiga, WinUAE and the primary floor"; the "WinUAE's clock only while a drive is selected" alternative is replaced by the real rejected alternative, re-phasing at every start (A1.6, A1.8 item 2); the Register row drops the dissent. Evidence §6 quotes `:4656-4672` with a correction note. Correction notes added to `gate2_attempt3_disposition.md` and R0462's `gate2_attempt2_disposition.md`; ADR-0061 revision 5 and the state file corrected. |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied (reading B).** A1.2 item 6: *"If the clock is not running at the start, it starts with a boundary at that instant. If it is already running … it keeps its phase"*; *"it runs while a write is active (`dsk_active` and the write direction) or a word is presented"*. Item 6 also records that re-phasing would lose presented words, and places the clock outside `dsk_tick`'s early returns (`am_chipset.c:5503-5513`). A1.5 adds both to the oracle. Confirmed by `docs/analysis/fifo_rule_sweep_rev5.c`: keep-phase gives 0 lost, 0 duplicated, 0 reordered over 3,502,992 re-arms and 6,208,896 disarm-then-arm cases; re-phase loses 32,822 and 14,518 words, reproducing the reviewer's finding. |
| C-2 | **Applied.** A1.5 pre-declares the cut with its arithmetic: PAL at 112 CCK complete (≈ 28 s), the rest sampled every seventh arming CCK and phase (≈ 5 s), re-arm scenarios included, and the order in which cases leave `verify` if Gate 3 measures over budget (NTSC, then PAL 100/120, then lengths 4–7; PAL 112 and re-arms never leave). |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** A1.3 and evidence §6 cite take `:3974-3978`, store `:3979-3991`, finish `:3997-4005`. |
| m-2 | **Applied.** A1.8 item 2: four new fields, named. |
| m-3 | **Applied.** A1.3 states nine durations, arming at CCK 0, length 20, phase step 3. |
| m-4 | **Applied.** `pending` counts FIFO words only in the write direction (A1.2 item 6); a Register row records the decision. |
| m-5 | **Applied.** `am_chipset_disk_output` keeps its ratified `am_status_t` shape with `out_word`/`out_present`, becoming `const` only; `am_chipset_disk_write_state` follows the same shape. |
| m-6 | **Applied.** `releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt` at every citation. |
| m-7 | **Applied.** A1.3 and evidence §6 add the `cpu_memory_cycle_exact` qualifier (`:12539`). |
| m-8 | **Applied in ADR-0061 revision 5** (D5.2): a write re-armed as a write continues the run, since `writing` stays 1 and the clock keeps its phase; A1.2 item 6 states it. |

## Carried from ADR-0061's attempt 3

- **A3-B3:** A1 item 4's *"a controller armed for a read with no drive
  delivering waits"* is replaced by a pointer to ADR-0061, which now carries
  that question as interpretation I-DM5 with both emulator dissents.

## Gate 3 model

**Opus**, per rule 13.
