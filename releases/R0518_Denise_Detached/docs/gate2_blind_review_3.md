# ADR-0066 revision 3 — blind Gate 2, attempt 3 (2026-10-03): FAIL

Reviewer: a third subagent (Opus). E2, F2, F4, F6–F8 and most minors met; E1, F1, F3, F5 partially. Two new blocking findings, eight conditions, nine minors — all applied in revision 4 the same day.

## Dispositions (the author's, 2026-10-03) → revision 4

| finding | disposition |
|---|---|
| **G1** after a machine reset the image was never reset (the reset entry sat in a record that got no replay): post-reset row 0 would be the stale buffer | accepted — the machine reset closes a **reset-only record**: Denise finishes the record before it, applies the reset alone (every field, the pending delta included), applies no other entry of the closed record; serials never restart |
| **G2** 512 deltas is not a bound: a maximal nasty blit holds one step across 577–1,155 line ends (ADR-0036 F-BL4, D5, C-BL1) | accepted — the k deltas of one boundary **fold into one pending delta** with each bit's maximum key; the k merges happen at one instant against one reset key, so the fold is exact; no queue, no bound |
| H1 the Amends list completed (D2 (b)'s source → phase and reset kind; D4 (b)'s key; D4 (c) limited to Denise; D1 (3)'s delivery point); annotate ADR-0063 at ratification | accepted — §Amends |
| H2 ADR-0044 D2 (the bus owns the sink's call site) changed without being declared; `am_display_line_t`'s new fields; check (5) | accepted — the bus keeps the call site through `am_chipset_display_line`, which reads Denise's process; `frame` and `serial` added; declared in Amends |
| H3 the `units > 0` guard and the suppressed `on_frame` | accepted — D3 |
| H4 barriers paired with records by serial; the hashed `line_index` becomes the serial; the discarded record's digest | accepted — D4, D6 |
| H5 closure on cores by serial, not frame | accepted — D3 |
| H6 R-SK11 re-homed (to R0521) and the release document's item 1 fixed | accepted — register and document |
| H7 capacity for writers outside the slot grid | accepted — 227 + 29 |
| H8 the first executed clock phrased on the timing's origin; the run-start case | accepted — D1 |
| minors | accepted (check (15)'s three setters; (18) over functions with init; where a quiet run ends; C3 on cores; the closure passed to ADR-0069; the research tools in R-DN2; the CCK figure cited; the §17.3 line-start clause; R-SK12's vehicle named) |

---

## The report, verbatim
VERDICT: FAIL

This is a recommendation for Francesco's approval. No repository file was modified.

PRIOR FINDINGS:

| # | Status | Evidence |
|---|---|---|
| E1 machine reset rewinds the timing | PARTIALLY MET | The keys now use a bus-owned line serial (D1), and the reset rule is right: the Reference never delivers the partial row (`am_chipset_reset` zeroes the buffers and `den_units`, am_chipset.c 965–1007). Every queued delta is merged at that barrier before the reset (ADR-0063 D4 (c)), so dropping them matches the Reference. The gap: nothing resets Denise's image when a machine reset closes the record (G1). Also "starts a new serial" is ambiguous, the barrier-to-serial pairing is missing (H4), and the frame-based closure on cores breaks after the rewind (H5). |
| E2 first line after a machine reset | MET | `am_machine_reset` → `am_timing_reset` sets cck, hpos, vpos and frame to 0 (am_timing.c 115–118). `enter_one_cck` ticks the timing before `am_chipset_tick` (am_bus.c ~92–97), so the first `den_tick` is at hpos 1 with `den_defer_hpos0`=1. At line 1's hpos 0 the rotation publishes vpos 0 with 226×4 = 904 units, and `on_line` hashes it (refexport.c 121–142). The `RESET` instruction runs only `am_chipset_reset` (am_machine.c:504), so the timing and the record's clocks stay continuous. |
| F1 Amends section and the host-schedule argument | PARTIALLY MET | The argument is sound under §4.4 and §17.3: record N is immutable after it closes, the delta is consumed at barrier N+1, and rows go to presentation. The list of amended clauses is incomplete, and ADR-0044 D2 is changed without being declared (H1, H2). |
| F2 phase defined by position | MET | Inside `am_chipset_tick`, only `bpl_tick` (landing), `cop_tick`→`cop_execute`→`am_chipset_custom_write_offset` (4496) and `spr_deliver` (4838) write Denise inputs, all before the den slot. `aud_deliver` (5232) writes AUD registers only. `blt_tick` (7445) makes no register writes. `am_chipset_custom_strobe` touches only COPJMP. The `RESET` instruction and machine reset run outside the tick, so they are CPU phase. |
| F3 R-SK11 not closed by this ADR | PARTIALLY MET | D6 is fixed. The release document's item 1 still says "this also closes R-SK11". R-SK11's registered owner is R0518 itself (state file row 85), so "stays with its owner" leaves it without an owner (H6). |
| F4 the `RESET` row stamp | MET | The divergence is disclosed, the ROM-bytes claim is labelled a hypothesis, and Gate 3 confirms it from the trace with a stated fallback. This is acceptable under §6.4. The units-0 case is not covered (H3). |
| F5 bound the delta queue | PARTIALLY MET | A bound is now stated, but 512 is contradicted by ADR-0036's own figures (G2). |
| F6 LACE out of the window; four callers | MET | The four callers are at 4188, 9083, 10021 and 10064. `bpl_vertical_open` (4107–4113) and `den_window` (9077–9084) read only `diwstrt`, `diwstop` and `vpos`. |
| F7 checks (17), (18) and R-DN2 | MET | (18) keeps both halves, (17) keeps its `den_emit_run` clause, and R-DN2 is a test-only continuation. |
| F8 citations | MET | Q4 is in gate2_blind_review_8.md:132 and recorded met in review_9:69. ADR-0042 D1 and D2 are cited. "Components on Cores" is a Roadmap v2.1 milestone (Roadmap:263). ADR-0069 is now cited as R-SK7's future owner. |
| m1 instant of the `RESET` instruction's reset | MET | The Context section now gives the correct instant. |
| m2 the application paragraph covers all entries | MET | "Applying an entry, whatever its phase". |
| m3 six words taken after `bpl_dat[0]` is assigned | MET | D1 (a); the case is at 1583. |
| m4 dead `bpl_dat` in the image | MET | Dropped. |
| m5 sequence global across lists | MET | D1. |
| m6 production phase of a bit; key for the quiet run's collide | MET | D4 and D2. |
| m7 "as in the Reference" | MET | Reworded. |
| m8 `guest.c:952` | MET | Listed in D5. tools/research still reads Denise fields (minor). |
| m9 reset = every field to its reset value, init included | MET | D2. |
| m10 release document item 1 | NOT MET | It still lists `BPL2DAT–BPL6DAT` entries and claims R-SK11 is closed. |
| m11 `on_line` before `on_frame` | MET | D3. |
| m12 which output each closure rule governs | MET | D3's last sentence. |
| m13 check (15)'s two functions | MET | The "set in exactly three functions" clause is still not dispositioned (minor). |
| m14 resets are outside the slot bound | PARTIALLY MET | The 227 bound still reads "one chip-bus slot … bounds every writer". Reset entries and same-clock harness writes are not slot-bound (H7). |

BLOCKING FINDINGS:

G1. D1 (c) and D2: after a machine reset, Denise's image is never reset.
- **What is wrong.** D1 appends the machine reset as a RESET entry, but D2 says a record closed by a machine reset gets "no replay and no row". The RESET entry is therefore never applied. Denise keeps the pre-reset `bplcon0/1/2`, colours, `spr_armed`, flags and `den_line_vpos`, and `den_cur/den_units` stay at row N's 908.
- **Consequence.** The next record starts at clock 1 with no rotation. `den_emit`'s bound (`den_units` < 912) admits one more clock and then emits nothing, so post-reset row 0 is row N's stale buffer. The Reference delivers a zeroed state, then 904 fresh periods at vpos 0 (am_chipset.c 931–1007).
- **Why blocking.** This is the case E1's fix claims to handle. As written, every Ctrl-Amiga-Amiga on the board corrupts the display until the guest rewrites every Denise input, and the sprite and shifter state is never rewritten at all.
- **Fix.** When a machine reset closes a record, Denise:
  - finishes record N (replay and delivery, on any schedule);
  - then applies the reset alone: every `am_denise_t` field to its reset value, including `clx_delta` and its keys;
  - applies no entry of the discarded record. This is equivalent to applying them and then resetting, which is ADR-0054 D1's own drop argument (am_chipset.c 965–975).

  The new line takes the next serial value; serials never restart. On cores the closed record reaches Denise as a reset-only record, in serial order.

G2. D2 "Records in flight": the 512-delta queue is not a bound.
- **The record's own numbers.** The largest `BLTSIZE` is 1024 × 64 = 65,536 words (ADR-0036 F-BL4). The template takes N = 2 to 4 slots per word (ADR-0036 D5), and every step holds a slot (C-BL1).
- **What that gives.** One step can span 131,072 to 262,144 CCK, i.e. 577 to 1,155 line ends, with no competing DMA. ADR-0036's Liveness note puts it at "≈ 262,000 CCK". Display, Copper, sprite, audio, disk and refresh slots only lengthen it.
- **Why blocking.** Every maximal nasty blit with a `WaitBlit`-style poll exceeds 512, so a legal program halts with a status error (Historical Fidelity). The ADR's "hundreds of lines" understates its own source (No Magic).
- **Fix (preferred): fold the deltas.**
  - The k deltas of one boundary merge at one instant, with no `CLXDAT` read between them, against the same reset key.
  - So OR each line's delta into one pending delta as its replay ends, keeping each bit's maximum key. A bit survives if its maximum key is later than the reset key, which is the same as "some line's key is later" for an OR.
  - The queue becomes one delta. D6's per-barrier contribution goes into the first of the k barriers, as R0517 already does for the write streams.
- **Fix (alternative).** A bound derived from the minimum number of blitter-eligible slots per line, which is not obviously small or finite.

CONDITIONS:

H1. Amends: list every clause actually changed.
- D2 (b): "with its colour clock and source" and "from any of its three writer classes" become phase by position. The reset entry carries no source; say how a machine reset and a `RESET` instruction are told apart.
- D4 (b): "each bit carrying the clock of its last production" becomes the order key (serial, hpos, phase).
- D4 (c): limit the amendment to Denise's record. The stamp for Paula's output stays ADR-0067's.
- D1 (3): the delivery point.

The instrument (ratifying this ADR ratifies the amendments, then ADR-0063 is annotated) is acceptable under §6.3 and §11.1. Annotate ADR-0063 in the ratification commit, in the project's inline amendment form (e.g. ADR-0036's "[Amendment A1 (R0450), RATIFIED …]"), not later.

H2. D3 changes the HAL display-sink boundary, which ADR-0044 D2 fixes.
- **What ADR-0044 D2 says.** The bus owns the call site, through `am_chipset_display_line`, and "neither the chipset nor any engine calls the sink".
- **What D3 changes.** Rows are read from Denise's buffer, bypassing the accessor, and stamped with frame and serial. That changes `am_display_line_t`, which contradicts "unchanged in content". It also makes check_bus_discipline.sh (5) vacuous, because its predicate keys on `am_chipset_display_line(`.
- **Required.**
  - Add ADR-0044 D2 and check (5) to Amends (§6.3, §14.4).
  - On the host, keep `am_bus.c`'s hook as the caller: the replay runs inside the bus's clock advance.
  - On cores, name which process calls `on_line` while the bus calls `on_frame`, and state how the sink's shared state is handled.
  - State the new fields of `am_display_line_t`.

H3. Carry the Reference hook's `units > 0` guard into D3.
- In the Reference (am_bus.c ~176–186), `on_frame` sits inside that guard.
- A `RESET` instruction at clock 226 gives a row of 0 units: the Reference delivers no row and, at a field wrap, no `on_frame`.
- State the guard, and add the suppressed `on_frame` to F4's disclosure and fallback.

H4. Pair barriers with records by serial.
- R0517's `line_index` = cck/227 (am_machine.c:804, 868–874; line_loop.md §1) rewinds at a machine reset and is hashed.
- State that the barrier closing serial S merges delta S−1 unless it was dropped.
- Decide whether the hashed `line_index` becomes the serial.
- State what happens to the discarded record's digest.

H5. D3's cores rule, "close when a row of a later frame arrives", never fires after a reset rewinds `frame` to 0. Order by serial, or by a reset epoch plus `(frame, vpos)`.

H6. R-SK11:
- Re-home it with a new owner and trigger in the register; its current owner is R0518.
- Fix the release document's item 1. It ranks above the specifications under §11.1.

H7. D1 capacity: the 227 bound covers the machine's own writers only.
- Reset entries are not slot-bound.
- Harness or bench writes outside the tick can stack at one clock (main.c ~2907–2950, ~3059).
- Count them separately, or state that overflow is a status error for those writers.

H8. D1's first executed clock:
- Phrase it as "1 when the line starts at the timing's origin (cck 0: after `am_machine_init` or `am_machine_reset`), else 0".
- State the run-start case: refexport resets before attaching the line loop, so no record is open and nothing is closed.

MINOR:
- D7 (15): the "set in exactly three functions (init, reset, `den_tick`)" clause needs its new homes.
- D7 (18) second half: allow init as a writer, and say whether the rule is scoped to the file or to functions.
- Quiet runs: say exactly where a run ends. A CPU entry at h ends it after `den_tick(h)`; an ENGINE entry at h ends it before. Output is unchanged, but check (17)'s guard spelling depends on it.
- D3: on cores, the ADR-0037 C3 lifetime is the duration of the `on_line` call, because the next replay may follow immediately.
- D3's closure of the frame hash and rows file is ADR-0069's to decide (R-SK7). Mark it as a constraint passed to ADR-0069.
- `tools/research/run_guest_host.c:82` and `run_guest_hash.c:71–75` read Denise fields. Add them to R-DN2's Gate 3 sweep.
- ADR-0036's Liveness note says "some fifteen frames"; 262,144 CCK is about 3.7 PAL fields. Cite the CCK figure.
- The host-schedule argument should cite §17.3's line-start clause ("Denise … the bus process's line record" from the previous barrier). Consuming record N at its close is equivalent because the record is immutable from then on and Denise publishes only at barrier N+1.
- Consequences: say whether R0518's `main.c` revision is "the first board release" R-SK12's row names.
