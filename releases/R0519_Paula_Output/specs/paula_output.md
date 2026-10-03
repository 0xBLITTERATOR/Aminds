# R0519 — specification: Paula's output (draft against ADR-0067 revision 12)

## 1. Data structures (new machine, `src/machine`)

- **`am_den_record_t`** (R0518's line record) gains Paula's list: `pa_n`
  (`uint16_t`), `pa[16]` of `{kind:u8 (TAP 1, RESET 2), hpos:u8,
  outsample:i8[4], vol:u16[4]}` and `pa_digest` (FNV-1a 64, native byte
  order, over `pa_n` then per entry `kind`, `hpos`, `outsample[0..3]`,
  `vol[0..3]`, both payloads zero for RESET — ADR-0067 D4), written by the
  bus at the close. `am_den_record_open` clears them.
- **`am_paula_t`** — `aud_flt_bq[2][2][4]`, `aud_flt_op[2][2]` (moved from
  `am_chipset_t`), the sample ring `ring[8]` of `{frame, vpos, serial, hpos,
  left, right}` with its write index `ring_w`, `samples_produced`, the
  cursor `cursor` (serial, entry index; never in the digest) and the sticky
  `ring_overflow` flag. `am_paula_init` zeroes the filter, sets the cursor to
  (serial 1, entry 0) and empties the ring.
- `am_bus_t` gains `paula` (a pointer to `am_paula_t`), the delivering flag
  (zero at every barrier, outside the hash, untouched by `am_bus_reset`) and
  `paula_ring_r`
  (the ring's read index; outside the hash, untouched by the resets). The
  bus gains the function `am_bus_deliver_samples`.
- `am_den_closed_t` gains `paula_digest`. `am_machine_t` gains `am_paula_t`
  and the persistent reset-only digest list (128).
- **Signatures unchanged**: `am_bus_den_start`, `am_bus_den_defer(bus, pool,
  n)`, `am_bus_den_wait`.

## 2. The bus process's duties

- `enter_one_cck`: at the cadence clock (after the chipset tick, the drive
  and the hpos-0 delivery, where the Reference called the stage) read the eight inputs through `am_status_t am_chipset_audio_inputs(const
  am_chipset_t *, int8_t outsample[4], uint16_t vol[4])` (new, in
  `am_chipset.c`; no TAP if it fails) and append TAP to the open
  record's Paula list and check the overflow flag; at hpos 0, the record's
  close also finalises `pa_digest` and, on the host schedule, has Paula
  process the closed record; the hpos-0 delivery calls
  `am_bus_deliver_samples` **before** `am_bus_deliver_rows`.
- `am_bus_den_reset_instr` and `am_bus_den_machine_reset_begin` append
  RESET to Paula's list as well, each followed by the overflow check;
  `pa_digest` is finalised at every close — the reset-closed close in
  `am_bus_den_machine_reset_begin` included — before `bus_den_closed_push`
  copies it.
- `am_machine_step` (host schedule): on every successful return (three tail
  returns today), Paula processes the open
  record's entries so far and the bus delivers; the step returns
  `AM_ERROR_CAPACITY` if `ring_overflow` is set.
- `am_machine_line`: on the deferred schedule, unconditionally (even when
  the boundary closes only a reset-only record), Paula processes every closed record and the open record's prefix,
  delivering each record's samples before the next (on the host schedule nothing is left after the last step); on the
  deferred schedule samples reach the consumer at the first boundary at or
  after the tap's line end, up to one line and a step later (more inside a
  k-line step); then each barrier
  hashes Paula's digest after Denise's and before the mask; a reset-closed
  record adds both digests to the persistent list, whose overflow is
  `AM_ERROR_CAPACITY`.
- `am_bus_audio_attach` / `_detach`: process every pending record and the
  open prefix and deliver to the current sink first; called during a
  delivery (from `on_sample`), they and `am_machine_reset` return
  `AM_ERROR_INVALID_ARGUMENT`.
- `am_machine_reset`: process and deliver on its successful return.
- `am_bus_den_wait` (deferred schedule): Paula processes, and the bus
  delivers, each closed record's samples up to the same serial, alternating
  per record and before each record's row; with `ring_overflow` set it stops
  freeing slots (the flag returned by the next step or `am_machine_line`).
- `bus_den_open` guards a slot on Paula's cursor as well as Denise's
  pending count; `am_paula_process` refuses a record ahead of an unfinished
  cursor record.

## 3. Paula's processing

`am_paula_process(p, rec, upto, free_slots)` (`free_slots` the ring's free
count, passed by value by the bus, which owns the read index): from the
cursor, for each entry of the record's Paula list in order up to `upto`
entries, TAP → the Reference's
`am_chipset_audio_output` arithmetic, the mix, `am_chipset_audio_filter`'s
arithmetic, the sample into the ring (or stop, cursor unadvanced, if the
ring is full); RESET → `aud_flt_*` zeroed, nothing else. A reset-closed
record is processed like any other (its TAPs, then the RESET) — unlike
Denise's reset-only handling. It reads only `am_paula_t`, the const record and its arguments.

## 4. Tests (`tests/host/test_paula_output.c`)

- T1 the samples equal the Reference's, sample by sample, over a programme
  with four channels, volume writes mid-line and a `RESET` instruction (one
  scenario source built against each library, as R0518's).
- T2 the field partition: per-field audio hash and sample count equal the
  Reference's, partitioned at the step boundary that follows the wrap, over
  a programme whose taps fall at the wrap clock and in a wrap step's tail
  (a nasty blit holding the bus across the wrap).
- T3 per-step delivery: driving `am_machine_step` alone, the samples
  delivered by the end of each step equal the Reference's at the same step
  (the board's case, fact 4).
- T4 machine reset mid-line: the line's taps before the reset are
  delivered, the filter is zeroed after; a reset from `on_frame` (the
  nested case).
- T5 determinism and the deferred schedule: identical barrier hashes,
  samples, per-boundary sample counts and `am_paula_t` filter state at every
  barrier; R0518's frozen suite still 35/0.
- T6 capacity: four `RESET` instructions and a machine reset in one line
  (9 entries, the machine's bound) run; a seventeenth entry, through `am_paula_test_append`, is
  `AM_ERROR_CAPACITY`; a 65th reset-closed record between two barriers (its 129th digest) is
  `AM_ERROR_CAPACITY`, the second R0518 defect corrected (R-DN7); the ring-overflow guard through
  `am_paula_test_shrink_ring` leaves no sample dropped; a trailing reset-only digest (a machine reset
  from `on_frame` during `am_machine_line`) is hashed at the next barrier
  (R-DN7).
- T7 the sink's attach and detach mid-line, and a run with no sink: the
  samples delivered, and those after a later attach, equal the Reference's.
- T8 re-entrancy: `on_sample` calling attach, detach or `am_machine_reset`
  gets `AM_ERROR_INVALID_ARGUMENT`; a reset from `on_frame` is admitted.
- T5 sub-case: direct steps on the deferred schedule, then
  `am_bus_den_wait`: every sample delivered, in order, none lost, no slot
  reused over Paula's entries.

## 5. Acceptance

R0517's `acceptance.sh`: F lines identical to golden (the audio hash and
sample count included), Oracle PASS, barriers identical across two runs;
cost solo against R0518's.
