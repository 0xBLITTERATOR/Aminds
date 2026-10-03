# ADR-0067 — Paula's output: the stage's inputs on the line record, the sample one line behind

- **Status:** **PROPOSED 2026-10-03** (revision 1) — Scanline Skeleton milestone, R0519, decision 5 of R0516's seven. Implements Manifest v2.1 §17.3 (Paula's output stage is a line-granular process), ADR-0063 D1 (4) and D2 (c). Awaiting its blind Gate 2, then Francesco's ratification.
- **Scope:** the new machine's audio output stage (`src/machine`), the audio sink's delivery. The channel state machines stay in the bus process with their ADRs — ADR-0041 (audio DMA and the quiescence mask), ADR-0045 (the output representation) and its Amendment A1 (the filter, whose arithmetic is kept **as code** and moves with its state). The Frozen Reference is untouched.

## Context

The Reference's bus calls the output stage at every colour clock with
`cck % 64 == 0`, after the chipset tick (`am_bus.c`, `enter_one_cck`). The
stage reads the four channels' current output sample `aud_outsample[x]` and
the raw volume register `aud_vol[x]`, clamps the volume to
`min(v & 0x7F, 64)`, scales, mixes channels 0 and 3 to the left and 1 and 2
to the right (ADR-0045 D4), runs ADR-0045 A1's two biquads and real pole per
side, and hands one stereo sample to the audio sink when one is attached.
Since A1 the filter runs whether or not a sink is attached, because the
machine's own state may not depend on who is listening.

Three facts fix this ADR's shape (R0519 Gate 0):

1. **The stage's only state is the filter's** (80 bytes), and
   `am_chipset_reset` zeroes it, on a machine reset and on the `RESET`
   instruction.
2. **Nothing the stage computes is read by the bus process.** Unlike
   Denise's collision bits there is no machine-visible output, so there is
   nothing to merge at the barrier.
3. **On the host schedule the field partition is preserved** if Paula's
   line N is computed at line N's close and its samples are delivered at
   the hpos-0 hook **before** the row delivery. Per clock the bus runs the
   timing tick, the record close and open, the chipset tick, the drive, the
   row delivery (`on_line`, then `on_frame` at the wrap) and only then the
   tap, so a tap at hpos 0 of a field's first line follows `on_frame` in the
   Reference. Under this ADR that tap belongs to the next line's record and
   is delivered after that `on_frame` too.

## Decisions

### D1 — What moves, what stays

The channel state machines stay in the bus process (ADR-0063 D1 (4)). The
output stage moves into **Paula's output process**, `am_paula_t` in
`src/machine/am_paula.c`: the volume clamp, the side map, the mix, ADR-0045
A1's filter coefficients, step function and state (`aud_flt_bq`,
`aud_flt_op`, leaving `am_chipset_t`), and the sample handed on. The
arithmetic is moved, not rewritten: the same expressions in the same order,
so every sample is the Reference's.

### D2 — Paula's record

The bus process appends to **Paula's record of the current line**, which
shares Denise's record's serial, frame, `vpos`, close and open points
(ADR-0066 D1, D5): one record pair per line, opened and closed together.
Entries, in execution order:

- **(a) a TAP entry** at every cadence clock, appended where the Reference
  calls the stage (after the chipset tick, `cck % 64 == 0`):
  `{hpos, outsample[4], vol[4]}`, the eight raw values the stage reads, the
  volumes unclamped;
- **(b) a RESET entry** wherever `am_chipset_reset` runs: on the `RESET`
  instruction, appended with Denise's `RESET_INSTR` (before
  `am_chipset_reset`), and on a machine reset, appended with Denise's
  `RESET_MACHINE` before the timing rewinds.

A 227-clock line holds at most four cadence clocks. The record holds eight
entries; a full record raises the overflow flag and the step returns
`AM_ERROR_CAPACITY`, never a dropped entry (ADR-0066 R-DN1's rule). A
machine reset closes Paula's record with Denise's (reset-only), and Paula's
output processes it in order: its TAP entries, then the RESET.

### D3 — The replay, and the delivery

At the record's close (the host schedule: inside the clock that closes the
line, as Denise's), Paula's output applies the entries **in record order**:
a TAP entry produces one stereo sample by D1's arithmetic and appends it,
with the record's `(frame, vpos, serial)` and the entry's `hpos`, to a
**sample ring** Paula owns (host depth 8: one line's samples, with room); a
RESET entry zeroes the filter state. The stage has no per-clock state
between taps, so no clock is ticked. The **bus** delivers the ring:
`am_bus_deliver_samples` calls `on_sample(ctx, left, right)` for every
produced, undelivered sample in order, at the hpos-0 hook **before**
`am_bus_deliver_rows`, and at every barrier. With no sink attached the
samples are computed and released undelivered, so the filter runs as A1
requires. The audio sink's interface (ADR-0046) is unchanged; the stamps
stay inside the process for the core schedule (ADR-0069).

### D4 — The hash

The filter state leaves the bus process's hashed state (it lives only in
`am_paula_t`, ADR-0063 D2 (e)); Paula's record digest (FNV-1a over its
entries by named field, in record order) enters each barrier's hash after
Denise's record digest. There is no merge and no mask.

### D5 — Schedules

The host schedule replays at the close. The test-only deferred schedule of
ADR-0066 (R0518's `am_bus_den_defer`) processes Paula's records with
Denise's, at the boundary's wait, in serial order; the barrier hashes and
the delivered samples must equal the host schedule's. On cores, Paula's
output is a separate process whose queue depth *Components on Cores*
decides (ADR-0066 R-DN4's constraint applies unchanged).

### D6 — Structure checks

`tests/check_bus_discipline.sh`'s audio checks are retargeted: the stage's
arithmetic (`am_paula` functions) is called only from the replay; the
filter step has one call site per side; `am_bus_deliver_samples` is called
only from `am_bus.c` and `am_machine.c`; `aud_flt_*` exists nowhere outside
`am_paula.c`/`am_paula.h`; the TAP append sits in `enter_one_cck` after the
chipset tick, under `cck % AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK == 0`.

## Alternatives

- **Keep the stage in the bus process** — rejected: Manifest v2.1 §17.3
  places Paula's output among the line-granular processes, and the filter
  is the stage's only cost worth moving.
- **Move the channel state machines too** — rejected by ADR-0063 D1 (4):
  DMA requests and `AUDxIR` depend on them, and §15.6 gives them one owner.
- **Publish the clamped, scaled samples instead of the raw inputs** —
  rejected: the clamp and the scale are the stage's arithmetic; recording
  the raw values keeps the moved code identical to the Reference's and the
  record minimal.
- **Stamp samples through the sink interface now** — deferred: the host
  schedule preserves the partition without it (Context, fact 3), and the
  exporter's stamp order is ADR-0069's (R-SK7).

## Consequences

- No sample differs from the Reference's; only when it is computed. The
  three titles' audio hashes and sample counts stay identical to golden.
- `am_chipset_t` loses 80 bytes; `am_machine_t` gains `am_paula_t`, two
  Paula records and the sample ring. The board image's size assertion is
  re-measured (ADR-0054 D5).
- The R0498 frozen test stays on the Frozen Reference (R0518 already linked
  it there). Live suites that read `aud_flt_*` or call
  `am_chipset_audio_filter` are amended where their assertions live; the
  sweep is listed at Gate 3.

## Residuals and decisions for Francesco

- **R-PA1** the sample stamps are not yet visible to the sink; owner:
  ADR-0069 (R0521), trigger: a schedule that delivers samples later than
  the hpos-0 hook.
- **Decision for Francesco:** ratify D1–D6.
