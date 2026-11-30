R0576 (Native USB Input, R-USB-OTHERPAD) - Gate 2: le domande per Francesco
===========================================================================

Contesto in breve. La revisione cieca (Gate 2) ha trovato dodici punti da correggere nelle bozze; li ho applicati tutti (docs/gate2/response_1.md). Due di questi toccano cio' che avevi
deciso, e il testo e' gia' scritto sulla risposta che raccomando: se rispondi diversamente, rivedo solo quelle parti. Le tue risposte D1 b, D2 a, D3 a, D4 a, D5 a e D6 a restano
come le hai date. Non ti chiedo nulla sul ricevitore della tastiera: se il log di S3b mostrasse che una sua interfaccia e' un joystick, la release tornerebbe da te con una domanda sola, prima di costruire qualunque immagine.

Domanda 7. Un adattatore USB con DUE joystick su un solo cavo: li faccio funzionare tutti e due?
Alcuni adattatori (due prese joystick, un solo cavo USB) si presentano al Pi come un solo dispositivo con due joystick dentro. La prima bozza ne guidava solo il primo e ignorava gli altri
(registrato come limite). La revisione cieca ha notato che questo e' piu' stretto di quello che hai deciso con la D3 a ("qualunque pad tu colleghi funziona, anche piu' di uno"), e che non te lo avevamo chiesto.
- "a: li guido tutti, ognuno col suo numero di rapporto, sommati come due joystick separati (Recommended)": rispetta le tue parole per intero; i due joystick dell'adattatore comandano
  la seconda porta dell'Amiga come un giocatore solo (due giocatori restano una release a parte, R-USB-TWOPLAYER). Costo: un po' piu' di progetto e di test (un cavo puo' avere fino a 8 joystick, ognuno
  riconosciuto dal numero che il pad mette all'inizio del suo messaggio), una seconda verifica ristretta di questa parte prima della tua ratifica; sulla scheda non cambia niente (non hai un adattatore
  cosi': si prova solo sul PC, come deciso con la D1 b).
- "b: solo il primo, gli altri ignorati e registrati (R-USB-PAD-MULTICOLL)": come nella prima bozza; progetto e test piu' piccoli. Costo: il secondo joystick di un adattatore a due prese non fa niente
  (il log lo dice); chi lo vuole dovra' aspettare una release dopo. Per te non cambia nulla finche' non ne colleghi uno.

Domanda 8. Un pad che manda messaggi piu' lunghi di un pacchetto USB: lo faccio funzionare ora?
Un pad manda il suo stato in messaggi; se un messaggio e' piu' lungo di un pacchetto USB (8 byte per i pad lenti, fino a 64 per gli altri) arriva in due o piu' pezzi. Oggi il codice legge ogni pezzo come un
messaggio intero e puo' leggere un tasto o una direzione che nessuno ha premuto (la revisione cieca l'ha mostrato sul codice). Non so quanti pad veri siano fatti cosi'; sulla scheda non ce ne sono.
- "a: lo rifiuto in modo visibile e lo annoto (R-USB-PAD-MULTIPKT) (Recommended)": il pad non viene guidato, il log dice perche' (verdetto "multipkt"), e una release dopo potra' rimontare i pezzi se un pad
  tuo lo richiede. Costo: quei pad non funzionano ancora. Nessun tasto fantasma, nessun codice di altre release toccato.
- "b: rimonto i pezzi gia' in R0576": anche quei pad funzionerebbero. Costo: bisogna cambiare il modo in cui il codice di R0574 (gia' ratificato, non ancora unito) riceve i messaggi dalla porta USB,
  cioe' un meccanismo nuovo in una release che non e' questa; nuova revisione cieca per quelle parti, e R0576 dipende da una modifica di R0574. Senza un pad che lo richieda non c'e' niente da provare sulla scheda.
