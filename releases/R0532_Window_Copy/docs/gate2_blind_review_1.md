# ADR-0072 Amendment A1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on Sonnet 5.5 by Francesco's
decision ("3. Sonnet"), blind, on 2026-10-07 against the amendment at
`84aff8d2`. Recorded verbatim below (extracted from the subagent's own final
message, not retyped), followed by the dispositions.

---

# Gate 2 Architecture Review, attempt 1 (blind): ADR-0072 Amendment A1, release R0532

**Model and effort in force.** Sonnet 5.5 (`claude-sonnet-5-5`), as Francesco decided ("3. Sonnet"). The Opus and Fable override paragraphs in the task prompt do not apply, and I made no substitution. Neither settings file sets an effort level for this model. `/home/francesco/projects/Aminds/.claude/settings.json` holds only a `permissions` block. `~/.claude/settings.json` sets `effortLevel: high` only under `modelSettings.claude-opus-5-5`. I cannot observe the effective effort from the files.

**Sonnet versus a stronger model.** Nothing in this review is a new observation, a timing change or a new mechanism. Everything I found is a record, citation, check or alternatives defect, and I judge each fixable by text and check edits. That is consistent with Gate 0's no-escalation decision. Facts (i) to (iii) of A1.D4 are the one thing the host cannot test. For those, the sitting is the only test.

**Edits.** I edited nothing in the repository. My builds and runs are in the session scratchpad. The three untracked R0531 paths in `git status` are not mine.

## Verdict: PASS WITH CONDITIONS (C1 to C6)

This is a recommendation for Francesco's approval. C1 and C2 must close before he ratifies A1 or Gate 3 starts. If he reads §6.4 as FAIL-level for an uncited hardware rule, C1 alone is the FAIL candidate.

## 1. What is genuinely new

1. **A relationship between driver and log.** The driver declares, through a new setter, which part of each row the log carries (A1.D1 to D3). The Frozen Reference and the exporter keep whole rows by default.
2. **The first board primitive with a hardware-state precondition.** `memcpy` would depend on `SCTLR_EL1.A = 0`, Normal memory and `M = 1` (A1.D4). Today's `memset` is alignment-respecting and works with the MMU off. Today's `memcpy` is a byte loop.

Nothing else is new. There is no observation, order, timing, ring-protocol, hash or Oracle change.

## 2. Priority Order (§7.3 v2.0)

- **Historical Fidelity and scanline determinism:** untouched. I reproduced the picture identity (section 5).
- **Architectural Correctness:** sound for the window. For `memcpy` it holds only conditionally (C1, C3, C4).
- **Performance:** this is the motive, and it ranks above Maintainability. I checked the cost premise. In the shipped r0528 ELF the log's copy is a byte loop at `0x9aef4` (`ldrb`/`strb`). I recomputed the sitting figures from `logs/r0528_P1.log` (from line 185) and `logs/r0528_P2.log`. The mean is −2.58 and the steady state is −2.17, matching `gate4_board_sitting.md:17`.

## 3. Boundaries touched

| Boundary | Finding |
|---|---|
| Layer Responsibility §14.2 and HAL §14.4 | OK. The window values are passed in by `guest.c` and `main.c`. `am_bus.c` hard-codes no display geometry. `freestanding.c` stays inside the `src/hal/rpi4` confinement (ADR-0008). |
| No Leakage §14.3 | OK. The 912-word bound is the slot's own, and the setter refuses beyond it. |
| State Ownership §15.6 | OK. The four window words have one writer (`am_bus_present_window`), and the setter refuses while rows are pending or `draining` is set. |
| Component Isolation §16.2 | OK. |
| No Hidden Coupling §16.3 | The window is tied to `fb_on_line` by shared constants, the check's pins (R17 (e)) and R-WINDOW-COUPLING. This is visible, not hidden. The `memcpy`-to-`boot.S`/`mmu.c` coupling is visible only inside A1 and the check (C3). |
| Architectural Authority §6.3 | A1 is Proposed. It is correctly not self-ratified, and it states that ratification is Francesco's. |

