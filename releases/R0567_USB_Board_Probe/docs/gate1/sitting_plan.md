R0567 - PIANO DELLE SEDUTE: S1b (la sonda corretta, revisione 5) e S1 (la sonda di revisione 4, come record)
=============================================================================================================

PARTE S1b - IL FOGLIO DELLA SEDUTA S1b (revisione 5, Gate 1 riaperto, 2026-11-23)
---------------------------------------------------------------------------------

Data: 2026-11-23. Ratificato con l'ADR-0089 Amendment A1 e la revisione 5 della specifica (le tue risposte, come
ricevute: D1 "a: ratifico (Recommended)", D-B1 "a: spegni sempre (Recommended)", D3 "a: R0567 torna al Gate 1
(Recommended)"; docs/gate4/risposte.txt). Il testo e' la parte C di specs/usb_probe_rev5_delta.txt (bozza 4), con la
scelta (a) di D-B1 scritta come fatta. Sostituisce, per S1b, il foglio di S1 qui sotto, che resta come record della
seduta S1 (FALLITA: docs/gate4/s1_record.txt). L'immagine si costruisce al Gate 3; al Gate 3 questo foglio riceve
solo lo sha256 dell'immagine (nel foglio docs/gate3/run_sheet_s1b.txt). Tutti i passi sulla scheda sono tuoi.

UN SOLO AVVIO. La sonda corretta: legge per primo solo il registro del reset del PCIe, rilascia il reset, e solo dopo
legge gli altri registri, ognuno preceduto dal suo segnale sulla UART. Con D-B1 (a), la tua scelta, la sonda spegne
bus master e memoria del controller USB a ogni errore dopo l'avviso alla VideoCore, e prima di misurare la sua BAR in
S8. Il resto della sonda e' quello di S1. Il nome nel banner dell'immagine e' r0567-s1b-usbprobe.
L'immagine contiene SOLO R0567, costruita su main com'e' oggi: main contiene gia' R0569 (congelata oggi), quindi
l'immagine ha anche i nomi lunghi del menu F12. Nessuna immagine combinata.

  kernel                                      | nome log               | esito da verificare
  --------------------------------------------+------------------------+-----------------------------------------------
  kernel8-r0567-s1b-usbprobe/                 | r0567_s1b_usbprobe.log | Avvia la cattura UART PRIMA di accendere.
  (R0567 corretta su main con R0569; la       |                        | Accendi UNA volta e lascia andare.
   cartella ha il suo config.txt con kernel=  |                        | Aspetta ALMENO 3 MINUTI prima di dire che e'
   e il suo SHA256SUMS; lo sha256             |                        | bloccata (in S1 la schermata coi quadrati
   dell'immagine arriva qui al Gate 3;        |                        | colorati e' durata almeno 1 minuto).
   Workbench 1.3 nel drive, meglio una COPIA  |                        | Guardi solo due cose: (1) Workbench 1.3 arriva
   dell'ADF; tastiera, mouse e joystick sul   |                        | al desktop; (2) il puntatore si muove col
   Pico come sempre; niente nelle prese USB-A |                        | mouse. Poi spegni e mi dici "desktop si/no,
   del Pi)                                    |                        | puntatore si/no". Le righe [USBP] le legge
                                              |                        | read_s1.py.

