# R0555 — Gate 2, attempt 1: blind architecture review

- **Reviewer:** `gate-architecture-review` subagent, Opus 5.5 (`claude-opus-5-5`), effort high (read from `~/.claude/settings.json` by the reviewer). The repository's `.claude/settings.json` carries no model. No fallback was observed.
- **Reviewed:** branch `r0555-gate0` at `3e74587b`:
  - ADR-0085 rev 1;
  - Manifest v2.2 against v2.1, and the covering note;
  - F1–F13, the prototype patch, the cited ADRs and the code.
- **What it ran:** it modified no file; one scratch measurement (`sizeof`) was compiled against the prototype tree's headers.
- This file is the reviewer's verdict as returned, recorded by the session (Opus 5.5). The text is condensed only in layout: every finding, citation and fix is kept.

**VERDICT: FAIL** (a recommendation; approval is Francesco's).

## What is genuinely new

1. A core-0 wait on core 1 inside a line, at a `CLXDAT` read.
2. Collision bits that enter `CLXDAT` at a read instead of at the step boundary, which changes the barrier hash.
3. The step at which the sinks receive their callbacks depends on core 1's progress, gated by marks and a hold.
4. E-PRES-FULL becomes a wait on core 1.
5. A new publication point in the board driver (`ks_boundary`).

A new ADR and a Manifest revision are both required (§6.3, §7.5).

- **Priority order (§7.3):** the performance gain is real (F11). But scanline determinism (§4.4) sits above the whole order, and B1 breaks it for any program that reads `CLXDAT`.
- **Boundaries:**
  - §14.2: `am_memory` → `am_bus`, with precedent (`am_bus_drive_sense_bits`, `am_memory.c:615`);
  - §15.6: the accumulators' third writer now runs inside the clock;
  - §16.2 / §16.3: the timing of the sink callbacks now depends on core 1, which is declared;
  - §14.4: the HAL change stays inside the HAL.

## BLOCKING

**B1 — D2.3's equivalence proof is false. On cores the result depends on timing, which violates §4.4.**

- D2.3 claims (`0085:81`) that at the read Denise "can have replayed at most line U+1 … the last published record is B's S+k-1". That is false.
  - Records are closed and handed over **inside** `enter_one_cck`, at every line wrap (`am_bus.c:109-122` → `bus_den_hand_over`, `:1297-1325`).
  - A `CLXDAT` read later in the same step follows the closes of U+2, U+3, ….
  - The host serial schedule replays those inline (`am_bus.c:1325`). Cores publishes them (`:1321`), and Denise may already have replayed them.
- Denise's fold moves U+1… into `due` (`am_denise.c:2238-2251`). `den_take_merge_body` applies the serial bound only to `last`, never to `due` (`am_denise.c:2352-2367`).
- So `take(U)` returns bits of lines after U:
  - on the serial schedule, deterministically and differently from v2.1;
  - on cores, depending on Denise's progress at the moment of the read. That violates §4.4 and contradicts the Manifest's own claim (`v2.2:15`, `:1977`).
- ADR-0066 D4's equivalence rests exactly on "never beyond S+k−1" at take time (`0066:150`).
- Also: D2.1's "On the serial schedule it still replays the records there (`am_bus_den_wait`)" (`0085:65`) describes the deferred test schedule, not the serial one.
- **Fix:**
  - (a) per-serial collision deltas (ADR-0080 Alternatives 2's delta ring), so that the take is bounded by U on `due` too; this amends ADR-0066 D4's accumulators, so D2.6 ("not changed") falls;
  - or (b) make the read's bound `den_serial − 2`, evaluated at the read. That is deterministic, because Denise cannot pass `pub = den_serial − 1`, but it returns bits earlier than v2.1. It changes D1.2, §17.6 and the covering note, and needs Francesco's decision.

**B2 — D5 (E-PRES-FULL on cores) re-enters `am_bus_deliver_rows` and corrupts the row stream.**

- A full row log is always reached from inside `am_bus_deliver_rows` (`am_bus.c:1566-1576` → `bus_pres_push_row:1506` → `bus_pres_make_room:1482`), with a row peeked from Denise's ring and not yet released.
- D5.2 waits, then calls the drain. D4.4 (ii) calls `am_bus_deliver_rows` before delivering any row (`0085:134`).
- The nested call peeks the same row and finds the log still full. Because `draining` = 1, its `am_bus_present` returns at once.
- So it raises `den_record_overflow` and releases (drops) every row in the ring (`am_bus.c:1575`). The outer call then pushes a stale copy and releases a second slot.
- Also unspecified: whether the hold is set after the D5 drain. That decides the exporter's partition for a long step that crosses a field end.
- **Fix:**
  - specify the D5 drain without `deliver_rows`: deliver the log rows with serial ≤ the mark's close first, then move rows in order;
  - state the hold afterwards;
  - add the rows-full-on-cores case to T-PFULL.

**B3 — The hold rule is inconsistent with the "wait-everything" drains; the audio attach/detach is not covered.**

- D4.4 (ii) returns after any group with a field end, unconditionally (`0085:138`), while D4.6 says those drains deliver "every group" (`:146`).
  - So on a display detach with a field end pending, the later rows go to the new sink.
  - D4.6's "256 < 262 lines" uses NTSC's field length (PAL is 312), and contradicts D4.2's own U_c ≤ 2P+1.
- `bus_audio_change` has no cores drain (`am_bus.c` about `:937-941`). Samples behind unreplayed marks are not delivered to the outgoing sink, which breaks ADR-0067 D3 (iii).
- The exporter's final audio detach (`refexport.c`, after the loop) runs with the hold cleared (D4.5, `:144`). It writes a timing-dependent tail of samples, so the raw audio cannot be `cmp`-identical to serial, contradicting D10.2 (`:211`).
  - The prototype was exact only because its hold was not cleared at a detach (patch lines 99-101, 128).
- **Fix:**
  - a per-caller table: reset, the hold return applies; display and audio attach/detach, wait for `den_serial − 1` and deliver everything to the old sink;
  - then restate D10.2 consistently: raw audio compared on the serial run's prefix, or the hold kept at the final detach.

**B4 — `pres-full` contradicts ratified texts not in the Amends table, and contradicts Manifest v2.2 itself.**

- The ratified texts:
  - ADR-0072 Q4 as amended: "ADR-0080 may not place it after" the chipset tick (`0072:156`);
  - ADR-0079 D2.5: "must not place the wait after the chipset's tick or inside the row delivery" (`0079:152`);
  - ADR-0083's annotation: E-PRES-FULL is "not a wait on another core" (`0072:158`);
  - ADR-0084 D14's register row for R-PRES-FULL.
- Manifest v2.2 says the line has "one" cross-core wait (`v2.2:1979`).
- The collision-lock wait taken by the `CLXDAT` read is also missing from D9.3 and from the Manifest.
- **Fix:** list every amendment and widen the Manifest's exception list (the `CLXDAT` read, with its lock; a full log during the row or sample delivery), or drop `pres-full` for another design.

**B5 — Manifest v2.2 reintroduces a premise a ratified ADR withdrew (§6.4).**

- The text: the full-queue wait sits "at a line's opening — a barrier — as in v2.1" (`v2.2:1979`).
- v2.1 says no such thing.
- ADR-0079 withdrew exactly this wording, as "a second synchronisation point, not a barrier (ADR-0063 D1)" (A-Q2; `0072:156`), and Francesco chose not to write it into the Manifest ("Manifest: (a)").
- **Fix:** ADR-0079's wording, put to Francesco explicitly.

**B6 — Citations and text that do not carry their claims (§6.4).**

- The Manifest says the OR happens "at the first `CLXDAT` read or reset" (`v2.2:1977`; also `:15`), while ADR D2.2 (b) says no reset calls it (`0085:75`).
- D7.1 says the publication is "non-blocking as ADR-0084 D6.2 requires of the cut: it cleans" (`0085:172`), while D6.2 says "no clean" (`0084:177`).
- D4.5 cites "(ADR-0072 D8, C-PRES-2WRAP)" (`0085:145`). C-PRES-2WRAP is "not opened" and is about Form C (`0072:139`); it says nothing about the serial drain.
- D6.1's "which the goldens already carry" (`0085:162`): ADR-0069 records no case (a) on the titles (`0069:245`).
- **Fix:** correct each one.

## CONDITION

- **C1 — The OFF build's machine size changes.** `clx_due` and `clx_due_set` in `am_bus_t` take it from 1,486,032 to 1,486,064 bytes (measured). The ON build stays at 5,060,736, absorbed by padding.
  - Correct D4.1's "size unchanged", and the pins: `main.c:242`, `mmu.h`, `test_disk_drive.c`.
  - The mark ring as a `{uint64; uint32}` struct is 32 KB, not 24 KB.
- **C2 — No failure channel for a stall at the `CLXDAT` read.** `machine_merge` returns unmerged on a stall (`am_machine.c:335-337`), and the read path discards the status (`am_memory.c:485`). The 68000 would read an unmerged value and clear it. Specify the R-DN1 capacity channel (the clock fails) plus the stall record.
- **C3 — Manifest contradictions not listed:**
  - "the machine's only synchronisation point" (`v2.2:1969`);
  - "its own state with the merge applied" (`:1971`);
  - "exactly one dependency" (§13.5, `:1537`);
  - §17.6's E1 justification, "no bit enters CLXDAT between a read and the barrier" (`:2037`);
  - "record queue" defined nowhere (Appendix A);
  - the sinks bullet's "grouping" and "up to the queue's depth later" (`:1980`), which contradict D4.2's 2P+1 and long-step groups;
  - the revision entry's section list omits the new bullet.
- **C4 — Amendments not listed:**
  - ADR-0066 D7 (13)/(14) and ADR-0068 D8: `machine_merge` is pinned in `am_machine.c` (`check_denise_process_structure.sh:277-296`);
  - ADR-0072 D8's FIELD-and-marker coincidence premise;
  - ADR-0072 R16 (a) (the sink call sites, `check_component_observation.sh:2554`);
  - ADR-0081 A1-18 (in the W image the worker does wait for core 0) against D9.2;
  - ADR-0067 D3 (iii);
  - ADR-0066 D1's by-name list (`clx_due`, untouched by any reset).
- **C5 — The exporter can diverge after a case (a).** `ev_field` is in the cores build only (D6.1). After a case (a), the serial and cores exporters apply events at different points. Register it, or put `ev_field` in both builds.
- **C6 — D8.3 loosens R-SPEED-SPOOKY.** It drops `T_P ≤ B`. Under F11, `T_P` = 96,000 is the pacing and shows core 0 keeps up. Keep it beside `W_P = 0` and `D_1 ≤ B`.
- **C7 — D10.4 is the option Francesco refused.** "Valid iff `fqw > 0`" is ADR-0081 A-Q3's option (a), which he declined (`0081:516`). Put it to him as a question, not as Amends row 15. State that no board sitting exercises the new waits.
- **C8 — An undeclared loss of coverage.** Under v2.1 the per-boundary mask hash compared Denise's collision results, serial against cores, on every line. Under v2.2 nothing of that computation is compared on the acceptance set. Declare it (D1.3, D10, the covering note).
- **C9 — The mark-ring bound must be re-derived.** "Replayed-but-undelivered only behind a hold" is false: long steps leave partially replayed groups.
  - Re-derive the bound over groups, including D5's intra-step marks.
  - Make the drain's `smp_r != smp` comparison wrap-safe.
  - Specify the push and drain predicate (`den_cores` against `started`) through the K instrument's S fields, and the initial values at cores start.
- **C10 — Q2 is already answered.** Francesco accepted it on 2026-11-08: "ok la accetto come differnza dichiarata" (`gate0_findings.md:400`, `be5a29d7`). ADR D7.2, Q2 and R-PRES-F13 still show it open. F13's "phase reference" item is not carried.
- **C11 — D7.1's clean at a line boundary.** Address the B1-HANG history (ADR-0084's level-1 fix, R-HOOK-L2 still open) and the HAL pins (R16, R18) that `ks_boundary` touches.
- **C12 — The D10 comparison rules.**
  - Require the cores barrier stream to be at least as long as the serial one, with a bounded excess.
  - Compare the S and END lines.
  - Name the Oracle runs that have no injected delays.
- **C13 — D9.3's list of waits inside `enter_one_cck` omits `lock`.**

## NOTE

- **N1:** the stated reason for leaving `clx_due` out of the hash is inexact: after a machine reset it is not `den_serial − 2`. Determinism is unaffected.
- **N2:** D2.2's "pins the two call sites to one" is garbled. The deferred schedule under D2 is unstated (it is exact).
- **N3:** `tools/research/run_guest_hash.c:80` folds `clxdat`, so its values change.
- **N4:** `AMINDS_CORES_K_ALLP` must enter CS10's `-D` sets and refusals.
- **N5:** "removed by v2.2" (`v2.2:1979`): a constitution states that the waits are no longer required; it does not remove them.
- **N6:** ADR-0080 D4.6's ring bound holds under D4 only if the log never stays full. Tie it to B2's fix.

## Re-attempt

B1–B6 are to be resolved in a new Gate 1 revision of ADR-0085, Manifest v2.2 and the covering note. B1 option (b) and B5 need Francesco's decision.

## His decisions on the review (2026-11-08)

- **B1, verbatim:** *"R0555, B1: (b)"*. The read's bound is `den_serial − 2`, evaluated at the read. A collision becomes readable earlier than under v2.1 only in reads made inside a step that closed lines before the read; this is disclosed in Manifest v2.2 §17.6 and ADR-0085 revision 2.
- **B5:** not asked anew. Revision 2 removes the sentence and writes nothing about the full-queue wait into the Manifest, following his decision of 2026-10-11 on ADR-0079 ("Manifest: (a)").