## 4. ADR determination

No new numbered ADR is needed. The window changes what a slot holds, adds one setter and one header sentence, and ADR-0072 Alternatives 2 pre-authorised it. An in-place amendment is the project's precedent.

D4 is a weaker fit. It amends no ADR-0072 clause and concerns every board path. I accept it inside A1 only if the dependency is also made visible where it can be broken (C3). Francesco may prefer a pointer in ADR-0008.

## 5. Your six checks

**(1) `memcpy` correctness: sound on the host, but its architectural basis is uncited (C1).**
- **Algorithm.** Head, body and tail logic are correct. The `n - i` guards hold, because for `n >= 16` the head is at most 7 bytes.
- **Compiles clean.** The spec §1.6 form compiles with `-Wall -Wextra -Werror -flto -mgeneral-regs-only -fno-tree-loop-distribute-patterns` under aarch64-none-elf-gcc 15.2.
- **Exhaustive test on the shipped compiler.** I cross-compiled the form with aarch64-none-elf-gcc and linked it into a host test. Across all 256 offset pairs and 81 lengths there were 20,736 cases and 0 failures, with the guard region checked. M5 is reproduced on the board compiler's own code.
- **Codegen.** gcc auto-vectorises the byte head and tail into `ldp`/`stp` guarded by runtime alignment and alias tests. The host tests cover these paths.
- **No self-call.** Under LTO there is no self-call.
- **Callers.** The sweep in spec §1.7 holds. `ff.c` copies are non-overlapping, for example `ff.c:5218` (`win+32 ← win`, 32 bytes). `fb_on_line` writes the framebuffer by `volatile` stores. All RAM is below `MMU_DEVICE_BASE = 0xFE000000` and is Normal write-back (`mmu.c:112-115`, `mmu.h:68`).
- **Before the MMU.** `kernel_main` runs only `uart0_*`, `put_dec` and `marker` before `mmu_enable`. The prototype's two `kernel_main` calls come after the `msr sctlr_el1`. `SCTLR_EL1` is written only at `boot.S:86` and `mmu.c:218`, where the latter only ORs in M, C and I.
- **Coverage gap.** The test cannot see the LTO-inlined instance of the log copy that the board actually runs, which is M-7 in the spec. A miscompile there would show only as a wrong picture at the sitting, because presentation is deliberately not hashed (ADR-0072 Q5).
- **Unaligned access is needed.** The log's source and destination differ by 4 bytes mod 8. `am_pres_row_t.colour` is at offset 20 and `am_den_row_t.colour` at 16. An aligned-only scheme would gain nothing for the log (see C4).

**(2) The window: every consumer is covered. I reproduced it independently.**
- **Readers.** The `fb_on_line` guards and the two `colour[x + 258]` reads at `am_fb_rpi4.c:633-638, 682, 701` are exactly lines 44 to 299 and periods 258 to 897. No other `on_line` consumer sits on the logged machine, because the in-clock sinks in `main.c` are on machines without a log. The exporter and Oracle use the default whole row. `board_hash.c` hashes no rows.
- **Method.** I built a scratch tree from HEAD, applied the spec §1.2 and §1.3 code, and wrote the specified harness: poison 0xA5A5 in every slot, window declared, R0528's `pict.c` included.
- **Results.** The three title chains are `4be2baf2c4716c47` (12,800 flips), `864df0cdceb7dd1d` (11,265) and `94c8e9d2640d11e7` (6,000), with 0 differing flips and rows and markers equal to `fields_closed`.
- **Mutants.** On *Workbench 1.3*, one column narrower differs on 6,000 of 6,000 flips, and one line shorter differs on 5,474. Both equal M2.
- **Cited log.** `logs/r0532_pict_window.log` (cited at A1 line 30 for M1) holds only Gate 0's earlier, unpoisoned prototype (variants 1 and 5). The poisoned specified-form run exists only as the transcription in `gate1_measurements.txt`. The numbers are right, but the pointer is imprecise.

