# R0546 - Domande per Francesco (A-Q1, A-Q2, A-Q3), revisione 1

**Stato: NON ANCORA DA MOSTRARE.** Questa pagina si mostra **solo dopo il Gate 2** (la revisione indipendente, fatta alla cieca, con il modello Opus). Se il Gate 2 cambia qualcosa, la pagina si aggiorna prima. Il testo tecnico è in `docs/adr_0084.md` (bozza, proposta) e in `specs/flip_core.md`; le prove fatte in una cartella fuori dal progetto (poi cancellata) sono in `docs/prototype/`. Questa pagina dice solo che cosa devi decidere, in italiano semplice. Le tue risposte del 15 ottobre (Q1-Q10) sono già applicate: questa pagina chiede solo **le cose che ho aggiunto io** e due piccole scelte.

*Corrispondenza con l'ADR: A-Q1 è la voce A-Q1 (le aggiunte, a gruppi); A-Q2 e A-Q3 sono le due scelte.*

## 1. Che cosa fa R0546, in breve

- **Un core tutto per il cambio di immagine.** Oggi il core 0 fa tutto: fa girare la macchina, disegna il quadro e anche "cambia pagina" sullo schermo. Ma un passo della macchina può durare 12 millisecondi, e il momento giusto per cambiare pagina (il "vblank", quando lo schermo torna in cima) dura 0,8 millisecondi: il core 0 non può beccarlo. Il **core 2** non ha passi da fare: aspetta il momento giusto guardando l'orologio e cambia pagina lì. Il core 0 continua a disegnare e pulire come adesso e poi **consegna** il quadro finito, senza mai aspettare il core 2.
- **Quattro quadri invece di due.** Per cambiare pagina in ritardo serve un quadro che non sia né sullo schermo, né in viaggio, né in attesa, né in disegno. Ho provato (fuori dal progetto) con tre: **si blocca in uno schema in cui un quadro su due viene buttato**. Con quattro no. Quindi quattro, fisso.
- **Il taglio al segnalino di campo** (la tua risposta Q2). Il quadro mostrato non contiene mai righe di due campi diversi. È un'**opzione a parte**, così se non ti piace si spegne.
- **Il core 2 è l'unico che parla con la "cassetta della posta"** (il canale del firmware per cambiare pagina, chiedere la temperatura, ecc.) dopo l'avvio. Non possono usarla due core insieme, perché si ruberebbero le risposte.
- **Due sedute tue.** La **(a)**, di calibrazione (circa 15 minuti): un'immagine speciale senza macchina che cambia pagina a istanti diversi e tu **fotografi lo schermo**; si vede dove cade lo "strappo". **Non si giudica niente**, è una misura. La **(b)**, del prodotto (circa mezz'ora): le tre immagini di sempre, e **la tua frase decide** se lo strappo è sparito. In (b) fai anche le sedute di accettazione che R0544 ha rimandato.
- **Una regola di stop.** Se la seduta (a) mostra che non esiste nessun istante in cui il cambio cade sempre nel blanking, la release si ferma e torna a te.

## 2. Le cose che ho scoperto prima di scrivere (e che cambiano il progetto)

1. **Quattro quadri**, non "tre o quattro" (vedi sopra). È un modello al calcolatore, non una misura sulla scheda.
2. **Il quadro vecchio va tenuto per un vblank dopo il cambio**, se il firmware applica il cambio solo al vblank (non lo sappiamo: la seduta (a) lo dice). Altrimenti il core 0 potrebbe disegnarci sopra mentre lo schermo lo sta ancora leggendo: lo strappo che vogliamo togliere, creato da noi. Con il modello al calcolatore: più di un milione di casi su cinque milioni.
3. **Il nome dell'opzione nel codice deve iniziare con `AM_CORES`**. Tutti i controlli congelati delle release vecchie "spengono" solo quel gruppo di nomi per riconoscere il codice vecchio. Con un altro nome falliscono. È una stranezza, ma l'ho provata.
4. **Gli strumenti di R0544 controllano che "src" non sia cambiato rispetto al flip di R0543**: con R0546 questo è falso *per costruzione* (cambia `src/hal/rpi4`). Quindi vanno corretti (solo quel controllo): il controllo vero è "`src/machine` e `include` non sono cambiati".
5. **Un secondo lavoratore sul core 2 convive con quello di Denise** senza toccare le sue regole: il controllo di Denise passa uguale su un'immagine che li contiene entrambi.

