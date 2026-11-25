# R0572 Gate 0: his answers, 2026-11-25

His answers to the seven questions of `domande.md`, put to him as AskUserQuestion selections in two calls (Domande 1-4, then 5-7), recorded verbatim. The questions and options are given in Italian exactly as he saw them (the dialog's wording, which prefixes "R0572" and starts each option's description with a capital; the content is `domande.md`'s). The research behind them is `docs/gate0_research.md`.

## Domanda 1

**Question:** "R0572 (P3, il menu F12 a quattro schede F1-F4), Domanda 1. Come si vede la riga delle schede?"

**Options:**
- "a: scheda scelta in negativo, spia solo come forma (Recommended)": "La scheda scelta ha i colori della barra del cursore; la spia è un piccolo floppy disegnato in tre forme (spento, acceso, scrittura) nei colori della riga. Costo: una piccola modifica al disegno del pannello (non alla riga dell'immagine)."
- "b: solo testo, tra parentesi": "La scheda scelta è scritta "[F2 DF1]". Costo: nessuna modifica al disegno; si nota meno."
- "c: negativo e spia arancione": "Come (a), con la spia accesa in arancione. Costo: più modifiche al disegno, e il colore della spia vera non è in nessuna fonte letta: sarebbe una scelta estetica."

**His answer:** **"a: scheda scelta in negativo, spia solo come forma (Recommended)"**

## Domanda 2

**Question:** "R0572, Domanda 2. Il lampeggio di scrittura: che ritmo, e lo dichiariamo sul pannello?"

**Options:**
- "a: veloce, senza legenda (Recommended)": "Cambia ogni 4 quadri (circa 6 volte al secondo) e continua per 8 quadri dopo l'ultima scrittura: scelto perché una traccia scritta per intero (circa 0,2 s) dia almeno due lampeggi. Che il lampeggio non sia dell'hardware lo dice l'ADR. Costo: la dichiarazione è solo nei documenti."
- "b: veloce, con legenda": "Lo stesso ritmo, e la riga di aiuto aggiunge una breve nota (per esempio "blink = write, not hardware"). Costo: alcune caselle della riga di aiuto."
- "c: lento, senza legenda": "Cambia ogni 8 quadri, continua per 16. Costo: una scrittura breve dà meno lampeggi."

**His answer:** **"a: veloce, senza legenda (Recommended)"**

## Domanda 3

**Question:** "R0572, Domanda 3. Su quale scheda si apre il menu con F12?"

**Options:**
- "a: sempre su DF0 (Recommended)": "Come oggi; DF0 è il drive che c'è sempre. Costo: per lavorare su DF1 serve ogni volta anche F2."
- "b: sull'ultima scheda usata": "Dalla seconda apertura in poi il menu torna dove l'avevi lasciato (dall'accensione). Costo: un dato in più nel menu; aprendo, la scheda mostrata può non essere DF0."

**His answer:** **"a: sempre su DF0 (Recommended)"**

## Domanda 4

**Question:** "R0572, Domanda 4. Nella lista, un dischetto che è già in un altro drive va segnato?"

**Options:**
- "a: sì, con "(in DF1)" accanto al nome (Recommended)": "Vedi prima di premere Invio che verrà rifiutato (un dischetto non può stare in due drive). Costo: il segno usa caselle della riga, e un nome molto lungo viene tagliato un po' prima."
- "b: no": "La lista resta com'è; Invio su quel dischetto mostra il rifiuto nella riga di stato. Costo: lo scopri solo dopo Invio."

**His answer:** **"a: sì, con "(in DF1)" accanto al nome (Recommended)"**

## Domanda 5

**Question:** "R0572, Domanda 5. Quando approvi il disegno dell'icona del floppy?"

**Options:**
- "a: prima su un'anteprima dal PC, poi conferma alla seduta (Recommended)": "Ti mando l'immagine del pannello disegnata dal PC con le tre forme dell'icona; se va bene, alla seduta la guardi sul tuo schermo. Costo: un passaggio in più prima della seduta."
- "b: solo alla seduta, come per il font": "La regola di oggi (ADR-0086 D5.3). Costo: se l'icona non va, va ridisegnata e riguardata, forse con un altro avvio."

**His answer:** **"a: prima su un'anteprima dal PC, poi conferma alla seduta (Recommended)"**

## Domanda 6

**Question:** "R0572, Domanda 6. Alla seduta proviamo anche una scrittura su due drive (la riga R-XD-PERSIST)?"

**Options:**
- "a: no, resta aperta (Recommended)": "La regola "ogni drive scritto arriva sulla SD entro il suo quadro" viene provata sul PC in P2; resta da misurare solo quanto dura la pausa quando due dischetti vengono scritti per la prima volta dopo un po' di inattività. Non fa parte dell'accettazione. Costo: quella durata resta non misurata."
- "b: sì, con un avvio in più": "drives.txt con due drive esterni e una copia sia su DF1 sia su DF2 (due dischetti di prova). Non si può fare dentro l'avvio 3, dove F3 deve leggere "not connected", né su DF0, che contiene il dischetto di Workbench in uso. Costo: un quinto avvio, una modifica in più della SD e un secondo dischetto di prova, contro la scelta dei quattro avvii."

**His answer:** **"a: no, resta aperta (Recommended)"**

## Domanda 7

**Question:** "R0572, Domanda 7. Dopo P3, compilare con i drive esterni spenti deve ridare l'immagine di oggi identica, byte per byte?"

**Options:**
- "a: sì (Recommended)": "Anche il codice nuovo del menu sta dietro la stessa opzione; oltre al file di oggi, che resta il ritorno indietro, si può ricostruire l'immagine precedente dai sorgenti. Costo: il menu ha due forme nel codice finché una release successiva non toglie quella vecchia."
- "b: no, basta il file": "L'opzione spenta compila ancora ma non promette l'identità; il ritorno indietro è il file kernel8-r0569-shipped.img. Costo: se quel file si perde, nessuna compilazione lo rifà uguale."

**His answer:** **"a: sì (Recommended)"**

## Not put to him

**The model.** Gate 0 proposed Sonnet for Gates 1-5 (rule 11: no genuinely new architecture), with one named escalation (an unexplained hot-loop or rule-L finding to `gate-deep-investigation`). The coordinating session's decision is recorded with Gate 1.

## The icon, after the Gate 1 preview (his Domanda 5 a), 2026-11-25

Put to him with the PC-rendered preview `docs/gate1/preview_tabs.png` (commit `e7bc29f7`), sent to him as a file.

**Question:** "R0572, l'icona del floppy (la tua domanda 5, anteprima dal PC). Nell'immagine che ti ho mandato l'icona occupa una sola casella, quindi è un floppy alto e stretto, e la forma "scrittura" si distingue poco da "acceso". Come procediamo?"

**Options:**
- "b: due caselle, più larga (Recommended)": "L'icona occupa due caselle affiancate: il floppy ha la sua forma quadrata e le tre forme (spento, acceso, scrittura) si distinguono meglio. Costo: sei disegni invece di tre, e ogni scheda della riga diventa una casella più larga. Ti rimando l'anteprima prima della ratifica."
- "a: va bene così, una casella": "Si tiene il disegno dell'anteprima; la conferma vera resta alla seduta, sul tuo schermo. Costo: se alla seduta non si legge bene, si ridisegna e si riguarda."
- "c: ridisegnala, ti dico come": "Mi dici che cosa cambiare (forma, dimensione, come si vede la scrittura) e ti rimando l'anteprima."

**His answer:** **"b: due caselle, più larga (Recommended)"**

The statement "la forma scrittura si distingue poco da acceso" was the coordinating session's own reading of the preview, not a measurement.

## The write light's colour, 2026-11-25

His words, as received, after the preview: **"La scrittura deve essere lampeggiante arancione"**. This changes his Domanda 1 answer ("a: scheda scelta in negativo, spia solo come forma (Recommended)") for the write form only: the write form now has a colour. The selected tab in inverse stays. Two points his sentence did not cover were put to him:

**Question:** "R0572, la spia in scrittura arancione lampeggiante (la tua frase "La scrittura deve essere lampeggiante arancione"). Durante una scrittura, la spia alterna l'arancione con che cosa?"

**Options:**
- "a: arancione e acceso normale (Recommended)": "Alterna il floppy arancione con il floppy acceso nei colori della riga (il motore gira comunque mentre si scrive): la spia non sembra mai spenta durante la scrittura. Ritmo come la tua domanda 2: ogni 4 quadri, per 8 quadri dopo l'ultima scrittura."
- "b: arancione e spento": "Alterna il floppy arancione con il floppy spento: il lampeggio si nota di più. Costo: per metà del tempo la spia sembra spenta anche se il motore gira."

**His answer:** **"a: arancione e acceso normale (Recommended)"**

**Question:** "R0572, la scheda scelta è in negativo e il suo sfondo è arancione (il colore della barra del cursore, vedi l'anteprima): un floppy arancione lì sopra non si vedrebbe. Come si vede la scrittura sulla scheda scelta?"

**Options:**
- "a: in blu sulla scheda scelta (Recommended)": "Sulla scheda scelta il floppy in scrittura lampeggia nel blu dello sfondo del pannello (il colore del testo in negativo), sulle altre in arancione. Costo: la stessa scrittura ha due colori a seconda della scheda."
- "b: la scheda scelta non più arancione": "La scheda scelta si mostra in un altro modo (per esempio in bianco con il testo blu), così l'arancione resta solo della spia e della barra del cursore. Costo: cambia la tua risposta 1 sul negativo, e la scheda scelta somiglia meno alla barra del cursore."

**His answer:** **"a: in blu sulla scheda scelta (Recommended)"**

Note (the session's, for Gate 1): the write form is drawn in the selected tab's inverse text colour, so "in blu" holds as long as the inverse text is the panel's blue; Option a's "Ritmo come la tua domanda 2" is his D2 a.

## The preview approved, 2026-11-25

Put to him with `docs/gate1/preview_tabs.png` and `docs/gate1/preview_icon_zoom.png` at commit `b4100874`, sent to him as files.

**Question:** "R0572, la nuova anteprima dell'icona (due caselle; in scrittura alterna il floppy acceso bianco e quello arancione con l'etichetta a quadretti; sulla scheda scelta è blu sull'arancione). Va bene?"

**Options:**
- "a: approvo l'anteprima (Recommended)": "Si tiene questo disegno; la conferma vera resta alla seduta, sul tuo schermo (la tua domanda 5). Passo al controllo cieco dei testi e poi alla ratifica."
- "b: cambia qualcosa, ti dico cosa": "Mi dici che cosa cambiare e ti rimando l'anteprima prima del controllo dei testi."

**His answer:** **"a: approvo l'anteprima (Recommended)"**
