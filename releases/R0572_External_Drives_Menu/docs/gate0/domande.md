R0572 (External Drives P3) - Gate 0: le domande per Francesco
==============================================================

Contesto in breve. Il menu F12 avrà quattro schede, F1-F4 per DF0-DF3. Oggi F1-F4, a menu aperto, arrivano già al menu e vengono
ignorate; a menu chiuso vanno al gioco come sempre: non serve nessuna modifica all'input. La spia di ogni scheda è accesa quando il
motore di quel drive gira (come sull'A500, AHRM node018F) e lampeggia quando l'Amiga scrive su quel drive (il lampeggio è una nostra
aggiunta); si legge una volta per quadro e solo a menu aperto. P3 accende i drive esterni nell'immagine consegnata; la seduta resta
di quattro avvii, come hai scelto. Già deciso da te e non richiesto di nuovo: F1-F4 scelgono la scheda; un cambio disco alla volta;
quattro avvii in una seduta; "not connected" in inglese come gli altri testi del menu (come nella Roadmap che hai approvato).
Ricerca completa: releases/R0572_External_Drives_Menu/docs/gate0_research.md.


Domanda 1. Come si vede la riga delle schede?
- "a: scheda scelta in negativo, spia solo come forma (Recommended)": la scheda scelta ha i colori della barra del cursore; la spia
  è un piccolo floppy disegnato in tre forme (spento, acceso, scrittura) nei colori della riga. Costo: una piccola modifica al
  disegno del pannello (non alla riga dell'immagine).
- "b: solo testo, tra parentesi": la scheda scelta è scritta "[F2 DF1]". Costo: nessuna modifica al disegno; si nota meno.
- "c: negativo e spia arancione": come (a), con la spia accesa in arancione. Costo: più modifiche al disegno, e il colore della spia
  vera non è in nessuna fonte letta: sarebbe una scelta estetica.

Domanda 2. Il lampeggio di scrittura: che ritmo, e lo dichiariamo sul pannello?
- "a: veloce, senza legenda (Recommended)": cambia ogni 4 quadri (circa 6 volte al secondo) e continua per 8 quadri dopo l'ultima
  scrittura: scelto perché una traccia scritta per intero (circa 0,2 s) dia almeno due lampeggi. Che il lampeggio non sia dell'hardware lo dice l'ADR. Costo:
  la dichiarazione è solo nei documenti.
- "b: veloce, con legenda": lo stesso ritmo, e la riga di aiuto aggiunge una breve nota (per esempio "blink = write, not hardware").
  Costo: alcune caselle della riga di aiuto.
- "c: lento, senza legenda": cambia ogni 8 quadri, continua per 16. Costo: una scrittura breve dà meno lampeggi.

Domanda 3. Su quale scheda si apre il menu con F12?
- "a: sempre su DF0 (Recommended)": come oggi; DF0 è il drive che c'è sempre. Costo: per lavorare su DF1 serve ogni volta anche F2.
- "b: sull'ultima scheda usata": dalla seconda apertura in poi il menu torna dove l'avevi lasciato (dall'accensione). Costo: un dato
  in più nel menu; aprendo, la scheda mostrata può non essere DF0.

Domanda 4. Nella lista, un dischetto che è già in un altro drive va segnato?
- "a: sì, con "(in DF1)" accanto al nome (Recommended)": vedi prima di premere Invio che verrà rifiutato (un dischetto non può stare
  in due drive). Costo: il segno usa caselle della riga, e un nome molto lungo viene tagliato un po' prima.
- "b: no": la lista resta com'è; Invio su quel dischetto mostra il rifiuto nella riga di stato. Costo: lo scopri solo dopo Invio.

Domanda 5. Quando approvi il disegno dell'icona del floppy?
- "a: prima su un'anteprima dal PC, poi conferma alla seduta (Recommended)": ti mando l'immagine del pannello disegnata dal PC con le
  tre forme dell'icona; se va bene, alla seduta la guardi sul tuo schermo. Costo: un passaggio in più prima della seduta.
- "b: solo alla seduta, come per il font": la regola di oggi (ADR-0086 D5.3). Costo: se l'icona non va, va ridisegnata e riguardata,
  forse con un altro avvio.

Domanda 6. Alla seduta proviamo anche una scrittura su due drive (la riga R-XD-PERSIST)?
- "a: no, resta aperta (Recommended)": la regola "ogni drive scritto arriva sulla SD entro il suo quadro" viene provata sul PC in P2; resta da
  misurare solo quanto dura la pausa quando due dischetti vengono scritti per la prima volta dopo un po' di inattività. Non fa parte
  dell'accettazione. Costo: quella durata resta non misurata.
- "b: sì, con un avvio in più": drives.txt con due drive esterni e una copia sia su DF1 sia su DF2 (due dischetti di prova). Non si
  può fare dentro l'avvio 3, dove F3 deve leggere "not connected", né su DF0, che contiene il dischetto di Workbench in uso. Costo: un
  quinto avvio, una modifica in più della SD e un secondo dischetto di prova, contro la scelta dei quattro avvii.

Domanda 7. Dopo P3, compilare con i drive esterni spenti deve ridare l'immagine di oggi identica, byte per byte?
- "a: sì (Recommended)": anche il codice nuovo del menu sta dietro la stessa opzione; oltre al file di oggi, che resta il ritorno
  indietro, si può ricostruire l'immagine precedente dai sorgenti. Costo: il menu ha due forme nel codice finché una release
  successiva non toglie quella vecchia.
- "b: no, basta il file": l'opzione spenta compila ancora ma non promette l'identità; il ritorno indietro è il file
  kernel8-r0569-shipped.img. Costo: se quel file si perde, nessuna compilazione lo rifà uguale.
