# R0570: mechanical check of draft 3, after Gate 2 attempt 2

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5), the same reviewer as attempt 2. No fallback observed.
- **Input:** `r0570-gate0` at `1edc10c1`, read with `git diff 882a61c1 1edc10c1`.
- **Code anchors:** read in the review-2 tree, whose `src/` is the same.
- **Scope:** read-only. Nothing written, nothing built.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

## Recommendation: PASS WITH CONDITIONS

The two blocking findings are fixed in substance.

- **The site-A loud path** works against the clock as the code runs it:
  - `am_timing_tick` advances `cck` at the start of `enter_one_cck` (`am_timing.c:177`, `am_bus.c:108`);
  - the next entry compares C+1 (`:176`);
  - the match-time recompute refuses the stale unit;
  - the cost per colour clock is zero.
- **The `end_run` at a DF3 boundary with SEL3* high** removes the gap case:
  - `end_run` is a no-op unless a write is recording (`am_drive.c:482`);
  - the restated consequences match the code.

The nine conditions are applied, apart from two residues; the new text added two defects. That gives the five conditions and six notes below, all text edits. Only C3-3 bears on what reaches Francesco: it must be fixed before his sheet goes to him. This is a recommendation for his approval, not a gate pass.

## CONDITIONS

- **C3-1. The `end_run` belongs to the drive.**
  - Problem: `adr_0091_draft.txt:76` says "the bus calls end_run". `end_run` is static in `am_drive.c` (`:480`), and the spec has it right: the bus passes `live_sel = 0` and the drive calls `end_run` (spec 4.4 `:45`, 5.5b.2 `:58`).
  - Fix: reword `:76` to match the spec.
- **C3-2. The timed re-measure in 12.7 uses the wrong base.**
  - Problem: spec `:112` and Release Document acceptance 4 name "refexport (base)". That binary is the Frozen Reference's exporter (`CMakeLists.txt:2190-2194`). The 2026-11-16 base was `tools/refexport` with `RX_NEW_MACHINE` (`experiment_results.txt:38`).
  - Fix: the base is `refexport_new`, measured against `refexport_xd --machine-profile a500_pal` and `a500_pal_df1_df3`.
- **C3-3. `ratifica.md` is not neutral on R0561.**
  - Problem: `:50` gives (b) "nessun legame con R0561", and `:61` lists the R0561 obligation as a cost of (a) only. That contradicts ADR `:126` and spec 5.2 `:52`. DF3's live read under (b) is one of the two new per-run callers whose exact-copy cost the release landing second must measure, and PB4-PB6 are owed under either option. The question as shown to him had the same imbalance.
  - Fix:
    - give (b) "un obbligo più piccolo con R0561", and (a) "un obbligo in più" (the PB6 watch);
    - add a defect 3 to `risposte.md`.
- **C3-4. Context 3 states an inference as fact.**
  - Problem: the parenthetical "an alternating pattern is its own inversion shifted by one bit, so it cannot discriminate" (`adr:30`) is ungraded and wrong. With the MSB-first 32-bit frame (node0111 `:25`; node01AB `:31-32`), $5555 5555 and $AAAA AAAA do discriminate, and node01AB (`:53-55`) and disk.h give them different meanings.
  - Fix: delete the parenthetical. The sentence's own claim stands without it.
- **C3-5. One "one line" is left over.**
  - Problem: spec §11 `:101`.
  - Fix: write "except 1.3's option and its definition block".

## NOTES

- **N3-1.** Stale revision labels: spec `:1` and ADR `:7` still say revision 2.
- **N3-2.** The call at spec 6.1 `:65` has four arguments; the 4.4 signature has five. Write `live_sel` in the call: -1 for DF0-DF2, the live SEL3* for DF3.
- **N3-3.** Consequence (1) is imprecise in two cases:
  - at RESET, a pending timer-made fall is lost, not latched;
  - a fall after a timer-made rise is lost.

  Suggested wording: "latched at the next PRB/DDRB write only if the select stored at the last event is high and the live select is low then; otherwise lost". It goes in ADR `:78`, spec `:57`, `ratifica.md:46`, `risposte.md` defect 2 and the R-XD-PBON rows.
- **N3-4.** ADR D7.3 `:105` omits `external` and `unit`, which spec 8.4 hashes. Align the ADR, since the ADR wins.
- **N3-5.** `ratifica.md`:
  - `:49`: the exporter shows the counters on the PC only; on the board the reader is P3's obligation.
  - Section 1 should name the `src/hal/rpi4/CMakeLists.txt` option block and the R0561 obligation, both of which the ratification approves.
- **N3-6.** An XD-ON board image must announce itself. Any `_img_cfg` token goes above `src/hal/rpi4/CMakeLists.txt:479` (warning at `:464-467`). This is P3's obligation, not R0570's.

## Checks that passed

- B2-1 and B2-2, as described above. Consequence (2)'s "at most 111 colour clocks" is right.
- **C2-1, the identity method.**
  - R0566's header (`build_identity_r0566.sh:6-11`) carries the claim the citation makes.
  - The board build has no `-g`.
  - `.note.gnu.build-id` is dropped on the host.
- **C2-2 to C2-9:**
  - the definitions reach every unit (`:843-847`), PUBLIC on the host;
  - `twosel` counts serving units only;
  - the counters' footer line;
  - the unattached lines;
  - the ADR-0022 row;
  - the ADR-0061 anchors `:1309`, `:1416`, `:1444`, `:1560`, `:1566`;
  - `external` and `unit` hashed;
  - `risposte.md` verbatim, with defects 1-2.
- **N2-1 to N2-12**, re-checked at their anchors.
- **`ratifica.md`**, apart from C3-3: the claims are scoped to the runs, both options carry their costs, the recommendation is marked.

## Not verified

- Whether ld's build-id covers the DWARF ([INF]; one build pair settles it).
- The order of `add_compile_definitions` relative to target creation. The precedent at `:843-847` works.
- The cost of R0561's exact copy.
- Anything at runtime.