## 3. La scelta principale

### A-Q1 - Ratifichi tutto quello che ho aggiunto io? (ADR-0084 D1-D17)

Quello che hai già deciso (Q1-Q10) non è in questa lista. Le **aggiunte**, per gruppi:

**A - Il lavoratore sul core 2.** (i) Il core 2 esce dal ciclo di attesa e fa il cambio di pagina; il core 3 resta fermo; (ii) un solo pezzo di codice C per lui, con una sua "cassetta della posta" privata e **senza** includere nulla della macchina; (iii) nove regole per lui (F1-F9), l'inverso di quelle di Denise (lui *deve* toccare la cassetta della posta, e solo quella), con un controllo sul file finale e dei finti errori che il controllo deve scoprire; (iv) aspetta di partire con un'attesa semplice (senza "dormire"), così le regole di Denise non cambiano; (v) una vecchia decisione (ADR-0074) che vietava il codice C sui core secondari viene corretta anche per lui; (vi) il controllo di Denise deve continuare a passare senza modifiche.

**B - La cassetta della posta.** (vii) Il passaggio di proprietà al momento della partenza (dopo il caricamento del disco, dove stava il vecchio R0510-B); (viii) un **guardiano**: se il core 0 la usa dopo, stampa `FATAL flip-mbox` e non fa nulla; (ix) un controllo che elenca *tutti* quelli che la possono usare; (x) la **temperatura e il "throttled"** si chiedono dal core 2, una volta al secondo, e la riga di stato li stampa con la loro età (`hage_ms`).

**C - I quadri e le consegne.** (xi) **Quattro quadri**, schermo virtuale di 2.048 righe; se il firmware ne dà meno, l'immagine lo dice e torna al cambio immediato di adesso; (xii) quattro "caselle" con un solo scrivente ciascuna, nessuna operazione speciale tra core; (xiii) vince sempre il quadro più recente; quelli scavalcati si contano (`fdrop`), i cambi senza quadro nuovo si contano (`frep`), il core 0 non aspetta mai; (xiv) il "tempo di tenuta" del quadro vecchio: 0 oppure un periodo più un millisecondo, deciso dalla seduta (a); (xv) la pulizia della cache resta sul core 0; (xvi) i **test**: 33 milioni di ordini di esecuzione provati uno per uno su una versione ridotta, 5 milioni a caso su una più grande, tre vere thread con il controllo ThreadSanitizer, un modello a regime, e i **finti errori** (mutanti) — tre vengono scoperti, uno **no, ed è giusto così** (è equivalente: te lo dico invece di nasconderlo); (xvii) il codice di disegno scrive nel quadro indicato dal core 0.

**D - Il tempo.** (xviii) L'ancora: dodici chiamate al segnale di vblank del firmware all'inizio, poi riancoraggi a 250, 1.000, 3.000 quadri e ogni 3.000; se il ritardo scelto è negativo, quel cambio salta (si conta); (xix) il core 2 "gira a vuoto" guardando l'orologio (un terzo core occupato: si controlla con `throttled` e temperatura). Nessun interrupt, nessun registro dello schermo.

