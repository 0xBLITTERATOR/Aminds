# R0561 - Domande per Francesco (Gate 0)

**Bozza dell'emendamento (ADR-0022 A1, revisione 4). Il Gate 2 (cieco, su Opus, contro il codice di Gate 3 di R0559) ha dato BLOCCATO ai tentativi 1 e 2 (difetti di testo e di prove, corretti) e PASSA al tentativo 3 (Opus, 2026-11-15), con otto osservazioni non bloccanti, tutte applicate in questa revisione. Il Gate 2 raccomanda; l'approvazione è tua. L'emendamento attende la tua ratifica. Nessuna decisione presa.** Le risposte suggerite sono mie; le decisioni sono tue. Il testo tecnico è in `docs/research/r0561_lazy_cia/gate0_findings.md` e in `adr_0022_a1_draft.md`.

**In una frase.** Il tick E dei due CIA (ogni quinto colour clock: due chiamate a funzione) viene applicato solo quando qualcuno lo guarda (una lettura o una scrittura della CPU, un underflow con interrupt abilitato, l'hash di riga, un reset) e non a ogni tick; il risultato visibile resta identico bit per bit. Sul PC: nessuna immagine, suono, hash di riga o traccia del bus cambia (400 semi x 400.000 colour clock contro il Reference, Oracolo a epsilon = 0 su quattro titoli, da solo e sopra il prototipo audio di R0559), e il **99,6 % dei tick E viene saltato** su ogni titolo; **il guadagno di tempo sul PC è debole e misurato su un host carico**: da solo il prototipo legge +2,3 / +2,1 / -1,4 / +2,1 % sui quattro titoli (nel rumore), sopra il prototipo audio toglie 0,7-2,9 punti.

**Una cosa onesta prima delle domande: sulla board il guadagno è piccolo.** Contando le istruzioni con il compilatore della board, il tick E dei due CIA costa circa **44 istruzioni ogni quinto colour clock** (due chiamate da 17) e con il debito circa 8: **risparmio di circa 7 istruzioni per colour clock, cioè circa 1,6 mila istruzioni a riga, l'1,0 % delle 151-156 mila di Spooky Town**. In cicli: **circa 1,0 mila a riga** all'IPC medio del core (0,5 mila se le istruzioni tolte costassero 1/3 di ciclo, 1,6 mila se costassero un ciclo; nessun minimo garantito). Il deficit è **3,6 mila a t = 40** (100.088 contro B = 96.450) e circa 1 mila nei crediti. Sul PC questa release **non misura un guadagno da solo** (+2,3 / +2,1 / -1,4 / +2,1 %: da zero non si distingue; sopra il prototipo audio, 0,7-2,9 punti, su un host carico). Il -4,4 / -5,7 % che vedi nei documenti è **del prototipo P1 di R0545, su un altro host**, non di questa release: era più grande del lavoro tolto (la variante che toglie solo le chiamate a vuoto misurava zero) e il suo meccanismo non è stabilito. Nessuna cifra del PC va portata sulla board come "cifra del CIA". **Il CIA da solo non chiude t = 40 per conteggio di istruzioni; potrebbe appena coprire i crediti.** È una stima, la board decide.

## Q1 - Quanto avanzo con R0561, dato che R0559 potrebbe bastare?

**Di cosa si tratta.** A R0559 hai risposto, come ricevuto: *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*. L'opzione b di quella domanda, nel testo di R0559 (scritto dalla sessione, scelto con la tua lettera), diceva: *"Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro)."* **Se il CIA viene dopo è quindi una tua decisione**; questa domanda è quella decisione, per la parte che si può preparare prima della seduta. Con il tuo *"Parallelo Si"* R0561 è stata preparata in parallelo. Il Gate 2 è già stato eseguito due volte sul codice di Gate 3 di R0559 (ramo `r0559-gate0`): sei difetti di testo e di prove nei primi due tentativi, corretti; il terzo ha passato. Il costo di andare avanti è il Gate 3 su Opus (il Gate 2 è fatto) e una terza immagine nella seduta; il costo di fermarsi è una seduta in più se serve.

- **a)** Avanzo fino al Gate 3 (codice e prove sul PC, tutto esatto) in parallelo, **ma non unisco a `main` e non avvio l'immagine (3) sulla board** finché non vedi i numeri di (1) e (2) e decidi tu: la visita è una sequenza, e (3) parte solo se dopo (2) la regola L non passa ancora. Costo: Gate 3 su Opus; guadagno: se serve, l'immagine è già pronta per la stessa visita.
- **b)** Mi fermo dopo la ratifica dell'emendamento: niente codice finché non vedi la seduta di R0559 (+ R0562 A). Costo: se serve, una seduta in più.
- **c)** Mi fermo dopo questo Gate 2: l'emendamento resta bozza finché non dici tu, nessuna ratifica, nessun codice.

