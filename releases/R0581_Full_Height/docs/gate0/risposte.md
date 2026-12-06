# R0581 — Gate 0: le risposte di Francesco (2026-12-05, parola per parola)

Domande complete in `domanda.md`, controllate in `question_check_gate0.txt`. Le ho poste in forma condensata con AskUserQuestion; qui sotto le risposte come le ha date.

- **Domanda 0 (283 o 284):** "a: 284, tutto quello che manda (Recommended)"
- **Domanda 1 (posizione):** "a: centrate, come in larghezza (Recommended)"
- **Domanda 2 (avvio di prova):** "a: si', prima un avvio di prova (Recommended)"
- **Domanda 3 (se la scheda dà solo 4 immagini):** "a: resta 256 righe, la domanda torna a me (Recommended)"

## Conseguenze
- **Il quadro:** le righe da 29 a 312 (284), più 2 righe nere in fondo, per 572 righe di quadro. Lo schermo normale resta centrato. Il numero del menu F12 passa da 120 a 150: va ratificato.
- **Prima di Gate 1 e Gate 2 c'è un avvio di prova** con un'immagine che chiede la memoria e scrive quanta ne ha avuta. Se dà 4 immagini, nella stessa seduta si fa un secondo avvio con `max_framebuffer_height` nel config.txt.
- **Se la scheda concede solo 4 immagini:** il quadro resta a 256 righe e la domanda torna a lui.

## La domanda sulla riga del config.txt (2026-12-06), dopo l'avvio di prova
Domanda completa in `domanda_config.md`, controllata in `question_check_config.txt`. Lettura della prova: `reading_probe.txt` (A: 4 immagini, limite 2.560 righe; B: 5 immagini, limite 3.000).

- **Risposta:** "a: si', metti la riga (Recommended)"
- **Conseguenza:** `max_framebuffer_height=1500` entra in `src/hal/rpi4/config.txt`, e quindi in tutte le immagini nuove. Le cartelle di rientro tengono il loro config.txt. La regola va in una riga del registro.

## La seduta Pico e l'immagine per il Pico (2026-12-06)
- **Le sue parole, mentre il Gate 1 era in corso:** "OK annulliamo la seduta PIco"
- **La domanda posta** (AskUserQuestion): "R0581 senza la seduta Pico: cosa faccio dell'immagine per il Pico?"
  - a: "resta kernel8-r0580-p-shipped (Recommended)"
  - b: "rifaccio anche la P, senza provarla"
  - c: "non mi serve piu' il Pico". Il testo dell'opzione: "Da ora in poi niente immagini P nelle release; kernel8-r0580-p-shipped resta l'ultima per il Pico."
- **Risposta:** "c: non mi serve piu' il Pico"
- **Conseguenza:** R0581 non costruisce, non consegna e non legge alla seduta nessuna immagine P. `kernel8-r0580-p-shipped` resta l'ultima immagine per il Pico.
