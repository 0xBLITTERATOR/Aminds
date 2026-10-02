# Manifest v2.1 + Roadmap v2.1 + ADR-0063/0064/0065 revision 7 — blind Gate 2, attempt 7 (2026-10-02): FAIL

Reviewer: a seventh subagent (Opus), given the proposed Manifest v2.1 and
Roadmap v2.1 with their v2.0 originals to diff, the covering note, the
revision-7 ADRs, the six earlier reports, the two decision notes, the
register-access counts and their instrument, the Reference's bus loop,
engines, drive and Denise, the chipset ADRs and the Oracle's specs. It
confirmed what holds: Denise one line behind is exact by ADR-0054's own
observation contract; Paula's output publishes nothing back; the Oracle's
tools work at ε = 0; the instrument counts what its README says. Four
blocking findings, seven conditions, five minors — all applied in
revision 8 the same day.

## Dispositions (the author's, 2026-10-02) → revision 8

| finding | disposition |
|---|---|
| **V1** the drive is a per-colour-clock participant of the Reference's loop (word boundary at its clock, CIA-B pin events at the write's clock, sense bits live); outside the bus process a step or motor a line late shifts the word stream, `DSKSYNC`/`DSKBLK` and the index — ε ≠ 0 on three titles that load throughout; the "identical in the exporter" claim false | accepted — the drive is in the bus process (ADR-0063 D1 (2), D3; ADR-0065 D2–D3; Manifest §13.5, §17.3, §17.6, glossary, revision entry); the line-granular processes outside are the **HAL-side models**. **This changes one item of the reading Francesco confirmed ("drive mechanics" among the independent processes) and is reported to him as such** |
| **V2** `am_bus_elapse` is the stopped-CPU path; the grant loop is in `am_bus_cpu_cycle` under `am_machine_step`, one whole instruction; nothing can stop at clock 227; the Reference's exporter applies input before the first step with `vpos ≥ line`, not at a barrier | accepted — the line loop is `am_machine_step` until the beam passed the line's last clock, the barrier the first instruction boundary at or after it, the line record stamped per clock; input applied with the exporter's predicate; §17.8's input bullet amended |
| **V3** the Manifest contradicts itself (§16.4's several writers, §17.5, §17.3's barrier/tie-break/Denise order/fetch sentence/interrupt bullet, the serial port's placement, the revision entry's section list) | accepted — every replacement text adopted; the section list corrected (§1.7, §4.4, §4.5, §13.5, §16.4, §17.2, §17.3, §17.5, §17.6, §17.7, §17.8, §18.3, §19.1, §19.2, §19.5, §19.6, §20.3, §20.4, §34.6, Appendix A) |
| **V4** citations: the Copper is ADR-0027 not 0024; the audio request engine ADR-0029 (delivery 0056) not 0045; serial (0032) and disk DMA (0031) uncited; ESYNC is ADR-0024's own decisions, A1 the acknowledge | accepted and corrected |
| P1 Paula's split: channel state machines stay in the bus process; the output stage's inputs published at every 64th clock | accepted — ADR-0063 D1 (4), D2 (c); ADR-0064 D2; §17.3 |
| P2 Denise's record on ADR-0054 D1's whitelist and writer classes, `BPLxDAT` direct writes, F-DD1 cited, `JOYxDAT` bus-process state | accepted — ADR-0063 D2 |
| P3 the per-line hash over the chip-RAM write stream and ADR-0042 D1's scalar state, pointers excluded | accepted — ADR-0063 D2 (e), D5 |
| P4 §4.4: the Oracle measures identical output, not cycle identity; a reordering release passes the Oracle and compares the trace | accepted |
| P5 leftover wording (§18.3 twice, §19.5, §17.8 twice, §4.4's note) | accepted |
| P6 `CLXDAT` changes the program's path, hence its timing | accepted — ADR-0065 D5 |
| P7 the revision entry's "every blocking finding since the second" too strong | accepted — qualified |
| Roadmap: drive removed; the Skeleton detaches Denise and Paula's output, Independent Components the HAL-side models and presentation and hardens the four; the headroom as an Amdahl estimate over Denise's measured host share with Gate B named | accepted |
| minors | accepted (the audio tap at every 64th clock; suites re-homed; the merge order immaterial; (c)'s example; file-name notes) |

---

## The report, verbatim
VERDICT: FAIL

MANIFEST V2.1: Not ready to put before Francesco. It needs these changes.

- **§15.6, last paragraph.** The revision entry lists §15.6 as revised, but the paragraph is v2.0's text unchanged. It still says "several writers … buffered in its own process … the one wait §17.3 names". Replace it with: *"From v2.1 chip RAM, slow RAM, the custom register file, the CIAs and the interrupt state have one owner and one writer, the bus process (§17.3). The other processes read only what the bus process publishes at the barrier and publish only their inputs to it: Denise her collision bits, the peripherals their line signals. No write buffering, no chip-RAM merge and no wait exist."*
- **§17.5, last paragraph.** The revision entry lists §17.5 as revised, but it is unchanged. Replace with: *"From v2.1: inside the bus process, ordering is the colour clock and, within one clock, the Frozen Reference's engine order followed by the 68000 (`am_chipset_tick`, then the grant); across processes, ordering is the barrier and its merge (§17.3)."*
- **§17.3, "At the barrier".**
  - Delete "chip-RAM writes (buffered per writer)".
  - Replace the tie-break with: *"…the bus process's own effects are already applied in its internal order, the Reference's within-clock engine order then the 68000. At the barrier the merge applies, in this order: Denise's collision bits for the line before (Erratum E1's rule), then the peripherals' inputs (drive-side none, see §13.5; keyboard; mouse and joystick; serial line), then the input script's events."* Under v2.1 Paula's output publishes nothing to rank. The phrase "its members never coincide: one slot has one owner" is wrong: in one clock a CIA raise, an audio raise and a Copper write can coincide.
  - Replace "Denise's publications … merge at barrier N+1 *before* line N+1's own events" with "…merge at barrier N+1, after the bus process has run line N+1". Line N+1 is executed live, and ADR-0063 D4(c) already orders it this way.
  - Replace "Display and sprite fetch for line N read the published image of barrier N−1 plus line N's positioned writes" with *"Display and sprite fetch are performed by the bus process at their slots against live chip RAM; Denise composes line N from the fetched words and positioned writes the bus process recorded (ADR-0063 D2)."*
- **§17.3, "Interrupts within the line".** Replace the bullet with: *"Every interrupt source is a member of the bus process and raises at its exact colour clock; the 68000 acknowledges at its own clock, as on the hardware."* As written it still has the serial port raising at "the line's last position" and a merge of raises with acknowledges, which ADR-0065 D4 withdraws.
- **Serial port.** ADR-0063, ADR-0065 D4, the R0516 release document and the restatement Francesco confirmed all put the serial port inside the bus process. The Manifest leaves it out of the bus process in the revision entry, §13.5, §17.3 ¶2, §17.6 and the glossary, and lists "serial" among the peripherals. Fix: add "the serial port" to each bus-process list. The peripherals then become: *"the HAL-side models (keyboard model, pointing model, the serial line's far end, disk-image I/O)"*. See V1 for the drive.
- **Revision entry.** Its list of revised sections is wrong. It names §15.6 and §17.5, which were not changed, and leaves out §4.5.1, §16.4, §17.7, §19.1 and §19.2, which were. Correct the list after these edits.
- **§17.6 and §17.8, input.** Fix per V2.
- **§13.5 and §17.6, drive mechanics.** Fix per V1.

ROADMAP V2.1: Needs these changes.

- **§9B Independent Components.** Remove "drive mechanics … one barrier behind" (V1).
- **Scanline Skeleton vs Independent Components.** Settle which milestone detaches what. The Skeleton text says Denise and Paula's output are detached, while Independent Components lists Paula's output again, and Denise "if the Skeleton did not already finish". Either the Skeleton's acceptance includes both detachments and Independent Components lists only the peripherals and presentation, or the reverse.
- **The 1.4–1.5× headroom.** This number is not in the Deterministic Temporal Parallelism research. Present it as an estimate: Amdahl over Denise's 26.4–32.5 % measured host share (R0485/R0500, as Roadmap v1.6's Denise Worker section reports it; host figures, not board), with audio output and presentation small. 1/(1−0.27) ≈ 1.37 and 1/(1−0.33) ≈ 1.49. Also mention that the research itself recommended Gate B.
- **Unchanged and fine:** milestone acceptances at ε = 0, the diagram, the table, and the critical-path line.

PRIOR FINDINGS:

| attempt 6 | status | evidence |
|---|---|---|
| N1 state carried across the line; per-clock stepping | MET (superseded) | ADR-0064 D3 keeps all state across calls. But the "227 clocks per call" mechanism it rests on is undefined (V2). |
| N2 Copper slot made a bitplane cell by a CPU write | MOOT | Exact per-slot arbitration (ADR-0064 D1). |
| N3 term lists, what counts as a wait | MOOT | No ε terms. |
| N4 exporter log contents | MOOT | ADR-0065 D5 no longer cites a log. |
| N5 CIAs, and R-SK4's additions | PARTLY MET / NOT MET | CIA raises at their own E-clock: met (ADR-0065 D3–D4). The drive's step/motor writes reaching the drive "one barrier late" are now presented as identical to the Reference, which is false (V1). |
| N6 source ranks in the shared log | MOOT | One process. Tie-break text still inconsistent (Manifest edits above). |
| N7 Gate 0 document restated | MET | R0516 §"Restated under Manifest v2.1". |
| N8 Roadmap edits | MET | Diagram, table and the go/no-go paragraph are restated. |
| m: D1(5) quoted pre-E2 text | MOOT | Text gone. |
| m: ADR-0065 D1 carried-in displacement | MOOT | No displacement. |
| m: B_stage's "1 +" | MOOT | Gone. |
| m: tie-break vs the Reference's per-clock order | MOOT in the ADRs; NOT MET in the Manifest | §17.3 still ranks Paula and claims members never coincide. |
| m: CLXDAT changes what a program reads, not only when | MET with a wording fault | ADR-0065 D5 says "not *when* the 68000 runs". A different value read can change the program's path, and so its timing (P6). |
| m: SERDAT/TBE in the CPU's own view | MOOT in the ADRs | Serial is inside the bus process; the Manifest still disagrees (edits above). |
| m: §4.4 "not modelled" | MET | Amended. |
| m: audio period change applied a line late | MOOT | Audio DMA is in the bus process. |
| m: ADR-0064 implements §20.4, which contradicted it | MET | §20.4 amended. |

BLOCKING FINDINGS:

V1. **The drive is per-colour-clock in the Reference; v2.1 makes it line-grained and calls the result identical.**
- **Where:** ADR-0063 D1(5), ADR-0065 D2(b), Manifest §13.5, §17.3 ¶2 and §17.6 ("Nothing else"), Roadmap Independent Components.
- **What the Reference does:** `am_bus.c` includes the drive as "DF0, a per-CCK participant" (R0462). The drive takes part inside the colour-clock loop at three points:
  - `enter_one_cck` calls `am_drive_word_boundary` at the drive's boundary clock (am_bus.c ~141). That call feeds `am_chipset_disk_input` and the index pulse.
  - A CIA-B PRB/DDRB write calls `am_bus_drive_pins_event` at the write's clock (am_memory.c ~712).
  - A CIA-A PRA read takes `am_bus_drive_sense_bits` live (am_memory.c ~594).
- **What the ADRs say:** ADR-0065 D2(b) states that motor, step and select reach the drive "one barrier late" and the answer "one barrier later", then claims these latencies are "identical in the Reference's exporter". The exporter has nothing to do with the drive.
- **Contradictions and effect:** ADR-0063 D1(2) also places "ADR-0061's drive and medium" inside the bus process, so the ADR contradicts itself. A motor-on or step seen a line late shifts the rotation phase, the word stream, DSKSYNC/DSKBLK and the CIA-B FLAG (index) interrupt. The 68000 then sees all of these at other clocks. All three titles load from disk throughout (481–641 `DSKLEN` writes), so ε ≠ 0 on the whole acceptance set.
- **Why blocking:** §6.4 (a claim its source does not carry) and §17.6 (an undisclosed loss).
- **Fix:** `am_drive_t` (ADR-0061, with pin events, sense bits, word boundaries and index) becomes a member of the bus process. "Peripherals" means only the HAL-side models.
- **Francesco's input needed:** the A2 decision note he chose from listed "the drive mechanics" among the line-granular processes. This fix changes one item of the reading he confirmed, so it should go to him in one line. The alternative, keeping the drive outside and withdrawing ε = 0, brings back the disk blind spot that sank A1.

V2. **The line loop's control structure is misdescribed and undefined, and that decides where input lands.**
- **Where:** ADR-0063 Context and D1(2), D4(b); ADR-0064 D3; ADR-0065 D2(c); Manifest §17.6 and §17.8.
- **The misdescription:** ADR-0063 says `am_bus_elapse` "ticks the engines, then tests the CPU's pending bus cycle". In fact `am_bus_elapse` is the stopped-CPU path. The grant loop lives in `am_bus_cpu_cycle`, which the CPU calls from inside `am_cpu_execute_instruction`. `am_machine_step` executes one whole instruction. So "`am_bus_elapse` for 227 clocks" would not run the 68000 at all.
- **The contradiction:** with `am_cpu.c` untouched (ADR-0065 scope), nothing can stop at clock 227 mid-instruction. Yet ADR-0064 D3 says nothing is cut, and ADR-0063 D4(b) applies inputs "before the next line's first clock".
- **The Reference does not apply input at a barrier:** `refexport.c` applies events before the first `am_machine_step` that starts with `vpos ≥ line`. It ticks the keyboard and pointing models once per field, after the step that completes the field.
- **Why blocking:** an internal contradiction in the spine decision, and §17.8's "applied at the barrier, in both machines" is false for the Reference. Any difference in where input lands moves CIA interrupts, so ε = 0 does not hold as written.
- **Fix, recommended:**
  - Define the line loop as `am_machine_step` until the beam has passed the line's last clock. The barrier is the first instruction boundary at or after that point.
  - Stamp the line record per clock, so Denise(N) takes exactly line N's entries.
  - Apply script events and the per-field keyboard/pointing hooks with the exporter's own predicate.
  - Amend §17.8's input bullet: *"applied at the first instruction boundary at or after the line's start, the point the Reference's exporter uses, in both machines"*.
- **Fix, alternative:** run the 68000 as a coroutine, with in-process application at that same point. Whichever is chosen, name it.

V3. **The Manifest contradicts itself and the ADRs.** §15.6, §17.5, §17.3 (barrier, tie-break, Denise ordering, fetch sentence, interrupt bullet), the serial port's placement, and the revision entry's section list, as itemised under MANIFEST V2.1. §11.1 puts the Manifest above the ADRs, so the ADRs would be implemented against text that contradicts them. Fix: the replacement texts above.

V4. **Citations that do not carry their claim** (§6.4; Francesco's 2026-09-06 ruling makes these blocking).
- ADR-0063 D1(2) "the Copper (ADR-0024, R0505)": ADR-0024 is E-synchronized CIA access and never mentions the Copper. Should be ADR-0027.
- "the audio DMA requests (ADR-0045's engine)": ADR-0045 is the DAC path. The request engine is ADR-0029 (delivery ADR-0056).
- The serial port (ADR-0032) and the disk DMA (ADR-0031 and its amendment) are not cited.
- ADR-0065 D1/D3 "ADR-0024 A1's ESYNC cycles for the CIAs": A1 is the autovectored interrupt acknowledge. The CIA ESYNC rule is ADR-0024's own decisions. Cite both, correctly.

CONDITIONS:

P1. **Paula's output: state the split.** Under ADR-0045 the channel state machine — period counters, byte selection, AUDxIR, which reads INTREQ, and DMACON/ADKCON — must stay in the bus process, because DMA requests and interrupts depend on it.
- The bus process publishes, at every 64th colour clock, the inputs of `am_chipset_audio_output`: the four `aud_outsample` and `aud_vol` values.
- Paula's output does the clamp, the sides, the mix, the ADR-0045 A1 filter (its state moves there) and the sink.
- Rewrite ADR-0063 D1(4)/D2(c), ADR-0064 D2 and §17.3's "Paula synthesises" to match. As written, re-synthesis from "audio words and register writes" lacks INTREQ/DMACON and duplicates bus state (§15.6).

P2. **Denise's line record: use ADR-0054 as the basis.** ADR-0063 D2(a)/(b) should be ADR-0054 D1's whitelist plus its three writer classes:
- every `am_chipset_custom_write` to a whitelisted register, from the CPU, the Copper or sprite DMA;
- the plane-1 landings;
- reset.

Add direct `BPL1DAT`–`BPL6DAT` writes, which (b) omits. Cite ADR-0054's F-DD1 ("CLXDAT is the one CPU-readable output of the Denise pipeline"); I verified that nothing outside `den_*` reads Denise's state except the `CLXDAT` read. State in ADR-0063 D3 that JOY0DAT/JOY1DAT/JOYTEST/POTxDAT are bus-process state (ADR-0033), so no read-back lag arises.

P3. **The per-line hash.** ADR-0063 D2(e)/D5 hash 1 MiB of RAM per line, about 16 GB/s at 15,625 lines/s. Hash the line's chip-RAM write stream (all of it from the bus process) plus scalar state. Exclude pointers in `am_bus_t`, which differ between runs. Use ADR-0042 D1's definition of machine state.

P4. **§4.4's note.** The Oracle measures identical output on three titles, not cycle identity. Say so. Require a reordering release to pass the Oracle exactly, and recommend the per-cycle trace comparison of ADR-0064 D5 as well.

P5. **Wording left over from v2.0.**
- §18.3: "The budget must be calculated…" → "The slot allocation is determined…".
- §18.3: "three unsatisfied 68000 cycles" → "colour clocks", per ADR-0036 D7-A2.1.
- §19.5: the Copper is no longer "the one component" positioned exactly.
- §17.8: "Correctness under v2.0" → v2.x. Drop or restate Workbench's "per-line CPU estimate" reason, and state that at ε = 0 Workbench anchors are held to drift 0 as well.
- §4.4: annotate the italic cost note at line 744 as v2.0 history.

P6. **ADR-0065 D5, CLXDAT.** Replace "not *when* the 68000 runs" with "outside ε's model: a different value can change the program's path; disclosed, trigger R-SK2".

P7. **Revision entry.** "Every blocking finding since the second on one point" is too strong: attempt 6's W1 (erratum incomplete) and W2 (Copper's blitter view) were not about that point. Say so precisely.

MINOR:
- ADR-0063 Context: the audio sink is fed at every 64th colour clock by `am_bus`'s tap, not "as Paula produces it".
- ADR-0064 Consequences: the Reference suites that observe Denise or audio output through the loop do not apply "unchanged"; only the slot and arbitration suites do.
- ADR-0063 D4(c): Denise's and the peripherals' publications touch disjoint state; say their order is immaterial.
- §17.3 (c): the example "a timer's expiry from its latch" is left over; the CIAs are now inside the bus process.
- ADR-0064 and ADR-0065 keep their v2.0 filenames (`per-line-dma-budget`, `cpu-line-time-and-position`); a one-line note in each would help readers.
- Things I checked that hold up:
  - Denise one line behind is exact by ADR-0054's own observation contract.
  - Paula's output publishes nothing back.
  - The Oracle specs (R0513–R0515) work at ε = 0 with no events: bound 0, every row equal, drift 0 at every anchor, and the quiescent rule as an extra Workbench check.
  - `ctrace.c` counts what the README says: CPU bus-trace cycles at the right register offsets. Its counts support `CLXDAT` only as a disclosure, which is how the documents use it.

This is a recommendation for Francesco's approval, not a gate pass. No repository file was modified.
