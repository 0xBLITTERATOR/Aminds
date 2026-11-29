# R0572, Gate 4: the first round of the sitting (2026-11-26)

Read on the PC from `/home/francesco/aminds-build/r0572-gate0-wt`, HOST = `/home/francesco/aminds-build/r0572-images/host-build`. The logs are in `logs/`.

## Before boot 1: an attempt with the wrong card

His words: "kernel8-r0572-f non parte spookytown", then "io vedo il workbench al posto di sppoky town". The card's `Wb13_1.adf` was the Workbench, not the Spooky Town copy. That attempt is INVALID (the card) and was not saved as `r0572_c1_f_spooky.log`. After the swap, he reported "OK ho fatto 1,2 e 4".

## The readings

| Boot | Log | DF0 loaded (sha256, the log's `[R0463]` line) | Reader | Cause |
|---|---|---|---|---|
| 1 (F) | `r0572_c1_f_spooky.log` | df13516d… = `/home/francesco/Amiga_Floppy/spooky_town_fixed.adf` | **BOOT 1 PASS** (RULE L HOLDS; MENU opened 1 closed 1) | — |
| 2 (H) | `r0572_c2_h_wb13.log` | 921ccb7e… = `/home/francesco/Amiga_Floppy/Wb13_1.adf` | **BOOT 2 INVALID** | CAPTURE-LATE: one status line of boot 1 (`[R0449 KS] t=385s`) precedes the banner at line 4. Also, `board_compare_exit.sh` reads EXIT 3: "PASS over 10739 fields", then DAMAGED at field 10739 (log line 21651, bytes lost on the serial line inside the `[BH] 10739` line: transport damage, as R0542 boot 3 and R0525). |
| 4 (H) | `r0572_c4_h_wb13_df1.log` | 7bc14ac0… = `/home/francesco/Amiga_Floppy/Wb13_1_sd_2026-11-22.adf` (a different Workbench copy from boot 2's) | **BOOT 4 INVALID** | WRONG-DISKETTE: `[XD] df1 power-on: NAME not in the catalogue`. The card's `drives.txt` reads `df1 NAME` literally. |

Boot 1, his two answers. The questions: "La demo è andata come sempre, senza rallentamenti né crepitii: sì/no?" and "Il menu si è aperto e si è chiuso: sì/no?". His answer, verbatim: **"1. Si, Si"**.

**Boot 1 is PASS**, by the reader and by his two answers.

## Defects of the sheet (mine), recorded

- **`foglio_seduta.md` used "NAME" as a placeholder** without saying so plainly enough. He wrote it literally in `drives.txt`. The redo names a concrete file: `ARKANOID.ADF` (on the card, catalogue 3; AmigaDOS, sha256 f590bd6f…bd65, `oracle fnv` 5d9dca402ad328ee). Its name has no spaces.
- **The compare command lacked `REFEXPORT_NEW`.** `board_compare_exit.sh` refuses without it ("REFUSED: no exporter at .../build/refexport_new"). The redo passes `REFEXPORT_NEW=$HOST/refexport_new` as well as `REFEXPORT_XD`.
- **D was not named.** The card has no throwaway diskette. The redo names `prova_r0572.adf`, a copy of `pegasus.adf` (sha256 7c754b84…d82b, AmigaDOS, 993 free blocks by its bitmap, about 473 KB).
- **The capture was not restarted cleanly between boots.** The redo asks for a new capture file per boot, started after power-off and before power-on.

## What is repeated

Boots 2, 4 and 3, in that order. Boot 1 is not repeated. INVALID boots do not count; neither cause has repeated, so the same-cause stop does not apply.
