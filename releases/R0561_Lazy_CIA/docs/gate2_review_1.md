# R0561 Gate 2 - Architecture Review, attempt 1 (blind)

**Under review:** ADR-0022 Amendment A1, draft revision 1 (`releases/R0561_Lazy_CIA/docs/adr_0022_a1_draft.md`), with the Release Document, the Gate 0 findings and evidence (`docs/research/r0561_lazy_cia/`) and the questions (`releases/R0561_Lazy_CIA/docs/domande_ratifica.md`).
**Trees read:**
- R0561: worktree `/home/francesco/aminds-build/r0561-wt`, branch `r0561-gate0`, head `c6d5f670`. Its `src/`, `include/`, `tests/` and `tools/` equal `ea11ce18`'s.
- R0559: worktree `/home/francesco/aminds-build/r0559-wt`, branch `r0559-gate0`, head `d50031f7`. `src/` and `include/` are identical to `7bb9df81` (`git diff --stat 7bb9df81 d50031f7 -- src include` is empty). An untracked `releases/R0559_Lazy_Audio/docs/gate3_implementation_notes.md` is present, so R0559's Gate 3 may still be running. Every R0559 line number below is at `d50031f7`, which is the same as `7bb9df81` for code.

**Reviewer:** `gate-architecture-review` on Opus 5.5 (the Gate Model Policy's escalation model). The Machine Timing override does not apply. The effort level cannot be observed from inside the subagent.
**Method:** reading only. Nothing was built or run, and no ROM or ADF byte was read. Line numbers are `file:line` at the heads above. Draft lines are cited as `draft:N`, findings lines as `findings:N`, domande lines as `domande:N`.
**Authority:** this is a recommendation to Francesco. Gate 2 approval is his.

---

## 1. Verdict

**BLOCKED.** There are four blocking findings (B1-B4) and seventeen non-blocking ones (C1-C17).

**The mechanism is sound.** The (debt, left) form of the prototype is exact by everything I could trace:
- the observation set in `src/` is closed;
- L1, L2 and L3 hold;
- the M12 and M20 equivalences are true;
- the dependency direction is legal;
- no pointer enters `am_chipset_t`.

**What blocks is the ratifiable text and the record:**
- **B1.** The stacked form of `am_chipset_state_equal` that the draft prescribes would compare R0559's representation fields. That contradicts ratified ADR-0041 A1.
- **B2.** Invariant 5 is false after `am_machine_reset` for the correct design. The Gate 0 harness silently does not check it there. This is R0559 attempt 2's R2-B1 again.
- **B3.** Several gain and measurement claims do not carry their citations, including one put to Francesco in the questions.
- **B4.** His recorded R0559 answer "Q3 b" is rendered as a verbatim quotation he never gave. The rendering drops the clause that bears on this release.

Each blocking finding is a text fix, and none changes the design. A re-attempt can be checked largely by diff, plus one harness re-run for B2.

---

## 2. What is genuinely new

1. **A second deferred state in the bus process,** after ADR-0041 A1. **Unlike R0559's, its deferred quantity is software-readable:**
   - the counters (node0133: "data read from the timer is the present contents of the timer counter");
   - the one-shot START bit (node0146/0148: "automatically reset (= 0) when underflow occurs during one-shot mode");
   - PB6/PB7 under PBON (node0135, node0136);
   - the ICR data bits (node0142).
2. **Deferred events, not only a countdown between events.** A *disabled* source's underflow is deferred with all its effects: the ICR data bit, the reload, the toggle, the pulse and the one-shot stop (draft:23). R0559 deferred nothing but the period counter between arcs, and its A1.5 (1) states "every event evaluated at its exact colour clock". This is the one architectural novelty that is not a re-use of R0559's pattern (C1).
3. **A changed access path.** The 68000's CIA accesses go memory -> chipset (pay) -> CIA (draft:65-68). This amends ADR-0022 D3's "memory calls into the CIA" (`docs/adr/0022-cia-8520-pair.md:96`).
4. **A non-mutating exact view of a whole sub-struct** (`am_chipset_cia_exact`: a copy advanced by the debt), used by the barrier hash, `am_chipset_state_equal` and the drive's pin read.

The draft states 1, 3 and 4. It states 2 as a decision, but not as a departure from the discipline it cites (C1).

---

## 3. Priority order (Manifest v2.2 section 7.3) and the constraint above it

- **Scanline determinism (above the order).** Kept. The debt counts `am_chipset_tick` calls with `cck % 5 == 0`. No clock value is stored or read, and nothing depends on thread state (draft:38, D7.1). Manifest section 17.3, "Interrupts within the line" (`Aminds_Development_Manifest_v2.2.md:1980`), is satisfied for every *enabled* source: L3, and invariant 4 checked at every colour clock. For a *disabled* source, its ICR data bit is set at the payment, not at its colour clock. That is exact at every observation, and is licensed by his R0545 Q1 reading of section 4.4 (draft:8). The draft should say so where it defers the event (C1).
- **Historical fidelity.** Untouched. `am_cia_e_tick` stays the only code that executes an underflow, and the Reference is untouched.
- **Architectural correctness.** The mechanism is correct by reading (section 5). The defects are in the proofs' statements and in the stacked comparison (B1, B2).
- **Performance.** On the board, an ESTIMATE of about 1 % of core 0 (0.5-1.6 k cycles a line, no floor). On the host, not established: the prototype alone reads +2.3 / +2.1 / -1.4 / +2.1 % (`evidence/ab_summary.txt`), and -0.7 to -2.9 points on top of R0559's prototype. The gain is small. Under v2.0's order, Performance outranks Maintainability, so a small real gain can justify the cost. Whether it is real is the board's to say (Q1, Q3).
- **Maintainability.** The real cost, as at R0559:
  - every future change to the 8520 model must respect a horizon, five invariants and an eight-row observation table;
  - two deferred states now share `am_chipset_state_equal`, the struct's tail and the size pins.
  The structural check is the right mitigation, but its text must match the code (C3, C4, C5).
- **Reproducibility and development convenience.** Unaffected.

---

## 4. Boundaries touched

- **Section 14.2, Layer Responsibility.** All mechanism code is in `src/machine`: `am_cia.c` (two new pure functions), `am_chipset.c`, `am_memory.c` (two call sites) and `am_machine.c`. The HAL is touched only by the size pins.
- **Section 14.3, No Leakage.** New public surface:
  - `am_cia_advance`, `am_cia_horizon` (`am_cia.h`);
  - `am_chipset_cia_read`, `am_chipset_cia_write`, `am_chipset_cia_exact` (`am_chipset.h`).

  The payment stays `static`. The read and write entries take a raw `am_cia_t *` beside its owner (C9).
- **Section 14.4, HAL boundaries.** No HAL behaviour changes. `guest.c:906, 1166` read PA1 (`pra`, `ddra`, `port_a_input`), which is not deferred. `main.c:2334` binds the keyboard's pointer, whose use (`am_kbd_model.c:146-191, 483-487`) reaches only `am_cia_serial_input`, `am_cia_serial_phase` and `am_cia_sp_pin`. None of those reads a deferred quantity: the serial input reads `cra` bit 6 (`am_cia.c:347`), which no underflow writes (`timer_step`, `am_cia.c:99-123`, clears START only).
- **Section 15.6, State Ownership.** The chipset owns the two fields. No second copy of the clock is introduced; that is the stated reason for rejecting P1, which was right (A1.3 (A)).
- **Section 16.2, Component Isolation.** The CIAs remain core 0's. Grep: no `src/machine/am_denise.c`, `am_paula.c` or `src/hal/rpi4/smp_*` file calls a CIA function or names a CIA member. No cross-core traffic is added.
- **Section 16.3, No Hidden Coupling.** Two couplings, both named in D7.3:
  - the CPU's access lands after the clock's tick (ADR-0061 `0061-drive-and-medium.md:1223`, quoted correctly);
  - a barrier may follow a CPU write with no E tick between.

  O3's pay-write-arm order covers both.
- **ADR-0022 D2 (no pointer in the chipset).** Held: the two fields are `uint32_t`, and P1's per-CIA clock pointer was rejected for exactly this reason (draft:143).
- **ADR-0022 D3 (dependency direction).** memory -> chipset -> CIA is the direction this family already uses: `am_chipset_disk_sense` and `am_chipset_custom_strobe` are called from `am_memory.c:611-614` and `:451, :693`, and their comment calls it "the ratified direction for this function family" (`am_memory.c:601-602`). There is no cycle, and the CIA never calls up.
- **ADR-0022 D4 (statelessness).** The phase stays stateless (`cck % 5` is kept). The amendment adds resettable representation state beside it (C15).

---

## 5. The seven questions

### Q1. Exactness: is every observation bit-identical to the Reference, and is the set closed?

I traced every reader and writer of `am_cia_t` state at `ea11ce18`. Grep for `cia_a`, `cia_b`, every `am_cia_*` entry and every deferred member name over `src/`, `include/`, `tools/`, `tests/` and `releases/*/tests/`, with the sites read.

- **68000 reads and writes.** `am_cia_read` and `am_cia_write` have one caller each (`am_memory.c:623`, `:700`). The Copper and the Blitter cannot address `$BFxxxx`. `cia_for_cycle` (`:250-271`) selects at most one chip. Pay-then-read is exact: an ICR read clears `icr_data` and `irq_line`, which are not premises of the horizon. Pay-write-arm is exact.
- **The PRA read's disk-sense update** (`am_memory.c:611-614` -> `am_chipset_disk_sense`, `am_chipset.c:3400-3419`). It reads PB3 through `prb_read`. PB3 is not a PBON bit, so the stored view gives the exact bit.
- **Underflow and interrupt delivery.**
  - `irq_line` is set only by `icr_raise` (`am_cia.c:77-85`) and by an ICR mask write (`:670-684`). It is cleared only by an ICR read (`:537-548`).
  - A disabled source's `icr_raise` cannot set it, so invariant 4 is true. The mask changes only at an ICR write, which pays first.
  - SP (`serial_shift_bit`), FLAG (`am_cia_flag_input`) and the alarm (`am_cia_tod_tick`) commute with a deferred TA/TB bit (both are `icr_data |=`, and the line depends on `icr_data & icr_mask` only).
  - **The INTREQ latch** reads `irq_line` every clock after the CIA block (`am_chipset.c:8114-8124`), so an enabled underflow's tick, which is always evaluated, reaches INTREQ at the same clock as in the Reference.
- **The chain feed.** `am_cia_horizon` (prototype) treats Timer A as a candidate when Timer B runs in INMODE 10/11 with TB enabled. Every A underflow is then evaluated, which is conservative.
  - A disabled chained B is fed inside `am_cia_advance` by the reference `am_cia_e_tick`.
  - INMODE 01 never steps, and Timer A with INMODE = 1 never runs, which agrees with `am_cia_e_tick` (`:168-190`).
- **TOD.** `am_cia_tod_tick` reads `tod`, `alarm` and `tod_running` only, not deferred state.
- **The per-line hash and barrier.** `am_machine_line_barriers` (`am_machine.c:1418-1460`) runs on the bus thread after a step and hashes the current chipset once per closed line (`line_barrier`, `:1232`; group 4 at `:1297-1300`). The exact view is exact there, whether or not a write preceded it in the same step, because O3 paid before and re-armed after.
- **`am_chipset_state_equal`.** At `ea11ce18` it is the whole chipset except `den_rec` (`am_machine.c:1578-1585`). It is used only by tests: 23 files, and no caller in `src/` or `tools/`. Its stacked form is B1.
- **Reset.**
  - `am_chipset_reset` re-initialises both CIAs (`am_chipset.c:977-981`). Every timer is stopped and `pb_pulse = 0`, so a stale debt is a no-op and M12 is equivalent.
  - `am_machine_reset` then runs the reset sequence to `cck == 20` (`am_machine.c:258-271`) (B2).
  - The RESET instruction reaches `am_chipset_reset` (`:682`) and then P3 (`:736`), with debt 0.
  - `/KBRST` reaches `am_machine_reset`.
- **The drive's pins** (`am_chipset_disk_drive_pins`, `am_chipset.c:3440-3462`, `const`). They are read only from `am_drive.c:792` via `am_bus.c:1066`, at P1/P2 (`am_memory.c:731-734`, after the write, so the debt is 0) and P3 (after the reset, so the debt is 0). They are exact even on the stored view. The draft's move to the exact view (O4) is robustness, as it says.
- **The cores schedule.** Core 0 only. Line barriers run on the bus thread, and nothing else reads the CIAs.
- **Tests that read CIA fields directly.** My grep for `cia_[ab].(ta|tb|cra|crb|icr_data)` finds 34 hits in 7 files. Six are `ta.latch` or `tb.latch` reads (`test_machine_cia.c:389, 392, 399, 713`; `test_machine_interrupts.c:831, 850`), and latches are not deferred. That leaves exactly the 28 deferred-field sites in 7 files the findings report (findings:126). R0530's suites read `irq_line` and `icr_mask`, which are not deferred.
- **Tools.**
  - `tools/refexport/refexport.c:440` binds the keyboard to `&s->m.chipset.cia_a`, the same alias as `main.c:2334`.
  - No tool reads a deferred field.
  - `tools/research/run_guest_hash.c` folds no CIA field.
  - No tool peeks a CIA address: the only `am_memory_read*` in `tools/` is `run_guest_host.c:90`.

**Is the set closed?** In `src/`, yes. I found no missing observer.

What the draft's D6 (a) allow-list does not name is a set of legitimate *non-observers* that name `cia_a`/`cia_b` (C4). Those are a check-text defect, not exactness defects.

### Q2. Invariants: does each hold as stated, at reset and init, and is it checked as stated?

- **Invariant 1** (draft:43) holds for the correct design.
  - At reads and writes it is checked more weakly than stated: the access's own E-synchronised colour clocks run inside `am_memory_read8`/`write8`, so the harness checks only `debt == 0` (`cia_diff.c`, `inv`, kinds 1 and 2) (C10).
  - It is not checked at all across `am_machine_reset` (kind 5 only resets the tracker) (B2).
- **Invariant 2** (draft:44) holds for the correct design at every observation. It is checked as stated. But its statement *defines* H as the value of `am_cia_horizon`, the function under test, and the harness computes it with that same function (`cia_diff.c`, `inv`: `ha = am_cia_horizon(&ea)`). So invariant 2 checks the arm and the payment against the horizon function. It cannot see a horizon function that is late (M2, M19). D3's "later is never allowed (invariant 2 is the check)" (draft:58) is therefore false about the instrument. Lateness is caught by invariant 4 and the Reference digest at the next colour clock. That is sufficient, because a late horizon that does not move `irq_line` (the line already high) is unobservable (C2).
- **Invariant 3** holds: `debt + left <= CAP` between arms.
- **Invariant 4** holds by L3, and is checked at every colour clock.
- **Invariant 5** (draft:47) is false after `am_machine_reset`, and the harness does not assert it at all (B2).

### Q3. Mutants: is each equivalence claim actually equivalent?

- **M12 (reset leaves both fields): equivalent.** After `am_cia_reset`, START is clear in both CRA and CRB and both pulses are 0 (`am_cia.c:15-53` via the `memset`). So `am_cia_advance` on that state is the identity. The only ways to start a timer are writes (`timer_started` from `timer_write_high`, the CRA/CRB cases), and a write pays and re-arms. A stale `left` only delays a cap evaluation. The text's attribution of the catch to "invariant 5" is wrong (B2).
- **M20 (tick before payment): equivalent.** If `am_cia_advance(n)` equals n applications of `am_cia_e_tick` on *every* state (L1, which the prototype's loop satisfies: `prototype_c1.diff`, `am_cia_advance`), then f∘f^n = f^n∘f = f^(n+1). Nothing observes between them, and the line is read only after both. The draft's wording, "the same sequence of the same function on the same state" (draft:120), should say this (C17).
- **M16 (cap 65,535):** correctly called not an output defect.
- **M13 (stored CIAs in the hash):** correctly shown to be visible only in group 4 (`evidence/mutant_m13_barriers.txt`).
- **M2 and M8:** correctly reported as harness-only.
- **M18:** the first M18 build read 0 of 100 seeds (`evidence/mutants.txt:17`). The rebuild reads 50 of 100 (`:24`). The findings use the rebuild and say "rebuilt". Acceptable, but record why the first build was inert.

### Q4. Does the structural check close what it says, and what must it restate from R0559's?

What it gets right:
- the four levels;
- the counted-set idiom;
- the stripped comments;
- the named blind spots;
- the order pin inside `am_chipset_tick` (no `cia_lazy_debt` before `cia_lazy_pay(`);
- the T4 mutants (a)-(n).

That is a real application of R0559's lessons. The text has three residues of the classes it says it was designed against: C3 (a count that cannot be met), C4 (an allow-list that fails on today's tree) and C5 (a prefix disposition that does not fit its cited instance).

What it must restate from R0559's real code, `tests/check_audio_lazy_structure.sh` at `d50031f7`:
1. **The tail `_Static_assert`** (`am_chipset.c:5797`). It must be restated so that it pins **adjacency**: `aud_lazy_debt`, `aud_lazy_left`, `cia_lazy_debt`, `cia_lazy_left`, contiguous and last. Pinning only `offsetof(cia_lazy_left) + 4 == sizeof` would let a member inserted between `aud_lazy_left` and `cia_lazy_debt` fall outside every range, unseen. "Restated for four fields" (draft:112) should say this.
2. **The `state_equal` ranges.** In the correct stacked form the last range still ends at `aud_lazy_debt` (B1). R0559's level (a) pins in `am_machine.c` then stay as they are: `aud_percnt_stored` twice and `aud_lazy_debt` once (`check_audio_lazy_structure.sh:156-159`). D7.5 (iii)'s "restates those counts" (draft:112) is a symptom of B1. What does change:
   - level (d)'s row `src/machine/am_machine.c am_chipset_state_equal 3 E` (`:293`), whose `memcmp` count grows;
   - a new row for `am_chipset_cia_exact`'s `memcpy`.
3. **The size pins.** More than seven files (C6).
4. **`check_hash_coverage.sh`.** Its nested-member rule counts `am_chipset_t.cia_a` as hashed when `line_barrier`'s body names `cs->cia_a` (`tests/check_hash_coverage.sh:155-158`). With the exact view it will not, so the clause must be rewritten, as D6 (d) says. Correct.

### Q5. Architecture: section 6.3 and ADR-0022 D2/D3/D4

All held (section 4). One API recommendation follows (C9).

**Is an amendment the right vehicle, rather than a new ADR?** Yes. The design is a representation change inside ADR-0022's 8520 model. No 8520 behaviour changes. It follows the discipline ADR-0041 A1.5 states for reuse, which names this amendment as its intended consumer (`releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md:176`). ADR-0061 A1 and ADR-0041 A1 are the precedents. A new ADR would split one model's rules across two records. The new access path is a one-sentence change to D3 and is put to him as Q2. **No new ADR is needed.** That is a conclusion: an amendment ratified by Francesco is itself an architectural decision record, and the ledger should count it as one.

### Q6. Citations (section 6.4)

What checks out:
- **AHRM nodes:** 0133, 0135, 0136, 0139, 014D, 0142, 0146/0148 and 0153 carry the quoted text (`/home/francesco/ahrm_adcd21/txt/`).
- **ADR quotes:** ADR-0022 D2 (c), D3 and D4 (`0022-cia-8520-pair.md:81-84, :96, :151-155`) and ADR-0061's (`:1223`).
- **R0545:** §3.4's 0.02-0.18 % and §3.3's ~18 instructions and 1.6-2.3 % of 556 (`01_findings.md:11, :166, :180`); §6.4's variant A and B readings (`:277-279`).
- **His R0545 answers** (`q_domande.md:3`).
- **R0558's figures:** 100,088 at t = 40 and 103.8 % (`releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/s1_map_reading.txt:10`); the credits at 96,969-97,446 (`reading_row1.md:14`).
- **R0559's 6.5-12.5 k** (`docs/research/r0559_lazy_audio/` findings, line 15).
- **The line anchors in `am_chipset.c`, `am_memory.c`, `am_machine.c` and `am_bus.c`.** The `am_cia.c` ranges `:125-196`, `:199-228` and `:311-341` overrun the functions by a few lines, which is harmless. R0559's `:5797`, `:1885`, `:2396-2397` and `:2808`.

What does not check out: see B3 and B4.

### Q7. The measurements and the questions

The questions are real decisions:
- Q1 is how far to carry the release, given his Q3 b;
- Q2 is an architecture change under section 6.3;
- Q3 is the sitting.

None argues against his recorded words. But the domande misquote him (B4), and they misstate the host evidence in the paragraph that frames Q1 (B3 (a)). Q3's reason slightly overclaims attribution (C13).

**Scope.** The Roadmap names SIMD Paths' objective as integer NEON in Denise and Paula (`Aminds_Strategic_Roadmap_v2.1.md:264`). R0561, like R0555-R0559, is carried in this milestone under R-SPEED-SPOOKY by his decisions, and R0559 was ratified on that footing. This is not a Gate 2 matter, but the closure audit should say it.

---

## 6. Blocking findings

### B1 - The stacked `am_chipset_state_equal` the draft prescribes compares R0559's representation fields, contradicting ratified ADR-0041 A1 D5 O5

**The text.**
- D2 declares `cia_lazy_debt` and `cia_lazy_left` after R0559's `aud_lazy_debt` and `aud_lazy_left` (draft:31).
- O6 says "on top of R0559's code the ranges are split around the two CIAs and **ended at `cia_lazy_debt`**" (draft:83).
- D7.5 (ii) says "the `_Static_assert` ... is restated for four fields and **the last range ends at `cia_lazy_debt`**" (draft:112).
- The findings agree (findings:275: "the third range ended at cia_lazy_debt").

**Why it is wrong.**
- R0559's ratified, coded `am_chipset_state_equal` ends its last range at `aud_lazy_debt` (`r0559-wt/src/machine/am_machine.c:1597-1617`, `t0 = offsetof(am_chipset_t, aud_lazy_debt)`), precisely so that its two representation fields are not compared. Its O5 calls this "the representation fields' bytes skipped" (`check_audio_lazy_structure.sh:267`).
- With the field order `[..., aud_lazy_debt, aud_lazy_left, cia_lazy_debt, cia_lazy_left]`, a last range ending at `cia_lazy_debt` **includes `aud_lazy_debt` and `aud_lazy_left`**. Two machines with equal exact audio state and different audio payment histories would then compare unequal. That is the false inequality the findings themselves warn of for the opposite declaration order (findings:275, "they would fall inside the compared range and give false inequalities").
- It would also force R0561 to rewrite R0559's pin "aud_lazy_debt once (the last range's end)" (`check_audio_lazy_structure.sh:158-159`). D7.5 (iii) plans exactly that ("the second to land restates those counts in R0559's script", findings:274), which would weaken a ratified check.

