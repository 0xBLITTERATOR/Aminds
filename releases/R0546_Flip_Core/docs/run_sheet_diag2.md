# R0546, seconda seduta di diagnosi: dove si ferma il core 0 — due avvii di *State of the Art* (quando vuoi, circa 10 minuti) — scritto il 2026-10-17

**Che cos'è.** Con i kernel di diagnosi D1, D2 e D3 abbiamo stretto il campo: D1 e D2 si bloccano tra `t=75` e `t=80` come il kernel F, mentre D3 (che è D2 con **il taglio spento**) è arrivato in fondo (le tue parole: «il test D3 è arrivato sino in fondo»). Quindi il blocco viene dal **taglio**, cioè dal momento in cui, alla fine di ogni quadro, il core 0 chiude il buffer finito e ne prende uno nuovo. Ma guardando il codice non ho trovato il punto esatto (l'indagine è in `releases/R0546_Flip_Core/docs/gate4_finding_b1_hang.md`, Addendum 1). Questa seduta serve a trovarlo, continuando la tua scelta «1» (l'opzione A: un passo alla volta).

**Nessun giudizio.** Non si guarda il tearing, non si fanno foto. Serve solo sapere **se e quando** ogni kernel si blocca, e che cosa fanno immagine e musica.

**Questi due kernel sono di diagnosi, non sono il prodotto.** Tutti e due sono il kernel D2 (quello che si è bloccato) con una sola aggiunta:

| kernel | che cosa aggiunge a D2 |
|---|---|
| **D4** | **una traccia**: dal quadro 3.700 (circa `t=74`) in poi, a ogni quadro, il core 0 scrive sulla seriale delle righe brevi che cominciano con `[R0546 TR]` e dicono in che punto del taglio si trova. Le ultime righe prima del blocco diranno **dove** si è fermato. |
| **D5** | **nessuna traccia**: il taglio viene chiamato **direttamente**, invece che attraverso un "indirizzo" salvato in memoria. Se D5 non si blocca e D2 sì, il colpevole è quell'indirizzo (o la memoria intorno). |

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo).

---

## La scheda SD: com'è adesso, senza cambiare niente

- La **scheda nuova**, con il **`start4.elf` del 6 ottobre** e il suo `fixup4.dat`, come ci sono adesso. **Nessun `armstub*.bin`.**
- **`config.txt`** quello copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
- In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca); gli altri dischetti nella cartella `parcheggio`.
- Cambia solo il `kernel8.img`, a ogni avvio.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

---

## I due kernel (già pronti)

Li ho costruiti io il 2026-10-17 con lo script `releases/R0546_Flip_Core/tests/target/build_diag_images.sh`, da un clone pulito del commit `ff610562…` del ramo `r0546-gate3`. Lo script ha superato tutti i suoi controlli (e ha ricostruito anche D1, D2 e D3: sono identici, byte per byte, a quelli che hai già usato).

| ordine | kernel | da copiare come `kernel8.img` | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **D4** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d4/kernel8.img` | 933180 | `2313d574a5da069c…` | copia di `State of the Art (Spaceballs).adf` | `r0546_d4_sota.log` | **`t=100`** (o il blocco) |
| **2** | **D5** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d5/kernel8.img` | 933052 | `8bc44b9c66ed7837…` | idem | `r0546_d5_sota.log` | **`t=260`** (o il blocco) |

**Gli sha256 completi** (prima di copiare un kernel, se vuoi, controllalo con `sha256sum <file>`; sono anche in `releases/R0546_Flip_Core/tests/target/diag_images_r0546.txt`):

- `build-r0546-diag-d4`: 933180 byte, `2313d574a5da069cfba5d2620a4ef41f45a9a6e165f0ca2f0e825412c9149a0b`
- `build-r0546-diag-d5`: 933052 byte, `8bc44b9c66ed78374fac44c7762e508de7b16ff78a7eeaf9b83f4bb869e5faa1`

**Si riconoscono dal banner** (la prima riga della cattura):
- D4 ha `r0546-diag-d4` e ` flip-cut=on flip-diag=D4`;
- D5 ha `r0546-diag-d5` e ` flip-cut=on flip-diag=D5`.

