# R0542 - Domande per Francesco (in parole semplici)

Siamo al terzo passo di *Components on Cores*. R0541 ha costruito sul PC il meccanismo che porta Denise (quella che disegna lo schermo) sul core 1: è congelato e provato. R0542 è la **metà "scheda"**: il programma che gira davvero sul core 1 della Raspberry, le due sedute tue (la seduta "hash", che controlla che i pixel siano giusti, e la seduta del **tripwire**, il filo di sicurezza che può rimandare tutto il lavoro a te) e gli strumenti che servono.

Questo è il Gate 0: ho solo letto, misurato e scritto. Non ho toccato il codice del progetto, né la scheda, e non ho fatto commit. Ho però costruito **in una cartella di prova fuori dal progetto** (poi cancellata) quattro versioni dell'immagine per la scheda, senza mai avviarle, e le ho guardate con gli strumenti del compilatore. Da lì sono usciti diversi fatti che il testo ratificato non vedeva. Qui sotto ci sono 6 decisioni che spettano a te. Per ognuna: di cosa si tratta, cosa propongo, perché, e una riga di risposta che puoi copiare.

Il documento completo è `R0542_Denise_Core1_Board.md` (le domande) e `docs/gate0_research.md` (la ricerca, con i numeri e le fonti). Il controllo delle citazioni (`docs/sources/verify_quotes.sh`) dà "ALL QUOTATIONS PRESENT", 139 controlli.

**In una frase.** Quasi tutto è già deciso da ADR-0079 e ADR-0080; a R0542 resta da costruire. Ma leggendo il codice e provando il collegamento ho trovato **sei cose che il testo ratificato, così com'è scritto, non riesce a fare** (le spiego nelle domande 3, 4 e 5 e nelle righe qui sotto), e quindi serve una decisione tua prima di scrivere il progetto.

Le sei cose in breve:
 1. Il testo dice che il programma del core 1 "misura ogni singolo lavoro di Denise", ma il core 1 esegue **tutti i lavori in coda con una sola chiamata** (fino a 229 in un passo): misurerebbe 7 millisecondi invece di 50 microsecondi (domanda 4).
 2. Il trucco usato sul PC per infilare una misura in ogni lavoro (`--wrap`) **non funziona** sul collegamento della scheda (che usa `-flto`): l'ho provato, copre solo una parte delle chiamate (domanda 4).
 3. La condizione del "dormi finché non c'è lavoro" scritta in ADR-0080 (`b.ne`) farebbe **girare a vuoto il core 1 per tutta la durata dei campi "S"** dell'immagine tripwire, disturbando proprio il controllo con cui si misura. Basta cambiarla in `b.hi` (provato sul PC).
 4. Nell'immagine hash i colori delle righe verrebbero **tagliati** dalla "finestra di presentazione", quindi la riga `[BF]` non potrebbe mai coincidere con quella del PC, nemmeno con un core 1 perfetto: bisogna non dichiarare la finestra in quell'immagine.
 5. Due misure che ADR-0079 chiede come "registrate" (la latenza del core 1 quando è occupato, e i cicli che il core 0 spende a consumare le righe) **non hanno uno strumento** senza toccare la macchina (domanda 3).
 6. L'immagine "con attese forzate" non ha un'opzione di compilazione né un programma (domanda 5).

---

## Q1 - Serve un ADR-0081, o basta una specifica?

