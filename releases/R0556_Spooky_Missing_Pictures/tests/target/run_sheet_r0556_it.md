# Seduta R0556 (Gate 4) — foglio di lavoro

**Le immagini sono pronte** in `/home/francesco/aminds-target-images/`. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`. Sono costruite dal commit indicato in `r0556_images.txt` con `tests/target/build_r0556_images.sh`, da un clone pulito, e tutti i controlli passano. È la seduta che hai approvato con «R6 a».

**Prima di iniziare, sulla SD:**
- `config.txt`: quello di serie, cioè 1080p50 come R0554. Non cambia niente.
- Il firmware è `fw-2026-10-06/`, senza nessun `armstub*.bin`.
- I dischi in `/aminds/disks/` sono **copie**, come sempre.
- Fai un avvio a freddo per ogni riga.

| # | kernel (copialo come `kernel8.img`) | disco | nome log (in `logs/`) | esito da verificare |
|---|---|---|---|---|
| 1 | `kernel8-r0556-f-spooky.img` | `spooky_town_fixed.adf` | `r0556_f_spooky.log` | Fino a **t=300**, **i tuoi occhi**, confrontando con le tue foto:<br>- le **tre scene HAM**, verso t≈97-114, 151-166 e 197-214;<br>- le **quattro scene disegnate a linee**: la cattedrale verso t≈120-135, il cristallo verso t≈138-150, il corridore verso t≈243-258 e la ballerina verso t≈280-296.<br>Sulla scheda i tempi possono slittare di qualche secondo.<br>**Le tue orecchie** nelle tre scene HAM e nella cattedrale verso t≈128-134: lì il suono cambia rispetto a prima (vedi sotto) |
| 2 | `kernel8-r0556-f-sota.img` | `State of the Art (Spaceballs).adf` | `r0556_f_sota.log` | fino a **t=260**, immagine e suono come al solito |
| 3 | `kernel8-r0556-f-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0556_f_capricorn.log` | fino a **t=250**, come la 2 |
| 4 | `kernel8-r0556-f-wb13.img` | `Wb13_1.adf` | `r0556_f_wb13.log` | fino a **t=200**, come la 2 |
| | **qui scrivi le tue risposte (sotto)** | | | |
| 5 | `kernel8-r0556-h-capricorn.img` | `Capricorn One (Cydonia).adf` | `r0556_h_capricorn.log` | non guardare niente: fino a **t=205**, con almeno 4.700 righe `[BH]` |
| 6 | `kernel8-r0556-h-wb13.img` | `Wb13_1.adf` | `r0556_h_wb13.log` | fino a 3.100 righe `[BH]` oppure **t=205** |

**Le righe 1-4 sono le importanti.** Se il tempo è poco, le righe 5-6 (il confronto scheda/PC, riga per riga) si possono fare in un secondo momento.

## Perché il suono cambia in quei punti

Sul PC il suono di *Spooky Town* cambia rispetto a prima in 2.512 campi. Ogni cambiamento è esatto contro la Reference corretta.
- **Nelle tre scene HAM** il cambiamento è previsto. Agnus ora legge 4 piani invece di nessuno, quindi la memoria ha tempi diversi.
- **Nella cattedrale, verso t≈128-134 (114 campi)**, non me l'aspettavo: i tempi del blitter non cambiano.
  - La mia ipotesi, non verificata: prima la linea scriveva i suoi punti nel posto sbagliato della memoria, forse sopra i campioni del suono, e ora li scrive dove li porta il puntatore C.
  - Se quel suono ti sembra **più giusto** o **uguale** a prima, va bene. Se ti sembra **peggio**, dimmelo con parole tue.

## Cosa ferma la seduta (non ripetere: mandami la cattura così com'è)

- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`.

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata) si ripete **una volta**; il secondo non valido è uno stop.

**Non ferma la seduta** se su *Spooky Town* la musica rallenta in qualche momento. È R-SPEED-SPOOKY, il compito di R0555: lo registro e non lo giudico qui. Dimmi però dove succede.

## Le tue risposte (dopo la riga 4), con parole tue

1. *Spooky Town*, le tre scene HAM: le immagini ci sono? Sono come nelle tue foto?
2. *Spooky Town*, le quattro scene a linee (cattedrale, cristallo, corridore, ballerina): ci sono? Sono come nelle tue foto?
3. *Spooky Town*, il suono nelle scene HAM e nella cattedrale: com'è?
4. *State of the Art*, *Capricorn One*, *Workbench 1.3*: immagine e suono come al solito?
5. Hai fatto le righe 5-6?

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come lo leggo (scritto prima della seduta)

- **Riga 1:** le tue risposte 1-3 sono l'esito.
  - «Sì» a 1 e 2 chiude, per la scheda, la famiglia B (C-BL21) e la famiglia A (BPU = 7) di R0556.
  - Le domande aperte di C-BL21 restano aperte con il loro criterio (ADR-0036 A4.3): una prova su hardware vero. Lo stesso vale per le ipotesi dichiarate di BPU = 7 (ADR-0026/0037 A2).
  - Una scena che manca ancora, o è diversa dalle foto, è un risultato da indagare, e la decisione su come procedere è tua.
- **Righe 1-4, le righe di stato:**
  - nessun `FATAL`/`WARNING`, e `throttled=0`;
  - `fmis`, `late`, `early`, `mix`, `fskip`, `fancbad` e `fstall` a 0;
  - `ratio` a 100 dopo t=30 sui tre titoli di accettazione.
  - Su *Spooky Town* `ratio` è registrato, non giudicato (R-SPEED-SPOOKY, R0555). Lo confronto con la seduta di R0553, perché le scene HAM ora danno più lavoro sia ad Agnus sia a Denise.
- **Righe 2-4:** sul PC le immagini e il suono dei tre titoli sono uguali bit per bit a quelli di prima (le righe F uguali a `golden/`). Quindi «come al solito» è l'esito atteso.
- **Righe 5-6 (Oracolo sulla scheda):** `tools/board_compare_exit.sh` con gli strumenti di `build-r0556-cmp` (stesso commit delle immagini). L'hash di ogni campo della scheda deve essere uguale a quello del PC.
