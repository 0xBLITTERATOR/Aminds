# ADR-0070 revision 1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `d1c38ff4`. Recorded verbatim below, followed by the dispositions.

---

**Recommendation: FAIL.** Two findings are blocking. Most of the design holds and should be kept: a per-field fold over the UART, live input recorded as script lines and replayed by the new-machine exporter, the port's record sink, a diagnostic image, and swaps left out. On the main question, the board's loop and the exporter's loop reach the same boundaries in the same order: tick, hook, events, recovery, /KBRST, `model_hash`, barriers. Both read the same state at each boundary.

What has to change before attempt 2:
- **B1**: D3's sink scope reads as recording the tick, the hook and /KBRST. The one Ctrl-Amiga-Amiga in the sitting would then fail by construction.
- **B2**: Context fact 5 claims a case (a) difference between `on_frame` and `fields_closed`. R0521's frozen test and ADR-0069 D6 both say there is none. D5's key change, the ADR-0069 D6 amendment and T5 all rest on that claim.

Beyond those, D6 (the comparison tool) can still give a false FAIL on the last field it compares. Final approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (`claude-opus-5-5`). Effort is `high`, read from `~/.claude/settings.json` `modelSettings`. The Machine Timing override does not apply: that phase closed on 2026-08-24, and this is the Scanline Skeleton milestone. No fallback was observed. I edited nothing.

## What is genuinely new

1. **A board-side barrier hash.** A line is attached on the board for the first time, barriers run after every boundary callback, and the hash goes off the board as a per-field fold.
2. **A change to a ratified HAL interface.** The port gains a record sink (ADR-0068 D3/D4) that reports what the models received, results included.
3. **A transport convention.** The `[BH]`, `[BI]` and `[BM]` console lines, and the stall policy when the UART is full.
4. **A replay path.** The board's live input becomes an exporter script, and a host tool compares the two runs field by field.

A new ADR is required, and ADR-0070 is the right place for it. It changes a ratified HAL interface (§6.3, §14.4), amends ADR-0068 and ADR-0069, and adds an instrument contract. There is no new machine state: `src/machine` is unchanged.

**Priority order (§7.3).** Scanline determinism, which stands above the order, is what this release measures: the board against the host. Architectural correctness is good overall; the exceptions are B1, C1 and C8. Performance is protected by keeping the hash out of the bench images. The rest of the order is not engaged.

**Boundaries:**
- **§14.2** is touched by how the board's sink reads `fields_closed` (C8).
- **§14.3** is not touched.
- **§14.4 / §6.3** are touched by the sink (C1).
- **§15.6** is touched: who owns the board's `am_line_t`, and where `model_hash` and `pub_*` are written (C8).
- **§16.2 / §16.3**: the sink is an explicit function pointer. The only new hidden path is the UART stall reaching the wait hook from inside the port (C1).

## Answers to the eight questions

1. **Same state at every barrier?** Yes, apart from the corner cases below.
   - **Boundaries match.** The exporter's advance stops when `den_serial` changes (`am_machine.c:1268`). The board's watch reports the same thing (`guest.c:877-887`).
   - **Power-on matches.** Both run init, ROM, attach (once D2 is in), reset, insert, then model init and bind, with no step in between.
   - **Field-closing boundaries match.** Both run tick, hook, events, then /KBRST (`am_input_port.c:185-259`; `refexport.c:497-502, 407-439`).
   - **Refusals and type-ahead overflow match.** Refused events are never popped, and the recovery's events are ordinary records. A type-ahead overflow gives the same `false` return on both sides.
   - **No board events at power-on.** The board has no 0:0 boundary; its first events are keyed 0:1, and the exporter replays them at the same boundary.
   - **The rebase is equivalent.**
   - **Divergences by construction:** B1 (/KBRST and the tick/hook in the sink), C3 (the last compared field and the run length) and C4 (/KBRST at a field-closing step that spans several lines).
