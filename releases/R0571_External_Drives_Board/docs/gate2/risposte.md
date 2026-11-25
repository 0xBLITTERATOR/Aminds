# R0571: his answers at the ratification, 2026-11-24

These are AskUserQuestion selections, recorded verbatim. The context of `ratifica.txt` (revision 2.1, at `5b5b084a`) was put to him in Italian above the questions, in summary. The questions and options below are exactly as shown.

**Domanda 1.** "Domanda 1. W1 con il costo corretto: due drive che scrivono nello stesso campo video, cosa facciamo?"
- **Option** "a: tutti entro il campo (Recommended)": "Quello che avevi scelto. Due scritture normali costano circa 5,4 ms, assorbite senza rallentare. Se due drive scrivono per la prima volta dopo una lunga pausa, il costo resta 181-333 ms se dipende dalla scheda, e arriva fino a circa il doppio se dipende da ogni file: solo in questo caso aggiunge qualcosa rispetto a oggi."
- **Option** "b: un drive per campo, a turno": "La scrittura del secondo drive arriva sulla SD un campo dopo, e con quattro drive l'ultimo fino a circa 60 ms dopo. La regola "entro un campo" vale solo per il primo drive. Nel caso raro di due prime scritture lente, le pause cadono in campi diversi ma non si accorciano."
- **His answer:** **"a: tutti entro il campo (Recommended)"**. This confirms W1 a on the corrected cost.

**Domanda 2.** "Domanda 2. Se all'accensione il dischetto di DF0 non si carica, cosa succede a DF1-DF3 nominati in drives.txt?"
- **Option** "a: si caricano comunque (Recommended)": "Ogni errore viene scritto nel log. Ogni drive ha il suo dischetto, e un file di DF0 sbagliato non dice nulla su quello di DF1. Costo: la macchina può partire con DF0 vuoto e DF1 pieno, e non sappiamo ancora cosa faccia Kickstart 1.3 in quel caso: il Gate 3 lo prova sul PC e lo registra."
- **Option** "b: restano vuoti": "Una riga nel log dice perché. Costo: un errore sul solo file di DF0 svuota anche gli altri drive."
- **His answer:** **"a: si caricano comunque (Recommended)"**

**Domanda 3.** "Domanda 3. Il menu F12 nell'immagine con i drive accesi, prima di P3?"
- **Option** "a: niente menu fino a P3 (Recommended)": "Se si compila l'immagine con i drive e il menu acceso, la compilazione si ferma con un errore che dice cosa fare. Nessun messaggio dice il falso, e l'emendamento dell'ADR-0086 resta a P3. Costo: in P2 l'immagine con i drive, che non ti viene consegnata, è senza menu."
- **Option** "b: menu con un esito esistente": "Lo stesso controllo nel menu, usando un esito che esiste già. Costo: il menu mostrerebbe un testo non vero ("espulsione rifiutata")."
- **Option** "c: emendare l'ADR-0086 ora": "Costo: anticipa una parte di P3, contro la divisione in tre release che hai scelto."
- **His answer:** **"a: niente menu fino a P3 (Recommended)"**

**Domanda 4.** "Domanda 4. Ratifichi l'ADR-0092 e la specifica (revisione 2.1), con gli emendamenti e le annotazioni elencati sopra e con le tue risposte alle domande 1-3?"
- The list above the question named:
  - the amendments of ADR-0059, 0070, 0071 and 0084;
  - the annotation of ADR-0086 (a DF0 change refused during another drive's swap leaves DF0 as it was);
  - the new register rows, including his R-XD-SAMEFILE;
  - the SD lines before the Kickstart banner;
  - ASCII-only names.
- **Option** "a: ratifico (Recommended)": "Due revisioni alla cieca, tutto applicato. Il Gate 3 di R0571 parte dopo che R0568 è su main, perché toccano alcuni file in comune."
- **Option** "b: ratifico con correzioni": "Mi dici quali."
- **Option** "c: non ora": "Mi dici cosa manca."
- **His answer:** **"a: ratifico (Recommended)"**

**Consequence.** ADR-0092 revision 2.1 and the spec revision 2.1 (texts at `5b5b084a`) are **RATIFIED 2026-11-24**, with W1 a, C-3 a and X1 a. R0571's Gate 3 starts on main after R0568's merge.

## B2 re-confirmed in conversation, 2026-11-25 (during Gate 3)

He asked, as received: **"Io vorrei capire perché serve il file drives.txt"**, then **"Perché non possiamo supporre che i drive siano vuoti all'avvio?"**. The session explained that `external N` is needed in any case (an empty connected drive is still seen by the Kickstart, so "connected" must be decided before power-on and the default stays DF0 alone), that the `dfK NAME` lines are optional (a drive with no line starts empty) and exist by his B2 b for P3's PC-board comparison on a real diskette, and offered to remove them as a change to ratified text, the session recommending to keep them. His answer, as received: **"Lasciamo com'è"**. No ratified text changes; B2 b stands.
