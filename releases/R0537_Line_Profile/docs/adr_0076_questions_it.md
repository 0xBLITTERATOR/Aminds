# R0537 — Line Profile: le domande per Francesco (ADR-0076, revisione 2)

*Riassunto in italiano semplice, scritto il 2026-10-10 dopo la prima revisione cieca (Gate 2, tentativo 1: "PASSA CON CONDIZIONI", nessun difetto bloccante). Il testo tecnico completo è `docs/adr_0076.md` e `specs/line_profile.md`. Questo file non decide nulla: ti chiede due risposte.*

## Che cosa fa R0537, in breve

Il prossimo passo del progetto (R0538) deve rispondere a una domanda sola: **conviene spostare Denise su un altro core del Raspberry Pi, oppure no?** Per rispondere servono numeri veri, presi sulla scheda, che oggi non abbiamo: quanto costa, **riga per riga**, il lavoro del "processo bus" (il 68000, il Copper, il Blitter e il resto) e quanto costa il lavoro di Denise. R0536 ha già misurato quanto costa il passaggio da un core all'altro; R0537 misura il resto.

Come lo fa: aggiunge uno **strumento di misura** (si chiama "K-LP"), costruito sopra lo strumento di R0536. Prende il tempo, con il contatore di cicli del processore, all'inizio e alla fine del lavoro di Denise e di Paula, e a quello di visualizzazione e di svuotamento dell'audio. Poi somma e stampa i risultati sulla porta seriale, come già fa R0536. **R0537 non decide nulla**: i numeri vanno a R0538, che applica la tua regola (vai se il guadagno supera la barra e supera anche 1 + δ).

Tre cose da sapere:

1. **Le immagini normali non cambiano.** Con lo strumento spento (il normale) tutte le immagini sono identiche byte per byte a prima, compresa quella che hai usato nella seduta di R0536 (`509263cd…`). L'ho ricostruita da zero in questa revisione e coincide. Lo strumento esiste solo nell'immagine di misura K-LP.
2. **La macchina non se ne accorge.** Su 150 semiquadri di Kickstart 1.3, con lo strumento acceso, il flusso degli hash della macchina è identico a quello con lo strumento spento (46.800 barriere). Uno strumento che scrivesse nella macchina farebbe cambiare il risultato (prova di controllo: cambia davvero).
3. **Costa un po' di tempo, e lo misuriamo.** Con i conti rifatti (vedi sotto) lo strumento costa circa **l'1% della riga** (0,85–1,0%), e circa 0,011 sulla barra. Il costo viene misurato all'avvio sulla scheda e sottratto da R0538 (la tua risposta Q5 a).

## Che cosa è cambiato con la revisione cieca (le otto condizioni)

Il revisore cieco non ha trovato difetti bloccanti, ma otto cose da correggere. Sono tutte applicate. In parole semplici:

- **C1** — Il controllo del formato dell'output di K-LP non può "includere" quello di R0536 (non riuscirebbe a leggere la nuova riga di stato). Ora ne rifa le regole, come R0536 aveva fatto con R0535.
- **C2** — La regola che controlla chi chiama gli strumenti nel codice compilato era sbagliata sull'elenco dei chiamanti. Rifatta guardando l'immagine vera, e provata (con due prove che devono fallire, e falliscono).
- **C3** — Avevo stimato troppo poche misure per riga. Misurato sull'host: 46 passi per riga, **4,5 chiamate di Paula per riga** (non 2) e **1,4 svuotamenti audio per riga** (non 1/32). Quindi il costo dello strumento è circa il doppio di quanto avevo scritto (1% invece di 0,5%). La seduta stamperà i numeri veri.
- **C4** — Due frasi dell'ADR-0075 (D9 e D1.3) andavano annotate e non lo erano. Ora sì.
- **C5** — Una citazione sbagliata (ADR-0008) corretta; aggiunta la parte "quali principi del Manifesto tocchiamo".
- **C6** — Sei limiti dichiarati ora hanno una riga nel registro (proprietario R0538). Ne ho aggiunto uno nuovo e onesto: le chiamate dello strumento impediscono al compilatore di ottimizzare nello stesso modo, quindi il codice acceso non è "il codice normale più quattro chiamate". Misuriamo il codice "così come è distribuito, con le sue parentesi", non esattamente identico.
- **C7, C8** — Due relazioni di conteggio corrette (il numero di righe contate e le righe senza coppia ai bordi della finestra di misura).

