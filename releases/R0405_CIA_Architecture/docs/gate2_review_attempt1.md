<!-- R0405 Gate 2, first attempt - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus, effort max), 2026-08-26. Archived verbatim as release evidence; the fourteen conditions are applied as ADR-0022 revision 2. -->

# ADR-0022 — Gate 2 Architecture Review

**Reviewer context, stated per the No Magic rule (§7.2).** The Machine Timing design-phase model pin is closed and removed: `/home/francesco/projects/Aminds/.claude/settings.json` carries `permissions` only, no `model`/`fallbackModel` keys. This Gate therefore ran on its ordinary frontmatter default (Opus), which matches the model actually in force. No substitution to record under rule 14.

**Verification posture.** No repository file was read-modified. All probes were written to the session scratchpad. Five primary-source nodes not present in the session cache were fetched from the same host R0404 used (`amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/`) and cached to `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2/`.

---

## Verdict

**FAIL**

Recommendation for Francesco's approval, not a completed gate-pass. Final authority over architecture and release approval is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

---

## Summary

The ADR's overall shape is right and I would expect it to survive re-attempt largely intact: one 8520 model with per-instance wiring, machine-time-derived clocking, the documented decode, and interrupts deliberately staged. Three of its seven decisions, however, cannot stand as written. Decision 5's reset state is adopted as numbered convention **CC-4** while the AHRM's own Appendix F states the 8520 reset state explicitly — and states it *differently* (timer latches reset to all ones, not zero); this is a §6.4 violation, not a rider. Decision 6 keeps `handle_reset`'s direct overlay assertion as "belt-and-braces", which leaves unfulfilled the explicit obligation ADR-0016 Decision 5 wrote in the imperative and assigned to this milestone, and makes the ADR's "**Amends:** nothing" header false. Decision 3 routes memory accesses to the CIA instances through a wiring path that **does not exist in the code**, and the two obvious ways to create it either close the `Memory → Bus → Chipset → Memory` cycle ADR-0015 Decision 1 exists to break, or break `machine_state_equal` in three test files. Underlying all of this, R0404's record claims "Appendix F fetched complete this session" and it was not: five child nodes of `node014C` — including one titled **"RES - reset input"** — were never fetched, and every one of them is on-point for a numbered convention this ADR adopts. The R0398 rule exists precisely so a pre-freeze pass can send a design backward; that is what I am doing, with a narrow and well-defined re-attempt path.

---

## Findings

### F-1 — BLOCKING. CC-4 is not a convention. The AHRM documents the 8520 reset state, and contradicts the ADR's version of it.

**Claim.** ADR-0022 Decision 5 and the design's §4 assert "Reset state is **CC-4** (all-zero; DDRs inputs; ports at pulled-up idle) pending a datasheet source" and "The AHRM appendix does not state reset values". Both statements are false.

**Evidence.** AHRM Appendix F, *Interface Signals / RES - reset input*, node0153, verbatim (fetched this session; not in the R0404 cache):

> "A low on the RES pin resets all internal registers. The port pins are set as inputs and port registers to zero (although a read of the ports will return all highs because of passive pull-ups). The timer control registers are set to zero and **the timer latches to all ones**. All other registers are reset to zero."

**Impact, and why it is not cosmetic.** The reset latch value is observable and load-bearing. Under CC-4 as written (latch = 0), a program that sets CRA START without first writing TALO/TAHI underflows every E period forever. Under the source (latch = $FFFF), the counter reloads $FFFF on that first underflow and the period is 65536 E. Two different machines. A second AHRM statement in the same appendix, node0136, also documents a reset effect the ADR does not carry: "The toggle output is set high whenever the timer is started, and **set low by RES**."

**What resolves it.** Delete CC-4. Replace Decision 5's reset clause with node0153's text as a transcription, with the timer latches at $FFFF, the port-read-returns-highs rule sourced rather than conventional, and node0136's toggle-output rule carried. If any residue genuinely remains undocumented (e.g. whether TOD is stopped or free at reset — node013C makes stopping a consequence of a *write*, so "not stopped" is an inference), number *that* residue, and say it is an inference from node013C rather than a convention.

---

### F-2 — BLOCKING. Five on-point Appendix F nodes were never fetched, and all four numbered conventions rest on the gap.

**Claim.** R0404's record states: "Appendix F fetched complete this session… and cached to the session scratchpad." Appendix F was not fetched complete.

**Evidence.** `node014C.html` ("Interface Signals") in the session cache links seven children. The cache contains two of them (`node014D` Clock input, `node014E` CS). Missing: `node014F` (R/W), `node0150` (RS3-RS0), `node0151` (DB7-DB0), `node0152` (IRQ), `node0153` (RES). I fetched all five. Their relevance is one-to-one with the ADR's own open points:

| node | title | which ADR-0022 point it bears on |
|---|---|---|
| 0153 | RES - reset input | **CC-4** (F-1 above) |
| 0151 | DB7-DB0 | **CC-1** — "These pins are **high impedance inputs** unless CS is low and R/W and 02 are high" |
| 0152 | IRQ | Decision 7's `/IRQ` — "IRQ is an **open drain** output… An external pull-up resistor holds the signal high, allowing **multiple IRQ outputs to be connected together**… normally off (high impedance) and is activated low" |
| 0150 | RS3-RS0 | Decision 3's decode — "The address inputs select the internal registers as described by the register map" |
| 014F | R/W | Decision 3's access model |

**Impact.** §6.4 says uncertainty "must trigger investigation against Authorized Technical Ground Truth, not speculation." A numbered convention adopted while a node *titled after the exact question* sits unread in the same appendix is speculation with a number on it. Four conventions were adopted under that condition; one of them (CC-4) is now demonstrably wrong, which is the empirical proof that the gap mattered.

**What resolves it.** (a) Read all five nodes and re-derive Decisions 3, 5, 6 and 7 against them. (b) Record an erratum against R0404's frozen record correcting the "fetched complete" claim (§30.9, §11.2) — the record is otherwise excellent and this is a bounded correction, not a re-run. (c) Before re-attempting Gate 2, sweep Appendix F's link graph for any other unfetched child, and say in the ADR that this was done.

---

### F-3 — BLOCKING. Decision 6 does not discharge ADR-0016 Decision 5's explicit, imperative obligation, and the ADR's "Amends: nothing" header is therefore false.

**Claim.** ADR-0016 Decision 5 assigned this milestone a specific, named obligation, and ADR-0022 Decision 6 declines it while claiming to amend nothing.

