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
(`releases/R0564_Disk_Menu/docs/gate5_freeze.md:35`). The same run's windows with the menu OPEN read -1,173 us (t = 35) and -1,756 us (t = 40): 3,244 us from the -5,000 us bound at the open worst. The newest reading on the shipped image is R0572's boot 1 (`logs/r0572_c1_f_spooky.log`, read with R0558's `rule_l_reader.py`):
75 windows; the menu open from field 1887 to 2789 (t about 38-56 s by the status lines; `docs/gate4_record.txt:67-68` of R0572); the windows containing open time read t = 40 -1,073 us, t = 45 825 us, t = 50 4,569 us, t = 55 3,236 us, t = 60 60 us: **the worst with the menu open is -1,073 us, 3,927 us from the bound**.
The run's worst, -2,375 us at t = 110, is a window with the menu CLOSED; 2,625 us from the bound is only the most conservative reference. (The first version of this note, written after Gate 2 attempt 1, gave -2,375 us as an open-menu reading: see the marker below.)
- **The right figures:** the computed increase is +21..23 us a field for the copy (136 covered lines instead of 128); a field that also renders the whole panel at the x2 bound adds at most about 46 us. Of the smallest open-menu margin read (3,244 us): 0.7 % and 1.4 %; of 3,927 us: 0.6 % and 1.2 %; of the most conservative reference (2,625 us): 0.9 % and 1.8 %. The text he answered gave "about 1 % of 1,894 us" (1.2 %) of a margin that was a closed window's.
- **Direction of the error:** the margin he was shown was SMALLER than any open-menu margin, so the share of it that the cost takes was OVERSTATED: the cost looked larger than it is. An overstated cost makes the extra boot look more justified; the error could therefore have pushed him toward "due avvii" for a reason that does not hold.
- **Does the correct figure change the case for two boots?** It removes the weight the cost share gave it: the true share is below 1.5 % even for the worst field, and nobody would add a boot for that alone. The case for two boots stands on three other things that were not in the question's text: a window reading cannot resolve a 23 us increment, so boot 2 tests the BOUND, not the increment;
  boot 2 covers the data shift of the .bss (+10,176 B in the EXT shape; spec 8.2), which the structure check cannot see and which A2.4's argument does not clear; and it shows the frame over a game, the other backdrop. And one thing the single-boot option carried: if `check_cck_structure.sh --verify` reads DIFFERS at Gate 3 the Spooky Town boot is mandatory anyway (ADR-0085 A3, D-A3.8 item 4; R0572's own reading was DIFFERS).
  So the single boot is defensible on the right figures; the choice is his and is put back to him on the ratification sheet. The coordinating session tells him.

(2026-11-29, Gate 2 attempt 2: the previous version of this note repeated the error in a new place. It gave R0572's boot 1 as "the menu opened once at t = 30-50 ... worst -2,375 us", i.e. as an open-menu reading: -2,375 us is t = 110, a window with the menu CLOSED; the menu was open from field 1887 to 2789, t about 38-56, and the worst window with the menu open is -1,073 us at t = 40. It also had the direction of the first error backwards in one sentence ("conservative: could not have pushed him toward two boots"). Both corrected above; the Domanda 2 text he answered said the same wrong thing as the first version. Fixed, not worked around.)
