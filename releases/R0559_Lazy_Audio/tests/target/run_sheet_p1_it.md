# Seduta R0559 con P1 + R0562 A: foglio di lavoro

Scritto il 2026-11-15, prima della seduta.

## L'immagine

`/home/francesco/aminds-target-images/kernel8-r0559p1-r0562a-f-spooky.img`, sha256 `18c6e0b1a7602bab920a303adc57140a69cbffffa7e5598f05df50750c0ddf6b`. Prima di copiarla controllala con `sha256sum -c SHA256SUMS`.

Rispetto alla seconda riga della seduta di oggi (`r0562a-bench-f`) cambia una cosa sola: P1. Quando l'orizzonte dell'audio arriva a 0, il calcolo si ferma. È il caso di *Spooky Town* a t=10, dove i quattro canali hanno periodo 1. Sul percorso di t=10 il lavoro che R0559 aggiunge per ciclo di colore scende da 47 istruzioni a 17. È un conteggio statico, non un tempo: lo misura la scheda.

**Prove sul PC.** La pila `stack-r0559-r0562a` a `c89a304c` (immagine costruita da lì; `c64cf6f5` aggiunge solo lo script e la prova) ha passato:
- il verify: 33.527 PASS, nessun FAIL;
- l'Oracolo esatto sui quattro titoli, con i semi dei core 1 e 2;
- il flusso della barriera, identico byte per byte a main.

## Un avvio

| kernel (copialo come `kernel8.img`) | nome log (in `logs/`) | esito da verificare |
|---|---|---|
| `kernel8-r0559p1-r0562a-f-spooky.img` | `r0559p1_r0562a_f_spooky.log` | **Ascolta e guarda** *Spooky Town* fino alla **fine della demo**, circa **t=380** (circa 6,5 minuti). Dimmi se senti rallentamenti o crepitii, e più o meno a che `t`. Fai attenzione soprattutto all'inizio, verso **t=10**. |

**Righe che non ci sono, e perché:**
- **L'Oracolo e i tre titoli.** Sul PC le immagini e il suono sono identici a quelli di main (la tua regola «a»).
- **S1 e lo strumento.** Non servono a decidere il congelamento; la regola L si legge già da questa cattura.
- **R0561.** Resta fuori per la tua «Q3 b», finché t=10 non è chiarito.

**Sulla SD:**
- `config.txt` di serie e firmware `fw-2026-10-06/`;
- i dischi sono copie;
- avvio a freddo, file di log nuovo.

## Cosa ferma la seduta

Mandami la cattura così com'è, senza ripetere, se c'è:
- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete una volta.

## Come leggo la riga

- **Il banner** deve dire `r0559p1-r0562a-bench-f`; se dice altro, la cattura è nulla.
- **La regola L**, con il lettore di R0558 (`releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py`), senza cambiarlo. In **ogni** finestra di 5 s deve valere:
  - `lead_min_us >= -5000`;
  - `ratio=100`;
  - `throttled=0`.

  A questo si aggiunge il tuo orecchio.
- **Il confronto è con la seduta di oggi:**
  - t=10: −28.345 µs con R0562 A, −37.067 µs con R0559 da solo, circa −1.350 µs prima di R0559;
  - t=120: −7.478 µs con R0559 da solo.

**Dopo la lettura:**
- **Se passa la regola L e il tuo orecchio,** è il tuo obiettivo («spooky a ratio=100 su ogni frame») su questa immagine. Ti chiedo se congelare R0559 e R0562 A e unirli a `main`.
- **Se non passa,** ti porto i numeri finestra per finestra e decidi tu (la tua R0559 Q3 b).

## La tua risposta

«rallenta sì/no, crepita sì/no» e, se sì, a che `t`.

Dopo la seduta rimetti `kernel8-r0557-shipped.img` come `kernel8.img`.
