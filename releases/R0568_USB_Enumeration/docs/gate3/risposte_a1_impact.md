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

Not yet put to him. A primary-source investigation of the Slot Context Speed for LS/FS devices behind the integrated hub under PSIC = 1 runs first (`gate-deep-investigation`, 2026-11-24).

**Consequence**

X-1, X-2, X-3 and the AT-4 reading go into one ADR-0090 amendment, drafted after X-3's investigation. It goes through a blind Gate 2, then to his ratification. No code is written before then.