**(3) The corrected Denise premise is verified and fairly reported, with one gap (C5).**
- **Verified.** `am_denise_replay.isra.0` in the r0528 ELF has three `ldp x2,x3,[x1],#16` / `stp` loops (disassembly lines 1488, 1510, 1532 of my dump). Only the log's copy is a byte loop. Gate 0 S1.5 was wrong, and A1 Context 5 and *Decisions for Francesco* say so plainly. The Alternative-3 offer to redraft is fair.
- **Gap.** A1 still lists "storage" among the callers that "were byte loops". M7 says the opposite for `am_storage_load.part.0`: two `ldp` loops in r0528 and none in the prototype, where they become calls to `memcpy.isra.0`. A general `memcpy` is therefore not only a gain for other callers. It turns some specialised inline copies into generic calls. The benefit Francesco was offered is wholly unmeasured.

**(4) Citations.**
- **Script.** `check_citations.py` passes (7 quotes, 54 citations, both printed forms run).
- **By hand.** I confirmed the Manifest line 2737 criterion, ADR-0072 lines 5, 32, 75, 90 and 116, `gate4_board_sitting.md:17`, and the `am_chipset.h:1398-1401` constants. The `r0528-bench` image is 891,420 bytes with sha256 `e67a2ebc…`, as stated.
- **Minor.** `mmu.c:114-115` is cited for "only the peripheral window is Device". The "everything below is RAM" sentence is at 113-114. The `am_display_sink.h:50-57` citation labels differ slightly between A1 and spec §1.4.
- **Real defect: an absent citation.** There is none for the Arm architectural rules A1.D4 depends on (C1). Separately, the claim that the image check covers the new `memcpy` is false (C2).

**(5) The sitting is workable.**
- **Part 1.** `r0528-bench` from power-on is a real like control for `r0532-bench`, and `r0528_P2.log` gives a second run. The series is stable: at steady state the same-t differences are all −2 and the ratio sits at 74 to 80, so a gain of about 2 points is readable.
- **Closing test.** The second clause rests on the approximate `r0530` control, which A1 says openly.
- **Confounders.** Nothing requires `r0532-bench` to differ from `r0528-bench` by R0532 alone. R0531 is touching the drive model concurrently (C6).

**(6) Register.**
- **R-PRES-COPY** has an owner and a trigger, and its closing text is honest about the unlike control.
- **R-FREESTANDING-MEMCPY** is correctly absorbed. Its row in `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:127` says "Denise's own row copy … pay it", which is false. It must be corrected at the freeze.
- **R-WINDOW-COUPLING and R-MEMCPY-MMU** name no owner. Their "owner" cell holds the trigger text (C6).

## 6. Conditions

**C1 (§6.4 and §4.3.1; must close before ratification). Cite the primary source for A1.D4's architectural rules.**
- **What is missing.** (i) to (iii) rest on rules that are never cited from Arm ARM DDI 0487: unaligned access to Normal memory is permitted when `SCTLR_ELx.A = 0`, and with the MMU off data accesses are Device and an unaligned one faults. A1's own "Risk" paragraph says only that these facts are "read from the code".
- **Why it matters.** `gate0_arm_ground_truth.md` has no alignment content, and Gate 0's research never consulted DDI 0487. Manifest §4.3.1 names DDI 0487 as the host-platform authority and says unvalidated assumptions "cannot become architectural dependencies until confirmed".
- **The fix.** Add checked quotations from DDI 0487 (and the Cortex-A72 TRM if it is relied on). I had no copy and have not verified the text myself. Otherwise mark the rule a hypothesis, to be confirmed by Francesco's sitting, and say so in R-MEMCPY-MMU.

