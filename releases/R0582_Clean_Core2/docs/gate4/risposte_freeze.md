# R0582 + R0581: Francesco's answers to the freeze question (2026-12-07), word for word

The question as put is `domanda_freeze.md` (draft `domanda_freeze_draft.txt`, fresh check `question_check_freeze.txt`).

| Question as asked | Answer |
|---|---|
| "R0582, secondo avvio PASSA: a t=10 +78 µs e 0 campi in ritardo; R0581 da sola aveva fatto -9700 µs con 69 (S2) e -24110 con 76 (S1). Tutte le 73 finestre fino a t=365 sopra -5000 µs. È l'immagine combinata (quadro alto di R0581 + pulizia sul core 2). Vale come prova della regola L di R0581?" | "a: sì, vale per R0581 (Recommended)" |
| "Se alla domanda sulla regola L rispondi sì: come congelo R0581 e R0582? Il ramo di R0582 contiene già quello di R0581. L'immagine di serie diventa kernel8-r0582-shipped (784 x 572, 5 buffers, config.txt con max_framebuffer_height=1500); rientro kernel8-r0580-shipped. Nessuna correzione della macchina di riferimento." | "b: tutte e due in un passo" |
| "Un rilievo del Gate 3 (F-7) sul lettore di R0582: se la scheda si blocca, il verdetto in testa è NON VALIDO e lo STOP è stampato sotto, in 'VALE ANCHE'. Niente è nascosto. Nei due log di oggi non c'è nessun blocco. Lascio così?" | "a: lascia così (Recommended)" |

The options as put:
- Q1 a: "R0581 chiude la sua regola L su questa immagine, come diceva l'opzione 'aspetta R0582' che hai scelto: t=10 sul quadro alto si prova all'avvio di R0582."
- Q2 b: "Un'unione sola e una verifica sola (circa 2 ore risparmiate). Ma esce dalla lettera della regola 4 (una release alla volta)." (Not chosen, a: "L'ordine per numero della regola 4: unisco R0581, verifica, congelo; poi R0582, verifica, congelo. L'immagine di serie cambia solo con R0582: R0581 da sola non va mai di serie. Due verifiche, circa 2 ore ciascuna.")
- Q3 a: "È come dice la specifica che hai ratificato; lo STOP resta stampato."

## What follows
- R0581's rule L is read on the combined image (S1 second capture of R0582, PASS, windows to t=365 held). R0581 is no longer PARKED: it freezes.
- R0581 and R0582 freeze in ONE step: one merge of r0582-gate0 (which contains r0581-gate0) into main, one clean-clone verify, one freeze record for both. This is his recorded departure from the letter of CONCURRENT_RELEASE_PROTOCOL.md rule 4, by his choice; it is not a precedent for other releases unless he says so.
- The shipped image becomes kernel8-r0582-shipped; rollback kernel8-r0580-shipped. No Frozen Reference correction (no change under src/machine or the Reference).
- F-7: the reader's ranking stays as ratified.
