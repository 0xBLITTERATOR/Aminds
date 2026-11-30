# R0576 - Every standard USB HID joystick on the Pi's own USB (R-USB-OTHERPAD; Native USB Input P5b)

**Status (2026-11-30): Gate 0 open 2026-11-30.** Research `docs/gate0_research.md`; questions `docs/gate0/domande.md` (round 1, four questions; round 2 reserved for the analogue threshold); the question check `docs/gate0/question_check_gate0.txt`;
the host probe `docs/gate0/walk_probe/`. No `src/` change, nothing built beyond the probe, nothing on the board. Next: his answers, then the S3b log of R0574 (the receiver's descriptors, HP2), then Gate 1.

**Milestone:** *Native USB Input* (`NATIVE_USB_INPUT_MILESTONE_STATE.md`, row P5b and register row R-USB-OTHERPAD). Branch `r0576-gate0` from `main` 7b1616e4.

**Model:** Sonnet 5.5 at every gate (rules 10-13): the same pattern as R0574 (units, glue file, wire, counters), no new architecture in the recommended path. Named single escalations only (research section 9): a Gate 2 finding that the K range needs a third range or a changed rule,
an unexplained rule-L finding, the identity switch needing a new mechanism. Two options he could choose would be new architecture and would escalate: a second joystick port (changes the packet contract shared with the Pico), XInput pads (a vendor-class driver). No deviation.

## What opens it
His words of 2026-11-26: "Ok comunque vorrei che alla fine funzionino tutti i joystick usb standard" (R0574's E1 a, "solo Competition Pro", was given with that price).

## Scope (proposed; Gate 1 writes the texts)
- In: a joystick or gamepad by its report descriptor (HID Usage 0x04 / 0x05, then the Pico's structural rule: a hat or an X/Y pair and two buttons) on any class 3/0/0 interface of any device, walked on core 3 into a per-pipe map; per-pipe state, the Report ID checked; the guest sees one switch state on the second port;
  the receiver 3151:4011's if1/if2 read first and kept from taking a joystick's place; the Competition Pro's named path unchanged.
- Out (unless he decides otherwise): XInput and other non-HID pads; a second joystick port; the RP2040 firmware; the mouse; the machine; the F12 menu.

## Gates
| Gate | what | state |
|---|---|---|
| 0 | facts, probe, questions | DONE 2026-11-30 (this commit); his answers pending |
| 1 | specification, ADR amendments (ADR-0090, ADR-0093), sitting plan | - |
| 2 | blind review, his ratification | - |
| 3 | tests then code, host | after R0574's freeze-merge only |
| 4 | the sitting, his alone | - |
| 5 | freeze, merge | - |

## Dependencies and merge order
R0574 (P5) is NOT frozen and NOT on `main` (Gate 3 done at head 12d771b4, S3b pending). R0576 builds on its unfrozen artifacts (usb_ptr.c, the `pk` field, the `ptt` cell, the `rdesc` records, A4/A1 texts): by CONCURRENT_RELEASE_PROTOCOL rule 3 (first bullet) and rule 4,
**R0576's code is cut from `main` only after R0574 is frozen and merged**; integration order R0574 -> R0576. Gates 0-2 are texts and run now, with a re-read note if R0574's Gate 4 changes a clause. Declared regions (expected, all shared with R0574): research section 5.2.

## Risks
K1 the walk on core 3 and the K range's closed lists (research 6). K2 the receiver's unknown descriptors (needs the S3b log). K3 a pad that drops or changes identity at the descriptor request (HP2, research 7.1, 7.3). K4 defects of the shared walk found by the probe: it ignores the collection, Push/Pop and the Report ID
(research 3.4, 3.5; editing a unit shared with the Pico versus a Pi-side wrapper is a Gate 1 decision). K5 the Pico's own live-map overwrite (research 1.3). K6 rule L on its own image.
