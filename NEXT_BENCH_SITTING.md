# Cosa serve da Francesco — 2026-10-03 (dopo la prima seduta R0472)

Fatto oggi su tua parola: Erratum E1 "(i)", chiusura di Frozen Reference e
Perceptual Oracle, `REFERENCE_SCOPE.md` ratificato, scelte A e A2 con la
rilettura confermata. Non resta nulla di urgente: sotto l'immagine per le sedute future e le due
sedute facoltative.

## 000. Joystick: la prova con un hub USB alimentato (dopo la seduta diagnostica)

**Esito della seduta diagnostica** (`releases/R0472_Joystick_Delivery_Path/docs/gate4_diag1.md`):
il joystick si presenta bene, riceve la configurazione, poi **sparisce dalla
linea** proprio quando il Pico gli chiede la descrizione dei suoi tasti, e la
libreria USB del Pico si blocca (`PANIC Invalid speed`). Due spiegazioni:
il joystick resta senza corrente quando si accende del tutto (H1), oppure è
il suo firmware a scollegarsi e ricollegarsi in un'altra modalità (H2).

**La prova che le separa:** un **hub USB con il suo alimentatore** (non uno
alimentato solo dal cavo) tra il Pico e il joystick.

1. Firmware diagnostico ancora sul Pico (`build-rp2040-diag/aminds_kbd.uf2`,
   `b5181aa3…`); filo RX dell'adattatore ancora sul **Pico GP4 (pin 6)**,
   masse come oggi; Pico alimentato come oggi.
2. **Alimentatore dell'hub collegato alla presa e acceso** (la sua spia, se
   ce l'ha, accesa) **prima** di tutto il resto.
