R0568 - PIANO DELLA SEDUTA S2 (l'enumerazione USB sul core 3) - FINALE (Gate 1)
==============================================================================

(2026-11-24, Gate 3: per la S2 questo foglio e' SOSTITUITO da docs/gate3/sitting_plan_a1.txt, la revisione 4 con
l'emendamento A1 dell'ADR-0090 (un solo avvio, non impilato; le smentite di H30 e H31 scritte prima; il rientro
kernel8-r0569-shipped). Questo testo resta come la versione ratificata il 2026-11-23.)

Data: 2026-11-23, revisione 3 (dopo il secondo Gate 2 cieco: B2-1 e C2-2 entrano qui; docs/gate2/response_2.md). La
revisione 2 aveva preso C-10, C-11, C-12 del primo (docs/gate2/response_1.md).
Piano finale del Gate 1: sostituisce la proposta del Gate 0 (docs/gate0/sitting_plan.md),
di cui tiene l'impianto. NON E' DA AVVIARE: l'immagine si costruisce al Gate 3, dopo la tua ratifica dell'ADR-0090
(dopo il Gate 2 cieco) e dopo che R0567 (P2) e' congelato e unito a main, cioe' dopo la tua seduta S1 e la sua lettura.
Al Gate 3 questo foglio riceve solo lo sha256 dell'immagine e la riga del controllo di struttura (sotto, "LA REGOLA L");
nient'altro cambia. Tutti i passi sulla scheda sono tuoi: io non collego, non carico e non avvio niente.

UN SOLO AVVIO (la tua regola: "dobbiamo ridurre al minimo e all'essenziale i run sulla board"). Tutto quello che il PC
puo' decidere e' deciso prima, sul PC (specs/usb_host.md, sezioni 9-12): le immagini di serie identiche byte per byte
(anche l'immagine della sonda di R0567); la macchina a stati dell'enumerazione e il driver dell'hub provati contro un
controller simulato, con l'hub e il suo TT, una tastiera, un mouse, il Competition Pro (che risponde o che sparisce), un
hub esterno, gli stalli, gli errori, i distacchi a meta', i giri degli anelli; le regole del core 3 controllate sul
file dell'immagine; il lettore del log provato su log simulati. In questo avvio resta solo quello che solo la scheda sa
dire: l'hub dentro il VL805, il suo TT, ogni dispositivo vero, quale presa e' quale porta, il Competition Pro sul VL805,
lo stacco e il riattacco.

  kernel                                    | nome log              | esito da verificare
  ------------------------------------------+-----------------------+------------------------------------------------------
  kernel8-r0568-s2-usbhost/                 | r0568_s2_usbhost.log  | PRIMA di accendere: tastiera nella presa NERA in alto,
  (l'immagine consegnata in quel momento    |                       | mouse nella presa BLU in alto, joystick nella presa
   + l'enumerazione, -DAMINDS_USB_HOST=ON;  |                       | NERA in basso; la presa BLU in basso resta libera.
   la cartella ha il suo config.txt con     |                       | Nel drive una COPIA di Spooky Town. Accendi.
   kernel= e il suo SHA256SUMS; sha256      |                       | Quando parte la demo (circa un minuto): muovi il mouse,
   dell'immagine: <al Gate 3>)              |                       | premi qualche tasto, muovi il joystick e premi il
                                            |                       | fuoco, per una decina di secondi. Poi STACCA il
                                            |                       | joystick, conta fino a dieci, e RIATTACCALO nella
                                            |                       | presa BLU in basso; muovilo e premi il fuoco ancora
                                            |                       | qualche secondo. Poi lascia andare Spooky Town come
                                            |                       | nelle sedute di Spooky Town di prima, e spegni.
                                            |                       | Tu guardi solo una cosa: la demo va come sempre,
                                            |                       | immagine e suono (rallentamenti o crepitii si/no).
                                            |                       | Mi dici "demo come sempre si/no".

PERCHE' SPOOKY TOWN E NON WORKBENCH: in P3 il Pi legge i dispositivi ma non li passa ancora all'Amiga (il "filo
virtuale" nasce in P4, la tua N2 a). Con tastiera, mouse e joystick nelle prese del Pi l'Amiga resta senza ingresso:
Spooky Town gira da sola, e lo stesso avvio da' anche la regola L sul titolo piu' pesante con il core 3 al lavoro.

PRIMA DI ACCENDERE
- Tastiera, mouse e joystick nelle prese del Pi come scritto sopra; al Pico non resta attaccato niente. Il Pico resta
  collegato e alimentato come oggi; non si tocca e non si riprogramma.
- Nelle prese del Pi solo questi tre (niente chiavette, niente hub, niente dispositivi USB 3).
- La cattura della UART come al solito, salvata col nome r0568_s2_usbhost.log.
- CONSIGLIATO, come per la S1: nel drive una COPIA del file ADF di Spooky Town, non l'originale (il controller USB
  scrive in memoria da solo; la release e' scritta perche' non scriva mai fuori dalla sua, ma una copia non costa
  niente).

RIENTRO: la cartella dell'immagine consegnata (oggi kernel8-r0569-shipped). Nessuna release di questo milestone cambia
un'immagine di serie fino a P6.
(2026-11-24, Gate 3 passo 1: qui c'era "oggi kernel8-r0565-shipped", vero solo fino al congelamento di R0569, che ha
consegnato kernel8-r0569-shipped; docs/gate3/a1_impact.md I-9. Corretto, non aggirato.)

LA REGOLA L (Spooky Town): il core 0, quello che fa girare l'Amiga, non riceve lavoro nuovo per riga. Lo provo sul PC
prima della seduta in due modi (specs/usb_host.md 10.8): l'immagine di serie resta identica byte per byte, e la
funzione che il core 0 esegue a ogni colpo di clock ha la stessa forma nell'immagine USB che nell'immagine di base
(8d83b210). Se la forma risulta la stessa, in questo avvio la regola L e' solo un'informazione. Se risultasse diversa,
la regola L su questo stesso avvio diventa un criterio (lead_min_us >= -5.000 us in ogni finestra), come hai deciso per
D-A3.8 ("b: avviso + riga Spooky"): nessun avvio in piu'. Al Gate 3 scrivo qui quale dei due casi vale:
  controllo di struttura sull'immagine USB: <SAME | DIFFERS, al Gate 3>

ESITO DELLA SEDUTA, DECISO PRIMA (read_s2.py riceve anche la tua risposta: demo come sempre si/no)
- "S2 VERDICT PASS" vuol dire: il collegamento PCIe e il firmware del VL805 come alla S1; il controller partito sul
  core 3 e mai fermo; l'hub dentro il VL805 enumerato per primo (classe 9, alta velocita', il numero di porte); la
  tastiera, il mouse e il joystick enumerati dietro l'hub (tre dispositivi HID distinti; quale sia la tastiera, il mouse
  e il joystick il lettore lo indovina e lo scrive come informazione), ognuno con il suo indirizzo, la sua velocita', la
  sua porta dell'hub e il suo VID:PID; i rapporti HID arrivati (contati, non decodificati) da tutti e tre, cioe' il TT
  dell'hub funziona; lo stacco del joystick visto e il riattacco visto, con i suoi rapporti dopo (su quale porta finisce
  e' un'informazione, l'ipotesi H22, non una condizione); nessun
  dispositivo abbandonato; nessun "dead", nessun FATAL, nessun "WARNING flip-mbox"; lo stack del core 3 sotto 4 KiB; e tu
  hai visto la demo come sempre.

  quello che stampa read_s2.py + quello che vedi tu              | che cosa e'                  | dopo
  ---------------------------------------------------------------+------------------------------+---------------------------
  PASS, demo si                                                  | PASSA                        | la release va avanti (P4)
  PASS, demo no                                                  | NON PASSA (il core 3 ha      | release correttiva
                                                                 |  disturbato la macchina)     |
  FAIL in una regola (l'hub non c'e', un dispositivo non c'e',   | NON PASSA: VERDICT FAIL con  | release correttiva
   zero rapporti da un dispositivo usato, lo stacco o il         |  il nome della regola        |
   riattacco non visti, un dispositivo abbandonato, "dead",      |                              |
   FATAL, WARNING flip-mbox)                                     |                              |
  il joystick riattaccato finisce sulla stessa porta di prima,   | PASSA; H22 SMENTITA          | e' un'informazione per P4
   o le prese non corrispondono alle porte come previsto         |  (l'informazione)            |
  il joystick Competition Pro sparisce dopo la richiesta del     | PASSA, con la segnalazione   | e' l'informazione di U7:
   suo descrittore (come sul Pico) e torna senza piu' quella     |  "dropped after report"      |  P5 usa il descrittore
   richiesta                                                     |                              |  salvato, come oggi
  regola L non rispettata in qualche finestra, con il controllo  | PASSA per P3 (informazione), | da capire prima del Gate 2
   di struttura SAME                                             |  segnalata                   |  di P4 (R-USB-RULEL-S2)
  regola L non rispettata, con il controllo di struttura DIFFERS | NON PASSA                    | release correttiva
  la parte PCIe o il firmware del VL805 falliscono come non      | NON PASSA                    | release correttiva di P2
   e' successo alla S1                                           |                              |
  INVALID: nessuna riga "[USBH] boot start="; due righe          | NON E' UNA LETTURA           | si RIPETE UNA VOLTA lo
   "=== Aminds IMAGE" (la scheda si e' riavviata); manca         |                              |  stesso avvio; se e' di
   " usb-host=on" (immagine sbagliata); il log finisce prima di  |                              |  nuovo INVALID mi fermo e
   due minuti senza FATAL e senza segnale; il log e' illeggibile |                              |  ti scrivo
   (read_s2.py esce con codice 2)                                |                              |

- Per ogni avvio VALIDO non si ripete niente: il log dice dove si e' fermato, e ti propongo io la correzione con la sua
  seduta (Roadmap v2.3, "Contingency").
- SICUREZZA (Gate 2 C-10): se il core 3 si blocca o va in errore, il core 0 se ne accorge alla riga di stato (il core 3
  non conta piu' i suoi giri per due finestre, o il suo errore e' registrato) e toglie al controller USB l'accesso alla
  RAM dalla configurazione PCI, come fa per un "dead". Nel log: "[USBH] boot disable ... why=fault" o "why=stalled". E'
  un NON PASSA (FAIL in B1 o C1/C2), ma la macchina continua.
- Le ipotesi (H18-H29 dell'ADR-0090: quante porte ha l'hub, quale presa e' quale porta, il TT, il Competition Pro, il
  firmware del VL805, la memoria del controller, l'alimentazione, ...) NON decidono l'esito: ognuna esce CONFERMATA,
  SMENTITA o NON RAGGIUNTA, ed e' un'informazione per P4 e P5.

COME SI UNISCE AD ALTRE SEDUTE (la tua regola, e la tua risposta D2 "a: sì, una visita sola (Recommended)")
- Se la S1 di R0567 PASSA: la S2 e' una visita da sola, oppure entra in una visita gia' fissata (di SIMD Paths o di
  questo milestone) invece di farne una sua (Roadmap v2.3, "Batched with other work").
- Se la S1 di R0567 FALLISCE e serve una release correttiva di P2: P3 si costruisce impilato su quella correttiva e la
  sua seduta porta DUE avvii nella stessa visita:
    kernel                                  | nome log                  | esito da verificare
    ----------------------------------------+---------------------------+------------------------------------------------
    (1) la sonda corretta (la tabella della | il nome che dara' la      | come scritto nel piano della correttiva; guarda
        correttiva)                         |  correttiva               |  l'ultima riga [USBP] della cattura
    (2) kernel8-r0568-s2-usbhost/ (questa   | r0568_s2_usbhost.log      | SOLO SE la cattura (1) finisce con
        immagine, ricostruita sulla         |                           |  "[USBP] RESULT PASS": come la tabella in alto.
        correttiva)                         |                           |  Altrimenti NON lo fai, spegni, e mi mandi (1).
  Il secondo avvio parte solo dopo un segno che vedi tu nella cattura, senza aspettare me. Se la correttiva cambia un
  fatto su cui P3 conta, il secondo avvio non c'e' in quella visita: P3 si ricostruisce prima, e te lo scrivo nella
  tabella della correttiva.
  COME SI LEGGE IL SECONDO AVVIO (Gate 2 C-11, B2-1, C2-2): l'immagine di P3 si costruisce prima di sapere tutto quello
  che la S1 non e' arrivata a dire. E "[USBP] RESULT PASS" sull'avvio (1) NON vuol dire che le ipotesi siano confermate:
  le ipotesi non entrano nel RESULT della sonda (ADR-0089 D8.6). Per questo read_s2.py legge anche la cattura (1)
  (--s1) e, se una regola della S2 fallisce proprio sul PEZZO di un'ipotesi che quella regola usa e che l'avvio (1) ha
  smentito o non ha raggiunto, il risultato e' VOID (la riga VOID scrive anche il guasto di P3 di quella regola). Vale
  anche per le conseguenze (Gate 2 B3-1): se il pezzo smentito spegne il controller, anche le regole che hanno bisogno
  del controller acceso (il core 3 che gira) o dell'hub (l'hub, i tre dispositivi, lo stacco, il riattacco) usano quel
  pezzo, e diventano VOID, non FAIL:
    quello che stampa read_s2.py              | che cosa e'                                  | dopo
    ------------------------------------------+----------------------------------------------+--------------------------
    S2 VERDICT VOID (la regola, l'ipotesi)    | NON E' UNA LETTURA di P3 (ne' passa ne'      | NON si ripete in quella
                                              |  fallisce): l'immagine era sbagliata per      |  visita; P3 si ricostruisce
                                              |  quella scheda, non la cattura                |  sulla lettura dell'avvio 1
    S2 VERDICT FAIL con regole i cui pezzi    | NON PASSA                                    | release correttiva di P3
     sono confermati dall'avvio (1)           |                                              |
    S2 VERDICT PASS                           | PASSA, come sopra                            | come sopra
- Non si unisce alla S3: la S3 ha bisogno del filo virtuale di P4, che parte dall'esito di questa.
