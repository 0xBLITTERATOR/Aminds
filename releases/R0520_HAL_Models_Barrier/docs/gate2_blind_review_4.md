# ADR-0068 revision 4 — blind Gate 2, attempt 4

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter
default), run blind on 2026-10-03 against the ADR at `ef1f2219`; findings
formed before reading attempts 1–3. Recorded verbatim below, followed by the
dispositions.

---

# ADR-0068 revision 4: blind Gate 2 Architecture Review (attempt 4)

**Model:** Opus 5.5, the frontmatter default. The Machine Timing design-phase override closed on 2026-08-24, so it does not apply. No fallback occurred.
**Basis:** read-only review of `main` at `ef1f2219`. I formed my findings before opening attempts 1–3. Overlap with them is noted at the end.

**Recommendation for Francesco: PASS WITH CONDITIONS (C1–C7). There are no BLOCKING findings.**
- **The design holds.** D1, D2 and D6 are exactly equivalent for the line loop. The recovery in D4 is correct in every interleaving I traced, apart from the limit it already declares (R-0068-TA).
- **What remains** is incomplete specification in four places (C2–C5), overstated bounds in the capacity paragraph (C1), three textual inaccuracies (C6) and a lost review record (C7).

---

## 1. What is genuinely new

1. **`am_machine_step`'s contract changes.** On the host schedule, the step that closes a line now does the boundary's machine-side work (wait, merge, row delivery). Closed records are kept only while a line is attached.
2. **The line call splits into two public phases.** Attachment becomes per machine, the post-filter mask is OR-accumulated, and a second attach is refused.
3. **A HAL boundary change (§6.3, §14.4).** The HAL→model call becomes a queued event, the port applies §17.3's order, and a full queue triggers a refusal-and-recovery protocol.
4. **The board gets a boundary for the first time** (the line watch, `on_boundary`).

## 2. Priority order (§7.3, with scanline determinism above it)

- **Determinism:** preserved on the host. The board's live input is recorded and replayed in R0521 (R-0068-BOARD).
- **Historical Fidelity:** improved. CLXDAT is restored on the board (R-DN9). Input lands in §17.3's order, which is the change ADR-0063 D1 (5) already ratified.
- **Architectural Correctness:** improved. There is one merge site on the host schedule, and ADR-0034 D2's invariant now holds on the board.
- **Performance:**
  - host: one compare and two counter stores per step;
  - board: a merge and a port call per line, while R-DN6 has fired (see N5).
- **Maintainability:** §17.3's order now has two implementations, the port and the exporter. D8 checks (4) and (5) pin both.

## 3. Boundaries touched

- **§14.2:** the watch lives in `am_machine.h`, which is justified (quoted correctly, Manifest:1632).
- **§14.3:** holds. The decode touches no machine state.
- **§14.4 / §6.3:** the HAL boundary change is declared.
- **§15.6:** three new pieces of state have no workable owner as written (C2).
- **§16.2:** the port is host-testable.
- **§16.3:** the process-wide taps stay (R-SK12). They sit beside a per-machine flag, so a memset leaves the process wedged (N4).

## 4. Is a new ADR needed?

ADR-0068 is that ADR, and no further one is required. Its §Amends list is missing ADR-0067 D4 and the R0519 spec clause on the persistent list (C3), and R0517 §5 (N6). I agree that Gate 3 should run escalated.

---

## Findings

### CONDITIONS

**C1. The capacity paragraph overstates its bounds** (D4 at ADR:244-259; Consequences at :577; Decision 1(a) at :650-651).
- **The DETACH burst is left out.** The paragraph says "Events are packets plus at most 130 per SEQ gap". But fact 7 itself, and `am_input_bridge.c:119-125`, show that a DETACH adds up to 128 BREAKs with no gap. A run of MAKEs followed by a DETACH approaches two events per packet. So "only past about 1.78 s" is the packet-only figure, not a bound.
- **The write-through's "assumed upper bound" has the wrong ground.** Cost scales with device writes, one per contiguous run (R0482:11-16). R0466's 0.53 s was 15 coalesced runs. The right ground is that `ks_field` runs `ks_write_through` last on every field (`main.c:2482`), so at a swap only the ejected track and any failed-span retries remain.
- **"The declared stop bound is 5 s" is a per-operation bound** (R0466 write-back, R0463 load). The swap's single stop carries both operations.
- **Fix:** state events ≤ packets + 128 per DETACH (keys the bridge holds) + 130 per gap; call 1.78 s the packet-only figure in all three places; replace the write-through's ground as above.

