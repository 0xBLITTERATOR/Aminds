# R0422 — Input HAL Bridge (R-c)

**Status:** host-verified, **awaiting Gate 2**, then the on-hardware
UART-ingest hand-off to Francesco. **Date:** 2026-09-02. **ADR:**
ADR-0034 D2 (ratified); no new ADR. **The Input work's FIRST
hardware-touching release.**

## Scope

**IN:** the Pi-side packet decoder (byte-wise resync, SEQ-gap and
detach release-all, version handling) — platform-neutral and
host-tested; the packet→Ordered-Input-Event mapping into the R-b
model; the shared `am_packet.h`; the RPi4 platform driver
(`kbd_input.c`) and a non-blocking UART RX.

**OUT:** the RP2040 firmware (R-d); the multi-core Deterministic Event
Boundary queue (Exec-Architecture v1.4 §10, still PROPOSED — not built
here, §6.3); any CIA/keyboard behaviour (R-a/R-b, frozen); full
machine integration on the Pi (R-e).

## Gate history

- **Gate 0 (2026-09-02):** `docs/research_gate0.md` — ground truth is
  the frozen packet contract + ADR-0034 D2; no AHRM sweep (the framing
  is our own invention, [G0]-free).
- **Gate 1 (2026-09-02):** `specs/input_bridge.md`; the shared header.
- **Gate 3 (2026-09-02):** `src/hal/am_input_bridge.c`,
  `src/hal/rpi4/kbd_input.c`, `include/aminds/am_packet.h`,
  `include/aminds/am_input_bridge.h`, the non-blocking UART RX;
  `tests/machine/test_input_bridge.c`.
- **Gate 4 (2026-09-02):** full `verify` green — **27,355 / 0**.
- **Gate 2:** pending.
- **Bare-metal:** the on-hardware UART-ingest check
  (`host/validation_report.md`) is **Francesco's alone** — the agent
  prepares the artifact and STOPS here, as the plan requires of the
  first hardware-touching release.

## The one architectural judgement

The Deterministic Event Boundary's ordered queue is still PROPOSED, so
R-c does not build it. The bridge produces Ordered Input Events and its
two sinks are the seam the queue slots into when ratified — recorded so
the boundary release inherits a producing point rather than a rebuild.

## Honest limitation

The **bare-metal build itself was not compiled** in this session: there
is no cross toolchain here and it is the hardware domain. The sources
were added to the RPi4 `CMakeLists.txt` and the platform-neutral parts
build clean host-side; the cross-compile is the first line of the
validation report for that reason.
