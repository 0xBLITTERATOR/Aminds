# R0436 — Platform Output, release 1: the display framebuffer

**Status:** **OPEN — Gate 0 complete, Gate 1 (ADR) in progress
(2026-09-05).** **Milestone:** Platform Output (Roadmap v1.4), its first
release and design-phase opener. **ADR:** ADR-0044 (a HAL display-sink
boundary — ADR-0008's deferred interface, §14.4/§6.3), blind-reviewed
(Gate 2), **ratified before implementation — the one hard stop.**
**Model policy:** Opus for Gates 2 and 3 (a new HAL boundary). Gate 0
record: `docs/research_gate0.md`.

## Objective

Make Denise observable on the reference hardware (§34.7): read the
Display Representation (`am_chipset_display_line`) through a new HAL
display sink and draw it to a VideoCore framebuffer on the Pi 4,
free-running and ungoverned — enough to see the picture and to measure
what the Pi 4 display path accepts, which the milestone's pacing release
then consumes (Exec §4.4, deferred here).

## Scope

IN: the HAL display-sink interface and its host mock; the Pi 4
mailbox-framebuffer implementation; the Display-Representation → framebuffer
mapping; a free-running draw (no governor); the observability
demonstration and the first Platform-Output cost component the RTF-3
condition needs.

## Exclusions

The pacing governor and the two-physical-clocks decision (the next
release; Exec §4.4 — undecidable without this release's measurement);
audio output (§21.4); input latency (the latency annex); the Stage-5
SMP question; custom PAL display timing; any change to a `src/machine/`
ENGINE (chipset/cpu/timing semantics). *(Corrected at ADR-0044 Gate 2
attempt 1's B1: this release DOES add one call site to
`src/machine/am_bus.c` — the NULL-guarded per-CCK display-sink hook —
which is a change to the bus coordinator, not to any engine and not a
semantic change; the earlier "any `src/machine/` engine change" wrongly
read as excluding the bus edge too.)*

## Constraints

§21.3 (the framebuffer is filled only from the Display Representation,
never bypassing Denise); §14.4/§6.3 (the HAL boundary is proposed and
ratified, not imposed); §6.5 (no engine semantics change and every existing
`verify` result bit-identical — the sink is an optional NULL-guarded
hand-off on the bus, state-neutral, off by default; *ADR-0044 attempt 1
B1/C1 corrected the earlier "machine model untouched," which overstated
it — the bus gains one call site*); §34.5/§34.7 (bare-metal validation and observability).

## Expected behaviour

On the host: the mock sink receives every completed line and a test
reconstructs a frame from the R0427–R0431 listings, byte-checked. On the
Pi 4 (Francesco): the mailbox framebuffer comes up, Denise's picture
appears, and its refresh/tearing/latency are measured for the pacing
release.

## Completion criteria

Gate 0 (complete); ADR-0044 proposed, blind-reviewed, ratified; Gate 3
within bounds; Gate 4 host mock green; Gate 5 freeze; the bare-metal
bring-up and its measurements are Francesco's (§34.5).

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-05, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-05, in progress):** ADR-0044 drafted.
- **Gate 2:** blind Opus architecture review (the ADR-0008 interface).
- **Ratification pause — Francesco (§6.3): the HAL display-sink boundary
  and the pacing deferral.**
- **Gate 3/4:** the interface, the mock, the mapping, the Pi 4
  implementation; host mock green.
- **Gate 5:** freeze; the bring-up hand-off to Francesco.
