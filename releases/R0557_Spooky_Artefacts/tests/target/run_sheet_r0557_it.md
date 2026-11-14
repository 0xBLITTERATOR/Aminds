# Seduta R0557 (Gate 4): foglio di lavoro

**Le immagini sono pronte** in `/home/francesco/aminds-target-images/`. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`.

Sono costruite da un clone pulito del commit `7459e64b` (`r0557_images.txt`, `build_r0557_images.sh`). Il loro codice è quello verificato in `284d2b0f`, e tutti i controlli passano. Le immagini contengono R0555, già congelata.

**Prima di iniziare, sulla SD:**
- `config.txt` di serie e firmware `fw-2026-10-06/`;
- i dischi in `/aminds/disks/` sono **copie**;
- un avvio a freddo per ogni riga, con un **file di log nuovo** per ogni riga.

| # | kernel (copialo come `kernel8.img`) | disco | nome log (in `logs/`) | esito da verificare |
|---|---|---|---|---|
| 1 | `kernel8-r0557-f-spooky.img` | `spooky_town_fixed.adf` | `r0557_f_spooky.log` | Fino alla **fine della demo**, circa t=380. I tempi sulla scheda possono slittare di qualche secondo.<br>**I tuoi occhi:**<br>- le **colonne di teschi** dietro il teschio e il cristallo, verso t≈140-150: niente più buchi né strisce nere?<br>- lo **sfondo dei titoli di coda**, verso t≈300-350: niente più rettangoli neri che sfarfallano?<br>Dietro il teschio resta una banda scura verticale stretta: c'era già prima e sembra il disegno della demo. Dimmi solo se la vedi. |
| 2 | `kernel8-r0557-f-sota.img` | `State of the Art (Spaceballs).adf` | `r0557_f_sota.log` | Fino a **t=260**.<br>**Le tue orecchie e i tuoi occhi:** la musica e l'immagine **restano insieme**? Fai attenzione soprattutto alla seconda metà, dopo le scene pastello. Da lì in poi l'immagine è circa 40 ms più indietro rispetto alla musica di prima. |
| 3 | `kernel8-r0557-f-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0557_f_capricorn.log` | Fino a **t=250**: come al solito. |
| 4 | `kernel8-r0557-f-wb13.img` | `Wb13_1.adf` | `r0557_f_wb13.log` | Fino a **t=200**: come al solito. Il **puntatore del mouse** è a posto? |
| | **qui scrivi le tue risposte (sotto)** | | | |
| 5 | `kernel8-r0557-h-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0557_h_capricorn.log` | Non guardare niente: fino a **t=205**, con almeno 4.700 righe `[BH]`. |
| 6 | `kernel8-r0557-h-wb13.img` | `Wb13_1.adf` | `r0557_h_wb13.log` | Non guardare niente: fino a 3.100 righe `[BH]` oppure **t=205**. |

## Cosa ferma la seduta (non ripetere: mandami la cattura così com'è)

- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

I rallentamenti di *Spooky Town* a t=30-45 e nella cattedrale **non fermano** la seduta: sono R-SPEED-SPOOKY, il compito di R0558.

## Le tue risposte (dopo la riga 4), con parole tue

1. *Spooky Town*: le colonne di teschi e lo sfondo dei titoli di coda sono a posto?
2. *Spooky Town*: vedi la banda scura dietro il teschio?
3. *State of the Art*: musica e immagine restano insieme?
4. *Capricorn One*, *Workbench 1.3*: come al solito? E il puntatore del mouse?

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come lo leggo (scritto prima della seduta)

- **Riga 1:**
  - un «sì» alla risposta 1 chiude R-SPOOKY-CREDITS e R-SPOOKY-COLUMNS;
  - la risposta 2 la registro e basta;
  - il rallentamento lo misuro con la regola L e lo confronto con la seduta di R0555, non lo giudico qui. Sulla scheda i tempi del bus cambiano un poco, perché gli sprite non prendono più gli slot delle righe 1-24.
- **Riga 2:** se la risposta 3 è «sì», il nuovo riferimento di *State of the Art* resta. Se è «no», la decisione torna a te (la tua «R0557 SOTA a»).
- **Righe 1-4, le righe di stato:**
  - nessun `FATAL` o `WARNING`, e `throttled=0`;
  - `fmis`, `late` (del flip), `early`, `mix`, `fskip`, `fancbad` e `fstall` a 0;
  - `ratio=100` dopo t=30 sui tre titoli di accettazione.
- **Righe 5-6, l'Oracolo sulla scheda:** `tools/board_compare_exit.sh` con gli strumenti di `build-r0557-cmp`, costruiti dallo stesso commit delle immagini. L'hash di ogni campo della scheda deve essere uguale a quello del PC. Il PC ora usa la regola nuova degli sprite, quindi su *Workbench 1.3* l'Oracolo controlla anche i campi che sono cambiati.