**Consiglio: a).** Motivo: è quello che hai chiesto con "Parallelo Si", la seduta è una sola visita con immagini impilate, e la tua clausola di R0559 Q3 b resta rispettata perché non si unisce nulla senza i tuoi numeri. **Se R0559 da sola (o con R0562 A) passa la regola L, R0561 resta pronta e non unita.**

## Q2 - Il percorso degli accessi della CPU ai CIA

**Di cosa si tratta.** Oggi la memoria chiama direttamente `am_cia_read` e `am_cia_write` (ADR-0022 D3: la freccia memoria -> CIA). Per pagare il debito prima di ogni accesso serve un punto unico. È una modifica di architettura (§6.3), quindi la ratifichi tu.

- **a)** Due funzioni nuove del chipset (`am_chipset_cia_read`, `am_chipset_cia_write`) che pagano e poi chiamano il CIA; la memoria chiama quelle. Un solo posto che paga, contato dal controllo strutturale; la freccia resta a senso unico.
- **b)** La memoria chiama due funzioni pubbliche `pay` e `arm` del chipset attorno alle chiamate attuali. Meno codice mosso, ma il pagamento diventa pubblico e il controllo strutturale non può più garantire "chiamato solo in tre punti dello stesso file".

**Consiglio: a).** Motivo: è la forma di R0559 (il pagamento è `static`, chiamato in punti contati) e il difetto che Gate 2 di R0559 ha trovato due volte era proprio un pagamento fuori posto.

## Q3 - La seduta sulla board: cosa leggere su ogni immagine

**Di cosa si tratta.** Una visita, immagini impilate: (1) R0559; (2) R0559 + R0562 A, con la sonda di R0562 (core 0 fuori dal processo del bus: un avvio di *Spooky Town*, che si legge a parte e qui non è contato); (3) R0559 + R0562 A + R0561, solo se Q1 lo vuole e decidi tu. Per la tua regola *"quando sul PC le immagini sono identiche saltiamo il test sulla board"* (poi *"a"*: immagini e suono, non i kernel) e il tuo *"Oracolo no"* di R0559, **le righe dei tre titoli e l'Oracolo non girano**: valgono se sul PC le immagini non sono identiche, e questa release dice che lo saranno. Restano *Spooky Town* con la regola L sull'immagine F e, a tua scelta, S1 (core 0 in cicli a riga).

- **a)** F e S1 su tutte e tre le immagini (sei avvii).
- **b)** F su tutte e tre; S1 solo su (1) e su (3): la differenza tra i due dà il guadagno di R0562 A + R0561 insieme, in cicli (quattro avvii).
- **c)** Solo F; se la regola L passa a un'immagine, mi fermo lì.

**Consiglio: b).** Motivo: il CIA vale circa 0,5-1,6 mila cicli a riga su centomila: F non lo vede, S1 sì. **S1 su (1) e (3) dà il guadagno di R0562 A e R0561 insieme, non quello di R0561 da solo**; per quello serve S1 anche su (2), cioè l'opzione a) (sei avvii). Se (1) passa la regola L, (3) non serve (la sonda di R0562 resta nella visita).

## Q4 - Ratificando R0561 cambi due frasi del tuo ADR-0041 A1

**Di cosa si tratta.** R0561 mette `cia_lazy_debt` e `cia_lazy_left` dopo i due campi audio di R0559. Questo cambia due frasi dell'ADR-0041 A1 che hai già ratificato (*"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*). Alla lettera, dalla bozza di R0559 (ramo `r0559-gate0`, testa `9d66c5b8`, `releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md`):

