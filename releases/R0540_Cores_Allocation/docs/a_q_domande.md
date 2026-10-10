# R0540 - A-Q1, A-Q2 e A-Q3: ratifica dell'ADR-0079 (in parole semplici)

*Nota per la sessione: il Gate 2, tentativo 3, è passato con condizioni (PASS WITH CONDITIONS); le condizioni C3-1..C3-5 sono applicate nella revisione 3.1. Da mostrare a Francesco ora.*

Hai già risposto a Q1-Q11 il 10 ottobre. Da allora tre revisori indipendenti hanno letto l'ADR-0079 (tentativi 1, 2 e 3); i primi due hanno trovato errori nel testo (non nell'idea), il terzo l'ha passata con cinque condizioni, tutte di testo. Li ho corretti tutti: il testo è la revisione 3, poi la 3.1 (dopo il terzo revisore, solo correzioni di testo).

**Questa volta due tue risposte NON restano com'erano.** Le avevi date su una frase che ora sappiamo sbagliata:
- **Q3 (i)**: la tua pagina presentava l'attesa a inizio riga come una lettura di "nessuna attesa tra core dentro una riga" (il documento in inglese la chiamava "un barrier", ma tu non l'hai letto). Non ti avevamo detto che è in realtà un *secondo punto di sincronizzazione* e che per il Manifest il barrier è "l'unico" (vedi A-Q2).
- **Q7 (a)**: ti avevo detto che dove il Reference è frenato il confronto è "un minimo". **Non è così**: dove il Reference è frenato, non esiste nessun rapporto.

Quindi **ti chiedo di riconfermarle** (domande **A-Q2** e **A-Q3**, in fondo, con le alternative). Le altre (Q1, Q2, Q4, Q5, Q6, Q8, Q9, Q11) non cambiano. Q10 resta, ma una disposizione che approvava (R-BAR-SPACING) cambia: gruppo 6, (xxix).

**Rispondi prima ad A-Q2 (in fondo), poi al resto.** Il gruppo 1, (xxii), le righe di registro R-QUEUE-WAIT-READING e R-Q3-RETURN e la domanda sul Manifest presuppongono che in A-Q2 tu tenga la (i). **Se in A-Q2 scegli (ii), (iii) o (iv)** questi punti non si ratificano come scritti e l'ADR torna a me per una revisione sulla strada che scegli, prima di ratificare qualunque cosa:
- **(ii) errore quando la coda è piena** e **(iv) coda da 4.095**: cade l'attesa a inizio riga, quindi cadono il secondo punto di sincronizzazione, la domanda sul Manifest, l'emendamento all'ADR-0072 (Q4) e la riga R-QUEUE-WAIT-READING; la dimensione della coda (xxii) va ridecisa (con (ii) una coda bassa costerebbe un errore, non tempo); l'emendamento all'ADR-0066 D2 ha bisogno di un testo suo; R-Q3-RETURN si riscrive intorno all'errore di capacità.
- **(iii) record compatti**: la dimensione della coda, l'attesa e le sue righe si sostituiscono con un progetto di formato di record che qui non è fatto.
- **Resta sotto qualunque risposta:** il lucchetto degli accumulatori e Paula negli stessi punti del seriale (con i due controlli da separare), lo spostamento di `ring_r`, i limiti di tempo e la prova di vivezza logica sulle *altre* attese (fusione al confine, lucchetto, svuotamento P → S, svuotamento di reset), e i gruppi 2-6.

Poi ti chiedo di ratificare l'ADR. Per non farti leggere 34 punti, li ho raggruppati. Per ogni gruppo: di cosa si tratta, cosa propongo, e una riga da copiare. **Puoi depennare anche un singolo punto dentro un gruppo**: scrivi per esempio *"gruppo 3: sì, tranne (xxiii)"*. Il documento completo, con i numeri, è `docs/adr_0079.md` (in cima c'è il registro delle correzioni). I controlli delle citazioni danno "ALL QUOTATIONS PRESENT" (95 e 190 controlli).

