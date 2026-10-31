# R0546, seduta di diagnosi: perché il kernel F si blocca a `t=75` — fino a tre avvii di *State of the Art* (quando vuoi, da 5 a 15 minuti) — scritto il 2026-10-16

**Che cos'è.** Nella seduta (b) il kernel F si è bloccato a `t=75`, sia su *State of the Art* sia su *Capricorn One* (le tue parole: «l'immagine si è congelata, la musica si è fermata»). Il codice del core 0 non ha nessun punto in cui possa fermarsi così (l'indagine è in `releases/R0546_Flip_Core/docs/gate4_finding_b1_hang.md`). Il kernel F differisce dal kernel di misura M (che è arrivato a `t=260` senza problemi) per alcuni numeri. Hai scelto di **dividerli uno alla volta** (la tua risposta «1», cioè l'opzione A, la prima della lista). Questa seduta fa proprio questo.

**Nessun giudizio.** Non si guarda il tearing, non si fanno foto. Serve solo sapere **se e quando** ogni kernel si blocca.

**Questi tre kernel sono di diagnosi, non sono il prodotto.** Ognuno cambia un numero del kernel F, fuori dai numeri fissati per il flip core, solo per capire che cosa causa il blocco.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo).

---

## I tre kernel (già pronti)

Li ho costruiti io il 2026-10-16 con lo script `releases/R0546_Flip_Core/tests/target/build_diag_images.sh`, da un clone pulito del commit `eb88800e…` del ramo `r0546-gate3`. Lo script ha superato tutti i suoi controlli. Ognuno è il kernel F con **una cosa in più cambiata** rispetto al precedente:

| kernel | che cosa cambia rispetto al kernel F |
|---|---|
| **D1** | la zona di rispetto per la lettura di temperatura (H_guard) torna a **12 ms**, il valore del kernel M (nel kernel F era 1 ms). Tutto il resto come F. |
| **D2** | come D1, e in più il momento del cambio (phi) torna a **0**, il valore del kernel M (nel kernel F era 4.907 µs prima). |
| **D3** | come D2, e in più **il taglio è spento**. |

**Si riconoscono dal banner** (la prima riga della cattura):
- D1 ha `r0546-diag-d1` e ` flip-cut=on flip-diag=D1`;
- D2 ha `r0546-diag-d2` e ` flip-cut=on flip-diag=D2`;
- D3 ha `r0546-diag-d3` e ` flip-diag=D2` senza `flip-cut` (D3 è D2 con il taglio spento: per questo dice `D2`).

