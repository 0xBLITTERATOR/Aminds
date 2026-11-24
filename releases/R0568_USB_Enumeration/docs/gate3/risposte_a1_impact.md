# R0568 Gate 3: his answers on the impact of ADR-0089 Amendment A1 (2026-11-24)

These are recorded verbatim by the coordinating session, as AskUserQuestion selections. The questions and their options are in Italian, as they were put to him.

**X-1 and X-2** (`a1_impact.md`)

The question:

> "R0568, X-1 e X-2. In S1 e S1b l'avviso alla VideoCore ha acceso da solo memoria e bus master del controller USB. Il progetto di R0568 che hai ratificato lo spegne solo da un certo passo in poi, e misura la sua BAR con la memoria accesa. Per R0567 avevi scelto "spegni sempre". Porto la stessa regola in R0568, cioè spegnere a ogni errore dopo l'avviso e scrivere Command 0 prima di misurare la BAR?"

The options:
- (a) "sì, come in R0567 (Recommended)": the same rule S1b ran; one more write and readback, a `cmd0=` token, two more mutants.
- (b) "no, lascio come ratificato": the risk stays recorded.

His answer: **"a: sì, come in R0567 (Recommended)"**

**F-1** (AT-4 and `check_den_worker.sh` W9-4)

The question:

> "R0568, F-1. Un controllo esistente (check_den_worker.sh, riga W9-4) fallisce già sull'immagine di serie di oggi: è un difetto vecchio, non di R0568. Il test di accettazione AT-4 dice "il controllo passa invariato", che quindi non può essere vero. Lo leggo come per R0567, cioè "R0568 non aggiunge nessun nuovo rifiuto"?"

The options:
- (a) "sì, come R0567 (Recommended)".
- (b) "no, prima si corregge W9-4".

His answer: **"a: sì, come R0567 (Recommended)"**

**X-3** (PSIC = 1 on the USB 2 protocol)

Not yet put to him. A primary-source investigation of the Slot Context Speed for LS/FS devices behind the integrated hub under PSIC = 1 runs first (`gate-deep-investigation`, 2026-11-24). *(2026-11-24: that was true only until the investigation (`x3_psic_investigation.md`) and his answer below; the coordinating session failed to record the answer when it was given, which the blind Gate 2 of A1 found as B-1. Fixed, not worked around.)*

Put to him on 2026-11-24, after the investigation. The question, verbatim:

> "R0568, X-3. La specifica xHCI non dice quale valore di velocità scrivere per tastiera e mouse (bassa velocità) e joystick (velocità piena) dietro l'hub interno del VL805. Anzi, la revisione 1.2 ha tolto i valori 1 e 2 che c'erano nella 1.1. Linux, U-Boot e Circle (che gira proprio su questo controller) scrivono sempre 1 per la velocità piena e 2 per la bassa: è un'ipotesi, ma coerente. Come procediamo?"

The options, verbatim:

- (1) "a: convenzione dichiarata (Recommended)": "All'avvio R0568 legge e registra la descrizione delle velocità del controller, e controlla che l'alta velocità ci sia. Per i dispositivi dietro l'hub usa 1 e 2, scritti nell'ADR come nostra convenzione presa dai tre driver, perché la specifica non li dà. S2 la conferma: se l'Address Device fallisce su tastiera, mouse o joystick, la convenzione è smentita, e lo scriviamo prima della seduta. Nessun avvio in più."
- (2) "c: prima un avvio di sola lettura": "Un avvio in più per leggere la descrizione delle velocità prima di costruire R0568. Costo: una seduta in più, e secondo la specifica quella descrizione contiene solo l'alta velocità, quindi non risponderebbe alla domanda."

His answer: **"a: convenzione dichiarata (Recommended)"**

Two defects of the question as put, recorded:

1. "la revisione 1.2 ha tolto i valori 1 e 2 che c'erano nella 1.1" states an [INF] as fact. The strikethrough on p.597 was read from the PDF's geometry, not from a rendered page.
2. "se l'Address Device fallisce ... la convenzione è smentita" overstates the refutation. The same failure would also follow from H20, H23 or the TT parent fields (blind Gate 2 of A1, C-1).

**Consequence**

X-1, X-2, X-3 and the AT-4 reading go into one ADR-0090 amendment, drafted after X-3's investigation. It goes through a blind Gate 2, then to his ratification. No code is written before then.

## After the blind Gate 2 of A1, attempt 1 (2026-11-24): his answers, as received

The questions were put as AskUserQuestion selections, in Italian; each answer is the option's label as he selected it.

**B-2** "La convenzione 1 e 2 poggia sui driver Linux, U-Boot e Circle, ma l'ADR-0088 li ammette solo per tre argomenti: il PCIe, il messaggio alla VideoCore e i difetti noti del VL805. Come la fondiamo?"
- (a) an addendum to ADR-0088 admitting a fourth S2 subject, hypothesis grade at the pinned versions: the Slot Context Speed a driver writes for an LS/FS device behind a HS hub. xHCI 1.2c Appendix I.4.8's pre-1.2 text "Speed = '1' or '2'" is cited too.
- (b) the specification alone (Appendix I.4.8 and Table 7-13), the lineage sentence removed.

His answer: **"a: aggiunta all'ADR-0088 (Recommended)"**

**C-4** If the controller itself defines PSIV 1 or 2:
- (a) DEAD "psic", with the reason written;
- (b) use the convention anyway.

His answer: **"a: fermare il controller (Recommended)"**

**N-9** If the PSI dword sits at 14h instead of 10h:
- (a) follow the specification and Linux (10h): DEAD "psic", with the witness dword at 14h shown on the boot line;
- (b) tolerate 14h.

His answer: **"a: fermare il controller (Recommended)"**

**C-1** Whether to add a separator for H31 against H20, H23 and the TT fields:
- (a) no: the reader prints "H20/H31 NOT SEPARABLE", as R0567 did;
- (b) a BSR = 1 retry.

His answer: **"a: no, si scrive NON SEPARABILE (Recommended)"**

**C-5**, the flip scan, was not put to him. The coordinating session keeps the flip scan's ratified "passes", so his F-1 answer is not extended beyond `check_den_worker.sh`.
