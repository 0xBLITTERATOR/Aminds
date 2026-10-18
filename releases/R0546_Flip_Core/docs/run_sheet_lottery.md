# R0546, la prova «a più disposizioni»: 32 avvii brevi, in una o più sedute — scritto il 2026-10-18

**Che cos'è.** Hai scritto **«ok test con più disposizioni»**. Questo foglio contiene quella prova.

**Perché.** Il blocco a `t=75` è capriccioso: ogni volta che ho cambiato anche poco il programma intorno al punto del blocco (D4, D9, D10, D10r), il blocco è sparito. Quindi un solo avvio riuscito non dimostra niente: potrebbe essere solo che il programma è finito in memoria in una "disposizione" fortunata. Per questo la prova usa **16 disposizioni diverse dello stesso programma**:

- **Gruppo U (16 kernel, da `u00` a `u15`):** il kernel **F**, quello che si blocca, **senza nessuna correzione**, sistemato in memoria in 16 modi diversi. Il programma è identico; cambia solo **dove** stanno le sue parti in memoria (come succede quando si ricompila). **`u00` è proprio F**, identico byte per byte (nel banner vedrai `r0546-bench-f`).
- **Gruppo X (16 kernel, da `x00` a `x15`):** lo stesso, **con la correzione candidata** (quella di D9: durante la "pulizia" dell'immagine appena disegnata il core 0 non si ferma a dare da mangiare alla musica), nelle **stesse 16 disposizioni**.

**Come si legge (deciso adesso, prima di ogni avvio):** se U si blocca in almeno 2 disposizioni e X in nessuna, la correzione è dimostrata; se X si blocca anche una sola volta, non lo è; se U si blocca in 0 o 1 disposizioni, la prova non dice niente. **Non devi giudicare tu**: annoti e vai avanti, la lettura la faccio io con due programmi indipendenti.

**Sono kernel di diagnosi (U) e candidati (X), non il prodotto.** La seduta è tua e solo tua (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato durante la seduta.**

---

## 0. Preparare la scheda (com'è adesso, una volta sola)

Sulla partizione di avvio (FAT32), **senza cambiare niente rispetto all'ultima volta**:

1. **`start4.elf`** del 6 ottobre e il suo **`fixup4.dat`**, quelli già sulla scheda (copia in `/home/francesco/aminds-target-images/fw-2026-10-06/`). **Nessun `armstub*.bin`.**
2. **`config.txt`** copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
3. In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più la cartella **`parcheggio`** per gli altri dischetti.
4. A ogni avvio cambia **solo** `kernel8.img`.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

---

## 1. Ogni avvio, sempre uguale

1. **Copia il kernel** della riga come `kernel8.img` sulla scheda.
2. **Controlla lo sha256 sulla scheda** (importante: i 32 file hanno quasi la stessa dimensione e si confondono facilmente):
   ```sh
   sha256sum /percorso/della/scheda/kernel8.img
   ```
   Le **prime 8 cifre** devono essere quelle della colonna «sha256 (prime 8)» della tabella; la colonna intera è sotto, se vuoi il controllo completo. **Se non coincidono, non avviare:** ricopia.
3. **Apri la cattura** con il nome della riga, **prima** di accendere:
   ```sh
   picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_lu00_sota.log
   ```
   (cambia `lu00` con il nome della riga: `lu01`, …, `lx15`).
4. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo. **Non toccare niente.**
5. **Fino a `t=100`.** Per seguire il tempo, in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_lu00_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s'"
   ```
   - **Se arriva a `t=100`:** stacca l'alimentatore, chiudi la cattura. Fatto.
   - **Se si blocca** (per **15 secondi** non arriva nessuna nuova riga `t=`; di solito l'immagine si congela e la musica si ferma): **annota l'ultimo `t=`**, poi stacca l'alimentatore e chiudi la cattura. Fatto. **Il blocco non è un errore della seduta: è un risultato.** Non ripetere l'avvio.
6. Spunta la riga nella lista in fondo e passa alla successiva.

**Un avvio dura circa 2 minuti e mezzo** (copia, controllo, 100 secondi, spegnimento).

---

## 2. L'ordine: prima tutto U, poi tutto X

**Prima i 16 avvii U (`u00` … `u15`), poi i 16 avvii X (`x00` … `x15`).** Puoi dividere in **sedute da 8 avvii** (circa 20-25 minuti ciascuna), in giorni diversi se vuoi:

| seduta | avvii |
|---|---|
| 1 | `u00` … `u07` |
| 2 | `u08` … `u15` |
| 3 | `x00` … `x07` |
| 4 | `x08` … `x15` |

Tra una seduta e l'altra **non cambiare niente sulla scheda** tranne `kernel8.img`. Se tra due sedute cambia qualcosa (firmware, `config.txt`, alimentatore, schermo), **dimmelo**.

---

## 3. I kernel (già pronti)

Costruiti dal commit **`d7c99960`** del ramo `r0546-gate3` (e ricostruiti identici, byte per byte, dal commit `2adf46ba`) (tabella completa anche in `releases/R0546_Flip_Core/tests/target/lot_images_r0546.txt`). Ogni kernel è il file `kernel8.img` nella sua cartella dentro `/home/francesco/projects/r0546-gate3-wt/`.

| n. | avvio | file da copiare come `kernel8.img` | banner | byte | sha256 (prime 8) | cattura (in `logs/`) |
|---|---|---|---|---|---|---|
| 1 | **`u00`** (è F) | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u00/kernel8.img` | `r0546-bench-f` | 933076 | **`3ad0408d`** | `r0546_lu00_sota.log` |
| 2 | **`u01`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u01/kernel8.img` | `r0546-lot-u01` | 933096 | **`d896449b`** | `r0546_lu01_sota.log` |
| 3 | **`u02`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u02/kernel8.img` | `r0546-lot-u02` | 933116 | **`5b332731`** | `r0546_lu02_sota.log` |
| 4 | **`u03`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u03/kernel8.img` | `r0546-lot-u03` | 933136 | **`a2282b34`** | `r0546_lu03_sota.log` |
| 5 | **`u04`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u04/kernel8.img` | `r0546-lot-u04` | 933092 | **`13c4a9f2`** | `r0546_lu04_sota.log` |
| 6 | **`u05`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u05/kernel8.img` | `r0546-lot-u05` | 933112 | **`12fb7195`** | `r0546_lu05_sota.log` |
| 7 | **`u06`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u06/kernel8.img` | `r0546-lot-u06` | 933132 | **`46286d4c`** | `r0546_lu06_sota.log` |
| 8 | **`u07`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u07/kernel8.img` | `r0546-lot-u07` | 933088 | **`0c471a81`** | `r0546_lu07_sota.log` |
| 9 | **`u08`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u08/kernel8.img` | `r0546-lot-u08` | 933108 | **`2c4116bd`** | `r0546_lu08_sota.log` |
| 10 | **`u09`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u09/kernel8.img` | `r0546-lot-u09` | 933128 | **`23be9d84`** | `r0546_lu09_sota.log` |
| 11 | **`u10`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u10/kernel8.img` | `r0546-lot-u10` | 933084 | **`f449dfbc`** | `r0546_lu10_sota.log` |
| 12 | **`u11`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u11/kernel8.img` | `r0546-lot-u11` | 933104 | **`f6148f85`** | `r0546_lu11_sota.log` |
| 13 | **`u12`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u12/kernel8.img` | `r0546-lot-u12` | 933124 | **`6154fe28`** | `r0546_lu12_sota.log` |
| 14 | **`u13`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u13/kernel8.img` | `r0546-lot-u13` | 933080 | **`7790b895`** | `r0546_lu13_sota.log` |
| 15 | **`u14`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u14/kernel8.img` | `r0546-lot-u14` | 933100 | **`a8a453f7`** | `r0546_lu14_sota.log` |
| 16 | **`u15`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u15/kernel8.img` | `r0546-lot-u15` | 933120 | **`fc5fa397`** | `r0546_lu15_sota.log` |
| 17 | **`x00`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x00/kernel8.img` | `r0546-lot-x00` | 933076 | **`d3146903`** | `r0546_lx00_sota.log` |
| 18 | **`x01`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x01/kernel8.img` | `r0546-lot-x01` | 933096 | **`4ff01423`** | `r0546_lx01_sota.log` |
| 19 | **`x02`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x02/kernel8.img` | `r0546-lot-x02` | 933116 | **`749bee75`** | `r0546_lx02_sota.log` |
| 20 | **`x03`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x03/kernel8.img` | `r0546-lot-x03` | 933136 | **`1f35d2f7`** | `r0546_lx03_sota.log` |
| 21 | **`x04`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x04/kernel8.img` | `r0546-lot-x04` | 933092 | **`cd493b0d`** | `r0546_lx04_sota.log` |
| 22 | **`x05`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x05/kernel8.img` | `r0546-lot-x05` | 933112 | **`0b326f7a`** | `r0546_lx05_sota.log` |
| 23 | **`x06`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x06/kernel8.img` | `r0546-lot-x06` | 933132 | **`643caf37`** | `r0546_lx06_sota.log` |
| 24 | **`x07`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x07/kernel8.img` | `r0546-lot-x07` | 933088 | **`8666a126`** | `r0546_lx07_sota.log` |
| 25 | **`x08`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x08/kernel8.img` | `r0546-lot-x08` | 933108 | **`e003a1bf`** | `r0546_lx08_sota.log` |
| 26 | **`x09`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x09/kernel8.img` | `r0546-lot-x09` | 933128 | **`ef1191b0`** | `r0546_lx09_sota.log` |
| 27 | **`x10`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x10/kernel8.img` | `r0546-lot-x10` | 933084 | **`d9eee248`** | `r0546_lx10_sota.log` |
| 28 | **`x11`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x11/kernel8.img` | `r0546-lot-x11` | 933104 | **`65360295`** | `r0546_lx11_sota.log` |
| 29 | **`x12`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x12/kernel8.img` | `r0546-lot-x12` | 933124 | **`b9b9327f`** | `r0546_lx12_sota.log` |
| 30 | **`x13`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x13/kernel8.img` | `r0546-lot-x13` | 933080 | **`e43f8329`** | `r0546_lx13_sota.log` |
| 31 | **`x14`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x14/kernel8.img` | `r0546-lot-x14` | 933100 | **`bcdfb885`** | `r0546_lx14_sota.log` |
| 32 | **`x15`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x15/kernel8.img` | `r0546-lot-x15` | 933120 | **`e3ce95c4`** | `r0546_lx15_sota.log` |

**Gli sha256 completi** (per il controllo completo: `sha256sum` sulla scheda deve dare esattamente il valore della riga):

```
3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb  u00
d896449bd7d52fdbe51ffc9f1c999488d8c8fde836ec0ff48762bcd5a3fb296f  u01
5b332731458553bd7996b02a84fe12b80785afe0065f3e3c2abd6463f094d39f  u02
a2282b34c1d8da3cc8d860ab5753bff5ef14ecf8c14f6d70aa9230028a8aa9ba  u03
13c4a9f21a7b3eccb026783a3a8714d7511ed9e376390a72bf17f4d0e971e4dd  u04
12fb7195166265634946280253e5f0ca52188d39547292510d15b1beb2e09418  u05
46286d4c3f8dd9003b0899cec79d713ff1e0b42c020c443d91a73ddda127059e  u06
0c471a81a85c8a9b900be1697723ef50812f34534b8a30573711b8b44c0c1364  u07
2c4116bdfae9f6065da05f89222c2dd84cb6f9b139b99672160d49beeb6f7b35  u08
23be9d849d878a054e9bc4202b81b4b747ab2d280839e9891ac67fa6327c309a  u09
f449dfbca8a19493639771fc6b05157b81a10306f70c36d14f502d1a08b4dd0e  u10
f6148f8517e54e01b9ab84c7de1ee832dd68bb4466270fef0c3699b2724c1dcd  u11
6154fe28e1b9889143d4ed83f5794c5733e051f3bec39d751041f3cb4aa4f930  u12
7790b8958992561ebdd25a9174ab93829632edff8bba91070b2805242b2aa273  u13
a8a453f7383f0fc1877ca86c8bc6657e23e32f30d4e7fedcf0b42aa255e5521d  u14
fc5fa397c9bef01c6bc980170ebb9f9cc69e1414073dc7d10d0e5f25dd8c37c6  u15
d3146903ed866a8dfd6bc5e0e81bff4cfb726d7ce104980570f3e60060491a32  x00
4ff01423e463dd7451a483fc2488c72a6e442157de909348a3f76882461f0f7f  x01
749bee758d9d436b05d7ccab0348a8ed18b8856910a430b647fc42d95e59126c  x02
1f35d2f7420e06284a49494abd383bee884c7ff3d46777977644fb157827a168  x03
cd493b0d5af68bcebf7ee4c255b71e54592111355cf2a831d84d484265614df2  x04
0b326f7af2558a1d63fadd6e46ce376d1c0a166c52e63196beb50eca963e7b62  x05
643caf377764b353a59a7806403400a935a76a14efb25c1bf231ae1440150fa4  x06
8666a12699aab27736fdecf59859d6dba89cd2f8f4de38b9ff17fafba2927905  x07
e003a1bfeac6565719d239f0ba00dda4e874afaf51a4ac293e99fc1520fae9dd  x08
ef1191b0926f07b20dd9e544d64c0ebcdc5bbbd2dd2b29a246b4d0f4d1617517  x09
d9eee248e382d367c1ef094dffeea0fd00fbd8bb68c9203b05a182b566968b10  x10
65360295fb971b920296713893a86d2952a80dcdd32de33e8895eb5771e9cde9  x11
b9b9327ff6d28f78f1732fc102faa7844dccb3cbf955efaab3cb9b959e9c9218  x12
e43f832945db1f8ba168aa0289ffdfbf53cf85aec66647cdaf2c7d872d61a69d  x13
bcdfb885e051b5962760b564b6d4e12d881006547b38f7b63df03d82768883dd  x14
e3ce95c43b4ada66cf83ca7fbca0aca930d2a781fdbd4c69d35cf9f1fdb6a6d9  x15
```

**Si riconoscono dal banner** (la prima riga della cattura, `=== Aminds IMAGE: … ===`): `u00` dice **`r0546-bench-f`** (è F); gli altri dicono **`r0546-lot-u01`** … **`r0546-lot-u15`** e **`r0546-lot-x00`** … **`r0546-lot-x15`**. Il resto del banner è lo stesso per tutti e 32: `[layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk=State of the Art (Spaceballs).adf]`.

Li ho costruiti io da un clone pulito del commit indicato sopra, ramo `r0546-gate3`, con tutti i controlli superati. **Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante l'avvio.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**, e **l'audio acceso**.

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: lo sha256 sulla scheda non è quello della riga anche dopo averlo ricopiato, o il banner non è quello della riga, o il kernel non parte affatto (nessuna riga).

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`, righe strane) **si annota e basta**: la cattura lo conserva e lo leggo io.

## Che cosa è normale

Tutto come con F: `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=-4907 m=1000)`, `[R0546] flip core: anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 cut=1 mode=…`. Le 32 versioni si comportano allo stesso modo finché non si bloccano: l'unica differenza che ci aspettiamo è **se** e **quando** si bloccano.

---

## Dopo ogni seduta, dimmi (con le tue parole)

1. Quali catture sono in `logs/` (i nomi `r0546_lu…` / `r0546_lx…`).
2. Per ogni avvio bloccato: **il kernel e l'ultimo `t=`**. (Se ti va: l'immagine si è congelata? la musica si è fermata nello stesso istante?)
3. Se qualcosa sulla scheda è cambiato rispetto alla seduta precedente.
4. Qualsiasi cosa strana, anche solo un dubbio. La copio parola per parola, in italiano.

