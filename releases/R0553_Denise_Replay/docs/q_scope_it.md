# R0553 — Una decisione per Francesco: SIMD o no, per Denise

**Cosa ho trovato** (la ricerca è in `docs/research/r0553_denise_replay/gate0_findings.md`).

**Su *Spooky Town* Denise perde tempo a disegnare sprite che non si vedono.**
- Nei tratti lenti la demo lascia accesi tutti e otto gli sprite, ma con dati a zero: non mostrano niente.
- La regola che oggi dice a Denise «gli sprite sono spenti, salta» (ADR-0042) chiede che nessuno sprite sia acceso. Quindi non scatta mai.
- Così Denise lavora pixel per pixel per niente, anche sul bordo.
- **È circa metà del suo tempo** in quei tratti.

**La seconda spesa sono le collisioni**, su tutti i titoli: un ciclo di 16 passi per ogni pixel, quando di solito c'è al massimo un bit acceso.

**Le prove sul computer** (tempo di Denise; lo stesso ordine di grandezza vale per la scheda, ma va misurato lì):

| cosa | *Spooky Town* | *Capricorn One* | SIMD? |
|---|---|---|---|
| **due correzioni semplici:** la regola degli sprite estesa ai dati a zero e le collisioni che guardano solo i bit accesi | **−61 %** | **−37 %** | **no** |
| solo SIMD (NEON sugli sprite e sulle collisioni) | −36 % | −24 % | sì |
| tutto insieme | −63 % | −40 % | sì |
| il compilatore da solo (la strada A) | −1 % | −2 % | sì |

**Tutte le prove danno esattamente gli stessi numeri del Frozen Reference** (Oracolo a epsilon = 0, sui quattro titoli).

**Il problema:** la milestone si chiama *SIMD Paths*, ma la strada migliore **non usa SIMD**.

## Q1 — Cosa mettiamo in R0553?

- **a (consigliata): le due correzioni semplici, senza SIMD.**
  - È la modifica più piccola che risolve il problema (Manifest §6.5).
  - Non serve togliere il divieto di SIMD né allargare il controllo (R-FLIP-SCAN).
  - La regola degli sprite è un emendamento all'ADR-0042, solo nella macchina; il Frozen Reference non si tocca. Te lo porto da ratificare con il Gate 2 cieco, come sempre.
  - Poi una seduta K su *Spooky Town* e *Capricorn One* per misurare sulla scheda.
- **b: solo SIMD**, per stare stretti al nome della milestone. Guadagna meno, e serve più lavoro (togliere il divieto, allargare il controllo).
- **c: tutte e due insieme.** Guadagna 1-3 punti più di a, ma con tutto il lavoro di b.

## Q2 — E SIMD, dopo?

- **a (consigliata): decidere dopo la misura sulla scheda di R0553.**
  - La Roadmap dice «NEON *dove paga*». Dopo le due correzioni Denise dovrebbe stare intorno alla metà di una riga, ma va misurato.
  - Restano due candidati, da valutare con la nuova base: gli sprite veri (titoli di coda, t = 300-345) e la conversione dei piani in pixel.
  - Se SIMD non paga, lo scriviamo come risultato della milestone, come fu per la ricerca DTP.
  - Niente modifiche alla Roadmap: le correzioni sono release dentro questa milestone.
- **b:** vuoi rivedere la Roadmap (una decisione solo tua).

**Prompt pronto, con le risposte consigliate:**

> R0553: Q1 a; Q2 a.
