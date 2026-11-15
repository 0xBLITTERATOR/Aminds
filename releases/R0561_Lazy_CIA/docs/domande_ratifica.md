# R0561 - Domande per Francesco (Gate 0)

**Bozza dell'emendamento (ADR-0022 A1, revisione 1) scritta; Gate 2 NON eseguito (per tua istruzione gira dopo il codice di Gate 3 di R0559); 2026-11-16. Nessuna decisione presa.** Le risposte suggerite sono mie; le decisioni sono tue. Il testo tecnico è in `docs/research/r0561_lazy_cia/gate0_findings.md` e in `adr_0022_a1_draft.md`.

**In una frase.** Il tick E dei due CIA (ogni quinto colour clock: due chiamate a funzione) viene applicato solo quando qualcuno lo guarda (una lettura o una scrittura della CPU, un underflow con interrupt abilitato, l'hash di riga, un reset) e non a ogni tick; il risultato visibile resta identico bit per bit. Sul PC: nessuna immagine, suono, hash di riga o traccia del bus cambia (400 semi x 400.000 colour clock contro il Reference, Oracolo a epsilon = 0 su quattro titoli, da solo e sopra il prototipo audio di R0559), e il **99,6 % dei tick E viene saltato** su ogni titolo; **il guadagno di tempo sul PC è debole e misurato su un host carico**: da solo il prototipo legge circa +2 % (nel rumore), sopra l'audio toglie 0,7-2,9 punti.

**Una cosa onesta prima delle domande: sulla board il guadagno è piccolo.** Contando le istruzioni con il compilatore della board, il tick E dei due CIA costa circa **44 istruzioni ogni quinto colour clock** (due chiamate da 17) e con il debito circa 8: **risparmio di circa 7 istruzioni per colour clock, cioè circa 1,6 mila istruzioni a riga, l'1,0 % delle 151-156 mila di Spooky Town**. In cicli: **circa 1,0 mila a riga** all'IPC medio del core (0,5 mila se le istruzioni tolte costassero 1/3 di ciclo, 1,6 mila se costassero un ciclo; nessun minimo garantito). Il deficit è **3,6 mila a t = 40** (100.088 contro B = 96.450) e circa 1 mila nei crediti. Il -4 / -5 % che vedi sul PC **è più grande del lavoro tolto** (la variante che toglie solo le chiamate a vuoto misura zero, R0545) e **il meccanismo non è stabilito**: non va portato sulla board come "cifra del CIA". **Il CIA da solo non chiude t = 40 per conteggio di istruzioni; potrebbe appena coprire i crediti.** È una stima, la board decide.

## Q1 - Quanto avanzo con R0561, dato che R0559 potrebbe bastare?

**Di cosa si tratta.** Con il tuo *"Parallelo Si"* R0561 è preparata in parallelo, ma il tuo Q3 b di R0559 (*"se la regola L ancora non passa, portami i numeri"*) resta in piedi. Il codice di Gate 3 di R0559 è ora sul suo ramo (`r0559-gate0`), quindi Gate 2 di R0561 può partire quando vuoi. Il costo di andare avanti è Gate 2 e Gate 3 su Opus e una terza immagine nella seduta; il costo di fermarsi è una seduta in più se serve.

- **a)** Avanzo fino al Gate 3 (codice e prove sul PC, tutto esatto) in parallelo, **ma non unisco a `main` e non avvio l'immagine (3) sulla board** finché non vedi i numeri di (1) e (2) e decidi: la visita è una sequenza, e (3) parte solo se dopo (2) la regola L non passa ancora. Costo: Gate 2 e Gate 3 su Opus; guadagno: se serve, l'immagine è già pronta per la stessa visita.
- **b)** Mi fermo dopo la ratifica dell'emendamento (Gate 2 incluso): niente codice finché non vedi la seduta di R0559 (+ R0560). Costo: se serve, una seduta in più.
- **c)** Mi fermo adesso: nessun Gate 2, l'emendamento resta bozza finché non dici tu.

**Consiglio: a).** Motivo: è quello che hai chiesto con "Parallelo Si", la seduta è una sola visita con immagini impilate, e il tuo Q3 b resta rispettato perché non si unisce nulla senza i tuoi numeri. **Se R0559 da sola (o con R0560) passa la regola L, R0561 resta pronta e non unita.**

## Q2 - Il percorso degli accessi della CPU ai CIA

**Di cosa si tratta.** Oggi la memoria chiama direttamente `am_cia_read` e `am_cia_write` (ADR-0022 D3: la freccia memoria -> CIA). Per pagare il debito prima di ogni accesso serve un punto unico. È una modifica di architettura (§6.3), quindi la ratifichi tu.

- **a)** Due funzioni nuove del chipset (`am_chipset_cia_read`, `am_chipset_cia_write`) che pagano e poi chiamano il CIA; la memoria chiama quelle. Un solo posto che paga, contato dal controllo strutturale; la freccia resta a senso unico.
- **b)** La memoria chiama due funzioni pubbliche `pay` e `arm` del chipset attorno alle chiamate attuali. Meno codice mosso, ma il pagamento diventa pubblico e il controllo strutturale non può più garantire "chiamato solo in tre punti dello stesso file".

**Consiglio: a).** Motivo: è la forma di R0559 (il pagamento è `static`, chiamato in punti contati) e il difetto che Gate 2 di R0559 ha trovato due volte era proprio un pagamento fuori posto.

## Q3 - La seduta sulla board: cosa leggere su ogni immagine

**Di cosa si tratta.** Una visita, immagini impilate: (1) R0559; (2) R0559 + R0560 (il costo di `bpl_tick`); (3) R0559 + R0560 + R0561 (solo se Q1 lo vuole). Per la tua regola *"quando sul PC le immagini sono identiche saltiamo il test sulla board"* (poi *"a"*: immagini e suono, non i kernel) e il tuo *"Oracolo no"* di R0559, **le righe dei tre titoli e l'Oracolo non girano**: valgono se sul PC le immagini non sono identiche, e questa release dice che lo saranno. Restano *Spooky Town* con la regola L sull'immagine F e, a tua scelta, S1 (core 0 in cicli a riga).

- **a)** F e S1 su tutte e tre le immagini (sei avvii).
- **b)** F su tutte e tre; S1 solo su (1) e su (3): la differenza tra i due dà il guadagno di R0560 + R0561 in cicli (quattro avvii).
- **c)** Solo F; se la regola L passa a un'immagine, mi fermo lì.

**Consiglio: b).** Motivo: il CIA vale circa 0,5-1,6 mila cicli a riga su centomila: F non lo vede, S1 sì, e S1 su (1) e (3) basta per attribuire il guadagno senza sei avvii. Se (1) passa la regola L, le altre immagini non servono.

---

*Non è una domanda:* il test differenziale contro il Reference è obbligatorio come per R0559 (il tuo Q1 a), e la riga di Oracolo sulla board non gira (il tuo "Oracolo no"), salvo che tu dica diversamente.
