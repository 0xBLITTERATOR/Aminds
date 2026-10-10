# R0536 Barrier Instrument — le domande per Francesco (riassunto in italiano)

Questo foglio riassume, in parole semplici, che cosa ti chiede l'ADR-0075 (revisione 3) e che cosa consiglio di rispondere. Il testo tecnico completo è in `docs/adr_0075.md` e in `specs/barrier_instrument.md`; qui non c'è nulla di nuovo, solo una traduzione per chi decide.

## In due parole: che cosa è R0536

R0536 costruisce e misura, dentro una sola immagine di prova (chiamata K-BAR), il "semaforo" con cui i core del Raspberry Pi 4 si aspettano a vicenda alla fine di ogni riga di schermo (la "barriera"). Serve a una sola cosa: capire quanto costa. Il verdetto "si va avanti sì o no con più core" non lo dà questa release: lo dà R0538. Nessuna immagine già in uso cambia di un solo byte quando l'opzione è spenta, e la macchina emulata non viene toccata.

## Com'è andata finora

La revisione indipendente (il secondo controllo "alla cieca", tentativo 2) ha dato **PASS con condizioni**: nessun difetto bloccante, tre condizioni da sistemare prima della tua ratifica. Le ho sistemate tutte nella revisione 3, senza cambiare il progetto:

- **C-A**: un test non era abbastanza severo (non si accorgeva di un certo errore) e alcune frasi promettevano più di quanto il test dimostrasse. Ora il test è più rigoroso, c'è un "controllo positivo" che deve sempre far scattare l'allarme (e lo fa: 20 prove su 20), e le frasi sono state corrette.
- **C-B**: una regola di controllo del codice si poteva aggirare con una copia di un registro. Ora la regola è più stretta e ho verificato che l'aggiramento viene fermato.
- **C-C**: un test dipendeva da uno script di prova non nominato. Ora è nominato e collegato al test che deve fallire.

Più sette note minori, tutte applicate. Il conteggio dei controlli è ora 59 + 19 = 78 "mutanti" (errori inseriti apposta che i controlli devono scoprire).

## Le domande

### A-Q1 — Ratifichi l'ADR-0075 nel suo insieme?

Chiedo la ratifica di tutte le decisioni D1-D12 e dell'elenco delle annotazioni ai testi già approvati. Quattro punti sono tuoi per forza, perché toccano l'architettura (Manifesto §6.3). Te li spiego uno per uno.

1. **D12.3 — l'"osservatore concorrente dei record"** (è il punto più importante). Per misurare il costo realistico, un secondo core legge, in sola lettura, i dati della riga appena chiusa mentre il processo principale sta già lavorando sulla riga dopo. Può quindi leggere dati "a metà" (si dice: torn). Va bene, perché quei valori servono solo a misurare il tempo, vengono buttati via, e non entrano mai nella macchina emulata, in un hash o in altre decisioni. Però questo **cambia una definizione già ratificata** (ADR-0072 D9, la classe (I): prima diceva "lettura solo fra un passo e l'altro") e **sfiora il §14.2 del Manifesto** (uno strato che guarda dentro un altro senza passare dalle sue interfacce). L'ADR lo dichiara apertamente come emendamento, non lo nasconde. *Consiglio: sì.* Motivo: è la sola strada per misurare il costo vero (hai già detto sì alla Q2: leggere il record reale), è limitata a un'immagine di prova, in sola lettura, e un controllo automatico verifica che il core "lavoratore" non possa scrivere nulla che la macchina legga.
2. **D8.1 — l'annotazione sul core secondario.** Il core secondario resta "solo assembly" (come hai deciso con Q1), ma ora continua in un secondo file assembly invece che nello stesso. Un controllo apposito (B18) verifica che l'unico salto verso quel file sia quello previsto. *Consiglio: sì.* Motivo: è la conseguenza diretta del tuo "sì" alla Q1 e tiene il codice del lavoratore isolato e controllabile.
3. **D10 — l'output sulla console, solo nelle immagini K-BAR.** Righe `[BAR]` all'avvio e un campo ` bar:` nella riga di stato. Nessuna immagine "vera" le stampa. *Consiglio: sì.* Motivo: senza numeri stampati la seduta sulla scheda non produce nulla da leggere; è solo output di misura, con una grammatica controllata.
4. **O8 — il riuso del "messaggio" fra i core.** Il core principale può preparare il messaggio successivo mentre il lavoratore sta ancora leggendo quello precedente; per non sovrascrivere i dati sotto i suoi piedi ci sono due buffer che si alternano (pari/dispari). La regola è dimostrata sul testo ufficiale Arm, e il revisore indipendente l'ha controllata clausola per clausola sul PDF. *Consiglio: sì.* Motivo: è la correzione di un difetto reale trovato nel primo controllo; la soluzione alternativa (un "seqlock") costerebbe di più sul percorso critico.

