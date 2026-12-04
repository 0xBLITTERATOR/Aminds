# R0578 — Gate 3: la domanda G3-Q per Francesco

Versione finale del 2026-12-03. Corregge la bozza `domanda_g3q.txt` con il controllo
indipendente `question_check_g3q.txt` (14 TRUE, 2 FALSE, 1 UNSUPPORTED): applicate tutte e otto le
correzioni (36.293 PASS; il puntatore nel gioco dedotto, non visto; il comportamento allo stacco detto
dal codice e non dalla scheda; il piano e la specifica, non solo il foglio; i costi di a e b
completati; l'opzione c aggiunta). L'opzione raccomandata è la c, scelta dal coordinatore dopo il controllo.

---

**Contesto.** Il PC ha finito il Gate 3:
- la verifica completa è passata (36.293 PASS, 0 FAIL);
- l'immagine con l'opzione dei due giocatori spenta è identica byte per byte a `kernel8-r0577-shipped`;
- l'immagine della seduta, `kernel8-r0578-f`, è pronta.

Prima della seduta c'è un errore nel piano e nella specifica che hai ratificato (la sezione 13). L'errore è mio.

Il passo d stacca il mouse **durante il gioco** (dopo il passo c, XENON.ADF). Le domande q7 e q8 chiedono:
- q7 "senza mouse il joystick funziona ancora e il puntatore è sparito";
- q8 "ricollegando il mouse il puntatore torna".

Nel gioco il Workbench non gira (lo hai fatto ripartire dal dischetto del gioco), quindi di norma il puntatore non si vede: il gioco disegna il suo schermo. Non l'ho visto, lo deduco.

Anche nel Workbench, staccare il mouse non fa sparire il puntatore. Aminds smette di muovere i numeri che l'Amiga legge per sapere quanto si è mosso il mouse, e lascia andare i suoi tasti. Il puntatore non lo tocca, e resta fermo dov'era. Questo lo dice il codice; sulla scheda non è ancora stato visto.

Quindi a q7 e q8 risponderesti "no" anche con il codice giusto, e il lettore lo conterebbe come FAIL.

**Domanda G3-Q. Come correggo il passo d?**

- **a: resta nel gioco, cambio le parole.**
  - q7 diventa "senza mouse il Competition Pro muove e spara ancora".
  - q8 diventa "ricollegato il mouse, il Competition Pro muove e spara ancora".
  - Che il mouse sia tornato lo decide il log: il mouse riconosciuto di nuovo, e una riga che dice che il mouse c'è.
  - Costo: dopo il ricollegamento nessuno controlla sulla scheda che il mouse muova davvero il puntatore. Non lo fai tu, perché sei nel gioco. Non lo fa il lettore, che vede che il mouse c'è, non che si muove.
- **b: il passo d va nel Workbench, tra b e c.**
  - q7 diventa "senza mouse il puntatore resta fermo".
  - q8 diventa "ricollegato il mouse, il puntatore segue di nuovo la mano".
  - Costo: sulla scheda non vedi il joystick senza mouse; lo prova solo il PC. Così nessuna tua risposta controlla che, staccando il mouse, una direzione del joystick non resti premuta, e il log questo non lo vede.
  - In più il lettore deve dimostrare, con una prova nuova sul PC, che accetta il nuovo ordine dei passi.
- **c: tutti e due (Recommended).**
  - Stacchi e ricolleghi il mouse due volte.
  - Nel Workbench, tra b e c: il puntatore resta fermo, poi segue di nuovo la mano.
  - Nel gioco, dopo c: il Competition Pro muove e spara ancora, prima e dopo il ricollegamento.
  - Costo: un passo in più, mezzo minuto, sempre in un solo avvio. Il lettore deve dimostrare, con una prova nuova sul PC, che accetta due stacchi del mouse.
  - La raccomando perché tiene le due cose che a e b perdono: il mouse che torna a muovere il puntatore, e il joystick che non resta premuto.

In tutti e tre i casi cambiano solo le carte:
- il piano e la sezione 13 della specifica, con una revisione che ratifichi tu;
- il foglio di esecuzione;
- le parole delle domande nel lettore.

Il codice e l'immagine restano quelli.
