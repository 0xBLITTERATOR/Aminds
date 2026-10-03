# ADR-0070 revision 3 — blind Gate 2, attempt 3

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-04 against the ADR at `3191617c`; findings formed before reading attempts 1–2. Recorded verbatim below, followed by the dispositions.

---

**Recommendation: FAIL.** One finding is blocking and its fix is small. Six conditions and twelve notes go into revision 4. The design holds: the board's loop and the exporter's loop meet the same boundaries, from the same initial state, in the same order (tick, hook, events, recovery, /KBRST, `model_hash`, barriers). The `[BH]` fold is a pure function of the barrier stream on both sides. Approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (`claude-opus-5-5`). The configured effort is `high`, read from `~/.claude/settings.json` (`modelSettings`). The Machine Timing override does not apply: that phase closed on 2026-08-24. No fallback was observed. I edited nothing. I formed my findings before reading attempts 1 and 2.

## What is genuinely new

1. **A board-side barrier hash.** A line is attached on the board for the first time. Barriers run after every boundary callback, and the hash leaves the board as one fold per field.
2. **A change to a ratified HAL unit.** ADR-0068's input port gains a record sink (§6.3, §14.4).
3. **A transport contract.** The `[BH]`, `[BI]`, `[BK]` and `[BM]` lines, a 512 KiB RAM buffer, and the never-block / drain-wait policy.
4. **A replay path.** The board's capture becomes an exporter script. A `src/hal` record unit is linked into `tools/`, and the exporter's 4,096-event cap is lifted in both builds.

No machine state is new; `src/machine` is unchanged. An ADR is required because the release changes a ratified HAL interface, amends ADR-0068 and ADR-0069, and supersedes frozen specification clauses. ADR-0070 is that ADR.

**Priority order (§7.3, v2.0).** I used the current order (Historical Fidelity, Architectural Correctness, Performance, Maintainability, Reproducibility, Development Convenience), not the v1.3 order named in the brief.
- Scanline determinism, which stands above the order, is what this release measures.
- Architectural correctness is sound except for B1, C2 and C3.
- Performance is protected: hashing stays in a diagnostic image.
- Readable text `[BI]` lines are traded against bandwidth, and that trade is declared.

**Boundaries.**
- **§14.2:** respected. `guest.c` already reads `m->timing.*` (`guest.c:833, 846`). `main.c` and `kbd_input.c` reach the key and the line terms through `guest.h` accessors.
- **§14.3:** not touched.
- **§14.4 / §6.3:** touched by the record sink, which is declared.
- **§15.6:** the board's `am_line_t` is owned by `guest.c`. `model_hash` has one writer (`main.c`) and `pub_*` has one writer (the sink). Machine-state ownership is unchanged.
- **§15.7:** engaged and not named (N8).
- **§16.2:** the shared unit can be tested on the host.
- **§16.3:** the sink is an explicit callback and the kind codes are pinned by a static assertion. The `guest.c` → `main.c` buffer path is not specified (N9).

## Findings

### B1 — BLOCKING: fact 5's "equals at every boundary" is false when one step crosses two field wraps

The claim (ADR lines 36, 134-135) is that `s->field` "equals the board's `fields_closed` at every boundary on the host schedule". The alternative "Keying the exporter's events on the watch. Not needed" (lines 213-214) rests on it.

What the code and the ratified record show:
- **The exporter counts once per advance.** `on_frame` only sets a flag (`refexport.c:147`). `s->field` goes up once per advance that saw at least one `on_frame` (`:465-467, :484`).
- **The bus counts every wrap.** `fields_closed++` runs at each wrap (`am_bus.c:111-114`). Fact 5 cites `am_bus.c:1375-1379`, which is the `on_frame` site only.
- **Two wraps in one step are legal.** Ratified ADR-0066 D2 (`0066:96`) calls a maximal nasty blit, "at least 577–1,155 line ends in one step", "a legal program".
- **The cited test does not cover it.** R0521's T7 counts `on_frame` calls (`g_frames++`, `test_complete_hash.c:176`), not `s->field`.

