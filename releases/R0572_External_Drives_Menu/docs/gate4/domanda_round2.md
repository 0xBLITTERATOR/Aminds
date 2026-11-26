# R0572, Gate 4: the question after round 2 (draft 2, replaces domanda_avvio2.md's question, before its question check)

## His words since round 1 (verbatim)

- "ok ho fatto 2" (the c2 file, which also holds boot 4).
- "ho bisogno del dettaglio per l'avvio 3".
- "ok ho fatto , tutte e 6 SI" (boot 3). He has not yet answered "nessun rallentamento e nessun crepitio sì/no", nor sent the sha256s of the card's diskettes after boot 3.

## The facts (to be rechecked)

G1. `logs/r0572_c2_h_wb13.log` (sha256 28b0caa7…9ac2) holds boot 2 (lines 1-55631) and boot 4 (line 55632 to the end), as domanda_avvio2.md F1-F4 and question_check_avvio2.txt state.
G2. Boot 2 (part 1): INVALID. The file starts NUL, 0xFF, NUL, CR, LF before the banner (CAPTURE-LATE); board_compare finds damage at field 15970 (EXIT 3). Round 1's boot 2 was INVALID too (a leftover line of boot 1; damage at field 10739). The same two causes twice.
G3. Boot 4 (part 2, cut at its banner, no byte changed; sha256 e1478e09…b5ed): with the corrected reader (commit 6b66a5cc, 68 of 68 injections), "BOOT 4 PASS", board_compare "PASS over 33678 fields", EXIT 0; DF1 = ARKANOID.ADF, medium_id 5d9dca402ad328ee = oracle fnv of ARKANOID.ADF.
G4. Boot 3, `logs/r0572_c3_f_wb13_df1.log` (sha256 2f2f2f41…68c1): line 134 "[XD] df1 power-on: ARKANOID.adf not in the catalogue". The card's drives.txt named "ARKANOID.adf" (lowercase extension); the catalogue holds "ARKANOID.ADF" (line in the log's catalogue). DF1 was therefore EMPTY at power-on. The reader: "BOOT 3 INVALID (WRONG-DISKETTE: DF1's power-on line does not say ARKANOID.ADF inserted)", exit 3.
G5. The rest of boot 3 ran as the sheet describes: the change to prova_r0572.adf was requested and taken (lines 188-195; sha256 before = 7c754b84…, = pegasus.adf), six menu open/close pairs, no WARNING line, no "NOT taken", status up to t=515s.
G6. Round 1's boot 4 was INVALID with WRONG-DISKETTE too (drives.txt "df1 NAME", attempt1.md). So WRONG-DISKETTE (a DF1 name in drives.txt) has invalidated two boots.
G7. The sheet's rule: if the SAME non-timing cause invalidates twice, I stop and ask. It applies twice over: boot 2's capture, and DF1's name in drives.txt.

## The Italian text

**R0572: mi fermo e ti chiedo, perché due cause si sono ripetute.**

- **Avvio 3: non vale per un nome.** In `drives.txt` c'era scritto `ARKANOID.adf`, con l'estensione minuscola. Sulla scheda il file si chiama `ARKANOID.ADF`, e il nome deve essere identico, maiuscole comprese. Quindi all'accensione DF1 era vuoto. Tutto il resto è andato come da foglio: il cambio a `prova_r0572.adf`, il menu aperto e chiuso sei volte, nessun avviso. Ma la riga 1 ("F2 mostra ARKANOID.ADF") parla di un dischetto che all'accensione non era in DF1. È la seconda volta che un nome in `drives.txt` annulla un avvio: la prima era `NAME`.
- **Avvio 2: non vale per la seconda volta.** Il file comincia con un byte di disturbo e a circa 5 minuti ha perso dei byte sul filo seriale. Fino a lì i 15.970 quadri sono uguali al PC.
- **Avvio 4: passa.** È nella seconda parte dello stesso file. L'ho tagliato alla sua riga dell'immagine senza cambiare un byte: tutti i 33.678 quadri sono uguali al PC, con DF1 = ARKANOID.ADF riconosciuto.
- **Due errori miei, già corretti:**
  - il foglio non diceva quando fermarsi, cioè alla riga t=180s;
  - il lettore si aspettava su una riga sola il messaggio di DF1 inserito, ma la scheda lo stampa spezzato in due. Il lettore è corretto e ora riconosce tutti i 68 casi di prova.

## The question

"R0572: come chiudiamo la seduta?"

- **"a: rifaccio 2 e 3 (Recommended)"**: "L'avvio 4 vale dalla seconda parte del file di oggi, con il taglio registrato e il file originale intatto. Rifai l'avvio 2, senza drives.txt: cattura nuova, ti fermi alla riga t=180s, circa 3 minuti. Poi rifai l'avvio 3, con drives.txt corretto in `df1 ARKANOID.ADF` e una copia nuova di `pegasus.adf` come `prova_r0572.adf`. Se una delle due cause torna una terza volta, mi fermo."
- **"b: rifaccio 2, 3 e 4"**: "Come a, e in più rifai l'avvio 4 nella sua cattura, fermandoti a t=180s. È un avvio in più, ma nessun file tagliato."
- **"c: aspetta"**: "Non faccio niente. Dimmi cosa vuoi vedere prima."
