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

Sono la presentazione, non la macchina. Due interventi, in due metà:

- **R0510-A, pronta ora:** scan-out a **50 Hz** (`hdmi_group=1`,
  `hdmi_mode=19`, 1280×720 a 50 Hz) — toglie il battimento 50-su-60 Hz,
  cioè il flicker a 10 Hz dove i field differiscono. Solo `config.txt`.
- **R0510-B, dopo il suo Gate 0:** flip al vertical blank HDMI — toglie la
  riga orizzontale random. Richiede di sorgenziare il tag firmware; non è
  in questa immagine.

### Compilazione e copia (R0510-A, immagine `r0510a-bench`)

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0510a-bench \
      -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf"
cmake --build build-rpi4-kickstart -j4
```

Già costruita qui: `build-rpi4-kickstart/kernel8.img` 872.100 B, boot check
40/0 (`logs/r0510a_boot_check.log`).

**Copia sulla partizione FAT della scheda DUE file**, non uno:

1. `build-rpi4-kickstart/kernel8.img`
2. `src/hal/rpi4/config.txt` — **è cambiato**: contiene le due righe del
   50 Hz. Senza questo file la scheda resta a 60 Hz e l'immagine non cambia
   nulla.

(Il disco `State of the Art (Spaceballs).adf` è già in `/aminds/disks/`.)

### Cosa guardare

- Il banner UART deve dire `r0510a-bench`.
- Se lo schermo resta **nero** dopo l'arcobaleno del firmware: il monitor
  non accetta 50 Hz. Togli le due righe `hdmi_group=1`/`hdmi_mode=19` dal
  `config.txt` sulla scheda e riavvia: torna il 60 Hz; dimmelo, e R0510-A
  è chiusa come non applicabile al tuo monitor.
- Se parte: il **flicker a zone** (dissolvenze 0:35–0:38 e 0:56–1:03, il
  quinto alto a 2:42) deve sparire o ridursi molto; le **righe
  orizzontali random** possono restare — quelle sono R0510-B. Dimmi quale
  dei due resta.
- `ratio` deve restare 100.

## 4. Sedute board rimaste (quando vuoi)

- **R0472** joystick: un gamepad USB sul Pico, i criteri nel documento
  della release — oppure abbandono.
- **R-WB1** Workbench: il puntatore "busy" che resta su dopo
  scrittura-poi-lettura; cinque righe di stato con il puntatore su.

## 5. `docs/adr/REFERENCE_SCOPE.md` — ratifica come guida, o sposta righe.
