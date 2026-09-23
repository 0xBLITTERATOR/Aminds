# R0489 — the audio status window: what each 5 s status line says about the fields inside it

Specification, Gate 1. Authority: Manifest → this release → this spec →
the host test → the implementation. Governing ADRs: ADR-0056 A3.5 (the
per-field instrument window is a pure arithmetic unit, host-checked),
ADR-0059 D3 (the Kickstart status line is one physical line, not split),
ADR-0052 A2 (PROPOSED — the catch-up lurch R-PERF2; this release measures,
it does not decide).

## 1. The gap (R-AUD1)

Francesco hears gaps with crackles on the demo at `ratio=100`
(2026-09-22). The status line's `ratio` is the 5 s window's AVERAGE of
Amiga time over wall time; `fifo_empty_drains` is cumulative; the
controller's step range and the leads are printed once, at the run's end,
and only by the R-PO stage. Nothing on the Kickstart line says whether,
inside a window that averaged 100, some fields ran late (the governor's
catch-up, R-PERF2 / ADR-0052 A2's subject) or the ring ran low, or how far
the rate controller moved. The capture cannot separate the two candidates
R-AUD1 names — sub-window starvation and the controller's step — so the
next sitting would learn nothing new. This release adds the fields that
separate them, and nothing else.

## 2. The instrument

A per-status-window block inside the existing `am_audio_rs_window_t`
(A3.5's unit), fed by the SAME two calls the unit already receives —
`am_audio_rs_window_field(step, fill)` on every field and
`am_audio_rs_window_lead(lead_us)` on every paced field — and TAKEN
(snapshotted and reset) by the status hook once per 5 s window. Fields:

| field | meaning | sentinel |
|---|---|---|
| `fields` | controller fields inside the window | 0 = none (all others print `none`) |
| `fill_min` | the smallest queue fill (pairs) the controller sampled in the window — the ring's low-water mark, the sub-window starvation candidate | `none` when `fields = 0` |
| `step_min`, `step_max` | the rate controller's `rs_step` range in the window — the discontinuity candidate | `none` when `fields = 0` |
| `lead_min_us` | the smallest lead (deadline − now, signed µs) of a PACED field in the window — negative = that field ended late | `none` when `lead_n = 0` |
| `late` | paced fields with `lead_us < 0` in the window — the per-field form of "below 100" | — |
| `lead_n` | paced fields counted (a governed run: = `fields`; an ungoverned one: 0) | — |

Why these and not "min per-field ratio": a field's ratio is its lead in
another unit — a field that ends late is a field that ran below 100 — and
the lead is already measured per field by the governor (ADR-0056 A3.5),
so no new timer read is added on the field path (§6.5).

## 3. Where it prints

In `ks_on_status`, on the same physical line as `ratio=` and the drive
fields (ADR-0059 D3), after `max_drain_gap_us`:

```
 aw: fields=250 fill_min=1883 rs_step=65512..65536 lead_min_us=412 late=0
```

or, with no field in the window (a stop longer than the window):

```
 aw: fields=0 fill_min=none rs_step=none lead_min_us=none late=0
```

Field names are prefixed `aw:` so a capture's `grep` can take them without
touching the older fields, whose spelling does not change. The cost the
line already carries — a polled UART at 86.8 µs/char (main.c:297–298) —
grows by the new text's length, about 70 characters ≈ 6 ms per 5 s
(0.12 % of the window), disclosed here; it is the same class as the line's
existing 305 characters and lands in the same place, between windows.

## 4. Take semantics

`am_audio_rs_window_status_take(w, out)` copies the block into `out` and
resets it. The reset is the take, so a window is exactly the fields between
two prints; a machine-time rewind (R0475) does not touch it — the block
counts fields, not machine time, and the print it precedes says the
window restarted. `am_audio_rs_window_reset` (the prime, the counter reset)
also resets the block.

## 5. Acceptance

- **Host** (`tests/host/test_audio_status_window.c`, this release's
  directory, including the unit as `test_audio_rs_window.c` does): the
  block's minimum/maximum/count arithmetic over a synthetic window; a
  negative lead counted as late; the take returns the window and empties
  it; an unpaced field counts in `fields`, `fill_min` and the step range and
  not in `lead_n`/`late`; the sentinel when no field; that the take does
  NOT disturb the A3.5 statistics (a snapshot before and after a take is
  identical); the reset clears the block. The unit's existing test
  (`R0454/tests/host/test_audio_rs_window.c`) must pass unchanged.
- **Board** (Francesco, in the same sitting as R0488's boots, or any
  sitting with the demo): the line prints the new block on every status
  line; the reading itself is R-AUD1's, not this release's — this release
  freezes when the block prints and the host test passes. What the first
  reading would say, written before it is taken: `late > 0` with
  `fill_min` well above zero in a window that averaged 100 → the catch-up
  (a); `late = 0` and an `rs_step` range wider than the run's end-of-run band
  (65,508–65,561) → the controller (b); `fill_min` near zero → the ring.