3. Cavo del Pico (la porta USB del Pico, con l'adattatore OTG come oggi)
   nella porta **a monte** dell'hub; il **joystick** in una porta dell'hub.
4. Avvia la cattura: `stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee ~/r0472_diag2_hub.txt`
5. Dai corrente al Pico. Aspetta 15 secondi, muovi lo stick e premi i due
   tasti, poi Ctrl-C e **mandami** `~/r0472_diag2_hub.txt`.

Se non hai un hub alimentato, dimmelo: c'è un'altra strada (far chiedere al
Pico le stringhe del joystick prima di configurarlo, come fa Linux), ma
prima voglio escludere la corrente.

## 00. Seduta diagnostica del joystick (breve, solo Pico) — 2026-10-03

La seconda seduta ha detto che il Pico non "monta" mai il Competition Pro:
zero pacchetti, mentre tastiera e mouse funzionano con lo stesso firmware
(`releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting2.md`). Il
firmware diagnostico stampa, su un secondo filo, il registro della libreria
USB del Pico: mi dice a quale passo il joystick si ferma.

1. **Flasha il firmware diagnostico:** Pico scollegato dal banco, BOOTSEL
   premuto mentre lo colleghi al PC, poi copia
   `/home/francesco/projects/Aminds/build-rp2040-diag/aminds_kbd.uf2`
   (98 816 byte, sha256 `b5181aa3d93a910b…`) sull'unità RPI-RP2.
2. **Rimetti il Pico sul banco come oggi**, alimentato **esattamente come
   oggi** (lo stesso modo con cui tastiera e mouse funzionano).
3. **Sposta un solo filo:** il filo RX dell'adattatore USB-seriale che oggi
   va al Pi (GPIO14, pin 8) va sul **Pico GP4 (pin 6)**. La massa
   dell'adattatore resta dov'è: è già comune con il Pico (Pico pin 3, Pi
   pin 6). Il Pi non serve per questa prova, ma se il Pico prende
   alimentazione dal Pi, il Pi deve restare acceso.
4. **Avvia la cattura** prima di dare corrente:
   ```sh
   stty -F /dev/ttyUSB0 115200 raw -echo
   cat /dev/ttyUSB0 | tee ~/r0472_diag_pico.txt
   ```
5. **Joystick sul Pico, poi dai corrente.** Deve comparire la riga
   `=== aminds_kbd DIAG ...`. Aspetta 10 secondi.
6. **Stacca il joystick, aspetta 3 secondi, ricollegalo.** Aspetta 10 secondi.
7. **Per confronto:** stacca il joystick e collega la **tastiera**. Aspetta 10
   secondi (qui il registro deve arrivare fino a `[DIAG] HID mount`).
8. Ferma la cattura (Ctrl-C) e **mandami** `~/r0472_diag_pico.txt`.

Dopo la prova: riflasha il firmware normale
(`build-rp2040/aminds_kbd.uf2`, `c27afdec…`) e rimetti il filo RX sul Pi
(GPIO14, pin 8).

## 0. Dopo la prima seduta R0472 (2026-10-03)

**Esito della prima seduta** (`releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting1.md`):

- **Il pad non è mai stato visto dal Pico.** Dopo lo scambio tastiera → pad,
  `kbd_packets` resta fermo a 33 per oltre due minuti, con il collegamento
  pulito (zero errori). Qualunque pad HID montato manda almeno un pacchetto,
  anche quando viene rifiutato. Quindi TinyUSB non l'ha mai montato come HID.
  Il firmware non c'entra: l'immagine ricompilata da zero contiene lo stesso
  codice del gamepad agli stessi indirizzi.
- **La macchina nuova ha perso tempo reale nel gioco.** Da t ≈ 50 s tutti i
  campi sono in ritardo e l'anticipo scende fino a −3,4 s (`ratio` 95–99). È
  il segnale che R0518 aveva registrato (R-DN6). Non so ancora se dipenda da
  R0518 o da Bubble Bobble, che sulla scheda non era mai girato.

### Fatto dopo la prima seduta

Il tuo joystick (Speedlink COMPETITION PRO EXTRA USB, `0079:181c`) l'ho letto
dalla VM: è un HID standard, ma **lo stick muove gli assi X/Y e non la croce
"hat"**. Su tua parola ("continua") la mappatura C-PAD1 ora legge anche gli
assi (soglia: il quarto esterno della corsa, convenzione C-PAD2). Il firmware
del Pico è ricompilato e collaudato sull'host (90 controlli, 0 errori).

### Seconda seduta R0472 — il joystick, con il firmware nuovo

1. **Riflasha il Pico:** BOOTSEL premuto mentre lo colleghi al PC, poi copia
   `/home/francesco/projects/Aminds/build-rp2040/aminds_kbd.uf2` (64 000
   byte, sha256 `c27afdec2e3aab40…`, ricompilato da zero il 2026-10-03 alle 16:18) sull'unità RPI-RP2.
2. **Kernel:** stesso percorso e stesso nome della prima seduta, ma
   **ricompilato il 2026-10-03 alle 16:22** sulla macchina di R0519
   (880 492 byte, sha256 `9b2308e60349ce16…`, controllo dell'immagine 40/0):
   `/home/francesco/projects/Aminds/build-r0472-rpi4/kernel8.img`
   (banner `r0472-joystick`), con il gioco come `/aminds/disks/joy.adf`.
   Copialo di nuovo nella partizione di boot: quello della prima seduta è
   più vecchio.
3. **Collegamenti, alimentazione e masse:** come nella prima seduta.
4. **Prova a freddo:** collega il **joystick** al Pico **prima** di dare
   alimentazione, avvia la cattura
   (`stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee ~/r0472_s2_uart.txt`),
   poi accendi. Guarda il valore di `kbd_packets`: se sale (anche di un
   pacchetto al secondo), il Pico ha montato il joystick.
5. Se il gioco parte con il fuoco, gioca: J2–J7 della prima seduta. Se vuole
   il tasto 1, stacca il joystick, attacca la tastiera, premi 1, poi rimetti
   il joystick: così vediamo anche il collegamento a caldo.
6. **Mandami** l'esito e la cattura.

### Seduta facoltativa: confronto di velocità (R-DN6), solo tastiera

Due kernel, lo stesso disco `joy.adf`, lo stesso banco, **la tastiera sul
Pico** (il pad non serve). Per ciascuno: copia il kernel nella partizione di
boot al posto di `kernel8.img`, avvia la cattura, accendi, premi **1** per
iniziare lo stage 1, poi lascia andare il gioco per **due minuti** senza
toccare niente.

| giro | kernel da copiare | banner atteso | cattura |
|---|---|---|---|
| A | `/home/francesco/projects/Aminds/build-r0472-ref-rpi4/kernel8.img` (macchina prima di R0518) | `r0472-ref` | `~/r0472_ref_uart.txt` |
| B | `/home/francesco/projects/Aminds/build-r0472-rpi4/kernel8.img` (macchina di R0519, ricompilato alle 16:22) | `r0472-joystick` | `~/r0472_new_uart.txt` |

La cattura, per ogni giro:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee ~/r0472_ref_uart.txt     # nel giro B: ~/r0472_new_uart.txt
```

Collegamenti, alimentazione e masse come nella prima seduta: Pico GP0 (pin 1)
→ Pi GPIO15 (pin 10), masse comuni (Pico pin 3, Pi pin 6, massa
dell'adattatore), console da GPIO14 (pin 8), la tastiera sulla porta USB del
Pico.

**Mandami** le due catture, e dimmi se in uno dei due giri il gioco o la
musica ti sembrano più lenti. Con questo confronto so se il rallentamento è
di R0518 o del gioco.

*Da sapere (trovato il 2026-10-03, R-DN9):* il kernel B ha un difetto che A
non ha. Sulla scheda, le collisioni hardware tra sprite e playfield non
arrivano mai al gioco (il registro `CLXDAT` resta sempre a zero). Se Bubble
Bobble le usa, nel giro B potresti vedere cose strane (un nemico che non ti
colpisce, una bolla che attraversa un nemico). Se succede, scrivimelo: è
questo difetto e non serve un'altra prova. R0520 lo corregge.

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
