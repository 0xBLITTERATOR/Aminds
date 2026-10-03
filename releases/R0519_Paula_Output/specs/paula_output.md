# R0519 — specification: Paula's output (draft against ADR-0067 revision 1)

## 1. Data structures (new machine, `src/machine`)

- **`am_paula_record_t`** — `serial`, `frame`, `vpos` (Denise's record's,
  ADR-0066 D1), `n`, `e[8]` of `{hpos:u8, kind:u8 (TAP, RESET), outsample:i8[4],
  vol:u16[4]}`, `digest` (FNV-1a 64 over `n` and each entry by named field),
  `closed`, `reset_only`.
- **`am_paula_t`** — `aud_flt_bq[2][2][4]`, `aud_flt_op[2][2]` (moved from
  `am_chipset_t`), the sample ring `ring[8]` of `{frame, vpos, serial, hpos,
  left, right}` with `ring_w`/`ring_r`, `samples_produced`.
- `am_bus_t` gains `paula`, a pointer to the Paula record pool used with
  Denise's (same index), and `am_bus_deliver_samples`.

## 2. The bus process's duties

- `enter_one_cck`: at the cadence clock (after the chipset tick, where the
  Reference called the stage) append TAP; at hpos 0, close Paula's record
  with Denise's and open the next; the hpos-0 delivery calls
  `am_bus_deliver_samples` **before** `am_bus_deliver_rows`.
- `am_bus_den_reset_instr` and `am_bus_den_machine_reset_begin` append
  RESET to Paula's record as well; a machine reset closes it reset-only.
- `am_machine_line`'s barrier hashes Paula's digest after Denise's.

## 3. The replay

`am_paula_replay(p, rec)`: for each entry in order, TAP → the Reference's
`am_chipset_audio_output` arithmetic, the mix, `am_chipset_audio_filter`'s
arithmetic, the sample into the ring; RESET → the filter state zeroed.

## 4. Tests (`tests/host/test_paula_output.c`)

- T1 the samples equal the Reference's, sample by sample, over a programme
  with four channels, volume writes mid-line and a `RESET` instruction (one
  scenario source built against each library, as R0518's).
- T2 the field partition: the sample at hpos 0 of a field's first line is
  delivered after `on_frame`, the one before it before `on_frame`.
- T3 machine reset mid-line: the line's taps before the reset are
  delivered, the filter is zeroed after.
- T4 determinism and the deferred schedule: identical barrier hashes and
  samples.
- T5 capacity: a ninth entry is `AM_ERROR_CAPACITY`.

## 5. Acceptance

R0517's `acceptance.sh`: F lines identical to golden (the audio hash and
sample count included), Oracle PASS, barriers identical across two runs;
cost solo against R0518's.
