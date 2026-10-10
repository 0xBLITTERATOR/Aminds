# R0540 - A-Q1: ratifica dell'ADR-0079 (in parole semplici)

*Nota per la sessione: da mostrare a Francesco solo dopo che il Gate 2, tentativo 2, è passato.*

Hai già risposto a Q1-Q11 il 10 ottobre. Da allora un revisore indipendente ha letto l'ADR-0079 e ha trovato due errori nel testo (non nell'idea) e alcune correzioni da fare. Le ho fatte tutte: il testo è la revisione 2. **Le tue risposte non cambiano**: Denise sul core 1, coda piena = attesa all'inizio della riga dopo (Q3 i), 256 posti, la stessa prova di sicurezza (tripwire).

Ora ti chiedo di ratificare l'ADR. Per non farti leggere 27 punti, li ho raggruppati. Per ogni gruppo: di cosa si tratta, cosa propongo, e una riga da copiare. Il documento completo, con i numeri, è `docs/adr_0079.md` (in cima c'è il registro delle correzioni). I controlli delle citazioni danno "ALL QUOTATIONS PRESENT" (95 e 132 controlli).

**Cosa è cambiato rispetto alla prima versione, in breve:**
- Avevo scritto che l'immagine privata di Denise non condivide righe di cache con dati scritti dal core 0. Era falso: l'indice di lettura delle righe (`ring_r`) sta accanto agli altri. Ora è un obbligo per il prossimo ADR (ADR-0080) spostarlo.
- La regola di attesa (coda piena) poteva bloccare un programma legittimo, perché Paula (l'audio) veniva elaborata solo a fine passo. Ora Paula viene elaborata alla fine di ogni riga, sul core 0, e ogni attesa ha un limite di tempo "per progresso". Se il prossimo ADR non riesce a dimostrare che nessun programma legittimo può arrivare a quel limite, la tua risposta Q3 torna a te.
- Avevo scritto che "nessun testo" decide se aspettare all'inizio di una riga è permesso. Non è vero: il Manifest dice che il barrier è "l'unico punto di sincronizzazione", e questa attesa è un secondo punto. Lo scrivo ora chiaramente. Vedi la domanda sul Manifest, più sotto.

---

## Gruppo 1 - La regola di attesa e il suo limite (punti i, xxv, xxvi)

**Di cosa si tratta.** Quando la coda dei record è piena, il core 0 aspetta Denise all'inizio della riga successiva (la tua scelta Q3 i). Aggiungo: (a) Paula viene elaborata a fine di ogni riga sul core 0; (b) ogni attesa ha un limite di tempo che riparte a ogni passo avanti di Denise; se Denise è davvero ferma, la macchina si ferma con un messaggio chiaro (`FATAL`) invece di restare appesa in silenzio; (c) il prossimo ADR deve dimostrare che un programma legittimo non arriva mai a quel limite; (d) due obblighi per il prossimo ADR: spostare `ring_r` fuori dall'immagine di Denise, e decidere dove si legge il segnale di "anello pieno" (oggi dipende dal tempo).
**Propongo.** Sì. Se il prossimo ADR non riesce a dimostrarlo, la domanda Q3 torna a te (non decido io).
**Risposta suggerita:** *"A-Q1 gruppo 1: sì."*

## Gruppo 2 - Il codice C sul core 1 (punti iii, iv, v, xx, xxvii in parte)

**Di cosa si tratta.** Finora i core secondari avevano solo assembler. Il programma di Denise è in C, quindi servono regole: può chiamare solo le funzioni di Denise più `memcpy`/`memset` (e funzioni di supporto del compilatore); include solo intestazioni neutre; niente PMU sul core 1 nell'immagine normale (solo nell'immagine di prova). **Novità:** il controllo non si fa più guardando le chiamate nel file finale (con `-flto` il compilatore può nascondere una chiamata copiandola dentro), ma **scorrendo le istruzioni del codice raggiungibile dal core 1**: nessuna istruzione vietata, nessun salto indiretto. Inoltre: l'immagine "hash" e quella normale non hanno la tabella S/P; quindi il passaggio S/P si prova solo sul PC.
**Propongo.** Sì a tutto.
**Risposta suggerita:** *"A-Q1 gruppo 2: sì."*