**C2. The image check is vacuous for the new `memcpy`, and A1 and the spec claim otherwise.**
- **Evidence.** In my LTO experiment the symbol is `memcpy.isra.0`, as in M7. `check_rpi4_boot_image.sh:209-231` matches `T memcpy$` and `awk '/^[0-9a-f]+ <memcpy>:/'`. Neither matches the clone. The result is a false "does not call itself" and a false "inlined away" pass.
- **Where the false claim appears.** A1 "Risk" cites those lines as the image check. Spec §2.4 and §7.5 claim "no-self-call".
- **The fix.** Extend the patterns to `memcpy(\.[A-Za-z0-9_.]+)?` and assert the clone's body has no `bl`. Add this to R19, with a mutant for the clone case.

**C3. State and expose the EL2-entry precondition and the dependency's location.**
- **EL2-entry gap.** A1.D4 (i) says "`boot.S` enters EL1 with 0x30D00800". That write is on the EL2 path only. `boot.S:36-38` branches `b.ne at_el1` ("already EL1: nothing to drop") past line 86, so an EL1 entry inherits firmware's `SCTLR_EL1`. Pi 4 firmware enters at EL2 (the banner prints `entry EL=`), but A1 and R-MEMCPY-MMU should say so, and R19 (3) cannot see the other path.
- **Hidden coupling.** Add a comment at the `0x30D00800` constant and at `mmu.c:217` stating that `memcpy` depends on A being clear, with a pointer to A1.D4. Optionally add a pointer in ADR-0008.

**C4. Record the missing alternative.**
- **The alternative.** An alignment-respecting tiered `memcpy`: an 8-byte path when `(s^d)&7 == 0`, a 4-byte path when `(s^d)&3 == 0`, bytes otherwise. It needs no `SCTLR`, Normal-memory or MMU facts. The log's copy would use the 4-byte path.
- **My host measurement.** On a generic aarch64 VM, copying 1,816 bytes at src+16/dst+20: the unaligned-8 form took 88 ns and the tiered form 157 ns. M6 gives about 585 ns for the byte loop.
- **Estimate.** By my arithmetic the tiered form leaves roughly 0.4 points with the window, still under the one-point trigger. That is an inference, not a measurement.
- **The ask.** Add it to *Alternatives* with those figures and state why the unaligned form is chosen. Francesco decided the location of the copy, not its form, and A1 itself calls the form "an implementation choice".

**C5. Complete the disclosure to Francesco.** In *Decisions for Francesco* and Consequences, say that "storage" and the other beneficiaries are unmeasured and partly contradicted by M7. Say that a general `memcpy` replaces some inline 16-byte copies with generic calls. Correct the state-file row at the freeze.

**C6. Register and sitting hygiene.**
- **Owners.** Name an owner for R-WINDOW-COUPLING and R-MEMCPY-MMU. The trigger text currently sits in the owner column.
- **Build provenance.** Require that the Gate 4 run sheet record the `git diff --stat` of `src/` and `include/` between the `r0528-bench` build tree and the `r0532-bench` build tree. R0531's drive-model change is the likely confounder if it freezes first.
- **Gates row.** The Release Document's Gates row says "Sonnet (main session)" for Gate 2. The decision and record say "blind". Fix the row.

## 7. Notes, non-blocking

- **Sink-declared window.** A1 does not weigh an alternative where the sink exports its own window, for example `am_fb_rpi4_window()`, which the driver passes through. That would make the coupling structural and shrink the R17 (e) pins. The setter design is acceptable.
- **Host benchmark.** The ~7× in M6 and my 88 ns versus 157 ns come from a VM, not an A72. The 2.2 to 2.6 point figure, and what remains after the fix, are decided only by the sitting.
- **Image size.** The prototype image is 624 bytes larger, and `memcpy` is out of line with five call sites. Gate 3 repeats the image sweep, including every function that runs before `mmu_enable`.

---

## Dispositions

Applied as **A1 revision 2, 2026-10-07** (`docs/adr_0072_a1.md`, `specs/window_copy.md`, `docs/check_citations.py`, `docs/gate1_measurements.txt` M8-M10, `logs/r0532_memcpy_tiered.log`). The orchestrator's disposition of C1, C3 and C4 is to adopt the reviewer's alternative.