**Evidence.** `/home/francesco/projects/Aminds/docs/adr/0016-historical-address-map.md`, Decision 5, verbatim:

> "…historically RESET asserts the RESET line, the peripherals reset, and CIAA's PRA returning to its reset state is what restores the overlay; with no CIA there is nothing to route through… `handle_reset` → `am_memory_set_overlay` is therefore a **disclosed shortcut across a component that does not exist yet**; the Custom Chipset milestone, which claims the CIA windows and the overlay's clearing policy (Decision 9), **re-routes this call through CIAA and must not assume this code already does**."

ADR-0016 is ratified (Francesco, 2026-08-24) and therefore normative under §11.1. ADR-0022 Decision 6 says instead: "The reset sequence's direct assertion remains as a second, harmless writer."

The sources ADR-0016 D5 was reasoning from are now in hand and confirm it exactly. AHRM node0171: "**The 68000 RESET instruction works much like external reset or power on.** All memory and AUTOCONFIG cards disappear, and the ROM image appears at location $00000000. The difference is that the CPU continues execution with the next instruction." Together with node0153 ("A low on the RES pin resets all internal registers… port pins are set as inputs"), the historically faithful chain is RESET → CIA RES → DDRA=0 → OVL pulls high → overlay asserted.

**The concrete defect this leaves.** `/home/francesco/projects/Aminds/src/machine/am_cpu.c:51427` (`handle_reset`) calls `am_memory_set_overlay(memory, 1)` and nothing else; the design does not make RESET reset the CIAs. After a RESET instruction the model is therefore in a state real hardware cannot occupy: `memory->overlay == 1` while CIAA still holds DDRA = $03 and PRA bit 0 = 0, i.e. the chip that owns the overlay says "off". The next write to CIAA PRA or DDRA — even one writing the *same* value — re-derives the effective level and drives the overlay back off. That is a §7.3 priority-1 (Historical Fidelity) defect, not a maintainability nicety, and it is precisely what "belt-and-braces" conceals.

**"Belt-and-braces: design or fudge?"** Fudge, and demonstrably so in a second way. At power-on there is no second writer at all: `am_machine_reset` calls `am_chipset_reset` *before* `am_memory_reset` (`/home/francesco/projects/Aminds/src/machine/am_machine.c:107-118`), `am_chipset_reset` has no memory pointer, and nothing propagates OVL. `am_memory_reset` asserts `overlay = 1` on its own (`am_memory.c:233`). So the design's claim that reset asserting the overlay is "now **derived from the chip**" is decorative: at reset it is still asserted by memory, exactly as before, and the CIA derivation is unreachable. The two writers are not redundant; one of them is the only one.

**What resolves it.** Decision 6 must state a single authority and route RESET through it. Options, in the order I would rank them:
1. `handle_reset` publishes a "RESET line asserted" effect that `am_machine_step` (the one component that already sees every subsystem) consumes by resetting the CIAs; the CIA-derived OVL then asserts the overlay. Keeps `am_cpu.c` free of any chipset dependency.
2. Give the reset path a chipset handle and reset the CIAs directly, accepting a new `am_cpu.c → am_chipset` edge. Note this would *not* trip `tests/check_bus_discipline.sh`, which greps only for `am_cpu` inside `am_chipset.c` — the reverse direction is unguarded.
3. Keep the shortcut, but number the divergence explicitly, state the observable (CIA registers unreset after RESET), and name the release that closes it. This is the weakest option and it still amends ADR-0016 D5.

Whichever is chosen, the ADR's **Amends** header must change: it amends ADR-0016 Decision 5, or it discharges it. It cannot amend nothing.

---

### F-4 — BLOCKING. There is no wiring path from a memory access to a CIA instance. The design assumes one that does not exist.

**Claim.** Decision 3 says "Memory routing implements the documented decode" and never says how `am_memory` obtains a CIA. It cannot, today.

**Evidence, traced in code.**
- `am_memory_t` (`/home/francesco/projects/Aminds/include/aminds/am_memory.h`) holds exactly one outbound pointer: `struct am_bus *bus`.
- `am_bus_t` (`/home/francesco/projects/Aminds/include/aminds/am_bus.h`) holds `struct am_timing *timing` and `struct am_chipset *chipset`, both forward-declared.
- `am_machine_init` (`am_machine.c:76-83`) performs the only two wirings that exist: `am_bus_init(bus, timing, chipset)` and `am_memory_attach_bus(memory, bus)`.

So the only *existing* route is `memory->bus->chipset->cia_a` — memory reaching through the bus's private wiring to a third component. That is a layer bypassing another layer to reach hidden implementation details (§14.2) and an implicit communication path (§16.3), and it contradicts `am_bus.h`'s own stated ownership: "It owns no memory, no CPU state and no chipset state."

**The OVL direction makes it worse.** `am_bus.h` states the structural rules verbatim as "what breaks the **Memory -> Bus -> Chipset -> Memory** call cycle". Decision 6 has the CIA calling `am_memory_set_overlay` — i.e. it closes exactly that cycle, in response to a write that arrived *through* memory. And if the CIA holds a stored `am_memory_t *` back-pointer to do it, every determinism test breaks immediately: `machine_state_equal` compares the chipset with `memcmp(&a->chipset, &b->chipset, sizeof(a->chipset))` (`/home/francesco/projects/Aminds/tests/machine/test_machine_timed_bus.c:127`, and near-identical copies in `test_machine_boundary_poll.c:124`, `test_timing_master_clock.c:165`, `test_machine_skeleton.c:43`), so two machines at different addresses would compare unequal by construction.

**What resolves it.** The ADR must contain an explicit routing decision. My recommendation, which costs nothing structurally and leaves the arrow one-way:
1. Add `am_memory_attach_chipset(am_memory_t *, struct am_chipset *)` (or `_attach_cia`), forward-declared in `am_memory.h`, included only in `am_memory.c` — the exact E3 pattern `attach_bus` already uses — wired in `am_machine_init` and nowhere else (ADR-0015 Decision 1).
2. For OVL, invert the direction: `am_cia_write()` returns its side effects (including the effective OVL level) to its caller, and `am_memory.c` — which is the caller and which **owns** `overlay` per ADR-0016 Decision 4 — applies it to itself. No cycle, no back-pointer, no `memcmp` breakage, and memory remains the single authoritative writer of its own state (§15.6).
3. Define the bench posture: `am_memory_init` leaves the chipset pointer NULL (the tested "no bus, no timing" posture, `am_memory.h`), so a CIA-window access with no chipset attached needs stated behaviour. Falling back to the DEVICE placeholder is the obvious answer, and it must be *stated*, not defaulted (§7.2).

