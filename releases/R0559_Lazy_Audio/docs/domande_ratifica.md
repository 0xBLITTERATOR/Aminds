# R0559 - Domande per Francesco (Gate 0)

**Bozza del 2026-11-15, Gate 0, nessuna decisione presa.** Le risposte suggerite sono mie; le decisioni sono tue. Il testo tecnico è in `docs/research/r0559_lazy_audio/gate0_findings.md` e nella bozza di emendamento `adr_0041_a1_draft.md` (ADR-0041 Amendment A1).

**In una frase.** Il conto alla rovescia del periodo dei quattro canali audio viene valutato solo quando qualcuno lo guarda (un arco, uno slot DMA, una scrittura, l'hash di riga) e non a ogni colour clock; il risultato visibile resta identico bit per bit. Sul PC il core 0 scende dell'**8,8 % su Spooky Town** (8,3 % nella foresta, 6,4 % nei crediti), del 9,1 % su Capricorn One, del 6,4 % su State of the Art, e di niente su Workbench (non suona); immagini, suono, hash di riga e traccia del bus identici bit per bit su tutti e quattro i titoli. **Sulla board è una stima, non una misura:** 6,5-12,5 mila cicli a riga su Spooky contro un deficit di 3,6 mila (t = 40, 3,8 %) e circa 1 mila nei crediti. Non copre il picco di t = 120.

## Q1 - Quale prova vuoi, oltre ai tre confronti già obbligatori (Q6 del 7 novembre)?

**Di cosa si tratta.** Hai già reso obbligatori l'Oracolo a epsilon = 0 sui titoli, l'hash della macchina intera a ogni riga e la traccia del bus. R0545 aveva scritto che per l'audio questo è *necessario ma non sufficiente*: la prima versione del suo prototipo era sbagliata, e l'hash a ogni riga l'ha trovata circa 800 campi (16 s di Amiga) prima che l'audio se ne accorgesse e senza che le righe di immagine se ne accorgessero mai. Propongo un **test differenziale**: programmi casuali di scritture ai registri audio e a DMACON/ADKCON/INTREQ, eseguiti sulla macchina nuova e sul Reference, confrontati colour clock per colour clock, più 11 mutanti (difetti inseriti apposta) che il test, l'hash di riga o un controllo strutturale devono scoprire. In prova su Gate 0 il test differenziale ne scopre 8, l'hash di riga ne scopre 7 sui titoli (uno, M8, solo l'hash può vederlo), e 2 (M3, M9) sono equivalenti in effetto, nessun test li vede, e li tiene il controllo strutturale. Su 80 milioni di colour clock di programmi casuali il prototipo è uguale al Reference.

- **a)** Sì, il test differenziale è obbligatorio per chiudere Gate 4 (oltre ai tre confronti). Costa qualche minuto di calcolo in più, nessuna seduta tua.
- **b)** No: bastano i tre confronti sui titoli.
- **c)** Sì, e in più i tre confronti anche sullo schedule a core (`refexport_cores`) per tutti e quattro i titoli, come R0555.

**Consiglio: a)** (il confronto sullo schedule a core è già nel piano di Gate 4 come prova della macchina in ogni caso, quindi c) non aggiunge nulla di tuo). Motivo: i tre titoli non programmano tutte le combinazioni (periodo 0 o 1, attach, DMA spento a metà uscita); il test differenziale sì, e il Reference è già nel repository.

## Q2 - La seduta sulla board

**Di cosa si tratta.** Per la tua regola *"quando sul PC le immagini sono identiche saltiamo il test sulla board"* (poi *"a"*), le righe dei tre titoli di accettazione non servono: il cambiamento è esatto e mi aspetto immagini e suono identici sul PC. Resta *Spooky Town* sull'immagine F distribuita, letta con la regola L (`lead_min_us >= -5000` in ogni finestra da 5 s, `ratio=100`, `throttled=0`, e il tuo orecchio). Una seconda immagine (S1, quella di R0558) misura direttamente il lavoro del core 0 per riga, che è il numero che la stima deve raggiungere (100.088 cicli a t = 40, soglia 96.450).

- **a)** Due avvii: F (il verdetto, regola L) e S1 (quanto è sceso il core 0, in cicli).
- **b)** Un solo avvio: F. Se la regola L passa non serve altro; se non passa, la misura in cicli viene prima di R0560.
- **c)** Nessuna seduta: tutto sul PC, la board la guardi quando vuoi.

**Consiglio: a).** Motivo: la stima sulla board (findings sezione 8) ha un intervallo largo; con F da sola, se la regola L non passa, non so se mancano 1 % o 8 %; S1 lo dice in un avvio, ed è l'istrumento che hai già ratificato.

## Q3 - Se dopo R0559 la regola L non passa ancora

**Di cosa si tratta.** Hai scelto *audio prima, CIA dopo* (R-BUS-LAZY). Il CIA pigro è un'altra release, con un suo emendamento ad ADR-0022 e un suo Gate 2 su Opus. Sul PC l'audio da solo toglie meno del CIA e dell'audio insieme (R0558: -11,2 % l'audio, -19,3 % tutti e due), e a t = 120 c'è un picco isolato di +16 % sulla singola riga che nessuno dei due risolve.

- **a)** Se la seduta mostra ancora finestre fuori regola, apro **R0560 (CIA pigro)** senza chiederti di nuovo, e ti porto il risultato alla chiusura.
- **b)** Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro).
- **c)** Includo il CIA pigro in R0559 (una release, due emendamenti).

**Consiglio: b).** Motivo: dopo la seduta so quanto manca davvero, e i candidati non sono solo il CIA (il picco di t = 120, la finestra dei crediti); e una release per emendamento tiene il Gate 2 leggibile.
