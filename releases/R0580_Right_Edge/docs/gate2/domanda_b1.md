# R0580 — Gate 2, round 1: la domanda B1 per Francesco

Versione finale del 2026-12-04. Corregge la bozza `domanda_b1.txt` con il controllo
indipendente `question_check_b1.txt`. Il controllo ha verificato 56 affermazioni: 45 vere, 5 FAIL, 6 vere ma
scritte in modo impreciso, 0 senza fonte. Tutte le cifre si riproducono.

Sono applicate tutte le correzioni:
- **F1:** "fra le due scelte", con i quattro giochi ed Eon nella versione breve;
- **F2:** le lettere di Toki tagliate oggi;
- **F3:** fino a 32 punti;
- **F4:** lo scarto di un punto;
- **F5:** l'altezza della striscia;
- **W1–W6:** il codice degli emulatori letto e non fatto girare; 8.785 schermate; WinUAE :3811-3833; le stelle di Turrican; il punto va alla ratifica; "i primi dati".

La domanda e le opzioni sono quelle della sezione 3 del controllo, parola per parola. La raccomandazione resta a: il
controllo la trova sostenuta dalle prove, più di quanto la bozza argomentasse.

---

## Versione breve (AskUserQuestion)

**Domanda:**
"R0580: sulle righe in cui la finestra resta aperta oltre il bordo destro, dove comincia l'immagine a sinistra? Per far vedere il lato destro di State of the Art (a R0579 hai adottato come ipotesi la spiegazione degli emulatori) quelle righe restano aperte anche dopo la fine. Il revisore ha visto che così si aprirebbe anche il bordo sinistro: in Turrican comparirebbero degli sprite nel bordo sinistro, che oggi non si vedono e che i due emulatori, secondo il loro codice (letto, non fatto girare), non mostrano. Questo lo chiudo con tutte e due le scelte, come fanno loro (te lo porto da ratificare con il resto). Resta un dettaglio: gli emulatori fanno cominciare l'immagine dai primi dati che arrivano sulla riga, che a volte arrivano PRIMA del bordo sinistro scritto dal programma; oggi la macchina comincia sempre dal bordo scritto. Ho provato 24 titoli sul PC: fra le due scelte cambia qualcosa solo in Toki e Turrican, e solo nelle schermate dei gruppi che hanno copiato il dischetto, prima del gioco. In Toki oggi mancano a sinistra le prime 3-4 lettere delle scritte ('WITH' si legge 'TH', 'WORKING VERSION' si legge 'ORKING VERSION'); in Turrican è qualche stella del cielo stellato, un punto appena a sinistra del bordo. State of the Art, Capricorn One, Workbench e Spooky Town sono identici con le due scelte; la seduta non cambia. Con tutte e due le scelte, come in State of the Art, ricompare il lato destro anche in Arkanoid, Tek, Turrican e Toki, ed Eon perde un punto in una schermata."

**Opzioni:**
- **"a: come gli emulatori (Recommended)"**: "L'immagine comincia dai primi dati della riga, come in WinUAE e vAmiga secondo il loro codice. In Toki le scritte si vedono quasi intere (a qualche riga manca ancora la prima lettera); in Turrican qualche stella in più a sinistra. È la spiegazione che hai adottato, presa intera: su quelle righe resta solo uno scarto di un punto, scritto nel registro. Nessun costo in più."
- **"b: il bordo sinistro come oggi"**: "Il bordo sinistro resta dove lo scrive il programma, su tutti i titoli: nessun titolo cambia a sinistra. In Toki le scritte restano tagliate a sinistra come oggi; Turrican come oggi. Ci allontaniamo dagli emulatori su quei punti, e lo scrivo nel registro (la prova su un A500 vero lo deciderebbe). Nessun costo in più."

---

## Versione estesa (corretta)

### Cosa ha trovato il revisore

Per far continuare l'immagine dopo la fine della riga, la finestra dell'immagine ora funziona come un interruttore:
- si accende al bordo sinistro scritto dal programma;
- si spegne al bordo destro scritto dal programma.

Se il bordo destro è scritto oltre la fine della riga (State of the Art lo fa), l'interruttore non si spegne. È questo che fa continuare l'immagine, come nei due emulatori.

Ma allora la riga dopo comincia già accesa, e il bordo sinistro scritto dal programma non conta più: tutto il bordo sinistro diventerebbe immagine.

