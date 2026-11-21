# R0564 Gate 4: the sitting, notes as received

## How R0564 came to sit alone (2026-11-21)

- **Boots 0-2 of the joint sitting** (stack R0563 + R0564, `stack-r0563-r0564`) are recorded in `docs/stack_r0563_r0564/sitting_notes.md` on that branch.
  - Boot 0 (RP2040 reflashed, shipped image) and boot 1 (*Eon*: wolf, birds, and the swap from the F12 menu) PASSED by his words.
  - Boot 2 (*Spooky Town*, menu closed) failed rule L: t = 10 at -46,940 us, t = 120 at -8,872 us.
  - The host attributed the failure to R0563's CC-41 poll cost in the stopped-CPU fields. R0564 leaves core 0's hot bus path unchanged.
- **His decisions, as received** (AskUserQuestion, 2026-11-21):
  - R0563: **"b: subito al Gate 1"**. A new design, with no per-step or per-colour-clock cost when no window is open, through an amendment of ADR-0023 A2 with a blind Gate 2 and his ratification.
  - The sitting: **"a: R0564 da sola (Recommended)"**. The option read: stop the stack; R0564 alone has 3 boots left with its images, each in a folder with its own config.txt (Spooky Town with the menu closed for rule L; the probe with the menu open for cost and font; Workbench 1.3 hash for the keyboard proof); **boot 1's Eon swap counts for R0564 too, because the menu code is the same**; then R0564 freezes and goes to main.
- **The delivery layout** follows his request of 2026-11-21, as received: "Dalle prossime volte vorrei che organizzassi i kernel per la board in cartelle e vorrei che oltre al file del kernel con il nome individuado, mettessi anche il file config.txt opportunamete compilato per eseguire il kernel specifico."
  - One folder per kernel in `/home/francesco/aminds-target-images/`.
  - Each folder holds its `config.txt`: the repository's `src/hal/rpi4/config.txt` with only `kernel=` changed, and a first comment line.

## The three boots (R0564 alone, images from `5833160e`, as at Gate 3)

| boot | folder | kernel sha256 | log | the row (R0564 run sheet) |
|---|---|---|---|---|
| 1 | `kernel8-r0564-c1-f-spooky/` | `357b3311…` | `r0564_c1_f_spooky.log` | his boot 2: rule L with the menu never opened |
| 2 | `kernel8-r0564-c2-p-spooky/` | `20156edc…` | `r0564_c2_p_spooky.log` | his boot 4: the menu open t = 30..45; rule L open; R-DM-COST; the font |
| 3 | `kernel8-r0564-c3-h-wb13/` | `99dbd443…` | `r0564_c3_h_wb13.log` | his boot 1: the board Oracle with the keyboard-only Shell, F12 with a key held, typing with the menu open, Return refused, Esc, Caps Lock |

- The kernel files are the Gate 3 images, renamed only: `cmp` is equal to `/home/francesco/aminds-build/r0564-images/`.
- The rollback, `kernel8-r0559-shipped/`, and the firmware, `rp2040-firmware/`, are in the same directory.
- The firmware is already on his RP2040 (boot 0 of the joint sitting).

## Boot 1 (2026-11-21): `kernel8-r0564-c1-f-spooky.img`, *Spooky Town*, menu never opened

- **His words, as received:** "avvio 1 completato, nessun rallentamento né crepitio".
- **The capture** `logs/r0564_c1_f_spooky.log` (not committed): one cold start, banner `r0564-f ... disk-menu=on disk=spooky_town_fixed.adf`. No `FATAL` and no `WARNING`. `throttled=0x00000000` in all 76 windows. The flip's `fmis`, `early`, `mix`, `fskip`, `fancbad` and `fstall` are 0. `kbd_host=0`, `dm_opens=0`, `dm_orphan=0`.
- **Rule L** (R0558's reader, unchanged): **HOLDS** over 76 windows.
  - The worst windows are t = 120 at -2,860 us (69 strict-late fields), t = 165 at -2,822 us and t = 10 at -2,258 us (46).
  - R0559 F1's acceptance reading had t = 10 at -1,810 us and its worst at -2,546 us (t = 315).
  - The host investigation predicted "t = 10 near -2 ms with rule L holding", and this boot confirms it.
- **Boot 1 PASSES.** The menu, never opened, keeps rule L. ADR-0086 A1.8's Gate 1 return does not fire, and the C-3 inlining changes are cleared on the board.
