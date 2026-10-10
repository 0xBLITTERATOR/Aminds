# R0538 Go/No-Go — riassunto per Francesco: la domanda A-Q1

Data: 2026-10-10. Questo foglio è scritto per te, senza gergo dove si può. Non decide nulla: serve a farti ratificare il **metodo** (domanda A-Q1) prima che il calcolo venga eseguito "a verbale". La **decisione** (go o no-go) è un'altra cosa, resta tua e viene presa più avanti, con le tue parole.

Riferimenti: `docs/adr_0077.md` (revisione 2), `specs/go_no_go_computation.md` (revisione 2), `R0538_Go_No_Go.md`, e la revisione cieca `docs/gate2_blind_review_1.md`.

## 1. Che cos'è il go/no-go

La Roadmap chiede, per chiudere *SMP Substrate*, una sola cosa: **conviene far lavorare più core del Raspberry Pi 4 sulla stessa riga video dell'Amiga?** Se non conviene, il percorso si ferma qui "con un numero onesto". Se conviene, si apre *Components on Cores*.

Il criterio è quello che hai dato tu in R0533 Q4, con una stretta che hai approvato in R0538 Q1: serve un **guadagno G** (quanto più in fretta si fa una riga, dividendo il tempo di oggi per quello ottenuto con più core) che sia:

- abbastanza grande da stare dentro il tempo reale di una riga PAL (96.450 cicli, cioè 64 microsecondi), e
- più grande di 1 anche dopo aver sottratto l'incertezza δ.

La stretta rispetto al tuo Q4: δ si toglie **da entrambe** le condizioni, non solo dalla seconda.

## 2. Cosa dicono i numeri

Sul tratto più pesante dei tre titoli (*Capricorn One*, a t = 195 s):

| voce | valore |
|---|---|
| G (il guadagno stimato) | **1,648** |
| soglia da superare (il "bar") | **1,306** |
| incertezza δ | **0,149** |
| G − δ | **1,499** (contro 1,306 e contro 1) |
| margine in cicli | 20.018 cicli per riga, cioè **almeno il 20,8 % della riga** (il 26,2 % del tempo calcolato) |

Quindi, con la regola come l'hai approvata, la raccomandazione uscirebbe **GO**, e con ampio margine: nessuna delle 122 finestre da 5 secondi dei tre titoli supera la soglia.

Tre cose da sapere sull'affidabilità:

