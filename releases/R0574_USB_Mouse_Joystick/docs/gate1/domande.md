[RISPOSTA DATA 2026-11-26: "a: solo Competition Pro (Recommended)", docs/gate1/risposte.md. Questo file resta com'era scritto al Gate 1, prima del controllo della domanda; la domanda come gli e' arrivata (corretta dal controllo) e' in risposte.md.]

R0574 - DOMANDE PER FRANCESCO (Gate 1, 2026-11-26)
===================================================

Solo quello che e' tuo. Tutto il resto (i nomi dei contatori, la forma delle regole del core 3, le soglie di spazio nell'anello, i limiti del lettore) e' una scelta della sessione sotto la tua "ok avvia
automaticamente e non chiedermi conferma": e' scritto come PROPOSTO nei testi (specs/usb_mouse_joystick.md, docs/adr_0090_a4_draft.txt, docs/adr_0093_a1_draft.txt) e lo ratifichi, o lo cambi, insieme ad essi,
prima di qualunque codice. Questa domanda NON e' ancora passata dal controllo di una sessione nuova (la tua regola del 2026-11-25): e' il passo del coordinatore.

Il contesto: con la tua D1 a (il Pi non chiede mai il descrittore al Competition Pro, usa quello salvato) e la tua D2 a (mouse e joystick in una release) R0574 pilota il Competition Pro. Resta una cosa che e'
tua: quali joystick pilota il Pi.

E1. Un joystick diverso dal Competition Pro: lo pilota il Pi, o solo lo registra nel log?
    Fatti (con la fonte):
    - Il Pico oggi legge il descrittore di OGNI interfaccia classe 3/0/0 e, se la lettura lo accetta (serve una croce direzionale o una coppia X/Y, e almeno due pulsanti), la guida come joystick
      (firmware/rp2040/src/main.c:338-356). La lettura non guarda a che cosa serve l'interfaccia: guarda solo i campi (src/hal/usbhid/am_hid_descriptor.h:119-122).
    - Sul Pi, oggi, un'interfaccia 3/0/0 e' contata e scartata (R0568), e la tua D1 a dice: "gli altri joystick come oggi, piu' i byte del descrittore scritti nel log".
    - Il ricevitore della tastiera (3151:4011) ha DUE interfacce 3/0/0 non-boot (la prima di 177 byte di descrittore, la seconda di 20) che all'S2b non hanno mandato nessun rapporto
      (releases/R0568_USB_Enumeration/docs/gate4/s2b_record.md). Non sappiamo cosa descrivono: nessun descrittore e' registrato (di 0738:2217 abbiamo pure solo la lunghezza, 49, e una somma).
    - Lo stato del joystick, nel Pi come nel Pico, e' UNO solo: se un'interfaccia che non e' un joystick venisse accettata, potrebbe occupare il posto del joystick vero.
    (a) solo il Competition Pro: R0574 pilota solo il Competition Pro (descrittore salvato, letto una volta dal core 0). Ogni altra interfaccia 3/0/0 e' contata, il suo descrittore va nel log (i byte, al massimo i
        primi 256), e all'Amiga non arriva niente (Recommended);
    (b) anche gli altri: il core 3 legge il descrittore di ogni interfaccia 3/0/0 e guida come joystick la prima accettata, come il Pico.
    Raccomandazione: (a). E' la modifica piu' piccola (Manifest 6.5) e rispetta "gli stessi dispositivi di oggi" nel senso della tua Q6 a (il Competition Pro con il suo descrittore salvato); evita che il
    ricevitore, le cui due interfacce non conosciamo, rubi il posto al joystick; e i descrittori nel log rendono la (b) una release successiva con i dati in mano. Il prezzo di (a): un altro joystick resta muto sul Pi
    (mentre il Pico lo guiderebbe) finche' una release non lo prevede. Il prezzo di (b): il Gate 2 si rifa' per le clausole toccate, piu' codice sul core 3 (la lettura del descrittore entra nell'insieme delle regole
    K), un test in piu', e il rischio del ricevitore.