---

### F-5 — CONDITION. CC-1's premise is wrong, and its real gap is a byte access, not a word access.

**Evidence.** Node0151 documents the undriven-lane behaviour: the 8520's data pins "are high impedance inputs unless CS is low and R/W and 02 are high". So the undriven lane is documented as floating; what is undocumented is what the *Amiga's* bus returns on a floating lane, which is a Gary/Buster question, not an 8520 question. CC-1's stated discharge trigger ("hardware evidence or schematics" about the CIA) points at the wrong artefact.

**A second, unstated gap.** The design says CIAA "responds at odd byte addresses in its window". It never says what a plain **byte** access at the wrong parity does — `MOVE.B $BFE000,D0` selects no CIA under the design's own decode. That case is not covered by CC-1 as phrased ("a word or long access…"), and the acceptance suite the design promises ("a decode suite asserting the documented don't-cares and CC-1") would have to invent behaviour at Gate 3.

**Two things in CC-1's favour, worth recording.** First, $00 is defensible over open-bus: it is deterministic (§7.3 priority 4) and unsourced-open-bus is not. Second, CC-1 costs no new code: `path_word_read` (`am_memory.c:171-179`) already composes a word from two independently resolved byte reads, and the non-CIA byte of a CIA-window word already resolves to the DEVICE placeholder returning `0x00`. A `MOVE.L $BFE000,D0` likewise already performs two word cycles, hitting CIAA register 0 twice — which is what the hardware does, and which the ADR's singular phrasing ("performs *the* byte access") understates.

**What resolves it.** Restate CC-1 as: the selected chip's lane behaves as the byte access; the unselected lane is documented high-impedance (node0151) and the model returns $00 by convention, matching the window's existing placeholder; discharge trigger is A500 bus-buffer behaviour, not the 8520. Add the wrong-parity byte case explicitly. Note that a long access is two byte accesses to the same register and that this is faithful.

---

### F-6 — CONDITION. The enumerated 8520 semantics are incomplete, while the design claims they are complete.

Decision 5 says "The 8520 semantics are implemented **as quoted**" and enumerates them. Under §11.1 an implementer follows the approved spec, so an omission here becomes an omission in code. Four documented rules are missing:

- **node0137, verbatim:** "In one-shot mode, a write to timer-high (register 5 for timer A, register 7 for Timer B) will transfer the timer latch to the counter and **initiate counting regardless of the start bit**." This composes with — and is not implied by — node0139's stopped/running rule that the design does carry. It is also the single most commonly exercised CIA timer idiom in real software.
- **node0146/0148, START:** "This bit is automatically reset (= 0) when underflow occurs during one-shot mode." The design says underflow "stops (one-shot)"; the register-visible read-back is a distinct observable.
- **node0146/0148, LOAD:** "this is a strobe input, there is no data storage; bit 4 will always read back a zero and writing a 0 has no effect." Bit 4 is *used*, so the "unused bits read 0" rule the design does carry does not cover it.
- **node0131:** "When you READ a PR register, you read the actual current state of the I/O pins… regardless of whether you have set them to be inputs or outputs." This is the rule that makes Decision 6's OVL derivation correct; it appears only implicitly, inside the OVL discussion.

Additionally, the design should state once, explicitly, that Appendix F is a *partial* description of the part and that any 8520 behaviour it omits is modelled as absent. That is itself a convention (§7.2), and after F-1 it is clearly one worth numbering.

---

### F-7 — CONDITION. The node014B resolution is right but under-argued, and discards evidence that in fact corroborates it.

**Evidence.** Node014B's two binary strings are transposed **as a pair**, not merely in their last bit. CIAA's printed string `101x xxxx xx01 rrrr xxxx xxx0` gives A13=0, A12=1, A0=0 — which is exactly CIAB's characteristics per the same node's prose ("CIAB is selected when A12 is high, A13 low") and per `BFDr00`. CIAB's printed string gives A13=1, A12=0, A0=1 — exactly CIAA's. Swapping the two labels back makes **every** statement in node014B internally consistent, including the A0 bit.

**Why this matters, not just for tidiness.** The design's resolution discards the strings wholesale ("treated as a transposition error in the conversion"). But the design's decode *pins A0* — and after node0150 ("The address inputs select the internal registers as described by the register map" — RS3-RS0 only, nothing about A0) and node014A (which gives "(A12\*)" / "(A13\*)" and the data lanes, but not A0), the **only** textual support for A0 being part of the select is the very strings the design discards. Under the fuller reading, nothing is discarded and A0 is corroborated. Under the design's reading, A0 is pinned on rejected evidence.

**A third corroboration the design does not cite.** Node014A, *Port Signal Assignments*: "CIA-A Address BFEr01 data bits 7-0 **(A12\*)** (INT2)" and "CIA-B Address BFDr00 data bits 15-8 **(A13\*)** (INT6)" — an independent statement of the same A12-low/A13-low assignment, agreeing with the prose and the hex addresses.

**68000 byte-lane reasoning: correct.** Odd byte = /LDS = D7-0; even byte = /UDS = D15-8. That is right, and it is what makes `BFEr01` ↔ "data bits 7-0" coherent.

**What resolves it.** Restate the resolution as a label transposition that rescues the strings, cite node014A and node012E as independent corroboration, and say plainly that A0-in-select rests on the rescued strings.

---

### F-8 — CONDITION. No §17.6 accuracy classification anywhere, and the one that matters most is a new, unstated fidelity debt.

§17.6 requires timing mechanisms to carry an accuracy classification justified by historical behaviour, compatibility or engineering constraints. Neither the ADR nor the design classifies anything. The classification is not hard, and writing it exposes the problem:

