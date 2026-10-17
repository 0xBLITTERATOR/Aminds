# R0546, quinta seduta di diagnosi: D10 (e D10r solo se serve) — uno o due avvii (quando vuoi, circa 10-15 minuti) — scritto il 2026-10-17

**Che cos'è.** Hai scritto **«R0546: D10.»**. Questo foglio contiene **D10** e, di riserva, **D10r**.

Dove siamo: D7 ha mostrato che il core 0 si ferma a `t=75` mentre "ripulisce" l'immagine appena disegnata; D9 è arrivato in fondo togliendo, solo durante quella pulizia, la piccola interruzione con cui il core 0 **dà da mangiare alla musica** (e legge la seriale). Quindi il blocco nasce **dentro quell'interruzione**. Leggendo il programma non ho trovato nessun punto in cui possa restare chiuso in un giro senza fine: resta un **accesso a un componente della scheda** (il DMA che porta la musica, il generatore PWM dell'audio, la seriale) **che non risponde più**. D10 serve a dire **quale**.

**D10 è D7 (quello con la sentinella del core 3)** con in più tante **"briciole"**: prima e dopo ogni lettura dal DMA, dal PWM e dalla seriale, e in ogni passo di quell'interruzione, il core 0 lascia un segno. Se si blocca:
- **l'ultima briciola** dice quale accesso non è finito;
- il **core 3** stampa anche lo stato della musica e del DMA in quel momento;
- poi il core 3 **prova a leggere lui stesso** quei componenti, uno alla volta, **scrivendo prima il nome di ciascuno**: se un nome resta senza valore dopo, quel componente non risponde più.

**La memoria dei dati di D10 è identica a D2**, controllata dato per dato (era la condizione: il blocco sembra seguire proprio quella). Per ottenerlo ho dovuto dare a D10 e D10r due nomi tecnici di due lettere, **`DA`** e **`DR`**: li vedrai nel banner. Non cambia niente per te.

**D10r** è una versione con **meno briciole** (solo intorno alle letture). **Serve solo se D10 arriva in fondo senza bloccarsi**: vorrebbe dire che le briciole stesse hanno cambiato i tempi quanto basta per evitare il blocco, e D10r ne mette meno.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato in questa seduta**: è una misura. Se qualcosa non va come descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

---

## 0. Preparare la scheda (com'è adesso)

Sulla partizione di avvio (FAT32), **senza cambiare niente rispetto all'ultima volta**:

1. **`start4.elf`** del 6 ottobre e il suo **`fixup4.dat`**, quelli che sono già sulla scheda (copia in `/home/francesco/aminds-target-images/fw-2026-10-06/`). **Nessun `armstub*.bin`.**
2. **`config.txt`** copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
3. Il kernel D10, come `kernel8.img` (vedi la tabella).
4. In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più la cartella **`parcheggio`** per gli altri dischetti.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

---

## I kernel (già pronti)

| avvio | kernel | da copiare come `kernel8.img` | byte | sha256 | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|---|
| **1** | **D10** `r0546-diag-da` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-da/kernel8.img` | 933052 | `e0f8adfd8e7b50dc5f87950e43209785b3e2a4d01f3e5e8fa3f160d20212e38f` | `r0546_h1_d10_sota.log` | **`t=120`**, oppure il blocco (**poi aspetta 20 secondi**) |
| **2** | **D10r** `r0546-diag-dr` — **solo se D10 arriva in fondo** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-dr/kernel8.img` | 933052 | `4a8411d3d5171f40d00b1a38311e6a22c71a88fbb7390323509611d011b38464` | `r0546_h2_d10r_sota.log` | **`t=120`**, oppure il blocco (**poi aspetta 20 secondi**) |

**Si riconoscono dal banner** (la prima riga della cattura): D10 ha `r0546-diag-da` e ` flip-cut=on flip-diag=DA`; D10r ha `r0546-diag-dr` e ` flip-cut=on flip-diag=DR`.

**Controllo dei kernel:** prima di copiarli, se vuoi, `sha256sum <file>` deve dare esattamente il valore della tabella. Li ho costruiti io oggi da un clone pulito del commit `5a68df51` del ramo `r0546-gate3`, con tutti i controlli superati.

**Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante l'avvio.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**, e **l'audio acceso** (la musica conta).

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento. Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_h1_d10_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_h1_d10_sota.log
```

(Per l'avvio 2, lo stesso con il nome `r0546_h2_d10r_sota.log`.)

**L'avvio a freddo:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta.

---

## Avvio 1: D10 (fino a `t=120` o al blocco)

1. D10 come `kernel8.img`; in `/aminds/disks/` solo la copia di `State of the Art (Spaceballs).adf`. Cattura `r0546_h1_d10_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_h1_d10_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Verso `t=75` ascolta la musica e guarda l'immagine**: è il punto dove gli altri kernel si sono fermati.
4. **Se arriva a `t=120`:** stacca l'alimentatore e chiudi la cattura. Poi fai l'**avvio 2** (D10r).
5. **Se si blocca** (le righe `t=` non arrivano più; di solito l'immagine si congela): **annota l'ultimo `t=`** e **fai caso alla musica** (si è zittita nello stesso istante dell'immagine, oppure ha continuato ancora un po'? ronzio o rumore?). Poi **aspetta 20 secondi senza spegnere**: in quel tempo il core 3 scrive nella cattura un lungo blocco di righe che cominciano con **`[R0546 WD]`** (qualche centinaio, ci mettono 2-3 secondi), che finisce con le prove dei componenti (righe `[R0546 WD] P…`) e con `end dump`; dopo circa 10 secondi lo ripete. **Dopo i 20 secondi** stacca l'alimentatore e chiudi la cattura. **La seduta è finita: l'avvio 2 non serve.**
6. **Il blocco non è un errore della seduta: è il risultato che cerchiamo.** Se il blocco di righe `[R0546 WD]` si interrompe a metà (per esempio una riga `P…` che finisce con `=` e niente dopo), **va benissimo**: anche quello è un'informazione. Non riavviare.

## Avvio 2: D10r — solo se D10 arriva in fondo

Fallo **solo se l'avvio 1 è arrivato a `t=120` senza bloccarsi**. Stessi passi dell'avvio 1, con il kernel D10r e la cattura `r0546_h2_d10r_sota.log`: fino a `t=120`, oppure, se si blocca, annota il `t=` e la musica, **aspetta 20 secondi** per le righe `[R0546 WD]`, poi spegni. **Poi la seduta è finita.**

**Che cosa è normale con D10 e D10r:** tutto come con D2 e D7. Le righe di stato sono le stesse, ogni 5 secondi; **nessuna** riga `[R0546 TR]`; **nessuna** riga `[R0546 WD]` finché il programma non si blocca. Le briciole costano un poco di tempo al core 0, poco ma non zero: se l'immagine o la musica ti sembrano diverse da D2, annotalo.

---

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: il banner non è `r0546-diag-da … flip-diag=DA` (o, all'avvio 2, `r0546-diag-dr … flip-diag=DR`), o il kernel non parte affatto.

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`, righe strane) **si annota e basta**: la cattura lo conserva e lo leggo io.

## Che cosa è normale

Una riga `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)`, `anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 cut=1 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Quali catture sono in `logs/`: `r0546_h1_d10_sota.log`, e `r0546_h2_d10r_sota.log` se hai fatto anche l'avvio 2.
2. **D10: è arrivato a `t=120` o si è bloccato? Se si è bloccato, a quale `t`?** E D10r, se l'hai avviato?
3. **Al blocco: l'immagine si è congelata? E la musica: si è zittita nello stesso istante, oppure ha continuato un po' (quanto, a occhio)? Ronzio o rumore?**
4. **Dopo il blocco sono arrivate le righe `[R0546 WD]`?** Se ti è capitato di guardarle: finivano con `end dump`, oppure si sono fermate a metà?
5. **Anche se non si è bloccato: com'erano l'immagine e la musica?** (Normali, a scatti, altro; una frase. Il tearing non si giudica.) In particolare **intorno a `t=75`**.
6. **Il firmware:** la scheda aveva ancora il `start4.elf` del 6 ottobre (e il suo `fixup4.dat`), nessun `armstub*.bin`, `config.txt` di `main` senza modifiche?
7. Qualsiasi cosa strana che hai notato, anche solo un dubbio. La copio parola per parola, in italiano.

**Nulla di questa seduta viene giudicato.** Dopo, leggo la cattura e ti dico quale accesso non è finito e che cosa propongo di correggere. La decisione resta tua.

**Durata:** circa 10 minuti con un avvio, 15 con due.
