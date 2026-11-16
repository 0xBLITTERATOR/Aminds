# Visita alla scheda (R0559 Gate 4 + R0562): foglio di lavoro

Scritto il 2026-11-15, prima della seduta.

## Le immagini

Le immagini sono pronte in `/home/francesco/aminds-target-images/`. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`.

| immagine | cosa contiene | costruita da | prove sul PC |
|---|---|---|---|
| `kernel8-r0559-f-spooky.img` | R0559, l'audio pigro (immagine 1) | `9d66c5b8` | verify passato; Oracolo esatto sui quattro titoli |
| `kernel8-r0559-s1-spooky.img` | R0559 con lo strumento S1 di R0558 (immagine 1) | `9d66c5b8` | verify passato; Oracolo esatto sui quattro titoli |
| `kernel8-r0562a-f-spooky.img` | R0559 + R0562 A, i digest calcolati solo con una linea attaccata (immagine 2) | `stack-r0559-r0562a`, `6de0da6c` | Oracolo esatto sui quattro titoli |
| `kernel8-r0562-probe.img` | lo strumento del core 0 che hai ratificato con «R0562 A4: ratifico», sulla macchina di serie | `9f6e69f8` | l'immagine di serie del ramo è identica byte per byte a quella di main |

**Quattro avvii, tutti su *Spooky Town*.** Seguono le tue risposte:
- R0559 Q2 a: F e S1;
- R0561 Q3 b: F su ogni immagine, S1 su (1) e (3);
- R0562 Q2 a: un avvio dello strumento.

**Righe che non ci sono, e perché:**
- **L'Oracolo e le righe da guardare dei tre titoli.** Hai detto «Oracolo no» e «quando sul PC le immagini sono identiche saltiamo il test sulla board» (poi «a»: immagini e suono). Sul PC le immagini e il suono di (1) e (2) sono identici a quelli di main.
- **L'immagine (3), con R0561.** Per la tua «R0561: Q1 a» non va sulla scheda finché non hai visto i numeri di questa visita e deciso tu.

## Prima di iniziare, sulla SD

- `config.txt` di serie e firmware `fw-2026-10-06/`;
- i dischi in `/aminds/disks/` sono **copie**;
- per ogni riga, un **avvio a freddo** e un **file di log nuovo**.

## Le righe

| kernel (copialo come `kernel8.img`) | nome log (in `logs/`) | esito da verificare |
|---|---|---|
| `kernel8-r0559-f-spooky.img` | `r0559_f_spooky.log` | **Ascolta e guarda** fino alla **fine della demo**, circa **t=380** (circa 6,5 minuti). Dimmi se senti rallentamenti o crepitii, e più o meno a che `t`. |
| `kernel8-r0562a-f-spooky.img` | `r0562a_f_spooky.log` | **Come la riga sopra:** ascolta e guarda fino alla fine della demo, e dimmi se senti rallentamenti o crepitii, e a che `t`. |
| `kernel8-r0559-s1-spooky.img` | `r0559_s1_spooky.log` | **Non guardare e non ascoltare niente.** Lasciala andare fino alla fine della demo, circa t=380. |
| `kernel8-r0562-probe.img` | `r0562_probe_spooky.log` | **Non guardare e non ascoltare niente.** Lasciala andare fino alla fine della demo, circa t=380. **Attacca l'UART prima di accendere**: senza il banner la cattura non decide niente. |

## Cosa ferma la seduta

In questi casi non ripetere la riga: mandami la cattura così com'è.

- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

I rallentamenti di *Spooky Town* **non fermano** la seduta: sono proprio quello che si misura.

## Le tue risposte

Per ognuna delle due righe F: «rallenta sì/no, crepita sì/no» e, se sì, a che `t`. Per esempio: «R1: niente; R2: crepita a t≈40».

Le altre due righe le leggo io dalla cattura.

## Come leggo le righe

- **Le due righe F: la regola L** (`releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py`). In **ogni** finestra di 5 s deve valere:
  - `lead_min_us >= -5000`;
  - `ratio=100`;
  - `throttled=0`.

  Ci si aggiunge il tuo orecchio. Il lettore è quello di R0558, scritto prima di questa seduta, e non si cambia dopo.
  - Se una F passa la regola L e il tuo orecchio, è il tuo obiettivo («spooky a ratio=100 su ogni frame») su quell'immagine.
  - Se non passa, ti porto i numeri finestra per finestra e decidi tu cosa viene dopo (la tua R0559 Q3 b).
- **Il banner di ogni cattura dice quale immagine ha girato:**
  - `r0559-bench-f` per (1);
  - `r0562a-bench-f` per (2);
  - `r0559-bench-s1` con `cores-k-probe=on` per S1;
  - `core0-probe=on` per lo strumento.

  Un banner che non corrisponde alla riga rende nulla la cattura.
- **S1 su (1)** (`releases/R0558_Spooky_Core0/tests/target/s1_map.py`, che non giudica niente). Per ogni finestra dà il lavoro del core 0 (`O_P`), da confrontare con la mappa di R0558: 100.088 cicli a riga a t=40, il 103,8 % del bilancio di 96.450. Così si vede quanto ha tolto R0559 da solo.
  - La cattura è nulla se il banner non porta `cores-k-probe=on` o se `nb` non è `@96450`.
- **Lo strumento del core 0** (`releases/R0562_Core0_HAL/tests/target/r0562_map.py`). Le soglie sono quelle che hai ratificato con A4:
  - si legge la **mediana** della pulizia, su almeno 20 finestre da t=30;
  - **sotto 2.000 cicli a riga, B (la pulizia sul core 2) si ritira**;
  - se la mediana è tra 1.800 e 2.200 e i quartili stanno a cavallo di 2.000, il risultato è «contestato» e decidi tu;
  - una riga `[C0P]` rovinata annulla solo la sua finestra; più di tre annullano la cattura;
  - se lo strumento pesa troppo, vale il ripiego «solo pulizia» già dichiarato, e la decisione resta tua.
- **Le righe di stato di tutte e quattro:** nessun `FATAL` o `WARNING`, e `throttled=0`.

## Dopo la seduta

Ti mando una tabella per riga e le decisioni che restano tue:
- unire R0559 e R0562 A a `main`;
- far partire o no l'immagine (3) con R0561;
- far partire o no B.

Tra una seduta e l'altra sulla SD rimetti `kernel8-r0557-shipped.img` come `kernel8.img`: è l'immagine di serie attuale.
