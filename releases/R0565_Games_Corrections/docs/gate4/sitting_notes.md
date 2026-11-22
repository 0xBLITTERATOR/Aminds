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

## Boot 2

Not run. It is held until the t = 10 decision; see `gate4/t10_investigation.md`.