**Di cosa si tratta.** ADR-0080 ha deciso il meccanismo e ha elencato cosa lascia a R0542 (D15), ma restano da scrivere: la forma esatta delle righe che l'immagine stampa (il blocco `cores:` nella riga di stato, la riga `[BF]`), la "cella" dove il core 1 mette i suoi contatori, il contratto delle due funzioni per il contatore di prestazioni (PMU) del core 1, l'immagine con attese forzate, e una modifica alla grammatica di ADR-0070 ("R0542 la modifica quando costruisce la riga"). Inoltre ho trovato quattro punti dove una frase ratificata non si può costruire come scritta (vedi sopra), e le nuove righe stampate dalle immagini di misura sono sempre state ratificate come annotazione di ADR-0057 D6.0.
**Propongo (a).** Un **ADR-0081 breve**, scritto al Gate 1, che **non decide niente di ciò che ADR-0079/0080 hanno già deciso**: raccoglie ogni aggiunta in un elenco che ratifichi in blocco (come hai fatto per le 44 di ADR-0080) e modifica o annota ADR-0070 D4, ADR-0057 D2 e D6.0, ADR-0079 D5.5 e ADR-0080 D4.4, D12.1, D15.1.
**Alternativa (b).** Solo una specifica sotto ADR-0080, con le frasi ratificate che cambiano elencate nel documento della release perché tu risponda.
**Perché (a).** Il progetto ha sempre modificato le frasi ratificate nell'ADR che le contiene (ADR-0068 A1 per ADR-0070; ADR-0072 A1 e A2), e le grammatiche degli strumenti stanno in un ADR (ADR-0075, ADR-0076). Con (b) funziona, ma ogni frase cambiata resta ratificata da una tua risposta che non è attaccata alla frase. Il Gate 2 avrebbe anche una domanda semplice da verificare: "ADR-0081 va oltre D15 di ADR-0080?".
**Risposta suggerita:** *"Q1: a."*

## Q2 - Come tagliare R0542, e cosa si unisce a `main` e quando

**Di cosa si tratta.** ADR-0080 D15 mette tutto in R0542: il programma del core 1, i controlli sul binario, le opzioni, l'immagine hash con la seduta (b), l'immagine tripwire con la seduta (c). Tu avevi scelto "due release" (R0541 e R0542) e scartato la terza. Adesso, con quello che ho trovato: l'immagine tripwire è la parte nuova più grande (lo strumento, il cambio S/P, lo script di giudizio, le funzioni PMU); e se la seduta (b) fallisce, la (c) non si fa.
**Le strade.**
 - **(S-1)** Una release, un ramo, **il Gate 3 in due parti ordinate**: A = programma, controlli, opzioni, immagini hash e "attese forzate", riga `[BF]`, `board_compare.sh`, foglio per la seduta (b); B = immagine tripwire, strumento, script, foglio per la seduta (c). Puoi fare la seduta (b) quando la parte A è pronta, prima che la B sia finita. Numerazione e registro non cambiano.
 - **(S-2)** Due release: R0542 = parte A e seduta (b); R0543 = tripwire e seduta (c). Si rifanno la riga del registro e D15, e c'è una release in più da attraversare.
 - **(S-3)** Una release, un Gate 3 solo, tutte le immagini pronte prima di qualunque seduta (come ratificato, alla lettera).
**Cosa si unisce, e quando (come per R0539, "ramo").** Il lavoro sta su un ramo `r0542-gate3` spinto su GitHub, a partire da `main`. **Niente si unisce prima che la seduta (b) risulti uguale** (ADR-0079 D4: l'eliminazione del divieto "hash + sottosistema SMP" è l'unica modifica che una seduta può smentire; se non passa, il divieto torna). Tutto il resto è dietro l'opzione `AMINDS_SMP_CORES`, spenta di default, quindi le immagini di default restano identiche byte per byte (lo dimostro con `cmp`) e nulla impedisce di unire prima: **se e quando lo decidi tu**. Il codice dell'immagine tripwire si può unire dopo la seduta (c), sia che il tripwire passi sia che si fermi. **Accendere cores di default non lo fa mai la sessione**: è un atto tuo, dopo che passano le due sedute.
**Propongo (S-1).** **Perché:** ordina il rischio (la seduta di correttezza può venire per prima) senza il costo di una terza release. S-2 è coerente e compra solo una seduta anticipata al prezzo di rifare il registro. S-3 è il piano ratificato e mette il lavoro dell'immagine tripwire prima di una seduta che potrebbe smentire il programma.
**Risposta suggerita:** *"Q2: S-1."*

## Q3 - Due misure "registrate" non hanno uno strumento senza toccare la macchina

