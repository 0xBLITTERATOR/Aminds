# La visita unica sulla scheda: Parte R (R0551) e Parte P (R0550 integrata), circa 80 minuti

**CONSEGNATO il 3 novembre 2026.** I nove kernel (otto nuovi più `kernel8-r0549-shipped.img`) sono in `/home/francesco/aminds-target-images/` con `SHA256SUMS`, controllati dalla sessione contro le tabelle qui sotto. Scritto il 2026-11-02 (Sonnet 5.5) fondendo `run_sheet_parte_r.md` (R0551) e `run_sheet_parte_p.md` (R0550), come hai deciso: **una visita, due insiemi di immagini** (R0551 Q7 a). **Io non faccio e non simulo nessuna parte della seduta: è tua e solo tua.** *(Prima: BOZZA, kernel non ancora messi a disposizione.)*

## In breve

1. **Insieme 1, «Parte R»** (la correzione di Denise di R0551 **da sola**, sull'area mostrata di oggi): **R1-R5**. Dopo R3 scrivi le tue risposte (blocco A); poi R4 e R5 (immagini dell'Oracolo, non guardi niente).
2. **Insieme 2, «Parte P»** (l'area mostrata di R0550 **sull'immagine integrata**, cioè R0550 e R0551 insieme, costruite da uno stesso commit): **P1-P5**. Dopo P3 scrivi le tue risposte (blocco B); poi P4 (tastiera, immagine integrata) e P5 (tastiera, **l'immagine di ieri come riferimento**).
3. Nessun numero di avvio è condiviso: R1-R5, P1-P5.

**Nella Parte P l'immagine «P» è quella integrata** (banner `r0551-bench-i`): lo dico una volta qui. P1-P3 leggono i contatori delle righe di stato e le tue risposte sull'immagine; **P2 (Capricorn One) copre anche la lineetta (73-94 s)**: la correzione di R0551 viene così letta due volte (R2 da sola, P2 integrata) e l'integrazione è controllata (nessun effetto sulla lineetta).

**Che cosa questa visita rinuncia a distinguere:** su P4 (tastiera) l'immagine integrata differisce dal riferimento P5 per **tutte e due** le modifiche. Se P4 trova una perdita di tastiera che P5 non ha, la lettura dice «**questa immagine**» e non può dire quale delle due modifiche l'ha introdotta (R0550 sulla scheda, regola 6 della sua lettura). Se la perdita c'è anche su P5, è quella che c'era già (R-KBD-SOTA, R-HOOK-L2).

## Preambolo (una volta sola)

**Che cos'è.**
- *Parte R:* la correzione che hai deciso il 1 novembre («ordine: a con aggiunta della rimozione della linea su caprocorn on») e ratificato il 2 novembre («R0551: «R0551 A1: D1 a, D2 a, D3 a; sì», come ricevuto). Denise carica ogni parola dei dati un po' dopo il suo arrivo, in base al valore di BPLCON1 in quel momento, invece di rileggere punti già mostrati: è quello che mostrano le foto dell'A500 vero. Sul PC la lineetta a destra del nastro di *Capricorn One* non c'è più, e nei tre titoli non cambia nient'altro (su *Capricorn One* cambia una sola riga per quadro, tra i quadri 3.673 e 4.689; su *State of the Art* e *Workbench 1.3* non cambia un punto).
- *Parte P:* l'area mostrata che hai deciso il 2 novembre («R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c»): la finestra standard più 8 punti (lores) di bordo per lato, come dice il manuale (AHRM, node006F). Dovresti vedere la «p» della schermata arancione di *Capricorn One* intera.

**Se qualcosa si ferma come descritto sotto, non ripetere l'avvio: mandami la cattura così com'è.**

**Firmware e scheda:** come al 1 novembre: `start4.elf` del 6 ottobre, lo stesso `config.txt`, nessun `armstub*.bin`. I dischi in `/aminds/disks/` sono **copie** (mai gli originali di `/home/francesco/Amiga_Floppy/`), come sempre. **Il test di scrittura non c'è** (Q8 a di R0551; per R0550 nessun kernel per quello).

**Prima di copiare un kernel come `kernel8.img`:** `sha256sum -c SHA256SUMS` nella cartella dei kernel.

## I kernel e l'ordine degli avvii

L'ordine è questo, e non cambia: **prima tutto l'insieme 1, poi l'insieme 2.** Il banner è la prima riga della cattura.

### Insieme 1: Parte R (immagini di R0551 da sola, commit `a55163eb`)

| avvio | kernel (da copiare come `kernel8.img`) | sha256 completo | titolo | disco in `/aminds/disks/` | **file di log** (in `logs/`) | fermati a | **verifiche da fare** |
|---|---|---|---|---|---|---|---|
| **R1** | `kernel8-r0551-r1-f-sota.img` | `b13080cadb77ac9cb9a9facc0a8d707f1e8d0eb5cc33d6cb010a62f085c39d25` | State of the Art | `State of the Art (Spaceballs).adf` | `r0551_r1_sota.log` | **`t=260`** | banner `r0551-bench-f` con `flip-core=on flip-cut=on`; nessuna riga `FATAL`/`WARNING`; `throttled=0x00000000`; `ratio=100` dopo `t=30`; sull'ultima riga di stato `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad`, `fstall` tutti 0; a occhio: tearing, scatti o lampi, immagine in ritardo; *State of the Art* come al solito |
| **R2** | `kernel8-r0551-r2-f-capricorn.img` | `5eb7e9d4acac558887b85c1289cf9adb36afb988346d21aab4c6a84bcc44c06d` | Capricorn One | `Capricorn One (Cydonia).adf` | `r0551_r2_capricorn.log` | **`t=250`** | banner `r0551-bench-f` con `flip-core=on flip-cut=on`; nessuna riga `FATAL`/`WARNING`; `throttled=0x00000000`; `ratio=100` dopo `t=30`; sull'ultima riga di stato `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad`, `fstall` tutti 0; a occhio: tearing, scatti o lampi, immagine in ritardo; **tra 73 e 94 s, a destra del nastro: la lineetta non deve esserci**; il resto come sempre (la schermata arancione resta tagliata a sinistra: qui l'area è quella di oggi) |
| **R3** | `kernel8-r0551-r3-f-wb13.img` | `ae8497bc6bdebbad35b1569d9e1a04e06d432581b217ce6b279ca048eb08541d` | Workbench 1.3 | `Wb13_1.adf` | `r0551_r3_wb13.log` | **`t=200`** | banner `r0551-bench-f` con `flip-core=on flip-cut=on`; nessuna riga `FATAL`/`WARNING`; `throttled=0x00000000`; `ratio=100` dopo `t=30`; sull'ultima riga di stato `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad`, `fstall` tutti 0; a occhio: tearing, scatti o lampi, immagine in ritardo; *Workbench 1.3* come al solito |
| | **qui scrivi il blocco A (sotto) prima di andare avanti** | | | | | | |
| **R4** | `kernel8-r0551-r4-h-capricorn.img` | `652585a9fd2d82fdddd9e01514c376de225c18022a9e3c9b0cae3f5a24b757e9` | Capricorn One (H, Oracolo) | `Capricorn One (Cydonia).adf` | `r0551_r4_h_capricorn.log` | **`t=205`, almeno 4.700 righe `[BH]`** | banner `r0551-bench-h` con `board-hash=on id=a55163eb…`; nessuna `FATAL`/`WARNING`; **arrivare a `t=205` con almeno 4.700 righe `[BH]`** (con meno non vale); non devi guardare lo schermo |
| **R5** | `kernel8-r0551-r5-h-wb13.img` | `60bbff322ea25437384ccbe682d3dd7b14a57f1fda4e077d631e87d68282694e` | Workbench 1.3 (H, Oracolo) | `Wb13_1.adf` | `r0551_r5_h_wb13.log` | **3.100 righe `[BH]` oppure `t=205`** | banner `r0551-bench-h` con `board-hash=on id=a55163eb…`; nessuna `FATAL`/`WARNING`; 3.100 righe `[BH]` oppure `t=205`; non devi guardare lo schermo |

