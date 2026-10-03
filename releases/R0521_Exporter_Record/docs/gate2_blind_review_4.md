# ADR-0069 revision 4 — blind Gate 2, attempt 4

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `8e55740e`; findings formed before reading attempts 1–3. Recorded verbatim below, followed by the dispositions.

---

# ADR-0069 revision 4: blind Gate 2 Architecture Review, attempt 4

**Recommendation: FAIL.** One BLOCKING finding, a one-paragraph text fix. Seven conditions and eighteen notes. The design itself holds up:

- D1–D10 are consistent with ADR-0061, 0063, 0066 and 0068 as amended.
- Group 0's continuity checks out against the code.
- Nothing sends the release back to Gate 0.

The verdict is a recommendation; approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (claude-opus-5-5). The Machine Timing override does not apply, because that phase closed on 2026-08-24. No fallback was observed. I edited nothing.

**Method.** I formed every finding before opening attempts 1–3. Each was checked against the source itself, at HEAD `8e55740e`, plus the Frozen Reference commit `8aa205e5` (tag `frozen-reference`) and R0518's freeze commit `cc18e5df`.

## What is genuinely new
1. A field counter the bus owns, `fields_closed`. The watch's FIELD flag and the exporter's tick key on it.
2. Data fields the driver writes into `am_line_t` (`model_hash`, `pub_digest`, `pub_count`), which the machine hashes.
3. New hashed state on the drive: `medium_id`, and a per-word track-write tap at `am_drive.c:525`.
4. The hash becomes an 8-group chain whose group 0 is exactly R0520's hash, with a structure check on coverage.
5. AMBAR2, plus group-level diagnosis and projection in `oracle barriers`.
6. /KBRST and three new script events in **both** exporter builds.

## §7.3 and the boundaries
- **Historical Fidelity.** No machine behaviour changes. The board's field tick moves only in case (a), which no title exercises. Scanline determinism, the constraint above the order, gets stronger.
- **Architectural Correctness.** Sound, except B1, C2 and C3.
- **Performance.** About +6 %, with a +10 % threshold and a declared fallback. The board-cost statement is incomplete (C7).
- **§14.2 and §14.3.**
  - The watch keeps `bus` internals out of the HAL.
  - How a driver obtains `medium_id` is not stated (C4).
- **§14.4 and §6.3.** The watch's FIELD meaning is a HAL-facing contract. It changes through the ADR-0068 D5 amendment.
- **§15.6.** `fields_closed` has one writer. `medium_id` is owned by the drive. `pub_*` follows the write stream's pattern.
- **§16.2 and §16.3.** No callback into the driver. The new track tap is unspecified (N4).
- **§7.5.** An ADR is required, and this is it.

I checked D2's coverage member by member: `am_bus_t` (all members, including R0520's), `am_chipset_t` (`den_rec` is its only pointer), `am_drive_t`, `am_cpu_t`, `am_timing_t`, `am_memory_t`, `am_machine_t` and both models. Every member is either hashed or excluded by name.

## Findings

### B1 — BLOCKING: the Consequences state a false history, and the citation says the opposite (§6.4)
**What the ADR says** (`0069:412-415`): "the Frozen Reference's board image took it inside `on_frame`, mid-step (ADR-0066 R-DN8's history), a difference of place, not of order."

**What the sources say:**
- **The Frozen Reference's code.**
  - At `8aa205e5`, /KBRST is taken in `ks_field` (`src/hal/rpi4/main.c:2229-2261`).
  - `ks_field` is called from the guest loop **after** a step, when `timing.frame` changed (`guest.c:850-854`). That file's own comment reads "on_field is where a /KBRST reset is taken (main.c's ks_field)".
- **R-DN8's history** says the opposite of the ADR's claim:
  - ADR-0068 fact 5 (`0068:43-45`): "taken in `ks_field`, between steps … **not** 'inside `on_frame`, mid-step' as ADR-0066 D1 says (register R-DN8)".
  - R-DN8 was then closed with that premise restated (`0068:646-648`, `:726-727`).
- **"Not of order" is also wrong.** The Reference board polled, and so applied events, **before** the tick and hook (`0068:29-37`, fact 3). The exporter applies events after them.

**Origin.** Attempt 3's N11, whose disposition was applied verbatim.

**Fix.** Replace the sentence with:

