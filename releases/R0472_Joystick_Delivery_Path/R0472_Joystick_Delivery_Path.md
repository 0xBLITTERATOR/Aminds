# R0472 — The joystick's delivery path: a USB gamepad reaching the controller port

**OPENED 2026-09-19** under Manifest §28.3. Owner: the **Platform Input** track.
Registered 2026-09-18 as condition **C-12** of R0471's fifth blind Gate 2, which
required it to be a release rather than a paragraph inside another row's prose.

Its blocker was R0473, whose Gate 3 is done, so it opens.

## Two findings, and they pull in opposite directions

**The Pi half is already built.** R0471 delivered one model for both device
classes — it had to, because `am_chipset_pot_pins` writes all four pot pins in a
single store — so the joystick's four directions, its two buttons (PA6/PA7 and
pot pin 9), its per-class attach and detach, its empty-port posture and its
after-reset held-direction case all exist and are **already exercised by the
host oracle**. **R0472 is a firmware-only release.**

**The firmware half is the hardest of the three device families.** There is
**no USB boot protocol for a gamepad**: the interface protocol enum holds
exactly NONE, KEYBOARD and MOUSE (`tinyusb/src/class/hid/hid.h:70-72`), so a
pad enumerates as **NONE** — the branch R0473's mount callback refuses, and
refuses correctly, since `tuh_hid_set_protocol` is unsupported for it.

So R0473's shape does not transfer. A boot mouse has a fixed five-byte layout
the SDK declares as a struct; a gamepad's layout is whatever its **report
descriptor** says, and two pads need not agree on axis count, axis width,
signedness, hat encoding or button order.

## What it owes

1. A third mount instance (`g_pad_mount`) — one variable, on R0473's precedent.
2. A way to locate four directions and two buttons in an **arbitrary** report.
   `tuh_hid_parse_report_descriptor` (`hid_host.h:88`) is the route TinyUSB
   offers, and the descriptor already arrives at `tuh_hid_mount_cb` as the third
   argument this firmware currently discards.
3. The mapping decision below.
4. Host tests on the existing loop harness, which already carries both families
   to the Pi's own decoder.

## What is Francesco's, and Gate 1 waits on it

**Which physical control becomes "forward".** The Amiga wants four switches and
two buttons; a modern pad offers two sticks, a hat, triggers and a dozen
buttons, so this is a convention that decides what his hardware does — the same
kind of decision the controller ports were. The candidates:

1. **The hat switch (D-pad)** — closest to an Amiga joystick, and what a period
   game expects.
2. **The left analogue stick, thresholded** — needed for pads without a usable
   hat, and it introduces a second convention: where "pushed" begins.
3. **Buttons by index** for fire 1 and fire 2 — which physical buttons those are
   differs per pad.
4. **Support only the narrow case** — a device whose descriptor yields a hat and
   two buttons — and **refuse the rest visibly**. Cheapest to validate, and the
   most honest about what has actually been tested.

**Gate 1 does not begin until that choice is made**, because every acceptance
criterion depends on it.

## Status

**OPEN. Gate 0 COMPLETE 2026-09-19** (`docs/research_gate0.md`).
**Gate 1 BLOCKED on Francesco's mapping decision.**

**No ADR is expected.** ADR-0034 Amendment A1 already ratified `SW_STATE`, its
bit assignment and `DEV_STATUS`'s class bit; this release adds no packet type.

## The honest limits

- **A refused device must not be silent.** If a pad is rejected, a user plugs it
  in and nothing happens — the R0470 trap, where silence was read as a fault for
  three sittings. Making a refusal *observable* is part of this release, and the
  mechanism is not free: `DEV_STATUS`'s spare bits are reserved by the ratified
  amendment.
- **`hid_gamepad_report_t` exists in TinyUSB and binds nothing.** It is that
  library's own device-side convention; treating it as a layout real pads send
  would be exactly the unsourced assumption this project keeps paying for.
- **Acceptance is on the board, and it is Francesco's** — a guest playing with a
  real gamepad.
