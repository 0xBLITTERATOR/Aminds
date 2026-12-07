# R0582 "Clean Core2" — Gate 2: la domanda di ratifica per Francesco

Versione finale del 2026-12-07 (modello: Sonnet 5.5; specifica revisione 3). Corregge la bozza `domanda_ratifica.txt` con il controllo indipendente `question_check_ratifica.txt`: 66 affermazioni, 50 vere, 1 falsa, 15 scritte in modo impreciso, 0 senza fonte. Le correzioni si applicano tutte.

Che cosa e' cambiato rispetto alla bozza:
- Il rimando di testo punta a questo file (`.md`), non alla bozza.
- La finestra di t=10: i campi arrivano 9-13 ms prima del loro turno (misura); 10-18 e' la forma del modello. "Nessun campo in piu'" rispetto a oggi, non "nessun campo".
- La riga "una pulizia su 200 lenta": 2 campi in ritardo in tutto sulle tre prove, non "2 su tre prove".
- La tabella dice le sue condizioni (scarto della consegna 500 microsecondi, margine dello schermo 2000 microsecondi).
- 149-163 microsecondi (non 146-163); il core 2 lavora circa lo 0,3% di un campo (circa 60 microsecondi; il solo invio ne dura 53).
- Il limite 5000 e' una regola, non una misura; il tasso di pulizia e' circa 0,47 cicli per byte, misurato a R0562 sul quadro 672 x 512.
- 15% e 27% valgono per la sola finestra t=10: la regola L chiede che tengano tutte le finestre fino a t=365.
- "Non deve cambiare" (le prove arrivano dopo la tua risposta); la seduta e' "almeno 390 secondi"; la citazione di D4.7 e' marcata come traduzione; il costo di L2 e' dato per intero (0,9%, fino al 2,6% a C = 1800, fino al 4,8% con una pulizia lenta); "taglio" e i termini tecnici sono spiegati.

Parole usate: "core" = uno dei quattro processori del Pi; "campo" = una schermata, 1/50 di secondo (20 millisecondi); "pulizia" = riscrivere in memoria il disegno che il core ha ancora nella sua memoria veloce (la cache), perche' la scheda video lo legga da la' completo; "consegna" = il momento in cui il core 0 ha finito un campo e lo passa al core 2; "ripetizione" = lo stesso campo mostrato due volte; "taglio" = un campo che il core 0 ha disegnato e non ha potuto consegnare, perche' non c'era un buffer libero; "barriera" = un'istruzione che costringe il processore a finire prima tutte le sue scritture; "timbro" = l'istante segnato quando il campo e' finito. Cifre senza punto delle migliaia; la virgola e' solo il decimale.

---

## Forma breve (AskUserQuestion)

**Domanda 1:**
"R0582 (la pulizia sul core 2): ratifichi? A t=10 di Spooky Town R0581 legge -9700 microsecondi di ritardo con limite 5000. R0582 toglie al core 0 la pulizia dell'immagine (circa 560 microsecondi a campo, una STIMA) e la fa fare al core 2. CAMBIA UNA TUA DECISIONE: la R0546 A-Q1 (xii) 'la pulizia sul core 0' e ADR-0084 D4.7. Quanto tempo torna davvero al core 0 non si sa: lo misura solo l'avvio (nessun avvio di prova, come hai detto), e puo' fallire. La macchina non deve cambiare (identica a ogni confronto, epsilon 0: lo provano le prove dopo la tua risposta). Il secondo esame (Opus) ha detto 'passa con correzioni', tutte di testo e tutte fatte; il codice parte dopo la tua risposta."

**Opzioni:**
- **"a: ratifico (Recommended)"**: "Ratifico i punti 1-11 dell'emendamento A-4 (testo: docs/gate2/domanda_ratifica.md). Il Gate 3 (Opus) scrive prove e codice; poi UN avvio con UN'immagine (R0581 + R0582), Spooky Town per almeno 390 secondi, circa nove minuti in tutto. Un fallimento o un risultato diverso tornano a te prima di qualsiasi rimedio."
- **"b: correggi prima"**: "Dimmi cosa: un punto, la regola, la seduta. Il testo torna sul PC per una revisione e un nuovo controllo, prima del codice."
- **"c: non ora"**: "R0582 resta ferma al Gate 2; R0581 resta ferma (la tua 'a: aspetta R0582'); di serie resta R0580."

