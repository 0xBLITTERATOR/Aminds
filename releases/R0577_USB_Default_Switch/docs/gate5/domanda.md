# R0577, Gate 5: the freeze question (draft, before the check)

## Facts (to recheck)
F1. S3: boot 2 PASS by the reader (Oracle PASS over 15,962 fields, EXIT 0); boot 1 PASS under his "b: valgono i due log insieme", written by hand (docs/gate4/gate4_record.md, boot1_combined.md); HP2 confirmed by hand; the reader's own line reads "S3 VERDICT INVALID" on either pairing because each boot 1 log carries a declared skip.
F2. The full verify ran on a clean clone of 7d3ead24: VERIFY_EXIT=0, 36,201 [PASS] (docs/gate3_record.txt:117-119). Since 7d3ead24, `git diff --stat 7d3ead24..HEAD -- src include tools firmware CMakeLists.txt` is empty: only the reader, its tests, the spec's notes and documents changed. The reader's self-test: 293 of 293 injections. R0576's freeze did not re-run the verify in the same situation (R0576 gate5_freeze.txt section 4).
F3. main has moved since the branch's base 68bfb0a5 only by documents (CLAUDE.md, NEXT_BENCH_SITTING.md).
F4. At the freeze the shipped image becomes kernel8-r0577-shipped.img = the sitting's F image byte for byte (kernel8-r0577-f.img, sha256 9fb6c822…e8bf): the Pi's own USB for keyboard, mouse and joystick, with the drives DF1-DF3. The rollback is kernel8-r0575-shipped (input from the RP2040), then kernel8-r0572-shipped. The RP2040 path stays (R-USB-RP2040-OUT held by his words "no lascerei sempre l'imput RP2040 sino a quando possibile").
F5. P6 is the milestone's last phase; open for his decision at the milestone's closure: R-USB-PAD-REAL, R-USB-PAD-IDENT; R-USB-TWOPLAYER is its own release later.

## Italian text
**R0577 (P6: l'immagine di serie passa all'USB del Pi): la seduta S3 è PASS.**
- **Avvio 2:** il confronto con il PC dà 15.962 quadri uguali, compreso ogni tasto, movimento del mouse e del joystick.
- **Avvio 1:** PASS con la tua regola, letto dai due log insieme. Il lettore da solo scrive "non vale", perché ogni log ha un passo saltato: il PASS è scritto a mano nel verbale, con quello che resta non provato.
- **La verifica completa sul PC** è passata (36.201 controlli) e da allora il codice non è cambiato: sono cambiati solo il lettore e i documenti. Per questo non la ripeto, come al congelamento di R0576.
- **Che cosa cambia.** L'immagine di serie diventa `kernel8-r0577-shipped.img`, identica byte per byte a quella che hai provato: tastiera, mouse e joystick sulle prese USB del Pi, più i drive esterni. Il Pico non serve più all'immagine di serie, ma resta come rientro: `kernel8-r0575-shipped` lo usa ancora, e il percorso RP2040 resta finché è possibile, come hai chiesto.

## The question
"R0577: congelo e unisco a main? L'immagine di serie passa all'USB del Pi."
- "a: congela e unisci (Recommended)": "Unisco R0577 a main e controllo che l'immagine ricostruita dall'albero unito sia identica a quella che hai provato. Poi consegno la cartella kernel8-r0577-shipped; i rientri sono kernel8-r0575-shipped (con il Pico) e poi kernel8-r0572-shipped. Tolgo le cartelle della seduta. Dopo: la chiusura della milestone USB, con le tue decisioni su R-USB-PAD-REAL e R-USB-PAD-IDENT."
- "b: congela ma tieni l'immagine di serie com'è": "Unisco il codice, ma l'immagine di serie resta kernel8-r0575-shipped (con il Pico) finché non dici tu."
- "c: aspetta": "Non faccio niente. Dimmi cosa vuoi vedere prima."
