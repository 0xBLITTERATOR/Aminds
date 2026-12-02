# R0577, Gate 5: his answers (2026-12-02)

The questions went out after the check (`question_check.txt`, C1-C7 applied: C2 (i), the two register decisions asked with the freeze as the spec says, D5 a and AT-9; C4 per DS-6.2, the sitting's folders kept; C5 option b rewritten). The Italian summary put above them named: boot 2 on a research image, not the shipped one; boot 1 PASS under his rule with what stays unproven (the DF1 swap followed by XENON, the pad unplug and the final wait not in one boot; q9 from the first boot only); the verify passed (36,201) and the code unchanged since, only the reader (293 injections) and documents; the shipped image becomes kernel8-r0577-shipped.img, the bytes of boot 1's image; the rollback kernel8-r0575-shipped with the Pico, the RP2040 path kept as he asked; the two pad risks in plain words.

## Question 1, as put
"R0577: congelo e unisco a main? L'immagine di serie passa all'USB del Pi (kernel8-r0577-shipped, identica a quella dell'avvio 1); per tornare indietro c'è kernel8-r0575-shipped, con il Pico."
- "a: congela e unisci (Recommended)": "Unisco R0577 a main e consegno la cartella kernel8-r0577-shipped. Per tornare indietro: prima kernel8-r0575-shipped (con il Pico), poi kernel8-r0572-shipped. Le cartelle della seduta (kernel8-r0577-f e -h) restano sul disco, come dice la specifica. Aggiorno il file di stato e CLAUDE.md."
- "b: unisci, immagine com'è": "Unisco il codice ma non consegno kernel8-r0577-shipped: l'immagine di serie resta kernel8-r0575-shipped, con il Pico. Attenzione: dopo l'unione il progetto costruito normalmente produce l'immagine USB, e quella con il Pico si ottiene solo con un'opzione. È uno scarto dalla specifica, che registro, finché non dici di cambiare."
- "c: aspetta": "Non faccio niente. Dimmi cosa vuoi vedere prima."
His answer: **"a: congela e unisci (Recommended)"**.

## Question 2, as put (R-USB-PAD-REAL)
"Joystick di altre marche: la prova sul PC basta per chiudere la milestone USB? (Sulla scheda è stato provato solo il Competition Pro.)"
- "a: basta, resta annotato (Recommended)": "La milestone si chiude con la prova sul PC. Il punto resta nel registro come rischio aperto: si chiude la prima volta che colleghi un altro joystick e il log ne mostra il descrittore."
- "b: basta, lo chiudo": "La prova sul PC basta e il punto si chiude adesso."
- "c: prima provo un altro joystick": "La milestone resta aperta finché non provi un joystick di un'altra marca in una seduta breve."
His answer: **"a: basta, resta annotato (Recommended)"**.

## Question 3, as put (R-USB-PAD-IDENT)
"Il rischio che un joystick sconosciuto cambi identità quando gli si chiede il descrittore (è successo con il Competition Pro, mai visto su altri joystick): come lo teniamo?"
- "a: resta annotato (Recommended)": "Resta nel registro come rischio aperto. Se un joystick lo fa, il Pi lo ritrova senza descrittore, lo segna come non supportato e lo scrive nel log. Si riapre quando un joystick lo fa davvero."
- "b: lo chiudo": "Accetto il rischio e il punto si chiude adesso."
His answer: **"a: resta annotato (Recommended)"**.

## Recorded deviation
The summary told him the verify would not be repeated, as at R0576. The spec's 16.4 makes the clean-clone verify Gate 5's as well as Gate 3's; the check did not flag it. Gate 5 therefore runs it on the merged tree (more than he was told, not less); a failure stops the freeze and goes back to him.
