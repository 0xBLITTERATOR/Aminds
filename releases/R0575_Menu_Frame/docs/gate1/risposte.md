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
