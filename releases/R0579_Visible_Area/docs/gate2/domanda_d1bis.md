# R0579 — Dopo il Gate 2 (round 1): le domande D1' (la larghezza, di nuovo) e P (l'immagine per il Pico)

Versione finale del 2026-12-04. Corregge la bozza `domanda_d1bis.txt` con il controllo indipendente
`question_check_d1bis.txt` (60 TRUE, 7 FALSE, 4 UNSUPPORTED). Sono applicate le correzioni K1-K11; per la
K2 vale la definizione della d data dalla specifica: i 3 punti di destra mostrano la riga dopo. Il controllo
è stato scritto prima nella scratchpad perché il disco era pieno, poi copiato qui.

## D1' — breve (come posta)

**Domanda:** "R0579, domanda 1 di nuovo: quanto largo il quadro? Nella domanda di prima ho letto male il manuale: ho preso un suo numero e l'ho confrontato con l'immagine misurata in un altro modo, e il bordo sinistro mi è venuto 15 punti troppo a destra. Letto bene, il manuale smette di spegnere il segnale a sinistra dove si ferma anche Amiberry: il riquadro arancione e il logo di Capricorn One si vedono interi. La zona non spenta è larga 376 punti, ma non è centrata sullo schermo normale: 36 punti di bordo a sinistra e 20 a destra. Le risposte sulle righe (256) e sulla correzione della macchina restano valide. Tutte le scelte larghe fanno lavorare di più la scheda: c'è un rischio reale per il tempo di Spooky Town (regola L), che si vede solo alla seduta; se fallisce, la release torna a te."

- **"a: tutta la zona del manuale, centrata (Recommended)"**
  - 392 punti: i 376 che il manuale non spegne, più 16 neri a destra, dove il manuale dice che il segnale è già spento. Così lo schermo normale e il menu F12 restano al centro come oggi.
  - In larghezza vedi quasi quello che vedi in Amiberry: Capricorn One intero, la cornice di State of the Art intera a sinistra, il Workbench con 36 punti di blu a sinistra e 20 a destra. La parte destra di State of the Art arriva con R0580; in altezza restano le 256 righe.
  - Sul televisore: circa 1654 pixel su 1920 (oggi 1418), gli ultimi 68 neri.
  - Costo: un'immagine più larga di quelle chieste finora (8,0 MB). Se la scheda non la concede, torna da sola al quadro di oggi.
  - Costo: circa lo 0,9% di lavoro in più per la scheda.
- **"b: tutta la zona del manuale, senza bordo nero"**
  - 376 punti: esattamente la zona che il manuale non spegne. Vedi le stesse cose di a.
  - Lo schermo normale sta circa 34 pixel a destra del centro del televisore; il menu F12 resta al centro.
  - Sul televisore: circa 1586 pixel.
  - Costo: memoria 7,7 MB e circa lo 0,8% di lavoro in più, un po' meno di a.
- **"c: 362 punti, come avevi scelto"**
  - Centrato come oggi, con il bordo sinistro dove l'avevo messo prima.
  - Capricorn One resta tagliato di 11 punti (riquadro) e di 3 (logo). Ora so che lì il manuale non spegne il segnale: il taglio è nostro.
  - Cornice di State of the Art intera; Workbench con 21 punti di blu a sinistra e 20 a destra.
  - Sul televisore: circa 1527 pixel.
  - Costo: memoria 7,4 MB e circa lo 0,5% di lavoro in più, il più basso dei tre.
- **"d: come oggi"**
  - 336 punti, come oggi. Cambiano solo i 3 punti neri a destra, che mostrano la riga dopo (costo quasi nullo, circa lo 0,1%).
  - Restano i tagli che hai visto: Capricorn One 24 e 16 punti, State of the Art 8 a sinistra.
  - Della correzione della macchina (R0580) vedresti solo 3 punti su 11.

## D1' — estesa

**Cosa era sbagliato.** Nella domanda 1 ti ho detto che "a sinistra nessuna scelta arriva fin dove arriva Amiberry", e che "Capricorn One resta tagliato di 11 punti" perché il manuale spegnerebbe il segnale più a destra. Non è così.

Il manuale dà, in due frasi una dopo l'altra, due posizioni: dove finisce lo spegnimento e dove comincia lo schermo normale. Io ho usato la prima. Per la seconda però ho preso la posizione che usa Aminds, invece di quella delle stesse frasi.

La differenza è 15 punti, e tutto il taglio di Capricorn One (11 punti il riquadro, 3 il logo) sta dentro quei 15. Me l'ha fatto notare la revisione indipendente; l'ho ricontrollato da solo sul manuale, e ha ragione.

Anche l'opzione b di allora ("376 punti, spostato di 7 punti a sinistra") era sbagliata: la larghezza era giusta, la posizione no.

**Cosa dice il manuale, letto bene.**
- A sinistra l'Amiga smette di spegnere il segnale 36 punti prima dello schermo normale, al punto 93. Amiberry si ferma a 92.
- A destra lo spegne di nuovo 20 punti dopo la fine dello schermo normale, al punto 469.
- In mezzo ci sono 376 punti.

Quindi, secondo il manuale, il bordo a sinistra è quasi il doppio di quello a destra. Non è un errore di Aminds: è come il manuale descrive il segnale. Letti così, i numeri del manuale tornano tra loro a meno di 2 punti.

Se un Amiga vero faccia esattamente così, nessuno l'ha misurato. vAmiga, uno dei due emulatori, mette il bordo sinistro più a sinistra; WinUAE e Amiberry lo mettono come il manuale.

**Opzione per opzione** (altezza sempre 256 righe, come hai deciso):

