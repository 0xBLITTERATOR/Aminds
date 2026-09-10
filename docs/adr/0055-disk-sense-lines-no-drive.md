# ADR-0055 — The disk sense lines under the no-drive posture: a selected drive with no diskette answers on CIA-A PA2–PA5

- **Status:** PROPOSED 2026-09-10 (R0449, Historical Boot release 1); blind Gate 2 pending; ratification Francesco's.
- **Amends:** ADR-0031 (disk DMA — its "no drive, no medium" posture gains the sense lines' answer); ADR-0022 (CIAs — `port_a_input`'s idle `$FF` gains one derived bit).
- **Owner release:** R0449.

## Context

Kickstart 1.3's trackdisk probe reads CIA-A PA2 (DSKCHANGE*), PA3
(DSKPROT*), PA4 (DSKTRACK0*), PA5 (DSKRDY*) after selecting DF0 through
CIA-B PRB. The model's CIA port inputs idle at `$FF` (ADR-0022, node0131/
node0153 pull-ups), so PA2 reads 1 = "no change" = a diskette is present;
the ROM then arms a track read the model cannot complete (ADR-0031 D3:
no medium, "read DMA waits indefinitely") and the system parks in exec's
idle STOP for ever (R0449 Gate 0, `docs/gate0_hand_investigation.md`
§4(d); the readiness record Part D). With PA2 low the probe concludes
"no diskette" and the boot proceeds to strap's hand screen. The AHRM
carries the line semantics:

- node01AA, CHNG-: *"A selected drive will drive this signal low whenever
  its internal 'disk change' latch is set. This latch is set when the
  drive is first powered on, or whenever there is no diskette in the
  drive. To reset the latch, the system must select the drive, and step
  the head. Of course, the latch will not reset if there is no diskette
  installed."* node018F PA2: *"remains low until a disk is inserted AND
  a step pulse is received."*
- node01AA, WPRO-: low *"whenever it has a write-protected diskette
  installed"*; TK0-: low *"whenever its read-write head is on track 00"*;
  RDY-: motor on — *"indicates the selected disk is installed and
  rotating at speed"*; motor off — an ID data line the driver ignores
  (node018F PA5: "only valid when the motor is ON").
- node0117/node014A: the four bits on CIA-A PA2–PA5; CIA-B PRB SEL0–3*,
  MTR*, SIDE*, DIR, STEP*.

## Decisions

### D1 — The answer of a selected drive with no diskette (SOURCED for PA2/PA3/PA5; CONVENTION for PA4)

While any of CIA-B PRB bits 3–6 (SEL0–3*) is low, CIA-A `port_a_input`
presents **PA2 = 0** (the change latch is set at power-on and cannot be
reset without a diskette — node01AA), **PA3 = 1** (no write-protected
diskette installed), **PA5 = 1** (no diskette is "installed and
rotating"; with the motor off the ID line is ignored), and **PA4 = 1**
(no head over track 00 — CONVENTION C-DK1: the sources define TK0* by
the head's position and the model has no head; the honest reading of
"no drive" is "not at track 0", and a program that steps outward until
TK0* would step for ever — trigger: a program observed doing so, which
is the drive layer's cue).

### D2 — The answer when no drive is selected (SOURCED)

With PRB bits 3–6 all high, the four lines are pulled up: PA2–PA5 = 1
(node01AA: every line is driven by "a selected drive"; ADR-0022's `$FF`
idle stands). The gating is the wiring, not a convenience.

### D3 — Where it lives: a derived input, computed at the two events that can change it

`am_chipset.c` derives CIA-A `port_a_input` bits 2–5 (a) at reset (all
drives deselected → `$FF`), and (b) at every CIA-B PRB write (the
select bits changed) — one function `dsk_sense_update(chipset)`, the
only writer of those four bits outside reset (structural check). It
reads CIA-B `prb`/`ddrb` (output bits only count as driven; an input
bit reads its pull-up 1 = deselected). No new machine state; `sizeof`
unchanged. The motor line (PRB bit 7) does not enter the answer today
(D1's values hold with the motor on or off in the no-diskette case).

### D4 — What it does not decide

A drive with a diskette (the drive/ADF layer — release 2 of this
milestone, which replaces D1's constants with the drive's state and
retires C-DK1); the INDEX* pulse on CIA-B FLAG (ADR-0022 D5 deferral);
the step/track machinery; DSKBYTR/DMA data (ADR-0031 unchanged).

### D5 — Tests and checks

`test_disk_sense.c` in `verify`: (1) reset → PA2–PA5 read 1111 through
CIA-A PRA (DDRA input); (2) select DF0 (PRB bit 3 low, DDRB output) →
0111 (PA2 = 0, PA3–PA5 = 1); deselect → 1111; each of DF1–3 the same;
(3) PRB with DDRB bit 3 as input → deselected regardless of `prb`;
(4) the answer is identical with MTR* low or high; (5) a CIA-A DDRA
output bit overrides the input (port_read's rule, ADR-0022) — the
derived input never fights an output. Structural: `port_a_input` bits
2–5 written in `dsk_sense_update` and reset only. End-to-end: the
readiness instrument, UNMODIFIED (no forced bit), passes the probe and
reaches strap's polling loop (and, with R0450, the hand).

## Alternatives considered and rejected

- **(A) Drive PA2 low unconditionally** (the Gate 0 experiment's form).
  Rejected: node01AA's lines are driven by "a selected drive"; with no
  drive selected the hardware reads pull-ups. One line of gating keeps
  the model's answer the wiring's answer.
- **(B) Leave the idle `$FF`.** Rejected: it asserts a diskette that does
  not exist and blocks the boot behind an unfinishable read (measured).
- **(C) The drive layer now.** Rejected (§6.5): release 2; D1 is the
  no-diskette subset of it and is replaced, not contradicted, when the
  layer arrives.
- **(D) Answer with RDY* low too** ("motor spun up"). Rejected: with no
  diskette nothing rotates; node01AA ties RDY- to "the selected disk is
  installed"; the Gate 0 experiments (b)/(c) showed the value is
  irrelevant to the boot path anyway.

## Consequences

The boot proceeds past the trackdisk probe on the model exactly as on a
diskette-less A500. One derived input, two events, one test, one
structural clause; ADR-0031's posture gains a sentence; ADR-0022's idle
value gains an exception it names. C-DK1 enters the register with its
trigger and its owner (the drive layer).
