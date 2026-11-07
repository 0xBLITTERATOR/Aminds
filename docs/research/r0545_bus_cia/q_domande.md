# R0545 - Domande per Francesco (in parole semplici)

> **Risposte di Francesco, 2026-11-07** (in R0552, dopo la seduta K1; parole come ricevute): *"R0552: Q1 confermo; Q2 nessuna seduta a parte; Q3 parcheggiare; Q4 non ora; Q5 non vincola; Q6 sì."* Q7 era già risolta (il record è su main, `68e83619`). I candidati sono parcheggiati come **R-BUS-LAZY** (`SIMD_PATHS_MILESTONE_STATE.md`). Il testo qui sotto non è altrimenti modificato.

Questa è la **ricerca** che hai chiesto il 14 ottobre: *"Avvia una release di ricerca per valutare l'ottimizzazione del processo bus, e della CIA. Tenendo conto che non siamo più cicle exact."* Una ricerca (Roadmap §6) non ha Gate, non si congela e si può buttare. Ho solo misurato, letto e provato su una **copia di prova fuori dal repository** (ora cancellata): nessuna modifica a `src/`, a `tests/`, a `tools/`, a `docs/adr/` o a `reference/`; nessun commit, nessun push, nessun tag; non ho toccato la scheda, né il ramo e i file di R0543, né i file di R0544. ROM e ADF li ho solo letti dove stanno, senza copiarli.

I documenti sono in `docs/research/r0545_bus_cia/` (`00_brief.md` la richiesta e il quadro, `01_findings.md` i risultati, `evidence/` le prove) e in `releases/R0545_Bus_CIA_Research/` (il documento di ricerca e gli strumenti). Il controllo delle citazioni (`evidence/verify_quotes.sh`) dà "ALL QUOTATIONS PRESENT".

**In una frase.** Si può far andare più veloce il processo bus **senza cambiare niente di quello che un programma, un DMA o un chip possono vedere**, e l'ho provato: due prototipi (CIA "a eventi" e conto alla rovescia dell'audio "a eventi") danno **dal 3 al 7 % di tempo in meno ciascuno sull'host** (sui due titoli con musica e DMA; niente su *Workbench* per l'audio) e passano l'Oracolo a epsilon = 0 sui tre titoli, con l'hash della macchina intera a ogni riga identico. Ma **sulla scheda il guadagno non è misurato**: la mia stima è 1,3-1,9 mila cicli di 80,5 mila per la CIA e 5-8 mila per l'audio, e **il regolatore tiene comunque tutto a 100**: più veloce di così la scheda non lo mostra. Quello che si guadagna è **margine** (oggi 16,5 % sotto la soglia) e la **capacità sopra il tempo reale** che chiede *State of the Art*. Non serve a nessun criterio di accettazione di adesso.

**Il punto da capire, in breve:**
 1. **Cosa permette il Manifest v2.1.** Dentro il processo bus **non c'è nessuna libertà di approssimare**: 68000, Copper, Blitter, DMA, CIA devono dare gli stessi valori **allo stesso colour clock**. La libertà c'è solo sul **come** si calcola: si può calcolare "a eventi" invece che a ogni colour clock, purché ogni volta che qualcuno guarda (una lettura del 68000, un'interruzione, la fine della riga) il valore sia quello esatto. "Non siamo più cycle exact" vale per il **contratto** (§4.4), non per il **risultato** dentro il processo bus.
 2. **Dove va il tempo.** Il 68000 è solo il 4-6 % del processo bus. Il resto è la macchina "per colour clock": 556 istruzioni per ogni colour clock sulla scheda (misurato dai log di R0542). L'audio è il pezzo più grosso (15 % sulle demo), la CIA il 2 % sulla scheda (5-8 % misurato sull'host, ma è un limite alto).
 3. **La CIA è la candidata più semplice**: in *Capricorn One* succede qualcosa di visibile nella CIA ~0,2 % delle volte che la macchina la guarda. Un test che confronta la CIA "a eventi" con quella attuale su 5 milioni di accessi casuali passa, e sei versioni volutamente sbagliate vengono scoperte tutte.
 4. **Un bug trovato dallo strumento.** La prima versione dell'audio "a eventi" era sbagliata; l'hash della macchina intera per riga l'ha scoperta (riga 16 del campo 979), circa 16 secondi di tempo Amiga prima che se ne accorgesse l'uscita audio, mentre le righe di immagine nei 2.500 campi provati erano sempre uguali. Per questo propongo di tenere quell'hash come prova obbligatoria.
 5. **Nessuna delle idee raccomandate richiede una modifica al Manifest.** Quelle che la richiederebbero (CIA a livello di riga, audio a 64 colour clock, 68000 "in anticipo") le ho elencate a parte e **non le raccomando**: non servono.

