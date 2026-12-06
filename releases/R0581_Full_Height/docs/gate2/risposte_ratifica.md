# R0581 — la ratifica: la sua risposta (2026-12-06, parola per parola)

Domanda posta con AskUserQuestion, nella versione breve di `domanda_ratifica.md`, che è la revisione 3 della specifica. La domanda è stata controllata in `question_check_ratifica.txt` e nel secondo giro del Gate 2.

- **Risposta:** "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"

L'opzione scelta diceva: "Ratifico i punti 1-10. Se la regola L fallisce autorizzo SUBITO un alleggerimento del disegno del core 0 dentro R0581, senza cambiare nessun punto dell'immagine (resa non misurata; istruzioni evolute arm64 si'; acceleratore grafico, pulizia sul core 2 e seconda copia NO: decido io a parte); una seconda seduta lo legge. La ricetta Pico si continua a compilare (nessuna immagine)."

## Conseguenze
- **RATIFICATI il 2026-12-06:**
  - la specifica `specs/full_height.txt`, revisione 3;
  - l'emendamento A6 di ADR-0058, punti 1-10, compreso il numero del menu `AM_FB_PANEL_TOP` 150 sul quadro alto;
  - la modifica della riga di pulizia di ADR-0052 e ADR-0084 D4.7;
  - il piano della seduta, revisione 3.
- **Q-1 (b):** se la regola L fallisce alla seduta, è autorizzato in anticipo un giro di alleggerimento del disegno del core 0 dentro R0581.
  - Condizione: nessun punto dell'immagine cambia.
  - Ammesse: le istruzioni evolute arm64.
  - Escluse: l'acceleratore grafico, R-CLEAN-CORE2 e la seconda copia. Per queste torno da lui.
  - Una seconda seduta legge il risultato.
- **Q-2:** la ricetta `-DAMINDS_USB_HOST=OFF` continua a essere compilata. Nessuna immagine P viene costruita.
