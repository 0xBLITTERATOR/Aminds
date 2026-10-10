# R0539 (SMP Flip) - Domande per Francesco (A-Q1), versione 2

Il testo tecnico completo è in `docs/adr_0078.md` (revisione 2). Questa pagina dice solo che cosa devi decidere, in italiano semplice. La revisione indipendente (Gate 2) ha trovato 8 condizioni e nessun errore bloccante; sono tutte applicate. Resta la tua ratifica.

## 1. Che cosa decide ADR-0078, in breve

Fino a oggi i tre core "in più" della Raspberry (core 1, 2, 3) restano spenti nelle immagini che usi davvero: l'opzione `AMINDS_SMP` è spenta di default. ADR-0078 la **accende di default**: ogni immagine per la scheda fa partire i core 1-3 in attesa (non fanno nulla di utile, aspettano) e abilita anche sul core 0 l'uso del calcolo in virgola mobile (sono 7 istruzioni in `boot.S`, solo nelle immagini con `AMINDS_SMP`). Le immagini "hash" e "probe" restano senza i core extra e vanno compilate scrivendo `-DAMINDS_SMP=OFF`. All'avvio si stampa **una riga corta** se tutto va bene, e le tre righe lunghe solo se c'è qualcosa di strano. Prima di dichiarare chiusa la cosa, **tu fai un benchmark sulla scheda** (4 avvii: S F F S, due titoli) e una regola scritta in anticipo dice se la velocità è peggiorata: livello 1 passa, livello 2 decidi tu, livello 3 ci si ferma.

Le tue risposte del 10 ottobre (Q1-Q9) sono rispettate. Qui sotto trovi solo quello che è stato **aggiunto** rispetto alle tue risposte.

## 2. Le domande

### Domanda 1 - Quale controllo per la "fase pesante" (C1). Scegli a, b o c.

**Il problema.** La regola originale guardava la **mediana** su tutte le finestre in cui la scheda è sotto il tempo reale. Se un rallentamento colpisce solo la fase più pesante (per esempio gli ultimi 25 secondi di *Capricorn One*), la mediana non lo vede: ho provato su una tua registrazione vera (R0537) un +8% solo lì, e la vecchia regola dava "livello 1, passa". Non va bene, perché quelle sono proprio le fasi per cui il benchmark esiste.

**Le tre opzioni** (provate sulle registrazioni vere, `docs/prototype/tier_recompute_result.txt`):