RIENTRO: la cartella kernel8-r0569-shipped (l'immagine consegnata oggi), col suo config.txt.

ESITO, DECISO PRIMA (come in S1; cambia solo il significato delle prime righe):
  quello che stampa read_s1.py + quello che vedi tu           | che cosa e'                         | dopo
  ------------------------------------------------------------+-------------------------------------+--------------------
  PASS, desktop si, puntatore si                              | PASSA                               | la release va avanti
  PASS ma desktop no o puntatore no                           | NON PASSA (la macchina disturbata)  | torno da te
  FAIL step=S<n> (il log arriva a "[USBP] end")               | NON PASSA: la risposta della sonda  | torno da te
  il log finisce su un segnale "> S0 rd swinit" o             | NON PASSA: quel registro non        | torno da te
   "> S1 rd <nome>" e niente desktop dopo 3 minuti            |  risponde (il segnale dice quale)   |
  "[SMP] FATAL core 0", niente desktop                        | NON PASSA: un'eccezione (far=)      | torno da te
  FAIL S1 "bridge reset"                                      | NON PASSA: il reset non si e'       | torno da te
                                                              |  rilasciato; niente altro toccato   |
  INVALID (nessuna riga start; due banner; banner sbagliato;  | NON E' UNA LETTURA                  | si ripete UNA volta
   il log finisce su un segnale ma tu hai visto il desktop;   |                                     |  lo stesso avvio
   log a meta'; log illeggibile)                              |                                     |
"torno da te" vuol dire: registro la lettura e ti propongo cosa fare; la seduta non si ripete da sola.

COSA DIRANNO LE RIGHE NUOVE
- [USBP] rc pre swinit=... .... lo stato del reset come lo lascia il firmware dopo un avvio da scheda SD (in S1:
                                 0x00000003, reset e PERST# attivi).
- [USBP] rc reset ... isr_a ... il reset rilasciato; hdbg=none = non si e' rilasciato (ERRORE S1 "bridge reset").
- [USBP] > S1 rd <nome> ....... il segnale prima di ogni lettura dopo il rilascio: se il log finisce li', quel registro.
- [USBP] rc released ... ...... i registri letti dopo il rilascio (informazione); t_us dice quanto sono durate le letture.
- isr_a su board, rc pre, rc reset, rc released, rc cfg: se compare 1, un errore asincrono era gia' in attesa a quel
                                 punto (nato prima, non per forza nel tratto appena precedente).
- [USBP] notify ... cmd ....... il registro Command del VL805 dopo il messaggio: in S1 il firmware ha acceso due bit
                                 (0x00100146): uno fa si' che il controller risponda agli accessi alla sua zona di
                                 memoria (la BAR), l'altro (bus master) gli permette di leggere e scrivere da solo la
                                 RAM. Il programma lo segnala (E2), non e' un errore.
- [USBP] xhci ... cmd0= ....... (D-B1 a) la scrittura che spegne quei due bit prima di misurare la BAR.
- [USBP] bridge ... diff ...... ora confronta solo la meta' Command: in S1 la riga diceva diff=cmd per un bit di stato che
                                 non si scrive (bit 4 dello Status), non per un errore.
- [USBP] ports post ........... attesa: porta 1 collegata (l'hub interno) ma non ancora abilitata (PLS 7) e velocita' non
                                 ancora nota: la velocita' si legge solo dopo un reset della porta, che la sonda non fa.
- [USBP] disable .............. (D-B1 a) ora anche dopo ogni errore dal messaggio alla VideoCore in poi (S7), non solo
                                 dal passo S8.

COSA QUESTO AVVIO NON PUO' DIRE: se le letture fatte col reset attivo erano davvero la causa del minuto e dell'errore
asincrono di S1. La sonda corretta quelle letture non le fa piu'; se il minuto e l'errore spariscono, e' coerente con la
causa, non una prova.

L'IMMAGINE (Gate 3 sul correttivo, 2026-11-23; l'unica aggiunta a questa parte, come detto sopra):
kernel8-r0567-s1b-usbprobe.img, 986.816 byte, sha256 fb4d227e69185d7d41ea38828fac17257ac253f43131eb2819ecfec031e99520,
costruita dal commit 1b35b5ad (due volte, uguale byte per byte), in /home/francesco/aminds-build/r0567-images/
kernel8-r0567-s1b-usbprobe/ col suo config.txt (sha256 560a796e...) e il suo SHA256SUMS. Il foglio della seduta con questi
dati: docs/gate3/run_sheet_s1b.txt.

Per tutto il resto (prima di accendere, i costi accettati, il significato delle altre righe) vale il foglio di S1 qui
sotto, salvo le righe annotate "(S1b: ...)".


PARTE S1 - IL FOGLIO DELLA SEDUTA S1 (revisione 4), TENUTO COME RECORD DI S1
============================================================================

Data: 2026-11-23, revisione 4 (dopo il terzo Gate 2 cieco: C-19 e C-20 entrano qui; la revisione 3 aveva preso B-3,
B-4, C-8, C-11 del secondo, la revisione 2 C-1, C-3 e C-6 del primo). Piano
finale del Gate 1: sostituisce la proposta del Gate 0 (docs/gate0/sitting_plan.md), di cui
tiene l'impianto. NON E' ANCORA DA AVVIARE: l'immagine si costruisce al Gate 3, dopo la tua ratifica dell'ADR-0089
(dopo il Gate 2 cieco) (R0566 e' gia' unito a main, 09a66ad7). Al Gate 3 questo foglio riceve solo lo sha256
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

L'IMMAGINE (Gate 3, 2026-11-23; l'unica aggiunta a questo foglio, come detto sopra): kernel8-r0567-s1-usbprobe.img, 984.488 byte,
sha256 175b3acc4928c525434ad94f30cc52cd809f3db80e5460415e69ff165bb79ec4, costruita dal commit 0e509714 (due volte, uguale byte per
byte), in /home/francesco/aminds-build/r0567-images/kernel8-r0567-s1-usbprobe/ col suo config.txt (sha256 b4bdf994...) e il suo
SHA256SUMS. Il foglio della seduta con questi dati: docs/gate3/run_sheet.txt.

PRIMA DI ACCENDERE
- Nelle quattro prese USB-A del Pi NON deve esserci niente (niente chiavette, niente hub). Tastiera, mouse e joystick
  restano sul Pico come oggi; il Pico resta alimentato dal pin 5 V del Pi come oggi: la sonda non tocca quel pin.
- Il Pico non si tocca e non si riprogramma.
- La cattura della UART come al solito, salvata col nome r0567_s1_usbprobe.log.
- CONSIGLIATO: metti nel drive una COPIA del file ADF di Workbench 1.3, non l'originale (Gate 2 C-1). La sonda e'
  scritta perche' il controller USB non scriva mai fuori dalla sua memoria, e lo ferma e lo spegne a ogni errore; ma
  il controller puo' scrivere in tutta la RAM, e se una delle ipotesi fosse sbagliata in un modo che il PC non puo'
  provare, una copia mette al sicuro il disco vero. Costo: nessuno.

RIENTRO: la cartella kernel8-r0565-shipped (l'immagine consegnata oggi, col suo config.txt). R0566 e R0567 non
cambiano nessuna immagine di serie. (S1b: il rientro e' kernel8-r0569-shipped, vedi la parte S1b.)

ESITO DELLA SEDUTA, DECISO PRIMA (read_s1.py riceve anche le tue due risposte: desktop si/no, puntatore si/no)
- "S1 VERDICT PASS" vuol dire: il collegamento PCIe e' su, il VL805 risponde, la configurazione del VL805 ha dato il
  segno previsto (w50; un'ipotesi e una nostra regola: non e' la prova che il firmware sia stato caricato, Gate 2 C-19),
  il controller USB e' vivo, il primo comando (No Op) e il secondo (Enable Slot) hanno
  fatto il giro completo con "Success", la memoria data al controller e' stata riletta uguale, alla fine il controller
  e' stato fermato e spento, nessun errore asincrono, nessun FATAL, nessun "WARNING flip-mbox", la macchina e' partita
  dopo la sonda, e tu hai visto desktop e puntatore.

  quello che stampa read_s1.py + quello che vedi tu              | che cosa e'                  | dopo
  ---------------------------------------------------------------+------------------------------+---------------------------
  PASS, desktop si, puntatore si                                 | PASSA                        | la release va avanti
  PASS ma desktop no o puntatore no                              | NON PASSA (la sonda ha       | release correttiva
                                                                 |  disturbato la macchina)     |
  RESULT PASS nel log, ma read_s1.py trova FAIL in una sua regola| NON PASSA: VERDICT FAIL con  | release correttiva
   (B1-B4: FATAL, WARNING flip-mbox, la macchina non e' partita, |  il nome della regola        |
   il banner; LD: il controller non spento; L16, L18: lo stato   |                              |
   del controller; L20, L21: slot o indirizzo sbagliati)         |                              |
  FAIL step=S<n> (il log arriva a "[USBP] end"), qualunque cosa  | NON PASSA: e' la risposta    | release correttiva
   tu veda                                                       |  della sonda al passo n      |
  il log finisce su un segnale "> S<n> ..." e niente desktop     | NON PASSA: la scheda si e'   | release correttiva
                                                                 |  bloccata a quell'accesso    |
  "[SMP] FATAL core 0", niente desktop                           | NON PASSA: un'eccezione,     | release correttiva
                                                                 |  far= dice l'indirizzo       |
  FAIL S7 "no firmware evidence"                                 | NON PASSA: costo accettato   | release correttiva
                                                                 |  prima (vedi sotto)          |
  PASS con pre=1 (w50 mostrava gia' un firmware prima del       | PASSA, con la segnalazione   | la release va avanti; il
   messaggio)                                                    |  "evidence pre-existing"     |  fatto e' un'informazione
  PASS con isr_a=1 gia' sulla riga [USBP] start                  | PASSA, ma il criterio degli  | la release va avanti; il
                                                                 |  errori asincroni non si puo'|  fatto e' un'informazione
                                                                 |  leggere in questo avvio     |
  INVALID: nessuna riga [USBP] start; due righe "=== Aminds      | NON E' UNA LETTURA (il log o | si RIPETE UNA VOLTA lo
   IMAGE" (la scheda si e' riavviata); manca " usb-probe=on"     |  l'immagine sono sbagliati)  |  stesso avvio; se e' di
   (l'immagine sbagliata); il log finisce su un segnale ma tu    |                              |  nuovo INVALID mi fermo e
   hai visto il desktop (il log ha perso righe); il log finisce  |                              |  ti scrivo
   a meta' senza segnale e senza FATAL; il log e' illeggibile    |                              |
   (read_s1.py esce con codice 2: righe [USBP] fuori ordine o    |                              |
   rovinate)                                                     |                              |

- Per ogni avvio VALIDO (tutte le righe tranne l'ultima) NON SI RIPETE NIENTE: il log da solo dice dove si e' fermata
  la sonda, e ti propongo io una release correttiva con la sua seduta (Roadmap v2.3, "Contingency").
- COSTI ACCETTATI PRIMA (Gate 2 C-3, C-8, B-4). Per non leggere un controller senza un segno del suo firmware, la
  sonda lo legge SOLO se la parola w50 della configurazione del VL805 cambia col messaggio o mostra una versione del
  firmware. Che w50 sia la versione del firmware lo dice una fonte (un'ipotesi); che cambi quando il firmware si carica
  non lo dice nessuna fonte: e' una nostra regola, che questa seduta controlla. Se il segno manca, la sonda manda la
  seconda forma del messaggio (B); se manca ancora, si ferma con FAIL S7 "no firmware evidence" senza toccare il
  controller, e Workbench parte come sempre. Tre conseguenze, accettate: (1) la forma B puo' essere mandata anche
  quando la A bastava (le fonti non dicono cosa fa un secondo messaggio; se la VideoCore non rispondesse, il log
  finirebbe sul segnale "> S7 notify B", e sarebbe una lettura valida); (2) se su questa scheda w50 non da' il segno,
  la seduta finisce a S7 senza aver letto il controller: costa una release correttiva e la sua seduta; e da questo
  avvio non si sapra' se il firmware non si e' caricato o se w50 non si muove col caricamento (il programma scrive
  "H8/H9b NOT SEPARABLE": non smentisce la nostra regola, Gate 2 C-20); (3) se
  w50 mostra gia' una versione PRIMA del messaggio (pre=1), la sonda legge il controller senza la prova che il firmware
  sia stato caricato adesso: se la scheda si bloccasse li', il log finirebbe sul segnale "> S8 xhci alive" (lettura
  valida, release correttiva).
- Le ipotesi (i valori attesi dalle fonti Linux, U-Boot e Circle) NON decidono l'esito: ognuna esce CONFERMATA,
  SMENTITA o NON RAGGIUNTA, ed e' un'informazione per il progetto di P3.

COSA VUOL DIRE OGNI RIGA (decisa prima; specs/usb_probe.md sezione 7; "OK" = passa, "ERRORE" = la sonda si ferma
li', "IPOTESI" = confermata o smentita, mai un errore)
- [USBP] start .............. l'immagine giusta e' partita; dice dove sta la memoria del controller.
- [USBP] board .............. la revisione della scheda: attesa 4B, 1 GB, revisione 1.5 (IPOTESI; nota: la tabella
                               ufficiale non elenca il codice di una 4B da 1 GB rev 1.5, lo si legge campo per campo).
- [USBP] rc pre ............. lo stato del PCIe come lo lascia il firmware, solo letto.
                               Se il log finisce sul segnale "> S0 rc read": il blocco PCIe non risponde (ERRORE).
                               (S1b: ora solo il registro del reset, swinit; gli altri dopo il rilascio, "rc released".)
- [USBP] rc reset / rc cfg .. ogni registro riletto uguale a come e' stato scritto (diff=none) = IPOTESI confermata;
                               un nome in diff = quel fatto delle fonti SMENTITO. mode=ep = ERRORE.
- [USBP] link up=1 .......... il collegamento PCIe col VL805 e' su = OK (atteso entro 200 ms; piu' tardi e'
                               un'informazione). up=0 = ERRORE.
- [USBP] ssc / bridge ....... velocita' del collegamento e il ponte PCIe: informazioni e riletture.
                               (S1b: in "bridge" il confronto di cmd e' solo la meta' Command.)
- [USBP] vl805 pre .......... il VL805 risponde = OK; atteso id=0x34831106 (IPOTESI). id=0xffffffff = ERRORE.
                               pre=1 = w50 mostra gia' una versione del firmware prima del messaggio (segnalato).
- [USBP] notify form=A ...... il messaggio alla VideoCore che carica il firmware del VL805.
                               recognised=1 = la VideoCore l'ha riconosciuto. link= dice se il collegamento PCIe e'
                               rimasto su durante il messaggio (bounced = e' caduto ed e' tornato: un'informazione;
                               down = ERRORE, e allora id, cmd, w50, evidence valgono "none": non si e' letto
                               niente). w50 e evidence= dicono se c'e' il segno previsto del firmware
                               (un'ipotesi e una nostra regola; il segno non e' la prova del caricamento: la nostra
                               regola e' CONFERMATA solo se w50 cambia e poi il controller vive; un w50 tutto a 1
                               non e' mai un segno). (S1b: cmd qui e' il Command del VL805 dopo il messaggio; in S1
                               0x00100146, memoria e bus master accesi dal firmware: segnalato E2, non un errore.)
- [USBP] rc post ............ i registri del PCIe riletti dopo il messaggio: diff=none = la VideoCore non li ha toccati.
- [USBP] notify form=B ...... compare SOLO se la forma A non e' stata riconosciuta o non ha lasciato traccia del
                               firmware. Se non compare: "basta A". Se compare e il controller vive: "B mandata", che
                               non dimostra che servisse.
- [USBP] xhci ... alive=1 ... il controller USB e' vivo = OK. Atteso hciver=0x0100 (IPOTESI).
                               "controller silent" = ERRORE.
- [USBP] caps / op / xcap ... come e' fatto il controller: attese 5 porte, la porta 1 USB 2 con l'hub interno
                               (ihi=1), le porte 2-5 USB 3 (IPOTESI).
- [USBP] hcrst / mem / run .. reset del controller, memoria preparata e riletta (mem readback diff=none), controller
                               avviato = OK. "mem readback" con differenze = ERRORE, e il controller non riceve niente.
- [USBP] ev type=34 ......... (zero o piu') una porta che segnala un collegamento: attesa la 1 (IPOTESI).
- [USBP] noop code=1 ........ PRIMO GIRO COMPLETO: il controller ha letto il nostro comando e scritto la risposta
                               nella nostra memoria = OK (e' il punto dove U-Boot si bloccava nel 2020).
                               Timeout o altro codice = ERRORE.
- [USBP] enslot code=1 ...... il controller ha dato uno "slot" = OK. Altro codice = ERRORE.
- [USBP] ports post ......... attesa: porta 1 collegata ad alta velocita' (l'hub interno), 2-5 vuote (IPOTESI).
                               (S1b: attesa corretta, porta 1 collegata ma non abilitata, PLS 7, velocita' non
                               giudicata; vedi la parte S1b.)
- [USBP] stop ............... il controller si ferma (se non si ferma e' un'informazione, non un errore).
- [USBP] disable ............ il controller viene spento (niente piu' accessi alla RAM): dopo ogni errore dal passo S8
                               in poi, e sempre alla fine. (S1b: dal messaggio alla VideoCore in poi, D-B1 a.) rs=skipped = la sonda non ha potuto fermarlo dai suoi
                               registri perche' le regole del controller lo vietano in quel momento o non risponde;
                               l'accesso alla RAM gli e' tolto comunque (cmd=...).
- [USBP] RESULT PASS ........ la sonda e' riuscita. RESULT FAIL step=S<n> = si e' fermata al passo n.
- isr_a=1 su una riga ....... un errore asincrono del bus: RESULT FAIL anche se il resto passa. Eccezione: se isr_a=1
                               e' gia' sulla riga [USBP] start, l'errore c'era prima della sonda, e in questo avvio
                               il criterio non si puo' leggere (isr_base=1 sulla riga RESULT).
- [SMP] FATAL core 0 ........ un accesso ha fatto un'eccezione: la scheda si ferma, niente Workbench; far= dice
                               quale indirizzo.
- "WARNING flip-mbox" ....... non deve comparire: vorrebbe dire che la sonda ha disturbato il passaggio del mailbox
                               al core 2.
