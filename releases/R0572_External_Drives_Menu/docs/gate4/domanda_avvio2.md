# R0572, Gate 4: the question after boot 2's second invalid capture (draft, before the question check)

## The facts (to be rechecked)

F1. The file `logs/r0572_c2_h_wb13.log` (sha256 28b0caa7…9ac2, 8,596,440 bytes) holds TWO boots of the H image: a banner at line 2 and another at line 55632.
F2. Part 1 (lines 1-55631) is boot 2: `[XD] drives.txt: absent - profile a500_pal`; DF0 sha256 7bc14ac0… (= `/home/francesco/Amiga_Floppy/Wb13_1_sd_2026-11-22.adf`). The file starts with the bytes NUL, 0xFF, CR, LF, then the banner. The last status line is t=550s; the last [BF] ordinal 27691 (cut).
F3. `board_compare_exit.sh` on the whole file: "PASS over 15970 fields", then "DAMAGED at field 15970" (bytes lost inside the `[BH] 15970` line), EXIT 3. The reader: BOOT 2 INVALID (CAPTURE-LATE, first line 0xFF).
F4. Part 2 (line 55632 to the end) is boot 4: `[XD] drives.txt: external=1 profile=a500_pal_df1`; `[XD] df1 power-on: ARKANOID.ADF`; `[BM] df1 medium_id=5d9dca402ad328ee`, equal to `oracle fnv` of `/home/francesco/Aminds game/ARKANOID.ADF`. Its last status line is t=670s. A copy of part 2 alone (cut at its banner, no byte changed) compared with DF0 = Wb13_1_sd_2026-11-22.adf and DF1 = ARKANOID.ADF: "PASS over 33678 fields", EXIT 0.
F5. Boot 2's first capture (round 1, recorded in `attempt1.md`) was also INVALID: CAPTURE-LATE (a leftover line of boot 1) and DAMAGED at field 10739.
F6. The sheet said "circa quattro minuti" for boots 2 and 4 and gave no stopping line. Earlier sittings stop at the status line t=180s because of R-UART-RX-DAMAGE (`NEXT_BENCH_SITTING.md:1728`, `:1959`).
F7. The sheet's own rule: INVALID boots are repeated, once per different cause; if the SAME non-timing cause invalidates twice, I stop and ask. Boot 2: CAPTURE-LATE twice (physical reasons different), damage twice.

## The Italian text

**R0572, l'avvio 2 non vale per la seconda volta: mi fermo e ti chiedo.** La regola del foglio vuole che mi fermi e ti chieda quando la stessa causa annulla due volte lo stesso avvio.

Che cosa c'è nel file `r0572_c2_h_wb13.log`:
- **Due avvii nello stesso file.** C'è il tuo avvio 2 (circa 9 minuti) e subito dopo l'avvio 4: la cattura non è stata chiusa in mezzo.
- **Avvio 2: non vale.**
  - Il file comincia con un byte di disturbo prima della riga dell'immagine.
  - A circa 5 minuti si sono persi dei byte sul filo seriale.
  - Fino a quel punto i 15.970 quadri sono tutti uguali al PC.
  - Anche il primo avvio 2 era stato annullato per le stesse due ragioni: una riga prima di quella dell'immagine e dei byte persi.
- **Avvio 4: tutto uguale al PC.** Ho preso la seconda parte del file così com'è, tagliata alla riga dell'immagine. Ha DF1 = ARKANOID.ADF, riconosciuto con l'impronta giusta, e i 33.678 quadri (circa 11 minuti) sono tutti uguali al PC, senza danni.
- **L'errore è del mio foglio.** Diceva "circa quattro minuti" ma non diceva quando fermarsi: le sedute passate si fermano quando la riga di stato mostra t=180s, proprio perché le catture lunghe si possono rovinare. Non diceva nemmeno di aprire un file nuovo per ogni avvio.

## The question

"R0572: come chiudiamo gli avvii 2 e 4?"

- **"a: rifaccio 2 e 4 (Recommended)"**: "Ogni avvio ha la sua cattura: apri il file nuovo prima di accendere e lo chiudi dopo aver spento. Ti fermi quando la riga di stato mostra t=180s, circa 3 minuti. Il lettore non cambia. Se l'avvio 2 si rovina una terza volta, mi fermo e guardiamo l'adattatore seriale. Poi viene l'avvio 3."
- **"b: rifaccio solo il 2"**: "L'avvio 4 si legge dalla seconda parte del file di oggi, tagliata alla sua riga dell'immagine. Il file originale resta com'è, e il taglio è registrato. Risparmi un avvio, ma il lettore vede un file che non è una cattura intera, cosa che le regole scritte prima non prevedono."
- **"c: aspetta"**: "Non faccio niente. Dimmi cosa vuoi vedere prima."
