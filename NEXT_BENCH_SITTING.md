# Cosa serve da Francesco — 2026-10-03 (seduta R0472 pronta)

Fatto oggi su tua parola: Erratum E1 "(i)", chiusura di Frozen Reference e
Perceptual Oracle, `REFERENCE_SCOPE.md` ratificato, scelte A e A2 con la
rilettura confermata. Non resta nulla di urgente: sotto l'immagine per le sedute future e le due
sedute facoltative.

## 0. Seduta R0472 — il joystick (preparata 2026-10-03)

**Scopo (criterio D12):** un gamepad USB vero fa giocare un gioco vero. È
l'unico criterio di R0472 che non gira sull'host; gli altri undici sono già
verdi.

### Cosa ti serve

- **Un gamepad USB HID con croce direzionale riportata come "hat".** Molti pad
  generici (modalità DirectInput) lo fanno. Un pad Xbox in modalità XInput
  **non è HID** e il Pico lo rifiuterà. Vengono usati la croce e i primi due
  pulsanti nell'ordine del descrittore: il primo è il fuoco, il secondo il
  fuoco 2 (pochi giochi lo usano). Lo stick analogico **non** è usato (C-PAD1).
- **Un ADF di un gioco che usa il joystick nella porta 2**, cioè quella
  destra, dove ogni gioco Amiga lo aspetta. Nessuno dei tre dischi che hai già
  usa il joystick.
- Il banco della seduta del mouse del 20 settembre (R0471/R0473, accettata),
  **senza tastiera**: il Pico ha una sola porta USB e non c'è hub alimentato.

### Preparazione (una volta)

1. **Il disco.** Copia il tuo gioco sulla scheda SD, nella cartella delle
   immagini, **con questo nome esatto**:
   `/aminds/disks/joy.adf`. Usa una copia: Aminds scrive sul disco le
   modifiche del gioco (salvataggi, punteggi).
2. **Il kernel.** Copia
   `/home/francesco/projects/Aminds/build-r0472-rpi4/kernel8.img` nella
   partizione di boot della SD al posto di `kernel8.img`. È già compilato
   (879 308 byte, controllo di boot 40/0) ed è la macchina nuova di R0518: il
   percorso del joystick è lo stesso codice di prima.
3. **Il firmware del Pico.** È lo stesso file della seduta del mouse
   (`aminds_kbd.uf2`, sha256 `257d3d0cce2f8cf3…`); riflashalo per sicurezza:
   tieni premuto **BOOTSEL** mentre colleghi il Pico al PC con il cavo USB,
   compare l'unità **RPI-RP2**, copiaci
   `/home/francesco/projects/Aminds/build-rp2040/aminds_kbd.uf2`; il Pico si
   riavvia da solo e l'unità sparisce.

### Collegamenti, alimentazione e masse (come il 20 settembre)

- **Dati:** Pico **GP0** (pin 1) → Pi **GPIO15 / RXD** (pin 10).
- **Masse comuni, obbligatorie:** Pico **GND** (pin 3) ↔ Pi **GND** (pin 6). E
  anche la massa dell'adattatore della console ↔ Pi GND.
- **Console per la cattura:** RX dell'adattatore ← Pi **GPIO14 / TXD**
  (pin 8). Il TX dell'adattatore **non** va su GPIO15: quello era l'eco della
  terza seduta di R0470.
- **Alimentazione:** il Pi dal suo alimentatore. Il Pico come nella seduta
  del mouse: non alimentarlo da due parti contemporaneamente. **Il gamepad
  prende i 5 V dalla porta USB del Pico** (con l'adattatore OTG): collegalo
  lì, da solo. Un pad con vibrazione o luci molto assorbenti potrebbe non
  enumerarsi, lo stesso limite che ha impedito il caso F del mouse.

### Esecuzione

1. Sul PC avvia la cattura della console:
   ```sh
   stty -F /dev/ttyUSB0 115200 raw -echo
   cat /dev/ttyUSB0 | tee ~/r0472_uart.txt
   ```
2. Collega il gamepad al Pico, poi accendi il Pi.
3. **Controlla il banner:** deve dire `r0472-joystick` e `disk=joy.adf`. Se
   dice altro, la SD non ha il kernel o il disco giusti.
4. Il gioco parte da solo dal disco. I casi da provare:

| # | caso | cosa deve succedere |
|---|---|---|
| J1 | il gioco si avvia e accetta il fuoco per iniziare | parte |
| J2 | le quattro direzioni, una alla volta | il personaggio si muove nelle quattro direzioni giuste |
| J3 | le diagonali | si muove in diagonale |
| J4 | il primo pulsante | il fuoco funziona |
| J5 | lasci la croce | si ferma subito: nessuna direzione resta premuta |
| J6 | stacchi il pad durante il gioco | il movimento si ferma |
| J7 | lo ricolleghi | funziona di nuovo entro un secondo |
| J8 | il secondo pulsante, solo se il gioco lo usa | il fuoco 2 funziona |

5. **Mandami** l'esito di ogni caso e il file `~/r0472_uart.txt`.

**Se non si muove niente:** non è detto che sia un guasto. Un pad senza "hat"
viene rifiutato e **sul Pi non si vede** (residuo R-PAD1): nella cattura
`kbd_packets` cresce solo per il traffico di base. Prova un altro pad, e
mandami comunque la cattura.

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
