# R0578 — Gate 3: la domanda di ratifica della revisione 5

Versione finale del 2026-12-03. Corregge la bozza `domanda_ratifica_r5.txt` con il controllo
indipendente `question_check_ratifica_r5.txt` (16 TRUE, 1 FALSE, 1 UNSUPPORTED). Sono applicate le
correzioni 1-6: i 61 casi divisi in guasti, log buoni e controlli; il difetto del lettore, non del piano;
il minuto in più; il puntatore fermo visto per la prima volta; il rilascio delle direzioni in q11.
La correzione 7 va nel foglio della seduta, accanto a q11: "se rispondi no, dimmi quale delle due parti
non va".

---

**Domanda (come posta):** "R0578: ratifichi la revisione 5 del piano della seduta e della sezione 13 della specifica? È la tua risposta c messa per iscritto: il mouse si stacca e si riattacca due volte nello stesso avvio. Prima nel Workbench (d1: il puntatore resta fermo, poi segue di nuovo la mano; che resti fermo lo dice il codice, sulla scheda lo vedi tu per la prima volta). Poi nel gioco (d2: il Competition Pro muove e spara senza mouse e dopo, e quando lo lasci nessuna direzione resta premuta). Le domande diventano dodici: q7 e q8 riscritte per il Workbench, q11 e q12 nuove per il gioco (q11 chiede insieme due cose: muove e spara, e le direzioni rilasciate). Il codice di Aminds e l'immagine kernel8-r0578-f non cambiano. Rifacendo il lettore del log ho trovato e corretto un mio errore nel lettore di prima: avrebbe dato FAIL anche su un log buono, quando stacchi il joystick (passo e). Le sue prove sul PC non lo vedevano perché i log di prova avevano lo stesso errore. La verifica completa sul PC è passata (0 FAIL), e il lettore dà il verdetto giusto in tutte le 61 prove sul PC: 49 guasti previsti, 6 log buoni che devono passare, 6 controlli delle domande e del formato."

**Opzioni:**
- "a: ratifico (Recommended)": "Ti mando subito il foglio della seduta: un avvio, circa undici minuti (uno in più di prima), con il Competition Pro, il mouse e il ricevitore."
- "b: ratifico, ma cambia qualcosa": "Dimmi cosa (un passo, una domanda): la revisione torna al PC prima della seduta."
- "c: non ora": "Nessuna seduta; R0578 resta ferma con l'immagine pronta."
