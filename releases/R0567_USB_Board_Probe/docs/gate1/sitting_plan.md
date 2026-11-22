R0567 - PIANO DELLA SEDUTA S1 (la sonda USB) - FINALE (Gate 1)
================================================================

Data: 2026-11-23. Piano finale del Gate 1: sostituisce la proposta del Gate 0 (docs/gate0/sitting_plan.md), di cui
tiene l'impianto. NON E' ANCORA DA AVVIARE: l'immagine si costruisce al Gate 3, dopo la tua ratifica dell'ADR-0089
(dopo il Gate 2 cieco) e dopo che R0566 e' unito a main. Al Gate 3 questo foglio riceve solo lo sha256
dell'immagine; nient'altro cambia. Tutti i passi sulla scheda sono tuoi: io non collego, non carico e non avvio niente.

UN SOLO AVVIO (la tua regola: "dobbiamo ridurre al minimo e all'essenziale i run sulla board"). Tutto quello che il
PC puo' decidere e' deciso prima, sul PC: le immagini di serie identiche byte per byte, i valori dei registri
calcolati, ogni ramo d'errore della sonda contro un controller simulato, il lettore del log provato su log simulati
(specs/usb_probe.md, sezioni 9, 11, 12). In questo avvio resta solo quello che solo la scheda sa dire.

  kernel                                    | nome log              | esito da verificare
  ------------------------------------------+-----------------------+------------------------------------------------------
  kernel8-r0567-s1-usbprobe/                | r0567_s1_usbprobe.log | Accendi e lascia andare fino al desktop di Workbench 1.3
  (l'immagine consegnata oggi + la sonda,   |                       | (circa un minuto). Tu guardi solo due cose:
   -DAMINDS_USB_PROBE=ON; la cartella ha    |                       |  (1) Workbench 1.3 arriva al desktop come sempre;
   il suo config.txt con kernel= e il suo   |                       |  (2) il puntatore si muove col mouse (quello sul Pico).
   SHA256SUMS; Workbench 1.3 nel drive;     |                       | Poi spegni. Mi dici "desktop si/no, puntatore si/no".
   tastiera, mouse e joystick sul Pico      |                       | Le righe [USBP] le legge il programma read_s1.py, con
   come sempre)                             |                       | i significati scritti sotto, decisi prima.

PRIMA DI ACCENDERE
- Nelle quattro prese USB-A del Pi NON deve esserci niente (niente chiavette, niente hub). Tastiera, mouse e joystick
  restano sul Pico come oggi; il Pico resta alimentato dal pin 5 V del Pi come oggi: la sonda non tocca quel pin.
- Il Pico non si tocca e non si riprogramma.
- La cattura della UART come al solito, salvata col nome r0567_s1_usbprobe.log.

RIENTRO: la cartella kernel8-r0565-shipped (l'immagine consegnata oggi, col suo config.txt). R0566 e R0567 non
cambiano nessuna immagine di serie.

ESITO DELLA SEDUTA, DECISO PRIMA
- PASSA se read_s1.py stampa "S1 VERDICT PASS" E tu dici "desktop si, puntatore si".
- "S1 VERDICT PASS" vuol dire: il collegamento PCIe e' su, il VL805 risponde, il controller USB e' vivo, il primo
  comando (No Op) e il secondo (Enable Slot) hanno fatto il giro completo con "Success", nessun errore asincrono
  (isr_a=0 ovunque), nessun FATAL, nessun "WARNING flip-mbox", e la macchina e' partita dopo la sonda.
- NON PASSA altrimenti. Non si ripete niente: il log da solo dice dove si e' fermata la sonda, e ti propongo io una
  release correttiva con la sua seduta (Roadmap v2.3, "Contingency").
- Le ipotesi (i valori attesi dalle fonti Linux, U-Boot e Circle) NON decidono l'esito: ognuna esce CONFERMATA,
  SMENTITA o NON RAGGIUNTA, ed e' un'informazione per il progetto di P3.

COSA VUOL DIRE OGNI RIGA (decisa prima; specs/usb_probe.md sezione 7; "OK" = passa, "ERRORE" = la sonda si ferma
li', "IPOTESI" = confermata o smentita, mai un errore)
- [USBP] start .............. l'immagine giusta e' partita; dice dove sta la memoria del controller.
- [USBP] board .............. la revisione della scheda: attesa 4B, 1 GB, revisione 1.5 (IPOTESI; nota: la tabella
                               ufficiale non elenca il codice di una 4B da 1 GB rev 1.5, lo si legge campo per campo).
- [USBP] rc pre ............. lo stato del PCIe come lo lascia il firmware, solo letto.
                               Se il log finisce sul segnale "> S0 rc read": il blocco PCIe non risponde (ERRORE).
- [USBP] rc reset / rc cfg .. ogni registro riletto uguale a come e' stato scritto (diff=none) = IPOTESI confermata;
                               un nome in diff = quel fatto delle fonti SMENTITO. mode=ep = ERRORE.
- [USBP] link up=1 .......... il collegamento PCIe col VL805 e' su = OK (atteso entro 200 ms; piu' tardi e'
                               un'informazione). up=0 = ERRORE.
- [USBP] ssc / bridge ....... velocita' del collegamento e il ponte PCIe: informazioni e riletture.
- [USBP] vl805 pre .......... il VL805 risponde = OK; atteso id=0x34831106 (IPOTESI). id=0xffffffff = ERRORE.
- [USBP] notify form=A ...... il messaggio alla VideoCore che carica il firmware del VL805.
                               recognised=1 = la VideoCore l'ha riconosciuto. Il collegamento deve restare su.
                               w50 = la versione del firmware del VL805, attesa >= 0x000138c0 (IPOTESI).
- [USBP] notify form=B ...... compare SOLO se la forma A non basta: allora "serve B". Se non compare: "basta A".
- [USBP] xhci ... alive=1 ... il controller USB e' vivo = OK. Atteso hciver=0x0100 (IPOTESI).
                               "controller silent" = ERRORE.
- [USBP] caps / op / xcap ... come e' fatto il controller: attese 5 porte, la porta 1 USB 2 con l'hub interno
                               (ihi=1), le porte 2-5 USB 3 (IPOTESI).
- [USBP] hcrst / mem / run .. reset del controller, memoria preparata, controller avviato = OK.
- [USBP] ev type=34 ......... (zero o piu') una porta che segnala un collegamento: attesa la 1 (IPOTESI).
- [USBP] noop code=1 ........ PRIMO GIRO COMPLETO: il controller ha letto il nostro comando e scritto la risposta
                               nella nostra memoria = OK (e' il punto dove U-Boot si bloccava nel 2020).
                               Timeout o altro codice = ERRORE.
- [USBP] enslot code=1 ...... il controller ha dato uno "slot" = OK. Altro codice = ERRORE.
- [USBP] ports post ......... attesa: porta 1 collegata ad alta velocita' (l'hub interno), 2-5 vuote (IPOTESI).
- [USBP] stop ............... il controller si ferma (se non si ferma e' un'informazione, non un errore).
- [USBP] RESULT PASS ........ la sonda e' riuscita. RESULT FAIL step=S<n> = si e' fermata al passo n.
- isr_a=1 su qualunque riga . un errore asincrono del bus: RESULT FAIL anche se il resto passa.
- [SMP] FATAL core 0 ........ un accesso ha fatto un'eccezione: la scheda si ferma, niente Workbench; far= dice
                               quale indirizzo.
- "WARNING flip-mbox" ....... non deve comparire: vorrebbe dire che la sonda ha disturbato il passaggio del mailbox
                               al core 2.
