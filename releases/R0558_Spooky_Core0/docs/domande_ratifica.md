# R0558 - Domande di ratifica: l'Emendamento A3 (strumenti S1-S3) e il lead del regolatore

Testi: `docs/adr_0085_a3.md` (A3, PROPOSTO) e `docs/adr_lead_draft.md` (ADR-0052 Emendamento A3, bozza; il Gate 2 lo fa Opus alla cieca, non io). Nessuna riga di codice viene scritta finché non rispondi. Le tue parole finora: *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"*. A2 (R0555-KSW) è già ratificato dalla tua Q5 e implementato (lo strumento conta `sw` solo se la classe cambia; l'immagine spedita è identica byte per byte).

**Cosa è cambiato dall'ultima volta, in breve.**
- I titoli di coda di R0557 (disegnati interi) sono ora **29-101 ms indietro** a `ratio=100`; il lead da 5 ms **non basta** per loro: un lead è un cuscinetto, non velocità. Da solo ripulisce 16 finestre su 34; le altre 18 (titoli di coda, t = 30-50, t = 120) vogliono un core 0 più veloce (l'audio "a eventi" che hai scelto).
- Ho corretto una mia conclusione: i 14-17 mila cicli in più di core 0 rispetto a R0553 sono **istruzioni in più (5-14 %) e IPC più basso (circa -8 %)**, non solo "la contesa con Denise". I contatori di Denise sulla scheda contano solo il suo traffico verso L2 e il bus (pochi riempimenti), **non** quello che prende dalla cache del core 0: non dimostrano che il suo traffico sia piccolo. S3 serve a misurare, per differenza, quanto costa al core 0 la presenza di Denise (non "tutta": vedi A3-Q3).

---

## Parte 1 - A3: gli strumenti della seduta (S1, S2, S3)

### A3-Q1. S1: l'attesa di passo, il campo del peggiore, un evento L2 sul core 0
**Cosa è.** Nell'immagine K tutti-P: (a) si contano i tick che il regolatore passa ad aspettare la scadenza (`pw`), così `O_P = T_P - W_P - PW_P` si legge in **ogni** finestra (oggi in 62 su 76 il passo nasconde il lavoro del core 0; è un limite inferiore, perché il ciclo di attesa fa anche il lavoro di scaricare l'audio); (b) si stampa il numero del campo dell'intervallo peggiore (`tmaxf`, contato come campi chiusi) e quanti intervalli superano B (`nb`, con B stampato accanto e controllato dal lettore: un solo valore); (c) **un solo** contatore del core 0 cambia: da "L1I refill" a "L2D refill" (evento 0x17, dal manuale Cortex-A72 e dall'Arm ARM già nel repository).
- **Cosa cambia rispetto a prima, detto chiaro.** La prima versione sostituiva anche il contatore L1I che la *prova* (probe) del PMU del core 0 richiede: avrebbe invalidato tutta la lettura del PMU in ogni immagine S. Ora la prova resta identica (ADR-0057 D2.4 non cambia, ma lo dico per nome); si perde solo L1I refill, che avevo usato per dire "il calo di IPC non è L1I" - quel dato non si avrà nelle immagini S, che quindi **non sono misure per la politica di layout**. Le etichette `[PMU]` diventano `l2d_refill=` solo in queste immagini.
- **Cosa l'evento L2 NON dice:** conta i riempimenti dal di là di L2 (la DRAM); **non distingue** "il core 1 mi prende le righe dalla cache" (coerenza) da "banda". Non è lo strumento della coerenza, e nessuna decisione poggia su di esso.
- **(a) Sì, come scritto.** Una release di strumento e una seduta; l'immagine spedita è identica byte per byte (lo verifico), e lo sono anche le immagini K senza S1.
- (b) Solo `pw` e `tmaxf`/`nb`, senza l'evento L2. Più semplice; resta il dubbio sull'IPC.
- (c) No.
**Consiglio: (a).**