- **Timer decrement**: cycle-accurate in machine time. One decrement per 5 CCK is exact arithmetic on F-CC1, verified (3,546,895 × 2 / 10 = 709,379 Hz, the AHRM's own PAL figure to the digit).
- **TOD**: event-accurate (line wrap / frame wrap).
- **CIA register access timing**: **not modelled at all.** The pages stay UNCONDITIONED, so a CIA access costs 2 CCK. Node014E is explicit that the real part responds only "while 02 is high", and F-CC1/F-CC2 establish that a real access is an E-synchronized VPA cycle costing up to an E period of wait plus the cycle.

That third row is the one this release *changes the status of*. While the windows were placeholders, undercharging them cost nothing observable. The moment the registers go live, any code polling a CIA timer or TOD runs measurably faster in machine time than on hardware — a live, observable fidelity error introduced by this release. §24.3 requires every known limitation to carry explanation, **impact** and resolution path; the impact is absent from both documents.

---

### F-9 — CONDITION. An internal inconsistency in the CNT/SDR treatment, and two ICR sources with no reachable trigger.

The design says "the CNT pin has no driver in this milestone and a CNT-clocked timer simply does not count". Node0140 contradicts this for the intra-chip case: in SDR output mode "The clock signal derived from Timer A appears as an output on the CNT pin." So with CRA6=1 and Timer A running — a documented, reachable, one-write-away configuration — the chip drives its own CNT, and node0148's INMODE=01 ("Timer B counts positive CNT transitions") counts it. The design implements the INMODE table "structurally" but has no answer for the pin that feeds it.

Consequently, of ICR's five sources, only TA, TB and ALARM are reachable this release: **SP** requires shift-register completion (deferred) and **FLAG** requires a driver (CIAA F = Centronics ack\*, CIAB F = INDEX\* — neither exists). Two bits of the ICR are therefore untestable except by direct state injection, i.e. structurally present and unvalidatable.

Also, minor but in this project's own idiom: "which is what a floating input does" is not the right reasoning. A floating CMOS input does not reliably do nothing. The correct reasoning is the pull-up (node0141: "Both CNT and SP outputs are open drain"; node0131 on the port pull-ups), which the sources supply.

**What resolves it.** Either implement SDR shifting (making SP, CNT and the CNT-clocked timer modes reachable and testable together) or defer all of them coherently and say so — but do not implement the INMODE table while declaring its input has no driver.

---

### F-10 — CONDITION. A new `src/machine/am_cia.c` silently escapes an existing structural guard.

`/home/francesco/projects/Aminds/tests/check_bus_discipline.sh` implements ADR-0015 Decision 13's participant check as `grep -n 'am_cpu' src/machine/am_chipset.c`. It is file-scoped. The moment the CIA logic lives in a new translation unit, the check stops covering the participant it exists to cover — and, per its own header comment, "the project owner (Roadmap Sec 3) cannot be expected to catch a regression by reading C code." Neither document mentions extending it.

**What resolves it.** Name the extension in the ADR's Consequences (glob `src/machine/am_chipset.c src/machine/am_cia.c`, or better, every participant TU).

---

### F-11 — CONDITION. R0405 has no Release Definition Document and no specifications.

`find` over `/home/francesco/projects/Aminds/releases/R0405_CIA_Architecture/` returns exactly one file: `docs/cia_architecture.md`. `specs/`, `tests/`, `host/`, `target/` are empty and there is no `R0405_CIA_Architecture.md`. §30.2 requires the release-document file; §30.3 makes it "the engineering contract of the release"; §31.3 requires that specifications exist and that validation criteria are defined. R0404 — an equally artifact-only release — carried its release document plus `specs/README.md`, `tests/README.md` and `target/NOT_APPLICABLE.md` explaining why each was not applicable. R0405 carries none of that precedent forward.

This is documentary and cheap to fix, but it is exactly the "send it back to Gate 0/1" flag this review is asked to raise. The release document should also state whether the implementing release(s) inherit this Gate 2 or re-run their own.

---

### F-12 — CONDITION. The ownership justification cites the wrong section, and the alternatives never consider the ownership question at all.

Decision 2 places both CIAs inside `am_chipset_t` and cites "§15.6's single authoritative owner". §15.6 does require one owner — but it enumerates the chipset subsystem as owning "custom registers; DMA state; video state; hardware event state" and gives **device subsystems** their own bullet ("peripheral-specific state"). §19.1's enumeration of the custom chipset is Agnus, Denise, Paula, DMA, Copper, blitter, display, audio; the 8520 is not in it. The Manifest never mentions the CIA or 8520 anywhere (grep: zero hits). `am_chipset.h`'s own header says the module "owns no Agnus/Denise/Paula state."

The placement is still defensible — Roadmap v1.3 §9 lists "CIA controllers" under the Custom Chipset milestone, the chipset already receives the per-CCK tick, and it will own the interrupt backbone. But §7.5 requires the alternatives *actually considered*, and the four listed (two chip models; CIAs inside `am_memory`; INTENA now; exact E duty) do not include the ownership question. The obvious alternative — a peer `am_cia_pair` owned by `am_machine_t` and ticked as a second participant, which ADR-0015 Decision 4 explicitly contemplates ("every clocked participant in the AHRM's historical priority order") — is never weighed.

---

### F-13 — CONDITION. `am_memory.h`'s stated const contract does not cover device side effects.

The header states its contract deliberately rather than leaving it idiomatic:

> "`const am_memory_t *` promises THE STORAGE IS NOT MODIFIED. It has never promised that MACHINE TIME STANDS STILL."

A CIA register read has side effects that are neither storage nor time: reading ICR clears DATA and releases /IRQ (node0142); reading TOD MSB latches all three registers, LSB releases (node013C). `am_memory_read8` takes `const am_memory_t *`. It is legal C (the pointee reached through the member is not const-qualified, and `bus_cycle` already mutates the bus this way), but the contract as written no longer describes what the function does — and this header exists in the form it does precisely because ADR-0015 Decision 2 obligation (b) required the contract to be *stated*.

---

### F-14 — CONDITION. `am_chipset_tick` must remain effectively infallible, or timing and the chipset desynchronize by one CCK.

`enter_one_cck` (`/home/francesco/projects/Aminds/src/machine/am_bus.c:29-38`) calls `am_timing_tick` first and returns its status, then calls `am_chipset_tick`. If the chipset call ever fails, the clock has already advanced and the chipset has not processed that CCK — a permanently lost tick. Today `am_chipset_tick` can fail only on NULL/uninitialized, which is unreachable post-`am_machine_init`. Once it does real work, the ADR must state that no new failure mode may be added on this path, or specify the recovery.

---

### F-15 — CONDITION. H-M2's disposition must be recorded explicitly, and the asymmetry in how node014B is read must be stated.

`CUSTOM_CHIPSET_MILESTONE_STATE.md` line 77 names this release as H-M2's decider: "the CIA release decides whether to model the documented mirror." The design models the don't-cares *inside* the two 4 KB windows and declines the mirrors *across* the `101x…` space, on the grounds that the window bounds are a prior R0354 convention. That is a defensible choice — but both halves come from the same sentence of node014B ("All other bits are don't cares"), so the two are not different in evidential kind, and the design presents them as though they were ("This is not H-M2's mirror *hypothesis*: F-CC7 is an explicit statement"). Say plainly: half of the documented decode is modelled, half is not, and here is why.

Relatedly, `MACHINE_TIMING`-style bookkeeping: the milestone-state row for H-M4 says "the CIA release implements E-synchronized access and discharges it", which Decision 7 defers. That row is now stale (§30.9).

---

### F-16 — CONDITION. Decision 7's next-release scope contradicts the argument Decision 7 uses to justify itself.

Alternative C rejects bundling INTENA/INTREQ into this release because "merging risks two subsystems reviewed as one". Decision 7 then assigns the *next* release: INTREQ/INTENA, the PORTS/EXTER wiring, the IPL derivation replacing R0353's interface state, E-synchronized CIA bus access (H-M4), and H-6's per-phase VPA table. That is three subsystems, not two. The "two obligations, one source" claim for H-M4 + H-6 is factually right — both do derive from Figure 10-6 — but it does not extend to the Paula-side interrupt registers, which have a different source (F-CC12, nodes 0164/0036) and a different review surface.

---

### F-17 — OBSERVATION. Per-CCK cost, measured.

I measured the current tick loop against a plausible CIA-pair tick (E phase counter, four timers with underflow/reload/one-shot/ICR, two TODs with alarm compare, wrap detection from `hpos`/`vpos`), both linked against the repository's own `build/libaminds_machine.a` (built Debug, `-g`, per `CMakeCache.txt`), on this host:

```
per-CCK, no CIA work : 10.56 ns
per-CCK, + CIA pair  : 16.08 ns   (probe TUs -g)   -> +52%
per-CCK, + CIA pair  : 14.00 ns   (probe TUs -O2)  -> +33%
per PAL frame (70824 CCK): 0.75 ms -> 0.99-1.14 ms of host time
```

So roughly +3.5 to +5.5 ns/CCK, or +0.25-0.39 ms per emulated PAL frame of pure tick-loop time, against a 20 ms real-time frame budget. Material but not alarming, and dwarfed by CPU execution in any real workload.

**Is Gate 4 measurement enough?** Yes, with one qualification: it must be a *per-CCK delta* measurement (the shape `bench_dispatch_cost` and `bench_trace_hook_cost` already establish), not a whole-suite wall-clock, because a whole-suite figure will hide a 30-50% regression on the machine's hottest loop. The design should also name the fast-path shape it intends — a single increment-and-compare per CCK with all timer work behind `if ((cra|crb) & 1)` is what I modelled and is the realistic floor, since the E counter must advance unconditionally.

---

### F-18 — OBSERVATION. Small precision defects.

- The design's derivation parenthetical "(E = CLK/10 = **CCK/2·10**)" is wrong as written; it should be E = CPU/10 = 2·CCK/10 = CCK/5. §7.2 treats unexplained constants as defects; a wrong formula in the normative table is worse than none.
- CC-2 is presented as a phase question. It is more than that: VSync makes TOD **beam-locked** (50.08 Hz PAL = 3,546,895 / 70,824), while a mains-derived line tick would be 50.00 Hz and **independent** of video timing, so the two candidates drift relative to each other over long runs. That is a modelling consequence, not just a phase, and should be stated.
- The ADR's Context cites "Roadmap v1.4 order" for the component sequence. v1.4 is unapproved (milestone state §3: "Roadmap v1.4 approval | Francesco | at his leisure"). Scope is fine — v1.3 §9 lists "CIA controllers" under Custom Chipset — but the citation should be to the normative v1.3 for scope, with v1.4 named as a proposal for ordering.
- Existing tests will need updating and the ADR should name them: `tests/machine/test_memory_map.c:116,121,326-329,561` assert CIA-window reads of `$00`. Line 326-329 in particular writes $FF to $BFE001 and expects $00 back; after this release, with DDRA=0 and pins pulled up, a PRA read returns the pin state (node0153: "a read of the ports will return all highs"), so that assertion inverts.

---

## Area-by-area

### A1 — Source fidelity: **FAIL on completeness, PASS on the six spot-checks.**

All six requested quotations verified **verbatim** against the cached nodes directly, not against R0404's transcription:

| claim | node | result |
|---|---|---|
| E = CLK/10, .715909/.709379 MHz | 014D | verbatim match; arithmetic 3,546,895×2/10 = 709,379 confirmed |
| CIAB TOD = "Horizontal sync event counter"; CIAA TOD = "50/60 Hz event counter … (VSync or line tick)" | 012E | verbatim match, both rows |
| decode paragraph incl. binary strings, "All other bits are don't cares", "Software must use byte accesses" | 014B | verbatim match |
| timer latch-reload rule | 0139 | verbatim match |
| TOD write-stop / LSB-restart / MSB-latch | 013C | verbatim match |
| ICR read-clears and set/clear protocol | 0142 | verbatim match |

R0404's transcription discipline is genuinely good; nothing I checked was misquoted. The failure is not accuracy but **completeness** (F-2): the appendix was not read to its own leaves, and the unread leaves contain the answers to the questions the design converted into conventions.

**The node014B resolution:** sound in outcome, under-argued in method — see F-7. Addresses-win is correct; the fuller reading (paired transposition) is stronger, rescues rather than discards the strings, and is independently corroborated by node014A and node012E.

**68000 byte-lane reasoning:** correct. Odd byte → /LDS → D7-0; even byte → /UDS → D15-8. Note that node0151 makes clear the chip has only DB7-DB0 and which system lane those attach to is board wiring (node014B), so the lane assignment is a board fact, correctly sourced.

### A2 — The four conventions: **one is not a convention, one has a wrong premise, two stand.**

| | genuinely undocumented? | deterministic? | plausible trigger? | verdict |
|---|---|---|---|---|
| **CC-1** word access | Partly. The 68000-side behaviour is undocumented, but node0151 documents the chip's lane as high-Z; the gap is the Amiga bus, not the 8520 | Yes | **No** — trigger names the wrong artefact | Restate (F-5). $00 is defensible (deterministic, matches the window's existing placeholder, costs no new code). Open-bus is *less* grounded, not more |
| **CC-2** CIA-A TOD = VSync | **Yes** — node012E's "(VSync or line tick)" is genuinely ambiguous | Yes (frame wrap) | Yes — A500 schematics, already H-9 limb 2's trigger | **Stands**, with the beam-locked-vs-mains consequence added (F-18) |
| **CC-3** E phase 0 at reset | **Yes** — M68000 UM §3.7 "impossible to guarantee phase relationship of E to CLK" is explicit licence | Yes | Honestly none ("hardware evidence nobody expects to exist") | **Stands.** Classify it as a permanent reproducibility convention rather than one with a trigger; §24.3's "possible resolution path" is satisfied by saying so plainly |
| **CC-4** all-zero reset | **No** — node0153 documents it, and differs (latches = $FFFF) | Yes | Wrong — the AHRM already is the source | **BLOCKING** (F-1) |