---

## Q1 - Come leggi "non siamo più cycle exact"

**Di cosa si tratta.** Il Manifest dice due cose che a una lettura stretta si possono scontrare. Il §4.4 dice che il determinismo "a livello di colour clock" **non è richiesto dal contratto** e che una release che "riordina il lavoro interno del processo bus" deve passare l'Oracolo esattamente (e *dovrebbe* anche confrontare la traccia del bus ciclo per ciclo); la revisione v2.1 dice "may be reordered by a release the Oracle passes". Il §17.2 e il §17.3 invece dicono che il processo bus "esegue la riga colour clock per colour clock, come fa il ciclo del Reference". Io leggo la seconda come una **descrizione** di quello che fa oggi e la prima come la **licenza** a cambiare *come* lo fa, purché ogni osservazione sia esatta.
**Cosa propongo.** Confermare questa lettura. Se invece "colour clock per colour clock" per te è un obbligo di *calcolare* a ogni colour clock, allora **ogni** candidato (anche il conto alla rovescia dell'audio, già in parte fatto da R0481) richiederebbe prima una frase di errata nel Manifest, che è solo tua.
**Il rovescio, detto chiaro.** Con questa lettura il Manifest permette a una release di cambiare il *calcolo* del processo bus, non il suo *risultato*. Il rischio è tutto nella prova: per questo le prove sono forti (Domanda 6).
**Risposta suggerita:** *"Q1: confermo la lettura: si può cambiare come il processo bus calcola, a patto che ogni osservazione sia esatta. Nessun errata."*

## Q2 - Bastano i numeri dell'host e le stime per aprire la prima release?

**Di cosa si tratta.** Sulla scheda l'unica misura per componente è di settembre, su un programma sintetico. Quello che ho oggi sulla scheda (dai log di R0542, già versionati) dice come è fatto il processo bus (556 istruzioni per colour clock, 22,7 % salti, 546 salti sbagliati per riga, cache quasi mai in difetto), non quanto pesa ogni pezzo. I numeri per pezzo sono dell'host, che **non sono unità della scheda**.
**Cosa propongo.** Non fare una seduta apposta per profilare: la prima release (la CIA) porta con sé la **sua** seduta sulla scheda (immagine K, `S F F S S F`), che dà direttamente cicli e istruzioni per riga prima e dopo, con il controllo seriale nella stessa immagine. Costa una seduta tua, quella che avresti comunque.
**Il rovescio, detto chiaro.** La stima per la CIA (1,3-1,9 mila cicli) è piccola e potrebbe non vedersi nel rumore della scheda; la seduta potrebbe dire "non si vede". Sarebbe un risultato onesto, ma la release avrebbe già speso Gate 1-3.
**Risposta suggerita:** *"Q2: nessuna seduta di profilo a parte; la misura sulla scheda è la seduta della release."*

## Q3 - Vale la pena adesso, o si parcheggia?

**Di cosa si tratta.** Il regolatore di velocità tiene la macchina a 100. *Capricorn One*, fase pesante, costa oggi 80,5 mila cicli per riga contro una soglia di 96,45 mila: **16,5 % di margine**. Togliere 6-10 mila cicli non cambia il numero `ratio` di nessun titolo (è già 100). Cambia: (a) il margine, che salirebbe a circa 23-27 %, utile per un titolo più pesante di questi tre; (b) la "capacità sopra il tempo reale" che la milestone *State of the Art* chiede di misurare, che cresce esattamente quando la riga costa meno. Non serve a nessun criterio di accettazione di *Components on Cores*, che R0544 propone di chiudere con la sola misura.
**Cosa propongo.** Dipende da quanto ti importa del margine. Se *State of the Art* è vicino: sì, in piccoli passi esatti. Se no: **parcheggiare**, e non si perde niente (il record, il patch dei prototipi, il banco di prova e il metodo restano; il caso si riapre quando serve).
**Il rovescio, detto chiaro.** Sono tre release piccole (CIA, audio, un nuovo profilo) per un guadagno che oggi nessun titolo mostra. È una scelta di priorità, non di correttezza.
**Risposta suggerita:** *"Q3: sì, in piccoli passi, ma dopo la chiusura di Components on Cores"* oppure *"Q3: parcheggiare fino a State of the Art."*

## Q4 - Apriamo la CIA "a eventi" come pilota?

**Di cosa si tratta.** È la candidata più piccola e più provata: la CIA calcola i timer solo quando serve (quando il 68000 la legge o la scrive, quando un timer abilitato deve far scattare un'interruzione, e quando si prende l'hash della macchina). Serve un **emendamento all'ADR-0022** (come fu per il disco con ADR-0061 A1 / R0467), con Gate 2 cieco. Il codice è ~100 righe, più un banco di prova che confronta con la CIA di oggi; il prototipo ha passato 5 milioni di accessi casuali e sei versioni sbagliate sono state scoperte.
**Cosa propongo.** Sì, come pilota del metodo (elenco dei punti di sincronizzazione, una scadenza, la vecchia CIA tenuta come arbitro nel test). Poi, se va bene, l'audio.
**Il rovescio, detto chiaro.** Il guadagno stimato sulla scheda è modesto (≈ 2 % della riga); sull'host se ne vede di più (4-6 %), ma ho verificato che **non è il lavoro della CIA** (togliere solo le chiamate a vuoto, o solo il calcolo del modulo, non cambia nulla) e non so spiegarlo: potrebbe non ripresentarsi sulla scheda. Il valore del pilota è soprattutto il metodo, più la risposta della scheda.
**Risposta suggerita:** *"Q4: sì, apri la CIA a eventi come pilota (ADR-0022 emendamento), Sonnet per i Gate."*

## Q5 - Il tuo rifiuto del 29 settembre vale ancora?

**Di cosa si tratta.** Il 24 settembre avevi adottato un programma di ottimizzazione (O-1...O-7); il 29 settembre hai risposto *"non ratifico, respingo tutte le ADR e le ultime due release"* e il programma è stato abbandonato (identificatore ritirato). Era legato al passaggio al Manifest v2.0, quando il programma poggiava sulla macchina esatta per ciclo. Queste idee (CIA e audio "a eventi", i partecipanti quieti, il costo fisso per colour clock) ne ricalcano alcune (O-2, O-3).
**Cosa propongo.** Chiarire che quel rifiuto **non** vincola nuove release sotto il v2.1: sono release diverse, con il Manifest cambiato, e una prova più forte.
**Il rovescio, detto chiaro.** Se invece quel rifiuto era un "non voglio ottimizzare il processo bus" in generale, la risposta alla Q3 è "parcheggiare" e questa ricerca resta come record.
**Risposta suggerita:** *"Q5: il rifiuto del 29 settembre non vincola queste release; vanno valutate sul v2.1."*

## Q6 - La traccia del bus ciclo per ciclo: da "dovrebbe" a "deve"?

**Di cosa si tratta.** Il §4.4 dice che una release che riordina il lavoro interno "deve passare l'Oracolo esattamente e *dovrebbe* anche confrontare la traccia del bus ciclo per ciclo". Per queste release propongo di rendere **obbligatori** tre confronti: l'Oracolo a epsilon = 0 sui tre titoli, **l'hash della macchina intera a ogni riga** (`--barrier-groups`, che copre anche una CIA che nessun titolo legge) e la traccia del bus. L'hash intero ha scoperto il bug dell'audio che le righe di immagine non vedevano.
**Cosa propongo.** Sì, "deve" per queste release (non cambia il Manifest: è un requisito della release).
**Il rovescio, detto chiaro.** Allunga ogni Gate 4 di alcuni minuti di calcolo (non di sedute tue).
**Risposta suggerita:** *"Q6: sì, per queste release i tre confronti sono obbligatori."*

## Q7 - Dove tenere il record

**Di cosa si tratta.** Ho scritto i file in `docs/research/r0545_bus_cia/` e `releases/R0545_Bus_CIA_Research/`, **non committati**, come hai chiesto. Gli strumenti (il campionatore, il banco di prova, i test) sono in `releases/R0545_Bus_CIA_Research/tools/`; i patch dei prototipi in `evidence/prototype.diff`. La copia di prova fuori dal repository è stata cancellata.
**Cosa propongo.** Che tu li legga e poi dica se committarli come record di ricerca (un solo commit di soli documenti), oppure scartarli.
**Risposta suggerita:** *"Q7: li committo io / committali come record di ricerca."*
