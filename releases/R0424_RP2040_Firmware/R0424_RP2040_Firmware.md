# R0424 — RP2040 Firmware for Solution B (R-d)

**Status: FROZEN (Gate 5) 2026-09-03.** **Gate 2 approved by Francesco 2026-09-02**
(scoping resolved — the keymap rides in R0424 as explicitly-gated
scope; residual R0424-KM-1 to be verified by Francesco in review).
**FROZEN (Gate 5) 2026-09-03: on-device validation COMPLETE, all seven
checks PASS.** The first pass returned 6 of 7 with the reset combo KO;
the cause was found, repaired and re-tested on a re-flashed image the
same day (see below). The
keymap is landed and cross-checked. The on-device USB validation (part of
acceptance, Francesco's alone) was run on the board 2026-09-03 and is
complete. **Dates:** opened 2026-09-02, frozen 2026-09-03. **ADR:** ADR-0034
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
- **Gate 2 (2026-09-02):** independent Opus review — **PASS WITH
  CONDITIONS (2)**, recommended for Francesco's approval (not a
  self-completed gate: authority boundary). Both conditions applied and
  verified this date (see below); the review's scoping question is
  carried to Francesco. Full verdict in the state file's live register.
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

## Gate 2 conditions — applied and verified

1. **Condition 1 (medium-high) — the landed keymap needs its own gate;
   two boundary issues.** *Applied:* a full Gate 0 cross-check of the
   table against the AHRM was run and recorded
   (`docs/keymap_gate0_crosscheck.md`) — every text-reachable code
   matches; the 0x00–0x3F block is a figure-only residual (below). The
   duplicate qualifier-code definitions (§16.3) are reconciled
   (`am_kbd_state.h` aliases `am_keymap.h`, one source of truth); and
   `am_keymap.c` is added to the freestanding syntax check. *For
   Francesco:* whether the keymap rides in R0424 (as this
   explicitly-gated scope expansion) or becomes its own release is his
   call — carried to approval, not decided here.
2. **Condition 2 (medium) — anti-storm test was partially vacuous.**
   *Applied:* the prior case used a non-qualifier key (0x20) that never
   enters the reset path, so removing the one-RESET latch (mutation M3)
   survived it. A real guard was added — a *duplicate qualifier
   down-edge while all three are held* — which passes on the correct
   code and now catches M3 (both reproduced). The overstated comment is
   corrected to what each case actually shows.

## On-device validation, 2026-09-03 — the reset combo was unreachable

Francesco validated the on-device checks: six of seven PASS, the reset
combo **KO — no RESET packet ever emitted**. The defect was not in the
logic, which emits exactly one RESET in every ordering when re-run
host-side, but in the **keymap's reachability assumption**: Right Amiga
was produced only from HID modifier bit 7 (Right GUI), and the keyboard
in use has no right Windows key at all (its bottom-right block is
AltGr, Fn, Menu, Ctrl). Ctrl (0x63) and Left Amiga (0x66) arrived on
the Pi; Right Amiga (0x67) could not, so the combo never completed.

**Why every host test stayed green.** `test_reset_combo` injects
`AM_KEY_RIGHT_AMIGA` straight into the state machine — an Amiga raw
code the real hardware could never produce for this keyboard. The test
proved the latch and assumed the event. This is the second defect of
that exact shape in this release (the first was the report-diff logic
living as comments inside `main.c`): **a seam the host suite reaches
only by injecting its input is a seam the device can still fail at.**

**The repair.** `am_keymap.c` gives the Application/Menu key (HID usage
`0x65`) the Right Amiga position. It is the only key in that block with
no Amiga equivalent — AltGr *is* the Amiga's Right Alt `0x65`, and Fn
never reaches the host — and it sits in the same region of the bottom
row. Right GUI still maps to Right Amiga, so full-size keyboards are
unaffected. Stated for what it is: an **adapter accommodation for a PC
form factor**, not Amiga ground truth (the A500 has no Menu key), and
nothing downstream of the table can tell which physical key produced
`0x67`.

**The regression net.** `test_rp2040_firmware` now links
`am_hid_report.c` and `am_keymap.c` and drives the combo from HID boot
reports — the bytes a USB keyboard actually sends — through the full
chain to the Pi decoder, with Right Amiga arriving from a *key slot*.
`test_am_keymap` and `test_am_hid_report` gained their own cases. All
three suites fail when the Menu mapping is removed (mutation-checked,
the Condition 2 discipline). `verify` green: **143/143 ctest**.

**Re-tested and PASS (2026-09-03).** Francesco re-flashed the repaired
image: Ctrl + left Windows + Menu produces exactly one RESET packet, no
key storm. All seven on-device checks PASS, acceptance is complete, and
the release is **FROZEN at Gate 5** with `verify` green — **143/143
ctest, 0 failures**.

## Honest limitations

1. **The keymap table is landed** (supplied 2026-09-02), host-green
   (`test_am_keymap`), and cross-checked against the AHRM
   (`docs/keymap_gate0_crosscheck.md`). **Residual R0424-KM-1
   (Francesco):** the 0x00–0x3F block (letters, digits, base
   punctuation/numpad) is figure-only in the AHRM (node019A, rule
   A-iv-quater) and unverified against a text ground truth — it stands
   on its cited RKRM source plus the suite's structural invariants
   (no-duplicate, 7-bit, home-row, numpad non-collision). Trigger:
   verify against the AHRM figure or the RKRM table at review or during
   on-device validation, where a wrong entry shows as one wrong key.
   The remaining USB-path validation is on-device (Francesco's).
2. **Residual R0424-KM-2 (Francesco): the Right Amiga alias is not
   folded.** HID modifier bit 7 (Right GUI) and the Application/Menu key
   (usage 0x65, a key slot) both produce `AM_MOD_RAMIGA`, and
   `am_hid_report.c` diffs the two halves of the report independently.
   On a keyboard that has *both* keys, holding both and releasing one
   emits a Right Amiga BREAK while the other is still down. Left
   deliberately unfolded: the fold would have to cross the
   modifier/key-slot boundary and would disturb the
   qualifier-before-key edge ordering the chord depends on, to repair a
   case that cannot arise on a keyboard with only one of the two keys —
   including the reference keyboard, which has no right GUI key.
   Trigger: reopen if a keyboard with both keys is used for validation
   and a stray Right Amiga BREAK is observed, or if the fold is wanted
   for its own sake.
3. **The SDK image was not built** (no Pico SDK here; hardware domain).
   The host-testable logic is compiled and tested in the root `verify`;
   `main.c`/`tusb_config.h`/the SDK `CMakeLists.txt` are skeletons for
   Francesco's `build-rp2040`.
