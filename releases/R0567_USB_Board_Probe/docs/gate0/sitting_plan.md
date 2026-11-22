R0567 - PIANO DELLA SEDUTA S1 (la sonda USB) - proposta del Gate 0
===================================================================

Data: 2026-11-23. Proposta, non ancora pronta da avviare: l'immagine si costruisce al
Gate 3, dopo la ratifica di ADR-0089 (Gate 2) e dopo che R0566 e' unito a main. Tutti
i passi sulla scheda sono tuoi. Io non ho collegato, caricato o avviato niente.

UN SOLO AVVIO. Tutto quello che il PC non puo' decidere sta in questo avvio; tutto il
resto (immagini di serie identiche byte per byte, valori dei registri calcolati, ogni
ramo di errore della sonda contro un controller simulato) e' deciso sul PC prima
(docs/gate0/probe_design.md, sezione 7).

  kernel                                      | nome log              | esito da verificare
  --------------------------------------------+-----------------------+-------------------------------------------------------------
  kernel8-r0567-s1-usbprobe/                  | r0567_s1_usbprobe.log | Accendi e lascia andare fino al desktop di Workbench 1.3
  (immagine consegnata + sonda USB,           |                       | (circa 1 minuto). Tu guardi solo due cose: (1) Workbench 1.3
   AMINDS_USB_PROBE=ON; Workbench 1.3         |                       | arriva al desktop come sempre; (2) il puntatore si muove col
   nel drive; tastiera, mouse e joystick      |                       | mouse (quello sul Pico). Le righe [USBP] del log le leggo io,
   restano sul Pico come sempre)              |                       | secondo la tabella sotto. Poi spegni.

PRIMA DI ACCENDERE
- Nelle quattro prese USB-A del Pi NON deve esserci niente (niente chiavette, niente hub
  alimentati dal Pi). Tastiera, mouse e joystick restano collegati al Pico come oggi.
  Il Pico resta alimentato dal pin 5 V del Pi, come oggi: la sonda non tocca quel pin.
- Niente si ricollega e niente si riflasha: il Pico non si tocca.
- La cattura della UART come al solito, salvata col nome r0567_s1_usbprobe.log.

RIENTRO: kernel8-r0565-shipped.img con il config.txt di serie (l'immagine consegnata
oggi: R0566 non ha cambiato nessuna immagine del Pi).

COSA VUOL DIRE OGNI RIGA (decisa prima; "OK" = passa, "ERRORE" = la sonda si ferma li',
"IPOTESI SMENTITA" = un'informazione per il progetto di P3, non un errore)
- [USBP] start ............... l'immagine giusta e' partita.
- [USBP] fw/board rev ........ la revisione della scheda: attesa "4B, 1 GB, rev 1.5".
- [USBP] rc pre .............. lo stato del PCIe come lo lascia il firmware (solo letto).
                               Se il log finisce qui: il blocco PCIe non risponde (ERRORE).
- [USBP] rc reset / rc cfg ... ogni registro riletto uguale a come e' stato scritto = OK;
                               un valore diverso = quel fatto delle fonti SMENTITO.
- [USBP] link up t_us= ....... il collegamento PCIe con il VL805 e' su = OK (atteso entro
                               200 ms; piu' tardi e' un'informazione). "link down" = ERRORE.
- [USBP] ssc / bridge ........ velocita' del collegamento e il ponte: informazione e riletture.
- [USBP] vl805 pre id= ....... il VL805 risponde: atteso id=0x34831106, class 0x0C0330.
                               "no device" = ERRORE.
- [USBP] notify A ............ il messaggio alla VideoCore che carica il firmware del VL805.
                               tag=0x8000.... = la VideoCore lo ha riconosciuto (OK).
                               Il link deve restare su; la parola w50 dopo = la versione del
                               firmware del VL805 (attesa >= 0x0138C0).
- [USBP] notify B ............ compare SOLO se la forma A non basta: allora "serve B".
                               Se non compare e la riga dopo passa: "basta A".
- [USBP] xhci hciver= cnr .... il controller USB e' vivo: OK se cnr si azzera entro 2 s.
                               Atteso hciver=0x0100. "controller silent" = ERRORE.
- [USBP] caps / op / xcap .... le caratteristiche del controller: attese 5 porte, la porta 1
                               USB 2 con l'hub interno (ihi=1), le porte 2-5 USB 3.
- [USBP] hcrst / mem / run ... reset del controller, memoria preparata, controller avviato: OK.
- [USBP] ev type=34 .......... (zero o piu') una porta che segnala un collegamento: attesa la 1.
- [USBP] noop cce code=1 ..... PRIMO GIRO COMPLETO: il controller ha letto il nostro comando
                               e scritto la sua risposta nella nostra memoria = OK.
                               (E' il punto dove U-Boot si bloccava nel 2020.) Timeout = ERRORE.
- [USBP] enslot cce code=1 ... il controller ha dato uno "slot" = OK. Altro codice = ERRORE.
- [USBP] ports post .......... attesa: porta 1 collegata ad alta velocita' (l'hub interno),
                               porte 2-5 vuote.
- [USBP] stop ................ il controller si ferma: OK.
- [USBP] RESULT PASS ......... la sonda e' riuscita. RESULT FAIL step=n = si e' fermata al passo n.
- isr_a=1 su qualunque riga .. un errore asincrono del bus: RESULT FAIL anche se il resto passa.
- [SMP] FATAL core 0 ......... un accesso ha fatto un'eccezione: la scheda si ferma, niente
                               Workbench. Il far= dice quale indirizzo.

SE QUALCOSA VA MALE: niente da ripetere per ora; il log da solo dice dove. Una sonda che
fallisce apre una release correttiva con la sua seduta (Roadmap v2.3, "Contingency"), che
ti propongo io con la sua tabella.
