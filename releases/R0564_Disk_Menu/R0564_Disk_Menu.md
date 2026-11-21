# R0564 — The Disk Menu: choosing DF0's diskette from an F12 menu

**Status (2026-11-21): FROZEN**, by his choice, as received, **"a: congela e unisci (Recommended)"** (the option read: "Gate 5, the merge to main, the registers updated (the old firmware lost, the joystick not tested, the tearing in the hash images), the shipped image in its folder with its config.txt; then the Disk Menu milestone's closure proposed to him"). Merged to `main` from branch `freeze-r0564`; the shipped image is **`kernel8-r0564-shipped.img`**, the code of boots 1 and 4 with the power-on diskette *Workbench 1.3*. Freeze record: `docs/gate5_freeze.txt`. Gate 3 DONE 2026-11-18 (`docs/gate3/gate3_record.md`); Gate 4, the board sitting, DONE 2026-11-21 (`docs/gate4/sitting_notes.md`, and boots 0-1 of the joint sitting in `docs/stack_r0563_r0564/sitting_notes.md`): every row passes by his words and the captures, but rule L on the probe image, which the plan wrongly asked of it (recorded). *(2026-11-21, the freeze: the status below said Gate 3 resumes on spec revision 3, true only until Gate 3, Gate 4 and the freeze. Fixed, not worked around.)* Before it: **Status (2026-11-18): ADR-0086 Amendment A1 RATIFIED by Francesco** ("a: ratifico (Recommended)" to A1-1; "a: sì, anche aperto (Recommended)" to A1-2, as received). Gate 3 stopped at T-ID on 2026-11-17: the ratified per-line test changed `fb_on_line`'s code (`docs/gate3/gate3_record.txt`). That sent the release back to Gate 1. He chose option S, "S: scambio a pannello visibile (Recommended)". A1 was drafted, reviewed blind (PASS WITH CONDITIONS C-1..C-10, `docs/gate2_a1_review.md`), revised and ratified. **Gate 3 resumes on spec revision 3** (`specs/disk_menu.md` with the delta `specs/disk_menu_rev3_delta_rev2.md`). *(2026-11-18: the status below said Gate 1 was next, then Gate 3, true only until Gate 3 ran and stopped. Fixed, not worked around.)* Before it: **Status (2026-11-17): ADR-0086 RATIFIED by Francesco** (*"R0564: ratifico; tutte a»."*, as received: every question answered (a)); Gate 0 and Gate 2 DONE; **Gate 1, the specification (`specs/disk_menu.md`), is next, then Gate 3 on Opus** (`gate-new-mechanism-implementation`). Nothing under `src/`, `firmware/` or `reference/` has changed. *(2026-11-17: this line said "OPENED 2026-11-16 at Gate 0. Gate 0 is running", true only until Gate 0 ended and the ADR was ratified. Fixed, not worked around.)*

**Milestone.** *Disk Menu* (`DISK_MENU_MILESTONE_STATE.md`), the first release of the milestone that Roadmap v2.2 adds. It runs beside SIMD Paths (his *"1:a"*).

**Model.** Opus 5.5, the session in force. This is a deviation under rule 14: the default is Sonnet. The release brings new architecture at HAL boundaries: a new RP2040 packet type, an input filter ahead of the guest, and drawing on core 0. Gate 0 therefore escalates once, as the Gate Model Policy allows.

## What opens it

- **His request (2026-11-16).** *"Vorrei avviare le attività per creare una interfaccia simil OSD per gestire il caricamento e la sostituzione dei floppy (sino a 4)."*
- **His answers.** *"Q1:a; Q2:a, Q3:a, Q4:a"*, then *"Roadmap v2.2: «approvo» ; Q5, il font: a, disegnato da noi"*, then *"1:a;2:a;"*.
- **The mock-up shown to him** (not committed): an opaque 640×256 panel with the current disk, the catalogue, a cursor, and the keys arrows/Return/Esc/F12.

## Scope

- **The key.** F12 reaches the Pi as a new packet type that the guest never sees. The firmware (`firmware/rp2040/`) and the Pi image ship together.
- **The input filter.** While the menu is open, key events go to the menu and not to the guest. Gate 0 must state a rule for keys already held when the menu opens, and for releases of keys the guest never saw pressed.
- **The panel.**
  - It is opaque, composited on core 0 before the closing buffer's clean.
  - Denise's draw is skipped under the panel by one span test per line.
  - The frame hash stays ahead of every menu pixel.
