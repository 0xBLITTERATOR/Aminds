R0567 (P2 di Native USB Input, la sonda sulla scheda) - GATE 1: COSA RATIFICHI (2026-11-23)
========================================================================================

Te lo porto dopo il Gate 2 cieco (Opus). Se il Gate 2 cambia un testo, questo foglio si aggiorna prima che tu lo veda.

Aggiornato dopo il primo Gate 2 cieco (BLOCCATO su due correzioni, B-1 e B-2, piu' sei condizioni e nove note, tutte
applicate nella revisione 2; docs/gate2/response_1.md). Quattro scelte nuove le ha fatte la sessione sotto la tua
istruzione: sono i punti 8, 9, 10 e 11 qui sotto, e le ratifichi con l'ADR. (Anche il punto 3 e' una scelta della
sessione, ma del Gate 0: la domanda D1.)

Aggiornato dopo il secondo Gate 2 cieco (BLOCCATO su due correzioni, B-3 e B-4, nate dalla revisione 2, piu' nove
condizioni e otto note, tutte applicate nella revisione 3; docs/gate2/response_2.txt). Due scelte della sessione
diventano piu' strette: il punto 9 (cosa prova davvero la parola del firmware, e un caso in piu' scritto prima) e il
punto 10 (quando la sonda puo' scrivere al controller per fermarlo). Nessuna correzione cambia una tua decisione. Si
fa ora un'ultima verifica cieca, ristretta a queste due correzioni, prima che tu ratifichi.
Le tue decisioni gia' prese valgono e non si richiedono: "decisione b", Q1-Q10 "tutte raccomandate", la Roadmap v2.3
e N1-N7, D1 a e D2 a di R0566, l'ADR-0088 e l'ADR-0034 A2, "ok avvia automaticamente e non chiedermi conferma".

COSA RATIFICHI, UNA RIGA CIASCUNO
1. ADR-0089 (docs/adr_0089_draft.md): la sonda USB, un'immagine di ricerca spenta di serie (AMINDS_USB_PROBE), che
   all'avvio, sul core 0, accende il PCIe del Pi, sveglia il VL805, legge il controller USB e gli fa fare due comandi,
   stampando tutto; poi Workbench parte come sempre, con l'input dal Pico.
2. La mappa di memoria, solo nell'immagine della sonda: due voci in piu' nelle tabelle della MMU (i registri del PCIe
   e la finestra del controller); le immagini di serie restano identiche byte per byte.
3. D1 (a), SCELTA DALLA SESSIONE sotto la tua istruzione, che puoi cambiare: la memoria che il controller legge e
   scrive da solo e' memoria normale con la cache, pulita a mano a ogni passaggio (come gia' per il mailbox e lo
   schermo). L'alternativa (b), una zona senza cache, e' scartata: cambierebbe la mappa di tutta la RAM della macchina.
   Se preferisci (b), dimmelo: la seduta avrebbe un secondo avvio (la regola L su Spooky Town).
4. Il messaggio "notify" alla VideoCore (che carica il firmware del VL805): prima nella forma A, la B solo se la A non
   basta; passa dall'unico canale del mailbox del core 0, prima che il core 2 lo prenda. Questo modifica la regola
   dell'ADR-0084 D3.5 (l'elenco chiuso di chi usa il mailbox) e il suo controllo, solo nell'immagine della sonda.
5. Le note datate negli altri ADR: ADR-0074 D4.5 (la riga R-SMP-MAPCOUPLE, ricontrollata: niente si sposta), ADR-0034
   A2.4 (le due voci di P2 decise qui), ADR-0088 S3 (la versione della wiki del mailbox fissata al Gate 0).
6. La specifica (specs/usb_probe.md): i passi S0-S13, le righe [USBP] e cosa vuol dire ciascuna, le prove sul PC, i
   controlli esistenti modificati dove vivono, il programma che legge il log della seduta.
7. La seduta S1 (docs/gate1/sitting_plan.md): UN SOLO AVVIO, la tabella kernel / nome log / esito, gli esiti decisi
   prima, con una tabella di tutti i casi; solo un avvio "INVALID" (il log o l'immagine sbagliati) si ripete, una
   volta. Tu guardi solo: Workbench al desktop, il puntatore che si muove. Consigliato: una copia del disco di
   Workbench, non l'originale.
8. SCELTA DALLA SESSIONE (Gate 2 B-1): la finestra con cui il controller vede la RAM e' di 4 GB, come la programmano
   Linux, U-Boot e Circle su questa scheda (invece di 1 GB, come avevo scritto io, che nessuna fonte usa). Da' all'unico
   avvio la migliore possibilita'.
9. SCELTA DALLA SESSIONE (Gate 2 C-3, ristretta al secondo Gate 2): la sonda legge il controller USB solo se una parola
   della configurazione del VL805 (w50) da' un segno che il firmware e' stato caricato; altrimenti manda la seconda
   forma del messaggio, e se ancora niente si ferma senza toccarlo, e Workbench parte. Cosi' la sonda non legge mai il
   controller SENZA un segno. Ma non e' una garanzia piena: che w50 sia la versione del firmware lo dice una fonte
   (Linux, un'ipotesi); che cambi quando il firmware si carica non lo dice nessuna fonte, e' una regola nostra, che la
   seduta controlla. I prezzi, scritti prima: la seconda forma puo' partire anche quando non serviva (le fonti non
   dicono cosa fa un messaggio in piu'); se w50 non dice niente su questa scheda, la seduta finisce li' e serve una
   release correttiva; e se w50 mostra gia' un firmware PRIMA del messaggio, la sonda legge il controller senza la
   prova che il firmware sia stato caricato adesso (il log lo segnala, pre=1; se la scheda si bloccasse li', il log
   direbbe dove).
10. SCELTA DALLA SESSIONE (Gate 2 C-1, ristretta al secondo Gate 2): dopo ogni errore da quando il controller puo'
   accedere alla RAM, e sempre alla fine, la sonda gli toglie l'accesso alla RAM (dalla configurazione PCI: questo si
   fa sempre) e, solo quando le regole del controller lo permettono e il controller risponde, lo ferma anche dai suoi
   registri; e prima di dargli la sua memoria la rilegge per controllare che sia giusta.
11. SCELTA DALLA SESSIONE (Gate 2 B-2): tutti i messaggi della sonda alla VideoCore (il notify, la revisione della
   scheda, la versione del firmware della VideoCore) passano da un'unica funzione nuova, usbp_prop, con un nome solo;
   cosi' il controllo che tiene chiuso l'elenco di chi usa il mailbox (ADR-0084 D3.5) cresce di un solo chiamante.

DA DECIDERE: niente (oltre alla ratifica qui sopra; per i punti 3, 8, 9, 10 e 11 le scelte della sessione sono
scritte e le puoi cambiare: per il punto 3 la raccomandata resta (a)).

Per rispondere: "R0567: ratifico ADR-0089 (D1 a)" (oppure "D1 b" se vuoi cambiare il punto 3). Dopo: il Gate 3 su
Opus, su main (R0566 e' gia' unito, 09a66ad7); poi le prove sul PC; poi ti preparo l'immagine e la tabella, e mi fermo.