**C2. Two pieces of new state cannot work where D1 places them (§15.6).**
- **The attach flag:** the push decision is the bus's own code (`bus_den_hand_over`, `am_bus.c:1211-1213`). The bus cannot read a flag that D1 places in `am_machine_t`.
- **The accumulated mask:** it lives in `am_machine_t`, but D1 says it is cleared "with CLXDAT (`am_chipset_reset`)". The `RESET` instruction reaches `am_chipset_reset` from inside the CPU step, with no access to `am_machine_t`.
- **Fix:** name the owners. For example:
  - mirror the push gate into `am_bus_t`;
  - keep the mask beside `clxdat` in `am_chipset_t`, zeroed in `am_chipset_reset`. Then name the knock-on effects: check (13) and (14), and the `offsetof` assertions at `main.c:226` and `:237`.
  - Alternatively, clear the mask at barrier time by comparing `den_last_reset_key`.

**C3. The FIFO across a detach and a re-attach is unspecified.**
- **The gap:** `am_line_attach` discards the mask and the digest list, but nothing is said about records still in the FIFO. Records can be left there by a detach between the two phases, or by a CAPACITY return (R0519 T6(c) leaves ≥2). The next attachment's barriers would then hash them, which contradicts D1's own invariant (ADR:110-114).
- **Missing amendments:** the attach discard and the non-retention without a line amend ADR-0067 D4 ("persists across `am_machine_line` calls until the first barrier whose serial is greater") and R0519 `paula_output.md:46-55` (the persistent list). Neither is in §Amends.
- **Fix:** attach empties the FIFO. This is safe for T6(c), which checks the count before it detaches. Add both clauses to §Amends and extend T10.

**C4. D3's failure path contradicts itself** (ADR:179-189).
- **The contradiction:** step 3 calls `on_machine_reset` (`gov_prime`) after `am_machine_reset`. The ADR then says `ks_field` halts "without `gov_prime`". `ks_field` cannot undo a callback the port has already made, so this only works if the port skips `on_machine_reset` when the reset fails.
- **The halt has no mechanism.** "Stops" for a `void` callback needs one.
- **Fix:**
  - state that the port skips the callback on failure;
  - name the halt mechanism. Preferably, set a flag that the guest loop checks after `on_field`, so the halt reuses the existing path: `return 2` (`guest.c:830-841`), then `main.c`'s halting line and the `wfe` loop (`main.c:3413-3420`);
  - add a host test.

**C5. D6's moved attach leaks the taps on its error paths.**
- **The leak:** moving the attach before the reset puts three early returns after it: `refexport.c:267` (reset fails) and `:268` (the ADF read or insert fails).
- **Why it wedges the process:**
  - D1 refuses any attach while the taps are held;
  - detach is keyed on the machine's record, which `rx_run`'s `memset` wipes (`:247`);
  - so after one such return, no later `rx_run` in the same process can ever attach. `test_line_loop_serial` T5 calls `rx_run` twice in one process.
- **Fix:** detach on those returns, and say so in D6.

**C6. Three textual inaccuracies to fix before ratification.**
- **(a) The smoke stage's reach** (ADR:203-205). The stage's functions (`main.c:2512-2539`) and the stage itself (`:3950-3987`) sit outside every `AM_ENGINE_PROFILE` guard. The profile block (`:3719-3949`) has no `return`. So the stage is compiled into **every** image, and in the profile image it runs after the profile. "Compiled into every non-profile image" is wrong. The exemption still holds, because the model is unbound.
- **(b) The ADR-0066 D4 quotation** (ADR:581-583) is not verbatim. The source (`0066:112`) reads "**A boundary that closes serials S..S+k−1 waits, before its first barrier**".
- **(c) D2's "behaves exactly as today for every caller that attached its line"** (ADR:149-151) over-claims. A caller that steps across a line end between calls now gets CLXDAT at that step, which is exactly T9's point. The hashed mask comes out the same, but the register's timing does not. Qualify the sentence.

