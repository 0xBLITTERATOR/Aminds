# R0518 — specification: Denise's process (**finalised 2026-10-03** at ADR-0066's ratification, revision 8; the implementation's renderings are in §8). **Supersedes R0517 `line_loop.md` §1, §2, §3 and §5 for the new machine: the hashed and exported line index is the serial; the merge is at the boundary's first barrier after the row delivery and the wait.**

> **[Extended by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** The text below is R0518's as frozen. For the new machine: §1's record also carries Paula's entry list (`pa_n`, `pa[16]`, `pa_digest`), §1's `reset_only` ("its only effective entry is the reset") applies to Denise's list only, and `am_bus_t` gains Paula's state (ADR-0067 D2); §2's barrier hash adds Paula's digest after the record digest and both digests per reset-only record (ADR-0067 D4); §8's pool carries Paula's entries in the same records, `am_bus_den_defer` and `am_bus_den_wait` keeping their signatures (ADR-0067 D2, D3).

## 1. Data structures (new machine, `src/machine`)

- **`am_denise_record_t`** — one line's inputs: `serial` (u64, bus-owned,
  monotonic), `frame`, `vpos` (the beam at the line's start), `first_hpos`
  (1 when the line starts at the timing's origin, else 0), `n_reg` and
  `reg[256]` (227 slot-bound + 29 outside the grid) of `{hpos:u8, phase:u8
  (ENGINE=0, CPU=1), kind:u8 (REG, LANDING, RESET_INSTR, RESET_MACHINE),
  select:u8, value:u16, seq:u16}`, `n_land` and `land[64]` of `{hpos, seq,
  words[6]}` (a `BPL1DAT` REG entry carries `words[6]` in a side array of **256**
  slots — the register-entry bound, since CPU and Copper `BPL1DAT` writes
  are slot-bound, not landing-bound; overflow → `AM_ERROR_CAPACITY`);
  `digest` (FNV-1a 64 over the entries in key order, finalised at close);
  `closed`; `reset_only` (set when a machine reset closes it: its only
  effective entry is the reset). Overflow of either array → `AM_ERROR_CAPACITY`, the step fails
  deterministically (never a dropped entry).
- **`am_denise_t`** — the process: the own-state fields moved from
  `am_chipset_t` (`den_*`, `spr_sr_*`, `spr_out`, the LUTs, `den_pf_quiet`,
  `den_spr_quiet`), the private image (`bplcon0/1/2`, `diwstrt/stop`,
  `colour[32]`, `clxcon`, `spr_pos/ctl/data/datb[8]`, `spr_armed[8]`), the
  working delta `clx_work` of the line under replay, the two accumulators
  `clx_due` and `clx_last` with per-bit maximum keys (`due` = the fold of
  every replayed line but the latest, `last` = the latest's own delta; no
  queue), and the **row ring** (host depth 2; cores the record queue's depth plus one) of
  `{frame, vpos, serial, units, colour[912], code[912], sprites[912]}`,
  outside the reset's reach.
- `am_bus_t` keeps `line_serial`, `last_reset_key` and the two records
  (`rec[2]`), untouched by `am_chipset_reset` and `am_bus_reset`; the
  chipset keeps the live Denise inputs the bus still needs (`bplcon0`,
  `diwstrt/stop`, `spr_pos/ctl`, `bpl_dat`). The ring: Denise owns the
  slots and the write index, the bus the read index.

## 2. The bus process's duties (ADR-0066 D1, D5)

- At every clock entry (`enter_one_cck`) at `hpos == 0` (a machine reset
  closes its record itself): **close** the open record (set `digest`, `closed`), hand it
  to the process (§3), open the next with `serial+1`, `first_hpos = 0`.
- Register write path (`am_chipset_custom_write`): for a select in
  `den_input_select`'s set, apply to the live copy where one exists, then
  append `{hpos, phase, REG, select, value}`; `BPL1DAT` adds `words[6]`
  taken after the case has stored `bpl_dat[0]`. Phase = `ENGINE` when the
  write happens inside `am_chipset_tick` before Denise's former slot (a
  flag the tick sets and clears around that span), else `CPU`.
- `bpl_tick`'s plane-1 landing: append `{hpos, ENGINE, LANDING, words[6]}`.
- Reset: the `RESET` instruction appends `{hpos, CPU, RESET_INSTR}` and
  sets `last_reset_key`; a machine reset (stamped before `am_timing_reset`)
  closes the open record as **reset-only** (Denise finishes the previous
  record's replay, then applies the reset alone: every `am_denise_t` field
  to its reset value, both accumulators included, the row ring excepted;
  no row), sets `last_reset_key`; the serial continues; the next record
  carries `first_hpos = 1`.
- `am_machine_line` steps until the open serial changes; then, for the
  boundary closing serials S..S+k−1: `am_bus_deliver_rows` (every produced
  undelivered row, serial order); the wait of §4; one barrier per closed
  non-reset-only serial in order — each hashes, after the serial: any
  reset-only digests of lower serials in order, its record's digest (by
  named field, side words included), the post-filter mask (§4; one u16,
  zero when nothing passed, at the first barrier; zero elsewhere), then the
  rest of the hash state (Denise's fields excluded).

## 3. The replay (ADR-0066 D2–D3)

`am_denise_replay(den, rec)`: if `rec->first_hpos == 1`, apply the CPU
entries stamped 0 first, in seq order (writes after `am_machine_init`
before the first tick); then for `h = rec->first_hpos ..
226`: apply ENGINE entries at h in seq order; `den_tick(h, rec->vpos)` (a quiet
run when permitted: no entry in the span, `h > 0`, both flags set, re-tested
each clock); apply CPU entries at h in seq order. Then the row from the current buffer (`den_line[den_cur]`, `den_units`),
stamped `(rec->frame, rec->vpos, rec->serial)`, is copied into the next
ring slot; `clx_last` is folded into `clx_due` (maximum key per bit) and
`clx_last` takes `clx_work`. The **bus** delivers rows — `am_bus_deliver_rows`
at its hpos-0 hook and at every barrier, every produced undelivered row in
serial order, the Reference's `units > 0` guard kept (a `RESET_INSTR` at
226 in the record: no row, and at a wrap no `on_frame`); on the host this
is the first clock of the next line, `on_line` before `on_frame`. Denise
never calls the sink and never blocks on the ring; with no sink attached
rows are released undelivered. A quiet run ends before
an ENGINE entry's clock and after `den_tick(h)` of a CPU entry's clock.

## 4. The merge of the delta (ADR-0066 D4)

At the boundary closing serials S..S+k−1: wait until Denise has replayed
(or processed, for a reset-only one) every serial ≤ S+k−2 (on the host it
has); the first barrier merges `clx_due`, plus `clx_last` if its serial is
S+k−2 (else `last` stays for its own boundary): for each merged bit b, if
`key[b] > last_reset_key` then `clxdat |= bit`; clear what was merged; **its
hash carries the post-filter mask it ORed into `clxdat`** (the OR operand,
zero when nothing passed); the other barriers merge nothing. The fold, a
reset's clear and the merge's read-and-clear are three critical sections
under one lock; `last` carries a serial tag (0 = none). On the host the
lock is trivially uncontended. Keys compare as `(serial, hpos, phase, seq)`; a
`den_tick(h)` production has phase 0.5 (between ENGINE and CPU).

## 5. The exporter and consumers

`refexport_new`: `on_line` unchanged (rows by their stamps); field closure
of the frame hash and rows on the first row of a later frame and at the
end; the audio partition and the model ticks on `on_frame` (the wrap).
No acceptance title executes a `RESET` instruction (`docs/reset_scan/`:
0 in 77 M + 95 M + 359 M steps); for a title that does, the row of that
line is stamped `vpos` 0 as the Reference stamps it.

## 6. Tests (`tests/host/test_denise_process.c`)

- T1 the phase rule: a Copper `MOVE COLOR00` at clock h and a CPU write at
  clock h' give the same rows as the Reference's harness for the same
  programme (the Reference library linked beside, as R0517's T5 links
  both exporters) — rows compared period by period.
- T2 the `BPL1DAT` entry's six words: DMA planes 2–6 landed between
  plane-1 landings, then a CPU `BPL1DAT` write; the row equals the
  Reference's.
- T3 the collision window: a collision produced at clock c of line N; a
  `CLXDAT` read at c+10 (same line) returns 0 in the new machine and the
  bits in the Reference; **a read between barrier N and barrier N+1 must
  not see them**; the first read after barrier N+1 returns them; a `RESET`
  instruction between c and the barrier drops them.
- T4 machine reset: `am_machine_reset` mid-run; the open record's row is
  not delivered; the next row covers 904 periods; the serial continues.
- T5 determinism: two runs of 600 lines with sprites, Copper colour
  writes and a `RESET` instruction — identical rows, deltas and barrier
  hashes; and a **deferred-schedule run** (a test-only configuration with a
  record queue and a ring deeper than the host's two, the replays held back
  until the barrier's wait, as a core would) — identical hashes.
- T6 capacity: 257 register entries in one line → `AM_ERROR_CAPACITY`, no
  drop; a maximal nasty blit (65,536 words) spanning hundreds of lines
  with collisions in each — the folded delta merges at the one boundary
  and equals the Reference's `clxdat`.
- T7 `am_display_line_t`'s `frame` and `serial` stamps and the exporter's
  closure by serial.

## 7. Acceptance (Gate 4)

`acceptance.sh` of R0517 re-run: F lines identical to golden on the three
titles; Oracle frames/progress PASS; barriers identical across two runs;
cost solo against R0517's profile; the Reference's Denise suites
(`tests/machine/test_denise_*.c`, `test_timing_master_clock.c`) passing
against the process with `am_chipset_denise_sync` replaced by the test-only
continuation (R-DN2: six files found at Gate 0's sweep).

## 8. As implemented (Gate 3, 2026-10-03)

The implementation follows §1–§7 with these renderings, each recorded with its
reason in `docs/gate3_implementation_notes.md`:

- **§1's record layout**: one entry array `e[320]` in record order, with
  `n_reg` capped at 256 (227 + 29) and `n_land` at 64, and a side array
  `words[320][6]` for the entries that carry six words (`BPL1DAT` and the
  landings). Every cap is checked before a store, and a full record raises
  the overflow flag, so the step returns `AM_ERROR_CAPACITY`. The `seq`
  field is the entry's position in the array.
- **§1's bus-side records**: `am_bus_t` holds a pointer to a record pool used
  round-robin, the machine's two on the host schedule. A test-only deferred
  schedule (`am_bus_den_defer`, `am_bus_den_wait`) implements §6 T5.
- **§3's replay** also applies, before its starting clock, any entry stamped
  before that clock that has not been applied yet. In the machine's own runs
  this set is exactly the CPU entries stamped 0 that §3 names. Under the
  test-only continuation it also covers harness writes made after a clock had
  been replayed.
- **§4's merge** is a single path in `am_machine_line`: count k over the
  closed-record FIFO, wait to S+k−2, merge, then one barrier per
  non-reset-only record. The FIFO holds 4,096 entries, and a full FIFO is
  `AM_ERROR_CAPACITY`.
- **§6's tests** are `tests/host/test_denise_process.c` (35 checks) with
  `denise_scenario.c` built twice, once against each library, for the
  comparisons with the Reference.

