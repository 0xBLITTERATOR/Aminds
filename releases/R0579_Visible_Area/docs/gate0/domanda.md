# R0579 — Gate 0: le domande per Francesco

Versione finale del 2026-12-04. Corregge la bozza `domanda.txt` con il controllo indipendente
`question_check_gate0.txt` (55 TRUE, 4 FALSE, 1 UNSUPPORTED). Sono applicate le correzioni K1-K12:
- il ritorno automatico se la scheda non concede la memoria;
- 376 punti e i 368 del manuale;
- l'opzione c della domanda 1 rende invisibile la correzione della domanda 3;
- la data e la frase di ADR-0058;
- il bordo sinistro di Amiberry;
- i testi da ratificare;
- le 15 righe;
- la premessa della domanda 3;
- un solo testimone;
- il precedente di Spooky Town, e non Lionheart;
- la ragione della raccomandazione;
- il televisore che deve mostrare il bordo.

Aggiunta, come il controllo suggeriva, l'opzione delle 272 righe nella domanda 2.

---

**Contesto.** Ho controllato quello che hai visto. Il televisore non taglia niente: il taglio è di Aminds, e ha due cause diverse.

1. **Una scelta, ratificata a novembre (R0550).** Aminds mostra un quadro fisso di 336 × 256 punti, e tutto quello che un programma disegna fuori viene tagliato. Amiberry, nei tuoi screenshot, ne mostra circa 374 × 287.
2. **Un probabile difetto della macchina, solo sul lato destro.** La riga dell'Amiga non finisce dove Aminds la fa finire. Il manuale (Hardware Reference Manual) dice che il segnale viene spento un po' più tardi. State of the Art disegna proprio lì la parte destra della cornice e delle lettere: è il pezzo che manca nella tua foto della scritta "OF".

Le domande sono solo quelle che spettano a te. Le scelte tecniche le facciamo noi, e i testi che cambiano te li porto poi da ratificare.

Prevediamo due release: prima il quadro (domande 1 e 2), poi la correzione della macchina (domanda 3). Così il primo risultato lo vedi subito.

A sinistra nessuna scelta arriva dove arriva Amiberry. Amiberry segue WinUAE, mentre il manuale mette lo spegnimento del segnale un po' più a destra. Per questo il riquadro di Capricorn One resta tagliato di 11 punti.

## Domanda 1. Quanto largo deve essere il quadro?

Oggi è largo 336 punti: lo schermo normale di 320 punti, più 8 punti di bordo per lato.

- **"a: 362 punti, centrato come oggi (Recommended)"**
  - A sinistra il quadro arriva fin dove, secondo il manuale, l'Amiga smette di spegnere il segnale. A destra si allarga di altrettanto.
  - L'altezza dell'immagine non cambia. Sul televisore l'immagine diventa più larga, circa 1527 pixel su 1920 invece di 1418, e le bande nere ai lati si stringono.
  - Cosa vedi in più:
    - la cornice di State of the Art intera a sinistra (a destra resta tagliata finché non si corregge la macchina, che è un difetto a parte);
    - il riquadro arancione di Capricorn One tagliato di 11 punti invece di 24, e il logo di 3 invece di 16;
    - più bordo blu ai lati del Workbench.
  - Costo: la scheda deve concedere la memoria per un'immagine più larga, e lo si vede solo alla prima accensione. Se non la concede, l'immagine torna da sola a una misura sicura e la riga di avvio lo dice.
  - Oggi quel ritorno porterebbe al solo schermo normale, senza bordo, cioè meno di oggi. Lo cambiamo perché torni al quadro di oggi, e il cambio te lo porto da ratificare.
  - Alla seduta si ricontrolla anche il tempo su Spooky Town (la regola L): il lavoro in più per la scheda è piccolo, ma va misurato.
- **"b: 376 punti, tutta la zona che, secondo i numeri del manuale, non è spenta"**
  - Come a, più 14 punti solo a destra. Il manuale in un altro punto dice al massimo 368 punti: i suoi numeri sono approssimativi.
  - Nessuno dei tre titoli di prova disegna in quei 14 punti.
  - Lo schermo normale (per esempio il Workbench) non è più al centro: è spostato di 7 punti a sinistra.
  - Costo: lo stesso di a.
- **"c: come oggi"**
  - Nessun costo.
  - Restano tagliati i bordi che hai visto. Anche la correzione della domanda 3 non si vedrebbe, perché i punti che aggiunge cadono fuori dal quadro di oggi.
