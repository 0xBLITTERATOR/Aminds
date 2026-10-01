# R0513 — the Perceptual Oracle, frames

**OPENED 2026-10-01**, the first release of the Perceptual Oracle
milestone. Builds the frame half of the instrument Manifest §17.8 defines
and proves it against the broken builds the Roadmap names. A host tool;
no machine change; the Reference untouched (its exporter grows, its golden
manifests do not move — `check_reference_frozen.sh` and the unchanged
`golden/` show it).

## Gate 0

The frame rule needs rows, not fields; R0508's manifest hashes a whole
field. The exporter therefore gains a per-row stream (AMROWS1) beside the
manifest, and the Oracle reads two such streams. The rule's two derived
numbers — the admitted span of an event and the per-frame cap — come from
§17.3's placement of estimated events (`specs/oracle_frames.md`); no other
constant exists in the tool. The broken builds are *builds*: the exporter
compiled with a named fault, never an edited golden file.

## Gate 1 — specification

`specs/oracle_frames.md`; the suite `tests/host/test_oracle_frames.c`
(T1–T8: self, one row without and with an event, the span's edges, the
cap, a shifted frame, drift pairing, a malformed stream) is its executable
form: **13 checks, 0 failures.**

## Gate 3 — implementation

`tools/oracle/oracle.{h,c}` (AMROWS1 reader, `ao_compare_field`, events,
`ao_frames_run`), `oracle_main.c` (`oracle frames --ref --new [--events]
[--drift] [--fields]`); `tools/refexport`: `--rows`, `RX_FAULT` 1–4 with
the manifest's `FAULT` line; CMake: `oracle_core`, `oracle`,
`test_oracle_frames` (in `verify`), `refexport_fault1..4`.

## Gate 4 — host (`docs/evidence/broken_builds_verdicts.txt`)

2,600 fields of *State of the Art* on the Reference library:

| compared against the Reference | verdict | fields failed / rows rejected |
|---|---|---|
| the Reference, a second export | **PASS** | 0 / 0 — 2,600 exact |
| `RX_FAULT=1` palette shift | **FAIL** | 2,600 / 803,642 |
| `RX_FAULT=2` dropped line | **FAIL** | 2,600 / 353,917 |
| `RX_FAULT=3` detuned audio | PASS (not a frame fault; R0514's) | 0 / 0 |
| `RX_FAULT=4` one field early, drift 0 | **FAIL** | 1,055 / 271,711 |
| `RX_FAULT=4`, drift −1 | PASS | — |

The last row is the finding to carry: **a frame Oracle given a free drift
would accept a stage reached a field early.** The drift must come from the
Progress rule, bounded per stage (R0515), never searched for; this is why
§17.8 ties the pairing to "the drift measured at that point in the stage".

## Gate 5 — FROZEN 2026-10-01

§32.1: T1–T8 green (13/0) and the four broken builds judged as the Roadmap requires; §32.2: a tool and its library, no machine change; §32.3: host `verify` **rc 0, 29,710 `[PASS]`, 0 `[FAIL]`** (`logs/r0513_verify.log`); §32.4: this document, the spec, the verdicts. Known limit carried as O-DRIFT: the drift is a command-line value until R0515's Progress rule supplies it per stage.
