# R0550 - Domande per Francesco (in parole semplici)

Questa è la release che hai deciso il 1 novembre: *"LEFTCOL: a dopo R0548"*. Fa vedere sulla scheda un'area più larga, così la schermata arancione di *Capricorn One* non è più tagliata a sinistra. Ho solo letto, misurato sul computer e scritto: nessun codice, nessuna scheda toccata.

Il documento completo è `R0550_Presented_Area.md`; la ricerca è `docs/gate0_research.md`.

**Le cose da sapere prima di decidere, in breve:**
 1. **Il taglio c'è anche in *State of the Art*, e più grosso.** Ho fatto girare le tre demo sul computer e letto che finestra aprono. *Capricorn One* apre una finestra spostata a sinistra solo nella scena arancione (circa t = 225-235 s) e, in un'altra scena, 10 righe sopra il bordo alto. *State of the Art* apre una finestra più grande **per tutta la durata**: 16 punti a sinistra, 5 a destra, 16 righe sopra, 12 sotto, e ci disegna sopra. *Workbench 1.3* non perde niente (solo bordo blu).
 2. **Nessuna fonte dice se su un vero A500 quei punti si vedevano.** Il manuale dice solo "parte dello schermo potrebbe non essere visibile". Quindi mostrarli è una tua scelta, non un fatto del manuale.
 3. **La scheda e l'Oracle non cambiano.** Il controllo dell'Oracle sulla scheda legge le righe intere della macchina, prima del taglio: allargare l'area non può cambiare il suo verdetto. Cambia solo quello che si vede.
 4. **Il rischio vero è il firmware, non il codice.** Oggi il firmware ci dà 5 schermi (buffer) per il flip senza tearing, ma non sappiamo perché ne dà esattamente 5: se il limite è sul numero di righe o sui byte. Se l'area cresce e il limite è quello sbagliato, i buffer scendono a 4 e il tearing tornerebbe. Si vede in 1 minuto della prima boot.
 5. **La macchina disegna al massimo fino al punto 454 della riga** (colonna 907). A destra non c'è più niente da mostrare. Quindi non si può allargare a sinistra e restare centrati: la schermata standard si sposta un po' a destra (circa 14 punti, vedi Q3).

---

## Q0 - (aggiunta dalla sessione) Una frase del manuale che non ti avevo riportato bene

**Di cosa si tratta.** Quando hai deciso "LEFTCOL: a" ti avevo detto che il manuale dice solo "parte dello schermo potrebbe non essere visibile". **Non era completo.** La stessa pagina (AHRM, node006F) continua: *"the scanning beam sweeps over a larger area than the front face of the screen can display. A starting position of ($81,$2C) centers a normal size display, leaving a border of eight low resolution pixels around the display window."* Cioè: su un A500 con il monitor regolato come dice il manuale, **la finestra standard è centrata e attorno si vede solo un bordo di 8 punti**. In orizzontale si vedono quindi i punti 121-457 circa, non di più.

**Che cosa vuol dire per la schermata arancione.** Il riquadro parte dal punto 97, il logo dal 105, la scritta dal 123. Con il monitor "da manuale": la **"p" si vede intera** (123 è dentro), il logo e il riquadro restano tagliati di 16 e 24 punti, **come su un A500 vero regolato così**. Il video di YouTube che mi hai mandato comincia circa dal punto 108: non lontano. Amiberry mostra tutto perché non imita un monitor.