**Required.**
1. State the stacked form exactly:
   - ranges `[0, aud_percnt_stored)`, `[after aud_percnt_stored, cia_a)`, `[after cia_b, den_rec)`, `[after den_rec, aud_lazy_debt)`;
   - the four exact audio counters through `am_chipset_aud_percnt`;
   - the two exact CIAs of each side through `am_chipset_cia_exact`;
   - nothing after `aud_lazy_debt` compared.
2. State the alone form (R0561 without R0559) separately, or state that R0561 lands only on top of R0559 and drop the alone form.
3. Restate the tail assertion as adjacency of the four fields (section 5 Q4 point 1).
4. Correct D7.5 (iii) and findings:274-275. R0559's level (a) counts stay; its level (d) row for `am_chipset_state_equal` changes, and a row for `am_chipset_cia_exact` is added.
5. Add to T3 or M15 a stacked positive case: equal exact audio *and* CIA state with different payment histories of both must compare equal.

### B2 - Invariant 5 is false after `am_machine_reset` for the correct design; the harness does not check it; the evidence says it does (R0559's R2-B1, again)

**The claim.**
- Invariant 5: "After a reset both fields are 0 and both CIAs are in node0153's reset state (checked after every reset; the `RESET` instruction's chipset reset, `am_chipset_reset`, and `am_machine_reset` are both driven)" (draft:47).
- T2 binds "invariants 1-5 of D2 **as stated** at each observation, **including after every reset**", with `am_machine_reset` among the driven events (draft:119).
- The findings say: "Invariants 1-5 of the draft's D2, as stated, asserted at every observation: 0 violations" (findings:11, :206).
- They also say: "M12 ... must be seen to be caught by invariant 5" (draft:120), and "the harness's invariant 5 sees it" (findings:232, :241).
- And they claim R0559's reset defect was "answered in the draft's design from the start" (findings:292).

