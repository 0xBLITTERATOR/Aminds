# R0546, quarta seduta di diagnosi: D9 — un avvio (quando vuoi, circa 10 minuti) — scritto il 2026-10-17

**Che cos'è.** Hai scritto **«R0546: D9 e D8»**. Questo foglio contiene **D9**. **D8 non c'è ancora**: costruendolo ho trovato che, fatto come previsto, sposta in memoria 15 piccoli dati rispetto a D2, e la regola di queste prove è che la memoria resti **identica** a D2 (è la cosa che il blocco sembra seguire). Ti spiego a parte le possibilità; **la scelta è tua**. D9 invece è pronto e ha la memoria identica a D2, controllata dato per dato.

Dove siamo: D7 ha mostrato che il core 0 si ferma a `t=75` (campo 3.876) **mentre "ripulisce" la memoria dell'immagine appena disegnata**, prima di consegnarla al core 2. Durante questa pulizia, ogni tanto, il core 0 si interrompe un attimo per **dare da mangiare alla musica** (e leggere la seriale). Restano due spiegazioni:
- **(i)** la pulizia non finisce mai perché un numero che usa per avanzare vale zero;
- **(ii)** il core 0 resta bloccato **dentro la musica**, chiamata durante la pulizia.

**D9 è D2 identico**, tranne una cosa: **durante quella sola pulizia il core 0 non si interrompe per la musica** (in tutti gli altri momenti sì, come sempre). Un solo avvio separa le due spiegazioni:
- se D9 **arriva in fondo**, il blocco veniva dalla musica chiamata durante la pulizia (ii);
- se D9 **si blocca ancora**, la pulizia stessa non finisce (i).

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato in questa seduta**: è una misura. Se qualcosa non va come descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

---

## 0. Preparare la scheda (com'è adesso)

Sulla partizione di avvio (FAT32), **senza cambiare niente rispetto all'ultima volta**:

1. **`start4.elf`** del 6 ottobre e il suo **`fixup4.dat`**, quelli che sono già sulla scheda (copia in `/home/francesco/aminds-target-images/fw-2026-10-06/`). **Nessun `armstub*.bin`.**
2. **`config.txt`** copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
3. Il kernel D9, come `kernel8.img` (vedi la tabella).
4. In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più la cartella **`parcheggio`** per gli altri dischetti.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

---

## Il kernel (già pronto)

| kernel | da copiare come `kernel8.img` | byte | sha256 | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|
| **D9** `r0546-diag-d9` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d9/kernel8.img` | 933052 | `d2aedf4c3dce3d8827b9fa56148369e1a03323714505db1e59ef02edbe4480f8` | `r0546_g1_d9_sota.log` | **`t=120`**, oppure il blocco |

**Si riconosce dal banner** (la prima riga della cattura): `r0546-diag-d9` e ` flip-cut=on flip-diag=D9`.

**Controllo del kernel:** prima di copiarlo, se vuoi, `sha256sum <file>` deve dare esattamente il valore della tabella. L'ho costruito io oggi da un clone pulito del commit `4da8513d` del ramo `r0546-gate3`, con tutti i controlli superati.

**Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante l'avvio.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**, e **l'audio acceso** (in questa prova la musica conta).

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento. Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_g1_d9_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_g1_d9_sota.log
```

**L'avvio a freddo:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta.

---

## L'avvio: D9 (fino a `t=120` o al blocco)

1. D9 come `kernel8.img`; in `/aminds/disks/` solo la copia di `State of the Art (Spaceballs).adf`. Cattura `r0546_g1_d9_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_g1_d9_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Verso `t=75` ascolta la musica e guarda l'immagine**: è il punto dove gli altri kernel si sono fermati.
4. **Se arriva a `t=120`:** stacca l'alimentatore e chiudi la cattura. **La seduta è finita.**
5. **Se si blocca** (le righe `t=` non arrivano più per più di 15 secondi; di solito l'immagine si congela): **annota l'ultimo `t=`** e **fai caso alla musica**: si è zittita **nello stesso istante** in cui l'immagine si è congelata, oppure ha continuato ancora un po' (quanto, a occhio)? Si è sentito un ronzio o un rumore? Poi aspetta circa 15 secondi, stacca l'alimentatore e chiudi la cattura. **La seduta è finita.** (D9 non ha la sentinella del core 3: dopo il blocco non arriva niente, ed è giusto così.)
6. **Il blocco non è un errore della seduta: è uno dei due risultati possibili.**

**Che cosa è normale con D9:** tutto come con D2. Le righe di stato sono le stesse di D2; nessuna riga `[R0546 TR]` né `[R0546 WD]`. In teoria, senza quell'interruzione per la musica durante la pulizia, potrebbe sentirsi un piccolissimo scatto della musica; **non me lo aspetto** (la pulizia si ripete a ogni campo, cioè ogni 20 millesimi di secondo, quindi dura meno di così, e la musica ne ha in serbo circa 30: nella misura fino a `t=60` della cattura di D7 la coda non è scesa sotto 1.730 coppie di campioni), ma se senti scatti regolari, annotalo.

---

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: il banner non è `r0546-diag-d9 … flip-diag=D9`, o il kernel non parte affatto.

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`, righe strane) **si annota e basta**: la cattura lo conserva e lo leggo io.

## Che cosa è normale

Una riga `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)`, `anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 cut=1 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Che la cattura è in `logs/` con il nome `r0546_g1_d9_sota.log`.
2. **D9: è arrivato a `t=120` o si è bloccato? Se si è bloccato, a quale `t`?**
3. **Se si è bloccato: l'immagine si è congelata? E la musica: si è zittita nello stesso istante, oppure ha continuato un po' (quanto, a occhio)? Ronzio o rumore?**
4. **Anche se non si è bloccato: com'erano l'immagine e la musica?** (Normali, a scatti, altro; una frase. Il tearing non si giudica.) In particolare **intorno a `t=75`**.
5. **Il firmware:** la scheda aveva ancora il `start4.elf` del 6 ottobre (e il suo `fixup4.dat`), nessun `armstub*.bin`, `config.txt` di `main` senza modifiche?
6. Qualsiasi cosa strana che hai notato, anche solo un dubbio. La copio parola per parola, in italiano.

**Nulla di questa seduta viene giudicato.** Dopo, leggo la cattura e ti riferisco quale delle due spiegazioni resta. La decisione su che cosa fare dopo (D8, una correzione, o altro) resta tua.

**Durata:** circa 10 minuti in tutto.
