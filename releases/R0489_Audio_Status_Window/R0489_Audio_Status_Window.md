# R0489 — The audio status window: what the fields inside a 5 s status line did

**OPENED and IMPLEMENTED 2026-09-23** under Manifest §28.3, out of register
row **R-AUD1** (Francesco, 2026-09-22: gaps with crackles on the demo *"anche
quando la ratio=100"*), by the session's own decision. Owner: Platform
Output. An instrument release: it measures, it decides nothing.

## Gate 0 — dependency analysis

The status line's `ratio` is a 5 s average; `fifo_empty_drains` is
cumulative; the elastic controller's step range and the per-field leads are
computed on every field already (ADR-0056 A3.5's unit, fed by
`am_audio_rpi4_elastic_field` and `am_audio_rpi4_field_lead`) but printed
once, at a run's end, by the R-PO stage only. R-AUD1's two candidates —
sub-window starvation under the governor's catch-up (R-PERF2, ADR-0052 A2's
subject) and the rate controller's step after a stop (C-SW2) — differ in
exactly what the per-window minimum fill, the per-window step range and the
count of late fields would show. **No new architecture, no new CPU state,
no new timer read on the field path**: a per-window block inside the
existing pure unit, taken by the status hook. Gate Model Policy: the common
case — main session, no escalation. *(Model in force this session: Fable;
recorded per rule 14, not a deviation the policy forbids.)*

## Gate 1 — specification

`specs/audio_status_window.md`: the block's fields and sentinels, where it
prints (the same physical line, ADR-0059 D3), the take semantics, the UART
cost disclosed (~70 characters, ~6 ms per 5 s), and the acceptance.

## Gate 2

A proven-pattern release (the same unit, the same test harness, the same
line): reviewed on the main session against the spec. Two points settled:
the block counts pre-settle fields (A3.5's 250-field gate is the run's
settle, not the window's), and a lead of exactly 0 is on time.

## Gate 3 — implementation

- `src/hal/rpi4/am_audio_rs_window.{h,c}`: the `sw` block, fed inside
  `am_audio_rs_window_field` (fields, fill_min, step range) and
  `am_audio_rs_window_lead` (lead_min, late, lead_n — before A3.5's
  `pending` gate, so pre-settle paced fields count); `status_clear` shared by
  the reset and the new `am_audio_rs_window_status_take`.
- `src/hal/rpi4/main.c` `ks_on_status`: ` aw: fields= fill_min= rs_step=a..b
  lead_min_us= late=` after `max_drain_gap_us=`, on the same physical line.
- `tests/host/test_audio_status_window.c` (this release's directory, the
  unit included as R0454's test includes it); `CMakeLists.txt`: executable,
  `add_test`, the `verify` step and its dependency.

## Evidence

| criterion | result |
|---|---|
| the block's arithmetic, the take, the sentinels, the unpaced field, lead 0 vs −1, A3.5 undisturbed, the reset | `test_audio_status_window`: **16 checks, 0 failures** |
| the unit's existing test | `test_audio_rs_window`: 30 checks, 0 failures, unchanged |
| the test bites | three mutations by hand, reverted: `late` on `<= 0` (1 FAIL line), take without clear (4), `fill_min` on `>` (2) |
| the unit stays pure | `tools/check_rpi4_boot_image.sh` on the rebuilt image: **40 PASS, 0 FAIL** (no `uart0_`, no mailbox, no MMIO in `am_audio_rs_window.c`) |
| cross build (`r0484-bench` cache, image name unchanged for this build only) | rc=0, `kernel8.img` **896,676 bytes** (+768 over R0484's 895,908; rebuilt with `rs_step=`, same size) |
| host `verify` (fresh Release build) | **rc=0, 29,568 `[PASS]`, 0 `[FAIL]`** — +16 over R0484's 29,552, exactly this test's sixteen lines. A first run failed one line: the SD stage's spelling check (R0463) counts `" step="` in `main.c` and this release had added a second; the field is printed as `rs_step=` — the check did its job |

## Gate 4 — the board (Francesco)

The image for the next sitting is named in `NEXT_BENCH_SITTING.md`
(`r0489-bench`). Acceptance for THIS release: the `aw:` block prints on every
status line of a Kickstart run. The reading it enables is R-AUD1's — its
pre-declared interpretation is in the spec §5 — and is taken in the same
sitting, on the demo, at its heaviest phase and wherever the gaps are heard.

## Gate 4 — DONE 2026-09-23 (Francesco's sitting, three captures)

`docs/board_sitting_2026-09-23/step1_write_bench.txt`, `step2_demo.txt`,
`step3_stage.txt`. The block prints on every 5 s line in the form the
specification fixed (`aw: fields= fill_min= rs_step=a..b lead_min_us=
late=`), on Workbench and on the demo, before and after the machine-time
rewind (`fields=363` on the first window after it — the window that
spans the rewind, as expected). What it read is R-AUD1's first two
attributions (`PLATFORM_INPUT_MILESTONE_STATE.md`, row R-AUD1): on
Workbench idle the audible gaps are late fields of 0.3–2 ms in the
drive-seek and keyboard windows; during the long commits the stop itself
(`fill_min` 419); in the demo's t=75–95 s window — where the gaps are
worst — every counter is clean (`late=0`, `fill_min` ≥ 2,106, `rs_step`
narrow), which is the instrument's most useful result: it excludes the
delivery path there and points at the samples the machine produces.

## Gate 5 — FROZEN 2026-09-23

No ADR touched (the block is a status-line convention, R0483's row
extended). Host: 16/0 checks, 3 mutations caught, verify PASS (Gate 3's
row). The residual it instruments, R-AUD1, stays open with its next step
named in the state file.

## Status

**FROZEN 2026-09-23.**