2. **Is `[BI]` replayable?** Yes. Within a field `vpos` only increases, so the first exporter boundary with `line <= vpos` is exactly the board's boundary, including steps that close several lines. The grammar covers every kind the port can produce, the recovery's BREAK, `btn 0`, `sw 0`, `pad status` and `key reset` included; the bridge emits STATUS 0 or 1 only (`am_input_bridge.c:118-131`). Two lines can share one field:line only around a /KBRST (C4). The exporter's E-line results equal the models' returns on both sides; checking them against each other is C10.
3. **Is the `[BH]` fold the same on both sides?** Yes. The partition is a pure function of the barrier stream on both sides. But the number of `[BH]` runs is not the number of `on_frame` fields in case (a), in the multi-line /KBRST case, or with a reset in field 0. That breaks D6's "as many fields as complete `[BH]` lines" (C3).
4. **D3 against ADR-0068 and ADR-0069.** Pop-then-call and the recovery order are kept by construction. Missing: the sink in ADR-0068 D3's forbidden-callback list and in check (6), and an analysis of printing from inside the port (C1). Its scope is B1. Its fields and kind codes are C2.
5. **D2 / D7.** The bench images are unchanged in behaviour, but not byte-for-byte (N2). UART bandwidth is understated (C5). The cost comparison is not at an identical workload, and ADR-0069's delegated insert-time measurement is missing (C6). One sitting is feasible. Provenance needs a "same build" check (C7).
6. **D1 (no disk swap).** Leaving swaps out is legitimate. Neither §17.8 nor ADR-0063 D5 requires every input kind in one sitting. But ADR-0069 D5 said "R0522 decides" the swap's place relative to /KBRST, and that handoff must be declared. The register rows need fixing (C11).
7. **Citations.** All file:line references check out: `guest.c:788`, `am_input_port.h:81`, `refexport.c:329-330, :407`, `main.c:1823`, `guest.c:797-803`, the R-DN6 figures, and the quotations of §17.8 and ADR-0063 D5 (`0063:154-155`). There are two exceptions: B2 (fact 5) and C12 (the "(fact 2)" cross-reference).
8. **Missing items:** C9 (the floating-point clause), C10 (tests), C11 (register), C13 (amendments).

## Findings

### B1 — BLOCKING: D3's sink scope makes the one /KBRST in the sitting diverge by construction

ADR-0070 lines 71-73 say "every model call it makes: each popped event, each event the recovery synthesizes, and the RESET it applies". T1 (line 137-138) lists "pops, recovery events, RESET" as three separate things.

- **Read literally**, "every model call" includes `am_kbd_model_tick`, `am_pointing_model_field` and `am_kbd_model_reset` (`am_input_port.c:187-190, 258`).
- **"The RESET it applies"** is not a popped event and not a recovery event, so it most plausibly means /KBRST.
- **What the exporter folds.** It folds only script events (`refexport.c:271-293`, called at `:410`). It folds no tick, no hook and no /KBRST, and the grammar has no line for any of them.

So, depending on the reading:
- If /KBRST is folded on the board, group 7 differs at that boundary.
- If it is printed as `key reset`, the exporter calls `am_kbd_post_reset` again and takes a second /KBRST one field later.
- If the tick and hook are recorded, field 0 already differs.

ADR-0069 D5 says "one entry per input event processed" (`0069:196-197`). Gate 0 itself said "/KBRST … Record it only as a check" (`gate0_research.md:46`).

**Fix:**
- Limit the sink to calls of `am_kbd_post_event`, `am_kbd_post_reset` and `am_pointing_post`, at the pop loop and at the recovery, in pop and recovery order.
- Exclude the tick, the hook, `am_machine_reset` and `am_kbd_model_reset`.
- If a /KBRST trace is wanted, give it its own tag (for example `[BK]`). The tool must strip it from the script and it must not enter `pub_digest`.
- Correct T1 and D9's "sink at every model call site" to match.
- State that `am_kbd_post_reset` is `void` and is folded with result 0, as the exporter does (`refexport.c:234`).

