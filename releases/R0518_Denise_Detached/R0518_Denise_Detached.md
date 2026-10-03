# R0518 — Scanline Skeleton, step 2: Denise detached onto the line record

**FROZEN 2026-10-03.**

**OPENED 2026-10-03 at Gate 0.** Manifest v2.1 §17.3 (Denise composes line
N during N+1 from the bus process's publications; her collision bits enter
barrier N+1 under Erratum E1), ADR-0063 D1 (3), D2 (a)–(b), D4 (b)–(c);
Roadmap v2.1 §9B *Scanline Skeleton* ("Denise detached, composing line N
during N+1 from the publications"). Decision 4 of R0516's seven: **ADR-0066,
Denise's process**, drafted by this release and taken through a blind
Gate 2 before Gate 3.

## What this release does

1. **The line record** (ADR-0063 D2 (a)–(b) as ADR-0066 amends it), keyed
   by a bus-owned monotonic serial and stamped per colour clock with a
   phase: the plane-1 landings with their six `bpl_dat` words, every
   `am_chipset_custom_write` to ADR-0054 D1's whitelist (a `BPL1DAT` entry
   carrying the six live words) from the Copper, sprite DMA and the CPU,
   and the resets — appended by the bus process at the clock they happen.
   (R-SK11, the memory write streams' attribution, is **not** closed here:
   it moves to R0521.)
2. **Denise's process**: `den_tick`'s composition — playfield, sprites,
   priorities, collisions (ADR-0037, ADR-0038, ADR-0039, ADR-0051,
   ADR-0053; ADR-0054's quiet runs kept, its deferred run and flush
   retired) — executed over the record of line N at the line's close, from
   the record alone (no live register, no live `bpl_dat`), delivering the
   row at once with the record's stamps and publishing the line's
   **collision delta** with each bit's order key.
3. **The merge gains its first member** (ADR-0063 D4 (b)): Denise's delta
   into `CLXDAT` at barrier N+1, bits older than a reset carried in the
   records dropped, E1's partial clear kept.
4. **Nothing else moves**: Paula's output, the HAL-side models, the hash's
   field list stay as R0517 left them (the hash gains the record's digest
   and excludes Denise's buffers, per ADR-0063 D2 (e)).

## Gate 0 — what has to be established before the ADR is drafted

- The complete list of what `den_tick` reads live today (`am_chipset.c`:
  the `den_*` readers, `den_load`, `den_input_select`, `spr_sr_*`, the
  collision LUTs) — R-SK1 of ADR-0063, fixed here against ADR-0054 D1's
  whitelist, node by node.
- How ADR-0054's deferred run (the pending run and its landing log) maps
  onto a record consumed one line later: what the "first observation or
  input change" trigger becomes when the only observer is the barrier.
- The display sink's contract (ADR-0037 D5, C3: the borrowed line valid one
  line time) under a one-line lag: `on_line` fires one line later; the
  exporter's rows and the board's framebuffer path consume it unchanged.
- The hash: Denise's buffers leave it (`den_*`, `spr_sr_*`, `spr_out`, the
  LUTs), the record's digest enters.

## Gate 0 evidence gathered while the ADR is under review

- `docs/reset_scan/`: **no `RESET` instruction and no machine reset** in
  any of the three golden runs (0 in 77 M, 95 M and 359 M steps) — ADR-0066
  D3's `RESET`-stamp disclosure has no instance in the acceptance set.
- R-DN2's sweep: six harnesses call `am_chipset_denise_sync`
  (`tests/machine/test_denise_{sprites,quiescence,collisions,trace,playfield}.c`,
  `test_timing_master_clock.c`); their replacement is the test-only
  continuation of ADR-0066 D7.
- Callers of `am_chipset_display_line` outside `reference/` (for Gate 3,
  where the accessor is retired for the new machine): `src/machine/am_bus.c`
  (the hook — becomes `am_bus_deliver_rows`), `src/machine/am_chipset.c`
  (the definition), `src/hal/rpi4/main.c` (a comment only — no call), and
  six harnesses under `tests/machine/` with nine calls
  (`test_denise_quiescence` 3, `test_interlace_timing` 2,
  `test_denise_sprites`, `test_denise_playfield`, `test_denise_trace`,
  `test_display_sink` 1 each; `test_audio_output.c` mentions it in a
  comment only) — each re-homed to a test-only ring reader at Gate 3;
  ADR-0066 R-DN2 lists the complete sweep and the §36.2 rule for frozen
  release tests.
