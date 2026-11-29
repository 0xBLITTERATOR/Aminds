# R0573 Gate 0: his answers (2026-11-26)

The questions went to him as corrected by the question check (`question_check_gate0.txt`, C1-C8). One further correction was made by the coordinator in D2 (a): the deferral also changes A3.11's sentence on who reads the pair. Each question and its options are recorded below exactly as they were put.

## D1

The question: "R0573 (P4, la tastiera USB): P5 (mouse e joystick) entra in R0573? Nella S2b mouse 802 rapporti, tastiera 138; il joystick ha due identità (0079:181C dedotta, poi 0738:2217), questione ancora aperta. Il piano del Roadmap ha tre sedute con P5 unito a P4."

- "a: solo tastiera (Recommended)": "Mouse e joystick restano P5, release a parte. La tastiera è pronta e non aspetta il joystick. Prezzo: le sedute del piano passano da tre a quattro."
- "b: tutti e tre insieme": "Tastiera, mouse e joystick in R0573. Le sedute restano tre, ma la release è più grande e la questione del joystick può fermare la tastiera."
- "c: tastiera e mouse": "Il joystick resta P5. Sedute comunque quattro (il joystick ne vuole una sua); P4 si allarga con il lavoro del mouse (stato ogni secondo, un campione almeno ogni 8 ms)."

His answer: **"a: solo tastiera (Recommended)"**.

## D2

The question: "R0573: l'immagine USB porta anche i drive esterni DF1-DF3? R0572 (non ancora congelata) rifiuta USB e drive insieme finché non è pianificata un'immagine con entrambi, e il testo ratificato (ADR-0086 A3.11, conseguenza della tua R3 a) dice che chi arriva per secondo, cioè R0573, legge la regola L su un'immagine con entrambi. Dopo il freeze di R0572 l'immagine di serie ha i drive; con USB acceso i drive sono spenti."

- "a: rinvio a P6 (Recommended)": "L'immagine di R0573 è la configurazione di serie senza DF1-DF3; la coppia USB+drive la pianifica e la legge P6 (il cambio dell'impostazione predefinita), che deve farlo comunque o l'immagine di serie perderebbe i drive. Una variabile per volta nella lettura della tastiera. Cambia la frase di A3.11 su chi legge la coppia (P6 invece di R0573): serve il tuo sì a questo rinvio."
- "b: subito in R0573": "R0573 toglie il rifiuto di R0572 e legge regola L e Oracolo con USB e drive insieme, come dice A3.11. Serve un emendamento (ADR-0086 A4) e un'immagine in più da leggere nella seduta."

His answer: **"a: rinvio a P6 (Recommended)"**.

## What follows

- **R0573 is the keyboard alone.** P5 stays a separate release (mouse and joystick), and the Roadmap §9B sitting plan goes from three sittings to four.
- **R0573's USB image is the shipped configuration without DF1-DF3.** The reading of rule L on an image carrying both moves from R0573 to P6. ADR-0086 A4 (R0573's amendment) restates A3.11's sentence accordingly, with his D2 a quoted as its authority.
- **Next:** Gate 1, the specification. Its Gates 1-2 run in parallel with R0572. Its Gate 3 is cut from main after R0572's freeze-merge.
