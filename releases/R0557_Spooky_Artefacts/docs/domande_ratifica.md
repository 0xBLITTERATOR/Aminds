# R0557: le domande a Francesco per la ratifica (revisione 3)

**Modello in uso: Sonnet 5.5** (la regola di base; nessuna architettura nuova).

**Prima di tutto: due tue risposte erano basate su fatti che sono cambiati.** Il secondo Gate 2 alla cieca ha trovato un nodo del manuale (AHRM nodo 0169, capitolo 7, "Vertical Blanking Interrupt"; più il nodo 018A) che la nostra ricerca iniziale aveva mancato. Dice, parole del manuale: *"The minimum time of vertical blanking is 20 horizontal scan lines for an NTSC system and 25 horizontal scan lines for a PAL system. The range starts at line 0 and ends at line 20 for NTSC or line 25 for PAL."* E nello stesso nodo: durante l'intervallo di vertical blanking si aggiornano *"various pointer registers"*. Il nodo parla di blanking e di puntatori in generale, **non di sprite DMA**; ma insieme al nodo 00BE ("riscrivi i puntatori degli sprite durante l'intervallo di vertical blanking") dice che:
- **leggere il primo controllo degli sprite alla riga 1 contraddice la procedura del manuale** per un programma che riscrive i puntatori alle righe 2-24 (la demo lo fa alla riga 24);
- **la riga 25 è la fine dell'intervallo** secondo il manuale. Cosa resta una convenzione: se il controllo si legge *alla* riga 25 o alla riga dopo (26); il manuale non lo dice;
- **NTSC ha una fonte primaria: 20.**

Quindi **Q1 a e Q3 a sono da richiedere** (Q2 a resta valida). Ho anche ritirato un'affermazione che avevo scritto: "letto alla lettera il manuale darebbe 29". Sbagliata: il 29 della Tabella 3-13 è il limite dell'*immagine visibile*, un'altra grandezza.

Le bozze: `docs/adr_0028_a1.md` (revisione 3), `specs/test_sprite_control_line.md`, `docs/gate2_response_2.md`.

**La regola.** Il primo controllo del campo dei canali sprite (la coppia POS/CTL) si legge alla riga in cui finisce l'intervallo dei puntatori (**25 in PAL**), non alla riga 1. Nelle righe 1-24 i canali sprite non fanno nulla: non leggono, non avanzano i puntatori, non prendono slot.