**Cosa è cambiato rispetto alla prima versione, in breve:**
- **Errore sul numero 1.155 (nuovo).** Avevo scritto che un passo chiude al massimo 1.155 righe. L'ADR-0066 dice "almeno 577–1.155 ... di più con display e altro DMA" e che "non esiste alcun limite hardware": 1.155 è un **minimo**, non un massimo. Conseguenza: l'attesa a coda piena può in teoria verificarsi con **qualsiasi** profondità di coda, e la sicurezza del sistema non deve dipendere da una profondità. Ho rifatto i ragionamenti su questa base.
- L'immagine privata di Denise non condivide righe di cache con dati scritti dal core 0: era falso. L'indice di lettura delle righe (`ring_r`) sta accanto agli altri; in più il core 0 scrive anche gli accumulatori delle collisioni. Ora è un obbligo per il prossimo ADR (ADR-0080) spostarli.
- **Gli accumulatori delle collisioni (nuovo).** L'ADR-0066 D4 (già ratificato) li fa scrivere da tre parti sotto un solo lucchetto. L'ADR-0079 diceva "ogni dato condiviso ha un solo scrittore": ora questa è l'unica eccezione, scritta per nome. Il lucchetto entra nella tabella di chi aspetta chi, e se il core 1 si ferma dentro la sua sezione critica la macchina si ferma con un messaggio (`FATAL`), non resta appesa.
- **Paula (nuovo, completo).** Sul core 0 Paula viene elaborata esattamente negli stessi punti del calcolo seriale: alla chiusura della riga, **alla fine di ogni passo**, quando si collega o scollega l'audio e alla fine del reset. Solo il replay di Denise viene rimandato. C'è un controllo nel codice (`am_machine.c:348`) che oggi salta la fine-passo quando Denise è rimandata: il prossimo ADR deve separarlo, perché da lì dipende la divisione in campi che usa l'Oracle. Ci sarà un test, con mutanti.
- **L'obbligo "torna a te" è ora uno stop vero (nuovo).** Se il prossimo ADR non riesce a dimostrare che nessun programma legittimo può arrivare al `FATAL`, o se un `FATAL` compare su un programma legittimo, **Q3 torna a te**: prima che si scriva codice se manca una delle due prove nell'ADR-0080; dopo, se un `FATAL` compare su un programma legittimo nella prova sul PC o in una seduta: c'è una riga nuova nel registro (R-Q3-RETURN) con chi decide e quando. Ho anche separato due cose: la *vivezza logica* (nessun ciclo di attese, ogni attesa ha qualcosa che la fa avanzare; si dimostra con un predicato, senza timer) e il *limite di tempo* Δ (scelto in modo che il `FATAL` scatti solo su un core davvero fermo, mai su uno solo lento).
- Avevo scritto che "nessun testo" decide se aspettare all'inizio di una riga è permesso. Non è vero: il Manifest dice che il barrier è "l'unico punto di sincronizzazione", e questa attesa è un secondo punto. Vedi A-Q2 e la domanda sul Manifest.

**Due parole di spiegazione:**
- *"punto di sincronizzazione"*: un momento in cui un core si ferma finché l'altro non lo raggiunge. Il Manifest dice che ce n'è uno solo, il barrier a fine passo; l'attesa a coda piena sarebbe un secondo.
- *"limite per progresso"*: il timer riparte ogni volta che Denise fa un passo avanti; scade solo se per un tempo Δ non si muove affatto. Una riga lenta non lo fa scattare, un core fermo sì.
- *"salto indiretto"* (`br`/`blr`): un'istruzione che salta a un indirizzo calcolato a tempo di esecuzione invece che scritto nel codice; non si può sapere in anticipo dove va a finire, quindi il controllo sul codice del core 1 non può dimostrare che non esce dall'elenco permesso. Per questo è vietato.

---

## Gruppo 1 - La regola di attesa e il suo limite (punti i, xxv, xxvi, xxx, xxxi, xxxii)

