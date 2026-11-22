# Roadmap v2.3: covering note

**Status:** proposed and **APPROVED by Francesco 2026-11-22**. His words, as received, in the session's question dialog, the same day:
- to "Roadmap v2.3, milestone \"Native USB Input\" … La approvi?": **"a: approvo (Recommended)"**;
- to the bundled question on N1-N7 (the recommended choices N1 a, N2 a, N3 a, N4 a, N5 a, N6 a and N7 b): **"a: tutte raccomandate (Recommended)"**.

## What happened

On 2026-11-21 Francesco asked to drop the RP2040 Pico and read the keyboard, the mouse and the joystick through the Pi 4's own USB controller, how many releases it would take, and to evaluate Circle. He chose to consult Circle only, never to link or copy it: "ok prepara la ricerca di Gate 0, decisione b" (`docs/research/usb_native/findings.md` section 0).

One research record was made the same day (Roadmap §6; no Gate, no `src/` change, nothing run on the board): `docs/research/usb_native/` (branch `research-usb-native`, merged to `main`): `findings.md`, `sources.md`, `domande.md`, `ev_repo_sweep.md`, `ev_spec_extracts.md`.

Ten questions were put to him (`domande.md`). His answer, as received, on 2026-11-21: **"tutte raccomandate"** (`docs/research/usb_native/decisione.md`).

| question | his answer | meaning |
|---|---|---|
| Q1, where the work sits | a | a new milestone in a Roadmap revision (this document), beside SIMD Paths, with its own state file, as Disk Menu |
| Q2, ADR-0034 D1 | a | ADR-0034 Amendment A2, a variant D: the Pi decodes HID on core 3 and emits the same event stream over a memory link; the packet contract stays binding; its text ratified at the first release's Gate 2 |
| Q3, the sources | 3a, 3b, 3c, 3d yes | xHCI 1.2c, USB 2.0, HID 1.11, HUT 1.7 primary; Linux v6.12, rpi-6.12.y, U-Boot v2026.10, Circle Step51.1.1 hypothesis-grade for the PCIe, the tag and the VL805 quirks only, one witness on PCIe; the Raspberry Pi documentation and rpi-eeprom vendor secondary; the PCI configuration header a hypothesis confirmed on the board |
| Q4, the Manifest | a | no amendment; the sources enter by ADR-0073 S0 |
| Q5, the RP2040 | a | chosen at build time; the default until the acceptance release, then the rollback for one milestone, then removed by a release |
| Q6, the devices | a | the same as today: HID devices read from their descriptor, plus the Competition Pro with its stored descriptor |
| Q7, core 3 | a | core 3 to the USB stack; R-PRES-CORE3 stays held and, if it fires, looks elsewhere |
| Q8, the Caps Lock LED | a | lit by SET_REPORT |
| Q9, the shared modules | a | moved to a common HAL folder, a small release of its own (a repository-structure change, his under Manifest §6.3) |
| Q10, the plan and the model | a | six releases P1-P6, the probe first; Opus at Gates 2-3 of P1-P3, Sonnet after |

**The trigger.** On 2026-11-22 he said, as received: "appena la soluzione è consolidata avvia in parallelo la release per portare tutto sull'USB dell'RPi4". Asked what "consolidata" meant, he answered "a: a fine Gate 3 (Recommended)" (`SIMD_PATHS_MILESTONE_STATE.md`, row R-USB-NATIVE). The condition is met: R0565's Gate 3 is done (`releases/R0565_Games_Corrections/docs/gate3_record.md`, branch `r0565-gate3`, 2026-11-22). The row puts this draft before the work: "with the Roadmap v2.3 draft for his approval first".

## The decision record of N1-N7 (2026-11-22)

The draft left seven points that `decisione.md` does not settle, each put to him with a recommended answer (`docs/research/usb_native/roadmap_v2_3_domande.md`, part B). They were put to him bundled, the recommended choices listed (N1 a, N2 a, N3 a, N4 a, N5 a, N6 a, N7 b). His answer, as received: **"a: tutte raccomandate (Recommended)"**. Read against the sheet, that is:

| point | decided | what it means |
|---|---|---|
| N1, the milestone's name | a | **Native USB Input**; the state file `NATIVE_USB_INPUT_MILESTONE_STATE.md` |
| N2, where the virtual wire goes | a | P1's only code is the move of the portable units; the wire is born in P4 with its first producer (the keyboard), proved first on the host; still six releases, no extra sitting |
| N3, how long the RP2040 rollback lasts | a | the RP2040 path stays buildable until the closure of the first milestone opened after P6's freeze; the release that removes it is then proposed to him |
| N4, the joystick in the acceptance | a | the acceptance requires keyboard, mouse **and** joystick; if the joystick does not work on the Pi's USB, a corrective release comes before the default switch |
| N5, the board Oracle | a | one title on the board: *Workbench 1.3*'s board-hash image with typed input, the `[BI]` lines replayed on the host; *State of the Art* and *Capricorn One* decided on the host |
| N6, Intel's xHCI adopter terms | a | read by the session at P1's Gate 0; back to him only if they bind something |
| N7, §9B's "Manifest v2.1 governs" | b | corrected in v2.3 to "Manifest v2.2 governs", declared in the revision entry as a correction |

