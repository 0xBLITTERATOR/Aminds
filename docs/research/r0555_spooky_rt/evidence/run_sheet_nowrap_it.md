# R0555 — Seduta di prova (ricerca): niente attesa di fine campo, *Spooky Town*

**Le immagini** sono in `/home/francesco/aminds-target-images/`. Prima di copiarne una come `kernel8.img`, controlla con `sha256sum -c SHA256SUMS`. Sono immagini di prova: non vanno mai di serie.

**Sulla SD, come sempre:**
- `config.txt` quello che hai ora (1080p50, `scaling_kernel=8`), firmware `fw-2026-10-06/`, nessun `armstub*.bin`;
- il disco in `/aminds/disks/` è una **copia** di `spooky_town_fixed.adf`;
- un avvio a freddo per ogni riga.

| kernel | nome log | esito da verificare |
|---|---|---|
| `kernel8-r0555-knowrap-spooky.img` | `r0555_knowrap_spooky.log` | il banner dice `r0555-knowrap` con `cores-k=on`; arriva a **t=380**; nessun `FATAL`, nessun blocco. Musica peggiore del solito: **prevista** (metà dei campi senza il secondo core). Lo schermo non serve guardarlo |
| `kernel8-r0555-fnowrap-spooky.img` | `r0555_fnowrap_spooky.log` | fino a **t=380**: **ascolta la musica**. I crepitii ci sono ancora? L'immagine è come al solito (niente scatti, lampi, tearing, ritardo che si nota)? |

**Cosa ferma la seduta** (non ripetere: mandami la cattura così com'è): un blocco; una riga `FATAL` o `WARNING`; `throttled` diverso da `0x00000000`; `flip: refused` o `flip: torn`. Un avvio non valido si ripete **una volta**.

## Le tue risposte, con parole tue

1. Il firmware è ancora quello del 6 ottobre?
2. *Spooky Town* (seconda riga): i crepitii ci sono ancora?
3. L'immagine è come al solito? Scatti, lampi, tearing, ritardo?

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come lo leggo (scritto prima della seduta)

**La previsione (F7 e F8).** Le cifre sono simulate, non misurate: è proprio quello che la seduta deve dire.
- Prima riga (K): con lo strumento di R0552 (`k_spooky_reading.py`), stesse regole di validità, `T_P <= B` (96.450) in **ogni** finestra valida, con `throttled` = 0. La finestra peggiore attesa è circa `D_1`, sui 92 mila (circa il 95 %). Nelle righe `[CK]` P: `ww` = 0 e `mw` = 0; `fq` può essere diverso da zero (è il limite della coda).
- Seconda riga (F): `ratio=100` in ogni finestra di stato dopo t=30, e le tue orecchie: niente crepitii.

**Se la previsione non regge** (anche una sola finestra K sopra B, oppure `ratio` sotto 100, oppure i crepitii), lo scrivo così com'è e la decisione torna a te. Non correggo la simulazione a posteriori per farla tornare.
