# R0551: le domande a Francesco per la ratifica (seconda stesura)

**Modello in uso per questo documento: Sonnet 5.5** (Gate 1, tua Q5 a).

L'emendamento A1 all'ADR-0037 e la correzione del Frozen Reference partono solo con le tue risposte. Sono tre scelte e una ratifica. Per ognuna trovi la mia proposta e il motivo. *(Seconda stesura, 2 novembre 2026: la revisione indipendente del Gate 2, su Opus, è venuta prima delle tue risposte e ha trovato quattro punti da correggere. Li ho corretti; il Gate 2 la riguarderà di nuovo prima del Gate 3.)*

## Che cosa è cambiato dalla prima stesura

**Le trenta foto in più** (le hai ammesse con "a", 2 novembre: overscan, simple, bpl0dat, copbpl, hilo; erano 30, non 24 come c'era scritto) sono state lette tutte, con lo stesso metodo (`docs/gate1_photographs_extended.md`). **Il modello regge: nessuna foto lo contraddice e nessuna obbliga a cambiarlo.** Quello che dicono:

- **La lineetta (le prove "overscan").** La macchina vera *non* ripete un punto sempre nello stesso posto, come fa il codice di oggi. Mostra un buco di un punto che si sposta di un punto a ogni passo di scroll e sparisce quando la scrittura arriva più tardi nella riga. Righe con il buco, su 15: **foto 13 / 9 / 5 / 1**, **modello 12 / 8 / 4 / 0** (un passo di differenza), **codice di oggi 15 / 15 / 15 / 15** (e nessuna foto lo conferma).
- **Hires, bit 3 (le prove "simple").** In **8 foto su 8** il bordo sinistro torna indietro al nono passo: il bit 3 non conta. Il codice di oggi disegna una pendenza continua. Nella foto misurata (simple0) il modello è entro 1,5 punti su 16 gruppi su 16, il codice di oggi su 8 su 16.
- **Cambio di risoluzione a metà riga (la prova "hilo", foto di un A500 OCS).** Vedi D1.
- **Ciò che non discrimina.** bpl0dat e copbpl: il modello disegna come oggi. **Una differenza vecchia, che A1 non causa e non cura:** nelle quattro foto bpl0dat ci sono due parallelogrammi, la macchina ne disegna uno (identica in oggi e nel modello). La apro come riga di ricerca (`R-BPL0DAT-2ND`); non è di questa release.
- **Un limite che dico chiaro.** Le foto sono quasi tutte di un A500 **ECS** (29 su 35); la macchina modella OCS. L'unica foto OCS che discrimina è hilo, e conferma il modello. In più, le foto della lineetta chiederebbero un ritardo di carico un po' maggiore di 6 periodi (circa 8, a un passo di distanza): non lo adotto, perché 6 è il massimo compatibile con la latenza già ratificata (C-DN10; vedi D1); resta dichiarato.

**Tre correzioni al testo, che non cambiano il modello:**

1. **"Con scroll fisso il quadro è identico a oggi" era troppo largo** (la prima stesura lo diceva anche a te). È vero solo se: scroll costante, risoluzione costante, arrivi dei dati a quattro colour clock o più l'uno dall'altro e, in hires, scroll fino a 7. **Due casi cambiano, e ora sono dichiarati con numeri:** un cambio di risoluzione a metà riga (D1) e due scrittori che consegnano dati a meno di quattro colour clock (una regola inventata per quando la coda è piena, dichiarata come tale).
2. **Una regola sola per le parole "perse"** (il testo e gli strumenti dicevano due cose diverse): *quando una parola viene caricata, ogni parola più vecchia ancora in attesa viene scartata.* Non cambia nessun quadro dei tre titoli né delle trenta prove. Il limite di età è 68 periodi (derivato: 36 + 32), non 128.
3. **Dove sta lo stato nuovo.** Nella macchina prende il posto di `den_hist` (48 byte) sul posto: le quattro dimensioni misurate col compilatore (15.744 e 1.486.032 senza core; 1.892.992 e 5.060.736 con i core) **non cambiano**, nessun file HAL si tocca. Se avessi tenuto `den_hist` accanto, sarebbero cresciute di 48 byte e avrebbero toccato file HAL: ti avrei dovuto chiedere il permesso. Nel Reference `den_hist` resta, non scritto, con una riga di registro (`R-DNHIST-REF`).

**Sui tre titoli** (tutti i quadri, macchina e Reference, rifatti con la regola rivista): *State of the Art* **0** quadri diversi su 12.800; *Workbench 1.3* **0** su 6.000; *Capricorn One* **804** su 12.000, **tutti tra 3.673 e 4.689**, una sola riga per quadro (quella della lineetta, che diventa nera). Audio e tempi non cambiano; Reference e macchina restano uguali; rispetto alla prima stesura **nessun quadro si è mosso**.

## D1. Quando entra una parola nel serializzatore: 6 periodi dopo l'arrivo, o subito?

**Che cosa decide.** Ogni parola di dati arriva, e Denise la carica nel serializzatore dopo un ritardo (l'"offset"). Con **6 periodi** il primo punto compare dove compare oggi con scroll 0, e il ritardo dello scroll si somma. Con **0** la parola entra subito e i punti compaiono 6 periodi più tardi (come oggi). Decide *quando* una scrittura di BPLCON1 arriva "troppo tardi" per una parola in attesa, e *quando* si vede un cambio di risoluzione a metà riga.

**Il limite, detto una volta: "al massimo 6".** Più di 6 periodi non si può: il punto comparirebbe prima di essere caricato; servirebbe spostare di un colour clock tutta l'immagine rispetto ai colori (è la latenza già ratificata, C-DN10). Quindi la scelta è tra 6 e 0 (e valori in mezzo, che sono compromessi senza fonte).

- **(a) 6 periodi** (come scritto). **Che cosa dicono le foto:**
  - **Cambio di risoluzione a metà riga, foto OCS di hilo:** i buchi prima dell'ultimo blocco sono larghi **9,4 e 5,8** punti hires nella foto; **10 e 6 col modello a 6**; **7 e 3 col codice di oggi (che è anche l'offset 0)**. La fine dei gradini è entro 1 punto hires dalla foto col modello, fino a 4 col codice di oggi. Più offset, meglio.
  - **Lineetta (overscan):** 13 / 9 / 5 / 1 righe nella foto, 12 / 8 / 4 / 0 con 6, **9 / 5 / 1 / 0 con 0** (quattro passi indietro).
  - **Soglia della discesa (timing1):** buco dalla N = 7 (la foto: 6-7); con 0 dalla N = 10.
  - **Costo 1, nuovo:** **ogni cambio di risoluzione a metà riga si vede 6 + 2 × scroll periodi prima di oggi** (6 periodi = un colour clock e mezzo a scroll 0; 16 a scroll 5). La foto OCS dice che è giusto così. **Nessuno dei tre titoli lo fa** (misurato: 0 quadri cambiano). Non conosco programmi che lo facciano.
  - **Costo 2:** lo stato interno di Denise cambia anche con scroll fisso (la parola entra nel serializzatore più tardi), quindi vanno rifatti i file di stato di Denise (`denise_state_*.golden`, le prove di R0445 e di R0484, due record di `test_denise_trace`) e il perno del Reference; i quadri non cambiano. È lavoro del Gate 3, con la prova scritta prima.
- **(b) subito (offset 0).** Il cambio più piccolo: con scroll 0 lo stato interno resta quello di oggi, e **il quadro di un cambio di risoluzione a metà riga resta quello di oggi**. **Costo:** quel quadro, secondo la foto OCS di hilo, è sbagliato fino a 4 punti hires; la lineetta è quattro passi indietro rispetto alle foto; la soglia della discesa cade 4 punti più tardi (N = 10 contro 6-7).

Nei tre titoli le due scelte danno gli stessi quadri (i 804 di *Capricorn One*).

- **Proposta: (a).** Viene prima la fedeltà storica, e ora a favore di (a) c'è anche l'unica foto OCS che discrimina, non solo le foto ECS.
- **Il rovescio, detto chiaro.** (a) cambia, di poco e nel verso che la foto indica, il quadro di ogni programma che cambia risoluzione a metà riga, e obbliga a rifare i file di stato. Se il tuo timore è toccare ciò che non è provato su una macchina vera, ricorda che l'unica foto OCS è a favore di (a); se preferisci comunque il cambio minimo, (b) è una costante, ma lascia una differenza con la macchina vera.

## D2. In hires, il bit 3 dello scroll conta o no?

Oggi tutti e quattro i bit contano anche in hires (fino a 30 punti hires). Le foto: in hires conta solo ciò che sta nei bit 2-0. **Prima: 5 foto (timing). Ora: 8 foto su 8 di simple, più quelle di timing**, e WinUAE fa uguale.

- **Una lettura del manuale, non una fonte:** "You can have up to 15 pixels of delay. In high resolution mode, scrolling is in increments of 2 pixels." si legge almeno altrettanto bene come "da 0 a 14 punti hires a passi di 2" (tre bit) che come "da 0 a 30" (quattro): l'unità dei "pixel" nella prima frase non è detta. Non decide, ma non contraddice.
- **(a)** **Maschera in hires** (come le foto e l'emulatore). **Nessuno dei tre titoli cambia** (misurato). **Rovescio:** un programma che in hires usi scroll da 8 a 15 vedrebbe un'immagine diversa da oggi; non ne conosciamo; le foto sono ECS.
- **(b)** **Lasciare i quattro bit.** Più piccolo; ma 8 foto su 8 restano diverse.

- **Proposta: (a).** Diventa la convenzione C-DN12, con il suo trigger (una traccia su una macchina OCS).

## D3. Il datasheet di Denise (Commodore, 1988): lo ammetti come fonte?

Il PDF ha il testo; è la specifica di Commodore per Denise (P/N 252126-01). Dice che la conversione parallelo-serie "is triggered whenever bit plane #1 is written" e che "Scroll LSB is 1 pixel @ low res, 2 at HRES": conferma la nostra unità di scroll (C-DN9). **Non dice niente** sul cambio di BPLCON1 a metà riga, sul momento del carico né sul bit 3 in hires. La prima pagina porta un avviso di riservatezza di Commodore; la copia (41.372 byte, sha256 `ff30d6d3…`) viene dal sito amigawiki.org (l'indirizzo esatto non è stato annotato); non è nel progetto.

- **(a)** **Non ammesso**: resta un indizio di second'ordine, come le foto e gli emulatori. Non cambia niente nel modello.
- **(b)** **Ammesso come fonte primaria per R0551.** Richiede che tu lo metta tra i testi autorizzati; per il modello non cambierebbe nulla (non decide).

- **Proposta: (a).** Non decide niente, e la provenienza è dubbia.

## La ratifica

Se rispondi sì, ratifichi A1 (revisione 2, `docs/adr_0037_a1.md`) con le scelte D1-D3, **compresa la lettura del §2.3.1 di A1.7**: il Reference viene corretto perché trentacinque foto di una macchina vera (29 ECS, 6 OCS) lo mostrano sbagliato dove il manuale tace, con prove di second'ordine che hai ammesso (Q2 a, e il tuo "a" sulle trenta in più). È una base più debole di quella di R0549 (il video dell'A500 era un'osservazione ammessa) e va detta così.

Ratifichi anche: la regola C-DN1 per BPLCON1 riscritta, C-DN7 e C-DN10 annotate, **C-DN11 (con la regola unica, il limite di età 68, le tre invenzioni dichiarate e il suo trigger su una macchina OCS)** e C-DN12 (se D2 a) nuove; **la decisione sul posto dello stato (sostituisce `den_hist` nella macchina, nessun file HAL)**; i test di Denise riscritti dove vivono (tua Q4 a); la seduta come scritta in `specs/scroll_delayed_load.md` §8 (la bozza della Parte R è lì, unibile con la Parte P di R0550; **l'immagine H di *Capricorn One* ora arriva ai quadri corretti: almeno 4.700 righe [BH]**).

---

Per rispondere bastano poche parole, per esempio: **"R0551 A1: D1 a, D2 a, D3 a; sì"**. Se vuoi solo ratificare con le mie proposte: **"R0551 A1: sì"**.
