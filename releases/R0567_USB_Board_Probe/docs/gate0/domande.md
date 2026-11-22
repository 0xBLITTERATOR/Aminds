R0567 - DOMANDE PER FRANCESCO (Gate 0)
======================================

Data: 2026-11-23. Una sola domanda: e' l'unica scelta che le fonti e le tue decisioni
lasciano aperta (la Roadmap v2.3 dice "memoria non in cache oppure mantenuta a mano",
senza scegliere). Tutto il resto del Gate 0 e' deciso dalle fonti ratificate (ADR-0088),
dalle tue decisioni (Q1-Q10, N1-N7, D1 a e D2 a di R0566) o dai precedenti del progetto,
ed e' scritto in docs/gate0_research.md. La tua risposta entra nell'ADR-0089 che scrivo
al Gate 1 e che poi ratifichi tu dopo la revisione cieca del Gate 2.

D1 - Dove vive la memoria che il controller USB (il VL805) legge e scrive da solo
     (i suoi anelli di comandi e di eventi, i suoi contesti, il suo "scratchpad")?

     Il VL805 scrive e legge la RAM direttamente, passando dal PCIe. Nessuna fonte dice
     se vede la cache dei core ARM; tre implementazioni la trattano come se NON la
     vedesse, e nel 2020 U-Boot si bloccava proprio per una pulizia della cache mancata.
     Quindi bisogna scegliere uno dei due modi.

     (a) Memoria normale con la cache accesa, e la sonda pulisce la cache a mano a ogni
         passaggio: prima di dare una struttura al controller la scrive in RAM (dc cvac),
         prima di leggere una risposta del controller butta la copia in cache (dc civac).
         E' quello che il progetto fa gia' per il buffer della mailbox e per l'immagine
         dello schermo. Non serve nessun nuovo tipo di memoria: le tabelle della MMU
         cambiano in due voci soltanto (i registri del PCIe e la finestra del
         controller), e solo nell'immagine della sonda. La mappa della RAM della
         macchina non cambia.

     (b) Una zona riservata di memoria senza cache (un terzo tipo di memoria nella MMU).
         Dopo e' piu' semplice da usare (niente pulizie a mano), ma su questa scheda
         tutta la RAM sta in un unico blocco da 1 GB delle tabelle: per creare la zona
         bisogna spezzarlo in 512 blocchi da 2 MB. Cambia cosi' la mappa di TUTTA la RAM
         della macchina nelle immagini USB (le TLB del core 0 lavorano diversamente: la
         regola L su Spooky Town andrebbe riletta), e si sposta il blocco della cella di
         avvio dei core (la riga di registro R-SMP-MAPCOUPLE).

     Raccomandata: (a). E' la modifica piu' piccola (Manifesto 6.5), non tocca la mappa
     della RAM della macchina, segue un modo che il progetto usa gia' sulla scheda, e il
     giro "No Op / Enable Slot" della seduta S1 la mette alla prova direttamente. Se un
     giorno il costo delle pulizie sul core 3 si vedesse (P3-P5), (b) resta possibile
     con una release sua.