**Effect.** After such a step, every later `[BI]` event keyed (F, L) misses `refexport.c:407` (`frame == s->field`) and is applied one field late:
- The E line prints `s->field`, so D6's "each at its key" check still passes.
- `[BK]` does not fire, because the key jumped forward rather than rewinding.

The result is a false divergence, which D6 classes as a blocking defect.

**Fix:**
- `guest.c` emits `[BK]` (or a distinct marker) when a boundary's field count exceeds the previous boundary's by more than 1. The tool truncates there, as it does for a rewind.
- Widen R-0070-KV and Decision (d), and add a T3 case with a step that crosses two wraps.
- Restate fact 5 with the exception (ADR-0066 D2) and cite `am_bus.c:111-114` for the counter.
- Re-reason the "Not needed" alternative.

### C1 — The new `ks_drain` wait must feed the audio producer and the governor

ADR-0056 requires the producer to run in "every wait the HAL owns" (`0056:69-70, 444`). D4's wait (lines 120-127) does not say that it does. A long stop also needs the governor re-anchor that the house applies to stops longer than one field (`main.c:2338-2353`, ADR-0059 D3).

**Fix:** each iteration of the wait calls the wait hook (`hal_wait_cb`). A wait of at least `AM_KS_FIELD_US` calls `gov_prime`.

### C2 — W is not a proven bound, and a full buffer has no defined behaviour

"The queue's 4,096 entries" bounds the queue at one instant, not the pops across 32 boundaries.

- **Decodes refill the queue between drains.** Events can arrive outside `ks_drain`: in `ks_field`'s SD write-through after the port boundary (`main.c:2534` → `hal_wait_cb`, `main.c:343-347`), and in the governor's and the framebuffer's waits. They are popped at the next boundary in the same 32-step interval.
- **The margin is already thin.** At 26–30 B per line the ADR's own formula gives about 220–254 KB, against W = 262 KB.
- **"The sink never blocks" leaves overflow undefined.** A dropped `[BI]` line that is still folded into `pub_digest` reads as a divergence, not as a damaged capture.

**Fix:**
- Define what happens when the sink finds the buffer full: count the overflow, count the record in `bi_count` anyway (so the tool says "damaged"), and flag it on `[BH]`.
- Re-derive W including the decode windows outside `ks_drain`, or drop the claim "cannot overflow".

### C3 — D6's script truncation: wrong units, and lines no `[BH]` vouches for

- **Wrong units (line 147).** "Keys below field n + 2" mixes `fields_closed` units with the partition index n. With two or more partition merges, which D6 itself anticipates, events of compared fields are cut off.
- **Unvouched lines.** `[BI]` lines after the last `[BH]` that vouches for them are kept. A line cut by the power-off either fails the parse (malformed is an error, `refexport.c:330`) or parses as a different event.

**Fix:** the script is exactly the `[BI]` lines before the `[BH]` line of index n (and before the first `[BK]`), all checked by `bi_count`/`bi_digest`.

### C4 — The instrument's guard is incomplete

D5 changes both builds' parser again. ADR-0069 D9 named the guard for that instrument: "the `RX_FAULT` builds, the Oracle's broken-build tests and R0508's `test_refexport` unchanged in result" (`0069:325-326`). D9's Gate 4 (lines 191-192) omits the first two.

**Fix:**
- Add both to D9's Gate 4.
- Also list the board-side guard scripts whose text D2 and D4 touch: `check_uart_overrun.sh` (3), `check_input_integration.sh`, `check_kbd_reset.sh`, `check_input_boundary.sh` (3)/(7). Each must give the same result with the option ON and OFF.

### C5 — §Amends scope