**C7. The record of attempt 3 is missing.**
- `docs/gate2_blind_review_3.md:10` contains the literal text `(.*)` where the review should be, under "Recorded verbatim below".
- Attempt 3's findings are therefore not on record, and its dispositions cannot be audited against them.
- **Fix:** restore the text from the session, or disclose the loss in the file and in the state row, before ratification.

### NOTES

- **N1. Gate 4's AMBAR1 identity rests on an unstated ground** (ADR:497-501). The keyboard tick and the pointing hook run on every field in the golden runs too. Identity holds only because:
  - `line_barrier` hashes no CIA, JOYxDAT, pin or model state (`am_machine.c:938-941`);
  - INTREQ latches CIA-A's line only at the next chipset tick (`am_chipset.c:7953-7957`).
  State this. When R0521 extends the hash, it stops holding.
- **N2. Lines closed by `am_bus_elapse` outside a step get no boundary.** This covers the harnesses `test_sprite_dma`, `test_ports`, `test_machine_cia` and `test_serial_uart`, R0518's `denise_scenario` `elapse_to`, and `main.c:2946` and `:3136`. Their counters are discarded at the next step's start, and their bits merge late through the fold (`am_denise.c:2203-2215`). Name the exception in D1. Nothing frozen is affected.
- **N3. A refused keyboard STATUS is unspecified.** By my trace it is harmless: dropping a BREAK for a key in `refused_make` never touches a key the guest holds. The ATTACHED clear is redundant, since an accepted MAKE already clears the bit. Its stated reason, "no BREAK can follow", is imprecise: the bridge emits every BREAK packet whatever its held set says (`am_input_bridge.c:109-111`). State that the bookkeeping applies at push whether the event is accepted or refused, and that a refused STATUS is dropped (the model ignores it, `am_kbd_model.c:371-379`).
- **N4. A memset while a line is attached wedges the process.** Detach refuses, and the owner pointer stays set. Consider letting detach match the owner pointer alone.
- **N5. The board's cost is not a Gate 4 item.** R-DN6 has fired without attribution. Have Gate 4 deliver an r0520 bench image, so that Francesco's one sitting can read `ratio` against `r0519-bench`.
- **N6.** R0517 `line_loop.md` §5 ("drives the machine by `am_machine_line`", `:85-86`) is missing from §Amends.
- **N7. Tests to add:**
  - a push from inside a port callback during recovery re-arms it;
  - a refused DEV_STATUS is applied at the recovery;
  - a refused RESET recovered at a field-closing boundary is taken at that same boundary;
  - a k-line step across the wrap gives exactly one `on_field`;
  - C3's re-attach;
  - C4's failure path.
- **N8.** The cost line leaves out the two per-step counter stores. They are trivial.

---

## Questions answered directly

1. **D1:**
   - For the line-loop driver it is exact: same step, same order, same state. Today's FIFO-based S and k equal the per-step counters, because only the last step closes lines.
   - The earlier attach in the exporter is exact. The reset writes no storage, no medium is in the drive before it, `line_index` is never hashed, and the "writes" footer is unchanged.
   - The counters survive a nested reset correctly. Their S+k−2 arithmetic over a reset-only gap gives today's result.
   - It is well defined for step-only drivers, subject to C2 and N2.
   - No frozen check in R0518 or R0519 changes result. I traced T3–T7, T5's sub-case, T6(c)–(e), T8 and `test_line_loop_serial`. The pre-attach reset record is dropped equally in every run each test compares.
2. **D2/D6:**
   - Every F and E line, their order and their counts are kept: the events block, the SKIPPED `continue`, the loop exit, and the guarded trailing call.
   - AMBAR1 should be byte-identical to R0519's, for the reasons in N1. The error paths need C5.
