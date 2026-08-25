# R0394 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Full suite

`verify`: **zero FAIL.** `check_no_dynamic_allocation.sh`: PASS.

## V-2 — Placement, measured not assumed

| symbol | before | after |
|---|---|---|
| `am_machine_profile_a500_pal` | `D` (writable) | **`R` (read-only)** |
| `am_machine_profile_a500_ntsc` | `D` | **`R`** |

Cross-check that the cause was understood: `k_opcode_table` is `d`
(holds function pointers), `k_timing_chk_w` and `k_timing_move_l` are
`r` (pure integers).

## V-3 — New coverage

- An NTSC machine composes; its clock is NTSC; the frame geometries of
  a PAL and an NTSC machine differ **through the composed machine**.
- A NULL profile returns `AM_ERROR_INVALID_ARGUMENT` and leaves the
  machine untouched.

## V-4 — Contract preserved

`am_machine_init`: same signature, same two error codes, same
zero-filled precondition. Every prior caller and test unaffected.

## V-5 — Not verified here

The independent ADR review pass (see the release document §6). This
release does not claim it.
