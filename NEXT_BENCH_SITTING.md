# Cosa serve da Francesco — 2026-10-02 (sera)

Fatto oggi su tua parola: Erratum E1 "(i)", chiusura di Frozen Reference e
Perceptual Oracle, `REFERENCE_SCOPE.md` ratificato, scelte A e A2 con la
rilettura confermata. Restano **una ratifica** e **una seduta**.

## 1. Ratifica del pacchetto v2.1 (una parola: "ratifico", oppure le obiezioni)

Il decimo Gate 2 cieco ha dato PASS WITH CONDITIONS, nessun bloccante;
condizioni applicate (revisione 11). Il pacchetto:

- **`Aminds_Development_Manifest_v2.1.md`** — un solo processo bus (68000,
  Copper, Blitter, arbitraggio Agnus, DMA audio e disco, drive e medium,
  seriale, CIA) che esegue intero il loop del Reference a passi interi; Denise
  una linea indietro, l'uscita Paula, le metà lato host dei modelli HAL e la
  presentazione come processi a grana di linea; niente stima, budget, debito
  o attesa fra core; ε = 0; §17.6 dichiara solo il residuo esatto di
  `CLXDAT`, il lag dell'uscita audio e l'input al confine di passo. Nota di
  copertura: `docs/manifest_v2_1_covering_note.md`.
- **`Aminds_Strategic_Roadmap_v2.1.md`** — Skeleton e Independent Components
  riscritti di conseguenza; il margine SMP dichiarato in anticipo (≈ 1,4–1,5×
  sui titoli profilati, stima di Amdahl).
- **ADR-0063/0064/0065 revisione 11** — loop di linea, record per linea e
  merge residuo; il processo bus; il 68000 invariato e ε = 0.

Due restringimenti della tua rilettura, già riportati, che la ratifica
conferma: il **drive** sta nel processo bus; i **passi lato macchina** di
tastiera e puntatore si eseguono alla barriera contro lo stato vivo.

Dopo la ratifica apro la prima release implementativa dello Skeleton.

## 2. Seduta R0510-B: il flip al vertical blank (`r0510b-bench`)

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

## 3. Sedute board rimaste (quando vuoi)

- **R0472** joystick: un gamepad USB sul Pico, i criteri nel documento
  della release — oppure abbandono.
- **R-WB1** Workbench: il puntatore "busy" che resta su dopo
  scrittura-poi-lettura; cinque righe di stato con il puntatore su.
