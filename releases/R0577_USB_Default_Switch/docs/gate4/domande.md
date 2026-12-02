R0577 - Gate 4 (seduta S3, avvio 1): le domande per Francesco dopo la lettura del log
=====================================================================================
Che cosa dice il log dell'avvio 1, in breve: tutto il resto e' sano (nessuna riga FAIL). La regola L regge (11 finestre fino al menu, nessuna oltre -5.000 us). Il menu F12 si apre con la
tastiera USB; le tre scelte e i riavvii sono in ordine; lo scambio in DF1 e' completo; la spia del Caps Lock e' confermata. Tastiera, mouse e Competition Pro sono sani; le due interfacce
del ricevitore sono "notjoy". L'avvio pero' NON VALE: Bubble Bobble non e' partito (q13 "no") e quindi il minuto di gioco, lo stacco del joystick (passo g) e l'attesa finale non ci sono.
Perche' Bubble Bobble non parte: NON e' l'USB. Sul PC, senza USB, Bubble Bobble con DF1 collegato si blocca sulla schermata del titolo; senza DF1 arriva a "PRESS 1 OR 2 TO PLAY".
Sulla scheda si vede lo stesso: il caricamento si ferma e il gioco non prende mai il controllo (a S4, senza DF1, lo prendeva). Ho provato sul PC otto giochi del tuo elenco, con DF1 e
senza: Bubble Bobble e Bomb Jack cambiano con DF1; XENON arriva al suo menu di gioco con le immagini identiche byte per byte con DF1 e senza (gli altri sono ancora alle intro dei
cracker dopo 80 secondi, quindi la prova dice meno per loro). Non so ancora se un A500 vero con un drive esterno si comporta allo stesso modo o se e' un difetto del nostro drive esterno.
Non e' una novita' di P6: l'immagine di serie di oggi, con drives.txt "external 1", fa lo stesso.

Domanda 1. Come rifaccio l'avvio 1?
- "a: rifaccio l'avvio 1 intero con XENON.ADF al posto di Bubble Bobble, poi l'avvio 2 (Recommended)": la stessa immagine, gli stessi passi e le stesse domande; cambia solo il gioco
  del passo f (XENON.ADF, che e' gia' sulla scheda). Poi, nella stessa visita, l'avvio 2. Costo: circa 30 minuti in tutto (avvio 1 circa 20 minuti, avvio 2 circa 10); il foglio cambia
  in un punto (il nome del gioco); sul PC XENON e' provato con DF1 solo fino al suo menu, non mentre si gioca.
- "b: prima capisco perche' Bubble Bobble non parte con DF1, poi rifaccio l'avvio 1 con Bubble Bobble": la seduta aspetta un'indagine (le fonti sul drive esterno dell'A500 e il
  nostro modello del drive). Costo: la seduta slitta di giorni e l'indagine potrebbe non arrivare a una risposta sicura.

Domanda 2. Il blocco di Bubble Bobble con DF1 collegato: quando lo indago?
- "a: lo registro come rischio della milestone External Drives e lo indago dopo P6, in una release a parte (Recommended)": una riga nuova del registro (R-XD-GAMEHANG) con la
  prova del PC; P6 non aspetta, perche' il comportamento e' gia' quello dell'immagine di serie di oggi con un drive esterno. Costo: fino a quella release, un gioco che non parte con
  DF1 collegato lo scopri usando la macchina; staccare DF1 (togliere la riga "df1" da drives.txt) lo fa ripartire, come mostra il PC.
- "b: lo indago prima del congelamento di P6": P6 si congela solo dopo l'indagine. Costo: P6 slitta; l'immagine di serie resta quella di oggi fino ad allora.
(Se rispondi 1 b, la domanda 2 e' gia' decisa: l'indagine viene prima.)
