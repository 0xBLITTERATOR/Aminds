# R0518 — specification: Denise's process (draft against ADR-0066 revision 5; finalised at the ADR's ratification). **Supersedes R0517 `line_loop.md` §1, §3 and §5 for the new machine: the hashed and exported line index is the serial.**

## 1. Data structures (new machine, `src/machine`)

- **`am_denise_record_t`** — one line's inputs: `serial` (u64, bus-owned,
  monotonic), `frame`, `vpos` (the beam at the line's start), `first_hpos`
  (1 when the line starts at the timing's origin, else 0), `n_reg` and
  `reg[256]` (227 slot-bound + 29 outside the grid) of `{hpos:u8, phase:u8
  (ENGINE=0, CPU=1), kind:u8 (REG, LANDING, RESET_INSTR, RESET_MACHINE),
  select:u8, value:u16, seq:u16}`, `n_land` and `land[64]` of `{hpos, seq,
  words[6]}` (a `BPL1DAT` REG entry also carries `words[6]` in a side slot);
  `digest` (FNV-1a 64 over the entries in key order, finalised at close);
  `closed`; `reset_only` (set when a machine reset closes it: its only
  effective entry is the reset). Overflow of either array → `AM_ERROR_CAPACITY`, the step fails
  deterministically (never a dropped entry).
- **`am_denise_t`** — the process: the own-state fields moved from
  `am_chipset_t` (`den_*`, `spr_sr_*`, `spr_out`, the LUTs, `den_pf_quiet`,
  `den_spr_quiet`), the private image (`bplcon0/1/2`, `diwstrt/stop`,
  `colour[32]`, `clxcon`, `spr_pos/ctl/data/datb[8]`, `spr_armed[8]`), the
  two accumulators `clx_due` and `clx_last` with per-bit maximum keys
  (`due` = the fold of every replayed line but the latest, `last` = the
  latest's own delta; no queue), the row buffers, and
  `last_row` `{frame, vpos, serial, units, colour*, code*, sprites*}`.
- The bus process keeps `line_serial`, `last_reset_key`, the two records
  (`rec[2]`), and the live Denise inputs it still needs (`bplcon0`,
  `diwstrt/stop`, `spr_pos/ctl`, `bpl_dat`).

## 2. The bus process's duties (ADR-0066 D1, D5)

- At every clock entry (`enter_one_cck`): if `hpos == 0` or the serial's
  line changed, **close** the open record (set `digest`, `closed`), hand it
  to the process (§3), open the next with `serial+1`, `first_hpos = 0`.
- Register write path (`am_chipset_custom_write`): for a select in
  `den_input_select`'s set, apply to the live copy where one exists, then
  append `{hpos, phase, REG, select, value}`; `BPL1DAT` adds `words[6]`
  taken after the case has stored `bpl_dat[0]`. Phase = `ENGINE` when the
  write happens inside `am_chipset_tick` before Denise's former slot (a
  flag the tick sets and clears around that span), else `CPU`.
- `bpl_tick`'s plane-1 landing: append `{hpos, ENGINE, LANDING, words[6]}`.
- Reset: the `RESET` instruction appends `{hpos, CPU, RESET_INSTR}` and
  sets `last_reset_key`; a machine reset closes the open record as
  **reset-only** (Denise finishes the previous record, then applies the
  reset alone: every `am_denise_t` field to its reset value, the pending
  delta and keys included; no row), sets `last_reset_key`; the serial
  continues (never restarts); the next record carries `first_hpos = 1`.
- At each barrier (R0517's `line_barrier`, in line order; its hashed
  `line_index` becomes the serial): merge the pending delta (§4), hash the
  record's digest and the merged bits, then the rest of the hash state
  (Denise's fields excluded).

## 3. The replay (ADR-0066 D2–D3)

`am_denise_replay(den, rec, sink)`: for `h = rec->first_hpos .. 226`:
apply ENGINE entries at h in seq order; `den_tick(h, rec->vpos)` (a quiet
run when permitted: no entry in the span, `h > 0`, both flags set, re-tested
each clock); apply CPU entries at h in seq order. Then the row from the current buffer (`den_line[den_cur]`, `den_units`),
stamped `(rec->frame, rec->vpos, rec->serial)`, is delivered **through
the bus's hook** (`am_chipset_display_line` reads the process; the
Reference's `units > 0` guard kept, and at a wrap a suppressed row
suppresses `on_frame` too); on the host this is the first clock of the
next line, `on_line` before `on_frame`. At the end of the replay `clx_last` is folded into `clx_due` (maximum key
per bit) and `clx_last` takes this line's delta. Rows are delivered by the
bus (at its hpos-0 hook and at every barrier, every produced undelivered
row in serial order), never by Denise. A quiet run ends before
an ENGINE entry's clock and after `den_tick(h)` of a CPU entry's clock.

## 4. The merge of the delta (ADR-0066 D4)

At the barrier closing serial S: wait until Denise has replayed every
serial ≤ S−1 (on the host it has); merge `clx_due`, plus `clx_last` if its
serial is S−1 (else `last` stays for its own barrier): for each merged bit
b, if `key[b] > last_reset_key` then `clxdat |= bit`; clear what was merged.
At a k-line boundary the first barrier merges the fold up to S+k−2 and its
hash carries it; the others merge nothing. Keys compare as `(serial, hpos, phase, seq)`; a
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
  hashes.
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
