# R0576 (Native USB Input, R-USB-OTHERPAD) - Gate 2: le risposte di Francesco

Dated 2026-11-30. Asked by the coordinating session (Opus 5.5) with the questions of `docs/gate2/domande.md` as it stands at commit c8c25191 (after the third fresh question check),
as shown in the question dialog: the dialog showed SHORTENED option lines; the FULL texts of each option, with its costs, are in `domande.md` at c8c25191 (the file is not changed by this record).
His answers, verbatim:

Domanda 7 (several joystick collections in one USB interface): "b: guido solo il primo joystick dell'adattatore, gli altri sono contati e annotati (R-USB-PAD-MULTICOLL) (Recommended)"
Domanda 8 (a report longer than one USB packet): "a: lo rifiuto in modo visibile e lo annoto (R-USB-PAD-MULTIPKT) (Recommended)"
Domanda 9 (a cross of four D-pad usages or buttons): "a: croce vuol dire hat o due assi; gli altri pad sono rifiutati e annotati (R-USB-PAD-DPAD) (Recommended)"
Domanda 10 (three Pi-only safety limits: toorid, long, poolfull): "a: accetto questi limiti, annotati (R-USB-PAD-LONG e gli altri) (Recommended)"

Consequences (the session's reading; his words are the four lines above):
- 7 b: ONE removal from the texts, listed as OP-21.3 [Q7 b] lists it (specification revision 5, `docs/gate2/removal_7b.md`): the chain of slots, the routing of reports by Report ID across collections,
  the per-joystick records, the two classes of refusal, the per-interface work budget and their tests and mutants; the FIRST joystick collection is driven, the others are counted in the record's `extra`
  field and registered R-USB-PAD-MULTICOLL. This narrows his D3 a ("anche piu' di uno") for several joysticks in ONE interface only, as the question said.
- 8 a, 9 a, 10 a: the texts as written (MULTIPKT refused visibly, R-USB-PAD-MULTIPKT; the cross is a hat or two axes, the others STRUCT, R-USB-PAD-DPAD; the limits toorid, long and poolfull accepted,
  R-USB-PAD-LONG and the rows R-USB-PAD-TOORID and R-USB-PAD-POOLFULL). No text changes for 8, 9 and 10 beyond their registers.
- His D1 b, D2 a, D3 a, D4 a, D5 a and D6 a stay as given, with the one narrowing of 7 b.

Next: the removal applied and shown (revision 5), the register rows, and the ratification sheet (`docs/gate2/ratifica.txt`); his ratification of the specification and the two amendments is a separate, later answer.

Ratification (2026-11-30). Question as put: "R0576: ratifichi la specifica (revisione 5) e gli emendamenti ADR-0090 A5 e ADR-0093 A2? Il disegno è quello delle tue risposte D1-D10,
dopo quattro revisioni cieche senza blocchi. Foglio completo: releases/R0576_USB_Other_Pads/docs/gate2/ratifica.txt." (the sheet at 9084a068).
His answer, verbatim: "a: ratifico (Recommended)"
R0576 is RATIFIED: spec revision 5 (5a), ADR-0090 A5 and ADR-0093 A2 drafts revision 5. Open by design: the receiver's two interfaces and HP1, read from the S3b log
(a "driven" prediction returns the release to him before Gate 3; a vid 0x0738 record blocks it). Gate 3 starts only after R0574 is frozen and merged to main.