| | a (Raccomandata) | b | c | d |
|---|---|---|---|---|
| larghezza | 392 (376 + 16 neri) | 376 | 362 | 336 (oggi) |
| Capricorn One, riquadro / logo | interi | interi | tagliati di 11 / 3 | tagliati di 24 / 16 |
| State of the Art, cornice a sinistra | intera | intera | intera | tagliata di 8 |
| Workbench, blu a sinistra / destra | 36 / 20 | 36 / 20 | 21 / 20 | 8 / 8 |
| schermo normale sul televisore | al centro | 34 pixel a destra | al centro | al centro |
| menu F12 sul televisore | al centro | al centro (34 pixel a sinistra dello schermo normale) | al centro | al centro |
| larghezza sul televisore (di 1920) | 1654 (gli ultimi 68 neri) | 1586 | 1527 | 1418 |
| memoria per le cinque immagini | 8,0 MB | 7,7 MB | 7,4 MB | 6,9 MB (concessa oggi) |
| lavoro in più per la scheda | 0,8-0,9% | 0,7-0,8% | 0,5-0,6% | circa 0,1% (solo la copia) |

- In a, b e c la parte destra di State of the Art (il tratto delle lettere) resta tagliata finché non arriva R0580: è la macchina, non il quadro. In d, anche dopo R0580, se ne vedrebbero solo 3 punti su 11.
- In a i 16 punti neri a destra non sono inventati: il manuale dice che lì il segnale è spento, quindi su un Amiga sarebbero neri. Sul televisore si confondono con la banda nera laterale.
- **La memoria.** La scheda ne ha sempre concesso solo una parte di quella chiesta, e il limite è sulle righe, non sulla quantità. Finora l'ha concessa per immagini larghe al massimo 672 colonne (6,9 MB); più larghe non le abbiamo mai chieste. Lo dice la prima accensione. Se non la concede, l'immagine torna da sola al quadro di oggi e la riga di avvio lo scrive.

**Il rischio sul tempo (regola L), per tutte le scelte larghe.**
- Il lavoro in più lo fa il processore che fa girare anche la macchina.
- A novembre (R0563) un rallentamento dell'1,5% ha fatto fallire la regola L su Spooky Town. Qui siamo tra lo 0,5% e lo 0,9%.
- Oggi l'immagine di serie è in anticipo a 10 secondi dall'avvio. Il punto difficile, a 120 secondi a menu chiuso, su questa immagine non è mai stato misurato.
- Il PC non lo può dire: lo dice solo la seduta.
- Se la regola L fallisce, io non aggiusto niente da solo: la release torna a te con il numero.
- La strada sicura indietro è il quadro di oggi, con le colonne nuove a destra, che costano quasi niente. Le altre strade (passare a una scelta più stretta, alleggerire la copia) recuperano meno; te le elenco, con quanto recuperano, quando te le porto da ratificare.

**Perché raccomando a.** Nella domanda 1 hai scelto 362 punti, "centrato come oggi", che nel testo lungo arrivava a sinistra fin dove il manuale smette di spegnere il segnale. Con i numeri giusti, quelle due cose insieme sono la a, non più i 362.

In larghezza vedi tutta la zona che il manuale dice non spenta (la parte destra di State of the Art con R0580). Lo schermo normale e il menu restano dove sono oggi, uno sopra l'altro.

La a costa un po' più della b (circa 0,02 ms ogni 20 ms e 0,3 MB di memoria) solo per tenere il centro. Se preferisci spendere il meno possibile tra le scelte che mostrano tutto, la b mostra le stesse cose. La c costa meno, ma taglia di proposito una parte che il manuale dice non spenta. La d costa quasi niente e lascia i tagli di oggi.

## P — breve (come posta)

**Domanda:** "R0579: l'immagine per il Pico la rifacciamo adesso? Delle due immagini di serie è quella con il margine più sottile nell'ultima misura su Spooky Town: a 10 secondi dall'avvio era in anticipo di soli 2 microsecondi (l'immagine USB di circa 550). Una misura sola per immagine, ma basta a dire che la lettura dell'immagine USB non vale per quella Pico. Questa release fa lavorare di più il processore che disegna l'immagine, che è lo stesso che fa girare la macchina: il PC non può dire se l'immagine Pico tiene ancora il tempo, lo dice solo un avvio lungo. Nei documenti avevo previsto di consegnarla senza avviarla (non te l'avevo ancora chiesto): era sbagliato, la tua regola non lo copre."

- **"a: non la rifacciamo adesso (Recommended)"**
  - L'immagine Pico resta `kernel8-r0575-shipped`, con il quadro di oggi.
  - La rifacciamo e la proviamo una volta sola alla seduta di R0580, dove la macchina cambia comunque per tutte e due le immagini.
  - Costo: fino a R0580 col Pico vedi il quadro di oggi, e per una release le due immagini mostrano quadri diversi (lo scrivo nel registro).
  - Nessun avvio in più.
- **"b: la rifacciamo e la provi adesso"**
  - Un secondo avvio alla seduta di R0579: Spooky Town almeno due minuti e mezzo senza toccare niente, regola L come sull'immagine USB.
  - Costo: circa cinque minuti in più. Se la regola L fallisce sul Pico, la release torna a te anche se l'immagine USB passa.

## P — estesa

L'immagine Pico usa lo stesso codice del quadro dell'immagine USB, ma è un'immagine diversa (l'input arriva dal Pico, non dall'USB della scheda), e il suo tempo va misurato a parte.

A 10 secondi era in anticipo di soli 2 microsecondi, l'immagine USB di 528-584. A 35 e 40 secondi invece era un po' meglio la Pico. È una misura sola per immagine, che non dice quanto margine abbia la Pico col lavoro in più.
