R0576 (Native USB Input, R-USB-OTHERPAD) - Gate 2: le domande per Francesco
===========================================================================

Contesto in breve. La revisione cieca (Gate 2) ha fatto due giri e ha trovato in tutto ventidue punti da correggere nelle bozze (docs/gate2/response_1.md e response_2.md). Li ho applicati; due aspettano la tua risposta (la 7 e la 9) e un terzo e' un limite che ho applicato e che ti dico (la 8).
Le tre domande toccano cio' che avevi deciso: la 7 e la 8 la D3 a ("qualunque pad tu colleghi funziona, anche piu' di uno"), la 9 la D2 a ("una croce o due assi X/Y"). Il testo e' gia' scritto sulla risposta che raccomando: se rispondi diversamente,
rivedo solo quelle parti. Le tue risposte D1 b, D2 a, D3 a, D4 a, D5 a e D6 a restano come le hai date, salvo questi tre punti. Non ti chiedo nulla sul ricevitore della tastiera: se il log di S3b mostrasse che una sua interfaccia e' un joystick,
la release tornerebbe da te con una domanda sola, prima di costruire qualunque immagine.

Domanda 7. Un adattatore USB con DUE joystick su un solo cavo: li faccio funzionare tutti e due?
Alcuni adattatori (due prese joystick, un solo cavo USB) si presentano al Pi come un solo dispositivo con due joystick dentro (lo standard HID lo ammette; non ho visto un adattatore cosi', e' dedotto dallo standard). La prima bozza ne guidava solo il primo e ignorava gli altri
(registrato come limite). La revisione cieca ha notato che questo e' piu' stretto di quello che hai deciso con la D3 a ("qualunque pad tu colleghi funziona, anche piu' di uno"), e che non te lo avevamo chiesto.
- "a: li guido tutti, ognuno col suo numero di rapporto, sommati come due joystick separati (Recommended)": rispetta le tue parole per intero; i joystick dell'adattatore comandano la seconda porta dell'Amiga come un giocatore solo
  (due giocatori restano una release a parte, R-USB-TWOPLAYER). Costo: un po' piu' di progetto e di test; in tutto fino a 8 joystick insieme, contando anche gli altri pad collegati (ogni joystick e' riconosciuto dal numero che il pad mette all'inizio del suo
  messaggio): un adattatore con 8 joystick riempie da solo tutti gli 8 posti, e con lui collegato non si monta nessun altro pad, nemmeno il Competition Pro. La lettura della descrizione si fa una volta sola, al collegamento: per un pad normale costa pochi
  millesimi di millisecondo, per un adattatore con 8 joystick circa 0,5-1,4 millisecondi (una stima, non una misura: la misura la fa la scheda e il log la scrive); se la descrizione e' molto strana (tanti numeri di rapporto che non servono) la lettura si ferma dopo 8 tentativi
  e il log lo dice (verdetto "long"). Una seconda verifica ristretta di questa parte prima della tua ratifica; sulla scheda non c'e' niente di nuovo da provare (non hai un adattatore cosi': si prova solo sul PC, come deciso con la D1 b).
- "b: solo il primo, gli altri ignorati e registrati (R-USB-PAD-MULTICOLL)": come nella prima bozza; progetto e test piu' piccoli. Costo: il secondo joystick di un adattatore a due prese non fa niente (il log lo dice); chi lo vuole dovra' aspettare una release dopo;
  restringe la D3 a. Per te non cambia nulla finche' non ne colleghi uno.

Domanda 8. Un pad che manda messaggi piu' lunghi di un pacchetto USB: lo faccio funzionare ora?
Un pad manda il suo stato in messaggi; se un messaggio e' piu' lungo di un pacchetto USB (8 byte per i pad lenti, 64 per i veloci; esistono pad con pacchetti fino a 1.024 byte, ma rifiuto comunque i messaggi sopra 64 byte, perche' ne copio 64) arriva in due o piu' pezzi.
Il codice di ricezione di R0574, se guidasse un pad cosi', leggerebbe ogni pezzo come un messaggio intero e potrebbe leggere un tasto o una direzione che nessuno ha premuto (dedotto dal codice, non provato su un pad: oggi nessun pad generico viene guidato). Conta anche il messaggio di una parte
del dispositivo che non usiamo (per esempio una parte per il fornitore o per i LED): i suoi pezzi verrebbero letti come messaggi del joystick, per questo guardo la lunghezza di TUTTI i messaggi del dispositivo, non solo di quello del joystick. Non so quanti pad veri siano fatti cosi'; sulla scheda non ce ne sono.
- "a: lo rifiuto in modo visibile e lo annoto (R-USB-PAD-MULTIPKT) (Recommended)": il pad non viene guidato, il log dice perche' (verdetto "multipkt" e il numero del messaggio lungo), e una release dopo potra' rimontare i pezzi se un pad tuo lo richiede.
  Nessun tasto fantasma; il modo in cui R0574 riceve i messaggi non cambia. Costo: quei pad non funzionano ancora. Attenzione: e' un limite in piu' su "qualunque pad funziona" (D3 a), e piu' largo di quanto sembri, perche' rifiuta anche un pad il cui messaggio lungo e' di una parte che il joystick non usa.
- "b: rimonto i pezzi gia' in R0576": anche quei pad funzionerebbero. Costo: serve codice nuovo nel pezzo di R0576 che gestisce i pad (un deposito per ogni porta USB, la lunghezza dei messaggi di ogni numero di rapporto, il riallineamento dopo una pausa o uno scollegamento),
  i suoi test e una nuova revisione cieca stretta per quelle parti; il modo in cui R0574 riceve i messaggi non cambia (e' R0576 che rimonta i pezzi, dopo averli ricevuti). Senza un pad che lo richieda non c'e' niente da provare sulla scheda.

Domanda 9. Un pad con la croce fatta di quattro tasti direzione, non di un "cappello" (hat) o di due assi: lo faccio funzionare?
Con la D2 a hai scelto joystick e gamepad HID con "una croce o due assi X/Y e almeno due pulsanti". Io ho letto "croce" come l'interruttore a cappello (hat), come fa il Pico oggi, e non te l'avevo detto. Alcuni pad dichiarano la croce in altro modo: con i quattro tasti direzione dello standard
(D-pad, usi 0x90-0x93) o con quattro pulsanti normali. Oggi questi pad vengono rifiutati e annotati (verdetto "struct"), come fa il Pico. Dai pulsanti normali non si capisce quali siano la croce (quattro tasti croce e quattro tasti di fuoco sono uguali nella descrizione),
quindi solo i tasti direzione dello standard si potrebbero guidare. Non c'e' nessun pad di questo tipo tra i tuoi (D1 b) e nessuna descrizione di questo tipo in nessun log.
- "a: croce vuol dire hat o due assi; gli altri pad sono rifiutati e annotati (R-USB-PAD-DPAD) (Recommended)": niente codice nuovo, il lettore e il decoder condivisi non cambiano (D5 a, D6 a). Costo: un pad con i tasti direzione dello standard non si muove (il log dice "struct"):
  e' un limite in piu' su "una croce" (D2 a), finche' una release dopo non lo aggiunge, con un pad vero da cui leggere la mappa.
- "b: guido anche i tasti direzione dello standard (0x90-0x93)": quel pad funziona. Costo: ne il lettore della descrizione ne il decoder condivisi conoscono quei quattro bit: serve o un secondo decoder solo per il Pi (codice nuovo, test nuovi, nuova revisione cieca stretta; il Pi e il Pico
  leggerebbero lo stesso pad in modo diverso) o cambiare i pezzi condivisi (e allora cambia anche il Pico, contro la D6 a); senza un pad vero non si puo' provare che la mappa sia giusta. I pad con quattro pulsanti normali restano rifiutati comunque.
