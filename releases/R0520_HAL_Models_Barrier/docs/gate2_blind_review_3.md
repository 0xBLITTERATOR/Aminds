# ADR-0068 revision 3 — blind Gate 2, attempt 3

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter
default), run blind on 2026-10-03 against the ADR at `bd113472`; findings
formed before reading attempts 1–2. Recorded verbatim below, followed by the
dispositions. *(The first commit of this file, `ef1f2219`, carried a literal
regular-expression fragment in place of the review, a defect of the script
that wrote it, found by attempt 4 (C7); the review text was restored from the
session on 2026-10-03.)*

---

# ADR-0068 revision 3: blind Gate 2 Architecture Review, attempt 3

**Model:** Opus, from the subagent frontmatter default. The Machine Timing design-phase override closed on 2026-08-24 and does not apply here. **Method:** I formed my findings from the sources, then read attempts 1 and 2 only to note overlap and check their dispositions. I edited nothing.

**Recommendation for Francesco: FAIL.** There are two blocking findings. The architecture itself is sound.
- **B1:** the ADR's own Gate 4 equivalence test fails by construction.
- **B2:** two citations do not carry their claims (§6.4).

## 1. What is genuinely new

- The line boundary's machine-side duties (wait, merge, row delivery) move inside `am_machine_step` on the host schedule. This changes the step's contract for every driver.
- The line call splits into two public phases.
- The machine becomes aware of whether a line is attached. With no line, no closed record is retained.
- A new HAL unit, `am_input_port`, adds an event queue. The HAL→model call becomes a queued event, which is a HAL boundary change (§6.3, §14.4).
- A port-side refusal-and-recovery policy for host input.
- A line watch in the machine API.
- The exporter's barriers are deferred to the next loop top.

No prior release established any of these.

## 2. Priority order (§7.3, with scanline determinism above it)

- **Historical Fidelity improves.** CLXDAT works on the board again (R-DN9), and input reaches CIA-A at line boundaries, after the field's tick, as §17.3 and ADR-0034 D2 require.
- **Determinism:** the two phases keep the exporter's event boundary.
- **Performance:** one comparison per step, plus one port call per line on the board. Measured at Gate 4.
- **Architectural Correctness** is where the defects are: B1, B2, C1.

## 3. Boundaries touched

- **§14.2 Layer Responsibility:** the watch encapsulates `bus.den_serial` (this is the clause B2 says should be cited).
- **§14.4 HAL boundaries:** the queue (declared in the ADR).
- **§15.6 State Ownership:** the accumulated mask belongs to the machine, `down`/`refused_make` to the port, `pend` to the pointing model (now written only at boundaries).
- **§16.2 Component Isolation:** the port can be tested on the host.
- **§16.3 No Hidden Coupling:** the attach state now lives in two places, the per-machine flag and the process-wide `g_line_attached` (N5).
- **§36.2:** the frozen specs must be superseded by declaration, not edited (C5).

## 4. Is a new ADR needed?

Yes. It changes a HAL boundary and `am_machine_step`'s contract. This ADR is the vehicle.

## Findings

### BLOCKING

**B1. With no closed record retained before the line attaches, the exporter's first barrier changes, so Gate 4's byte-identity fails. Ratified ADR-0066 text is contradicted without an amendment.**
- **What happens:**
  - The exporter resets before it attaches: `am_machine_reset` at `tools/refexport/refexport.c:267`, `am_line_attach` at `:281`.
  - Today that reset's reset-only record is pushed (`am_bus.c:1211-1213` → `:1157-1172`).
  - The first line call then pops it into `reset_digests` (`am_machine.c:1030-1033`), and the first barrier hashes those two digests (`:932`).
  - Under D1 (ADR `:100-105`, "the bus does not push to the FIFO" with no line attached), the record is never retained, so AMBAR1 record 1 differs for every title.
- **What it breaks:**
  - D8 (`:435-439`): "each title's AMBAR1 stream byte-identical to R0519's … D1 and D2 must leave every barrier hash as it was".
  - ADR-0066 D1 (`0066:63`): "an exporter's reset before the line loop attaches closes an empty reset-only record".
  - ADR-0066 D6 (`0066:135`): such a record "is hashed at the first barrier whose serial is greater than its own".
- **Why no earlier attempt caught it:** it comes from attempt 2's C5 and C6 dispositions together.
- **Frozen suites are unaffected:** they compare runs of the same path.
- **Fix, either of:**
  - (a) Move the exporter's `am_line_attach` to between `am_memory_load_rom` (`:266`) and `am_machine_reset` (`:267`). This is outside the loop text, so D6 still holds. State why.
  - (b) Restate Gate 4 as "record 1 differs by the pre-attach reset's digests, all others byte-identical".
