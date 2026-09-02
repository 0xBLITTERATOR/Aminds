# R0424 — RP2040 Firmware for Solution B (R-d)

**Status:** host-verified core, **awaiting Gate 2**. The keymap table
was supplied by Francesco on 2026-09-02 and is now **landed and
cross-checked** (see Gate history); the on-device USB validation
remains his hand-off. **Date:** 2026-09-02. **ADR:** ADR-0034
D3.5/D3.6/D4/D5; no new ADR. **The second codebase** — a separate
firmware tree with its own provenance and build.

## Scope

**IN:** the host-testable firmware logic — the keyboard state machine
(`am_kbd_state.c`: Caps Lock LOCKING owned keyboard-side per node0175;
the Ctrl-Left-Amiga-Right-Amiga combo → a distinct RESET packet per
ADR-0034 D3.6) and the packetizer (`am_packetizer.c`: the frozen
contract's own `am_pkt_encode`, a running SEQ), proven through the full
**R-d → R-c loop** on the host; the SDK-build deliverables (a `main.c`
skeleton, `tusb_config.h`, `CMakeLists.txt`); the HID→Amiga keymap
(`am_keymap.c`, supplied and now landed).

**OUT:** anything Pi-side (R-a/R-b/R-c); the USB HID host and UART/PIO
transmit (SDK glue, on-device). *(The keymap table, an unmet
dependency at Gate 0, was supplied and landed 2026-09-02 — no longer
OUT.)*

## Gate history

- **Gate 0 (2026-09-02):** `docs/research_gate0.md` — contract +
  ADR-0034; the Caps Lock and combo behaviours sourced via R0419; the
  keymap dependency recorded as unmet.
- **Gate 1 (2026-09-02):** `specs/` (the contract copy); the seams.
- **Gate 3 (2026-09-02):** `firmware/rp2040/src/am_kbd_state.c`,
  `am_packetizer.c`; the headers; the SDK skeletons;
  `firmware/rp2040/tests/test_rp2040_firmware.c`.
- **Gate 4 (2026-09-02):** full `verify` green — **139 / 139 ctest
  suites, 0 failures** — including the R-d → R-c loop and, after the
  keymap landed, the `test_am_keymap` suite (28 checks).
- **Keymap landed (2026-09-02):** Francesco supplied `am_keymap.h/.c`
  and `test_am_keymap.c`. Cross-checked against the AHRM raw-keycode
  tables — node019B (the 40–5F codes: Space/Backspace/Tab/KP-Enter/
  Return/Esc/Delete/KP-minus, the four cursor keys 4C–4F, F1–F10, the
  scattered numpad 5C/5D/5E, Help 5F all match) and node019C (the
  60–67 qualifiers, matching R0419). The 00–3F block lives only in a
  figure (node019A, no text — protocol rule A-iv-quater), but the
  suite enforces the home-row and no-duplicate-code invariants over
  it. Source-cited (RKRM Keymap Library), self-validating, green.
  As-supplied copies preserved under `tests/host/*.as_supplied.*`.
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

1. **The keymap table is landed** (supplied 2026-09-02) and its host
   acceptance (`test_am_keymap`) is green and cross-checked against the
   AHRM. The remaining USB-path validation is on-device (Francesco's).
2. **The SDK image was not built** (no Pico SDK here; hardware domain).
   The host-testable logic is compiled and tested in the root `verify`;
   `main.c`/`tusb_config.h`/the SDK `CMakeLists.txt` are skeletons for
   Francesco's `build-rp2040`.
