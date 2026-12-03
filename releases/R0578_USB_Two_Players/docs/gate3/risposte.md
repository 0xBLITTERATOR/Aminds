# R0578 — Gate 3: le risposte di Francesco

## G3-Q (2026-12-03)

Domanda completa: `domanda_g3q.md`, controllata in `question_check_g3q.txt`.

**Domanda (come posta):** "R0578, passo d della seduta: il piano ratificato stacca il mouse durante il gioco (Xenon), ma q7/q8 chiedono del puntatore, che nel gioco di norma non si vede (lo deduco) e che, secondo il codice, staccando il mouse resta fermo invece di sparire. Risponderesti 'no' col codice giusto. Come correggo il passo d? (Cambiano solo piano, sezione 13 della specifica, foglio e lettore; codice e immagine restano quelli.)"

**Opzioni:**
- "c: tutti e due (Recommended)": "Stacchi e ricolleghi il mouse due volte: nel Workbench (puntatore fermo, poi segue la mano) e nel gioco (il Competition Pro muove e spara prima e dopo). Mezzo minuto in più, sempre un avvio; il lettore va riprovato sul PC con due stacchi."
- "a: resta nel gioco": "q7/q8 diventano 'il Competition Pro muove e spara ancora' senza mouse e dopo il ricollegamento. Costo: nessuno controlla sulla scheda che il mouse ricollegato muova davvero il puntatore."
- "b: nel Workbench": "q7 'il puntatore resta fermo', q8 'segue di nuovo la mano'. Costo: sulla scheda nessuno controlla che staccando il mouse il joystick non resti premuto; il lettore va riprovato sul PC col nuovo ordine."

**Risposta:** "c: tutti e due (Recommended)"

**Conseguenza:** la revisione 5 del piano della seduta e della sezione 13 della specifica (il passo d in due parti, nel Workbench e nel gioco), il foglio di esecuzione e il lettore `read_s5.py` con una prova nuova sul PC; il codice e l'immagine `kernel8-r0578-f` non cambiano. La revisione torna a lui per la ratifica, come diceva la domanda.
