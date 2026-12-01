R0577 (Native USB Input, P6: l'immagine di serie passa all'USB) - Gate 0: le domande per Francesco, round 1, COME POSTE
=====================================================================================================================
(Riscritte 2026-12-01 dal coordinatore dopo il controllo di una sessione nuova: question_check_fresh.txt. La prima bozza dell'agente e' nella storia git, commit 267e7087.)

Contesto in breve. Hai gia' deciso: le immagini sono due (l'immagine di serie passa all'USB e un'immagine RP2040 viene sempre costruita e consegnata accanto), il percorso RP2040
resta, e l'immagine RP2040 e' il ritorno indietro. Non te lo richiedo. Ho provato sul PC che l'immagine di serie con USB e con i drive esterni DF1-DF3 insieme si costruisce, con la
stessa struttura del ciclo caldo dell'immagine di oggi: ma sulla scheda non e' mai stata avviata, quindi la seduta serve. Nella seduta ci sono due avvii: (1) l'immagine di serie
nuova, con tastiera, mouse, joystick, scambio di dischetti (anche nel drive DF1) e la regola L su Spooky Town; (2) l'immagine "hash" con USB, per l'Oracolo sulla scheda con la tastiera
(quella che avevi rinviato a P6). Questa seconda immagine non esiste ancora: la costruisco io; se non si costruisce o l'Oracolo non passa, torno da te con i fatti.
Le domande sono solo quelle che puoi decidere tu, scritte in positivo.

Domanda 1. Vuoi un terzo avvio per misurare quanto lavoro in piu' fa il processore principale (core 0) per leggere l'USB, sull'immagine finale con i drive?
Il testo dell'accettazione dice che questa misura si fa; finora e' stata fatta due volte su immagini USB senza i drive: 4341 cicli per riga con la tastiera, 2517 con mouse e joystick,
contro 3091 senza USB. Serve solo a sapere, non fa passare ne' bocciare niente.
- "a: solo due avvii (Recommended)": la seduta resta corta. Costo: la misura resta quella delle immagini senza drive, e l'accettazione la leggeresti cosi' per tua scelta.
- "b: tre avvii, con la misura": il numero sull'immagine finale. Costo: un avvio in piu' (circa dieci minuti piu' i preparativi) e un'immagine di misura in piu' da costruire, per un numero che non decide nulla.

Domanda 2. L'immagine RP2040 nuova: la usi senza avviarla, se e' identica a quella di oggi?
Se, quando costruisco, l'immagine RP2040 risulta identica byte per byte a quella che usi da ieri (kernel8-r0575-shipped.img), non c'e' nulla di nuovo da avviare.
- "a: uso quella, senza avviarla (Recommended)": se non e' identica, te lo dico e ti rifaccio la domanda con i numeri. Costo: nessuno se e' identica.
- "b: la avvio comunque, con il Pico collegato": costo: un avvio in piu' (circa dieci minuti piu' i preparativi) per riprovare un'immagine gia' provata.

Domanda 3. Vuoi che la seduta provi anche il mouse staccato mentre tieni premuto un suo pulsante?
Alla seduta di R0574 questo passo e' rimasto "N/A": sulla scheda non e' mai stato provato, solo sul PC. Il passo si aggiunge a un avvio che c'e' comunque. La domanda sul foglio sarebbe:
"Hai staccato il mouse tenendo premuto un pulsante: il pulsante risulta rilasciato? (si'/no)".
- "a: aggiungo il passo (Recommended)": circa un minuto. Se il pulsante resta premuto e' un difetto e serve una release di correzione; se e' rilasciato la riga R-USB-PTR-UNPLUG-BOARD si chiude.
- "b: lascio la riga aperta": come hai deciso a R0574. Costo: il rischio resta registrato anche dopo la chiusura della milestone.

Domanda 4. Vuoi correggere ora una piccola imprecisione nella mappa della memoria della scheda?
Una zona di indirizzi (0xFC000000-0xFDFFFFFF) e' descritta come memoria normale invece che come periferiche (R-MMU-LOWPERI). Nessun programma la usa, tranne un blocco che l'immagine
USB gia' descrive bene (quello del controller USB).
- "a: la lascio registrata com'e' (Recommended)": l'immagine RP2040 resta identica a quella di ieri, quindi la domanda 2 a regge. Costo: l'imprecisione resta registrata; oggi non ha effetti.
- "b: la correggo in P6": tocca sedici punti in tutte le immagini e due controlli da riscrivere; l'immagine RP2040 non e' piu' quella di ieri e va avviata sulla scheda. Costo: un avvio in piu' e piu' rischio per l'immagine che usi oggi.

Domanda 5. Altri pad per il "tutti i joystick standard" (R-USB-PAD-REAL e R-USB-PAD-IDENT)?
Sulla scheda c'e' solo il Competition Pro. Se la prova sul PC basta lo decidi tu alla chiusura della milestone, cioe' al congelamento di P6. La seduta di P6 e' l'ultima occasione comoda per provarne un altro.
- "a: decido alla chiusura della milestone, cioe' al congelamento di P6 (Recommended)": alla fine ti pongo la domanda con tutti i risultati davanti. Costo: nessuno ora; le due righe restano aperte fino ad allora.
- "b: provo un altro pad nella seduta": mi scrivi marca e modello (e il modo, se ha un interruttore); il pad e' collegato prima di accendere. Costo: un passo in piu' nell'avvio 1. Se il pad cambia
  identita' o non e' riconosciuto, lo registro come fatto e la scelta su cosa fare e' tua dopo (puo' servire una release di correzione); la riga non si chiude da sola.
- "c: decido adesso che la prova sul PC basta": le due righe si chiudono ora. Costo: "tutti i joystick standard" resta non provato su pad veri, per tua scelta.
