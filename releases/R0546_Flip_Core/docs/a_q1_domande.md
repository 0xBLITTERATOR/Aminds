# R0546 - Domande per Francesco (A-Q1, A-Q3, A-Q4, A-Q5; A-Q2 ritirata), revisione 2

**Stato: NON ANCORA DA MOSTRARE.** Questa pagina si mostra **solo dopo il Gate 2** (la revisione indipendente, fatta alla cieca, con il modello Opus), che adesso va rifatto sul testo rivisto. Il primo Gate 2 ha **bocciato** la prima bozza (revisione 1) e ha chiesto di rifarla; questa è la pagina della seconda bozza (revisione 2). Il testo tecnico è in `docs/adr_0084.md` (bozza, proposta) e in `specs/flip_core.md`; le prove fatte in una cartella fuori dal progetto (poi cancellata) sono in `docs/prototype/`. Questa pagina dice solo che cosa devi decidere, in italiano semplice. Le tue risposte del 15 ottobre (Q1-Q10) sono già applicate: questa pagina chiede solo **le cose che ho aggiunto io** e quattro scelte.

*Corrispondenza con l'ADR: A-Q1 è la voce A-Q1 (le aggiunte, a gruppi); A-Q3, A-Q4 e A-Q5 sono le tre scelte; A-Q2 della prima bozza è ritirata e il suo numero resta vuoto, così le domande non cambiano numero.*

## 0. Che cosa è cambiato dalla prima bozza, in parole semplici

Il revisore ha trovato tre errori seri e tredici cose da sistemare. In breve, e **senza cambiare nulla di ciò che hai già risposto**:

1. **Il "tempo di tenuta" del quadro vecchio era sbagliato.** Dopo un cambio di pagina il quadro che esce dallo schermo va tenuto fermo per un po', perché il firmware potrebbe mostrarlo ancora per un attimo. Nella prima bozza lo tenevo "da quando chiedo il cambio"; così facendo quattro quadri si comportavano come tre, e se la risposta del firmware arrivava lenta si poteva liberare un quadro ancora a schermo (cioè creare io lo strappo). **Ora lo tengo "da quando arriva la risposta"**: funziona qualunque sia la lentezza della risposta, ma costa **un quadro in più**. Perciò i quadri non sono più "quattro, fissi": **sono quattro o cinque, e li fissa la seduta (a)** con una regola scritta adesso (come dicevi nella tua Q7 a). Il modello al calcolatore dice: con cinque quadri si perdono circa 0,1 campi su 100; con quattro da 1 a 12 su 100 (secondo come il firmware applica il cambio).
2. **La prova al calcolatore "esaustiva" non provava niente.** Non riusava mai un quadro, quindi non poteva sbagliare. Adesso la prova è fatta in un altro modo (ricorda gli stati già visitati) **e quasi tutti gli stati esplorati riusano davvero quadri già usati**: cinque milioni di stati visitati tutti, con zero errori; e se si rompe apposta qualcosa (la configurazione sbagliata "tenuta 0 con cambio al vblank" e cinque guasti finti) la prova li trova **tutti**; un sesto guasto finto non viene trovato perché è equivalente (non cambia niente) e lo dichiaro.
3. **La tabella che dice "come il firmware applica il cambio" era scritta male.** Il caso più bello (il firmware cambia solo al vblank: nessuno strappo, mai) **fermava la release**: assurdo. Adesso: se non si vede nessuno strappo, è la **migliore** notizia e si va avanti. Per sapere *quando* cade il vblank in quel caso ho aggiunto alla seduta (a) una seconda parte (la "fase II": due cambi per quadro, si vede una grande **A** o una grande **B** sullo schermo).
4. **La domanda sul "quadro mostrato due volte e il successivo saltato"** (la "cadenza") è diventata **una domanda tua, A-Q4**: succede già oggi e non c'entra con lo strappo.
5. Tutte le soglie senza fonte (gli "0,8 millisecondi" di blanking e i numeri del modo video CEA) **sono sparite**: ora ogni numero o si misura nella seduta (a), o si deriva da una misura, o è dichiarato "un margine" con i suoi limiti.
6. **Il codice dormiente di R0510-B non si cancella più** in questa release (cancellarlo non serve allo scopo e cambiava l'immagine misurata): resta com'è, e con l'opzione spenta l'immagine è **identica byte per byte** a quella di R0543.
7. *State of the Art* nella seduta (b) **gira fino a 260 secondi**, così puoi giudicare anche il finale con i ballerini (prima si fermava a 180).

## 1. Che cosa fa R0546, in breve (invariato)

- **Un core tutto per il cambio di immagine.** Oggi il core 0 fa tutto: fa girare la macchina, disegna il quadro e anche "cambia pagina" sullo schermo. Ma un passo della macchina può durare 12 millisecondi, e il momento giusto per cambiare pagina (il "vblank", quando lo schermo torna in cima) è una piccola parte dei 20 millisecondi di un quadro: il core 0 non può beccarlo. Il **core 2** non ha passi da fare: aspetta il momento giusto guardando l'orologio e cambia pagina lì. Il core 0 continua a disegnare e pulire come adesso e poi **consegna** il quadro finito, senza mai aspettare il core 2.
- **Il taglio al segnalino di campo** (la tua risposta Q2). Il quadro mostrato non contiene mai righe di due campi diversi. È un'**opzione a parte**, così se non ti piace si spegne.
- **Il core 2 è l'unico che parla con la "cassetta della posta"** (il canale del firmware per cambiare pagina, chiedere la temperatura, ecc.) dopo l'avvio.
- **Due sedute tue.** La **(a)**, di calibrazione (circa 10 minuti): un'immagine speciale senza macchina che cambia pagina a istanti diversi e tu **fotografi lo schermo** (o fai un breve video, vedi A-Q3); si vede dove cade lo "strappo". **Non si giudica niente**, è una misura. Se serve, una piccola seduta di rifinitura (a2) di pochi minuti, **solo** se la regola lo chiede. La **(b)**, del prodotto (circa mezz'ora): le tre immagini di sempre, e **la tua frase decide** se lo strappo è sparito. In (b) fai anche le sedute di accettazione che R0544 ha rimandato.
- **Una regola di stop.** Se la seduta (a) mostra che non esiste nessun istante in cui il cambio cade sempre dove deve, la release si ferma e torna a te.

