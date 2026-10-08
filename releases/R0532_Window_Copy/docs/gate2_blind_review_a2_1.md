# ADR-0072 Amendment A2 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (a recorded rule-14 deviation from the Sonnet default: the amendment changes model struct layouts and a board-wide primitive's contract, and carries a pass rule that excuses a shortfall), blind, on 2026-10-08 against the amendment at `5da49174`. Recorded verbatim below (extracted from the subagent's own final message; the reviewer has no Write tool).

---

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This is a recorded rule-14 deviation from the Sonnet default, for the reason the invoking session gave: the amendment changes model struct layouts and the contract of a board-wide primitive, and it carries a pass rule that excuses a shortfall. I could not observe the effort setting. The review was done blind. I edited no repository file and committed nothing. My scratch work is in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/review_a2/`.

# R0532 — Gate 2 blind review of ADR-0072 Amendment A2 and specification revision 3

## Verdict: **FAIL**, narrowly scoped (a recommendation for Francesco, not a gate-pass)

The design itself holds up. D1 (16-byte alignment), D3 (dropping the unaligned form) and D4 (no window rounding) are sound, and their measurement basis reproduces exactly from the shipped and prototype ELFs. Four things must change before Francesco ratifies:
- The pass rule for the next sitting (r3 §6 P3) cannot be falsified.
- D2 amends ratified ADR-0057 without saying so.
- D1 silently switches off part of an existing structural check, and r3 §1.3 would forbid the fix.
- The ratified rev-2 requirement for a board-hash comparison is dropped under a factually wrong description.

A re-attempt only needs to re-review r3 §6, the Amends list, and the D2 text. D1, D3, D4 and the instruction-count basis do not need re-review.

## What I verified myself (not taken from the documents)

| claim | how I checked it | result |
|---|---|---|
| scratch `base` equals shipped `r0532-bench` | `sha256sum` of both `kernel8.img` | both `46a81f0987d16a656b91…` ✓ |
| guard on the 8-byte tier: `tst x6,#0xf` at `0x89928`, with `ccmp`; 4-byte tier guard at `0x89b64`; byte path at `+0x32c` | objdump of `build-r0532-bench-rpi4/aminds_rpi4_boot.elf` | ✓ Unaligned 8-byte tier: 5 instructions per 8 bytes (`0x89c28`). 4-byte tier: 5 per 4 (`0x89c48`). 16-byte `ldp`/`stp`: 4 per 16. Byte loop: 6 per byte (`0x89bec`–`0x89c00`). |
| struct sizes and offsets, HEAD and D1 | **board cross-compiler** probe (`aarch64-none-elf-gcc`, `.rodata` constants) | HEAD: machine 1,486,008, log 962,608, `den_line` 542, ring 8,328, row stride 3,672, pres `colour` 20. D1: 1,486,032 / 966,704 / 544 / 8,336 / 3,680 / 32, `_Alignof(am_machine_t)` 16. (ii-8): sizes unchanged. ✓ |
| call sites | `bl <memcpy*>` per function in ship, `iii` (C) and `cand` (K) | 3 in `am_denise_replay.isra.0` and 1 in `am_bus_deliver_rows.part.0` in all three. In K, x1 = den + cur×912 + 4192 and x2 = 912 at `0x9f128`/`0x9f120`, which matches the analysis. ✓ |
| instruction counts | my own driver (`mycount.py`) around the release's `a64.py`, on **C and K**, all four ring/slot parities, coverage checked | ship and C: Denise 21,957, log 1,629. K: Denise 1,002 (486+258+258, `ldp`/`stp` only), log 881. Every destination byte written exactly once. ✓ This also confirms that the control **C** (not only `base`) keeps the byte path: `g_machine` is at `0x2750a8`, 8 mod 16. |
| (i) inline count | `analyse_i` logic re-run on `build-r0532a2-i` | 2,853 with coverage ok ✓ |
| handler diff | `hdiff.py` on iii↔cand and ship↔iii | 101 and 101 ✓ |
| boot check | `logs/r0532a2_bootcheck_*.log` | 40/0 on all seven ✓ |
| T-PICT-W | `logs/r0532a2_pict_window.log` | three chains equal, 0 differing flips ✓ |
| verify | `logs/r0532a2_verify.log` | 31,211 PASS / 0 FAIL ✓ (but see B3 and C1) |

