# R0430 Gate 1 — the reachability invariant, and the three assignments

## 1. The invariant (normative)

> **Every A500 raw key code must be producible by a key that a PC
> keyboard actually has.**

Formally, for each raw code in the A500 key set, at least one of:

1. a HID **key-slot** usage that maps to it and that a PC keyboard
   carries, or
2. a HID **modifier bit** that maps to it and that a PC keyboard
   carries.

with two deliberately conservative definitions:

- **Key-slot usages a PC keyboard carries: `0x04`–`0x65`** — the whole
  physical keyboard through "Non-US backslash", plus `0x65`
  Application/Menu. Usage `0x66` and above (Power, F13–F24, Execute,
  Help, Menu, Select, Stop, Again, Undo, Cut/Copy/Paste, Find, the
  volume trio, the international/LANG usages) name keys that live on
  terminals, Sun or Mac boards, or nothing at all. **HID `0x75`
  "Keyboard Help" is inside this excluded range, and excluding it is
  the entire point.**
- **Modifier bits a PC keyboard carries: bits 0–6 only.** Both Ctrls,
  both Shifts, both Alts (AltGr is the right Alt) and the left GUI are
  universal. **Bit 7, Right GUI, is NOT counted:** a large class of PC
  keyboards — including the one R0424 was validated on — has AltGr,
  Fn, Menu, Ctrl right of the space bar and no right Windows key. Any
  Amiga key that must be typable therefore needs a key-slot position
  too. Without this clause the invariant would call Right Amiga
  reachable and would have missed the defect that produced this
  release.

**Variant rule.** The two ISO-only positions (Amiga `0x2B` non-US `#`,
`0x30` non-US backslash) are exempt on ANSI: the physical keys do not
exist there, so their absence is correct, not a defect.

**Where it lives.** `firmware/rp2040/tests/test_am_keymap.c`, run in
`verify` as the `am_keymap` suite, over both variants. It is an
acceptance test, not a runtime check: it constrains the table, and the
device pays nothing for it.

## 2. The three assignments (Francesco's, 2026-09-03)

| Amiga | PC key | HID | note |
|---|---|---|---|
| `0x5F` HELP | **End** | `0x4D` | replaces HID `0x75`, which no PC keyboard sends |
| `0x5A` KP `(` | **Insert** | `0x49` | the Amiga numpad's top row is `( ) / *`; the PC's is NumLock `/ * -`, so the two parens have no numpad position left |
| `0x5B` KP `)` | **Home** | `0x4A` | same |

These are **adapter positions, not Amiga ground truth** (Gate 0, half
B). Nothing downstream of the table can tell which physical key
produced a raw code, so the choice costs no fidelity; it is recorded as
a decision with an owner rather than presented as sourced.

**HELP MOVES, it does not gain an alias.** `am_keymap_validate` forbids
two HID positions carrying one Amiga code — the invariant that catches
a colliding table — so `{0x75, 0x5F}` is deleted rather than kept
alongside `{0x4D, 0x5F}`. A keyboard that really does send `0x75` (no
PC keyboard does) loses nothing it ever had.

## 3. What is deliberately NOT changed

- **Right Amiga's unfolded alias** (residual R0424-KM-2) stays as it
  is: modifier bit 7 and the Menu key both produce `0x67`, diffed
  independently. Out of scope here, trigger unchanged.
- **The 0x00–0x3F block's absolute values** (residual R0424-KM-1) are
  not re-derived; this release changes reachability, not values.
- **No behavioural change anywhere else.** The state machine, the
  packetizer, the HID report module and the Pi decoder are untouched:
  three table entries and one test.
