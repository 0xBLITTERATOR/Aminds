# R0424 — RP2040 Firmware for Solution B (R-d)

**Status:** host-verified core, **awaiting Gate 2**; the keymap table
is an unmet dependency (Francesco's) and the on-device USB validation
is his hand-off. **Date:** 2026-09-02. **ADR:** ADR-0034
D3.5/D3.6/D4/D5; no new ADR. **The second codebase** — a separate
firmware tree with its own provenance and build.

## Scope

**IN:** the host-testable firmware logic — the keyboard state machine
(`am_kbd_state.c`: Caps Lock LOCKING owned keyboard-side per node0175;
the Ctrl-Left-Amiga-Right-Amiga combo → a distinct RESET packet per
ADR-0034 D3.6) and the packetizer (`am_packetizer.c`: the frozen
contract's own `am_pkt_encode`, a running SEQ), proven through the full
**R-d → R-c loop** on the host; the SDK-build deliverables (a `main.c`
skeleton, `tusb_config.h`, `CMakeLists.txt`, the keymap seam).

**OUT:** anything Pi-side (R-a/R-b/R-c); the USB HID host and UART/PIO
transmit (SDK glue, on-device); **the keymap table itself** (unmet
dependency — see the Gate 0 record).

## Gate history

- **Gate 0 (2026-09-02):** `docs/research_gate0.md` — contract +
  ADR-0034; the Caps Lock and combo behaviours sourced via R0419; the
  keymap dependency recorded as unmet.
- **Gate 1 (2026-09-02):** `specs/` (the contract copy); the seams.
- **Gate 3 (2026-09-02):** `firmware/rp2040/src/am_kbd_state.c`,
  `am_packetizer.c`; the headers; the SDK skeletons;
  `firmware/rp2040/tests/test_rp2040_firmware.c`.
- **Gate 4 (2026-09-02):** full `verify` green — **27,369 / 0** —
  including the R-d → R-c loop.
- **Gate 2:** pending.
- **On-device:** the USB-keyboard validation is **Francesco's alone**
  (`host/validation_report.md`), and needs the keymap first.

## The reentrancy bug the plan forbids — not carried

The supplied proposal called `tuh_task()` inside its reset path,
re-entering the USB stack from a report callback. R-d does not carry
it, by construction: the reset is an `am_kbd_mcu_key` edge that emits a
RESET event through the packetizer; nothing in `am_kbd_state.c` or
`am_packetizer.c` calls any USB routine, and `main.c`'s single
`tuh_task()` is in the main loop, never a callback. The host test's
anti-storm case pins the "one RESET per completed combo" behaviour.

## Honest limitations

1. **The keymap table is not landed** (Gate 0). The host acceptance
   that does not need it is green; the USB path needs it.
2. **The SDK image was not built** (no Pico SDK here; hardware domain).
   The host-testable logic is compiled and tested in the root `verify`;
   `main.c`/`tusb_config.h`/the SDK `CMakeLists.txt` are skeletons for
   Francesco's `build-rp2040`.
