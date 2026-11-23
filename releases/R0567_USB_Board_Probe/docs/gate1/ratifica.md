R0567 (P2 di Native USB Input, la sonda sulla scheda) - GATE 1: COSA RATIFICHI (2026-11-23)
========================================================================================

Te lo porto dopo il Gate 2 cieco (Opus). Se il Gate 2 cambia un testo, questo foglio si aggiorna prima che tu lo veda.

Aggiornato dopo il primo Gate 2 cieco (BLOCCATO su due correzioni, B-1 e B-2, piu' sei condizioni e nove note, tutte
applicate nella revisione 2; docs/gate2/response_1.txt). Nessuna correzione cambia una tua decisione. Quattro scelte
nuove le ha fatte la sessione sotto la tua istruzione: sono i punti 3, 8, 9 e 10 qui sotto, e le ratifichi con l'ADR.
Si fa ora una seconda revisione cieca, ristretta, prima che tu ratifichi.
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
9. SCELTA DALLA SESSIONE (Gate 2 C-3): la sonda legge il controller USB solo se la configurazione del VL805 mostra che
   il firmware e' stato caricato; altrimenti manda la seconda forma del messaggio, e se ancora non basta si ferma senza
   toccarlo, e Workbench parte. Cosi' la scheda non puo' bloccarsi leggendo un controller senza firmware. Il prezzo,
   scritto prima: la seconda forma puo' partire anche quando non serviva (le fonti non dicono cosa fa un messaggio in
   piu'), e se quella parola non dice niente su questa scheda, la seduta finisce li' e serve una release correttiva.
10. SCELTA DALLA SESSIONE (Gate 2 C-1): dopo ogni errore da quando il controller puo' accedere alla RAM, e sempre alla
   fine, la sonda ferma il controller e gli toglie l'accesso alla RAM; e prima di dargli la sua memoria la rilegge per controllare che sia giusta.

DA DECIDERE: niente (oltre alla ratifica qui sopra; per i punti 3, 8, 9 e 10 le scelte della sessione sono scritte e
le puoi cambiare: per il punto 3 la raccomandata resta (a)).

Per rispondere: "R0567: ratifico ADR-0089 (D1 a)" (oppure "D1 b" se vuoi cambiare il punto 3). Dopo: il Gate 3 su
Opus, su main (R0566 e' gia' unito, 09a66ad7); poi le prove sul PC; poi ti preparo l'immagine e la tabella, e mi fermo.