- **R0520 `hal_boundary.md` §2.** The ADR says it is superseded "for the hash image" (line 231). But D3 changes `am_input_port_t` in every image, as the Consequences (line 220) say. §2 is superseded for all images.
- **The swap refusal (D1) is not declared.** For the hash image it amends ADR-0068 D5 ("then the disk change and the write-through, unchanged", `0068:389-390`) and R0520 §3 ("as today").
- **The no-push sentence is ambiguous.** D3 (line 90) can be read as adding "no port push" to all of ADR-0068 D3's callbacks. ADR-0068 admits pushes from decodes inside a wait hook during a callback (`0068:222-226, 329-331`). Scope the prohibition to the sink.

### C6 — Register

- **R-0070-TX:** the trigger "stalls large enough to matter" is not concrete. Suggested: `in_refused > 0` or `bh_waits > 0` inside a compared window, or `bh_max` ≥ 19,967 µs.
- **R-0070-KV:** "before enough fields" should read "before 3,000 fields".
- **R-0068-BOARD:** restate its owner (R0522). Dispose of ADR-0069's two notes on it: the models' initialisation point is covered by D9, the ROM identity by D6's prefix check.

### Notes

- **N1.** A `[BH]` line is about 80 B, not 66 (the columns as specified), so about 4.0 KB/s. A moving mouse then needs about 120 % of the link.
- **N2.** D7's "t= 10–20 s" is true but uncited; cite `releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting2.md:36`. If the first cost run writes to the disk, the second run's workload differs. The bench image prints no `[BM]`, so this cannot be checked afterwards.
- **N3.** D6 says both "reports ambiguous" and "PASS with n". State what the tool outputs when a `[BK]` is present.
- **N4.** These three statements disagree: D2's "none of this is compiled … cost unchanged", the Consequences' "a cost below measurement", and D9's "no hash code in the image". The sink field and its NULL tests are compiled into every image.
- **N5.** The alternatives cite "(Gate 0 G1)" for "for each block". G1 says "about a quarter of the time"; the per-block claim is in `gate0_research.md:40`.
- **N6.** D9's float/double check must ignore comments. Comments in `src/machine` contain "double" and "floating" (`am_cpu.c:138`, `am_paula.c:110`).
- **N7.** The formatter's domain is undefined. `push_key` accepts any kind (`am_input_port.c:102-108`), including `AM_KBD_EV_RESET`. STATUS codes above 1 are refused by the parser (`refexport.c:212`). The bridge emits neither (`am_input_bridge.c:107-130`), but T5's "full argument range" cannot pass for STATUS. Define the domain, and what the sink does outside it.
- **N8.** Name §15.7 in the boundaries analysis ("observation must not modify execution behavior"). The buffer waits can cause input refusals in this image; R-0070-TX is the disclosure.
- **N9.** For the specification: how `guest.c` appends `[BH]`/`[BK]` to `main.c`'s buffer (a new dependency; §16.3); one barriers call completing two partitions; the initial "previous key" for `[BK]`; who consumes `on_barrier`.
- **N10.** The swap-refusal print must sit outside the port boundary (after `am_disk_select_take`). Then D3's "no UART stall inside the port's boundary" stays true. Today neither the observer nor `gov_prime` prints anything.
- **N11.** "Minus the last" in n is redundant: a `[BH]` line counts as complete only if its check passes, and it follows every `[BI]` line of its field. It costs one compared field.
- **N12.** Decision (e) gives the guard for changing the Reference build's parser but not the reason (one parser, ADR-0069 D9). Optionally, annotate ADR-0063 D5's board clause as implemented by ADR-0070 at ratification.

## Overlap with attempts 1 and 2, and whether their dispositions were applied

- **Applied correctly:** attempt 2's B1, C2, C3, C6, N8–N11, and attempt 1's B1, B2 and C14.
  - The publication-fold claim now matches its source: R0521's Gate 3 rendering R2 is real, and no frozen test pins the fold.
