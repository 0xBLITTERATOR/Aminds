# R0563 — Gate 2, attempt 1: blind architecture review of ADR-0023 Amendment A2 (CC-41) and the Gate 3 specification

*The reviewer returned this text instead of writing a file. The main session committed it here unchanged in substance on 2026-11-17. It reviews commit `9d22ffac`.*

- **Reviewer:** `gate-architecture-review`, Opus 5.5 (`claude-opus-5-5`).
  - The effort it could observe was `~/.claude/settings.json`, `modelSettings.claude-opus-5-5.effortLevel: "high"`. It could not see any per-invocation override.
  - No fallback was observed. The repository's `.claude/settings.json` has no model pin.
- **What it read:**
  - The release: the Release Document, `docs/gate0_research.md`, `docs/gate0/t1`, `t3`, their evidence, `docs/gate1/amendments_draft.md` (byte-identical to the `.txt`), `spec.md` (identical to its `.txt`), all of `docs/gate1/evidence/`, `verify_citations.sh`.
  - CLAUDE.md; Manifest v2.2 §2.3.1/2.3.2, §17 and the interrupt sentence.
  - ADRs: 0015 (D10 and the banners at :256-262), 0023 (A1 whole), 0024 D7, 0025 Consequences. R0556's two-letter amendment, as precedent.
  - Registers: the H-2 and H-7 rows.
  - Code in both trees: `am_bus_cpu_cycle`, `enter_one_cck`, `settle_debt`, `am_machine_step` / `machine_step`, `am_chipset_custom_write`'s SET/CLR tail, `aud_dat_write_event`, `aud_ir`, `aud_service`, `cop_execute` and the Copper fetch states, `timed_byte_write`, `am_chipset_state_equal`, `line_barrier` groups 0-3, the HASH-EXCLUSIONS table, `r0530_common.h`, the test-side `machine_state_equal` helpers, the size pins.
- **What it ran or measured:**
  - `verify_citations.sh`: 198 PASS, 0 FAIL.
  - The prototype's 70 changed F lines, re-derived against Gate 0's candidate lines (`sort`/`cmp`): SAME.
  - Struct offsets compiled from both trees' headers:
    - new machine: `clx_merged` @556, `aud_lazy_debt` @560, chipset 568, bus 200 (`external_ipl` @28), machine 1,486,048;
    - Reference: chipset 9,368, `den_dl` @9316.
  - **Figure 5-11.** It re-read the figure from Gate 0's render (`fig511_top.png`) and from the text-layer positions (R0451's `pdfpos.py` on the sha-matching UM).
    - From top to bottom, the labels (VALID y=541.5, SAMPLED 532.5, TRANSITION 523.2) match the arrow legs.
    - The SAMPLED arrow lands on the falling edge that ends S4 of the "LAST BUS CYCLE OF INSTRUCTION", with AS falling in S2.
    - **The citation carries its claim.**
  - **WinUAE and vAmiga.** Each was checked at the cited sites in the pinned checkouts. **The hypothesis-grade claims carry**, and "counted as one hypothesis" is the right framing.
    - WinUAE: `custom.cpp` (the "0.5 CCK" comments, the 1-CYCLE_UNIT event); `newcpu.cpp` `ipl_fetch_next` and `cpuipldelay4`.
    - vAmiga: `Paula.cpp` / `PaulaEvents.cpp`, the byte pipe (the level reaches `setIPL` after 3 shifts; simulated by hand); `MoiraDataflow_cpp.h` (`POLL_IPL` in `readInstr`).

## Verdict: PASS WITH CONDITIONS

The verdict is a recommendation for Francesco's approval, not a completed gate-pass.

- **No item is BLOCKING.** Every citation checked carries its claim. The defects are design statements, completeness claims and test-spec gaps, each with an exact fix.
- **The design is sound and matches his decisions:**
  - per-bit masks against the request CCK of the last bus cycle;
  - a step-end stamp against stale requests;
  - events not masked;
  - the state reset and hashed, and present in both trees.
- **One condition, C-1, is substantive.** In a reachable case the design shows a register write's effect early. That contradicts D-A2.1 and the draft's own guarantee in D-A2.4.
- **Gate 2 counts as passed once Gate 1 revision 2 has applied C-1 to C-12** and R3/R7 have been re-posed as C-12 says.
- **Nothing sends the release back to Gate 0.** The scope (Q1 a, Q2 a, Q3 a) is implemented as he decided.

## What is genuinely new

