# R0543 - Domande per Francesco (in parole semplici)

Hai detto: *"R0542: unisci a main al congelamento e accendi i core di default"* e poi *"R0543: sì, accensione come release separata."* R0542 è unito a `main` e congelato; questa è la release che **accende i core di default**: l'immagine che si costruisce di norma (quella con la Kickstart, che chiamo **immagine C**) farà girare Denise sul core 1 senza dover scrivere nessuna opzione.

Questo è il Gate 0: ho solo letto, misurato e scritto. Non ho toccato il codice del progetto, né la scheda, e non ho fatto commit. Ho costruito **in una cartella di prova fuori dal progetto** (poi cancellata) diverse versioni delle immagini, senza mai avviarle, e ho fatto girare su di esse i controlli già esistenti. Qui sotto ci sono 12 decisioni tue. Per ognuna: di cosa si tratta, cosa propongo, perché, e una riga di risposta da copiare.

Il documento completo è `R0543_Cores_Default_Flip.md` (le domande) e `docs/gate0_research.md` (la ricerca, con i numeri e le fonti). Il controllo delle citazioni (`docs/sources/verify_quotes.sh`) dà "ALL QUOTATIONS PRESENT", 97 controlli.

**In una frase.** Accendere i core di default è **una riga di CMake**, ma non può essere una riga semplice: se la accendo per tutti, 10 configurazioni su 22 che oggi funzionano si fermano alla configurazione. Con una regola "accesa solo per l'immagine vera" cambia **una sola** delle otto immagini di riferimento, e diventa identica, byte per byte, all'immagine C che già conosciamo.

Le cose da sapere prima di decidere, in breve:
 1. **L'immagine C non è mai partita sulla scheda**, ma il suo codice dei core è lo stesso, istruzione per istruzione, di quello delle immagini H e K che hai già provato (domanda 5, e sezione 3 della ricerca).
 2. **L'immagine C non stampa il blocco `cores:`** (lo stampano solo H, W e K). Come si vede che il core 1 lavora? Dal contatore `wk`: oggi vale sempre `3/2/1`; con i core accesi il primo numero sale di circa 75 mila ogni 5 secondi (domanda 4).
 3. **Non si può provare la coda piena a 256 sulla scheda** con le immagini attuali: la costruzione rifiuta qualunque ROM che non sia la Kickstart 1.3 originale, quindi la ROM sintetica di R0522 non parte (domanda 8).
 4. Il confronto "prima/dopo" di R0539 giudicherebbe **un miglioramento come "caso da portare a te"**: serve una regola a senso unico (domanda 6).
 5. Esiste già un controllo gratuito sulla correttezza: i valori della macchina nella riga di stato (`pc`, `dmacon`, il disco...) sono **identici** tra l'immagine di oggi e le immagini con i core, su tutte le catture che abbiamo (domanda 7).

---

## Q1 - Che cosa si accende, e che cosa resta com'è

**Di cosa si tratta.** Se scrivo semplicemente "i core sono accesi di default", succede questo: l'immagine senza ROM, tutte le immagini costruite con `-DAMINDS_SMP=OFF` (hash, sonda, immagini "prima del flip"), le immagini di ricerca (barriera, test dei guasti), il profilo del motore, il layout "pin" e `AMINDS_VSYNC_ALIGN` smettono di configurarsi: **10 configurazioni su 22 che oggi funzionano**. Dovrei aggiungere una opzione a ogni ricetta di R0539 e R0542, e rompere 7 controlli congelati. Non è quello che hai chiesto: tu hai chiesto l'immagine che si spedisce.
**Propongo.** I core si accendono di default **solo per l'immagine vera**: quella con la Kickstart, con il sottosistema SMP acceso e senza nessuna opzione di ricerca o di strumento. Restano spente (o rifiutate come oggi): l'immagine senza ROM, tutte le `-DAMINDS_SMP=OFF`, l'immagine hash (si costruisce come oggi: con `-DAMINDS_SMP=OFF`, oppure con `-DAMINDS_SMP_CORES=ON` per H e W), la sonda, barriera, test dei guasti, profilo, tripwire (K) e attese forzate (W). Provato in una cartella di prova: **sette delle otto immagini di riferimento di R0541 restano identiche byte per byte; l'ottava (`ks`) diventa identica all'immagine C**, e con `-DAMINDS_SMP_CORES=OFF` si ottiene ancora l'immagine di prima, identica a quella di oggi.
**Una sotto-domanda.** Tre varianti "da banco" (`AMINDS_NO_MUSIC`, `AMINDS_BRINGUP_STAGES`, `AMINDS_VSYNC_PROBE=ON`) si costruiscono anche con i core, ma nessuno le ha mai provate così. Le lascio seguire il default o le metto tra quelle spente?
**Propongo di spegnerle** (la regola di R0535: "una combinazione che nessuno prova non si offre"; sono tre condizioni in più e basta).
**Risposta suggerita:** *"Q1: sì, solo l'immagine vera; le tre varianti spente."*