I due emulatori hanno una seconda regola, che nella revisione 2 non avevo messo: la riga si apre solo quando arrivano i primi dati della sua immagine. Lo dice il loro codice, che ho letto ma non fatto girare. Senza questa regola, in Turrican comparirebbero pezzi di sprite nel bordo sinistro che oggi non si vedono: circa 5.500 punti in tutto, su quasi mille schermate.

### Cosa faccio con tutte e due le scelte

Non è una domanda: te lo porto da ratificare con il resto (punto 11).

Sulle righe che restano accese oltre la fine, il bordo sinistro torna chiuso dopo la striscia destra, come oggi e come negli emulatori. I pezzi di sprite di Turrican non compaiono, né con a né con b.

Sulle righe normali non cambio niente. Gli emulatori la seconda regola la usano anche lì, ma da noi farebbe sparire degli sprite che oggi si vedono vicino al bordo sinistro, in 10 dei 24 titoli provati. Non lo propongo in questa release; resta scritto nel registro.

### La scelta

Su quelle righe, l'immagine comincia dai primi dati o dal bordo scritto?

Spesso i primi dati arrivano poco prima del bordo scritto. In quel tratto di solito c'è solo il colore di fondo, e allora le due scelte danno la stessa immagine. In due giochi, invece, c'è qualcosa da vedere.

**Toki.** Succede nelle schermate del gruppo che ha copiato il dischetto, prima del gioco: 446 schermate su 9.000, a tratti fra la 531 e la 1.232 e poi fra la 3.272 e la 3.292.
- Oggi mancano a sinistra le prime 3-4 lettere di ogni riga di testo: "WITH" si legge "TH", "WORKING VERSION" si legge "ORKING VERSION".
- Con a compare una striscia larga fino a 32 punti, alta quanto tutta l'immagine dell'introduzione, e le scritte si vedono quasi intere (a qualche riga manca ancora la prima lettera).
- Con b la striscia resta nera, come oggi.

**Turrican.** Succede in 825 schermate su 7.500.
- Con a si vede qualche stella del cielo stellato dell'introduzione (schermate 211-1.201): un punto per riga, su poche righe, appena a sinistra del bordo.
- Con b non c'è, come oggi.

In tutti gli altri 22 titoli le due scelte danno esattamente la stessa immagine.

### Cosa resta uguale con a e con b

- **State of the Art:** 8.785 schermate su 12.800 cambiano sullo schermo, solo nella striscia destra. La sinistra resta com'è.
- **Capricorn One, Workbench 1.3, Spooky Town:** identici a oggi.
- **La seduta:** è la stessa. In State of the Art non vedresti differenze fra a e b.
- **Il costo:** un byte in più nello stato di Denise, uguale nelle due scelte.

### Altro che ho trovato provando i 24 titoli

Questo non chiede una risposta. Avevo promesso che ogni differenza fuori da State of the Art sarebbe tornata a te.

- **Il lato destro ricompare anche in quattro giochi:**
  - Arkanoid: 4.494 schermate su 7.750;
  - Tek: 2.659 su 3.000;
  - Turrican: 982 su 7.500;
  - Toki: 422 su 9.000.

  È lo stesso effetto di State of the Art, con a e con b.
- **Eon:** in una sola schermata (la 3.055) sparisce un punto isolato a destra. Il programma sposta il bordo destro più a destra quando la finestra di quella riga si è già chiusa. Oggi la macchina la riapre e mostra un punto colorato; l'interruttore, come nei due emulatori, la lascia chiusa. Succede con a e con b.

### Perché raccomando a

Con a, su quelle righe la macchina fa quello che fanno i due emulatori, a parte uno scarto di un punto, scritto nel registro. È la spiegazione che hai scelto a R0579, presa intera. Ed è anche quella che fa leggere le scritte di Toki, che oggi sono tagliate.

Anche b ha un suo merito: nessun bordo sinistro cambia, su nessun titolo, e Toki e Turrican non hanno immagini di riferimento. Ma terrei un bordo che nessuna delle due fonti sostiene, solo perché è quello di oggi.

Toki e Turrican non sono nella seduta, quindi nessuna delle due scelte costa qualcosa in più. Se un giorno arriva la prova su un A500 vero, una banda del dischetto di prova decide anche questo punto (banda 4d del registro).

Le fonti di ogni cifra sono nella tabella FONTI di `domanda_b1.txt`, con questa sola correzione: per WinUAE la fonte 1 è drawing.cpp:3811-3833. Le verifiche sono in `question_check_b1.txt`.