**Le strade:**
 (a) **Mostrare l'area "da manuale"**: la finestra standard centrata più 8 punti di bordo per lato (punti 121-457; in altezza le righe 36-307 solo se Q2 lo dice). È l'unica scelta **scritta in una fonte**. Sistema la "p" tagliata a metà; il logo resta tagliato come lo vedeva chi aveva l'Amiga. Costo piccolo (circa +5 % di pixel in orizzontale).
 (b) **Mostrare tutto quello che la macchina disegna** (la proposta dell'agente, Q1 b): dal punto 97. Tutto il riquadro e il logo, come Amiberry; più di quanto, secondo il manuale, si vedesse su un monitor regolato. In più la schermata standard non è più centrata (Q3).
 (c) **Lasciare come oggi.**
**Cosa propongo: (a).** La priorità del Manifesto è la fedeltà storica (§7.3), e (a) è l'unica che una fonte autorizzata descrive: è "quello che vedeva chi aveva un A500". Toglie il difetto che hai visto davvero (la lettera a metà) e lascia centrate tutte le schermate normali, senza scelte nostre sul bordo sinistro.
**Il rovescio, detto chiaro.** Con (a) una parte del logo resta tagliata, come sul monitor di allora. Se tu vuoi vedere tutto quello che la macchina disegna (anche ciò che un monitor normale nascondeva), allora (b). Va anche detto che i monitor si potevano regolare: il manuale descrive la regolazione tipica, non l'unica.
**Se scegli (a):** Q1 e Q3 si risolvono da soli (larghezza 121-457, centrata). Q2 (altezza), Q4, Q5, Q6 e Q7 restano.
**Risposta suggerita:** *"R0550 Q0: a."*

---

## Q1 - Quanto larga? (a sinistra e a destra)

**Di cosa si tratta.** Oggi si mostrano i punti 129-448 (640 colonne). Le scelte, tutte con altezza invariata (512 righe):
 (a) **Solo quanto serve a *Capricorn One***: dal punto 97 (704 colonne). *State of the Art* resta tagliato a destra di 5 punti.
 (b) **Quanto serve alle tre demo**: dal punto 97 fino alla fine della riga della macchina, 453 (714 colonne).
 (c) **La larghezza massima del manuale** (368 punti), attaccata alla fine della riga: dal punto 86 (736 colonne). Più margine a sinistra, ma il punto 86 non lo apre nessuna demo.
 (d) **Non allargare** (resta come oggi).
Costo (calcolato, non misurato): (a) +10 % di pixel da scrivere, (b) +12 %, (c) +15 %; circa +1 punto di capacità su una capacità che deve restare ≥ 115 (ADR-0056).
**Cosa propongo: (b).** Prende tutto ciò che le tre demo disegnano in orizzontale, costa 10 colonne più di (a), e il bordo destro è il bordo vero della macchina (non un numero scelto da noi).
**Il rovescio, detto chiaro.** Il bordo sinistro (punto 97) viene da una misura sulle nostre demo, non da una fonte: una quarta demo con la finestra più a sinistra verrebbe tagliata di nuovo e servirebbe un'altra modifica. Con (c) il margine c'è ma non è giustificato da nessuna fonte, solo dalla larghezza del manuale.
**Risposta suggerita:** *"R0550 Q1: b."*

## Q2 - Anche in altezza?

**Di cosa si tratta.** Il manuale dà la fascia visibile PAL: righe 29-311 (283 righe, è scritto nero su bianco). Oggi si vedono le righe 44-299 (256).
 (a) **No, solo orizzontale**: le righe restano 44-299. *State of the Art* resta tagliato 16 righe sopra e 12 sotto; *Capricorn One* 10 righe sopra nella scena delle 177-197 s circa.
 (b) **Sì**: righe 29-311, 566 righe in memoria (da 512).
**Cosa propongo: (a).** Con più righe l'intera immagine si rimpicciolisce di circa il 9,5 % per tutti i titoli (lo schermo è a 720p: la scala scende da 1,41 a 1,27), e se il limite del firmware è sulle righe i buffer scendono a 4 e il tearing torna. Con (a) quel rischio c'è solo se il limite è sui byte.
**Il rovescio, detto chiaro.** Con (a) *State of the Art* resta tagliato in alto e in basso, e il trigger "taglio" di ADR-0058 D6.2 resta aperto per l'altezza.
**Risposta suggerita:** *"Q2: a."*

## Q3 - Centrata o no?

**Di cosa si tratta.** Se l'area va dal punto 97 al 453, la schermata standard (129-449, quella di *Workbench 1.3* e di quasi ogni gioco) ha 32 punti di bordo a sinistra e solo 4,5 a destra: appare **circa 14 punti a destra del centro** (sul pannello a 720p circa 39 pixel). Centrarla è possibile solo inventando colonne a destra, dove la macchina non ha dati.
 (a) **Asimmetrica**: si mostra solo quello che la macchina produce. Nessun pixel inventato.
 (b) **Centrata con colonne nere aggiunte a destra** (regola già usata per le righe corte). Sulle schermate con bordo colorato (il blu di *Workbench 1.3*) si vedrebbe una striscia nera in fondo, che l'hardware non mostra.
 (c) **Non allargare** (come Q1 d).
**Cosa propongo: (a).** È l'unica che non aggiunge niente alla macchina (ADR-0058 D3: "la piattaforma non aggiunge nulla").
**Il rovescio, detto chiaro.** Con (a) tutte le schermate standard si spostano a destra di quei 14 punti, anche quelle che non ne avevano bisogno. Se ti sembra storto dal vivo, non c'è rimedio senza (b).
**Risposta suggerita:** *"Q3: a."*

## Q4 - E se il firmware non ci dà 5 buffer?

**Di cosa si tratta.** Se la prima boot mostra meno di 5 buffer (`n` diverso da 5 nella riga di stato), il flip senza tearing non parte (regola di R0546). Cosa deve fare l'immagine, deciso ora e scritto nell'emendamento:
 (a) **Tornare da sola all'area di oggi (640 x 512)**: una seconda richiesta al firmware con la geometria vecchia, come già fa R0546 se rifiuta la richiesta grande. Il tearing non torna; l'area larga non c'è. La boot lo scrive.
 (b) **Tenere l'area larga con 4 buffer** (cambia ADR-0084: i conti erano fatti per 5): il tearing può tornare.
 (c) **Fermarsi e tornare da te**: la seduta serve a leggere e basta.
**Cosa propongo: (a).** Protegge ciò che hai già chiuso (R0510-B, "tearing sparito"). L'area larga è un miglioramento, il tearing era un difetto.
**Il rovescio, detto chiaro.** (a) aggiunge un percorso di codice in più (poco, già c'è il modello in R0546) e, se scatta, significa che questa release non ha dato niente e serve un'altra idea (per esempio una profondità di colore minore, che R0441 aveva scartato).
**Risposta suggerita:** *"Q4: a."*

## Q5 - Come lo scrivo nelle regole?

**Di cosa si tratta.** (a) **Emendamento A3 di ADR-0058** (corregge D1, D3, D4, D6.2, D6.5, D6.6, D7), con una nota in ADR-0084 e nei due ADR che il 0058 già emenda; (b) un ADR nuovo, ADR-0085.
**Cosa propongo: (a).** La release cambia proprio le decisioni di ADR-0058 e chiude un suo residuo (D6.2): è la stessa decisione, non una nuova.
**Il rovescio, detto chiaro.** ADR-0058 è già lungo (due emendamenti); un ADR nuovo sarebbe più corto da leggere.
**Una cosa che devi sapere.** D6.5 dice "niente dipende dal punto in cui comincia il blanking, perché nessuna fonte lo dà". Con un bordo sinistro scelto sulle nostre demo **questa frase non è più vera** e l'emendamento la riscrive.
**Risposta suggerita:** *"Q5: a."*

## Q6 - Quante boot nella seduta?

**Di cosa si tratta.** (a) **Cinque**: l'immagine nuova su *Capricorn One*, *State of the Art*, *Workbench 1.3*; la boot per la tastiera che hai già approvato (*State of the Art*, RP2040 collegato, mouse mosso durante la musica) sull'immagine nuova; e la stessa boot per la tastiera con l'immagine spedita di oggi come riferimento. (b) **Quattro**: senza il riferimento. In entrambi i casi: nessuna boot H per l'Oracle (non cambia, vedi sopra), nessun test di scrittura.
**Cosa propongo: (a).** Il riferimento è l'unica misura che nessuna cattura ha mai fatto su quel titolo: se un byte di tastiera va perso, sapremo se c'era già.
**Il rovescio, detto chiaro.** Una boot in più, circa 5 minuti, e muovere il mouse a comando.
**Risposta suggerita:** *"Q6: a."*

## Q7 - Una sola seduta con R0551?

**Di cosa si tratta.** R0551 (la lineetta di *Capricorn One*, correzione al Reference) si prepara in parallelo. (a) **Una seduta sola** con un'immagine che ha tutte e due; (b) **due sedute separate**; (c) **decidiamo quando R0551 è pronta**.
**Cosa propongo: (c).** Le letture sono separabili (R0550: foto, `n`, contatori; R0551: Oracle e lineetta) e l'ho preparata perché si possa fare in un colpo; ma finché R0551 non ha passato i suoi Gate non so se ci sarà una sola immagine pronta.
**Il rovescio, detto chiaro.** Con (a) se qualcosa va storto non si capisce subito quale delle due modifiche l'ha causato (anche se si leggono cose diverse); con (b) ti chiedo due volte il tempo.
**Risposta suggerita:** *"Q7: c."*

---

**Risposta tutta in una riga, se sei d'accordo con le proposte dell'agente:** *"R0550: Q1 b; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 c."*
