# R0583: Francesco's ratification answers (2026-12-08), word for word

The questions as put are in `domanda_breve.txt`, built from the page `domanda_ratifica_draft.txt` revision 4 and checked by `question_check_ratifica.txt`. Form names: FORM A = intrinsics, FORM B = hand assembly (.S), FORM C = the flag lifted for whole units.

| Header | Question as asked | Answer |
|---|---|---|
| Forma | "R0583, la forma del codice NEON. Raccomando l'assembly scritto a mano: tiene intatto il tuo divieto al compilatore (R0533: -mgeneral-regs-only resta fino a SIMD Paths); il NEON entra solo nei due file assembly, scritti a mano e letti dal controllo. Il prezzo: ogni correzione futura degli sprite o del filtro va scritta due volte, la seconda in assembly. Il margine è stretto: la scelta è tua." | "a: assembly, forma B (Recommended)" |
| Controllo | "R0583: come controlla l'immagine dove sta il NEON?" | "a: elenco chiuso (Recommended)" |
| Avvio | "R0583, l'avvio sulla scheda. La regola L non legge il guadagno: all'ultima lettura (R0558, 15 novembre) era il core 0 in ritardo e gli sprite girano sul core 1. Un avvio che passa dice solo che nessuna finestra supera -5000 µs; non dice che il codice è più veloce né che non è più lento." | "a: un avvio, guadagno non misurato (Recommended)" |
| PC | "R0583: sul PC (aarch64) ogni confronto con la macchina di riferimento e ogni verifica esegue il NEON, come la scheda? Con l'assembly sono le istruzioni stesse della scheda." | "a: sì, NEON di default (Recommended)" |
| Ratifica | "R0583: ratifichi l'ADR-0094 (revisione 4), la specifica e i cambi alle tue decisioni scritti sopra? Con l'assembly sono quattro (il punto 1, R0533, non cambia): il controllo dell'immagine, la seconda versione a corsie del filtro e del mix, i primi file assembly in src/machine, l'elenco del core 1 con il pezzo degli sprite. Poi il Gate 3 su Opus, l'immagine e un avvio." | "a: ratifico (Recommended)" |

The option texts as put are in `domanda_breve.txt` / the session; the letter and the form name agree ("a: assembly, forma B"), so no ask-back (0094.Q, M-g).

## What follows
- ADR-0094 revision 4 is RATIFIED 2026-12-08 with FORM B: the text is finalised by 0094.Q (the form-A/C-only paragraphs cut, point (1) of CHANGES dropped: R0533 Q3 unchanged) and placed as docs/adr/0094-neon-kernels.md at Gate 3, with the 29 Amends rows (row 29: ADR-0081 D4's fixed list gains am_den_spr_step_neon).
- Specification specs/neon_paths.md revision 4 is the approved specification (form B, Q3 a, Q4 a, Q5 a).
- Q3 a: the committed allow-list by address, per mnemonic and operand shape, with the no-call pass.
- Q4 a: NEON is the host default on aarch64; every Oracle and verify runs the lane form.
- Q5 a: one F boot (rule L on Spooky as a no-regression check); the gain stays unmeasured.
- Gate 3 on Opus (gate-new-mechanism-implementation).
