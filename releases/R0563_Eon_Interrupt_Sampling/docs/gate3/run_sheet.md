# Seduta R0563 (Gate 4): foglio di lavoro

**La regola nuova (CC-41, la tua ratifica del 2026-11-18).** Quando un programma scrive un registro di interrupt, il 68000 se ne accorge un'istruzione dopo, non subito. Su *Eon* questo rimette in orario la parte del lupo.

**Le immagini sono pronte** in `/home/francesco/aminds-build/r0563-images/`, con `SHA256SUMS`. **Non** sono ancora nella cartella di consegna `/home/francesco/aminds-target-images/`: le copia la sessione principale quando decide la seduta. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`.

Sono costruite da un clone pulito del commit `7ce57431` (`tests/target/r0563_images.txt`, `tests/target/build_r0563_images.sh`). Sul PC tutti i controlli passano. L'Oracolo è esatto (epsilon = 0) sui tre titoli, su *Spooky Town* e su *Eon*.

**Prima di iniziare, sulla SD:**
- `config.txt` di serie e firmware `fw-2026-10-06/`;
- i dischi in `/aminds/disks/` sono **copie**, e per *Eon* ci sono **tutti e due**: `Eon (The Black Lotus) A.adf` e `Eon (The Black Lotus) B.adf`;
- un avvio a freddo per ogni riga, con un **file di log nuovo** per ogni riga.

| kernel | nome log | esito da verificare |
|---|---|---|
| `kernel8-r0563-f-eon.img` | `r0563_f_eon.log` | **Eon**, disco A. Quando compare l'**icona rossa "2"**, fai il gesto **Ctrl + Amiga sinistro + Alt sinistro**: entra il disco B. **I tuoi occhi, verso 1:40-1:44:** c'è la **testa di lupo poligonale**? C'è lo **stormo di uccelli in basso**? Musica e immagine insieme, niente rallentamenti. |
| `kernel8-r0563-f-spooky.img` | `r0563_f_spooky.log` | **Spooky Town**, fino alla **fine della demo**, circa t=380. **La regola L:** in ogni finestra di 5 s `lead_min_us >= -5000`, `ratio=100` e `throttled=0`. **Le tue orecchie:** rallentamenti o crepitii? Se sì, a che `t`. Sul PC l'audio cambia in piccoli punti, i più lunghi a **t=152-158** e **t=207-210** (al massimo mezzo secondo): le note partono qualche microsecondo prima o dopo, perché il 68000 prende certi interrupt un'istruzione dopo. Se lì senti qualcosa di strano, dimmelo. A t=212 una sola riga di un solo campo (20 ms) cambia al cambio di scena: non si vede. |
| `kernel8-r0563-f-sota.img` | `r0563_f_sota.log` | **State of the Art**, fino a **t=260**: come al solito. Musica e immagine restano insieme. |
| `kernel8-r0563-f-capricorn.img` | `r0563_f_capricorn.log` | **Capricorn One**, fino a **t=250**: come al solito. **All'inizio guarda bene:** verso **t=4-5** c'è un campo, uno solo, in cui un confine bianco/nero è spostato di poco. Dimmi solo se lo vedi. |
| `kernel8-r0563-f-wb13.img` | `r0563_f_wb13.log` | **Workbench 1.3**, fino a **t=200**: come al solito. Il **puntatore del mouse** è a posto? |
| | **qui scrivi le tue risposte (sotto)** | |
| `kernel8-r0563-h-sota.img` | `r0563_h_sota.log` | Non guardare niente: fino a **3.100 righe `[BH]`**. |
| `kernel8-r0563-h-capricorn.img` | `r0563_h_capricorn.log` | Non guardare niente: fino a **t=205**, con almeno 4.700 righe `[BH]`. |
| `kernel8-r0563-h-wb13.img` | `r0563_h_wb13.log` | Non guardare niente: fino a 3.100 righe `[BH]` oppure **t=205**. |

## La tua regola dei titoli già passati sulla scheda

Salto una riga se, sul PC, immagini e suono di quel titolo sono **uguali** a una versione che è già passata sulla scheda. **Con R0563 questa regola non toglie nessuna riga**:
- *Eon*: non è mai passato sulla scheda con questa regola, ed è il motivo della release;
- *Workbench 1.3*: l'audio cambia in 68 campi (solo silenzio spostato tra campi vicini);
- *Capricorn One*: un campo, il 219;
- *State of the Art*: un campo, il 4008 (due colour clock fuori dallo schermo);
- *Spooky Town*: l'audio in 321 campi e un'immagine (campo 10608). E la sua riga serve comunque per la regola L.

Se vuoi saltare qualche riga lo stesso, è una tua decisione ("le salto"): le righe saltate passano al registro, come a R0557.

## Cosa ferma la seduta (non ripetere: mandami la cattura così com'è)

- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

## Le tue risposte (dopo la riga di Workbench 1.3), con parole tue

1. *Eon*: la testa di lupo e lo stormo in basso ci sono?
2. *Spooky Town*: rallentamenti o crepitii? Se sì, a che `t`.
3. *State of the Art*: musica e immagine insieme?
4. *Capricorn One*: vedi il campo spostato all'inizio? Il resto come al solito?
5. *Workbench 1.3*: come al solito? E il puntatore?

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come lo leggo (scritto prima della seduta)

- ***Eon*:** un «sì» alla risposta 1 è l'accettazione della release sulla scheda. Un «no» torna a te con la cattura.
- ***Spooky Town*, la regola L** (`releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py`, il lettore di R0558, non cambiato): in **ogni** finestra `lead_min_us >= -5000`, `ratio=100`, `throttled=0`. La seduta di R0559 aveva il caso peggiore a -2.546 us (t=315). Sul PC il costo della regola nuova è circa 0 % su *Spooky Town*. **Se la regola L non passa, la release torna a te con i numeri** (G2 C-10): è una tua decisione, non un rifacimento.
- **Righe F, le righe di stato:** nessun `FATAL` o `WARNING`, `throttled=0`; `fmis`, `late` (del flip), `early`, `mix`, `fskip`, `fancbad` e `fstall` a 0; `ratio=100` dopo t=30 sui tre titoli di accettazione.
- **Righe H, l'Oracolo sulla scheda:** `tools/board_compare_exit.sh` con gli strumenti di `build-r0563-cmp`, costruiti dallo stesso commit delle immagini (`refexport_new --version` = `7ce57431`). L'hash di ogni campo della scheda deve essere uguale a quello del PC. L'hash ora contiene anche i campi nuovi della regola, e il PC è passato con l'Oracolo esatto.
- **Il banner di ogni cattura dice quale immagine ha girato:** `r0563-bench-f` per le righe F, `r0563-bench-h` (con `board-hash=on id=7ce574313d18`) per le righe H.

## Le immagini

| kernel | sha256 |
|---|---|
| `kernel8-r0563-f-eon.img` | `170fba2fa596eeda784d8bdcdd2050c4b1114d04281b3cf427ba09bfada0fb2c` |
| `kernel8-r0563-f-spooky.img` | `b8c1359e5a6d4f6d36292f30df02458f9ea9809384e69d6a14794b64a524a77c` |
| `kernel8-r0563-f-sota.img` | `69592a9106a891e194ca10db56dc7943574d705565054f9f8e802a47eebfcd90` |
| `kernel8-r0563-f-capricorn.img` | `09dfa0298a6705e64139d5b24556a1f56b330f032c837eb79c24f6398b857498` |
| `kernel8-r0563-f-wb13.img` | `c03da6f210468d1e62da7683c4c3507e7e7613a2e475c18f660645d6c05412ee` |
| `kernel8-r0563-h-sota.img` | `1ecb2a1964de3ea8629b6ada9704632947e293039dfab7d4d78c684a5c669d31` |
| `kernel8-r0563-h-capricorn.img` | `3cf14fb140eea0074a1fb8e2d5a43e1d6cb7b97e31a6c0ca9c58fac233349c93` |
| `kernel8-r0563-h-wb13.img` | `e749a916c732ff9b16372ba252d0a54df9a2606c434a506c8c06edee76f69f05` |

La validazione sulla scheda è tua soltanto. Questo foglio non dice che è stata fatta.
