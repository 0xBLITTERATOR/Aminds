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

## The mapping, DECLARED — not waited on

**This release first declared Gate 1 blocked on Francesco's choice. That was
wrong, and it is corrected here rather than quietly.** The mapping is the same
class of decision as the controller-port pair, which was *declared* under the
ratification's authority with Francesco as owner and reversible with one word.
A convention about his hardware is not an input only he can supply; it is a
decision to take, record, and hand him the means to overturn.

> **DECLARED: the narrow case, option 4.** R0472 supports a device whose report
> descriptor yields **a hat switch and at least two buttons**. The hat's four
> cardinal directions become the four Amiga switches; its diagonals close two
> switches at once, which is what an Amiga joystick does and which CC-35
> already governs. **Buttons by descriptor order:** the first becomes fire 1
> (pin 6, CIA-A PA6/PA7), the second becomes fire 2 (pin 9, the pot pin).
> **Every other device is refused, and the refusal is OBSERVABLE** — never
> silent.

**Why the narrow case and not the analogue stick.** Three reasons, in the order
that decided it. **Historical fidelity first (§7.3):** an Amiga joystick is four
switches, and a hat switch *is* four switches — the mapping is an identity, not
an interpretation. **The stick needs a second convention** nothing sources: a
threshold, where "pushed" begins, which would be a number invented to two
decimal places and defended forever. **And it is the only option whose
acceptance is honest** — "it works with pads that have a hat" is a claim a
sitting can confirm or refute, where "it works with gamepads" is not.

**Owner: Francesco. Reversible with one word**, and the two things a word would
change are named so the cost is visible: adding the left stick means adding a
threshold convention (and a rowed residual for it); reordering the buttons means
one constant.

**The alternatives, recorded as rejected rather than left open** (§7.5). This
document briefly carried them as an open question *after* the declaration above
had answered it — a document that announces a decision and then asks for it is
unreadable, which is the defect two ADRs were rewritten to remove this same
morning. Repaired here for the same reason.

- **(A) The left analogue stick, thresholded** — rejected for now. It is the
  only option that serves pads with no usable hat, and it is what a word from
  Francesco would add; it is not free, because it needs a **threshold** nothing
  in the corpus states, which would be a number invented and then defended.
- **(B) Buttons chosen by physical position** rather than descriptor order —
  rejected: position is not knowable from a descriptor, only order is.
- **(C) Best-effort support for any pad**, guessing a layout when the descriptor
  is unfamiliar — rejected outright. It is the option whose acceptance cannot
  be stated honestly, and a wrong guess moves a guest's joystick on its own.

## What remains Francesco's

**Acceptance, on the board** — a guest played with a real gamepad. That is the
input this release genuinely needs from him, and it is the only one.

## Status

**FROZEN 2026-10-03.** The board acceptance — a guest played with a real gamepad — is met: sitting 3, the Speedlink Competition Pro on Bubble Bobble, J1–J7 all pass (`docs/gate4_sitting3.md`), after the diagnostic sittings found the device dropping off the bus on its report-descriptor request (`docs/gate4_diag1.md`) and convention **C-PAD3** (a TinyUSB application driver for 0079:181c alone, the device's stored descriptor) kept it on (`docs/gate4_diag2.md`; `specs/joystick_firmware.md` §10). Host: `tests/host/test_pad_quirk.c` 9/0, registered in CMake, ctest and `verify` (**29,970 PASS / 0 FAIL**, `logs/r0520_r0472_verify.log`). Images of record: `build-rp2040/aminds_kbd.uf2` (65,536 B, sha256 `b7de1f53…`); the diagnostic build `AMINDS_TUSB_LOG=ON` stays available, OFF by default. Residuals: C-PAD2 (the threshold), C-PAD3 (the quirk, H2 confirmed). **OPEN. Gate 0 COMPLETE 2026-09-19** (`docs/research_gate0.md`).
**GATE 1 CLOSED 2026-09-19** (`specs/joystick_firmware.md`).
**GATE 3 DONE 2026-09-19.** **GATE 4 SITTING 1, 2026-10-03:** the pad never mounted on the Pico, and Francesco's joystick turned out to drive X/Y rather than its hat (`docs/gate4_sitting1.md`). **C-PAD1 EXTENDED to the X/Y axes on Francesco's word, 2026-10-03, with the threshold convention C-PAD2** (`specs/joystick_firmware.md` §9; firmware rebuilt, host 90/0).

**The evidence, predicted before it was measured.** Host `verify` **rc=0,
29 476 `[PASS]`, 0 `[FAIL]`** — up from 29 448 by **exactly the 28** the new
gamepad cases print, a figure stated before the run and matched after. The
oracle passes every case, all three families, through the Pi's own decoder. The
freestanding check covers both new modules under `-Werror` without libc. The
device image builds: **63 488 bytes, rc=0, no warnings**.

**A REAL DEFECT CAUGHT BY A CRITERION THAT EXISTED TO CATCH IT.** D7 failed on
the first run, and the diagnosis mattered more than the fix: the test was right
and **the code was wrong**. `read_bits` returned `0` for a field the report did
not carry, and a zero-based hat reads `0` as **UP** — so a pad sending short
reports would have presented a **permanently held forward direction**, on the
bench, looking exactly like a stuck stick. An absent field is now *absent*
rather than zero; for a button the two coincide, for a hat they do not, and
that difference is written into the module's contract so it cannot be
re-introduced.

**Three device families now share one link, one SEQ stream and three separate
presence trackers** — the separation that stops any one device's unplug from
releasing another's held state.

**What Gate 1 settled.** The walk is ours, for three reasons each read from the
SDK rather than argued: the parser's output carries no offsets, its own field
accumulation is commented out, and it advances with a raw size field that is
**not a byte count**. That last one is the trap the specification makes
normative: the 2-bit size encodes **0, 1, 2 or 4** bytes — value 3 means four,
proved by TinyUSB's own descriptor *builder* — so a walk copying the SDK's
`+= size` desynchronises on the first four-byte item, **and would usually appear
to work**, most pad descriptors containing none. It is criterion **D2**.

**The second trap is the hat's base.** Its logical minimum is read, never
assumed: hats are commonly 0–7 but 1–8 exists, and assuming would rotate every
direction by one. Criterion **D5**. Those two are the criteria that would
otherwise ship broken and look fine.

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