## Q2 - Come si scrive il default

**Di cosa si tratta.** CMake ricorda il valore di un'opzione la prima volta che si configura una cartella. Ho provato: se una cartella viene configurata prima **senza** la ROM e poi **con** la ROM, resta con i core **spenti**, senza avvisare. È lo stesso problema che R0539 ebbe con `AMINDS_SMP`, e la regola fu: cartelle nuove con nome nuovo, e due testimoni (la riga di configurazione `R0542 cores: ON` e la parola ` smp-cores=on` nel banner).
**Le strade.** (a) un'opzione normale il cui valore iniziale è calcolato con la regola della Q1 (è il prototipo); (b) un valore a tre stati (`AUTO`) ricalcolato a ogni configurazione, che toglie il problema ma dà a un'opzione ON/OFF ratificata un terzo valore che tre messaggi di rifiuto, un controllo congelato e i fogli di seduta non conoscono.
**Propongo (a).** È il cambiamento più piccolo e il problema ha un precedente e due testimoni.
**Risposta suggerita:** *"Q2: a."*

## Q3 - Dove vive il flip finché la seduta non passa

**Di cosa si tratta.** Il flip è l'unica modifica del progetto che fa dipendere **ogni** titolo dal core 1. ADR-0079 dice: "nessun default non convalidato su `main`".
**Propongo.** Il lavoro sta su un ramo `r0543-gate3`. **Si unisce a `main` al congelamento solo se la seduta dà esito "tier 1"** (o "tier 2" accettato da te). Se dà "tier 3" o si ferma, `main` resta con i core spenti di default (l'immagine di prima resta sulla scheda) e il ramo resta come prova. È quello che hai deciso per R0542 ("unisci a main al congelamento") e il metodo di R0539.
**Risposta suggerita:** *"Q3: sì."*

## Q4 - L'immagine C non stampa il blocco `cores:`

**Di cosa si tratta.** Nelle immagini H, W e K la riga di stato ha in fondo un blocco `cores:` con i contatori delle attese (`fqw`, `ww`, `mw`...). ADR-0081 ha deciso che l'immagine C **no** (nel codice c'è scritto: "H, W and K, never image C"). Quindi, nell'immagine che si spedisce, **non si vedono** le attese del core 0: se una "coda piena" capitasse davvero, lo vedresti solo se si bloccasse (compare una riga `FATAL ... wait=fq` e la macchina si ferma con un nome), non come numero.
**Come si vede allora che il core 1 lavora?** Dal contatore `wk` (sveglie del core 1), già nella riga di stato: oggi `wk=3/2/1` su ogni riga; nelle catture K il primo numero sale di 74–79 mila ogni 5 secondi su *Capricorn One* (almeno 12 mila su *State of the Art*) e gli altri due restano `2/1`. È il testimone che uso nelle regole di validità.
**Le strade.** Accettare così, oppure aggiungere un blocco compatto a C (si tocca `guest.c`, si cambia l'inventario di ADR-0072 D9 per l'immagine che si spedisce, e si allunga la riga di stato su un filo che R-UART-RX-DAMAGE mostra danneggiato dopo qualche minuto).
**Propongo di accettare.** Il tuo "riduci al minimo le evidenze di boot"; K e H sono gli strumenti; un'attesa non può restare silenziosa (finisce o si ferma con un nome).
**Risposta suggerita:** *"Q4: accetto."*