**Domanda 2:**
"R0582, la regola per i campi in ritardo. In circa 3 campi su 100 la pulizia non e' finita quando lo schermo aspetta il campo nuovo. L1: il campo nuovo parte appena e' pulito, cioe' fino a 0,56 millisecondi dopo (in media 0,27); ripetizioni e tagli come oggi. L2: il campo nuovo parte in orario solo se e' gia' pulito, altrimenti si mostra ancora il vecchio e il nuovo esce un campo dopo; dallo 0,9% al 4,8% di ripetizioni e tagli in piu', secondo il tempo di pulizia. Le cifre sono del modello al PC, non misure: il tempo di pulizia vero lo dira' l'avvio."

**Opzioni:**
- **"L1: parte appena pulito (Recommended)"**: "Nessuna ripetizione in piu', nessuno stato in piu', la regola con cui il core 2 sceglie il campo (D4.4) resta com'e'. Costo: su circa 3 campi su 100 il campo nuovo esce fino a 0,56 ms dopo; quando due campi arrivano ravvicinati fino a circa 1,1 ms (limite del codice; quanto spesso non si sa)."
- **"L2: mostra ancora il vecchio"**: "Mai in ritardo (salvo una pulizia piu' lenta di tutte le precedenti), ma circa lo 0,9% di ripetizioni e tagli in piu' (1,5% se una pulizia su 200 e' lenta; 2,6% e 4,8% se la pulizia dura 1,8 ms), una parola di stato in piu' e la regola D4.4 cambiata."

---

## Forma lunga

### Dove siamo, e perche'
R0581 (il quadro alto) ha letto alla sua seduta S2, a t=10 di Spooky Town, -9700 microsecondi di ritardo del core 0; il limite della regola L (una regola di R0581, non una misura) e' -5000; R0580 leggeva -1226. A t=10 il core 0 accumula 69 campi in ritardo e li' ogni microsecondo in piu' si somma. La tua risposta su R0581 e' stata "a: aspetta R0582": R0581 e' ferma, di serie resta R0580, e t=10 sul quadro alto si prova all'avvio di R0582 con una sola immagine (R0581 + R0582).

Oggi il core 0 pulisce ogni immagine che consegna: 27832 righe di memoria (di 64 byte), 1781248 byte, circa 560 microsecondi a campo sul quadro alto (505 su quello di 512 righe). E' piu' di tutto il costo aggiunto da R0581 (149-163 microsecondi). R0582 sposta quella pulizia sul core 2, che oggi lavora circa lo 0,3% di un campo (circa 60 microsecondi su 20 millisecondi).

### Che cosa fa R0582
- Il core 0 consegna il campo SENZA pulirlo (resta una sola barriera di memoria, prima del timbro).
- Il core 2, che aspetta il suo turno, vede la consegna, mette una barriera, pulisce l'immagine, mette la seconda barriera, segna "questo campo e' pulito" e solo allora lo manda allo schermo.
- Cambia: la pulizia (core 0 -> core 2); due valori di stato e tre campi dei parametri del core 2; due chiavi nuove nella riga di stato (fcl=, fcmax=); una riga di avvio nuova ("[R0582] picture clean"); e le prove delle release vecchie che controllavano la pulizia dentro la consegna: 31 punti dell'ADR (elenco in `docs/gate1/adr_0084_a_draft.txt`, A-4.6), compresi controlli di release gia' congelate (R0542, R0546, R0555, R0562), che si correggono dove stanno, come la regola del progetto prevede quando una regola ratificata cambia.
- NON deve cambiare (lo provano le prove del Gate 3 e 4, dopo la tua risposta): la macchina (ogni oggetto di `src/machine` identico byte per byte; il confronto con la macchina di riferimento, l'Oracolo, a epsilon 0 cioe' senza nessuna differenza, su State of the Art, Capricorn One, Workbench 1.3 e Spooky Town), la Frozen Reference, nessun pixel, il quadro di R0581, il percorso in cui il core di consegna non parte (il core 0 pulisce come oggi), il core 3 (USB), il core 1 (Denise).