| ordine | kernel | da copiare come `kernel8.img` | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **D1** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d1/kernel8.img` | 933052 | `19737315bb3a8d36…` | `State of the Art (Spaceballs).adf` | `r0546_d1_sota.log` | **`t=260`** |
| **2** (solo se D1 si blocca) | **D2** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d2/kernel8.img` | 933052 | `0201d76bf15fa788…` | `State of the Art (Spaceballs).adf` | `r0546_d2_sota.log` | **`t=260`** |
| **3** (solo se D2 si blocca) | **D3** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d3/kernel8.img` | 933076 | `d45a7db8b81e827d…` | `State of the Art (Spaceballs).adf` | `r0546_d3_sota.log` | **`t=260`** |

**Gli sha256 completi** (prima di copiare un kernel, se vuoi, controllalo con `sha256sum <file>`; sono anche in `releases/R0546_Flip_Core/tests/target/diag_images_r0546.txt`):

- `build-r0546-diag-d1`: 933052 byte, `19737315bb3a8d3668c79ccc89523f224d6873d69ce56e42f066305a5cf35e1a`
- `build-r0546-diag-d2`: 933052 byte, `0201d76bf15fa7881f1d8deebeccf36099b820f0fb5a3cf33ba7408670bf12ab`
- `build-r0546-diag-d3`: 933076 byte, `d45a7db8b81e827dcf8951cffedc6bcc7bf7a065e49b451491408e7b585dc81c`

**`config.txt` resta com'è** (nessuna modifica).

**Sempre una COPIA del dischetto sulla scheda, mai l'originale.** Il dischetto è una copia di `~/Amiga_Floppy/State of the Art (Spaceballs).adf`; l'originale non si tocca. In `/aminds/disks/` deve esserci **solo** quello, con il nome esatto; gli altri restano nella cartella `parcheggio`.

---

## L'ordine: quando fermarsi e quando andare avanti

1. **Comincia con D1**, fino a `t=260`.
2. **Se D1 arriva a `t=260`: fermati lì. La seduta è finita** (non servono D2 e D3).
3. **Solo se D1 si blocca**, scrivi a che `t` si è bloccato e passa a **D2**, fino a `t=260`.
4. **Se D2 arriva a `t=260`: fermati lì. La seduta è finita.**
5. **Solo se anche D2 si blocca**, scrivi a che `t` e passa a **D3**, fino a `t=260`. Dopo D3 la seduta è finita, in ogni caso.

**Un blocco non è un motivo per fermare la seduta: è proprio quello che stiamo cercando.** Quando un kernel si blocca, annota il `t` dell'ultima riga arrivata, aspetta circa 30 secondi per essere sicuro che non arrivi più niente, stacca l'alimentatore, chiudi la cattura e passa al kernel successivo.

**Che cosa vuol dire "si blocca":** le righe di stato smettono di arrivare (una ogni 5 secondi), e di solito l'immagine si congela e la musica si ferma, come nella seduta (b).

**Che cosa ferma davvero la seduta** (fermati e dimmelo, non ripetere):
- un **errore della cattura**: la cattura è vuota, o non si apre, o il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, oppure il kernel non parte affatto (nessuna riga dopo `[BOOT] 3`).

Tutto il resto (un `FATAL`, un `WARNING`, un blocco a qualsiasi `t`) **si annota e basta**: la cattura lo conserva, e io lo leggo dopo.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii. **Non toccare niente.**
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per tutti gli avvii; cambia solo il `kernel8.img`. Il dischetto è sempre la copia di *State of the Art*.
- **Il firmware** dovrebbe essere quello di sempre (`start4.elf` del 18/06/2026, nessun `armstub*.bin`). **Se l'hai aggiornato, dimmelo prima di cominciare.** Alla fine ti chiederò di confermarlo.

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella (cambia a ogni avvio). Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_d1_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_d1_sota.log
```

(Per D2 e D3 cambia il nome in `r0546_d2_sota.log` e `r0546_d3_sota.log`. Le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti. L'ultima riga tagliata dallo spegnimento non è un danno.)

Per seguire l'avvio in un secondo terminale (cambia il nome del file a ogni avvio):

```sh
watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_d1_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
```

Se il `t=` resta fermo per più di 15 secondi, il kernel si è bloccato: annota l'ultimo `t=`.

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. La demo parte da sola.

## Che cosa è normale

- Il banner con `r0546-diag-d1` (o `-d2`, `-d3`) e ` smp-cores=on flip-core=on`; **una** riga `[SMP] cores 1-3 arrived 3/3 …`; poi tre righe `[R0546] flip core: grant ok (virt_h=2560)`, `[R0546] flip core: started (nbuf=5 cut=… phi=… m=1000)` e `[R0546] flip core: anchored period_us=…` (circa 20000).
- Nelle righe `[R0546] flip core: started` e nelle righe di stato: D1 dice `cut=1 … phi=-4907`; D2 dice `cut=1 … phi=0`; D3 dice `cut=0 … phi=0`.
- Righe di stato ogni 5 secondi, con un blocco ` flip: on n=5 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Quali kernel hai avviato, e che le catture sono in `logs/` con i nomi della tabella (`r0546_d1_sota.log`, e se servite `r0546_d2_sota.log` e `r0546_d3_sota.log`).
2. **Per ogni kernel avviato: è arrivato a `t=260`, oppure si è bloccato? Se si è bloccato, a quale `t`?**
3. **Quando si è bloccato: l'immagine si è congelata? La musica si è fermata?** (Per ogni kernel che si è bloccato.)
4. **Il firmware è lo stesso** delle ultime sedute (`start4.elf` del 18/06/2026, nessun `armstub*.bin`)?
5. Qualsiasi cosa strana che hai notato (anche solo un dubbio). La copio parola per parola, in italiano.

**Poi io leggo le catture sul PC** (non serve che tu faccia niente) e ti dico che cosa indicano. **Nessun avvio di questa seduta decide l'esito della release:** servono a capire la causa, e la decisione su che cosa fare dopo resta tua.

**Durata:** da circa 5 minuti (se D1 arriva a `t=260`) a circa 15 minuti (tutti e tre i kernel), più i cambi di scheda.