*(L'attesa a coda piena e (xxxii) valgono solo se in A-Q2 tieni la (i); gli altri punti restano sotto qualunque risposta. Vedi "Rispondi prima ad A-Q2" in alto.)*

**Di cosa si tratta.** Quando la coda dei record è piena, il core 0 aspetta Denise all'inizio della riga successiva (la tua scelta Q3 i, che riconfermi in A-Q2; **se non la tieni, questa attesa cade**). Aggiungo: (a) **Paula negli stessi punti del seriale** (chiusura riga, fine di ogni passo, collegamento audio, fine reset), con il controllo di `am_machine.c:348` separato dal prossimo ADR e un test con mutanti; (b) **ogni attesa ha un limite di tempo "per progresso"**, anche l'attesa sul lucchetto degli accumulatori e quelle del reset: se Denise o il core 1 sono davvero fermi, la macchina si ferma con un messaggio chiaro (`FATAL`) invece di restare appesa in silenzio; (c) **gli accumulatori delle collisioni sono l'unica eccezione** a "un solo scrittore" (ADR-0066 D4 resta com'è); (d) il prossimo ADR deve dimostrare due cose, **separate**: che non c'è nessun ciclo di attese (vivezza logica), e che Δ è scelto in modo che il `FATAL` scatti solo su un core fermo; (e) **se una delle due prove manca, o se un `FATAL` compare su un programma legittimo, Q3 torna a te** (riga R-Q3-RETURN nel registro); (f) due obblighi per il prossimo ADR: spostare `ring_r` e gli accumulatori fuori dall'immagine di Denise, e decidere dove si legge il segnale di "anello pieno".
**Propongo.** Sì. Alternativa solo per (c): sostituire il lucchetto con uno scrittore unico (sarebbe un emendamento dell'ADR-0066 D4); propongo di no, perché D4 è ratificato e funziona.
**Risposta suggerita:** *"A-Q1 gruppo 1: sì."*

## Gruppo 2 - Il codice C sul core 1 (punti iii, iv, v, xx, xxvii in parte)

**Di cosa si tratta.** Finora i core secondari avevano solo assembler. Il programma di Denise è in C, quindi servono regole: può chiamare solo le funzioni di Denise più `memcpy`/`memset` (e funzioni di supporto del compilatore); include solo intestazioni neutre; niente PMU sul core 1 nell'immagine normale (solo nell'immagine di prova). Il controllo non si fa guardando le chiamate nel file finale (con `-flto` il compilatore può nascondere una chiamata copiandola dentro), ma **scorrendo le istruzioni del codice raggiungibile dal core 1**: nessuna istruzione vietata, nessun salto indiretto. Inoltre: l'immagine "hash" e quella normale non hanno la tabella S/P; quindi il passaggio S/P si prova solo sul PC.
**Propongo.** Sì a tutto.
**Risposta suggerita:** *"A-Q1 gruppo 2: sì."*

## Gruppo 3 - Il filo di sicurezza (tripwire) (punti vii, viii, ix, xix, xxi, xxiii, xxiv, xxvii in parte, xxxiii, xxxiv)

