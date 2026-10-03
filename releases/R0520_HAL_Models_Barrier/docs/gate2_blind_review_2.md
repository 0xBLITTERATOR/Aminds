# ADR-0068 revision 2 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter
default), run blind on 2026-10-03 against the ADR at `aa72355b`. It formed its
findings before reading attempt 1. Recorded verbatim below, followed by the
dispositions.

---

# ADR-0068 revision 2: blind Gate 2 Architecture Review (attempt 2)

**Model:** Opus, the frontmatter default. The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply here. There was no fallback.

**Basis:** read-only review of `main` at `aa72355b`. I formed my findings before opening `gate2_blind_review_1.md`. I read it only afterwards, to check for overlap, which is noted against each finding.

**Recommendation for Francesco: FAIL.** There are three BLOCKING findings. B1 is a real defect in the mechanism. B2 and B3 are citations that do not carry their claims, each fixed in a sentence. There are also eight CONDITIONS and eleven NOTES. The two-phase design (D1/D2) is sound, and I found no frozen R0517, R0518 or R0519 check whose result changes, provided C2, C3 and N1 are applied.

---

## 1. What is genuinely new

1. **`am_machine_step`'s contract.** On the host schedule, the step that closes a line now does the boundary's machine-side work: the wait, the collision merge, row delivery, and, with no line attached, popping the closed-record FIFO.
2. **The line call splits into two public phases**, `am_machine_line_advance` and `am_machine_line_barriers`. Attachment becomes per machine, and the post-filter mask is OR-accumulated across boundaries.
3. **A new HAL→model boundary.** The bridge's sinks now push into a queue, and one machine-facing function, `am_input_port_boundary`, applies §17.3's order. A full queue refuses an event and triggers a bridge recovery.
4. **The board gets a boundary for the first time.** A line watch calls `on_line`/`on_field` after every step that closes a line, and is rebased after a /KBRST reset.

## 2. Priority order (Manifest v2.1 §7.3; scanline determinism above it)

- **Determinism:** preserved. The line loop's barriers move only past the HAL-side steps, which is what ADR-0063 D4 (d) requires. The board's own hash is deferred (R-0068-BOARD).
- **Historical Fidelity:** improved. CLXDAT works again on board images (R-DN9). Input lands in §17.3's order. The disclosed shifts are acceptable: a key arrives up to one line later, and a pointer event at a field-closing boundary reaches the next field's hook.
- **Architectural Correctness:** improved. There is one merge site on the host schedule. ADR-0034 D2's invariant now holds on the board. Nothing in the machine calls back into the driver at the boundary.
- **Performance:** one extra compare per step. The board also gets a merge, a FIFO pop and a port call per line, while R-DN6 has fired. The board figure is correctly left to Francesco.
- **Maintainability:** §17.3's order now has two implementations, the port and the exporter. That is acceptable because D8 checks (4) and (5) pin both.

## 3. Boundaries touched

