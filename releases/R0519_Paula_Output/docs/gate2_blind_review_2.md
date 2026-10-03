# ADR-0067 revision 2 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default), blind, 2026-10-03, against revision 2, its release document and
spec, attempt 1's review and dispositions, the Manifest, ADR-0063/0066/0045/
0046 and the code. Verbatim, followed by the dispositions.

---

**Verdict: FAIL.** Two citations do not carry their claims, which is blocking under Manifest §6.4 and Francesco's 2026-09-06 ruling. The engineering in revision 2 is sound. Question 1 passes: every sample matches the Reference bit for bit and lands at the same step boundary, so each title's per-field audio hash and sample count match golden. Fix the two citations and apply the conditions below, and the review expects PASS WITH CONDITIONS.

## Attempt-1 dispositions: were they applied?

| # | Applied in revision 2? |
|---|---|
| 1 | Yes in the ADR (Context fact 3, D3 (ii), D5, R-PA1) and in the release document's Gate 0 finding (lines 40–49). One leftover: the release document's "What this release does", item 2 (line 19), still says "one line later" (finding 7). |
| 2 | Yes, but the Amends list is incomplete (finding 4). |
| 3 | Yes (D3 (iii)). |
| 4 | Yes: bound 9, record 16, check sites named (finding 3). |
| 5 | Mostly; the ring depth is derived for the host schedule only and the ring-overflow check site is not named (finding 5). |
| 6 | Yes (D4). |
| 7 | Yes (D6, spec T4). |
| 8 | Yes (R-PA2). |
| 9 | Yes in substance (D5); the interleaving of production and delivery is not specified (finding 5). |
| 10 | In the ADR yes; the release document's item 3 (line 20) still says "the filter state leaves the bus process's state". |
| 11–14 | Yes. |

## Answers

**1. Bit-identical samples, same step boundary: yes, on every path asked about.** Arithmetic: the tap (`am_bus.c:240–263`) reads `aud_outsample[x]` (int8, `am_chipset.h:1867`) and `aud_vol[x]` (u16, `:1825`), clamps (`am_chipset.c:7717–7750`), mixes, filters (`:7662–7710`); the filter's only state is `aud_flt_*`, zeroed only by `am_chipset_reset` (`:684–697`). Reset ordering: RESET instruction before `am_chipset_reset` (`am_machine.c:520–521`), machine reset before `am_timing_reset` (`:173–174`). Field partition: `on_frame` sets a flag (`refexport.c:145`); the F line after `am_machine_line` returns (`:313`, `:336`); `am_machine_line` stops at the first step boundary after the serial changes (`am_machine.c:901–908`); D3 (ii) delivers the open prefix before it returns. k-line steps: at each hpos 0 the record closes (`am_bus.c:104`) and samples are delivered before rows (`:189–193`). Machine reset mid-line: the exporter resets only before the loop (`refexport.c:267`); the reset sequence runs to cck 20, no tap. Attach/detach: (iii); the exporter attaches once (`refexport.c:273`). No sink: released undelivered, filter runs (`am_bus.c:257–260`). Deferred: per boundary like the host (subject to finding 5).

**2. Capacity.** Record proven: four cadence clocks per line; `k_timing_reset` 132 clocks (`am_cpu.c:1302`); the reset clause at the instruction's last grant (`am_machine.c:499–519`), so RESET entries are 66 colour clocks apart, at most four; plus one machine reset: 9 against 16. Check sites real: the TAP check after the append is new code (the existing check at `am_bus.c:110` precedes the tap); a reset append's sticky `den_record_overflow` (`am_chipset.c:37,46`; `am_bus.c:1213`) is caught at the next clock, for a machine reset the first clock `am_cpu_reset` runs. Ring proven on the host schedule only (finding 5).

**3. Hash placement** deterministic (`am_machine.c:865–868`); gaps: the reset-only list now takes two entries per record and the array drops past 64 (finding 6); D3 (ii) inside `k > 0` (finding 9).

**4. Amends** incomplete (finding 4).

**5.** Two citations do not carry their claims (findings 1, 2); R-PA2 has no trigger (finding 10); no Manifest conflict (§17.3 and §17.6: "one line behind", "changes no sample").

## Findings

**1. BLOCKING (§6.4): "ADR-0066 D1, D5" does not carry "serial, close and open points, pool index, reset appends".** In ADR-0067 D2 and the release document's "Shared code" finding (lines 53–55). ADR-0066 D5 (`0066:114–123`) is about the live registers that stay in the bus process; D1 carries the serial, frame, `vpos` and the reset appends; the close at clock 226 is in D2 (`0066:75`); the record pool exists only in R0518's spec §8 (`specs/denise_process.md:148–154`). Fix: cite ADR-0066 D1, ADR-0066 D2 and R0518 spec §8, in both places.

**2. BLOCKING (§6.4): "the test-only deferred schedule of ADR-0066 (`am_bus_den_defer`)"** in D5. ADR-0066 neither defines nor names it; it comes from R0518's spec §6 T5 and §8 and its Gate 3 notes (R3). Fix: attribute it to R0518 spec §6 T5 and §8.