- **Applied, but carrying a defect:**
  - Attempt 2's C1: W adopted without checking the refill path (my C2).
  - Attempt 2's C4: the marker misses forward jumps (B1).
  - Attempt 2's C7: the units problem (C3).
  - Attempt 2's C8: the scope of the §2 supersession (C5).
  - Attempt 2's C9: the TX trigger is still vague (C6).
  - Attempt 2's N1: fact 5's derivation, carried into B1.
  - Attempt 1's C12: the G1 cross-reference is imprecise (N5).
- **Unsupported claims introduced by a disposition:** two.
  - "So the buffer cannot overflow" (from attempt 2's C1) rests on an unsound bound.
  - "At every boundary" in fact 5 is contradicted by ADR-0066 D2.
  - Every other new citation I checked file:line holds.

## Gate 2 verdict (recommendation for Francesco's approval)

**FAIL**, on B1 alone. Its fix is one marker rule, a T3 case and the restated fact. Apply C1–C6 in the same revision 4: C1, C2 and C3 change what is built, C4–C6 are text. Final approval rests with Francesco.

Files reviewed (main ones):
- `/home/francesco/projects/Aminds/docs/adr/0070-board-hash-against-host-run.md`
- `/home/francesco/projects/Aminds/docs/adr/0066-denise-process.md` (line 96)
- `/home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md`
- `/home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md`
- `/home/francesco/projects/Aminds/docs/adr/0056-audio-dma-delivery.md`
- `/home/francesco/projects/Aminds/tools/refexport/refexport.c`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`
- `/home/francesco/projects/Aminds/src/hal/am_input_port.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/uart0.c`
- `/home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/specs/hal_boundary.md`
- `/home/francesco/projects/Aminds/releases/R0521_Exporter_Record/tests/host/test_complete_hash.c`
- `/home/francesco/projects/Aminds/releases/R0522_Board_Hash/docs/gate2_blind_review_1.md`
- `/home/francesco/projects/Aminds/releases/R0522_Board_Hash/docs/gate2_blind_review_2.md`

---

## Dispositions (applied in revision 4)

New facts checked before writing: `am_bus.c:109-114` (the counter at every wrap), `refexport.c:463-467` (`s->field` once per advance with `on_frame`), `gate0_research.md:40`, `gate4_sitting2.md:36`, ADR-0066 D2's "a legal program".

| # | disposition |
|---|---|
| B1 | Accepted: fact 5 restated with the two-wrap exception (ADR-0066 D2; the counter cited at `am_bus.c:109-114`); `[BK]` also on a field-count jump above 1; R-0070-KV and Decision (d) widened; a T3 case; the "keying on the watch" alternative re-reasoned |
| C1 | Accepted: the `ks_drain` wait calls `hal_wait_cb` each iteration (ADR-0056) and `gov_prime` after a wait of at least one field (ADR-0059 D3) |
| C2 | Accepted: W stated as a sizing, not a bound; a full buffer drops the line, counts it in `bi_count` (damaged, not divergent), counts `bh_drops`, flags the `[BH]` line; "cannot overflow" withdrawn |
| C3 | Accepted: the script is exactly the `[BI]` lines before the `[BH]` line of index n, all vouched for |
| C4 | Accepted: the `RX_FAULT` builds and the Oracle's broken-build tests in Gate 4; the board-side guards giving the same result ON and OFF |
| C5 | Accepted: R0520 §2 superseded for all images; the swap refusal amends ADR-0068 D5 and R0520 §3 for the hash image; the no-push rule scoped to the sink |
| C6 | Accepted: R-0070-TX's trigger concrete; R-0070-KV "before 3,000 fields"; R-0068-BOARD's owner restated, ADR-0069's two notes disposed of |
| N1–N12 | Accepted: ≈ 80 B `[BH]` (≈ 4.0 KB/s, mouse ≈ 120 %); the cost window cited and the boot-write caveat; the tool's output with `[BK]`; the three cost statements aligned; G1's citation corrected; the float check ignores comments; the formatter's domain and `unsupported`; §15.7 named; N9's items to the spec; the refusal print outside the boundary; "minus the last" dropped; Decision (e)'s reason (one parser) |
