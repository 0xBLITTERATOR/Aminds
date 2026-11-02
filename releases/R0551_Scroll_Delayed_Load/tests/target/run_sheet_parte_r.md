# R0551, la seduta sulla scheda: Parte R, la lineetta di Capricorn One (circa 30 minuti)

**BOZZA (DRAFT). Non è ancora stata messa a disposizione.** Scritta il 2026-11-02 al Gate 3 di R0551 (Opus 5.5), dalla bozza ratificata (`specs/scroll_delayed_load.md` 8.5) con la divisione R4/R5 che la seconda revisione cieca chiedeva (C17). I kernel di questa parte sono in `/home/francesco/aminds-build/r0551-gate3/images/` e **non** in `/home/francesco/aminds-target-images/`: li mette lì la sessione quando compone il foglio unico con la Parte P di R0550 (hai deciso: una visita, due insiemi di immagini, Q7 a). Lo strumento di lettura di questa parte (`scroll_sitting_reading.py`) **non è ancora scritto**: vedi `docs/gate3_implementation_notes.md`.

## Come si unisce alla Parte P (per chi mette insieme il foglio unico)

1. Questo blocco è autonomo e si chiama **Parte R**; i suoi avvii sono **R1-R5** e nessun numero è condiviso con la Parte P (P1-P5).
2. Il foglio unico è: il preambolo (una volta sola), poi **questa Parte R** (la correzione di Denise da sola, sull'area mostrata di oggi), poi la **Parte P** sull'immagine integrata (R0551 e R0550 dallo stesso commit).
3. La Parte P, su *Capricorn One* (P2, `t=250`), copre anche la lineetta (73-94 s): la dichiarazione unica porta `capricorn_dash_p2: gone|there` per l'immagine integrata (spec 8.4 (v)).
4. Il preambolo (kernel, firmware, `config.txt`, cattura) è lo stesso testo nelle due parti e compare una volta.

---

## Preambolo di questa parte (da fondere in quello unico)

**Che cos'è.** È la prova sulla scheda della correzione che hai deciso il 1 novembre («ordine: a con aggiunta della rimozione della linea su caprocorn on») e ratificato il 2 novembre ("R0551: «R0551 A1: D1 a, D2 a, D3 a; sì", come ricevuto). Denise ora carica ogni parola dei dati un po' dopo il suo arrivo, in base al valore di BPLCON1 in quel momento, invece di rileggere punti già mostrati: è quello che mostrano le foto dell'A500 vero. Sul PC la lineetta non c'è più, e nei tre titoli non cambia nient'altro (su *Capricorn One* cambia una sola riga per quadro, tra i quadri 3.673 e 4.689; su *State of the Art* e su *Workbench 1.3* non cambia un punto).

**La seduta è tua e solo tua.** Io non la faccio e non la simulo. Se qualcosa si ferma come descritto sotto, non ripetere l'avvio: mandami la cattura così com'è.

**Firmware e scheda:** come al 1 novembre: `start4.elf` del 6 ottobre, lo stesso `config.txt`, nessun `armstub*.bin`. I dischi in `/aminds/disks/` sono **copie**, come sempre. **Il test di scrittura non c'è** (Q8 a).

## I kernel

Costruiti dal commit del Gate 3 con `releases/R0551_Scroll_Delayed_Load/tests/target/build_r0551_images.sh`, da un clone pulito; gli sha256 completi sono in `r0551_images.txt` (stessa cartella) e, quando la sessione li consegna, in `SHA256SUMS` accanto ai kernel. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`.

**Come si riconoscono dal banner** (prima riga della cattura):
- **R1-R3:** `r0551-bench-f` con `flip-core=on flip-cut=on` (l'immagine che si spedisce), nessun blocco `cores:` di ricerca.
- **R4-R5 (Oracolo):** `r0551-bench-h` con `board-hash=on id=<commit>`.

| avvio | kernel (da copiare come `kernel8.img`) | titolo | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|
| **R1** | `kernel8-r0551-r1-f-sota.img` | State of the Art | `State of the Art (Spaceballs).adf` | `r0551_r1_sota.log` | **`t=260`** |
| **R2** | `kernel8-r0551-r2-f-capricorn.img` | Capricorn One | `Capricorn One (Cydonia).adf` | `r0551_r2_capricorn.log` | **`t=250`** |
| **R3** | `kernel8-r0551-r3-f-wb13.img` | Workbench 1.3 | `Wb13_1.adf` | `r0551_r3_wb13.log` | **`t=200`** |
| | **qui scrivi le tue risposte (sotto) prima di andare avanti** | | | | |
| **R4** | `kernel8-r0551-r4-h-capricorn.img` | Capricorn One (H) | `Capricorn One (Cydonia).adf` | `r0551_r4_h_capricorn.log` | **`t=205`, almeno 4.700 righe `[BH]`** |
| **R5** | `kernel8-r0551-r5-h-wb13.img` | Workbench 1.3 (H) | `Wb13_1.adf` | `r0551_r5_h_wb13.log` | **3.100 righe `[BH]` oppure `t=205`** |

## Che cosa guardare

**R2, *Capricorn One*:** tra circa 73 e 94 secondi, a destra del nastro che ruota, la lineetta (che sale di una riga a ogni quadro) **non c'è più**. Il resto della scena come sempre. Più avanti, la schermata arancione tagliata a sinistra è un altro difetto (R-CAPRI-LEFTCOL, della Parte P): qui non cambia.

**R1 e R3:** devono sembrarti quelli di sempre (sulla macchina non cambiano di un punto).

**Tutti e tre (R1-R3):** il tearing (era sparito), scatti o lampi, immagine in ritardo.

**R4 e R5 (H):** non devi guardare niente. Servono a confrontare la scheda con il PC, riga per riga.
- **R4 (*Capricorn One*) lascialo andare fino a `t=205`**, quando ha almeno 4.700 righe `[BH]`: con meno, il confronto non arriva ai quadri corretti (3.673-4.689) e **non vale**.
- **R5 (*Workbench 1.3*) lascialo andare fino a 3.100 righe `[BH]` oppure a `t=205`.**

## Che cosa ferma la seduta (non ripetere: mandami la cattura)

- un blocco o una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000` (R1-R3);
- `flip: refused` o `flip: torn`;
- su R1-R3, l'ultima riga di stato con `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad` o `fstall` diversi da 0, o `ratio` sotto 100 dopo `t=30`;
- un'immagine o un suono molto diversi dal solito, in modo nuovo.

Un avvio non valido (disco sbagliato, disco `ejected`, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

## Le tue risposte (dopo R3), con parole tue

Questi sono i punti che leggerò (se le tue parole non rientrano in un punto, ti chiedo quale intendi; non le interpreto):
- *Capricorn One*: la lineetta a destra del nastro (circa 73-94 s): **non c'è più / c'è ancora / è cambiato qualcos'altro**.
- *Capricorn One*, per il resto: come al solito: **sì / no**.
- *State of the Art* e *Workbench 1.3*: come al solito: **sì / no** (ciascuno).
- Il tearing, su ciascuno dei tre: **sparito / meno / come prima / peggio**.
- Immagine e suono come al solito: **sì / no**. Scatti o lampi: **sì / no**. Immagine in ritardo: **sì / no**. Firmware ancora quello del 6 ottobre: **sì / no**.

*(Le chiavi di `statement.txt` che corrispondono, spec 8.3: `capricorn_dash: gone|there|changed`, `capricorn_otherwise_as_usual`, `sota_as_usual`, `wb13_as_usual`, `sota_tearing`, `capricorn_tearing`, `wb13_tearing`, `picture_sound_usual`, `stutter_or_flashing_seen`, `lag_noticed`, `firmware_same`, `note`. La regola di lettura, dichiarata prima di ogni cattura, è quella di `specs/scroll_delayed_load.md` 8.2.)*