**3. NOTE:** the record-overflow flag credited to "ADR-0066 R-DN1" (`0066:207`) — R-DN1 carries the rule, not the flag; cite R0518 spec §8 for the flag.

**4. CONDITION (§6.3, §14.4): ratified clauses changed but not in §Amends.** ADR-0063 D1 (2) (`0063:58–59`, "the audio sink's per-sample call, which moves to Paula's output process" — the call stays in the bus); ADR-0063 D1 (4) (`0063:83`, "one line behind" — the open prefix is computed at every barrier); ADR-0063 D1 (1) as amended (`0063:36`, names only Denise's wait); ADR-0066 D6 (`0066:127`, the by-name hash order); ADR-0066 D3's last sentence (`0066:100–101`, the audio partition closing on the wrap) and ADR-0063 R-SK7 (`0063:203`); ADR-0046 D6's host-mock bullet and obligation (2) (`0046:210–215`, `:233`, "at the tap instants"); ADR-0046 D2's "so the bus gains no new state". Fix: add each with replacement text, annotate at ratification.

**5. CONDITION: the sample ring's depth proven only on the host schedule; overflow site unnamed.** Deferred: a k-line step leaves k records pending (ADR-0066 D2: ≥ 577–1,155 for a maximal blit; the FIFO is 4096 for that reason, `am_machine.h:133`); producing two or more before delivering overflows 8. Cores: nothing said about the sample ring (ADR-0066 D3 sized the row ring as the queue's depth plus one). Overflow: production at (i) runs inside `bus_den_close`, void, before the chipset tick (`am_bus.c:104`). Fix: delivery after each record's processing in the wait; the ring depth on cores as a function of the queue depth; name the flag and how each production point surfaces it.

**6. CONDITION: the reset-only digest list has no stated bound and drops silently** (`am_machine.c:886`, `:942`); two digests per record; "one machine reset per step" does not bound `am_machine_reset` calls between boundaries (API caller, the board's /KBRST in `on_frame`, `0066:53`). Fix: state the bound, overflow a status error.

**7. CONDITION: the release document is stale** (item 2 "one line later", item 3 "leaves the bus process's state", Gates row 1). Fix: align.

**8. CONDITION (§15.6): the ring's ownership split.** Spec §1 puts `ring_r` in `am_paula_t`, so the bus would write Paula's struct. Fix: ADR-0066 D3's split — slots and write index Paula's, read index the bus's, in `am_bus_t`.

**9. NOTE:** D3 (ii) "after the boundary's wait" puts it inside `if (k > 0u)` (`am_machine.c:924–935`); make it unconditional, before the first barrier.

**10. NOTE:** R-PA2 has no trigger; give it one.

**11. NOTE:** one sentence each: (iii)/(iv) cover "every pending record and the open prefix"; the rule in `am_bus_audio_attach/_detach` themselves (`am_bus.c:862–884`) or a statement that they are not used on a composed machine; the board's /KBRST calls `am_machine_reset` inside `on_frame`, so (iv) calls `am_bus_deliver_samples` inside `am_bus_deliver_rows` — harmless (ring empty, cck 20 holds no tap), state it; a step failing mid-line skips (ii).

**12. NOTE:** spec §4 lists T6 before T5.

Boundaries: §14.2/§14.3 kept; §14.4 sink timing changes (finding 4); §15.6 ring split (finding 8); §16.2, §16.3 kept; §4.4 holds subject to finding 6. To re-attempt: repair findings 1 and 2 (and note 3) and apply conditions 4–8.

---

## Dispositions (applied in revision 3)

| # | disposition |
|---|---|
| 1 | Accepted: D2 and the release document cite ADR-0066 D1 (serial, stamps, reset appends), ADR-0066 D2 (the close) and R0518 `specs/denise_process.md` §8 (the pool) |
| 2 | Accepted: D5 attributes the deferred schedule to R0518 spec §6 T5 and §8 |
| 3 | Accepted: the flag cited to R0518 spec §8, the rule to R-DN1 |
| 4 | Accepted: §Amends adds ADR-0063 D1 (1), (2), (4) and R-SK7; ADR-0066 D3's last sentence and D6; ADR-0046 D2's "no new state" and D6's mock bullet and obligation (2) |
| 5 | Accepted: production and delivery alternate per record at every production point; the ring depth on cores is 4 × (queue depth + 1); a ring overflow sets a sticky flag on `am_bus_t` that the clock, `am_machine_line` and `am_machine_reset` return as `AM_ERROR_CAPACITY` |
| 6 | Accepted: the reset-only digest list is bounded (128 digests, 64 reset-closed records between two barriers) and its overflow is `AM_ERROR_CAPACITY` |
| 7 | Accepted: the release document aligned |
| 8 | Accepted: ring slots and write index in `am_paula_t`, the read index in `am_bus_t` |
| 9–12 | Accepted as worded |