### B2 — BLOCKING: fact 5 contradicts ADR-0069 D6 and R0521's frozen T7

Fact 5 (ADR-0070 lines 33-34) says `s->field` "differs from the board's `fields_closed` in ADR-0069's case (a) only". D5 (lines 100-102) is built on it, and so are T5, the ADR-0069 D6 amendment (line 177-178) and Gate 0 G4.

The ratified source says the opposite. ADR-0069 D6 defines case (a) as "the case in which the Reference delivers no row and raises no `on_frame`" (`0069:217-220`), and "Gate 3 shows `fields_closed` equal to the `on_frame` count … and no count for case (a) on either schedule" (`0069:241`). R0521's frozen T7 asserts it: "no count … and no on_frame" (`test_complete_hash.c:451-452`). The code agrees: `on_frame` fires only for a row with units at the wrap, at the same tick as the counter (`am_bus.c:1375-1379`, `:200-207`). On the host schedule the two counts are equal at every exporter loop top.

Under §6.4 and the house rule, a claim whose cited source says the opposite is blocking. It drives an amendment of ratified ADR-0069 and a test designed to show a difference that does not exist.

**Fix:**
- Correct fact 5.
- Either drop D5's key change and the ADR-0069 D6 amendment, or keep the key on the watch with a true reason (one definition of the field, independent of row delivery) and declare it.
- Turn T5 into an equality test (same E lines in case (a)).
- If the key is kept: move the SKIPPED-late predicate (`refexport.c:415`) with it, and supersede R0508's `export_format.md` meaning of `<field>` by declaration.

### C1 — The sink's permitted actions, and printing from inside the port

ADR-0068 D3's list of what callbacks may not call (`0068:242-245`) and check (6) (`check_input_boundary.sh:205-228`) do not cover the sink.

The sink also prints. When the TX ring is full, `uart0_putc` calls the wait hook (`uart0.c:194-197`), which is `hal_wait_cb`, which runs the input decode and pushes events (`main.c:343-347`). That happens inside step 2 or 3 of `am_input_port_boundary`. A MAKE pushed during the recovery loop (`am_input_port.c:224-232`) sets `down` and can get a BREAK synthesized before its own queued MAKE. Replay stays faithful, but ADR-0068 treated "a decode inside a wait hook during a callback" as a corner case, and under load it now becomes common.

**Fix:**
- Add the sink to D3's forbidden-callback list and to check (6).
- Better: have the sink append to a board-side RAM buffer that the drain empties, so nothing stalls inside the boundary. Otherwise state the consequence and amend ADR-0068 D4's analysis.
- Prefer printing `[BH]` after `am_machine_line_barriers` returns rather than from inside `on_barrier`.

### C2 — One fold implementation, and stable kind codes

The board's fold has to be byte-identical to `rx_pub_fold`:
- the kind as `uint32_t`, using the `RX_EV_*` values;
- for pointing events, the `AM_PTR_EV_*` kind as `uint32_t` plus the argument as `uint8_t`;
- the result as `uint32_t` (`refexport.c:271-293`).

D3 adds a shared header "whose `RX_EV_*` map onto them". If those values ever differ from today's `RX_EV_*`, every exporter digest with input changes silently.

**Fix:** pin the new codes numerically equal to `RX_EV_*`, with a static assertion. Put the fold, the `[BI]` formatter and the `[BH]` fold in one host-compilable unit that both the board and the tools link, so T2 and T3 test the code that ships.

### C3 — D6's run length gives a false FAIL on the last compared field

The exporter stops when `s->field == fields` (`refexport.c:405`). Its last barriers call (`:508-512`) runs without the events block or /KBRST of the boundary that closes the last field. On the board, field n−1's last barrier (stamp n−1:311) is hashed after the events keyed n:0. Any event or recovery at that boundary therefore makes the last compared field differ. The probability is small per sitting but not zero.

