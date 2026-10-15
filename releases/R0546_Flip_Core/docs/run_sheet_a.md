# R0546, seduta (a): la calibrazione del "flip core" e l'avvio di misura (quando vuoi, circa 20 minuti) — scritto il 2026-10-15

**Che cos'è.** È la prima delle due sedute di R0546 (il "flip core": il cambio d'immagine fatto da un core libero, il core 2, nel momento in cui lo schermo è vuoto, per togliere il tearing). L'hai approvata il 2026-10-15 con le parole «R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b». **La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo); io ho preparato i due kernel, gli script che leggeranno le catture e questo foglio.

**Nulla viene giudicato in questa seduta.** È una misura: serve a capire *come* il firmware applica il cambio d'immagine (subito, o solo all'inizio del quadro successivo) e *dove* cade, per scegliere poi i numeri del kernel finale. Se qualcosa non va come qui descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

Ci sono **due avvii**:
1. **Calibrazione** (circa 3–5 minuti): uno schermo a strisce che cambia passo ogni 6 secondi. **Tu fai le foto** (circa 60).
2. **Misura** (circa 5 minuti): *State of the Art* con il kernel di misura, fino a `t=260`. **Nessuna foto.**

---

## I kernel (già pronti)

Li ho costruiti io il 2026-10-15 da un clone pulito del commit `66d4240fc1c2…` del ramo `r0546-gate3`, con lo script `releases/R0546_Flip_Core/tests/target/build_flip_images.sh`, che ha superato tutti i suoi controlli. **Si riconoscono dal banner** (la prima riga della cattura): il kernel di calibrazione ha `r0546-bench-c` e ` flip-cal=on`; quello di misura ha `r0546-bench-m`, ` flip-core=on` e ` smp-cores=on`.

| avvio | kernel | da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|---|---|
| **1** | calibrazione `r0546-bench-c` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-cal/kernel8.img` | 636892 | `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` | nessuno (non legge dischi; puoi lasciare la cartella vuota) | `r0546_a1_cal.log` | dopo la riga `table end` **e** dopo aver fatto tutte le foto (sotto) |
| **2** | misura `r0546-bench-m` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-m-sota/kernel8.img` | 933068 | `bd164895709fc0640c58ab34b86d228f0688fea4a2d69c3ffb28ec7ac0635923` | `State of the Art (Spaceballs).adf` (una **copia**) | `r0546_a2_m_sota.log` | **`t=260`** |

Prima di copiare un kernel, se vuoi, controllalo: `sha256sum <file>` deve dare esattamente il valore della tabella.

**`config.txt` resta com'è** (nessuna modifica: la modalità a 50 Hz è quella di sempre).

