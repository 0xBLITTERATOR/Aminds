R0568 - DOMANDE PER FRANCESCO (Gate 0, 2026-11-23)
=================================================

Solo quello che e' tuo. Tutto il resto (come si divide il lavoro fra core 0 e core 3, il ritmo del core 3, la
memoria, l'ordine dei passi dell'hub, i tempi, le regole del core 3) e' una scelta della sessione sotto la tua
"ok avvia automaticamente e non chiedermi conferma": e' scritto nell'ADR-0090 come PROPOSTO e lo ratifichi (o lo
cambi) insieme all'ADR, prima di qualunque codice.

D1. Una fonte nuova, solo per un campo: il "Route String".
    Il controller xHCI vuole, per ogni dispositivo, un campo che dice per quali porte di hub si arriva al
    dispositivo (il "Route String"). La specifica xHCI, che e' la nostra fonte primaria, non dice com'e' fatto: rimanda
    alla specifica USB 3 (sezione 8.9). Nessuna fonte gia' ammessa lo descrive, e per l'ADR-0088 (S5) ogni fonte nuova
    va chiesta a te. L'ho scaricata da usb.org e fissata (USB 3.2 revisione 1.1, giugno 2022, sha256 26e025a5...;
    nessuna licenza concessa, come le altre specifiche USB). Le righe che servono sono poche: 4 bit per ogni hub
    attraversato, il primo hub nei 4 bit bassi.
    (a) la ammetti come fonte primaria SOLO per la sezione 8.9 (il formato del Route String) e per nient'altro: un
        Addendum A1 all'ADR-0088, una riga;
    (b) non la ammetti: il formato resta un'ipotesi controllata sulla scheda alla S2 (se e' sbagliato, i dispositivi
        dietro l'hub non rispondono); il Gate 2 cieco puo' rifiutare di costruire su un'ipotesi senza fonte.
    Raccomandazione: (a). E' il testo che la fonte primaria stessa indica, dello stesso editore delle altre (usb.org),
    e chiude un buco invece di lasciarlo alla scheda.

D2. Se la seduta S1 di R0567 fallisce: unire S2 alla seduta della correzione?
    P3 si costruisce sopra P2. Se la S1 va bene, niente cambia. Se la S1 fallisce, serve una release correttiva di P2
    con la sua seduta. La regola del progetto e' "si congela prima di andare avanti" (Roadmap §10): P3 aspetterebbe la
    correttiva congelata, e poi farebbe la sua seduta, una visita in piu'.
    (a) si': in quel caso P3 si costruisce impilato sulla correttiva (come hai fatto con R0563 + R0564 e con R0559 +
        R0562 A), e la seduta della correttiva porta due avvii: prima la sonda corretta, poi l'immagine di P3; il
        secondo SOLO se il primo finisce con "[USBP] RESULT PASS". Una visita in meno; il rischio e' un avvio inutile
        se la correttiva cambia qualcosa su cui P3 conta (allora il secondo avvio non si fa e P3 si ricostruisce);
    (b) no: in ordine, prima la seduta della correttiva, poi il congelamento, poi P3 e la sua seduta.
    Raccomandazione: (a). Segue la tua regola sulle sedute, e il secondo avvio parte solo dopo un segno che vedi tu
    nella cattura.
