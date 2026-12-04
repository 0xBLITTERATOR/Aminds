# R0578 — Gate 2: la risposta di Francesco (2026-12-03)

La domanda è la Parte B di `ratification_notes.txt`. Il testo che gli è stato posto
applica le correzioni del controllo `question_check_ratification.txt` (FAIL 3: la
citazione della D4 b) e la nota di forma ("più cose da ricordare"). La domanda gli
è stata posta con AskUserQuestion, header "Terzo pad".

**Testo posto:**
"R0578: tre joystick collegati, niente mouse. Il primo è il giocatore 1, il secondo il giocatore 2, il terzo non fa nulla (la tua D4 b, "non fanno nulla", alla domanda "e dal terzo joystick in poi?"). Ora stacchi il joystick del giocatore 1 o del giocatore 2. Il terzo, che cosa fa? Le tue risposte non coprono questo caso."

**Opzioni:**
- "a: prende subito il posto (Recommended)": "Vale una regola sola: l'ordine in cui li hai collegati. Il terzo diventa subito il giocatore 2 (o sale al posto libero). Costo: un joystick che non faceva nulla comincia a comandare un giocatore quando ne stacchi un altro."
- "b: resta fermo finché non lo ricolleghi": "Il terzo resta senza effetto anche se si libera un posto; per usarlo va staccato e ricollegato. Costo: più cose da ricordare e una regola nuova; la specifica torna indietro prima del codice."

**Risposta:** "a: prende subito il posto (Recommended)"

**Effetto:** le righe 6 e 8 della revisione 2 restano come sono, perché già adottavano a. Non serve una revisione per questo punto. Il revisore del round 2 conferma che con a la specifica è completa (`round2_review.txt`, finding 8).

---

# La ratifica (2026-12-03)

La domanda è stata posta con AskUserQuestion, header "Ratifica". Il testo posto:

"R0578 (due giocatori): ratifichi la specifica (revisione 4), i sei emendamenti agli ADR e le scelte N1-N8? Le tue risposte sono rispettate; l'ultima delle tre letture indipendenti non ha trovato blocchi. Conseguenze per te: staccare e riattaccare il joystick del giocatore 1 scambia i due giocatori; senza mouse il secondo joystick sta sulla porta del mouse (il Workbench la legge come mouse); all'accensione l'ordine lo fa l'hub; la scheda prova solo il giocatore 1 e il mouse; col Pico si gioca ancora in uno. Tutte le altre immagini, compresa quella del Pico, restano identiche byte per byte. Dettagli: releases/R0578_USB_Two_Players/docs/gate2/domanda_ratifica.md."

**Opzioni:**
- "a: ratifico (Recommended)": "Poi scrivo il codice (Gate 3, Opus); la seduta è un solo avvio col joystick che hai; il giocatore 2 si prova sul PC."
- "b: ratifico, ma cambia qualcosa": "Dimmi cosa (una conseguenza, per esempio 'ognuno tiene la sua porta', o una delle scelte N1-N8): la specifica torna a una revisione e a una rilettura prima del codice."
- "c: non ora": "Niente codice e niente scheda; la release resta ferma con la specifica alla revisione 4."

**Risposta:** "a: ratifico (Recommended)"

**Cosa è ratificato:**
- la specifica `specs/usb_two_players.txt`, revisione 4;
- ADR-0034 A3, ADR-0093 A3, ADR-0090 A7, ADR-0068 A3, ADR-0086 A7 e ADR-0069 A2 (draft 4 in `docs/gate1/`);
- le scelte N1-N8.

**Prossimo passo:** il Gate 3, su Opus.
