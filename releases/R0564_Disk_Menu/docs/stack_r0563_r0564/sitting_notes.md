# Joint sitting R0563 + R0564: notes as received

Kept as the sitting runs, so that his words are recorded verbatim before the Gate 4 record is written.

## Boot 0 (2026-11-21): the RP2040 reflashed, `kernel8-r0559-shipped.img`

- **His words, as received:** "avvio 0 completato"; then "1non ho fatto il backup. ho premuto molte più volte F12".
- **The flash was not saved before the reflash.** The run sheet's step 2 (Question 18 (a), ADR-0086 D8.5) was not done, and no file exists in `/home/francesco/aminds-rp2040-backup/`. **Consequence (R-DM-FWHASH):** the firmware that was on his RP2040 before this sitting, the only known copy of a known-good firmware (recorded `b7de1f53…` at R0472's sitting 3), is overwritten and is not recoverable. The RP2040's rollback is now only the unmodified rebuild `f65bab8c…` (`/home/francesco/aminds-build/r0564-gate0-rp2040/aminds_kbd.uf2`), and its equivalence to the old firmware is unproven.
- **The capture** `logs/stack_c0_fw_r0559.log` (not committed): banner `r0559-shipped`. No `FATAL` and no `WARNING`. `throttled=0x00000000` in every window and `ratio=100`. Up to t=95, 2,643 packets with `kbd_bad_frame=0` and `kbd_seq_gaps=0`. From t=95 to t=125, `kbd_bad_frame` 0 -> 9 and `kbd_seq_gaps` 0 -> 3, while `kbd_packets` grows by only 4. This is consistent with D1.2's old-image row: each F12 gives one bad frame (two when a byte is `0xA1`), and one gap is counted at the next accepted packet, so several F12 presses with no key between them count as one gap. The per-press count cannot be checked, because he pressed F12 "molte più volte" and presses after the last status line (t=125) are not counted.
- **His words on the row, as received:** "si una delle volte tenevo premuto a e Aminds no ha bloccato il flusso o introdotto altri caratteri". So the held key did not stay stuck and no stray character appeared. **The mouse and the joystick are not named in his words**, so I asked him about them (not interpreted).
- **His words, as received:** "il mouse funziona come prima". **The joystick is not named**: it is recorded as not stated.
- **His words, as received:** "non so come provarlo nel workbenck" (the joystick). **Not tested at this sitting.** Reason it is not asked again: Workbench 1.3 has no use for the joystick port. R0564's firmware change is confined to the keyboard report's unmapped-usage branch (`am_hid_report.c` `emit_usage`, the host sink), and the Pi's joystick path is the bridge's SW word, which a gap clears as before (ADR-0086 D1.2). The joystick is carried to the first title that reads it (the video games, R-DM-GAMES; the card already holds *Pang*).

## Boot 1 (2026-11-21): `kernel8-stack-c1-f-eon.img`, *Eon*

- **His words, as received:** "avvio 1 completato, usccelli, lupo e cambio disco ok".
- **The capture** `logs/stack_c1_f_eon.log` (not committed) holds **two cold starts**, both with the banner `stack6364-f ... disk-menu=on disk=Eon (The Black Lotus) A.adf`.
  - **The first is invalid (wrong card):** its catalogue lists no *Eon* image and the power-on load is refused (`[R0463] storage: load refused open fr=4`). That is the "disco sbagliato" case, and the sheet allows one repeat.
  - **The second is the reading.** Its catalogue lists 7 images in alphabetical order, *Eon* A and B among them.
- **The second start:**
  - No `FATAL` and no `WARNING`. `throttled=0x00000000` in every window.
  - The flip's `fmis`, `late`, `early`, `mix`, `fskip`, `fancbad` and `fstall` are all 0 in every window.
  - `ratio=100` in every window but t=160, which reads 88.
- **The swap, from the menu:**
  - `[R0564] menu opened at field 7665`, then `[R0479] disk change requested: Eon (The Black Lotus) B.adf`.
  - `[R0529] eject at field 7918`, then `storage: loaded ... B.adf ... stop=694009us`, then `[R0564] menu closed at field 7919`.
  - `[R0529] insert at field 8018 (100 fields empty)`, then `[R0479] inserted`.
  - Counters: `kbd_host=1`, `dm_opens=1`, `dm_withheld=6`, `dm_orphan=0`, `dm_take_late=0`.
