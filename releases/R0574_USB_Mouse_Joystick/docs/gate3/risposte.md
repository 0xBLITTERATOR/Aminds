# R0574 Gate 3: his answer to N-2 (2026-11-29)

The question as put to him (verbatim, as relayed by the coordinator): "R0574 (mouse e joystick), Gate 3 fermo al primo passo. Rileggendo R0573 congelata è emerso un conflitto con il testo ratificato di R0574: con la correzione di R0573 il core 0 non legge il filo finché non inizializza la tastiera (almeno ~2 s all'avvio: stampe, elenco della scheda, caricamento del dischetto). In quella finestra il mouse scrive un campione ogni 8 ms e riempie l'anello da 512 byte in ~0,8 s; il frame "joystick collegato" (arriva a ~1,3 s) verrebbe scartato e il joystick resterebbe muto fino a un ricollegamento. Correggerlo cambia il testo ratificato (MJ-8.5 e ADR-0093 A1). Come procedo?"

Options as put:
- "a: riserva 10 byte (Recommended)": "Campione e ripetizione del mouse partono solo se restano 15 byte liberi (oggi 5): 10 byte restano sempre per i frame di collegamento di tastiera e joystick. Poche righe, nessuna nuova comunicazione tra i core. Scrivo la nota, la ratifichi con una riga e riprendo il Gate 3."
- "b: il core 0 dice "pronto"": "Il core 3 non manda niente finché il core 0 non scrive "pronto" in una parola nuova della cella condivisa. Più pulito come principio, ma più testo da ratificare e una scrittura nuova tra i core (più test e una revisione)."
- "c: lascio il testo com'è": "Nessuna modifica: se il frame si perde il lettore lo mostra (FAIL) e un avvio fallito costa una seduta in più. Sconsigliato: è probabile che accada."

His answer: **"a: riserva 10 byte (Recommended)"**.

What follows: the note N-3 (specs/usb_mouse_joystick.md section 21; docs/gate3/n3_reserve_note.txt) drafts the exact wording; it is his to ratify with one line BEFORE any code. His word "10 byte restano sempre" is read in the note against the code: the reserve holds against the floor and the repeat only (the note's section 3 states every other consumer).
