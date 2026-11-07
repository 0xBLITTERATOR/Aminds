# R0550, la seduta sulla scheda: Parte P, l'area mostrata (circa 40 minuti)

**BOZZA (DRAFT). Non è ancora stata messa a disposizione.** Scritta il 2026-11-02 al Gate 4 (parte sul PC). I kernel di questa parte sono in `/home/francesco/aminds-build/r0550-gate4/images/` e **non** in `/home/francesco/aminds-target-images/`: li metto lì io quando disegno la seduta unica con la Parte R di R0551 (hai deciso: una visita, due insiemi di immagini). Quando l'immagine integrata (R0551 + R0550) sarà decisa, cambiano i kernel di P1-P4 (vedi "Come si unisce alla Parte R"), non le regole di lettura.

## Come si unisce alla Parte R (per chi mette insieme il foglio unico)

1. Questo blocco è autonomo e si chiama **Parte P**; i suoi avvii sono **P1-P5** e nessun numero è condiviso con la Parte R (R1-Rn).
2. Il foglio unico è: il preambolo (una volta sola), la **Parte R** (la correzione di Denise di R0551 da sola), poi la **Parte P** sull'immagine integrata.
3. P1-P3 leggono solo i contatori delle righe di stato e le tue risposte sull'immagine: non dipendono da quale delle due modifiche è presente. Sull'immagine integrata il foglio dice **una volta**: «l'immagine P è quella integrata», e `--p-name` dello strumento di lettura prende il nome del suo banner.
4. **P5 usa sempre l'immagine di ieri** (`kernel8-r0549-shipped.img`, banner `r0549-bench-f`), qualunque sia l'immagine di P1-P4.
5. **P4 sull'immagine integrata non può più dire «R0550»** se trova una perdita: dice «questa immagine» e lo dichiaro (regola 6 della lettura). Il confronto della tastiera è più pulito con P4 sull'immagine di R0550 da sola (`r0550-bench-p`), che differisce dal riferimento P5 per una sola modifica. Se la visita ha solo l'insieme «solo Denise» e quello «integrato», P4 si legge come «questa immagine».
6. Il preambolo (kernel, firmware, `config.txt`, cattura) è lo stesso testo nelle due parti e compare una volta.

---

## Preambolo di questa parte (da fondere in quello unico)

**Che cos'è.** È la prova sulla scheda dell'area che hai deciso il 2 novembre («R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c»): la finestra standard più 8 punti (lores) di bordo per lato, come dice il manuale (AHRM, node006F). Dovresti vedere la «p» della schermata arancione di *Capricorn One* intera.

**La seduta è tua e solo tua.** Io non la faccio e non la simulo. Se qualcosa si ferma come descritto sotto, non ripetere l'avvio: mandami la cattura così com'è.

**Firmware e scheda:** come al 1° novembre: `start4.elf` del 6 ottobre, lo stesso `config.txt`, nessun `armstub*.bin`. I dischi in `/aminds/disks/` sono **copie**, come sempre. **Il test di scrittura non c'è** (come per R0549: nessun kernel per quello).

## I kernel