## Gruppo 3 - Il filo di sicurezza (tripwire) (punti vii, viii, ix, xxi, xxiii, xxiv, xix)

**Di cosa si tratta.** Il tuo Q4 resta: media di 5 secondi della classe P ≤ 96.450 cicli, quattro finestre, due avvii. Precisazioni:
- **Contatore (nuovo, importante).** Il manuale Arm dice che il contatore dei cicli, quando un core dorme (`WFE`), può non contare. Se il core 0 dormisse mentre aspetta, il tempo T potrebbe risultare più basso del vero e il test passerebbe per errore. **Propongo:** nell'immagine di prova il core 0 non dorme mai durante i campi contati (aspetta "girando", come in R0536), più un controllo incrociato con l'orologio a tempo reale. Alternative: usare solo l'orologio a tempo reale, oppure contare i cicli di attesa a mano.
- **Niente tolleranza.** La prima versione permetteva "almeno 3 finestre valide su 4". Non l'avevi chiesto: **l'ho tolta.** Tutte e otto le finestre devono essere valide e sotto soglia; se una è invalida (per esempio la CPU è stata rallentata dal calore) torna a te con i dati, e decidi tu se ripetere.
- **Un'etichetta in più (non è uno stop):** T corretto per il "layout" (`T_P'`), per vedere se la fortuna del layout ha pesato. E il controllo dell'immagine usa 6,3 % di S (7.934 cicli), non i 4,8 mila della prima versione (era un numero sbagliato).
- Tabella `SSPSSPSSPSSPPPPP`, indicizzata dal numero di campo modulo 16; mediana, p95 (che resta una segnalazione), campo peggiore, eventi PMU: come nella prima versione.
**Propongo.** Sì, con il contatore come sopra.
**Risposta suggerita:** *"A-Q1 gruppo 3: sì."* (oppure *"gruppo 3: sì, ma per il contatore uso l'orologio a tempo reale"*)

## Gruppo 4 - La misura del Reference sulla scheda (punti xi, xii, xiii, xxvii in parte)

**Di cosa si tratta.** La seduta di sei avvii (R F F R R F) per misurare quanto va il Reference (la macchina congelata) sulla scheda. Correzioni:
- **Regola di lettura più sicura.** Prima dicevo "se il Reference arriva a 100 è frenato, quindi il confronto è un minimo". Era sbagliato in una direzione pericolosa. Ora ogni finestra è **"esatta"** (la macchina è sempre in ritardo, quindi il numero è la sua vera capacità) oppure **"frenata"** (il numero è solo un minimo). Il rapporto Reference/nuova macchina si stampa solo se il Reference è esatto; se è frenato, non si stampa nessun rapporto.
- **Motivo giusto** per usare il commit `40be259d`: è l'ultimo il cui "cuore" della macchina è identico al Reference. (Prima avevo scritto "la configurazione a 50 Hz", ma quella sta in `config.txt` sulla scheda, ed è uguale per tutti.) **Sulla scheda `config.txt` non deve cambiare durante i sei avvii**: lo scriverò nel foglio della seduta.
- **Fortuna del layout:** non la elimino. Ogni numero (R o F) porta con sé circa 6,3 % di variazione dovuta a come il compilatore ha disposto il codice. Lo dichiaro.
- I fogli di calcolo, le opzioni di compilazione e l'uso di `patch` al posto di `git apply` restano come prima.
**Propongo.** Sì.
**Risposta suggerita:** *"A-Q1 gruppo 4: sì."*

## Gruppo 5 - Dimensioni, opzioni e ordine (punti ii, xxii, xvii)

**Di cosa si tratta.**
- **Coda a 256 posti.** Il picco misurato su *State of the Art* è **229 righe in un passo** (non 199, che era una stima mia). Restano 27 posti liberi. Non mi aspetto che l'attesa si attivi mai sui tre titoli. Alternative: 512 posti (usa 3,4 MB per i record e 1,9 MB per le righe); oppure 4.095 con stop oltre (scartata: aggiungerebbe un errore che la scheda oggi non ha). **Propongo 256.**
- **Interruttore di build.** Il codice per i core resta spento di default finché non passano le due sedute di R0541; accenderlo è un atto separato, deciso da te.
- **Regole numerate** (l'output è identico a quello seriale; cosa deve mostrare R0541).
**Risposta suggerita:** *"A-Q1 gruppo 5: sì, 256."*

## Gruppo 6 - Burocrazia e registro (punti vi, x, xiv, xv, xvi)

**Di cosa si tratta.** Il rifiuto del hash-image si toglie solo dopo che la seduta (b) dà "uguale"; E-LPROF si cancella con un primo commit di sola cancellazione; sei righe nuove nel registro; annotazioni e correzioni a ADR-0072, ADR-0066, ADR-0067, ADR-0063 (ora sono **emendamenti** dove cambia il senso, non semplici note); i test di R0540 si registrano nella `CMakeLists.txt` come in R0535-R0539.
**Propongo.** Sì.
**Risposta suggerita:** *"A-Q1 gruppo 6: sì."*

---

## Domanda separata - Il Manifest (punto xviii) - qui scegli solo tu

**Di cosa si tratta.** Il Manifest §17.3 dice che il barrier è "l'unico punto di sincronizzazione". L'attesa a inizio riga, dentro un passo di più righe, è **un secondo punto** (il barrier è definito come il confine del passo, ADR-0063 D1). La tua risposta Q3 (i) la legge così: un punto *tra* due righe non è *dentro* una riga, e "unico punto" vale per ciò che viene pubblicato, non per il controllo del flusso. Inoltre l'ADR-0072 aveva già deciso, nel caso del log di presentazione, che un'attesa a inizio riga era "vietata": la differenza è solo la posizione. Quindi questa scelta **riapre una lettura già ratificata**, e te lo dico apertamente.

**Opzioni.**
- **(a)** Lasciare il Manifest com'è: la lettura vive nell'ADR-0079. **Precedente:** l'ADR-0066 A1 (b), da te ratificato il 5 ottobre, "una lettura ratificata, non un risultato di audit", fuori dalla lettera del §17.3, è rimasto in un ADR senza toccare il Manifest.
- **(b)** Scrivere un erratum al §17.3 (come l'Erratum E1 del 2 ottobre): "un'attesa *tra* due righe, all'inizio di un record, è controllo del flusso permesso". **Precedente:** E1.

**Cosa propongo, e cosa dice il revisore.** Propongo **(a)**: c'è il precedente dell'ADR-0066; l'attesa non dovrebbe mai attivarsi sui tre titoli; e se si attiva, la domanda si riapre da sola. Il revisore indipendente ritiene entrambe difendibili e **(b) più pulita**, perché il Manifest vale più di un ADR (§11.1). Toccare il Manifest è solo tuo; io non lo modifico.
**Risposta suggerita:** *"Manifest: (a)."* (oppure *"Manifest: (b)"*)

## A-Q2

Nessuna. La correzione dell'errore sull'attesa non ha richiesto di cambiare la tua risposta Q3: l'attesa resta dove e per il motivo che hai scelto. Cambia solo che ora ha condizioni scritte e dimostrabili; se non reggono, la domanda torna a te (gruppo 1).

---

**In una riga, se accetti tutto come propongo:** *"A-Q1: sì a tutti i gruppi, 256; Manifest: (a)."*