- **Two audio-window readings, recorded:**
  - **t=160** (the window of the 694 ms load stop): `ratio=88`, the audio window's `lead_min_us=-2`, `late=1`. This is the stop D7.3 describes and R-DM-STOPFRAME owns.
  - **t=265:** the audio window's `lead_min_us=-191`, `late=1`. It is one late audio field with the menu long closed, well inside rule L's -5000 us bound. Rule L is read on *Spooky Town*, not on *Eon*. It is recorded for comparison with boot 2.
- **One status line damaged** (t=165: spaces inside tokens; R-UART-RX-DAMAGE), with no consequence.
- **Asked of him, because his words do not name them:** the title "EON", whether music and picture stayed together, and whether the stop was acceptable.
- **His words, as received:** "titolo EON sì, musica e immagine insieme, fermo accettabile". **Boot 1 PASSES** on every point of its row. R-DM-STOPFRAME's trigger ("his eye judges the stop unacceptable, or `dm_take_late` non-zero") does not fire.

## Boot 2 (2026-11-21): `kernel8-stack-c2-f-spooky.img`, *Spooky Town*, menu never opened

- **His words, as received:** "avvio 2 completato, nessun rallentamento né crepitio".
- **The capture** `logs/stack_c2_f_spooky.log` (not committed): one cold start, banner `stack6364-f ... disk-menu=on disk=spooky_town_fixed.adf`, no `FATAL` and no `WARNING`.
- **Rule L** (R0558's `rule_l_reader.py`, unchanged): **DOES NOT HOLD.** 76 windows; 2 fail, both on `lead_min_us < -5000`; none on `ratio` or `throttled`.
  - **t = 10: -46,940 us, 79 late fields.** This is the signature of R-SPOOKY-T10 (closed 2026-11-16): -28 to -37 ms and 75-77 late fields on R0559's images before F1, caused by GCC splitting `aud_tick`'s channel loop.
  - **t = 120: -8,872 us, 77 late fields.**
  - The worst other window is t = 165 at -2,826 us. R0559 F1's acceptance reading had its worst window at -2,546 us (t = 315), and t = 10 at -1,810 us.
- **His ears heard nothing**, so the audio ring absorbed both windows. Rule L is the criterion all the same (R0558, "L1 c0, L2 5").
- **What the run sheet says this means:** the stack cannot say which release is the cause. Either R0563's per-instruction cost (G2 C-10: to Francesco with the numbers) or R0564's change to the image's code layout (ADR-0086 A1.8: back to Gate 1). Host analysis comes first. The two single-release images `kernel8-r0563-f-spooky.img` and `kernel8-r0564-f-spooky.img` exist, and booting them is his decision.
- **Host investigation, 2026-11-21** (static and host analysis only, nothing booted; evidence in `/home/francesco/aminds-build/t10-stack-invest/evidence/`, not committed).
  - **Verdict: R0563, not a loop split.** Each of the four images (shipped, R0563, R0564, stack) was rebuilt with `-g` and checked byte-identical to the judged image.
    - `aud_arc` is 150 instructions in all four; the split signature was 288.
    - GCC's lsplit record from the stack image's own link performs no audio split.
  - **CC-41's cost.** The poll's fast path grows from 3 to about 18 instructions per `am_machine_step`, and `enter_one_cck` gains one store per colour clock. On the board, the stack's PMU instruction count minus F1's grows by about 10 to 12.6 instructions per step (r = 0.966 over 74 windows).
  - **Why these two windows.** t = 10 and t = 120 are the fields where the 68000 is stopped and steps once per colour clock, the shipped machine's zero-margin windows. On the host, R0563's cost there is +3.3 % (period-1 fields 314-392) and +4.5 % (the stopped-CPU fields), against +0.21 % over the whole title. Gate 3's "about 0 % on Spooky Town" was a whole-title mean.
  - **R0564 alone** leaves `enter_one_cck`, `am_bus_cpu_cycle` and `am_chipset_custom_write` unchanged; `ks_field` grows with the menu code (once per field). Its layout share is not excluded by the host. One boot of `kernel8-r0564-f-spooky.img` can clear it; the prediction is t = 10 near -2 ms.
  - **Proposed, not made:**
    - (1) A re-spelling of the poll with identical stored state, a window open exactly when `ipl_hold_until != 0`: about 14 instructions down to about 5 per step, with hashes unchanged (to be proven).
    - (2) Likely needed beyond (1): no per-step or per-CCK cost when no window is open. That changes hashed fields that ADR-0023 A2 names, so it goes back to Gate 1/2. The alternative is the t10b research's F2. Both are Francesco's.