Banner: **R1-R3** `r0551-bench-f` con `flip-core=on flip-cut=on` (l'immagine che si spedisce), nessun blocco `cores:` di ricerca; **R4-R5** `r0551-bench-h` con `board-hash=on id=a55163eb84af19ad00dd3c3369f57f5f4df8f52d` (è il commit delle immagini di questo insieme; il confronto con il PC usa gli strumenti dello stesso commit).

### Insieme 2: Parte P (immagine integrata R0550 + R0551, commit `3960a44f`)

| avvio | kernel (da copiare come `kernel8.img`) | sha256 completo | titolo | disco in `/aminds/disks/` | **file di log** (in `logs/`) | fermati a | **verifiche da fare** |
|---|---|---|---|---|---|---|---|
| **P1** | `kernel8-int-p1-sota.img` | `226afa407eb13997bd54445ee454fe574d7ce67538eadaf58aaa8453eed7587c` | State of the Art | `State of the Art (Spaceballs).adf` | `int_p1_sota.log` | **`t=260`** | banner `r0551-bench-i` con `flip-core=on flip-cut=on`; **nel primo minuto** la riga `[R0550] presented area: 672 x 512 ...` e, sulla prima riga di stato, `flip: on n=5` (se leggi `640 x 512` o un `n=` diverso: non è un errore, dimmelo); nessuna `FATAL`/`WARNING`; `throttled=0x00000000`; `ratio=100` dopo `t=30`; sull'ultima riga di stato `fstall`, `fmis`, `mix` a 0; a occhio: tearing, scatti o lampi, immagine in ritardo; **8 punti di bordo in più a sinistra e a destra** (rispetto a P5), sopra e sotto uguale; una striscia nera sottilissima a destra è prevista |
| **P2** | `kernel8-int-p2-capricorn.img` | `5002cbbcdc0b8cfb4723d505efe80bbf5c7cc6ea1344c8779e4fb7fdf9c74f15` | Capricorn One | `Capricorn One (Cydonia).adf` | `int_p2_capricorn.log` | **`t=250`** | banner `r0551-bench-i` con `flip-core=on flip-cut=on`; **nel primo minuto** la riga `[R0550] presented area: 672 x 512 ...` e, sulla prima riga di stato, `flip: on n=5` (se leggi `640 x 512` o un `n=` diverso: non è un errore, dimmelo); nessuna `FATAL`/`WARNING`; `throttled=0x00000000`; `ratio=100` dopo `t=30`; sull'ultima riga di stato `fstall`, `fmis`, `mix` a 0; a occhio: tearing, scatti o lampi, immagine in ritardo; **verso `t=225-235` la «p» della schermata arancione è intera** (logo e riquadro restano tagliati: previsto); la scena verso `t=177-197` non cambia; **tra 73 e 94 s la lineetta non deve esserci** |
| **P3** | `kernel8-int-p3-wb13.img` | `ba4c260d4a106cfbb33db3bb281cee2c7a6336b6ba1903127335abcf670024da` | Workbench 1.3 | `Wb13_1.adf` | `int_p3_wb13.log` | **`t=200`** | banner `r0551-bench-i` con `flip-core=on flip-cut=on`; **nel primo minuto** la riga `[R0550] presented area: 672 x 512 ...` e, sulla prima riga di stato, `flip: on n=5` (se leggi `640 x 512` o un `n=` diverso: non è un errore, dimmelo); nessuna `FATAL`/`WARNING`; `throttled=0x00000000`; `ratio=100` dopo `t=30`; sull'ultima riga di stato `fstall`, `fmis`, `mix` a 0; a occhio: tearing, scatti o lampi, immagine in ritardo; **la schermata è centrata, con il blu intorno**; striscia nera sottile a destra prevista |
| | **qui scrivi il blocco B (sotto) prima di andare avanti** | | | | | | |
| **P4** | `kernel8-int-p1-sota.img` (**lo stesso file di P1**), **RP2040 collegato** | `226afa407eb13997bd54445ee454fe574d7ce67538eadaf58aaa8453eed7587c` | State of the Art | `State of the Art (Spaceballs).adf` | `int_p4_kbd_sota.log` | **`t=180`** | banner `r0551-bench-i`, la riga `[R0550] presented area` nel primo minuto; **RP2040 collegato**; nessuna `FATAL`/`WARNING`; da `t=20`: mouse mosso ampio e veloce 10 s, fermo 10 s, ripetere fino a `t=170`, ogni tanto un tasto; non devi guardare lo schermo |
| **P5** | `kernel8-r0549-p5-f-sota.img` (**il riferimento: l'immagine `r0549-bench-f` con State of the Art, la stessa di C1 della seduta di R0549**), **solo il mouse** | `6e72a8e057b6fe4e63cf71c2e016fb976411c84e44ad29a094034b2509f39c10` | State of the Art | `State of the Art (Spaceballs).adf` | `int_p5b_kbd_sota_ref.log` | **`t=180`** | banner `r0549-bench-f`; **RP2040 collegato**; nessuna `FATAL`/`WARNING`; **stesso copione di P4** (da `t=20` mouse 10 s / fermo 10 s fino a `t=170`, ogni tanto un tasto); non devi guardare lo schermo |

Banner: **P1-P4** `r0551-bench-i` con `flip-core=on flip-cut=on` e nessun blocco `cores:` di ricerca; **P5** `r0549-bench-f`. L'ordine P4 e P5 non conta; fai le due tastiere con lo stesso copione. **P5 è sempre l'immagine di ieri**, qualunque sia l'immagine di P1-P4.

## Che cosa guardare

### Insieme 1 (R)

**R2, *Capricorn One*:** tra circa 73 e 94 secondi, a destra del nastro che ruota, la lineetta (che sale di una riga a ogni quadro) **non c'è più**. Il resto della scena come sempre. Più avanti, la schermata arancione tagliata a sinistra è un altro difetto (R-CAPRI-LEFTCOL): **in R2 non cambia** (qui l'area mostrata è quella di ieri).

**R1 e R3:** devono sembrarti quelli di sempre (sulla macchina non cambiano di un punto).

**R1-R3:** il tearing (era sparito), scatti o lampi, immagine in ritardo.

**R4 e R5 (H):** non devi guardare niente: servono a confrontare la scheda con il PC, riga per riga. **R4 (*Capricorn One*) lascialo andare fino a `t=205`**, quando ha almeno 4.700 righe `[BH]`: con meno, il confronto non arriva ai quadri corretti (3.673-4.689) e **non vale**. **R5 (*Workbench 1.3*) lascialo andare fino a 3.100 righe `[BH]` oppure a `t=205`.**

### Insieme 2 (P, immagine integrata)

**Il primo minuto di ogni avvio da P1 a P4: guarda la cattura.** Deve esserci la riga `[R0550] presented area: 672 x 512 ...` e, sulla prima riga di stato, `flip: on n=5`. Se invece leggi `640 x 512 (... the standard window only)` o un `n=` diverso da 5, l'immagine è tornata da sola all'area di prima (la scelta Q4 a di R0550): **non è un errore, è il risultato**. Lascia andare l'avvio e dimmelo. **Se succede già in P1, finisci P1 e aspetta il mio messaggio prima di continuare.**

**P1, *State of the Art*:** i bordi sinistro e destro hanno 8 punti in più di prima (confronta con P5, la stessa scena sull'immagine di ieri). In alto e in basso **non** cambia niente (Q2 a). A destra, in fondo, può esserci una striscia nera sottilissima (circa 8 pixel sul pannello): è prevista.

**P2, *Capricorn One*:** (i) la schermata arancione intorno a `t=225-235`: la «p» della scritta è **intera**? Il logo e il riquadro restano tagliati a sinistra (di 16 e 24 punti): è previsto, come su un monitor regolato. La «p» ha solo 2 punti di margine, quindi è il controllo più sensibile. (La scena precedente, intorno a `t=177-197`, **non** deve cambiare: la parte verticale non c'è, Q2 a.) (ii) **tra circa 73 e 94 secondi, a destra del nastro: la lineetta c'è o non c'è?** (Deve non esserci, come in R2: è il controllo di neutralità dell'integrazione.)

**P3, *Workbench 1.3*:** la schermata è centrata, con il blu intorno? Una striscia nera sottile a destra è prevista.

**P4 e P5, la tastiera:** dal secondo 20 muovi il mouse a lungo (movimenti ampi e veloci) per 10 secondi, fermati 10 secondi, ripeti fino a `t=170`; ogni tanto premi un tasto. **Stesso copione in tutti e due.** Non devi guardare niente: leggo i contatori.

**P1-P3:** il tearing (era sparito), scatti o lampi, immagine in ritardo.

## Che cosa ferma la seduta (non ripetere: mandami la cattura così com'è)

- un blocco o una riga `FATAL` o `WARNING` (su qualunque avvio);
- `throttled` diverso da `0x00000000` (R1-R3 e P1-P3);
- `flip: refused` o `flip: torn` (R1-R3 e P1-P3);
- sull'ultima riga di stato di R1-R3: `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad` o `fstall` diversi da 0; di P1-P3: `fstall`, `fmis` o `mix` diversi da 0; e, su tutti e sei, `ratio` sotto 100 dopo `t=30`;
- un'immagine o un suono molto diversi dal solito, in modo nuovo.

**Se la seduta si ferma in un avvio dell'insieme 1, fermati lì e mandami le catture fatte:** l'insieme 2 contiene la stessa correzione di Denise più l'area mostrata, e non ha senso proseguire sopra un arresto. **Se si ferma nell'insieme 2, fermati lì.** (Questa è la proposta della bozza; se preferisci proseguire comunque, dimmelo.)

Un avvio non valido (disco sbagliato, disco `ejected`, taglio di corrente, cattura troncata, un blocco `cores:` di ricerca) si ripete **una volta**; il secondo non valido è uno stop. Se perdi qualche byte sull'Oracolo (R4/R5), la cattura resta quella e la riporto io.

## Le tue risposte

Con parole tue. Questi sono i punti che leggo; se le tue parole non rientrano in un punto, ti chiedo quale intendi e non le interpreto. **Scrivi un blocco dopo R3 e uno dopo P3**: le parole sono le stesse per i due insiemi, ma si leggono separatamente.

**Blocco A (dopo R3):**
- *Capricorn One*: la lineetta a destra del nastro (circa 73-94 s): **non c'è più / c'è ancora / è cambiato qualcos'altro**.
- *Capricorn One*, per il resto: come al solito: **sì / no**.
- *State of the Art* e *Workbench 1.3*: come al solito: **sì / no** (ciascuno).
- Il tearing, su ciascuno dei tre: **sparito / meno / come prima / peggio**.
- Immagine e suono come al solito: **sì / no**. Scatti o lampi: **sì / no**. Immagine in ritardo: **sì / no**. Firmware ancora quello del 6 ottobre: **sì / no**.

**Blocco B (dopo P3):**
- *Capricorn One*: la «p» è intera: **sì / no**.
- *Capricorn One*: la lineetta a destra del nastro (circa 73-94 s): **non c'è più / c'è ancora**.
- *State of the Art*: vedo più bordo a sinistra e a destra di prima: **sì / no**.
- *Workbench 1.3*: la schermata è centrata: **sì / no**.
- La striscia nera a destra: **nessuna / sottile / evidente**.
- Il tearing, su ciascuno dei tre: **sparito / meno / come prima / peggio**.
- Immagine e suono come al solito: **sì / no**. Scatti o lampi: **sì / no**. Immagine in ritardo: **sì / no**. Firmware ancora quello del 6 ottobre: **sì / no**.

## Per me (la sessione), non per te

**Le chiavi dei due `statement`** (le tue parole alla lettera in `note`; le chiavi dei due strumenti hanno nomi in parte uguali, quindi **due file separati**):
- `statement_r.txt` (blocco A; lo legge `scroll_sitting_reading.py`): `capricorn_dash: gone|there|changed`, `capricorn_otherwise_as_usual`, `sota_as_usual`, `wb13_as_usual` (sì/no), `sota_tearing`, `capricorn_tearing`, `wb13_tearing` (`gone|less|as-before|worse`), `picture_sound_usual`, `stutter_or_flashing_seen`, `lag_noticed`, `firmware_same` (sì/no), `note`; più la chiave opzionale `capricorn_dash_p2: gone|there`, **copiata dal blocco B** (la lineetta su P2).
- `statement_p.txt` (blocco B; lo legge `presented_area_reading.py`): `capricorn_p_whole`, `sota_more_border`, `wb13_centred` (sì/no), `right_strip: none|thin|obvious`, `sota_tearing`, `capricorn_tearing`, `wb13_tearing`, `picture_sound_usual`, `stutter_or_flashing_seen`, `lag_noticed`, `firmware_same`, `note`; la chiave `capricorn_dash_p2` può restare nel file (lo strumento di P ignora le chiavi che non conosce).

**Il confronto della scheda con il PC per R4 e R5** (per ciascuna cattura; gli strumenti sono quelli del commit `a55163eb`, già costruiti in `/home/francesco/aminds-build/r0551-gate3/images/build-r0551-cmp/`; ROM e dischi letti sul posto):

```
REFEXPORT_NEW=/home/francesco/aminds-build/r0551-gate3/images/build-r0551-cmp/refexport_new \
ORACLE=/home/francesco/aminds-build/r0551-gate3/images/build-r0551-cmp/oracle \
  bash tools/board_compare_exit.sh logs/r0551_r4_h_capricorn.log \
  /home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
  "/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf" > logs/r0551_r4.cmp.out
bash tests/check_cores_log_grammar.sh logs/r0551_r4_h_capricorn.log > logs/r0551_r4.gram.out
```

e lo stesso per R5 (`Wb13_1.adf`, `r0551_r5_h_wb13.log`, `r0551_r5.cmp.out`, `r0551_r5.gram.out`).

**La lettura dell'insieme 1:**

```
python3 -I -B releases/R0551_Scroll_Delayed_Load/tests/target/scroll_sitting_reading.py \
  --r1 logs/r0551_r1_sota.log --r2 logs/r0551_r2_capricorn.log --r3 logs/r0551_r3_wb13.log \
  --r4 logs/r0551_r4_h_capricorn.log --r4-cmp logs/r0551_r4.cmp.out --r4-gram logs/r0551_r4.gram.out \
  --r5 logs/r0551_r5_h_wb13.log --r5-cmp logs/r0551_r5.cmp.out --r5-gram logs/r0551_r5.gram.out \
  --id a55163eb84af19ad00dd3c3369f57f5f4df8f52d --statement statement_r.txt
bash releases/R0551_Scroll_Delayed_Load/tests/target/scroll_sitting_reading_2.sh   (stessi argomenti; deve dare la stessa riga canonical:)
```

**La lettura dell'insieme 2:**

```
python3 -I -B releases/R0550_Presented_Area/tests/target/presented_area_reading.py \
  --p1 logs/int_p1_sota.log --p2 logs/int_p2_capricorn.log --p3 logs/int_p3_wb13.log \
  --p4 logs/int_p4_kbd_sota.log --p5 logs/int_p5_kbd_sota_ref.log \
  --statement statement_p.txt --p-name r0551-bench-i
bash releases/R0550_Presented_Area/tests/target/presented_area_reading_2.sh   (stessi argomenti; stessa riga canonical:)
```

Le regole di lettura sono quelle già dichiarate prima di ogni cattura: `specs/scroll_delayed_load.md` 8.2 (insieme 1) e `releases/R0550_Presented_Area/specs/presented_area.md` 8 (insieme 2); le interpretazioni dello strumento di R0551 dove il testo tace sono elencate in `docs/gate4_host.md` sezione 5. **PASS dell'insieme 1 chiude R-CAPRI-LINE sulla scheda**; **PASS dell'insieme 2 chiude la metà orizzontale di R-CAPRI-LEFTCOL** e registra la lettura di R-KBD-SOTA. FAIL, PARTIAL, NOT READ, NOT WIDENED, NOT A PASS e STOP li riporto a te e non li accetto io.

## Dopo la seduta

Mi mandi le dieci catture (R1-R5, P1-P5) e le tue risposte (i due blocchi). Le leggo con le regole dichiarate prima.

*(2026-11-07, correction during the visit: P5 named `kernel8-r0549-shipped.img`, whose diskette is baked in at build (`AMINDS_DISK_IMAGE`) and is Workbench 1.3 (banner `r0549-shipped ... disk=Wb13_1.adf`); the spec's control is `r0549-bench-f` on State of the Art. Francesco found it at the board ("il kernel8-r0549-shipped.img avvia il workbench non sota"); his capture `int_p5_kbd_sota_ref.log` is invalid (wrong image, wrong diskette) and P5 is repeated on `kernel8-r0549-p5-f-sota.img`, a copy of R0549's own C1 image (`r0549_images.txt` line 2, sha256 `6e72a8e0...` checked), log `int_p5b_kbd_sota_ref.log`. Under Amendment K1 (R0550 spec 8.K1) P4 and P5 carry the mouse alone. P1 was also repeated (`int_p1b_sota.log`: the first ended at t=250, the stop is t=260), and P4 (`int_p4b_kbd_sota.log`).)*