**Nulla di questa prova viene giudicato durante le sedute.** Alla fine leggo le 32 catture con due programmi indipendenti e ti dico quale delle tre risposte esce (dimostrata / non dimostrata / non dice niente) e con quanta forza. La decisione resta tua.

---

## Lista da spuntare

Seduta 1 — U, prima metà

- [ ] `u00` (è F) → `r0546_lu00_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u01` → `r0546_lu01_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u02` → `r0546_lu02_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u03` → `r0546_lu03_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u04` → `r0546_lu04_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u05` → `r0546_lu05_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u06` → `r0546_lu06_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u07` → `r0546_lu07_sota.log` — arrivato a 100 / bloccato a t=____

Seduta 2 — U, seconda metà

- [ ] `u08` → `r0546_lu08_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u09` → `r0546_lu09_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u10` → `r0546_lu10_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u11` → `r0546_lu11_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u12` → `r0546_lu12_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u13` → `r0546_lu13_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u14` → `r0546_lu14_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u15` → `r0546_lu15_sota.log` — arrivato a 100 / bloccato a t=____

Seduta 3 — X, prima metà

- [ ] `x00` → `r0546_lx00_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x01` → `r0546_lx01_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x02` → `r0546_lx02_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x03` → `r0546_lx03_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x04` → `r0546_lx04_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x05` → `r0546_lx05_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x06` → `r0546_lx06_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x07` → `r0546_lx07_sota.log` — arrivato a 100 / bloccato a t=____

Seduta 4 — X, seconda metà

- [ ] `x08` → `r0546_lx08_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x09` → `r0546_lx09_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x10` → `r0546_lx10_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x11` → `r0546_lx11_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x12` → `r0546_lx12_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x13` → `r0546_lx13_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x14` → `r0546_lx14_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x15` → `r0546_lx15_sota.log` — arrivato a 100 / bloccato a t=____

**Durata:** circa 20-25 minuti per seduta da 8 avvii; 1 ora e mezza circa in tutto.
