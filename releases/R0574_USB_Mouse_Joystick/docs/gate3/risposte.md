# R0574 Gate 3: his answer to N-2 (2026-11-29)

The question as put to him (verbatim, as relayed by the coordinator): "R0574 (mouse e joystick), Gate 3 fermo al primo passo. Rileggendo R0573 congelata è emerso un conflitto con il testo ratificato di R0574: con la correzione di R0573 il core 0 non legge il filo finché non inizializza la tastiera (almeno ~2 s all'avvio: stampe, elenco della scheda, caricamento del dischetto). In quella finestra il mouse scrive un campione ogni 8 ms e riempie l'anello da 512 byte in ~0,8 s; il frame "joystick collegato" (arriva a ~1,3 s) verrebbe scartato e il joystick resterebbe muto fino a un ricollegamento. Correggerlo cambia il testo ratificato (MJ-8.5 e ADR-0093 A1). Come procedo?"

Options as put:
- "a: riserva 10 byte (Recommended)": "Campione e ripetizione del mouse partono solo se restano 15 byte liberi (oggi 5): 10 byte restano sempre per i frame di collegamento di tastiera e joystick. Poche righe, nessuna nuova comunicazione tra i core. Scrivo la nota, la ratifichi con una riga e riprendo il Gate 3."
- "b: il core 0 dice "pronto"": "Il core 3 non manda niente finché il core 0 non scrive "pronto" in una parola nuova della cella condivisa. Più pulito come principio, ma più testo da ratificare e una scrittura nuova tra i core (più test e una revisione)."
- "c: lascio il testo com'è": "Nessuna modifica: se il frame si perde il lettore lo mostra (FAIL) e un avvio fallito costa una seduta in più. Sconsigliato: è probabile che accada."

His answer: **"a: riserva 10 byte (Recommended)"**.

What follows: the note N-3 (specs/usb_mouse_joystick.md section 21; docs/gate3/n3_reserve_note.txt) drafts the exact wording; it is his to ratify with one line BEFORE any code. His word "10 byte restano sempre" is read in the note against the code: the reserve holds against the floor and the repeat only (the note's section 3 states every other consumer).

# R0574 Gate 3: his answer to N-3 (2026-11-29)

The question as put (verbatim, as relayed by the coordinator): "R0574, nota N-3 (riserva di 10 byte): ratifichi il testo come scritto? Campione e ripetizione del mouse partono solo con 15 byte liberi; prima che il core 0 inizi a leggere, l'anello si ferma a 12 byte liberi: posto per esattamente DUE frame di collegamento (tastiera e joystick), che entrano qualunque sia il loro momento. NON coperto: un terzo frame di collegamento o scollegamento (un ricollegamento o un guasto nei primi ~2 s), un movimento del joystick o un tasto premuto in quella finestra. Se la riserva si esaurisce il frame cade, il lettore dà FAIL e il joystick resterebbe muto fino a un ricollegamento. Si aggiunge un test che lo prova sul PC."

Options as put: "a: ratifico (Recommended)": "La nota diventa testo ratificato e il Gate 3 di R0574 riprende: prima i test (compreso quello con il core 0 che non legge dall'arrivo del mouse fino ai collegamenti), poi il codice."; "b: ratifico, ma cambio qualcosa": "Dimmi cosa, per esempio una riserva più grande (15 o 20 byte) o la parola "pronto" del core 0: correggo la nota e te la ripresento prima del codice."

His answer: **"a: ratifico (Recommended)"**. N-3 is RATIFIED 2026-11-29 (spec section 21; docs/gate3/n3_reserve_note.txt). Gate 3 resumes at step 2.

# R0574 Gate 3: his answer to N-4 (2026-11-30)

The question as put (verbatim, as relayed by the coordinator): "R-USB-EPRESET-IDX: quando una porta USB 2 o 3 di un dispositivo si blocca, il Pi ripristina la porta 0 o 1 (di solito la tastiera) e lascia bloccata quella vera. La prova sul PC lo conferma; il tuo ricevitore usa la porta 2, mentre l'immagine di serie non contiene questo codice. Dove lo correggo?"

His answer: **"a: dentro R0574, ora (Recommended)"**, whose description as put was: "Nota datata N-4 di R0574: le righe nuove del mouse e del joystick ripetono lo stesso errore. Correggo le righe, aggiungo la prova che fallisce col difetto, rifaccio il verify e ricostruisco le due immagini S3b, circa 3 ore, finito prima che tu torni. Le immagini S3b cambiano: ti do i nuovi sha256, la seduta resta uguale."

What follows: the note N-4 (specs/usb_mouse_joystick.md section 21; docs/gate3/n4_epreset_note.txt). The code is usbh_epreset_run in src/hal/rpi4/usb_enum.c only; the test T-EPRESET (tests/host/test_ptr_epreset.c) was written first and fails on 44bbf7c9 (docs/gate3/n4_base_fail.txt); the two S3b images are rebuilt (docs/gate3/images_build.txt); the sitting procedure does not change.

# R0574 Gate 3: his answer on what the sitting S3b proves (2026-11-30)

The question as put (verbatim, as relayed by the coordinator): "Che cosa prova la seduta S3b?"

His answer: **"a: R0574 prende main (Recommended)"**, whose description as put was: "Dopo il lavoro N-4 porto main (con R0575) dentro r0574-gate0, rifaccio il verify e ricostruisco le immagini S3b: la seduta prova gli stessi byte che verranno uniti. Costa altre 2-3 ore sul PC, nessun avvio in più."

What follows: once main holds R0575's merge, main is merged into r0574-gate0, T-ID and the structure checks are re-run on the merged head, then ONE full verify on a clean clone and the rebuild of the two S3b images (the images built at de9240ba for N-4 are then superseded). Not done yet at the time of writing.
