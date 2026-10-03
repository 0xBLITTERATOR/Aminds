# Cosa serve da Francesco — 2026-10-03

Fatto oggi su tua parola: Erratum E1 "(i)", chiusura di Frozen Reference e
Perceptual Oracle, `REFERENCE_SCOPE.md` ratificato, scelte A e A2 con la
rilettura confermata. Non resta nulla di urgente: sotto l'immagine per le sedute future e le due
sedute facoltative.

## 1. Ratificato (2026-10-02, sera)

Manifest v2.1, Roadmap v2.1 e ADR-0063/0064/0065 rev. 11 sono in vigore;
R0510-B parcheggiata fino a *Components on Cores* per tua scelta. La prima
release implementativa dello Skeleton (R0517, loop di linea e barriera) è
congelata il 2026-10-03; R0518 (Denise staccata, ADR-0066 ratificata lo
stesso giorno) è implementata e collaudata sull'host: le tre demo identiche
al golden, ε = 0. Nessuna decisione aperta oggi.

**Nome dell'immagine cambiato.** Da R0518 la macchina sulla scheda è quella
nuova (Denise come processo separato). Il comando qui sotto la compila con il
nome `r0518-bench`, così una cattura non può essere attribuita alla macchina
vecchia. Le righe sono identiche a quelle di prima; sull'host la macchina
nuova costa il 17 % in più di tempo (Denise rigioca la riga sullo stesso core,
finché *Components on Cores* non la sposta). Sulla scheda non è misurato:
se in una seduta vedi la demo rallentare rispetto a `r0510c-bench`, dimmelo.

## 2. R0510-B: seduta negativa, ritirata — immagine da usare d'ora in poi: `r0518-bench` (prima `r0510c-bench`)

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
      -DAMINDS_IMAGE_NAME=r0518-bench \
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
