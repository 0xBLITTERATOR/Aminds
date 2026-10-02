# R0517 — Scanline Skeleton, step 1: the line loop, the barrier and its hash

**OPENED 2026-10-02 at Gate 0**, the first implementing release of the
Scanline Skeleton milestone under **Manifest v2.1** (ratified 2026-10-02)
and **ADR-0063/0064/0065 revision 11** (ratified the same evening). Roadmap
v2.1 §9B, *Scanline Skeleton*: *"the line clock around the Reference's bus
loop … the barrier and its merge"*. This release builds the loop and the
barrier **with the machine's code unchanged**: Denise and Paula's output stay
inline (their detachments are R0518 and R0519, each with its ADR), so the
machine's output is the Reference's by construction and the release proves
the loop, the barrier's instruction-step semantics, the hash and the input
predicate — nothing else.

## Scope (ADR-0063 D1, D4, D5, D6; ADR-0064 D3, D5; ADR-0065 D1–D2)

1. **`am_machine_line(am_machine_t *, am_line_result_t *)`** in the new
   machine (`src/machine`, which at this commit is the Reference's code —
   `reference/` stays its frozen copy): calls `am_machine_step` until the
   beam has passed the current line's last colour clock, returns at that
   step boundary. A step that spans *k* line ends returns *k* in the result,
   in line order, so the caller runs *k* barriers at one boundary
   (ADR-0063 D1).
2. **The barrier**: at each returned line end, in order — the merge that
   remains (nothing yet: Denise's deltas arrive with R0518, the HAL-side
   models' steps with R0520; this release records the *point* and the order
   as code, with the hooks empty), the input events due under the exporter's
   own predicate (moved from `refexport.c`'s loop into the machine's barrier
   so that host and board apply input at the same step boundary), and the
   **hash** (3).
3. **The per-line hash** (ADR-0063 D2 (e), D5): FNV-1a 64 over the line's
   chip- and slow-RAM write stream (an `am_memory` write hook recording
   address, width, value per store — the bus process is the only writer),
   the medium's write stream, and the named scalar state of `am_timing_t`,
   `am_bus_t`, `am_cpu_t`, `am_chipset_t`, `am_drive_t` with host pointers
   and the fields Denise's process and Paula's output will own excluded,
   the overlay flag, the keyboard and pointing models' state, the medium's
   identity. Exported per line by `refexport --barriers <file>` (AMBAR1: one
   64-bit hash per line) for the determinism check.
4. **The determinism check** (ADR-0063 D5): `tools/oracle barriers A B` —
   two runs' per-line hash streams compared; the first difference, if any,
   named by field and line. Run on the three titles in verify.
5. **Line-record stamping**: the per-colour-clock stamp the record will
   need (`am_timing_t.cck` is already monotonic; the record itself is
   R0518's).

Out of scope, deliberately: any change to the bus loop's semantics, Denise,
Paula, the HAL-side models, the board image's governor.

## Acceptance (Gate 4)

- The Oracle on the three titles against `golden/*`: **exact** — Frames
  with zero admitted rows, Audio exact, Progress drift 0 at every anchor
  (`ε = 0`, ADR-0065 D5) — proving the loop and the barrier-side input do
  not perturb the machine.
- Two host runs of each title: identical per-line hash streams
  (`oracle barriers`), 12,800 / 12,000 / 6,000 fields.
- The hash's cost measured against `golden/*/profile_host.txt` and stated
  (Manifest §7.3: Performance third; the write-stream hook is the item to
  watch).
- `verify` green; the Reference guard (`check_reference_frozen.sh`)
  untouched.

## Gates

| gate | state |
|---|---|
| 0 | **OPEN 2026-10-02** — this document |
| 1 | specification: `specs/line_loop.md` (the loop's predicate on `am_timing_t`, the k-line case, the barrier order, the hash's field list, the exporter's `--barriers` format, the oracle `barriers` verdict) |
| 2 | proven pattern on a ratified ADR: main session |
| 3 | implementation |
| 4 | acceptance above |
| 5 | freeze |

## What follows

R0518 Denise detached onto the line record (ADR-0066); R0519 Paula's
output stage (ADR-0067); R0520 the HAL-side models' two halves and the
board's input at the barrier (ADR-0068); R0521 the exporter's record and
the complete hash (ADR-0069); then the milestone's acceptance — Workbench
1.3 passing the Oracle exactly on the detached machine — and its closure.
