R0565 - DOMANDE PER FRANCESCO (Gate 0, 2026-11-21)

Cosa ho trovato, in breve (dettagli: t1_titles.md e t2_sources.md):
- Sette difetti del modello, tutti anche nel Riferimento congelato (per questo l'Oracolo non li vede).
  Ciascuno corretto in prova, in macchina e Riferimento insieme: il gioco arriva a giocare e l'Oracolo
  resta PASS a epsilon = 0.
    A  Pang          - il "cancello" WORDSYNC del disco si apre con un sincronismo visto a DMA spento
    B  Double Dragon, Shinobi (con tasti) - l'uscita seriale del CIA non c'e': l'interrupt SP non arriva
    C  Toki          - la chip RAM non e' ripetuta sopra $07FFFF (il trainer gira a $0F0000)
    D  Lionheart     - in hires con DDFSTOP $D8 leggiamo 43 parole per riga invece di 44: testo a pezzi
    E  Shinobi       - l'eccezione di address error mette in pila il PC sbagliato (protezione in loop)
    F  Last Ninja 3  - l'eccezione di TRACE del 68000 non esiste nel modello (decodificatore Copylock)
    G  Shinobi       - il Kickstart scrive il bit "long frame" in VPOSW e noi lo ignoriamo: i campi PAL
                       non interlacciati restano di 312 righe invece di 313 (la riga 312 non esiste)
- Non sono difetti del modello: Arkanoid (lo SPAZIO del copione e' il tasto di PAUSA del gioco: senza,
  si gioca), Fire and Ice (il livello carica per circa 4 minuti, poi si gioca), la lentezza di Last Ninja 3
  (e' il suo caricatore: spegne il motore, decomprime, riaccende e aspetta), Double Dragon II (ADF rotto).

Q1. Una patch di correzione del Riferimento per tutta la release, o una per difetto?
    a) UNA per la release (come R0556, sua R4 a), con le sette regole dentro.  [Raccomandata]
    b) Sette patch, una per difetto.
    Perche' a: una release, un tag frozen-reference-r0565, una lista nel README; le sette regole restano
    separate nei rispettivi ADR e nei test.

Q2. C (Toki): nessuna fonte primaria dice che cosa legge la CPU a $080000-$1FFFFF con 512 KB di chip RAM.
    La mappa dell'AHRM chiama quella zona "Extended chip RAM" / "Reserved"; WinUAE e vAmiga ripetono la
    chip RAM fino a $1FFFFF; il crack di Toki ci mette il trainer. La classe di prova e' sua (come R0556 Q1).
    a) Accetto: la chip RAM si ripete fino a $1FFFFF (indirizzo AND $7FFFF), come convenzione con
       trigger hardware (una lettura di $080000 su un A500 OCS vero).  [Raccomandata]
    b) No: Toki resta fuori.
    Perche' a: e' il comportamento di tutti gli A500 OCS che gli emulatori modellano, e Toki lo usa.

Q3. G (Shinobi): il Kickstart 1.3 stesso, all'avvio, legge VPOSR, accende il bit 15 (LOF) e lo scrive in
    VPOSW ($FCAF84-$FCAF90 della ROM). L'AHRM dice che VPOSW scrive il "frame flop". Da li' in poi, senza
    interlace, ogni campo e' LUNGO: 313 righe, 49,92 Hz. Noi ignoriamo la scrittura e forziamo 312.
    a) Accetto G: VPOSW bit 15 scrive LOF; senza LACE il flop resta com'e'; al reset resta 0.
       [Raccomandata]
    b) No.
    ATTENZIONE, l'effetto: TUTTI i titoli che avviano il Kickstart (anche i tre dell'insieme di
    accettazione) dopo il campo 105 hanno campi di una riga in piu'. I golden si rigenerano tutti
    (t3 dice quanto cambiano); sulla scheda il campo passa da 50,08 a 49,92 Hz, ed e' la riga 2 della
    seduta. Perche' a: e' la macchina vera (lo fa il Kickstart stesso), e Shinobi ci conta.