> "The Frozen Reference's board image took /KBRST in `ks_field`, between steps, at the step boundary after the step whose `timing.frame` changed (`8aa205e5` `main.c:2261`, `guest.c:850-854`; ADR-0068 fact 5, R-DN8). Its live events reached the models before the tick. The exporters take /KBRST at the field-closing step boundary after the tick, the hook and that boundary's events. The place is the same except in case (a); the reset comes last in both."

### C1 — D9 reverses a ratified decision and touches "the instrument" without stating its position under §2.3.1 and §2.3.2
- **The facts.** D9 changes `refexport.c` as built against `aminds_reference`:
  - the production Reference build (`CMakeLists.txt:2122-2126`);
  - the four `RX_FAULT` builds (`:2204-2209`), which the Oracle's broken-build validation uses.
- **The ratified text it reverses.** ADR-0068 D6 says "The Reference build is unchanged" (`0068:431`).
- **The tension.** D10 calls the exporter "the instrument" under §2.3.1. §2.3.1 says that instrument "is touched only … to correct a behaviour shown wrong against the Authorized Technical Ground Truth — never to follow the new machine".
- **Fix:**
  - State the position explicitly. §2.3.2 defines the Frozen Reference as the copy of the machine tree and its headers; `reference/` holds no `tools/`. The exporter is therefore shared tooling, and D9 is not a Reference-correcting release. The golden reproduction is the guard.
  - Add the alternative "/KBRST in the new build only" to §Alternatives, with its rejection reason: the Reference-vs-new comparison needs the Reference exporter to take /KBRST too.
  - Add the `RX_FAULT` builds and the Oracle broken-build tests to D10's "unchanged in result" set.
  - Make the change a named decision for Francesco (C5).

### C2 — Two orders in the exporter loop are unspecified
- **Where `model_hash` falls relative to /KBRST.**
  - D5 sets `model_hash` "before each barriers call" (`0069:205-206`). D9 takes /KBRST "immediately before the barriers call" (`:301-305`).
  - `am_kbd_model_reset` clears the model with `memset` (`am_kbd_model.c:335`), so the order changes group 7. It must also be the same in R0522's board path.
  - **Fix:** the order is events → SKIPPED-late → /KBRST → `model_hash` → barriers. Pin it in D10's check, and state it as the order R0522 must follow.
- **D5's write discipline contradicts itself.**
  - It says the driver writes the fields "between `am_machine_line_advance` and `am_machine_line_barriers`" (`:164-166`). But events applied before the first advance are folded too (`:201-202`).
  - **Fix:** "outside both phases' calls, never during them".

### C3 — Not every new `am_line_t` field has a defined value at attach
- What exists today:
  - attach initialises only `pub_digest` and `pub_count` (`0069:173-174`);
  - D10 tests `pub_digest`, `pub_count` and `group_hash` (`:341-342`).
- What has no defined value:
  - the track-write stream and its own counter (D3, `:136-144`);
  - `model_hash`.
- Every frozen test happens to `memset` its line, so nothing breaks today, but the contract is incomplete.
- **Fix:** attach initialises the track stream to the offset basis and its counter to 0. Either attach also initialises `model_hash` to a stated empty value, or the ADR states that the driver owns it and gives the empty value for a driver without models. Extend D10's test to cover all of these.

### C4 — How a driver reads `medium_id` is undefined (§14.2)
- D5 records an insert by `medium_id` (`:196-198`), and D8 logs it (`:287-288`). Neither says how the driver obtains it.
- R0522's board path is HAL code. ADR-0068 D5 put the watch in `am_machine.h` precisely so the HAL does not read machine internals (`0068:350-356`).
- **Fix:** an accessor in `am_machine.h`, or the value returned by `am_machine_disk_insert`. The exporter should use it too.

