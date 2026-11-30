# R0575 Gate 2: his ratification (recorded verbatim)

Put to him on 2026-11-29 by the coordinating session (Opus 5.5) in the question dialog, after two blind Gate 2 reviews (attempt 1 and the narrow
attempt 2, both PASS WITH CONDITIONS, every finding applied: response_1.md, response_2.md; texts at revision 3, commit a4877df7). Before putting it
the coordinating session re-read the corrected open-menu figure in logs/r0572_c1_f_spooky.log (menu opened at field 1887, closed at 2789; the
t=40 window lead_min_us=-1073; the t=110 window -2375 with the menu closed): it holds. The message before the dialog summarised ratifica.txt
(the design, no option and its consequence on D7 a, the figure's correction and the three reasons for boot 2, the DIFFERS rule).

The question, as shown: "R0575: ratifichi l'emendamento A5 dell'ADR-0086 (bordo bianco di 2 pixel e margine di 6 pixel intorno al menu F12, testo 78 colonne, nessuna opzione) e la specifica, revisione 3? I nomi di 77-78 caratteri diventano tagliati; con i drive esterni spenti l'immagine non è più quella di R0569 byte per byte; rientro kernel8-r0572-shipped.img. La cifra del margine che ti avevo mostrato era a menu chiuso: con il menu aperto il margine è 3,2-3,9 ms e la cornice ne usa lo 0,7% (1,4% nel quadro peggiore)."

Options, as shown:
- "a: ratifico, due avvii (Recommended)" — "Seduta di due avvii con una sola immagine: Workbench (guardi bordo e margine) e Spooky Town con il menu aperto (misura la regola L, copre lo spostamento dei dati in memoria, bordo sopra un gioco)."
- "b: ratifico, un solo avvio" — "Come a, ma solo l'avvio su Workbench; la regola L con il menu aperto resta calcolata. Se al Gate 3 il controllo di struttura dà DIFFERS, l'avvio su Spooky Town torna obbligatorio."
- "c: non ratifico, cambia qualcosa" — "Dimmi cosa: per esempio l'opzione AMINDS_MENU_FRAME (la bozza torna al Gate 1), un altro margine o un altro colore."

His answer: **"a: ratifico, due avvii (Recommended)"**.

**RATIFIED by Francesco 2026-11-29:** ADR-0086 Amendment A5 (docs/adr_0086_a5_draft.txt at a4877df7) and the specification specs/menu_frame.txt
revision 3; the sitting plan's two boots (Workbench 1.3, Spooky Town with the menu open).

Next: the placement of A5 into docs/adr/0086-*.md, which needs R0573's A4 on this branch (R0573 is being frozen and merged into main now; merge
main into r0575-gate0 after it lands, CONCURRENT_RELEASE_PROTOCOL.md rule 4), then Gate 3 on the host.