- **C1 (cite the Arm ARM rules) — closed by removing the dependency.** A1.D4 is now the tiered, alignment-respecting form: it makes no unaligned and no Device access, so it relies on no rule of DDI 0487 and no quotation is needed. The unaligned form moves to Alternative 6 and returns only with its DDI 0487 citations checked in (R-MEMCPY-UNALIGNED). I did not obtain or quote DDI 0487 text.
- **C2 (the image check is vacuous for the clone) — accepted; specified, built at Gate 3.** Spec 2.4 (1a) extends the patterns to `memcpy(\.[A-Za-z0-9_.]+)?` (and the same for `memset`, `memcmp`, `strchr`), asserts the clone's body has no `bl` to itself or to any variant, and adds mutants P43 (clone self-call, clone undefined) and control PN5. A1's Risk paragraph no longer claims the old patterns cover the clone and says they did not.
- **C3 (EL2-entry precondition, hidden coupling) — moot.** With the tiered form nothing depends on `boot.S`'s `SCTLR_EL1` write (EL2 path only) or on `mmu.c`; A1.D4 says so, and no comment at `boot.S`/`mmu.c` is required. The revision-1 pin and mutant P42 are withdrawn.
- **C4 (record the tiered alternative) — taken as the decision.** The tiered form is A1.D4. The unaligned form is Alternative 6 with the figures (host VM, src+16/dst+20: unaligned 85-90 ns, tiered 154-157 ns, byte loop 577-580 ns, M9; the reviewer's 88/157/about 585) marked as VM figures, not an A72's, and the condition under which it returns: the sitting leaves the residual at one point or more, plus the C1 citations.
- **C5 (complete the disclosure) — applied.** *Decisions for Francesco* and *Consequences* say plainly: the general `memcpy` does not speed Denise (already inlined `ldp`/`stp`); "storage" and the other beneficiaries are unmeasured and partly contradicted (M7: some inline 16-byte copies become calls); his decision of location stands unless he reverses it; the orchestrator chose the tiered form over the unaligned one, why, and it is his to reverse. The state-file row's false Denise sentence is corrected at the freeze (Register; Release Document).
- **C6 (register and sitting hygiene) — applied.** R-WINDOW-COUPLING: owner R0532 until its freeze, then *Components on Cores*. R-MEMCPY-MMU: withdrawn as moot. New R-MEMCPY-UNALIGNED with an owner and trigger. Spec 9: the Gate 4 run sheet records `git diff --stat <r0528-bench commit> <r0532-bench commit> -- src include` and each tree's commit. The Release Document's Gates row 2 reads "Sonnet, blind".
- **Citation findings — fixed.** M1's pointer now names `docs/gate1_measurements.txt` and states what `logs/r0532_pict_window.log` holds. `mmu.c:114-115` is no longer cited (the sentence went with the dependency). The sink-contract citation names the log paragraph `am_display_sink.h:58-71` and the borrowed-pointer paragraph `:50-57` consistently in A1 and spec 1.4.
- **Estimated residual, stated as inference.** The reviewer's roughly 0.4 points with the window is reproduced by the compiler's loop counts: 1.25 instructions per byte in the log's 4-byte tier gives about 0.35 points [inferred]. The sitting decides.
- **Not applied (noted, non-blocking).** The sink-declared window alternative (section 7 of the review) is not taken up in this revision and is recorded only here.

- **Orchestrator's check (2026-10-08) of the one claim revision 2 carried unverified** — the reviewer's statement that `boot.S` writes `SCTLR_EL1` on the EL2 path only: verified. `src/hal/rpi4/boot.S:43-47` reads `CurrentEL` and branches `b.ne at_el1` ("already EL1: nothing to drop") past the EL2 → EL1 block, and the `msr sctlr_el1, x0` with `0x30D00800` sits inside that block (`:82-86`). With the tiered form (A1.D4) the claim no longer carries the design; it remains true for R-MEMCPY-UNALIGNED's return path.
