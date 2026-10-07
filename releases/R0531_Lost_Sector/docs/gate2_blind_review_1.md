# ADR-0061 Amendment A2 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on Opus 5.5 (effort high),
escalated by the orchestrator because the change touches the Frozen Reference
(the R0530 precedent; a recorded rule-14 deviation), blind, on 2026-10-08
against revision 1 at `fa55b053`. Recorded verbatim below (extracted from the
subagent's own final message, not retyped), followed by the dispositions.

---

# R0531: Gate 2 Architecture Review, attempt 1 (blind) of ADR-0061 Amendment A2 (revision 1) and `specs/lost_sector.md`

**Recommended verdict: PASS WITH CONDITIONS (C1–C7).** The approval is yours to give.

**Model and effort.** This ran on Opus 5.5 (`claude-opus-5-5`), as the orchestrator instructed. That is an explicit, recorded rule-14 deviation from the Sonnet default, for the reason R0530 gave: the change touches the Frozen Reference. The effort was **high, not Max**: `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`, and the project's `.claude/settings.json` holds only `permissions`. The Machine Timing override does not apply. Tree: HEAD `fa55b053`; `src/machine/am_drive.c` is identical to the documents' base `e8325fe2`. I edited nothing. All my builds, disks and runs were in the session scratchpad.

## What is genuinely new

No new state, interface or component relationship. Every Kickstart 1.3 track write is 6,815 words, more than one revolution, so the write "run" always saturates. A2 corrects the arithmetic of one test, `span_inside_run`'s first clause, for that saturated case. The architectural weight is elsewhere: this is the **second correction of the Frozen Reference** (Manifest §2.3.1/§2.3.2). A numbered amendment rather than a new ADR is the right instrument, because ADR-0061 D5.3's rule ("wholly inside the closed run") stands and only its implementation was wrong.

## 1. The mechanism, re-derived and tested

- **Arithmetic.**
  - PAL track length is 6,334 words.
  - The stream is an 830-word gap, then 11 × 544 sector words, then 1 word: 6,815 in all.
  - So `wspan_len` saturates at 6,334, and `wspan_last` sits at `first + 480`.
  - The last sector's sync is at stream offset 6,272. The old test computes 6,272 + 542 = 6,814 > 6,334 and refuses it.
  - Yet its words sit at ring positions `first+6272…6333`, then `0…479`, holding stream indices 6,272…6,813: newest at every position, contiguous, and clear of the seam between 480 and 481.
- **Independent ground truth.** I compiled the real candidate-patched `am_drive.c` and compared `span_inside_run` with a ring model that tracks which stream word each position holds. A span counts as "whole" when every word was written by this run and the words are contiguous in stream order.
  - **Corrected predicate: 3,436,020 cases, 0 false accepts, 0 false refusals.**
  - **Unfixed predicate: 61,380 false refusals, 0 false accepts.**
  - Coverage: both track lengths (6,334 and 6,392); run lengths of 1, 541–543, 3,000, 6,333/6,334/6,335, 6,391–6,393, 6,815, 12,667–12,669, 12,783–12,785 and 19,003 words; ten start positions, including mid-sector ones.
- **The cases you asked for:** a run shorter than a revolution is unchanged. Exactly one revolution gives the same result as before. 1.076 revolutions accepts the trailing sector. Near two revolutions, the span starting at position 6,333 is accepted correctly. A run starting mid-sector is refused by the first clause.
- **Interrupted by eject:** `am_drive_eject` decodes before it drops the medium (`am_drive.c:1064`). With a truncated saturated run (for example 6,500 words), the torn trailing sector has the seam inside it and is refused. That is correct.

## 2. Same-family check

No other defect found.
- `span_inside_run` is the only place that measures positions linearly from `wspan_first`.
- The related "gap-split run" register row did not fire: every logged run is 6,815 words.
- A sector straddling the seam leaves the ring and the medium disagreeing until the track is re-synthesised. That is the existing convention, and Kickstart's seam always falls inside its own leading gap.

## 3. Evidence, rerun on fresh libraries built from HEAD (four builds: new and Reference, unfixed and fixed)

| What | Result |
|---|---|
| Reproduction, phases 2016 / 2880 / 3456 | Unfixed: generation 7 / 7 / 6, lost blocks 1584 / 1584 / 1584+1585. Fixed: generation 8, 0 walker findings. New machine and Reference media identical in both forms |
| Same four walker findings as the card | Yes, all on block 1584 |
| 22-phase sweep, unfixed | 154 runs, **18 losses**, 14 sessions losing a sector. Split: root 9, block 885 once, track 144 eight (matches Gate 1's correction of Gate 0) |
| 22-phase sweep, fixed | 0 losses, generation 8 at every phase, media identical at every phase |
| Thirty makedirs, unfixed | 71 runs, 11 losses, generation 60 |
| Thirty makedirs, fixed | 0 losses, generation 71, 53 directories (23 + 30), walker clean; both trees identical |
| No-write, corrected trees | All three titles: runs 0, generation 0, diskette hashes unchanged |
| `check_citations.py` | Rerun: **PASS**, 7,485 checks |
| My own spot checks | ADR line citations; the AHRM DKWDB/DKWEB quote against ADCD node01AA |

I did not rebuild the exporters for T-GOLD/T-BAR. The "unaffected by construction" argument holds on what I did run: with no write run, `span_inside_run` is never reached, so fixed and unfixed builds execute the same code.

## Boundaries touched

- **Layer Responsibility, No Leakage, HAL, Component Isolation, No Hidden Coupling:** none touched. One function changes in the drive, inside the bus process; no header and no field change.
- **State Ownership:** unchanged.
- **Scanline determinism and the barrier contract (§28.5/§31.4, new machine):** preserved. The decode stays at the same word boundary in the bus process.
- **v1.3 cycle-level rules (Reference):** preserved. The test is evaluated at the same colour clock, adds no state, and changes no timing.

## Conditions

- **C1 (§6.4): Context 1's argument that the board's counters clear the host half does not hold.** `adr_0061_a2.md:21`, relied on at `:8`.
  - The card file `d433aa93…` is not the end state of the captured session. The next boot loaded `1d62d09e…` (`logs/r0528_P1.log:138`), session 2 wrote nothing (`gen=0` throughout), so an uncaptured later reboot wrote the card again. Its nine changed blocks mix sessions.
  - "Root decoded twice (once per makedir)" is contradicted by the host's own logs: block 880 changes in runs 1, 3, 5 and 7 of `logs/r0531_new_min2.log`, and `r0531_new_full2.log` shows generation 8 for two makedirs.
  - Fix: rest the exoneration on the host reproduction (the loss is in the medium with no card, with the same four findings) plus `gen` = `wt_sectors` and `wt_failures=0`. Disclose the session mix and record this as a correction to Gate 0's S1/S6.
- **C2: "the card's own state reproduced exactly" is overstated** (`:159`, `:29`, and the state file's line 86). The walker signature reproduces exactly; the block allocation does not. On the card `B` is at 1573 and 1585/1586 are bitmap blocks; on the host `B` is at 1585 and the bitmap at 1586.
- **C3: the loss census as specified cannot see this defect.** `lost_sector.md:53` (T-SWEEP), `:54` (T-MAKEDIR), and the triggers at `adr_0061_a2.md:146-147`. A census that uses "a replica of the **corrected** predicate" reads **0 on unfixed code**: I measured 0 at all 22 phases and 0 on thirty makedirs, in both trees, against 18 and 11 real losses. The census must be independent of any predicate: a loss is a valid sector whose 542 words are the newest and contiguous in stream order, and whose content the medium does not hold after the decode. Gate 0's `phys` flag is also too coarse: it treats every sector of a saturated run, seam-straddlers included, as written by the run.
- **C4: state the §28.5/§31.4 checks in A2 itself**, as ADR-0023 A1.D5 did, and add a two-run determinism check of the corrected Reference on a writing workload (T-REPRO run twice). Cite Roadmap v2.1:278 alongside §2.3.1, as A1.D5 does.
- **C5: "What does not change" needs one honest sentence.** On any writing guest, the new machine's per-line stream hash changes (`line_drive_tap`, `am_machine.c:961-970`, folds every applied sector), and `bad_sectors` (hashed at `:1247`) can differ. R-0061-DUAL's scope should widen from "tests running both trees" to "any recorded expectation over a writing guest". Candidates to check: R0525's `test_disk_io_diff.c`, `test_refexport_m2.c` and `r0525_rxhead_core_ref`; R0529's `test_swap_diff.c` and `run_rom_crossing.sh`; R0522's board-hash tests.
- **C6: the board sitting (§7, `lost_sector.md:95`) cannot be carried out as written.** A disk built by `mkss.py` has no `LoadWB`, so step (e) "Workbench reaches its desktop" cannot happen, and the reboot re-runs makedirs that will fail on names that already exist. Specify the exact script, which must fit the 806-byte limit, and record its sha256 before the sitting.
- **C7: text fixes.**
  - `lost_sector.md:83`: the "if Q1 is no" sentence both drops and keeps the Reference forms of T-PRED and T-REPRO.
  - H-DM1's register row (`:146`) names owner R0531 but has a trigger that outlives the release; name a successor owner. The release document calls the seam row "R-0061-SEAM", a name the ADR does not use; align them.
  - Amends should also annotate ADR-0061 `:585` ("quiet = 1 … every decodable guest write is in `bytes`"), `:17-18` ("no bad sector") and `:702-703`. All three read as proof that nothing was lost, but no counter could see a refused sector.
  - Context 5 should cite DKWEB's positive sentence ("causes a selected drive to start writing data … onto the disk", node01AA) and RKRM node015B's sample read, which shows a written track read back with all eleven sectors including the last one. Both strengthen Q1.

## Notes

- **Reference handling** follows R0530's procedure in full: one new patch, applied strictly; the manifest regenerated; a README row; the guard already loops over every patch (`check_reference_frozen.sh:42,62`); a new tag with the old ones kept; `golden/` untouched. The candidate patch applies strictly to `8aa205e5` plus R0530's patch.
- **Q1** is fairly framed as your decision, with an honest "if no" (Alternative B). Q3–Q5 are fair. Q2 needs C2's correction.
- **Consequences for diskettes already written** are honestly graded: the loss rate depends on the workload, and the measured and inferred parts are labelled as such.
- `check_citations.py:723` contains a check that can never fail (`… or True`).
- I deleted the `__pycache__` my scratch scripts created under `gate0_scratch/`; the tree is clean.

**Documents reviewed:**
- /home/francesco/projects/Aminds/releases/R0531_Lost_Sector/docs/adr_0061_a2.md
- /home/francesco/projects/Aminds/releases/R0531_Lost_Sector/specs/lost_sector.md

---

## Dispositions

*(applied in A2 revision 2; see below)*
