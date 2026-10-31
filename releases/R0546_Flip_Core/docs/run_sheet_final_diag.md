# R0546, ultima seduta di diagnosi: sonda, calibrazione, D7 e D6 — quattro avvii (quando vuoi, circa 45 minuti) — scritto il 2026-10-17

**Che cos'è.** È la seduta che hai scelto rispondendo **«a»**: «un'ultima seduta di diagnosi, D6 e D7, insieme alla sonda e alla ricalibrazione». Ti avevo anche detto che D7 usa il **core 3**, che secondo l'ADR-0084 (D1.1) deve restare fermo: lo usiamo **solo per questa diagnosi**, mai nel prodotto. La tua «a» copre anche questo.

Dove siamo: i kernel con il **taglio** acceso (F, D1, D2, D5) si bloccano tutti tra `t=75` e `t=80`; D3 (taglio spento) e D4 (la traccia) sono arrivati in fondo. Guardando bene ho visto che D4 cambiava **due cose insieme**: il tempo (le sue scritture rallentavano il core 0) e **la disposizione dei dati in memoria**. Quindi non sappiamo ancora se il blocco dipende dal *tempo* o dalla *memoria*. Questa seduta serve a separarle, e (se il blocco arriva) a vedere **esattamente dove** si ferma il core 0.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato in questa seduta**: sono misure e controlli. Se qualcosa non va come descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

| avvio | a che cosa serve |
|---|---|
| **1. La sonda** (circa 1 minuto) | Il firmware della scheda nuova (il `start4.elf` del 6 ottobre) è diverso da quello di prima. La sonda controlla che il "programmino" con cui il firmware parte e libera i core 1–3 sia ancora quello che conosciamo (la regola R-PROBE-FWREV). |
| **2. La calibrazione** (circa 5 minuti, con le foto) | La seduta (a) ripetuta, identica, sul firmware nuovo: *come* il firmware applica il cambio d'immagine e *dove* cade. Finché non la leggo, i numeri proposti dopo la seduta (a) restano sospesi. |
| **3. D7** (circa 3 minuti) | È D2 (il kernel che si blocca) con **la memoria disposta esattamente come in D2**, più un **"registratore"**: il core 0 annota in una zona di memoria a parte gli ultimi passi che fa, e il **core 3** fa da **sentinella**. Se il core 0 si ferma per mezzo secondo, il core 3 scrive sulla seriale gli ultimi 64 passi del core 0 e lo stato della memoria intorno al punto sospetto. **Se si blocca, aspetta 15 secondi prima di staccare**: è il tempo che serve al core 3 per scrivere. |
| **4. D6** (circa 3 minuti) | È D2, con **la memoria disposta esattamente come in D2**, più **solo il rallentamento di D4** (le stesse attese, nello stesso punto, senza scrivere niente). Se D6 arriva in fondo, il blocco dipende dal tempo; se si blocca, dipende dalla memoria. |

---

## 0. Preparare la scheda (com'è adesso)

Sulla partizione di avvio (FAT32), **senza cambiare niente rispetto all'ultima volta**:

1. **`start4.elf`** del 6 ottobre e il suo **`fixup4.dat`**, quelli che sono già sulla scheda (e di cui hai messo una copia in `/home/francesco/aminds-target-images/fw-2026-10-06/`). **Nessun `armstub*.bin`.**
2. **`config.txt`** copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
3. Il kernel, come `kernel8.img`: cambia a ogni avvio (vedi la tabella).
4. In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più la cartella **`parcheggio`** per gli altri dischetti. Per la sonda e la calibrazione il dischetto non serve, ma può restare dov'è.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

(Ho controllato la copia del firmware sul PC: il `start4.elf` in `fw-2026-10-06/` porta la data di costruzione 14 settembre 2026, 14:49:30, la stessa che le catture della scheda nuova stampano come `sd: fw=1789397370`.)

---

## I kernel (già pronti)

