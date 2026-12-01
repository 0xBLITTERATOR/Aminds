R0574 - PIANO DELLA SEDUTA S3b (il mouse e il joystick USB fino all'Amiga) - BOZZA del Gate 1, rifatta dopo il Gate 2 cieco, tentativi 1 e 2 (2026-11-26)
============================================================================================================

BOZZA, NON DA AVVIARE. Le immagini si costruiscono al Gate 3, dopo la tua ratifica dei testi (dopo il Gate 2 cieco) e dopo che R0573 e' congelata e unita a main; il Gate 3 scrive il foglio di esecuzione con i
nomi e gli sha256 definitivi. Tutti i passi sulla scheda sono tuoi: io non collego, non carico e non avvio niente. Modello: Sonnet 5.5.
Scritta con le tue risposte D1 a ("mai la richiesta": il Pi non chiede mai il descrittore al Competition Pro, nemmeno al primo avvio) e D2 a (mouse e joystick insieme, una seduta). E1 e' risposta: "a: solo Competition Pro (Recommended)" (docs/gate1/risposte.md): gli altri joystick non sono pilotati da questa release (il log ne stampa i byte; li usa una release successiva, prima della fine della milestone: R-USB-OTHERPAD).

UNA VISITA, DUE AVVII (la tua regola: "dobbiamo ridurre al minimo e all'essenziale i run sulla board"). Il PC decide prima, senza la scheda (specs/usb_mouse_joystick.md, sezioni 13 e 16): la lettura del
descrittore di 123 byte e le parole d'interruttore del joystick su rapporti scritti a mano; il convertitore del mouse; la cella con la tabella del joystick; le richieste al mouse (SET_PROTOCOL) con le loro
risposte, i STALL e i silenzi; il filo contro la strada UART su flussi registrati (stessi eventi, stesso ordine, stessi contatori); il campione ogni 8 ms e la ripetizione ogni secondo; l'anello pieno; lo stacco
con un tasto o una direzione premuti; il core 3 che muore; le tre famiglie insieme; il dump del descrittore; le regole del core 3 sul file dell'immagine; le immagini spente identiche byte per byte; il lettore su
ogni guasto previsto. Alla scheda restano solo: i dispositivi veri (il tuo mouse dietro l'hub del VL805, il Competition Pro a freddo), il puntatore e il joystick che la macchina vede davvero, la regola L, il costo
del drenaggio sul core 0.

PRIMA DI ACCENDERE, per entrambi gli avvii: la presa del Pi come all'S2b (in alto blu = porta 1: il mouse Logitech con il filo; in alto nera = porta 3: il ricevitore della tastiera; in basso nera = porta 4: il
Competition Pro). IL COMPETITION PRO VA COLLEGATO PRIMA DI DARE CORRENTE (il Pi spento, poi collega, poi accendi): e' la prova a freddo della tua D1 a. Il Pico collegato e alimentato come oggi, senza niente attaccato.

  avvio | kernel                                   | nome log            | esito da verificare
  ------+------------------------------------------+---------------------+--------------------------------------------------------------------------------
   1    | kernel8-r0574-s3b-f/                     | r0574_s3b_f.log     | Nel drive una COPIA di Spooky Town; sulla scheda, in /aminds/disks, il Workbench 1.3 e il gioco del joystick
        | (l'immagine di serie senza DF1-DF3 +     |                     | (Shinobi, come R0565; se non ce l'hai dimmi quale). Accendi con i tre dispositivi collegati.
        | host USB + tastiera USB + mouse e        |                     | a. Lascia girare la demo (Spooky Town) per una trentina di secondi senza toccare niente: la demo deve
        | joystick USB; la cartella ha il suo      |                     |    andare come sempre.
        | config.txt con kernel= e il suo          |                     | b. Premi F12, scegli il Workbench 1.3 con Su/Giu' e Invio, poi Ctrl + Amiga sinistro + Amiga destro:
        | SHA256SUMS; sha256 dell'immagine:        |                     |    la macchina riparte dal Workbench.
        | <al Gate 3>)                             |                     | c. Muovi il mouse nelle quattro direzioni: il puntatore deve seguire la mano. Lascia il mouse: il puntatore
        |                                          |                     |    deve fermarsi. Con il tasto sinistro seleziona un'icona; con il destro, tenuto premuto, la barra dei
        |                                          |                     |    menu compare. Dimmi se il puntatore e' troppo veloce, giusto o troppo lento (e' solo informazione).
        |                                          |                     | d. F12, scegli il gioco del joystick, Ctrl + Amiga sinistro + Amiga destro: il joystick deve muovere e
        |                                          |                     |    sparare come con il Pico.
        |                                          |                     | e. Stacca il joystick e ricollegalo in un'ALTRA presa (in basso blu): gioca ancora un momento. Poi stacca il
        |                                          |                     |    joystick con una direzione premuta: la direzione non deve restare.
        |                                          |                     | f. Torna al Workbench (F12, Workbench, Ctrl-Amiga-Amiga); tieni premuto un tasto del mouse e STACCA il mouse;
        |                                          |                     |    ricollegalo: nessun tasto deve restare premuto, il puntatore deve tornare a funzionare.
        |                                          |                     | Spegni. Mi dici (si/no): 1 "il joystick era collegato prima di accendere"; 2 "il puntatore segue la mano in
        |                                          |                     | tutte e quattro le direzioni"; 3 "il tasto sinistro seleziona un'icona"; 4 "il tasto destro apre la barra
        |                                          |                     | dei menu"; 5 "il puntatore si ferma quando lascio il mouse"; 6 "il joystick muove e spara nel gioco";
        |                                          |                     | 7 "staccando il joystick non resta nessuna direzione"; 8 "staccando il mouse con un tasto premuto non resta
        |                                          |                     | niente premuto"; 9 "demo come sempre"; 10 "il gioco del joystick e' partito" (se no: non e' un difetto del
        |                                          |                     | joystick); 11 "ho mosso il mouse come chiesto"; 12 "ho mosso il joystick come chiesto" (se no a una delle due: l'avvio e' INVALID, non un difetto). Informazione, mai una condizione: velocita' del puntatore (troppo veloce / giusta / troppo lenta).
   2    | kernel8-r0574-s3b-p/                     | r0574_s3b_p.log     | Come l'avvio 1 nelle prese, ma l'immagine ha in piu' la sonda del core 0 (misura il costo del drenaggio con il
        | (la stessa con AMINDS_CORE0_PROBE;       |                     | campione del mouse che scorre). Solo la parte a. (Spooky Town, una trentina di secondi) poi lasci andare la demo
        | cartella e sha256 come sopra)            |                     | fino in fondo e spegni. Niente menu, niente gioco. Non guardi niente: il lettore legge la riga "drain" della
        |                                          |                     | sonda. Su questa immagine la regola L non si legge mai (R-DM-PROBE-L).