### Che cosa cambia di una tua decisione (detto chiaro)
Il 2026-10-15, a R0546, hai ratificato "A-Q1 sì a tutti i gruppi"; il punto (xii) del gruppo C dice "la pulizia sul core 0", e ADR-0084 D4.7 dice (nel testo inglese: "The clean stays on core 0, before the publication ... core 2 does not clean"; in italiano, traduzione mia: la pulizia resta sul core 0, prima della consegna, il core 2 non pulisce). R0582 CAMBIA QUELLA DECISIONE, con la tua conoscenza: la pulizia passa al core 2, dopo la consegna e prima di mandare il campo allo schermo. La domanda dice: "cambia la tua decisione A-Q1 (xii) e D4.7". L'hai aperta tu, con le tue risposte del 2026-12-07 (pulizia alla consegna; base il ramo di R0581; nessun avvio di prova).

### Stimato e misurato (la cosa che serve di piu' sapere)
- **Misurato sulla scheda:** -9700 a t=10 (R0581 S2) e i 69 campi in ritardo; il tasso di pulizia del core 0 (circa 0,47 cicli per byte, misurato a R0562 sul quadro 672 x 512), da cui discendono i 560 e i 505 microsecondi: sono un CONTO da un solo tasso, non una misura sul quadro alto e non una misura del core 2. Il limite 5000 e' una regola.
- **Stimato:** i 560 microsecondi sono il lordo. Quanto torna davvero al core 0 non si sa, e non si sa quanto il core 2 lo disturbi mentre pulisce (la memoria e la cache L2 sono condivise): lo misura SOLO l'avvio finale. Il calcolo dice: se torna almeno il 15% (circa 84 microsecondi a campo) la finestra t=10 passa; se torna almeno il 27% torna alla lettura di R0580. Sono stime su due pendenze stimate, non misure, e valgono per la sola finestra t=10: la regola L chiede che tengano TUTTE le finestre fino a t=365. PUO' FALLIRE.
- **Nessun avvio di prova** prima della ratifica, come hai detto ("a: no"): fino all'avvio il tempo di pulizia del core 2 e' un intervallo (0,4-1,8 millisecondi, modello) e non un numero. Se l'avvio lo misura fuori da 1,8 ms il modello si rifa' e la regola dei campi in ritardo torna a te.
- Il core 2 passa da circa lo 0,3% a circa il 3,1% di un campo, SE pulisce alla velocita' del core 0 (non si sa).
- **Non provabile sul PC:** l'ultimo anello della catena ARM (che la pulizia fatta dal core 2 arrivi in memoria prima che lo schermo la legga, anche per le righe ancora nella cache del core 0). Il manuale ARM lo sostiene fino all'ultimo anello; l'ultimo e' un'ipotesi. Lo provano i tuoi occhi: le strisce.

### Che cosa ti chiedo di guardare all'avvio (le "strisce")
Bande o righe di un'immagine PIU' VECCHIA che restano ferme in un punto mentre la scena si muove, o righe "sporche" (il difetto che a R0456 si chiamava strisce). Se le vedi, anche per un attimo: lo dici nelle risposte (streaks_seen). E' il difetto che questa release puo' introdurre; il lettore dell'avvio lo mette PRIMA della regola L.

### Le due regole per i campi in ritardo (la tua scelta, domanda 2)
Il core 2 pulisce un campo in circa C microsecondi (C e' incognito: tra 0,4 e 1,8 ms nel modello; 0,56 la stima). Se un campo arriva meno di C prima del momento in cui lo schermo lo aspetta, a quel momento la pulizia non e' finita.

Cifre del **modello al PC** (non misure), a C = 560, per 12800 campi di modello (circa quattro minuti e un quarto di Spooky Town; circa 12160 mostrati), media di tre prove. Condizioni del modello: la consegna ha uno scarto casuale di 500 microsecondi; il margine dello schermo dopo il turno e' 2000 microsecondi (non e' misurato: con 1000, L1 comincia a costare ripetizioni gia' da C = 1000).

| regola | campi in ritardo | ripetizioni (oggi 618) | tagli (oggi 459) | eta' media dell'immagine |
|---|---|---|---|---|
| L1: parte appena pulito | 2,80% (340); media 270, max 558 microsecondi | invariate (618) | invariati (459) | invariata |
| L2: mostra ancora il vecchio (guardia misurata) | 0 | +105 (circa +0,9%) | +97 | +581 microsecondi |
| L2, se una pulizia su 200 e' lenta | 2 campi in ritardo in tutto sulle tre prove (il piu' lungo 394) | +188 (circa +1,5%) | +178 | +1035 microsecondi |
| C = 1000: L1 | 5,20%; media 486, max 998 | invariate (con margine 2000) | invariati | invariata |
| C = 1000: L2 guardia misurata | 0 | +181 (circa +1,5%) | +174 | |
| C = 1800: L1 | 9,32%; media 896, max 1798 (fino a 3577 con due campi vicini) | (con margine 1000 i ritardi costano ripetizioni da C = 1000) | | |
| C = 1800: L2 guardia misurata | 0 | +311 (circa +2,6%); +582 (circa +4,8%) con una pulizia lenta | +324; +570 | |