## What is genuinely new

1. **A performance contract set by the board's toolchain, written into the platform-independent model's data layout.** This would be the first `_Alignas` anywhere in `include/aminds` or `src/machine`; a grep of both finds none today.
2. **A non-stopping PMU reading in the Kickstart stage, polled from inside the guest's step loop.** Until now the only polling sites were R0375's twenty line boundaries.
3. **A pre-declared rule that attributes a board shortfall to layout state** and exempts the release from returning to Gate 3.

## Priority order (§7.3) and boundaries

- **D1.**
  - Historical Fidelity: gains, because real time is fidelity (R-DN6).
  - Architectural Correctness: no value, order or observable moves. Its T-PICT-W chains are equal; the Oracle and T-DIFF are still owed.
  - Performance: a measured −20,955 instructions per line for Denise's copies.
  - Maintainability: carried by R-ROW-ALIGN.
  - Scanline determinism (§4.4): untouched, since alignment moves bytes, not values.
  - Performance and correctness agree here, so there is no trade-off.
- **§14.3 No Leakage.** Touched at the edge, not violated. The example in §14.3 is about *behaviour* changing for the board, and layout is not behaviour; `_Alignas` is portable C11 and behaves identically on the host. A2 should still say this; it has no boundaries section.
- **§14.4 HAL.** D2 is HAL-only (`am_pmu_rpi4.c/.h`, `guest.c`). `check_pmu_confinement.sh` still holds.
- **§15.6 / §16.2.** Not touched.
- **§16.3 No Hidden Coupling.** Touched twice:
  - D1 makes a text-parsing check go silent (B3).
  - The fast path depends on the compiler's 16-byte guard, which A2 handles honestly through R-ROW-ALIGN and the tier check.
- **§6.3.** Touched by D2 (B2).

## Does this need a new ADR (§7.5)?

**No new ADR number.** D1, D3 and D4 refine ADR-0072's R-PRES-COPY remedy, and an amendment is the right vehicle (A1 is the precedent).

However, D2 and R-LAYOUT-LOTTERY change ratified ADR-0057:
- D2.2: where the poll may sit.
- D6.0: what every image prints, which is a Platform Output convention.
- R-LAYOUT-LOTTERY: a standing attribution rule.

So ADR-0057 must be listed in A2's Amends and annotated in place when ratified, or carried as an ADR-0057 amendment. The state file should record the count as "no new ADR; ADR-0072 A2 + ADR-0057 annotation".

## The six questions

**1. Departure from rev 2 §9's pre-declared remedy.** Argued honestly and put to Francesco (D3, Q3, Register).
- The quote "it needs its Arm ARM citations first" is exact (`window_copy.md:245`).
- The measured ground holds: ≈3,700 vs 1,883 instructions per line; I reproduced 2,853 for (i)'s Denise region.
- One fault in the marking (C10): A2 marks "with M = 0 every data access is Device-nGnRnE" as recalled from memory and [unverified]. The record actually holds it verbatim and CONFIRMED: `releases/R0374_Target_Configuration/docs/gate0_arm_ground_truth.md:10-20`, and `src/hal/rpi4/mmu.h:16-19`. This does not affect the decision.

**2. P3.** It is written before the sitting, but it **cannot be falsified** (B1). Its thresholds are asserted, not derived from R0460.

**3. Tiers.** Spot-checked against the real disassembly and addresses (table above). The counts stand.

**4. Layout.**
- `reference/` is untouched (it has its own `reference/include`; no `am_denise.h` there).
- The barrier hash and digests fold named fields (`am_denise.c:1979-1996`); `am_chipset_state_equal` does not cover Denise; the exporter writes values only (`refexport.c` fwrites).
- The Oracle is owed.
- The pins: `main.c` is source, not a test. `tests/machine/test_disk_drive.c` is a repository-level test that R0518–R0528 each amended under "a ratified rule changed it". So amending it is legitimate once A2 is ratified.
- R0526's JQ8 mutant extracts the figures and still kills: I measured 1,486,048 against 1,486,032.
- But see B3, C1 and C2.

