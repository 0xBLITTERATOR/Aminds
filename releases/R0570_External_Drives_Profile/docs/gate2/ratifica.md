R0570 - Foglio di ratifica (2026-11-24)

Che cosa ti chiedo: (1) di ratificare ADR-0091, revisione 3; (2) di confermare la tua risposta a D-PBON, ora che le sue conseguenze sono scritte per intero. Più sotto, i punti ancora aperti.

Stato: la revisione cieca del Gate 2 ha bloccato due volte (tentativo 1: docs/gate2/blind_review_1.md; tentativo 2, ristretto: docs/gate2/blind_review_2.md). Ogni rilievo è stato applicato (docs/gate2/response_1.md, docs/gate2/response_2.md). Il secondo revisore ha scritto che dopo queste correzioni "a mechanical check of the changed lines should then suffice".

======================================================================
1. ADR-0091 - i drive esterni DF1-DF3 come profili di macchina (docs/adr_0091_draft.txt, revisione 3)
======================================================================
Che cosa decide, in breve:
- DF1-DF3 entrano nella macchina nuova come profili di macchina. Il Frozen Reference non cambia. L'Oracolo resta sul profilo con il solo DF0, a epsilon = 0. Per DF1-DF3 valgono i test sul PC contro l'AHRM, Kickstart sul modello, il determinismo e la board uguale al PC; non si dichiarano corretti contro il Reference (la tua G1 a).
- Quattro profili PAL: DF0 da solo, +DF1, +DF1-DF2, +DF1-DF3 (M3 a).
- Tutto dietro un'opzione di build spenta per default (M1 b). Fino a P3 le immagini di default restano identiche byte per byte, provate con il metodo differenziale di R0566/R0567.
- Stesso codice per i quattro drive. Ogni drive ha la sua linea di selezione. Un drive esterno risponde all'identificazione Amiga standard: questa è una lettura dell'AHRM, non una frase. Le linee di stato sono l'AND dei drive selezionati, una deduzione.
- Con due drive selezionati insieme vale una convenzione dichiarata: legge il drive di numero più basso, e un contatore registra i casi (M4 a).
- Correzioni e note ad altri ADR, che con questa ratifica approvi:
  - ADR-0020 A1 (il profilo porta il numero di drive);
  - ADR-0055 A2 (la configurazione; SRC-DK1 risolto a favore di node0111);
  - ADR-0061 A3 (i pin, la composizione delle linee di stato, E-DT1 e CONV-DT1);
  - una correzione di ADR-0069 (l'hash);
  - note a ADR-0022, ADR-0063, ADR-0015, ADR-0080 e ADR-0068.

  a) ratifico ADR-0091 (revisione 3)
  b) ratifico con correzioni (indicale)
  c) non ratifico ora (dimmi che cosa manca)

======================================================================
2. D-PBON - conferma, nella forma completa
======================================================================
La domanda che ti ho mostrato (docs/gate2/risposte.md, parola per parola) aveva due difetti:
- era troppo larga: "nessuno accende PBON ... Kickstart all'avvio non scrive mai quel registro" vale in quelle prove, cioè solo DF0, senza input e solo per i campi provati;
- non diceva che cosa cambia rispetto all'hardware.
Per questo te la ripropongo.

Il caso. Con DF3 collegato, sull'Amiga vero il timer A della CIA-B, con PBON acceso, può muovere da solo la linea che seleziona DF3 (PB6 = SEL3*), senza che il programma scriva niente (AHRM node0135, node0146).

Che cosa ho misurato. Ho fatto girare la macchina nuova sul PC, da accensione, con Kickstart 1.3: Workbench 1.3 (6.000 field), State of the Art (12.800), Capricorn One (12.000) ed Eon A (6.000). In queste prove, con solo DF0 e senza input, nessuna scrittura accende PBON, su nessuna delle due CIA. Nella prova del Workbench, Kickstart non scrive mai il registro CRA della CIA-B.
Limiti:
- non è una prova per tutto il ROM;
- con DF1-DF3 collegati, i percorsi di trackdisk per quei drive non sono stati eseguiti;
- i giochi di R0565 non sono stati provati. Due di loro, Double Dragon e Shinobi, accendono PBON, ma sulla CIA-A, cioè la porta parallela.

b) Convenzione dichiarata, con un contatore come allarme (la tua risposta di oggi).
   Un fronte della linea di DF3 fatto dal solo timer non è un evento del drive. DF3, ogni volta che lavora, legge la sua linea dal vivo: se è selezionato legge e scrive; se non lo è, chiude la scrittura in corso.
   Le conseguenze rispetto all'hardware:
   (1) il motore di DF3 si accende o si spegne in ritardo, alla scrittura successiva del programma sulle linee dei drive, e con il valore del motore di quel momento; oppure non cambia affatto, se il timer rialza la linea prima di quella scrittura;
   (2) se il timer deseleziona DF3 durante una scrittura, la scrittura si chiude al confine di parola successivo di DF3 (al massimo 111 cicli colore dopo), invece che subito.
   Non resta nessun buco dentro una scrittura. Un programma che non accende PBON sulla CIA-B con DF3 collegato non vede nessuna differenza.
   Un contatore, mostrato a fine prova dall'esportatore e nell'hash, registra ogni accensione di PBON sulla CIA-B con DF3 collegato. Se un giorno non è zero, scatta la riga di registro R-XD-PBON e si riprende (a), che resta progettata (spec, Annex A).
   Perché: costo zero nel ciclo più caldo della macchina, dove Spooky Town ha 2.615 µs di margine e piccoli cambi l'hanno già spostato (R0559, R0563, R0565); meno codice; nessun legame con R0561.
   Costo:
   - è una convenzione, non l'hardware: le conseguenze (1) e (2) qui sopra;
   - una lettura delle linee per ogni parola di DF3 mentre DF3 gira (una ogni 112 cicli colore).

a) Modellarlo: la sorveglianza di PB6.
   Le scritture sui registri del timer diventano eventi del drive. Con PBON acceso e DF3 collegato, la macchina controlla la linea ogni 5 cicli colore, e ogni fronte del timer accende o spegne il motore di DF3 come sull'hardware.
   Perché: fedele all'hardware per qualunque programma.
   Costo:
   - zero cicli in più senza DF3, o con PBON spento; un controllo ogni 5 cicli colore quando è acceso;
   - più codice, più test, un controllo di struttura esteso;
   - un obbligo con R0561 (la CIA "pigra", in attesa): quella che arriva seconda deve rendere esatta la lettura.

Raccomandazione: b) (Recommended). Perché: nelle quattro prove nessun programma accende PBON sulla CIA-B; (b) non tocca il ciclo caldo; le sue due conseguenze riguardano solo un programma che lo facesse, e il contatore lo renderebbe visibile.

  b) confermo la convenzione dichiarata, con le sue conseguenze (Recommended)
  a) cambio: modellarlo (sorveglianza di PB6)

======================================================================
3. Punti ancora aperti
======================================================================
- Il controllo meccanico delle righe cambiate, che il secondo revisore indica come sufficiente: si fa prima della tua ratifica. Se trova qualcosa, ti riporto il foglio corretto.
- Nient'altro è aperto per R0570. Le domande B1-B2 (dove sta la configurazione sulla scheda; un dischetto all'accensione per drive) sono di P2. Le domande I1-I5 (tasti, ritmo del lampeggio, legenda, "not connected", scambi) sono di P3. Te le porrò ai loro Gate 0.
- Per informazione: il Gate 4 di R0570 gira su Sonnet. La regola 13 del protocollo nomina Opus per i Gate 2 e 3; il modello è una decisione della sessione, non tua.
