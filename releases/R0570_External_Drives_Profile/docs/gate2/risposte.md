R0570 Gate 2 - HIS ANSWER TO D-PBON (2026-11-24)

Source: the coordinating session's messages of 2026-11-24, relaying the question exactly as it was
shown to him in the session's question dialog (AskUserQuestion) and his selection, verbatim as relayed.
*(Revision of 2026-11-24, Gate 2 attempt 2, C2-9: this record said the question's exact wording "was
not relayed to this session"; the coordinating session has since relayed it, and it is recorded below.
Fixed, not worked around.)*

THE QUESTION AS SHOWN TO HIM (verbatim)
  Header: "DF3 e timer"
  Question:
    "R0570, D-PBON. Con DF3 collegato, sull'Amiga vero un timer della CIA-B (con l'opzione PBON accesa)
    può muovere da solo la linea che seleziona DF3, senza che il programma scriva niente. Ho fatto girare
    Workbench 1.3, State of the Art, Capricorn One ed Eon sul modello: nessuno accende PBON sulla CIA-B,
    e Kickstart all'avvio non scrive mai quel registro. Come trattiamo questo caso?"
  Option 1, label "b: convenzione dichiarata (Recommended)", description:
    "Il caso non si modella: DF3 legge la sua linea di selezione quando serve. Un contatore registra ogni
    volta che un programma accende PBON sulla CIA-B e fa scattare la riga di registro R-XD-PBON, e a quel
    punto si riprende (a), che resta progettata. Costo zero nel ciclo più caldo della macchina, dove
    Spooky Town ha 2.615 µs di margine e piccoli cambi l'hanno già spostato (R0559, R0563, R0565). Costo:
    è una convenzione, non l'hardware."
  Option 2, label "a: modellarlo (sorveglianza di PB6)", description:
    "Le scritture sui registri del timer diventano eventi del drive, e con PBON acceso la macchina
    controlla la linea ogni 5 cicli colore. Costo: zero senza DF3, o con PBON spento; un controllo in più
    ogni 5 cicli quando è acceso; più codice e più controlli; e un obbligo con R0561 (la CIA \"pigra\"):
    quella che arriva seconda deve rendere esatta la lettura."

HIS ANSWER, AS RECEIVED
  "b: convenzione dichiarata (Recommended)"

DEFECTS OF THE QUESTION, RECORDED (they do not change his answer; they are why it is re-presented)
  1. Scope too broad (review N2-5): "nessuno accende PBON ... Kickstart all'avvio non scrive mai quel
     registro" holds IN THOSE RUNS only: DF0 only (trackdisk's paths for an attached DF1-DF3 are not
     exercised), no input, the fields of docs/gate2/response_1.md's table; no static proof over the ROM.
  2. Consequences not stated (review B2-2; worded by the mechanical check's N3-3): option (b) did not
     say that DF3's motor latch on a timer-made select fall is late - latched at the next PRB/DDRB
     write, on MTRXD* as it is then, only if the select stored at the last event is high and the live
     select low then - or otherwise lost (a fall pending at a RESET; a fall following a timer-made rise),
     nor that a timer-made deselect during a write ends DF3's run at DF3's next word boundary.
  3. Unbalanced on R0561 (mechanical check C3-3): option (b) was given "nessun legame con R0561" and
     option (a) the R0561 obligation as its own cost. Under (b) too, DF3's live select read is one of
     the two new per-run callers whose exact-copy cost the release landing second must measure, and
     PB4-PB6 are owed to R0561's version of the pins read under either option (ADR-0091, the ADR-0022
     row; spec 5.2). The fair statement: (b) a smaller obligation with R0561, (a) an obligation more.
  All three are put to him for confirmation, in the full neutral form, on the ratification sheet
  docs/gate2/ratifica.md.

APPLIED (2026-11-24): ADR-0091 D4.6 (decided (b); its consequences declared at revision 3; option (a)
under Alternatives, designed and rejected for now, reopened by R-XD-PBON); spec 5.5 (5.5b decided, the
end_run at a DF3 boundary with SEL3* high; 5.5a in Annex A); the Release Document; gate0_research.md
(section 14 and register row R-XD-PBON); EXTERNAL_DRIVES_MILESTONE_STATE.md.

## The ratification, 2026-11-24 (his answers, as received)

The two questions of `ratifica.md` were put to him as AskUserQuestion selections, with the sheet's context in Italian above them. He answered:

- **Domanda 1.** "Ratifichi l'ADR-0091 (drive esterni DF1-DF3 come profili di macchina, revisione 3.1)?"
  - His answer: **"a: sì, ratifico (Recommended)"**.
- **Domanda 2.** "Come trattiamo il timer che muove da solo la linea di DF3 (PBON)?"
  - His answer: **"b: confermo la convenzione (Recommended)"**.
  - The option's text: "Con le conseguenze (1) e (2) e il contatore come allarme. Nessun costo nel ciclo più caldo, dove Spooky Town ha 2.615 µs di margine; una lettura delle linee ogni 112 cicli colore mentre DF3 gira; un obbligo più piccolo con R0561. Costo: è una convenzione, non l'hardware."
  - Consequences (1) and (2) were stated in full above the question, as `ratifica.md` gives them, with the evidence scoped to the four runs (DF0 only, no input).

ADR-0091 revision 3.1 (text at `2c0a9073`) and the spec revision 3.1 are therefore **RATIFIED 2026-11-24**. D-PBON (b) is confirmed with its stated consequences.
