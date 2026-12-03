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