## 2. Come potrebbe comportarsi il firmware (e che cosa vedremo nella seduta (a))

Non sappiamo (non è documentato) *quando* il firmware applica la richiesta "cambia pagina". Ci sono tre possibilità, e la seduta (a) le distingue guardando lo schermo:

- **O1 - subito:** lo schermo cambia nel punto in cui sta disegnando; si vede una riga di strappo che si sposta in modo regolare al variare del ritardo. Si sceglie il ritardo che la fa cadere nel vblank (dove non si vede). Il quadro vecchio si libera appena arriva la risposta.
- **O2 - al vblank:** lo schermo non si strappa **mai**, a nessun ritardo. È la **migliore** notizia. Il quadro vecchio si tiene un periodo in più (per sicurezza) e la fase II dice dove cade il vblank.
- **O3 - in un punto fisso dell'immagine:** c'è uno strappo che **resta sempre sulla stessa riga**. Nessun ritardo, nessuna scelta di quadri lo cura: la release si ferma e torna a te con la misura in mano.
- Se non è nessuna delle tre: si ferma e torna a te.

## 3. La scelta principale

### A-Q1 - Ratifichi tutto quello che ho aggiunto io? (ADR-0084 D1-D17)

Quello che hai già deciso (Q1-Q10) non è in questa lista. Le **aggiunte**, per gruppi (le cose nuove della revisione 2 sono segnate con **+**; il revisore aveva trovato tredici aggiunte che nella prima lista mancavano: ora ci sono tutte). Nota: avevi chiesto "un ADR corto (D1-D11)": è diventato D1-D17, circa 340 righe; la crescita è tutta qui sotto.

**A - Il lavoratore sul core 2.** (i) Il core 2 esce dal ciclo di attesa e fa il cambio di pagina; il core 3 resta fermo; l'indirizzo del suo blocco di lavoro viene scritto **un attimo prima** di svegliare i core secondari e il core 2 lo **rilegge e controlla che non sia zero** prima di usarlo **+**; (ii) un solo pezzo di codice C per lui, con una sua "cassetta della posta" privata e **senza** includere nulla della macchina, e **senza** copie di memoria nascoste (`memset`) **+**; (iii) **dieci** regole per lui (F1-F10; la F10, **nuova +**, controlla che tocchi solo la sua cassetta della posta e nessun'altra memoria), l'inverso di quelle di Denise, con un controllo sul file finale e dei finti errori che il controllo deve scoprire; (iv) aspetta di partire con un'attesa semplice (senza "dormire"), così le regole di Denise non cambiano; il suo spazio di stack ha un limite di 2.048 byte che è **solo un margine, non un calcolo +**; (v) una vecchia decisione (ADR-0074) che vietava il codice C sui core secondari viene corretta anche per lui; (vi) il controllo di Denise deve continuare a passare senza modifiche.

