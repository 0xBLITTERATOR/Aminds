ROADMAP v2.3 - COSA APPROVI E COSA RESTA DA DECIDERE (2026-11-22)
==================================================================

RISPOSTA (2026-11-22, nella finestra delle domande della sessione), come
ricevuta: alla domanda sull'approvazione "a: approvo (Recommended)"; alla
domanda unica su N1-N7 (raccomandate N1 a, N2 a, N3 a, N4 a, N5 a, N6 a,
N7 b) "a: tutte raccomandate (Recommended)". Il registro della decisione e'
in docs/roadmap_v2_3_covering_note.md. Il testo qui sotto e' la bozza come
ti e' stata posta, lasciato com'era.

Base: Aminds_Strategic_Roadmap_v2.3.md (sezione 9B "Native USB Input") e
docs/roadmap_v2_3_covering_note.md. Le tue decisioni gia' prese: "decisione b"
(Circle solo da consultare), "tutte raccomandate" a Q1-Q10 (decisione.md), e
"a: a fine Gate 3 (Recommended)" per l'avvio: il Gate 3 di R0565 e' fatto.
E' una BOZZA: niente e' approvato finche' non rispondi.

---------------------------------------------------------------------------
A. COSA APPROVI (una riga per voce; basta "approvo" o le voci che togli)
---------------------------------------------------------------------------
A1  La Roadmap v2.3: una sola milestone in piu', accanto a SIMD Paths (§7, §8,
    §9B, una frase al §12); nessun altro cambiamento.
A2  L'obiettivo: tastiera, mouse e joystick letti dalle porte USB del Pi, senza
    il Pico; il guest riceve gli stessi eventi di oggi.
A3  L'ambito e il fuori ambito (niente pad Xbox/PlayStation, niente altre classi
    USB, niente interrupt/GIC, niente codice della macchina).
A4  L'accettazione: in Workbench 1.3 tastiera, Caps Lock col suo LED, reset,
    F12 e cambio disco, mouse; joystick in un gioco; Oracolo sulla scheda PASS;
    regola L su Spooky Town con USB attivo; costo del core 0 misurato.
A5  Le sei release P1-P6 (P1 fonti, disegno, spostamento; P2 sonda; P3
    enumerazione sul core 3; P4 tastiera; P5 mouse e joystick, unibile a P4;
    P6 passaggio e accettazione).
A6  Il RP2040 default fino a P6; poi USB default e RP2040 compilabile come
    rollback per una milestone; immagini di default identiche byte per byte
    fino a P6.
A7  Il core 3 allo stack USB, interrogato a ritmo (una volta per linea), senza
    interrupt; R-PRES-CORE3 resta in attesa.
A8  Le fonti e i gradi come da Q3; prima del Gate 2 di P1 vanno letti USB 2.0
    (capitoli 9 e 11) e la pagina tastiera di HUT 1.7.
A9  Il piano di ADR-0034 A2 (al Gate 1 e al Gate 2 di P1) e degli altri testi,
    ognuno nella release che ne ha bisogno per prima, ognuno ratificato da te
    prima del codice.
A10 Il modello: Opus ai Gate 2-3 di P1, P2, P3; Sonnet dopo.
A11 Il piano delle sedute: TRE previste (S1 sonda, S2 enumerazione, S3 tutto il
    resto con l'accettazione, tre avvii), da quattro a sei solo se qualcosa
    fallisce; la ricerca diceva 7-14. Due condizioni restano tue al momento:
    unire P5 a P4 (al Gate 0 di P4) e congelare P6 senza avvio (al suo
    congelamento). S1 non richiede di spostare nulla; da S2 tastiera, mouse e
    joystick vanno sulle porte USB del Pi; il Pico non va riprogrammato.
A12 La nota di copertura (docs/roadmap_v2_3_covering_note.md).

---------------------------------------------------------------------------
B. COSA decisione.md NON DECIDE (ognuna con la risposta raccomandata)
---------------------------------------------------------------------------
N1 - Il nome della milestone (Q1 diceva "Ingresso USB", nome da scegliere).
  a) "Native USB Input"; file di stato NATIVE_USB_INPUT_MILESTONE_STATE.md.
  b) "USB Input".
  c) un altro nome tuo.
  Raccomandata: (a). Tutte le milestone hanno un nome inglese; "Native" dice
  che e' l'USB del Pi, non quello del Pico. La bozza usa gia' (a).