**CC-4's DDRA=0 consequence — is it consistent with ADR-0016 D4 as implemented?** The *outcome* is consistent: node0153 confirms DDRA=0 at reset and that port reads return highs, so OVL reads 1 and the overlay is asserted, matching `am_memory_reset`'s `overlay = 1` (`am_memory.c:233`). But the *causality* claimed in the design is not implemented: `am_chipset_reset` has no memory pointer and runs before `am_memory_reset` (`am_machine.c:107-118`), so nothing propagates. At reset the CIA derivation is unreachable and memory asserts the overlay itself, exactly as before this release. See F-3.

### A3 — The OVL wire: **FAIL. Dual authorship is a coherence hazard, and "belt-and-braces" is a fudge.**

Fully covered in F-3. The two decisive points: ADR-0016 Decision 5 wrote the re-route obligation in the imperative and assigned it to this milestone; and a RESET instruction under the design leaves `overlay = 1` with CIAA's DDRA/PRA still saying "off", a state the machine cannot occupy, where the next PRA/DDRA write — even of an identical value — flips the overlay back. What the real machine does is now primary-sourced in both halves: node0171 ("The 68000 RESET instruction works much like external reset or power on… the ROM image appears at location $00000000") and node0153 ("A low on the RES pin resets all internal registers. The port pins are set as inputs"). One authority, and RESET routed through it.