**Cosa cambia oltre alle immagini:**
- Gli slot della riga 1 (e altri in 2-24) restano liberi per **la CPU 68000 e per il blitter**, e la riga 25 li prende. Può cambiare i tempi di ogni titolo con gli sprite accesi, anche senza blitter.
- Gli sprite con VSTART fra 2 e 24 **non vengono più mostrati** (sono fuori dalle righe presentate, 44-299; resta visibile ai programmi solo il bit di collisione sprite-sprite).
- Quello che un programma scrive nelle parole in memoria di uno sprite (per esempio il puntatore del mouse, che il sistema sposta nell'interrupt di vertical blank) **ha effetto un campo prima**, se la scrittura cade fra le righe 1 e 25. Non so ancora se questo spiega i cambi di *Workbench 1.3* e *State of the Art*: lo verifica il Gate 3.
- Uno sprite rimasto armato a fine campo resta armato fino alla riga 25.

## S1. La regola, in tre decisioni separate

**S1a. Il testo della regola (25 in PAL; niente nelle righe 1-24).**
- **(a) Ratifico.** Proposta: sono una costante e un `return` in `spr_tick`, uguali nei due alberi; senza, i fondali dei crediti e delle colonne di *Spooky Town* restano rotti.
- **(b) Non ratifico:** la Reference e la macchina restano come sono.

**S1b. La lettura del §2.3.1 e la base.** Il Manifesto permette di cambiare la Reference solo per correggere un comportamento *mostrato sbagliato* dalle fonti ufficiali. Ora la lettura è **divisa**:
- *mostrato sbagliato dal manuale:* il controllo alla riga 1, per un programma che riscrive i puntatori alle righe 2-24 (nodi 0169 e 00BE). Una base migliore di R0556, vicina a R0549 e R0551;
- *ancora una convenzione:* la riga esatta (25 e non 26): fine dell'intervallo, intenzione della demo (coerente con 25-43), **un'ipotesi da emulatori** (WinUAE e vAmiga contano come una sola; le loro costanti 25 e 20 coincidono con il manuale e possono derivarne). Nessuna osservazione su hardware vero. La demo è una copia modificata di provenienza ignota.
- **(a) Ratifico questa lettura divisa.** Proposta.
- **(b) Non ratifico la lettura:** la regola non parte finché non c'è una prova su un Amiga vero (un programma che carica i puntatori a riga N e dice quale intestazione ha usato il canale).

**S1c. La riga esatta: 25 (fine dell'intervallo) o 26 (la riga dopo)?**
- **(a) 25.** Proposta: è la riga della fine dell'intervallo, il limite inferiore della demo, e quella di entrambi gli emulatori. Un programma che riscrive i puntatori proprio alla riga 25 arriva tardi.
- **(b) 26.** Più prudente verso il manuale ("l'intervallo finisce alla 25"), ma nessuna fonte la usa.

## S2. L'angolo DMACON: lo sprite DMA spento nelle righe 1-25 e acceso dopo

Caso raro: un programma tiene spento il DMA degli sprite fino alla riga 25 e lo accende dopo, nello stesso campo.
- **(a) Il canale resta congelato e legge la coppia al primo slot, a riga ≥ 25, in cui il DMA è acceso.** Proposta: **non è una regola nuova**, è la regola C-17 che la macchina ha già (il test T10 (a) passa anche sull'albero di oggi: è solo una caratterizzazione). Differisce dai due emulatori, che in quel caso perdono la coppia. Si presume che nessun titolo del set d'accettazione né *Spooky Town* ci passino; **lo verifica il Gate 3**.
- **(b) Come i due emulatori:** se il DMA è spento alla riga 25, la coppia di quel campo è persa. Una regola in più, senza fonte primaria.

## S3. NTSC (da richiedere: ora ha una fonte)

La macchina ha anche una modalità NTSC; non ha nessun test sugli sprite. Il manuale (nodi 0169 e 018A) dà **20** per NTSC. WinUAE usa 20, vAmiga 19.
- **(b) NTSC si muove alla riga 20 con la stessa regola, due costanti (25 e 20).** La mia proposta, d'accordo con il coordinatore: il numero ha una fonte primaria; una regola sola è più semplice di una biforcazione; lasciare NTSC alla riga 1 contraddirebbe il manuale. Costo: cambia un comportamento che nessun titolo vede; il Gate 3 aggiunge il test NTSC.
- **(a) NTSC resta com'è (riga 1)**, con una nota nel codice e nel registro ("contraddetto dal nodo 0169"). Più piccolo, ma lascia una regola senza fonte.

## Che cosa ti ricordo (non è una domanda)

Q2 a resta: i goldens di *Workbench 1.3* e *State of the Art* si rifanno **solo dopo** che il Gate 3 ha spiegato perché *Workbench* cambia dal campo 530 e *State of the Art* dal campo 238 (cause candidate: i cicli della CPU, il blitter, le parole in memoria dello sprite del mouse, VSTART 2-24, lo stato "armato") e ha controllato che le immagini nuove sono quelle giuste. Se non lo sono, torna da te. *Capricorn One* deve restare identica.

## Che cosa succede dopo le tue risposte

1. Un terzo giro del Gate 2, se serve (lo lancia il coordinatore).
2. Gate 3, dopo che R0555 è congelata e unita a `main`: la prova scritta prima, la patch della Reference, la stessa regola nella macchina, i mutanti.
3. Gate 4 sull'host; la seduta sulla scheda è solo tua.

**Se non rispondi** non succede niente: la Reference resta com'è.


## La sua risposta, testuale (2026-11-10)

*"R0557: S1a a, S1b a, S1c a, S2 a, S3"*. S3 era senza lettera, quindi gliel'ho chiesta. *"S3 b"*.