**Di cosa si tratta.** ADR-0079 D5.5 e la riga del tripwire chiedono di registrare (non di giudicare) due cose: **la latenza del core 1 "occupato"** (`x_d`: quanto passa da quando il core 0 pubblica un lavoro a quando il core 1 se ne accorge) e **i cicli che il core 0 spende a consumare le righe**. Per la prima serve l'istante di pubblicazione; nel progetto R0536 lo trasportava dentro il messaggio, ma la coda di Denise trasporta solo il numero di serie e la macchina non ha un punto dove il core 0 possa timbrare (gli strumenti E-LPROF che lo facevano li ha cancellati R0541). La seconda sta dentro `am_machine_step`, che il collegamento fonde in un blocco unico.
**Le strade.**
 - **(a)** Accettare al loro posto ciò che l'immagine tripwire può leggere **senza toccare la macchina**: sei contatori di eventi del core 0 per classe e per riga (tra cui `l1d`, che chiude R-FLIP-L1D), il ritardo `pub - replayed_serial` a ogni confine di campo, i contatori delle attese in tick (`fqw`, `ww`, `mw`: il costo che lo stato del core vicino impone al core 0), i cicli occupati e gli eventi di scrittura del core 1 per ogni lavoro, e `T_P - T_S`. R-LPROF-BESIDE si chiude con `T` e i contatori delle attese, e la sostituzione la scrive ADR-0081.
 - **(b)** Autorizzare un timbro di pubblicazione e un'inquadratura del consumo righe dentro `src/machine` (una nuova eccezione con nome, del tipo E-LPROF): disturberebbe il percorso caldo del core 0, cioè proprio il `T` che il tripwire legge.
 - **(c)** Lasciar cadere le due misure e scrivere R-LPROF-BESIDE come "non risposta".
**Propongo (a).** **Perché:** le due misure servono a sapere se lo stato del core vicino costa qualcosa al core 0; i contatori delle attese e `T` misurano quel costo direttamente, mentre (b) mette uno strumento dentro la misura che deve servire. Le regole di passaggio non cambiano: sono letture "registrate, non giudicate".
**Risposta suggerita:** *"Q3: a."*

## Q4 - Come misurare ogni singolo lavoro di Denise (D15.1 non si può costruire come scritto)

