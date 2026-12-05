# R0578 — Gate 0: le domande per Francesco

Versione del 2026-12-03. Corregge la bozza `domanda.txt` con il controllo
indipendente `question_check_fresh.txt`:
- FAIL 1: la frase sul Pico non era una citazione;
- FAIL 2: il costo del formato compatibile col Pico; le opzioni a e c della domanda 1 unite;
- FAIL 3: l'ordine dell'ultimo log, e il ricevitore che non è un joystick;
- le note di forma: "in linea con", niente gergo, "presa" per l'hub e "porta" per l'Amiga;
- le decisioni mancanti M1, M2 e M5, che qui diventano parte delle domande 2 e 3;
- poi il secondo controllo `question_check_final.txt`: N1 (il formato compatibile col Pico), N2 ("ora chiusa" tolto), la nota sulle domande 3 e 4 e quella sulla domanda 1a.

Le decisioni M3 e M4 (il menu F12 con due joystick, il secondo pulsante del
giocatore 2, l'impronta della macchina, la registrazione degli eventi) sono
tecniche e restano mie, nelle specifiche che ratifichi.

---

**Contesto.** Hai detto "Ok" a due joystick USB come due giocatori, con il secondo sulla porta del mouse quando il mouse non è collegato.

Oggi, con R0577, ogni joystick collegato comanda la seconda porta dell'Amiga, e più joystick insieme fanno un giocatore solo. Il mouse sta sulla prima porta. Con i due giocatori, il giocatore 1 resta sulla seconda porta e il giocatore 2 va sulla prima.

Le due porte dell'Amiga hanno gli stessi piedini e si leggono allo stesso modo (lo dice il manuale dell'hardware), quindi la macchina può farlo. Il prezzo è che cambia il modo in cui la parte USB passa i joystick alla macchina. È architettura nuova, quindi la revisione e il codice si fanno con il modello più forte.

**Domanda 1. Su quale immagine devono funzionare i due giocatori?**
- **a: solo sull'immagine con l'USB del Pi (Recommended).** È quella che usi, `kernel8-r0577-shipped.img`. Il file dell'immagine con il Pico, `kernel8-r0575-shipped.img`, resta identico; un'immagine Pico ricompilata dal codice nuovo dovrà dimostrarsi uguale. Con il Pico si gioca ancora in uno solo.
- **b: solo sull'immagine USB, ma con un formato che lascia aperta la strada al Pico.** Il Pico arriverebbe in una release successiva, se lo vorrai. Costa più lavoro di specifica e una prova in più. Ho esaminato tre formati, senza provarne nessuno. Due fanno sbagliare un ricevitore vecchio: un nuovo tipo di pacchetto, o un bit nuovo nello stato del joystick. Il terzo usa un bit riservato dell'annuncio del dispositivo, e un ricevitore vecchio lo ignorerebbe; il Gate 1 deve ancora dimostrarlo.
- **c: su tutte e due, anche con il Pico, subito.** Il programma del Pico oggi conosce un joystick solo: va cambiato e lo riprogrammi tu. La milestone USB aveva deciso di non riprogrammarlo mai, perché lì il comportamento non cambiava.

**Domanda 2. Chi è il giocatore 1, e cosa succede se colleghi o stacchi un joystick durante il gioco?**

All'accensione l'ordine è quello delle prese dell'hub. Nell'ultimo log (`r0577_s3_h`) erano mouse, Competition Pro, ricevitore. Nei log precedenti il Competition Pro era sulla presa 4, dopo il ricevitore. Il ricevitore non è un joystick: non prende mai il posto di un giocatore.
- **a: il primo joystick è il giocatore 1, sulla seconda porta (Recommended).**
  - Un joystick collegato durante il gioco diventa subito il giocatore 2, se il posto è libero.
  - Se stacchi il giocatore 1, il giocatore 2 passa alla seconda porta, così un joystick solo è sempre dove sta oggi.
  - Costo: in una partita a due, se stacchi un joystick, l'altro cambia porta e il gioco lo vede come l'altro giocatore.
- **b: ognuno tiene la sua porta finché resta collegato.**
  - Il prossimo joystick collegato prende la porta libera.
  - Costo: un joystick rimasto solo può trovarsi sulla prima porta. Lì un gioco per un solo giocatore potrebbe non cercarlo.

**Domanda 3. E il mouse?**

Mouse e giocatore 2 non possono stare insieme sulla prima porta, perché usano gli stessi piedini.
- **a: quando c'è il mouse vince il mouse (Recommended).**
  - Con il mouse collegato, la prima porta è sua e tutti i joystick stanno sulla seconda, insieme, come oggi.
  - Se colleghi il mouse durante una partita a due, la prima porta passa al mouse e il giocatore 2 viene rilasciato.
  - Se stacchi il mouse, il secondo joystick prende subito la prima porta.
  - Costo: durante una partita a due, collegare il mouse toglie il giocatore 2.
- **b: con il mouse collegato, il secondo joystick non fa nulla.**
  - Quando stacchi il mouse, il secondo joystick prende subito la prima porta.
  - Costo: col mouse collegato, un secondo joystick che oggi si somma al primo diventa inutile.
- **c: il giocatore 2 tiene la prima porta anche con il mouse collegato.** Il mouse non funziona finché c'è il giocatore 2. Costo: il puntatore si ferma, e va contro "quando il mouse non è collegato".

**Domanda 4. E dal terzo joystick in poi?** Oggi funzionano fino a otto joystick insieme, sommati. Questa domanda vale quando il mouse non c'è; col mouse vale la tua risposta alla domanda 3.
- **a: si sommano al giocatore 1 (Recommended).** Ogni joystick collegato serve a qualcosa, in linea con quello che avevi chiesto il 26 novembre. Costo: il giocatore 1 può avere più di una mano sul comando.
- **b: non fanno nulla.** È più semplice. Costo: un joystick collegato che non risponde.

**Domanda 5. Come provi i due giocatori sulla scheda?** Sulla scheda è stato provato solo il Competition Pro, e per questa prova servono due joystick USB insieme.
- **a: procuro un secondo joystick USB (Recommended).** La prova vede due giocatori veri, con e senza mouse. Costo: la prova si sposta a quando hai il joystick. Se è un altro Competition Pro, due joystick uguali sullo stesso hub non sono mai stati provati.
- **b: provo con il joystick che ho, e il giocatore 2 lo provo sul PC.** Sulla scheda si provano solo il giocatore 1 e il mouse. Costo: i due giocatori con joystick veri restano non provati e li annoto come rischio aperto, come R-USB-PAD-REAL. Chiudere così è una tua decisione.