Note also the ten-odd existing direct callers of `am_memory_set_overlay(mem, 0)` (`src/hal/rpi4/guest.c:134`, `tests/execution/am68k_host_run.c:92`, `am68k_timed_check.c:126`, `tests/bench/bench_dispatch_cost.c:296,370`, and several test files). Those are the disclosed harness bypass and can stay, but each now creates the same divergence the RESET path does, and the ADR should say so once rather than leave it as an accident.

### A4 — Scope boundary: **PASS on the deferral, CONDITION on what it leaves unvalidatable and on the next release's shape.**

**Is staging sound?** Yes. Alternative C's §6.5 argument is correct: the interrupt backbone is the milestone's plumbing and deserves its own review, and its bus-timing half needs Figure 10-6 work this release does not otherwise touch.

**Can ICR semantics be accepted without the consumer?** At the register level, yes — set/clear MASK, read-clears-DATA, IR = any enabled source, /IRQ low when IR set, are all observable through a `/IRQ` accessor and register-level tests, and node0152 (now in hand) confirms the electrical shape the model should present. What is *not* validatable is the system path (does the CPU actually take a level 2), and that is honestly deferred. The real hole is narrower and unstated: **two of the five ICR sources have no reachable trigger** (F-9), so SP and FLAG ship structurally present and untestable.

**"Two obligations, one source" — genuine or convenience?** Genuine for H-M4 + H-6: both derive from Figure 10-6, and the design says so accurately. But the claim is then stretched to cover INTENA/INTREQ and the PORTS/EXTER wiring, which come from a different source entirely, producing a three-subsystem next release justified by an argument against two-subsystem releases (F-16).

**One dimension the deferral genuinely leaves unvalidatable, and it is not named:** keeping the CIA pages UNCONDITIONED while making the registers live means CIA access timing is now observably wrong for the first time (F-8).

### A5 — Ownership and layering: **FAIL.**

This was, as anticipated, where the real gap sits. Traced pointer by pointer: `am_memory_t` → `bus` only; `am_bus_t` → `timing`, `chipset`; `am_machine_init` performs the only two wirings. **There is no wiring path from a memory access to a CIA instance**, and the design assumes one (F-4). The only existing route reaches through the bus's private wiring in violation of §14.2/§16.3 and of `am_bus.h`'s own ownership statement; and Decision 6's push direction for OVL closes the `Memory → Bus → Chipset → Memory` cycle that ADR-0015 Decision 1's structural rules exist, in their own words, to break. A stored back-pointer would additionally break `machine_state_equal` in four test files.

On ownership proper: placing the CIAs in `am_chipset_t` is workable and has one concrete virtue the design does not claim — `machine_state_equal` already does `memcmp(&a->chipset, &b->chipset, sizeof(a->chipset))`, so the determinism obligation is satisfied for free *provided* no pointer enters the struct. But the §15.6 citation is wrong and the ownership alternative was never weighed (F-12).

### A6 — Clocking: **PASS on correctness, CONDITION on the failure path and the measurement shape.**

**How the tick is actually invoked.** `enter_one_cck` is the sole caller of `am_timing_tick` in the entire codebase (grep over `src/` and `include/`), and it is reached from exactly three places in `am_bus.c`: `settle_debt` (line 51), the ARBITRATED denial loop (line 210), and `am_bus_elapse` (line 262). So **every** CCK — grants, denials, idle catch-up, boundary remainders — passes through it exactly once. No double-count path exists.

**Is wrap detection reliable?** Yes, and the poll order is right. `am_timing_tick` sets `hpos = 0` on line carry and `vpos = 0, frame++` on frame carry (`am_timing.c:107-116`), and `enter_one_cck` calls the chipset **after** the tick with the post-tick state. So `hpos == 0` is true exactly once per line and `hpos == 0 && vpos == 0` exactly once per frame, as observed by the chipset. The origin is clean too: after `am_timing_reset` the counters are at 0/0/0, but the chipset's first observation is at `hpos == 1`, so there is no spurious tick at CCK 0. I verified this behaviour empirically with the probe (20,000,020 CCK elapsed, counters consistent).

