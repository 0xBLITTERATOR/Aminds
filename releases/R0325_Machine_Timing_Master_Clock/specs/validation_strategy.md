# R0325 — Validation Strategy

## Pre-implementation validation (this design phase)

Before any code: a Research record from primary sources only (Roadmap
Sec 6), a milestone-wide architecture design, ADR-0013, and this
Release's specification were produced and submitted to Gate 2 —
Architecture Review on Fable 5 (the `gate-architecture-review` subagent
invoked with an explicit `model: fable` override, per `CLAUDE.md`'s
design-phase policy). Implementation does not begin until Francesco
approves the Gate 2 verdict (Manifest Sec 5.1, Sec 31.4).

## Required Host-Side Automated Validation (Gate 3 acceptance tests —
## written before implementation, Manifest Sec 5.5)

### `tests/machine/test_machine_skeleton.c` — extended in place

- `test_step_advances_deterministically` asserts `m.timing.cck == 0`
  after init, `== 1` after one step, `== 3` after three — the same three
  observations R0002 froze, now reading the historical counter.
- Every other existing check (deterministic init, double-init rejected,
  idempotent reset, subsystem isolation, uninitialised use rejected,
  shutdown/re-init) passes unmodified. `m.timing.initialized == 1` stays.

### `tests/machine/test_timing_master_clock.c` — new

Argument validation and lifecycle:
- `am_timing_init(NULL, PAL)` → `AM_ERROR_INVALID_ARGUMENT`; an
  out-of-range standard (e.g. `(am_timing_standard_t)2`) →
  `AM_ERROR_INVALID_ARGUMENT` and the struct untouched.
- After init: `cck == 0`, `hpos == 0`, `vpos == 0`, `frame == 0`,
  `standard` as given, `initialized == 1`, for both standards.
- `am_timing_reset`, `am_timing_tick`, `am_timing_line_length`,
  `am_timing_lines_per_frame` on `NULL` → `AM_ERROR_INVALID_ARGUMENT`; on
  a zeroed, never-initialised struct → `AM_ERROR_NOT_INITIALIZED`; query
  outputs unmodified on error.
- Reset after some ticks returns all four counters to 0, keeps
  `standard`; a second reset changes nothing (`memcmp`).

Tick semantics, PAL:
- 226 ticks: `hpos == 226`, `vpos == 0`; the 227th: `hpos == 0`,
  `vpos == 1`, `cck == 227`.
- `am_timing_line_length` returns 227 on every line of a frame (sampled
  at lines 0, 1, 311).
- After exactly 70,824 ticks: `frame == 1`, `vpos == 0`, `hpos == 0`;
  after 70,823: `frame == 0`, `vpos == 311`, `hpos == 226`.

Tick semantics, NTSC (H-1 convention):
- Line 0 is 227 CCK (`hpos` wraps after 227 ticks); line 1 is 228 CCK
  (wraps after 228 more); `am_timing_line_length` returns 227 on even
  lines, 228 on odd lines (sampled at 0, 1, 2, 261).
- After exactly 59,605 ticks: `frame == 1`, `vpos == 0`, `hpos == 0`;
  after 59,604: `frame == 0`, `vpos == 261`, `hpos == 227` — line 261 is
  odd, therefore long (228 CCK) under the H-1 convention, so its last
  slot index is 227, not 226. This is the one place the phase is
  load-bearing and the test's message must name H-1 explicitly.
- `am_timing_lines_per_frame` returns 312 (PAL) / 262 (NTSC).

Multi-frame and determinism:
- Two independent `am_timing_t` (same standard) ticked 150,000 times are
  `memcmp`-identical; `frame == 2` (PAL) / `frame == 2` (NTSC) with the
  expected residual `vpos`/`hpos` computed from the totals.
- Two independent `am_machine_t` stepped 1,000 times are
  `memcmp`-identical, and `timing.cck == 1000`.

Constants (documentation values guarded against silent edits, Sec 7.2):
- `AM_TIMING_CCK_HZ_PAL == 3546895`, `AM_TIMING_CCK_HZ_NTSC == 3579545`,
  `AM_TIMING_CPU_CLOCKS_PER_CCK == 2`, `AM_TIMING_CCK_PER_FRAME_PAL ==
  312 * 227`, `AM_TIMING_CCK_PER_FRAME_NTSC == 131 * 227 + 131 * 228`,
  and `AM_MACHINE_VIDEO_STANDARD == AM_TIMING_STANDARD_PAL`.

Machine integration — **declared fragility (Gate 2 condition C7):** every
assertion in this group that fixes an exact CCK count per
`am_machine_step` (one CCK per step; `cck == 1000` after 1,000 steps; the
skeleton suite's `0 → 1 → 3`) encodes ADR-0013 Decision 2's clause (i),
"not yet driven by the step". They are expected to be revised by the
Release that implements clauses (ii)–(iii) (R0327): after
`am_machine_reset` on the all-zero interim memory, `pc` is 0 and opcode
`0x0000` is a decoded `ORI.B #imm,Dn`, so once the CPU is driven every
step executes an instruction. The new test file's header must carry this
same declaration, so that R0327's edit of these assertions is the
recorded expectation, not a regression. (Recommended for the same reason:
write the skeleton suite's step check as "`cck` is 0 after init/reset and
strictly increases on each step", leaving exact counts to
`test_timing_master_clock.c`, so R0002's lifecycle test survives the
milestone unchanged.)
- `am_machine_init` leaves `timing.standard == AM_MACHINE_VIDEO_STANDARD`.
- `am_machine_step` advances `timing.cck` by exactly 1 per call and
  nothing else in `am_machine_t` changes (`memcmp` of the struct with
  `timing` masked — or, simpler, assert `cpu`, `memory`, `chipset` are
  `memcmp`-identical before and after 100 steps).
- `am_machine_reset` returns `timing` to the origin and preserves the
  standard.

## Immediate full-regression check

`cmake --build build --target verify` immediately after implementation:
all 88 pre-existing suites unchanged and passing (the only touched
pre-existing file is `test_machine_skeleton.c`), the new suite passing,
`check_no_dynamic_allocation.sh` passing.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, `src/machine/am_cpu.c`,
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_status.h`, and `src/hal/` must be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
