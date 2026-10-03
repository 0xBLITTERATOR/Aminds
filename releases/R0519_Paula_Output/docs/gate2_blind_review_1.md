# ADR-0067 revision 1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter
default), run blind on 2026-10-03 against the ADR, the release document, the
draft spec, the Manifest, ADR-0063/0066/0045/0046 and the code. Recorded
verbatim below, followed by the dispositions.

---

**Verdict: FAIL.** One finding is blocking: the per-field audio partition is not preserved, and the record's own evidence for that claim cites a file that does not support it. Nine conditions and five notes follow. The core shape is sound: per-line TAP/RESET records, the moved arithmetic, no merge, no mask. Questions 1, 3 and 5 are answered favourably for sample values, order and reset semantics, subject to the conditions. Question 2 fails.

## What is genuinely new

1. A second consumer of the bus process's per-line record. It has no output the machine can see, so nothing merges back at the barrier.
2. The audio sink's call moves out of the per-clock tap into a delivery from a ring, so samples reach the sink up to one line late.
3. The filter state changes owner, from `am_chipset_t` to `am_paula_t`.

All three touch ratified clauses (findings 2 and 3).

## Findings

### 1. BLOCKING: the per-field audio partition is broken, and the evidence for preserving it cites a file that does not carry the claim

