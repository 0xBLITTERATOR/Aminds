# R0565 Gate 4: the sitting's notes

## Boot 1 (2026-11-22)

**Image:** `kernel8-r0565-c1-f-spooky.img` (`eb4cfcf4…`).
**Log:** `logs/r0565_c1_f_spooky.log`. The `logs/` folder is not committed.

### What he said, as received

- His report of the boot: "ok primo run completato".
- Asked whether he noticed a slowdown or crackle near t = 10 or elsewhere in Spooky Town: "nessuno".
- Asked whether Shinobi worked with the keyboard and the joystick, after F12 and Ctrl-Amiga-Amiga: "tutto ok".

### What the log shows (read by the session)

**313-line fields.**
- `frame=249` at t = 5. The previous figure was 250.
- G is live on the board.

**Spooky Town, rule L** (`rule_l_reader.py`, the windows up to the menu at field 19312):
- One window fails: **t = 10**, `lead_min_us` -9,905, 29 strict-late fields.
- The R0563 sat x1 image gave -2,545 and 47 at t = 10.
- Every other window holds, and most equal or beat x1. At t = 120 the figures are -468 and 3, against -4,388 and 71.
- **Rule L does not hold** on this image.

**Shinobi (row 3).**
- The menu was opened at field 19312.
- The disk change was taken: Shinobi's sha256 is `8f52e955…`.
- The warm reset followed, and the machine time restarted.
- Its 36 windows all hold rule L.
- His "tutto ok" covers B (the keyboard) and E and G (the game plays). It also covers R-DM-JOY, the joystick on the RP2040 firmware.
- **Row 3 PASS.**

### Side observation

The F12 catalogue drops three ADFs with long names:
- the two Altered Beast disks;
- Samurai.

This is R0564's existing name limit, not an R0565 defect.

## Boot 2 (2026-11-22)

**Image:** `kernel8-r0565-c2-h-wb13.img` (`950a944d…`), from his card.
**Log:** `logs/r0565_c2_h_wb13.log`.

**Why it ran.** The session had asked to hold this boot until the t = 10 fix. He had already copied the image to his card and ran it.

**Is it still valid?** Yes. `t7c` leaves the machine's output identical, which the exhaustive equivalence test and the host Oracle show. So the board-Oracle row read on this image stands for the `t7c` image too, by D-A3.8 item 9's argument. Read this way, it saves the next sitting a boot.

### What he said, as received

- His report of the boot: "run 2 completato".
- Asked whether the picture was stable, the sound continuous, and whether the panel tore as at R0564: "stabile, come R0564".
  - The tearing is R0564's known single-buffered panel, noted under R-DM-SINGLEBUF: the H image has no flip core.

### What the log shows (read by the session)

- One cold start, up to t = 210.
- No FATAL and no WARNING.
- `aw: fields=249/250`, the sign of 313-line fields.
- Ratio 93-95 in the H image, as at R0564's H boot (94-97). The image hashes and has no flip core, and the Oracle does not need real time.

### The board Oracle

`tools/board_compare_exit.sh` with `build-r0565-cmp` (refexport id `e13c1f39`) was **REFUSED**:

- The capture's medium id is `41be712b011ab944`. The card's `Wb13_1.adf` has sha256 `7bc14ac0…`.
- No PC copy matches: neither `Wb13_1.adf` nor `Wb13_1_sd_2026-11-15.adf`. Workbench writes to its disk, so the card's file has changed since the last copy.
- The session asked him to copy the card's file to `/home/francesco/Amiga_Floppy/Wb13_1_sd_2026-11-22.adf`.

### The board Oracle, read (2026-11-22)

- **His words, as received:** "ok copiato". He copied the card's file to `/home/francesco/Amiga_Floppy/Wb13_1_sd_2026-11-22.adf`.
- **The copy matches the capture:** sha256 `7bc14ac0…`, `oracle fnv` `41be712b011ab944` (the capture's [BM] medium id).
- **The result:** `tools/board_compare_exit.sh` with `build-r0565-cmp` gives **"PASS over 10720 fields (script 0 events, host 10722 fields)"**, EXIT 0; "BF: 10720 lines equal, 1 not compared" (the power-off tail).
- **Row 2 PASSES:** the board equals the PC with 313-line fields.


## His answer on the c2 board Oracle for the t7c machine (2026-11-22; Gate 2 of D-A3.1, C-3)

The session asked, as written: "R0565: l'Oracolo sulla board del secondo avvio (immagine vecchia, PASS su 10.720 campi) vale anche per la macchina corretta? Sul PC i risultati sono identici, ma il codice nuovo non è mai girato sotto l'Oracolo sulla board, e il Manifesto §17.8 dice "si misura, non si argomenta"."

The question stated both differences from D-A3.8 item 9. It also named the cost of the alternative: one more boot, c4, Workbench 1.3 to t ≥ 200.

**His answer, as received:** "a: vale, un solo avvio (Recommended)". The c2 board Oracle PASS therefore stands for the t7c machine, and the sitting is one boot, c3. Image c4 stays built and is not booted.

## Boot 3 (2026-11-22): the one boot of the second sitting

- **Image:** `kernel8-r0565-c3-f-spooky.img` (`8d83b210…`), the t7c F image.
- **Log:** `logs/r0565_c3_f_spooky.log`.

### What he said, as received

- His report of the boot: "run 3 completato".
- Asked whether he noticed any slowdown or crackle anywhere in the demo: "nessuno".

### What the log shows

Read by the session with `rule_l_reader.py`:

- **The boot is valid:**
  - one cold start, banner `r0565-f`;
  - no FATAL and no WARNING;
  - the menu was never opened;
  - `throttled=0x00000000` in all 79 windows;
  - `aw: fields=249/250`.
- **Rule L HOLDS in all 79 windows, t = 5 to 395:**
  - 0 fails;
  - **t = 10: +186 µs, 0 late fields.** On c1 it was -9,905 µs, and on x1 -2,545 µs.
  - The worst window is t = 110 at -2,385 µs. t = 120 is at -1,585 µs.

### The outcome declared before the boot

**CONFIRMS** (run sheet 2): rule L holds in every window, throttled is 0, and he noticed no slowdown and no crackle. The inferred cause (the layout of the per-colour-clock function) is supported. Row 1 (Spooky Town, rule L) **PASSES** on the t7c machine.

### The sitting, all rows

| Row | Result |
|---|---|
| 1. Spooky Town rule L | PASS (boot 3) |
| 2. Workbench 1.3 board Oracle | PASS (boot 2, 10,720 fields). It stands for t7c by his "a: vale, un solo avvio (Recommended)". |
| 3. Shinobi with the real keyboard and joystick | PASS (boot 1, "tutto ok") |
