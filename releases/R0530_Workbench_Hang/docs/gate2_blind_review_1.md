# ADR-0023 Amendment A1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on its frontmatter default
(Opus 5.5, effort high), escalated by the orchestrator as Gate 1 recommended
(a rule-14 deviation from the Sonnet default, recorded), blind, on 2026-10-06
against the amendment at `60bd5bb6`. Recorded verbatim below (extracted from
the subagent's own final message, not retyped), followed by the dispositions.

---

# R0530: Gate 2 Architecture Review, attempt 1 (blind), of ADR-0023 Amendment A1 and spec `irq_level.md`

**Model and effort.** The model is **Opus** (`claude-opus-5-5`), which is this agent's frontmatter default. Effort is **high**, read from `~/.claude/settings.json` (`modelSettings.claude-opus-5-5.effortLevel = "high"`). The project's `.claude/settings.json` holds only `permissions`: no model and no effort key. The Machine Timing Max/Fable override is closed and not in force. **Recorded deviation (rule 14):** the Policy default for this Gate is Sonnet. Running it on Opus was the orchestrator's choice, as Gate 1 recommended (`R0530_Workbench_Hang.md:100`), because the change reverses a ratified decision inside the Frozen Reference. The agent file cites Manifest v1.3; this review applies v2.1, as instructed.

**Tree.** HEAD is `60bd5bb6`. The four files A1 changes still hash `82d016d5…`, `be2d46b9…`, `c70b5a5c…`, `90cbf467…`, and `check_reference_frozen.sh` passes. No repository file was edited; all experiments ran in the session scratchpad and were deleted afterwards.

## Verdict for Francesco's approval: PASS WITH CONDITIONS (C1–C5)

The rule itself (I-5: PORTS and EXTER follow the CIA `/IRQ` level) is sound, and the evidence reproduces. Two defects must be fixed in an A1 **revision 2 before it goes to ratification**, because they misstate things Francesco is asked to confirm or choose:

- **C1:** the evidence is stronger than A1 says. An incomplete corpus search missed primary sources.
- **C2:** A1.D2's "the timing window can't be observed" argument is false. The Copper can expose it, and I measured it.

C3–C5 can be done at Gate 3. Final approval is Francesco's.

## What is genuinely new

1. **A ratified decision is reversed in both trees.** ADR-0023 D5/I-4 changes from edge to level. No machine state is added: the `irq_prev_*` fields stay but no longer drive any decision.
2. **The Frozen Reference is corrected for the first time.** A1.D5 sets up the mechanism (base `8aa205e5` plus `reference/corrections/*.patch`, a retargeted guard script, a second tag). Every later Reference correction will inherit it, so it is a §6.3 repository-structure precedent, not an interrupt matter.
3. **A re-assert timing rule with no source behind it** (A1.D2).

## Checks

**1. Citations and honesty.** I opened every ADR-0023 quote (`:156-158`, `:223-268`, `:322-328`, `:362-388`): all exact. The Manifest quotes (`:432`, `:436`, `:716`, `:1975`), the Roadmap quote (`:278`) and the README quote are exact. AHRM nodes 0168, 0163, 0142 and 0152 (local corpus) and RKM nodes 030B and 030C (fetched) are exact. The code citations hold: `am_bus.c:574-575`, `:1092`; `am_machine.c:410`, `:728`, `:1186`, `:1305-1358`; every `file:line` in A1.D3; trace log `:657-660`. I also opened the emulator citations Gate 1 had left unopened, at the pinned commits: WinUAE `custom.cpp:8697-8702`, `:8573-8579`, `devices.cpp:273-275`, `cia.cpp:306-317`, `:1465-1466`, and vAmiga `PaulaRegs.cpp:86-101`. All accurate, and both set the bit inside the INTREQ write (the same-colour-clock form). No citation fails to carry its claim, so nothing is blocking under §6.4. Labelling is honest (inferred vs. emulator cross-check), but the evidence grade is understated (C1).

**2. Correctness of the latch.**
- The rule matches the old one everywhere except "line low, bit clear". That covers L1–L11 as specified.
- Reset is safe: `am_chipset_reset` zeroes INTREQ and resets both CIAs.
- INTENA is untouched, and the CIA's mask clear keeps `/IRQ` low (`am_cia.c:681-687`), consistent with node0142.
- Steady state costs nothing: `changed` is set once per clear, not every colour clock.
- No double interrupt arises in the documented order (ICR read first).
- An undisclosed behaviour: a handler that clears INTREQ and *then* reads the ICR is re-entered **once** with an empty ICR. This is faithful under level, but it is missing from the §24.3 cost list (C5).
- The timing argument fails for the Copper (C2).

**3. Evidence (re-run independently on HEAD, not on `b6941168`).**
- Next-colour-clock form, three titles: the new machine's complete barrier streams are byte-identical to the unchanged HEAD machine's. F lines equal `golden/` on the corrected new machine and on the corrected Reference (`4df6f921…`, `a51abb33…`, `9c2b4c24…`).
- Hang diskette (copy, sha `cd013e91f4472812`): both corrected machines reach `b26dafec…`, constant from field 3,299. The new machine's rows equal the Reference's. The unchanged machine stays at `47db421e…`.
- `test_machine_interrupts` on the next-colour-clock tree fails exactly the three order-A checks Gate 1 lists. `am_memory_*` goes through `am_bus_cpu_cycle` (`am_memory.c:888`), so the `$0008` read-back is a real bus read.
- This is adequate for the latch. I did not re-run the full `ctest` or `verify` (Gate 3/4).

**4. Reference handling.** The approach fits §2.3.1–2.3.2 and REFERENCE_SCOPE: ADR-0023 is class S, so its semantics bind both trees. A1 could cite that as the reason both trees change. The defects are in the governance text (C3).

**5. Frozen tests.** The failing-check list is complete for Release `ctest` (reproduced). The list of messages to reword is not (C4).

**6. Tests.** T-CHAIN models the race correctly: counter 2 under level, 1 as the control. Missing: a Copper-path test (C2), a clear-then-read case and a simultaneous PORTS+EXTER case (C5). The board item is appropriate: it confirms R-WB1 closed on the board, but it cannot discharge I-5, since the board runs the model, and the spec says so.

**7. §6.5, §7.2, §28.3.** One release is correct: same behaviour, same amendment, the same objective in both trees. Smallest Correct Change is mostly met, but the Reference takes renames that change no meaning (C4).

**8. Register and the six points.** R-WB1 closing at the freeze, with a reopen trigger, is sound. R-0023-I5 (owner Francesco, trigger an original A500 or a source) is sound. The timing convention has no register row (C2).
- Still genuinely open after his two decisions: **1** (timing; must be re-presented, C2), **2** (keep `irq_prev_*`; low stakes, recommendation correct under §6.5), **3** (`golden/`), **5** (the tag; procedural but his), **6** (freeze vs. board).
- **Point 4 (§2.3.1) is already decided** by his "correggi il riferimento". At ratification it is a confirmation, and after C1 it rests on firmer ground than he was told.

## Boundaries and the §7.3 priority order

- **§14.2 layer responsibility:** the chipset still owns the CIA-to-bit wiring.
- **§14.3 no leakage:** only the public `irq_line` is read.
- **§14.4 HAL:** untouched.
- **§15.6 state ownership:** INTREQ stays the chipset's, `/IRQ` stays the CIA's.
- **§16.2 component isolation:** unchanged.
- **§16.3 no hidden coupling:** the same-colour-clock form adds a second read of `cia_*.irq_line`, in the INTREQ write path. It stays inside the chipset and must be named in a comment and in `check_level_latch_text.sh`.
- **§4.4 scanline determinism:** bus-process state only; barrier streams equal.
- **§7.3:** Historical Fidelity favours level (C1) and, for timing, the form with no artificial window (C2). Performance is neutral. Maintainability (A1.D2's "one code point") ranks below both.

**Is a new ADR needed?** Not for the rule: an amendment to D5 is the right vehicle. Not for the Reference mechanism either, provided its procedure lives in `reference/README.md`, where §2.3.2's procedure already lives (C3). It adds an identity procedure, not new structure. A standalone record is Francesco's option.

## Conditions

**C1 (before ratification): finish the source sweep and restate the evidence grade.** Gate 0's S5 shows no corpus-wide search (`GATE0_RESEARCH_PROTOCOL.md` A-i/A-ii). A sweep with `LC_ALL=C /bin/grep -a` for `INT2|INT6` and for `level.sensitive` (newlines flattened) finds undispositioned on-topic nodes:
- **node029F** (Zorro II): "Six of the decoded, level sensitive 680x0 interrupt inputs … /INT2, /INT6 … Each of these interrupt lines are shared by wired ORing".
- **node02B1** (Zorro III): "Two of the decoded, level-sensitive 680x0 interrupt inputs … /INT2 and /INT6".
- **node012E:** "CIAA can generate interrupt INT2" / "CIAB can generate INT6".
- **node016F** (Figure 7-4): "external INT2 & CIAA — PORTS" / "external INT6 & CIAB — EXTER".
- **node00FE:** the A500's 86-pin connector carries /INT2 on pin 19 and /INT6 on pin 22, the same pins as the Zorro II list in node02C9.
- Nodes 0036, 00F5, 014A, 023D, 02AC and 02BE also need a disposition.

What to revise:
- `adr_0023_a1.md:35-36` (Context 4) and `:60` (A1.D5's reading), `:102` (R-0023-I5, "sources silent"), and Gate 0 S5 (`gate0_research.md:164`, an addendum is enough).
- Honest new grade: an admitted primary source describes INT2\*/INT6\* as level-sensitive, wired-OR interrupt inputs, and node0168 is consistent with that. What remains interpretive is the INTREQ latch's re-assert after a clear written while the line is low, and its timing.
- Also in A1.D5: say that the "reproduced failure" is the *model's* failure, not independent ground-truth evidence.
- Align the release document's gloss "a behaviour proved wrong" (`R0530_Workbench_Hang.md:83-84`) with this grade.

**C2 (before ratification): A1.D2's argument is false, so re-present Point 1.**
- The Copper runs **after** the PORTS/EXTER block in `am_chipset_tick` (`am_chipset.c:7954` vs. `:8006`). A Copper MOVE that clears PORTS while `/IRQ` is low is derived immediately at the write's tail, and the block does not re-set the bit until the next colour clock. When that colour clock is the last one settled before a boundary, the poll at `am_machine.c:410` reads the lower level.
- **Measured:** a probe with CPU mask 7, a NOP/BRA loop, and a Copper list of WAIT and `MOVE #$0008,INTREQ` pairs, with CIA-A `/IRQ` held low. Of 40,000 boundary polls with `/IRQ` low, the poll read a level other than 2 at **2,264** in the next-colour-clock form, **0** in the same-colour-clock form, and 36,958 on unchanged HEAD.
- So the two forms are CPU-observable. The interrupt is taken one instruction late, or a level-1 interrupt can win that poll.
- **My recommendation under §7.3: the same-colour-clock form.** It leaves no window an artefact of engine order would create, it matches both cross-checks, and Gate 1 already measured it identical on all four workloads (`x_level_same_cck.patch`).
- If next-colour-clock is kept, disclose the window as a model artefact with a register row.
- Either way: add a register row (owner and trigger) for the timing convention; add T-COP to the spec (the probe's shape, both builds) pinning the chosen form; add a mutant "write-path re-set removed", killed by T-COP.

**C3: Reference governance text.**
- `reference/README.md:16-19` prescribes "re-names the commit", but spec §2 step 4 (`irq_level.md:52`) keeps that paragraph. Rewrite it to the base-plus-patch procedure, with "regenerates" defined as regenerate-and-compare.
- Have the README list each correction with its patch sha256, and have the retargeted script require that list to equal `corrections/`. Otherwise a patch, the manifest and `reference/` can be changed together without detection.
- Apply patches strictly (`git apply --check`, or `patch --fuzz=0`).
- Disposition the other "byte-for-byte copy at the named commit" statements: `CMakeLists.txt:2100-2105`, `tests/check_denise_structure.sh:950-951`.

**C4: complete the sweep.** The spec's regex (`irq_level.md:28`) misses three sites, and their Reference twins:
- `src/machine/am_machine.c:584` "edge detector's memory" (reference `:457`)
- `src/machine/am_chipset.c:7584` "/IRQ-edge block" (reference `:10079`)
- `include/aminds/am_drive.h:360` "FLAG edge block" (reference `:337`)

Frozen-test messages also need a disposition: `test_machine_interrupts.c:691`, `:697` (the chain text Amends 6 rewrites), `:721`, `:777`, `:820`, `:839-840`, `:1093`. In the Reference, either drop the renames that change no meaning (`am_drive.c:560`, `am_chipset.h:3719`) or justify them under §6.5, consistently with the "edge sampling" names left as disclosed drift.

**C5: cost statement and tests.** Add the clear-then-read single re-entry to A1.D1's cost paragraph (`:47`). Add T-LEVEL cases for it and for a single `$2008` clear with both lines low.

## Notes

- **N1:** Spec `:129` should compare `verify` against R0526's 30,326, the latest freeze, not R0529's 30,250. Spec `:123`'s "uncommitted edits" remark is stale: the tree is clean.
- **N2:** Gate 3 on Sonnet is acceptable in either timing form: a few statements per tree plus specified tests.
- **N3:** Whether the R-WB1 hang seen on the board in September was the same defect stays inferred, and the reopen trigger covers it.

Files: `releases/R0530_Workbench_Hang/docs/adr_0023_a1.md`, `releases/R0530_Workbench_Hang/specs/irq_level.md`, `releases/R0530_Workbench_Hang/docs/gate0_research.md`, `/home/francesco/ahrm_adcd21/node029F.html`, `node02B1.html`, `node012E.html`, `node016F.html`, `node00FE.html`, `src/machine/am_chipset.c`, `reference/README.md`, `tests/check_reference_frozen.sh`.

---

## Dispositions

Applied as **A1 revision 2, 2026-10-06** (Sonnet), in `docs/adr_0023_a1.md`, `specs/irq_level.md`, `R0530_Workbench_Hang.md` and `docs/gate0_research.md` (Addendum A). Nothing outside `releases/R0530_Workbench_Hang/` was edited.

- **C1 — applied.** The corpus-wide sweep was run (746 files, `LC_ALL=C /bin/grep -a`, newlines flattened) and **every on-topic node dispositioned and quoted exactly** in `docs/gate0_research.md` Addendum A: 029F, 02B1, 012E, 016F, 00FE, 0036 (with 0037), 00F5, 014A (with 0117), 023D, 02AC, 02BE, 02C9 and the rest of the list; each quotation re-checked mechanically against the node text. The evidence grade is restated as the reviewer gives it (A1 Context 4, A1.D5, R-0023-I5): an admitted primary source describes INT2\*/INT6\* as level-sensitive, wired-OR inputs, node0168 is consistent; the INTREQ latch's re-assert after a clear written while the line is low, and its timing, remain interpretive. A1 now says the reproduced failure is the model's; the release document's "a behaviour proved wrong" gloss is aligned; Gate 0's S5 carries a pointer to the addendum. One caution added beyond the review: the Zorro nodes speak of "680x0 interrupt inputs" and do not name Paula or INTREQ, so the step to the latch stays labelled interpretive.
- **C2 — applied, the reviewer's recommendation adopted.** A1.D2 is rewritten: the **same colour clock** (the bit re-set in the INTREQ write path while the line is low); the false "cannot be observed" argument is withdrawn and the Copper measurement (2,264 of 40,000 against 0, 36,958 on HEAD) stated, attributed to this review; the second read of `cia_*.irq_line` in the write path (§16.3) is named in the decision and is checked by `check_level_latch_text.sh`; register row R-0023-TIMING added (owner Francesco, trigger given); spec §3.3 T-COP (the probe's shape, both builds) and mutants ML11–ML13 ("write-path re-set removed" killed by T-COP and L2/L4/L13/L14). The next-CCK form is now Alternative 4. Point 1 is re-presented as decided by the orchestrator, reversible.
- **C3 — applied (spec items for Gate 3).** The Reference procedure is base-plus-patch with "regenerates" defined as regenerate-and-compare; `reference/README.md` lists each correction with its patch sha256 and the retargeted `check_reference_frozen.sh` requires that list to equal `reference/corrections/`; patches are applied strictly (`git apply --check`, then `git apply`; `patch --fuzz=0`); `CMakeLists.txt:2100-2105` and `tests/check_denise_structure.sh:949-951` are dispositioned (comments reworded at Gate 3), the other hits of a sweep for the phrase are dispositioned, and Manifest §2.3.2's "copy at the named commit" is put to Francesco as a reading to confirm. The checker tests also cover the "patch, manifest and `reference/` changed together" case.
- **C4 — applied.** The sweep regex is extended and re-run; `am_machine.c:584`, `am_chipset.c:7584`, `am_drive.h:360` are edited in the new machine; the frozen-test messages (`:691`, `:697`, `:721`, `:777`, `:820`, `:839-840`; `:1093` left, with the reason) and `test_disk_drive.c:870/:878/:903` (found by the extended sweep) are dispositioned as message-only edits. In the Reference the renames that change no meaning (`am_drive.c:560`, `am_chipset.h:3719`, and their kin `am_drive.h:337`, `am_chipset.c:10079`, `am_machine.c:457`) are **dropped**, so the Reference patch touches two files, not three.
- **C5 — applied.** A1.D1's cost paragraph gains (iii), the clear-then-read single re-entry; spec §3.1 gains L13 (clear-then-read, exactly one extra entry, on CIA-A and CIA-B) and L14 (a single `$2008` clear with both lines low, each bit following its own line).
- **N1 — applied:** `verify` is compared with R0526's 30,326; the stale "uncommitted edits" remark is removed. **N2 — noted:** Gate 3 stays on Sonnet (the same-CCK form adds two statements per tree). **N3 — noted:** the September board hang remains inferred; R-WB1's reopen trigger covers it.
