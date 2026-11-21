# Joint sitting R0563 + R0564: notes as received

Kept as the sitting runs, so that his words are recorded verbatim before the Gate 4 record is written.

## Boot 0 (2026-11-21): the RP2040 reflashed, `kernel8-r0559-shipped.img`

- **His words, as received:** "avvio 0 completato"; then "1non ho fatto il backup. ho premuto molte più volte F12".
- **The flash was not saved before the reflash.** The run sheet's step 2 (Question 18 (a), ADR-0086 D8.5) was not done, and no file exists in `/home/francesco/aminds-rp2040-backup/`. **Consequence (R-DM-FWHASH):** the firmware that was on his RP2040 before this sitting, the only known copy of a known-good firmware (recorded `b7de1f53…` at R0472's sitting 3), is overwritten and is not recoverable. The RP2040's rollback is now only the unmodified rebuild `f65bab8c…` (`/home/francesco/aminds-build/r0564-gate0-rp2040/aminds_kbd.uf2`), and its equivalence to the old firmware is unproven.
- **The capture** `logs/stack_c0_fw_r0559.log` (not committed): banner `r0559-shipped`. No `FATAL` and no `WARNING`. `throttled=0x00000000` in every window and `ratio=100`. Up to t=95, 2,643 packets with `kbd_bad_frame=0` and `kbd_seq_gaps=0`. From t=95 to t=125, `kbd_bad_frame` 0 -> 9 and `kbd_seq_gaps` 0 -> 3, while `kbd_packets` grows by only 4. This is consistent with D1.2's old-image row: each F12 gives one bad frame (two when a byte is `0xA1`), and one gap is counted at the next accepted packet, so several F12 presses with no key between them count as one gap. The per-press count cannot be checked, because he pressed F12 "molte più volte" and presses after the last status line (t=125) are not counted.
- **His words on the row, as received:** "si una delle volte tenevo premuto a e Aminds no ha bloccato il flusso o introdotto altri caratteri". So the held key did not stay stuck and no stray character appeared. **The mouse and the joystick are not named in his words**, so I asked him about them (not interpreted).
- **His words, as received:** "il mouse funziona come prima". **The joystick is not named**: it is recorded as not stated.