**B - La cassetta della posta.** (vii) Il passaggio di proprietà al momento della partenza (dopo il caricamento del disco, dove stava il vecchio R0510-B); (viii) un **guardiano**: se il core 0 la usa dopo, stampa `WARNING flip-mbox` (**era `FATAL`: cambiato nome perché stampa e continua +**) e non fa nulla; (ix) un controllo che elenca *tutti* quelli che la possono usare; **le tre funzioni dormienti di R0510-B restano ma non vengono più chiamate nelle immagini col core del flip +**; (x) la **temperatura e il "throttled"** si chiedono dal core 2, una volta al secondo, **solo quando il prossimo cambio è lontano abbastanza, e la durata di questa richiesta si misura nella seduta (a) +**; la riga di stato li stampa con la loro età (`hage_ms`). **Non affermo più che i bit "throttled" siano "appiccicosi": nei documenti ammessi non c'è +.**

**C - I quadri e le consegne.** (xi) **Schermo virtuale di 2.560 righe (cinque quadri) chiesto al firmware; i quadri usati sono 4 o 5, deciso dalla seduta (a) con una regola scritta +.** Attenzione: nella tua Q7 si parlava di "3 o 4"; il tre è escluso dal modello (butta via da un decimo a due terzi dei campi) e il cinque è aggiunto. Se il firmware ne dà meno di quattro l'immagine lo dice e torna al cambio immediato di adesso; (xii) quattro "caselle" con un solo scrivente ciascuna, nessuna operazione speciale tra core; il contatore interno lavora "modulo 2^32" così non sbaglia mai nemmeno dopo anni **+**; la casella di stato è più grande e ha la sua dichiarazione di spaziatura **+**; (xiii) vince sempre il quadro più recente; quelli scavalcati si contano (`fdrop`), i cambi senza quadro nuovo si contano (`frep`), il core 0 non aspetta mai; (xiv) **il tempo di tenuta del quadro vecchio: "0" (si libera alla risposta, solo se il firmware cambia subito) oppure "un periodo più un margine di circa 1 millisecondo dalla risposta" (sicuro sempre), liberato alla scadenza anche tra un cambio e l'altro +** (la tenuta "21.000 microsecondi dalla richiesta" della prima bozza è ritirata); (xv) la pulizia della cache resta sul core 0; (xvi) i **test**: **la prova che ricorda gli stati (esaustiva nei limiti dichiarati, con riuso dei quadri), i guasti finti trovati tutti, 5 milioni di prove a caso su un limite più grande, tre vere thread con il controllo ThreadSanitizer, il modello a tempo, e il guasto finto equivalente che resta (te lo dico invece di nasconderlo) +**; (xvii) il codice di disegno scrive nel quadro indicato dal core 0.

**D - Il tempo.** (xviii) L'ancora: dodici chiamate al segnale di vblank del firmware all'inizio, **con un controllo che il periodo sia tra 19,5 e 20,5 ms (un cancello di buon senso, non una misura) +**, poi riancoraggi **il primo dopo n_1 quadri, tra 100 e 250, calcolato dal margine di tempo b della seduta (a) +**, poi a 4, 12 e ogni 12 volte quel numero; se il ritardo scelto è negativo, quel cambio salta (si conta); **un riancoraggio fuori cancello non si usa e stampa `WARNING flip-anchor` una volta; tre di fila fermano il flip +**; (xix) il core 2 "gira a vuoto" guardando l'orologio (un terzo core occupato: si controlla con `throttled` e temperatura). Nessun interrupt, nessun registro dello schermo.

