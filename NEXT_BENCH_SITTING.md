# Cosa serve da Francesco — 2026-10-02

Nessuna immagine da copiare oggi: prima tre decisioni, poi una seduta.

## 1. Erratum al Manifest §17.3 (un rigo) — sblocca la barriera (ADR-0063)

Il Gate 2 cieco ha trovato §17.3 incoerente: dice sia *"barrier N+1 does
not wait for Denise(N)"* sia *"Denise's publications for line N merge at
barrier N+1 before line N+1's own events"*, e con la lettura-che-azzera di
`CLXDAT` la CPU cancellerebbe collisioni che non ha mai letto. Due letture:

- **(i) raccomandata** — le pubblicazioni ritardate di Denise si fondono
  per prime alla barriera N+1, e una lettura che azzera (`CLXDAT`) cancella
  **solo i bit presenti nel valore restituito**. La frase diventa: *"barrier
  N+1 takes Denise(N)'s publications first — it waits for no process, it
  consumes a result that precedes it"*. Non perde nulla; `CLXDAT` si legge
  in pratica una volta per frame.
- **(ii)** — le pubblicazioni ritardate di Denise si fondono **dopo** le
  letture-che-azzerano della riga. Più semplice, ma la frase "before line
  N+1's own events" va riscritta.

**Risposta attesa:** "(i)" oppure "(ii)". Applico l'erratum e riscrivo le
tre ADR per il secondo Gate 2.

## 2. Chiusura dei due milestone — una parola

- **Frozen Reference**: i tre step sono completi, il Reference è nominato
  (`8aa205e5`, tag `frozen-reference`), l'output golden esportato. Resta
  aperto solo su voci tue (sotto). *"Chiudi Frozen Reference"* lo chiude.
- **Perceptual Oracle**: le tre clausole di accettazione sono verificate
  (`PERCEPTUAL_ORACLE_MILESTONE_STATE.md`). *"Chiudi Oracle"* lo chiude.

## 3. R0510 — le righe orizzontali e il flicker sulla board

Sono la presentazione, non la macchina. Due interventi proposti:
flip al vertical blank HDMI; scan-out a 50 Hz (`hdmi_group=1
hdmi_mode=19`, 720p50). **Decisione:** entrambi / solo il flip / nessuno.
E: il tuo monitor accetta 50 Hz? (Se rifiuta, lo schermo resta nero e la
seduta è persa.) Dopo la decisione costruisco `r0510-bench` e torna qui
la seduta.

## 4. Sedute board rimaste (quando vuoi)

- **R0472** joystick: un gamepad USB sul Pico, i criteri nel documento
  della release — oppure abbandono.
- **R-WB1** Workbench: il puntatore "busy" che resta su dopo
  scrittura-poi-lettura; cinque righe di stato con il puntatore su.

## 5. `docs/adr/REFERENCE_SCOPE.md` — ratifica come guida, o sposta righe.