**The counterexample, from the code.**
1. `machine_reset` calls `am_chipset_reset` (`am_machine.c:219`), which sets (debt, left) = (0, 0).
2. It then charges the reset sequence: the vector fetches to cck 8, and `am_bus_instruction_boundary` to **cck 20** (`am_machine.c:258-271`, comment: "Reset ends at cck == 20"). E clocks fall at cck 5, 10, 15 and 20.
3. At cck 5, `left == 0`, so the tick is evaluated and armed. Both CIAs are stopped, so H = `UINT32_MAX` and `left = 255`.
4. At cck 10, 15 and 20 the ticks are skipped.
5. `am_machine_reset` therefore returns with **(debt, left) = (3, 252)**, not (0, 0).
6. "Both CIAs in node0153's reset state" is also not what the harness could check after those 20 clocks: CIA-A's TOD runs from reset (`am_cia.c:38`, `tod_running = 1`).

**The harness knew, and skipped it.**
- `machine_reset()` observes with kind 5, and the comment reads: "am_machine_reset runs the reset sequence's 20 colour clocks after the chipset reset: only I2-I4 apply". In `inv()`, kind 5 only clears the tracker (`cia_diff.c`, `inv`).
- There is **no invariant-5 counter at all**: `vi[0..3]` are I1-I4. Kind 3 (a bare `am_chipset_reset`) checks (0, 0) under **I1**'s counter.
- M12's 4,720 violations are therefore I1's, and the "node0153 reset state" half of invariant 5 is asserted nowhere.