1. **A second, cause-dependent sample rule on one set of pins.**
   - Levels changed by a register write are sampled at the request CCK of the CPU's last bus cycle, and are hidden for L = 3 CCK.
   - Levels changed by events keep the boundary sample (H-7, restated).
   - For the first time, the level the 68000 sees differs from the level the chipset derives. `chipset->ipl` stays eager; the poll reads `am_chipset_ipl_at`.
2. **New CPU-side timing state on the bus:** `cpu_req_cck`, `cpu_req_valid`, `cpu_req_end`. It is the first intra-instruction fact the poll consumes.
3. **New time-windowed presentation state in Paula:** `ipl_clock` (a per-tick copy of `timing.cck`), `ipl_hold_until`, and two mask/old pairs.
4. **A new public function in both trees:** `am_chipset_ipl_at`.

This is new architecture and new CPU-related state, not a constant moved. That bears on R7 (C-12).

## Priority order (Manifest v2.2 §7.3)

Scanline determinism stands above the order.

- **Scanline determinism (§4.4): holds.**
  - Every reader and writer is a bus-process member: the tick, the Copper, `am_bus_cpu_cycle` and the poll. A grep finds no IPL reader in `am_cores.c`, `am_denise.c` or `am_paula.c`.
  - Nothing reads host time.
  - Reset clears the state (D-A2.7).
  - Both trees carry the same functions.
  - Two invariants are not yet asserted: N-3 and N-4.
- **Historical fidelity.**
  - The CPU half is now primary-sourced (Figure 5-11).
  - The Amiga half and the number 3 rest on indirect evidence and a convention, by his decision.
  - Two sample rules side by side are a fidelity cost. The draft states it honestly (R-IPL-EVENTS, `amendments_draft.md:82`, `:161`).
- **Architectural correctness.** The layering is good. Two couplings are hidden: the dropped-window case (C-1), and the dependence of `s` on H-2's placement of idle cycles (C-2).
- **Performance (third).**
  - The cost is small but sits on core 0's hottest paths: one 64-bit store per CCK in `am_chipset_tick`, two stores per CPU bus cycle, and a few loads per poll.
  - Core 0's margin was only just closed: rule L on *Spooky Town*, worst −2,546 µs against the −5,000 µs bound.
  - The cost is unmeasured and has no acceptance criterion (C-10).
- **Maintainability and reproducibility: acceptable.** The new machine's fields go before R0559's block (N-1).

## Boundaries

- **§14.2:** respected. The bus records its own request time, Paula's latency lives in the chipset, and the machine's poll composes the two.
- **§14.3:** respected. The chipset never reads the bus. C-1's fix keeps this if the poll passes its CCK down through one chipset call.
- **§14.4:** untouched, except the size pins (C-4).
- **§15.6:** `ipl_clock` mirrors timing state, on the `den_hpos` precedent (`src/machine/am_machine.c:1176`). `cpu_req_end` is written by the machine into the bus, as `prev_ipl` already is. Acceptable.
- **§16.3:** touched twice.
  - The correctness of `t_w` depends on `ipl_clock` equalling the bus's CCK at every write. This was verified to hold structurally: `enter_one_cck` ticks timing, then the chipset, before any CPU transfer at that CCK, in both trees. It must be asserted (N-3).
  - `s` inherits H-2's idle placement (C-2).

## ADR determination

- **An ADR change is required.** One amendment, ADR-0023 A2, with in-place banners elsewhere, is sound against precedent:
  - ADR-0036 A2 amended ADR-0015 D4 (3) by banner (`docs/adr/0015-timed-bus-path.md:256-262`);
  - ADR-0024 A1 annotated ADR-0013 D3;
  - R0556 used two letters because two conventions lived in two ADRs;
  - ADR-0023 owns the level derivation and F-10.
- **R1 (a) is endorsed.** The letters and CC-41 are free; the script verifies it.

## BLOCKING

None.

## CONDITIONS

**C-1 — A window is dropped while a sample older than its end is still pending, so a write's effect is shown early** (`spec.md:49`, `amendments_draft.md:84-85`, `:179`).

- **The defect.**
  - `ipl_note_write` clears the window when `ipl_clock >= ipl_hold_until`, by the chipset clock at the next write.
  - The poll's sample `s` is the request of the last bus cycle, which can lie well before that clock: slot waits, Copper steals and H-2's idle tail all separate them.
  - So a second level-changing write at t2 >= t1 + 3 that lands before the poll discards the first window.
  - A poll with s < t1 + 3 then sees W1's effect. That violates D-A2.1 and the claim at `:85`.
