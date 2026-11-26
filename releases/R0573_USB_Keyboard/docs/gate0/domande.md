R0573 - DOMANDE PER FRANCESCO (Gate 0, 2026-11-26)
==================================================

Solo quello che e' tuo. Tutto il resto (la dimensione dell'anello del "filo virtuale", cosa fare quando e' pieno,
il valore di SET_IDLE, l'ordine delle richieste alla tastiera, come si modifica l'elenco delle funzioni ammesse sul
core 3, il nome dell'opzione, i boot) e' una scelta della sessione sotto la tua "ok avvia automaticamente e non
chiedermi conferma": e' scritto come PROPOSTO nell'ADR e lo ratifichi (o lo cambi) insieme all'ADR, prima di
qualunque codice.

R0573 e' P4 di "Native USB Input": la tastiera sulle prese USB del Pi arriva fino all'Amiga (il filo virtuale, F12,
il LED di Caps Lock, lo scollegamento).

D1. P5 (mouse e joystick) dentro R0573?
    Il tuo stato dice: "P5 puo' unirsi a P4, lo decidi al Gate 0 di P4". Nella S2b il mouse e la tastiera sono
    arrivati con i loro rapporti (802 e 138); il joystick e' arrivato sotto due identita': 0079:181C all'inizio,
    che esce dal bus quando gli si chiede il descrittore dei rapporti, e poi 0738:2217 (14.354 rapporti); quale
    identita' e quale formato di rapporto legga l'Amiga e' ancora da decidere.
    (a) no: R0573 e' solo la tastiera; mouse e joystick restano P5, una release a parte (Recommended);
    (b) si': R0573 porta tastiera, mouse e joystick insieme;
    (c) a meta': R0573 porta tastiera e mouse (due dispositivi "boot"), il joystick resta P5.
    Raccomandazione: (a). Il joystick e' l'unico dispositivo con una questione aperta (il Competition Pro che cambia
    identita'), e fermerebbe la tastiera, che e' pronta. Il prezzo di (a): una seduta in piu' del piano del Roadmap
    v2.4 (che con P5 unito a P4 ne contava una sola, S3; con (a) sono due: una per la tastiera, una per mouse e
    joystick, che legge anche l'accettazione completa). (c) mette il mouse nella stessa release senza toccare il
    joystick, ma allarga P4 con il lavoro del mouse (i segnali di vita ogni secondo e il campione ogni 8 ms) e non
    risparmia nessuna seduta rispetto ad (a), perche' il joystick ne vuole comunque una.

D2. L'immagine USB di R0573 porta anche i drive esterni DF1-DF3?
    R0572 (le schede F1-F4 del menu, in corso) rifiuta di costruire insieme i drive esterni e l'host USB "finche'
    non e' pianificata un'immagine con entrambi" (rifiuto R0572-1, riga R-XD-USBXD). Dopo R0572 l'immagine di serie
    avra' i drive; l'immagine USB di R0573 sara' la configurazione di serie senza DF1-DF3.
    (a) il rifiuto resta: l'immagine di R0573 e' la configurazione di serie senza i drive; l'immagine con USB e drive
        insieme la pianifica P6 (il cambio dell'impostazione predefinita), che la legge nella sua seduta (Recommended);
    (b) R0573 toglie il rifiuto e legge subito l'immagine con USB e drive esterni insieme (regola L e Oracolo con
        tutti e due), cioe' modifica un testo gia' ratificato di R0572 (ADR-0091 A1.2, ADR-0086 A3.11).
    Raccomandazione: (a). Una sola variabile per volta nella lettura della tastiera (la regola L del core 0 e' il
    rischio di P4 e non deve confondersi con il costo dei drive), e nessun testo ratificato di R0572 viene toccato.
    Il prezzo di (a): P6 deve leggere la coppia nella sua seduta (e' comunque la sua seduta di accettazione).
