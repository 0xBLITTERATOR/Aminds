# ADR-0068 revision 1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter
default), run blind on 2026-10-03 against the ADR at `e956ae5c`, the release
document, the Manifest, the ratified ADRs it amends and the code. Recorded
verbatim below, followed by the dispositions.

---

# ADR-0068 revision 1: blind Gate 2 Architecture Review, attempt 1

**Verdict (my recommendation; Francesco approves): FAIL.** There are three blocking findings, and each one can be fixed. The architecture is sound: running the merge in the step for every driver, hooking the line loop before the barriers, and sending input through a queue. What fails is the text. It claims two equivalences that do not hold as written: the frozen suites are not unchanged, and the exporter's event boundary moves. Four citations do not carry their claims.

- **Configured model:** Opus, from the subagent's frontmatter default. The Machine Timing design-phase override does not apply, because the active milestone is the Scanline Skeleton. No fallback was observed.
- **Method:** read-only. Every citation and claim was checked against the files at HEAD `e956ae5c`. The ADR file there matches the working tree.

## What is genuinely new

1. **The step changes.** `am_machine_step` gains Denise's line-boundary duties (wait, merge, row delivery). These were in `am_machine_line` only, so the step's contract now depends on whether a line closed inside it.
2. **A new hook.** The line loop gets a caller-supplied callback (`on_boundary`) that runs inside `am_machine_line` before the barriers.
3. **A new common HAL unit.** `am_input_port` has an event queue. It is the first deterministic event boundary between the host-facing halves and the models (ADR-0034 D2's "Deterministic Event Boundary", built for the first time).
4. **Changed board input timing.** Keys and pointer events now reach the models at line boundaries, after the field-closing tick and hook.

## Priority order (Manifest §7.3, v2.0)

- **Historical Fidelity:** improves. Board images get `CLXDAT` back and the §17.3 order is restored.
- **Architectural Correctness:** right in direction. The defects are below.
- **Performance:** negligible on the host. On the board it adds new per-line work (see N5).
- **Maintainability:** better. There is one merge site and one sequencing site for the models.
- **Scanline determinism (§4.4):** kept, provided B3 and C1 are fixed.

## Boundaries touched

- **§14.2 / §14.3:** respected. The hook is a function pointer, like `on_barrier`. `src/machine` gains no HAL include.
- **§14.4:** the HAL→model call becomes a queued event. This is the HAL boundary change ADR-0063 D1 (5) assigned to this ADR.
- **§15.6:** `pend[]` is now written only at boundaries, by both of its writers.
- **§16.2 / §16.3:** breached by D1's unspecified switch on whether a line is attached (C1).

## The six review questions

**Q1 (D1 equivalence for the line loop).**
- **Host schedule:** exactly equivalent. The serial-changing step is the last step of the call, so the counting of k, the wait, the merge and `am_bus_deliver_rows` run at the same instant (`am_machine.c:975-1017`).
- **Deferred schedule, line-loop drivers:** barrier hashes, rows, the sample sequence and per-call sample counts are identical. The interleaving changes: rows up to S+k−2 now come before the samples of S+k−1 and of the open prefix.
- **Edge cases:** reset-only records, k-line steps and a reset between calls are all equivalent. The post-filter mask is equivalent once N3's wording is fixed.
- **Consuming records with no line attached:** this touches neither the reset-only digest list, nor R-DN7's persistent list, nor Paula's cursor. The record pool's guards (`am_bus.c:1180-1205`) do not depend on the closed-record FIFO.
- **Frozen checks:** R0519's T5 sub-case changes result. See B1.

**Q2 (D2/D6, the hook).**
- **F lines:** preserved. Rows are delivered in the tick, samples by the step's end, and the tick, hook and events produce neither.
- **One hook call per `am_machine_line` call:** consistent with ADR-0063 D1's k barriers at one boundary, and with today's exporter.
- **E lines and the input predicate's boundary:** not preserved as specified. See B3.

**Q3 (D3–D5, order and board guarantees).**
- **Order:** tick, hook, events, then /KBRST reset machine-then-model. This is exactly §17.3 plus ADR-0063 D1 (5).
- **Board guarantees:** governor first, disk swap after the reset, and write-through last are preserved. One hole: the loop's serial baseline after a reset (C3).
- **Moving `am_pointing_post` / `am_kbd_post_reset` to the boundary:** faithful, and correctly framed as an amendment. One undisclosed consequence (C8).
- **Queue capacity:** the derivation and the "same class as a UART overrun" classification are unsound (C4).

**Q4 (deferrals).**
- **Legitimate, with owner and trigger:** R-0068-BOARD, disk I/O inline, the absent serial far end.
- **Not properly recorded:** the reset event in the script grammar has no register row. C-0068-RPO does not say it departs from ADR-0063 D1 (5).
- **Silently dropped:** ADR-0063 D5's hashing of "the host-facing halves' publications" (C7).

**Q5 (citations):** B2.

**Q6 (missing):** C5, C6, C9.

## Findings

### BLOCKING

**B1. D1 changes two frozen R0519 checks and silently amends ADR-0067 D3.**

The facts:
- Ratified ADR-0067 D3 (`0067-paula-output.md:237`): the deferred schedule "skips (i) and (ii), and Paula processes at `am_machine_line`'s boundary".
- D1 runs "Denise's wait … for every driver".
- On the deferred schedule `am_bus_den_wait` processes Paula's records and delivers their samples (`am_bus.c:1263-1280`, `bus_pa_through(…, 1)`), and it drains the pending record pool.

What breaks in R0519's frozen sub-case (machine D runs direct steps on the deferred schedule with no line attached):
- `test_paula_output.c:370`, "D delivered nothing during direct steps", **fails**: the waits deliver samples at every line close.
- `:380`, "direct steps past the pool's depth fail with AM_ERROR_CAPACITY", **fails**: the pool never fills.

D8's "R0518's and R0519's frozen suites unchanged" is therefore false. Manifest §36.2 forbids editing frozen acceptance tests and requires breaking a validated baseline to be documented.

**Fix:** decide one of two options and state it.
- (a) D1's step-end duties run on the host schedule only, and the deferred schedule keeps them at `am_machine_line`'s boundary. This says honestly that the deferred schedule is a line-loop instrument.
- (b) They run on both schedules. Then list ADR-0067 D3 in §Amends, move the deferred boundary's Paula sync to the step's end before the wait (which keeps today's interleaving), and replace the two checks with an R0520 replacement file (the ADR-0066 R-DN2 precedent).

**B2. Four citations do not carry their claims (§6.4).**
- **"ADR-0063 D2 (b)"** (Status line, and §Amends `:311`). The quoted text, "the HAL-side models' machine-facing steps … in the exporter's order", is in **D4 (b)** (`0063:130`). D2 (b) is the record's register-write clause. **Fix:** D4 (b).
- **"ADR-0066 D4 ('the merge … in `am_machine_line`')"** (§Amends `:299`). D4 never names `am_machine_line` (`0066:112`). It says the boundary "waits, before its first barrier" and "its first barrier merges". `am_machine_line` appears in D6 (`0066:135`). **Fix:** quote D4's real words and add D6.
- **"A field change always closes a line … (Gate 0 B4)"** (D5 `:170`). B4 is about the exporter's order and the barrier hash. The claim is true, but the sources are `am_timing.c:179-181` (the frame advances only at the line wrap) and `am_bus.c:102-107` (the record closes at `hpos` 0). **Fix:** cite those.
- **"a single step's line ends are bounded far below its 4,096 entries (ADR-0066 R-DN4 …)"** (D1 `:80-82`). R-DN4 gives a lower bound on the queue depth (≥ 577). ADR-0066 D2 says "at least 577–1,155 line ends in one step, **more under display and other DMA**" (`0066:92`). No upper bound exists in the record. R0518's R4 note repeats the mis-citation. A rough estimate goes past 4,096: a maximal nasty blit with six low-res planes and a Copper stream of MOVEs leaves about 40 blitter slots per display line. **Fix:** derive a worst-case bound, or withdraw "cannot fill", rely on the status error, and register the capacity like R-DN1.

**B3. D6, as written, moves script events off today's boundary, against ADR-0063 D1 and §17.8.**

D6 claims "The order and the boundary are today's, so every F line is unchanged". The text does not deliver it:
1. **The initial boundary.** Today events due at 0:0 are applied before the first `am_machine_line` (`refexport.c:301`). A hook that runs after the first call's steps applies them one line late, at a different vpos and cck in the E line.
2. **The predicate's field.** At a field-closing boundary the hook runs before `s->field++` (`refexport.c:336`). The predicate "unchanged" (`events.frame == s->field`) misses events due at (F+1, line 0) until the next call, again one line late. The E line would also print the old field, and would come before the F line it follows today.
3. **Applied / REFUSED.** `am_kbd_post_event` returns false on type-ahead overflow (`am_kbd_model.c:383-392`), and the E line prints that. The port's `am_input_port_boundary(port, field_closed, field_us)` returns no per-event result.
4. **Disk events.** Script `disk insert` / `disk eject` are not queue kinds (KEY / RESET / POINTING). Where they run, relative to queued keys, is unspecified.

Gate 4 cannot catch any of this: the golden manifests have no E lines (`grep -c '^E ' golden/*/manifest.txt` gives 0 for all three).

**Fix:** specify all four. The simplest route is N4's two-phase call, which keeps the exporter's loop literally as today. Add C9's test.

### CONDITIONS

**C1. How the step knows a line is attached.**
- The only attachment state is the process-wide `g_line_attached` (`am_machine.c:856`). Using it to switch `am_machine_step`'s consumption is hidden coupling (§16.3), and wrong for two machines in one process (T4 runs two).
- **Fix:** make attachment per machine and explicit.
- Specify that with no line attached the step pops **every** closed record, reset-only ones included. "Consumes the records it merged" leaves reset-only records behind.
- Specify the mask with a line attached and direct steps in between: OR-accumulate it until a barrier hashes it, or justify "replaced".
- Specify what `am_line_attach` does to a pending mask and digest list.

**C2. "Never a dropped record" is false as a mechanism.**
- `bus_den_closed_push` drops the entry and only sets the flag (`am_bus.c:1161`). Returning `AM_ERROR_CAPACITY` afterwards still loses it.
- **Fix:** refuse the push without dropping and fail the clock, the R-DN1 pattern (`den_record_overflow`). Or reword to "reported, never silent", together with B2's bound.

**C3. The board loop's serial baseline after a reset.**
- A /KBRST reset inside `on_field` changes `den_serial` (`am_bus.c:1309-1327`).
- If the guest loop's remembered serial is not re-read after `on_field` / `on_line`, the next step that closes no line still looks changed. That fires a spurious mid-line boundary, which pops queued events mid-line.
- **Fix:** re-read the baseline after the callbacks (R0475's `last_frame` rebasing is the precedent), extend D8 check (3), and add a host test.

**C4. Queue capacity and the refusal rule.**
- One packet can produce up to 131 events: a SEQ gap or detach runs `release_all` (up to 128 BREAKs, `am_input_bridge.c:65-75`) plus `clear_pointing` (2, `:52-56`). The rule "1 event = 1 packet" does not hold.
- 0.44 s of a saturated link is less than R0466's measured 0.53 s whole-image stop (`R0466_SD_Write_Speed.md:121`) and the declared ≤ 5 s bound (`sd_storage_path.md:1195`).
- A refused BREAK leaves no SEQ gap, so nothing recovers it, and the key or button stays stuck. That is **not** the same class as a UART overrun, which self-heals through `release_all`.
- **Fix:** derive the capacity from the stop bound and the worst burst. Make refusal recoverable, for example by having the bridge treat a refusal as a gap and replay `release_all` / `clear_pointing` once space returns. Reclassify C-0068-Q.

**C5. Sweep items missing from D8.**
- `tests/check_pointing_integration.sh:95-117` is a fourth order guard. It pins tick then field hook in `ks_field`, and `am_pointing_post(g_pointing, ev)` in the sink.
- `tests/check_denise_process_structure.sh:215, 226` (check 14) pins the merge's site as `am_machine_line`.
- The R0422 bring-up smoke stage calls `am_kbd_post_event` and `am_kbd_post_reset` (`main.c:2530, 2538`). That breaks D3's "from nowhere else in src/hal" and D8 check (1). Exempt it by name or convert it.
- The contract comments in `am_machine.h` for the step and for `am_line_t`, where the merge is described as "EMPTY", need updating.
- The B1 replacement file.

**C6. Amendments missing from §Amends.**
- ADR-0067 D3 (B1).
- ADR-0066 D3: "at every barrier the bus delivers" becomes every boundary.
- ADR-0066 D6: its sentence placing the merge at `am_machine_line`'s boundary.
- ADR-0063 D1 (1): "merges and hashes applied in line order". D2 puts every HAL step before the first of the k barriers; state this as a clarification, as ADR-0066 did for Denise.
- ADR-0063 D5: the board hash, deferred.
- ADR-0063 D1 (5): the departure behind C-0068-RPO.
- **Back to Gate 0:** the R0520 Release Document's scope item 1 ("R0520 puts the board on `am_machine_line`") and the state file's rows R0520 and R-DN9 (owner text "the board on `am_machine_line`") contradict D1, D5 and the ADR's own rejected alternative. Under §11.1 the Release Document must be amended.

**C7. Hashing the publications.**
- ADR-0063 D5 puts "the host-facing halves' publications" in the barrier hash.
- R0518 and R0519 each hashed their own publication in their own release.
- R-SK10's row covers D2 (e)'s state, not D5's publications.
- **Fix:** either hash the popped-event digest at the first barrier now (the record is already defined in D4), or amend R-SK10's row with owner and trigger.

**C8. Gate 0 questions and consequences left open.**
- Q3, the field-closing test, is not disposed of. The board keys on `timing.frame`. The exporter keys on `on_frame`, which the `units > 0` guard suppresses (`am_bus.c:1334-1339`). State the difference and defer it to ADR-0069 / R-SK7 by name.
- Q11, the reset event in the script grammar, needs a register row.
- Disclose a consequence: pointer events popped at a field-closing boundary now reach the **next** field's hook. This reverses R0471's rationale ("after the poll that may have delivered its packets in this very field"). It is faithful to §17.3.
- Make `on_boundary` return a status, so that a failing `am_machine_reset` propagates. Name the calls that are forbidden inside the hook, as ADR-0067 did for `on_sample`.

**C9. Tests.**
- Add a D6 regression: the new-machine exporter against the Reference exporter on one script with an event at 0:0, an event at a field's line 0, a SKIPPED-late, a disk insert and a type-ahead overflow. E lines and F lines must be identical.
- Add a test of the board loop's boundary detection, including a reset inside `on_field` (C3).

### NOTES

- **N1.** "Fills after about sixteen fields": 4,095 usable entries ÷ 312.5 lines ≈ 13.1 fields.
- **N2.** "Amended where their assertions live (Manifest §36.2)": §36.2 carries only the frozen half. The rule itself is ADR-0066 R-DN2 and `CLAUDE.md`.
- **N3.** The mask is hashed by "the first barrier of the **next** `am_machine_line` call". For the line loop it is the first barrier of the call whose last step merged.
- **N4.** An alternative not considered: a two-phase line call (advance to the boundary, then the barriers). The exporter's F, field++, tick, hook and events would stay literally in today's code between the two. That resolves B3 by construction, with no callback re-entrancy.
- **N5.** The cost statement leaves out the board's new per-line work under D1 (merge, FIFO pop). Relevant while R-DN6 has fired.
- **N6.** D3 says "five model entry points", but step 3 also calls `am_kbd_reset_asserted` and `am_kbd_model_reset`. D8 check (1)'s "`am_machine_reset` for /KBRST" needs a mechanical definition, since setup resets exist in `guest.c` and `refexport.c:267`.
- **N7.** §Register should dispose of R-DN4's R0520 sentence and of R-SK13's R0520 half.
- **N8.** Add a decisions-for-Francesco section: ratify D1–D8 with the Amends; the R-DN9 fold, explicitly under §28.3 (as ADR-0067 Decision (2) did); and C-0068-Q.
- **N9.** For Gate 3 I recommend `gate-new-mechanism-implementation` (Opus): D1 changes `am_machine_step`'s contract.

## Gate 2 verdict, a recommendation for Francesco's approval

**FAIL.** Before attempt 2:
- Resolve B1 by deciding between options (a) and (b).
- Repair the four citations in B2.
- Specify D6's boundary exactly (B3), or adopt N4.

All nine conditions (C1–C9) should go into the same revision. Nothing found needs a change of architecture, so attempt 2 should be able to reach PASS WITH CONDITIONS or better.

Files referenced:
- /home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md
- /home/francesco/projects/Aminds/src/machine/am_machine.c
- /home/francesco/projects/Aminds/src/machine/am_bus.c
- /home/francesco/projects/Aminds/tools/refexport/refexport.c
- /home/francesco/projects/Aminds/releases/R0519_Paula_Output/tests/host/test_paula_output.c
- /home/francesco/projects/Aminds/tests/check_pointing_integration.sh
- /home/francesco/projects/Aminds/tests/check_denise_process_structure.sh
- /home/francesco/projects/Aminds/src/hal/am_input_bridge.c
- /home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/R0520_HAL_Models_Barrier.md

---

## Dispositions (applied in revision 2)

| # | disposition |
|---|---|
| B1 | **Accepted, option (a)**: D1's step-end duties run on the host schedule only; the deferred schedule (a line-loop instrument) keeps its boundary in `am_machine_line_advance`; R0519's frozen sub-case unchanged; ADR-0067 D3's deferred clause listed in §Amends as a renaming only |
| B2 | Accepted: ADR-0063 **D4 (b)**; ADR-0066 D4 quoted in its own words, D6 added; the frame/line claim cited to `am_timing.c:179-181` and `am_bus.c:102-107`; "cannot fill" withdrawn — no upper bound on a step's line ends exists (ADR-0066 D2), the capacity registered as R-0068-FIFO |
| B3 | Accepted, by N4: the line call in two phases (`am_machine_line_advance`, `am_machine_line_barriers`); the exporter's F line, field++, tick, hook and events stay its own code between them; the start's events evaluated once before the loop; the exporter does not use the port (disk events and per-event results kept); T8 compares E and F lines against the Reference exporter on a script |
| C1 | Accepted: attachment per machine; with no line the step pops every closed record, reset-only included; the mask OR-accumulated until a barrier, cleared by resets; `am_line_attach` clears mask and digest list |
| C2 | Accepted: the push is refused and the step fails (`den_record_overflow`), never a dropped entry |
| C3 | Accepted: `am_line_watch_t` with a rebase after the callbacks; D8 check (3), T7 |
| C4 | Accepted: capacity 2,048 derived from R0466's 0.53 s stop and the 131-event burst; a refusal is a link gap — `am_input_bridge_resync` (release_all + clear_pointing) before further decode; C-0068-Q reclassified |
| C5 | Accepted: `check_pointing_integration.sh`, `check_denise_process_structure.sh` (14), the bring-up stage named as the exception, `am_machine.h` comments; no frozen replacement file is needed under option (a) |
| C6 | Accepted: ADR-0067 D3, ADR-0066 D3 and D6, ADR-0063 D1 (1), D5 and D1 (5)'s departure added; the release document's scope item 1 and the state rows corrected (they said "the board on `am_machine_line`") |
| C7 | Accepted: R-SK10 amended to carry D5's publications, owner R0521 |
| C8 | Accepted: question 3 disposed to R-SK7 with the `units > 0` case stated; R-0068-GRAMMAR; the pointer-event consequence disclosed; the port returns a status; forbidden calls named. The hook no longer exists (B3) |
| C9 | Accepted: T7, T8, T9 |
| N1–N9 | Accepted: thirteen fields; R-DN2's rule cited for the live half; the mask's barrier restated; N4 adopted; board cost stated; the six entry points and the /KBRST reset defined mechanically; R-DN4 and R-SK13 disposed; Decisions for Francesco added (ratification, §28.3 for R-DN9 for every driver); Gate 3 escalated |
