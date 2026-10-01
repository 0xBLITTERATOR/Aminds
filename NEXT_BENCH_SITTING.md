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

### Seduta breve per R0510-B (una riga di UART, 10 secondi)

Il firmware ha un tag "set vsync" (0x0004800E) che la documentazione
ufficiale non descrive; il kernel Raspberry Pi lo usa per aspettare il
vertical blank. Se blocca davvero fino al vblank, posso allineare il flip
senza costo per campo. L'immagine `r0510b-probe-bench` lo chiama dieci
volte all'avvio e stampa i tempi, poi parte normalmente (identica a
`r0510a-bench` per il resto).

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-probe -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0510b-probe-bench \
      -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf" \
      -DAMINDS_VSYNC_PROBE=ON
cmake --build build-rpi4-probe -j4
```

Copia `build-rpi4-probe/kernel8.img` sulla scheda (il `config.txt` a 50 Hz
resta quello che hai già). Mi serve **solo la riga**:

```
[R0510B probe] set_vsync x10: ... us; last resp=0x... val=0x...
```

Letture possibili: dieci numeri intorno a **20000** (blocca fino al
vblank: ottimo, R0510-B si fa senza attese per campo); numeri di poche
decine (ritorna subito: serve un'altra strada); `resp` senza il bit 31 o
`val` strano (rifiutato). Il resto della demo può girare o no, non serve
guardarla.

## 4. Sedute board rimaste (quando vuoi)

- **R0472** joystick: un gamepad USB sul Pico, i criteri nel documento
  della release — oppure abbandono.
- **R-WB1** Workbench: il puntatore "busy" che resta su dopo
  scrittura-poi-lettura; cinque righe di stato con il puntatore su.

## 5. `docs/adr/REFERENCE_SCOPE.md` — ratifica come guida, o sposta righe.