### C5 — "Decisions for Francesco" names one choice (`0069:469-472`); four more are his
- (a) C1's change to the Reference build, which reverses ADR-0068 D6.
- (b) Fallback (2) (`:355-357`): it changes the hash function of groups 1–7, recorded as a deviation but without returning to him.
- (c) R-0069-M2 left uncorrected. Including it as a minor correction needs his explicit approval under §28.3 (attempt 3, C3's first option).
- (d) The §36.2 baseline break: every barrier hash changes, with group 0 as the migration path.

Each should carry its explanation when handed to him.

### C6 — The citation for the AMBAR stamp is imprecise (§6.4)
- The ADR says "as written since R0518 (ADR-0066 D6 …)" (`0069:250-253`).
- ADR-0066 D6 (`0066:141`) gives the serial as AMBAR's third field and supersedes R0517 §5 as a whole. It never states what the `(frame, vpos)` columns hold. That fact is carried only by R0518's frozen code, `cc18e5df:src/machine/am_machine.c:880`.
- I rate this a condition because the date "since R0518" is supported. If the parenthetical is read as attributing the stamp's content to ADR-0066 D6, Francesco's 2026-09-06 ruling would make it blocking.
- **Fix:** cite `cc18e5df:am_machine.c:880`, and say that D6 is the first normative statement of the stamp.

### C7 — The board-cost statement is incomplete (§7.2)
- The Consequences give "one increment per field" (`:403-408`). But D6 computes the predicate "at the record's close for every record" (`:216-217`). On the board that is a scan at every line close, 15,625 times a second.
- The Pi figure "about 1–2 ms" has no source. Research pass 2 infers "roughly double" the host's 1.14 ms, which is about 2.3 ms.
- **Fix:** compute the predicate only for the record closed at the wrap, which is all the counter needs, or state the per-line scan as a cost. Restate the Pi figure as about 2–3 ms, inferred, to be measured at R0522's sitting.

### Notes
- **N1.** D2's reason for excluding `den_hpos` should be: "a copy of `timing.hpos`, written at every chipset tick (`am_chipset.c:7603`), hashed in group 0".
- **N2.** For `am_memory_t.rom`, the reason "reaches the hash through the write streams" does not apply: the machine never writes ROM. The right reason is a read-only input, identified by the manifest's SHA-256 (`refexport.c:304`). Also note that the ROM's identity is absent from the board comparison.
- **N3.** Citation slips:
  - Fact 6 cites `:1022` as eject and `:1039` as insert; it is the other way round.
  - `generation++` is at `:449`.
  - D6's zero-units claim also needs `am_denise.c:2034` and `:2113-2137`.
- **N4.** D3 leaves open:
  - the tap mechanism (process-wide, R-SK12);
  - the record layout and the empty value;
  - whether its counter enters the manifest footer.
- **N5.** Place `medium_id` after `cyl`, so that `test_disk_drive.c:1279-1292` (`drive_state_equal`, ADR-0061 D7.1(e)) covers it. Add that to the sweep.
- **N6.** R0520's frozen T7 (`test_hal_boundary.c:219, 229`) and T12 (`:452`) assert FIELD ⇔ frame changed. Their scenarios contain no case (a) and no rewind inside a checked step, so their results are unchanged. List them in D10 with that reason.
- **N7.** D10's Reference-vs-new comparison under /KBRST is the first comparison of the two machines across `am_machine_reset`; no acceptance title resets (ADR-0066 D3). State that a difference there is a fidelity finding under §17.8, not a reason to relax the test.
- **N8.** In D5, write "processed" instead of "applied": the entry also records "applied or refused".
- **N9.** R-SK11 is closed by D7, yet D7 names a reopening trigger with no owner. A divergence is never "hidden", only coarsely attributed. Fix: give it an owner and the trigger "a divergence whose diagnosis needs per-line attribution".
- **N10.** R-PA1 now has two owners in one row. Name one (*Independent Components*) and its successor.
- **N11.** ADR-0054 D5 says "all three sites" (`0054:617-619`) without naming them, and `mmu.h` holds a figure in a comment, not an assertion. Reword D10.
- **N12.** Give the encoding of `pad status N` from ADR-0034 A1 (`0034:667`: bit 0 attached, bit 1 device class).
- **N13.** State that `fields_closed` is zeroed at init.
- **N14.** The Consequences repeat "Board images … pay no hash" (`:404-407`).
- **N15.** R0508's `export_format.md:66` ("disk insert … ejects first") can be read as "eject before load", which the code does not do. Record that reading in R-0069-M2.
- **N16.** For R0522, not this ADR: §17.8 specifies "a per-field hash stream over the UART". The release document's premise of a non-UART transport (`:38-40`) needs reconciling with it.
- **N17.** The state file's R0521 row (`SCANLINE_SKELETON_MILESTONE_STATE.md:81`) still says "through a driver hook". Add it to the sweep.
- **N18.** Fallback (1) keeps the hash values only over runs that contain no widened enum or `bool` fields.

## Checks that pass
- **Group 0 continuity.** Group 0 is `am_machine.c:999-1012` unchanged. The golden runs carry no E lines. The tick moves only in case (a). The R0519 sha256 file and the kept R0520 exporter (`97679bfc…`, `fa06b2b9`) exist.
- **Frozen tests still pass:**
  - R0517 `test_line_loop.c:123` and R0518 `test_line_loop_serial.c:135`: 12,481 records against a limit of 12,521;
  - R0520 T8 `:301`: `% 24` and ≥ 8 × 312;
  - `check_input_boundary.sh` (5): its first `am_machine_reset` match stays the initial reset, and the barriers-call count stays 2.
- **Quotations verified:** `0061:609-611`; `0063` D2 (e) and R-SK7; `0066:104-109`; `0068:232-233` and `:430-431`; `0067:526-535`; `export_format.md:67`; `am_kbd_model.c:334-337, 447, 371-379`.
- **Earlier dispositions.** Every disposition of attempts 1–3 has been applied. Two of them introduced findings here:
  - attempt 3's N11 introduced **B1**;
  - attempt 2's B1(c) supplied the citation in **C6**.

  Attempt 3's C3 option and its board-cost note carry forward into C5(c) and C7.

## Gate 2 verdict (a recommendation for Francesco's approval)
**FAIL**, on B1 alone. Before attempt 5:
1. Fix B1's text.
2. Apply C1–C7.
3. Take the notes as wanted.

Attempt 5 can be a short re-check of the changed text. Gate 3 stays escalated (`gate-new-mechanism-implementation`).

Files:
- /home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md
- /home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md
- /home/francesco/projects/Aminds/docs/adr/0066-denise-process.md
- /home/francesco/projects/Aminds/tools/refexport/refexport.c
- /home/francesco/projects/Aminds/src/machine/am_machine.c
- /home/francesco/projects/Aminds/src/machine/am_bus.c
- /home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c
- /home/francesco/projects/Aminds/tests/machine/test_disk_drive.c
- /home/francesco/projects/Aminds/CMakeLists.txt

---

## Dispositions (applied in revision 5)

Every new factual claim introduced here was checked against its source before being written (attempt 4's B1 came from applying a previous review's note unchecked): `8aa205e5:src/hal/rpi4/main.c:2261`, `guest.c:850-854`, `am_chipset.c:7602`, `am_drive.c:449`, `refexport.c:304`, `0034:667`, `cc18e5df:src/machine/am_machine.c:880`, `reference/` holding no `tools/`.

| # | disposition |
|---|---|
| B1 | Accepted, the reviewer's text adopted after checking it: the Reference board took /KBRST in `ks_field` between steps; events before the tick; the reset last in both |
| C1 | Accepted: the exporter stated as shared tooling (§2.3.2; `reference/` has no `tools/`), not a Reference-correcting release; the golden reproduction, the `RX_FAULT` builds and the Oracle's broken-build tests as guards; the Reference build change made a named decision |
| C2 | Accepted: the order events → SKIPPED-late → /KBRST → `model_hash` → barriers, R0522 to follow it; the write discipline "outside both phases' calls" |
| C3 | Accepted: attach initialises `trk_stream`/`trk_writes` and `model_hash` (0, the empty value) |
| C4 | Accepted: `am_machine_medium_id()` in `am_machine.h` |
| C5 | Accepted: Decisions (a) field boundary, (b) Reference build, (c) the hash baseline, 2. R-0069-M2 left (recommendation); fallback (2) applied only on Francesco's approval |
| C6 | Accepted: the stamp cited to `cc18e5df:am_machine.c:880`, this ADR its first normative statement |
| C7 | Accepted: the predicate computed only for the record closed at the wrap; the Pi figure 2–3 ms, inferred, measured at R0522 |
| N1–N18 | Accepted: `den_hpos` reason; `rom` reason; citation slips; the track tap's mechanism and layout, not in the footer; `medium_id` after `cyl`; T7/T12 listed with reason; the /KBRST comparison as a §17.8 fidelity finding; "processed"; R-SK11's reopening owner; R-PA1 one owner and a successor; ADR-0054 D5 wording; `pad status` encoding; `fields_closed` zero at init; the duplicated sentence removed; R0508:66's reading in R-0069-M2; N16 noted in the release document for R0522; the state row corrected; fallback (1)'s limit stated |