*Raccomandazione complessiva A-Q1: ratificare.* Dopo la ratifica si può aprire il Gate 3 (l'implementazione).

### A-Q2 — Lista di Paula: (a) o (b)?

- **(a) Lasciare com'è:** il lavoratore legge la coda del record dove c'è la lista di Paula per intero (al massimo 5 righe da 64 byte in più), senza modificare nessun controllo.
- **(b) Dare un nome al contatore `pa_n`:** si legge solo la parte usata, ma bisogna **modificare** un controllo già ratificato (R15 (f) del `check_component_observation.sh`) per permettere un altro punto in cui compare quel nome.

*Consiglio: (a).* Motivo: si risparmiano meno del 5 % del traffico di lettura; non vale la pena di toccare un controllo ratificato. Il progetto è già scritto per (a).

### A-Q3 — Riconosci la deviazione dalla regola 14?

La politica dei modelli dice che il Gate 1 resta su Sonnet; la revisione 2 del Gate 1 (e il Gate 0) sono state fatte su Opus perché cambiavano il progetto del meccanismo fra core. La politica non prevede un permesso per questo caso: chiede soltanto che la deviazione sia registrata, ed è registrata nei tre documenti. Ti chiedo di **prenderne atto** esplicitamente. Non cambia nessun risultato tecnico: il controllo indipendente ha giudicato il lavoro nel merito. La revisione 3 è stata fatta su Sonnet, senza deviazioni.

*Consiglio: prenderne atto.*

## La frase di ratifica che puoi usare

> **R0536: A-Q1 sì, A-Q2 a, A-Q3 sì**

(cioè: ratifico l'ADR-0075 come scritto nella revisione 3, comprese D12.3 con l'emendamento a ADR-0072 D9, l'annotazione D8.1, D10 e O8; Paula resta com'è, caso (a); prendo atto della deviazione dalla regola 14.)

Se preferisci essere più prudente, puoi anche rispondere "A-Q1 sì, ma prima un tentativo 3 del controllo alla cieca": il revisore ha offerto un giro breve e mirato solo sulle tre condizioni.

## Che cosa resta non verificato (onestà)

- Tutte le prove di questa fase girano su un computer aarch64 qualsiasi (una macchina virtuale a 4 core), **non** sul Cortex-A72 del Raspberry Pi: sono prove del meccanismo, non misure del Pi. I numeri veri arrivano solo dalla seduta sulla scheda, che farai tu.
- Il controllo positivo del test (il "pulsante di prova" che deve sempre scattare) è statistico: nelle 20 prove è scattato ogni volta, da 10 a 27 volte per prova, ma non è una garanzia matematica.
- Una piccola lacuna nota, dichiarata nei documenti e non chiusa: una copia di un altro registro (x8) potrebbe ancora caricare il messaggio in un punto sbagliato senza che la regola B19 se ne accorga. Il revisore non l'ha sollevata; è registrata come limite noto.
- Sulla scheda non è stato fatto nulla in questa revisione.
