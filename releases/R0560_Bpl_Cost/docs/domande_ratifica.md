# R0560: le domande a Francesco

**Modello in uso per questo documento: Sonnet 5.5** (il default; nessuna deviazione).

Il Gate 0 è fatto (`docs/research/r0560_bpl_cost/gate0_findings.md`). Il quadro in breve:
- Il costo che R0556 ha messo in `bpl_tick` è un effetto del compilatore sull'intera funzione, non il lavoro della mappatura. Sul PC (compilatore host) lo vedo: la funzione cresce di 26 istruzioni.
- **Sul codice della board (gcc 15, `-flto`) non lo vedo**: la funzione con la mappatura ha 2.636 istruzioni, senza 2.640. Quindi il guadagno sulla board è **non dimostrato** e può essere zero.
- Il rimedio che consiglio è una tabella di 16 celle al posto del `if`: esatto per costruzione (verificato su tutti i 65.536 valori di BPLCON0), nessun nuovo stato, C17 puro. Sul PC, a pari condizioni, guadagna circa l'1-2 % della macchina intera (-0,9 % *Spooky Town*, -2,3 % *Capricorn One*, -1,4 % *State of the Art*, nulla su *Workbench 1.3*), cioè circa 1,5-4 % del core 0. È meno dei 3,5-4,5 % che R0558 aveva misurato.
- Immagini, suono e Oracolo: identici sul PC (digest su quattro titoli; Oracolo allo zero contro il Reference sui tre titoli; *Spooky Town* byte per byte uguale alla macchina attuale).

## Q1. Apro R0560 con la tabella?

- (a) **Sì, una release piccola**: solo la tabella, rifatta la misura sull'albero di R0559, giudicata dalla board nelle immagini impilate (R0559; R0559 + R0560; + R0561).
- (b) La metto dentro R0561 (CIA pigro) come voce, senza una release a sé.
- (c) No: accetto i 3,5-4,5 % e passo avanti.

**Consiglio (a).** Costa poche righe, è esatta, e la seduta con le immagini impilate esiste comunque: la riga di R0560 si legge confrontando le immagini. Onestamente il guadagno atteso sulla board è basso (0-2 % del core 0, un decimo circa di quello dell'audio pigro); se vuoi spendere meno, (b) è la seconda scelta. (c) è difendibile.

## Q2. Che cosa la fa restare, che cosa la toglie?

La board dice se serve. Con S1 leggo il lavoro del core 0 (`O_P`) finestra per finestra tra R0559 e R0559 + R0560 (stesso contenuto, quindi confronto a coppie). Non so ancora se S1 risolve 1-2 k cicli su 100 k, perché non c'è mai stata una ripetizione di boot.
- (a) **Resta solo se `O_P` scende in modo leggibile (il guadagno è più grande del rumore che vedo in S1); altrimenti la tolgo** (il codice torna alla forma di R0559, nessun danno).
- (b) Resta comunque se l'Oracolo e i digest passano (è esatta e innocua).
- (c) Il criterio lo fissiamo dopo la prima lettura.

**Consiglio (a).** Il "No Magic" del progetto vuole una ragione per ogni riga; una tabella che non fa guadagnare nulla non ha ragione di restare.

## Q3. Serve un'annotazione in ADR-0026?

La regola (BPU = 7 in lores si legge come 4) non cambia, e A2.7 resta vera parola per parola. Cambia solo come è scritta nel codice.
- (a) **Nessun emendamento né annotazione**: basta la specifica del Gate 1 e il Release Document.
- (b) Una riga di annotazione in ADR-0026 A2 ("la forma nel codice: R0560").
- (c) Un Emendamento A1 vero e proprio.

**Consiglio (a).** (c) sarebbe cerimonia senza decisione dentro.

## Q4. `noinline`: lo escludo definitivamente?

È un'estensione di GCC (il nucleo `src/machine/` è C17 puro; l'attributo oggi vive solo nell'HAL) e nelle mie misure disturbate non va più veloce. (a) **Lo escludo dal nucleo**; (b) lo ammetto solo se la tabella non basta. **Consiglio (a).**

## Cosa non ho potuto stabilire (da sapere prima di rispondere)

- Il guadagno sulla board: stimato 0-2 % del core 0, debole.
- Perché R0558 vedeva il 3,5-4,5 % su *Spooky Town* e io il -0,9 % della macchina intera sui primi 6.000 campi: non risolto. Una misura a lunghezza piena e a carico controllato è il primo passo del Gate 3.
- Le misure sul PC con il carico alto (13-23, prima della regola del blocco) sono scartate; i numeri sopra sono quelli ripetuti con il blocco (carico 5-15, registrato riga per riga).

Una seduta sulla board resta tua (Bare-Metal Target Validation). Non ne ho fatta né simulata nessuna.

---

## Le sue risposte (2026-11-15, come ricevute)

> R0560: Q1 c; Q3 a; Q4 a

Lette contro le opzioni qui sopra:
- **Q1 (c):** la tabella non si fa; R0560 si ferma al Gate 0. Il costo resta come riga di registro (**R-BPL-CODEGEN**), da riaprire solo se una misura sulla scheda lo mostra (la sessione aveva consigliato (c) contro il consiglio (a) di questo documento, perché il codice della scheda non mostra il costo).
- **Q2:** non chiesta, perché Q1 (c) la rende vuota.
- **Q3 (a):** nessuna annotazione in ADR-0026.
- **Q4 (a):** `noinline` escluso dal nucleo `src/machine/`.