- **In both cases:** add ADR-0066 D1 and D6 to §Amends (reset-only records are retained only while a line is attached), and add a test pinning it.

**B2. Two citations fail §6.4.**
- (i) D5 (`:285-287`) says the watch encapsulates `bus.den_serial`, "which the HAL must not read directly (Manifest §14.3)".
  - §14.3 (Manifest `:1638-1654`) forbids *platform details leaking into the model*, which is the opposite direction.
  - The clause that carries the claim is §14.2 (`:1633`): "A layer must not bypass another layer to access hidden implementation details."
  - This wording came from attempt 2's N7.
- (ii) §Amends cites "ADR-0063 D1 (1) ('the merges and hashes applied in line order')", and the Status line repeats "D1 (1)".
  - The phrase is in D1's opening paragraph (`0063:42`), not in clause (1) (`0063:47`).
  - The inline amendment note would land on the wrong clause.
- **Fix:** cite §14.2. Retarget the amendment to D1's opening (k-line) sentence in both places.

### CONDITIONS

**C1. D4's "no key or button stays down after a refusal" (`:265-266`) is false when the keyboard model's type-ahead is full.**
- `am_kbd_post_event` drops the arriving event and sets `pending_fa` (`am_kbd_model.c:384-394`; 10 entries).
- The recovery runs right after step 2 has posted every queued event (up to 4,096) into the same type-ahead at the same boundary. Its BREAKs are therefore the events most likely to be dropped, leaving keys down in the guest.
- This is not a regression: today `hal_wait_cb` posts directly during a stop, and the bridge's `release_all` posts up to 128 BREAKs at once.
- **Fix:**
  - Correct the claim in D4 and in Consequences, and register the residual with an owner and a trigger.
  - Or change the mechanism: the port feeds key events to the model only while its type-ahead has room. Record this as an alternative either way.
  - Add a T5 case with more than 10 key events.

**C2. The lifecycle of the port's `refused_make` set is incomplete.**
- After a STATUS ATTACHED, the bridge clears its held set without emitting BREAKs (`am_input_bridge.c:127-130`). A key with a stale `refused_make` bit can then be accepted again, and its legitimate BREAK is dropped: a stuck key.
- **Required:** an accepted MAKE clears its `refused_make` bit (or STATUS ATTACHED clears both sets).
- **Also specify:**
  - a refusal raised during the recovery's own callouts;
  - whether the observer sees the synthesized BREAKs;
  - a refused pointing DEV_STATUS detach (it leaves `pend` set);
  - that "every queued event" means the events queued when the boundary starts.

**C3. The capacity derivation uses a write path the swap no longer runs.**
- Since R0482, `ks_disk_swap` runs `ks_write_through` (changed sectors by LBA: `main.c:2336-2346`, `R0482_Write_Through_Cost.md:30-35`), not R0466's FatFs whole-image write-back. The 0.53 s figure is therefore a proxy, not a measurement.
- 3,087 is a count of packets, not events: a SEQ gap adds up to 130 events.
- **Fix:** state 0.53 s as an assumed upper bound with its justification, and count events separately from packets.

**C4. "The board halts on [a failing reset], with the same `[FAIL]` line" has no mechanism.**
- `on_field` is `void (*)(void *)` (`guest.c:754`), and the `[FAIL]` text at `guest.c:830-841` belongs to the failing step.
- **Specify one of:**
  - status-returning callbacks: a guest.c API change, which also changes the call-site text checked by `check_input_integration.sh` (3);
  - or `ks_field` halts on its own, with its own line.
- Also say whether `gov_prime` runs on that path.

**C5. Missing amendments.**
- R0518 `specs/denise_process.md` §4 (`:85-91`, "the first barrier merges … its hash carries the post-filter mask it ORed"). On the host the merge now runs at the step, and the hashed value becomes the OR-accumulated mask.
- ADR-0066 D1 and D6 (see B1).
- State that the frozen R0517, R0518 and R0519 specs are superseded by declaration in R0520's release document and are not edited (§36.2; precedent at `denise_process.md:1`).

**C6. D6's trailing barriers call needs two guards.**
- It must not run after an ERROR break (a failed advance or failed barriers), nor when `fields == 0`.
- A failing barriers call now prints its ERROR *after* that field's F line; today the failing line call comes first. So "every F line unchanged" holds for successful runs only. Say so.

