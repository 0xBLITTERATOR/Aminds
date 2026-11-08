# Seduta unica R0553 + R0554 (Gate 4) — foglio di lavoro

**Le immagini sono pronte** in `/home/francesco/aminds-target-images/`. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`. Sono costruite dal commit `22ca2498` con `tests/target/build_r0553_images.sh`, da un clone pulito; tutti i controlli passano (`r0553_images.txt`).

**Prima di iniziare, sulla SD:**
- `config.txt` = **`config-r0554.txt`**, rinominato `config.txt`. Le righe di opzione sono identiche alla C che hai già.
- Firmware `fw-2026-10-06/`, nessun `armstub*.bin`.
- I dischi in `/aminds/disks/` sono **copie**, come sempre.
- Un avvio a freddo per ogni riga.
- Sulla TV: modalità Gioco/PC, overscan "Adatta allo schermo".

| # | kernel (copialo come `kernel8.img`) | disco | nome log (in `logs/`) | esito da verificare |
|---|---|---|---|---|
| 1 | `kernel8-r0554-p.img` (sonda, R0554 R3 a) | nessuno | `r0554_p_probe.log` | il banner dice `r0554-probe-p ... substrate-probe=on`; le righe `[SUBSTRATE]` arrivano fino a `[SUBSTRATE] done`; nessun blocco. Lo schermo non serve guardarlo; fermati dopo `done` |
| 2 | `kernel8-r0553-k-spooky.img` | `spooky_town_fixed.adf` | `r0553_k_spooky.log` | il banner dice `r0553-bench-k` con `cores-k=on`; arriva a **t=380**; nessun `FATAL`, nessun blocco. Musica peggiore del solito: **prevista** (metà dei campi senza il secondo core). Lo schermo non serve guardarlo |
| 3 | `kernel8-r0553-k-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0553_k_capricorn.log` | come la 2, fino a **t=260** |
| 4 | `kernel8-r0553-f-sota.img` | `State of the Art (Spaceballs).adf` | `r0553_f_sota.log` | fino a **t=260**: immagine e suono come al solito; tearing assente; nessun `FATAL`/`WARNING` |
| 5 | `kernel8-r0553-f-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0553_f_capricorn.log` | fino a **t=250**: come la 4 |
| 6 | `kernel8-r0553-f-wb13.img` | `Wb13_1.adf` | `r0553_f_wb13.log` | fino a **t=200**: come la 4 |
| 7 | `kernel8-r0553-f-spooky.img` | `spooky_town_fixed.adf` | `r0553_f_spooky.log` | fino a **t=380**: **ascolta la musica**. Prima "rallentava e accelerava, crepitii fastidiosissimi": ora è regolare? I crepitii ci sono ancora? |
| | **qui scrivi le tue risposte (sotto)** | | | |
| 8 | `kernel8-r0553-h-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0553_h_capricorn.log` | non guardare niente: fino a **t=205**, con almeno 4.700 righe `[BH]` |
| 9 | `kernel8-r0553-h-wb13.img` | `Wb13_1.adf` | `r0553_h_wb13.log` | fino a 3.100 righe `[BH]` oppure **t=205** |
| 10 | `kernel8-r0553-h-spooky.img` | `spooky_town_fixed.adf` | `r0553_h_spooky.log` | fino a **t=380** |

**Le righe 1-7 sono le importanti.** Se il tempo è poco, le 8-10 (confronto scheda/PC, riga per riga) si possono fare in un secondo momento.

## Cosa ferma la seduta (non ripetere: mandami la cattura così com'è)

- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000` (righe 4-7);
- `flip: refused` o `flip: torn`;
- schermo nero con `config-r0554.txt`: la TV non accetta 1080p50. Rimetti `config-a-720p50-oggi.txt` e dimmelo: R0554 torna a te.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

## Le tue risposte (dopo la riga 7), con parole tue

1. Il firmware è ancora quello del 6 ottobre?
2. *Spooky Town* (riga 7): la musica è regolare? I crepitii ci sono ancora?
3. *State of the Art*, *Capricorn One*, *Workbench 1.3* (righe 4-6): come al solito? Il tearing è sparito su ciascuno?
4. Immagine nitida come con la C? Scatti, lampi, immagine in ritardo?
5. Hai fatto le righe 8-10?

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come lo leggo (scritto prima della seduta)

- **Riga 1 (R0554, R-PROBE-FWREV).** Le righe `[SUBSTRATE] dig …` e le parole lette devono essere **uguali** a quelle della cattura di R0534 (`releases/R0534_Substrate_Probe/tests/target/01-probe.log`), confronto riga per riga.
  - Uguali: la sonda non vede cambiamenti e la riga di registro non scatta.
  - Diverse: lo dico e la decisione è tua.
- **Righe 2-3 (R0553, A1.5 punto 8).** Lo strumento di R0552 (`k_spooky_reading.py`), con le stesse regole di validità.
  - Si legge `D_1`, i cicli per riga di core 1 (Denise), **prima e dopo**:
    - prima, su *Spooky Town*: R0552 K1, fino a 110.004 (114 % di una riga) a t=80;
    - prima, su *Capricorn One*: R0542 (c).
  - Si legge anche `T_P` contro 96.450. **Si registra, non si giudica.**
  - **R-SPEED-SPOOKY** si chiude solo se `T_P` su *Spooky Town* sta sotto 96.450 con `throttled` = 0 in ogni finestra valida.
  - Le K hanno girato a 720p prima e girano a 1080p ora. È una differenza dichiarata: core 1 non tocca la presentazione, e la copia di core 0 nella memoria video ha la stessa dimensione (672 × 512) [dedotto].
- **Righe 4-7 (R0553 e R0554).** Le righe di stato:
  - nessun `FATAL`/`WARNING`, `throttled=0`;
  - `fmis`, `late`, `early`, `mix`, `fskip`, `fancbad` e `fstall` a 0;
  - `ratio` a 100 dopo t=30.

  Per R0554 (R-PA-1080-LOG), nelle stesse catture:
  - la riga della memoria video concessa (`672 x 512`, nessun `640 x 512`);
  - il flip agganciato, senza `WARNING flip-anchor`;
  - `fdrop` e `frep` confrontati con quelli di R0551 (sempre stesso numero di buffer, a 720p).
- **Righe 8-10 (Oracolo sulla scheda).** `tools/board_compare_exit.sh` con gli strumenti `build-r0553-cmp` (stesso commit delle immagini): l'hash di ogni campo della scheda deve essere uguale a quello del PC.
