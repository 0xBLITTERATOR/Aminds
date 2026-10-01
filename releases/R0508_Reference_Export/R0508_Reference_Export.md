# R0508 — the Reference's golden-output exporter

**OPENED 2026-10-01**, Frozen Reference milestone, step (3): *"export the
golden output: every frame at VBLANK, the audio stream, the frame count at
each stage of each title"*, with the *"input record-and-replay format and
scripted disk changes"* the milestone's acceptance names. A host tool over
the unchanged machine: no `src/machine` change, no ADR, no new machine
behaviour — the proven-pattern release shape (Gate 2 on the main session).

## Gate 0

What exists: the machine's display sink (one line at a time, borrowed; the
field boundary), its audio sink (one mixed stereo sample per 64 colour
clocks), the keyboard model bound to CIA-A, the pointing model bound to the
chipset's two ports, `am_machine_disk_insert/eject`. What was missing: any
host program that drives all of them from a script and writes a comparable
record. The scratchpad instruments of R0504–R0507 did parts of it and were
never repository code.

## Gate 1 — specification

`specs/export_format.md`: the manifest (header, E/F/S lines, footer), the
hash definitions, the input script grammar and its grain, what is
committed. The suite `tests/host/test_refexport.c` is its executable
form: T1 grammar, T2 determinism and footer, T3 events applied where
declared, T4 stage anchors.

## Gate 3 — implementation

`tools/refexport/refexport.{h,c}` (library: `rx_parse_event`, `rx_run`,
FNV-1a 64, a self-contained SHA-256 for the header's identification of ROM
and diskette — hashes, never content), `refexport_main.c` (the command
line). CMake: `refexport_core`, `refexport`, `test_refexport` in
`verify`.

## Gate 4 — host

| | |
|---|---|
| own suite | **17 checks, 0 failures** |
| golden output | `golden/state_of_the_art` (12,800 fields), `golden/capricorn_one` (12,000), `golden/workbench_13` (6,000) — manifests and declared stage anchors; produced on commit `db34afe5`'s machine (R0506 frozen); logs `logs/r0508_export_*.log` |
| determinism | T2; the SOTA manifest's end-page anchor (field 12,770) is the uniform white page and is followed by `same_as_previous = 1`; Workbench's last 100 fields are all quiescent |
| host `verify` (Release) | **rc 0, 29,694 `[PASS]`, 0 `[FAIL]`** — `logs/r0508_verify.log` |

## Gate 5 — FROZEN 2026-10-01

§32.1: the spec's four groups green (17/0); §32.2: a host tool and its
library, no machine change; §32.3: `verify` 29,694/0; §32.4: this
document, the spec, the three manifests with their declared anchors.
Known limits, stated: stage anchors are declared from measurements, not
detected; the audio hash is of the tap-rate stream, the spectral comparison
is the Oracle's; the Workbench boot script has no input yet (the acceptance
set's Workbench Progress rule needs only quiescence).