**The same false premise in D6 (d) (iii).** Disposition (iii) says "no CIA timer started after reset, so `cia_lazy_debt = cia_lazy_left = 0` at both ends" (draft:99). For `test_timing_master_clock.c:921`, the one instance it is offered for, both fields are non-zero at both ends:
- (3, 252) after the reset;
- (43, 212) after the test's 200 colour clocks.

The prefix comparison is still sound there, but for a different reason: stopped timers make the stored CIAs equal to the exact ones, and the fields lie after `clxdat`.

**Required.**
1. Restate invariant 5 as a property the design has. For example:

   > "after `am_chipset_reset` and `am_chipset_init` both fields are 0 and both CIAs equal `am_cia_init`'s state; across `am_machine_reset`, invariant 1 holds from (0, 0) at the chipset reset, so on return `debt + left` equals the cap minus the evaluated ticks' re-arms as invariant 1 gives, and the exact CIAs are the initial state advanced by the reset sequence's E ticks and TOD ticks"

   Or simply: "invariant 5 is checked immediately after `am_chipset_reset`; `am_machine_reset` is checked by invariant 1 and the Reference digest".
2. Bind T2 to check it **as restated**, with its own counter, and to observe after every `am_machine_reset` under invariant 1, with the tracker based at (0, 0).
3. Correct the evidence sentences (findings:11, :206, :232, :241, :292; draft:120): say what the Gate 0 harness checked, or re-run it with the stated check. Re-attribute M12's catch to the check that actually counts it.
4. Restate disposition (iii)'s reason: "no CIA timer started after reset, so the stored CIAs equal the exact ones (`am_cia_advance` on stopped timers is the identity once the pulses are 0), and the fields lie outside the prefix".

