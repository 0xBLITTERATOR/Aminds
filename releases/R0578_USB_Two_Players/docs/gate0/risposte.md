# R0578 — Gate 0: le risposte di Francesco (2026-12-03)

Le domande gli sono state poste con AskUserQuestion, in due chiamate, il
2026-12-03. Sono i testi di `domanda.md`, accorciati per la finestra. Qui
sotto ci sono il testo esatto posto e la sua risposta come ricevuta.
Nella stessa prima chiamata c'era anche la domanda di chiusura delle
milestone USB nativo e Drive esterni: è registrata sul ramo
`closure-usb-xd`, in `docs/closures/`.

## Domanda 1 (header "Immagine")
**Testo posto:** "R0578, due giocatori. Su quale immagine devono funzionare? Oggi, con R0577, ogni joystick comanda la seconda porta dell'Amiga, e più joystick insieme fanno un giocatore solo; il mouse sta sulla prima porta. Con i due giocatori, il giocatore 2 va sulla prima porta."

**Opzioni:**
- "a: solo USB del Pi (Recommended)": "Quella che usi, kernel8-r0577-shipped. Il file con il Pico (kernel8-r0575-shipped) resta identico; con il Pico si gioca ancora in uno."
- "b: USB, ma Pico possibile": "Formato scelto per lasciare aperta la strada al Pico in una release dopo. Più lavoro di specifica e una prova in più: dei tre formati esaminati (nessuno provato) solo uno potrebbe essere ignorato da un ricevitore vecchio."
- "c: anche col Pico, subito": "Il programma del Pico va cambiato e lo riprogrammi tu; la milestone USB aveva deciso di non riprogrammarlo mai."

**Risposta:** "a: solo USB del Pi (Recommended)"

## Domanda 2 (header "Giocatore 1")
**Testo posto:** "Chi è il giocatore 1, e cosa succede se colleghi o stacchi un joystick durante il gioco? All'accensione l'ordine è quello delle prese dell'hub (nell'ultimo log: mouse, Competition Pro, ricevitore; prima il Competition Pro stava dopo il ricevitore). Il ricevitore non è un joystick e non prende mai il posto di un giocatore."

**Opzioni:**
- "a: il primo è il giocatore 1 (Recommended)": "Sta sulla seconda porta; uno collegato dopo diventa subito il giocatore 2. Se stacchi il giocatore 1, il 2 passa alla seconda porta: un joystick solo è sempre dove sta oggi. Costo: staccandone uno, l'altro cambia porta."
- "b: ognuno tiene la sua porta": "Finché resta collegato; il prossimo prende la porta libera. Costo: un joystick rimasto solo può restare sulla prima porta, dove un gioco per un giocatore potrebbe non cercarlo."

**Risposta:** "a: il primo è il giocatore 1 (Recommended)"

## Domanda 3 (header "Mouse")
**Testo posto:** "E il mouse? Mouse e giocatore 2 non possono stare insieme sulla prima porta: usano gli stessi piedini."

**Opzioni:**
- "a: vince il mouse (Recommended)": "Col mouse collegato tutti i joystick sono sulla seconda porta, sommati, come oggi. Collegare il mouse durante una partita a due toglie il giocatore 2; staccarlo dà subito la prima porta al secondo joystick."
- "b: secondo joystick fermo": "Col mouse collegato il secondo joystick non fa nulla (oggi si somma al primo); staccando il mouse prende subito la prima porta."
- "c: vince il giocatore 2": "Il mouse non funziona finché c'è il giocatore 2. Va contro \"quando il mouse non è collegato\"."

**Risposta:** "a: vince il mouse (Recommended)"

## Domanda 4 (header "Terzo pad")
**Testo posto:** "R0578: e dal terzo joystick in poi? Oggi funzionano fino a otto joystick insieme, sommati. Vale quando il mouse non c'è; col mouse vale la tua risposta precedente (tutti sulla seconda porta)."

**Opzioni:**
- "a: si sommano al giocatore 1 (Recommended)": "Ogni joystick collegato serve a qualcosa, in linea con quello che avevi chiesto il 26 novembre. Costo: il giocatore 1 può avere più di una mano sul comando."
- "b: non fanno nulla": "Più semplice. Costo: un joystick collegato che non risponde."

**Risposta:** "b: non fanno nulla"

## Domanda 5 (header "Prova")
**Testo posto:** "R0578: come provi i due giocatori sulla scheda? Finora sulla scheda è stato provato solo il Competition Pro; per questa prova servono due joystick USB insieme."

**Opzioni:**
- "a: procuro un secondo joystick (Recommended)": "La prova vede due giocatori veri, con e senza mouse. Costo: la prova si sposta a quando hai il joystick; se è un altro Competition Pro, due uguali sullo stesso hub non sono mai stati provati."
- "b: provo col joystick che ho": "Sulla scheda solo giocatore 1 e mouse; il giocatore 2 lo provo sul PC. I due giocatori veri restano un rischio aperto annotato (come R-USB-PAD-REAL); chiudere così è una tua decisione."

**Risposta:** "b: provo col joystick che ho"

## Note del coordinatore (senza interpretare le risposte)
- **D4 b:** dal terzo joystick in poi, senza mouse, i joystick non fanno nulla. **Domanda aperta per il Gate 1:** col mouse collegato (D3 a: "tutti i joystick sono sulla seconda porta, sommati, come oggi"), i joystick si sommano tutti, e la D4 non si applica. Lo dice il testo posto ("Vale quando il mouse non c'è; col mouse vale la tua risposta precedente").
- **D5 b:** i due giocatori su joystick veri restano un rischio aperto annotato, R-USB-TWOPAD-REAL, nuovo. La seduta prova sulla scheda solo il giocatore 1 e il mouse; il giocatore 2 si prova sul PC.
- **D1 a:** il file `kernel8-r0575-shipped.img` resta identico. Se un'immagine Pico viene ricompilata dal codice nuovo, deve dimostrarsi uguale: è un obbligo del Gate 1, nota alla domanda 1a di `domanda.md`.