The Roadmap text already used (a) for N1, N2, N4 and N5. On approval: N3 a and N6 a are written into §9B *Native USB Input*; N7 b is applied to §9B's opening line and declared in the v2.3 revision entry.

**His standing rule on the board**, as received: "dobbiamo ridurre al minimo e all'essenziale i run sulla board". The milestone's sitting plan is built on it (below).

## Why a milestone

- **No milestone of v2.2 covers it.** SIMD Paths' objective is NEON; Disk Menu is closed (2026-11-21) and its scope was the menu. The work is new architecture: PCIe, a new memory attribute, a worker on a core that is idle today, a new HAL driver class, with an acceptance of its own on the board (`domande.md` Q1; `findings.md` section 5).
- **It touches no machine code**, like Disk Menu: the drivers live under `src/hal/rpi4/`, the portable units under `src/hal/`, and nothing enters `src/machine/`; ADR-0008 needs no amendment (`findings.md` A8). The guest receives the same events through the same boundary (A2, A6), and scanline determinism is untouched (A7). So §12 says it in one clause: no device is added to the machine.
- **No Manifest change** (Q4 a). §13.5 already lists physical input acquisition among the pipelines, §17.3's host-facing halves cover the worker, and the Manifest never names the RP2040 (`findings.md` A8; `ev_repo_sweep.md` X2). The fact that §13.2's "official, freely available datasheet" premise does not cover the VL805 behind PCIe is recorded in the milestone text, not changed in the Manifest (A8).

## Where the board plan departs from the research

The research estimated 7-14 sittings (`findings.md` section 5: P2 1-3, P3 2-4, P4 2-3, P5 1-2, P6 1-2). Under his rule the draft plans **three** (S1 the probe, S2 enumeration, S3 the end-to-end rows and the acceptance), **four to six with contingency**. The reduction rests on:
- one sitting per release, its boots planned and tabled beforehand; the upper ends of the research's ranges were repeats, now counted only when a row fails;
- each boot reading several rows: the probe prints every reading in one boot and tries the notify's second request length in the same boot if the first leaves the controller silent (`findings.md` U2);
- P5 merged into P4, which Q10 a allows if P3 went cleanly;
- P6's acceptance rows read at S3, and P6 frozen without a boot if its image is byte-identical to the one sat (R0559 and R0563 are the precedents); that choice stays his at P6's freeze;
- the board Oracle read once, on *Workbench 1.3*'s board-hash form with typed input, as R0564 did for Disk Menu (`DISK_MENU_MILESTONE_STATE.md`); *State of the Art* and *Capricorn One* decided on the host, since no machine code changes.
Rows that only the board can decide are all kept (`findings.md` section 5, "What only the board can prove").

## What v2.3 changes, and what it does not

- **Changes:** the banner and version lines, the revision entry, §7's diagram (one branch), §8's table (one row), §9B (one milestone description, *Native USB Input*, placed after *Disk Menu*; and, by N7 b, its opening line's Manifest version), and §12 (one clause: no device added).
- **Unchanged:** every other milestone, the Reference's rule, §10's policies and §14's completion criteria. *Disk Menu*'s text is kept as written: its statements about the RP2040 (the F12 packet type, the firmware shipping with the image) describe the transport of its time; ADR-0086 D1.1 and D2.5's wording change through this milestone's amendments (`findings.md` A8), not through the Roadmap. §9B's opening line said "Manifest v2.1 governs" although Manifest v2.2 is in force since 2026-11-09. The draft left it as it was, because fixing it is not required by adding the milestone, and put it to him (N7). By his N7 b it is corrected to "Manifest v2.2 governs", declared in the v2.3 revision entry as a correction.
- **Not included:** removing the RP2040 path. It is a release after the rollback period (Q5 a), outside this milestone.

## Open questions for Francesco

1. ~~Approval of v2.3~~: approved 2026-11-22 ("a: approvo (Recommended)").
2. ~~The points the decisions do not settle (N1-N7)~~: answered 2026-11-22 ("a: tutte raccomandate (Recommended)"); the record is above.
3. ~~The active state file~~: settled by Q1 a and N1 a. The milestone opens at Gate 0 on 2026-11-22 **beside** `SIMD_PATHS_MILESTONE_STATE.md`, with its own state file `NATIVE_USB_INPUT_MILESTONE_STATE.md`, as Disk Menu had (`DISK_MENU_MILESTONE_STATE.md`, "OPENED 2026-11-16 at Gate 0"). Release numbers continue in one sequence across both (P1 is **R0566**; R0565 is in use); integration into `main` is serialized under `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rule 4. CLAUDE.md item 1 names two active files again.
