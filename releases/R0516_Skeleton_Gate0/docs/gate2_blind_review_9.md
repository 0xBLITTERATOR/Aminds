# Manifest v2.1 + Roadmap v2.1 + ADR-0063/0064/0065 revision 9 — blind Gate 2, attempt 9 (2026-10-02): FAIL on two text fixes; "the design is sound and complete"

Reviewer: a ninth subagent (Opus), given the revision-9 texts, the eight
earlier reports, the Reference's machine step, bus loop, Denise, audio
output, drive, the keyboard and pointing models, the board image's drain
and field hooks, the exporter's input code, the chipset ADRs, the DTP
research releases and the Oracle's specs. Its first sentence: *"The design
is sound and complete. Two findings block, and both are text fixes."* It
verified the exporter's order and predicate, the beam-wrap `on_frame`, the
output stage's inputs, the disjoint-state claim, and every cited ADR
clause. Seven conditions and five minors — all applied in revision 10 the
same day; it suggested the tenth review be limited to the changed
sentences.

## Dispositions (the author's, 2026-10-02) → revision 10

| finding | disposition |
|---|---|
| **T1** §15.6 (State Ownership) still says the other processes read only what the bus process publishes, which forbids the HAL-side models' machine-facing steps; ADR-0063 D3 repeats it | accepted — §15.6 paragraph 2 replaced with the reviewer's text; D3 corrected |
| **T2** ADR-0063 D2's citation of R0493 as describing a Denise worker does not carry its claim (R0493 classed a cross-core Denise as D, not recommended) | accepted — replaced with the pending-run/landing-log lineage (ADR-0054 D1; R0492's dependency graph; R0499 Q7) and R0493 §2.3's own classification |
| S1 where the HAL split falls; the board change (keys reach CIA-A at the barrier, not the 32-step drain; after the field's tick) | accepted — ADR-0063 D1 (5); carried to ADR-0068 |
| S2 the hash state completed (`am_timing_t`, the overlay flag, the models' state, the medium's identity) | accepted — ADR-0063 D2 (e) |
| S3 "step boundary" everywhere; D1 (1) reworded | accepted — §17.3, §17.6, §17.8, ADR-0063 D1 (1), D4 (b), ADR-0065 D2 (c) |
| S4 the exact `CLXDAT` residual (late by up to one line and a step, the window rule, E1 exact) | accepted — §17.6, ADR-0063 R-SK2, ADR-0065 D2 (a) |
| S5 the Roadmap banner | accepted |
| S6 the k-barrier case: Denise composes between the merges, a wait at the barrier | accepted — ADR-0063 D1 (1) |
| S7 DTP attribution: slack mapped (R0499 Q7, R0493 §2.4), the Blitter also found movable but kept in the bus process | accepted — §13.5, the revision entry, the covering note |
| minors | accepted (the covering note's "Oracle's tools"; the plane-1 landing carries six words; the release document's wording; "Three things cross the barrier"; live input recorded at barrier grain for the board's host run; the audio spectral clause conditional; the Blitter's share sourced; the profiled titles named) |

---

## The report, verbatim
VERDICT: FAIL

The design is sound and complete. Two findings block, and both are text fixes:
- T1: §15.6 contradicts §17.3 on state ownership.
- T2: a citation in ADR-0063 D2 does not carry its claim. Under Francesco's 2026-09-06 ruling that is blocking.

Nothing in the decision changes. A tenth review could be limited to the sentences changed below.

MANIFEST V2.1: needs these changes.
- §15.6, paragraph 2: replace it whole with the text under T1.
- §17.3, "At the barrier": change "executed at the barrier's instruction boundary" to "executed at the barrier's step boundary (an instruction, an interrupt entry, or one colour clock while `STOP`ped)". After "…then the input script's events due under the exporter's own predicate", add: "— or, on the board, the live input events the host-facing halves gathered, in the same place, through the same model entry points (S1)". Apply the same step-boundary wording in §17.6 ("first instruction boundary at or after the line's start") and §17.8, Input bullet (S3).
- §17.6: replace "Denise's collision state reaches the 68000 **two lines** after the line that produced it" with the residual text under S4.
- §13.5, paragraph 2: replace "which is what that research found could move" with "where that research found slack (R0499 `architecture_decision.md` Q7: Denise a line, audio 64 colour clocks; presentation, R0493 §2.4). The Blitter, which it also found, stays in the bus process under A2". Make the same change in the revision entry ("what the DTP research found could move (Denise, audio, presentation)") (S7).
- §1.7 and §18.3, last sentence: "Denise, Paula's output, the HAL-side models" becomes "Denise, Paula's output, the HAL-side models' host-facing halves" (minor).
- §17.8, Audio bullet: the closing clause "the output stream compared **spectrally** over windows…" reads as a binding rule next to "compared exactly". Start it with "where a machine admits a latency, the output stream is compared spectrally…" (minor).
- The revision entry's section list matches the diff exactly: §1.7, §4.4, §4.5.1, §13.5, §15.6, §16.4, §17.2, §17.3, §17.5–17.8, §18.3, §19.1, §19.2, §19.5, §19.6, §20.3, §20.4, §34.6, App. A.

ROADMAP V2.1: needs these changes.
- Banner (line 4): "Denise, Paula's output, the peripherals and presentation" becomes "Denise, Paula's output, the HAL-side models' host-facing halves and presentation". This was required by attempt 8 and was not applied (S5).
- §7 diagram, Perceptual Oracle line: "audio spectrally" becomes "audio spectrally (exact under v2.1)" (minor).
- §9B SMP Substrate:
  - "the Blitter at 11–16 points" has no source. Write "the Blitter at 14.3–15.85 % on the demo (R0485; R0500 `demo_reprofile.md`), 0.55 % on Workbench" (minor).
  - The three Amdahl figures are verified: 26.37 % (`demo_reprofile.md:22`), 32.50 % (`workbench_profile.md:38`), 27.3 % (R0485 `host_profile_after_r0484.md:17`). "On the acceptance set's profiles" covers Capricorn One and the Workbench boot only; State of the Art has no Denise profile. Say so (minor).

PRIOR FINDINGS:

| attempt 8 | status | evidence |
|---|---|---|
| U1 HAL-side models' machine-facing steps at the barrier | MET in §17.3, §13.5, App. A, ADR-0063 D1(5)/D4(b,d), ADR-0065 D2(b)/D3, Roadmap Independent Components; NOT MET in §15.6 | §15.6 still says the other processes "read only what the bus process publishes" → T1 |
| U2 Paula's split in Manifest/Roadmap | MET | §17.3 (three places), Roadmap Skeleton paragraph |
| U3a hash state citation | MET (defined in place); content incomplete | ADR-0063 D2(e) → S2 |
| U3b ADR-0024 A1 | MET | ADR-0065 D1/D3, ADR-0063 D1(2) |
| U3c BPL2–6DAT beyond the whitelist | MET | ADR-0063 D2(b) |
| Q1 step defined; k barriers; SKIPPED-late | MET in the ADRs; Manifest still says "instruction boundary" | ADR-0063 D1, ADR-0064 D3 → S3 |
| Q2 Paula reset; final drain | MET | D2(c) (checked against `am_chipset.c:686-699`, `am_machine.c:163/504`); R-SK7 |
| Q3 hash explicit; medium stream; write-back | MET in form | D2(e), D3; gaps → S2 |
| Q4 per-line collision deltas | MET | D4(b), R-SK7 |
| Q5 field boundary on the beam wrap | MET | R-SK7 |
| Q6 covering note, release doc, Status lines | MET | "revision 9" and "ninth" everywhere |
| Q7 exercised inputs | MET | ADR-0065 D2, last sentence (README: "no input script") |
| m1 colour clocks (ADR-0064) | MET | Context: "three colour clocks" |
| m2 R0505 SKIP timing | MET | ADR-0063 D1(2), ADR-0064 D1 |
| m3 ADR-0031 A1/A2 | MET | D1(2) |
| m4 counts path | MET | ADR-0063 Context |
| m5 §17.3(c) example | MOOT | harmless, kept |
| Roadmap: "peripherals" in banner and SMP | SMP MET, banner NOT MET | line 4 → S5 |

BLOCKING FINDINGS:

T1. **Manifest §15.6 contradicts §17.3 on the HAL-side models.**
- **What's wrong:** §15.6 says the other processes "read only what the bus process publishes at the barrier", with the HAL-side models publishing "their line signals". Since revision 9, §17.3 (and ADR-0063 D1(5)) has the models' machine-facing steps read live CIA-A state (`am_cia_sp_pin`, the serial phase), consume the handshake latch, and write CIA-A and the port pins at the barrier. §15.6 is the State Ownership Principle, and §11.1 puts it above ADR-0068, which would be written against a rule that forbids the mechanism. This is the U1 defect left behind in a section attempt 8 did not list. ADR-0063 D3 repeats it ("the HAL-side models their line signals").
- **Fix, §15.6 paragraph 2:** "From v2.1 chip RAM, slow RAM, the custom register file, the CIAs, the drive and its medium and the interrupt state have **one owner, the bus process** (§17.3), and are written only in its context: by its members within the line, and at the barrier by the merge and by the HAL-side models' machine-facing steps, which execute against its live state at the barrier's step boundary before it resumes. The other processes — Denise, Paula's output, the HAL-side models' host-facing halves, presentation — read only what the bus process publishes at the barrier and publish only their inputs to it: Denise her per-line collision deltas, the host-facing halves the events they gathered. No write buffering, no chip-RAM merge and no wait inside a line exist. *(v2.0's several buffered writers and its one wait are withdrawn.)*"
- **Fix, ADR-0063 D3:** change "the HAL-side models their line signals" to "the HAL-side models' host-facing halves the events they gathered; the machine-facing steps run in the bus process's context at the barrier (D1 (5))".

T2. **ADR-0063 D2: the citation "the Denise worker's input the DTP research described (R0493 `parallelism_candidates.md`)" does not carry its claim** (§6.4).
- **What's wrong:** R0493 §0 and §2.3 name three worker candidates: the Blitter's per-slot work, presentation and audio. It classes Denise's cross-line form as "Class D on the representation; not recommended". What it describes for Denise is the same-core pending run and landing log. It never describes a Denise worker or its input.
- **Fix:** "it generalises Denise's pending run and landing log (ADR-0054 D1), which the DTP research mapped as Denise's one-line slack (R0492 `temporal_dependency_graph.md`, row 'the Denise pipeline (run + landing log)'; R0499 `architecture_decision.md` Q7). R0493 §2.3 classed a cross-core Denise as D and did not recommend it under the cycle-exact contract; under v2.1 it is the machine's own boundary."

CONDITIONS:

S1. **Name where the HAL split falls, and disclose the board change** (ADR-0063 D1(5), D4(b); carry into ADR-0068).
- **Today's board.** Every 32 steps `ks_drain` (`src/hal/rpi4/main.c:2128-2132`) calls `kbd_input_poll`. That routes through the bridge to `sink_event` (`kbd_input.c:53`), then `am_kbd_post_event`, `try_present` and `present` (`am_kbd_model.c:100-150, 230-251, 392-395`). `present` clocks bits into CIA-A and raises SP **mid-line**.
- **Today's field hook.** `ks_field` (`main.c:2370-2374`, `:2401`) runs, in order: poll, tick, pointing, the /KBRST `am_machine_reset`, then the disk change. The exporter's order is tick, pointing, events.
- **Why it must be stated.** v2.1 has to move all of this to the barrier; otherwise a host-facing half on another core writes CIA-A inside a line, which breaks D3 and §4.4. The ADR's own list puts "USB/RP2040 decode" in the host-facing half, and that decode calls `am_kbd_post_event` today.
- **Add to D1(5):** "`am_kbd_post_event`, `am_kbd_post_reset` (FIFO push and `try_present`), the /KBRST machine reset, and the board's disk change are machine-facing. `am_pointing_post` only accumulates model state and belongs to the host-facing half, whose events reach the field hook as a snapshot taken at the barrier. On the board, live events take the script events' place in the merge, after the field-closing keyboard tick and pointing hook, followed by the reset and the disk change in that order. This changes the board image: a key reaches CIA-A at the line's barrier instead of the 32-step drain (at most one line later), and after the field's tick instead of before it. The HAL→model call becomes a queued event (a HAL boundary change, ADR-0068)."

S2. **Complete the hash state** (ADR-0063 D2(e), D5).
- **Add:** `am_timing_t` (`cck`, `hpos`, `vpos`, `frame`, `lace`, `lof`, `long_line`). It sits in `am_machine_t`, outside `am_bus_t`, which reaches it only through a pointer the "host pointers" exclusion drops. Also add `am_memory_t.overlay`, the keyboard and pointing models' state (their machine-facing steps change future CIA writes), and the inserted medium's identity (its SHA on insert, a marker on eject; `am_machine_disk_insert` swaps the medium pointer).
- **Already sound:** Denise's process writes only `den_*`, `spr_sr_*`, `spr_out`, `clxdat` and the collision LUTs. Paula's output state is only `aud_flt_*`.

S3. **"Instruction boundary" becomes "step boundary"** in §17.3, §17.6, §17.8 Input, ADR-0063 D1(1) and D4(b), and ADR-0065 D2(c).
- **Why:** during `STOP` the exporter applies events at a single-clock step (`am_machine.c` elapse case).
- **Also:** ADR-0063 D1(1) "takes the HAL-side models' inputs (D4) and Denise's collision bits" becomes "applies Denise's collision deltas, then the HAL-side models' machine-facing steps, then the due input events (D4)".

S4. **State the `CLXDAT` residual exactly** (§17.6, ADR-0063 R-SK2, ADR-0065 D2(a)). R-SK2's "at least two lines late" is wrong: a collision at the end of line N becomes visible just over one line later. Text:

  "A collision produced at colour clock c of line N enters `CLXDAT` at barrier N+1, the first step boundary at or after line N+1's last clock. A CPU read in the window from c to that barrier does not return those bits (the Reference's does) and clears what it returned; the bits survive to the first read after the barrier, which returns them (the Reference's would not, unless they recur). Every read with no window between it and the previous read returns the Reference's value. Erratum E1's partial clear is exact here, and equal to the Reference's clear-all, because no bit enters `CLXDAT` between a read and the barrier."

S5. **Roadmap banner** fix as above.

S6. **ADR-0063 D1, the k-barrier case.** Add: "Denise composes lines N…N+k−2 at that boundary, between the k merges. This is a wait at the barrier, not inside a line."

S7. **DTP attribution precision** in §13.5, the revision entry and the covering note ("the processes the DTP research found could move"), as given under MANIFEST.

MINOR:
- Covering note: "Unchanged: … the Oracle's definition and tools" contradicts its own changed list, which includes §17.8. Write "the Oracle's tools".
- ADR-0063 D2(a): say that a plane-1 landing entry carries all six `bpl_dat` words `den_load` reads, as `den_defer_load_dat[64][6]` does. Otherwise the DMA-fetched words of planes 2–6 are missing. Settle this in R-SK1.
- R0516 release document, "Restated under Manifest v2.1": "the HAL-side models and presentation as line-granular processes" becomes "the HAL-side models' host-facing halves and presentation".
- ADR-0065 D2 opens with "Three things reach the 68000 later than the hardware would". Item (b) is not later than the Reference; write "Three things cross the barrier".
- §17.8 board hash against the host run: with live input the host run needs the board's input recorded at barrier grain. One clause.
- Checked and sound:
  - The exporter's order and predicate (`refexport.c:276-281, 303-304`) match D1/D4.
  - `on_frame` fires at the beam-wrap clock (`am_bus.c:184`), so keying on the wrap matches.
  - The output stage's inputs are `aud_outsample`/`aud_vol` (`am_chipset.c:9953`).
  - The disjoint-state claim in D4(c) holds.
  - These citations carry their claims: ADR-0024 A1, ADR-0031 A1 (R0464) and A2 (R0476), ADR-0036 D5/D7-A2.1/C-BL1/C-BL19/C-BL22, ADR-0027 C-CP-A2, ADR-0037 D5(b)/C3, ADR-0054 D1/F-DD1, ADR-0040's 228-clock lines (NTSC only), `blit_start_rate` peak 2, and the access counts (664; `CLXDAT` 0).

This is a recommendation for Francesco's approval, not a gate pass. No repository file was modified.