**Di cosa si tratta.** Il tuo Q4 resta: media di 5 secondi della classe P ≤ 96.450 cicli, quattro finestre, due avvii. Precisazioni:
- **Contatore (importante).** Il manuale Arm dice che il contatore dei cicli, quando un core dorme (`WFE`), può non contare. Se il core 0 dormisse mentre aspetta, il tempo T potrebbe risultare più basso del vero e il test passerebbe per errore. **Propongo:** nell'immagine di prova il core 0 non dorme mai durante i campi contati (aspetta "girando", come in R0536), più un controllo incrociato con l'orologio a tempo reale. **Nuovo (xxxiii):** anche l'immagine normale aspetta "girando" (così l'immagine di prova è davvero la normale in questo dettaglio) e un **controllo sul codice** nel Gate 3 verifica che nell'immagine di prova nessun `wfe`/`wfi` sia raggiungibile dal ciclo del core 0, con un mutante. Alternative: usare solo l'orologio a tempo reale, oppure contare i cicli di attesa a mano; oppure `WFE` nell'immagine normale con la differenza dichiarata.
- **Niente tolleranza (xix).** La prima versione permetteva "almeno 3 finestre valide su 4". Non l'avevi chiesto: **l'ho tolta.** Tutte e otto le finestre devono essere valide e sotto soglia; se una è invalida (per esempio la CPU è stata rallentata dal calore) torna a te con i dati, e decidi tu se ripetere. **Nuovo (xxxiv):** il numero minimo di campi contati per finestra e la tolleranza del controllo incrociato si dichiarano **prima** di qualunque cattura.
- **Un'etichetta in più (non è uno stop):** T corretto per il "layout" (`T_P'`). Il controllo dell'immagine usa 6,3 % di S (7.934 cicli), non i 4,8 mila della prima versione (era un numero sbagliato).
- **Il passaggio P → S (xxvii in parte):** quando la macchina passa dalla classe P alla S, il tempo di svuotamento della coda viene **addebitato alla classe P** (o riportato a parte), mai alla S: non deve favorire P.
- Tabella `SSPSSPSSPSSPPPPP`, indicizzata dal numero di campo modulo 16; mediana, p95 (che resta una segnalazione), campo peggiore, eventi PMU: come nella prima versione.
**Propongo.** Sì, con il contatore come sopra.
**Risposta suggerita:** *"A-Q1 gruppo 3: sì."* (oppure *"gruppo 3: sì, ma per il contatore uso l'orologio a tempo reale"*)

## Gruppo 4 - La misura del Reference sulla scheda (punti xi, xii, xiii, xxvii in parte)

**Di cosa si tratta.** La seduta di sei avvii (R F F R R F) per misurare quanto va il Reference (la macchina congelata) sulla scheda. Correzioni:
- **Regola di lettura più sicura.** Ogni finestra è **"esatta"** (la macchina è sempre in ritardo, quindi il numero è la sua vera capacità, anche se è 100 o più) oppure **"frenata"** (il numero è solo un minimo). Il **rapporto nuova macchina / Reference** (`ratio_F / ratio_R`) si stampa solo se il Reference è esatto; se è solo la nuova macchina a essere frenata, è un minimo ("F paced: floor"); **se è il Reference a essere frenato, non si stampa nessun rapporto** (sarebbe un massimo, la direzione pericolosa). Le conseguenze per te sono in **A-Q3**.
- **Motivo giusto** per usare il commit `40be259d`: è l'ultimo il cui "cuore" della macchina è identico al Reference. (Prima avevo scritto "la configurazione a 50 Hz", ma quella sta in `config.txt` sulla scheda, ed è uguale per tutti.) **Sulla scheda `config.txt` non deve cambiare durante i sei avvii**: lo scriverò nel foglio della seduta.
- **Fortuna del layout:** non la elimino. Ogni numero (R o F) porta con sé circa 6,3 % di variazione dovuta a come il compilatore ha disposto il codice. Lo dichiaro.
- I fogli di calcolo, le opzioni di compilazione e l'uso di `patch` al posto di `git apply` restano come prima.
**Propongo.** Sì (la regola; la tua scelta sul rapporto è A-Q3).
**Risposta suggerita:** *"A-Q1 gruppo 4: sì."*

## Gruppo 5 - Dimensioni, opzioni e ordine (punti ii, xvii, xxii, xxviii)

**Di cosa si tratta.**
- **Coda a 256 posti (xxii)** *(vale solo con A-Q2 (i): con (ii), (iii) o (iv) la dimensione si ridecide)*. Il picco misurato su *State of the Art* è **229 righe in un passo** (non 199, che era una stima mia). Restano 27 posti liberi. Non mi aspetto che l'attesa si attivi mai sui tre titoli, **ma nessuna profondità la esclude in teoria** (nessun limite hardware). Alternative: 512 posti (usa 3,4 MB per i record e 1,9 MB per le righe); oppure 4.095 con stop oltre (scartata: oltre 4.095 righe fallirebbe un programma legittimo che oggi la scheda esegue). **Propongo 256.**
- **Interruttore di build (ii).** Il codice per i core resta spento di default finché non passano le due sedute di R0541; accenderlo è un atto separato, deciso da te. **Alternativa: acceso di default non appena R0541 è congelata.** Propongo spento.
- **Ordinamento della coda con le operazioni atomiche C11 (xxviii, nuovo).** Nel codice della macchina l'ordine di scrittura/lettura della coda si esprime con atomici C11, non con istruzioni di barriera ARM: così la prova sul PC esegue lo stesso codice. È un vincolo per il prossimo ADR che né il Gate 0 né le tue risposte avevano. Il timer e la stampa del `FATAL` passano dallo strato HAL.
- **Regole numerate** (l'output è identico a quello seriale; cosa deve mostrare R0541).
**Risposta suggerita:** *"A-Q1 gruppo 5: sì, 256."* (oppure *"gruppo 5: sì, ma (ii) acceso di default"*)

## Gruppo 6 - Burocrazia e registro (punti vi, x, xiv, xv, xvi, xxix)

**Di cosa si tratta.** Il rifiuto del hash-image si toglie solo dopo che la seduta (b) dà "uguale"; E-LPROF si cancella con un primo commit di sola cancellazione; **sette** righe nuove nel registro (compresa R-Q3-RETURN); annotazioni e correzioni a ADR-0072, ADR-0066 (D2, D3 e ora anche **D4, il lucchetto**), ADR-0067, ADR-0063 (sono **emendamenti** dove cambia il senso, non semplici note); i test di R0540 si registrano nella `CMakeLists.txt` come in R0535-R0539. **Nuovo (xxix):** il registro R-BAR-SPACING (la distanza fra celle condivise) aveva la disposizione "resta", che tu avevi approvato con Q10; ora dichiaro che il suo **innesco è scattato** (per la riga di cache di `ring_r` e degli accumulatori): è un cambio di quella disposizione.
**Propongo.** Sì.
**Risposta suggerita:** *"A-Q1 gruppo 6: sì."*

---

## Domanda separata - Il Manifest (punto xviii) - qui scegli solo tu

*(Vale solo se in A-Q2 tieni la (i).)*

**Di cosa si tratta.** Il Manifest §17.3 dice che il barrier è "l'unico punto di sincronizzazione". L'attesa a inizio riga, dentro un passo di più righe, è **un secondo punto** (il barrier è definito come il confine del passo, ADR-0063 D1). La lettura che serve all'ADR è: un punto *tra* due righe non è *dentro* una riga, e "unico punto" vale per ciò che viene pubblicato, non per il controllo del flusso. **Questa lettura non l'hai scritta tu**: la pagina da cui hai risposto presentava la (i) come lettura di "nessuna attesa tra core dentro una riga" e non ti diceva né che il §17.3 chiama il barrier "l'unico punto di sincronizzazione", né che l'ADR-0072 aveva vietato un'attesa simile. In A-Q2 ti chiedo se la adotti. Inoltre l'ADR-0072 aveva già deciso, nel caso del log di presentazione, che un'attesa a inizio riga era "vietata": la differenza è solo la posizione. Quindi questa scelta **riapre una lettura già ratificata**, e te lo dico apertamente.

**Opzioni.**
- **(a)** Lasciare il Manifest com'è: la lettura vive nell'ADR-0079. **Precedente:** l'ADR-0066 A1 (b), da te ratificato il 5 ottobre, "una lettura ratificata, non un risultato di audit", fuori dalla lettera del §17.3, è rimasto in un ADR senza toccare il Manifest.
- **(b)** Scrivere un erratum al §17.3 (come l'Erratum E1 del 2 ottobre): "un'attesa *tra* due righe, all'inizio di un record, è controllo del flusso permesso". **Precedente:** E1.

**Cosa propongo, e cosa dice il revisore.** Propongo **(a)**: c'è il precedente dell'ADR-0066; l'attesa non dovrebbe mai attivarsi sui tre titoli; e se si attiva, la domanda si riapre da sola. Il revisore indipendente ritiene entrambe difendibili e **(b) più pulita**, perché il Manifest vale più di un ADR (§11.1). Toccare il Manifest è solo tuo; io non lo modifico.
**Risposta suggerita:** *"Manifest: (a)."* (oppure *"Manifest: (b)"*)

## A-Q2 - Tieni Q3 (i), sulla premessa corretta?

**Cosa è cambiato.** *Cosa ti avevamo detto.* La pagina in italiano da cui hai risposto il 10 ottobre (Q3) presentava la (i) come una lettura del Manifest §17.3 ("nessuna attesa tra core dentro una riga"): *"questo però è una tua lettura del Manifest §17.3 ...: io la leggo così, per l'ADR-0072 invece sarebbe (ii)"*. **Non usava la parola "barrier"**: l'ha usata solo il documento di release in inglese, ed era sbagliata. *Cosa non ti avevamo detto.* (1) Il §17.3 dice anche che "il barrier alla sua fine è l'unico punto di sincronizzazione della macchina": questa attesa è **un secondo punto**, perché l'ADR-0063 D1 definisce il barrier come il confine del passo, e un inizio di riga dentro un passo di più righe non lo è. (2) L'ADR-0072 Q4 (ratificato) aveva chiamato vietata un'attesa simile ("su più core sarebbe un'attesa, che il §17.3 vieta") quando sta subito dopo il tick del chipset: la differenza è solo la posizione; la pagina diceva soltanto che per l'ADR-0072 sarebbe (ii). L'attesa cambia solo *quando* un risultato si calcola, mai *quale* (ε = 0). In più ho scoperto che **non esiste alcun limite hardware** alle righe che un passo legittimo può chiudere: l'attesa può scattare su un programma legittimo con qualsiasi profondità, e la sua sicurezza è una dimostrazione che deve portare l'ADR-0080, con uno stop vero se non la porta. **La domanda è la stessa: tieni la (i), sapendo questo? Niente qui presume che la tua risposta di allora resti o cada.**

**Opzioni.**
- **(i)** tenere Q3 (i): coda limitata (256), attesa all'inizio della riga dopo, un limite di tempo per ogni attesa, la prova a carico dell'ADR-0080, Q3 che ti torna se fallisce;
- **(ii)** errore terminale quando la coda è piena (l'aspettativa dell'ADR-0072): **cade l'attesa a coda piena, il secondo punto di sincronizzazione e tutto ciò che ne dipende, ma i limiti di tempo restano**: la fusione al confine (ADR-0066 D4), il lucchetto, lo svuotamento P → S e gli svuotamenti di reset ne hanno bisogno con qualunque risposta, insieme alla prova di vivezza logica; e la scheda si ferma su un blit lungo legittimo che il PC esegue (il passo di 585 righe di R0522, su uno schedule a core);
- **(iii)** record compatti (l'altro ramo dell'ADR-0066 D2): un nuovo formato di record, un progetto a sé, non dimensionato qui;
- **(iv)** coda da 4.095 posti con errore terminale oltre (scartata nelle Alternative 4: fallisce comunque un programma legittimo oltre 4.095 righe, perché non c'è limite hardware, e costa 27,4 MB di record e 15,1 MB di righe).

**Cosa propongo: (i).** È l'unica opzione **progettata qui** in cui un programma legittimo non viene rifiutato per mancanza di capacità della coda, **data la dimostrazione che deve portare l'ADR-0080** (non vuol dire che nessun programma legittimo possa fermare la scheda: un limite di tempo scaduto su un core davvero fermo, o una prova mancata, possono ancora farlo, ed è a questo che serve R-Q3-RETURN; la (iii) non è progettata qui e potrebbe qualificarsi anch'essa); sui tre titoli l'attesa non dovrebbe mai scattare (picco misurato 229 righe in un passo, al più 230 record pendenti, 255 che una coda da 256 ne tiene); e le righe R-QUEUE-WAIT-READING e R-Q3-RETURN riaprono la domanda se un titolo riempie la coda o se l'ADR-0080 non porta la prova. Il costo, detto chiaramente: un secondo punto di sincronizzazione che nessun testo ratificato ammette, e un obbligo di dimostrazione per il prossimo ADR. Se tieni (i), vale anche la domanda sul Manifest. **Cosa succede con le altre risposte è scritto in alto, in "Rispondi prima ad A-Q2".**
**Risposta suggerita:** *"A-Q2: (i)."* (oppure *"(ii)"*, *"(iii)"*, *"(iv)"*; con una di queste tre, l'ADR torna a me prima di ratificare il resto)

## A-Q3 - Tieni Q7 (a), sulla conseguenza corretta?

**Cosa è cambiato.** Hai risposto Q7 (a), "un minimo dove il Reference è frenato", pensando che dove il Reference legge 100 o più il rapporto sia un minimo. **Quella premessa era sbagliata.** Il limite di tempo del governatore è cumulativo: una finestra del Reference che legge 100 o più con `late == fields` è una lettura **esatta** della sua capacità; una finestra è "frenata" solo se `late < fields`. Dove il **Reference è frenato**, `ratio_R` lo sottostima e `ratio_F / ratio_R` (nuova macchina su Reference) sarebbe un **massimo**, la direzione pericolosa per un denominatore del milestone: **quindi la regola non stampa nessun rapporto, non un minimo.** Un minimo esiste solo dove è frenata la macchina **nuova** e il Reference è esatto.

**La conseguenza.** Le finestre in cui il Reference è frenato (R0510-A leggeva 99-102 su *State of the Art*) **possono non dare nessun rapporto per quel titolo**, e il milestone può arrivare alla seduta finale senza un rapporto contro il Reference per quel titolo. Per la fase pesante di *Capricorn One* il vecchio valore era 95, ma era un'altra macchina (D7.1): se il Reference lì sia esatto lo dirà la seduta (per ora solo per analogia).

**Opzioni.**
- **(a)** tenere Q7 (a) con la regola corretta: nessun rapporto dove il Reference è frenato, un minimo dove è frenata la nuova macchina, nessuna soglia numerica;
- **(b)** (a) più una soglia minima per il milestone, che richiede i numeri (la aggiungi tu dopo la seduta);
- **(c)** un banco senza freno per entrambe le immagini: **è l'unica opzione che dà un rapporto su ogni titolo**, *State of the Art* compreso. **I costi veri:** il Reference è definito (`reference/README.md`) come l'albero della macchina e le sue intestazioni, "e nient'altro": uno strato HAL senza freno lo lascia intatto. Però cambiano entrambe le immagini (il braccio R non gira più sullo strato HAL con cui girava il Reference; il braccio F non è l'immagine che si consegna); il rapporto significherebbe la capacità della macchina senza freno, non ciò che si vede sulla scheda; servono due immagini fatte apposta, con le loro ricette, compilazioni e controlli, e una modifica all'HAL che R0540 non fa e che richiede un suo Gate 1; la fortuna del layout resta;
- **(d)** (a), con la fase pesante di *Capricorn One* **fissata prima della seduta** come titolo del rapporto e *State of the Art* riportato come "nessun rapporto: Reference frenato" se lo è (differisce da (a) solo perché si decide in anticipo);
- **(e)** (a) più **un limite superiore etichettato dove il Reference è frenato**: si stampa `ratio_F / ratio_R` come "al più X", mai come rapporto. Dove R è frenato `ratio_R` è sottostimato, quindi il quoziente è un massimo; un "al più" sotto 1 mostrerebbe che la nuova macchina è più lenta del Reference anche dove nessun rapporto si può dichiarare. Costi: è la direzione che la regola aveva escluso perché pericolosa per un denominatore; qualcuno può leggere "al più" come un risultato; non può mai essere la cifra del milestone; e cambia D7.5 e la sezione 4 della specifica (lo scrive la prossima revisione, se lo scegli).

**Cosa propongo: (a).** La regola è quella sicura; il numero che manca, se manca, è un fatto sul freno del Reference, non un difetto. **Mi baso sui costi veri della (c)** (una modifica all'HAL fuori da questo release, la misura di una macchina che non si consegna, due immagini in più), non sul fatto che "sostituirebbe il Reference" (il Reference è l'albero della macchina e non cambia). La (c) resta possibile dopo la seduta, al prezzo di quel lavoro e di una seconda seduta. **Ma dico il limite con onestà: la (c) è l'unica strada per un rapporto contro il Reference su ogni titolo, e con la (a) *State of the Art* potrebbe restarne senza. Se quel rapporto lo vuoi, la (c) è la risposta giusta e la (a) no.** La (d) è la (a) con il titolo deciso in anticipo; la (e) si può aggiungere alla (a) se vuoi vedere la direzione dove R è frenato.
**Risposta suggerita:** *"A-Q3: (a)."* (oppure *"(b)"*, *"(c)"*, *"(d)"*, *"(e)"*)

---

**In una riga, se accetti tutto come propongo:** *"A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i gruppi, 256; Manifest: (a)."* (Se A-Q2 non è (i), il resto aspetta la revisione.)