There is a second problem. The number of `[BH]` runs exceeds the number of `on_frame` fields:
- in case (a), where `timing.frame` advances without `on_frame`;
- at a /KBRST on a field-closing step that spans several lines, which produces a short run;
- with a reset in field 0, where two runs merge.

In those cases the host's last compared run is incomplete.

**Fix:** run the exporter until its folded stream has at least n+1 complete runs (for example `fields = n + 2`, or a stop-at-serial option) and compare exactly n. Add a T3 case with an event at the boundary that closes the last compared field.

### C4 — /KBRST on a field-closing step that spans several lines makes the keys ambiguous

If the field-closing step leaves `vpos = v > 0` and /KBRST fires there, the reset rewinds `vpos` to 0. Events after the reset can then carry the same key (F:≤v) as events before it. The script is rejected as out of order (`refexport.c:333`), or the post-reset events are applied at the pre-reset boundary.

**Fix:**
- Have the board print a marker when /KBRST fires with `vpos > 0`, and have the tool declare that comparison ambiguous.
- Have the tool check the exporter's E lines: count equal to the `[BI]` count, each E line's field:vpos equal to its key, no SKIPPED-late.
- Register the corner case.

### C5 — UART bandwidth and stalls, stated honestly

Fact 2 gives only the fold, and "under 2 KB/s" is really about 2.0–2.05 KB/s. The `[BI]` volume is missing:
- One record is about 26 B; a moving mouse gives about 375 events/s, so about 9.75 KB/s (G8, R0474).
- With the fold and the status line that is about 100 % of 11,520 B/s.
- At a saturated link, `[BI]` text is about 5× the TX capacity.

D4's "costs real time, not data" (lines 93-95) misses one effect. TX stalls lengthen the board's stops, and ADR-0068 D4's queue-capacity argument assumed SD operations were the only long stops (`0068:276-295`, C-0068-Q). So saturated input can now produce input refusals in this image.

**Fix:**
- State the figures.
- Annotate C-0068-Q for the hash image.
- Recommend a joystick or keyboard title for D7.
- Record compact or binary encoding as a considered alternative.

### C6 — The stated cost at an identical workload, and ADR-0069's delegated measurement

D7 compares `ratio` against `r0520-joystick` (line 122). That is a pre-R0521 image, with a played workload from another sitting, so it does not meet the standing measurement rule (identical guest workload).

**Fix:**
- In the same sitting, compare this commit's bench image (option OFF) with `r0522-hash` over an identical stretch with no input, such as boot to the title, together with `tx_stalls`.
- Add the insert-time `medium_id` measurement that ADR-0069 assigned to "R0522's sitting" (`0069:430-433`), for example `insert_us=` on the `[BM]` line.

### C7 — "The same build" (§17.8) is never checked

The banner has no commit (`src/hal/rpi4/CMakeLists.txt:201-261`).

**Fix:**
- Add the commit and `board-hash=on` to `AMINDS_IMAGE_CONFIG`.
- Have `board_compare.sh` refuse an exporter built from a different commit.
- Compute the ADF's FNV in a C helper, `oracle` for instance, not in shell.

### C8 — §14.2 and §15.6 on the board side

The watch is local to `guest_run_kickstart` (`guest.c:774`). The sink in `main.c` or `kbd_input.c` needs `fields_closed` without reading `am_bus_t` directly.

**Fix:**
- Name the channel: a `guest.c` accessor, or the value passed with the callback. "The machine is unchanged" excludes an `am_machine.h` accessor.
- Capture the key at boundary entry.
- Name the owner of the board's `am_line_t` and the single code sites that write `model_hash` and `pub_*`.
- Pin all of it in D9's checks.

### C9 — §17.8's floating-point clause

"Floating-point stays out of the published state unless…" (Manifest:2062) is not addressed.

