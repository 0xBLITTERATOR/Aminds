R0573 - PIANO DELLA SEDUTA S3a (la tastiera USB fino all'Amiga) - BOZZA del Gate 1 (2026-11-26)
================================================================================================

BOZZA, NON DA AVVIARE. Le immagini si costruiscono al Gate 3, dopo la tua ratifica dei testi (dopo il Gate 2 cieco) e dopo che R0572 e' congelata e unita a main; il Gate 3 scrive il foglio di
esecuzione con i nomi e gli sha256 definitivi. Tutti i passi sulla scheda sono tuoi: io non collego, non carico e non avvio niente. Modello: Sonnet 5.5.
Scritta con le risposte raccomandate a D3 (l'Oracolo di scheda con la tastiera USB a P6) e D4 (un dischetto con la Shell: il nome lo dici tu); se rispondi diversamente il foglio si rifa.

UNA VISITA, DUE AVVII (la tua regola: "dobbiamo ridurre al minimo e all'essenziale i run sulla board"). Il PC decide prima, senza la scheda (specs/usb_keyboard.md, sezioni 14 e 17): l'anello e il filo
virtuale (pieno, vuoto, ordine, il limite di 16 byte); il filo contro la strada UART su flussi di frame registrati (stessi eventi, stessi contatori, stesso record [BI]); le richieste alla tastiera
(SET_IDLE, SET_PROTOCOL, SET_REPORT) con le loro risposte, i STALL e i silenzi; la spia del Caps Lock con le richieste che si sovrappongono; lo stacco con un tasto premuto e a meta' richiesta; il core 3
che muore; due tastiere; le regole del core 3 sul file dell'immagine; le immagini spente identiche byte per byte; il lettore su ogni guasto previsto. Alla scheda restano solo: i dispositivi veri
(la tua tastiera con il suo ricevitore, dietro l'hub del VL805), la spia che si accende davvero, la regola L, il costo del drenaggio sul core 0.

  avvio | kernel                                   | nome log            | esito da verificare
  ------+------------------------------------------+---------------------+--------------------------------------------------------------------------------
   1    | kernel8-r0573-s3a-f/                     | r0573_s3a_f.log     | PRIMA di accendere: SOLO la tastiera in una presa del Pi (la nera in alto, come alla S2b); niente mouse,
        | (l'immagine di serie senza DF1-DF3 +     |                     | niente joystick; il Pico collegato e alimentato come oggi, senza niente attaccato. Nel drive una COPIA di
        | l'host USB + la tastiera USB; la         |                     | Spooky Town; il dischetto con la Shell (D4: <NOME, da te>) nel catalogo /aminds/disks. Accendi.
        | cartella ha il suo config.txt con        |                     | a. Quando parte la demo lasciala girare; premi qualche tasto per una decina di secondi (non devi
        | kernel= e il suo SHA256SUMS; sha256      |                     |    vedere niente di particolare: la demo deve andare come sempre).
        | dell'immagine: <al Gate 3>)              |                     | b. Verso il trentesimo secondo premi F12: il menu si apre. Scegli il dischetto <NOME> con Su/Giu' e
        |                                          |                     |    Invio; aspetta che la Shell compaia.
        |                                          |                     | c. Scrivi qualche riga di testo e premi Invio. Premi Caps Lock, scrivi, premi Caps Lock ancora: la
        |                                          |                     |    spia della tastiera e il testo (maiuscole) devono concordare.
        |                                          |                     | d. Ctrl + Amiga sinistro + Amiga destro: la macchina riparte dal dischetto. Guarda la spia del Caps
        |                                          |                     |    Lock dopo il riavvio e dimmi se e' accesa o spenta (e' solo un'informazione).
        |                                          |                     | e. Tieni premuto un tasto e STACCA la tastiera dal Pi; ricolleghala. Il tasto deve smettere di ripetersi
        |                                          |                     |    e la spia tornare com'era; scrivi ancora qualcosa.
        |                                          |                     | Spegni. Mi dici: "tastiera accesa, associata e usata si/no"; "il testo e la spia del Caps Lock
        |                                          |                     | concordano si/no"; "il LED segue si/no"; "nessun tasto bloccato si/no"; "demo come sempre si/no".
   2    | kernel8-r0573-s3a-p/                     | r0573_s3a_p.log     | Come l'avvio 1, ma l'immagine ha in piu' la sonda del core 0 (misura il costo del drenaggio del filo).
        | (la stessa con AMINDS_CORE0_PROBE;       |                     | Solo la parte a. (Spooky Town, qualche tasto per una decina di secondi) e poi lasci andare la demo fino
        | cartella e sha256 come sopra)            |                     | in fondo e spegni. Niente menu, niente Shell. Non guardi niente: il lettore legge la riga "drain" della
        |                                          |                     | sonda. Su questa immagine la regola L non si legge mai (R-DM-PROBE-L).

L'IMMAGINE NON HA I DRIVE ESTERNI (la tua D2 a): e' la configurazione di serie senza DF1-DF3; la coppia USB + drive la pianifica e la legge P6. Se sulla scheda c'e' /aminds/drives.txt, quest'immagine non lo
usa [DEDOTTO: senza AM_EXT_DRIVES il codice non c'e'; il Gate 3 lo conferma]. Rientro: kernel8-r0569-shipped (e kernel8-r0565-shipped).

LA REGOLA L (il rischio di questa release). La tastiera cambia il codice del core 0 (il drenaggio legge un anello di memoria invece della UART). La provo sul PC prima della seduta (controllo di
struttura, --verify e confronto stretto contro l'immagine di base) e scrivo qui il risultato al Gate 3:
  controllo di struttura sull'immagine di R0573: <SAME | DIFFERS, al Gate 3>
Qualunque cosa legga, la regola L dell'avvio 1 e' un CRITERIO: lead_min_us >= -5.000 us in ogni finestra dall'inizio fino alla riga "[R0564] menu opened" (cioe' Spooky Town da sola, senza il costo del
menu), con "throttled" a 0. Le finestre dopo l'apertura del menu sono solo informazione.

ESITO DELLA SEDUTA, DECIDO PRIMA (read_s3a.py riceve anche le tue risposte)
  quello che stampa read_s3a.py + quello che dici tu                   | che cosa e'                        | dopo
  ---------------------------------------------------------------------+------------------------------------+--------------------------------------
  avvio 1 PASS (risposte 1, 2, 4, 5 si'; la 3 e' informazione), avvio 2 valido                 | PASSA                              | la release va avanti (P5)
  avvio 1 FAIL in una regola: tastiera non presente (kbd_present false),| NON PASSA: FAIL con il nome della  | release correttiva
   zero rapporti, SET_PROTOCOL rifiutato dalla tastiera che scrive,     |  regola                            |
   rapporti di lunghezza sbagliata, un'identita' dei contatori violata, |                                    |
   un frame perso (drop > 0), orfani nel menu, pila del core 3 oltre    |                                    |
   4 KiB, "dead", FATAL, regola L violata in una finestra               |                                    |
  una tua risposta "no" a "tastiera usata", "testo e spia concordano",  | NON PASSA                          | release correttiva
   "nessun tasto bloccato"                                              |                                    |
  "il LED segue": no, con la richiesta confermata dalla tastiera        | PASSA, informazione: "acknowledged, | il LED e' del dispositivo (e del suo
                                                                        |  dark"                             |  ricevitore), registro R-USB-KBD-LEDDEV
  la spia dopo il riavvio acceso/spento                                 | informazione (R-USB-KBD-LOCKRESET) | nessuna correzione: il Caps Lock dell'unita'
                                                                        |                                    |  non si azzera con il reset del guest
  INVALID: nessuna riga "[USBH] boot start="; due righe "=== Aminds     | NON E' UNA LETTURA                 | si RIPETE UNA VOLTA lo stesso avvio;
   IMAGE"; manca " usb-host=on usb-kbd=on" (immagine sbagliata); sha     |                                    |  se e' di nuovo INVALID mi fermo e ti
   sbagliato; cattura partita tardi; il log finisce prima di due minuti |                                    |  scrivo
   senza FATAL; il log e' illeggibile (read_s3a.py esce con codice 2)    |                                    |
- Per ogni avvio VALIDO non si ripete niente: il log dice dove si e' fermato, e ti propongo la correzione con la sua seduta.
- Le ipotesi HK1-HK10 (specs/usb_keyboard.md sezione 16) NON decidono l'esito da sole: ognuna esce CONFERMATA, SMENTITA o NON RAGGIUNTA. L'Oracolo con testo digitato (HK10) non si legge in R0573 (D3 a).
- Ogni guasto previsto (35 righe, specs/usb_keyboard.md 17.4) e' iniettato sul PC e distinto dagli altri PRIMA che l'immagine ti sia consegnata (tua regola del 2026-11-25); quelli che il log non
  puo' distinguere sono dichiarati prima: la spia che riceve la richiesta e resta spenta (e' la tua risposta a decidere), la tastiera senza fili che perde un tasto per radio, il core 3 che si blocca senza
  "dead".

COME SI UNISCE AD ALTRE SEDUTE
- Se la seduta di R0572 non e' ancora stata fatta quando le immagini sono pronte, i due avvii possono entrare nella sua visita (scelta tua al Gate 4); altrimenti una visita da sola.
- Non si unisce alla S3 (l'accettazione a P6): la S3 ha bisogno anche del mouse e del joystick (P5).
