# R0575 Gate 0: his answers

## Opening, 2026-11-29 (recorded verbatim)

Context: R-XD-FRAME is the register row of EXTERNAL_DRIVES_MILESTONE_STATE.md (his words of 2026-11-27 during R0572's sitting: "vorrei però che il menu F12 avesse un piccolo margine interno ed un bordo per separarlo meglio dallo sfondo"; his answer then, "a: release a parte (Recommended)", `releases/R0572_External_Drives_Menu/docs/gate4/risposte_round2.md`).

Question put to him on 2026-11-29: "Cosa vuoi che faccia nel frattempo?" with the option "a: R-XD-FRAME (Recommended) — Confermi la quarta fase dei drive esterni (margine e bordo del menu F12) e io parto con il suo Gate 0: preparo sul PC le varianti da mostrarti. Non tocca R0573."

His answer: **"a: R-XD-FRAME (Recommended)"**.

This confirms the fourth phase of the External Drives milestone (the plan change the register row asked him to confirm).

## Gate 0 questions (docs/gate0/domande.md)

Put to him on 2026-11-29 by the coordinating session (Opus 5.5) in the question dialog, after he was pointed to `previews/overview_s1.png` and `previews/colours_V1_s1.png`. The dialog's text was a shortened form of `domande.md`; it is recorded here as shown, verbatim. Before putting them, the coordinating session viewed both images and checked the panel facts against `src/hal/rpi4/am_fb_rpi4.h:105-134` (640 x 256, 80 x 16, rows 128..383, the four Workbench 1.3 colours): no discrepancy.

**Domanda 1**, as shown: "R0575, la cornice del menu F12: quale variante? (anteprime in releases/R0575_Menu_Frame/docs/gate0/previews/overview_s1.png). Oggi il menu è 640x256 pixel, 80 colonne x 16 righe." Options:
- "a: bordo + margine, 78 col (Recommended)" — "Variante 1: bordo di 2 pixel e margine interno. Il pannello cresce in altezza (256 -> 272) e resta largo 640; il testo passa da 80 a 78 colonne. Un nome entra intero fino a 76 caratteri invece di 78 (il più lungo trovato sulla tua scheda è 71). Funziona con ogni larghezza dello schermo."
- "b: pannello più grande" — "Variante 2: il pannello diventa 656x272 e il testo resta identico (80 colonne). Ci sta solo con la larghezza piena di 672 pixel che la scheda usa oggi; con 640 bisognerebbe decidere un ripiego. Più codice nel disegno."
- "c: solo bordo sottile" — "Variante 3: bordo di 2 pixel sui pixel esterni, senza margine, nessuna colonna persa. Il bordo copre la cima delle lettere della riga delle schede, il bordo sinistro della prima lettera di alcune righe e le code di g, j, p, q, y. Non dà il margine che avevi chiesto."

His answer: **"a: bordo + margine, 78 col (Recommended)"** (variant V1).

**Domanda 2**, as shown: "R0575: di che colore il bordo del menu F12? (anteprime in releases/R0575_Menu_Frame/docs/gate0/previews/colours_V1_s1.png)" Options:
- "a: bianco (Recommended)" — "Lo stesso colore del testo, nessun colore nuovo. Si vede bene su Workbench blu e su nero, poco su uno sfondo molto chiaro."
- "b: arancione" — "Il colore della barra di selezione e della spia di scrittura. Si vede bene su blu e nero, ma può confondersi con selezione e scrittura."
- "c: blu scuro" — "Il colore delle linee di separazione, quasi nero. Si vede su sfondo chiaro, poco su Workbench, per niente su nero."

His answer: **"a: bianco (Recommended)"** (palette index 1, AM_FB_PANEL_FG; no new colour).

**Domanda 3**, as shown: "R0575: quanto margine interno tra il bordo e il testo del menu F12? (vale per le varianti con margine; anteprime in releases/R0575_Menu_Frame/docs/gate0/previews/margins_V1_s1.png)" Options:
- "a: 6 pixel (Recommended)" — "Bordo più margine fanno 8 pixel per lato, cioè una casella di testo: il testo passa da 80 a 78 colonne (nomi interi fino a 76 caratteri)."
- "b: 2 pixel" — "Margine minimo: 79 colonne, nomi interi fino a 77 caratteri."
- "c: 10 pixel" — "Margine più largo: 77 colonne, nomi interi fino a 75 caratteri."

His answer: **"a: 6 pixel (Recommended)"**.

**Together:** V1, a 2-pixel white border and a 6-pixel margin; the panel 640 x 272, text 78 x 16, names whole up to 76 characters (66 with "(in DFn)"). This is the design Gate 1 drafts as ADR-0086 A5.
