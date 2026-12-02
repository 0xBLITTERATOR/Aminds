R0577 - Gate 4, seduta S3, avvio 1 (2026-12-02): le sue risposte, testuali
==========================================================================
Log: /home/francesco/projects/Aminds/logs/r0577_s3_f.log (root, letto sul posto, mai copiato), sha256 d79cc85db562f6dc4602b47e8e629202d7ae14436a67521ab80a871ad63e35a3, 476 righe.
Nessun log dell'avvio 2 (r0577_s3_h.log non esiste).

Il suo messaggio, come ricevuto (una tabella "Domanda"):
q1	I tre dispositivi erano collegati prima di accendere SI
q2	La demo di Spooky Town è andata come sempre SI
q3	Ogni volta che hai premuto F12 il menu si è aperto SI
q4	Premendo F2 la scheda DF1 mostrava ARKANOID.ADF SI
q5	Ogni volta che hai premuto Ctrl-Amiga-Amiga la macchina è ripartita SI
q6	Dopo Ctrl-Amiga-Amiga è comparsa la Shell con il prompt 1> SI
q7	Con il Caps Lock acceso il testo era in maiuscolo, e con il Caps Lock spento in minuscolo SI
q8	La spia Caps Lock della tastiera si accendeva e si spegneva con il tasto SI
q9	dir df1: ha elencato i file di prova_r0572.adf SI
q10	Il puntatore ha seguito la mano nelle quattro direzioni SI
q11	Il tasto sinistro del mouse ha selezionato un'icona SI
q12	Il tasto destro del mouse ha aperto la barra dei menu SI
q13	Il gioco del joystick è partito NO
q14	Il Competition Pro ha mosso il personaggio e ha sparato
q15	Dopo lo stacco del Competition Pro il personaggio si è fermato
q16	Dopo il ricollegamento il Competition Pro ha mosso di nuovo il personaggio
(q14, q15, q16: lasciate senza risposta.)

La lettura del coordinatore (reading_s3_f_first.txt): il lettore e' stato lanciato SOLO PER PROVA con --skipped-f fgh (il gioco non e' partito, quindi il minuto di gioco del passo f
e i passi g e h non sono stati fatti: e' la mia inferenza dal log e dalle sue risposte vuote, non la sua parola) e q14-q16 "si" segnaposto (tenuti dal salto dichiarato); un log vuoto
al posto dell'avvio 2 (UNREADABLE). Avvio 1: nessuna riga FAIL del log; regola L 11 finestre fino al menu, 0 violate; menu, scelte, riavvii e lo scambio in DF1 in ordine; la spia
confermata (led 5/5/0/0); tastiera, mouse e Competition Pro sani; le due interfacce del ricevitore "notjoy"; TORN 0 di 117. Esito: INVALID (q13 "no" con q3 e q5 "si" e il menu, la
scelta e il riavvio in ordine: DS-10.4, "il dischetto o l'ordine"; e i passi non fatti).
Dopo l'ultima scelta del gioco il log mostra: due aperture del menu senza scelta, un altro Ctrl-Amiga-Amiga, poi in DF1 "Altered Beast ... (Disk 1 of 2).adf"; il log finisce 75 s dopo l'ultimo riavvio.

2026-12-02, il suo messaggio, come ricevuto (dopo la mia lettura dell'avvio 1 e la prova del PC con e senza DF1):
"Su internet è chiaro che si tratta di un bug presente anche su A500 reale. Ho verificato e anche amyberry ha lo stesso comportamento Il problema è di Bubble Bobble."
Conseguenza registrata: Bubble Bobble che non parte con un drive esterno collegato e' comportamento dell'A500 reale (sua verifica: le fonti in rete e Amiberry, che lui scrive "amyberry"),
come R-MACH-SHELLFLOOD a R0573. Nessuna riga di rischio nuova (R-XD-GAMEHANG non si apre); la domanda 2 di domande.md e' tolta prima di essere posta.

2026-12-02, la sua risposta alla domanda 1 (data da lui prima che il controllo della sessione nuova finisse; il controllo e' stato fermato, non serviva piu'), come ricevuta:
"ok usa XENON"
Applicata: run_sheet.txt, il gioco del passo f e il --game-disk del blocco COME LEGGO diventano XENON.ADF (tre righe); nient'altro cambia (la stessa immagine kernel8-r0577-f,
gli stessi passi e le stesse domande q1-q16 parola per parola; read_s3.py prende il nome dal suo argomento --game-disk, nessuna modifica del codice). L'avvio 1 si ripete intero
(DS-10.7, la prima ripetizione), poi l'avvio 2 nella stessa visita. Nel foglio "il personaggio" delle domande q14-q16 e' la navicella di XENON.