### B3 - Section 6.4: gain and measurement claims whose citations do not carry them, one of them in the text put to Francesco

(a) **domande:7.** It tells him: *"Il -4 / -5 % che vedi sul PC è più grande del lavoro tolto ... e il meccanismo non è stabilito"*.
- This release's PC reading is +2.3 / +2.1 / -1.4 / +2.1 % alone and -0.7 to -2.9 points on top of R0559's prototype (`evidence/ab_summary.txt`). In the second A/B it is -1.2 % (`ab2_summary.txt`).
- The -4 / -5 % is R0545's P1 figure on another host (`r0545_bus_cia/01_findings.md:280`: "P1's host gain (−4.4 … −5.7 %)").
- domande:5 states the release's own figure correctly, so the two paragraphs contradict each other.
- Say whose figure it is, or drop it.

(b) **draft:135 (D10).** "the host's -4 to -5 % is larger than the work removed and its mechanism is not established (R0545 section 6.4; **findings 5.5**)". Findings 5.5 is the skip counters; the mechanism text is 5.6 (findings:196-198). And the figure is R0545's P1, not this design's (same as (a)). Correct both.

(c) **findings:285 (risk 1).** "~8 of 556 instructions per colour clock (1.4 %); cycles, at the board's measured IPC of 1.57 (R0545), ~1.2 k a line ... (section 5.5)". This contradicts section 8's own basis (findings:245-247: 7 of ~667, about 1.0 %, 1.55 IPC, about 1.0 k), and 5.5 does not carry the mechanism. Bring risk 1 to section 8's figures and cite 5.6.