**The one hazard.** `am_timing_tick` runs *before* `am_chipset_tick` and its status is returned first; if the chipset call ever fails, that CCK is lost to the chipset while the clock keeps it (F-14).

**Cost:** measured, F-17. Roughly +33-52% on the pure per-CCK loop, ~+0.3 ms per PAL frame. Gate 4 host measurement is adequate if it is a per-CCK delta, not a suite wall-clock.

**One thing the design should state and does not:** whether the E phase is derived from `timing->cck % 5` (stateless, makes CC-3 free, couples to absolute CCK) or from a counter inside the CIA (needs resetting with the chipset). Both are deterministic; the choice is not free of consequence and §7.2 wants it named.

### A7 — Manifest compliance, per section

| section | verdict | evidence |
|---|---|---|
| **§6.4 No Fabricated Knowledge** | **VIOLATION** | CC-4 asserts "the AHRM appendix does not state reset values" while node0153 states them and differs (F-1). Five on-point appendix nodes unread (F-2). §6.4's own remedy — "must trigger investigation against Authorized Technical Ground Truth" — was available and not exercised |
| **§6.5 Smallest Correct Change** | **COMPLIANT**, with one strain | Deferring INTENA/INTREQ is correct §6.5 discipline. The strain: CNT input modes implemented while their driver is deferred (F-9) is machinery without a reachable case |
| **§7.2 No Magic** | **PARTIAL** | Strong overall — conventions numbered, inconsistency recorded, silences disclosed. But: "derived from the chip" describes a derivation nothing performs (F-3); the E formula parenthetical is wrong (F-18); the bench posture with no chipset is undefined (F-4.3); the "documented silence = absent" rule is applied without being stated (F-6) |
| **§7.3 Priority Order** | **PARTIAL** | Alternatives A/C/D are argued in the right order. But F-3 trades Historical Fidelity (priority 1) for Development Convenience (priority 6) — keeping a shortcut rather than routing the reset — which §7.3 forbids as a deciding factor |
| **§7.5 ADR content** | **PARTIAL** | Form complete (problem / alternatives / solution / consequences / future). Content thin on the two decisions that actually needed alternatives: ownership (F-12) and the OVL direction (F-4). "Amends: nothing" is false (F-3) |
| **§14.2 Layer Responsibility** | **AT RISK** | The only existing route to a CIA is `memory->bus->chipset`, which is a layer bypassing a layer to reach hidden details. Not yet violated because not yet implemented — which is exactly why Gate 2 is the place to catch it |
| **§14.3 No Leakage** | **COMPLIANT** | Nothing platform-specific enters the model; TOD is machine-time-derived, never HAL-sourced. H-9's own framing preserved |
| **§14.4 HAL boundaries** | **NOT TOUCHED** | Correctly so. Keyboard/disk/serial drivers are named as later milestones' work; ADR-0008's HAL Gate 2 fires at Paula per the milestone state |
| **§15.6 State Ownership** | **PARTIAL** | Single owner per element is respected in intent. But the citation is wrong (§15.6 separates device subsystems from the chipset, and §19.1's enumeration excludes the CIAs — F-12), and Decision 6 has a device writing memory's own state through a cycle (F-4) |
| **§16.2 Component Isolation** | **AT RISK** | `am_cia_t` is independently understandable/testable/replaceable — good. But `am_chipset_t` becomes "the chipset plus two peripherals" without the boundary being restated |
| **§16.3 No Hidden Coupling** | **AT RISK** | "Every interaction between hardware components must be traceable." Memory→CIA and CIA→Memory are both asserted and neither is defined (F-4). `am_chipset_reset` running before `am_memory_reset` is an ordering dependency nobody has written down |
| **§17.6 Accuracy Classification** | **VIOLATION** | No classification anywhere, and the missing one (register access timing: not modelled) is the one that becomes a live error this release (F-8) |
| **§19 Chipset requirements** | **N/A but should be said** | §19 addresses Agnus/Denise/Paula/Copper/blitter and never mentions the CIA. §19.1's "behavior emerges from their interaction" does not reach the 8520. The ADR should note that it operates outside §19's enumeration, under Roadmap v1.3 §9's "CIA controllers" |
| **§24.3 Architectural Debt** | **PARTIAL** | Explanation and resolution path present for each convention; **impact** missing for the biggest one (H-M4's continued deferral, F-8), and CC-4 was debt that did not need to exist |
| **§30.2/30.3/30.10, §31.3** | **VIOLATION** | No Release Definition Document, no specs (F-11) |
| **§4.4 Determinism** | **COMPLIANT** | Determinism obligations named; and `machine_state_equal`'s existing `memcmp` over `am_chipset_t` gives it for free — provided no pointer enters the struct, which F-4 would |

### A8 — Material items the numbered areas did not ask

1. **R0404's "fetched complete" claim is factually wrong** and should be corrected by erratum (F-2). It is the one place where a frozen record misstates its own coverage, and this project's convention is to record such things rather than quietly fix them.
2. **`tests/check_bus_discipline.sh` goes partially blind** the moment `src/machine/am_cia.c` exists (F-10).
3. **`am_memory.h`'s explicit const contract stops describing what the accessors do** (F-13).
4. **Four existing test files carry near-duplicate `machine_state_equal` helpers** (`test_machine_timed_bus.c:100`, `test_machine_boundary_poll.c:124`, `test_timing_master_clock.c:165`, `test_machine_skeleton.c:43`). Any pointer added to `am_chipset_t` breaks all four at once. Worth naming in Consequences.
5. **The ADR does not say whether the implementing release(s) inherit this Gate 2** or run their own, nor whether Gate 3 needs escalation. The Gate Model Policy decides escalation once per release at Gate 0; an architecture-only release that hands implementation to successors should say which of those successors that decision binds.
6. **Node0152's open-drain, wired-OR /IRQ** is a fact worth banking in this ADR even though the consumer is next release: it tells the interrupt-integration release that multiple IRQ outputs tie together and that the line is "normally off (high impedance)", which shapes how `/IRQ` should be *presented* (a level with a defined idle) rather than modelled as a boolean event.

---

## Conditions for approval

Because the verdict is FAIL, these are the changes required before Gate 2 is re-attempted, not riders to a pass. They are bounded — I would estimate a day's work, most of it reading and re-writing rather than designing.

1. **Fetch and read AHRM Appendix F nodes 014F, 0150, 0151, 0152, 0153** (cached this session at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2/n014F..n0153.html`), sweep the appendix's link graph for any other unfetched leaf, and re-derive Decisions 3, 5, 6 and 7 against what they say. Record an erratum against R0404's "Appendix F fetched complete" claim.
2. **Delete CC-4.** Replace Decision 5's reset clause with node0153 as transcription: port pins to inputs, port registers zero, **timer latches to all ones**, timer control registers zero, all other registers zero, port reads return highs via passive pull-ups. Add node0136's "toggle output… set low by RES". Number only whatever residue genuinely remains, and say what kind of statement it is.
3. **Resolve the OVL authorship.** Route the RESET instruction through a CIA reset so the overlay assertion is derived rather than asserted, and remove or explicitly amend `handle_reset`'s direct `am_memory_set_overlay(memory, 1)`. Update the ADR's **Amends** header to name ADR-0016 Decision 5 as discharged or amended. If option 3 of F-3 is chosen instead, number the divergence and name its closing release.
4. **Add an explicit routing decision** for memory → CIA: a named attach function wired only in `am_machine_init`, and an OVL direction that does not create `Memory → Chipset → Memory`. State the bench posture (chipset pointer NULL). State that no pointer may enter `am_chipset_t`, and why (`machine_state_equal`).
5. **Restate CC-1** on node0151's footing (undriven lane documented high-Z; $00 by convention; discharge trigger = A500 bus behaviour, not the 8520), and **cover the wrong-parity byte access** explicitly.
6. **Complete the enumerated semantics**: node0137's one-shot auto-start, node0146/0148's START auto-clear and LOAD read-back-zero, node0131's read-the-pins rule. Add a single stated rule that Appendix F is a partial description and unlisted behaviour is modelled as absent.
7. **Restate the node014B resolution** as a paired label transposition that rescues rather than discards the strings, citing node014A and node012E as independent corroboration, and acknowledge that A0-in-select rests on the rescued strings.
8. **Add §17.6 accuracy classifications** for all three CIA timing mechanisms, and add the §24.3 impact statement for CIA register-access timing remaining UNCONDITIONED once the registers are live.
9. **Resolve the CNT/SDR inconsistency** (F-9), and state that SP and FLAG ship unreachable, with their trigger.
10. **Name the `check_bus_discipline.sh` extension** to cover every participant translation unit.
11. **Create the Release Definition Document** and the `specs/`, `tests/`, `target/` markers on R0404's precedent; state whether implementing releases inherit this Gate 2.
12. **Correct the ownership justification** (§15.6's device bullet, §19.1's enumeration, Roadmap v1.3 §9), and add the peer-component ownership alternative to the Alternatives section.
13. **Fix the small precision items** (F-18): the E formula, CC-2's beam-locked consequence, the Roadmap v1.3-vs-v1.4 citation, the affected existing test assertions, and the "floating input" reasoning.
14. **Re-scope Decision 7's successor release** or restate its bundling argument so it does not contradict Alternative C.

---

## Closing question, answered explicitly

**"If this is implemented as decided, what is the most likely way it causes trouble later, and is that acceptable?"**

The most likely trouble is not the one the ADR worries about. It is not the interrupt staging, and it is not per-CCK cost. It is this: **the machine acquires two authorities over the ROM overlay and no rule for which wins, at the exact moment the overlay stops being a test fixture and starts being the mechanism Kickstart boots through.**

Concretely, and in the order it would actually unfold. The CIA lands. The windows go live. Tests pass, because nothing yet executes a RESET instruction with a CIA in a non-reset state. Some releases later the Historical Boot milestone runs Kickstart 1.3, which writes DDRA=$03 and clears PRA bit 0 as its first act, and later — in `coldreboot`, the very routine node0171 links from its own page — executes RESET. In the model the overlay comes back on (`handle_reset`'s direct write) but CIAA does not reset, so DDRA still reads $03 and the CIA-derived OVL still says "off". The reboot appears to work. Then some Kickstart or bootblock path writes CIAA PRA or DDRA again during early startup, the effective OVL is re-derived, the overlay silently drops, and the ROM vanishes from $000000 mid-boot. The symptom will present as a Kickstart boot failure three milestones downstream, with no obvious connection to a decision made here, and it will be debugged against a machine that has since grown Agnus, Paula and the interrupt backbone on top of it.

That is not acceptable, and it is avoidable at zero design cost right now — which is exactly the difference the R0398 rule was written to preserve. ADR-0016 Decision 5 anticipated this failure precisely and wrote the remedy down in the imperative: *re-routes this call through CIAA and must not assume this code already does.* The sources that let the remedy be implemented faithfully (node0171 on the RESET instruction, node0153 on what RES does to the 8520) are now in hand. The second-most-likely trouble — the CIA routing path that does not exist, and the `Memory → Chipset → Memory` cycle the OVL push would close — is the same shape of problem: an architectural commitment made implicitly, discovered at Gate 3 by whoever has to make the code compile, and resolved there under implementation pressure rather than here under review.

Both are cheap to fix today and expensive to fix later. That asymmetry, and not the quality of the work — which is otherwise high, well-sourced and honestly disclosed — is what makes FAIL the right recommendation rather than PASS WITH CONDITIONS.

---

**Files referenced (absolute paths):**
- `/home/francesco/projects/Aminds/docs/adr/0022-cia-8520-pair.md`
- `/home/francesco/projects/Aminds/releases/R0405_CIA_Architecture/docs/cia_architecture.md`
- `/home/francesco/projects/Aminds/releases/R0404_Custom_Chipset_Ground_Truth/docs/research_custom_chipset_ground_truth.md`
- `/home/francesco/projects/Aminds/docs/adr/0015-timed-bus-path.md` (Decisions 1, 4, 5, 13)
- `/home/francesco/projects/Aminds/docs/adr/0016-historical-address-map.md` (Decisions 4, 5, 9)
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `am_memory.c`, `am_machine.c`, `am_chipset.c`, `am_timing.c`, `am_cpu.c` (line 51427)
- `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `am_memory.h`, `am_chipset.h`, `am_timing.h`
- `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh`, `tests/machine/test_memory_map.c`, `tests/machine/test_machine_timed_bus.c`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`, `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`
- AHRM cache: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm/` (nodes 012E, 012F, 0131-0149, 014A-014E, 0171)
- AHRM nodes fetched this session: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2/n014F.html`, `n0150.html`, `n0151.html`, `n0152.html`, `n0153.html`
- Performance probes: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2/cck_cost3.c`, `cia_sim.c`