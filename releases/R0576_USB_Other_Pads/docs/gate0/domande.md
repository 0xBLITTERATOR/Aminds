R0576 (Native USB Input, R-USB-OTHERPAD) - Gate 0: le domande per Francesco, round 1
====================================================================================

Contesto in breve. Il 26 novembre hai scritto: "vorrei che alla fine funzionino tutti i joystick usb standard". Oggi, sulla Pi 4, con la release R0574 (non ancora
unita a main: la seduta S3b e' stasera) funziona solo il Competition Pro. R0576 fa funzionare gli altri: il programma legge la "carta d'identita'" di ogni joystick
(il descrittore, che dice dove sono la croce, gli assi e i pulsanti) e da quella capisce come usarlo, come fa oggi il Pico. Il Competition Pro non cambia. Il Pico non viene
riprogrammato. Le domande sono solo quelle che puoi decidere tu; il resto (come si fa) lo decido io e lo scrivo nelle specifiche, che ratifichi prima di qualunque codice.
Un'altra domanda (la soglia degli stick analogici) e' in fondo, per il round 2, e non ti viene chiesta adesso.

Domanda 1. Quali joystick e pad vuoi vedere funzionare?
- "a: ti scrivo marca e modello di quelli che ho (Recommended)": ogni pad che elenchi viene provato nella seduta sulla scheda, uno alla volta e collegato prima di accendere.
  Costo: un passaggio in piu' per ogni pad; per i pad con un interruttore di modo (per esempio "X/D" o "Android") mi dici in quale modo lo usi.
- "b: non ho altri pad adesso: basta provare con le carte d'identita' registrate": la release si prova sul PC con descrittori di esempio dello standard HID e con quelli che R0574
  scrive nel log (quelli del ricevitore), e sulla scheda solo con il Competition Pro. Costo: "tutti i joystick standard" resta non provato su pad veri; chiudere la milestone
  cosi' sarebbe una tua decisione.
- "c: ne procuro uno o due: dimmi che tipi servono": ti propongo una lista corta di tipi (per esempio un pad con croce a cappello, uno con la croce sugli assi X/Y, uno con stick
  analogico). Costo: la seduta slitta finche' non li hai.

Domanda 2. Che cosa conta come joystick "standard"?
- "a: joystick e gamepad HID, senza Xbox/XInput (Recommended)": qualunque dispositivo USB che si dichiara joystick o gamepad (nello standard HID sono gli Usage 4 e 5 della pagina
  Generic Desktop) e ha una croce o due assi X/Y e almeno due pulsanti. Il tuo Competition Pro si dichiara gamepad (Usage 5): la regola e' la stessa. Esclusi: i pad Xbox 360/One in
  modo XInput (non sono HID, usano un protocollo del costruttore), e tutto cio' che si dichiara mouse, tastiera o telecomando (come potrebbero essere le due interfacce del ricevitore 3151:4011: non le conosco ancora, le leggo dal log di stasera).
- "b: come a, e in piu' i pad Xbox/XInput": servirebbe un driver diverso per quella famiglia di pad; e' architettura nuova e una release a parte, e la milestone si chiuderebbe dopo.
- "c: come oggi sul Pico: qualunque cosa con croce o assi X/Y e due pulsanti, anche se non si dichiara joystick": la regola piu' larga. Costo: un'interfaccia di tipo mouse
  (ho provato sul PC un descrittore di mouse: la regola del Pico lo accetta come joystick) potrebbe essere scambiata per un joystick e prenderne il posto. Non consigliata.

Domanda 3. Piu' joystick insieme, o joystick e mouse?
Oggi il mouse e' alla prima porta (a sinistra) e il joystick alla seconda (a destra), e il protocollo fra Pi e Pico conosce un solo joystick (una sola parola di stato).
- "a: tutti i joystick comandano la seconda porta, sommati; il mouse resta alla prima (Recommended)": qualunque pad tu colleghi funziona, anche piu' di uno; il joystick risulta
  scollegato solo quando li stacchi tutti. Costo: due persone non possono avere due porte separate.
- "b: il primo joystick alla seconda porta, il secondo alla prima quando il mouse non c'e'": due giocatori. Costo: cambia il formato dei pacchetti che il Pico condivide (architettura
  nuova, una modifica all'ADR-0034 e una release a parte); con il mouse collegato la prima porta e' occupata.
- "c: un solo joystick alla volta: vale il primo collegato, gli altri non fanno nulla": il piu' semplice. Costo: un secondo pad collegato non fa niente.

Domanda 4. Quali pulsanti sparano?
Oggi: il primo pulsante che il pad dichiara e' il fuoco e il secondo e' il secondo pulsante dell'Amiga (quello dei giochi a due tasti); gli altri pulsanti non fanno nulla.
- "a: come oggi, i primi due pulsanti (Recommended)": nessuna novita' per il Competition Pro, gia' provato. Costo: su un pad con molti tasti solo i primi due contano.
- "b: come a, e tutti gli altri pulsanti sparano anch'essi (fuoco)": piu' comodo su pad con molti tasti. Costo: cambia anche il Competition Pro (R0574), che andrebbe riprovato sulla scheda.

------------------------------------------------------------------------------------
Round 2 (per il Gate 1, non ora; solo se vuoi cambiare l'abitudine di oggi)
Domanda 5. Quanto bisogna spingere uno stick analogico perche' conti come una direzione?
- "a: come oggi: a meta' strada fra il centro e il bordo (Recommended)": e' la tua regola del 3 ottobre ("un quarto della corsa totale" a ciascun estremo); un pad stanco che riposa
  fuori centro piu' di cosi' tiene premuta una direzione.
- "b: piu' sensibile: a un quarto di strada dal centro": scatta prima; costo: piu' rischio che un pad con il centro sporco tenga premuta una direzione.
- "c: meno sensibile: a tre quarti di strada dal centro": costo: bisogna spingere quasi a fondo.