**5. PMU.**
- No model file changes and no effect on determinism.
- The snapshot's wrap loop is correct: a wrap between poll and read sets a flag, the loop re-polls, and the pair stays consistent.
- The cadence and placement are wrong for the ratified rule (B2).

**6. Unverified Arm facts.** They are kept out of D1 and D3's decisions. The only unsourced microarchitecture claims sit in the [inferred] cycle bracket, which decides nothing (C11).

## BLOCKING findings

**B1 — r3 §6 P3 cannot be falsified and is one-sided.** Precondition: P1 holds and P2 fails.
- **The IPC clause triggers on its own.** With P1 holding, instructions per window fall by dI ≈ 1.7×10⁹, about 8.5% of a window (A2's own 340 M per second, at `ratio` 75). With P2 failing, cycles per window fall by at most about 1.3% (at `ratio` 75, `ratio` ∝ 1/cycles).
  - So IPC(K)/IPC(C) ≤ 0.915/0.987 ≈ 0.93, a fall of about 0.14 at IPC 2.
  - That meets "`ipc_x100` differs by 0.10 or more" for any dI ≳ 1.25×10⁹, which covers the prediction and most of P1's band.
  - The "copy was cheap in cycles" hypothesis predicts exactly the same IPC drop, so the clause cannot tell the hypotheses apart.
- **No direction.** If K's mispredict share is *lower* than C's (layout favouring K) and K is still not faster, P3 still blames layout.
- **No size.** R0460's own method was the bill: Δmispredicts × 10–20 cycles against Δcycles (`gate4_sitting_result.md` §3). P3 drops it.
- **The 0.2-point threshold is not derived from R0460.** R0460 measured 0.51 points for 6.3%.
- **Asymmetric.** A P2 pass with a much lower mispredict share in K is not flagged as layout-assisted.
- **Ships without a verdict on R-PRES-COPY.** Under P3, "K ships with the finding", but nothing says R-PRES-COPY stays open.

*Required:* rewrite P3 to:
- drop the IPC clause;
- require brmis(K) > brmis(C);
- require that the mispredict bill at R0460's pre-declared 10–20 cycles covers at least the cycle shortfall against a stated prediction;
- treat both directions the same;
- state that R-PRES-COPY stays open under P3.

*Suggested:* a cycle-based prediction from a HAL-side boot microbenchmark of the four copies on their real buffers, read with `PMCCNTR`. It would replace the unsourced 1–2 cycles-per-byte bracket with a board measurement.

**B2 — D2 amends ratified ADR-0057 without naming it (§6.3).**
- ADR-0057 D2.2 says polling happens "outside the model's step loop". `releases/R0460_Image_Layout_Policy/specs/pmu_instrument.md` §6 says "No poll is inside the model's step loop", and §7 says of `guest.c` "the twenty line boundaries call the poll. No other call site". The code carries the same rule at `src/hal/rpi4/guest.c:208-216`: "here and nowhere else … It is OUTSIDE the model's step loop".
- The patch adds a call every 4,096 steps *inside* `guest_run_kickstart`'s `for (;;)` loop, plus one inside `snapshot`.
- The new status-line fields are a Platform Output convention under ADR-0057 D6.0, which was ratified as Francesco's item. A2 calls D2 "HAL-only" and lists only ADR-0072 under Amends. Ratifying A2 as written would amend ADR-0057 without Francesco being told.
- **The cadence is not bounded.** It rests on "[inferred: step rate not measured]" (r3 §1.2). A step can be 45,210 colour clocks long (`logs/r0532_A2_recovered.txt`, t=50). ADR-0057 D2.2 required a worst-case margin.
- **Scope contradiction.** A2.D2 says "the bench image's Kickstart status line", but `iii.patch` is unconditional, so every Kickstart image would carry it.

*Required:*
- name ADR-0057 D2.2 and D6.0 in the Amends list and in Q2;
- poll at each line boundary, inside `if (b & AM_LINE_WATCH_LINE)`, so the gap is at most one line plus one step (about 12.8 ms of emulated time against the 1.33 s wrap), or poll on the timer;
- state the image scope.

**B3 — D1 silently weakens `tests/check_denise_process_structure.sh` rule (5)(9).** Its member parser (`:135-138`) cannot read a `_Alignas(16)` prefix.
- I ran the check on an archive of HEAD and on the same archive with the D1 headers. HEAD: "(53 fields)" PASS. D1: "(50 fields)" PASS.
- `den_line`, `den_code` and `den_spr` drop out of "every `am_denise_t` field has a reset line" while the check keeps reporting PASS (the diff of the extracted field lists shows exactly those three).
- A2's verification table presents the verify PASS without noticing this.
- r3 §1.3 says nothing else changes except the two size pins, which would forbid the fix.
- `check_component_observation.sh`, `check_bus_discipline.sh` and `check_hash_coverage.sh` give identical output on both trees.

*Required:*
- r3 lists the parser amendment (strip `_Alignas(...)`, under the same "ratified rule changed it" precedent the script already records at R0528);
- add a mutant: remove `den_line`'s reset line under D1 and the check must FAIL;
- correct §1.3.

**B4 — the ratified board-hash requirement is dropped under an inexact description.**
- Rev 2 §9's Passing paragraph required "Part 3 `PASS`" (`r0532-hash`, `board_compare.sh`). A1's "Risk, and what carries it" names that comparison as one of A1.D4's risk carriers.
- **That part was never run.** The 2026-10-08 run sheet (`NEXT_BENCH_SITTING.md` §000000000) has only A1, A2 and B, and I found no record of the decision to omit it.
- r3 §6 says `r0532-hash` and `r0532-wb` "are not repeated" and makes the hash part optional. A2's Amends 3 replaces §9's Passing paragraph without saying the hash requirement goes with it.
- D1 changes the board's struct layout, which makes the board hash more relevant, not less. (Rev 2 Part 4's purpose is covered by R0531 Part B, as Part A's addendum says.)

*Required:* make the K hash image with `board_compare` a required part of the next sitting, or put the waiver to Francesco as its own explicit question.

## Conditions (Gate 3 items or text corrections; to be applied with the re-attempt)

- **C1 — Pin text.** The prototype amends only the numbers. `test_disk_drive.c:1406`'s message still says "is 1,486,008", and the candidate's verify log prints that as a PASS line (`logs/r0532a2_verify.log:40297`). Also update `:1413`'s history, `main.c:210` and `mmu.h:22`.
- **C2 — R0532's own checker.** `releases/R0532_Window_Copy/docs/check_citations.py:339-341` asserts `[20, 1848, 16, 3672, 962608, 1486008, 542, 1840]`. It is R0532's own live Gate 4 item 4 (rev 2 §7), not "a historical script of a frozen release" as A2 says. Update it or re-specify the item.
- **C3 — Completeness claim.** "The only whole-object `memcmp`s … compare an object with its own byte copy" is false. `releases/R0526_Denise_Record/tests/host/test_denise_unit.c:153`, `:275` and `:287` compare two different objects (`g_den`, `g_ref`), which is padding-sensitive in principle. It is benign today because `am_denise_init` memsets (`am_denise.c:2029`) and verify passes. Correct the text.
- **C4 — R-ROW-ALIGN.**
  - Add `_Alignof(am_present_log_t) % 16 == 0`, since `g_pres_log`'s alignment comes from the type.
  - Mutant A-3 (`_Alignas(8)`) passes every `offsetof % 16` assert by coincidence: 544, 4,192, 6,016, 16, 1,840 and 2,752 are all multiples of 16. Only the `_Alignof` assert and the tier check kill it, and the spec should say so.
- **C5 — Tier check from `a64.py`.** The interpreter silently ignores operand modifiers other than `lsl`/`lsr`, such as `asr` or `uxtw`/`sxtw`, and the shifted third operand of `cmp`/`tst`. A permanent gate must fail loudly on them. The coverage self-check mitigates this but is not a substitute.
- **C6 — R-PRES-COPY's closing text.** r3's P2 compares K with C, inside the release. That does not answer R-PRES-COPY's original question (the cost against the pre-R0528 control). Part 3 (R) is needed to close R-PRES-COPY; otherwise it stays open.
- **C7 — R-LAYOUT-LOTTERY.** Its trigger ("equal in `inst`") contradicts r3's P1, where `inst` differs by design. Its owner, "the milestone", is too vague. Align it with the rewritten P3.
- **C8 — R's provenance.** The R kernel is `d5420e39` plus `iii.patch`, not a committed tree. Record the patch's sha256 in the run sheet.
- **C9 — Citations.**
  - `am_denise.h:65-67` should be `:66-68`.
  - r3's "struct `:63-70`" should be `:61-70`.
  - `am_pmu_rpi4.h:27-31` should be `:18-26`; the 1.33 s figure is at `:19-21`.
- **C10 — Marking (see question 1).** Mark the M = 0 → Device-nGnRnE fact as [read]. Reduce R-MEMCPY-UNALIGNED's condition (b) to the two facts that really are unverified: unaligned access to Normal memory with A = 0, and the SCTLR value on EL1 entry.
- **C11 — Arithmetic.**
  - 80 characters at 115,200 baud is **6.9 ms**, not 0.7 ms.
  - A 6.3% effect is about **three** times a 2% gap, not four.
  - The log copies colour on only 256 of 313 lines (A1.D2), so 340 M/s becomes about 337 M/s and P1's prediction becomes 1.69×10⁹ (inside the band either way).
  - "11% of instructions" mixes emulated seconds with wall seconds; at `ratio` 75 it is about 8.5%.
  - The "3 to 6 points" bracket uses 1 byte per cycle, which a six-instruction loop cannot reach at the 3-wide issue A1 itself assumes. It also scales against a real-time 1.5 GHz core instead of the cycles per emulated second actually spent. My recomputation gives about +2.2 to +4.3 points [inferred].
- **C12 — R0460 nuance.** R0460 §3 records the attribution as "UNDETERMINED" by its own rule. Its L1D refills moved 15× (4,459 against 298), not enough to matter, but not "unmoved" as Context 4 says. Cite §3 next to §5.1.

## Minor notes

- `pmu_ok = am_pmu_rpi4_begin()` runs after `on_start` and `mark_t`, so its probe spin is charged to the first window. That is harmless because only windows with t ≥ 65 s are read; still, say so or move it before `on_start`.
- The snapshot's consistency also assumes the overflow flag is visible to `mrs` without an ISB after a wrap. That is unsourced. V's IPC bound (1.5–2.5) is the backstop: a lost wrap of 4.3×10⁹ in about 20×10⁹ instructions moves IPC by about 0.57, which leaves the band. Record it as the backstop.
- P2 should say "mean over steady-state windows". V's "within the 1-point spread" applies to `late` only; `max_step_cck` must be exactly equal.
- The UART TX ring (4,096 bytes; `tx_max_fill` about 2,471) absorbs the extra 80 characters.

## Files

- Reviewed: `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_0072_a2.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy_r3.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/a2_prototypes/`
- Evidence cited: `/home/francesco/projects/Aminds/tests/check_denise_process_structure.sh`, `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`, `/home/francesco/projects/Aminds/releases/R0460_Image_Layout_Policy/specs/pmu_instrument.md`, `/home/francesco/projects/Aminds/docs/adr/0057-image-layout-policy.md`, `/home/francesco/projects/Aminds/releases/R0526_Denise_Record/tests/host/test_denise_unit.c`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/check_citations.py`, `/home/francesco/projects/Aminds/NEXT_BENCH_SITTING.md`

Final approval of A2, and of whether Gate 2 is re-attempted, rests with Francesco.
