# R0543 (accensione dei core di default) - Domande per Francesco (A-Q1), revisione 1

**Da mostrare a Francesco solo dopo che il Gate 2 (la revisione indipendente) è passato.** Il testo tecnico completo è in `docs/adr_0082.md` (ADR-0082, bozza) e nella specifica `specs/cores_default_flip.md`. Questa pagina dice solo che cosa devi decidere, in italiano semplice. Le prove fatte in una cartella di prova fuori dal progetto (poi cancellata) sono in `docs/prototype/`: non ho toccato il codice del progetto, né la scheda, e non ho fatto commit.

## 1. Che cosa decide ADR-0082, in breve

Le tue risposte del 13 ottobre (Q1-Q12) sono rispettate così come le hai date. In pratica:

- **L'immagine vera si accende con i core.** Quando costruisci l'immagine di sempre (con la Kickstart, e senza opzioni di ricerca) senza scrivere nient'altro, ora esce l'**immagine C**: Denise gira sul core 1. Tutte le altre immagini (quella senza Kickstart, quelle "hash" e "probe", quelle di ricerca, e le tre varianti `NO_MUSIC`, `BRINGUP_STAGES`, `VSYNC_PROBE`) restano com'erano. Scrivendo `-DAMINDS_SMP_CORES=OFF` si riottiene **identica, byte per byte, l'immagine di oggi**. L'ho provato: la nuova immagine è uguale byte per byte all'immagine C che già conosci, e con `OFF` torna quella di oggi; delle otto immagini di riferimento di R0541 ne cambia una sola, ed è proprio questa.
- **Il lavoro sta su un ramo** (`r0543-gate3`) e finisce su `main` solo se la seduta dà "livello 1" (o "livello 2" e sei tu ad accettare). Altrimenti `main` resta con i core spenti.
- **La seduta sulla scheda è tua** (otto avvii più i due facoltativi, circa 45 minuti). La regola che giudica è **a senso unico**: non punisce un miglioramento. Dichiaro **prima** quello che mi aspetto: sulla scheda l'immagine nuova gira **in tempo reale** (`ratio` 100) in tutti e tre i titoli, perché i core tolgono al core 0 almeno il 34,8 % della riga di lavoro nel caso peggiore misurato e ne basta il 23,2 % (*Capricorn One*), il 19,2 % (*State of the Art*) o il 10,1 % (*Workbench*). Se non va così, lo dice la regola, non io.
- **Cosa non so e non posso sapere da qui:** l'immagine C non è mai partita sulla scheda. Il suo codice dei core è lo stesso, istruzione per istruzione, di quello delle immagini H e K che hai già provato; la seduta serve a vedere il resto (come è collegata, e le tre cose che nessuno ha ancora fatto girare con i core: *Workbench 1.3*, la scrittura su disco, e i tre titoli in tempo reale).

## 2. Le domande

### Domanda 1 - I contatori di uscita (controllo V8): se l'immagine nuova è peggiore, può comunque essere "livello 1"? Scegli a o b.

**Il problema.** Durante la seduta confronto anche alcuni contatori di uscita (audio che si svuota, dischi che perdono dati, byte persi sulla seriale…) tra l'immagine di prima e quella nuova, finestra per finestra. Se nell'immagine nuova uno di questi è **peggiore**, cosa succede?

- **(a) Raccomandata.** Il risultato non può essere "livello 1": diventa al massimo "livello 2" (lo porto a te, con le finestre elencate). Non ferma la seduta e non fa ripetere niente.
- **(b)** Lo riporto soltanto, senza che cambi il risultato.

