# R0546, seduta di ripartenza: scheda SD nuova, firmware nuovo — tre avvii (quando vuoi, circa 40 minuti) — scritto il 2026-10-17

**Che cos'è.** Mi hai scritto: «Ok ho avuto un problema, la microsd del RPI4 si è corrotta ed ho dovuto formattarla.» e «io ho start4.elf del 6 ottobre». Tutte le sedute fin qui (compresa la seduta (a) di calibrazione, con i suoi risultati) sono state fatte con il `start4.elf` del **18 giugno 2026**, senza `armstub*.bin`. **Un `start4.elf` diverso è un firmware cambiato**, e il firmware è proprio la cosa che decide come il cambio d'immagine viene applicato e dove cade. Perciò **le misure della seduta (a) e i numeri che ne erano usciti restano sospesi** finché non rifacciamo la calibrazione sul firmware nuovo.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato in questa seduta**: sono misure e controlli. Se qualcosa non va come descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

Ci sono **tre avvii** (il quarto, i kernel di diagnosi, solo se serve):

| avvio | a che cosa serve |
|---|---|
| **1. La sonda** (circa 1 minuto) | Controlla che il "programmino" (lo stub) con cui il firmware nuovo parte e libera i core sia ancora quello che conosciamo. Se il firmware cambia, lo stub può cambiare, e i core 1–3 (da cui dipende il flip core) ne dipendono. È la regola che avevamo scritto per questo caso (la riga R-PROBE-FWREV). |
| **2. La calibrazione** (circa 5 minuti, con le foto) | La seduta (a) ripetuta, identica, sul firmware nuovo: *come* il firmware applica il cambio d'immagine e *dove* cade. L'ADR-0084 (D9 e D10) prevede una seduta in più per un caso come questo. |
| **3. Il controllo del kernel F** (circa 5 minuti) | Il kernel F si era bloccato a `t=75` su due titoli. Non sappiamo perché; un file del firmware rovinato sulla vecchia scheda è una delle cause possibili. Qui lo rifacciamo sulla scheda fresca per **vedere se si blocca ancora**. Non è la seduta (b) ripetuta: è un controllo. |
| **4. Solo se l'avvio 3 si blocca** | I kernel di diagnosi D1, poi D2, poi D3, come nel foglio di diagnosi. |

---

## 0. Preparare la scheda

Sulla partizione di avvio (FAT32):

1. **`start4.elf`** (il tuo file del 6 ottobre) e **`fixup4.dat`** della stessa provenienza (stesso pacchetto di firmware). **Nessun `armstub*.bin`.**
2. **`config.txt`**, copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`). Non modificarlo.
3. Il kernel, come `kernel8.img` (cambia a ogni avvio, vedi la tabella).
4. **`/aminds/disks/`** deve contenere **solo** una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più una cartella **`parcheggio`** (dove mettere gli altri dischetti, se ne hai).

**Prima di ogni altra cosa**, per favore: **copia il `start4.elf` e il `fixup4.dat` che metti sulla scheda in**

`/home/francesco/aminds-target-images/fw-2026-10-06/`

su questo PC (la cartella la crei tu, con quei due soli file). Io ne scriverò il **sha256** e il campo di versione/identificativo di costruzione (build-id) del firmware: **solo nomi e campi, mai i byte, nei documenti**. Se non la fai, dimmelo: la seduta si può fare lo stesso, ma non potrò dire con certezza *quale* firmware era.

---

## I kernel (già pronti)

| avvio | kernel | da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|---|---|
| **1** | sonda `r0534-probe` | `/home/francesco/projects/Aminds/build-r0534-probe-rpi4/kernel8.img` | 615372 | `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314` | non serve (non legge dischi) | `r0546_r1_probe.log` | riga `*** R0374 PASS`, oppure 30 s di silenzio |
| **2** | calibrazione `r0546-bench-c` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-restart/build-r0546-cal/kernel8.img` | 636892 | `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` | non serve | `r0546_r2_cal.log` | dopo la riga `table end` **e** dopo tutte le foto |
| **3** | kernel F `r0546-bench-f` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-f-sota/kernel8.img` | 933076 | `3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb` | copia di `State of the Art (Spaceballs).adf` | `r0546_r3_f_sota.log` | **`t=260`** (o il blocco) |
| **4a** (solo se il 3 si blocca) | D1 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d1/kernel8.img` | 933052 | `19737315bb3a8d3668c79ccc89523f224d6873d69ce56e42f066305a5cf35e1a` | idem | `r0546_r4_d1_sota.log` | `t=260` |
| **4b** (solo se D1 si blocca) | D2 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d2/kernel8.img` | 933052 | `0201d76bf15fa7881f1d8deebeccf36099b820f0fb5a3cf33ba7408670bf12ab` | idem | `r0546_r5_d2_sota.log` | `t=260` |
| **4c** (solo se D2 si blocca) | D3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d3/kernel8.img` | 933076 | `d45a7db8b81e827dcf8951cffedc6bcc7bf7a065e49b451491408e7b585dc81c` | idem | `r0546_r6_d3_sota.log` | `t=260` |