### A3-Q2. S2: l'immagine K con il core flip acceso (e il tuo ADR-0084)
**Cosa è.** Oggi K e core flip sono rifiutati insieme ("una combinazione che nessuno siede non si offre", ADR-0084 D8.2, **che è una tua decisione: revocarla per una sola opzione con nome la emenda**). Non ho trovato un conflitto nel codice. Con S2 il core 0 di K lavora come quello spedito (la presentazione sul core 2): è anche il compagno giusto per S3 (vedi Q3). Servono: la ricetta esplicita (`FLIP_CORE`, `FLIP_CUT` e `K_FLIP` insieme; K con FLIP senza `K_FLIP` resta rifiutato), le righe dei controlli congelati (CD7, `flip-r16-k`, la vista congelata) e un controllo che il core flip sia davvero partito (se la concessione fallisce, la cattura è una K con un'etichetta sbagliata e il lettore la scarta). Se al Gate 3 le due cose non si compongono, S2 cade e lo scrivo.
- **(a) Sì, con la clausola "cade se non si compone".**
- (b) No: la presentazione costa circa 4 mila cicli (ADR-0083); ma S2 è anche quello che rende pulita la lettura di S3.
**Consiglio: (a).** (Un avvio in più; (b) è difendibile solo se rinunci anche a S2+S3.)

### A3-Q3. S3: Denise "svuotata", costruita perché misuri solo quello che dice
**Cosa è.** Un'immagine di ricerca in cui il worker del core 1 consuma i record e pubblica righe e `replayed_serial`, ma **non fa il lavoro di Denise**: la schermata è sbagliata e il banner lo dice (`cores-k-noden`, in tutte le righe `[CK]`); non si confronta con l'Oracolo.
- **Cosa era sbagliato nella prima versione.** Saltando il lavoro di Denise la larghezza delle righe pubblicate restava 0, e la presentazione sul core 0 non convertiva nessun pixel: il calo di `O_P` avrebbe contenuto circa 4 mila cicli di presentazione, **della stessa taglia dell'effetto cercato**. "Tutta la presenza di Denise" era falso. Ora S3 pubblica righe da 908 unità (la larghezza che *Spooky Town* pubblica sempre, misurata su 1.871.999 righe) con contenuto costante, così la presentazione fa lo stesso lavoro; e **S3 si può accoppiare con S2** (S2+S3a contro S2: nessuna presentazione sul core 0).
- **Cosa misura davvero.** Denise assente = senza il suo calcolo, **senza il traffico delle sue letture** e **senza la presa del blocco delle collisioni** (nessun titolo legge `CLXDAT`: lo ricontrollo sull'immagine). Resta il codice della coda. Si legge **cicli, istruzioni e IPC** insieme (non solo i cicli): istruzioni uguali e cicli minori = costo da stalli; istruzioni minori = un percorso di codice legato a Denise.
- **Le soglie, ora derivate (prima non avevano fonte).** Dal tuo margine di R0555 (0,95 B = **5 % di B = 4,8 mila cicli** per riga): una differenza di S3a di **almeno 4,8 mila e 3 volte il rumore** (misurato ripetendo S1) apre il "meno traffico tra core"; **sotto 1 mila (1 % di B) o dentro 3 volte il rumore** lo chiude; in mezzo lo riporto e decidi tu. Il lettore stampa le differenze e non giudica.
- **(a) S3a, poi S3b** (S3b aggiunge la lettura di ogni riga del record: il traffico c'è, il calcolo no) **solo se S3a muove**; accoppiato con S2 quando S2 si compone. **Consiglio.** Seduta: S1 due volte (la ripetizione è il rumore), S2, S3a, S2+S3a, S3b se serve: fino a 5 avvii da circa 6,5 minuti.
- (b) Solo S3a, senza S2+S3a e senza S3b.
- (c) No: non vuoi un'immagine "sbagliata" in nessuna seduta.

### A3-Q4. S3 tocca un file di `src/machine`
**Cosa è.** Per saltare il lavoro di Denise servono due blocchi `#ifdef AM_CORES_K_NODEN` in `src/machine/am_denise.c`, compilati **solo** nell'immagine S3 (come `AM_DEN_DEPTH` per l'immagine W). Ogni altra immagine, l'host e `verify` non li vedono; il Riferimento non si tocca.
- **(a) Sì, solo con la macro.** **Consiglio.**
- (b) No: S3 solo nel HAL (il worker rifà a mano le scritture); meno fedele (non vede la stessa quantità di lavoro) e più codice.

---

## Parte 2 - Il lead del regolatore: la tua Q3 a era su una premessa sbagliata

**Prima di tutto, una correzione mia.** Ti avevo detto che il lead da 5 ms era "l'unica cosa che può portare `late` a zero" e che "costa 5 ms di latenza". **Non è vero.** La revisione alla cieca (Opus) l'ha dimostrato con l'algebra, con 2.000 simulazioni (0 differenze) e sulla cattura di R0557: con il lead, ogni campo finisce esattamente 5 ms prima, quindi `late` diventa semplicemente "il numero di campi **più di 5 ms in ritardo**" di oggi. Non cambia niente di quello che vedi o senti (solo un breve transitorio di circa 2 secondi di intonazione, +0,27 %, dopo ogni riavvio del regolatore), e la latenza dell'input è la stessa. Cambia **solo il conteggio**, e non è "regola L invariata": è una regola L **meno severa**, con una soglia di 5 ms che **non ha una fonte** (l'unico dato è che a `ratio=100` senza deriva si vede uno scarto fisso fino a 3,5 ms: è una fase, non un ritardo).
Il conteggio si può avere senza toccare il regolatore: basta che la riga `aw:` stampi **anche** quanti campi sono in ritardo di più di 1, 5 e 20 ms, accanto al `late` severo di sempre.

### L-Q1. Quale delle tre
- **(c') Solo strumento.** `aw:` stampa `late` (severo, confrontabile con ogni cattura da R0489) **e** `late1`, `late5`, `late20`; la regola L si legge su una di queste. Nessun codice nel regolatore, nessun transitorio, nessun valore di build da proteggere. Costa: tutte le immagini stampano qualche carattere in più; e **tu riscrivi la regola L** a parole tue.
- (a) Il lead nel regolatore (come prima): stesso conteggio di (c'), ma con codice nel percorso del passo, un transitorio dopo ogni riavvio, e un ADR-0052 A3 con le sue protezioni; la regola L va riscritta lo stesso (il conteggio si sposta).
- (b) Niente: la regola L resta severa; serve **ogni campo sotto B** (il peggiore è al 116 % di B). Raggiungibile solo con la velocità del core 0 (le tue Q2/Q1: audio "a eventi"); dopo la seduta S1 si sa quanto manca, e (c') si può sempre aggiungere dopo.
**Consiglio: (c').** Dà la stessa lettura di (a) senza codice nel regolatore e lascia visibile il conteggio severo.

### L-Q2. Il valore di T (se scegli (c') o (a))
5 ms non ha una fonte: era una mia proposta che hai accettato. Il dato è solo un **minimo**: 3,5 ms di scarto fisso visti senza deriva. Un massimo può venire solo dal tuo orecchio (3,5 ms di scarto = circa 0,19 % di intonazione, 5 ms = 0,27 %, per i secondi che dura).
- **(a) T = 5 ms**, con la scala 1 / 5 / 20 ms stampata, così puoi cambiare T **quando leggiamo la cattura**, senza ricompilare. **Consiglio.**
- (b) T = 10 ms. (c) T = 20 ms (un campo intero: a questa soglia anche t = 300 dei titoli di coda legge 0, la deriva no). (d) T = 1 ms (quasi severo).

### L-Q3. Le parole della regola L (se (c') o (a))
- **(a)** "in ogni finestra `late5=0` (campi in ritardo di più di 5 ms), `ratio=100`, `throttled=0` e il mio orecchio non sente rallentamenti né crepitii", con `late` severo stampato sempre come confronto. **Consiglio.**
- (b) Resta com'è (`late=0`): allora scegli (b) in L-Q1.

*(Q4 di prima, l'anello audio, resta com'è: lasciato a 4.096 coppie; il lead non ne ha bisogno.)*

---

**Riassunto delle risposte che consiglio:** *"A3-Q1 a; A3-Q2 a; A3-Q3 a; A3-Q4 a; L-Q1 (c'); L-Q2 a; L-Q3 a"*.
