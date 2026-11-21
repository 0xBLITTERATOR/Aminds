# R0563, Gate 1 revisione 4: domande per Francesco

**La proposta (ADR-0023 Amendment A3).** CC-41 (la tua A2 ratificata) resta com'è: stessa regola, stessi 70 F, stessi END, *Eon* puntuale. Cambia solo come il nuovo macchinario la tiene in memoria.

**Il problema.** Oggi il controllo della "finestra" costa 15 istruzioni a ogni passo e una scrittura a ogni colour clock, anche quando nessuna finestra è aperta, cioè quasi sempre. Con il 68000 fermo in STOP un passo è un colour clock. Lì la macchina consegnata non ha margine, e la regola L su *Spooky Town* è caduta a t = 10 e t = 120.

**La soluzione:**
- un solo campo dice se una finestra è aperta;
- il contatore del poll e la copia dell'orologio, che sono ridondanti (lo dimostro), vengono tolti;
- quando avviene una scrittura, il chipset legge l'orologio della macchina attraverso un puntatore.

**Cosa ha misurato il prototipo** (mai committato):
- sulla scheda, a CPU ferma:
  - il poll torna a 3 istruzioni come nell'immagine consegnata;
  - `enter_one_cck` torna allo stesso numero di istruzioni (2.796);
  - nessuna scrittura per colour clock;
  - il resto del passo a CPU ferma è codice invariato;
- i cinque titoli: stesse righe F e stessi END;
- i flussi completi dell'hash di barriera: uguali, su tutti e cinque i titoli, a quelli di A2 con i due campi tolti (verificato dal revisore);
- sul PC (che non è la scheda):
  - nei campi a CPU ferma: +0,65 % rispetto alla macchina consegnata, contro +5,6 % di A2;
  - **nei campi "periodo 1": +1,13 %, cioè sopra la soglia di +1,0 % che avevo proposto io** (A2: +4,3 %).

  Il revisore ha mostrato che quella soglia sta dentro il rumore dovuto alla disposizione del codice: lo stesso percorso legge da +0,65 % a -4,05 %. Per questo il confronto sul PC diventa solo informativo. Il criterio resta il conteggio delle istruzioni sull'immagine della scheda, e la lettura è la tua regola L.

**Il prezzo:** tutti i pin dell'hash di barriera si rifanno una volta (cambia solo il gruppo 3). Oracolo, golden e Reference restano invariati.

Rispondi pure in una riga, per esempio: "R0563 A3: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a".

---

**Q1. Il poll quando nessuna finestra è aperta.**
- (a) Il test "finestra aperta?" prende il posto del controllo `initialized` del chipset. Nel codice della macchina quel controllo lì non può fallire, perché la macchina ha appena verificato di essere inizializzata. Costo: 0 istruzioni in più per passo.
- (b) Tenere anche il controllo. Costo: +2 istruzioni per passo, anche a CPU ferma.

*Raccomandata: (a).* Il margine a t = 10 è circa 0,85 cicli per colour clock (3,19 ms su 5,6 milioni di colour clock, a 1,5 GHz), quindi meno di un'istruzione. Con +2 il margine si esaurisce.

**Q2. La Frozen Reference.**
- (a) Resta com'è: la patch R0563 ratificata, il suo tag e le sue guardie, byte per byte. Cambia rappresentazione solo il nuovo macchinario, come fece R0559 con l'audio.
  - **Questo modifica una frase che hai ratificato in A2** (A2.5 e A2.10): "la stessa regola nelle stesse funzioni" diventa "la stessa regola, non la stessa rappresentazione".
  - Il controllo strutturale `check_ipl_text.sh` passa da "corpi uguali" a "corpi uguali salvo le righe dichiarate".
  - L'uguaglianza resta provata dall'Oracolo, dai tracciati passo per passo e da due invarianti verificati sulla Reference.
- (b) La stessa rappresentazione anche nella Reference: patch ritagliata, nuovo tag, nuove guardie.

*Raccomandata: (a).* La Reference si corregge solo quando il comportamento è sbagliato, e qui il comportamento non cambia. Inoltre (a) tocca molti meno file.

**Q3. Il residuo sulle istruzioni eseguite.** Restano le due marcature del punto di campionamento ratificate in A2: una scrittura per istruzione e una per ciclo di bus della CPU.
- Nei passi a CPU ferma costano zero.
- Le finestre critiche però contengono anche istruzioni eseguite: a t = 10 sono 1,76 milioni su 10,67 milioni di passi. Lì costano, secondo una mia stima, circa 0,5-0,8 istruzioni per passo in media, contro le 11,5 di A2.

Le opzioni:
- (a) Accettarle.
- (b) Toglierle: servirebbe ridecidere il punto di campionamento di A2 (D-A2.2), cioè riaprire la convenzione.

*Raccomandata: (a).* Sono una piccola parte di ciò che è caduto. Toglierle riaprirebbe una tua decisione ratificata.

**Q4. F2 (il percorso audio più economico nei campi "periodo 1", dalla ricerca t10b).**
- (a) È un complemento, non un'alternativa. Resta riga di registro (R-PERIOD1), da fare dopo R0563 se servirà margine.
- (b) Farlo ora, prima di chiudere R0563.

*Raccomandata: (a).* A3 da solo riporta il passo a CPU ferma al costo della macchina consegnata. F2 compra margine in più, ma è un'altra ADR (audio) e un'altra ricerca, e farlo ora legherebbe R0563 a un'altra release.

**Q5. Il chipset riceve un puntatore all'orologio della macchina** (§6.3: è un cambio di accoppiamento tra componenti, non solo di rappresentazione).
- ADR-0033 dice: "il chipset non tiene puntatori (vincolo permanente)". R0518 lo aveva già allentato con `den_rec`, senza annotarlo.
- (a) Accettarlo:
  - il puntatore è letto solo dalla nota di scrittura, e solo per il colour clock;
  - nessun'altra via verso standard video o posizione del raggio;
  - lo blocca `check_ipl_text.sh`, e il controllo di cablaggio dei test verifica che punti all'orologio della macchina;
  - ADR-0033 viene annotata in tutti e due i punti.
- (b) A'': sono i due scrittori (la CPU tramite la memoria, e il Copper) a passare il colour clock, e il chipset resta senza puntatori. Costo: 0 per colour clock, ma i 25 file di test che scrivono il chipset direttamente leggerebbero un orologio vecchio e andrebbero rivisti.

*Raccomandata: (a).* Dà esattamente il comportamento di A2 per ogni chiamante, con l'ambito chiuso da un controllo. (b) cambia il comportamento delle scritture dirette dei test.

---

**Informazioni, non domande:**
- Gate 3 su Opus, come per A2: la tua R7 a vale per tutta la release.
- Le righe della seduta seguono la tua regola permanente:
  - la riga di *Spooky Town* (regola L) c'è sempre;
  - *Eon* si salta se immagini e suono su PC sono uguali all'immagine stack che hai promosso all'avvio 1 (il prototipo dice di sì; lo conferma il Gate 3).
- La prova sulla scheda resta solo tua.

## La tua risposta

2026-11-21, come ricevuta: **"ratifico, tutte a (Recommended)"**. Quindi Q1 a, Q2 a, Q3 a, Q4 a, Q5 a.
