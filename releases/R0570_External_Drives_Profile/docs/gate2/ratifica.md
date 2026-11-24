R0570 - Foglio di ratifica (2026-11-24)

Ti chiedo due cose: ratificare ADR-0091 e confermare D-PBON con le sue conseguenze scritte per intero.

Stato: la revisione cieca ha bloccato due volte; ogni rilievo è stato applicato (docs/gate2/response_1.md, response_2.md, response_3.txt). Il controllo meccanico della revisione 3 è PASS WITH CONDITIONS, e le sue condizioni sono applicate (docs/gate2/mechanical_check_3.md).

======================================================================
1. ADR-0091: i drive esterni DF1-DF3 come profili di macchina (docs/adr_0091_draft.txt)
======================================================================
Che cosa approvi:
- DF1-DF3 entrano come profili di macchina. Il Reference non cambia e l'Oracolo resta sul solo DF0. Per DF1-DF3 valgono i test sul PC contro l'AHRM, il determinismo e la board uguale al PC (la tua G1 a).
- Quattro profili PAL (M3 a), tutto dietro un'opzione spenta per default (M1 b). Le immagini di default restano identiche byte per byte fino a P3.
- Sulla board l'opzione è un blocco in src/hal/rpi4/CMakeLists.txt, con la definizione su ogni file dell'immagine.
- Con due drive selezionati insieme, una convenzione dichiarata (M4 a).
- L'obbligo con R0561 (la CIA "pigra", in attesa): chi arriva secondo porta i nuovi pin PB4-PB6 nella sua lettura esatta della CIA-B e ne misura il costo.
- Le correzioni e le note agli ADR 0020, 0055, 0061, 0069, 0022, 0063, 0015, 0080, 0068.

Domanda 1. Ratifichi ADR-0091?
  a) sì, ratifico
  b) ratifico con correzioni (indicale)
  c) non ora (dimmi che cosa manca)

======================================================================
2. D-PBON: conferma
======================================================================
Te la ripropongo perché la domanda di prima (docs/gate2/risposte.md) aveva tre difetti:
- era troppo larga;
- non diceva le conseguenze;
- metteva l'obbligo con R0561 solo su (a).

Il caso. Con DF3 collegato, sull'Amiga vero il timer A della CIA-B, con PBON acceso, può muovere da solo la linea che seleziona DF3, senza scritture del programma.

Che cosa ho misurato. Workbench 1.3, State of the Art, Capricorn One ed Eon A, sul PC, da accensione: nessuna scrittura accende PBON, su nessuna delle due CIA. Vale per queste prove: solo DF0, senza input, non per tutto il ROM.

b) Convenzione dichiarata, con un contatore come allarme.
   Il fronte fatto dal solo timer non è un evento. DF3 legge la sua linea dal vivo quando lavora: se è deselezionato, chiude la scrittura in corso.
   Conseguenze rispetto all'hardware:
   (1) il motore di DF3 cambia solo alla scrittura successiva del programma sulle linee dei drive, e solo se in quel momento la linea è bassa mentre all'evento precedente era alta; altrimenti il cambio si perde. In particolare si perde se prima arriva un RESET, o se il timer aveva già rialzato e poi riabbassato la linea;
   (2) una deselezione del timer durante una scrittura la chiude al confine di parola successivo di DF3 (al massimo 111 cicli colore dopo).
   Un contatore (nell'hash, e a fine prova sul PC; sulla board in P3) registra ogni PBON acceso sulla CIA-B con DF3 collegato. Se un giorno non è zero, scatta R-XD-PBON e si riprende (a).
   Costo:
   - è una convenzione, non l'hardware: le conseguenze (1) e (2);
   - nessun costo nel ciclo più caldo della macchina;
   - una lettura delle linee ogni 112 cicli colore mentre DF3 gira;
   - un obbligo più piccolo con R0561.

a) Modellarlo: la sorveglianza di PB6.
   Le scritture sui registri del timer diventano eventi del drive. Con PBON acceso e DF3 collegato, la macchina controlla la linea ogni 5 cicli colore: il motore di DF3 segue il timer come sull'hardware.
   Costo:
   - un controllo ogni 5 cicli colore quando PBON è acceso (zero senza DF3, o con PBON spento);
   - più codice e più controlli;
   - un obbligo in più con R0561, perché anche la sorveglianza dev'essere esatta con la CIA "pigra".

Raccomandazione: b), perché nelle quattro prove nessun programma accende PBON sulla CIA-B; (b) non tocca il ciclo caldo, dove Spooky Town ha 2.615 µs di margine; le conseguenze riguardano solo un programma che lo facesse, e il contatore lo mostrerebbe.

Domanda 2. Come trattiamo il timer che muove la linea di DF3?
  b) confermo la convenzione dichiarata, con le sue conseguenze (Recommended)
  a) cambio: modellarlo (sorveglianza di PB6)

======================================================================
Altro
======================================================================
Nient'altro è aperto per R0570. Le domande B1-B2 sono di P2, le I1-I5 di P3.
