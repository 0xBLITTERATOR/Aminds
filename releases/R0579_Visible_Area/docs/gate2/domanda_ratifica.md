# R0579 — la domanda di ratifica

Versione finale del 2026-12-04: il testo semplice scritto dal controllo indipendente `question_check_ratifica.txt` (37 TRUE, 1 FALSE, 5 UNSUPPORTED; omissioni O1-O7), che corregge la bozza `domanda_ratifica.txt`. Ogni fatto è quello verificato lì.

```
R0579 (il quadro piu' largo): la domanda di ratifica

DOVE SIAMO
La specifica e' stata letta da due revisori nuovi: il primo l'ha bocciata, il secondo l'ha promossa con correzioni (nessun blocco, un difetto grave e otto minori, tutti corretti).
Il difetto grave: se alla seduta Spooky Town va fuori tempo dopo il primo minuto, da una cattura sola non si capisce se la colpa e' di R0579 o dell'immagine di serie di oggi.
Le tue risposte sono rispettate: larghezza "zona del manuale, centrata", 256 righe, Pico "non adesso", correzione della macchina in R0580.

COSA RATIFICHI: la specifica e la modifica alla regola del quadro, con queste otto scelte.

1. Il quadro: 392 punti (dal 93 al 485), centrato come oggi; l'altezza resta 256 righe. Gli ultimi 16 punti a destra sono neri: li' il manuale dice che il segnale e' spento.
   Per te: Capricorn One intero; la cornice di State of the Art intera a sinistra; il Workbench con 36 punti di blu a sinistra e 20 a destra.
   Per te: sulla TV l'immagine occupa 1.654 pixel su 1.920 (oggi 1.418); gli ultimi 68 sono neri.
   Per te: in State of the Art il tratto destro delle lettere manca ancora; arriva con R0580.
   Corregge un mio errore: il bordo sinistro del manuale e' il punto 93, non il 108.
2. La fine della riga: le ultime 30 colonne mostrano l'inizio della riga successiva, perche' secondo il manuale la riga continua li'; dopo, 32 colonne nere.
   Per te: se un gioco cambia colore proprio a inizio riga, il cambio compare in fondo alla riga sopra; se ti sembra sbagliato, lo dici alla seduta.
3. Il ripiego (quello che ti avevo promesso): se la scheda non da' la memoria per il quadro largo (8,0 MB; finora mai piu' di 6,9), l'immagine torna da sola al quadro di oggi, poi allo schermo normale.
   Per te: la prima riga dopo l'accensione dice quale quadro hai; se alla seduta non e' quello largo, la release non passa e torna a te.
4. I promemoria scritti: "piu' righe in altezza" resta aperto (lo raccomando; puoi chiuderlo); restano "che cosa mostrava una TV dell'epoca" e "il Pico indietro di una release", piu' due tecnici.
   Per te: nessuna azione, salvo dire se chiudere "piu' righe in altezza".
5. Una correzione dei documenti: a settembre e il 2 novembre avevamo scritto che il manuale non dice dove si spegne il segnale; invece lo dice.
   Per te: nessuna azione.
6. La seduta: un solo avvio dell'immagine USB, circa 15 minuti, nessun avvio del Pico; come leggo il risultato e' scritto prima nel piano.
   Per te: un secondo avvio solo nel caso del punto 7, e solo se dici si'.
7. Il rischio vero, la regola L (la macchina non puo' restare indietro piu' di 5 ms): il quadro largo da' poco meno dell'1% di lavoro in piu' al processore che fa girare la macchina.
   A novembre, su Spooky Town verso i 120 secondi, le immagini di allora erano a -1,6 e -2,9 ms; questa release puo' aggiungere, secondo una stima per eccesso, fino a 4,2-4,8 ms: se oggi siamo li', molto probabilmente fallisce.
   Dell'immagine di serie di oggi conosciamo solo i primi 55 secondi a menu chiuso (li' ha margine); il punto dei 120 secondi non e' mai stato misurato.
   Per te: se fallisce nei primi 55 secondi, la release torna a te con i rimedi; niente lo aggiusto da solo.
   Per te: se fallisce dopo, torna a te con la proposta di un secondo avvio dell'immagine di serie senza questa modifica, nelle stesse condizioni; se fallisce anche quella, la colpa non e' di R0579.
   Per te: se quella passa, scegli tu un rimedio: la larghezza di oggi (recupera quasi tutto), 724 colonne (circa due quinti), 752 colonne o una copia piu' corta (poco); tre su quattro cambiano la tua scelta di larghezza.
   Si poteva misurare l'immagine di oggi senza avvii in piu', allungando di due minuti la seduta di R0578; non l'ho proposto perche' un fallimento li' fermerebbe R0578 per un problema non suo. Se lo vuoi, rispondi b.
8. Il Pico: la sua immagine non cambia ora (resta r0575); la costruisco e la controllo sul PC, ma non te la do. Si rifa' e si prova alla seduta di R0580 (o della prima release dopo che consegna immagini, se R0580 si ferma).
   Per te: per una release il Pico mostra il quadro di oggi e l'immagine USB quello nuovo.

COSA NON CAMBIA: la macchina, la Frozen Reference e l'Oracolo restano identici byte per byte. Cambia solo l'immagine USB che ti consegno.
DOPO LA RATIFICA: prima le prove, poi il codice, poi la verifica completa; poi la seduta (tua). Il ritorno indietro resta l'immagine di serie in vigore (oggi r0577; quella di R0578, se R0578 si congela prima).

DOMANDA (come va posta)
"R0579: ratifichi il quadro piu' largo (392 punti, 256 righe) con le otto scelte? Il rischio vero e' il tempo di Spooky Town verso i 120 secondi (regola L: al massimo 5 ms di ritardo): se fallisce, prima ti propongo un avvio dell'immagine di oggi per capire di chi e' la colpa, poi scegli tu il rimedio. Testo completo: docs/gate2/domanda_ratifica.md."
- "a: ratifico (Recommended)": "Scrivo le prove e il codice; la seduta e' un solo avvio di circa 15 minuti; ogni fallimento torna a te, non aggiusto niente da solo."
- "b: ratifico, ma cambia qualcosa": "Dimmi cosa: una delle otto scelte, una conseguenza, o la misura dell'immagine di oggi nella seduta di R0578. La specifica torna a revisione e rilettura prima del codice."
- "c: non ora": "Niente prove e niente codice; la release resta ferma prima del codice, con la specifica com'e' oggi."
```
