# Gate 2 — Architecture Review — R0424 (R-d): RP2040 Firmware

**Reviewer model:** Opus 4.8, effort Max (fresh context, independent).
**Date:** 2026-09-02. **Reviewed commit:** `9dc78d9` (pre-keymap).
**Verdict: PASS WITH CONDITIONS (2), recommended for Francesco's
approval** — not a self-completed gate (authority boundary, Manifest
*Human and AI Collaboration*).

The Machine Timing design-phase Fable/Opus pin is CLOSED and does not
apply; this Input-milestone Gate ran on the ordinary Opus default.

## What is genuinely new

R0424 is the **second codebase** — a separate firmware tree
(`firmware/rp2040/`, Pico SDK, freestanding MCU), the far side of the
D4 two-codebase boundary instantiated for the first time. A new
architectural *surface*, not a new *decision*: ADR-0034 D4/D5/D3.5/D3.6
and the frozen packet contract already govern every choice. **No new
ADR** (recorded in the state file per convention).

## Boundaries (verified)

- **§14.2 / D5 placement:** keymap/Caps-Lock/combo firmware-side, CIA-A
  model agnostic — correct.
- **§14.4 / D4:** only `am_packet.h` shared, verbatim, one copy — both
  sides `-I` the same root file. Confirmed.
- **§16.2 isolation / §15.6 ownership:** the MCU owns caps/combo/reset
  state, the Pi decoder owns held[]/last_seq; only packets cross.
- **§16.3:** clean in the committed release; **violated in the
  uncommitted keymap** (duplicate qualifier codes) — Condition 1.

## CONDITION 1 (medium-high) — the landed keymap needs its own gate

The supplied keymap does not implement the guessed seam
(`am_keymap_hid_to_amiga` is gone); it exposes `am_keymap_build` /
`am_keymap_modifier` / `am_keymap_validate`, and landing it rewired
`main.c` and added new surface (ANSI/ISO variant, modifier-byte path)
not in R-d's spec. A ~100-entry table needs its own Gate 0 (RKRM/AHRM
cross-check), not a spot-check. Two concrete issues: qualifier codes
0x62/0x63/0x66/0x67 defined twice (`am_kbd_state.h` `AM_KEY_*` +
`am_keymap.h` `AM_MOD_*`), and `am_keymap.c` absent from the
freestanding check. The scoping decision (own release vs R0424 scope)
is Francesco's. **Not a defect in committed R0424.**

## CONDITION 2 (medium) — the anti-storm test was partially vacuous

Mutation M3 (remove the one-RESET latch) SURVIVED the suite: the
anti-storm case exercised a non-qualifier key (0x20) that never enters
the reset branch. The code IS correct (probed with a duplicate
qualifier-down storm vector: correct=1 reset, latch-removed=2), but
unguarded, and the "pins one RESET" claim was overstated. Fix: add a
duplicate-qualifier-down guard; correct the claim.

## Verified-correct ledger

1. Caps Lock (node0175 verbatim) — keycode on press only, up/down bit =
   LED; MAKE 0x62 lock-on / BREAK 0x62 lock-off, release swallowed.
   Mutation M1 caught.
2. Combo codes (node019C 62/63/66/67; node0178 "Ctrl + both Amiga")
   match; combo_held==0x07; RESET out-of-band (D3.6, no SDR byte).
   Mutation M2 caught.
3. SEQ wrap (600 packets, no false gap) + real gap → release-all.
   Mutation M4 caught.
4. Reentrancy impossibility — no USB routine in the state machine /
   packetizer; `tuh_task()` only in main loop.
5. `am_kbd_mcu_t` rename necessary (enum collision with
   `am_kbd_model.h`'s `am_kbd_state_t` in the loop TU).
6. Two logic files compiled + freestanding-checked; `main.c` honestly
   a skeleton.

## Note (not blocking)

`verify` reproduced at 138/138, 0 failed. The 27,369 assertion figure
brackets inside an independent [27,348, 27,488] count — consistent, not
a defect. *(Superseded post-review: R0424 now anchors Gate 4 to the
ctest suite metric, 139/139 after the keymap suite.)*

## Disposition (applied 2026-09-02, main session)

Both conditions applied and verified; keymap Gate 0 cross-check
recorded (`keymap_gate0_crosscheck.md`) with the 0x00–0x3F figure-only
residual (R0424-KM-1) owned by Francesco. Scoping recommendation: keep
in R0424 as explicitly-gated scope; carried to Francesco's approval.