Costruiti da me dal commit `53d0b2de` del ramo `r0550-gate0` (le immagini non cambiano dopo di esso: lo dimostra `docs/gate4_host.md`), da un clone pulito, con `releases/R0550_Presented_Area/tests/target/build_r0550_images.sh`, che ha superato tutti i suoi controlli. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS` nella cartella dei kernel.

**Come si riconoscono dal banner** (prima riga della cattura):
- **P1-P4:** `r0550-bench-p` con `flip-core=on flip-cut=on` e nessun blocco `cores:` di ricerca. *(Sull'immagine integrata: il suo nome, dichiarato nel foglio unico.)*
- **P5 (riferimento):** `r0549-bench-f`.

| avvio | kernel (da copiare come `kernel8.img`) | sha256 (inizio) | titolo | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|
| **P1** | `kernel8-r0550-p1-sota.img` | `812b220c8c4d3c3b…` | State of the Art | `State of the Art (Spaceballs).adf` | `r0550_p1_sota.log` | **`t=260`** |
| **P2** | `kernel8-r0550-p2-capricorn.img` | `1500ce55bf0f87f2…` | Capricorn One | `Capricorn One (Cydonia).adf` | `r0550_p2_capricorn.log` | **`t=250`** |
| **P3** | `kernel8-r0550-p3-wb13.img` | `d37fe07b89ee9b58…` | Workbench 1.3 | `Wb13_1.adf` | `r0550_p3_wb13.log` | **`t=200`** |
| | **qui scrivi le tue risposte (sotto) prima di andare avanti** | | | | | |
| **P4** | `kernel8-r0550-p1-sota.img` (lo stesso file di P1), **RP2040 collegato** | `812b220c8c4d3c3b…` | State of the Art | `State of the Art (Spaceballs).adf` | `r0550_p4_kbd_sota.log` | **`t=180`** |
| **P5** | `kernel8-r0549-shipped.img` (il riferimento: l'immagine di ieri), **RP2040 collegato** | `2390fd8dd6268cc6…` | State of the Art | `State of the Art (Spaceballs).adf` | `r0550_p5_kbd_sota_ref.log` | **`t=180`** |

Gli sha256 completi sono in `SHA256SUMS` accanto ai kernel e in `releases/R0550_Presented_Area/tests/target/r0550_images.txt`. L'ordine P4 e P5 non conta; fai le due tastiere con lo stesso copione.

---

## Il primo minuto di ogni avvio da P1 a P4: guarda la cattura

Deve esserci la riga

```
[R0550] presented area: 672 x 512 ...
```

e, sulla prima riga di stato, `flip: on n=5`. Se invece leggi `640 x 512 (... the standard window only)` o un `n=` diverso da 5, l'immagine è tornata da sola all'area di prima (la scelta Q4 a): **non è un errore, è il risultato** (R0550 non ha dato un quadro più largo). Lascia andare l'avvio e dimmelo. **Se succede già in P1, finisci P1 e aspetta il mio messaggio prima di continuare.**

## Che cosa guardare

**P1, *State of the Art*:** i bordi sinistro e destro hanno 8 punti in più di prima (confronta con P5, che è la stessa scena sull'immagine di ieri). In alto e in basso **non** cambia niente (Q2 a). A destra, in fondo, può esserci una striscia nera sottilissima (circa 8 pixel sul pannello): è prevista.

**P2, *Capricorn One*,** la schermata arancione intorno a `t=225-235`: la «p» della scritta è **intera**? Il logo e il riquadro restano tagliati a sinistra (di 16 e 24 punti): è previsto, come su un monitor regolato. Nota: la «p» ha solo 2 punti di margine, quindi è il controllo più sensibile. (La scena precedente, intorno a `t=177-197`, **non** deve cambiare: la parte verticale non c'è, Q2 a.)

**P3, *Workbench 1.3*:** la schermata è centrata, con il blu intorno? Una striscia nera sottile a destra è prevista.

**P4 e P5, la tastiera:** dal secondo 20 muovi il mouse a lungo (movimenti ampi e veloci) per 10 secondi, fermati 10 secondi, ripeti fino a `t=170`; ogni tanto premi un tasto. **Stesso copione in tutti e due.** Non devi guardare niente: leggo i contatori.

**Tutti e tre i titoli (P1-P3):** il tearing (era sparito), scatti o lampi, immagine in ritardo.

## Che cosa ferma la seduta (non ripetere: mandami la cattura)

- un blocco o una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000` (P1-P3);
- `flip: refused` o `flip: torn`;
- su P1-P3, `fstall`, `fmis` o `mix` diversi da 0 sull'ultima riga di stato, o `ratio` sotto 100 dopo `t=30`;
- un'immagine o un suono molto diversi dal solito, in modo nuovo.

Un avvio non valido (disco sbagliato, disco `ejected`, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

## Le tue risposte (dopo P3), con parole tue

Questi sono i punti che leggerò (se le tue parole non rientrano in un punto, ti chiedo quale intendi; non le interpreto):
- *Capricorn One*: la «p» è intera: **sì / no**.
- *State of the Art*: vedo più bordo a sinistra e a destra di prima: **sì / no**.
- *Workbench 1.3*: la schermata è centrata: **sì / no**.
- La striscia nera a destra: **nessuna / sottile / evidente**.
- Il tearing, su ciascuno dei tre: **sparito / meno / come prima / peggio**.
- Immagine e suono come al solito: **sì / no**. Scatti o lampi: **sì / no**. Immagine in ritardo: **sì / no**.
- Firmware ancora quello del 6 ottobre: **sì / no**.

*(Per me, non per te: `statement.txt` con le chiavi `capricorn_p_whole`, `sota_more_border`, `wb13_centred`, `right_strip`, `sota_tearing`, `capricorn_tearing`, `wb13_tearing`, `picture_sound_usual`, `stutter_or_flashing_seen`, `lag_noticed`, `firmware_same`, `note` con le tue parole alla lettera; poi `python3 -I -B releases/R0550_Presented_Area/tests/target/presented_area_reading.py --p1 … --p5 … --statement … [--p-name NOME]` e il secondo lettore `presented_area_reading_2.sh`, che devono dare la stessa riga `canonical:`.)*

## Dopo la seduta

Mi mandi le cinque catture e le tue risposte. Le leggo con le regole dichiarate prima (specifica, sezione 8): una PASS chiude la metà orizzontale di R-CAPRI-LEFTCOL e registra la lettura di R-KBD-SOTA; NOT WIDENED, PARTIAL e STOP li riporto a te e non li accetto io.