- D2, riga 32: *"at the end of the struct, after its last member"*. Dopo R0561 i campi audio non sono più l'ultimo membro.
- D5 O5, riga 82: *"compares every byte of the chipset except those of `aud_percnt_stored`, `aud_lazy_debt` and `aud_lazy_left` (and `den_rec`, as today) by `memcmp` over the ranges between them"*. Dopo R0561 `am_chipset_state_equal` non confronta con `memcmp` né `cia_a` e `cia_b` (ne confronta la vista esatta) né i due campi del CIA (li salta).

**Ratificare R0561 vuol dire modificare anche queste due frasi, e nient'altro del testo dell'ADR-0041 A1.** Vengono annotate sul posto, con la data, senza cancellarle. Lo stesso presupposto ("i due campi audio sono gli ultimi byte della struct") sta anche in quattro punti del codice e dei test di R0559, annotati sul posto nello stesso modo al Gate 3: il `_Static_assert` con il suo messaggio (`am_chipset.c:5791-5798`), il commento di `am_chipset_state_equal` (`am_machine.c:1588-1596`), il commento alla dichiarazione dei due campi (`am_chipset.h:2913-2919`) e l'etichetta e il commento del controllo strutturale (`check_audio_lazy_structure.sh:340`, `:57-58`). Una frase dell'ADR-0041 A1 resta com'è perché è ancora vera nella sostanza: in D6 (d), riga 110, *"(it misses the debt at the struct's end)"*: un confronto del prefisso fino a `clxdat` continua a non vedere il debito audio, che sta dopo il prefisso, e ora nemmeno quello del CIA. Il resto dell'ADR-0041 A1 non cambia.

- **a)** Sì: ratificando R0561 modifichi quelle due frasi.
- **b)** No: R0561 non si ratifica in questa forma.

**Consiglio: a)**, ma la domanda conta solo se Q1 va avanti.

---

*Non è una domanda:* il test differenziale contro il Reference è obbligatorio come per R0559 (il tuo Q1 a), e la riga di Oracolo sulla board non gira (il tuo "Oracolo no"), salvo che tu dica diversamente.


---

## Le sue risposte (2026-11-15, come ricevute)

> R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a

La seconda parte è di R0561 (la prima, l'ADR-0085 A4, è registrata sul ramo `r0562-gate0`). Lette contro le opzioni qui sopra, ciascuna con la lettera scelta da lui:

- **"ratifico"**: l'ADR-0022 Emendamento A1 è ratificato come scritto (`adr_0022_a1_draft.md`, revisione 4, Gate 2 PASS al tentativo 3, Opus).
- **Q1 a**: la Q1 come scritta qui sopra, opzione (a): avanzo fino al Gate 3 (codice e prove sul PC) in parallelo, **ma non unisco a `main` e non avvio l'immagine (3) sulla board** finché non vede i numeri di (1) e (2) e decide lui. La clausola della Q3 b di R0559 (*"decidi tu cosa viene dopo (CIA, governatore, altro)"*) resta quindi intera: la decisione se il CIA viene dopo è ancora sua, sui numeri.
- **Q2 a**: la Q2 come scritta, opzione (a): il pagamento è del chipset (`am_chipset_cia_read` / `am_chipset_cia_write`, `static`, chiamato in punti contati).
- **Q3 b**: la Q3 come scritta, opzione (b): F su tutte e tre le immagini; S1 solo su (1) e su (3). La differenza dà il guadagno di R0562 A e R0561 **insieme**, non quello di R0561 da solo (scritto nella domanda). Se (1) passa la regola L, (3) non serve.
- **Q4 a**: ratificando R0561 modifica le due frasi (6) e (7) dell'ADR-0041 A1, e nient'altro del suo testo. Le annota sul posto al Gate 3, datate, senza cancellarle; lo stesso per i quattro punti del codice e dei test di R0559.

**Che cosa resta suo.** Il merge di R0561 e l'avvio dell'immagine (3) nella visita: questa ratifica non li decide (la Q3 b di R0559 resta: i numeri della seduta gli arrivano, e decide lui). Gate 3 su Opus (`gate-new-mechanism-implementation`), sopra il codice di R0559 come lascia il suo Gate 3.
