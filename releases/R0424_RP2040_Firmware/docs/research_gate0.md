# R0424 (R-d) — Gate 0 record — the RP2040 firmware

**Date:** 2026-09-02. **Ground truth:** the frozen packet contract
(§6 codec, shared verbatim as `include/aminds/am_packet.h`) + ADR-0034
D3.5/D3.6/D4/D5. Two behaviours the RP2040 owns are sourced to the
AHRM via R0419's Gate 0:

| Behaviour | Source (R0419 Gate 0) |
|---|---|
| Caps Lock LOCKING: keycode on PRESS only, up/down bit = LED state | node0175 (F-KB9) — "generates a keycode only when it is pushed down… the up/down bit will be 0 [LED on] / 1 [LED off]" |
| The reset-combo qualifiers: Ctrl 0x63, Left-Amiga 0x66, Right-Amiga 0x67 | node019C (F-KB10 context) |
| The combo is Ctrl + both Amiga keys → reset | node0179 |

No AHRM SWEEP of its own: the framing is [G0]-free (our invention),
and the keyboard behaviours were already swept at R0419. This is a
delta on that record plus the contract.

## The unmet dependency, stated plainly

The plan (release_plan_input.md §0/§2 R-d) has R-d **"reuse
`am_keymap.*` (+ `test_am_keymap.c`) WHOLESALE"** from Francesco's
supplied proposal. **Those files were never landed in this
repository.** There is nothing to reuse. R-d therefore:

- **delivers everything that does not depend on the full keymap
  table** — the packetizer and the keyboard state machine (Caps Lock
  locking, the reset combo), which operate on already-mapped Amiga raw
  codes and the handful of named qualifier codes, proven host-side
  through the full R-d → R-c loop;
- **leaves the keymap as a clean seam** (`am_keymap.h`,
  `am_keymap_hid_to_amiga`) that the real table drops into;
- **does not fabricate the table.** Building ~100 entries and calling
  them "the reused, already-tested keymap" would be a fabrication, and
  a single wrong entry only Francesco's on-hardware USB test could
  catch — which is exactly why the plan reserved it as a reuse.

**Francesco's decision:** land the supplied `am_keymap.*`, or instruct
R-d to build it from the AHRM raw-keycode tables (node019A-D, node017A)
against the USB HID Usage Tables (keyboard page 0x07). Until then the
acceptance criterion "`test_am_keymap.c` (already green)" cannot be
met, because neither the map nor its test exists; the other two
acceptance criteria (packetizer round-trip, Caps Lock/combo state) are
met.
