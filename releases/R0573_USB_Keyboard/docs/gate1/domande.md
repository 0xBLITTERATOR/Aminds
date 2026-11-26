R0573 - DOMANDE PER FRANCESCO (Gate 1, 2026-11-26)
==================================================

BOZZA: prima di arrivare a te passano dal controllo delle domande (la tua regola del 2026-11-25: una domanda con cifre o premesse la ricontrolla un agente nuovo). Le tue risposte D1 ("a: solo tastiera") e
D2 ("a: rinvio a P6") del Gate 0 sono la base e non si riaprono. Qui solo quello che e' tuo e che il Gate 1 ha trovato. Tutto il resto (la dimensione dell'anello, SET_IDLE, i due emendamenti, le regole
del core 3) e' scritto come PROPOSTO nei testi e lo ratifichi con loro, prima di qualunque codice.

D3. L'Oracolo di scheda (l'immagine "hash") con la tastiera USB: in R0573 o a P6?
    Che cosa ha trovato il Gate 1: l'Oracolo con testo digitato (Workbench 1.3) gira sull'immagine "hash di scheda", e quella immagine si costruisce SENZA il core "flip" (ADR-0084 D15.3; il file
    src/hal/rpi4/CMakeLists.txt, rifiuto alla riga 733: "the hash image is built with the flip core off"). L'host USB invece PRETENDE il core "flip" (il rifiuto R0568-2, ADR-0090 D2.2). Quindi togliere
    solo il rifiuto R0568-4 (host USB con immagine hash), come pensava il Gate 0, non costruisce niente: servirebbero DUE testi ratificati cambiati (ADR-0090 D2.2 e ADR-0084 D15.3) e una configurazione
    che oggi non esiste (hash + core + core 3 con il lavoro USB, senza il core "flip").
    (a) rinvio a P6: in R0573 l'Oracolo con testo digitato si prova SUL PC (gli stessi frame dal filo virtuale e dalla UART danno gli stessi eventi, gli stessi contatori e lo stesso record [BI]; il record
        e' indipendente dal trasporto, ADR-0070); sulla scheda lo legge P6, sull'immagine che consegna, dove la configurazione va comunque disegnata (Recommended);
    (b) subito in R0573: si emendano ADR-0090 D2.2 e ADR-0084 D15.3 e si disegna la nuova configurazione; la seduta ha un avvio in piu' (l'immagine hash con la tastiera) e l'Oracolo di scheda con USB
        si legge adesso.
    Raccomandazione: (a). Una sola variabile per volta nella lettura della tastiera (la regola L e' il suo rischio), nessun testo ratificato di ADR-0084 si tocca, e P6 deve comunque avere un'immagine
    hash con USB per la sua accettazione. Il prezzo di (a): nessuna lettura di scheda dell'Oracolo con la tastiera USB fino a P6 (l'ipotesi HK10 resta non raggiunta in R0573).

D4. Quale dischetto per provare il testo digitato e il Caps Lock?
    Nell'immagine di R0573 la tastiera arriva all'Amiga dal Pi, ma il mouse e il joystick NO: sono P5 (anche se li attacchi al Pi, i loro rapporti si contano e si scartano), e la strada del Pico
    (la UART) in quest'immagine non si legge.
    Quindi nella seduta non c'e' il mouse. "La tastiera scrive" e "il Caps Lock del guest concorda con la spia" si vedono solo dove compare del testo, cioe' in una Shell (finestra di comandi) o in un
    programma che accetta testo; per aprirla serve un dischetto che parte direttamente su una Shell senza bisogno del mouse. Quale dei tuoi dischetti lo fa lo sai tu.
    (a) indichi tu un dischetto del tuo catalogo (/aminds/disks) che parte su una Shell (CLI) senza mouse; il foglio della seduta ne usa il nome; si digita un po' di testo e si preme Caps Lock due volte
        (Recommended);
    (b) nessun dischetto con la Shell: nella seduta si provano solo i tasti che arrivano a un titolo (Invio su Altered Beast Disk 1, Ctrl-Amiga-Amiga, come nelle sedute di prima) e F12 con lo scambio;
        il testo digitato e il "guest concorda" del Caps Lock restano a P5/P6, che hanno il mouse (la spia del Caps Lock si guarda lo stesso).
    Raccomandazione: (a), se ne hai uno: e' la sola riga dell'accettazione della tastiera (Roadmap, S3: "the keyboard types, Caps Lock locks and its LED follows") che altrimenti non si legge in R0573.
    Il prezzo di (b): la riga resta a P6, a un costo piu' alto (se fallisse li' la causa sarebbe mescolata con il resto dell'accettazione).


---

(D3 e D4 qui sopra sono le bozze: le forme corrette dal controllo e le tue risposte sono in `risposte.md`.)

D5 (BOZZA, 2026-11-26: non e' ancora passata dal controllo delle domande; ci deve passare prima di arrivare a te)
-------------------------------------------------------------------------------------------------------------------

D5. La tua tastiera USB e' ISO o ANSI?
    Il fatto: la tabella che traduce i tasti USB nei codici Amiga ha due forme. Oggi il firmware del Pico usa quella ISO (firmware/rp2040/src/main.c:74, "#define KBD_FORM_FACTOR AM_KEYMAP_ISO";
    il commento alle righe 70-73 dice di passare a AM_KEYMAP_ANSI "if the attached USB keyboard is ANSI"). R0573 porta la stessa costante nel filo del Pi (ISO) e nessuna fonte dice quale e' la tua.
    Le due forme differiscono in due soli tasti (src/hal/usbhid/am_keymap.c:113-116 e 130-135): la forma ISO aggiunge "Non-US #" -> Amiga $2B e "Non-US \" -> Amiga $30; tutti gli altri tasti sono uguali.
    L'AHRM (node019A, "RAW Keycodes 00-3F") dice che le tastiere internazionali hanno due tasti in piu' "ritagliati" da tasti piu' grandi della versione USA: $30, ritagliato dallo Shift sinistro, e $2B,
    ritagliato dal tasto Return; la lingua dei tasti la decide l'Amiga con la sua keymap, non la tabella (nota di progetto, src/hal/usbhid/am_keymap.h:6-19).
    Conseguenza [dedotta dalle due tabelle]: la forma ISO contiene tutto quello che contiene la ANSI, piu' due voci; con la forma ANSI una tastiera ISO perde i suoi due tasti in piu'. Non c'e' nessuna
    fonte letta che dica se una tastiera ANSI puo' mandare quei due usi (la HUT 1.7 li elenca nella stessa tabella delle altre tastiere da 101/104 tasti): per questo la domanda e' tua.
    (a) ISO, come oggi (Recommended): la tabella resta quella del firmware di oggi; nessun tasto che la forma ANSI traduce si perde; nessuna differenza da quello che hai usato finora; una variabile per volta.
        Mi dici solo "ISO" o "ANSI" per il registro; se e' ISO, nella seduta provi anche i due tasti (quello vicino allo Shift sinistro e quello vicino a Invio) come informazione, mai come condizione;
    (b) ANSI: la tabella senza i due tasti; cambia rispetto al firmware di oggi (e' una differenza in piu' da leggere nella seduta).
    Raccomandazione: (a): non cambia niente rispetto a oggi e non toglie nessun tasto a nessuna delle due tastiere; la tua risposta serve a scrivere nel foglio e nel registro la forma della tastiera usata e,
    se e' ANSI, a decidere se cambiare la tabella (b) prima del Gate 3 [mia valutazione: nell'esito di R0573 la forma non entra].
