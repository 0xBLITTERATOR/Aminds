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

## Boot 2 (2026-11-21): `kernel8-r0564-c2-p-spooky.img`, *Spooky Town*, core-0 probe, menu open

- **His words, as received:** "avvio 2 completato, font approvato". **The font is APPROVED** (ADR-0086 D5.3). Whether the panel was legible, whether it tore, and whether it slowed or crackled with the menu open are not in his words; I asked him.
- **The capture** `logs/r0564_c2_p_spooky.log` (not committed): one cold start, banner `r0564-p ... core0-probe=on disk-menu=on ...`. No `FATAL` and no `WARNING`; `throttled` 0. `[R0564] menu opened at field 1578` (t ≈ 31.6), `menu closed at field 2385` (t ≈ 47.7).
- **R-DM-COST, measured** (the probe's `draw` sum, which holds `fb_on_line` and the panel's copy, at 1.5 GHz):

  | menu | windows | draw per field |
  |---|---|---|
  | closed | t = 5..30 | 837-881 us |
  | open | t = 35..45 | 1,047-1,093 us |
  | closed again | t = 55..70 | 868-908 us |

  That is **+170 to +215 us a field with the menu open**, against the +340-375 us computed (D4.6). The field of the open is not separable at this grain.
- **Rule L cannot be read on this image, and the plan was wrong to ask it.** The probe image misses real time from t = 5, before the menu opens. 74 of 78 windows fail, with `ratio` 79-130 and a `lead_min_us` that falls without recovering (-22 s by t = 390). R0562's probe image did the same on 2026-11-15 (`logs/r0562_probe_spooky.log`: 88 of 88 windows fail). The probe's own cost is what fails it. ADR-0086's sitting table and the spec put "rule L with the menu open" on the P image, and Gate 3's run sheet carried it. This is a planning error (mine, as coordinator, too), and it is recorded, not smoothed over.
- **Consequence:** his "a: sì, anche aperto" (rule L with the menu open) needs **one more boot**, on the F image (the same kernel as boot 1), with F12 opened at t = 30 and closed at t = 45. It is added as boot 4, in its own folder.

## Boot 3 (2026-11-21): `kernel8-r0564-c3-h-wb13.img`, *Workbench 1.3*, board-hash image with the menu

- **His words, as received:**
  > lettere arrivate alla Shell a menu aperto: nessuna
  > tasti rimasti bloccati: no
  > Caps Lock d'accordo con la luce: sì
  > Shell aperta con la tastiera: sì
- **The capture** `logs/r0564_c3_h_wb13.log` (not committed):
  - One cold start. Banner `r0564-h ... disk-menu=on disk=Wb13_1.adf board-hash=on id=5833160eb7502a54757f81a677a760bc079a355c`.
  - No `FATAL` and no `WARNING`. `throttled=0x00000000` in all 50 windows. It ran to t = 250 (the sheet said t = 205) and stayed undamaged.
- **The menu:**
  - `[R0564] menu opened at field 7966`, which is past 3,000, so the first 7,965 fields were compared with the menu never opened.
  - `[R0522] disk change NOT taken - the hash image keeps the power-on diskette (ADR-0070 D1)`.
  - `[R0564] menu closed at field 9797`.
  - Counters at t = 250: `kbd_host=1`, `dm_opens=1`, `dm_withheld=17`, `dm_released=1`, `dm_dropped=1`, **`dm_orphan=0`**, `dm_take_late=0`, `kbd_seq_gaps=0`, `in_refused=0`, `kbd_bad_frame=0`. The held `a` was released at the open and its BREAK dropped, so nothing typed while the menu was open reached the guest.
