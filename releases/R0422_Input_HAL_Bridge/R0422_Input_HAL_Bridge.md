# R0422 — Input HAL Bridge (R-c)

**Status: FROZEN (Gate 5) 2026-09-03.** Host-verified, Gate 2
CONDITION PASS, and **on-hardware UART ingest validated by Francesco on
the board 2026-09-03 — all six checks PASS** (`host/validation_report.md`).
**Dates:** opened 2026-09-02, frozen 2026-09-03. **ADR:** ADR-0034 D2
(ratified); no new ADR. **The Input work's FIRST hardware-touching
release.**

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
  `tests/machine/test_input_bridge.c`. **Gate 2 conditions applied:**
  the missing `<stddef.h>` in `kbd_input.c` (it compiled nowhere and
  was broken — a `verify` freestanding syntax-check now guards the
  whole class); the dead `bad_version` branch removed (marker and
  version are one byte, so unknown-version collapses to `bad_sync` at
  the marker); an ARG≥0x80 masking test added.
- **Gate 4 (2026-09-02):** full `verify` green, now including a
  freestanding syntax-check of the RPi4 driver.
- **Gate 2 (2026-09-02): CONDITION PASS**, one blocking condition (the
  driver did not compile — missing `<stddef.h>`) and four
  non-blocking, all applied. The reviewer verified the decoder against
  its own probes and mutation set: no valid packet ever dropped, no
  invalid one ever decoded, resync never loops, the ARG mask is safe,
  RESET routes only through its sink.
- **Gate 5 (2026-09-03): FROZEN.** The on-hardware ingest table is
  complete — link-up, keypress make/break, a minute of typing with
  `bad_sync`/`bad_frame` at 0, detach release-all, and the RESET event
  routed through `on_reset` rather than the SDR. The last row became
  genuinely observable only after R0424's reset combo was repaired the
  same day (its qualifier was unreachable on the validation keyboard);
  the report says so rather than leaving the earlier mark unexplained.
  `verify` green at the freeze: **143/143 ctest, 0 failures.**
- **Bare-metal:** the on-hardware UART-ingest check
  (`host/validation_report.md`) is **Francesco's alone** — the agent
  prepares the artifact and STOPS here, as the plan requires of the
  first hardware-touching release.

## Two architectural judgements, made and recorded

**(a) The ADR-0008 abstract-HAL-interface revisit trigger is NOT
fired** (Gate 2, C4). That trigger anchors to a *core component
driving a physical output* (audio, re-pointed by ADR-0029 D8): the
core reaches OUT to a platform service. R-c is the opposite direction
— a platform service (the UART) feeds INPUT into the core through the
event boundary, and `uart0_rx_ready`/`uart0_getc_nb` are concrete
additions inside the PL011 driver, not an abstraction of it. So no
formal HAL interface is owed here; stated rather than left silent.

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