- **The font.** Drawn by the project, about 95 glyphs in 8×8 cells, code page 437 names handled. Its drawing is recorded as provenance.
- **The catalogue.**
  - The bound gets a stated reason; today it is 16 with none.
  - Gate 0 decides whether to rescan or to scroll.
- **The swap.** It is ADR-0071's eject, then 100 fields, then insert, with the image named by the menu.
- **Hash images.** Board-hash images refuse a swap (ADR-0070 D1). Gate 0 decides whether the menu exists there at all.

## Gate 0 — to do

1. **Firmware and contract.** How the RP2040 detects F12 (`firmware/rp2040/src/am_hid_report.c`, `am_kbd_state.c`'s chord precedent), and the new packet type under ADR-0034 D4 / A1, including the version handshake: an old Pi image resyncs on an unknown type (`am_input_bridge.c:247-248`).
2. **The filter's place and rules** (`kbd_input.c`, ADR-0068 D3 step 2), with the held-key and release cases. *(2026-11-16, R0564 Gate 0: this said "D2 step 2"; the observer rule is D3 step 2, `docs/adr/0068-hal-models-at-the-barrier.md:205-210`. Fixed, not worked around.)*
3. **The panel on core 0.** Where in `am_fb_rpi4.c` it is composited, the span skip, and the cost bound against core 0's margin. The worst window recorded on the shipped F1 image is the reference.
4. **The font's glyph set and its provenance procedure.**
5. **The catalogue bound and its reason;** whether a rescan is needed, a new FatFs call site under ADR-0060 S3.4.
6. **The list of ADR clauses amended,** from `docs/research/osd_hal/findings.md` §6, and whether this is one ADR or several amendments.
7. **The board sitting's shape**, from the acceptance in the milestone file.

## Gates

| Gate | state | model | record |
|---|---|---|---|
| 0 - research | DONE 2026-11-16 | Opus 5.5 (rule 14, decided once) | `docs/gate0/gate0_findings.txt` and its evidence |
| 2 - review (blind) and ratification | attempt 1 BLOCKED (B1-B3); attempt 2 PASS WITH CONDITIONS (R2-1..R2-10), all applied in revision 3; **RATIFIED 2026-11-17** ("R0564: ratifico; tutte a».") | Opus 5.5 (`gate-architecture-review`) | `docs/gate2_blind_review_1.md`, `docs/gate2_blind_review_2.md`, `docs/adr_history.md`, `docs/adr/0086-disk-menu.md` |
| 1 - specification | DONE: revision 2 2026-11-17 (`specs/disk_menu.md`); revision 3 2026-11-18 (`specs/disk_menu_rev3.md`, ADR-0086 A1 folded in) | Sonnet (Gate Model Policy default; `6a23d314`'s message); revision 3 written inside Gate 3 on Opus 5.5 (`85b75985`) | `specs/disk_menu.md`, `specs/disk_menu_rev3.md` |
| 3 - tests and implementation | DONE 2026-11-18 (Part 1 stopped at T-ID 2026-11-17; Part 2 on revision 3; verify VERIFY_EXIT=0 at `907607d1`; host Oracle at epsilon = 0) | Opus 5.5 (`gate-new-mechanism-implementation`) | `docs/gate3/gate3_record.md` |
| 4 - acceptance (the board sitting is Francesco's) | DONE 2026-11-21: boots 0-1 of the joint sitting with R0563, then R0564 alone, boots 1-4; every row PASSES by his words and the captures | Opus 5.5 (the coordinating session) | `docs/gate4/sitting_notes.md`, `docs/stack_r0563_r0564/sitting_notes.md` |
| 5 - freeze | **FROZEN 2026-11-21** ("a: congela e unisci (Recommended)"); merged to `main`; shipped image `kernel8-r0564-shipped.img` | Opus 5.5 (a rule-14 deviation: the policy names Sonnet for Gate 5; the session in force was Opus) | `docs/gate5_freeze.txt` |

*Order.* The ADR was written and reviewed ahead of the specification, so Gate 2 came before Gate 1 here. The specification refines the ratified ADR and must not contradict it. Where the ADR leaves a name or a value "to Gate 1", the specification fixes it.
