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

## 3. R0510 — presentazione: A fatta, B in corso

**R0510-A (50 Hz) ha funzionato**: il battimento e il flicker a zone sono
spariti (tua seduta del 2026-10-02). Quello che resta — le prime righe in
alto a t=155–190 e la scena finale a strobo "non sincronizzata" — è il
flip che atterra sempre nello stesso punto della scansione, vicino al
bordo alto: sopra la riga c'è il frame precedente. È **R0510-B: flip al
vertical blank**.

### Seduta R0510-B: il flip al vertical blank (`r0510b-bench`)

La sonda ha risposto (grazie): il tag blocca fino al vsync successivo, periodo
19,995 ms, quindi il monitor è davvero a 50,0 Hz. L'immagine `r0510b-bench`
misura il periodo all'avvio, rinvia il flip di ogni campo al vsync previsto e
si riallinea al vsync vero circa una volta al secondo. Il tempo della macchina
non si muove; cambia solo quando il flip viene emesso.

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0510b-bench \
      -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf" \
      -DAMINDS_VSYNC_PROBE=OFF
cmake --build build-rpi4-kickstart -j4
```

Copia `build-rpi4-kickstart/kernel8.img` sulla scheda (il `config.txt` a
50 Hz resta). Cosa guardare:

- all'avvio, la riga `[R0510B] vsync aligned, period_us=19995` (se dice
  `tag refused` l'immagine flippa come prima e la seduta misura solo questo);
- **t = 155–190**: le prime linee in alto devono essere sincronizzate;
- **il finale** (ballerine sul fondo bianco punteggiato): quadri interi, senza
  banda in alto né sfarfallio da strappo;
- nella riga di stato ogni 5 s il nuovo campo `vs: period_us= flips=
  resyncs= late= max_late_us= replaced= long_waits=`: `late` vicino a zero,
  `max_late_us` ben sotto 800, `replaced` qualche unità al minuto,
  `resyncs` circa uno al secondo, `ratio` sempre 100.

Se resta una banda sottile proprio in cima (il firmware applica lo
scorrimento dopo l'istante di vsync), la seconda prova è una sola variabile:
ricompila con `-DAMINDS_VSYNC_LEAD_US=400` aggiunto al `cmake -B` e rifai la
seduta. Mi servono la cattura UART (basta una riga di stato ogni 5 s) e la
tua lettura delle due scene.

## 4. Sedute board rimaste (quando vuoi)

- **R0472** joystick: un gamepad USB sul Pico, i criteri nel documento
  della release — oppure abbandono.
- **R-WB1** Workbench: il puntatore "busy" che resta su dopo
  scrittura-poi-lettura; cinque righe di stato con il puntatore su.

## 5. `docs/adr/REFERENCE_SCOPE.md` — ratifica come guida, o sposta righe.