- **"d: un interruttore nel file della scheda SD (normale / largo)"**
  - Scegli tu, quando vuoi.
  - Costo: due quadri da mantenere e da provare a ogni seduta.
  - Inoltre il 12 settembre hai ratificato ADR-0058, che esclude gli interruttori per la presentazione ("a switch is not a decision": un interruttore non è una decisione). Questa scelta riapre quella regola.

## Domanda 2. Mostrare più righe sopra e sotto?

Oggi sono 256 righe. Il manuale le chiama "normalmente visibili" su un Amiga PAL. Il massimo che l'Amiga può mostrare è 283 righe. Il quadro riempie già tutta l'altezza del televisore.

- **"a: no, restano 256 righe (Recommended)"**
  - L'immagine resta grande come oggi.
  - Costo: in State of the Art la barra in alto resta più sottile. Ne mancano 16 righe; con la b se ne vedrebbero 15, perché la prima è spenta anche sull'Amiga. Anche quella in basso resta più sottile (ne mancano da 8 a 12).
  - In una scena di Capricorn One mancano 10 righe in alto.
  - Il Workbench resta senza bordo sopra e sotto.
- **"b: sì, 283 righe"**
  - Vedi tutto quello che l'Amiga manda.
  - Costo: l'immagine diventa circa il 10% più piccola in ogni direzione.
  - Costo: prima serve un avvio di prova sulla scheda. Oggi la scheda concede la memoria per esattamente 5 immagini di questa altezza: sono quelle che evitano gli strappi. Con più righe potrebbe concederne solo 4, e in quel caso serve un'altra tua decisione sugli strappi, con altre sedute.
  - Costo: anche il menu F12 va ricentrato. I suoi numeri li hai scelti tu, quindi tornano da te.
- **"c: 8 righe di bordo sopra e sotto, come ai lati (272 righe)"**
  - Immagine circa il 6% più piccola.
  - Stesso rischio delle 4 immagini e del menu F12.

## Domanda 3. La parte destra che manca in State of the Art: correggiamo la macchina?

Il manuale dice che in quel punto il segnale non è ancora spento, e i suoi numeri tornano solo se l'immagine continua dopo la fine della riga. Però non dice se il chip lì disegna davvero la figura o solo il colore di fondo, né come.

I due emulatori che hai ammesso come riscontro, WinUAE e vAmiga, lo spiegano tutti e due nello stesso modo: la figura continua fino allo spegnimento del segnale. Però partono dalle stesse misure, quindi per le nostre regole contano come un solo testimone. Amiberry usa WinUAE: mostra quello che vedi nei tuoi screenshot, ma non è una conferma in più.

Il 1 e il 31 ottobre mi hai detto di non avere un A500 vero.

- **"a: adotto la spiegazione degli emulatori come ipotesi (Recommended)"**
  - Correggo la macchina e la Frozen Reference: sarebbe la nona correzione.
  - È quello che abbiamo fatto a novembre per le immagini mancanti di Spooky Town (R0556). Anche lì la regola poggiava sugli emulatori e sull'intenzione della demo, con in più la foto di un A500 vero per un caso vicino. Qui quella foto non c'è.
  - L'ipotesi resta registrata, e una prova su un A500 vero la può riaprire.
  - State of the Art cambia le sue immagini di riferimento. Capricorn One e Workbench devono restare identici, e lo verifico.
  - Costo: una release della macchina dopo quella del quadro, con la revisione su Opus, e una seduta con una foto di State of the Art.
  - La raccomando perché non hai un A500, e la prova costa una macchina da trovare e qualche giorno di lavoro. Se invece puoi raggiungerne uno, la b è la prova più forte.
- **"b: posso usare un A500 vero (di un amico, un negozio, un club): prima la prova"**
  - Preparo un dischetto di prova scritto da noi, senza programmi commerciali, che disegna delle bande di prova. Tu lo avvii e fotografi lo schermo.
  - Costo: serve un A500 con un monitor o un televisore che mostri il bordo destro per intero (molti televisori tagliano i bordi).
  - Serve anche un modo di scrivere un dischetto vero: un PC con il lettore, oppure un Gotek.
  - Da parte nostra, qualche giorno per scrivere e provare il dischetto. La correzione aspetta la foto.
- **"c: non correggere"**
  - La parte destra di State of the Art resta tagliata anche con il quadro più largo.
  - La questione resta registrata.
