R0576 (Native USB Input, R-USB-OTHERPAD) - Gate 1: le domande per Francesco
============================================================================

Contesto in breve. Hai deciso: nessun altro pad adesso, si prova sul PC con le carte d'identita' standard e con quelle registrate, e sulla scheda solo con il Competition Pro
(D1 b); contano i joystick e i gamepad HID, non Xbox/XInput (D2 a); tutti i joystick comandano la seconda porta, sommati, il mouse resta alla prima (D3 a); i primi due
pulsanti (D4 a). Le specifiche e le due bozze di emendamento (ADR-0090 A5 e ADR-0093 A2) sono scritte su questa base e vanno alla revisione cieca (Gate 2), poi le ratifichi tu.
Il ricevitore della tastiera (3151:4011) ha due interfacce di cui non conosciamo ancora il contenuto: le leggeremo dal log della seduta S3b di R0574 e la regola che le decide
e' gia' scritta (conta quello che l'interfaccia dichiara di essere: mouse, tastiera e telecomando restano fuori). Quella parte non ti viene chiesta. Restano due scelte che sono tue.

Domanda 5. Quanto bisogna spingere uno stick analogico perche' conti come una direzione?
(E' la domanda del round 2 di Gate 0, con un fatto in piu' sul costo di cambiarla.)
Oggi (la tua regola del 3 ottobre) uno stick conta come direzione quando e' nell'ultimo quarto della corsa totale a ciascun estremo: su un asse da 0 a 255 sono i valori
fino a 63 e da 192 in su, cioe' circa a meta' strada fra il centro e il bordo. Il Competition Pro non risente di nessuna scelta qui: i suoi assi mandano solo gli estremi e il centro.
Il numero e' scritto dentro il codice di lettura condiviso con il Pico: cambiarlo vuol dire o modificare quel codice (cambia anche il Pico), o scrivere sul Pi una seconda copia della regola.
- "a: come oggi, a meta' strada fra il centro e il bordo (Recommended)": nessuna modifica; e' la tua regola. Costo: un pad analogico con il centro sporco, che riposa fuori centro
  piu' di cosi', terrebbe premuta una direzione. Sulla scheda non c'e' nessun pad di questo tipo, quindi oggi non si vedrebbe.
- "b: piu' sensibile: a un quarto di strada dal centro": scatta prima (su 0..255, fino a 95 e da 160 in su). Costo: serve una modifica al codice condiviso o una seconda copia sul Pi, e piu' rischio
  di direzioni tenute premute da un pad stanco; senza un pad che lo richieda non c'e' nulla da misurare. Vale lo stesso patto della Domanda 6 (ADR-0034 A2.3): cambiare il codice condiviso cambia il Pico.
- "c: meno sensibile: a tre quarti di strada dal centro": bisogna spingere quasi a fondo (su 0..255, fino a 31 e da 224 in su). Stesso costo di b sul codice (lo stesso patto della Domanda 6), e un pad con corsa corta potrebbe non arrivarci mai.

Domanda 6. Come correggo i difetti del codice di lettura dei descrittori, condiviso con il Pico?
Il codice che legge la carta d'identita' del joystick (il descrittore) e' lo stesso per il Pi e per il Pico. Ho trovato questi difetti: (1) prende per joystick anche il descrittore di un mouse
(provato sul PC); (2) se la carta d'identita' descrive due tipi di rapporto, mescola i campi dei due (provato sul PC), e se lo stesso numero di rapporto compare due volte, riparte da capo; (3) ignora le istruzioni "salva/ripristina" dello standard e
salta male un tipo raro di istruzione lunga (letto nel codice: l'esempio dello standard funziona solo perche' i campi stanno prima); (4) sul Pico, un altro oggetto letto mentre un joystick
e' collegato puo' mettere a tacere il joystick (letto nel codice; non e' mai successo: nessuno ha collegato insieme ricevitore e joystick sul Pico). Questo difetto sta nel programma del Pico (main.c), non nel codice condiviso. Per il Pi servono tutte e quattro le correzioni.
- "a: un pezzo nuovo solo per il Pi; il codice condiviso e il Pico non cambiano (Recommended)": il Pi guarda prima che cosa dichiara di essere l'interfaccia (joystick o gamepad), poi
  passa al codice condiviso, che resta com'e', una versione ripulita della carta d'identita'. Dove il codice condiviso e' gia' giusto il Pi legge esattamente come il Pico (lo dimostrera' un test, che scriveremo dopo la tua ratifica).
  Rispetta il patto ratificato (ADR-0034 A2.3: il programma del Pico non si riprogramma; per questa milestone lo leggo cosi'): i file condivisi restano una copia sola. Costo: il Pico resta con i suoi difetti finche' non lo riprogrammi
  (in questa milestone non si fa), e Pi e Pico leggono in modo diverso quei pochi casi; e' un pezzo di codice in piu' da mantenere.
- "b: correggere il codice condiviso": una sola copia, e il Pico guarirebbe alla prossima riprogrammazione dai difetti (1)-(3); il (4) sta nel programma del Pico e richiederebbe di toccare anche quello. Costo: tocca il patto ratificato (ADR-0034 A2.3: lo spostamento dei file condivisi
  non cambia il comportamento e il Pico non si riprogramma; per questa milestone lo leggo cosi'); cambia un'uscita o un tipo che usa anche il firmware del Pico, e il firmware che costruiremmo non sarebbe piu' lo stesso;
  un joystick che oggi funziona sul Pico potrebbe comportarsi in modo diverso; le bozze vanno riscritte e la revisione cieca rifatta per quelle parti.