- **(a) Raccomandata.** Oltre alla mediana generale, si giudica ogni **blocco di 5 finestre consecutive** (cioè 25 secondi di tempo Amiga) con la stessa regola del livello 1, e conta il blocco peggiore. Un blocco minimo di 3 finestre (se la fase è più corta di 5, si giudica intera). Risultato: un +8% solo nella fase pesante di *Capricorn One* diventa livello 3; lo stesso in 10 finestre di *State of the Art* diventa livello 3; due avvii veri della stessa immagine restano livello 1. **Limite onesto:** un rallentamento di una o due sole finestre (5-10 secondi) non si vede. Inoltre, essendo un controllo più severo, rende un po' più probabile un livello 2 o 3 dovuto al solo "caso" della disposizione del codice.
- **(b)** Si guarda anche il terzo di finestre con il valore più basso (le più pesanti). Più semplice, ma in *State of the Art* le finestre più basse sono sparse, e un rallentamento di 5 finestre in mezzo non lo vede.
- **(c)** Si pone un limite alla peggiore finestra singola. Vede anche una sola finestra, ma è il più nervoso: una finestra strana può dare un falso allarme (anche se due avvii veri dell'identica immagine differiscono al massimo dello 0,48%).

**Raccomandazione: (a).**

### Domanda 2 - Dove vive il codice del Gate 3 finché non leggiamo il risultato (C8). Scegli ramo o main.

**Il problema.** Dal Gate 3 in poi il codice avrebbe `AMINDS_SMP` acceso di default. Se sta su `main`, chiunque compili `main` (tu compreso) ottiene un'immagine **non ancora validata** dal benchmark.

- **Ramo (raccomandato).** Il lavoro del Gate 3 sta su un ramo `r0539-gate3`, pubblicato (pushed). Viene unito a `main` solo dopo che il livello è letto: livello 1 subito, livello 2 solo se decidi tu. Le immagini S ed F per il benchmark si costruiscono dai commit, quindi il benchmark non ha bisogno di `main`. La cartella del progetto resta su `main` per tutto il tempo, come vuoi tu.
- **Main.** Il codice sta su `main` e `main` ha il valore acceso durante l'intervallo prima del benchmark. Più semplice, ma `main` dà un'immagine non validata.

**Raccomandazione: ramo.**

### Domanda 3 - "Sì in blocco" per tutto il resto

Se non hai obiezioni, un solo "sì" copre queste aggiunte (le prime otto c'erano già, le ultime quattro sono nuove nella revisione 2). Ognuna è spiegata in una riga; se una non ti convince, dimmi il numero e la tolgo.

**Cosa stampa la scheda**
- **(i)** Se c'è qualcosa di strano all'avvio, si stampano le tre righe lunghe di **tutti** i core (non solo del core che ha il problema): il confronto fra core è proprio la diagnosi.
- **(ii)** Il testo esatto della riga corta e che cosa vuol dire "tutto regolare".
- **(iii)** Le immagini di ricerca (fault test, barrier, line profile) stampano sempre le tre righe lunghe.
- **(xi) NUOVO.** Nelle immagini di ricerca le tre righe ora escono **tutte dopo** il terzo core, non una alla volta. Il contenuto e l'ordine non cambiano; cambia solo il momento in cui escono.

**La regola del benchmark**
- **(iv)** Le soglie del benchmark. **Cosa è cambiato rispetto a ciò che avevi accettato, detto chiaro:** in R0535 il "2%" era una **linea di segnalazione** sui cicli per istruzione ("va riportato"). Qui il 2% si applica ai **cicli per campo** ed è una **linea di superamento** ("se lo supera, non passa"). Cioè il 2% si sposta da "segnalazione sui cicli per istruzione" a "superamento sui cicli per campo". Avevi già detto sì nel Gate 0 con la stessa formulazione, ma è un cambiamento e ti chiedo di confermarlo.
- **(x) NUOVO.** Che cosa ferma il benchmark: se la scheda si **blocca**, stampa un errore (`FATAL`) o manca `core0-fp=ok` su un avvio con i core extra, **ci si ferma e si annota** il problema (non si ripete l'avvio: la macchina è deterministica e ripetere nasconderebbe la prova). Si ripete solo se la registrazione è danneggiata (byte persi, cavo staccato). Se le finestre sono meno di 5, la questione va a te.

**Come si controllano i vecchi test**
- **(v)** I vecchi controlli (R0535-R0537) vengono mantenuti con un meccanismo "toglie la modifica prima di confrontare", invece di spostare il commit di riferimento.
- **(vi)** Si modificano alcune asserzioni vecchie (R10, B11 e un test unitario di R0535) perché dicono "core 0 non viene toccato".
- **(vii)** Un nuovo file in `tools/` (il filtro per istruzioni FP/SIMD) e la registrazione dei nuovi test nel `CMakeLists.txt` principale. In più (nuovo, C3-C5) il controllo FP/SIMD non può più "passare a vuoto" se il filtro manca, e i test di mutazione devono dimostrare di essere uccisi dalla regola giusta.

**Messaggi e registro**
- **(ix) NUOVO.** Il messaggio di rifiuto della build "hash" cambia la **spiegazione**: non più "le righe `[SMP]` rovinerebbero la cattura", ma "non esiste ancora una cattura hash sulla scheda con i core extra". Il rifiuto resta. La vecchia spiegazione l'ho giudicata sbagliata leggendo il codice dello strumento, ma **non l'ho eseguito** per verificarlo. Alternativa: lasciare la frase vecchia e aggiungere solo l'istruzione.
- **(viii)** Due problemi che esistevano già (`AMINDS_ENGINE_PROFILE` non compila, `AMINDS_LAYOUT=pin` fallisce) vengono annotati, non corretti.
- **(xii) NUOVO.** Nuove righe nel registro dei rischi (R-C0-EL3FP, R-FLIP-DECL, R-FLIP-STALEDIR, R-FLIP-SCAN e le due precedenti) che legano le release future.

## 3. Una nota su cui riflettere (C6): il primo avvio con i core extra potrebbe bloccarsi senza dire nulla

**Che cosa può succedere.** Il processore della Raspberry (Cortex-A72) all'accensione **blocca** il calcolo in virgola mobile (lo manda a un livello più alto, EL3). Il core 0 funzionerà solo se il firmware, prima di passare il controllo al nostro codice, ha già tolto questo blocco. Se non l'ha fatto, il core 0 si blocca e **non stampa niente**. Ci sono due segni diversi, che nel foglio di istruzioni del benchmark sono scritti:

1. **Registrazione completamente vuota** (nemmeno il banner): si è bloccato nella prima istruzione nuova di `boot.S`.
2. **Registrazione che finisce al marcatore 3 senza il marcatore 4**: si è bloccato nel controllo del calcolo in virgola mobile.

**Perché le prove dicono che probabilmente non succederà.** (1) I core 1-3 hanno già fatto la stessa cosa nella release R0535 con lo stesso firmware e hanno risposto `fp=ok`: il blocco non c'era per loro. (2) Il sorgente pubblico del firmware scrive proprio il valore che toglie il blocco. (3) Il core 0 esegue lo stesso codice del firmware prima di noi. **Il punto debole:** il passaggio (3) è dedotto, non osservato, e il sorgente pubblico non è necessariamente il binario che hai sulla scheda. Per questo il primo avvio con i core extra è **l'unica osservazione vera** del core 0.

**Se succede.** Si spegne, si segna come problema (non si ripete), si torna a `-DAMINDS_SMP=OFF` e l'immagine precedente resta sulla scheda SD. È un blocco, non un danno.

Non devi decidere nulla qui: serve solo che tu sappia che il primo avvio F è anche la verifica di questo punto.

## 4. Cosa aspettarsi dal benchmark

Il "caso" della disposizione del codice vale circa il 6,3% tra immagini della stessa sorgente, più delle soglie (circa 1,3% e 2%). Quindi **è più probabile un livello 2 o 3 che un livello 1**, e un livello 3 può essere un falso allarme dovuto solo alla disposizione. Non è un difetto del metodo: è il progetto che hai accettato (le tre fasce); lo dico perché nessuno resti sorpreso.

## 5. Risposta suggerita

> **A-Q1: sì; C1 a; C8 ramo**

Se vuoi cambiare qualcosa: "A-Q1: sì tranne (ix); C1 b; C8 main", e simili.