- **A reachable case, in *Eon*'s own pattern.**
  - `move.w #$8004,$DFF09C`: the write at W, the final prefetch requested at W+2.
  - The Copper takes slot W+2 (FETCH1) and writes INTREQ/INTENA at W+4 (FETCH2; `src/machine/am_chipset.c:4678-4684`, `cop_execute` `:4476-4488`).
  - W+4 >= W+3 clears the CPU's window. The poll samples s = W+2, sees SOFT, and the CPU takes its own interrupt at its own boundary. That is exactly what CC-41 forbids.
  - It is not exercised by the acceptance set (0 Copper INTREQ writes), so the 70 lines are unaffected.
- **Exact fix (recommended).**
  - The poll records its CCK through one new mutator, `am_chipset_ipl_polled(chipset, timing.cck)`, which stores `ipl_poll_cck`. `am_chipset_ipl_at` stays pure.
  - `ipl_note_write` clears only if `ipl_hold_until <= ipl_poll_cck`; otherwise it merges, as D-A2.4 says.
  - Add the new field to reset, to the hash (group 3), and before R0559's block.
  - Add T13 (CPU write plus Copper write at W+4: no entry at the writing instruction's boundary) and M13 (the clock-based clear restored; T13 must kill it).
  - Add the case to R-IPL-OVERLAP.
- **Alternative.** Keep the design, disclose that a replaced window can show early, and put it to Francesco within R3.
- **Either way.**
  - Gate 3 counts "window replaced while unpolled" on the three titles and on *Eon*.
  - Correct the cadence facts. The Copper writes at most every 4 CCK, so two Copper writes never merge. The CPU can write every 2 CCK: a long write puts INTENA at W and INTREQ at W+2.

**C-2 — Disclose that `s` inherits H-2** (`amendments_draft.md:107-110`; H-2 at `CORRECTNESS_CAMPAIGN_STATE.md:347`).

- A Copper register write that lands in a long instruction's idle tail is hidden at that boundary in the model, where the figure would place it as seen. The model therefore adds one instruction of latency.
- **Fix:**
  - add this to "Where the sentence is NOT true";
  - add H-2 to R-IPL-REQPOINT's trigger;
  - Gate 3 counts level-changing Copper writes with s < t_w <= boundary.

**C-3 — The bus fields must enter every test-side `machine_state_equal`** (`spec.md:103`, `:143`; `tests/machine/test_timing_master_clock.c:229-236`, R0407's predicate rule).

- 18 files under `tests/machine/` define the helper, plus `releases/R0530_Workbench_Hang/tests/host/r0530_common.h:136-152`.
- **Fix:**
  - state the obligation by predicate, so Gate 3 derives the list by grep;
  - add T-EQ's bus half.

**C-4 — The size pins are incomplete** (`spec.md:104`).

- **Missing:**
  - `src/hal/rpi4/main.c:247` (`5060736u`, AM_CORES);
  - the AM_CORES branches of `tests/machine/test_disk_drive.c` (~:1411, :1431);
  - `tests/check_cores_default.sh` CD4 (`:346`);
  - `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh:191`;
  - `tools/check_rpi4_boot_image.sh`'s bound;
  - `mmu.h`'s R0559 annotation (`:22-28`).
- The prototype never built the cores machine.
- **Fix:** list all of these. Gate 3 takes both compiler figures.

**C-5 — The barrier-hash consequence is misstated** (`spec.md:102`).

- `cpu_req_cck` and `cpu_req_end` are written on every instruction and hashed in group 1, so every barrier stream changes.
- Name `releases/R0562_Core0_HAL/tests/host/r0562_barrier_chain.golden` beside R0559's.
- Regenerate them only after the Oracle at ε = 0 has passed.
- The golden `manifest.txt`'s `machine` header line changes too (R0549/R0551).

**C-6 — The "not register writes" enumeration is incomplete** (`amendments_draft.md:73`).

- **Add `aud_ir`:** `reference/src/machine/am_chipset.c:5268`, `src/machine/am_chipset.c:5211`.
- **Give the new machine's lines** for every event site: :3313, :5211, :6177, :6357, :6519, :6633, :7435, :8054, :8328, :8334.
- **State that CIA register writes are not custom-register writes:** their effect reaches INTREQ through the tick.

**C-7 — Fix the cadence statements** in D-A2.4 and Alternative E, as in C-1's last bullet.

**C-8 — Make the new tests decidable** (`spec.md:125`, `:140`, `:142`, `:143`, `:147`).

- **(a) T-EQ.** "True again after the window is consumed" is false, because the window fields persist after it closes. Restate T-EQ, or canonicalise the fields at retire.
- **(b) The fail-first rule contradicts T12.** Mark T12, and T7's reset half, as regression guards.
- **(c) T10's scenario is not fixed.** Either sweep the Copper write over at least 4 consecutive offsets around the final-prefetch request, or compute the WAIT from the request CCK.
- **(d) M10 appears to be an equivalent mutant.** Either exhibit a case that kills it, or drop `cpu_req_valid` and update the ADR-0015 banner (`amendments_draft.md:139`) and T7.

**C-9 — The cross-tree differential is not implementable as written** (`spec.md:145`). One binary cannot link both trees.

- **Fix:**
  - each build prints a per-step trace: pc, sr, cck, the presented level, the held level, the window fields and the bus fields;
  - a script compares the two traces, as in R0559's `run_audio_diff.sh`.

**C-10 — Set a performance acceptance criterion** (`spec.md:107`, `:180-189`).

- On the host: a stop threshold on speed.
- On the board: *Spooky Town*'s rule L (`lead_min_us >= -5000` in every window, `throttled` 0), as a row of the sitting table, his to skip.
- A failure returns the release to him. It is not a rework.

**C-11 — Citation housekeeping.**

- `amendments_draft.md:209`: Manifest v2.1:1975 becomes v2.2:1980.
- `:40`: "docs/research R0325" is actually `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md:641`.
- `spec.md:3` cites the `.txt`. Keep one copy.

**C-12 — Re-pose the R-questions** (`amendments_draft.md:228-234`):

- **R2 — not a real choice.** Per-bit holding is what Q1 (a) already decided. Make it information, or drop it.
- **R3 — keep, and extend:** C-1's fix (merge with poll-retire) or a ring; under the alternative, disclose that a replaced window can show early.
- **R5 — not his.** It is standing policy. Make it information.
- **R7 — recommend Opus for Gate 3**, against Sonnet. The precedent is R0556's "R5 a: Gate 3 on Opus".
- **R1, R4 and R6 — his.** They are well posed. The reviewer concurs with R1 (a) and R4 (a).

## NOTES

- **N-1 — Field order.** Put the six chipset fields as two `uint64_t`, then four `uint16_t`, after `clx_merged` (@556). That places `ipl_clock` @560, the u16s @576-583 and `aud_lazy_debt` @584, for a total of 592. The `_Static_assert` at `src/machine/am_chipset.c:5812` holds. On the bus, the two u64 go before the u8.
- **N-2 — Reset of `cpu_req_end`.** The prototype's `am_bus_reset` does not zero it (`prototype_reference.diff.txt:175`); the spec does. Gate 3 implements the spec.
- **N-3 — The `ipl_clock` invariant.** State "ipl_clock == timing.cck whenever a register write can occur", with its reason (the RESET instruction case), and test it. If `ipl_clock` is excluded from the hash, say what it holds at the barrier (`src/machine/am_bus.c:118-130`).
- **N-4 — Nothing may advance time between steps.** The stale-request rule depends on it. Add a structural check or a step-driver test. The post-step work in `am_machine_step` must not advance `timing.cck`; `am_bus_elapse` outside the stopped branch occurs only in the HAL bench loops (`src/hal/rpi4/main.c:3559`, `:3749`).
- **N-5 — Verified.** Every INTREQ store site in the two trees is identical. The write paths are complete:
  - word writes through `am_chipset_custom_write_offset`;
  - byte writes ignored (CC-7);
  - DMA cannot enter the AUDxDAT arc;
  - the PORTS/EXTER re-assert inside the write's before/after comparison.
- **N-6 — `am_chipset_ipl`'s header.** Reword it to "the level Paula derives (eager); the poll reads am_chipset_ipl_at".
- **N-7 — H-7's register.** H-7 appears in no active register; its last carrier is `HISTORICAL_BOOT_MILESTONE_STATE.md:193`. Placing the restated rows in the Reference's residual register is right.
- **N-8 — The full ctest.** Gate 3's full ctest must include every `aminds_reference`-linked target (`CMakeLists.txt:1917-4053`).

## What revision 2 must do

1. Apply C-1.
2. Disclose C-2.
3. Complete C-3 to C-6, C-9 and C-10 in the spec.
4. Make the C-8 tests decidable.
5. Fix the C-11 citations.
6. Re-pose R2, R5 and R7.

None of this changes his Q1/Q2/Q3, the 70 expected F lines, or the three END totals.
