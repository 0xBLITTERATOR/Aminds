# ADR-0023 Amendment A2 (R0563) — a level change made by a register write reaches the 68000's sample 3 colour clocks later: H-7 re-decided for the register-write path (convention CC-41)

**Status: DRAFT, Gate 1 revision 1, 2026-11-17. PROPOSED, not ratified.** Model: Sonnet 5.5 (the Gate 1 draft; the release's rule 14 deviation to Opus covers Gate 0 and the blind Gate 2). Everything below is a proposal for the blind Gate 2 and for Francesco's ratification; no ADR, register row, source file or golden has been edited.

- **Release:** R0563 *Eon's missing wolf head and lower bird flock*, a Reference-correcting release (Manifest 28.5, 31.4; `reference/README.md`, "The procedure"; ADR-0023 Amendment A1: base plus patch).
- **His words, verbatim, 2026-11-17:** *"R0563: Q1 a; Q2 a; Q3 a"*. As recorded in the Release Document (`releases/R0563_Eon_Interrupt_Sampling/R0563_Eon_Interrupt_Sampling.md`, "Status"):
  - **Q1 (a)**: candidate C3. A rise or fall of the interrupt level caused by a custom-register write (INTREQ, INTENA, the direct-mode AUDxDAT path; the writer the CPU or the Copper) reaches the CPU's IPL sample 3 CCK later. Chipset-event changes keep today's timing.
  - **Q2 (a)**: the same rule for a CPU stopped in STOP.
  - **Q3 (a)**: 3 CCK is stated as a convention, not as a sourced fact: *"a change made by a register write is never recognised at the end of the instruction that writes it; it is recognised at the next boundary"*.
  - The questions as asked are in Gate 0's Task 5 (`docs/gate0/t3_t4_t5_rule_amendments_question.txt`, "Proposed question"); his letters are read against them.
- **Evidence class (his decision, as received):** indirect: the program's intent, WinUAE and vAmiga (hypothesis grade), his recording. Precedent: R0556's answer 1 (ADR-0036 A4 / ADR-0026 A2 / ADR-0037 A2), accepted for BPU = 7.
- **Gate 0 record:** `releases/R0563_Eon_Interrupt_Sampling/docs/gate0_research.md` and `docs/gate0/` (cited **G0 t1**, **G0 t2**, **G0 t3**); the research `docs/research/eon_wolf/` on `research-eon-wolf` (`4f2046a4`), cited **EW**.
- **Gate 1 measurement (new in this draft):** a scratch prototype of the DESIGNED rule (not the research candidate) on the Reference tree, `docs/gate1/evidence/prototype_reference.diff.txt`; and the same design ported to the new machine's tree for the existing tests, `docs/gate1/evidence/prototype_machine_tests.txt`. Both are scratch, outside the repository's trees, never committed as code. What they measured is stated in A2.9; what they did not measure is stated there too.

---

## 0. FORM: one amendment, in ADR-0023; the other ADRs are annotated in place (the decision, with reasons)

**Proposal: ONE amendment text, applied as ADR-0023 Amendment A2. The clauses of ADR-0013 D2/D3, ADR-0015 D10, ADR-0024 D7, and the register rows are AMENDED IN PLACE by annotations that name A2, and receive no amendment number of their own.**

Reasons, from the precedents:

1. **There is one rule and one convention.** H-7 is a register row, not an ADR decision; the four ADRs cite it, none of them owns it. R0530 (ADR-0023 A1), R0549 (ADR-0036 A3), R0551 (ADR-0037 A1) and R0557 (ADR-0028 A1) each re-decided ONE convention in ONE ADR, and the clauses elsewhere that restate the convention were annotated, not given letters.
2. **The in-place form for another ADR's clause is already the project's.** ADR-0036 Amendment A2 changed ADR-0015 Decision 4's clause (3) and did it by the banner "AMENDED IN PLACE by ADR-0036 Amendment A2 (R0495/R0496, RATIFIED 2026-09-23)" at `docs/adr/0015-timed-bus-path.md:256-262`, with the deviation recorded in the amending ADR. ADR-0024 A1 did the same to ADR-0013 D3 and ADR-0015's list ("Annotation, 2026-09-11 — ADR-0024 A1", `docs/adr/0013-cck-master-clock-and-machine-step.md:265-276`, `docs/adr/0015-timed-bus-path.md:502-509`). Neither ADR-0013 nor ADR-0015 has a numbered amendment today.
3. **R0556's two letters are not the precedent here.** ADR-0026 A2 and ADR-0037 A2 were two letters for one text because two conventions lived in two ADRs (CC-14 in ADR-0026, C-DN3 in ADR-0037) and each ADR's own decision changed. Here the decision that changes is one: when the 68000's sample sees a level that a register write caused. Four letters (ADR-0013 A1, ADR-0015 A1, ADR-0023 A2, ADR-0024 A2) would restate it four times and invite four readings.
4. **Why ADR-0023 is the home.** It owns the level (D3's derivation, D4's composition at the read point), carries "H-7, recorded (F-10)" and its Future implications name H-7's re-read (`docs/adr/0023-interrupt-backbone.md:330-335`, `:414-415`), and the new state lives in the chipset (Paula). The CPU-side half (the request CCK of the last bus cycle, recorded by the bus and read by the poll) is small, and ADR-0015 D10 gets its banner.

**The alternative, stated for Gate 2 and for him:** a letter in each (ADR-0013 A1, ADR-0015 A1, ADR-0023 A2, ADR-0024 A2), the same text under four headings, as R0556 did for two. It is heavier and says no more. If Gate 2 prefers it, the text below splits without change: A2.3 D-A2.2 (the sample point) goes to ADR-0015 as its D10 amendment and D-A2.1, D-A2.3 to D-A2.7 stay in ADR-0023.

**Letters, checked** (`grep -n "^## Amendment"`): ADR-0023 has A1 only (`:422`) so this is **A2**; ADR-0024 has A1 only (`:298`); ADR-0013 and ADR-0015 have none (ADR-0015's "Amendment A2" strings name ADR-0036's). The convention number **CC-41** is the next free one (the highest in `docs/adr/*.md`, the state files, `src/` and `reference/` is CC-40; checked by grep, to be re-checked at ratification).

---

## A2.1 — The convention being re-decided, and why

**H-7** (register row, `CORRECTNESS_CAMPAIGN_STATE.md:350`): "IPL is sampled at the start of the step, the same CCK as the previous boundary" | reason: "Figure 5-11 does not fix the point relative to the instruction's last bus cycle" | trigger: "bus-trace evidence; Figure 5-11 re-read at the CIA/interrupt work". Carried by `MACHINE_TIMING_MILESTONE_STATE.md:1606` ("sample at the start of the step, same CCK as the previous boundary (ADR-0013 Decision 2)"), the registration line `:1461`, and last carried by `HISTORICAL_BOOT_MILESTONE_STATE.md:193` and `CUSTOM_CHIPSET_MILESTONE_STATE.md:580` (both "open; consequential since R0407; the boundary-poll convention stands").

**The model today** (read, not assumed): `am_machine_step` polls at the START of every step (`reference/src/machine/am_machine.c:283`; new machine `src/machine/am_machine.c:460`). It reads `chipset->ipl`, which `derive_ipl` writes EAGERLY inside every INTREQ/INTENA write (`reference/src/machine/am_chipset.c:194`; the write's tail `:2591`; the AUDxDAT site `:2001`; new machine `:222`, `:2553`, `:1955`). So a level a write raises is read by the very next poll, before the next instruction. *Eon*'s main loop (`move.w #$8004,$DFF09C` at `$C033B0`, then `cmp.l $C09580,d2` at `$C033B8`) takes its own SOFT interrupt before the compare, the compare fires its overrun branch on every iteration, the loop runs every other field, the loader is starved and the wolf part starts 139 fields late (EW findings §1, §4).

**What changed since H-7 was written** (G0 t1 §2, established): H-7's reason is inaccurate as written. The MC68000 User's Manual's Figure 5-11 (the figure is the UM's, p.5-10; the AHRM's chapter 5 has Figures 5-1..5-8 only) places "IPL2-IPL0 SAMPLED" at the falling clock edge that ends S4 of "LAST BUS CYCLE OF INSTRUCTION (READ OR WRITE)". R0325 knew the sample is in the last bus cycle and chose the boundary as a convention because the model then had no intra-instruction sampling grain (`docs/research` R0325 ground truth, ADR-0023 F-10, ADR-0024 D7). The grain exists in the model: every CPU bus cycle is a timed `am_bus_cpu_cycle` with a known request CCK.

**What the figure and the other sources do NOT settle** (G0 t1 §2-§3, unknown): Paula's latency from an INTREQ/INTENA write to its IPL pins; whether a change after the sample is recognised at that boundary; the sample with wait states. So **no primary source decides *Eon*** (G0 t1 §3). This amendment is a convention chosen on indirect evidence, by his decision.

---

## A2.2 — The evidence, stated exactly

**Primary (read at Gate 0; quotes there):**
- UM Figure 5-11, p.5-10: the three arrows measured on the rendered page: "IPL2-IPL0 TRANSITION" at the rising edge that starts S4, "IPL2-IPL0 SAMPLED" at the **falling edge that ends S4 of the last bus cycle**, "IPL2-IPL0 VALID INTERNALLY" at the end of S5 (G0 t1 §2). Corroborated by UM 5.3 p.5-15 ("sampled on the falling edge of the clock and is valid internally after the next falling edge"), Figure 10-4 note 1 p.10-13 (setup time #47 "guarantees their recognition at the next falling edge"), and UM 6.3.2 p.6-12 ("Pending interrupts are detected between instruction executions").
- AHRM node023D: Paula is clocked by CCK, takes register writes on RGA and drives IPL0-2 directly. **No timing between the two.** RKRM node0303, node030D: the order of events only. The PRM has no hit.
- PRM STOP, p.6-85: silent on the sample point of a stopped CPU.

**Indirect, by his decision (every item below the primary line is NOT a primary statement):**
- *The program's intent* [inferred]: *Eon*'s overrun test sits immediately after the switch and only makes sense if the self-raised interrupt arrives after it; under today's rule it fires on every iteration (EW §6).
- *WinUAE `3ce96be0ecf1…` and vAmiga `7ae95310…`*, **hypothesis grade (ADR-0060)**, as recorded by Gate 0 (G0 t1 §5; **not re-opened at Gate 1**): both delay every level change and give "taken after the NEXT instruction" for *Eon*'s instruction. Their shapes differ (WinUAE: 0.5 + 0.5 CCK pin delay and a 2 CCK lead before the last bus cycle; vAmiga: a 3-CCK pipe, the CPU polling inside the last bus cycle); their constants are in their own phase conventions. **They are counted as ONE hypothesis, not two** (R0530's framing: "their independence is not established").
- *vAmiga runs the demo with the script on time* (EW §4): an emulator run, admissible only as a statement of its authors' model.
- *His recording* of the demo (two frames at 1:40 and 1:44, hardware of unknown origin; not committed). *His own board run shows the model's present behaviour and is not evidence for the change.*

**The class, stated honestly:** the **CPU half** (the sample is inside the last bus cycle, not at the boundary) is PRIMARY, from one figure. The **Amiga half** (a register write's effect reaches the pins late enough that *Eon*'s write is not seen by its own instruction's sample) is **indirect**, with no hardware observation. The **number 3** is a convention (A2.4). Nothing here is a hardware capture or a bus trace; the trigger that re-opens the rule is in A2.8.

---

## A2.3 — The decision (what the Reference patch and the new machine implement)

**Terms.**
- **t_w**, a register write's CCK: the colour clock in which the write takes effect in the chipset: for the CPU, the CCK at which its bus cycle is granted (`bus->timing->cck` at the transfer point); for the Copper, the CCK of the tick that runs the MOVE. The chipset reads it from a copy of `timing->cck` that `am_chipset_tick` stores at its head (A2.3 D-A2.1; spec §2).
- **L = 3 CCK**, the register-write latency (constant `AM_CHIPSET_IPL_WRITE_LATENCY_CCK`).
- **s**, the sample CCK: **the request CCK of the CPU's last bus cycle** (recorded by `am_bus_cpu_cycle` after `settle_debt` and BEFORE any slot wait: the CCK at which the access first asks for the bus); **if the CPU has performed no bus cycle since the last poll, or if time has passed since the end of the step whose bus cycle it was** (a stopped CPU; the first step after a reset; a caller that advances the clock between steps, as the existing suites do), **the CCK at which the poll runs**. (The second clause is what makes a stale request unusable: the bus stamps the CCK at which each executed step ended, and the poll honours the recorded request only if the clock still reads that stamp.)
- **A register write** is exactly one of these three (enumerated from the code, both trees):
  1. a **CPU write** to INTREQ (`$DFF09C`) or INTENA (`$DFF09A`): memory's decode calls `am_chipset_custom_write_offset` (`reference/src/machine/am_memory.c:822`; `src/machine/am_memory.c:843`), which reaches `am_chipset_custom_write`'s SET/CLR tail (`reference/src/machine/am_chipset.c:2486` and `:2591`; `src/machine/am_chipset.c:2440` and `:2553`);
  2. a **Copper MOVE** to INTREQ or INTENA: `cop_execute`'s `am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2)` (`reference/src/machine/am_chipset.c:4545`; `src/machine/am_chipset.c:4488`), the same tail;
  3. the **direct-mode AUDxDAT entry**: a CPU or Copper write to AUDxDAT whose channel is idle with DMA off and its interrupt clear fires Figure 5-8's 000->010 arc, which sets AUDxIR (`aud_dat_write_event`, `reference/src/machine/am_chipset.c:5426`, `:5434`; the site `:1999-2001`; new machine `:1953-1955`). The channel's OWN DMA delivery also arrives at this case, but the arc requires /AUDxON, which a delivery never has, so it cannot enter.
- **Not register writes** (chipset events: today's timing is kept): every other site that sets an INTREQ bit: DSKSYNC (`reference/src/machine/am_chipset.c:3352`), DSKBLK (`:6066`, `:6246`), TBE (`:6408`), RBF (`:6522`), BLIT (`:7324`), VERTB (`:10376`), and PORTS/EXTER in the tick (`:10650`, `:10656`); and the PORTS/EXTER re-assert at the INTREQ write's tail (`:2588`, `:2589`, ADR-0023 A1.D2), which is the chipset's level-following and is counted INSIDE the write's before/after comparison (it can only undo part of a write's effect, never add to it). DMACON and ADKCON writes reach the same tail but never change the level and are not noted. A write to any other register is not a register write for this rule.

**D-A2.1 — The effect of a register write is hidden from every sample earlier than t_w + L.**
For a register write at t_w, the bits it CHANGED in INTREQ (and in INTENA, INTEN included) are read, for every sample s < t_w + L, with the value they had BEFORE the write; for s >= t_w + L they have their present value. **Every bit the write did not change is read as it stands** (a chipset event that sets a bit in the window is therefore NOT delayed by this rule, except as D-A2.4's residual and D-A2.5's enable case say). The level Paula presents to the poll is the existing derivation (ADR-0023 D3: INTEN gate, maximum over INTREQ & INTENA) applied to those read values. A rise AND a fall are both held: the level before the write is presented until t_w + L (the "fall" is the Disable race: A2.9 consequence 4).

**D-A2.2 — The 68000 samples at the request of its last bus cycle.**
At the poll that starts a step, the sample CCK s is as defined above, and the level the poll reads is D-A2.1's at s. It replaces "the boundary CCK" of ADR-0015 D10. The poll still runs exactly once per boundary (ADR-0012), still ORs `external_ipl` (CC-9, ADR-0023 D4: the connector's drive is not a register write and is not held), and the level-7 edge rule still works on the composed level AFTER the hold (the history records what is presented).

**D-A2.3 — A chipset-event change keeps today's timing (H-7 restated, not removed).**
A level change caused by a chipset event (the list above) is read by the poll at the boundary exactly as today. H-7 survives for that class with its reason rewritten: *the figure places the sample in the last bus cycle; the model keeps the boundary for event-raised levels because their raise CCKs (VERTB at line 0, BLIT at the last D, the CIA at its E edge, ...) are themselves conventions with no CCK-level source, and this release does not retime a family of conventions on no new evidence.* It is NOT a claim about hardware: one 68000 samples one set of pins, and the model now keeps two sample rules side by side (register-write changes at the request CCK; event changes at the boundary). That inconsistency is Q1 (a)'s scope choice, recorded as register row R-IPL-EVENTS (A2.7).

**D-A2.4 — Writes inside one window are merged.**
A second register write at t_w2 < t_w + L restarts the window at t_w2 + L; the bits both writes changed keep the value they had before the FIRST write, the bits only the second changed keep the value they had before the second. In effect both writes reach the sample together, at the later one's t_w + L (never earlier than D-A2.1 says for either). This is a simplification, not a measured fact: it is exact for one write per window, and for two writers (the Copper at every second CCK, the CPU at least every fourth) it delays the earlier write by at most L - 1 CCK. **Residual, disclosed:** a chipset event that sets a bit the same window's write also changed (the same INTREQ bit) is read at the window's end, up to L CCK late. **Measured on the three titles (prototype counters, `evidence/prototype_counters.txt`):** overlapping writes did not occur (0 merges in 117,981 / 38,281 / 36,290 level-bit-changing writes); chipset-event derivations inside an open window did (3 / 20 / 91), and the research candidate's output on them equals the designed rule's (same 70 F lines, same END totals). The same-bit case inside those events was not separated out. Both cases are pinned by new tests (spec §5).

**D-A2.5 — An enable written in the window holds the level, not the event.**
If the window's write is an INTENA write (or sets INTEN), a pending bit that it enables is not presented until the window ends, whether it was pending before or is raised by an event inside the window: the event is not delayed, its ENABLE is. (A frame-wrap VERTB latched in the window with the enable written in the same window is presented at t_w + L, not before.) This is D-A2.1 applied; it is stated because the first test of the existing suite that meets it asserts the opposite (`test_agnus_skeleton.c`, A2.9).

**D-A2.6 — A stopped CPU.**
While the CPU is stopped (or has done no bus cycle since the last poll) the sample is the poll's own CCK, so a register-write change (only the Copper can make one while the CPU is stopped) wakes the CPU at t_w + L; a chipset-event change wakes it as today (Q2 (a)). The sources are silent on a stopped CPU's sample point (PRM p.6-85, UM): the rule is coherent with the convention (one register-write latency, whatever the CPU is doing) and is **not exercised by the three titles** (0 holds while stopped, 0 Copper INTREQ writes: G0 t3 §6); it is proved by a new host test (spec §5).

**D-A2.7 — Reset.**
`am_chipset_reset` (power-on, `am_machine_reset`, and the RESET instruction: ADR-0023 D6, node0171) clears the window's state; `am_bus_reset` clears the request CCK, its valid flag and the step-end stamp; so a reset machine has no window and its first poll samples at its own CCK.

**D-A2.8 — The poll's comment and the headers' H-7 text are corrected in the same patch.**
`reference/src/machine/am_machine.c:254-258` says the sample point within the last bus cycle "is not legible in the sources on hand"; that is false (G0 t1 §2) and is replaced. So is the same sentence in `reference/include/aminds/am_chipset.h:3267-3272`, and `am_machine.h`, `am_bus.h` where they cite H-7 (spec §2.6). The new machine's copies (`src/machine/am_machine.c:431-435`, `include/aminds/am_chipset.h:3261-3267`, `include/aminds/am_machine.h:317`, `include/aminds/am_bus.h:265`) are corrected in the release's own change.

---

## A2.4 — The convention, in words (his Q3 (a)), and what the model realises

**CC-41 (new, numbered; R0563):** *"a change made by a register write is never recognised at the end of the instruction that writes it; it is recognised at the next boundary."* It is a **convention, not a sourced fact**: no source gives a Paula-side latency, and the sentence is what the three indirect pieces of evidence agree on. It is realised as **L = 3 CCK against the request CCK of the last bus cycle**.

**Why 3 and not 1 or 2** (G0 t3 §3, established for the model; confirmed by the Gate 1 prototype on *Eon*): in the model a CPU write is granted at W and its two CCK are charged afterwards; when it is the second-to-last bus cycle of its instruction (`move.w #imm,(xxx).L`: reads, the write, then the final prefetch) the final prefetch's request is exactly W + 2, because H-2 charges an instruction's idle remainder at its END. L = 1 or 2 still lets the write be seen (EW §5: late 128, not on time); L = 3 is the smallest that does not. When the write is itself the last bus cycle any L >= 1 hides it. The next instruction's last bus cycle requests at W + 4 at the earliest, so L = 3 and L = 4 both mean "seen exactly one instruction later"; 3 is the smallest.

**Where the sentence is NOT true in the model (disclosed, so the convention is not read as a theorem):**
- a word write followed by **two or more further bus cycles** (the first word of a long write to INTENA/INTREQ, a MOVEM, an instruction that writes and then reads again) is recognised at its OWN instruction's boundary if the last bus cycle's request is >= t_w + 3;
- overlapping writes (D-A2.4) can push a recognition one boundary later still;
- the figure's own sample is the end of S4, about 1.25 CCK after the request (no waits); the request CCK is the model's grid point for it and, deliberately, ignores wait states (the sample is not moved by the slot waits that are contention-dependent numbers no source gives; G0 t3 §2). That choice is a convention too (R-IPL-REQPOINT).

**Discharge trigger (stated here, carried as register row R-IPL-LAT):** a bus trace or logic-analyser capture of an A500's IPL pins against a program's INTREQ/INTENA write, or a primary statement of Paula's write-to-IPL latency, or a title shown to depend on the 1-, 2- or 4-CCK values.

---

## A2.5 — Base plus patch (ADR-0023 A1) and the new machine

Stated here; the line-level specification is `docs/gate1/spec.txt`.

- **The Reference** is corrected by ONE new patch, `reference/corrections/R0563_register_write_latency.patch`, cut against the named commit plus R0530, R0531, R0549, R0551, R0556 and R0557 (so its line numbers are exact for the sequential application), tag **`frozen-reference-r0563`**, listed in `reference/README.md` and `MANIFEST.sha256`. Files: `src/machine/am_chipset.c`, `src/machine/am_bus.c`, `src/machine/am_machine.c`, `include/aminds/am_chipset.h`, `include/aminds/am_bus.h` (and, for the H-7 comment sweep, `am_machine.h`).
- **The new machine** gets the same rule in the same functions, written by the release's own change, with the Oracle at epsilon = 0 as the check (A2.9).
- **Nothing line-granular reads the IPL** (G0 t3 §5, grep: `am_chipset_ipl` has one caller in each tree): the poll, the bus, the chipset's tick and the Copper are bus-process members, so the scanline structure is untouched (A2.10).

---

## A2.6 — What it amends: exact quotes and the annotation each receives

Quotations are of the files at `49f5175b`, line breaks joined to spaces. Each place is annotated in the project's form and not rewritten (A1's practice: "annotated in place, never rewritten"). In ADR-0023 the form is `> **[Amendment A2 to ADR-0023 (R0563), RATIFIED by Francesco <date>.]** ...`; in the other ADRs and the state files, `AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563)` as ADR-0015 `:256` does. **The ADR-0023 A1 text, D1-D7 and CC-7..CC-9 are not otherwise changed.**

**1. The register row H-7 — replaced by two rows** (`CORRECTNESS_CAMPAIGN_STATE.md:350`, the live row; `MACHINE_TIMING_MILESTONE_STATE.md:1606` and the registration line `:1461`). Quoted (:350): "| **H-7** | IPL is sampled at the start of the step, the same CCK as the previous boundary | Figure 5-11 does not fix the point relative to the instruction's last bus cycle | bus-trace evidence; Figure 5-11 re-read at the CIA/interrupt work |".
- Annotation: *AMENDED by ADR-0023 A2 (R0563): the reason is inaccurate (Figure 5-11, UM p.5-10, places the sample at the end of S4 of the last bus cycle; G0 t1 §2). H-7 now covers chipset-event level changes only ("sampled at the boundary CCK", kept, reason rewritten in A2.3 D-A2.3, trigger: bus-trace evidence). Register-write changes are CC-41 / R-IPL-LAT.*
- **Closed history, annotate and do not rewrite:** `CUSTOM_CHIPSET_MILESTONE_STATE.md:580` and `HISTORICAL_BOOT_MILESTONE_STATE.md:193` ("open; consequential since R0407; the boundary-poll convention stands; **R0408 disposed of it explicitly** (ADR-0024 D7) ..."): the same one-line annotation.
- **Finding (G0 t3 Task 4), for the session to resolve at the freeze:** H-7 appears in NO active register (not SIMD Paths, not the Reference's residual register `PLATFORM_INPUT_MILESTONE_STATE.md`); its last carrier is `HISTORICAL_BOOT_MILESTONE_STATE.md:193`. The amended rows are placed in the Reference's residual register (A2.7); whether a closure audit dropped H-7 or re-homed it under another id is to be checked then.

**2. ADR-0013 Decision 2** (`docs/adr/0013-cck-master-clock-and-machine-step.md:219-222`). Quoted: "... when an exception is recognised at the boundary at which the step begins — pending interrupts are sampled at the start of a step (Section 6.3.2, "between instruction executions"), never left recognised-but-unprocessed between steps, and a stopped CPU leaves the stopped state through exactly this clause;".
- Annotation: *AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563): the poll still starts the step and still runs once per boundary, so "sampled at the start of a step" stands as the place of the poll. What it samples changes: the level read is the one the 68000 sees at the request CCK of its last bus cycle (CC-41), not the level at the boundary CCK, for changes a register write caused.* D3's accuracy list (`:263`, "(H-2, H-3, H-6, H-7)") and its ADR-0024 A1 annotation (`:274`, "**H-7** (the poll boundary it starts at)") and Future implications (`:369-370` "sample point per H-7", `:377-379` "**H-6 and H-7** ... the IPL sample point — Figure 5-11") each receive: *H-7 is restated by ADR-0023 A2 (R0563): register-write changes are sampled per CC-41; chipset-event changes per H-7. Both stay event-accurate.*

**3. ADR-0015 Decision 10** (`docs/adr/0015-timed-bus-path.md:403-412`). Quoted: "10. **Clause (ii), the boundary poll, and STOP — decided here, implemented by R0353** (Decision 11): at each step's start the machine reads the interrupt level the chipset presents (`am_chipset_ipl`, a placeholder returning 0 until Paula) at the boundary CCK (H-7's convention, unchanged), keeps the previously presented level on the bus for level-7 edge detection ...".
- Annotation (banner form of `:256-262`): *AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563, RATIFIED <date>): "at the boundary CCK (H-7's convention, unchanged)" is replaced: the poll reads the level at the sample CCK of CC-41 (the request CCK of the CPU's last bus cycle, or the poll's own CCK if the CPU did no bus cycle since the last poll) for register-write changes, and at the boundary CCK for chipset-event changes. The bus gains three fields (`am_bus_t::cpu_req_cck`, `cpu_req_valid`, `cpu_req_end`): the first two record the last bus cycle's request CCK, written at step (3) of `am_bus_cpu_cycle` after `settle_debt`; the third is the CCK at which the step ended, written by `am_machine_step` after `am_bus_instruction_boundary`; the poll reads them, clears `cpu_req_valid`, and `am_bus_reset` zeroes all three. The level-7 edge history, `external_ipl`'s composition and "exactly once per boundary" are unchanged.* The list lines `:501` ("(H-2, H-3, H-6, H-7)") and `:506` ("H-7 remaining from this list") receive the same restating note as ADR-0013 `:263`.

**4. ADR-0023 F-10, "H-7, recorded"** (`docs/adr/0023-interrupt-backbone.md:330-335`). Quoted: "**H-7, recorded** (F-10): the IPL sample point becomes consequential for the first time (Paula now drives the level); the R0353 boundary-poll convention stands unchanged, and the Figure 5-11 re-read is deferred to the E-sync/bus-timing release — the model currently has no intra-instruction sampling granularity that could distinguish the readings, so re-reading now could not change any observable."
- Annotation: `> **[Amendment A2 to ADR-0023 (R0563), RATIFIED by Francesco <date>.]** Superseded: the figure was re-read (UM p.5-10: the sample is at the end of S4 of the last bus cycle), the granularity exists (every CPU bus cycle has a request CCK), and *Eon* is an observable that distinguishes the readings. The poll's convention now differs by cause: register-write changes CC-41, chipset-event changes H-7.` Future implications `:414-415` ("The E-sync release changes CIA *access timing* only; the backbone is untouched; H-7's re-read lands there."): *the re-read landed at R0563 (A2).* **D4's composition at the read point (`:169-177`) stands**: the connector's `external_ipl` is composed after the hold and is not held; the amendment applies the hold to Paula's part only.

**5. ADR-0024 Decision 7, "H-7 disposition"** (`docs/adr/0024-e-synchronized-access.md:207-213`). Quoted: "7. **H-7 disposition** (Gate 2 F-10): recorded deferral, again with its reason — the IPL sample point needs intra-instruction sampling granularity to matter, and R0408 adds none (the ESYNC cost changes cycle DURATIONS; the poll still samples at the boundary). H-7's re-read moves to the bus-trace/Visual68000 track, where intra-instruction evidence first exists. The milestone row updates."
- Annotation: *Superseded by ADR-0023 Amendment A2 (R0563): the re-read was done on the UM's Figure 5-11 and a program (Eon); the bus-trace track still owns the discharge of CC-41's trigger and H-7's.* A1's annotation `:334` ("**H-7** (the poll boundary it starts at), which remain from ADR-0015's list") receives *the poll boundary applies to chipset-event changes; ADR-0023 A2.*

**6. ADR-0012, named for the record** (`docs/adr/0012-autovectored-interrupt-entry.md:437`, "The instruction-boundary poll. Whoever owns the execution loop must call this primitive exactly once per boundary ..."). **No annotation**: the poll still runs once per boundary and `am_cpu_request_autovector_interrupt` is unchanged; only the level the machine passes to it changes. (Named so a reader of ADR-0012 can see it was checked.)

**7. Comments and headers that state H-7**, both trees: `reference/src/machine/am_machine.c:254-258`, `reference/include/aminds/am_chipset.h:3267-3272`, `reference/include/aminds/am_machine.h:260`, `reference/include/aminds/am_bus.h:262`; `src/machine/am_machine.c:431-435`, `include/aminds/am_chipset.h:3261-3267`, `include/aminds/am_machine.h:317`, `include/aminds/am_bus.h:265`. The Reference's go through the correction patch only.

**8. Tests that name H-7:** `tests/machine/test_machine_boundary_poll.c:33` and `:1208` (the sentence "the boundary CCK it happens at is the one the step begins on (H-7's convention)": true of `am_chipset_ipl`, which is unchanged; the sentence gains "for chipset events"). The tests the prototype shows change are in A2.9 and spec §5.

**9. The Release Document's** "the AHRM (Figure 5-11 re-read ...)": read "the MC68000 User's Manual" (Gate 0's note).

---

## A2.7 — Register (owner and trigger on every row, F-18)

- **H-7** (restated): chipset-event level changes are sampled at the boundary CCK. Owner: the Reference's residual register (`PLATFORM_INPUT_MILESTONE_STATE.md`). Trigger: bus-trace evidence, or a title shown to depend on an event-raised level's sample.
- **CC-41 / R-IPL-LAT**: the register-write latency L = 3 CCK is a convention (A2.4). Owner: the same register. Trigger: a bus trace or a primary statement of Paula's write-to-IPL latency; a title shown to depend on L = 1, 2 or 4.
- **R-IPL-EVENTS**: two sample rules side by side (D-A2.3); the physically coherent shape is C2 (every change delayed), rejected on scope and golden cost, not on falsity (A2.8 B). Trigger: any title whose behaviour depends on an event-raised level's timing; or the same trigger as H-7.
- **R-IPL-REQPOINT**: the sample is the request CCK of the last bus cycle, ignoring wait states (A2.4). Trigger: a bus trace, or a title shown to depend on a contended last cycle.
- **R-IPL-OVERLAP**: D-A2.4's merge and its same-bit residual. Trigger: a title with INTREQ/INTENA writes from the Copper and the CPU inside 3 CCK of each other that depends on it.
- **R-IPL-STOP**: a stopped CPU's sample point is not sourced (D-A2.6). Trigger: UM/PRM text on it, or a bus trace.
- **Closed by this amendment:** H-7's inaccurate reason (recorded, the row restated); ADR-0023 F-10's deferral; ADR-0024 D7's deferral.

---

## A2.8 — Alternatives considered (and what each costs)

**A. H-7 kept; *Eon*'s cut recorded as a known consequence** (option b of Gate 0's proposed Q1; the letters of the questions as he received them are in the Release Document, and his Q1 (a) is C3). Rejected by his Q1 (a). Cost it carries: the wolf head and the lower flock stay missing; the model keeps a reading its own re-read of the figure shows the sources do not support as written. Reopen: never needed unless a hardware trace shows the 68000 does see an instruction's own self-raised interrupt, in which case CC-41 is withdrawn in one comparison (the patch is isolated).

**B. C2, every level change delayed 3 CCK** (option c of Gate 0's proposed Q1). The physically coherent shape (one pin set, one sample rule; both emulators are C2-shaped). Rejected by his Q1 (a) on scope (Smallest Correct Change, Manifest 6.5) and cost: it retimes VERTB, BLIT, the CIAs and every other event on no new evidence for any of them, and moves **2,862 / 5,139 / 6,047** F lines of *Workbench 1.3* / *Capricorn One* / *State of the Art* that were never inspected (G0 t3). **This is a scope argument, not evidence that C2 is wrong** (G0 §3). Recorded as R-IPL-EVENTS.

**C. The research candidate as it stands (one timestamp, one old-level slot, globals).** Rejected: a chipset event inside the 3-CCK window is masked, because the poll presents the PRE-write level and hides the event's raise (G0 t3 §1); and the state lives in globals, invisible to `machine_state_equal`, snapshots and reset. **The Gate 1 prototype implements D-A2.1 instead and reproduces the candidate's goldens exactly (A2.9), so on the acceptance set the two coincide; they differ where a chipset event meets a window.**

**D. Cancel the hold when a chipset event changes the level in the window** (a smaller state: one old level, one stamp). Rejected: it would show the write's effect EARLY whenever an event coincides, which breaks the convention exactly in the case the hold exists for, and it needs the same event-detection hook as the mask design. Kept as the fallback if Gate 2 finds the masks heavier than the case deserves; the cost of that fallback is stated here, not hidden.

**E. A single new level per write, a small ring of the last N writes (exact for overlapping writes).** Rejected for now: three writes inside 3 CCK is about the most the machine can make (the Copper at c and c+2, the CPU in between), and no write in the acceptance set's runs overlapped another's window (0 merges, above); D-A2.4's merge is the smallest correct change. R-IPL-OVERLAP carries it.

**F. Another value of L.** L = 1 or 2 does not change *Eon* (G0 t3 §3, EW §5); L = 4 gives the same outcome as 3 for one-instruction cases and is a further unsourced step; L = 3 is the smallest value that realises the convention. Not chosen: L >= 5 (it would defer past the next boundary for short instructions).

**G. A boundary-referenced hold** (hide changes younger than N CCK at the BOUNDARY, as the research's "IPL change seen only if older than 4 / 8 CCK" knobs). Rejected: it makes the rule depend on the slot waits of the final prefetch (4-8 CCK under a five-plane display), a contention-dependent number no source gives (EW §5: 4 CCK still 139 late, 8 CCK on time). The request CCK is insensitive to waits.

**H. The stopped CPU keeps today's rule** (option b of Gate 0's proposed Q2). Rejected by his Q2 (a): a second latency rule for one CPU state, with no source, for a case no title exercises.

---

## A2.9 — Consequences

1. **The goldens (measured by the Gate 1 prototype of the DESIGNED rule on the Reference exporter, `evidence/prototype_goldens_run.txt`, `prototype_changed_f_lines.txt`, `prototype_end_totals.txt`).**
   - **68 + 1 + 1 differing F lines**: *Workbench 1.3* 68 of 6,000 (audio hashes only; frames equal; fields 453..3142, in pairs), *Capricorn One* 1 of 12,000 (field 219), *State of the Art* 1 of 12,800 (field 4008). **They are the research candidate's 70 lines, byte for byte** (`mine_new` equals the candidate's changed side of G0's `f_line_diffs.txt`, checked by `sort`/`cmp`).
   - **The three END totals** change as G0 t3 recorded: *Workbench 1.3* `ab299a347df68471` -> `afad6b6db3edfa06`, *Capricorn One* `26f31b66fe4dd40a` -> `c2ef45e269d68d29`, *State of the Art* `a0440995fdf06bda` -> `6bbc51705a9f06ba`; the S (stage) lines are unchanged (measured on the prototype: all three titles' S lines equal `golden/`'s; G0 t2 says the same of the candidate).
   - **All 70 are neutral** (G0 t2, section 2: *Capricorn One* field 219 one field's 30-CCK white/black split on screen, a drift from Exec's Enable taking the blitter interrupt one instruction later; *State of the Art* field 4008 two CCK off screen; *Workbench 1.3* silent-audio sample splits). One of Capricorn's differences is visible on the board for one field. **Gate 3 re-derives the list from the correction patch itself; if it differs from the 70, the release stops and each new difference is explained before anything is committed.**
2. ***Eon*.** On the prototype Reference (script op3 at `$C05FD4`, `evidence/prototype_eon_script_timeline_designed.txt` against `..._base.txt`): the wolf part switches at field **4913 with late 0** (base: 5052, late 139); the planet switch at 5656 stays on time; *1686* late 9 (base 31). The scratch candidate gave the same numbers (EW §5). **The wolf head's pictures are not re-measured by Gate 1** (the frames were taken by the research on the candidate); Gate 3 re-takes them on the correction and on the new machine.
3. **Tests that change under the rule (measured on the design ported to the new machine, `evidence/prototype_machine_tests.txt`; 34 of the 78 candidate tests built and ran in the ad-hoc build, the rest need libraries it lacks):**
   - **`tests/machine/test_machine_interrupts.c` fails (9 checks)**, at `:635` (the soft-interrupt chain) and in the NMI-by-composition chain `:927`: it writes INTENA/INTREQ through the harness (at the CCK where the preamble's last step ended) and asserts that the very next poll takes the interrupt. Under CC-41 the next poll still sees the pre-write level (the write is at the end of the step), and the interrupt is taken one boundary later. It is amended where the assertion lives (one executed NOP between the write and the expected entry), the one thing that belongs to an older release's file (`CLAUDE.md`).
   - **`tests/machine/test_copper.c` (`:1571`, the Copper's COPER chain) and `tests/machine/test_agnus_skeleton.c` (`:910`, the VERTB chain) passed after the step-end stamp**: both advance the clock by thousands of CCK between the register write and the step, so the request CCK they would otherwise read is stale (without the stamp they failed 2 and 3 checks; `test_agnus_skeleton`'s chain is the D-A2.5 enable case in the stale form). This is why the stamp is part of D-A2.2 and not an extra.
   - **Unchanged (pass on the prototype):** `test_machine_boundary_poll.c` (the two H-7 sentences are about `am_chipset_ipl`, unchanged), `test_audio_dma.c`, `test_sprite_dma.c`, `test_timing_master_clock.c`, `test_blitter.c`, and R0530's `test_irq_level.c`, `test_irq_chain.c`, `test_irq_copper.c` (run on the first prototype, before the stamp, built against the new machine; zero FAIL lines; not re-run after). **Not measured at Gate 1:** R0559's `test_audio_lazy_diff.c` (a differential against the Reference; it needs both trees corrected and its script's arguments) and every test that did not build. Gate 3 runs the whole `ctest`.
4. **The fall, and the Disable race.** A write that clears or disables (INTENA `$4000`, an INTREQ clear) is held too: the higher level is presented until t_w + L. An interrupt that was already pending can therefore be taken at the boundary of the instruction that disables it. On the acceptance set it happened ONCE (*Workbench 1.3* field 826, a level-3 entry right after Exec's Disable; interrupt entries 9,896 against 9,898: G0 t3 §2). **This is the physically expected race and the model has no source for its width; it is recorded as the cost of Q1 (a) holding falls, not as a defect.** [inferred: no primary statement; the emulators agree in outcome.]
5. **Cost statement, symmetrical (Manifest 24.3).** (i) Titles that raise their own interrupt and test something before taking it (*Eon*) now work; (ii) titles that disable and expect no further interrupt from that instruction on may now see one (item 4); (iii) one more state and one more load per poll and per tick, no per-CCK work beyond one 64-bit store (A2.9 item 7); (iv) the model keeps two sample rules (R-IPL-EVENTS).
6. **The board.** The rule runs in the bus process and the barrier hash covers the new fields (spec §3), so host and board remain comparable; the board's three-title Oracle and *Eon* with the swap gesture are Francesco's sitting (spec §9). Nothing here claims a board result.
7. **Performance (§7.3, third).** The poll's fast path is two loads and a compare (`(req_mask | ena_mask) != 0 && s < until`); the slow path (a window is open) is one 14-iteration derivation, and it ran once per level-bit-changing write (117,981 / 38,281 / 36,290 times in the three runs, `prototype_counters.txt`; the total number of polls was not counted). The tick stores one `uint64_t`. Not measured at Gate 1; Gate 3 reads the host's speed and the board's `throttled` against the R0559 baseline. [unknown]

---

## A2.10 — Scanline determinism (§4.4, §17.3) and the §2.3.1 reading

- **The rule reads and writes only the bus process's own state at the colour clock it runs**: the chipset tick, the Copper, the CPU's bus cycle and the poll are bus-process members ("Every interrupt source ... is a member of the bus process and raises at its exact colour clock", `Aminds_Development_Manifest_v2.1.md:1975`). It adds no cross-process dependency and no barrier input; Denise, Paula's output and presentation never read the IPL (grep, G0 t3 §5). The new fields enter the complete barrier hash by content (spec §3), as machine state, not as an exclusion.
- **§2.3.1 / §2.3.2** (the Frozen Reference): applied, not amended; the Reference is corrected by a Reference-correcting release as those sections and ADR-0023 A1 provide. R0563 is the seventh correction (R0530, R0531, R0549, R0551, R0556, R0557 before it).
- **The Perceptual Oracle (§17.8), epsilon = 0, is the check that the new machine equals the corrected Reference** (spec §6). Nothing in the rule's design depends on which tree is measured: both carry the same functions.

---

## A2.11 — Obligations on Gate 3 (the list; the spec is the detail)

1. The correction patch, its manifest, README entry and tag (spec §7); the new machine's equal change; the comment sweep (A2.6 item 7).
2. The new tests in `releases/R0563_Eon_Interrupt_Sampling/tests/host/`, each built twice (new machine and `aminds_reference`) as R0530's were (spec §5).
3. `test_machine_interrupts.c` amended where it lives; the rest of `ctest` read (A2.9 item 3).
4. The goldens regenerate-and-compare: the 70 F lines and three END totals are the check; any other line stops the release (spec §6).
5. *Eon*'s host check from the research's measure (spec §8). 6. The register edits and the annotations of A2.6 at the ratification commit.
7. The board sitting is outlined (spec §9) and is Francesco's alone.

---

## A2.12 — Questions for the ratification (draft, English; the session puts them to him in Italian)

- **R1.** One amendment (ADR-0023 A2) with in-place annotations elsewhere (this text), or a letter in each of ADR-0013, ADR-0015, ADR-0023, ADR-0024? (a) one, as proposed; (b) a letter in each.
- **R2.** D-A2.1's per-bit hold (events are not masked) as written, or the smaller "cancel on event" fallback of Alternative D? (a) per-bit; (b) the fallback.
- **R3.** D-A2.4's merge of overlapping writes accepted as the smallest correct change, with R-IPL-OVERLAP? (a) yes; (b) a ring (Alternative E).
- **R4.** The Disable race (A2.9 item 4) accepted as the declared cost of holding falls? (a) yes; (b) hold rises only (a change to his Q1 (a)).
- **R5.** `tests/machine/test_machine_interrupts.c` amended where it lives (and any other older test Gate 3's `ctest` shows)? (a) yes.
- **R6.** CC-41 and the rows of A2.7, and H-7 re-homed in the Reference's residual register? (a) yes.
- **R7.** Gate 3 on Sonnet 5.5 (the default; the design is built and prototyped, the mechanism is not new), or Opus? (a) Sonnet.
