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
