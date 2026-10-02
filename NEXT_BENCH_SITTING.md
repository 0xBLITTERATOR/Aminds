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

## 2. R0510-B: seduta negativa, ritirata — immagine da usare d'ora in poi: `r0510c-bench`

La tua terza seduta (banda in alto peggiorata, tearing dentro il quadro,
musica che finisce prima) ha dato i numeri che servivano: ogni riallineamento
ha aspettato un periodo intero (il tag del firmware ritorna ≥ 1,5 ms dopo il
vsync), e un terzo dei flip è uscito in ritardo fino a un campo, perché un
singolo passo della macchina (un blit che tiene il bus) dura fino a 14 ms e
il poll non può girare. Il flip va emesso **fuori** dal loop della macchina:
da un interrupt timer o da un altro core. Dettagli e opzioni nel documento
della release.

**Ritirata come default la sera stessa.** Per qualunque seduta futura
(R0472, R-WB1) ricompila così — è il comportamento di R0510-A (50 Hz, flip
immediato) con il codice di R0510-B dormiente:

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0510c-bench \
      -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf" \
      -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
cmake --build build-rpi4-kickstart -j4
```

**Una scelta tua, senza fretta:** per il flip asincrono serve un interrupt
timer su core 0 — con il GIC del firmware (la stessa decisione sulle fonti
che attende l'SMP Substrate) oppure con `enable_gic=0` e l'instradamento
legacy, da verificare nel datasheet BCM2711 — oppure si aspetta che la
presentazione vada su un altro core (Components on Cores), che è dove v2.1
la mette. Fino ad allora R0510-B resta parcheggiata e la banda di R0510-A
resta dichiarata.

## 3. Sedute board rimaste (quando vuoi)

- **R0472** joystick: un gamepad USB sul Pico, i criteri nel documento
  della release — oppure abbandono.
- **R-WB1** Workbench: il puntatore "busy" che resta su dopo
  scrittura-poi-lettura; cinque righe di stato con il puntatore su.
