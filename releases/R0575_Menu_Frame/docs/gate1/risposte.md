# R0575 Gate 1: his answers (recorded verbatim)

Put to him on 2026-11-29 by the coordinating session (Opus 5.5) in the question dialog, a shortened form of `domande.md`, recorded here as shown.
(The same two questions were first put earlier the same day; that dialog came back with his report of R0573's sitting typed in both answer
fields, "Avvio 1 si è bloccato subito aver riattacato la tastiera", which answered neither question; they were put again later, as below.)

**Domanda 1**, as shown: "R0575 (cornice del menu F12), Gate 1: serve un'opzione di compilazione per poter rifare il menu di oggi dai sorgenti? La cornice cambia solo le immagini con il menu F12; quelle senza menu devono restare identiche byte per byte (lo verifica il Gate 3)." Options:
- "a: no, rientro = r0572-shipped (Recommended)" — "Nessuna opzione nuova, come per R0569 (anche lì il menu cambiò aspetto senza opzione). Il ritorno indietro è il file kernel8-r0572-shipped.img. Costo: il menu di oggi si rifà solo ricompilando i sorgenti di prima di R0575, non con un interruttore."
- "b: sì, AMINDS_MENU_FRAME" — "Opzione spenta = menu di oggi byte per byte, come la tua D7 a per R0572. Costo: due forme del menu nel codice (80 o 78 colonne, geometria e disegno dietro l'opzione), un'immagine in più da confrontare, e la bozza da rivedere prima della revisione cieca."

His answer: **"a: no, rientro = r0572-shipped (Recommended)"**. No new build option; the draft stands as written (spec revision 1).

**Domanda 2**, as shown: "R0575 (cornice del menu F12): quanti avvii alla seduta sulla scheda? Il pannello diventa più alto di 16 pixel e copre 136 linee invece di 128: il costo calcolato è circa 21-23 microsecondi a quadro, circa l'1% del margine rimasto con il menu aperto (1.894 us). È un calcolo, non una misura." Options:
- "a: due, Workbench e Spooky (Recommended)" — "Avvio 1: guardi il menu con la cornice su Workbench (lo stesso blu del pannello, il caso che ti ha fatto chiedere il bordo). Avvio 2: Spooky Town con il menu aperto, per misurare la regola L e vedere il bordo sopra un gioco."
- "b: uno solo, Workbench" — "Solo l'avvio su Workbench; la regola L con il menu aperto resta calcolata e non misurata. Se al Gate 3 il controllo della struttura sul PC dà DIFFERS, l'avvio su Spooky Town torna obbligatorio comunque."

His answer: **"a: due, Workbench e Spooky (Recommended)"**. The sitting plan's two boots both run.

Next: Gate 2, the blind review of `docs/adr_0086_a5_draft.txt` and `specs/menu_frame.txt`.

## Dated note (2026-11-29): the figure in Domanda 2's text was wrong. Fixed, not worked around.

The Domanda 2 text above, as shown to him, said the cost is "circa l'1% del margine rimasto con il menu aperto (1.894 us)". **The figure and its label were wrong.** 1,894 us is 5,000 - 3,106 us, and -3,106 us (R0564's boot 4, t = 120) is a window with the menu CLOSED
(`releases/R0564_Disk_Menu/docs/gate5_freeze.md:35`): the same run's windows with the menu OPEN read -1,173 us (t = 35) and -1,756 us (t = 40), i.e. 3,244 us from the -5,000 us bound at the open worst. The newest reading on the shipped image is R0572's boot 1 (the menu opened once at t = 30-50,
75 windows): worst -2,375 us, throttled 0 (`releases/R0572_External_Drives_Menu/docs/gate5_freeze.txt:44`), 2,625 us from the bound. The blind Gate 2 attempt 1 found it (C-4); the session checked it against both files and agrees.
- **The right figures:** the computed increase is +21..23 us a field for the copy (136 covered lines instead of 128); a field that also renders the whole panel at the x2 bound adds at most about 46 us. Against the 2,625 us left on the shipped image that is about 0.9 % for the copy and 1.8 % for the worst field (against the open-menu 3,244 us: 0.7 % and 1.4 %), not "1 % of 1,894 us" (1.2 %).
- **Could the error have changed his choice?** It overstated the share of the margin the increase takes, so it was conservative: the right figure makes the cost smaller, and could only have made one boot look riskier than it is. He chose the cautious option, "a: due, Workbench e Spooky (Recommended)". With the right figure that option stays sound for two reasons
  that were not in the question's text: a window reading cannot resolve a 23 us increment, so boot 2 tests the BOUND, not the increment; and boot 2 also covers the data shift of +10,176 B in the .bss (spec 8.2), which the structure check cannot see and which A2.4's argument does not clear. The single-boot option would have been defensible on the right figure; his choice does not depend on the error.
  The coordinating session tells him; if he wants the single boot he says so and the sitting plan drops boot 2 (revision 3).