- `on_frame` closes nothing. It only sets a flag (`tools/refexport/refexport.c:145`). The F line is emitted, and the audio hash and count reset, only after `am_machine_step` (Reference, `refexport.c:315`) or `am_machine_line` (new machine, `refexport.c:313`) returns (`refexport.c:317–336`). In the golden output every sample delivered during the step that contains the field wrap belongs to the field that is closing, including samples delivered after `on_frame`.
- Reference: inside `enter_one_cck` the row delivery runs at `am_bus.c:189–193` and the tap later at `am_bus.c:240–263`, so a tap at the wrap clock, and any tap in the rest of the wrap step, goes into field F. Under ADR-0067 those taps are appended to the next line's record (opened at `am_bus.c:104–105`), which closes 227 clocks later, so their samples are delivered during the next `am_machine_line` call, in field F+1. The barrier delivery does not rescue them: the open record has not been replayed.
- The divergence is certain over an acceptance run: a field's starting cck mod 64 advances by 51 per frame (70,824 + 71,051 clocks); gcd(51, 64) = 1, so the wrap clock itself lands on a tap at least once every 64 frames, and every tap in a wrap step's tail moves. R0517's `acceptance.sh:31–32` compares F lines byte for byte.
- The faulty claim is in ADR-0067 Context fact 3, in the release document's Gate 0 finding ("`tools/refexport/refexport.c`: `on_frame` closes a field" — the file does not say this; blocking by itself under Manifest §6.4), and in spec T2.
- Under the deferred schedule (D5) Paula's records are processed with Denise's at `am_bus_den_wait(upto = S+k−2)` (`am_machine.c:927–929`), so the last closed line's samples are delivered at the following boundary and their per-field split differs from the host schedule even though the sequence and hashes match. T4 compares only the sequence.
- **Fix:** correct fact 3 and the Gate 0 finding (the golden partition is the samples delivered up to the end of the step that contains the beam's wrap, `refexport.c:313–336`); make every TAP executed before a barrier produce its sample and deliver it at that barrier — (a) Paula replays the open record's entries appended so far, with a cursor (exact: no state between clocks, append-only record; on cores a wait at the barrier, ADR-0063 D1 (1)), or (b) Paula's record also closes at the barrier as a split segment; under the deferred schedule Paula processes every closed record up to S+k−1 (no merge, no reason to inherit S+k−2); rewrite T2 to compare per-field audio hash and count against a Reference run with a tap at the wrap clock and inside a wrap step's tail; extend T4 to per-boundary sample counts; restate R-PA1 (a stamp partition keyed on the beam's frame would also miss the golden — key on the barrier after the wrap; its trigger is already met by D5).

### 2. CONDITION: missing Amends section (§6.3, §14.4; ADR-0066's precedent)

- ADR-0046 D2 and D6/C7 (`0046:82–103`, `0046:217–226`): the sink call inside `enter_one_cck` at `cck % 64 == 0`, `am_chipset_audio_output(` only from `am_bus.c`; ADR-0067 moves both; check (6) (`check_bus_discipline.sh:316–390`) unaddressed.
- ADR-0045 A1.D4 (`0045:331–341`): state in `am_chipset_t`, zeroed by `am_chipset_reset`, `am_chipset_audio_filter` its only mutator, the bus owns the cadence — all change; D3/D4's accessor and side map move.
- ADR-0063 D4 (c) (`0063:124`): a reset at the barrier stamped at the head of the next line's record for Paula's output (`0063:118` leaves Paula's stamp to ADR-0067); ADR-0067 D2 (b) stamps it in the closing record.
- ADR-0063 D2 (e) and D5: the barrier hash gains Paula's digest.
- **Fix:** an Amends section with replacement text, annotated inline at ratification.

### 3. CONDITION: sink attachment decided at delivery, not at the tap

The Reference tests `bus->audio != NULL` at the tap (`am_bus.c:259`); under D3 at delivery, up to a line later; attach/detach (`am_machine.c:685–706`) can occur between any two steps. **Fix:** attach and detach first produce and deliver everything executed so far, to the old sink; or state and disclose the rule.

### 4. CONDITION: 8 entries is not a bound; 9 is

4 taps per record; the RESET instruction takes 132 CPU clocks = 66 CCK (`am_cpu.c:1302`), so 4 RESET_INSTR fit when the first is at hpos ≤ 28; plus RESET_MACHINE (`am_bus.c:1224–1234`): 4 + 4 + 1 = 9. The overflow check site is unnamed (Denise's at `am_bus.c:110` precedes the tap at line 240; resets are appended outside `enter_one_cck`). **Fix:** derive the bound and size from it (e.g. 16); name the check sites.

### 5. CONDITION: the sample ring's depth, overflow and reset exemption

Delivery only at the hpos-0 hook and barriers; the board runs on `am_machine_step` (`src/hal/rpi4/guest.c:178`); repeated short steps followed by `am_machine_reset` accumulate samples with nothing delivering; no overflow rule; the RESET entry's sparing of the ring unstated. **Fix:** deliver at the end of `am_machine_reset`; a RESET entry zeroes only `aud_flt_*`; derive the depth; overflow a status error.

### 6. CONDITION: hash position and reset-only digest (D4)

`line_barrier` hashes serial, reset-only digests, Denise's digest, mask (`am_machine.c:865–868`); ADR-0067 does not say where Paula's digest goes relative to the mask, how it travels (`am_den_closed_t` field or parallel FIFO), or how a reset-closed Paula record (which holds real TAPs) is hashed. **Fix:** specify all three.

### 7. CONDITION: determinism coverage lost

ADR-0045 A1.D4 relied on chipset-equality suites (`am_chipset_state_equal`, `am_machine.c:974`) to cover `aud_flt_*`; after the move nothing compares `am_paula_t`. **Fix:** add it to the equality/determinism suites, or have T4 compare the filter state at every barrier.

### 8. CONDITION: list the migration sweep now

`tests/machine/test_audio_sink.c` (mock asserts `cck % 64 == 0` at delivery, lines 114–117; 64-clock steps, 419–420; live accessor at delivery, 145; shadow filter, 168); `tests/machine/test_iack_esync.c:694–743` (sink call at cck % 64 used to inject a failure); `tests/machine/test_audio_output.c`; `check_bus_discipline.sh` check (6) and the A1 check (408–460); R0498's frozen test (confirm on `aminds_reference`). **Fix:** name each under §36.2's rule.

### 9. CONDITION: deferred schedule plumbing

`am_bus_den_defer` (`am_bus.c:1183–1194`) moves only Denise's open record; `am_bus_den_wait` (1196–1207) delivers rows, not samples. **Fix:** give both Paula's pool and open record, add sample delivery to the wait.

### 10. NOTE: "the filter state leaves the bus process's hashed state" — it was already excluded (`0063:100`; never in `line_barrier`, `am_machine.c:870–873`). Say "remains excluded".

### 11. NOTE: failure paths — a chipset or drive failure at an hpos-0 clock returns (`am_bus.c:113–119`, `157–159`) after the replay, before delivery; state it.

### 12. NOTE: Paula's duties depend on Denise being attached (`bus->denise != NULL` guards); latent since `am_machine_init` always attaches Denise (`am_machine.c:148`); state it.

### 13. NOTE: D6's "one call site per side" does not match the loop over sides (`am_chipset.c:7680–7690`); reword.

### 14. NOTE: `reset_only` means "drop the other entries" for Denise but "process the TAPs, then reset" for Paula; the spec should say Paula's handler differs.

**Recommendation to Francesco: FAIL.** Back to Gate 0 to correct the partition finding; Gate 1 rewrites the spec (T2, T4) against a revision 2 that resolves finding 1 and folds in conditions 2–9.

---

## Dispositions (applied in revision 2)

| # | disposition |
|---|---|
| 1 | **Accepted.** Gate 0's finding and Context fact 3 corrected from `refexport.c:313–336`; option (a) chosen: at every barrier Paula replays the open record's entries appended so far (a cursor) and the bus delivers them, so every TAP executed before a barrier is delivered at it; the deferred schedule processes every closed record and the open prefix at the wait (no S+k−2 lag); T2 rewritten to the per-field audio hash and count against the Reference with taps at the wrap clock and in a wrap step's tail; T4 compares per-boundary sample counts; R-PA1 restated |
| 2 | Accepted: §Amends added (ADR-0046 D2, D6/C7; ADR-0045 A1.D4, D3/D4 ownership; ADR-0063 D4 (c), D2 (e), D5) |
| 3 | Accepted: attach and detach first produce and deliver everything executed so far, to the old sink |
| 4 | Accepted: bound derived (4 + 4 + 1 = 9), record sized 16, check sites named |
| 5 | Accepted: delivery at the end of `am_machine_reset`; RESET zeroes only `aud_flt_*`; depth derived; overflow a status error |
| 6 | Accepted: Paula's digest travels in `am_den_closed_t`, hashed after Denise's digest and before the mask; a reset-closed Paula record's digest enters the reset-only digest list after Denise's |
| 7 | Accepted: `am_paula_t` compared by the determinism suites and at every barrier in T4 |
| 8 | Accepted: the sweep listed in R-PA2 |
| 9 | Accepted: `am_bus_den_defer` and `am_bus_den_wait` cover Paula's pool, open record and samples |
| 10–14 | Accepted as worded |
