# R0515 — the Perceptual Oracle, Progress, and the whole verdict

**OPENED 2026-10-01**, the third release of the Perceptual Oracle
milestone: the Progress rule, the pairing of frames per stage at the
measured drift, Workbench's quiescence, and the fourth broken build
failed. A host tool; no machine change.

## Gate 0

R0513 left O-DRIFT: a frame Oracle with a free drift accepts a stage
reached a field early. §17.8 ties the drift to the stage anchors and bounds
it by stage length through §17.3's error model; `specs/oracle_progress.md`
writes that down with ε as the compared machine's stated parameter.

## Gate 1 — specification

`specs/oracle_progress.md`; suite `tests/host/test_oracle_progress.c`
T1–T4 (self; one field early under ε = 0 and under ε = 0.1, with the lost
field at the boundary; an unreachable stage; quiescence): **9 checks,
0 failures.**

## Gate 3 — implementation

`tools/oracle/oracle_progress.c` (`ao_frames_run_range`,
`ao_progress_run`), `oracle progress --manifest --ref --new [--events]
[--epsilon] [--quiescent]`; CMake: the file in `oracle_core`,
`test_oracle_progress` in `verify`.

## Gate 4 — host (`docs/evidence/progress_verdicts.txt`)

2,600 fields of *State of the Art* on the Reference library, the four
anchors in range:

| compared against the Reference | verdict |
|---|---|
| the Reference, a second export | **PASS** — four stages at drift 0, all fields exact |
| `RX_FAULT=4`, every frame one field early, ε = 0 | **FAIL** — the first stage not reached within bound 0 |
| `RX_FAULT=4`, ε = 0.001 | FAIL at the first anchor (bound 0 at A₀); the later anchors would sit within their bounds — the parameter works as specified, and its value is the compared machine's to derive |
| `RX_FAULT=2`, dropped line | **FAIL** — no anchor frame can be found: not reached |

## Gate 5 — FROZEN 2026-10-01

§32.1: T1–T4 green (9/0), the one-field-early and dropped-line builds failed, the Reference exact against itself in every stage; §32.2: a tool, no machine change; §32.3: host `verify` **rc 0, 29,727 `[PASS]`, 0 `[FAIL]`** (`logs/r0515_verify.log`); §32.4: this document, the spec, the verdicts. O-DRIFT closed.
