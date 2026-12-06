# R0581 — la domanda sulla riga del config.txt (versione finale, 2026-12-06)

Questa versione corregge `domanda_config.txt` dopo il controllo `question_check_config.txt` (22 affermazioni: nessuna falsa, 4 imprecise, 1 senza fonte).

**Correzioni applicate:**
- **I MB in più:** "circa 1,4 MB" è il massimo. Se si chiedono 5 immagini invece di 6, sono 0,94 MB.
- **Il limite di 2.560 righe** è un tetto: richieste più piccole vengono concesse per intero.
- **Opzione b:** riportate le sue parole della 3 a. Ho tolto "R0581 si ferma", che era una mia deduzione.
- **Opzione c:** circa 3 quadri su 8 saltati, non "alcuni".

**Omissioni aggiunte:**
- La regola viene da un forum del 2017 e l'abbiamo vista su questo solo firmware: un aggiornamento potrebbe cambiarla. Va una riga nel registro.
- La prova ha letto solo la memoria. Come appare sul televisore lo dice la seduta vera.
- Un'immagine nuova con un config.txt vecchio avrebbe 4 immagini. Cosa fa in quel caso lo decide il Gate 1, secondo la sua 3 a.

---

## Contesto

| avvio | config.txt | memoria concessa | immagini per il quadro di 284 righe |
|---|---|---|---|
| A | di sempre | al massimo 2.560 righe | 4 |
| B | con `max_framebuffer_height=1500` | al massimo 3.000 righe | 5, tutte utilizzabili |

La sua risposta 3 a era: "resta 256 righe, la domanda torna a me". Senza la riga le immagini sono 4, con la riga sono 5.

## Domanda

"R0581: senza una riga in più nel config.txt la scheda dà 4 immagini per il quadro di 284 righe. Con `max_framebuffer_height=1500` ne dà 5. Mettiamo la riga nel config.txt di serie?"

- **"a: sì, metti la riga (Recommended)":**
  - La riga entra nel config.txt del progetto, quindi in tutte le immagini nuove, USB e Pico.
  - Le cartelle di rientro tengono il loro config.txt di oggi, senza la riga.
  - Costa al massimo circa 1,4 MB di memoria della scheda grafica.
  - La regola viene da un forum ed è vista su questo firmware: la scrivo nel registro.
  - Che le 5 immagini si vedano e girino bene lo dirà la seduta vera, con Spooky Town fino a t=365 su tutte e due le immagini.
- **"b: no, resta 256 righe":**
  - Come la tua 3 a: nessuna riga nuova e il quadro di oggi.
  - R0581 non porta niente di visibile.
- **"c: 284 righe con 4 immagini, senza la riga":**
  - Niente strappi.
  - Il nostro modello dice circa 3 quadri saltati su 8, cioè scatti.
  - Cambia la regola ratificata il 15 ottobre ("5 immagini, o 6").