**E - Il taglio.** (xx) L'opzione `AMINDS_FLIP_CUT`: il cambio di quadro avviene al segnalino di campo, con una funzione `ks_cut` (non si chiama `ks_on_frame`: quel nome è vietato dal controllo di R16); (xxi) **riapro la tua convenzione di ADR-0072 Q7 (C-PRES-PICT)**: da "il mix di HEAD" a "un campo per quadro"; (xxii) il contatore `mix` dice se ci sono ancora righe di due campi **(con il taglio acceso è zero per costruzione: controlla la disciplina del quadro che si chiude, non prova da solo che il difetto sia sparito; lo prova un controllo separato sul calcolatore e la tua frase) +**; (xxiii) con l'opzione spenta resta il comportamento di prima (utile per capire che cosa togliere); (xxiv) se un campo non ha il segnalino (un RESET proprio all'ultimo colour clock, nessun titolo lo fa) il quadro avrà una volta righe di due campi: lo scrivo, non lo risolvo.

**F - Lo strumento.** (xxv) Nella riga di stato ` vs: off` diventa ` flip: ...` con i contatori **solo nelle immagini con il core del flip; in tutte le altre resta ` vs: off` esattamente com'è +**; i campi: consegnati, buttati, ripetuti, ritardo di cambio, **minimo e massimo esatti dell'andata e ritorno, la durata della richiesta di temperatura (`hrt`), la fase delle consegne rispetto al vblank (`fph`)**, errore di ancora, `mix`, ecc. **+**; nell'immagine di calibrazione le statistiche sono **per passo**, non per cinque secondi **+**; (xxvi) righe di avvio `[R0546]` e le tre righe `WARNING flip-` (**ciascuna stampata una volta sola +**); (xxvii) un controllore nuovo della forma delle righe, senza toccare quelli vecchi.

**G - Immagini e opzioni.** (xxviii) Tre opzioni: `AMINDS_FLIP_CORE`, `AMINDS_FLIP_CUT`, `AMINDS_FLIP_CAL`; i nomi nel codice iniziano con `AM_CORES` perché i controlli congelati lo impongono; (xxix) i rifiuti per le combinazioni che nessuno prova, **uno in più: col vecchio `AMINDS_VSYNC_ALIGN` +**; (xxx) i segni nel banner (`flip-core=on` ecc.) e nella riga di configurazione; (xxxi) il lavoro sta su un ramo `r0546-gate3`; **`main` resta com'è finché non c'è un passaggio e la tua frase**; con le opzioni spente l'immagine è **identica byte per byte a quella di R0543 +**; il flip si accende di default solo allora, **e il valore "di default" si calcola spento ovunque una combinazione sarebbe rifiutata, così le ricette di hash, W, K e bench continuano a funzionare +**; **al congelamento: l'immagine di default uguale all'immagine provata, le altre immagini invariate, e la "quarta pezza" del file CMake rifatta nello stesso commit +**; (xxxii) **il codice dormiente di R0510-B NON si cancella +**: resta com'è, con le sue opzioni (`AMINDS_VSYNC_ALIGN`, `AMINDS_VSYNC_LEAD_US`) e `AMINDS_VSYNC_PROBE`; una riga nuova di registro (R-VS-DORMANT) dice che il destino lo decide l'audit di chiusura o una piccola release dopo; (xxxiii) la quarta pezza della catena dei file CMake e i controlli congelati che nominano questi nomi si correggono dove abitano; **la riga (7d) ha una quarta vista F per la nuova immagine +**.

**H - La calibrazione.** (xxxiv) L'immagine di calibrazione (senza macchina): strisce verticali che si invertono a ogni quadro, un righello, il numero del passo, **le lettere A e B al centro +**; un passo 0 che mostra i **cinque** quadri a turno (per vedere se il firmware ne dà cinque) **+**; la **fase I**, 20 passi di 12 secondi con il ritardo da −10 a +9 ms (**20 ritardi diversi: il +10 era uguale al −10 +**); la **fase II**, 20 passi di 6 secondi, due cambi per quadro, per trovare dove cade il vblank **+**; (xxxv) la tabella ritardo → riga dello strappo, **le quattro possibilità O1-O4 con il loro aspetto, la loro scelta di tenuta e di ritardo, le formule (interpolazione, larghezza della zona senza strappo, margine b) e la regola di lettura "una riga su cui concordano almeno tre foto" +**; (xxxvi) **le regole di validità VA1-VA3 (una seduta non valida si ripete, non è un risultato) e la regola di stop S1-S5 (rinumerata) +**, e la **piccola seduta di rifinitura (a2)**, solo se la regola lo chiede, al massimo una **+**.

**I - Il prodotto.** (xxxvii) L'immagine del prodotto e le **otto** sedute-avvii in tre sezioni (tre col quadro, **tre** di controllo, due Oracolo), più una nona facoltativa; ***State of the Art* fino a 260 secondi +**; (xxxviii) la regola di successo F1-F7, **dichiarata prima**; **F1 e F4 non giudicano più la cadenza (vedi A-Q4); F5 senza la soglia nuova sul passo più lungo +**; **la tabella dei risultati (ogni combinazione ha un esito dichiarato) +**; la tua frase decide; **le chiavi fisse di `statement.txt` e la domanda "a parte il tearing" +**; se le tue parole non rientrano in una chiave, **te lo chiedo, non lo traduco io +**; (xxxix) lo script che applica la regola, con una seconda lettura indipendente in Perl, un auto-test e dei finti errori **e le sue regole di validità V1-V8 e codici di uscita +**; (xl) **gli strumenti di R0544 non si toccano**: la lettura della velocità gira senza l'opzione `--shipped-commit` e lo script della release fa lui il controllo "la macchina è la stessa" **+**; la ricetta delle immagini hash è A-Q5; (xli) le sedute di accettazione di R0544 dentro la seduta (b), e che cosa succede se il prodotto non passa.

**J - Il registro e le annotazioni.** (xlii) La correzione formale del testo di ADR-0072 Q4 su E-PRES-FULL (non scatta, perché il flip da solo non sposta chi legge il registro; **la frase nuova non decide e rimanda insieme, come faceva la prima +**); (xliii) le righe nuove nel registro: R-FLIP-PHASE, R-FLIP-FIRMWARE, R-FLIP-POWER, R-FLIP-CAMERA (**allargata +**), R-FLIP-MBOX, e **R-FLIP-HOLD, R-FLIP-CADENCE, R-VS-DORMANT +**; (xliv) il modello: Gate 2 e 3 su Opus, Fable solo per un problema preciso; (xlv) **le annotazioni (una frase sul testo, nessuna cambia una tua decisione) agli ADR esistenti: ADR-0079 (core 2 e regole del lavoratore), ADR-0083 (quello ratificato oggi: due frasi della bozza), ADR-0052 e ADR-0058 (l'unità del flip e la latenza), ADR-0059 (la riga di stato) +**; (xlvi) **la chiusura ordinata del core 2 con attesa massima di 100 ms e l'avviso `WARNING flip-stall` se non consuma per 100 quadri +**; (xlvii) **i numeri della seduta (a) con i loro limiti e la loro regola, ciascuno con la sua base dichiarata; nessun numero preso dalle temporizzazioni del video +**.

**Raccomandata: sì a tutti i gruppi.**

**Risposta da copiare:** `A-Q1 sì a tutti i gruppi` (oppure `A-Q1 sì tranne <i numeri>`).

## 4. Le quattro piccole scelte

### A-Q2 - (ritirata)

La prima bozza chiedeva se fare tre avvii di controllo "S" o uno solo. Con uno solo restava indefinita la lettura "stesso giorno" per due titoli su tre: **ho tolto la scelta; gli avvii di controllo sono tre** (otto avvii in tutto, circa 30 minuti più il cambio di scheda). Nessuna risposta richiesta.

### A-Q3 - Foto o video nella seduta (a)?

Il revisore ha notato che il telefono, con l'otturatore rolling, può creare uno "strappo" che è del telefono e non dello schermo: per questo la regola di lettura è "conta come strappo solo una riga su cui concordano **almeno tre foto**". Sono tante foto: circa 100 in 10 minuti.

- **(a)** solo foto: almeno **tre** per passo nei primi 20 passi e **due** negli altri 20.
- **(b)** **un breve video** per fase (due video in tutto); i fotogrammi li estraggo io.
- **(c) Raccomandata:** **una o l'altra, passo per passo, come ti viene più comodo** (la regola di lettura è la stessa; lo strappo vero resta fermo, quello del telefono cambia da un'immagine all'altra).

**Risposta da copiare:** `A-Q3 c` (oppure `A-Q3 a`, `A-Q3 b`).

### A-Q4 - Come si giudica la "cadenza" del quadro? (nuova)

**Che cosa è.** Per cambiare pagina senza strappi il sistema mostra sempre il quadro **più recente** già pronto. Se il quadro nuovo arriva proprio vicino al momento del cambio, può succedere che **un quadro si veda due volte e il successivo venga saltato**. Succede anche perché la macchina produce 50 campi al secondo "un filo più veloci" (19.967 microsecondi) dello schermo (20.000): le due cadenze si sfasano piano piano.

**Perché te lo chiedo.** Questo succede **già oggi**, con il cambio immediato, ma non lo conta nessuno (si confonde con lo strappo). **Non c'entra con lo strappo, che è lo scopo di R0546.** La regola della prima bozza giudicava anche questo, e il revisore ha mostrato che sarebbe fallita quasi sempre per questo motivo, non per lo strappo. Nel modello il costo è di circa **3-5 campi su 100**, qualunque sia il numero di quadri.

- **(a)** **giudicarla con una soglia che si misura nella seduta (b) stessa**: la regola dice "al massimo una volta e mezzo quello che il modello prevede dalla fase delle consegne che la stessa registrazione stampa"; il numero esce dalla registrazione e non è fissato prima.
- **(b) Raccomandata:** **registrarla senza giudicarla**: lo strumento stampa i contatori per ogni finestra e li riassume per titolo, c'è una riga di registro (R-FLIP-CADENCE) per una release successiva, e se vedi uno scatto lo dici nella tua frase. Motivo: lo scopo di R0546 è lo strappo; l'immagine di oggi ha lo stesso difetto e non lo conta.
- **(c)** **portare nello scopo una coda a ritardo fisso**: ogni quadro si mostra con un ritardo fisso, e il difetto sparisce. Costa: si allunga la latenza (riapre la tua Q5), si rifanno le prove, la release diventa più lunga.

**La bozza è scritta secondo (b).** Con (a) la regola F4 diventa una regola vera con la soglia della registrazione; con (c) cambiano D4, D12, D13 e lo scopo.

**Risposta da copiare:** `A-Q4 b` (oppure `A-Q4 a`, `A-Q4 c`).

### A-Q5 - Le immagini "hash" per l'Oracolo sulla scheda e ADR-0083 (nuova)

Le due sedute Oracolo di R0544 (le immagini "H") dovevano partire dall'ultimo commit di R0546. Ma la ricetta di R0544 controlla che `src`, `include`, ecc. siano **identici** a quelli di R0543, e con R0546 `src/hal/rpi4` cambia per costruzione: la ricetta stamperebbe `[FAIL]`. **In un modo o nell'altro qualcosa di ADR-0083 va letto o cambiato.**

- **(a)** **correggere** il controllo nella ricetta di R0544 (ADR-0083 D1.7 e D2.4, un solo controllo, con annotazione): "`src/machine` e `include` invariati, i file toccati in `src/hal` sono nella lista dichiarata della release", più il confronto byte per byte con `cmp` delle immagini H del commit di R0546 e di quelle di base.
- **(b) Raccomandata:** **nessuna modifica ai file congelati**: le due sedute Oracolo usano le immagini H costruite dalla ricetta di R0544 **non modificata** sul commit di base `62c53946`, e lo script della release **dimostra** che l'immagine H costruita sul commit di R0546 (flip spento) è **uguale byte per byte** (tolto il numero del commit scritto dentro) a quella di base: una prova più forte di un confronto di sorgenti. Si legge la frase di ADR-0083 A4 (b) "il commit finale di R0546 fornisce l'immagine" come "un commit con la stessa macchina e lo stesso codice dei core fornisce l'immagine".

La lettura della velocità (`speedup_reading.py`) **non si tocca in nessun caso**.

**Risposta da copiare:** `A-Q5 b` (oppure `A-Q5 a`).

## 5. Che cosa NON ti chiedo

- Di toccare la scheda: la seduta è tua e il codice si ferma lì.
- Di ammettere una fonte per i registri dello schermo (restano vietati; se la regola di stop scatta, tornerà a te).
- Di decidere i numeri dopo la seduta (a): li fisso io dentro i limiti scritti e con le regole scritte (la tua Q7 a) e li metto nel foglio della seduta (b) **prima che tu accenda**, con la possibilità di dire di no.
- Niente di ciò che hai già risposto cambia: Q1-Q10 restano tutte come le hai date. Il numero dei quadri (4 o 5) è dentro la tua Q7 (a): i limiti li scrive l'ADR, il valore lo fissa la seduta (a).

## 6. Risposta unica da copiare

`R0546 A-Q1 sì a tutti i gruppi; A-Q3 c; A-Q4 b; A-Q5 b`