NON C'E' UN TERZO AVVIO. Rientro: kernel8-r0569-shipped (e kernel8-r0565-shipped). Se la seduta S3a di R0573 (la tastiera) non e' ancora stata fatta quando le immagini di tutte e due sono pronte, possono stare in
una sola visita (la scelta e' tua, al Gate 4): le immagini sono diverse (quella di S3a non ha il mouse ne' il joystick).

IL DISCHETTO E IL GIOCO: il Workbench 1.3 della tua scheda (il mouse funziona, l'immagine lo legge: non serve la copia con la Shell di R0573) e il gioco del joystick, letti dove stanno, in /aminds/disks: niente
copiato nel repository, nessun byte di ADF in nessuna evidenza. L'ordine conta come in R0573: il menu F12 inserisce solo il dischetto, la macchina riparte da quello solo con Ctrl-Amiga-Amiga; il lettore controlla
nel log la riga dello scambio e il RESET che la segue (se manca, l'avvio e' INVALID, non un difetto).

LA REGOLA L (il rischio). Il mouse e il joystick aggiungono traffico sullo stesso anello della tastiera (il campione ogni 8 ms: 125 frame al secondo mentre il mouse e' collegato) ma NESSUN codice per linea sul
core 0. La provo sul PC prima della seduta (controllo di struttura, --verify e confronto stretto contro l'immagine di base) e scrivo qui il risultato al Gate 3:
  controllo di struttura sull'immagine di R0574: <SAME | DIFFERS, al Gate 3>
Qualunque cosa legga, la regola L dell'avvio 1 e' un CRITERIO: lead_min_us >= -5.000 us in ogni finestra dall'inizio fino alla riga "[R0564] menu opened" (Spooky Town da sola, con i tre dispositivi
collegati), "throttled" a 0. Le finestre dopo l'apertura del menu sono solo informazione.

LA PROVA A FREDDO (la tua D1 a: "il primo avvio a freddo si prova nella seduta"). L'avvio 1 parte con il Competition Pro gia' collegato: il Pi non gli chiede mai il descrittore, quindi il log deve mostrare per
lui "rd=named" al primo enumerare e nessun dispositivo con vid 0x0738 in tutto l'avvio. Se invece il dispositivo cambia lo stesso identita' (non sappiamo PERCHE' lo faccia: l'unica cosa che sappiamo e' che con la
richiesta cambiava 4 volte su 4), il log stampa il suo descrittore (il joystick resta muto finche' non lo riattacchi) e l'ipotesi HP2 risulta SMENTITA: e' una scoperta, non un tuo errore, MA L'AVVIO NON PASSA (il joystick
morto al primo enumerare di ogni avvio e' proprio il caso che la regola doveva evitare, ed e' peggio del Pico di oggi: ADR-0090 A4.1 punto 6 (d); la tua N4 a chiede il joystick). Anche se ricollegandolo poi funziona, la
risposta di questa seduta e' proprio quella, e la release successiva decide. CHE IL JOYSTICK ERA COLLEGATO PRIMA DI ACCENDERE lo controlla anche il log, non solo la tua risposta 1: il suo primo enumerare deve cadere nella
raffica iniziale di tutti i dispositivi (entro 2 secondi dal record dell'hub stesso, la riga "hub t=..." dell'hub a cui e' attaccato; nella seduta S2b i collegamenti arrivarono 108-110 ms dopo quel record); se cade dopo, e' un collegamento a caldo e l'avvio e' INVALID per questa prova.

ESITO DELLA SEDUTA, DECIDO PRIMA (read_s3b.py riceve anche le tue risposte)
  quello che stampa read_s3b.py + quello che dici tu                    | che cosa e'                         | dopo
  ----------------------------------------------------------------------+-------------------------------------+------------------------------------
  avvio 1 PASS (risposte 1-12 si'; la velocita' e' informazione) e avvio 2 valido | PASSA                       | la release va avanti (P6)
  avvio 1 FAIL in una regola (mouse non montato, nessun rapporto, SET_PROTOCOL rifiutato dal mouse che muovi, rapporti troppo corti, una identita' dei contatori violata, la regola "rd=named" non scattata, una perdita di frame o un salto di SEQ, la regola L) | NON PASSA: FAIL con il nome della regola | release correttiva
  il joystick cambia identita' LO STESSO dopo "rd=named" (HP2 smentita: un dispositivo 0738 nel log), anche se ricollegandolo funziona | NON PASSA (FAIL: HP2) | la release successiva decide (la regola nominata non basta)
  avvio INVALID (nessuna riga di avvio, due banner, banner o sha sbagliati, cattura in ritardo, joystick non collegato prima (la tua risposta o il log), non hai mosso il mouse o il joystick come chiesto (risposte 11 e 12), dischetto sbagliato, nessun reset dopo lo scambio) | NON e' una lettura | si ripete UNA volta; la seconda volta mi fermo e te lo dico
  una tua risposta no, a mouse e joystick sani nel log | decide la tua risposta: FAIL per le 2-8, INVALID per la 10 | come sopra
  Il PC sa gia' tutto cio' che si puo' dire dal log; la tua risposta serve per quello che il log non puo' dire: la DIREZIONE del puntatore (se un asse fosse invertito il log non se ne accorgerebbe), quale tasto e'
  quale, se il gioco legge il joystick come lo leggeva con il Pico.
  Dichiarati in anticipo NON SEPARABILI dal log (solo le tue risposte li decidono): asse o tasto invertito o scambiato (FP5, FP6), deriva del puntatore dopo una raffica (FP9), direzione ruotata del joystick (FP18),
  dispositivo nella presa sbagliata o ricevitore addormentato (FP28), gioco che legge il joystick a modo suo (FP29). Tutti gli altri guasti previsti (FP1-FP4, FP7, FP8, FP10-FP17, FP19-FP27, FP30-FP34 in
  specs/usb_mouse_joystick.md sezione 16) li provoco sul PC e mostro distinguibili PRIMA di consegnarti un'immagine.