(d) **draft:147 (A1.3 (E)).** "24.5 accesses a field at most". This record's own counters give *Capricorn One* 120,532 reads + 2,234 writes over 3,000 fields = **40.9 a field** (`evidence/counters.txt:4`). 24.5 is R0545's earlier count (`01_findings.md:179`). Cite the record's figure, or say "24.5 at R0545's `main`".

(e) **findings:180.** "(7 repetitions, CPU 2, `ab2_runs.txt`)". The file and its summary show five (`ab2_summary.txt:1`, n = 5). The sentence then says five, so it contradicts itself. Draft:143 says five, which is correct.

(f) **findings:178.** "about the instruction-count saving (1.0-1.3 %, section 8)". Section 8 gives about 1.0 %. Either cite where 1.3 comes from or drop it.

(g) **findings:248.** "The host gain of the whole serial run (section 5.4) is larger than 1.3 %". Section 5.4 shows no gain for the design alone (+2 %) and 0.7-2.9 points stacked. Say which.

(h) **Release Document:45.** "core 0 cheaper by the figures in findings section 5". The figures in section 5 do not show the design alone cheaper. Say "on top of R0559's prototype, 0.7-2.9 points on a loaded host; alone, not distinguishable from zero".

(i) **Wrong section cross-references.**
- findings:291 "(section 5.4)" for the access counts: the counts are in 5.5, or R0545 3.4.
- findings:302 "(section 5.2)" for the host-load caveat: it is in 5.4. Its load figure "4 to 19" also disagrees with 4-24 at findings:28 and :165.

Each item is one sentence. (a) must be fixed before Francesco answers.

### B4 - His recorded words misquoted: R0559's "Q3 b" rendered as a verbatim sentence, dropping the clause that bears on R0561

