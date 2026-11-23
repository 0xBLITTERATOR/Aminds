R0568 - PIANO DELLA SEDUTA S2 (l'enumerazione USB sul core 3) - PROPOSTA DEL GATE 0
====================================================================================

Data: 2026-11-23. Proposta del Gate 0: il Gate 1 la rende finale e il Gate 3 aggiunge solo lo sha256 dell'immagine.
NON E' DA AVVIARE: l'immagine si costruisce al Gate 3, dopo la tua ratifica dell'ADR-0090 e dopo che R0567 (P2) e'
congelato e unito a main, cioe' dopo la tua seduta S1. Tutti i passi sulla scheda sono tuoi: io non collego, non
carico e non avvio niente.

UN SOLO AVVIO (la tua regola: "dobbiamo ridurre al minimo e all'essenziale i run sulla board"). Tutto quello che il PC
puo' decidere e' deciso prima, sul PC: le immagini di serie identiche byte per byte; la macchina a stati
dell'enumerazione e il driver dell'hub provati contro un controller simulato, con un hub, una tastiera, un mouse, un
joystick, un hub esterno, gli stalli, gli errori, le disconnessioni a meta'; le regole del core 3 controllate sul file
dell'immagine; il lettore del log provato su log simulati. In questo avvio resta solo quello che solo la scheda sa
dire: l'hub dentro il VL805, il suo TT, ogni dispositivo vero, la presa nera e la presa blu, il joystick Competition
Pro sul VL805, il collegamento e lo scollegamento.

  kernel                                    | nome log              | esito da verificare
  ------------------------------------------+-----------------------+------------------------------------------------------
  kernel8-r0568-s2-usbhost/                 | r0568_s2_usbhost.log  | PRIMA di accendere: tastiera nella presa NERA in alto,
  (l'immagine consegnata in quel momento    |                       | mouse nella presa BLU in alto, joystick nella presa
   + l'enumerazione, -DAMINDS_USB_HOST=ON;  |                       | NERA in basso; la presa blu in basso resta libera.
   la cartella ha il suo config.txt con     |                       | Spooky Town nel drive. Accendi.
   kernel= e il suo SHA256SUMS; Spooky Town |                       | Quando parte la demo (circa un minuto): muovi il mouse,
   nel drive)                               |                       | premi qualche tasto, muovi il joystick e premi il fuoco,
                                            |                       | per una decina di secondi. Poi STACCA il joystick,
                                            |                       | conta fino a dieci, e RIATTACCALO nella presa BLU in
                                            |                       | basso; muovilo e premi il fuoco ancora qualche secondo.
                                            |                       | Poi lascia andare Spooky Town come nelle sedute di
                                            |                       | Spooky Town di prima, e spegni.
                                            |                       | Tu guardi solo una cosa: la demo va come sempre,
                                            |                       | immagine e suono (rallentamenti o crepitii si/no).
                                            |                       | Mi dici "demo come sempre si/no".

PERCHE' SPOOKY TOWN E NON WORKBENCH: in P3 il Pi legge i dispositivi ma non li passa ancora all'Amiga (il "filo
virtuale" nasce in P4, la tua N2 a). Con la tastiera, il mouse e il joystick nelle prese del Pi, l'Amiga resta senza
ingresso: Spooky Town gira da sola, e lo stesso avvio da' anche la regola L sul titolo piu' pesante con il core 3 al
lavoro, come informazione in anticipo sulla S3 (non decide l'esito di questa release).

PRIMA DI ACCENDERE
- Tastiera, mouse e joystick vanno nelle prese del Pi come scritto sopra; al Pico non resta attaccato niente. Il Pico
  resta collegato e alimentato come oggi; non si tocca e non si riprogramma.
- Nelle prese del Pi solo questi tre (niente chiavette, niente hub, niente dispositivi USB 3).
- La cattura della UART come al solito, salvata col nome r0568_s2_usbhost.log.
- CONSIGLIATO, come per la S1: nel drive una COPIA del file ADF di Spooky Town, non l'originale (il controller USB
  scrive in memoria da solo; la release e' scritta perche' non scriva mai fuori dalla sua, ma una copia non costa
  niente).

RIENTRO: la cartella dell'immagine consegnata (oggi kernel8-r0565-shipped). Nessuna release di questo milestone cambia
un'immagine di serie fino a P6.

ESITO DELLA SEDUTA, DECISO PRIMA (read_s2.py riceve anche la tua risposta: demo come sempre si/no)
- "S2 VERDICT PASS" vuol dire: il collegamento PCIe e il firmware del VL805 come alla S1; il controller partito sul
  core 3; l'hub dentro il VL805 enumerato per primo, da solo (classe 9, numero di porte); la tastiera, il mouse e il
  joystick enumerati dietro l'hub, ognuno con il suo indirizzo, la sua velocita', la sua porta dell'hub e il suo VID:PID;
  i rapporti HID arrivati (contati, non decodificati) da tutti e tre quando li hai usati, cioe' il TT dell'hub funziona;
  lo stacco del joystick visto e il riattacco visto su un'altra porta; nessun "DEAD", nessun FATAL, nessun "WARNING
  flip-mbox"; e tu hai visto la demo come sempre.

  quello che stampa read_s2.py + quello che vedi tu              | che cosa e'                  | dopo
  ---------------------------------------------------------------+------------------------------+---------------------------
  PASS, demo si                                                  | PASSA                        | la release va avanti (P4)
  PASS, demo no                                                  | NON PASSA (il core 3 ha      | release correttiva
                                                                 |  disturbato la macchina)     |
  FAIL in una regola (l'hub non c'e', un dispositivo non c'e',   | NON PASSA: VERDICT FAIL con  | release correttiva
   zero rapporti da un dispositivo usato, lo stacco o il         |  il nome della regola        |
   riattacco non visti, DEAD, FATAL, WARNING flip-mbox)          |                              |
  il joystick Competition Pro sparisce dopo la richiesta del     | PASSA, con la segnalazione   | e' l'informazione di U7:
   suo descrittore (come sul Pico)                               |  "dropped after report"      |  P5 usa il descrittore
                                                                 |                              |  salvato, come oggi
  regola L non rispettata in qualche finestra                    | PASSA per P3 (informazione), | da capire prima del Gate 2
                                                                 |  segnalata                   |  di P4
  la parte PCIe o il firmware del VL805 falliscono come non      | NON PASSA                    | release correttiva di P2
   e' successo alla S1                                           |                              |
  INVALID: nessuna riga di partenza; due righe "=== Aminds       | NON E' UNA LETTURA           | si RIPETE UNA VOLTA lo
   IMAGE" (la scheda si e' riavviata); manca " usb-host=on"      |                              |  stesso avvio; se e' di
   (immagine sbagliata); il log finisce a meta' o e' illeggibile |                              |  nuovo INVALID mi fermo e
                                                                 |                              |  ti scrivo

- Per ogni avvio VALIDO non si ripete niente: il log dice dove si e' fermato, e ti propongo io la correzione.
- Le ipotesi (H18-H29 della ricerca: quante porte ha l'hub, quale presa e' quale porta, il TT, il Competition Pro, il
  firmware del VL805, ...) NON decidono l'esito: ognuna esce CONFERMATA, SMENTITA o NON RAGGIUNTA, ed e'
  un'informazione per P4 e P5.

COME SI PUO' UNIRE AD ALTRE SEDUTE (la tua regola)
- Se quando l'immagine e' pronta e' gia' fissata un'altra seduta (di SIMD Paths o di questo milestone), questo avvio
  entra in quella visita invece di farne una sua (Roadmap v2.3, "Batched with other work", come la sonda di R0562 entro'
  nella visita di R0559).
- Se la S1 di R0567 FALLISCE e serve una release correttiva di P2: con la tua risposta D2 (a), P3 si costruisce
  impilato su quella correttiva e la seduta correttiva porta DUE avvii nella stessa visita: (1) la sonda corretta, (2)
  questa immagine, e il secondo si fa SOLO se il log del primo finisce con "[USBP] RESULT PASS" (lo vedi tu nella
  cattura, senza aspettare me). Cosi' si risparmia una visita. Con D2 (b) le due sedute restano separate.
- Se la S1 PASSA: niente si unisce alla S1 (e' gia' fatta quando l'immagine di P3 esiste); la S2 e' una visita da sola,
  oppure entra in un'altra visita come sopra.
- Non si unisce alla S3: la S3 ha bisogno del filo virtuale di P4, che parte dall'esito di questa.
