# R0543 (accensione dei core di default) - Domande per Francesco (A-Q1 e A-Q2), revisione 1.1

**Pronta per Francesco: il Gate 2 (la revisione indipendente, fatta alla cieca) è passato con condizioni, e le condizioni sono state tutte applicate** (C1-C6 e le dieci note; il registro delle modifiche è in `docs/adr_0082.md`, sezione "Revision log"). Il testo tecnico completo è in `docs/adr_0082.md` (ADR-0082, bozza, revisione 1.1) e nella specifica `specs/cores_default_flip.md`. Questa pagina dice solo che cosa devi decidere, in italiano semplice. Le prove fatte in una cartella di prova fuori dal progetto (poi cancellata) sono in `docs/prototype/`: non ho toccato il codice del progetto, né la scheda, e non ho fatto commit.

**Come è fatta questa pagina.** Le scelte sono cinque e si chiamano **S1-S5** (non sono le D1-D12 dell'ADR, né le tue Q1-Q12 del 13 ottobre, né il "D1 a" di R0542 per picocom). In fondo c'è una riga da copiare.

## 1. Che cosa decide ADR-0082, in breve

Le tue risposte del 13 ottobre (Q1-Q12) sono rispettate così come le hai date. In pratica:

- **L'immagine vera si accende con i core.** Quando costruisci l'immagine di sempre (con la Kickstart, e senza opzioni di ricerca) senza scrivere nient'altro, ora esce l'**immagine C**: Denise gira sul core 1. Tutte le altre immagini (quella senza Kickstart, quelle "hash" e "probe", quelle di ricerca, e le tre varianti `NO_MUSIC`, `BRINGUP_STAGES`, `VSYNC_PROBE`) restano com'erano. Scrivendo `-DAMINDS_SMP_CORES=OFF` si riottiene **identica, byte per byte, l'immagine di oggi**. L'ho provato: la nuova immagine è uguale byte per byte all'immagine C che già conosci, e con `OFF` torna quella di oggi; delle otto immagini di riferimento di R0541 ne cambia una sola, ed è proprio questa. Il revisore indipendente ha rifatto la prova da solo e ha ottenuto lo stesso risultato.
- **Il lavoro sta su un ramo** (`r0543-gate3`) e finisce su `main` solo se la seduta dà "livello 1" (o "livello 2" e sei tu ad accettare). Altrimenti `main` resta con i core spenti.
- **La seduta sulla scheda è tua** (otto avvii più i due facoltativi, circa 45 minuti). La regola che giudica è **a senso unico**: non punisce un miglioramento. Dichiaro **prima** quello che mi aspetto: sulla scheda l'immagine nuova gira **in tempo reale** (`ratio` 100) in tutti e tre i titoli, perché i core tolgono al core 0 almeno il 34,8 % della riga di lavoro nel caso peggiore misurato e ne basta il 23,2 % (*Capricorn One*), il 19,2 % (*State of the Art*) o il 10,1 % (*Workbench*). Se non va così, lo dice la regola, non io.
- **Novità della revisione 1.1, che ti riguardano:** (1) dopo la seduta ti chiederò, a parole tue, se **immagine e suono erano come al solito**: nessuna regola della scheda li confronta, quindi il merge aspetta la tua risposta, e una risposta "era diverso" ferma tutto con una segnalazione (non è un "livello", è uno STOP); (2) la regola guarda solo le finestre in cui l'immagine di oggi **non** è già al tempo reale: un peggioramento nascosto proprio nelle finestre in cui l'immagine di oggi era già in tempo reale non verrebbe visto dal "livello", e per questo stampo anche la tabella di tutte le finestre; (3) il confronto fra gli stati delle due immagini (V7) è esatto solo fra immagini che avanzano allo stesso modo: fra l'immagine di oggi e C sì, fra il Reference e l'immagine di oggi su *State of the Art* no (36 finestre uguali su 37, una differenza nel colore di sfondo a `t=80`): questo dato mancava nel Gate 0 e ora c'è.
- **Cosa non so e non posso sapere da qui:** l'immagine C non è mai partita sulla scheda. Il suo codice dei core è lo stesso, istruzione per istruzione, di quello delle immagini H e K che hai già provato; la seduta serve a vedere il resto (come è collegata, e le tre cose che nessuno ha ancora fatto girare con i core: *Workbench 1.3*, la scrittura su disco, e i tre titoli in tempo reale).

## 2. Le scelte

### S1 - I contatori di uscita (controllo V8): se l'immagine nuova è peggiore, può comunque essere "livello 1"? Scegli a o b.

**Il problema.** Durante la seduta confronto anche alcuni contatori di uscita (audio che si svuota, dischi che perdono dati, byte persi sulla seriale…) tra l'immagine di prima e quella nuova, finestra per finestra. Se nell'immagine nuova uno di questi è **peggiore**, cosa succede?

- **(a) Raccomandata.** Il risultato non può essere "livello 1": diventa al massimo "livello 2" (lo porto a te, con le finestre elencate). Non ferma la seduta e non fa ripetere niente.
- **(b)** Lo riporto soltanto, senza che cambi il risultato.

**Raccomandazione: (a)** (un'uscita peggiore, anche di poco, è comunque un peggioramento visibile e spetta a te).

**Risposta da copiare:** `S1 a` (oppure `S1 b`).

### S2 - I quattro "ripetitori di prove" vecchi, rotti da R0541/R0542 (nell'ADR è la domanda A-Q2). Scegli a o b.

**Il problema, corretto dopo il Gate 2.** Quattro programmi che mettono alla prova i vecchi controlli (`mutate_smp.sh` di R0535, `mutate_smp_bar.sh` di R0536, `mutate_lprof.sh` di R0537, `mutate_flip.sh` di R0539) **non partono già oggi, su `main`**. Nella prima versione di questa pagina avevo scritto che "mancava un file". È solo una parte: il revisore ha provato nelle sue copie e ha visto che, se si aggiungono i due file che non copiano (`tests/r0542_frozen_view.py` e la cartella delle modifiche dichiarate di R0542), **quelli di R0539 e di R0536 partono e passano la loro prova di partenza**, e poi si fermano su alcune prove i cui punti di riferimento nel testo sono stati riscritti da R0542. Quello di R0535 ha lo stesso guasto (ma nessuno ha ancora provato a ripararlo). Quello di R0537 non si può riparare: il pezzo che metteva alla prova (E-LPROF) è stato cancellato a R0541.

Perché conta adesso: questi programmi contengono **le uniche prove cattive** (i "mutanti") dei controlli B11, B12, F3 e R8, e R0543 sposta proprio B12 e aggiunge uno strato sotto B11, F3 e R8.

- **(b) Raccomandata dal Gate 2: "ripristinare ma con un limite".** Rimetto in funzione i tre riparabili (R0535, R0536, R0539), ciascuno **dove vive**, con una nota che dice cosa è stato cambiato (si copiano i due-tre file mancanti e si aggiornano solo i punti di riferimento vecchi); R0537 lo **metto in pensione** con una nota che spiega perché (il pezzo non esiste più). Limite: se un programma non si ripara senza cambiare il significato di una prova, mi fermo per quello, lo scrivo, e per quel programma vale (a). Nessuna prova viene scartata in silenzio, e quelle di B11, B12, F3 e R8 non si scartano mai senza dirtelo.
- **(a)** Non li tocchiamo (cambiamento più piccolo: il guasto c'era prima di R0543). In cambio R0543 **rimette per nome** nel suo programma le vecchie prove di B11, B12, F3 e R8, e io riscrivo la riga di registro R-MUT-RUNNERS-STALE perché non nomini una condizione che R0543 stessa già soddisfa.

**Raccomandazione: (b)** (il Gate 2 la preferisce; dà meno debito per la prossima release e rimette le prove dove devono stare).

**Risposta da copiare:** `S2 b` (oppure `S2 a`).

### S3 - Il "terzo strato", lo spostamento dell'impronta B12 e un commento in F3. Scegli sì o no.

Durante la prova ho trovato che due controlli già esistenti **si accorgono** di queste modifiche e vanno aggiornati, oltre ai tre che il Gate 0 aveva elencato, e il Gate 2 ne ha aggiunto un terzo (un commento):

1. Un controllo di R0536 (`check_smp_barrier.sh`, regola B12) tiene "congelato" il file `check_component_observation.sh` con la sua impronta; aggiungendo la riga (7d) l'impronta cambia, e va **spostata** alla nuova (con il vecchio valore annotato).
2. Il piccolo programma che sistema i controlli congelati (`tests/r0542_frozen_view.py`) riceve **un terzo strato**: oltre alle modifiche di R0539 e R0542, toglie anche quella di R0543, con la sua impronta, prima di confrontare con la base. Nessun controllo cambia il suo testo, solo questo file.
3. **Nuovo:** il commento in testa a F3 in `tests/check_smp_flip.sh` viene annotato (solo il commento, nessuna modifica di logica). È un file di controllo congelato, e per questo te lo chiedo.

**Raccomandazione: sì** (sono la conseguenza obbligata del "dichiarato dove vive" che hai già accettato altre volte).

**Risposta da copiare:** `S3 sì` (oppure `S3 no`).

### S4 - Il disco per il secondo avvio facoltativo (*MonkIsla*). Scegli il nome.

I due avvii facoltativi (un minuto ciascuno) sono *Bubble Bobble* e *MonkIsla*. In `~/Amiga_Floppy` per *MonkIsla* ci sono due file: `MonkIsla_orig.adf` e `card_MonkIsla.adf`. Non so con certezza che cosa contenga il secondo (non l'ho aperto): dal nome sembra una copia preparata per la scheda; il primo dal nome sembra l'originale.

**Raccomandazione: `MonkIsla_orig.adf`** (dal nome, l'originale; un avvio facoltativo non dovrebbe dipendere da un file preparato per la scheda). Se lo sai meglio di me, scegli tu..

**Risposta da copiare:** `S4 MonkIsla_orig` (oppure `S4 card_MonkIsla`). Se preferisci, puoi anche dirlo al foglio della seduta.

### S5 - Il "sì in blocco" per tutto il resto (nell'ADR è A-Q1, voci (i)-(xxi) meno quelle già chieste sopra)

Se non hai obiezioni, un solo "sì" copre le aggiunte qui sotto. Ognuna è spiegata in una riga; se una non ti convince, dimmi il numero e la tolgo.

**La regola che accende i core**
- **(i)** La condizione esatta: quattordici condizioni (compreso "layout = default"); è l'unica modifica del file. Tre di queste quattordici (`SUBSTRATE_PROBE`, `ENGINE_PROFILE`, `CORES_FORCE_WAIT`) oggi non cambiano mai il risultato, perché quelle configurazioni sono già rifiutate o spente da altre condizioni: le tengo come cintura di sicurezza (le avevi nella tua risposta Q1). Il test del testo le vede, il test delle 32 configurazioni no, ed è corretto così.
- **(ii)** Le forme esplicite restano: `-DAMINDS_SMP_CORES=ON` continua a costruire C, H, W e K come prima, `OFF` dà l'immagine di oggi; scrivere un'opzione che non fa niente (o la ricetta di prova `-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF`) dà comunque l'immagine vera.
- **(iii)** Il ramo: le immagini S (prima) si costruiscono dal commit di `main` prima dell'accensione, le F (dopo) dal ramo; un livello 2 rifiutato, un "non determinato" o uno STOP non uniscono niente.

**La regola che giudica**
- **(iv)** Dettagli della regola (rispetto a quella di R0539): i costi in cicli si guardano **solo** nelle finestre in cui l'immagine nuova **non** è già al tempo reale (se è al tempo reale non si vede un costo); `eff` è la mediana del `ratio` nuovo in ogni gruppo; blocchi da 5 finestre e almeno 5 finestre per titolo come prima; **tre** titoli, con *Workbench 1.3* fermo a `t=200`. **Limite dichiarato:** il gruppo di finestre giudicate si decide guardando solo l'immagine di oggi (quelle in cui non è al tempo reale), quindi un peggioramento nelle finestre in cui l'immagine di oggi era già in tempo reale non lo vede il "livello"; lo stampo nella tabella di tutte le finestre insieme al minimo del `ratio` nuovo in ogni gruppo, come lettura registrata e non giudicata.
- **(v)** Controlli di validità: sul `wk` (deve salire di almeno 1.000 a finestra da `t=35`; core 2 e 3 a `2/1`; nessun blocco `cores:`; una sola riga `[SMP]`); sull'immagine di prima `wk=3/2/1` sempre; **una differenza di stato fra le due immagini (V7) è uno STOP con una "lettura", non una ripetizione**; che cosa vuol dire "fallito" (STOP, avvio da ripetere, non determinato). **I campi che V7 confronta** (`frame pc dmacon bplcon0 color00 dsk chng gen`) li ho scelti io, non tu: sono i campi della riga di stato che dipendono solo dalla macchina emulata. E V7 è esatto solo fra immagini che avanzano allo stesso modo (vedi sopra: S e F sì, Reference e oggi su *State of the Art* no, 36 su 37). Il controllo V8 lo hai deciso sopra (S1).
- **(vi)** La previsione e come può fallire (sezione D7 dell'ADR): scritta qui, **prima** della seduta, e non modificata dopo; se la modifico dopo, è un problema da segnalare. Il modo di fallire è ora scritto nel `ratio` (che si vede sulla scheda), non nei cicli (che in C non si vedono).

**La seduta**
- **(vii)** I dettagli: il secondo avvio della prova di scrittura si ferma a `t=60` (R0531 diceva "1 minuto"; in realtà arrivò a `t=130`); gli avvii facoltativi a `t=60`, giudicati solo da "nessun `FATAL`/`WARNING`/`[FAIL]`" e dal fatto che sia stato stampato il blocco di fine corsa a `t=60` (il `wk` lo stampo ma non lo giudico); nomi `r0543-bench-s` / `-f` (anche per la prova di scrittura e i due facoltativi, con un altro disco); nove immagini costruite da cloni puliti da **un** programma che costruisce anche l'immagine "nuova con `OFF`" e controlla che sia identica all'immagine S. Il nome del disco di *MonkIsla* l'hai scelto in S4.
- **(viii)** La lettura della prova di scrittura (come R0531): `gen=26`, 26 commit e 26 settori, 0 errori, 0 fermate lunghe; il verificatore del disco dice `dirs=33 errors=0 unref=0 bmx=0`; al secondo avvio `gen=0` e `wt_commits=0` su ogni riga; l'impronta del file della scheda rispetto a quella di R0531 la registro ma **non** la giudico.
- **(xxi, nuova)** **Dopo la seduta mi dici a parole tue se immagine e suono erano come al solito, e il merge aspetta la tua risposta.** Se dici che qualcosa era diverso (un colore, un difetto visibile, un suono che manca o è sbagliato), è uno **STOP con una segnalazione**: non è un "livello", non si ripete, non si unisce niente e `main` resta con i core spenti. Il motivo: nessun controllo sulla scheda confronta immagine e suono di C, e senza questa regola uno "livello 1" dello script potrebbe unire un'immagine visibilmente sbagliata. "Non ho visto né sentito niente di diverso" va benissimo. L'alternativa è dire che immagine e suono non sono una condizione del merge.

**I controlli**
- **(ix)** Un programma di prova mio per le modifiche di R0543 (i vecchi quattro: vedi S2).
- **(x)** (vedi S3) Il terzo strato, lo spostamento dell'impronta B12 e il commento di F3.
- **(xi)** **La regola sullo `.bss`** (il controllo `check_rpi4_boot_image.sh` che oggi dà errore sull'immagine C): invece di un secondo numero "scelto a occhio", il limite si calcola dalla **dimensione della macchina scritta nel file ELF** stesso (`nm -S`). Per l'immagine di oggi il limite superiore è lo stesso di prima (8.388.608) ma **il limite inferiore sale** da 1.400.000 a 1.486.032 (la dimensione della macchina), cioè il controllo diventa un po' più severo; per C è `[5.060.736; 11.963.312)`. La differenza fra la macchina di C e quella di prima (3.574.704 byte) spiega quasi tutta la crescita dello `.bss` (3.576.336 byte); i 1.632 che restano sono le parti dei core. Il tetto di 8 MiB resta il vecchio numero "di buon senso", non una misura. L'alternativa è una seconda coppia di numeri fissi.
- **(xii)** Lo script di identità di R0541 prende **un** argomento in più (`ks` con `-DAMINDS_SMP_CORES=OFF`) e R0543 ne ha uno suo, più severo; la lista di base di R0541 non si tocca.
- **(xiii)** **La riga (7d)** e il suo meccanismo: una terza "vista" (`AM_CORES` solo, come l'immagine C) valutata da una funzione nuova che si ferma se non capisce una direttiva; le viste esistenti non si toccano; la lista dichiarata (R17 ×1, R18 (a) ×1 con 2 percorsi su 3 punti, R18 (b) ×2) è **calcolata facendola girare**; nove "mutanti" (modifiche cattive di prova) più i quattro in più del revisore la devono far fallire (uno deve invece restare "passa", perché non riguarda C), fra cui quello che (7c) non vede (un accesso aggiunto a C che H, W, K hanno già); riscrivo i commenti che dicono "ogni immagine di default".
- **(xiv)** Un nuovo controllo `tests/check_cores_default.sh` (la regola scritta, le 32 configurazioni, i segni, le costanti) registrato nel `CMakeLists.txt` principale (l'unica modifica di quel file), più i nuovi file della specifica (sezione 7.1).
- **(xv)** In più della seduta, a Gate 4: l'Oracolo con i core (`oracle_cores.sh`) sul commit dell'accensione, `verify`, `check_reference_frozen.sh`, e una rilettura "cieca" della regola in un clone nuovo.
- **(xvi)** Un **secondo lettore** della regola scritto in un altro linguaggio (Perl con numeri esatti), che deve dare lo stesso risultato su ogni caso di prova e sulle catture vere.
- **(xx, nuova)** **Un controllo "a mondo chiuso" (CD7).** La regola che accende i core è un elenco di cose che la spengono: se un giorno qualcuno aggiunge una nuova opzione `AMINDS_*` senza pensare ai core, l'immagine vera la segue in silenzio con i core accesi. Il nuovo controllo fallisce se esiste un'opzione `AMINDS_*` che non è né una delle quattordici condizioni né in una breve lista di esenti con il motivo (il nome dell'immagine, il nome del disco, due parametri di opzioni già presenti, l'opzione stessa). Chi aggiunge un'opzione deve così decidere. L'alternativa (un'unica opzione "profilo" che dice "immagine vera") non l'ho scelta perché aggiunge un'opzione e un secondo modo di dire la stessa cosa.

**Il registro e le note**
- **(xvii)** Righe nuove: R-CORES-STALEDIR (la cartella configurata senza ROM resta spenta; vale anche al contrario, e una frase fissa nel foglio della seduta dice "cartella nuova con un nome nuovo, leggi i due segni"), R-C-OUTPUT (nessun controllo sulla scheda confronta immagine e suono di C: restano le tue parole, S5 (xxi)), R-MUT-RUNNERS-STALE (vedi S2); e le disposizioni: R-CORES-ONVIEW si chiude al congelamento (risolta dalla riga (7d)); R-FQ-BOARD resta **solo con i suoi inneschi** (un titolo o un programma con un passo da **255** righe o più sulla scheda, che si legge in `max_step_cck`, già in ogni riga di stato: 255 × 227 = 57.885; un cambio della profondità; un `FATAL ... wait=fq`). Lo script stampa questo valore per ogni avvio F, compresi i facoltativi, così la chiusura "per ragionamento" si può controllare a ogni avvio, a costo zero. Ho tolto la frase "nessun titolo tuo ci arriva": il Gate 0 stesso dice che gli altri titoli non sono stati misurati.
- **(xviii)** Le annotazioni ai testi già ratificati, oltre alle cinque che avevi citato: ADR-0079 D11 / ADR-0081 D6.4 (C ora **viene provata**); ADR-0081 D17.7 (v); ADR-0078 D1-D2 (le tre varianti ora costruiscono con i core spenti); ADR-0081 D16; e gli aggiornamenti di fine release (file di stato, `CLAUDE.md`, `NEXT_BENCH_SITTING.md`).
- **(xix)** Nessuna affermazione di velocità rispetto al Reference; il default dell'host e la configurazione dell'Oracolo non cambiano.

**Risposta da copiare:** `S5 sì in blocco` (oppure `S5 sì tranne (xi)` e simili).

## 3. La risposta da copiare

Se vuoi accettare tutte le raccomandazioni:

> **«S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco.»**

(oppure indica le voci che vuoi cambiare, per esempio «S1 b; S2 a; S3 sì; S4 card_MonkIsla; S5 sì tranne (xi)»).

Dopo il tuo sì: ratifico ADR-0082, applico le annotazioni, apro il Gate 3 sul ramo `r0543-gate3` (codice, controlli, programmi, e il foglio della seduta in italiano) e mi fermo. **Non tocco la scheda: la seduta è tua.**
