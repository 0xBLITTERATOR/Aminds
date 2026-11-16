# R0564 — The Disk Menu: choosing DF0's diskette from an F12 menu

**Status: OPENED 2026-11-16 at Gate 0.** Gate 0 is running.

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
