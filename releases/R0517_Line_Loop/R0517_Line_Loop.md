# R0517 — Scanline Skeleton, step 1: the line loop, the barrier and its hash

**FROZEN 2026-10-03** (opened 2026-10-02), the first implementing release of the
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
| 0 | **DONE 2026-10-02** — this document |
| 1 | **DONE 2026-10-02** — `specs/line_loop.md`: the step and the line (index = cck / 227), the k-line case, the barrier's order with its two empty slots, the hash's field list (R0517's subset, the complete list R0521's), the taps and why they are process-wide, AMBAR1, `oracle barriers`, the acceptance, the cost |
| 2 | **DONE 2026-10-02** — proven pattern on a ratified ADR (ADR-0063 D1/D4/D5 implemented as written; no new architecture): main session, no escalation |
| 3 | **DONE 2026-10-02** — `am_machine_line`, `am_line_attach/detach`, `am_line_fnv1a64` and the barrier hash in `src/machine/am_machine.c` (`am_machine_t` unchanged: the board's size assertion holds); the process-wide write taps in `am_memory.c` (`storage_byte_write`, the one funnel) and `am_drive.c` (`decode_sector`); `refexport_new` (`RX_NEW_MACHINE`: the loop by `am_machine_line`, `--barriers`, the footer's `barriers N writes M`); `oracle barriers`; CMake targets `refexport_core_new`, `refexport_new`, `test_line_loop`, in verify. The release's suite `tests/host/test_line_loop.c`: **15/0** — T1 2,000 calls end at step boundaries past the line's last clock with the index advancing by `lines_ended`; T2 a nasty blit holding the bus makes one call end ≥ 2 lines with one barrier per line; T3 two machines running a writing 68000 for 600 lines give identical hash streams with the same (> 1,000) tapped writes; T4 one byte written from outside at line 300 changes the stream from that barrier on; T5 the new-machine exporter twice over 40 fields: manifests byte-identical, AMBAR1 identical, one barrier per line. Two test-authoring errors on the way, both the test's: the no-ROM 68000 fetched through the reset overlay's ROM window (unarbitrated) so T2 never waited — overlay cleared; T3 expected writes from a 68000 executing zeros — a two-instruction writing loop poked in |
| 4 | **DONE 2026-10-02** — `tests/host/acceptance.sh`, record `docs/acceptance_2026-10-02.log`: **ε = 0 on all three titles** — the candidate manifests' F lines **identical** to the golden ones (12,800 / 12,000 / 6,000: frame hash, audio hash, samples, lines); Oracle `frames` PASS (every field exact, 0 admitted, 0 failed) and `progress --epsilon 0` PASS (every stage drift +0; Workbench quiescence OK) against a Reference run of the same build; **two candidate runs identical at every barrier**: 3,993,600 / 3,744,735 / 1,872,000 barriers (`oracle barriers`); tapped byte writes 155.8 M / 173.3 M / 13.7 M. Cost, measured solo (ADR-0063 Consequences): Capricorn One, 12,000 fields, the Reference's exporter then the new machine's, one at a time on the same host — **49.02 s against 50.16 s host time, +2.3 %** (`docs/cost_capricorn_*_solo.txt`; ratio 20.4 % → 20.9 % of real time); the acceptance log's larger gap (its candidate ran beside two other exporters on four cores while the golden profile was taken alone) is a confound, not the cost |
| 5 | **FROZEN 2026-10-03** — `verify` (Debug, the standing suite plus `test_line_loop`): **29,742 `[PASS]`, 0 `[FAIL]`** (`docs/verify_2026-10-03.log`); the Reference guard untouched; the board's `sizeof(am_machine_t)` assertion holds (no machine structure changed). Residuals: **R-SK10** the hash's field list is R0517's subset until R0521 completes it (ADR-0063 D2 (e)); **R-SK11** writes inside a multi-line step are attributed to the first barrier until R0518's per-clock record; **R-SK12** the write taps are process-wide, to move into the structs when the board image's size assertion is revised by the first board release of the Skeleton |

## What follows

R0518 Denise detached onto the line record (ADR-0066); R0519 Paula's
output stage (ADR-0067); R0520 the HAL-side models' two halves and the
board's input at the barrier (ADR-0068); R0521 the exporter's record and
the complete hash (ADR-0069); then the milestone's acceptance — Workbench
1.3 passing the Oracle exactly on the detached machine — and its closure.