**C7. Register rows are missing.**
- D5's mid-line reads of live state are left in place: LED sampling after every step, the 5-second status line, the drain. D7's inline disk I/O is also left in place. Both say "for Independent Components' audit" but have no owner or trigger row (A-0067-AUDIT is the precedent).
- The ADR's instruction to correct R-DN9's "about 16 fields" is stale: the row already says 13 (`SCANLINE_SKELETON_MILESTONE_STATE.md:93`).

**C8. §Decisions should name three choices explicitly, each with its explanation:**
- (a) a recovered drop instead of Gate 0 Q7's "never a drop" for host input;
- (b) halting on a failed /KBRST reset, which today is ignored (`main.c:2425` casts the result to `(void)`);
- (c) the C-0068-RPO departure from ADR-0063 D1 (5).

### NOTES

- **N1.** `ks_line` already exists as a print helper (`main.c:1484`). Rename the new callback in D5 and in D8's guard text.
- **N2.** The ADR-0066 D4 quotation in §Amends is not verbatim. The source reads "A boundary … until Denise has ended the replay of every serial ≤ S+k−2" (`0066:112`).
- **N3.** `clear_pointing` is at `am_input_bridge.c:53-57`, not `:52-56`.
- **N4.** The per-step S/k counters:
  - must survive a nested `am_machine_reset` inside a step, since a reset from `on_frame` is admitted and `am_bus_reset` runs in it;
  - must be zeroed at the start of each step, so that `am_bus_elapse`-driven harnesses do not leak counts into the next step;
  - need their home stated: `am_bus_t` or `am_machine_t`.
- **N5.** Attachment now has two sources of truth. `am_line_detach` should check that the machine matches. A `memset` of a machine that still has a line attached leaves the taps held.
- **N6.** "Without refusals unchanged" is true. BREAKs for keys the guest does not have down still occur, exactly as today: after a RESET, after a type-ahead drop, or when a later wire BREAK follows a recovery.
- **N7.** Say that D5 applies to `guest_run_kickstart` only. The RAM-guest runners (`guest.c:464-530, 584-640`) keep `last_frame`; D1 gives them the merge anyway.
- **N8.** The "forbidden inside callbacks" rule has no structural check.
- **N9 (positive).** No test outside the frozen suites changes result:
  - `test_denise_sprites` reads CLXDAT before stepping (`:2467`);
  - the `clx` and `nasty` scenarios use `am_bus_elapse`.

## Questions answered

**1. D1: line loop, step-only drivers, harnesses between calls, frozen checks**
- **Line loop:** exactly equivalent. The serial changes only in a call's last step, so the duties run at the same step boundary, in the same order, on the same state, and the mask equals today's.
- **Step-only drivers:** well-defined, and they cannot fail on FIFO capacity.
- **Harnesses stepping between line calls:** well-defined. The accumulated mask plus the reset clears give the same merged set as today's key filter.
- **Frozen checks:** none changes result. I checked:
  - every attach/detach pair in R0518 `test_denise_process.c` (T3, T4, T5, T6) and `test_line_loop_serial.c` (T1–T5, including two `rx_run` calls in one process);
  - R0519 T5, its deferred sub-case (`:355-381`), T6(c) to (e), and T8;
  - none attaches twice and none calls a line function unattached;
  - T6(d) reads the overflow flag set by `bus_den_open`, which D1 keeps;
  - R0517's own `test_line_loop.c` is no longer built (`CMakeLists.txt:2139-2141`).

**2. D2/D6: E and F lines, barrier position, AMBAR1**
- Every E and F line is kept in successful runs, including the SKIPPED-late `continue` and the loop exit.
- Each barrier now hashes the image after the tick, the hook and the events.
- AMBAR1 is **not** byte-identical: record 1 differs (B1).
- The remaining records are identical: the tick and the hook touch no hashed field, because CIA-A's interrupt reaches INTREQ only at the next chipset tick (`am_chipset.c:7953`).

**3. D3/D4/D5: order, reach, recovery, capacity, watch**
- The order (tick, hook, events, recovery, reset) is correct.
- The reach and its named exception are accurate (`main.c:2512-2539`, `:3950-3987`, `:3978`, `:3423`).
- The recovery is correct for the port's own interleavings of MAKE, BREAK, RESET and pointing events, except the cases in C1 and C2.
- Capacity: see C3.
- The watch and its rebase after a /KBRST reset are sound; `last_frame` is replaced correctly.
- Board guarantees hold: governor first, the swap after the reset, the write-through last, the LED sampled after every step.

**4. Deferrals and register**
- Owned and triggered, except C7.
- Nothing required by ratified text is dropped, except ADR-0066 D1 and D6 (B1).

