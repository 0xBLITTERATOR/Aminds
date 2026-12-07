# R0581 — Gate 0: le domande per Francesco (versione finale, 2026-12-05)

Questa versione corregge `domanda.txt` (revisione 2) dopo il controllo `question_check_gate0.txt` (45 affermazioni: 1 FALSA, 16 imprecise, 1 senza fonte; le omissioni sono applicate).

**Correzioni applicate:**
- **La FALSA:** il paragrafo sul tempo era vecchio. R0580 è congelata, e Spooky Town ha retto su tutte e due le immagini (2,5 ms e 2,2 ms di ritardo peggiore, su un limite di 5 ms). L'immagine del Pico ora è di serie.
- **La bozza decideva al posto suo tra 283 e 284.** Ora c'è la domanda 0.
- **Le imprecise:**
  - il "283 = metà di 567" è un nostro calcolo;
  - `max_framebuffer_height` è un'ipotesi;
  - la stima degli scatti è più vicina a 3 quadri su 8, ed è un modello;
  - la larghezza dei pixel dipende da come il televisore ingrandisce, cosa che non sappiamo per certo;
  - "State of the Art disegna sulla 312" è una misura su campioni;
  - "5 minuti" è una stima.
- **Le omissioni:**
  - le righe nuove mostreranno anche il lato destro di R0580;
  - anche l'immagine del Pico va rifatta e provata;
  - perché il 4 dicembre ti avevo detto "8-12 in basso" e ora dico 13;
  - l'opzione 568 lascia una riga nera alternata nelle schermate interlacciate.

---

## Contesto

Hai detto: "Voglio 283 righe, tutto quello che Amiga può mandare".

- **La macchina non cambia.** Quelle righe l'Amiga emulato le produce già. È la presentazione che le butta. Il lavoro è come R0579: niente Frozen Reference, niente cambi all'Oracolo.
- **283 e "tutto" non coincidono più.** Il manuale dà 283 come massimo. Il 4 dicembre te l'avevo riportato io così. Dal 22 novembre, però (R0565, la tua risposta "Q3 a: accetto"), ogni quadro normale del nostro Amiga ha 313 righe. Così le righe visibili sono 284, dalla 29 alla 312.
- **Oggi vedi le righe 44-299 (256).** Con 284 righe ne arrivano 15 sopra e 13 sotto. Il 4 dicembre ti avevo detto 8-12 in basso: era la misura di una figura, quella di State of the Art, non tutte le righe possibili.
- **Cosa vedrai in più** (misurato sul PC, un quadro ogni 50):
  - **State of the Art:** le barre in alto e in basso, nella maggior parte della demo. Anche la riga 312 non è uniforme in molti campioni, quindi probabilmente la demo ci disegna.
  - **Capricorn One:** 10 righe in alto in una scena.
  - **Workbench:** il bordo blu sopra e sotto.

  Le righe nuove mostreranno anche il lato destro aggiunto da R0580.
- **I costi del 4 dicembre restano:**
  - l'immagine sul televisore diventa circa il 10% più piccola in ogni direzione;
  - la memoria potrebbe bastare per 4 immagini invece di 5;
  - il menu F12 cambia il suo numero di posizione.
- **Il tempo.** Il lavoro in più è piccolo: meno dell'1% di un quadro, sul core 0. Alla seduta si rilegge comunque Spooky Town fino a t=365 su tutte e due le immagini di serie, quella USB e quella del Pico.

## Domanda 0. 283 o 284?

- **"a: 284, tutto quello che manda (Recommended)":** "Le righe dalla 29 alla 312. È la seconda metà delle tue parole, e la riga 312 State of the Art probabilmente la usa."
- **"b: 283, il numero del manuale":** "Le righe dalla 29 alla 311. La 312 resta fuori."

## Domanda 1. Dove metterle? (vale per la risposta a della domanda 0)

Le 284 righe non sono centrate sullo schermo normale: ce ne sono 15 sopra e 13 sotto.

- **"a: centrate, come in larghezza (Recommended)":** "Si aggiungono 2 righe nere in fondo, che l'Amiga non manda, e lo schermo normale resta al centro. Il menu F12 cade sulle stesse righe di oggi; il suo numero va da 120 a 150 e te lo porto da ratificare. Immagine circa 1480 × 1080 invece di 1654 × 1080."
- **"b: le 284 righe esatte":** "Nessuna riga in più. Lo schermo normale è una riga sotto il centro, e il menu sale di una riga (numero 148). Nelle schermate interlacciate l'ultima riga resta nera a quadri alterni. Immagine circa 1491 × 1080."

## Domanda 2. Un avvio di prova prima di costruire?

In tutti gli avvii fatti finora la scheda ha concesso in tutto 2560 righe di immagine, a ogni larghezza. Con le immagini di oggi, alte 512 righe, fanno 5 immagini, quelle che evitano gli strappi. Con 284 righe, se il limite è fisso, le immagini sono 4. Lo dice solo la scheda.

- **"a: sì, prima un avvio di prova (Recommended)":** "Un avvio breve, una decina di minuti, con un'immagine che non avvia l'Amiga: chiede la memoria e scrive quanta ne ha avuta. Se sono 4, nella stessa seduta un secondo avvio con una riga in più nel config.txt. È un'opzione documentata ma mai usata da noi: non sappiamo se aiuta. Tutta la release dipende da quel numero."
- **"b: no, si legge alla prima seduta vera":** "Si costruisce tutto. Se la scheda dà 4 immagini, il quadro torna da solo a 256 righe e la domanda torna a te. Si rischia una release intera per un quadro che poi non vedi."

## Domanda 3. Se la scheda dà solo 4 immagini?

Oggi, con 4 immagini, il programma spegnerebbe il sistema che evita gli strappi. Questo lo correggiamo comunque.

- **"a: resta il quadro di oggi (256 righe) e la domanda torna a me (Recommended)":** "Niente strappi e niente scatti; la riga di avvio dice cosa è successo."
- **"b: 284 righe anche con 4 immagini":** "Niente strappi, ma secondo il nostro modello verrebbero saltati circa 3 quadri su 8, e il movimento scatterebbe. Con 5 immagini il modello era stato pessimista, quindi andrebbe giudicato a occhio in una seduta. Cambia la regola che hai ratificato il 15 ottobre ('5 immagini, o 6'): te la porto da ratificare."