**His recorded words.** His answer was *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"* (`r0559-wt/releases/R0559_Lazy_Audio/docs/domande_ratifica.md:52`). Option b reads: *"Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro)."* (`:43`). The session's record of it is "se la regola L non passa, gli porto i numeri e decide lui" (`:59`).

**How R0561 renders it.** As a quotation in his voice:
- domande:11: *"se la regola L ancora non passa, portami i numeri"*;
- Release Document:17: (*"if rule L still fails, bring me the numbers"*).

These are not his words. The rendering also drops **"decidi tu cosa viene dopo (CIA, governatore, altro)"**, the part of his answer that reserves to him *whether the CIA comes next at all*. That reservation is exactly what R0561's Q1 asks him about. His later *"Parallelo Si"* opened R0561 in parallel, and Q1 (a) honours the reservation by not merging without his numbers. So the plan respects him, but the record of his words must be his words.

**Required.**
- Quote "Q3 b" with option b's text, as R0559's own record does (draft:135 already paraphrases without quotation marks, which is acceptable).
- Correct domande:11 and Release Document:17.

---

## 7. Non-blocking changes

**Fix before ratification.** Each of these makes ratifiable text disagree with what a correct Gate 3 would write: C1, C2, C3, C4, C5, C7, C8.
**Fix before he answers:** C13.
**The rest are record and precision.**

- **C1 - Name the departure from A1.5 (1).** ADR-0041 A1.5 (1) reads "*what is deferred* and what is not (D1: one quantity, every event evaluated at its exact colour clock)" (`adr_0041_a1_draft.md:176`). D1 defers a disabled source's underflow event and all its effects (draft:23). The draft says it states each decision "against that list and says where it differs" (draft:7). Say it here: this amendment defers *events* whose every effect is unobservable until an observation point that pays first (L3). Say that Manifest section 17.3's "raises at its exact colour clock" is met for every source that can raise `/IRQ`, and that the ICR data bit of a masked source is set at the payment under his R0545 Q1. Carry R-LC-TIMER-OUT's invalidation trigger (draft:157) into D1 itself.
- **C2 - Invariant 2's H and D3's claim.** Either:
  - (a) define H independently in T2, as the first tick, found by stepping a copy of the exact CIA with the reference `am_cia_e_tick` up to `CAP + 1` ticks, on which `icr_data & icr_mask` gains a bit or an enabled B is fed, and assert `left <` that; M2 and M19 must then violate invariant 2; or
  - (b) keep the definition and rewrite D3's parenthesis (draft:58) to "invariant 2 checks the arm and the payment against `am_cia_horizon`; the horizon function's lateness is caught by invariant 4 and the Reference digest at the next colour clock".

  (a) is better: it makes invariant 2 mean what draft:44 says.
- **C3 - The `am_chipset_cia_exact(` count** (draft:95): "at the sites O4, O5, O6 (three, `am_chipset_state_equal` twice)". O4 is one call (CIA-B). O5 reads both CIAs (D5 O5: "for both CIAs into two locals"). O6 compares two CIAs of two chipsets. That is at least 1 + 1 + 2 with loops, or 1 + 2 + 4 unrolled, never three. Say what is counted (call sites by function, loop or unrolled), as R0559's R3-C3 required.
- **C4 - D6 (a)'s allow-list for `cia_a`/`cia_b`** (draft:93): "named in `src/` only by the functions in D5's table, in `am_memory.c`'s `cia_for_cycle`, in `guest.c` and `main.c`". Today's tree also names them in:
  - `am_chipset_disk_sense` (`am_chipset.c:3411, 3419`);
  - `am_chipset_disk_index` (`:3487`);
  - `am_chipset_fire_pins` (`:3718`);
  - the INTREQ write tail (`:2505-2506`);
  - the RESET path's overlay read (`am_machine.c:740`).

  `tools/refexport/refexport.c:440` holds the same keyboard alias as `main.c:2334`, outside D6 (a)'s `src/` scope. Each is a non-observer that D5 already dispositions (draft:87). List them in the allow-list, or the check as ratified fails on the unchanged tree.