**Fix:** state the premise and pin it with a check. It holds today: there is no `float` or `double` outside comments in `src/machine`.

### C10 — Tests and checks

- **T3** must include: an event at the boundary that closes the last compared field; /KBRST; a refusal recovered with BREAKs, a DEV_STATUS and a RESET; type-ahead overflow; a step that spans several lines.
- **A round-trip test.** For all eleven kinds over their full argument ranges, the board formatter's output must parse back through `rx_parse_event` to an identical event. That includes signed `dx`/`dy` (−128..127, as R0508's grammar states) and hex key codes.
- **D9 checks:** `AM_KS_FIELD_US == RX_FIELD_US` (both 19967 today); the models initialised at the same point on both sides, which is R-0068-BOARD's own item (state file line 102); the sink excluded from the tick, hook and reset calls.

### C11 — Register

- R-0070-LOC is owned by R0522, which freezes before any divergence can appear. Give it to the milestone.
- R-0070-SWAP's trigger "a sitting that needs a swap" is vague. Make it concrete: a title that needs a second disk, or R-0069-M2's release.
- Add rows for the stall and refusal behaviour of the hash image, and for C4.
- State that a FAIL is a blocking defect under ADR-0063 D5 ("a difference is a blocking defect"), not only a trigger for R-0070-LOC.
- When R-0068-BOARD closes, say that the disk-change path was not compared.

### C12 — A cross-reference that does not carry its claim

The Alternatives (line 152-153) cite "(fact 2)" for "the card stops the polled machine". Fact 2 says nothing about the SD card. The claim is supported in Gate 0 G1 (`R0522_Board_Hash.md:34-38`). I class this as a condition, not blocking, because it points into the ADR's own fact list, not at a source document. **Fix:** point it at G1.

### C13 — Amendments missing from §Amends

- ADR-0068 D3's forbidden-callback list and D8 check (6).
- C-0068-Q / D4's capacity premise.
- ADR-0069 D5's "whose place in the board's record R0522 decides" (`0069:211`), carried to R-0070-SWAP.
- ADR-0069's Consequences on the insert-time measurement.
- R0508 `export_format.md`, if B2's key change is kept.

### C14 — Transport integrity

A lost or garbled capture line looks exactly like a machine divergence: group 7 folds `pub_count`. **Fix:** put a per-field `[BI]` count, or a digest of the `[BI]` text, on each `[BH]` line, so the tool can say "capture damaged" instead of naming a divergent field.

### Notes

- **N1.** "Under 2 KB/s" (line 22) should read "about 2 KB/s".
- **N2.** "Byte-identical in behaviour" (line 148) is loose. The port's code and struct change in every image; say that behaviour is unchanged with the sink NULL.
- **N3.** The Reference build keeps the silent 4,096-event cap (`refexport.c:330`). Make it an error there too, in its own release, or register it.
- **N4.** D7's "(§17.8: `ratio` against …)" reads as if §17.8 prescribed `ratio`. It only requires the cost to be stated.
- **N5.** `[BH] <frame>` repeats values after a /KBRST. State that fields are compared by index.
- **N6.** D4 cites ADR-0069 D9 for the grammar. The base grammar is R0508's `export_format.md:55-79`.
- **N7.** A check that the hashed structs have the same size on host and board would be cheap insurance; today only `sizeof(am_machine_t)` is pinned (`main.c:201`).
- **N8.** The Gate 0 research protocol is not engaged: no hardware-behaviour claim is made.

## Gate 2 verdict (recommendation for Francesco's approval)

**FAIL.** B1 and B2 must be fixed in a revision 2, followed by a second blind attempt. C1–C14 can be applied in the same revision; C1, C3, C5 and C6 also change what the design or the sitting does. This is a recommendation; approval is Francesco's.