- **The board Oracle:**
  - Command: `tools/board_compare_exit.sh` with `build-r0564-cmp` (`refexport_new --version` = `5833160e…`, the images' identity).
  - Result: **"PASS over 12555 fields (script 190 events, host 12557 fields)"**, EXIT 0; "BF: 12555 lines equal, 1 not compared" (the power-off tail).
  - The host replayed the 190 input events the guest received, and every field's hash equals the board's, before, during and after the menu.
- **Boot 3 PASSES** on every point of its row (ADR-0086 D2.10, D8 row 1).
- **His words, as received (after boot 3):** "suk workbwnch di prima il pannello si strappava". On the Workbench boot (boot 3), the panel tore.
  - **What the capture says about that image:** the board-hash image presents **without the flip core**. Its banner has no `flip-core=on` and there is no `[R0546] flip core` line, unlike boot 2's P image (`nbuf=5`). So it draws in the single-buffered way, the shipped presentation before R0546.
  - **This is R-DM-SINGLEBUF's trigger ("a sitting on a single-buffered grant"), and it fired.** The row's text: a single-buffered framebuffer can show a panel change half drawn for one field (D4.3). Before R0546 the shipped image's own picture tore the same way (R0510-B).
  - **Asked of him, not interpreted:** whether the panel also tore on boot 2 (the flip core image); whether on Workbench only the panel tore or the picture too; and whether it was at every change or all the time.
- **His answers, as received:** "1.non l'ho notato, 2.solo il pannello 3.sempre". So: on boot 2 (flip core) he did not notice tearing; on Workbench only the panel tore, not the picture; and it tore **always**, not only at a change.
  - **This is worse than R-DM-SINGLEBUF's text,** which says "a panel change half drawn for one field". It tore with the panel still.
  - **A reading, an inference to check, not yet shown:** A1's option S copies the panel over rows Denise has already drawn (`fb_on_line_panel`, write after write, every field). On a single scanned-out buffer the display can catch a row between Denise's write and the panel's copy, in every field, whatever the panel shows.
  - **Scope:** only images without the flip core, which today are the board-hash images. The shipped image has the flip core, and boot 4 is read on it.
  - **The row's text is to be restated at the freeze sweep,** together with its consequence (his decision).

## Boot 4 (2026-11-21): `kernel8-r0564-c4-f-spooky-menu.img`, *Spooky Town*, the F image, menu open t = 30..51

- **His words, as received:** "completato avvio 4, il pannello non si strappa è perfetto".
- **The capture** `logs/r0564_c4_f_spooky_menu.log` (not committed):
  - One cold start. Banner `r0564-f ... flip-core=on flip-cut=on disk-menu=on disk=spooky_town_fixed.adf`.
  - No `FATAL` and no `WARNING`. `throttled=0x00000000` in all 77 windows; `fmis`, `fstall` and `fancbad` are 0.
  - The menu: `[R0564] menu opened at field 1502` (t ≈ 30.0), `menu closed at field 2557` (t ≈ 51.1).
- **Rule L with the menu open** (his "a: sì, anche aperto"): **HOLDS over 77 windows.**
  - The windows with the menu open: t = 35 at -1,173 us, t = 40 at -1,756 us, t = 45 at 520 us, t = 50 at 4,326 us.
  - The worst over the run is t = 120 at -3,106 us, with the menu closed (boot 1: -2,860 us).
  - So ADR-0086 A1's return to Gate 1, which would follow a rule-L failure with the menu open, does not fire, and the alternative F is not needed.
- **The panel with the flip core: "non si strappa è perfetto".**
- **Not in his words:** whether it slowed or crackled with the menu open. I asked him.

## His answers after boot 4, and the freeze (2026-11-21, AskUserQuestion)

- **Boot 4, slowing or crackling with the menu open.** The question: "Avvio 4 ... hai sentito rallentamenti o crepitii mentre il menu era aperto?" **His answer, as received: "no".** Boot 4 PASSES on every point of its row.
- **The panel tearing on the board-hash image (boot 3, no flip core, "sempre").** **His choice, as received: "a: accettare (Recommended)".** The option read: freeze R0564 as it is and restate register row R-DM-SINGLEBUF with what he saw (in the hash images the panel tears always; in the shipped image it does not); fix it if an image without the flip core is ever delivered.
- **The old refusal text shown again after Esc then F12** (spec revision 3 section 14 item 5; Gate 3 record 2.11). **His choice, as received: "a: va bene così (Recommended)".** Kept as the ADR says (D3.4) and recorded in the register; a small release can change it if it bothers him.
- **The freeze.** The question: "Congelo R0564 e la unisco a main? L'immagine di serie diventerebbe `kernel8-r0564-shipped.img`, con lo stesso codice degli avvii 1 e 4 (cambia solo il disco di accensione, Workbench 1.3, come per R0559)." **His choice, as received: "a: congela e unisci (Recommended)".** The option read: Gate 5, the merge to main, the registers updated (the old firmware lost, the joystick not tested, the tearing in the hash images), the shipped image in its folder with its config.txt; then the Disk Menu milestone's closure proposed to him.
- The freeze record is `releases/R0564_Disk_Menu/docs/gate5_freeze.txt`.
