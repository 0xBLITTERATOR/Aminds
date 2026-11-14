**Stato (2026-11-14): SUPERATO dalle tue risposte "R0558: L1 c0, L2 5, A3 a". La regola L è ristretta a una regola di lettura (`lead_min_us >= -5000`), nessun lead e nessun firmware (L1 c0, L2 5); A3 è ristretto a S1 (S2 e S3 ritirati). Il testo sotto resta come storia.**

# R0558 - Domande di ratifica: l'Emendamento A3 (strumenti S1 e S3) e il lead del regolatore

Testi: `docs/adr_0085_a3.md` (A3, PROPOSTO) e `docs/adr_lead_draft.md` (ADR-0052 Emendamento A3, bozza; il Gate 2 lo fa Opus alla cieca, non io). Nessuna riga di codice viene scritta finché non rispondi. Le tue parole finora: *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"*. A2 (R0555-KSW) è già ratificato dalla tua Q5 e implementato (lo strumento conta `sw` solo se la classe cambia; l'immagine spedita è identica byte per byte).

**Cosa è cambiato dall'ultima volta, in breve.**
- I titoli di coda di R0557 (disegnati interi) sono ora **29-101 ms indietro** a `ratio=100`; il lead da 5 ms **non basta** per loro: un lead è un cuscinetto, non velocità. Da solo ripulisce 16 finestre su 33; le altre 17 (titoli di coda, t = 30-50, t = 120) vogliono un core 0 più veloce (l'audio "a eventi" che hai scelto).
- Ho corretto una mia conclusione: i 14-17 mila cicli in più di core 0 rispetto a R0553 sono **istruzioni in più (5-14 %) e IPC più basso (circa -8 %)**, non solo "la contesa con Denise". I contatori di Denise sulla scheda contano solo il suo traffico verso L2 e il bus (pochi riempimenti), **non** quello che prende dalla cache del core 0: non dimostrano che il suo traffico sia piccolo. S3 serve a misurare, per differenza, quanto costa al core 0 la presenza di Denise (non "tutta": vedi A3-Q3).

---

## Parte 1 - A3: gli strumenti della seduta (S1 e S3; **S2 è ritirato**)

**S2 (K con il core flip) è ritirato, e ti devo una correzione.** Ti avevo detto che con il core flip la presentazione va sul core 2: **è falso**. Il tuo ADR-0084 (Q1 a) lascia scarico, disegno e pulizia sul core 0 in ogni immagine; il core flip cambia altre cose, che nessun documento quantifica. Lo ritiriamo (coerente con il tuo "non farmi fare prove inutili"): niente ADR-0084 emendato, nessun avvio in più. Anche la tua Q7 ("S1, S2, S3") è quindi superata: **la seduta di A3 è più piccola**.

### A3-Q1. S1: l'attesa di passo, il campo del peggiore, un evento L2 sul core 0
**Cosa è.** Nell'immagine K tutti-P: (a) si contano i tick che il regolatore passa ad aspettare la scadenza (`pw`), così `O_P = T_P - W_P - PW_P` si legge in **ogni** finestra (oggi in 62 su 76 il passo lo nasconde; è un limite inferiore); (b) si stampa il numero del campo dell'intervallo peggiore (`tmaxf`, mappato sul contatore di campi dell'host, **non** su `frame=`, che un reset riporta a zero) e quanti intervalli superano B (`nb`, con B stampato e controllato dal lettore); (c) **un solo** contatore del core 0 cambia, da "L1I refill" a "L2D refill" (evento 0x17; manuale Cortex-A72 e Arm ARM già nel repository).
- **Una storia che devi sapere.** In ADR-0057 D2.3 si era **già scartato** proprio questo evento ("a 185 per esecuzione non vale il 7 % di perdita"). Qui non vale lo stesso conto: quella regola serviva al layout e leggeva totali di un banco; questa è un'immagine di ricerca che legge **per riga** su un titolo pesante (il core 1 ne fa circa 26 a riga). Se sulla scheda il contatore legge quasi zero, **il risultato è nullo e lo dichiaro nullo**, non lo interpreto. Si perde L1I refill (le immagini S non sono misure per il layout); la prova del PMU resta identica.
- **Cosa l'evento NON dice:** non distingue la coerenza (il core 1 mi prende le righe) dalla banda; nessuna decisione poggia su di esso.
- **(a) Sì, come scritto.** **(b)** Solo `pw` e `tmaxf`/`nb`, senza l'evento L2. **(c)** No. **Consiglio: (a).**

### A3-Q2. S3: Denise "svuotata", e la seduta (quanti avvii)
**Cosa è.** Un'immagine di ricerca dove il worker del core 1 consuma i record e pubblica le righe, ma **non fa il lavoro di Denise**: la schermata è sbagliata e il banner lo dice (`cores-k-noden`, su tutte le righe `[CK]`); niente Oracolo. Si confronta con S1 **per differenza**.
- **Cosa misura e cosa no.** Misura quanto costa al core 0 che Denise ci sia (calcolo, lettura dei record, blocco delle collisioni insieme; nessun titolo tra i quattro legge `CLXDAT`, lo ricontrollo sull'intera esecuzione). **Non** isola "tutta la presenza di Denise" perfettamente: il disegno sul core 0 resta uguale come numero di pixel (908 unità per riga, misurate) e come tabella dei colori (una riga sintetica con colori variati), ma una scena HAM leggerebbe più tabella: **limite dichiarato**, al massimo i 3,9-4,3 mila cicli del disegno. Si legge **cicli, istruzioni e IPC**; le finestre si scelgono sulle finestre **senza attesa di S1** (non su quelle di S3, per non scartare proprio quelle che si sono mosse).
- **Le soglie, e cosa sono davvero.** **4,8 mila cicli (5 % di B) è una mia inferenza** dal tuo margine di R0555 (0,95 B), che è un tetto di margine e non un effetto: "vale una release" è una mia lettura. **La soglia di 1 mila (1 % di B) non ha una fonte: è una mia proposta, la confermi o la cambi tu** (l'unico effetto su cui questa tappa ha agito è il +4,5 % di R0556). Differenza di S3a **≥ 4,8 mila e 3 volte il rumore** apre "meno traffico tra core"; **< 1 mila o dentro 3 volte il rumore** lo chiude; in mezzo lo riporto e decidi tu. Il lettore stampa e non giudica.
- **Quanti avvii (il minimo).** **2 avvii da circa 6,5 minuti: S1 e S1+S3a.** Il rumore dentro un avvio è già nei dati (t = 300-345: circa 0,16 mila, 3 volte = 0,5 mila, sotto la soglia di 1 mila), quindi **la ripetizione di S1 si fa solo** se la differenza cade tra 1 e 4,8 mila (o se la stima del rumore non basta); **S3b** (aggiunge la lettura dei record, il traffico c'è e il calcolo no) **solo se S3a si muove**. Al massimo 4 avvii. **Più i 4 avvii di R0557-BOARD** (F *Capricorn One*, F *Workbench 1.3*, Oracolo H x2) nella stessa visita: **in tutto da 6 a 8 avvii.**
- **(a) Come scritto (S3a; ripetizione e S3b condizionali).** **Consiglio.**
- (b) Solo S3a, senza condizionali. (c) Nessuna S3: si fa solo S1.

### A3-Q3. S3 tocca un file di `src/machine`
**Cosa è.** Servono due blocchi `#ifdef AM_CORES_K_NODEN` in `src/machine/am_denise.c`, compilati **solo** nell'immagine S3 (come `AM_DEN_DEPTH` per la W). Ogni altra immagine, l'host e `verify` non li vedono; il Riferimento non si tocca.
- **(a) Sì, solo con la macro.** **Consiglio.**
- (b) No: S3 solo nel HAL (il worker rifà a mano le scritture); meno fedele e più codice.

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

**Riassunto delle risposte che consiglio:** *"A3-Q1 a; A3-Q2 a; A3-Q3 a; L-Q1 (c'); L-Q2 a; L-Q3 a"*.