Files reviewed:
- `/home/francesco/projects/Aminds/docs/adr/0070-board-hash-against-host-run.md`
- `/home/francesco/projects/Aminds/releases/R0522_Board_Hash/R0522_Board_Hash.md`
- `/home/francesco/projects/Aminds/releases/R0522_Board_Hash/docs/gate0_research.md`
- `/home/francesco/projects/Aminds/tools/refexport/refexport.c`
- `/home/francesco/projects/Aminds/src/hal/am_input_port.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/uart0.c`
- `/home/francesco/projects/Aminds/releases/R0521_Exporter_Record/tests/host/test_complete_hash.c`

---

## Dispositions (applied in revision 2)

New facts checked against their sources before writing: `uart0.c:190-198` (the stall calls the wait hook), `refexport.c:234` (`key reset` folded with result 0), `AM_KS_FIELD_US`/`RX_FIELD_US` both 19967, §17.8's floating-point sentence, no `float`/`double` in `src/machine`.

| # | disposition |
|---|---|
| B1 | Accepted: the sink covers only `am_kbd_post_event`, `am_kbd_post_reset`, `am_pointing_post` at the pop loop and the recovery; tick, hook, `am_machine_reset`, `am_kbd_model_reset` excluded; `post_reset` recorded with result 0; T1 and D9 corrected |
| B2 | Accepted: fact 5 corrected (`s->field` equals `fields_closed`, ADR-0069 D6, R0521's T7); D5's key change and the ADR-0069 D6 amendment dropped; T5 replaced by the formatter round trip |
| C1 | Accepted: the sink in ADR-0068 D3's forbidden list and check (6); the sink prints nothing — a RAM buffer drained by `ks_drain`; `[BH]` built after the barriers call |
| C2 | Accepted: one shared host-compilable unit (fold, formatter, `[BH]` fold); kind codes equal to `RX_EV_*` by static assertion; the exporter's fold moved into it byte for byte |
| C3 | Accepted: the exporter runs n + 2 fields, exactly n compared; T3 has an event at the boundary closing the last compared field |
| C4 | Accepted: `[BK]` marker, the tool declares ambiguity; E-line checks; R-0070-KV |
| C5 | Accepted: bandwidth stated (≈ 9.75 KB/s for a moving mouse); C-0068-Q annotated; keyboard and joystick recommended; binary encoding as a considered alternative; R-0070-TX |
| C6 | Accepted: the stated cost at an identical workload in the same sitting (this commit's bench image vs `r0522-hash`, power-on to title, no input); `insert_us` on `[BM]` |
| C7 | Accepted: the commit and `board-hash=on` in the banner; the tool refuses a mismatched exporter; `oracle fnv` for the ADF identity |
| C8 | Accepted: `guest.c` owns the line, captures the key at boundary entry and exposes it through `guest.h`; the single write sites of `model_hash` and `pub_*` named |
| C9 | Accepted: §17.8's floating-point premise stated and checked |
| C10 | Accepted: T3's cases, the formatter round-trip test (T5), the damaged-capture test (T6), the field-constant and model-init checks |
| C11 | Accepted: R-0070-LOC to the milestone; R-0070-SWAP's trigger concrete; R-0070-KV and R-0070-TX added; a FAIL is a blocking defect; R-0068-BOARD's closure notes the disk path not compared |
| C12 | Accepted: the SD claim cited to Gate 0 G1 |
| C13 | Accepted: ADR-0068 D3's list and check (6), C-0068-Q, ADR-0069 D5's swap clause, ADR-0069's insert-time measurement in §Amends |
| C14 | Accepted: `[BH]` carries the field's `[BI]` count and text digest |
| N1–N8 | Accepted: "about 2 KB/s"; behaviour unchanged with the sink NULL; the cap lifted in both builds (N3); D7 no longer attributes `ratio` to §17.8; fields compared by index; R0508's grammar cited as the base; N7 (struct sizes) not added — the comparison itself detects a size difference as a divergence; N8 noted |