**Sempre COPIE sulla scheda, mai gli originali.** Il dischetto dell'avvio 2 è una copia di `~/Amiga_Floppy/State of the Art (Spaceballs).adf`; l'originale non si tocca.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per i due avvii; cambia solo il `kernel8.img` (e, per l'avvio 2, il dischetto in `/aminds/disks/`, l'unico file lì dentro; gli altri nella cartella `parcheggio`).
- **Il firmware** dovrebbe essere quello di sempre (`start4.elf` del 18/06/2026, nessun `armstub*.bin`). **Se l'hai aggiornato, dimmelo prima di cominciare.** Alla fine ti chiederò: «il firmware è lo stesso?».

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella. Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_a1_cal.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_a1_cal.log
```

(Le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti: non serve fare niente a mano. L'ultima riga tagliata dallo spegnimento non è un danno.)

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta.

---

## Avvio 1: la calibrazione (con le foto)

### Che cosa vedrai

1. **Il passo 0 (la prova delle sei schermate), circa 25 secondi.** Lo schermo mostra, una dopo l'altra, **sei schermate**, ognuna per 2 secondi, e poi **tutte e sei di nuovo**:
   - strisce verticali bianche e nere con un riquadro nero al centro e dentro una grande **A**;
   - strisce verticali (spostate) con dentro una grande **B**;
   - poi una grande cifra **2**, una **3**, una **4**, una **5** (bianche su fondo nero, a tutto schermo).
   **Guarda e ricordati se le hai viste tutte e sei** (A, B, 2, 3, 4, 5) e se qualcuna era sbagliata (per esempio confusa, nera, o un'immagine diversa). Le foto del passo 0 sono **facoltative**: se ti è comodo, una foto per schermata va benissimo.

2. **I passi da 1 a 20, 6 secondi ciascuno (circa 2 minuti).** Lo schermo mostra **sempre la stessa immagine**: strisce verticali bianche e nere, il riquadro al centro con **A** o **B**, e **a volte una fascia orizzontale** in cui le strisce sono spostate. Sono normali tutte e due le cose: l'immagine intera (A o B) e la fascia. **In alto a sinistra c'è scritto il passo** (`STEP 01`, `STEP 02`, … `STEP 20`), e **sul bordo sinistro c'è un righello** con tacche e numeri di riga (000, 064, 128, …).

3. **Dopo il passo 20 il giro ricomincia da solo dal passo 1** (non finisce mai: si spegne a mano). Se ti sei perso un passo, **aspetta il giro dopo e rifallo**: non è un problema.

### Le foto (circa 60)

- **Tre foto per ogni passo da 1 a 20.** Va benissimo **una raffica da tre** (tre scatti di fila): l'immagine non cambia da un quadro all'altro. **Niente video.**
- **Scatta solo dopo che il numero del passo è sullo schermo da almeno un secondo** (quando appare `STEP 07`, conta "uno" e poi scatta).
- **Dove puntare il telefono:** di fronte allo schermo, **dritto** (non di sbieco), alla stessa altezza; deve entrare **tutta l'immagine**, in particolare **il numero del passo in alto a sinistra** e **il righello sul bordo sinistro**, da cima a fondo. Tieni fermo il telefono.
- **Luce normale, niente flash, niente "modalità notte"**, niente zoom digitale spinto. Se lo schermo riflette una lampada, spostati un poco.
- Le foto vanno tutte in una cartella sola: **`/home/francesco/projects/Aminds/logs/r0546_a_foto/`**. **I nomi dei file non contano** (lascia quelli del telefono): io riconosco il passo dal numero scritto sullo schermo nella foto. Se una foto è venuta male, scattane un'altra al giro dopo: non cancellare niente.

### Quando fermarsi

Spegni quando **hai tutte le foto** (tre per ogni passo, 1–20) **e** la cattura contiene la riga `[R0546 CAL] table end` (arriva subito dopo il passo 20 del primo giro, circa 2 minuti e mezzo dopo l'accensione). Per vederla in un secondo terminale:

```sh
watch -n 2 "grep -a '^\[R0546 CAL\]' /home/francesco/projects/Aminds/logs/r0546_a1_cal.log | tail -2"
```

Mostra le ultime righe della calibrazione: prima `grant`, `started`, `anchored`, poi `step 0 round 1/2`, `step 0 round 2/2`, poi una riga per passo (`step 1/20 …`, …), e dopo il passo 20 la tabella che finisce con `table end`. Va bene anche lasciarlo andare un giro o due in più.

---

## Avvio 2: la misura (*State of the Art*, nessuna foto)

1. Con la scheda sul PC: copia il kernel di misura come `kernel8.img` e metti in `/aminds/disks/` **solo** una copia di `State of the Art (Spaceballs).adf`.
2. Apri la cattura `r0546_a2_m_sota.log` e, se vuoi, il controllo del tempo:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_a2_m_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Avvio a freddo.** **Non toccare niente.** La demo parte da sola.
4. Quando l'ultima riga di stato arriva a **`t=260`**, stacca l'alimentatore e chiudi la cattura (circa 5 minuti).

Questo kernel cambia l'immagine con il nuovo metodo ma **senza ancora i numeri giusti** (sono quelli che sceglieremo dopo questa seduta): **potresti vedere tearing o qualche scatto, ed è normale; non giudicare niente**. Serve a contare quante volte un quadro viene ripetuto o saltato, perché tu lo veda prima della seduta (b). Nelle righe di stato, al posto di ` vs: off` di una volta, c'è un blocco che comincia con ` flip: on n=…`.

Se questo avvio va storto (nessuna immagine, righe di stato che smettono di arrivare, una riga `FATAL`): **non ripeterlo**, mandami la cattura. Non rende invalida la calibrazione: in quel caso lo rifaremo una volta all'inizio della seduta (b).

---

## Che cosa è normale

- Avvio 1: nella cattura il banner con `r0546-bench-c … flip-core=on flip-cal=on`, poi le righe `[R0546 CAL] grant virt_h=… buffers=…`, `started`, `anchored period_us=…` (circa 20000), le due righe del passo 0, poi una riga ogni 6 secondi. Nessuna riga di stato `[R0449 KS]` (in questo avvio la macchina Amiga non gira).
- Avvio 2: il banner con `r0546-bench-m … smp-cores=on flip-core=on`, le righe `[R0546] flip core: grant ok …`, `started …`, `anchored …`, poi le solite righe di stato ogni 5 secondi con il blocco ` flip: on …`.
- Lo schermo dell'avvio 1 non mostra nessun gioco: solo strisce, righello, numero del passo e la lettera.

## Che cosa ferma la seduta — fermati e dimmelo, non ripetere

- Una riga che comincia con `FATAL`, un blocco (le righe smettono di arrivare), una cattura vuota.
- Nell'avvio 1: le schermate del passo 0 diverse da quanto descritto, oppure nessuna immagine a strisce.
- Una riga `[R0546 CAL] anchor refused …` **non** è un motivo per ripetere: è un'informazione (la leggo io).

---

## Dopo la seduta, dimmi (con le tue parole)

1. Che le due catture sono in `logs/` (`r0546_a1_cal.log`, `r0546_a2_m_sota.log`) e le foto in `logs/r0546_a_foto/`.
2. **Passo 0:** hai visto tutte e sei le schermate (A, B, 2, 3, 4, 5)? Se no, quali mancavano o erano sbagliate?
3. **Il firmware è lo stesso** delle ultime sedute (`start4.elf` del 18/06/2026, nessun `armstub*.bin`)?
4. Qualsiasi cosa strana che hai notato (anche solo un dubbio).

**Nulla di questa seduta viene giudicato.** Dopo, io leggo le foto contro il righello e scrivo una tabella (la regola di lettura è fissata prima delle foto: una tacca del righello si legge al quarto, e due letture "coincidono" se distano al massimo 32 righe); poi due programmi indipendenti (uno in Python, uno in Perl) calcolano l'esito con la regola che hai approvato e devono dare lo stesso risultato. Se l'esito permette di proseguire, ti scriverò i numeri scelti (in un riquadro del foglio della seduta (b), dove potrai porre il veto) insieme alle cifre di ripetizioni e salti misurate nell'avvio 2; se invece una delle condizioni di arresto scatta, mi fermo e la release torna a te con il risultato.

**Durata:** circa 20 minuti in tutto (la calibrazione 3–5 minuti più le foto, la misura circa 5 minuti, più i cambi di scheda).