3. **D3/D4/D5:**
   - The order is §17.3's.
   - Reach holds, once C6(a) corrects the wording.
   - The recovery is correct for `down`, `refused_make`, `reset_pending`, `dev_pending`, refusals during the recovery, and the declared type-ahead limit. Refused STATUS is N3.
   - The capacity statement is C1.
   - The watch and its rebase are sound.
   - The halt is C4.
   - The board guarantees hold: governor first, R0475's baselines, the disk swap after the reset, the write-through last.
4. **Register:** every row has an owner, a trigger and an explanation. Nothing required by ratified text is dropped, apart from the amendments in C3 and N6.
5. **Citations:** I checked all of them against their sources. All carry their claims, except the non-verbatim quotation (C6(b)) and the factual statements in C6(a) and C1.
6. **Missing pieces:** amendments (C3, N6), tests (N7), and the board's cost (N5).

## Overlap with attempts 1–3

- **Extends earlier findings:**
  - C1 extends attempt 2's N3 and attempt 3's C3: the DETACH burst was flagged but never carried into the capacity figure.
  - C2 extends attempt 1's C1.
  - C4: attempt 3's C4 disposition cannot be implemented as written.
  - C6(a) inherits the inaccurate wording of attempt 2's own B2.
  - C6(b): attempt 3's N2 disposition was only partly applied.
- **New:** C3, C5 (a consequence of attempt 3's B1 fix) and C7.
- **Verified as applied:** attempt 1's B1–B3 and C2–C3; attempt 2's B1–B3 and C1–C3, C5, C6, C8; attempt 3's B1, B2, C1, C2, C6 and C8.

## Gate 2 verdict, for Francesco's approval

**PASS WITH CONDITIONS.** C1–C7 should be applied in revision 5 before ratification and Gate 3. None of them needs the design to change.

Files:
- `/home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md`
- `/home/francesco/projects/Aminds/src/machine/am_machine.c`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`
- `/home/francesco/projects/Aminds/src/hal/am_input_bridge.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
- `/home/francesco/projects/Aminds/tools/refexport/refexport.c`
- `/home/francesco/projects/Aminds/docs/adr/0067-paula-output.md`
- `/home/francesco/projects/Aminds/releases/R0519_Paula_Output/specs/paula_output.md`
- `/home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/docs/gate2_blind_review_3.md`

---

## Dispositions (applied in revision 5)

| # | disposition |
|---|---|
| C1 | Accepted: events ≤ packets + 128 per DETACH + 130 per gap (3,345 with one of each); 1.78 s called the packet-only figure in D4, Consequences and Decision 1(a); the write-through's ground is `ks_field`'s per-field write-through (`main.c:2482`), 0.53 s kept as a conservative ceiling; the 5 s bound stated as per operation |
| C2 | Accepted: the attach state mirrored into `am_bus_t` (`den_retain`) for the bus's push decision; the accumulated mask (`clx_merged`) in `am_chipset_t` beside `clxdat`, zeroed by `am_chipset_reset`, placed after the disk block; checks (13)/(14) amended |
| C3 | Accepted: `am_line_attach` empties the FIFO; ADR-0067 D4 and R0519 `paula_output.md:46-55` added to §Amends; T10 extended |
| C4 | Accepted: the port skips `on_machine_reset` when the reset fails; `ks_field` calls `guest_request_halt()`, the Kickstart loop returns 2 through the existing path to `main.c`'s halt; T13 and check (7) |
| C5 | Accepted: the exporter's early returns after the attach detach first |
| C6 | Accepted: (a) the smoke stage compiled into every image, its runs per image stated; (b) ADR-0066 D4 quoted verbatim; (c) D2's sentence qualified for callers that step between line calls |
| C7 | Accepted: attempt 3's review text restored from the session into `gate2_blind_review_3.md`, the defect disclosed in that file's header |
| N1–N8 | Accepted: the AMBAR1 identity's ground stated (no CIA/pin/model state hashed; INTREQ latches at the next tick); `am_bus_elapse` named as the exception; refused STATUS and the push-time bookkeeping stated; detach matches the taps' owner; an `r0520` bench image at Gate 4; R0517 §5 amended; T11–T13 added; the counter stores in the cost line |