**Raccomandazione: (a)** (un'uscita peggiore, anche di poco, è comunque un peggioramento visibile e spetta a te).

### Domanda 2 - I quattro "ripetitori di prove" vecchi, rotti da R0541/R0542. Scegli a o b.

**Il problema.** Quando ho provato i controlli, ho scoperto che **i quattro programmi che mettono alla prova i vecchi controlli** (`mutate_smp.sh`, `mutate_smp_bar.sh`, `mutate_lprof.sh`, `mutate_flip.sh`, di R0535, R0536, R0537, R0539) **non partono più già oggi, su `main`**: da R0541/R0542 non copiano un file nuovo che i controlli ora usano, e uno di essi controllava un pezzo (E-LPROF) cancellato. Non è colpa di R0543, ma R0543 tocca proprio i controlli che quei programmi dovrebbero mettere alla prova.

- **(a) Raccomandata.** Non li ripariamo in questa release (sono quattro strumenti congelati): R0543 porta il **suo** programma di prova per le **sue** modifiche, e registro il problema come riga nuova (R-MUT-RUNNERS-STALE), con la regola che a Gate 3 li faccio girare una volta all'inizio e una alla fine per mostrare che falliscono nello stesso identico modo.
- **(b)** Li ripariamo ora (di più lavoro, quattro strumenti congelati modificati).

**Raccomandazione: (a)** (cambiamento più piccolo e corretto; il problema viene scritto nel registro).

### Domanda 3 - Due controlli che non erano nella lista del Gate 0. Scegli sì o no.

Durante la prova ho trovato che due controlli già esistenti **si accorgono** di queste modifiche e vanno aggiornati, oltre ai tre che il Gate 0 aveva elencato:

1. Un controllo di R0536 (`check_smp_barrier.sh`, regola B12) tiene "congelato" il file `check_component_observation.sh` con la sua impronta; aggiungendo la riga (7d) l'impronta cambia, e va **spostata** alla nuova (con il vecchio valore annotato).
2. Il piccolo programma che sistema i controlli congelati (`tests/r0542_frozen_view.py`) riceve **un terzo strato**: oltre alle modifiche di R0539 e R0542, toglie anche quella di R0543, con la sua impronta, prima di confrontare con la base. Nessun controllo cambia il suo testo, solo questo file.

**Raccomandazione: sì** (sono la conseguenza obbligata del "dichiarato dove vive" che hai già accettato altre volte).

### Domanda 4 - Il "sì in blocco" per tutto il resto

Se non hai obiezioni, un solo "sì" copre le aggiunte qui sotto. Ognuna è spiegata in una riga; se una non ti convince, dimmi il numero e la tolgo.

**La regola che accende i core**
- **(i)** La condizione esatta: quattordici condizioni (compreso "layout = default"); è l'unica modifica del file.
- **(ii)** Le forme esplicite restano: `-DAMINDS_SMP_CORES=ON` continua a costruire C, H, W e K come prima, `OFF` dà l'immagine di oggi; scrivere un'opzione che non fa niente (o la ricetta di prova `-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF`) dà comunque l'immagine vera.
- **(iii)** Il ramo: le immagini S (prima) si costruiscono dal commit di `main` prima dell'accensione, le F (dopo) dal ramo; un livello 2 rifiutato, un "non determinato" o uno STOP non uniscono niente.

**La regola che giudica**
- **(iv)** Dettagli della regola (rispetto a quella di R0539): i costi in cicli si guardano **solo** nelle finestre in cui l'immagine nuova **non** è già al tempo reale (se è al tempo reale non si vede un costo); `eff` è la mediana del `ratio` nuovo in ogni gruppo; blocchi da 5 finestre e almeno 5 finestre per titolo come prima; **tre** titoli, con *Workbench 1.3* fermo a `t=200`.
- **(v)** Controlli di validità: sul `wk` (deve salire di almeno 1.000 a finestra da `t=35`; core 2 e 3 a `2/1`; nessun blocco `cores:`; una sola riga `[SMP]`); sull'immagine di prima `wk=3/2/1` sempre; **una differenza di stato fra le due immagini (V7) è uno STOP con una "lettura", non una ripetizione**; che cosa vuol dire "fallito" (STOP, avvio da ripetere, non determinato).
- **(vi)** La previsione e come può fallire (sezione D7 dell'ADR): scritta qui, **prima** della seduta, e non modificata dopo; se la modifico dopo, è un problema da segnalare.

**La seduta**
- **(vii)** I dettagli: il secondo avvio della prova di scrittura si ferma a `t=60` (R0531 diceva "1 minuto"); gli avvii facoltativi a `t=60`, giudicati solo da "nessun `FATAL`/`WARNING`/`[FAIL]`" (il `wk` lo stampo ma non lo giudico); nomi `r0543-bench-s` / `-f` (anche per la prova di scrittura e i due facoltativi, con un altro disco); nove immagini costruite da cloni puliti da **un** programma che costruisce anche l'immagine "nuova con `OFF`" e controlla che sia identica all'immagine S; il disco di *MonkIsla*: propongo `MonkIsla_orig.adf` (in `~/Amiga_Floppy` ci sono anche `card_MonkIsla.adf`): **dimmi quale preferisci** al foglio della seduta.
- **(viii)** La lettura della prova di scrittura (come R0531): `gen=26`, 26 commit e 26 settori, 0 errori, 0 fermate lunghe; il verificatore del disco dice `dirs=33 errors=0 unref=0 bmx=0`; al secondo avvio `gen=0` e `wt_commits=0` su ogni riga; l'impronta del file della scheda rispetto a quella di R0531 la registro ma **non** la giudico.

**I controlli**
- **(ix)** (vedi domanda 2) Un programma di prova mio e i quattro vecchi lasciati com'erano.
- **(x)** (vedi domanda 3) Il terzo strato e lo spostamento dell'impronta B12.
- **(xi)** **La regola sullo `.bss`** (il controllo `check_rpi4_boot_image.sh` che oggi dà errore sull'immagine C): invece di un secondo numero "scelto a occhio", il limite si calcola dalla **dimensione della macchina scritta nel file ELF** stesso (`nm -S`): per l'immagine di oggi è esattamente la regola di prima, per C è `[5.060.736; 11.963.312)`. La differenza fra la macchina di C e quella di prima (3.574.704 byte) spiega quasi tutta la crescita dello `.bss`; il resto sono 1.632 byte delle parti dei core. L'alternativa è una seconda coppia di numeri fissi.
- **(xii)** Lo script di identità di R0541 prende **un** argomento in più (`ks` con `-DAMINDS_SMP_CORES=OFF`) e R0543 ne ha uno suo, più severo; la lista di base di R0541 non si tocca.
- **(xiii)** **La riga (7d)** e il suo meccanismo: una terza "vista" (`AM_CORES` solo, come l'immagine C) valutata da una funzione nuova che si ferma se non capisce una direttiva; le viste esistenti non si toccano; la lista dichiarata (R17 ×1, R18 (a) ×1 con 2 percorsi su 3 punti, R18 (b) ×2) è **calcolata facendola girare**; nove "mutanti" (modifiche cattive di prova) la devono far fallire, fra cui quello che (7c) non vede (un accesso aggiunto a C che H, W, K hanno già); riscrivo i commenti che dicono "ogni immagine di default".
- **(xiv)** Un nuovo controllo `tests/check_cores_default.sh` (la regola scritta, le 32 configurazioni, i segni, le costanti) registrato nel `CMakeLists.txt` principale (l'unica modifica di quel file), più i nuovi file della specifica (sezione 7.1).
- **(xv)** In più della seduta, a Gate 4: l'Oracolo con i core (`oracle_cores.sh`) sul commit dell'accensione, `verify`, `check_reference_frozen.sh`, e una rilettura "cieca" della regola in un clone nuovo.
- **(xvi)** Un **secondo lettore** della regola scritto in un altro linguaggio (Perl con numeri esatti), che deve dare lo stesso risultato su ogni caso di prova e sulle catture vere.

**Il registro e le note**
- **(xvii)** Righe nuove: R-CORES-STALEDIR (la cartella configurata senza ROM resta spenta), R-C-OUTPUT (nessun controllo sulla scheda confronta immagine e suono di C: restano le tue parole), R-MUT-RUNNERS-STALE; e le disposizioni: R-CORES-ONVIEW si chiude al congelamento (risolta dalla riga (7d)); R-FQ-BOARD resta **solo con i suoi inneschi** (un titolo o un programma con un passo da 256 righe o più sulla scheda; un cambio della profondità; un `FATAL ... wait=fq`).
- **(xviii)** Le annotazioni ai testi già ratificati, oltre alle cinque che avevi citato: ADR-0079 D11 / ADR-0081 D6.4 (C ora **viene provata**); ADR-0081 D17.7 (v); ADR-0078 D1-D2 (le tre varianti ora costruiscono con i core spenti); ADR-0081 D16; e gli aggiornamenti di fine release (file di stato, `CLAUDE.md`, `NEXT_BENCH_SITTING.md`).
- **(xix)** Nessuna affermazione di velocità rispetto al Reference; il default dell'host e la configurazione dell'Oracolo non cambiano.

## 3. La risposta da copiare

Se vuoi accettare tutte le raccomandazioni:

> **«A-Q1: sì; D1 a; D2 a; D3 sì.»**

(oppure indica le voci che vuoi cambiare, per esempio «A-Q1: sì tranne (xi); D1 b; D2 a; D3 sì; MonkIsla: card_MonkIsla.adf»).

Dopo il tuo sì: ratifico ADR-0082, applico le annotazioni, apro il Gate 3 sul ramo `r0543-gate3` (codice, controlli, programmi, e il foglio della seduta in italiano) e mi fermo. **Non tocco la scheda: la seduta è tua.**
