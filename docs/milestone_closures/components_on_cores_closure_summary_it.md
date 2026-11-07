# Components on Cores: proposta di chiusura (riassunto per Francesco)

2026-11-07. È una **proposta**: non cambia nulla finché non decidi tu. Il dettaglio è nella sezione "Closure audit (prepared 2026-11-07)" in fondo a `COMPONENTS_ON_CORES_MILESTONE_STATE.md`: ogni promessa, ogni riga del registro (152), le correzioni fatte e l'elenco esatto di cosa si modifica quando chiudi.

## Cosa ha dato il milestone

- **Denise su un core suo (core 1)** (R0541-R0543). È accesa di default dal 15 ottobre: le prove sulla scheda erano in fascia 1 sui tre titoli, e tu avevi detto "tearing uguale a prima, nessun peggioramento".
- **La tagliola (tripwire) superata** (R0542). La fase più pesante di *Capricorn One* sta a circa 80.000 cicli per riga, contro il limite di 96.450.
- **Il flip dell'immagine su un altro core (core 2)** (R0546). Il tearing è "sparito" (parole tue), e R0510-B è chiusa.
- **Poi tre correzioni di fedeltà**, con il Reference corretto due volte:
  - la musica di *State of the Art* che finisce con la ballerina (R0549);
  - l'immagine più larga, 672 x 512 (R0550);
  - la lineetta di *Capricorn One* tolta (R0551).

**L'accettazione della Roadmap è soddisfatta:**

- **Oracle sull'host:** uguale al Reference, ε = 0, sui tre titoli. Vale per ogni release.
- **Oracle sulla scheda:** uguale anche lì. L'ultima volta, alla visita del 5-7 novembre, su 11.028 campi di *Capricorn One* e 11.185 di *Workbench*.
- **Velocità contro il Reference, misurata sulla scheda:** almeno 1,044 volte nella fase pesante di *Capricorn One*.
  - È un minimo, non il valore vero: la nostra macchina è frenata a 100 dal regolatore.
  - Sugli altri due titoli anche il Reference sta a 100, quindi non c'è un numero da dare.

**Cosa resta fuori:**

- **Il GIC.** Non è mai servito, perché il flip legge l'orologio invece di usare un'interruzione.
- **Spooky Town.** Non è tra i titoli di accettazione, e sulla scheda non tiene il tempo reale (vedi Q6).

## Cosa propongo, riga per riga (in breve)

- **30 righe già chiuse dalle release:** le elenco solo per memoria.
- **8 da chiudere ora, con prova:**
  - due stime della tagliola, ora sostituite dalla misura vera;
  - tre righe della lettura di accettazione, già eseguite (R-READ-DRIFT, R-ACC-REPEAT, R-ORACLE-MINUTE);
  - un test già riparato a ottobre (R-DEBUG-DENISE-MEMCMP);
  - R-CAPRI-LEFTCOL: la metà orizzontale è chiusa, quella verticale ha già una riga sua (R-PA-VERT);
  - R-FLIP-LATENCY: tu hai detto due volte "immagine in ritardo: no". La domanda resta in ogni foglio di prova.
- **7 al registro residuo del Reference.** Riguardano il Reference stesso:
  - R-BPU7, i tratti neri di Spooky Town; resta tua;
  - R-REF-IMG-SIZE, l'immagine del Reference che non si compila più; resta tua;
  - due commenti, una disposizione dei dati e due convenzioni di R0551;
  - la regola per applicare le correzioni.
- **107 passano a *SIMD Paths***, il prossimo milestone della Roadmap, ognuna col suo proprietario e il suo trigger. Di queste:
  - **10 restano tue**, nessuna scattata: R-PT8, R-BL-IDLE (la regola 2), R-0023-I5, R-0023-TIMING, C-SW1, R-SW-LOSS, R-0061-VISIBLE, R-0061-HIST, R-UART-RX-DAMAGE, e la prova di scrittura del floppy sull'immagine di serie, se la vuoi;
  - **due scattano subito in SIMD Paths, e lo segnalo al suo Gate 0:** il controllo che nessuna istruzione SIMD finisca dove non deve (R-FLIP-SCAN), e la misura con l'immagine K su Spooky Town prima di toccare Denise;
  - **R-DN6 (la scheda non tiene sempre il 100 %) resta aperta:** i tre titoli sì, Spooky Town no.

