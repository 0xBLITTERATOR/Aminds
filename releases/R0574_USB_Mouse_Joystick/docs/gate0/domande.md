R0574 - DOMANDE PER FRANCESCO (Gate 0, 2026-11-26)
==================================================

Solo quello che e' tuo. Tutto il resto (i nomi dei contatori, la forma del codice sul core 3, quale gioco per il joystick,
la dimensione dei blocchi, le regole del controllo ELF) e' una scelta della sessione sotto la tua "ok avvia automaticamente e non
chiedermi conferma": e' scritto come PROPOSTO nei testi e lo ratifichi (o lo cambi) insieme ad essi, prima di qualunque codice.

R0574 e' P5 di "Native USB Input": il mouse e il joystick sulle prese USB del Pi arrivano fino all'Amiga, come oggi dall'RP2040.

D1. Il Competition Pro ha due identita' (0079:181C e 0738:2217): come lo trattiamo?
    Fatti (S2b): se all'accensione gli si chiede il descrittore dei rapporti, esce dal bus e torna come 0738:2217 (descrittore di 49 byte,
    che non abbiamo: la registrazione ne ha solo la lunghezza); se non glielo si chiede resta 0079:181C (355 secondi senza cambi) ed e' quello
    che l'RP2040 usa oggi (il descrittore di 123 byte e' gia' nel progetto, R0472). Oggi il Pi lo chiede sempre al primo avvio e lo perde.
    (a) il Pi non lo chiede mai a quel dispositivo (anche al primo avvio): resta 0079:181C e si usa il descrittore salvato, come l'RP2040.
        Serve un tuo si' perche' cambia una regola ratificata di R0568 (la "caduta tardiva", ADR-0090 A2.1 regola 2) aggiungendo un dispositivo
        nominato; il Pi salva anche i descrittori degli altri joystick e ne scrive i byte nel log, cosi' un'eventuale 0738:2217 si legge (Recommended);
    (b) la regola resta com'e': il dispositivo cade al primo avvio e torna 0738:2217; per sapere cosa legge l'Amiga serve prima una seduta
        diagnostica che stampi il suo descrittore, poi un'altra con la mappatura: una seduta in piu', joystick morto al primo avvio fino allo scollegamento.
    Raccomandazione: (a). E' la stessa strada gia' ratificata per l'RP2040 (C-PAD3, 2026-10-03), e' provata (355 s stabili all'S2b, giochi interi
    su RP2040) e rispetta "gli stessi dispositivi di oggi" (Q6 a). Il prezzo di (a): un dispositivo nominato in una regola; se esiste un altro
    esemplare in modalita' 0738:2217 gia' all'accensione, il suo descrittore finisce nel log e il joystick risulta "non supportato" (visibile) fino
    a una release successiva.

D2. Mouse e joystick insieme in R0574, o due release?
    La tua D1 di P4 ha lasciato "mouse e joystick" a P5, una release a parte, con una sola seduta (S3b).
    (a) una release, R0574, mouse e joystick insieme, una seduta con due avvii (Recommended);
    (b) due release: R0574 il mouse (dispositivo "boot", semplice), R0575 il joystick; ognuna con la sua seduta.
    Raccomandazione: (a). Con D1 (a) la questione aperta del joystick e' risolta dal progetto, quindi non puo' fermare il mouse (il motivo
    della tua D1 a di P4), e i due condividono tutto il codice nuovo (il filo, le regole del core 3, il controllo, i testi). Il prezzo di (a):
    se il joystick fallisce alla seduta, anche il mouse aspetta la release correttiva; (b) costa un'altra release e un'altra seduta.