- `specs/denise_process.md` drafted and kept at the ADR's current revision,
  to be finalised at ratification; **it supersedes R0517's `line_loop.md`
  §1, §2, §3 and §5 for the new machine** (the hashed and exported line index
  becomes the serial).

## Acceptance (Gate 4)

ε = 0 kept: the three titles' F lines identical to golden; `oracle frames`
and `progress --epsilon 0` PASS; two runs identical at every barrier;
`CLXDAT` semantics under the delta rule covered by this release's own
suite (collision produced at clock c of line N, read before and after
barrier N+1, with and without a reset between); cost measured solo.

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-03** — the readers' list (ADR-0066 Context: inputs, own state, writers — from `am_chipset.c` 7600–9700 and ADR-0054 D1), the record's fields (D1), the one-line delivery (D3), the hash change (D6) |
| 1 | **ADR-0066 drafted 2026-10-03** (`docs/adr/0066-denise-process.md`); revision 1 FAILED its blind Gate 2 (5 blocking — the phase within a clock, the record queue, the reset window, the `BPL1DAT` entry, citations — `docs/gate2_blind_review_1.md`), revision 2 FAILED the second (2 blocking — a machine reset rewinds the timing; the first line after a reset starts at clock 1 — `docs/gate2_blind_review_2.md`); revision 3 FAILED the third (2 blocking — the image never reset after a machine reset; the delta queue not a bound, folded — `docs/gate2_blind_review_3.md`); revision 4 FAILED the fourth (1 blocking — one pending delta merged the latest line a barrier early; two accumulators and a wait at the barrier — `docs/gate2_blind_review_4.md`); revision 5 FAILED the fifth (1 blocking — the wait at a k-line boundary must reach S+k−2 — `docs/gate2_blind_review_5.md`); revision 6 FAILED the sixth (1 blocking — the first barrier hashes the bits after the reset filter — `docs/gate2_blind_review_6.md`); revision 7 **PASSED the seventh WITH CONDITIONS** (`docs/gate2_blind_review_7.md`), applied as **revision 8**; `specs/denise_process.md` after its Gate 2 |
| 2 | **DONE 2026-10-03** — blind Gate 2 of ADR-0066: attempts 1–6 FAIL, attempt 7 PASS WITH CONDITIONS (applied as revision 8); **RATIFIED by Francesco 2026-10-03** with its amendments to ADR-0063, ADR-0044, ADR-0037 (annotated inline) and R0517's spec (superseded note) |
| 3 | **DONE 2026-10-03** — `docs/gate3_implementation_notes.md`: the record, the replay, the ring, the delta and the merge as ADR-0066 D1–D7; renderings R1–R5 (test-only continuation and row reader, the deferred schedule, the 4,096-entry closed FIFO, `am_chipset_state_equal`); five corrections found by Gate 3's own runs; the R-DN2 sweep with each disposition (three shared Denise suites kept on the Frozen Reference — a recorded deviation from R-DN2's letter; R0517's `test_line_loop.c` replaced, not edited); NTSC refused, the suites' NTSC bodies fenced (R-DN5); `am_machine_t` 1,333,128 → 1,484,184 bytes, predicted then measured; board image `r0518-bench` built, boot check 40/0, 879,364 B |
| 4 | **DONE 2026-10-03** — `docs/acceptance_2026-10-03.log`: **ε = 0 on all three titles** — F lines identical to golden (12,800 / 12,000 / 6,000), Oracle `frames` and `progress --epsilon 0` PASS, two runs identical at every barrier (3,993,600 / 3,744,735 / 1,872,000); `test_denise_process` 35/0 (T1–T7, the deferred schedule included); `verify` PASS; the full `ctest` 188/0. **Cost, solo** (Capricorn One, the Reference's exporter then the new machine's, one at a time): **49.56 s against 57.99 s host time, +17.0 %** (20.7 % → 24.2 % of real time; R0517 was +2.3 %) — the record's appends and Denise's replay now run on the bus process's core, serially on the host schedule; residual **R-DN6** |
| 5 | **FROZEN 2026-10-03** |
