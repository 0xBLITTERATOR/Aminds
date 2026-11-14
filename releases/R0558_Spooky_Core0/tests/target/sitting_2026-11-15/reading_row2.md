# R0558 sitting 2026-11-15, row 2: the board Oracle on *Workbench 1.3* (`kernel8-r0558-h-wb13.img`)

His word on completion, verbatim: *"completata anche la riga 2"*.

- Capture: 7,349 `[BH]` lines; no `FATAL`/`WARNING`, no `flip: refused`/`torn`, `throttled=0x00000000` throughout; `wt_commits=0` (the run wrote nothing to the disk).
- **First Oracle run REFUSED** (`r0558_h_wb13.cmp.refused_original_adf.out`): the capture's `[BM] medium_id` was `6952ad1b5f02555c`, the PC's `Wb13_1.adf` `6f70cef5124ae25b`. R0555's H *Workbench 1.3* capture of 2026-11-14 read `6f70cef5124ae25b`, so the SD's copy changed after that sitting, by a boot outside the run sheets. No ADF on the PC carried `6952ad1b5f02555c`.
- **He copied the SD's file as it stood to the PC** (*"fatto"*), as `/home/francesco/Amiga_Floppy/Wb13_1_sd_2026-11-15.adf` (read in place, not committed); `oracle fnv` reads `6952ad1b5f02555c`, the capture's id.
- **Oracle with that disk: PASS over 7,349 fields, `BF: 7349 lines equal, 0 not compared`, EXIT 0** (`r0558_h_wb13.cmp.out`; tools `build-r0558-cmp`, built from `3ee7fce8`, the images' commit). The comparison is valid: board and PC ran the same ROM, the same disk and the same input script. It reads R0557's sprite rule (ADR-0028 A1) on the board, on the title whose picture it changed.
- **R0557-BOARD closes**: row 2 passed; *Capricorn One*'s rows and the *Workbench 1.3* viewing row were skipped by his rule ("quando sul PC le immagini sono identiche saltiamo il test sulla board", then "a").
- He was asked to put a fresh copy of the original `Wb13_1.adf` back on the SD for the next sitting.