Sicurezza: nessun campo "non sicuro" in nessuna riga di nessuna regola.

- **La finestra di t=10 di Spooky Town** (misurato: ogni campo arriva 9-13 ms prima del suo turno; nel modello 10-18): con tutte e due le regole, a C = 560 e a C = 1800, il modello non aggiunge nessun campo in ritardo, rinviato o ripetuto rispetto a oggi. La regola non tocca la finestra per cui nasce questa release.
- **L1, due campi vicini:** se due consegne arrivano a meno di C una dall'altra, il campo nuovo esce fino a 2C dopo, cioe' fino a circa 1,1 ms a C = 560 (3,6 ms a C = 1800). Il LIMITE (C per pulizia, al massimo 2C) e' una proprieta' del codice. QUANTO SPESSO succeda NON SI SA: lo 0,03% dei campi (3 su circa 11900) e' il modello con un'ipotesi MIA, che il 2% delle consegne arrivi in coppia; non e' un valore di R0546 (a R0546 vale zero, perche' il suo secondo esame lo tolse come senza fonte). Per confronto, la scheda a R0581 S2 (t=380) ha contato 48 campi mai mostrati perche' ne e' arrivato uno piu' nuovo prima del turno, su 18511 consegnati (0,26%); il modello ne conta l'1,4% senza coppie e il 3,3% con l'ipotesi: sul tempo di due campi vicini il modello e' pessimista, non ottimista. Non dice niente sul tempo di pulizia del core 2.
- **Il margine dello schermo** dopo il turno NON e' misurato: da esso dipende se un ritardo di L1 costa anche una ripetizione (il modello prova 1000, 2000, 3200 microsecondi).
- **Ritardi a ondate:** in circa il 40% delle finestre di 5 secondi di R0581 S2 almeno il 5% delle consegne arriva meno di 0,6 ms prima del suo turno; la cifra del 2,8% e' una media, non un valore per finestra (e il timbro si sposta con R0582: e' una forma, non una previsione).
- **L2, la guardia:** non e' un numero ratificato; e' il tempo di pulizia piu' lungo che il core 2 ha gia' misurato in questo avvio (la prima pulizia parte senza guardia). Il difetto: una pulizia lenta alza la soglia fino alla fine dell'avvio.

**Cosa raccomando: L1.** Non aggiunge ripetizioni ne' tagli, non ha stato in piu' ne' una soglia, e non cambia la regola D4.4 con cui il core 2 sceglie il campo; il prezzo e' latenza (0,27 ms in media su circa 3 campi su 100; un campo dura 20 ms), registrata e non giudicata. L2 non ritarda mai, ma costa dallo 0,9% al 4,8% di campi ripetuti e tagliati in piu', una parola di stato e una regola cambiata. Il parere e' del Gate 0 e del Gate 2; la scelta e' tua.

