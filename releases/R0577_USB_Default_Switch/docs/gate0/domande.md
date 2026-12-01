R0577 (Native USB Input, P6: l'immagine di serie passa all'USB) - Gate 0: le domande per Francesco, round 1
==========================================================================================================

Contesto in breve. Hai gia' deciso: le immagini sono due (l'immagine di serie passa all'USB e un'immagine RP2040 viene sempre costruita e consegnata accanto), il percorso RP2040
resta, e l'immagine RP2040 e' il ritorno indietro. Non te lo richiedo. Ho provato sul PC che l'immagine di serie con USB e con i drive esterni DF1-DF3 insieme si costruisce, con la
stessa struttura del ciclo caldo dell'immagine di oggi: ma sulla scheda non e' mai stata avviata, quindi la seduta serve. Nella seduta ci sono due avvii sicuri: (1) l'immagine di serie
nuova, con tastiera, mouse, joystick, scambio di dischetti (anche nel drive DF1) e la regola L su Spooky Town; (2) l'immagine "hash" con USB, per l'Oracolo sulla scheda con la tastiera
(quella che avevi rinviato a P6). Le domande sono solo quelle che puoi decidere tu; il resto (come si costruisce, come si chiamano le cartelle) lo decido io e lo scrivo nelle specifiche,
che ratifichi prima di qualunque codice. Le domande sono scritte in positivo.

Domanda 1. Vuoi un terzo avvio per misurare il costo del drenaggio del core 0 (la "sonda") sull'immagine nuova?
Finora e' stato misurato due volte, su immagini USB senza i drive: 4341 cicli a riga con la tastiera (R0573) e 2517 con mouse e joystick (R0574), contro 3091 della UART. E' solo
un'informazione, mai un criterio di riuscita.
- "a: due avvii, niente sonda (Recommended)": la seduta resta il minimo. Costo: la riga "costo del drenaggio" dell'accettazione resta letta sulle immagini senza drive, non su quella finale.
- "b: tre avvii, con la sonda": il valore sull'immagine finale con i drive. Costo: un avvio in piu' (circa mezz'ora di seduta) per un numero che non decide nulla.

Domanda 2. Vuoi avviare sulla scheda anche l'immagine RP2040 nuova?
Se Gate 3 mostra che l'immagine RP2040 costruita da P6 e' identica byte per byte a quella che usi da ieri (kernel8-r0575-shipped.img), non c'e' nulla di nuovo da avviare: e' l'immagine che gia' conosci.
- "a: non la avvio, basta che sia identica (Recommended)": se invece Gate 3 trova che non e' identica, ti rifaccio questa domanda con i numeri. Costo: nessuno se e' identica.
- "b: la avvio comunque, con il Pico collegato": un avvio in piu'. Costo: mezz'ora di seduta, per riprovare un'immagine gia' provata.

Domanda 3. Vuoi che la seduta provi anche il mouse staccato mentre un tasto e' premuto?
Alla seduta di R0574 questo passo e' rimasto "N/A" (il mouse non fu mai staccato): sulla scheda non e' mai stato provato, solo sul PC. Il passo si aggiunge a un avvio che c'e' comunque.
- "a: aggiungo il passo (Recommended)": una domanda in piu' sul foglio ("staccando il mouse con un tasto premuto non resta niente premuto?"), circa un minuto. Chiude la riga R-USB-PTR-UNPLUG-BOARD.
- "b: non lo aggiungo": la riga resta aperta com'e' (la tua "b: accetto senza" di R0574). Costo: il rischio resta registrato oltre la chiusura della milestone.

Domanda 4. La zona di indirizzi 0xFC000000-0xFDFFFFFF della scheda e' oggi mappata come memoria normale (non come periferiche) in tutte le immagini; nessun driver la usa. (R-MMU-LOWPERI, a P6 o alla prima release che la usa.)
- "a: resta registrata com'e' (Recommended)": l'immagine USB mappa come periferica solo il blocco che usa (quello del controller PCIe). L'immagine RP2040 resta identica a quella di ieri, quindi la domanda 2 a regge. Costo: la riga resta aperta, senza effetti oggi.
- "b: la correggo in P6": sedici descrizioni di memoria cambiano in ogni immagine, due controlli vanno riscritti, e l'immagine RP2040 non e' piu' quella di ieri: va avviata sulla scheda. Costo: un avvio in piu' e piu' rischio per l'immagine che usi oggi.

Domanda 5. Altri pad per il "tutti i joystick standard" (R-USB-PAD-REAL e R-USB-PAD-IDENT)?
Alla chiusura della milestone decidi tu se la prova sul PC (descrittori di esempio dello standard) basta, dato che sulla scheda c'e' solo il Competition Pro. La seduta di P6 e' l'ultima occasione comoda.
- "a: nessun altro pad; decido al congelamento di P6 (Recommended)": alla fine ti pongo la domanda con tutti i risultati davanti. Costo: nessuno ora; le due righe restano aperte fino ad allora.
- "b: provo un altro pad nella seduta": mi scrivi marca e modello (e il modo, se ha un interruttore); il pad e' collegato prima di accendere. Costo: un passo in piu' nell'avvio 1, e se il pad cambia identita' o non e' riconosciuto, la riga si chiude con quel fatto.
- "c: decido adesso che la prova sul PC basta": le due righe si chiudono ora. Costo: "tutti i joystick standard" resta non provato su pad veri, per tua scelta.