Q4. D (Lionheart): due frasi dell'AHRM non sono d'accordo a DDFSTOP $D8 in hires. La formula di node0072
    ("DDFSTRT = DDFSTOP - (4 * (word count - 2))") da' 44 parole per $30/$D8; node0085 dice "massimo 49
    ... solo una parola a questo limite", e noi abbiamo seguito questa (43 parole). Il trainer di
    Lionheart ha righe da 88 byte: 44 parole. WinUAE e vAmiga: 44 (e 50 per $18/$D8).
    a) Seguire la formula anche a $D8 (44/50); la frase di node0085 resta registrata come dissenso, con
       trigger hardware.  [Raccomandata]
    b) Tenere 43/49 (Lionheart resta illeggibile).
    Perche' a: la formula e' la regola del manuale; l'eccezione e' una frase sola contro programma ed
    emulatori. Riapre una regola ratificata (R0410): per questo e' sua.

Q5. B (uscita seriale del CIA), due punti che le fonti non dicono:
    (i) SDR scritto con il Timer A fermo o in one-shot:
        a) la trasmissione si arma lo stesso e avanza ai sottoflussi che arrivano (come vAmiga).
           [Raccomandata]
        b) la scrittura si perde (come WinUAE).
    (ii) SPMODE riportato a ingresso durante la trasmissione:
        a) la trasmissione si abbandona (come vAmiga).  [Raccomandata]
        b) continua.
    Il conteggio: 16 sottoflussi del Timer A (8 impulsi CNT a meta' frequenza, node0140; WinUAE 16,
    vAmiga 15 - registrato come dissenso). Il pin SP resta come oggi (CC-37): la tastiera vede la stessa
    cosa. Perche' a/a: nessuna scrittura va persa senza una fonte che lo dica; abbandonare e' la
    lettura piu' semplice.

Q6. E (address error): il manuale dice che il PC in pila e' "avanzato da 2 a 10 byte" (mai 0, come noi);
    quale valore esatto non lo dice.
    a) L'indirizzo della prima parola dell'istruzione non ancora letta (regola di WinUAE; per TST.L
       $0001.W a X: X+4).  [Raccomandata]
    b) La stessa piu' la tabella per modo di indirizzamento di vAmiga/Moira (-2 per d16(An) ecc.).
    Perche' a: una regola sola, sempre dentro 2-10, e i due emulatori danno lo stesso valore su Shinobi.
    Serve un nuovo stato della CPU (le parole consumate): Gate 3 su Opus.

Q7. A (Pang), la forma della correzione:
    a) la scrittura di DSKLEN che AVVIA il DMA chiude il cancello WORDSYNC (forma di WinUAE).
       [Raccomandata]
    b) il cancello si apre solo a DMA attivo (la prova della ricognizione).
    Sono uguali per ogni sequenza normale; differiscono solo per un riavvio scritto sopra un DMA in
    corso, dove a) riarma l'attesa come WinUAE.

Q8. Il "double fault" (il 68000 vero si FERMA se un address error capita mentre gestisce un altro
    address error, UM 6.3.10; noi rientriamo nel vettore all'infinito):
    a) Fuori da R0565, come riga di registro (nessun gioco ne ha bisogno: cambia solo come appare un
       crash).  [Raccomandata]
    b) Dentro R0565.

Q9. La seduta sulla scheda (sitting_plan.md): tre righe - Spooky Town (regola L, obbligatoria),
    Workbench 1.3 (Oracolo sulla scheda, copre anche i 313 righe), Shinobi con tastiera e joystick veri
    (B dal percorso tastiera vero, e il joystick mai provato, R-DM-JOY).
    a) Le tre righe.  [Raccomandata]
    b) Le tre righe piu' Pang "per vedere".

Q10. Modello per i Gate: E e F sono stato/meccanismo nuovi della CPU.
    a) Gate 2 cieco su Opus, Gate 3 su Opus, per tutta la release (deciso una volta).  [Raccomandata]
    b) Gate 3 su Sonnet tranne E ed F.

Q11. L'ordine: R0565 parte (Gate 1) subito, ma il Gate 3 sul main che contiene gia' R0563 (in
    congelamento ora), perche' la patch del Riferimento si taglia dopo quella di R0563.
    a) Si'.  [Raccomandata]
    b) Aspettare anche R0561 (CIA pigro, tenuto).