### I due esami del Gate 2 (Opus, a occhi nuovi)
- **Giro 1:** "passa con correzioni": 4 correzioni maggiori e 13 minori. Fatte nella revisione 2 (`docs/gate2/gate2_reply_round1.txt`).
- **Giro 2 (oggi):** "passa con correzioni": tre delle quattro maggiori risolte (il lettore dell'avvio, il momento in cui il core 2 preleva, la soglia di L2: le cifre sono state rifatte dal revisore e tornano); la quarta, l'elenco dei controlli di altre release che toccano la pulizia, era incompleta. Quattro correzioni di TESTO, nessun cambio di disegno, tutte fatte nella revisione 3 (`docs/gate2/gate2_reply_round2.txt`):
  - il filtro "vista congelata" (`tests/r0542_frozen_view.py`) riceve un ventiquattresimo strato per le modifiche di R0582, come R0575, R0579 e R0581 prima; senza, la prova su R0581 si rompe (provato sul PC su una copia: un blocco su 28 non si applica piu');
  - due prove di R0562 (la costruzione dell'immagine con sonda e il testo di un rifiuto del CMake) hanno una disposizione scritta;
  - le cifre che ti sono mostrate non portano piu' due frasi false della prima stesura del modello (L1 "fino a C", il vecchio valore fisso della soglia di L2);
  - la frequenza dei campi a doppio ritardo ora dice che e' ignota, che lo 0,03% parte da un'ipotesi mia e che la scheda ne vede meno del modello.
  Otto note minori: applicate (una, che un falso allarme del lettore e' possibile solo accanto a un'immagine quasi ferma, e' scritta come limite noto).
- Il Gate 3 (scrittura di prove e codice) gira su Opus, come il Gate 2; non serve Fable.

### La seduta (tua; io non collego, non carico, non avvio)
- UN avvio, UN'immagine (F: quella di serie nuova, quadro alto 784 x 572 di R0581 + la pulizia di R0582; USB, tastiera, mouse, joystick, drive, menu F12). Spooky Town per almeno 390 secondi (la regola L si legge fino a t = 365), senza toccare niente e senza aprire il menu; poi sei risposte (tra cui le strisce); poi due minuti di attesa perche' il log si svuoti. Circa nove minuti. Nessuna immagine per il Pico (hai detto "non mi serve piu'").
- Il lettore valuta e stampa TUTTE le righe; il verdetto e' il piu' alto di una scala in cui le tue strisce, gli strappi e "la pulizia non e' mai girata" (fcmax = 0, cioe' il tempo di pulizia mai misurato, mentre i campi crescono) decidono PRIMA della regola L; le righe "riportate" (tempo di pulizia oltre 1,8 ms, ritardo notato) non decidono mai. La regola L e' quella di R0581: lead_min_us >= -5000 in ogni finestra di 5 secondi fino a t=365, rapporto 100, throttled 0 da t=35, menu chiuso.
- Resta registrato, non giudicato: il tempo di pulizia (fcmax) e la frazione di campi in ritardo (fcl).

### Due punti che le tue parole lasciano aperti (te li chiedo alla congelata, non ora; non servono prima dell'avvio)
1. **L'ordine di congelamento** delle due release. Tu hai detto "dopo la congelata di R0582, R0581 ci si appoggia sopra" e "R0582 non puo' congelarsi senza R0581": congelare R0581 da sola per prima congelerebbe un quadro alto che ha fallito la sua regola L sulla sua immagine (S2, t=10): ha senso solo come due release in un passo.
2. **Su quale immagine si legge la regola L di R0581:** la specifica di R0581 la legge sulla sua immagine (che ha letto -9700); la tua risposta fa pensare all'immagine combinata. Una lettura, non una tua parola.

### Se fallisce
Un fallimento (regola L a t=10 sotto il 15% di recupero, strisce, pulizia mai girata, tempo fuori modello) non lo aggiusto da solo: torna a te con il numero, le finestre di R0580 e R0581 accanto e le opzioni (la pulizia "riga per riga" fatta dal core 2 dietro al disegno del core 0; un quadro di R0581 piu' piccolo; la release parcheggiata R0561, il rifacimento dei CIA, riportata sopra).

### Dopo la ratifica
Il Gate 3 (Opus) costruisce prove e codice (compresi i mutanti e i guasti iniettati, uno per uno distinguibili), il Gate 4 li esegue, il Gate 5 scrive il foglio della seduta. TUTTI i passi sulla scheda sono tuoi. Di serie resta kernel8-r0580-shipped; il rientro e' quello di sempre.

### Domanda
1. a: ratifico (Recommended) / b: correggi prima / c: non ora
2. L1: parte appena pulito (Recommended) / L2: mostra ancora il vecchio

Le fonti di ogni cifra sono nella sezione "Note per il controllo" di `domanda_ratifica.txt` (la bozza) e, riga per riga, in `question_check_ratifica.txt`.