## Q5 - La seduta

**Di cosa si tratta.** È la tua seduta, come sempre. Il metodo è quello di R0539, con tre titoli e in più la prova di Workbench:
 - **Sei avvii di confronto**, nell'ordine S F F S S F (S = l'immagine di oggi, F = la nuova): *State of the Art* S poi F (fino a `t=180`), *Capricorn One* F poi S (fino a `t=205`), *Workbench 1.3* (`Wb13_1.adf`, quello di R0540) S poi F (fino a `t=200`). Mani in tasca.
 - **La prova delle scritture su Workbench** (quella di R0531): un'immagine C con il disco `wbtest.adf` (il Workbench che crea da solo dieci cartelle). Avvio 1: fino a `t=255`, spegni, copi il file della scheda sul PC; avvio 2: riaccendi con la scheda com'è, Workbench deve tornare al desktop. Io controllo le cartelle (33, nessun errore), il contatore `gen` (26, come sul PC) e che al secondo avvio non scriva nulla.
 - Circa 45 minuti in tutto. R-UART-RX-DAMAGE: stessi tempi di stop delle sedute già fatte; una cattura danneggiata si ripete.
 - **Facoltativo, fuori dalla regola:** un minuto di *Bubble Bobble* e uno di *MonkIsla* con l'immagine nuova. Non sono mai partiti con i core sulla scheda e il flip li riguarda; si giudica solo "nessun `FATAL`, nessun `WARNING`".
**Propongo** gli otto avvii e i due facoltativi.
**Risposta suggerita:** *"Q5: otto avvii e i due facoltativi."*

## Q6 - La regola per giudicare la seduta

**Di cosa si tratta.** La regola di R0539 diceva "va bene se non cambia niente" (±1 punto di `ratio`, ±2 % di cicli). Qui ci aspettiamo che **migliori**: K ha misurato che sul tratto più pesante di *Capricorn One* la linea di core 0 scende da 127,3 mila a 80,6 mila cicli, sotto la soglia del tempo reale (96.450). Con la regola vecchia un miglioramento finirebbe nel "tier 2: lo porta a Francesco".
**Propongo una regola a senso unico**, con la stessa macchina di R0539:
 - **Tier 1 (passa):** nessuna finestra peggiora (`dR ≥ −1,0` e `dC ≤ +2,0 %` in tutto l'insieme e in ogni blocco di 5) **e** l'effetto c'è (mediana di `ratio` della F ≥ 99 in tutto l'insieme e in ogni blocco).
 - **Tier 2 (a te, mai accettato dalla sessione):** niente peggiora ma l'effetto è inferiore alla previsione, oppure un peggioramento spiegato dalla "lotteria del layout".
 - **Tier 3 (stop):** peggiora e non si spiega. Mi fermo, chiamo l'indagine approfondita (Fable) per quel solo fatto, e il default resta spento.
 - **Regole di validità:** banner con ` smp-cores=on` e nient'altro; una sola riga `[SMP]` con `core0-fp=ok`; nessun `WARNING`/`FATAL`/`[FAIL]`; `wk` del core 1 che sale di almeno 1.000 a finestra (il minimo osservato in K è 12.494; oggi è 0); `throttled` sempre 0; **i valori della macchina nella riga di stato identici ad ogni `t` tra S e F** (Q7); contatori dell'audio e del disco non peggiori.
I due numeri (99 e 1.000) sono miei: sono tuoi da cambiare.
**Risposta suggerita:** *"Q6: sì, con 99 e 1.000."*

## Q7 - Serve un confronto "scheda contro PC" (hash) anche per C?