(Per il 4: i nomi delle catture seguono l'ordine D1, D2, D3: `r0546_r4_d1_sota.log`, `r0546_r5_d2_sota.log`, `r0546_r6_d3_sota.log`.)

**Si riconoscono dal banner** (la prima riga della cattura):
- sonda: `r0534-probe [layout=default kickstart=no … substrate-probe=on …]`;
- calibrazione: `r0546-bench-c` e ` flip-cal=on`;
- kernel F: `r0546-bench-f`, ` flip-core=on`, ` flip-cut=on` e ` smp-cores=on`;
- D1, D2, D3: `r0546-diag-d1`, `-d2`, `-d3` (come nel foglio di diagnosi).

**Controllo dei kernel:** prima di copiarne uno, se vuoi, `sha256sum <file>` deve dare esattamente il valore della tabella. Il kernel di calibrazione di questa seduta è stato **ricostruito da me dallo stesso commit `66d4240f`** della seduta del 15 ottobre e ha **lo stesso sha256** (`87f1d3c4…`): è lo stesso identico file di allora, non uno diverso. (Quello che trovi in `build-r0546-cal/`, senza `-restart`, è un'altra costruzione: **non usarlo**.)

**Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per tutti gli avvii; cambia solo il `kernel8.img` (e, dall'avvio 3, il dischetto: la copia di *State of the Art* in `/aminds/disks/`).

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella (cambia a ogni avvio). Vanno bene tutti e due i modi (esempio per l'avvio 1):

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_r1_probe.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_r1_probe.log
```

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. Il **primissimo avvio** con un firmware nuovo può essere un po' più lento: aspetta.

---

## Avvio 1: la sonda (circa 1 minuto)

1. Kernel 1 come `kernel8.img`. Cattura `r0546_r1_probe.log`. Avvio a freddo.
2. La sonda stampa una serie di righe (come il 9 ottobre), poi il "calcolatore" si riavvia come un'immagine normale e arriva alla riga **`*** R0374 PASS`**.
3. **Fermati** quando vedi `*** R0374 PASS`, **oppure** se per **30 secondi** non arriva più niente.
4. **Se la sonda si blocca** (le righe smettono di arrivare prima di `done`, o l'avvio non arriva a `R0374 PASS`): **segnalamelo e fermati qui, non andare avanti.** Il rilascio dei core potrebbe dipendere dallo stub del firmware, e con un firmware che non conosciamo non ha senso continuare a misurare. Mandami la cattura.

Quello che la sonda dice lo leggo io sul PC (confronto con lo stub pubblicato, con lo strumento della R0534); tu non devi fare niente.

---

## Avvio 2: la calibrazione (la seduta (a) ripetuta, con le foto)

Identico a `run_sheet_a.md`, avvio 1 (calibrazione). Qui il riassunto; per ogni dubbio vale il vecchio foglio.

1. Kernel 2 come `kernel8.img`. Cattura `r0546_r2_cal.log`. Avvio a freddo.
2. **Il passo 0, circa 25 secondi.** Lo schermo mostra, una dopo l'altra, **sei schermate** da 2 secondi, e poi **tutte e sei di nuovo**: strisce con un riquadro nero e una grande **A**; strisce spostate con una grande **B**; poi una grande cifra **2**, **3**, **4**, **5** (bianche su nero). **Dimmi che cosa mostra il passo 0: le hai viste tutte e sei (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?** Le foto del passo 0 sono facoltative (una per schermata).
3. **I passi da 1 a 20, 6 secondi ciascuno (circa 2 minuti).** Sempre le stesse strisce, il riquadro con **A** o **B**, a volte una fascia orizzontale spostata. In alto a sinistra c'è `STEP 01` … `STEP 20`; sul bordo sinistro un righello con le tacche. Dopo il passo 20 il giro ricomincia da solo.
4. **Le foto: tre per ogni passo da 1 a 20** (va bene una raffica da tre, niente video). Scatta solo dopo che il numero del passo è sullo schermo da almeno un secondo. Telefono dritto davanti allo schermo, tutta l'immagine in campo, **il numero del passo in alto a sinistra e il righello a sinistra, da cima a fondo**. Luce normale, niente flash, niente "modalità notte". I nomi dei file non contano.
5. **Le foto vanno in una cartella NUOVA: `/home/francesco/projects/Aminds/logs/r0546_r_foto/`** (non nella vecchia `r0546_a_foto/`, che non si tocca).
6. **Fermati** quando hai tutte le foto **e** la cattura contiene `[R0546 CAL] table end`:
   ```sh
   watch -n 2 "grep -a '^\[R0546 CAL\]' /home/francesco/projects/Aminds/logs/r0546_r2_cal.log | tail -2"
   ```
   Se ti sei perso un passo, aspetta il giro dopo.

---

## Avvio 3: il controllo del kernel F (circa 5 minuti, nessuna foto)

1. Kernel 3 come `kernel8.img`; in `/aminds/disks/` solo la copia di `State of the Art (Spaceballs).adf`. Cattura `r0546_r3_f_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_r3_f_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Fermati a `t=260`** (stacca l'alimentatore, chiudi la cattura).
4. **Se si blocca** (le righe `t=` non arrivano più per più di 15 secondi, di solito l'immagine si congela e la musica si ferma): **annota l'ultimo `t=`**, aspetta circa 30 secondi, stacca l'alimentatore, chiudi la cattura. **Il blocco non è un errore della seduta: è proprio il risultato che cerchiamo, non è un motivo per fermarsi.** Passa poi all'avvio 4.
5. **Se arriva a `t=260`: la seduta finisce qui.** (Non servono i kernel di diagnosi.)

---

## Avvio 4: i kernel di diagnosi (solo se l'avvio 3 si è bloccato)

Come in `run_sheet_diag.md`, nello stesso ordine e con la stessa regola:

1. **D1** fino a `t=260`. Se arriva a `t=260`: **fermati, la seduta è finita.**
2. **Solo se D1 si blocca** (annota il `t`): **D2** fino a `t=260`. Se arriva: **fermati.**
3. **Solo se D2 si blocca** (annota il `t`): **D3** fino a `t=260`. Dopo D3 la seduta è finita in ogni caso.

Nessun giudizio sul tearing. Per ogni kernel: stesso modo di catturare, stesso modo di staccare, annota se l'immagine si è congelata e se la musica si è fermata.

---

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, o il kernel non parte affatto;
- **nell'avvio 1: la sonda che si blocca** (vedi sopra: non andare avanti, mandami la cattura).

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`) **si annota e basta**: la cattura lo conserva e lo leggo io. Un blocco nell'avvio 3 o 4 è il risultato.

## Che cosa è normale

- Avvio 1: il banner della sonda, righe `probe …` e `dig …`, `done`, poi il banner di un'immagine normale e `[BOOT] 1-2 … 8` e `*** R0374 PASS`.
- Avvio 2: come nel vecchio foglio: `[R0546 CAL] grant …`, `started`, `anchored period_us=…` (circa 20000), le due righe del passo 0, una riga ogni 6 secondi, `table end`. Nessuna riga `[R0449 KS]`.
- Avvio 3 e 4: una riga `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok`, `started`, `anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. **Quali avvii hai fatto** (1, 2, 3, e 4a/4b/4c se servivano) e che le catture sono in `logs/` con i nomi della tabella e le foto in `logs/r0546_r_foto/`.
2. **Per ogni avvio con una demo (3 e 4): è arrivato a `t=260` o si è bloccato? Se si è bloccato, a quale `t`?** E quando si è bloccato: **l'immagine si è congelata? La musica si è fermata?**
3. **Quando arriva a `t=260`: l'immagine e la musica erano normali?** (solo una frase; non si giudica il tearing.)
4. **Il passo 0** della calibrazione: quali schermate hai visto (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?
5. **Conferma di quale firmware hai usato**: `start4.elf` del 6 ottobre 2026 (e `fixup4.dat` dello stesso pacchetto), nessun `armstub*.bin`, `config.txt` di `main` senza modifiche? E: hai copiato i due file in `/home/francesco/aminds-target-images/fw-2026-10-06/`?
6. Qualsiasi cosa strana che hai notato, anche solo un dubbio.

**Nulla di questa seduta viene giudicato.** Dopo, leggo la sonda e confronto con quella del 9 ottobre, leggo le foto contro il righello (con la stessa regola di lettura della seduta (a)), e ti riferisco. Finché la nuova calibrazione non è letta, **i numeri proposti dopo la seduta (a) restano sospesi**.

**Durata:** circa 40 minuti in tutto (sonda 1 minuto, calibrazione 5 più le foto, controllo F 5; più i kernel di diagnosi se servono, e i cambi di scheda).