**E - Il taglio.** (xx) L'opzione `AMINDS_FLIP_CUT`: il cambio di quadro avviene al segnalino di campo, con una funzione `ks_cut` (non si chiama `ks_on_frame`: quel nome è vietato dal controllo di R16); (xxi) **riapro la tua convenzione di ADR-0072 Q7 (C-PRES-PICT)**: da "il mix di HEAD" a "un campo per quadro"; (xxii) il contatore `mix` dice se ci sono ancora righe di due campi; (xxiii) con l'opzione spenta resta il comportamento di prima (utile per capire che cosa togliere); (xxiv) se un campo non ha il segnalino (un RESET proprio all'ultimo colour clock, nessun titolo lo fa) il quadro avrà una volta righe di due campi: lo scrivo, non lo risolvo.

**F - Lo strumento.** (xxv) Nella riga di stato ` vs: off` diventa ` flip: ...` con i contatori (consegnati, buttati, ripetuti, ritardo di cambio, andata e ritorno della cassetta, errore di ancora, `mix`, ecc.); (xxvi) righe di avvio `[R0546]` e la riga `FATAL flip-mbox`; (xxvii) un controllore nuovo della forma delle righe, senza toccare quelli vecchi.

**G - Immagini e opzioni.** (xxviii) Tre opzioni: `AMINDS_FLIP_CORE`, `AMINDS_FLIP_CUT`, `AMINDS_FLIP_CAL`; (xxix) i rifiuti per le combinazioni che nessuno prova; (xxx) i segni nel banner (`flip-core=on` ecc.) e nella riga di configurazione; (xxxi) il lavoro sta su un ramo `r0546-gate3`; **`main` resta com'è finché non c'è un passaggio e la tua frase**; il flip si accende di default solo allora; (xxxii) **cancello il codice dormiente di R0510-B** (quello che tentava la stessa cosa dal core 0 ed è stato misurato negativo) e le sue opzioni; `AMINDS_VSYNC_PROBE` resta; (xxxiii) i controlli congelati che lo nominano si correggono dove abitano.

**H - La calibrazione.** (xxxiv) L'immagine di calibrazione (senza macchina): strisce verticali che si invertono a ogni quadro, un righello e il numero del passo; un passo 0 che mostra i quattro quadri a turno (per vedere se il firmware ne dà quattro) e 21 passi di 12 secondi ciascuno con il ritardo da −10 a +10 ms; (xxxv) la tabella ritardo → riga dello strappo, e le **regole di decisione** (il cambio è immediato o al vblank?) scritte *adesso*; (xxxvi) la regola di stop (cinque casi, S1-S5).

**I - Il prodotto.** (xxxvii) L'immagine del prodotto e le **otto** sedute-avvii in tre sezioni (tre col quadro, tre di controllo, due Oracolo), più una nona facoltativa; (xxxviii) la regola di successo F1-F7 con i numeri provvisori, **dichiarata prima**, e la tua frase che decide; (xxxix) lo script che la applica, con una seconda lettura indipendente in Perl, un auto-test e dei finti errori; (xl) la correzione di quel controllo "src non è cambiato" (punto 4 sopra); (xli) le sedute di accettazione di R0544 dentro la seduta (b), e che cosa succede se il prodotto non passa.

**J - Il registro.** (xlii) La correzione formale del testo di ADR-0072 Q4 su E-PRES-FULL (non scatta, perché il flip da solo non sposta chi legge il registro); (xliii) sei righe nuove nel registro (R-FLIP-PHASE, R-FLIP-FIRMWARE, R-FLIP-JITTER, R-FLIP-POWER, R-FLIP-CAMERA, R-FLIP-MBOX); (xliv) il modello: Gate 2 e 3 su Opus, Fable solo per un problema preciso.

**Raccomandata: sì a tutti i gruppi.**

**Risposta da copiare:** `A-Q1 sì a tutti i gruppi` (oppure `A-Q1 sì tranne <i numeri>`).

## 4. Le due piccole scelte

### A-Q2 - Quante sedute di controllo "S" nella seduta (b)?

Il controllo serve a dire "la macchina non è cambiata da un giorno all'altro" (ADR-0083). 

- **(a) Raccomandata: tre**, una per titolo (otto avvii in tutto, circa 30 minuti più il cambio di scheda).
- **(b)** uno solo, *Capricorn One* (sei avvii): risparmi circa dieci minuti e lasci gli altri due titoli senza controllo.

**Risposta da copiare:** `A-Q2 a` (oppure `A-Q2 b`).

### A-Q3 - Quante foto nella seduta (a)?

- **(a) Raccomandata:** 21 passi, almeno **due foto per passo**, con lo scatto veloce (luce normale, niente flash, niente "modalità notte"): circa 15 minuti. Servono otto passi consecutivi per capire se il firmware applica il cambio subito.
- **(b)** metà dei passi (uno ogni due), e solo dove lo strappo si muove ti chiedo i passi mancanti: più corta, ma se la prima tabella è ambigua serve una seconda seduta.

**Risposta da copiare:** `A-Q3 a` (oppure `A-Q3 b`).

## 5. Che cosa NON ti chiedo

- Di toccare la scheda: la seduta è tua e il codice si ferma lì.
- Di ammettere una fonte per i registri dello schermo (restano vietati; se la regola di stop scatta, tornerà a te).
- Di decidere i numeri dopo la seduta (a): li fisso io dentro i limiti scritti (la tua Q7 a) e li metto nel foglio della seduta (b) **prima che tu accenda**, con la possibilità di dire di no.

## 6. Risposta unica da copiare

`R0546 A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 a`