| avvio | kernel | da copiare come `kernel8.img` | byte | sha256 | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|---|
| **1** | sonda `r0534-probe` | `/home/francesco/projects/Aminds/build-r0534-probe-rpi4/kernel8.img` | 615372 | `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314` | `r0546_f1_probe.log` | riga `*** R0374 PASS`, oppure 30 s di silenzio |
| **2** | calibrazione `r0546-bench-c` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-restart/build-r0546-cal/kernel8.img` | 636892 | `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` | `r0546_f2_cal.log` | dopo la riga `table end` **e** dopo tutte le foto |
| **3** | **D7** `r0546-diag-d7` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d7/kernel8.img` | 933052 | `a31280f72a657453ab3fc4e699c5126b2f3d8dc7b7d44e99915fd913feb7499f` | `r0546_f3_d7_sota.log` | **`t=120`**, oppure il blocco **più 15 secondi** |
| **4** | **D6** `r0546-diag-d6` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d6/kernel8.img` | 933052 | `338b792ff2b8c6b74d830af444484d0705d036b589095ae5303c959a8d60d607` | `r0546_f4_d6_sota.log` | **`t=120`**, oppure il blocco |

**Si riconoscono dal banner** (la prima riga della cattura):
- sonda: `r0534-probe [layout=default kickstart=no … substrate-probe=on …]`;
- calibrazione: `r0546-bench-c` e ` flip-cal=on`;
- D7: `r0546-diag-d7` e ` flip-cut=on flip-diag=D7`;
- D6: `r0546-diag-d6` e ` flip-cut=on flip-diag=D6`.

**Controllo dei kernel:** prima di copiarne uno, se vuoi, `sha256sum <file>` deve dare esattamente il valore della tabella. Il kernel di calibrazione è quello **ricostruito dallo stesso commit `66d4240f`** della seduta del 15 ottobre, con **lo stesso sha256** (`87f1d3c4…`): è lo stesso identico file di allora. (Quello in `build-r0546-cal/`, senza `-restart`, è un'altra costruzione: **non usarlo**.) D6 e D7 li ho costruiti io oggi da un clone pulito del commit `acc0cd23` del ramo `r0546-gate3`, con tutti i controlli superati.

**Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella (cambia a ogni avvio). Vanno bene tutti e due i modi (esempio per l'avvio 1):

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_f1_probe.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_f1_probe.log
```

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta.

---

## Avvio 1: la sonda (circa 1 minuto)

