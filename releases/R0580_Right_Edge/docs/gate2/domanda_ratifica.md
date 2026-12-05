# R0580 — Gate 2: la domanda di ratifica per Francesco

Versione finale del 2026-12-04. Corregge la bozza `domanda_ratifica.txt` con il controllo indipendente `question_check_ratifica.txt`: 63 affermazioni, 52 vere, 0 false, 2 senza fonte, 9 scritte in modo impreciso. Le correzioni si applicano tutte, nella forma breve corretta dal controllo, con un'eccezione.

**L'eccezione: il Pico.** Il controllo ha lasciato aperta una cosa: se il Pico serve anche all'Oracolo. Il coordinatore l'ha chiusa prima di porre la domanda.

- **Serve.** L'immagine dell'Oracolo ha `AMINDS_BOARD_HASH`. Con quell'opzione l'USB si spegne e l'ingresso si legge dalla seriale (`src/hal/rpi4/CMakeLists.txt:339-344`). Senza il Pico, il filo RX (GPIO15) resterebbe libero.
- **L'immagine di serie non lo legge.** `kbd_input.c` non legge la seriale quando c'è la tastiera USB. Il Pico può quindi restare collegato per tutta la seduta.
- **Il piano della seduta è aggiornato** (`docs/gate1/sitting_plan.txt`, avvio 1, revisione 5.2).
- **Una decisione presa oggi.** Il 2026-12-04 Francesco ha staccato il Pico per R0579. Glielo diciamo, e l'opzione b gli lascia la scelta.

---

## Forma breve (AskUserQuestion)

**Domanda:**
"R0580 (il lato destro): ratifichi la specifica, i 14 punti? Con la spiegazione degli emulatori che hai adottato a R0579, torna sulla TV la parte destra di State of the Art; e' la nona correzione della Frozen Reference, senza nessuna prova su un A500 vero (resta nel registro). Capricorn One, Workbench 1.3 e Spooky Town restano identici. State of the Art cambia sullo schermo in 8.785 schermate, solo nella striscia destra. Il lato destro torna anche in Arkanoid, Tek, Turrican e Toki; in Toki le scritte a sinistra si leggono quasi intere, in Turrican qualche stella in piu' a sinistra, Eon perde un punto in una schermata. Dopo un reset il registro delle collisioni (CLXDAT) vale $0000 invece di $0001: nessun titolo misurato ne dipende, il Gate 3 lo verifica. La seduta: tre avvii (l'Oracolo, l'immagine di serie, l'immagine RP2040 rifatta qui). Per questa seduta va ricollegato il Pico che hai tolto dal banco oggi, come prima (sull'RX del Pi, GPIO15): lo leggono l'Oracolo e l'immagine RP2040; l'immagine di serie non lo legge, quindi puo' restare collegato per tutta la seduta. Se non vuoi ricollegarlo, rispondi b. Il rischio e' la regola L su Spooky Town: il costo che conta lo misura solo la seduta. Correggo due frasi della domanda B1: lo scarto di un punto c'e' solo rispetto a WinUAE, non rispetto a vAmiga; e anche su una riga normale che comincia molto a sinistra (punti 2-14) l'immagine aspetta i primi dati, cosa che nessuno dei 24 titoli fa. Nessuna delle due cambia la tua scelta: con b, in tutti e due i casi, saremmo stati piu' lontani dagli emulatori."

**Opzioni:**
- **"a: ratifico (Recommended)"**: "Il Gate 3 (Opus) parte dopo che R0579 e' integrato: prove, codice, poi i 24 titoli devono cambiare esattamente come misurato. Ogni altra differenza e ogni fallimento della seduta tornano a te prima di qualsiasi rimedio."
- **"b: ratifico, ma cambia qualcosa"**: "Dimmi cosa: uno dei 14 punti, una conseguenza o la seduta (per esempio niente avvii col Pico, se il Pico non torna sul banco). Il testo torna sul PC per una revisione e un nuovo controllo, prima del codice."
- **"c: non ora"**: "R0580 resta ferma al Gate 2 con la specifica com'e' (revisione 5.1): niente prove e niente codice. La parte destra di State of the Art resta tagliata; la prova dell'immagine RP2040 passa alla prima release dopo che consegna immagini, e il ritorno indietro con il Pico resta kernel8-r0575-shipped."

---

## Forma lunga

Il testo è `domanda_ratifica.txt`, con le correzioni riga per riga di `question_check_ratifica.txt`. Le fonti di ogni cifra sono nella tabella FONTI di `domanda_ratifica.txt`.
