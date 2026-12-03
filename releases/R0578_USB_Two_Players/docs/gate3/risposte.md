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

## Ratifica della revisione 5 (2026-12-04)

Domanda completa: `domanda_ratifica_r5.md`, controllata in `question_check_ratifica_r5.txt`.

**Domanda (come posta):** "R0578: ratifichi la revisione 5 del piano della seduta e della sezione 13 della specifica? È la tua risposta c messa per iscritto: il mouse si stacca e si riattacca due volte nello stesso avvio. Prima nel Workbench (d1: il puntatore resta fermo, poi segue di nuovo la mano; che resti fermo lo dice il codice, sulla scheda lo vedi tu per la prima volta). Poi nel gioco (d2: il Competition Pro muove e spara senza mouse e dopo, e quando lo lasci nessuna direzione resta premuta). Le domande diventano dodici: q7 e q8 riscritte per il Workbench, q11 e q12 nuove per il gioco (q11 chiede insieme due cose: muove e spara, e le direzioni rilasciate). Il codice di Aminds e l'immagine kernel8-r0578-f non cambiano. Rifacendo il lettore del log ho trovato e corretto un mio errore nel lettore di prima: avrebbe dato FAIL anche su un log buono, quando stacchi il joystick (passo e). Le sue prove sul PC non lo vedevano perché i log di prova avevano lo stesso errore. La verifica completa sul PC è passata (0 FAIL), e il lettore dà il verdetto giusto in tutte le 61 prove sul PC: 49 guasti previsti, 6 log buoni che devono passare, 6 controlli delle domande e del formato."

**Opzioni:**
- "a: ratifico (Recommended)": "Ti mando subito il foglio della seduta: un avvio, circa undici minuti (uno in più di prima), con il Competition Pro, il mouse e il ricevitore."
- "b: ratifico, ma cambia": "Dimmi cosa (un passo, una domanda): la revisione torna al PC prima della seduta."
- "c: non ora": "Nessuna seduta; R0578 resta ferma con l'immagine pronta."

**Risposta:** "a: ratifico (Recommended)"

**Cosa è ratificato:** la revisione 5 di `docs/gate1/sitting_plan.txt` e della sezione 13 di `specs/usb_two_players.txt`. **Prossimo passo:** la seduta S5 (Gate 4), sua soltanto.