**Di cosa si tratta.** ADR-0080 D15.1 dice che il programma dell'immagine tripwire "inquadra ogni replay con le due funzioni PMU". Ma la funzione `am_cores_worker_run` esegue **tutti i lavori in coda con una sola chiamata** e poi ritorna; un passo può accodarne 229, che sono **7 millisecondi** di lavori contro la regola "un singolo lavoro sopra 1 ms è un difetto". Il trucco del PC, `--wrap` di `am_denise_replay` (ADR-0080 D2.3, Alternative 15), **non funziona con `-flto`** sul collegamento della scheda: l'ho provato sull'immagine vera, la chiamata del core 1 lo aggira e un'altra chiamata no (copertura parziale e silenziosa). Se si compila `am_cores.c` senza LTO funziona, ma allora avvolge anche il lavoro che il core 0 fa da solo nei campi S, e la cella del core 1 avrebbe due scrittori. Anche le attese forzate della seduta (b) hanno bisogno dello stesso punto.
**Le strade.**
 - **(i)** Inquadrare l'intera esecuzione (nessuna modifica; ma legge un "difetto" a ogni passo con cambio di campo, e non dà il caso peggiore).
 - **(ii)** `--wrap` con `am_cores.c` senza LTO, un controllo di quale core sta chiamando e una cella per core.
 - **(iii)** Una macro-gancio dentro `am_cores_worker_run`, sotto una nuova definizione (il tipo di strumento che ADR-0079 D6 ha ritirato).
 - **(iv)** Una funzione **in più**, `am_cores_worker_step(c)`, in `src/machine/am_cores.c`: esegue **un** lavoro e ritorna 1 (0 se non ce n'è); `am_cores_worker_run` diventa il suo ciclo (i test del PC di R0541 non cambiano). I programmi dell'immagine tripwire e di quella con attese forzate chiamano `am_cores_worker_step` nel loro ciclo e inquadrano o ritardano ogni chiamata.
**Propongo (iv).** **Perché:** non serve `--wrap`, né controllo del core, né gancio; non tocca `am_bus.c` né `am_denise.c`; mantiene la regola W2 (una sola `bl` verso una funzione C che chiama solo funzioni della macchina). Tocca una funzione di un file congelato di R0541 e modifica ADR-0080 D4.4 ("l'unica funzione del worker") e D15.1: per questo è tua. Separatamente il Gate 1 metterà nell'elenco **compilare `am_cores.c` senza LTO** in tutte le immagini cores (così la coppia di istruzioni del lucchetto sta in `am_lock_take` e basta, e la regola W9 diventa un elenco fisso): una scelta di compilazione che ratifichi con il resto.
**Risposta suggerita:** *"Q4: iv."*

## Q5 - L'immagine con attese forzate: una terza opzione di compilazione

**Di cosa si tratta.** La seduta (b) prevede due avvii in cui il core 1 è reso volutamente il più lento, con un ritardo da un generatore fisso prima di ogni lavoro (ADR-0080 D14), validi solo se nella cattura le attese `fqw` e `ww` risultano maggiori di zero ("una coppia che non ha mai atteso non vale: INVALIDA, non è un passaggio"). ADR-0079 dice "il progetto è di ADR-0080" e ADR-0080 D2.4 nomina esattamente **due** opzioni (`AMINDS_SMP_CORES`, `AMINDS_CORES_K`) "così che nulla venga inventato dopo": l'immagine con attese forzate non ha né opzione né programma.
**Le strade.**
 - **(a)** Una terza opzione **`AMINDS_CORES_FORCE_WAIT`** (richiede `AMINDS_BOARD_HASH` e `AMINDS_SMP_CORES`; rifiutata con `AMINDS_CORES_K`) e un programma che aspetta sul contatore a 54 MHz per `lfsr % 4.697` tick prima di ogni lavoro. 2^17 cicli sono 4.696,2 tick: il ritardo va da 0 a 131.065 cicli, media 43,5 µs, 1,36 volte un lavoro misurato: il core 1 è il più lento, le attese partono. Il banner dice `cores-fw=on`.
 - **(b)** Il ritardo letterale in cicli: servirebbe il contatore di cicli acceso sul core 1 in un'immagine che altrimenti non ha PMU.
 - **(c)** Lasciar cadere la coppia e provare le attese solo sul PC (le ha già provate).
**Propongo (a).** **Perché:** un tick vale 18,5 ns, risoluzione più che sufficiente per una media di 43 µs; non usa la PMU; la coppia è una regola di passaggio che hai ratificato e (c) toglie l'unica prova delle attese sulla scheda. Nello stesso elenco, per il tuo "sì" al Gate 1: i tre rifiuti in più (opzione senza immagine hash o con tripwire; `cores` senza ROM Kickstart, perché "un'opzione dimenticata non deve non fare niente in silenzio", come disse R0536). A proposito: ADR-0080 D2.4 elenca **sette** rifiuti, non sei come dicevano i riassunti.
**Risposta suggerita:** *"Q5: a."*

## Q6 - Il modello

**Di cosa si tratta.** Gate 2 e 3 su Opus (il 2 è la revisione "alla cieca" di ADR-0081 e della specifica, probabilmente più di una volta; il 3 è l'implementazione, in due parti), Gate 0, 1, 4, 5 su Sonnet, Fable solo per un caso preciso; oppure tutto Sonnet con un solo Gate 2 su Sonnet (come R0538 e R0539).
**Propongo: Opus per Gate 2 e 3.** **Perché** (regola 13): è la prima volta che il C gira su un core secondario sotto regole controllate da una scansione del binario; la prima volta che si programma la PMU del core 1; la prima volta che il lucchetto e la sveglia del core 1 girano sul vero A72; e il filo di sicurezza (tripwire) dipende da uno strumento senza precedenti. È una conferma: la decisione è già scritta, come per R0540 e R0541.
**Risposta suggerita:** *"Q6: Opus."*

---

**Tutte e sei in una riga, come le raccomando:** *"R0542: Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus."*
