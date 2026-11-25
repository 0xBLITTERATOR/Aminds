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

### The same four questions, verbatim as put (Italian), 2026-11-24

*(Added after A1's blind Gate 2 attempt 2, B-3. The section above renders the questions and options in English; the texts below are the ones he saw. The coordinating session adds them from its own record of the questions. Fixed, not worked around.)*

**B-2.** Question: "R0568, B-2. La convenzione 1 e 2 poggia sui driver Linux, U-Boot e Circle, ma l'ADR-0088 li ammette solo per tre argomenti: il PCIe, il messaggio alla VideoCore e i difetti noti del VL805. Come la fondiamo?"
- Option "a: aggiunta all'ADR-0088 (Recommended)": "Un'aggiunta all'ADR-0088 ammette un quarto argomento, solo come ipotesi e alle versioni già fissate: il valore di velocità che un driver scrive per un dispositivo lento dietro un hub veloce. Si cita anche il vecchio testo della specifica (Appendice I.4.8, "Speed = '1' or '2'"). È la base vera della convenzione, detta per intero. Costo: un'aggiunta da ratificare."
- Option "b: solo la specifica": "La convenzione si appoggia solo al vecchio testo della specifica stessa (Appendice I.4.8) e alla tabella 7-13, e la frase sui tre driver si toglie. Le fonti ammesse restano quelle di oggi. Costo: la base è più debole, perché che quel testo valga per l'xHCI 1.0 del VL805 è solo una deduzione."

**C-4.** Question: "R0568, C-4. Se il controller definisse lui stesso un valore 1 o 2 per qualche velocità, la nostra convenzione 1/2 diventerebbe ambigua. Cosa facciamo in quel caso?"
- Option "a: fermare il controller (Recommended)": "Il controller viene dichiarato morto (DEAD "psic") con il motivo scritto, invece di usare valori ambigui. Sul VL805 non succede: S1b legge un solo valore, 3. Costo: un caso di test e un mutante in più."
- Option "b: usare comunque la convenzione": "Si va avanti con 1 e 2. Costo: su un controller fatto così il valore scritto potrebbe voler dire un'altra velocità."

**N-9.** Question: "R0568, N-9. La specifica è incoerente su dove sta la descrizione della velocità: il testo principale e Linux dicono da 10h, una nota dice 0Ch (su S1b vale 0). Se sulla scheda fosse invece a 14h, cosa facciamo?"
- Option "a: fermare il controller (Recommended)": "Si segue la specifica e Linux (10h). Se a 10h non c'è l'alta velocità, il controller è DEAD "psic", e la riga di avvio mostra la parola a 14h. Costo: in quel caso S2 non legge niente dell'enumerazione e serve un altro avvio."
- Option "b: tollerare 14h": "Se a 10h non c'è ma a 14h c'è l'alta velocità a 480 Mb/s, si va avanti usando quella, e lo si registra come osservazione. Risparmia un avvio in quel caso. Costo: legge un indirizzo che la specifica non indica per quel dato."
- Defect of the question, recorded: "il testo principale ... dicono da 10h" is contested by the reviewer (N-7 of attempt 2: Figure 7-1's last row agrees with 14h). "la riga di avvio" is in the design the `[USBH] psi` record line printed by core 0's drain (the N-9 deviation of `a1_response_1.md`).

**C-1.** Question: "R0568, C-1. Se l'Address Device fallisce su tastiera, mouse o joystick, la causa può essere la convenzione 1/2, ma anche l'hub o i campi del traduttore (TT): da S2 non si distinguono. Aggiungiamo un tentativo che provi a separarle?"
- Option "a: no, si scrive NON SEPARABILE (Recommended)": "Il lettore stampa "H20/H31 NOT SEPARABLE", come si è già fatto in R0567, e se succede si decide dopo. Nessun codice in più."
- Option "b: sì, un secondo tentativo": "Si aggiunge un secondo tentativo di Address Device con un'altra modalità (BSR = 1). Costo: più codice, e non è provato che distingua davvero le cause."

## The ratification, 2026-11-24 (his answers, as received)

**N-9, the third defect** (from the mechanical check, C-6). The cost of option (b), "Costo: legge un indirizzo che la specifica non indica per quel dato", was also wrong: the specification's own Figure 7-1 (last row) and p.481 point to 14h. N-9 was therefore put to him again at the ratification.

**D1.**
- Question: "D1. Ratifichi l'emendamento A1 dell'ADR-0090, con la revisione 5 della specifica, il foglio della seduta S2 e l'aggiunta A2 dell'ADR-0088, con le sette scelte della sessione come sono?"
- The sheet's points 1-6 were summarised in Italian above the question.
- Options:
  - "a: ratifico (Recommended)": "Due revisioni alla cieca e un controllo riga per riga, tutto applicato. Poi il Gate 3 di R0568: prima i test, poi il codice, la verifica completa e l'immagine S2."
  - "b: ratifico, ma cambio delle scelte": "Mi dici quali."
  - "c: no, ne parliamo": "Mi dici cosa non va."
- His answer: **"a: ratifico (Recommended)"**.

**N-9, revisited.**
- Question: "N-9, rivista. Su dove sta la descrizione dell'alta velocità la specifica è contraddittoria: la prima riga di una figura dice 10h, l'ultima riga della stessa figura e una frase del testo dicono 14h. Linux legge a 10h. Cosa facciamo se a 10h non c'è?"
- Options:
  - "b: tollerare 14h (Recommended)": "Se a 10h non c'è ma a 14h c'è l'alta velocità a 480 Mb/s, si va avanti con quella e lo si registra come osservazione. La lettura a 14h ha lo stesso appoggio nella specifica di quella a 10h, e così si risparmia un avvio in quel caso. Costo: un po' di codice in più, un caso di test e un mutante."
  - "a: confermo, fermare il controller": "Si segue Linux: a 10h. Se lì non c'è, DEAD "psic", e la riga "[USBH] psi" mostra la parola a 14h. Costo: in quel caso S2 non legge niente dell'enumerazione e serve un altro avvio."
- His answer: **"b: tollerare 14h (Recommended)"**. This replaces his earlier N-9 "a: fermare il controller (Recommended)", which was given on the defective premise.

**The consequence.**
- ADR-0090 Amendment A1 (draft 3, text at `1aeed184`) is **RATIFIED 2026-11-24**, together with the spec's revision 5, the S2 sheet and ADR-0088 Addendum A2.
- Rule A1.3.2 is changed by his N-9 b:
  - The PSI dwords are read from 10h.
  - If 10h holds no single symmetric 480 Mb/s dword but 14h does, the worker uses 14h's PSIV as the HS PSIV and logs the case as an observation.
  - Otherwise it is DEAD "psic".
- Gate 3 applies this change, with its test case and its mutant, before any code is written. A mechanical check follows the change.

## The session's readings of N-9 b, put to him (2026-11-24, after the mechanical check's C-8)

**The question, verbatim:** "R0568, N-9 "tollerare 14h": due letture della sessione, aggiunte dopo la tua ratifica. (1) A 14h si leggono tutte le descrizioni di velocità da lì in poi, con gli stessi controlli di 10h: si ferma se una vale 1 o 2, o se il controller definisce da sé la bassa o la piena velocità. (2) Si guarda a 14h solo quando tutte le parole usate sono già lette e registrate (struttura successiva presente, al massimo 3 descrizioni), altrimenti DEAD "psic". Su questa scheda (1 descrizione, struttura successiva presente) è esattamente la parola a 14h. Le confermi?"

**The options:**
- "a: confermo le due letture (Recommended)": "Stessi controlli a 10h e a 14h, e nessuna lettura in più dal controller: tutto ciò che si usa è anche nel log. Su questa scheda non cambia niente rispetto alla tua scelta. Costo: su un controller con 4 o più descrizioni, o senza struttura successiva, la tolleranza non si applica."
- "b: no, tolleranza più larga": "A 14h si legge anche oltre quanto già registrato. Costo: letture in più dal controller, che il log non mostra per intero."

**His answer:** **"a: confermo le due letture (Recommended)"**

**C-7's third reading** (DEAD at once when a 10h set with no 480 dword trips a guard) is not put to him. The coordinating session withdraws it: 14h is tried whenever 10h holds no symmetric 480 Mb/s dword, which is literal to his words.

## Gate 3 findings G3-F1 and G3-F3: his answers, 2026-11-24, as received

**G3-F1**

The question:

> "R0568, G3-F1. La specifica ratificata fa scrivere al core 0 le righe USB (e lo spegnimento del controller fatto alla riga di stato) in mezzo alla riga di stato, che si spezzerebbe. Dove le mettiamo?"

The options:
- "a: subito dopo la riga di stato (Recommended)": "Un nuovo punto di chiamata appena dopo l'a capo della riga di stato (in guest.c). Lì si fanno sia la scrittura nel log delle righe USB sia lo spegnimento del controller, con il segnale "> D disable" stampato prima della scrittura, come richiede C3-6. Stessa cadenza, nessuna riga spezzata. Costo: si cambia il testo della specifica (§1, §3.3) e dell'ADR-0090 D14.3, e si tocca un file in più (guest.c)."
- "b: solo il log dopo, lo spegnimento resta": "Lo spegnimento resta dov'è nella specifica, e solo le righe di log vanno dopo l'a capo. Costo: il segnale "> D disable" arriva dopo la scrittura, quindi se la scrittura bloccasse la scheda il log non direbbe dove."

His answer: **"a: subito dopo la riga di stato (Recommended)"**

**G3-F3**

The question:

> "R0568, G3-F3. Un controllo ratificato vuole statiche quasi tutte le funzioni di usb_boot.c, ma due servono ai test sul PC. Come facciamo?"

The options:
- "a: i test includono usb_boot.c (Recommended)": "I test sul PC includono direttamente il file .c, e le due funzioni tornano statiche. Il controllo ratificato resta com'è. Costo: i test dipendono dalla struttura interna del file."
- "b: si allarga la lista del controllo": "Le due funzioni restano pubbliche, e la lista delle eccezioni del controllo M9 (e) si allarga. Costo: si cambia il testo di un controllo ratificato."

His answer: **"a: i test includono usb_boot.c (Recommended)"**

**Consequences:**
- G3-F1 a is a dated correction of spec §1 and §3.3 and of ADR-0090 D14.3, carrying his words. It adds one call site after the status line's newline in `guest.c`. The drain and the status-time disable both run there, with "> D disable" printed before the Command write.
- G3-F3 a changes no text: the tests include `usb_boot.c`, and the two functions return to static.

## G3-F5 (2026-11-25): his answer, as received

The question, verbatim: "R0568, G3-F5. La tua scelta G3-F1 (le righe USB subito dopo la riga di stato) richiede una funzione pubblica in più in usb_boot.c, usb0_after_status, chiamata da guest.c. Il controllo ratificato M9 (e) ha una lista chiusa di funzioni pubbliche. La aggiungiamo alla lista?"

The options:
- "a: sì, si aggiunge alla lista (Recommended)": "La lista di M9 (e) prende quel solo nome, e anche la clausola (f) vale per lui. È già così nell'immagine S2 pronta, che non cambia. Costo: una correzione datata al testo del controllo."
- "b: no, chiamata indiretta": "Si usa un puntatore a funzione, così la lista resta com'è. Costo: la chiamata non si vede più nei controlli del sorgente, l'immagine cambia e S2 va ricostruita (un'altra verifica completa)."

His answer: **"a: sì, si aggiunge alla lista (Recommended)"**

The reading already written in spec 10.3 is confirmed: M9 (e)'s exception list gains `usb0_after_status`, and clause (f) applies to it. Nothing in the image changes.
