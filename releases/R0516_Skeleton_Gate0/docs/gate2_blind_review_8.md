# Manifest v2.1 + Roadmap v2.1 + ADR-0063/0064/0065 revision 8 — blind Gate 2, attempt 8 (2026-10-02): FAIL

Reviewer: an eighth subagent (Opus), given the revised v2.1 texts with their
v2.0 originals, the covering note, the revision-8 ADRs, the seven earlier
reports, the Reference's machine step, bus loop, drive, Denise, audio output
stage and the exporter's input code, the chipset ADRs and the Oracle's
specs. It confirmed: the line loop on step boundaries is deterministic; the
drive sits inside the bus process; Paula's output stage's inputs are exactly
the four channels' output sample and volume (`am_chipset.c:9953`); Denise's
record covers every input `den_*` reads; the line-end hash is deterministic
and comparable between runs and between host and board. Three blocking
findings, seven conditions, five minors — all applied in revision 9 the
same day.

## Dispositions (the author's, 2026-10-02) → revision 9

| finding | disposition |
|---|---|
| **U1** the HAL-side models' machine-facing steps (the keyboard model's tick reads CIA-A's `SP` pin and serial phase, consumes the handshake latch and clocks bits in; the pointing model's field hook reads `JOYxDAT` and drives the port pins) run in the Reference's exporter at the boundary that closes a field, against live state; a model one barrier behind would move every CIA-A `SP` interrupt by a line — on every title, every field, script or not | accepted — the models split: machine-facing steps at the barrier's step boundary against the bus process's live state, in the exporter's order (keyboard tick, pointing field hook, script events); only the host-facing halves are line-granular processes; D4 (d) is "a deterministic function of the publications and of the bus process's state at the barrier". **One more narrowing of the reading Francesco confirmed, reported to him** |
| **U2** Paula's split applied in the ADRs but not in §17.3 or the Roadmap | accepted — §17.3 (three places), the Roadmap's Skeleton paragraph |
| **U3** citations: ADR-0042 D1 does not define the hash state (a); ADR-0024 A1 is the acknowledge, not the CIAs' E clock (b); `BPL2–6DAT` are outside ADR-0054 D1's whitelist (c) | accepted — the hash state defined in place (Q3), the CIA citation corrected, `BPL2DAT–BPL6DAT` named beyond the whitelist with the reason |
| Q1 define the step; several line ends in one step; the SKIPPED-late rule; `CLXDAT` "at least two lines" | accepted — ADR-0063 D1, ADR-0064 D3, ADR-0065 D2 (a), R-SK2 |
| Q2 Paula's output receives the reset; the last line's samples drained at a run's end | accepted — ADR-0063 D2 (c), R-SK7 |
| Q3 the hash state explicit, the medium's write stream, disk-image write-back from published writes | accepted — ADR-0063 D2 (e), D3 |
| Q4 Denise publishes per-line collision deltas | accepted — ADR-0063 D4 (b), R-SK7 |
| Q5 ADR-0069 keys the field boundary on the beam wrap | accepted — R-SK7 |
| Q6 the covering note, the release document and the Status lines refreshed | accepted |
| Q7 the acceptance set exercises (b) every field, not (c) | accepted — ADR-0065 D2 |
| minors | accepted (colour clocks; R0505's SKIP timing; ADR-0031's two amendments; the counts' full path) |

---

## The report, verbatim
VERDICT: FAIL

Three findings block. Each has a short fix. U1 also changes one item of the reading Francesco confirmed, the same way attempt 7's V1 did, so it goes to him in one line. The structure holds otherwise:
- The line loop on instruction boundaries is deterministic.
- The drive now sits inside the bus process.
- The inputs of Paula's output stage are exactly `aud_outsample[4]` and `aud_vol[4]` (`am_chipset.c:9953`). It needs nothing from `ADKCON` or CIA-A PA1, but it does need the reset (Q2).
- Denise's record covers every input `den_*` reads, once Q4 is applied.

MANIFEST V2.1: needs these changes.
- **§17.3, "Within the line"** (U1, U2).
  - Replace "publishes the words it fetched for bitplanes, sprites and audio, its register writes with their positions" with: "publishes the words it fetched for bitplanes and sprites, the Denise-visible register writes with their positions, the audio output stage's inputs at every 64th colour clock".
  - Replace "**Paula** synthesises, filters and emits the line's samples from the words and register writes the bus process published" with: "**Paula's output** computes the clamp, the sides, the mix, the ADR-0045 A1 filter and the sink's samples from the output-stage inputs the bus process published (each channel's output sample and volume, and reset); the channel state machines are members of the bus process".
  - Replace "the HAL-side models — keyboard, pointing device, the serial line's far end, disk-image I/O — advance their line" with: "the HAL-side models' host-facing halves (input acquisition, disk-image file I/O, the serial line's far end) gather events for the next barrier; their machine-facing steps run at the barrier (below)".
- **§17.3, schedule sentence** (U1). Replace "**Paula's output, the HAL-side models and presentation** run beside them from published state, seeing the bus process's results at the next barrier" with: "**Paula's output, presentation and the HAL-side models' host-facing halves** run beside them from published state".
- **§17.3, "At the barrier"** (U1, U2).
  - Replace "the fetched display and audio words at their slots, the register writes Denise and Paula's output consume with their positions" with: "the fetched display words at their slots, the Denise-visible register writes with their positions, the audio output stage's inputs at every 64th colour clock".
  - Replace "**then the HAL-side models' inputs** (…); **then the input script's events** due at this point" with: "**then the HAL-side models' machine-facing steps**, executed at the barrier's instruction boundary against the bus process's state there, as the Reference's exporter executes them: on the boundary that closes a field, the keyboard model's tick and then the pointing model's field hook; **then the input script's events** due under the exporter's own predicate".
- **§17.3, "At line start"** (a leftover from v2.0: "chip RAM as published" contradicts one writer and no memory publication). Replace with: "**At line start** each process receives what it consumes from the previous barrier: the bus process its own state with the merge applied; Denise and Paula's output the bus process's line record; the HAL-side models' host-facing halves the state they display or persist."
- **§13.5, the process list.** Change "the **HAL-side models** (the keyboard model, …)" to "the **HAL-side models' host-facing halves** (…), whose machine-facing steps execute at the barrier (§17.3)".
- **§17.8, Audio bullet.** Append: "Under v2.1 the output stream is compared exactly, sample by sample (R0514 Rule 1, applied to the output stream per O-AUDIO-DMA); the spectral rule stays defined." Apply the same fix to Appendix A, "Perceptual Oracle": change "audio within a stated spectral tolerance" to "audio exact under v2.1".
- **Appendix A.** Add: "**HAL-side models:** from v2.1, the keyboard model, the pointing model, the serial line's far end and disk-image I/O. Their machine-facing steps execute at the barrier against the bus process's state; their host-facing halves are line-granular processes (§17.3)."
- **Revision entry.** The section list leaves out §15.6, which was changed (line 1843). Write "§4.5.1" for "§4.5". Add one sentence after the drive note recording U1.

ROADMAP V2.1: needs these changes.
- **§9B Independent Components** (U1). Replace "from published CIA and register state, one barrier behind, exactly where the Reference's exporter already applies them" with: "their host-facing halves detached; their machine-facing steps stay at the barrier, against the bus process's state, exactly where the Reference's exporter executes them". As written, "one barrier behind" and "exactly where the exporter applies them" contradict each other.
- **§9B Scanline Skeleton** (U2). Replace "**Paula's output** detached, synthesising from the published words and writes" with: "**Paula's output** detached: the output stage (mix, filter, sink) fed by the channels' output samples and volumes the bus process publishes at every 64th colour clock; the channel state machines stay in the bus process".
- **Bus-process lists.** The Skeleton paragraph ("… the audio and disk DMA engines and the CIAs") and the v2.1 revision-history entry ("(68000, Copper, Blitter, Agnus arbitration, audio and disk DMA, CIAs)") both leave out the drive and the serial port. Add them. This is what remains of V1.
- **Banner and SMP go/no-go.** Change "the peripherals" to "the HAL-side models' host-facing halves".
- **Amdahl estimate.** The numbers check out: 26.37 % in `R0500_Optimisation_Reprofile/docs/demo_reprofile.md`, 32.50 % in `workbench_profile.md`, 27.3 % from R0485. Two fixes:
  - Cite these primary documents rather than `docs/roadmap_v1_6_covering_note.md`, which is the covering note of a withdrawn draft.
  - "on the bus-bound titles" does not fit a range whose top end is Workbench's 32.5 %, and Workbench is 39 % chip-bound. Say "on the acceptance set's profiles".

PRIOR FINDINGS:

| attempt 7 | status | evidence |
|---|---|---|
| V1 drive inside the bus process | MET (Roadmap residue) | ADR-0063 D1(2)/(5), D3; ADR-0065 D2(b), D3; §13.5, §15.6, §17.3, §17.6, glossary, revision-entry note. The Roadmap's two bus-process lists still leave out the drive. |
| V2 line loop / input predicate | MET | ADR-0063 D1, ADR-0064 D3, §17.6, §17.8 input bullet. The predicate matches `refexport.c:276`. Refined by Q1. |
| V3 Manifest self-contradiction | MET except the section list | §15.6, §17.5, the tie-break, the Denise ordering, the fetch sentence, the interrupt bullet and serial-port placement are all replaced. The revision entry still leaves out §15.6. |
| V4 citations | PARTLY MET | Copper is now ADR-0027, audio ADR-0029/0056, serial ADR-0032 and disk ADR-0031 are cited, and ADR-0065 D1 is fixed. ADR-0065 D3 still cites "ADR-0024 A1" for the CIAs' E clock (U3b). |
| P1 Paula's split | MET in the ADRs; NOT MET in the Manifest and Roadmap | ADR-0063 D1(4)/D2(c) and ADR-0064 D2 are correct. §17.3 (two places) and the Roadmap Skeleton still say "words and register writes" (U2). |
| P2 Denise's record | MET with a wrong attribution | It has the whitelist, the three writer classes, F-DD1 and JOYxDAT as bus state. BPL2–6DAT are attributed to ADR-0054 D1's whitelist, which excludes them (U3c). |
| P3 hash over the write stream | MET in substance | Its "ADR-0042 D1" citation does not carry the claim (U3a). The medium is not covered (Q3). |
| P4 §4.4 note | MET | Line 733. |
| P5 v2.0 wording | MET | §18.3 (both sentences), §19.5, §17.8, the §4.4 history note. ADR-0064's Context still says "68000 cycles" (minor). |
| P6 CLXDAT path | MET | ADR-0065 D5. |
| P7 revision-entry qualifier | MET | "(as against the completeness of an erratum or the Copper's view of a blit)". |
| m1 audio tap at every 64th clock | MET | ADR-0063 Context. |
| m2 suites re-homed | MET | ADR-0063 and ADR-0064 Consequences. |
| m3 merge order immaterial | MET | ADR-0063 D4(c). |
| m4 §17.3 (c) example | MET | The timer example is gone. |
| m5 file-name notes | MET | Both ADRs carry them. |

BLOCKING FINDINGS:

U1. **The HAL-side models are described as line-granular processes one barrier behind, but in the Reference they read and write bus state synchronously at the boundary. The ε = 0 claim depends on the latter.**
- **Where:** ADR-0063 D1(5) ("each from published state, each publishing its inputs for the next line start") and D4(d) ("a pure function of the publications"); ADR-0065 D2(b) and D3; Manifest §17.3 (three places); Roadmap Independent Components.
- **What the Reference does:**
  - `refexport.c:303-304` calls `am_kbd_model_tick` and `am_pointing_model_field` right after the step that completes a field. Script events go in at the loop head (`:276`), through `am_kbd_post_event` → `try_present`.
  - In that same call, those functions read live CIA-A state (`am_cia_sp_pin`, `am_cia_serial_phase`), consume CIA-A's handshake latch (`am_cia_sp_pulse_take`) and clock bits in (`am_cia_serial_input`, which raises CIA-A SP). See `am_kbd_model.c:226, 483-487, 554`.
  - The pointing model reads `JOYxDAT` through `am_chipset_custom_read` and writes the joystick, pot and fire pins (`am_pointing_model.c:43, 109-243`).
- **Why it matters on every title:** this happens every field on all three titles, even with no script. The keyboard model starts in SYNC and its power-up stream is $FD/$FE (`am_kbd_model.c:254-312`). A process that works from barrier N's published state and is applied at barrier N+1 moves every CIA-A SP interrupt by one line. It also cannot consume a bus-owned latch.
- **Why blocking:** ADR-0065 D2's "applied where the Reference's exporter applies them … no difference" is false as the mechanism is written (§6.4), and the loss is undisclosed (§17.6). This is the same class as attempt 7's V1.
- **Fix:** split each model.
  - Its **machine-facing step** (the Reference's model functions, `am_machine_disk_insert`/`_eject`, the serial far end's line input) executes at the barrier's instruction boundary against the bus process's live state, before it resumes, in the exporter's order. That order, at a field-closing boundary, is the keyboard tick, then the pointing field hook, then the due script events.
  - Only the **host-facing half** (USB/RP2040 decode, ADF file I/O, the serial far end's host buffer) is a line-granular process.
  - Amend D4(d) to "a deterministic function of the publications and of the bus process's state at the barrier".
  - Replacement texts are given above for the Manifest and the Roadmap. For ADR-0063 D1(5), use the §17.3 wording. For ADR-0065 D2(b), replace "applied at the barrier's instruction boundary from published state" with "executed at the barrier's instruction boundary against the bus process's live state (ADR-0063 D1 (5))".
- **Francesco's input:** one line. "The other peripherals" shrink to their host-facing halves; this costs nothing measurable. The alternative is to keep the models outside, withdraw ε = 0 for the whole set and regenerate the goldens under an amended exporter. It is worse.

U2. **Paula's split (P1) is applied in the ADRs but not in the Manifest or the Roadmap.**
- §17.3 still has Paula's output synthesising "from the words and register writes", and the bus process publishing "audio words" and "register writes … Paula's output consume[s]".
- §11.1 puts the Manifest above the ADRs, so ADR-0067 would be written against text that duplicates the channel state machines (§15.6).
- Fix: the texts above.

U3. **Three citations do not carry their claims** (§6.4; Francesco's ruling of 2026-09-06).
- (a) ADR-0063 D2(e): "the machine state as ADR-0042 D1 defines it". ADR-0042 D1 defines two Denise quiescence flags; no ADR defines that enumeration. Fix: drop the citation and define the state in place, per Q3.
- (b) ADR-0065 D3: "(ADR-0022, ADR-0024 A1)" for the CIAs running on the E clock. Amendment A1 covers the autovectored acknowledge. Fix: "(ADR-0022; E-synchronised access per ADR-0024's own decisions, the acknowledge per its Amendment A1)".
- (c) ADR-0063 D2(b) puts "direct BPL1DAT–BPL6DAT writes" inside "ADR-0054 D1's whitelist". The whitelist holds BPL1DAT only, and `den_input_select` says why BPL2–6DAT are excluded. Fix: "ADR-0054 D1's whitelist (… BPL1DAT) **and, beyond it, BPL2DAT–BPL6DAT**, which the Reference need not flush on because `den_load` reads them only at the BPL1DAT trigger, but which a separate Denise must receive".

CONDITIONS:

Q1. **Define the step and the case of several line ends inside one step** (ADR-0063 D1, ADR-0064 D3).
- `am_machine_step` is one of three things (`am_machine.c:219-435`): an interrupt entry, one colour clock while STOPped, or one instruction. Say "step boundary".
- One step can span several lines. Under C-BL1, a nasty blit claims every slot, including idle ones, and holds a CPU bus cycle for the whole blit.
- Add: "When one step spans k line ends, the k barriers occur at the same boundary in line order. Each record closes at its own clocks, and merges and hashes are applied in line order. The exporter's predicate is reproduced literally, including its SKIPPED-late rule (`refexport.c:281`)."
- `CLXDAT`'s latency becomes "at least two lines" (§17.6, ADR-0065 D2(a)).

Q2. **Paula's output must also receive the reset.** `am_chipset_reset` zeroes `aud_flt_*` (`am_chipset.c:686-699`). It is called on the RESET instruction (`am_machine.c:504`) and on machine reset. Add the reset to ADR-0063 D2(c). ADR-0069 must also drain the last line's samples when a run ends.

Q3. **Define the hash state explicitly** (ADR-0063 D2(e), D3, D5).
- Hash every field of `am_bus_t`, `am_cpu_t`, `am_chipset_t` and `am_drive_t` by value, except:
  - host pointers;
  - fields owned by Denise's process (`den_*`, `spr_sr_*`, `spr_sr_left`, `spr_out`, the collision LUTs);
  - fields owned by Paula's output (`aud_flt_*`).
- Add the medium's write stream (the drive's track writes / dirty track, `am_drive.h:215`).
- In D3, write "the drive and its medium". Say how disk-image I/O reads the medium for write-back: at a barrier, from published writes.

Q4. **Denise publishes per-line collision deltas** (the bits produced in that line), not her accumulated `clxdat`. `den_collide` ORs (`am_chipset.c:8580`), so republishing the accumulated register would undo Erratum E1's partial clear. State this in ADR-0063 D4(b) and carry it to ADR-0066.

Q5. **ADR-0069 (R-SK7):** key the field boundary on the bus process's beam (the wrap clock), not on Denise's late `on_frame`. Keep lines and samples in stamp order. The Reference's `units > 0` guard holds by construction after the first line.

Q6. **Documents to refresh.**
- **Covering note:**
  - "the peripherals" becomes "the HAL-side models";
  - report the drive change and U1;
  - make the changed-sections list match the revision entry;
  - item 3 becomes "revision 8, after the eighth blind Gate 2".
- **Elsewhere:** in R0516's release document, line 129, change "revision 7" to "revision 8". In ADR-0063/0064/0065, change the Status line "Awaiting a seventh blind Gate 2" to "eighth".

Q7. **ADR-0065 D2, last sentence.** The acceptance set uses no input script (`register_access_counts/README.md`: "no input script"), so (c) is not exercised. (b) is exercised every field by the keyboard model's sync and power-up traffic and by the pointing field hook. Say so.

MINOR:
- ADR-0064 Context: "three unsatisfied 68000 cycles" should be "colour clocks" (ADR-0036 D7-A2.1).
- ADR-0063 D1(2) and ADR-0064 D1: "R0505's cost model" should be "R0505's SKIP timing (C-CP-A2)".
- ADR-0063 D1(2): ADR-0031's "its amendment" should be "Amendments A1 (R0464) and A2 (R0476)".
- ADR-0063 Context: the path `docs/register_access_counts/` should be `releases/R0516_Skeleton_Gate0/docs/register_access_counts/`.
- §17.3 (c): "a sample's position from its period" no longer has a consumer under v2.1. Harmless.
- Checked and sound:
  - Denise reads only the whitelisted registers, `bpl_dat` (landings and direct writes), sprite state written through `am_chipset_custom_write`, and reset. Agnus's own reads of `spr_pos`/`spr_ctl`/`DIW*` stay in the bus process.
  - Denise derives the vertical position from the clock stamps; LOF is not read by `den_*`.
  - The line-end hash is deterministic, and comparable between runs and between host and board.

This is a recommendation for Francesco's approval, not a gate pass. No repository file was modified.
