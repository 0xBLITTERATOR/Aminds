# R0579 — Gate 2: le risposte di Francesco (2026-12-04)

Domande complete: `domanda_d1bis.md`, controllate in `question_check_d1bis.txt`. Il testo esatto delle domande poste
(la forma breve) è in `domanda_d1bis.md`, sezioni "D1' — breve" e "P — breve". Le descrizioni delle opzioni con
AskUserQuestion erano condensate da quelle.

## D1' (Larghezza)
**Opzioni poste:** "a: zona del manuale, centrata (Recommended)" / "b: zona del manuale, senza nero" / "c: 362 punti, come prima" / "d: come oggi"
**Risposta:** "a: zona del manuale, centrata (Recommended)"
**Conseguenza:** W-a: 392 lores (93..485), 784 colonne, centrato sullo schermo normale; i 16 lores a destra di 469 neri; 256 righe.
La risposta "a: 362 punti (Recommended)" della domanda 1 del Gate 0 è sostituita da questa.

## P (Pico)
**Opzioni poste:** "a: non adesso (Recommended)" / "b: la rifacciamo adesso"
**Risposta:** "a: non adesso (Recommended)"
**Conseguenza:** nessuna immagine RP2040 nuova in R0579; resta kernel8-r0575-shipped. La si rifà e la si prova (regola L su Spooky Town) alla seduta di R0580. Registro: R-PA-PICO-LAG.

## Ratifica (2026-12-04)
Domanda completa: `domanda_ratifica.md`, controllata in `question_check_ratifica.txt`.
**Domanda (come posta):** "R0579: ratifichi il quadro più largo (392 punti, centrato, 256 righe) con le otto scelte (fine riga dalla riga dopo, ripiego al quadro di oggi, promemoria, correzione dei documenti, un solo avvio, il rischio sul tempo, il Pico rimandato a R0580)? Il rischio vero è il tempo di Spooky Town verso i 120 secondi (regola L: la macchina non può restare indietro più di 5 ms): se fallisce, prima ti propongo un avvio dell'immagine di oggi per capire di chi è la colpa, poi scegli tu il rimedio. Macchina e Frozen Reference restano identiche. Testo completo: releases/R0579_Visible_Area/docs/gate2/domanda_ratifica.md."
**Opzioni:** "a: ratifico (Recommended)" — "Scrivo le prove e il codice; la seduta è un solo avvio di circa 15 minuti; ogni fallimento torna a te, non aggiusto niente da solo." / "b: ratifico, ma cambia" — "Dimmi cosa: una delle otto scelte, una conseguenza, o la misura dell'immagine di oggi nella seduta di R0578. La specifica torna a revisione e rilettura prima del codice." / "c: non ora" — "Niente prove e niente codice; la release resta ferma prima del codice, con la specifica com'è oggi."
**Risposta:** "a: ratifico (Recommended)"
**Cosa è ratificato:** la specifica `specs/visible_area.txt` revisione 4, l'emendamento ADR-0058 A5 (`docs/gate1/adr_0058_a5.txt`) e gli otto punti di `docs/gate1/open_questions.txt`. Punto 4: R-PA-VERT resta aperto (la raccomandazione; non ha chiesto di chiuderlo). Il misurare la base nella seduta di R0578 non è scelto.
**Prossimo passo:** Gate 3 su Opus; l'immagine della seduta si costruisce dopo il congelamento di R0578 (integrazione in serie).
