R0574 - Gate 5: la domanda di congelamento, come posta (dopo il controllo di una sessione nuova: question_check.md)

"R0574 (mouse e joystick USB): la seduta S3b e' PASS su tutti e due gli avvii, ma letta con il lettore corretto DOPO aver visto il log (la tua 'a: correggo il lettore' sul primo FAIL
dell'avvio 2, un errore del lettore: il mouse mandava 124,5 campioni al secondo vero). La correzione e' passata da quattro revisioni cieche strette, tutte 'PASS con condizioni', condizioni applicate.
Le tue risposte 1-7 e 9-12 sono si'; la 8 non e' stata fatta: il mouse staccato con un tasto premuto e' provato solo sul PC (rischio R-USB-PTR-UNPLUG-BOARD, la tua 'b: accetto senza').
Resta un rischio nominato del lettore (R-S3B-READER-TORN, c'era gia' prima): potrebbe dare PASS con pochi dati se il log avesse molte righe 'torn'; nei tuoi due log sono 0.
Il controllo del tempo (regola L) regge: fino all'apertura del menu nessuna finestra oltre il limite di -5.000 us; dopo il menu il peggiore e' -440 us, solo informazione.
Il verify completo su un clone pulito del commit be83a2f1: 35.790 PASS, nessun FAIL vero (i FAIL nel log sono mutanti provocati apposta). Dopo quel commit sono cambiati solo il lettore e i documenti
(il codice della scheda identico); sul lettore finale i controlli passano.
Congelo e unisco a main? L'immagine di serie non cambia (resta kernel8-r0575-shipped: mouse e joystick USB restano spenti dietro le loro opzioni di compilazione fino a P6); il rientro resta
kernel8-r0572-shipped. Dopo l'unione parte il Gate 3 di R0576 (come gia' ratificato: solo dopo l'unione di R0574)."
- "a: congela e unisci (Recommended)": R0574 congelata e unita a main (nessun push); poi il Gate 3 di R0576.
- "b: non ancora": dimmi che cosa vuoi vedere prima (per esempio rifare l'avvio 1 con il passo f).
