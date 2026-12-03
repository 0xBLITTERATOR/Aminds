# R0578 — la domanda di ratifica (2026-12-03)

È la versione finale di `domanda_ratifica.txt`, corretta con il controllo
indipendente `question_check_ratifica_fresh.txt`: i FAIL F1-F7 e la nota
sull'opzione b.

## Dove siamo

La specifica è stata letta tre volte, ogni volta da un revisore nuovo che non l'aveva scritta:
- **giro 1:** bocciata (1 difetto bloccante, 5 gravi);
- **giro 2:** promossa con correzioni (1 grave);
- **rilettura finale:** promossa con correzioni minori, nessun altro giro richiesto.

Le tue risposte (D1 a, D2 a, D3 a, D4 b, D5 b) e quella sul terzo joystick sono rispettate. Il Gate 2 ha cambiato il funzionamento interno, non quello che vedi: ha tolto la ripetizione ogni secondo (N5) e ha aggiunto la correzione N8.

## Cosa ratifichi

La specifica `specs/usb_two_players.txt` alla revisione 4, i sei emendamenti agli ADR (ADR-0034 A3, ADR-0093 A3, ADR-0090 A7, ADR-0068 A3, ADR-0086 A7, ADR-0069 A2) e otto scelte di progetto, in parole semplici:

- **N1:** il giocatore 2 viaggia dentro i messaggi che esistono già, usando due bit finora inutilizzati. Non serve un tipo di messaggio nuovo e il programma del Pico non cambia.
- **N2:** un'opzione nuova, `AMINDS_USB_PAD2`, accesa nell'immagine spedita e nelle altre immagini USB. Tutte le altre immagini, compresa quella del Pico, restano identiche byte per byte, e una prova lo dimostra. Con l'opzione spenta si riottiene l'immagine di R0577 byte per byte.
- **N3:** l'ordine dei giocatori è l'ordine in cui colleghi i joystick.
- **N4:** il mouse vince anche dentro la macchina. Quando si collega, il giocatore 2 si spegne, ma non ogni volta che il mouse si riannuncia (lo fa una volta al secondo).
- **N5:** ritirata. La ripetizione ogni secondo del segnale "giocatore 2 collegato" è stata tolta.
- **N6:** il controllo che confronta la macchina con quella di riferimento tiene conto del giocatore 2 solo quando c'è. Senza giocatore 2 il risultato è identico a quello di R0577.
- **N7:** quando i giocatori cambiano, i segnali partono in un ordine che non fa mai comparire lo stesso joystick su due porte. C'è un'eccezione accettata: se un cambio era rimasto in sospeso e riattacchi il joystick, può succedere per un fotogramma. I segnali partono tutti insieme solo se c'è posto per tutti, altrimenti partono poco dopo.
- **N8:** è la correzione del caso raro trovato nella seconda lettura. Il Pi tiene nota di quando non è sicuro che il segnale del giocatore 2 sia arrivato, e lo ripete.

Le conseguenze per te, in parole semplici, sono in `docs/gate2/ratification_notes.txt`:
- staccare e riattaccare il joystick del giocatore 1 scambia i due giocatori;
- senza mouse, il secondo joystick sta sulla porta che il Workbench legge come mouse;
- all'accensione l'ordine dei joystick lo decide l'hub;
- la scheda prova solo il giocatore 1 e il mouse;
- con il Pico si gioca ancora in uno.

## Dopo la ratifica

- **Gate 3 (Opus):** prima scrivo le prove, poi il codice, poi le prove di identità delle altre immagini e la verifica completa.
- **Seduta (tua, un solo avvio):** immagine `kernel8-r0578-f`, log `r0578_s5_f.log`. Servono il Competition Pro collegato prima di dare corrente, il mouse e il ricevitore della tastiera. La scheda prova il giocatore 1 e il mouse con il codice nuovo; il giocatore 2 si prova sul PC.
- **Congelamento:** l'immagine spedita diventerebbe `kernel8-r0578-shipped.img`. L'ordine dei ritorni indietro lo fissi tu al congelamento.

## Domanda (come posta)

"R0578: ratifichi la specifica (revisione 4), i sei emendamenti agli ADR e le scelte N1-N8? Le tue risposte sono rispettate, e l'ultima delle tre letture non ha trovato blocchi."

- **"a: ratifico (Recommended)":** "Poi scrivo il codice; la seduta è un solo avvio con il joystick che hai; il giocatore 2 si prova sul PC."
- **"b: ratifico, ma cambia qualcosa":** "Dimmi cosa: una conseguenza (per esempio 'ognuno tiene la sua porta') o una delle scelte N1-N8. La specifica torna a una revisione e a una rilettura prima del codice."
- **"c: non ora":** "Niente codice e niente scheda; la release resta ferma con la specifica alla revisione 4."