Ho corretto nei file tre cose vecchie:
- l'intestazione non nominava la correzione R0551 del Reference;
- R0545 non aveva una riga nel registro delle release;
- la bozza di R0544 non era stata aggiornata a R0546, e questo audit la sostituisce.

L'elenco completo è nell'audit, "Inconsistencies found".

## Le domande, solo tue

**Q1. Chiudi?** Se sì, con le parole "Chiudo Components on Cores" e le risposte qui sotto. Si apre *SIMD Paths* al Gate 0.

**Q2. La velocità contro il Reference: basta la misura di R0546?**
- *Il problema.* Il numero 1,044 è stato misurato a ottobre, prima di due correzioni del Reference. Oggi un'immagine del Reference per la scheda non si compila più: è troppo grande, e la correzione è una modifica all'HAL, decisione tua (R-REF-IMG-SIZE).
- *Perché basta, secondo me.* La nostra macchina sta ancora a 100 in ogni finestra sui tre titoli: l'ho verificato alla visita del 5-7 novembre. Il conto quindi è lo stesso.
- **(a) basta** (consigliato).
- **(b) rimisurare.** Serve prima la modifica all'HAL, poi una seduta.

**Q3. Il GIC: lo lasciamo ancora fuori?** Propongo che passi a SIMD Paths solo come trigger: si costruisce quando una release vorrà davvero un'interruzione su un core. La Roadmap non la tocco.
- **(a) sì** (consigliato).
- **(b) no:** lo vuoi costruire.

**Q4. Il prefetch della L2 (R-SMP-PREFETCH): l'offerta promessa, fatta una volta.**
- **(a) non ora**, resta facoltativo (consigliato: siamo lontani dal limite che lo renderebbe utile).
- **(b) programmare** la prova di confronto in un'immagine.

**Q5. Il vecchio codice di R0510-B (R-VS-DORMANT).** Non è nell'immagine di serie.
- **(a) tienilo**, e lo togliamo solo quando qualcuno dovrà modificarlo (consigliato, come la tua decisione "tieni" sul frammento di sonda).
- **(b) toglilo** con una piccola release.

**Q6. Spooky Town e la R0545: dove vanno?**
- *Il quadro.* Il ritardo ha due parti:
  - **core 1 (Denise)**, la parte di SIMD Paths;
  - **core 0 (il processo bus)**, che da solo è al 91-98 % del tempo reale nella foresta e sui titoli di coda.
- *Perché conta la R0545.* La ricerca R0545 (bus e CIA) ha due prototipi esatti, il CIA «pigro» e il conto alla rovescia dell'audio «pigro», con un guadagno del 3-7 % ciascuno sull'host. È proprio l'ordine di grandezza che manca a core 0.
- *I numeri delle sue domande.* Q1-Q7 della R0545 sono ancora tue (`releases/R0545_Bus_CIA_Research/`).
- **(a)** la R0545 entra in *SIMD Paths* (consigliato). Il Gate 0 misura con l'immagine K su Spooky Town e risponde alle sue domande, e il pilota del CIA diventa una release lì dentro, se lo vuoi. La Roadmap non la tocco: è come avevi fatto con il lavoro dopo la ricerca DTP.
- **(b)** la R0545 aspetta, dopo SIMD Paths.

**Q7. I tratti neri di Spooky Town (BPU = 7, R-BPU7): vuoi un'indagine sulle fonti?** Sarebbe solo ricerca, senza codice: cosa fa davvero l'hardware con 7 piani. Solo dopo decideresti se correggere il Reference.
- **(a) sì**, come ricerca dentro SIMD Paths.
- **(b) non ora.**

**Q8. Il resto in blocco?** Le 8 chiusure, i 7 trasferimenti, le 107 righe che passano, e i proprietari aggiornati:
- le sei righe di R0550 nominavano "Platform Output", un milestone già chiuso, e diventano "la prossima release che modifica l'area presentata";
- le righe che nominavano "l'audit di chiusura" prendono il loro nuovo proprietario.

Rispondi **sì in blocco**, oppure dimmi quali righe vuoi diversamente.