1. Kernel 1 come `kernel8.img`. Cattura `r0546_f1_probe.log`. Avvio a freddo.
2. La sonda stampa una serie di righe (come il 9 ottobre), poi il "calcolatore" si riavvia come un'immagine normale e arriva alla riga **`*** R0374 PASS`**.
3. **Fermati** quando vedi `*** R0374 PASS`, **oppure** se per **30 secondi** non arriva più niente.
4. **Se la sonda si blocca** (le righe smettono di arrivare prima di `done`, o l'avvio non arriva a `R0374 PASS`): **segnalamelo e fermati qui, non andare avanti.** Il rilascio dei core potrebbe dipendere dallo stub del firmware. Mandami la cattura.

Quello che la sonda dice lo leggo io sul PC; tu non devi fare niente.

---

## Avvio 2: la calibrazione (la seduta (a) ripetuta, con le foto)

Identico all'avvio 1 di `run_sheet_a.md`. Qui il riassunto; per ogni dubbio vale il vecchio foglio.

1. Kernel 2 come `kernel8.img`. Cattura `r0546_f2_cal.log`. Avvio a freddo.
2. **Il passo 0, circa 25 secondi.** Lo schermo mostra, una dopo l'altra, **sei schermate** da 2 secondi, e poi **tutte e sei di nuovo**: strisce con un riquadro nero e una grande **A**; strisce spostate con una grande **B**; poi una grande cifra **2**, **3**, **4**, **5** (bianche su nero). **Annota che cosa mostra il passo 0: le hai viste tutte e sei (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?** Le foto del passo 0 sono facoltative (una per schermata).
3. **I passi da 1 a 20, 6 secondi ciascuno (circa 2 minuti).** Sempre le stesse strisce, il riquadro con **A** o **B**, a volte una fascia orizzontale spostata. In alto a sinistra c'è `STEP 01` … `STEP 20`; sul bordo sinistro un righello con le tacche. Dopo il passo 20 il giro ricomincia da solo.
4. **Le foto: tre per ogni passo da 1 a 20** (va bene una raffica da tre, niente video). Scatta solo dopo che il numero del passo è sullo schermo da almeno un secondo. Telefono dritto davanti allo schermo, tutta l'immagine in campo, **il numero del passo in alto a sinistra e il righello a sinistra, da cima a fondo**. Luce normale, niente flash, niente "modalità notte". I nomi dei file non contano.
5. **Le foto vanno nella cartella `/home/francesco/projects/Aminds/logs/r0546_r_foto/`** (creala tu se non c'è; la vecchia `r0546_a_foto/` non si tocca).
6. **Fermati** quando hai tutte le foto **e** la cattura contiene `[R0546 CAL] table end`:
   ```sh
   watch -n 2 "grep -a '^\[R0546 CAL\]' /home/francesco/projects/Aminds/logs/r0546_f2_cal.log | tail -2"
   ```
   Se ti sei perso un passo, aspetta il giro dopo.

---

## Avvio 3: D7, la sentinella (fino a `t=120` o al blocco)

1. Kernel 3 (D7) come `kernel8.img`; in `/aminds/disks/` solo la copia di `State of the Art (Spaceballs).adf`. Cattura `r0546_f3_d7_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_f3_d7_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Se arriva a `t=120`:** stacca l'alimentatore e chiudi la cattura. Passa all'avvio 4.
4. **Se si blocca** (le righe `t=` non arrivano più per più di 15 secondi; di solito l'immagine si congela e la musica si ferma): **annota l'ultimo `t=`**, poi **aspetta ancora 15 secondi senza staccare niente**. In quei secondi il core 3 scrive sulla seriale un blocco di righe che cominciano con **`[R0546 WD]`** (sono circa duecento righe, arrivano in circa un secondo, e il core 3 le riscrive ogni 10 secondi). **Non devi leggerle: le leggo io.** Poi stacca l'alimentatore, chiudi la cattura e passa all'avvio 4.
   - Se dopo il blocco **non** arriva nessuna riga `[R0546 WD]`, va bene lo stesso: annotalo e basta. Anche questo mi dice qualcosa.
5. **Il blocco non è un errore della seduta: è proprio il risultato che cerchiamo.** Non è un motivo per fermarsi.

**Che cosa è normale con D7:** tutto come con D2. Il registratore e la sentinella **non scrivono niente** finché il core 0 lavora: niente righe in più, niente scatti in più. Le righe `[R0546 WD]` compaiono **solo** se il core 0 si ferma.

---

## Avvio 4: D6, solo il rallentamento (fino a `t=120` o al blocco)

1. Kernel 4 (D6) come `kernel8.img`; stesso dischetto. Cattura `r0546_f4_d6_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo: lo stesso comando dell'avvio 3, con il nome `r0546_f4_d6_sota.log`.
3. **Se arriva a `t=120`:** stacca l'alimentatore e chiudi la cattura. **La seduta è finita.**
4. **Se si blocca:** annota l'ultimo `t=`, aspetta circa 15 secondi, stacca l'alimentatore, chiudi la cattura. **La seduta è finita.** (D6 non ha la sentinella: dopo il blocco non arriva niente, ed è giusto così.)

**Che cosa è normale con D6:** da circa `t=74` in poi D6 rallenta il core 0 **come faceva D4**, ma senza scrivere niente. Quindi **un piccolo scatto della musica o dell'immagine circa ogni 5 secondi, subito dopo ogni riga di stato, è atteso** (come con D4), e non è un blocco. Nessuna riga `[R0546 TR]` né `[R0546 WD]`: è giusto così.

---

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, o il kernel non parte affatto;
- **nell'avvio 1: la sonda che si blocca** (non andare avanti, mandami la cattura).

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`, righe strane) **si annota e basta**: la cattura lo conserva e lo leggo io. Un blocco negli avvii 3 e 4 è il risultato.

## Che cosa è normale

- Avvio 1: il banner della sonda, righe `probe …` e `dig …`, `done`, poi il banner di un'immagine normale, `[BOOT] 1-2 … 8` e `*** R0374 PASS`.
- Avvio 2: `[R0546 CAL] grant …`, `started`, `anchored period_us=…` (circa 20000), le due righe del passo 0, una riga ogni 6 secondi, `table end`. Nessuna riga `[R0449 KS]`.
- Avvii 3 e 4: una riga `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)`, `anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 cut=1 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. **Quali avvii hai fatto** (1, 2, 3, 4) e che le catture sono in `logs/` con i nomi della tabella (`r0546_f1_probe.log`, `r0546_f2_cal.log`, `r0546_f3_d7_sota.log`, `r0546_f4_d6_sota.log`) e le foto in `logs/r0546_r_foto/`.
2. **D7: è arrivato a `t=120` o si è bloccato? Se si è bloccato, a quale `t`?** E dopo il blocco: **sono arrivate le righe `[R0546 WD]`?** Hai aspettato i 15 secondi?
3. **D6: è arrivato a `t=120` o si è bloccato? Se si è bloccato, a quale `t`?**
4. **Per ogni kernel che si è bloccato: l'immagine si è congelata? La musica si è fermata?** Se ricordi l'ordine: insieme, o una prima dell'altra?
5. **Per ogni kernel, anche se non si è bloccato: com'erano l'immagine e la musica?** (Normali, a scatti, altro; una frase. Il tearing non si giudica.)
6. **Il passo 0** della calibrazione: quali schermate hai visto (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?
7. **Il firmware:** la scheda aveva ancora il `start4.elf` del 6 ottobre (e il suo `fixup4.dat`), nessun `armstub*.bin`, `config.txt` di `main` senza modifiche? I file in `/home/francesco/aminds-target-images/fw-2026-10-06/` sono gli stessi della scheda?
8. Qualsiasi cosa strana che hai notato, anche solo un dubbio. La copio parola per parola, in italiano.

**Nulla di questa seduta viene giudicato.** Dopo, leggo la sonda e la confronto con quella del 9 ottobre, leggo le foto contro il righello (con la stessa regola della seduta (a)), leggo le righe `[R0546 WD]` di D7 se ci sono, e ti riferisco. La decisione su che cosa fare dopo resta tua.

**Durata:** circa 45 minuti in tutto (sonda 1 minuto, calibrazione 5 più le foto, D7 e D6 circa 3 minuti ciascuno, più i cambi di kernel).