**5. Citations**
- Checked against their sources: fact lines, guest.c, am_bus.c, am_timing.c, uart0.c:160, the bridge, ADR-0034 D2, ADR-0061 D6, ADR-0063, ADR-0066, ADR-0067, ADR-0044:100, the packet contract §4, R0463:31, R0466:119, Roadmap §9B, and Manifest §17.3.
- Failures: B2 (two citations), N2 (non-verbatim quotation), N3 (line range).

**6. Missing pieces**
- Amendments: C5. Tests: C1, C2, C6, and a test pinning the pre-attach record (B1). Board cost: still Francesco's to measure (R-DN6).

## Overlap with attempts 1–2, and whether their dispositions were applied

- Attempt 2 B1, B2, C1–C3, C7 and C8 are applied and verified.
- Attempt 2's C5 and C6 were applied, and together they produced B1.
- Attempt 2 B3 was applied, but see C3.
- Attempt 2 C4 was applied, but R0518 spec §4 was missed (C5).
- Attempt 2 N7 introduced B2(i).
- Attempt 2 N9 was applied in the text only; the mechanism is missing (C4).
- Attempt 2 N10's R-DN9 row was already corrected (C7).
- New in this attempt: B1, B2(ii), C1, C2, C7.

## Gate 2 verdict, a recommendation for your approval

**FAIL.** Re-attempt after revision 4 applies B1 (choose (a) or (b)) and B2. C1–C8 can be carried as conditions of that attempt. The two-phase design, the boundary inside the step, and the queue need no rethink. Gate 3 stays escalated, as D8 already says.

Files: `/home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md`, `/home/francesco/projects/Aminds/tools/refexport/refexport.c`, `/home/francesco/projects/Aminds/src/machine/am_machine.c`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_kbd_model.c`, `/home/francesco/projects/Aminds/src/hal/am_input_bridge.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`, `/home/francesco/projects/Aminds/docs/adr/0066-denise-process.md`, `/home/francesco/projects/Aminds/docs/adr/0063-scanline-barrier-and-merge.md`, `/home/francesco/projects/Aminds/releases/R0518_Denise_Detached/specs/denise_process.md`, `/home/francesco/projects/Aminds/releases/R0482_Write_Through_Cost/R0482_Write_Through_Cost.md`, `/home/francesco/projects/Aminds/Aminds_Development_Manifest_v2.1.md`

---

## Dispositions (applied in revision 4)

| # | disposition |
|---|---|
| B1 | **Accepted, option (a)**: the exporter attaches its line between `am_memory_load_rom` and `am_machine_reset`; the reset writes nothing to the tapped stream (`am_memory_reset` writes no storage; no medium before the reset); ADR-0066 D1 and D6 added to §Amends (reset-only records retained only while a line is attached); T10; the Gate 4 byte-identity against R0519 stands |
| B2 | Accepted: Manifest §14.2 cited and quoted; the ADR-0063 amendment retargeted to D1's opening paragraph in the Status line and §Amends |
| C1 | Accepted: the claim corrected in D4 and Consequences; the type-ahead limit stated as the keyboard's own documented overflow (not a regression); R-0068-TA registered; T5 extended past 10 events |
| C2 | Accepted: an accepted MAKE clears its `refused_make` bit; STATUS ATTACHED clears the set; refusals during the recovery re-arm it; the observer sees synthesized events; a refused DEV_STATUS is remembered per device; "every queued event" is the queue at entry |
| C3 | Accepted: 0.53 s stated as an assumed upper bound for the write-through (R0482 writes a subset of the sectors); events counted separately from packets (3,217 with one gap's burst) |
| C4 | Accepted: `ks_field` halts by itself with its own line, without `gov_prime` |
| C5 | Accepted: R0518 spec §4 added; the frozen specs superseded by declaration, never edited |
| C6 | Accepted: the trailing barriers call guarded (no ERROR break, `fields > 0`); the error-order difference stated |
| C7 | Accepted: A-0068-AUDIT registered; the stale R-DN9 instruction removed |
| C8 | Accepted: Decisions name (a) the recovered drop, (b) the halt on a failed reset, (c) the RPO departure, each with its reason |
| N1–N9 | Accepted: `on_boundary`/`ks_boundary`; ADR-0066 D4 quoted verbatim; `:53-57`; the counters' home, zeroing and reset survival; detach checks the machine, the memset caveat; the "without refusals" claim restated; D5 scoped to `guest_run_kickstart`; check (6) for the forbidden calls; N9 noted |