- **§14.2:** `am_machine.h` gains the line watch. That is justified, because it encapsulates `bus.den_serial`, but the reason is not stated (N7).
- **§14.3:** the decode touches no machine state. Holds.
- **§14.4:** the HAL→model call becomes a queued event. This HAL boundary change is assigned by ADR-0063 D1 (5) but not declared under §6.3/§14.4 (N6).
- **§15.6:**
  - the queue has one popper;
  - `pend[]` is written only at boundaries;
  - CLXDAT's writers are the step's merge (the deferred schedule's phase 1) and E1's read-clear;
  - the accumulated mask's writers are the merge, the first barrier and the two resets.
- **§16.2:** the port holds pointers to the models; the exporter is separate.
- **§16.3:** the process-wide `g_line_attached` is replaced by a per-machine flag. The write taps stay process-wide (R-SK12), and that gap is open (C3).

## 4. Is a new ADR needed?

ADR-0068 is that ADR, and no further one is needed: every change to ratified text is handled as an amendment inside it. Its §Amends list is incomplete, though (C4). I agree that Gate 3 should run escalated.

---

## Findings

### BLOCKING

**B1. A refused BREAK still leaves the key stuck (D4).**
- **Evidence:** the bridge clears the held bit *before* emitting:
  - `process()`: `held_set(b, arg, false); emit_event(b, AM_KBD_EV_BREAK, …)` (`src/hal/am_input_bridge.c:110-111`);
  - `release_all`: `held_set(..., false); emit_event(...)` (`:71-72`).
- **The failure:** when the queue refuses a BREAK, the key's bit is already gone. `am_input_bridge_resync`, which runs the same `release_all`, never re-emits that BREAK. The guest keeps the key down until the user presses it again, and a stuck modifier affects all input. The same happens for BREAKs refused in the middle of a `release_all`.
- **Why it matters:** this is the exact case attempt 1's C4 raised, and "no key or button stays stuck" is false for it.
- **The opposite case:** a refused MAKE leaves the bit set, so the recovery sends a BREAK for a key the guest never saw pressed. Contract §4 says "a missed MAKE simply never registers".
- **Fix:** base the recovery on what was *accepted*, not on what the bridge believes is held. For example:
  - keep a 128-bit "accepted-down" set in `kbd_input.c` (or the port), updated on each accepted MAKE/BREAK, and have the resync release that set; or
  - undo the held-bit update for each refused event.
- **Test:** T5 must refuse the BREAK of a held key and refuse a MAKE, and check what the guest finally receives.

**B2. §6.4: the smoke-stage exception cites a guard it is not under (D3 "Reach").**
- **The claim:** "the R0422 bring-up smoke stage's unbound model (`main.c:2512-2539`), which no bench image builds (`AMINDS_BRINGUP_STAGES`)".
- **Evidence:**
  - the sinks (`:2512-2539`) and the stage (`:3950-3987`, `am_kbd_model_init` at `:3978`) sit outside every `AMINDS_BRINGUP_STAGES` block, which close at `:3220` and `:3391`;
  - the stage is compiled into every non-profile image;
  - it runs in the non-Kickstart (R-PO) images after their stages;
  - in the Kickstart image it is compiled but unreachable, because of the `return;` at `:3423`.
- **Fix:** restate it accordingly. The exemption itself stays valid, since the model is initialised unbound.

**B3. §6.4: the queue capacity rests on a false "longest stop measured" (D4).**
- **The claim:** "The longest stop measured on the board is the whole-image write-back, 0.53 s (`R0466_SD_Write_Speed.md:119`)".
- **Evidence:**
  - the cited line carries 0.53 s, but not "longest";
  - the ADF load measured **0.81 s** on the board (`releases/R0463_SD_Storage_Path/docs/gate4_board/board_session.md:31`);
  - `ks_disk_swap` runs `ks_write_through()` and then `am_storage_load()` back to back in one stop (`main.c:2346`, `:2363` area), with `hal_wait_cb` decoding throughout.
- **Effect on the number:** at 0.81 s the capacity still holds (1,866 + 131 = 1,997 ≤ 2,048, a margin of 51). A swap of a dirty diskette can exceed it.
- **Fix:** restate the derivation with R0463's figure and the combined swap stop. Refusals become an expected path, which raises B1's weight.

### CONDITIONS

**C1. The exporter's equivalence fails at the end of the run (D6).**
- **The claim:** "nothing runs between today's loop bottom and loop top".
- **Why it is false:** `while (s->field < opt->fields)` runs there. Today, after the last field's F block the loop exits. With D6's events block placed after the F block:
  - events due at `(fields, 0)` would be applied and printed;
  - a pending late event would print "SKIPPED-late".
- **A second problem:** today's SKIPPED-late `continue` (`refexport.c:306`) re-runs the events block without stepping. Kept literally, it would skip `am_machine_line_barriers`.
- **Fix:** keep today's loop text exactly. Insert `am_machine_line_barriers` immediately before `am_machine_line_advance`, guarded to run once per advance, and add one trailing barriers call after the loop. Give a barriers failure an ERROR path too.
- **Test:** extend T8 with an event at `(fields, 0)` and a late event still pending at the end, and compare E-line counts.
- **Severity:** a CONDITION, not BLOCKING, because the golden manifests contain no E lines.

**C2. A line that is not attached silently gets no barriers (D1/D2).**
- **The problem:** `am_machine_line` does not require an attached line today (`am_machine.h:376-428`). Under D1, the steps of an unattached caller pop the FIFO, so the barriers phase finds it empty and returns `lines_ended = 0`. That contradicts "behaves exactly as today for every caller".
- **Fix:** both phases and `am_machine_line` return `AM_ERROR_INVALID_ARGUMENT` unless `line` is the machine's attached line; write this into the header contract.

**C3. Per-machine attachment conflicts with process-wide taps.**
- **The problem:** if two machines are attached at once, both machines' writes go to the last-attached line, and detaching one removes the other's taps. T4 drives two machines.
- **Fix:** `am_line_attach` refuses while any line holds the taps (keep the process-wide owner pointer for the taps), and T4 runs its machines sequentially.
- **Also restate one sentence:** "Neither can be pending" is false after a detach that leaves digests or mask pending. Make it a definition: attach discards them.

**C4. Missing amendments (§11.1, §36.2).**
- **Missing from §Amends:**
  - R0518 `specs/denise_process.md` §2 (lines 55-61: delivery, wait and merge inside `am_machine_line`) and §8 (lines 162-165: "§4's merge is a single path in `am_machine_line` … a full FIFO is `AM_ERROR_CAPACITY`");
  - R0519 `specs/paula_output.md:46` (`am_machine_line`'s boundary on the deferred schedule);
  - ADR-0044 D2's inline ADR-0066 annotation ("at every barrier", `0044:100`).
- **Redundant:** R0517 `line_loop.md` §2's merge clause was already superseded by R0518's spec, so amending it alone targets dead text.
- **Overlap:** partly new; C6 of attempt 1 covered other clauses.

**C5. On the board, a full FIFO turns a harmless overflow into a halt.**
- **The problem:** with no line attached, nothing reads the FIFO. Yet D1 fails the step when one step produces more than 4,095 line ends.
- **Why that is reachable:** attempt 1's B2 estimated about 40 free blitter slots per line under heavy display DMA, which takes a maximal nasty blit past 4,096. Today's board drops those records silently and harmlessly. Under D1 it prints "[FAIL] am_machine_step" and halts.
- **Fix:** with no line attached, do not retain records. Derive S and k from a per-step close counter, so the step cannot fail on FIFO capacity. Alternatively, derive the bound from ADR-0036's slot accounting and size the FIFO to it. Keep the hard failure with a line attached, and adjust R-0068-FIFO.

**C6. D1's central equivalence has no real test.**
- **The problem:** T6 compares `am_machine_line` with the two phases, but `am_machine_line` is defined as those two phases, so the test proves nothing.
- **Fix:** the golden runs have no script events, so D2 changes nothing on them. Require the three titles' AMBAR1 streams to be byte-identical to R0519's. That proves "exactly today's mask" for the line loop.

**C7. The refusal path is under-specified (D4).** The ADR must state:
- what `kbd_input_poll` does with bytes while a recovery waits for room:
  - stop reading, so the PL011 overruns and `g_uart0_rx_overruns` counts it; or
  - read and discard, with a counter;
- that the bridge drops its partial frame at resync;
- the port's free-space query;
- that a refused RESET (Ctrl-Amiga-Amiga) is lost, as a disclosed consequence.

**C8. Guards missing from the D8 sweep.** These checks will fail and are not listed:
- `check_input_integration.sh` check (3) matches the call-site text `ks_on_start, ks_field, ks_on_status`, which breaks once `guest_run_kickstart` gains `ks_line`;
- `check_kbd_reset.sh` check (117), `gov_prime` after `am_machine_reset` in `ks_field`, which now happens in the port's callback;
- `check_kbd_reset.sh` check (96), `last_frame` in the R0475 guard.

D5 must also say whether `last_frame` survives the watch. If it is assigned but never read, `-Werror` will flag it.

### NOTES

- **N1.** Say that `den_closed_overflow` is kept. `bus_den_open` still sets it, and frozen R0519 T6(d) reads it (`test_paula_output.c:471, 479`).
- **N2.** T2's "without dropping the entry" cannot be tested as written: the FIFO entry is not stored. Restate it as "the step fails at the refused push's clock; Denise and Paula still process the record."
- **N3.** Fact 7: a detach produces up to 129 events (no `clear_pointing`), not 130; a gap produces 131.
- **N4.** `refexport.c:308-339` includes the line call at 313; the F block is 317-339.
- **N5.** Decision 2 cites §28.3's minor-correction clause, but D1 changes `am_machine_step`'s contract, and Gate 0 scope item 1 already says "for every driver". Frame Decision 2 as confirming the scope as amended.
- **N6.** Declare the HAL boundary change under §6.3/§14.4, as ADR-0066 did for ADR-0044 D2.
- **N7.** State why the line watch lives in `am_machine.h`: it encapsulates `den_serial`, and reading that from the HAL would be leakage under §14.3.
- **N8.** The port's pop loop should take the element and advance the head before calling out, so a push from a wait hook cannot corrupt it. Today none of the port's callbacks print.
- **N9.** Specify the board's handling of a failing reset status from the port. `ks_field` is void, and today's board ignores the status. Should it halt, or continue so that `reset_asserted` clears?
- **N10.** Register hygiene:
  - the R-DN9 row and Gate 0 B1 still say "about 16 fields", not 13.1;
  - dispose of R-SK7's ADR-0068 share;
  - record R0520's added board work on R-DN6.
- **N11.** Gate 0 Q7 asked for "overflow as a status, never a drop". Say why a drop with recovery is chosen instead: the link has no flow control (contract §1).

### Questions answered directly

1. **D1:**
   - for the line loop, the move is exact: same step boundary, order and state, and the mask equals today's;
   - for direct steps between calls, the OR-accumulated mask is well defined, and the resets plus the key filter give today's merged set;
   - popping with no line attached breaks neither the digest list, nor Paula's cursor or slot reuse (guarded on `den_n`, not the FIFO), nor the deferred schedule;
   - no frozen check changes result: I checked R0518 T3–T6, R0519 T5, the T5 sub-case, T6(c)–(e) and T8, and R0518's `test_line_loop_serial`. This assumes N1 and C3.
2. **D2/D6:** the two-phase design keeps events at 0:0, at a field's line 0, disk events and REFUSED results on today's boundary. The loop exit and the `continue` break the claim (C1).
3. **D3/D4/D5:**
   - order, reach (once B2's wording is fixed), the watch and its rebase, and the board guarantees all hold: governor first, R0475's rewind, the disk swap after the reset, the write-through last;
   - the resync fails for refused BREAKs (B1);
   - its operational behaviour is unspecified (C7);
   - the capacity premise is wrong (B3).
4. **D7 and the register:** the deferrals are legitimate, owned and triggered. Nothing required by ratified text is dropped except the missing amendments (C4).
5. **Citations:** all checked. Two fail §6.4 (B2, B3), and one range is imprecise (N4).
6. **Missing pieces:** amendments (C4), guards (C8), tests (C1, C6, B1), and the board cost of C5.

## Gate 2 verdict, for Francesco's approval

**FAIL.** Re-attempt after revision 3 applies B1–B3. C1–C8 can be carried as conditions of that attempt. The two-phase architecture itself needs no rethink.

Files:
- `/home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md`
- `/home/francesco/projects/Aminds/src/hal/am_input_bridge.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
- `/home/francesco/projects/Aminds/tools/refexport/refexport.c`
- `/home/francesco/projects/Aminds/releases/R0463_SD_Storage_Path/docs/gate4_board/board_session.md`
- `/home/francesco/projects/Aminds/releases/R0518_Denise_Detached/specs/denise_process.md`
- `/home/francesco/projects/Aminds/releases/R0519_Paula_Output/specs/paula_output.md`
- `/home/francesco/projects/Aminds/releases/R0519_Paula_Output/tests/host/test_paula_output.c`

---

## Dispositions (applied in revision 3)

| # | disposition |
|---|---|
| B1 | **Accepted.** The recovery is the port's, computed from what it accepted: `down` and `refused_make` sets over the raw codes; a BREAK for a refused-MAKE key dropped; on a refusal the queue closes until the next boundary, which, after draining, applies a BREAK for every key in `down`, button and switch words 0, and a refused RESET; the bridge is unchanged (`am_input_bridge_resync` withdrawn); T5 refuses a held key's BREAK, a MAKE and a RESET |
| B2 | Accepted: the smoke stage restated — compiled into every non-profile image outside the `AMINDS_BRINGUP_STAGES` blocks, run in R-PO images, unreachable in the Kickstart image, its model unbound |
| B3 | Accepted: capacity derived from R0463's 0.81 s ADF load plus R0466's 0.53 s write-back, back to back in `ks_disk_swap` (1.34 s, 3,087 packets): 4,096 events; refusal possible only past 1.78 s of saturated input |
| C1 | Accepted: the exporter's loop text kept; the barriers of each advance at the next loop top after the events block, once per advance, and once after the loop; ERROR path; T8 extended |
| C2 | Accepted: all three line calls require the machine's attached line |
| C3 | Accepted: `am_line_attach` refused while any line holds the process-wide taps; T4 sequential; attach discards pending state by definition |
| C4 | Accepted: R0518 `denise_process.md` §2, §8, R0519 `paula_output.md`, ADR-0044 D2's annotation added; R0517 §2 restricted to its events clause |
| C5 | Accepted: with no line attached the bus retains no closed record (S and k from per-step counters), so a step-only driver cannot fail on the FIFO; the hard failure kept with a line attached; R-0068-FIFO restated |
| C6 | Accepted: Gate 4 requires each title's AMBAR1 byte-identical to R0519's; the tautological T6 replaced |
| C7 | Accepted: the decode keeps reading during a refusal; the bridge is unchanged; a refused RESET is remembered and applied at the recovery |
| C8 | Accepted: `check_input_integration.sh` (3), `check_kbd_reset.sh` (`gov_prime`, `last_frame`); the watch replaces `last_frame` |
| N1–N11 | Accepted: `den_closed_overflow` kept; T2 restated; 129/131; ranges corrected; Decision 2 reframed as confirming the amended scope; the HAL boundary change declared under §6.3/§14.4; the watch's placement reasoned; pop-then-call; the board halts on a failing reset; register hygiene (13 fields, R-SK7, R-DN6); why a recovered drop (no flow control, `uart0.c:160`) |
