# Seduta R0558 (Gate 4): foglio di lavoro

**Le immagini sono pronte** in `/home/francesco/aminds-target-images/`. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`.

Sono costruite da un clone pulito del commit `3ee7fce8`, quello che ha passato il verify (`r0558_images.txt`, `build_r0558_images.sh`). Tutti i controlli delle immagini passano.

Le righe 2-5 sono le righe 3-6 di R0557, che hai saltato («le salto», R0557-BOARD). Le loro immagini sono **uguali byte per byte** a quelle di R0557, a parte il nome (e, per H, il numero di commit). Quindi non provano niente di nuovo di R0558: chiudono il conto lasciato aperto da R0557.

**Non c'è una riga con il kernel di serie su *Spooky Town*.** Il kernel di serie di R0558 è identico a quello di R0557 e la sua cattura c'è già (17 finestre su 74 fuori dalla regola L). Rifarla non direbbe niente di nuovo.

**Prima di iniziare, sulla SD:**
- `config.txt` di serie e firmware `fw-2026-10-06/`;
- i dischi in `/aminds/disks/` sono **copie**;
- un avvio a freddo per ogni riga, con un **file di log nuovo** per ogni riga.

| # | kernel (copialo come `kernel8.img`) | disco | nome log (in `logs/`) | esito da verificare |
|---|---|---|---|---|
| 1 | `kernel8-r0558-s1-spooky.img` | `spooky_town_fixed.adf` | `r0558_s1_spooky.log` | Non guardare e non ascoltare niente: lasciala andare fino alla **fine della demo**, circa **t=380** (circa 6,5 minuti). È lo strumento S1 che hai approvato con «A3 a». Misura dove va il tempo del core 0. |
| 2 | `kernel8-r0558-f-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0558_f_capricorn.log` | Fino a **t=250**: come al solito. |
| 3 | `kernel8-r0558-f-wb13.img` | `Wb13_1.adf` | `r0558_f_wb13.log` | Fino a **t=200**: come al solito. Il **puntatore del mouse** è a posto? |
| | **qui scrivi le tue risposte (sotto)** | | | |
| 4 | `kernel8-r0558-h-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0558_h_capricorn.log` | Non guardare niente: fino a **t=205**, con almeno 4.700 righe `[BH]`. |
| 5 | `kernel8-r0558-h-wb13.img` | `Wb13_1.adf` | `r0558_h_wb13.log` | Non guardare niente: fino a 3.100 righe `[BH]` oppure **t=205**. |

## Cosa ferma la seduta (non ripetere: mandami la cattura così com'è)

- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

Sulla riga 1 i rallentamenti di *Spooky Town* **non fermano** la seduta: sono proprio quello che lo strumento misura.

## Le tue risposte (dopo la riga 3), con parole tue

1. *Capricorn One*, *Workbench 1.3*: immagine e suono come al solito?
2. *Workbench 1.3*: il puntatore del mouse è a posto?

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come lo leggo (scritto prima della seduta)

- **Riga 1, lo strumento S1** (ADR-0085 A3), letto con `s1_map.py`, che **non giudica niente**. Per ogni finestra di 5 s ti riporto dove va il tempo del core 0:
  - il lavoro vero (`O_P`);
  - le attese;
  - l'attesa del regolatore (`pw`);
  - istruzioni e IPC;
  - i riempimenti dalla L2 (`l2d_refill`).

  Su questa mappa si decide **da dove partire con l'audio «a eventi»** (la tua «Q2 audio»). La regola L non si legge su questa immagine, che non è quella di serie.
  - **Capture nulla:** se il banner non porta `cores-k-probe=on`, o se `nb` non è `@96450`.
  - **Riempimenti L2 sotto 1 a riga** nelle finestre libere dal regolatore: quella parte della misura è nulla, e lo dico così, senza interpretarla.
- **Righe 2-3, le righe di stato:**
  - nessun `FATAL` o `WARNING`, e `throttled=0`;
  - `fmis`, `late` (del flip), `early`, `mix`, `fskip`, `fancbad` e `fstall` a 0;
  - `ratio=100` dopo t=30.
- **Righe 4-5, l'Oracolo sulla scheda:** `tools/board_compare_exit.sh` con gli strumenti di `build-r0558-cmp`, costruiti dallo stesso commit delle immagini. L'hash di ogni campo della scheda deve essere uguale a quello del PC, che usa la regola nuova degli sprite di R0557.
- **Se le righe 2-5 passano e le tue risposte sono «sì», R0557-BOARD si chiude.**
