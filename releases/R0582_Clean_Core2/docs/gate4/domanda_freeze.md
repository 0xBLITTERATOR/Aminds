# R0582 + R0581: the freeze question (final text, 2026-12-07)

The draft is `domanda_freeze_draft.txt`. The fresh check (Sonnet) is `question_check_freeze.txt`: 27 claims, 18 TRUE, 8 LOOSE, 0 FALSE, 1 NO SOURCE, plus omissions. Every figure was found exact. Corrections applied:
- "campi", not "quadri";
- the two quoted sentences are the text of options he chose, not words he typed;
- "circa 2,5 ore" changed to "circa 2 ore" (R0580's verify);
- "5 buffers";
- the one-merge option departs from the letter of protocol rule 4, and the text now says so;
- "prima R0582" removed: it contradicts the option text he chose ("R0582 non può congelarsi senza R0581") and needs a 256-row R0582 never built;
- "prima R0581" stated honestly: r0581-gate0 is already an ancestor of r0582-gate0, so it costs little and is rule 4's order;
- Q3 b's cost added;
- Q1 b's "would fail again" marked as a forecast;
- the clean faster than the model (132 µs against 0.4-1.8 ms) told, the favourable side;
- Gate 3 findings F-8, F-14, F-15 named, R0581's visual acceptance from its own S1 named, the cck base move and R0561 named;
- "in these two logs no halt" in place of "it did not happen here";
- Q2 conditional on Q1 a.

## Context put in the message
- Second boot PASS (both readers). t=10 +78 µs, 0 late fields (R0581 alone S2 -9700/69, S1 -24110/76; R0580 -1226/43). 73 windows to t=365 above -5000, worst t=110 -1920.
- The clean took at most 132 µs; the model said 0.4-1.8 ms. The specification returns an out-of-model value to him: it is on the favourable side and changes no decision.
- R0581's visual answers (State of the Art, the menu, the bottom lines) come from R0581's own S1; this sitting was Spooky Town only.
- The freeze also moves check_cck_structure.sh's base (R0561's rebase will read it) and adds the frozen view's 24th layer. The Gate 3 findings F-8 (a spec text naming the wrong checks), F-14 (a missing line in the reader's print) and F-15 (R0581's disk-order cases not carried over) are recorded and fixed in text before the freeze; F-18 (two scripts using rm -rf on a variable) is fixed. None changes the image.

## Q1 (header "R0581 regola L")
"R0582, secondo avvio PASSA: a t=10 +78 µs e 0 campi in ritardo; R0581 da sola aveva fatto -9700 µs con 69 (S2) e -24110 con 76 (S1). Tutte le 73 finestre fino a t=365 sopra -5000 µs. È l'immagine combinata (quadro alto di R0581 + pulizia sul core 2). Vale come prova della regola L di R0581?"
- "a: sì, vale per R0581 (Recommended)": "R0581 chiude la sua regola L su questa immagine, come diceva l'opzione 'aspetta R0582' che hai scelto: t=10 sul quadro alto si prova all'avvio di R0582."
- "b: no, serve un avvio di R0581 da sola": "Un'immagine e un avvio solo per R0581. Da sola ha già fallito t=10 due volte; è probabile (non certo) che fallisca ancora."

## Q2 (header "Ordine")
"Se alla domanda 1 rispondi sì: come congelo R0581 e R0582? Il ramo di R0582 contiene già quello di R0581. L'immagine di serie diventa kernel8-r0582-shipped (784 x 572, 5 buffers, config.txt con max_framebuffer_height=1500); rientro kernel8-r0580-shipped. Nessuna correzione della macchina di riferimento."
- "a: prima R0581, subito dopo R0582 (Recommended)": "L'ordine per numero della regola 4: unisco R0581, verifica, congelo; poi R0582, verifica, congelo. L'immagine di serie cambia solo con R0582: R0581 da sola non va mai di serie. Due verifiche, circa 2 ore ciascuna."
- "b: tutte e due in un passo": "Un'unione sola e una verifica sola (circa 2 ore risparmiate). Ma esce dalla lettera della regola 4 (una release alla volta)."

## Q3 (header "Lettore")
"Un rilievo del Gate 3 (F-7) sul lettore di R0582: se la scheda si blocca, il verdetto in testa è NON VALIDO e lo STOP è stampato sotto, in 'VALE ANCHE'. Niente è nascosto. Nei due log di oggi non c'è nessun blocco. Lascio così?"
- "a: lascia così (Recommended)": "È come dice la specifica che hai ratificato; lo STOP resta stampato."
- "b: metti lo STOP in testa": "Correggo i due lettori, i 106 casi simulati e i 49 mutanti, e rifaccio la verifica (circa 2 ore) prima della congelata."
