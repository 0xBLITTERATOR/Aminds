# R0574 Gate 0: his answers (2026-11-26)

The questions went to him as corrected by the question check (`question_check_gate0.txt`). The coordinator then shortened them to fit the question dialog. One change to note: "4 volte con la richiesta, 4 senza" became "4 volte su 4". Both mean the same thing, an association seen 4 times out of 4 enumerations with the request and never in the 4 without, and the question states plainly that it is not a proven cause. Each question and its options are recorded below exactly as they were put.

## D1

The question: "R0574, D1: il joystick Competition Pro ha due identità (0079:181C e 0738:2217). In S2b, quando il Pi gli chiede il descrittore (la scheda che dice come leggere i suoi tasti), esce dal bus e torna da solo come 0738:2217: funziona, ma l'Amiga non sa leggerlo, perché di quel descrittore abbiamo solo la lunghezza. Senza la richiesta (il riattacco) è rimasto 0079:181C per 355 secondi, il nome che usa oggi il Pico con il descrittore già nel progetto. Che sia la richiesta a farlo cambiare è una coincidenza osservata (4 volte su 4), non una causa provata. Come lo trattiamo?"

- "a: mai la richiesta (Recommended)": "Il Pi non chiede mai il descrittore a quel joystick, nemmeno al primo avvio: resta 0079:181C con il descrittore salvato, come fa oggi il Pico (C-PAD3, e la tua Q6 a: \"...lo Speedlink Competition Pro con il suo descrittore salvato\"). Cambia una regola ratificata (ADR-0090 A2.1 regola 2) con un dispositivo nominato; gli altri joystick come oggi, più i byte del descrittore scritti nel log. Prezzo: un clone con lo stesso codice ma un altro descrittore sarebbe letto male; il primo avvio a freddo si prova nella seduta."
- "b: regola com'è": "Al primo avvio il joystick esce e torna come 0738:2217, che l'Amiga non sa ancora leggere. Serve almeno una seduta in più per stampare il suo descrittore, poi la mappatura; intanto un riattacco lo riporta a 0079:181C, che funziona."

His answer: **"a: mai la richiesta (Recommended)"**.

## D2

The question: "R0574, D2: mouse e joystick insieme in R0574 o in due release? Con la tua D1 di P4 restavano a P5, con una sola seduta per loro (una visita, due avvii)."

- "a: una release (Recommended)": "R0574 porta mouse e joystick insieme, una seduta. Ha senso se D1 è a: allora la questione del joystick è risolta e non può fermare il mouse, e i due condividono la maggior parte del codice nuovo. Prezzo: se il joystick fallisce alla seduta, anche il mouse aspetta la correzione."
- "b: due release": "R0574 il mouse, R0575 il joystick, ognuna con la sua seduta: un'altra release e un'altra seduta. È la scelta più vicina se D1 è b."

His answer: **"a: una release (Recommended)"**.

## What follows

- **D1 a.** ADR-0090 A2.1 rule 2 gains a named device. The Pi never asks 0079:181C for its report descriptor, not even at the first boot, and uses the stored 123-byte descriptor. Other joysticks are read as today, and their descriptor bytes are also logged. This is a second, small change to ratified text. The sitting proves the cold first boot.
- **D2 a.** R0574 carries mouse and joystick together, with one sitting.
- **Next:** Gate 1, the specification. Gates 1-2 run in parallel. Gate 3 is cut from `main` after R0573's freeze-merge.