**Sempre COPIE sulla scheda, mai gli originali.**

---

## L'ordine: tutti e due gli avvii, sempre

1. **Prima D4**, fino a `t=100` **oppure** fino al blocco.
2. **Poi D5**, fino a `t=260` **oppure** fino al blocco. **D5 si fa in ogni caso**, qualunque cosa abbia fatto D4.

**Un blocco non è un motivo per fermare la seduta: è proprio quello che stiamo cercando.** Quando un kernel si blocca, annota il `t` dell'ultima riga di stato arrivata, **aspetta circa 30 secondi** (con D4 è importante: le ultime righe della traccia devono avere il tempo di arrivare), stacca l'alimentatore, chiudi la cattura e passa al kernel successivo.

**Che cosa vuol dire "si blocca":** le righe di stato `[R0449 KS] t=…` smettono di arrivare (ne arriva una ogni 5 secondi). Con D4, in più, smettono di arrivare anche le righe `[R0546 TR]`.

**Che cosa ferma davvero la seduta** (fermati e dimmelo, non ripetere):
- un **errore della cattura**: la cattura è vuota, o non si apre, o il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, oppure il kernel non parte affatto.

Tutto il resto (un `FATAL`, un `WARNING`, un blocco a qualsiasi `t`) **si annota e basta**: la cattura lo conserva, e io lo leggo dopo.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii. **Non toccare niente.**
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella. Vanno bene tutti e due i modi (esempio per D4):

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_d4_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_d4_sota.log
```

(Per D5 cambia il nome in `r0546_d5_sota.log`.)

Per seguire il tempo in un secondo terminale (cambia il nome del file per D5):

```sh
watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_d4_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
```

Se il `t=` resta fermo per più di 15 secondi, il kernel si è bloccato: annota l'ultimo `t=`.

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. La demo parte da sola.

## Che cosa è normale

- Il banner con `r0546-diag-d4` (o `-d5`); **una** riga `[SMP] cores 1-3 arrived 3/3 …`; poi `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)` e `[R0546] flip core: anchored period_us=…` (circa 20000).
- Righe di stato ogni 5 secondi, con un blocco ` flip: on n=5 cut=1 …`.
- **Solo con D4, da circa `t=74` in poi:** tante righe brevi che cominciano con `[R0546 TR]` (due per ogni quadro, cioè circa cento al secondo, più una riga lunga ogni dieci quadri). **È normale, è la traccia.** Non devi leggerle: le leggo io.
- **Solo con D4, da circa `t=74` in poi:** la scrittura della traccia rallenta un po' il core 0. **Un piccolo scatto della musica o dell'immagine circa ogni 5 secondi, subito dopo ogni riga di stato, è atteso** e non è un blocco. Un blocco è quando tutto si ferma e le righe non arrivano più.
- Con D5 nessuna riga `[R0546 TR]`: è giusto così.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Che le catture sono in `logs/` con i nomi della tabella (`r0546_d4_sota.log` e `r0546_d5_sota.log`).
2. **D4: è arrivato a `t=100`, oppure si è bloccato? Se si è bloccato, a quale `t`?**
3. **D5: è arrivato a `t=260`, oppure si è bloccato? Se si è bloccato, a quale `t`?**
4. **Per ogni kernel che si è bloccato: l'immagine si è congelata? La musica si è fermata?** E se ricordi l'ordine: si sono fermate insieme, o una prima dell'altra?
5. **Per ogni kernel, anche se non si è bloccato: com'erano l'immagine e la musica?** (Normali, a scatti, altro.)
6. La scheda è la stessa dell'ultima volta (firmware del 6 ottobre, `config.txt` di `main`, nessun `armstub*.bin`)?
7. Qualsiasi cosa strana che hai notato (anche solo un dubbio). La copio parola per parola, in italiano.

**Poi io leggo le catture sul PC** (non serve che tu faccia niente) e ti dico che cosa indicano. **Nessun avvio di questa seduta decide l'esito della release:** servono a capire la causa, e la decisione su che cosa fare dopo resta tua.

**Durata:** circa 2 minuti per D4 (fino a `t=100`) e circa 5 minuti per D5 (fino a `t=260`), più il cambio del kernel.
