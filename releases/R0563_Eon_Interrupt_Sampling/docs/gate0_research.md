# R0563 Gate 0: when the 68000 sees an interrupt it raised itself

Gate 0 ran on 2026-11-16, on Opus 5.5. That is a rule 14 deviation, recorded in the Release Document. The main session wrote this file from the Gate 0 agent's report. The evidence is under `docs/gate0/` (commit `b930ce7c`):
- `t1_primary_sources.txt`;
- `t2_golden_differences.txt`;
- `t3_t4_t5_rule_amendments_question.txt`;
- `evidence/` and `tools/`.

## 1. Primary sources (Manifest §4.3.1)

**Where the figure is.** The Figure 5-11 that H-7 cites is in the **MC68000 User's Manual**, not the AHRM: the AHRM's chapter 5 ends at Figure 5-8. The manuals were re-fetched from NXP, and their sha256 values match those R0451 recorded.

**What the figure fixes (established).** UM p.5-10 was rendered from its vector paths and the arrows were measured against the clock edges:
- "IPL2–IPL0 TRANSITION" is at the start of S4;
- **"SAMPLED" is at the falling edge that ends S4 of the "LAST BUS CYCLE OF INSTRUCTION"**;
- "VALID INTERNALLY" is at the end of S5.

Three other passages agree:
- UM §5.3, p.5-15: "sampled on the falling edge of the clock and is valid internally after the next falling edge";
- Figure 10-4, note 1, p.10-13: the IPL setup time (#47) "guarantees their recognition at the next falling edge";
- UM §6.3.2: "Pending interrupts are detected between instruction executions."

**H-7's reason is inaccurate.** It reads "Figure 5-11 does not fix the point" (`CORRECTNESS_CAMPAIGN_STATE.md:350`), but the figure does fix it. R0325 knew the sample was taken in the last bus cycle and chose the boundary as a convention. R0451 rendered the figure but read only its brackets.

**Not fixed by any source (unknown):**
- **Paula's latency** from an INTREQ/INTENA write to its IPL pins. AHRM node023D shows Paula clocked by CCK, taking writes over RGA and driving IPL, with no timing. RKRM node0303 and node030D give the order only. The PRM has no hits.
- Whether a transition after the sample is recognised at that boundary.
- How the sample behaves with wait states.

**What the sample point alone decides.** With the figure's sample point and zero Paula latency, Eon's write is still seen in time, which is H-7's outcome. **So no primary source decides Eon.**

**Emulators (hypothesis grade, ADR-0060).** Both delay every level change (the C2 shape), and both take Eon's interrupt one instruction later:
- WinUAE `3ce96be0ecf1…`: 0.5 + 0.5 CCK, with the change required to lead the last bus cycle by 2 CCK;
- vAmiga `7ae95310…`: a 3-CCK pipe, the CPU polling inside the last bus cycle.

## 2. The 70 golden differences under C3: all neutral

The base scratch build reproduces `golden/` exactly. C3 reproduces the 68 + 1 + 1 differing F lines. Each was traced with an interrupt and register-write probe.

| title | what changes | why | visible on the board |
|---|---|---|---|
| *Capricorn One*, field 219 | line 147: 30 CCK white instead of black, for one field | during the Kickstart boot, Exec's Enable with the blitter interrupt pending takes it one instruction later. The drift reaches 25 CCK by the demo's takeover, so its first unsynchronised COLOR00 write lands at hpos 184 instead of 154 | yes, one field. No source places that split on a real boot |
| *State of the Art*, field 4008 | line 196: 2 CCK, pale green becomes black | INTENA `$C024` with VERTB pending defers the interrupt by one instruction. The handler's COP1LC write is 2 CCK later | no: periods 96–103, left of the presented area (which starts at 242) |
| *Workbench 1.3*, 68 lines | audio hashes only; every frame equal; the concatenated sample stream byte-identical (silence) | the 1106/1107 split per field moves with the instruction boundaries | no |

Interrupt entries: equal on the two demos; on Workbench, 9,896 against 9,898. Once (field 826), a level-3 interrupt is taken right after Exec's Disable, because C3 also delays a fall in level. That is the physically expected race. The STOP branch is not exercised by the acceptance set.

## 3. The rule's shape

- **C3, the proposal.** A rise or fall caused by a custom-register write delays the level the CPU samples by 3 CCK. The writer may be the CPU or the Copper; the writes are INTREQ, INTENA and the direct-mode AUDxDAT path. Chipset events keep today's timing.
- **The reference point.** The point is the request of the last bus cycle, before any slot wait, as the figure has it.
- **Why 3.** In the model, a write followed directly by the final prefetch puts that prefetch's request at W+2. So 1 or 2 still sees the write, and 3 is the smallest value that does not. Stated as a convention: **"a change made by a register write is never recognised at the end of the instruction that writes it; it is recognised at the next boundary."** It is unsourced, and matches WinUAE and vAmiga in outcome.
- **C2 (every level change delayed)** is the physically coherent shape: the CPU's sample cannot tell what changed the pins. C3 is defensible as a Paula-side latency on the register-write path, under Smallest Correct Change. Rejecting C2 because of its golden counts (2,862 / 5,139 / 6,047 F lines) is a scope argument, not evidence that C2 is wrong.
- **Implementation.** The scratch candidate is research-shaped (globals, an un-reset timestamp, one old-level slot that can mask a chipset event inside the window). The designed rule needs state in `am_chipset_t` and a reset.
- **Where it applies.**
  - **The Reference:** a correction patch to the `am_machine.c` poll, `am_chipset.c` `derive_ipl` and `am_bus.c` step (3). The poll's comment that Figure 5-11 "is not legible in the sources on hand" becomes false and is fixed in the same patch.
  - **The new machine:** `src/machine/am_machine.c:460`, `am_chipset.c:222` and its call sites, `am_bus.c` near 593. Nothing line-granular reads the IPL.
- **A stopped CPU** wakes 3 CCK later, for register-write changes only. The sources are silent on this, so it needs a host test.

## 4. What it amends

- **Register rows.**
  - Changed: H-7 at `CORRECTNESS_CAMPAIGN_STATE.md:350` (the live register's text) and at `MACHINE_TIMING_MILESTONE_STATE.md:1606` and `:1461`.
  - Annotated: `CUSTOM_CHIPSET_MILESTONE_STATE.md:580` and `HISTORICAL_BOOT_MILESTONE_STATE.md:193`.
- **ADRs.**
  - Changed: ADR-0013 D2 (:219–222, :263, :274, :369–379), ADR-0015 D10 (:403–412, :501, :506), ADR-0023 F-10 (:330–335, :415), ADR-0024 D7 (:207–213, :334).
  - D4's composition is kept: the connector's level is not a register write.
  - Named for the record: ADR-0012 :437.
- **Comments and headers** that cite H-7, in both trees.
- **Tests.** Named by H-7: `tests/machine/test_machine_boundary_poll.c:33` and `:1208`. Possibly affected, not measured: `test_machine_interrupts.c`, `test_copper.c`, `test_audio_dma.c`, R0530's `test_irq_copper.c` and `test_irq_chain.c`, and R0559's `test_audio_lazy_diff.c`.
- **The Reference and the goldens.** A new correction patch, its manifest and tag, and the 70 F lines. The three END totals change; the stage lines do not.

## 5. The evidence class: Francesco's

No primary source carries the rule that decides *Eon*. What supports "the interrupt after the next instruction":
- the program's intent: *Eon*'s overrun test sits right after the switch, and under H-7 it fires on every iteration, so the main loop always runs at half rate;
- WinUAE's and vAmiga's sources, and vAmiga's on-time run;
- the recording he sent, whose hardware is unknown.

His own board run shows today's model behaviour, so it is not evidence for the change.

Precedent: R0556's answer 1, indirect evidence accepted for BPU = 7.