- **C5 - D6 (d)'s prefix dispositions** (draft:99). `test_denise_collisions.c` links `aminds_reference` (`CMakeLists.txt:2833`), so its prefix `memcmp` at `:1296` never sees the lazy fields. R0559's list already dispositions it as REF (`check_audio_lazy_structure.sh:350-352`). None of the draft's three dispositions fits it: this is R3-C1 again. Add REF (and R0559's W(i) and C, for the copies), or reuse R0559's complete list, and correct (iii)'s reason (B2).
- **C6 - D7.5 and T6 miss places in R0559's real code that R0561 must restate:**
  - `tests/check_smp_barrier.sh` B12 pins `src/machine/am_chipset.c` and `include/aminds/am_chipset.h` by sha256 and requires the rest of `src/machine` and `include/aminds` to equal the base (`r0559-wt`, diff hunk at `:1048-1086`); R0561 adds `am_cia.c`, `am_cia.h`, `am_memory.c` and `am_machine.c` changes;
  - R0532's `mutate_tier_check.sh:27` and R0543's `mutate_default_flip.sh:186, :191` patterns carry the OFF figure;
  - R0559's declared patch of `main.c`/`mmu.h`, pinned in `tests/r0542_frozen_view.py` ("must be RE-CUT in any commit that edits either file, and the pin moves with it");
  - the root `CMakeLists.txt:163` comment.

  "Seven" (draft:123) should become "every file that pins it, found by grep for the figure". Also: `am_chipset_t` goes from 568 to 576, a multiple of 16, so `sizeof(am_machine_t)` may not move at all (R0559's +16 included 8 bytes of alignment padding, `r0559-wt/src/hal/rpi4/main.c:234`). The draft's "measured, never predicted" covers this; say that "unchanged" is a possible measured result.
- **C7 - The cap's reason** (draft:38): "at most 128 underflow ticks with period 1". A latch of 0 makes the model underflow on every E tick (`timer_step` reloads 0, `am_cia.c:107-109`), so a payment of 255 can contain 255 underflow ticks per running timer. The harness drives small latches including 0 (`cia_diff.c`, `rnd_write`). Restate the bound.
- **C8 - O7 against D6 (a) and (c).** O7 says `am_chipset_init` sets both fields to 0 (draft:84). D6 (a) and (c) allow the names in `am_chipset_reset` only (draft:93, :97). Say that init's zero is its `memset` (`am_chipset.c:251`), as R0559 did, or add `am_chipset_init` to both lists. Also name the file-scope tail `_Static_assert` among the admitted sites of `cia_lazy_left`.
- **C9 - The access entries' signature.** `am_chipset_cia_read(am_chipset_t *, am_cia_t *cia, ...)` and `..._write` (draft:67-68) take the owner and a raw alias of one of its members. Nothing stops pay-on-A, access-on-B's-chipset. Use `unsigned which` (< 2), as `am_chipset_cia_exact` does (draft:70). `am_memory.c` then needs `cia_for_cycle` to return the index. The aliasing blind spot (draft:102) shrinks to nothing.
- **C10 - Invariant 1 at reads and writes.** The harness checks only `debt == 0` after an access, because the access's own E-synchronised clocks run inside the call (`cia_diff.c`, `inv`, kinds 1-2, with the comment). State this in T2 as the check's form, or drive the access's clocks one at a time before the access so that "left unchanged" (O2) can be observed. This is R0559's R3-C8 class.
- **C11 - Coverage of the one new path.** The Gate 0 harness counts no deferred *disabled* underflows, no chain feeds (it counts observations in chain mode) and no one-shot stops (it counts observations with a one-shot running) (`cia_diff.c`, `observe`). D1's novel path is therefore exercised but unmeasured. T2 binds these counts (draft:119); say in findings section 6 that Gate 0 did not count them.
- **C12 - The equivalence proof's generality** (findings:153). L1 is proved for a pure run. M20's equivalence needs L1 for any n on any state, which `am_cia_advance`'s loop gives (each underflow tick is `am_cia_e_tick` itself). State L1 that way once and cite it from M20.
- **C13 - Q3 (b)'s reason** (domande:36): "S1 su (1) e (3) basta per attribuire il guadagno". (3) − (1) is R0560 + R0561 jointly, as domande:33 correctly says; it cannot attribute R0561 alone. Say so in the reason.
- **C14 - An unestimated upside.** R0545 §6.4 records a possible store-to-load forwarding stall at the head of `am_cia_e_tick` with the board's flags (`01_findings.md:282`: `strb wzr,[x1,#19]` then an overlapping 8-byte `ldr`). That would make the board cost of the two calls larger than their instruction count. R0545 itself adds "the lazy CIA removes the pair from the per-clock path" (same line). R0561 removes the calls on 99.6 % of E ticks, yet its section 8 does not mention the stall. It should name it as an unestimated upside, not a floor.
- **C15 - ADR-0022 D4's "adds no resettable state".** That was the argument for the stateless phase (`0022-cia-8520-pair.md:151-152`). The amendment adds resettable state in the E-clock path. The Amends bullet (draft:5) should annotate that sentence too: the phase stays stateless, and the new state is representation (D2).
- **C16 - Process history in the ratifiable text.** Draft:3 and draft:10 ("landed during this Gate 0 and was read at the end"). Strip before ratification, as at R0559 (attempt 2's C14).
- **C17 - M20's sentence** (draft:120). Replace "the same sequence of the same function on the same state" with the composition argument of section 5 Q3.

---

## 8. Gate 3 model and what Gate 3 must not assume

- **Gate 3 on `gate-new-mechanism-implementation` (Opus), as Gate 0 decided.** I agree.
- **The bounds** at draft:125 are honest. Add:
  - the stacked positive case for both deferred states (B1 (5));
  - invariant 5 restated and counted (B2);
  - the disabled-underflow, chain-feed and one-shot-stop counts (C11);
  - the full list of size pins and sha256 pins by grep (C6).

---

## 9. Recommendation to Francesco

**BLOCKED** at attempt 1, on B1-B4. All are text fixes. B2 also needs a re-run of the harness with the restated check.

The design itself is exact by everything this review could trace, so a re-attempt should be a narrow review. The fixes needed are:
- the stacked `state_equal` form and the tail assertion (B1);
- the reset invariant with its check and the evidence sentences (B2);
- the citations and figures (B3);
- his words (B4).

Whether to carry R0561 at all, given an estimated 1 % of core 0 and a host gain not established alone, is his question Q1, not this Gate's.