N2 - Dove va il "filo virtuale" (l'anello in memoria fra core 3 e core 0).
  Q9 dice che lo spostamento dei moduli e' una release piccola a se'; Q10 dice
  "P1 fonti, disegno e spostamento". Nessuna delle due nomina il filo; la
  ricerca lo metteva in P1 (findings.md sezione 5) e lo usava in P4.
  a) P1 ha come unico codice lo spostamento; il filo nasce in P4, insieme al
     suo primo produttore (la tastiera), provato prima sul PC.
  b) P1 fa anche il filo, dietro un'opzione, provato sul PC.
  Raccomandata: (a). Una sola novita' per release (Roadmap §10); P1 resta
  piccola e senza cambi di comportamento, come chiede Q9. Le release restano
  sei. Nessuna seduta in piu'. La bozza usa gia' (a).

N3 - Quanto dura il "rollback per una milestone" del RP2040 (Q5)?
  a) Il percorso RP2040 resta compilabile fino alla chiusura della prima
     milestone aperta dopo il congelamento di P6; allora ti propongo la
     release che lo toglie.
  b) Fino alla chiusura di SIMD Paths.
  c) Un periodo di tempo che scegli tu.
  Raccomandata: (a). E' la lettura piu' vicina a "per una milestone"; (b)
  potrebbe durare pochissimo, perche' SIMD Paths e' gia' aperta.

N4 - Il joystick nell'accettazione (Q6 a: "gli stessi dispositivi di oggi").
  Il Competition Pro cade dal bus del Pico e funziona solo col descrittore
  salvato; sul VL805 non si sa (findings.md U7). Col firmware attuale il
  joystick non e' ancora provato nemmeno sul Pico (R-DM-JOY); la seduta di
  R0565 lo prova su Shinobi.
  a) L'accettazione richiede tastiera, mouse E joystick: se il joystick non
     funziona sull'USB del Pi, prima del passaggio di default una release
     correttiva.
  b) Il passaggio si fa anche senza joystick; una riga di registro, e il
     RP2040 resta il rollback.
  Raccomandata: (a). Passare all'USB perdendo il joystick toglierebbe un
  dispositivo che oggi il Pico serve: non sarebbero "gli stessi dispositivi".
  La bozza usa gia' (a).

N5 - L'Oracolo sulla scheda: un titolo o tre?
  a) Uno: Workbench 1.3, immagine hash, con tasti premuti (le righe [BI]
     rigiocate sul PC). State of the Art e Capricorn One decisi sul PC.
  b) Tutti e tre sulla scheda.
  Raccomandata: (a). Il codice della macchina non cambia e il guest riceve
  gli stessi eventi; l'Oracolo conta dove il trasporto conta, cioe' con i
  tasti. R0564 ha fatto lo stesso per il Disk Menu. Due avvii in meno. La
  bozza usa gia' (a).

N6 - Le condizioni di Intel per chi implementa xHCI (findings.md F2.2: esiste
  un accordo per gli "adopter", la sua portata non e' stata letta).
  a) Le leggo al Gate 0 di P1 e torno da te solo se vincolano qualcosa.
  b) Le decidi tu prima che P1 si apra.
  Raccomandata: (a). La specifica e' pubblica e gratuita; nessun codice viene
  copiato. Se l'accordo limitasse il progetto, la decisione torna a te.

N7 - Una correzione fuori dal minimo indispensabile: il §9B della Roadmap dice
  ancora "Manifest v2.1 governs", ma dal 2026-11-09 vale il Manifesto v2.2.
  a) Lasciarlo com'e' (la bozza cambia solo cio' che la milestone richiede).
  b) Correggerlo in v2.3 ("Manifest v2.2 governs"), dichiarato nella voce di
     revisione.
  Raccomandata: (b). E' una parola, toglie un'affermazione falsa e va
  dichiarata. La bozza oggi applica (a): con (b) la correggo io.

Per rispondere: "Roadmap v2.3: approvo; N1 a; N2 a; N3 a; N4 a; N5 a; N6 a;
N7 b" (o le lettere che preferisci).
