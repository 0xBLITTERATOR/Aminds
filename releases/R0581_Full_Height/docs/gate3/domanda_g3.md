# R0581 — Gate 3: le domande a Francesco (testo definitivo, 2026-12-06)

Bozza: `domanda_g3.txt`. Controllo indipendente: `question_check_g3.txt` (45 punti: 30 VERI, 1 FALSO, 14 IMPRECISI). Questo testo
corregge il FALSO (Q2: "otto" → sette) e tutti gli IMPRECISI:
- il costo è detto come misura sul PC, con l'effetto stimato sulla scheda e il rischio della regola L;
- l'Oracolo: c'è l'uscita 5 (osservazione sui tempi del PC) e lo script di R0555 al posto di quello nominato dalla specifica;
- Q1: le istruzioni sono lo stesso numero nel pezzo, non nell'immagine; "nessun valore del programma" al posto di "nessuna costante";
  il precedente di R0580 è detto simile, non uguale; l'opzione (c) è aggiunta;
- le nove funzioni che cambiano solo negli indirizzi sono nominate;
- "il Gate 3 riparte" è sostituito da quello che succede davvero;
- in Q2 ci sono F-14 e la sua alternativa, F-2 con i suoi due casi e la scelta, la forma da 512 righe dopo qualunque causa,
  F-11/F-12/F-13/F-17, le note di metodo complete e quanto costa rifiutare;
- Q3: due byte nulli, la copia identica che tiene l'impronta, e quello che si rifà dopo.

La consegna in `/home/francesco/aminds-target-images/` la fa la sessione principale (regola di consegna), non il Gate 3.

## Premessa

- Il Gate 3 di R0581 ha finito il lavoro sul PC.
  - La verifica completa su un clone pulito è uscita con 0 al secondo tentativo (16:50–18:53).
  - Il primo tentativo si era fermato su R0536 T11, un caso noto che fallisce per il carico. Da solo passa; la verifica è stata rifatta intera.
- La macchina non è cambiata: la differenza con il commit che hai ratificato (f6cf921e) è vuota per la macchina, il Reference, i golden e gli strumenti di confronto.
- L'Oracolo dà errore zero su quattro titoli.
  - Esce con il codice 5 su ognuno, per un'osservazione sui tempi di questo PC, come a R0579 e R0580.
  - Ha usato lo script di R0555 al posto di quello di R0541 che la specifica nomina, come a R0580.
- L'immagine kernel8-r0581-f è costruita due volte, identica byte per byte. Il controllo della forma del ciclo del core 0 dice SAME rispetto a R0580.
- Il costo: sul PC il disegno del quadro alto costa circa l'11 % in più. Sulla scheda dovrebbe essere meno dell'1 % del tempo di un quadro.
  Ma il margine della regola L su Spooky Town è stretto: è più o meno un lancio di moneta, e lo dirà solo l'avvio.
- Il Gate 3 si è fermato su una riga che la specifica dice di fermare.

## Domanda 1 (G3-T1, il fermo)

**Domanda:**
"R0581: il confronto dei pezzi del programma prima e dopo (T-ID) si ferma, come vuole la specifica. In main.o cambiano due funzioni che la lista dichiarata non nomina (ks_field, ks_disk_swap) senza che il loro testo sia cambiato. La struttura del quadro ha 16 byte in più (i campi del quadro alto), e tutto quello che sta dopo in memoria si sposta di 16 byte. Per gli indirizzi spostati il compilatore usa un'altra forma della stessa istruzione di scrittura, e in ks_disk_swap calcola un indirizzo un po' più tardi. Nessuna chiamata, salto o valore del programma cambia. Altre nove funzioni di main.o cambiano solo nei numeri degli indirizzi; lo strumento le lascia passare per una regola di R0580 che la specifica di R0581 non scrive. A R0580 hai accettato un caso simile, ma non uguale (là il compilatore copiava una funzione dichiarata dentro altre)."

**Opzioni:**
- **"a: accetto (Recommended)"**: "Le undici funzioni contano come cambiate per la crescita dichiarata della struttura; le registro qui, la lista non si tocca. L'immagine resta quella: consegno la cartella e ti do la tabella dell'avvio."
- **"b: prima correggi la specifica"**: "Scrivo una revisione della specifica, solo testo, che nomina le undici funzioni e la regola degli indirizzi, e te la porto da ratificare prima dell'avvio. L'immagine resta quella, ma c'è un giro di domande in più."
- **"c: niente spostamenti"**: "Riordino i dati di main.c in modo che niente si sposti. Cambia l'immagine: va ricostruita e riprovata, con un'altra verifica completa (circa 2 ore e mezza). Non lo consiglio: è più del cambiamento minimo."

## Domanda 2 (dove il Gate 3 non ha seguito la specifica alla lettera)

**Domanda:**
"R0581: in alcuni punti la specifica non diceva tutto, o non è stata seguita alla lettera. È già tutto fatto e scritto nel registro.
(1) Prove di release vecchie che la specifica non nominava, corrette perché il quadro alto cambia quello che controllano: la 'vista congelata' (un ventitreesimo strato, come a R0575 e R0579) e due controlli che la usano, gli iniettori di R0579 e R0580, quattro altre correzioni (F-11, F-12, F-13, F-17). Poi un controllo che ora trova 6 righe con la parità del campo invece di 4: si può accettare, oppure chiedere di riscrivere il disegno per tornare a 4 (più del cambiamento minimo).
(2) L'immagine di calibrazione resta a 512 righe: è uno strumento congelato.
(3) La riga d'avvio nomina l'altezza chiesta: 572, oppure 512 dopo qualunque causa che impedisce il quadro alto. La specifica mostra solo 512.
(4) Due casi che i testi non prevedono, un quadro alto concesso più stretto di 784 colonne e un quadro alto concesso alla richiesta da 512: i programmi che leggono il log li leggono come 'quadro non più alto'.
(5) Sette piccole differenze di parole o di dettaglio fra la specifica e le prove (F-1, F-3 … F-8).
(6) Note di metodo: un file di prova Python modificato da un piccolo script, vicino alla regola 'mai sed sui file di prova', con i punti controllati e l'annullamento verificato; un comando pgrep -f usato una volta in sola lettura; un file .pyc riscritto da una prova e rimesso com'era.
Se rifiuti (1), la verifica torna a fallire; se rifiuti (3), cambia l'immagine."

**Opzioni:**
- **"a: accetto tutto (Recommended)"**: "Resta tutto come nel registro di R0581. L'immagine non cambia."
- **"b: voglio vederli uno per uno"**: "Ti porto i punti separati, ciascuno con le sue opzioni, prima dell'avvio."

## Domanda 3 (F-9, il log di R0580 fuori dal repository)

**Domanda:**
"R0581: i programmi che leggeranno il log del tuo avvio, e le loro prove sul PC dentro la verifica, usano come base il log della tua seduta S2 di R0580 (logs/r0580_s2_f.log, 233 KB di testo della scheda, con due byte nulli). Lo leggono da questo PC: la cartella logs/ non va nel repository. Su un'altra macchina, o se il file sparisce, quelle prove falliscono."

**Opzioni:**
- **"a: copialo nella release (Recommended)"**: "Metto una copia identica byte per byte in releases/R0581_Full_Height/tests/target/: l'impronta già registrata resta valida. I programmi leggono quella copia. Rifaccio le loro prove sul PC; la verifica completa si rifà comunque al congelamento. L'immagine non cambia."
- **"b: lascialo dov'è"**: "Le prove restano legate a questo PC; lo scrivo nel registro."