## Domanda A-Q1 — ratifichi l'ADR-0076?

Ti chiedo di ratificare l'ADR nel suo insieme (decisioni D1–D10 e l'elenco delle annotazioni). Poiché il Manifesto (§6.3) riserva a te l'autorità sull'architettura, ti elenco **le sei cose che sono specificamente tue**, perché nulla venga ratificato per silenzio:

1. **L'eccezione E-LPROF nel file del modello `src/machine/am_bus.c`.** Sono **quattro chiamate-macro e sette righe aggiunte** (nessuna tolta), più un file nuovo `include/aminds/am_line_profile.h`. Con lo strumento spento le macro non diventano niente. L'eccezione ha una scadenza strutturale: se R0538 dice no-go viene cancellata; se dice go passa a *Components on Cores*; finisce comunque quando Denise lascia il core del bus. È la stessa forma di E-PROF, che hai già approvato ("Q4 sì"). *Raccomandazione: sì.* Motivo: è l'unico modo di misurare il codice come viene distribuito; l'alternativa (intercettare le funzioni dal lato HAL) si rompe in silenzio con la compilazione ottimizzata del progetto e cambia il codice misurato.
2. **La lettura "per valore" di quattro numeri del record chiuso** (`reset_only`, `n`, `n_words`, `serial`) dentro le macro. Servono a conoscere le dimensioni reali dei record e ad abbinare ogni riga alla sua coppia. Le quattro funzioni ricevono solo numeri semplici e **nessun puntatore**, quindi non possono scrivere nulla nel modello (una regola strutturale lo verifica). Il precedente c'è già: E-PROF etichetta ogni chiamata con una "classe" calcolata dallo stato della macchina. *Raccomandazione: sì, solo per E-LPROF, senza estenderlo ad altro.*
3. **Il "guscio" HAL attorno all'uscita video e la modifica della regola R16 (a).** Per cronometrare la visualizzazione, l'HAL mette un piccolo involucro che misura e inoltra la chiamata. È la prima volta che l'uscita video viene richiamata fuori da `src/machine`, quindi l'elenco chiuso di R16 (a) guadagna due voci (le due chiamate `on_line` e `on_frame` dell'involucro). L'involucro viene usato solo dallo svuotamento, mai dentro l'orologio della macchina. *Raccomandazione: sì.* Motivo: senza, non si separa il costo della visualizzazione, che serve al raggruppamento "g3" e "g4".
4. **Le cinque asserzioni modificate di due controlli già ratificati**: quattro del controllo di R0536 (B1, B7, B11, B12) e una di quello dei componenti (R16 (a)). Sono false "per costruzione" una volta che esiste lo strumento (per esempio B12 dice che `src/machine` è uguale alla base; ora ci sono sette righe in più, che un'altra regola fissa esattamente). Restano asserzioni sulle immagini K-BAR. Le modifiche si fanno nel rilascio di codice (Gate 3). *Raccomandazione: sì.*
5. **L'output sulla console** delle immagini K-LP: due righe `[LP]` all'avvio, un campo ` lp:` nella riga di stato (circa +330 caratteri) e sei righe `[LP]` dopo ogni riga di stato. Solo nelle immagini K-LP, mai in quelle distribuite. È la stessa classe di output di R0536. Rischio noto: più dati sulla seriale (il difetto R-UART-RX-DAMAGE è tuo); la capture di *Capricorn One* a t=205 s è al limite. *Raccomandazione: sì.*
6. **La regola di accettazione della seduta** (D9): solo validità, dichiarata prima; in particolare, se la coda di una cattura è danneggiata (L7) le finestre prima del danno restano valide, e la tolleranza di chiusura dei conti è lo 0,2%. *Raccomandazione: sì.* Motivo: una regola che si può far fallire dal solo cavo seriale proverebbe l'adattatore USB, non lo strumento.

**Nuovo in questa revisione, per trasparenza**: l'ADR annota anche due frasi dell'ADR-0075 che prima non nominava: D9 (la lettura del contatore ha ora un secondo chiamante, `smp_lprof.c`) e D1.3 (il controllo B11). Sono annotazioni, non cambiano nessuna decisione.

**Raccomandazione complessiva A-Q1: sì.** Motivo: le immagini normali restano identiche, la macchina non cambia (provato), il costo dello strumento si misura e si sottrae, e senza questi numeri R0538 non può decidere nulla.

## Domanda A-Q2 — registriamo la lunghezza usata dell'elenco di Paula?

Il record di una riga contiene un elenco di Paula. Registrare quanto ne viene usato in ogni riga (R-BAR-PAULA) richiederebbe di far leggere a un secondo punto di `am_bus.c` un campo di Paula (`pa_n`), e di **modificare una regola già ratificata** (R15 (f): quel campo oggi è nominato esattamente una volta).

- **(a) Non registrarla** (la bozza): R-BAR-PAULA resta "deciso" (come hai già scelto con R0536, "A-Q2 a"), nessuna regola viene modificata, e R-BAR-RECSIZE si chiude comunque con le dimensioni esatte dei record di Denise.
- **(b) Registrarla**: dimensione di Paula esatta, ma si tocca R15 (f) e si riapre la tua decisione di R0536.

**Raccomandazione: (a).** Motivo: l'elenco di Paula è al massimo il 3,6% del record che R0536 già legge, nessuna decisione di R0538 dipende da quella cifra, e una regola ratificata non va cambiata per un numero che nessuno chiede.

## La frase di ratifica

Se sei d'accordo con le raccomandazioni, basta:

> **R0537: A-Q1 sì, A-Q2 a**

(Se vuoi rispondere diversamente a una delle sei voci di A-Q1, dimmi quale: l'ADR si ratifica a pezzi solo se lo dici.)

## Che cosa succede dopo

1. **Se ratifichi**: il Gate 3 scrive il codice (le sette righe, il file nuovo, l'unità HAL, i controlli strutturali con 61 mutanti e i test) e mostra di nuovo l'identità byte per byte delle cinque immagini normali.
2. **La seduta sulla scheda è solo tua** (come sempre, regola del CLAUDE.md): quattro avvii di tre kernel dalla stessa sorgente — *State of the Art* due volte (fino a t=180 s), *Capricorn One* una volta (fino a **t=205 s**) e *Workbench 1.3* una volta (fino a t=180 s). Il foglio di istruzioni sarà in italiano e arriva prima della seduta, al Gate 4.
3. **Non ho eseguito, né simulato, nulla sulla scheda.** Tutto quello che ho verificato in questa revisione è sull'host (costruzione di K-LP, immagini normali, flusso degli hash, aritmetica dei contatori, forma dell'output).

## Che cosa non ho verificato

- I **costi veri sulla scheda** (≈ 1% della riga, ≈ 0,011 sulla barra) sono una stima ricavata dalla misura di R0536 (80 cicli per coppia di letture); la misura vera la fa la seduta, con i numeri stampati.
- Il numero di **svuotamenti audio e di chiamate di visualizzazione per riga** è dedotto (46 passi per riga ÷ 32; circa una riga visualizzata per riga): sull'host non ci sono l'involucro video né lo svuotamento. La seduta stampa i valori veri.
- Le regole sull'immagine compilata (LP13) sono provate su una costruzione di prova, non ancora scritte come test definitivo: è compito del Gate 3.
