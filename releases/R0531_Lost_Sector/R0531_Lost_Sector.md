# R0531 — Lost Sector: the last sector of every Kickstart 1.3 track write is refused by the drive's decoder

**Revision 2, 2026-10-08.** Updated after the blind Gate 2 attempt 1 (Opus; PASS WITH CONDITIONS C1–C7, `docs/gate2_blind_review_1.md`): the amendment `docs/adr_0061_a2.md` and the specification `specs/lost_sector.md` are revision 2; the Gate 0 record is corrected in place, marked; the Result below carries the corrected statements (C1, C2, C3).

**Model in force for this step: Fable 5.1** (`claude-fable-5-1`), the `gate-deep-investigation`
subagent on its frontmatter model — no fallback in this invocation. **Recorded (rule 14):** the first
attempt of 2026-10-07 died on an authentication error before writing anything. **Effort:** the
harness default — neither settings file sets an `effortLevel` for this model (`~/.claude/settings.json`
has one for `claude-opus-5-5` only; the project file holds `permissions` and nothing else).

**Gate 0 opened and done 2026-10-07.** Research only: no `src/`, `include/`, `tools/`, `tests/`, ADR,
Manifest, Roadmap or `reference/` edit; nothing committed; ADFs and ROM read in place or as scratch
copies, no content byte quoted; logs `logs/r0531_*`. Tree: HEAD `7b25ef90`; host libraries
`build-r0528/` (`d5420e39…-dirty`; the drive source is functionally identical in both trees and
unchanged since R0467 apart from R0517/R0521's taps). Full evidence: `docs/gate0_research.md` (S1–S8);
instruments `docs/gate0_scratch/`.

**The finding** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:86`; Francesco's sitting of 2026-10-07,
`logs/r0528_P1.log`, kernel `r0530-bench`): after `makedir df0:A`, `makedir df0:B` on a fresh
`Wb13_1.adf` (`921ccb7e…`), the card's diskette (`card_wbtest_p1.adf`, `d433aa93…`) has the root's hash
slot 6 pointing at block 1584 while 1584 still holds the original content; 1585 and 1586 on the same
track changed; R0529's sitting from the same two makedirs had 1584–1586 all changed.

## Result

1. **Reproduced on the host, on both machines, deterministically** (S2–S4). A scratch copy of the disk
   whose startup-sequence runs the two makedirs shows seven track writes (root, header, root per
   makedir; bitmap and root at the lazy flush). **Every Kickstart 1.3 track write is 6,815 words, 1.076
   PAL revolutions** (ADR-0061 already records this, H-DM1), so every run saturates `wspan_len` — and
   **in every run the model refuses exactly one valid sector: the last one in the write stream**. The
   refusal is silent (D5.3: "neither applied nor counted", so `bad_sectors` stays 0) and becomes a
   loss only when that sector's content changed; which sector is last rotates with the phase, so the
   loss is intermittent at **≈ 1/11 per track write** (18 of 154 runs over a 22-phase sweep; 14 of 22
   two-makedir sessions lose at least one sector; 11 of 71 runs over thirty makedirs, the root block
   four times). **Phases 2016 and 2880 lose exactly block 1584, `A`'s header, with 1585 and 1586
   applied (phase 3456 loses 1584 and 1585): the card's walker signature, reproduced exactly; its block allocation is not** (`B` at 1573 and two bitmap blocks on the card, `B` at 1585 and the bitmap at 1586 on the host; `logs/r0531_sweep_new_w2016.log`). **The census is independent of any predicate** (revision 2, C3): unfixed 18 losses over 154 runs and 11 over 71, fixed 0, both trees (`logs/r0531_census_*`). The new machine and the Frozen
   Reference produce byte-identical media in every experiment: **the Reference has the defect**.
2. **Localised** (S3): `span_inside_run`, `src/machine/am_drive.c:306-311` (same in `reference/`).
   Its first clause measures the sector's offset linearly from `wspan_first` and compares it with
   `wspan_len`, which saturates at one revolution; the last sector's sync sits at stream offset 6,272,
   `6,272 + 542 > 6,334`, refused — although its 542 words are all in the ring, the newest at every
   position, contiguous in stream order, and clear of the seam (the second clause passes it). It is
   "wholly inside the closed run" in ADR-0061 D5.3's own words; the saturated-case arithmetic is what
   is wrong. The existing seam test writes 6,934 words of `$AAAA` with no sector in them, so it never
   asserted that a saturated stream's trailing sector is applied. **Minimal fix, demonstrated on
   scratch copies linked ahead of both libraries** (S5, `docs/gate0_scratch/span_inside_run_saturated.patch`):
   apply the first clause only when `wspan_len < len` — one condition; thirty makedirs then end with 0
   losses, 30 directories, bitmap and tree in agreement, both machines identical; unsaturated runs are
   untouched; the goldens are unaffected by construction (the Workbench boot arms no write).
3. **The alternatives** (S6): the host half is exonerated by the host reproduction (the loss is in the medium
   with no card at all, both machines, the same four walker findings) and by the board's counters `gen` = `wt_sectors`
   (10 = 10), `wt_failures` = 0 — **not** by the card's file, which mixes sessions (an uncaptured reboot wrote it again), and
   **not** by the earlier "nine blocks plus the root decoded twice" arithmetic, which is withdrawn (revision 2, C1); the
   unflushed-buffer reading is excluded for the makedirs (every write lands within seconds, before the motor-off Francesco waited for).
   The card also shows a later flurry of Workbench writes (per-directory `.info` name-list files, the root's rewritten with `Shell`
   dropped — the missing icon) whose end state is consistent with one or two further last-sector losses [inferred, not reproduced]; not load-bearing.
4. **Scope and governance.** A **defect release under Manifest §28.3**, governed by **ADR-0061**
   (D5.3's inside test for a saturated run; its Register row "a saturated run's seam … neither applied
   nor counted — trigger: a guest write longer than one revolution losing a sector" has fired, though
   not at the seam — a numbered amendment or an in-place correction of D5.3's implementation note, for
   Gate 1 to draft and Francesco to ratify). **The Frozen Reference must be corrected too**, by the
   procedure ADR-0023 A1.D5 established and R0530 exercised (Manifest §2.3.1/§2.3.2: base `8aa205e5` +
   `reference/corrections/`, a second patch, the README list, `check_reference_frozen.sh`'s loop — the
   R-0023-REFID row's trigger — a new tag with the old kept, `golden/` untouched). **ADR-0068 A2,
   ADR-0071 and ADR-0059 are not implicated** (publish, swap and storage carry what the medium holds).
   Tests to add in this release's own `tests/`: a saturated run with the real layout (a leading gap,
   eleven sectors, 6,815 words) asserting all eleven applied and `generation` moving eleven times; the
   same stream at several phases, including one whose last sector crosses word 0; the seam test kept;
   a guest-level check (Kickstart 1.3 makedirs on a scratch copy, the OFS walk clean, both machines).
   Not architectural: no new machine state, one predicate's arithmetic; **no Gate 2 escalation
   recommended** beyond the ordinary blind review of the ADR text.

**Points for Francesco.** (1) Adopt the fix on this evidence (host, both machines) with the Reference
corrected by base-plus-patch, as for R0530 — or require a board repeat first. (2) Whether R-WB1's
September occurrence and any earlier "diskette damaged after writes" observation should be re-read in
this light (hypothesis). (3) `card_wbtest_p1.adf` is structurally damaged; the sheet's next sitting
should start from a fresh copy.

## Gates

| Gate | Status |
|---|---|
| 0 | **DONE 2026-10-07** (Fable 5.1, harness-default effort) — the findings above; `docs/gate0_research.md` (S1–S8), `docs/gate0_scratch/` (harness, startup-sequence editor, OFS tools, the scratch fix as a patch), logs `logs/r0531_*` |
| 1 | **DONE 2026-10-07** (Sonnet 5.5, harness-default effort) — `docs/adr_0061_a2.md` (Amendment A2 to ADR-0061, **PROPOSED**, revision 1: the corrected saturated-case test, the Reference correction put to Francesco as Q1 with the recommendation to correct, consequences for diskettes already written, Register, five questions); `specs/lost_sector.md` (the one-condition fix in both trees, truth table P1–P13, tests T-PRED / T-RUN / T-REPRO / T-SWEEP / T-MAKEDIR / T-NOWRITE / T-GOLD / T-BAR / T-REFGUARD, mutants, Gate 4, board sitting); `docs/check_citations.py` (exit 0); `docs/gate1_evidence/` (the candidate patches, applied strictly in a scratch tree; the goldens reproduced byte for byte by the corrected Reference; the fixed 22-phase sweep; the no-write runs; the card walks). Nothing in `src/`, `reference/`, `tests/`, `golden/` or the ADR itself was touched |
| 2 | attempt 1 PASS WITH CONDITIONS (C1–C7, Opus), applied as revision 2; **RATIFIED by Francesco 2026-10-08** ("[ra]tifico A2 ad ADR-0061, Q1–Q4 sì"; tree `235eea2e`); applied to ADR-0061; history `docs/adr_history.md` |
| 3 | **DONE 2026-10-08** (Sonnet 5.5) — the corrected `span_inside_run` in both trees, the Reference by its second recorded patch (`reference/corrections/R0531_last_sector.patch`, sha256 `aa855b40…`); T-PRED, the reproduction, T-SWEEP and T-MAKEDIR with the independent census, T-GOLD/T-BAR, T-NOWRITE, T-DET pass; mutants ML0–ML9 killed; ctest 221/221; `verify` 31,211 `[PASS]`, 0 `[FAIL]`; images 40/0; one `sort` added to `check_reference_frozen.sh` (two patches listed in different orders); the board disk a recipe in docs; orchestrator mutation (`<` → `<=`, the defect restored) killed by T-PRED and T-RUN — `docs/gate3_implementation_notes.md` |
| 4 | **host DONE 2026-10-08** on the committed tree `2e6f0aac` (tag `frozen-reference-r0531`): R0517 `acceptance.sh` — Oracle frames and progress PASS at ε = 0 on the three titles, BARRIERS identical; `check_reference_frozen.sh` PASS with two patches; `verify` 31,211 `[PASS]` lines, 0 `[FAIL]`; images rebuilt at `2324abd3` (src identical to `2e6f0aac`) — `r0531-hash` (912,712 B, `0eb37cc8afe86e78…`) and `r0531-bench` (891,396 B, `d337b6f219b159ca…`, `disk=wbtest.adf`), boot check 40/0 each; **the sitting's `r0531-bench` was rebuilt at `e5b3c7bd` (R0532 included, cumulative): 892,172 B, `43f04101d7f5678a…`**; the test diskette built by `mk_board_disk.py` at `~/Amiga_Floppy/r0531_test.adf` (sha256 `a450c571…`, as recorded); **Board: the write-then-reboot repeat on the specified disk**, batched with R0532's sitting; **board PASS 2026-10-08** (`docs/gate4_board_sitting.md`): walker 33 dirs 0 findings, `gen` 26 = `wt_sectors` 26 = host 26, `wt_failures` 0, second boot to the desktop with no write, hash unchanged |
| 5 | **FROZEN 2026-10-08** — R-0061-BOARD closed by the board repeat |

## Register (proposed rows, for the state file)

- **R-0061-LAST**: the last sector of a saturated write run was refused by `span_inside_run`'s linear
  clause (this release); closes when the fix and its tests are frozen in both trees.
- **R-0061-SEAM** (the existing row, `docs/adr/0061-drive-and-medium.md:827`; the ADR's Register names it so, revision 2): trigger fired 2026-10-07;
  re-worded — the seam clause stands, the linear clause was the defect; owner R0531, then the Independent Components register.
- **H-DM1** (`docs/adr/0061-drive-and-medium.md:808`): trigger fired; owner R0531, then the Independent Components register (revision 2: a successor owner).
- **R-0061-DUAL**: widened to any recorded expectation over a writing guest; the candidates the review named are checked (`docs/adr_0061_a2.md`, "What does not change").

**Model recommendation for Gate 2 (Gate 1, for the orchestrator).** Rule 13's trigger (new architecture or new CPU state) is **not** met: one condition, no new state. By the policy Gate 2 would stay on Sonnet. **Recommend Gate 2 (the blind review) on Opus** as an explicit, recorded rule-14 deviation, for the reason R0530's Gate 2 ran on Opus: the change corrects the Frozen Reference, and the amendment states consequences about users' data and a reading of Manifest §2.3.1 that a reviewer should challenge hard. Gate 3 on Sonnet (one condition, a patch and tests, all specified). The reviewer is told the defect classes of this milestone's earlier blind reviews: citations not carrying claims, overstated ratification, a harness not running the specified form, inexact quotes, unverified completeness, residuals without owner or trigger; `docs/check_citations.py` covers the mechanical ones and must be re-run, not trusted.

**Corrections to the Gate 0 record found at Gate 1** (not edits of it): `docs/gate0_research.md` S4 says phases 2016, 2880 and 3456 lose exactly block 1584; the logs show 2016 and 2880 do, and 3456 loses 1584 and 1585 (`docs/adr_0061_a2.md`, Context 2); and S4's split of the 18 sweep losses (root 11, track 144 seven) is, by the logs, root block 9, block 885 once (track 80 sector 5), track 144 eight (`docs/check_citations.py` recomputes it).

**Corrections to the Gate 0 record found at the blind Gate 2 attempt 1** (revision 2; made in place in `docs/gate0_research.md`, marked): S1 and S6 rested the exoneration of the host half on "nine blocks plus the root decoded twice = 10" and on the card's file as the end state of the captured session — neither holds (the card's file mixes sessions; the root changes in four of seven runs; C1); S4's "the board's exact symptom reproduced" is the walker signature only, the allocation differs (C2).