**Di cosa si tratta.** La seduta (b) di R0542 ha confrontato la scheda con il PC campo per campo (12.610 righe uguali) ma con l'immagine H, non con C. C differisce da H per due cose: non ha lo strumento dell'hash e dichiara la **finestra di presentazione** (H no, perché l'hash prende le righe intere).
**Propongo di non farlo.** (1) Il codice dei core di C è identico, istruzione per istruzione, a quello di H (l'ho confrontato funzione per funzione). (2) Un confronto sui pixel veri di C richiede uno strumento nuovo. (3) C'è un controllo gratuito e specifico per C: **i valori della macchina nella riga di stato** (`frame`, `pc`, `dmacon`, `bplcon0`, `color00`, `dsk`, `chng`, `gen`) devono essere identici a ogni `t` tra S e F. Ho provato lo stesso confronto sulle catture che abbiamo: **identici in tutte le finestre** tra l'immagine di oggi e le immagini K (41/41 e 37/37) e W (12/12), e tra il Reference e l'immagine di oggi su Workbench (41/41). (4) A Gate 4 rifaccio sul PC il confronto con l'Oracle (epsilon = 0) con i core accesi sui tre titoli.
**Quello che resta, e che è tuo da guardare:** se l'immagine sullo schermo e l'audio sono come prima. Lo scrivo come le tue parole, non come regola.
**Risposta suggerita:** *"Q7: no, basta il confronto delle righe di stato."*

## Q8 - R-FQ-BOARD: la "coda piena" a 256

**Di cosa si tratta.** Quando il core 0 produce lavori per Denise più in fretta di quanto il core 1 li consumi e la coda (256 posti) si riempie, il core 0 aspetta. Sulla scheda questa attesa è stata provata **solo con la coda ridotta a 32** (immagine W: 138.175 attese, risultato identico al PC). A 256 nessun titolo ci arriva (il passo più lungo di *State of the Art* è 199 righe). La riga R-FQ-BOARD dice di rileggerla il giorno del flip. La via di chiusura scritta è la ROM sintetica di R0522 (un passo di 585 righe).
**Cosa ho trovato.** (1) La costruzione **rifiuta qualunque ROM che non sia la Kickstart 1.3 originale**: nessuna immagine può avviare la ROM sintetica; servirebbe un'opzione nuova. (2) L'immagine C non mostra `fqw`: per leggerlo serve H. (3) L'attesa ha un tempo massimo e, se il core 1 si fermasse, la macchina si ferma con una riga `FATAL ... wait=fq` (un arresto con nome, non un errore silenzioso). (4) Il codice che dipende dalla profondità è lo stesso a 32 e a 256 (cambia solo una costante).
**Le strade.** (A) uno strumento nuovo: un'opzione che ammette la ROM sintetica nell'immagine H e una seduta a 256; (B) un censimento sul PC del passo più lungo dei titoli che hai; (C) una chiusura argomentata e la riga ridotta a "solo trigger" (un titolo o una prova con un passo di 256 righe o più sulla scheda, un cambio di profondità, un `FATAL ... wait=fq`).
**Propongo (C)**, con (B) gratis se lo vuoi. Il flip non cambia né il codice né la profondità; l'attesa è provata sulla scheda a 32 e sul PC a 256 (passi di 585 e di oltre 1.155 righe); (A) aggiunge al sistema di costruzione una porta per ROM diverse per un percorso che nessun titolo tuo raggiunge. Se vuoi la certezza, (A) è una release sua dopo il flip, su H.
**Risposta suggerita:** *"Q8: C."* (o *"Q8: C più B"*, o *"Q8: A"*)

## Q9 - R-CORES-ONVIEW: i controlli che descrivono l'immagine di default

**Di cosa si tratta.** Il controllo `check_component_observation.sh` legge i sorgenti in due "viste": una con i core spenti (che descrive "l'immagine di default") e una con **tutte** le opzioni dei core accese insieme (l'unione di H, W e K; riga (7c)). Dopo il flip, "l'immagine di default" è C, e l'unione dice di più di quello che C ha davvero (alcune letture sono dichiarate solo per H, W e K): una lettura nuova aggiunta a C ma già dichiarata per H/W/K passerebbe.
**Le strade.** (a) cambiare solo le parole ("ogni immagine di default"), lasciando la logica; (b) promuovere alla lettera la lista dei core nella vista di default, cambiando il testo delle regole R16 e R18 (il tipo di modifica che rifiutasti a R0532 Q2b e accettasti una volta a R0542); (c) una **riga nuova (7d)** che legge la regola R16–R19 in una terza vista con acceso **solo** `AM_CORES` (cioè C) e pretende esattamente la parte "C" della lista di ADR-0081 D17.4.
**Propongo (c).** Rende l'inventario dell'immagine che si spedisce esatto, senza toccare il testo di R16–R19; costa una riga in più con i suoi mutanti. (a) va bene se vuoi la modifica più piccola; allora l'inventario dell'immagine spedita resta "l'unione".
**Risposta suggerita:** *"Q9: c."*

## Q10 - Serve un ADR?

**Di cosa si tratta.** Il flip cambia cosa sono le immagini che si spediscono e tocca frasi ratificate in ADR-0079 (D2.11), ADR-0080 (D1.4, D2.5), ADR-0081 (D6, D17, A1.D18.4), ADR-0078 (D1, D2) e ADR-0072 (D9); e ha decisioni sue (il default calcolato, la regola della seduta, la riga (7d)).
**Propongo un ADR-0082 breve** (come R0539 con ADR-0078), scritto al Gate 1, rivisto "alla cieca" al Gate 2, ratificato da te. Alternativa: un Emendamento A2 a ADR-0081; funziona per le prime frasi ma non è la casa naturale della regola di seduta.
**Risposta suggerita:** *"Q10: ADR-0082."*

## Q11 - Il perimetro, e la velocità rispetto al Reference

**Di cosa si tratta.** Il perimetro più piccolo possibile è nella sezione 10 della ricerca: il default calcolato, i pochi aggiustamenti ai controlli congelati (la catena delle modifiche dichiarate di `CMakeLists.txt`, il limite di `.bss` del controllo dell'immagine che oggi darebbe errore su C: 9.075.112 byte contro 8.388.608), la riga (7d), uno script di regola, uno script di costruzione, l'ADR, la seduta. **Fuori:** la seduta di chiusura del milestone (C contro il Reference: ADR-0081 la nomina e non la decide), un blocco `cores:` in C, un hash dei pixel, immagini con ROM sintetica, il GIC, `src/machine`, `main.c`, `guest.c`, il Roadmap e il Manifesto.
**Propongo di tenerla fuori.** Dalle catture di questa seduta (C sui tre titoli) e da quelle di R0540 (il Reference) si potrebbe poi ricavare il confronto di chiusura, se lo vorrai; ma questa release **non dichiara nessuna velocità rispetto al Reference**.
**Risposta suggerita:** *"Q11: fuori."*

## Q12 - Modello e revisore

**Di cosa si tratta.** Regola 13: si passa a Opus solo se il Gate 0 trova architettura nuova o stato nuovo della CPU. Qui no: si accende un meccanismo già ratificato e provato (H, W, K) con una riga di default, una regola di seduta e una riga di controllo, tutte di forme già viste (R0539 e R0542). **Gate 0–5 su Sonnet**; Fable solo per un fatto preciso del Gate 4 (un tier 3, o un `FATAL` la cui causa è comportamento della macchina). La revisione "alla cieca" di ADR-0082 al Gate 2 su Sonnet è una deviazione registrata dall'agente `gate-architecture-review` (che di norma usa Opus), come a R0539.
**Propongo di sì.** Se preferisci Opus per il Gate 2, dillo.
**Risposta suggerita:** *"Q12: sì, Sonnet."*

---

**Tutte le risposte suggerite in una riga:**
*"R0543: Q1 sì, solo l'immagine vera, le tre varianti spente; Q2 a; Q3 sì; Q4 accetto; Q5 otto avvii e i due facoltativi; Q6 sì, con 99 e 1.000; Q7 no, basta il confronto delle righe di stato; Q8 C; Q9 c; Q10 ADR-0082; Q11 fuori; Q12 sì, Sonnet."*