- **Ricalcolato da un revisore indipendente.** Un revisore "cieco" (un'altra sessione, Sonnet, che non ha visto la mia conclusione) ha rifatto tutti i conti dalle quattro catture con un suo programma: tutto torna, tranne le ultime cifre di una riga di una tabella di controllo (1,6514 invece di 1,6513), già corretta. Non ha trovato difetti bloccanti.
- **G è composto, non misurato.** Non esiste ancora una macchina con Denise su un altro core. G è costruito da misure fatte *sul core 0 da solo*, da una misura del costo della sincronizzazione con un "operaio" che dorme, e da un modello matematico. È una stima fatta bene, non un cronometro. Il primo vero cronometro sarà la prima release di *Components on Cores* che mette Denise su un core.
- **δ non è solo statistica.** I primi sette pezzi di δ sono incertezze misurate (valgono 0,051). L'ottavo pezzo (0,098, cioè il **65 %** di δ) è una **riserva prudenziale**: il 6,3 % della riga, preso dalla variabilità che si era vista tra due immagini diverse dello stesso sorgente (R0460). È un'ipotesi usata come ordine di grandezza, non una misura. Va nella direzione prudente (rende più difficile il go). Lo dico apertamente perché va oltre le parole "incertezza di misura" del tuo Q4.

## 3. Cosa resta non misurato, e il tripwire

Non misurato, dichiarato tale: la **scrittura** di un vero core Denise, un core "freddo" o già occupato, il clock con due core sotto carico, il comportamento della cache L2 con molte scritture. Il modello dice che l'insieme di questi costi potrebbe arrivare a 20.018 cicli per riga prima di rovesciare il risultato, o che il costo di Denise sull'altro core dovrebbe crescere di 1,85 volte: margini larghi, ma **non una prova**.

Per questo il go, se lo darai, porta il **tripwire** che hai approvato in Q6: alla prima release di *Components on Cores* che mette Denise su un core, misurata sulla scheda e con un controllo nella stessa immagine, la fase più pesante deve stare entro 96.450 cicli per riga, con `throttled` = 0, registrando anche la scrittura e il costo su un core occupato. Se non ci sta, il milestone torna a te. In questa revisione ho aggiunto che quella misura deve registrare anche **come varia il tempo da un campo all'altro** (mediana, 95° percentile, caso peggiore): le catture di oggi contengono solo medie su 5 secondi, quindi questo non si può sapere dai dati che abbiamo.

Nota di onestà: il metodo è stato scritto **dopo aver visto** un'anteprima del risultato (come per "L3: a"). Lo mitigano tre cose: ogni componente è definita da ciò che misura; il rapporto stampa il verdetto in tutte le varianti (anche con δ = 0 e con δ pari al margine); e tu approvi il metodo prima che il calcolo sia eseguito a verbale.

## 4. La domanda A-Q1: ratifichi il testo del metodo?

La domanda, in italiano semplice: **ratifichi D1–D5 e D7 dell'ADR-0077 così come sono scritti**, comprese tutte le aggiunte che la bozza ha fatto rispetto a ciò che hai approvato in Q1? (D6 è lo spazio vuoto per la tua decisione: non si ratifica ora.)

La revisione cieca ha notato che la prima bozza elencava solo 3 aggiunte su 11. Ecco tutte e undici, ognuna con la mia raccomandazione e il motivo.

1. **(i) Segnale "INCONCLUSIVE".** Se G cade a meno di δ dalla soglia, il programma stampa INCONCLUSIVE (il verdetto resta NO-GO) e la decisione aspetta te, per la misura del lato scrittura (come dicesti in R0537 Q4). *Raccomandazione: sì.* Motivo: senza, un risultato al limite passerebbe senza che tu lo veda. Oggi non scatta (margine 0,342, δ 0,149).
2. **(ii) Se due criteri di scelta della "fase più pesante" non coincidono**, il programma lo segnala e non sceglie da solo; a parità vale il t più piccolo, poi la cattura più vecchia. *Raccomandazione: sì.* Motivo: non decido io al posto tuo; oggi i due criteri coincidono.
3. **(iii) Due convenzioni di calcolo:** deviazione standard "di popolazione" nella componente 3 (riproduce il 0,0194 della ricerca; l'altra darebbe 0,01984) e il numero di tratti della finestra stessa nella componente 5 (0,00118 invece di 0,0010). *Raccomandazione: sì.* Motivo: seguono la definizione; non spostano il verdetto.
4. **(iv) Precondizioni** che fermano il calcolo: impronte (hash) delle quattro catture e dello strumento, regole L1–L7, la definizione di "finestra valida", almeno 20 finestre per titolo, due avvii di *State of the Art*. *Raccomandazione: sì.* Motivo: il programma non deve dare un verdetto su dati sbagliati.
5. **(v) Varianti V0–V9 e punti di pareggio stampati** nel rapporto (per esempio con δ = 0, o con il bar più severo); non giudicano nulla. *Raccomandazione: sì.* Motivo: mostrano che il verdetto non dipende da una scelta; è la mitigazione di cui sopra.
6. **(vi) Il bar è quello "senza profilo" (1,306)**, non il valore letterale del campo `ratio` della riga di stato (1,333): il tuo Q4 diceva "il `ratio` della fase più pesante", ma R0536 Q4 e il tuo Q1 hanno scelto "dalle classi OFF, al netto di κ". È 0,028 *meno* severo; il bar letterale è stampato accanto e il verdetto passa con entrambi. *Raccomandazione: sì, ma leggi bene questa.* Motivo: è ciò che avevi approvato; ti chiedo solo di sapere che non è la lettera di Q4.
7. **(vii) Il verdetto del tuo Q4 "com'è stato ricevuto"** (δ solo sulla seconda condizione) è stampato accanto alla regola di Q1. *Raccomandazione: sì.* Motivo: si vede subito se le due letture divergono (oggi: entrambe GO).
8. **(viii) δ include una riserva non statistica** (il 65 % del suo valore, vedi sezione 2), oltre a "incertezza di misura". *Raccomandazione: sì.* Motivo: va nella direzione prudente e costa nulla qui (margine 0,342 contro δ 0,149); ma è una lettura più larga del tuo Q4, quindi la metto davanti a te.
9. **(ix) Come si scelgono le finestre "più pesanti" per ciascun titolo** (stesso criterio dei cicli di margine, dentro ogni titolo). Per *Workbench 1.3* dà t = 30 invece del t = 50 che aveva la ricerca. *Raccomandazione: sì.* Motivo: un solo criterio per tutto; sono dati di contorno.
10. **(x) Due chiarimenti al tuo Q6:** "controllo nella stessa immagine" inteso come la riga seriale/barrier-off della stessa immagine, e `throttled` = 0 su *ogni* riga di stato della finestra. *Raccomandazione: sì.* Motivo: sono letture ragionevoli; ma restano questioni della prima release su core, che le può riaprire nel suo Gate 1 (anche quale statistica di T conta, e che "il milestone" significhi *Components on Cores*). Aggiunta: il tripwire usa 96.450 cicli assoluti, mentre l'accettazione di *Components on Cores* nella Roadmap è un'accelerazione rispetto al Reference; non si sostituiscono.
11. **(xi) Uno scarto dal protocollo di R0533** (§2.7 passo 4: mediana, 95° percentile e campo peggiore): impossibile dalle catture, che hanno solo medie su 5 secondi. Lo dichiaro e lo passo al tripwire. *Raccomandazione: sì.* Motivo: non finge una precisione che i dati non hanno.

Correzioni di testo già fatte nella revisione 2 (non servono tue decisioni): una citazione sbagliata (R0533 §2.7, non §2.4), la frase "21 % o più" (ora "almeno 20,8 % della riga"), cifre di una tabella, il conto dei test di controllo (26 "mutanti" ognuno con il test che lo scova), due frasi sulla ricerca DTP (il "late fraction" è un'analogia, e la seconda condizione di riapertura di DTP è superata perché il Blitter resta nel processo bus), il fatto che le tue risposte R0537 Q4 e la premessa di R0536 Q4 sono ora elencate tra i testi modificati.

## 5. I passi successivi

1. **Tu: A-Q1.** Se ratifichi, il metodo non cambia più senza una nuova revisione dell'ADR e senza di te.
2. **Gate 3:** scrivo `go_no_go.py` e i suoi test (con le prove di controllo sui 26 mutanti). Il primo calcolo sulle catture reali è solo una prova generale, senza verdetto scritto.
3. **Gate 4:** il calcolo ufficiale, con un secondo lettore (una sessione nuova, cieca al verdetto) che lo rilancia e confronta l'uscita: devono essere identiche. Il rapporto termina con una RACCOMANDAZIONE, mai con una decisione.
4. **Gate 5: la tua decisione**, go o no-go, **con le tue parole**, riportate così come le scrivi. Solo allora si applicano le annotazioni agli altri testi e si nomina la release successiva (R0539 = R-SMP-FLIP se go; la release che ferma il percorso se no-go). Nulla è stato commesso né ratificato finora.

## 6. La frase di ratifica (puoi copiarla)

> **A-Q1: sì.** Ratifico D1–D5 e D7 dell'ADR-0077 (revisione 2) come scritti, comprese le undici aggiunte (i)–(xi) elencate, in particolare che δ include una riserva non statistica del 65 % e che il bar è quello al netto di κ. La decisione resta mia, a Gate 5, con le mie parole.

Se invece vuoi respingere o cambiare un punto, scrivi per esempio: "A-Q1: sì tranne (viii), da rivedere", e io rivedo l'ADR prima di procedere.