2026-12-02, his message, as received: "continua".
The repeated boot 1 is captured as `logs/r0577_s3_f2.log`, not over `r0577_s3_f.log`: the first boot's log (sha256 d79cc85d…a3, read in reading_s3_f_first.txt) is kept as it is (R0572's lesson: a repeat never overwrites a capture). The reader takes the path from --f, so nothing else changes. Boot 2 keeps `r0577_s3_h.log`.

2026-12-02, earlier tonight, before the repeated boot 1 (recorded now; the check of domanda_f2.md found it missing, K6): his question, as received, "ok per l'avvio 1: potrei saltarfe direttamente all'avvio del gioco?". My answer advised against it: the reader reads a boot as a whole; step a is needed for rule L anyway; taking b-e from the first log "è una regola nuova", needing "un cambio al lettore, con i suoi casi di prova e una rilettura cieca" and his ratification. His answer, as received: "ok, rifaccio l'avvio 1 intero mettimi qui tutti i passi".

2026-12-02, his message after the repeated boot 1, as received:
"ok ho fatto l'avvio 1, ho saltato la sezione d. tutte e 15 SI tranne 9 che non ho testato a questo avvio (ma è andato bene allo scorso avvio)"
Log `logs/r0577_s3_f2.log`, sha256 5fd98e8034bd307448fa7b231d055df52d01c58ca6da1ae5d154b996ed6aa75d. Read with --skipped-f d, q9 given "si" as a placeholder held by the declared skip (he did not answer it on this boot), the other fifteen his "si", an empty log in place of boot 2 (`reading_s3_f2.txt`): no FAIL line; RULE-L 14 windows, 0 violated; the swaps Wb13_mio.adf then XENON.ADF in order; the pad unplugged and replugged (pd_mount 2, unmount 1); drained; TORN 0 of 116. BOOT 1 INVALID (SKIPPED-STEP d).
This is the second boot 1 made INVALID by steps not done (the first: f, g, h). The sheet's rule (run_sheet.txt:105, :215): repeated once; the second time I stop and tell him.

2026-12-02, the question after the repeated boot 1, as put (after the check, question_check_f2.txt, C1-C8 applied; K6 recorded above):
"R0577, avvio 1: come lo chiudiamo? (Il secondo avvio 1 non vale perché manca il passo d, ma non ha nessun FAIL; il primo ha il passo d ma non f, g e h.)"
- "a: rifaccio l'avvio 1 intero (Recommended)": "Una terza volta, con tutti i passi a-h, in un log nuovo r0577_s3_f3.log. È la regola 'un avvio, un log'. Il foglio però prevede una sola ripetizione, quindi la terza è una tua decisione. Circa 20 minuti, poi l'avvio 2."
- "b: valgono i due log insieme": "L'avvio 1 si legge dal primo log per il passo d e dal secondo per f, g e h; in nessuno dei due c'è un FAIL. Il verdetto lo scrivo io a mano e lo registro: è una regola nuova, solo per questa seduta. Resta non provata la sequenza: il cambio di DF1 seguito da XENON, dallo stacco del joystick e dall'attesa finale. La q9 vale solo dal primo avvio. Poi l'avvio 2."
- "c: aspetta": "Non faccio niente."
His answer: **"b: valgono i due log insieme"**.

2026-12-02, boot 2, his message as received: "ok ho fatto l'avvio 2, tutte e 8 SI".
Log `logs/r0577_s3_h.log` (sha256 f1fd4a5083f2402896727a30025bb4efa9c6e9ef044ea481537f5a9eb7138345). The diskettes copied from the card to /home/francesco/Amiga_Floppy/r0577/ at 23:21 (the log's last write 23:29): Wb13_Shell_R0573.adf sha256 ff2ad815…1114 (the sheet's), ARKANOID.ADF f590bd6f…bd65; the Oracle accepted both (EXIT 0).
