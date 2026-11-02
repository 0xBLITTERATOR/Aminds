# R0551: le domande a Francesco per la ratifica

L'emendamento A1 all'ADR-0037 e la correzione del Frozen Reference partono solo con le tue risposte. Sono tre scelte vere e una ratifica. Per ognuna trovi la mia raccomandazione e il motivo. *(Scritto dal Gate 1, 2026-11-02. La revisione cieca del Gate 2, su Opus, viene dopo le tue risposte e prima del Gate 3; se trova qualcosa che cambia una scelta, torno da te.)*

**Che cosa hai approvato e che cosa c'è di nuovo.** Il 2 novembre hai risposto "R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a". Con Q3 (a) mi hai chiesto di decidere il caso "il valore scende a metà riga" guardando tutte e cinque le foto dell'A500. L'ho fatto (`docs/gate1_photographs.md`), e questo è quello che c'è da sapere:

- **Le foto mostrano il buco nero anche quando il valore scende**, ma solo se la discesa arriva *prima* che la parola in attesa sia stata caricata: allora quella parola si perde e resta nero per 16 meno N punti. Se la discesa arriva dopo, niente buco (gli ultimi N punti della parola vengono sostituiti). Il modello lo riproduce.
- **Il modello è un "carico ritardato"**: ogni parola entra nel serializzatore 6 + 2×(scroll) periodi dopo il suo arrivo, con lo scroll di *quel* momento. Un cambio di scroll sposta i caricamenti ancora in attesa e non rimostra mai punti già mostrati. Con scroll fisso il quadro è identico a oggi.
- **Sui tre titoli** (tutti i quadri, macchina e Reference): *State of the Art* **0** quadri diversi su 12.800; *Workbench 1.3* **0** su 6.000; *Capricorn One* **804** su 12.000, **tutti tra 3.673 e 4.689**, una sola riga per quadro (quella della lineetta, che diventa nera). Audio e tempi non cambiano. Reference e macchina restano uguali. Sono gli stessi 804 quadri della prova di Gate 0: la discesa non aggiunge nessun cambiamento.
- **Cinque cose le foto non le dicono, e le dichiaro** (`gate1_photographs.md`, §5): il passaggio 6 in `timing1` (nelle foto il buco c'è solo su 2 righe su 3: forse le righe alternano mezzo colour clock, non lo modello); in hires la sinistra del buco parte una parola prima che nelle foto; pari e dispari separati non sono messi alla prova da nessuna foto; le foto sono di un A500 **ECS**; e tutto resta di second'ordine (nessuna fonte primaria).

## D1. Quando entra una parola nel serializzatore: 6 periodi dopo l'arrivo, o subito?

La scelta decide *a che punto* una scrittura di BPLCON1 arriva "troppo tardi" per una parola in attesa.

- **(a)** **6 periodi dopo l'arrivo** (il punto dove oggi cade il primo punto mostrato). È quello che meglio somiglia alle foto: la discesa dà buco da N = 7 (foto: 6-7) e il gruppo di `timing2` è di 3 blocchi come nelle foto. **Costo:** lo stato interno di Denise cambia anche con scroll fisso (la parola entra nel serializzatore più tardi), quindi vanno rifatti i file di stato di Denise (`denise_state_*.golden`, la prova di R0445, quella di R0484, due record di `test_denise_trace`) e il perno del Reference; i quadri non cambiano.
- **(b)** **Subito all'arrivo.** Cambio più piccolo: con scroll 0 lo stato interno resta quello di oggi. **Costo:** la soglia della discesa cade 4 punti più tardi delle foto (buco da N = 10 invece di 6-7; il primo gruppo di `timing2` è di 2 blocchi invece di 3).

Nei tre titoli le due scelte danno gli stessi quadri (i 804 di *Capricorn One*).

- **Raccomandazione: (a).** Viene prima la fedeltà storica, e le foto sono l'unico dato di macchina vera. Il costo (rifare file di stato) è lavoro, non rischio, e lo fa il Gate 3 con la prova scritta prima. Se preferisci il cambio più piccolo, (b) è una costante.

## D2. In hires, il bit 3 dello scroll conta o no?

Oggi tutti e quattro i bit contano anche in hires (fino a 30 punti hires). Le foto mostrano che in hires conta solo ciò che sta nei bit 2-0: per N = 9..15 il buco è quello di N meno 8. Anche WinUAE fa così. Il manuale non dice niente di contrario ("In high resolution mode, scrolling is in increments of 2 pixels").

- **(a)** **Maschera in hires** (come le foto e l'emulatore). **Nessuno dei tre titoli cambia** (misurato: i quadri sono uguali con e senza). **Rovescio:** un programma che in hires usi scroll da 8 a 15 vedrebbe un'immagine diversa da oggi; non ne conosciamo.
- **(b)** **Lasciare i quattro bit, come oggi.** Più piccolo; ma le righe hires N = 9..15 delle foto restano diverse.

- **Raccomandazione: (a).** Tre indizi concordi (foto, emulatore, testo del manuale non contrario), nessun titolo toccato. Diventa la convenzione C-DN12, con il suo trigger.

## D3. Il datasheet di Denise (Commodore, 1988): lo ammetti come fonte?

Nel Gate 0 non l'avevo potuto leggere. Adesso sì: il PDF ha il testo. È la specifica di Commodore per Denise (P/N 252126-01). Dice, tra l'altro, che la conversione parallelo-serie "is triggered whenever bit plane #1 is written" e che "Scroll LSB is 1 pixel @ low res, 2 at HRES": conferma la nostra unità di scroll (C-DN9). **Non dice niente** sul cambio di BPLCON1 a metà riga, sul momento del carico né sul bit 3 in hires. La prima pagina porta un avviso di riservatezza di Commodore e non so da dove venga la copia (arriva da un sito pubblico di documentazione).

- **(a)** **Non ammesso**: resta un indizio di second'ordine, come le foto e gli emulatori. Non cambia niente nel modello.
- **(b)** **Ammesso come fonte primaria per R0551.** Richiede che tu lo metta tra i testi autorizzati; per il modello non cambierebbe nulla (non decide).

- **Raccomandazione: (a).** Non decide niente, e la provenienza è dubbia.

## La ratifica

Se rispondi sì, ratifichi A1 così com'è scritto (`docs/adr_0037_a1.md`) con le scelte D1-D3, **compresa la lettura del §2.3.1 di A1.7**: il Reference viene corretto perché cinque foto di una macchina vera lo mostrano sbagliato dove il manuale tace, con prove di second'ordine che hai ammesso (Q2 a). È una base più debole di quella di R0549 (il video dell'A500 era un'osservazione ammessa) e va detta così.

Ratifichi anche: la regola C-DN1 per BPLCON1 riscritta, C-DN7 e C-DN10 annotate, C-DN11 (e C-DN12 se D2 a) nuove; i test di Denise riscritti dove vivono (tua Q4 a); la seduta come scritta in `specs/scroll_delayed_load.md` §8 (la bozza della Parte R è lì, unibile con la Parte P di R0550).

---

Per rispondere bastano poche parole, per esempio: **"R0551 A1: D1 a, D2 a, D3 a; sì"**. Se vuoi solo ratificare con le mie raccomandazioni: **"R0551 A1: sì"**.
