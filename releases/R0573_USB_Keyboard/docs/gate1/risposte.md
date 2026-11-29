# R0573 Gate 1: his answers (2026-11-26)

The questions went to him as corrected by the question check (`question_check_gate1.txt`). The coordinator made two further changes:
- D3 is shortened;
- D4 (a) says explicitly that the session may prepare a modified Workbench 1.3 copy for the card, never for the repository. This departs from the read-in-place rule for ADFs, so his yes is needed.

Each question and its options are recorded below exactly as they were put.

## D3

The question: "R0573, D3: l'Oracolo di scheda con la tastiera USB, in R0573 o in P6? L'accettazione (Roadmap 9B) lo chiede su Workbench 1.3 nella forma con l'hash, con testo digitato: è una riga di P6. L'immagine hash esclude il core \"flip\", ma l'host USB lo pretende (ADR-0090 D2.2) ed è rifiutato con l'hash: serve una configurazione nuova (hash + core 3 senza flip) e un emendamento di ADR-0090 D2.2."

- "a: rinvio a P6 (Recommended)": "Sul PC provo che gli eventi e i contatori sono gli stessi; sulla scheda l'Oracolo con la tastiera USB lo legge P6 sulla sua immagine hash. Prezzo: se quella configurazione non si costruisce o non passa, lo scopriamo all'ultima release, prima del cambio di serie."
- "b: subito in R0573": "Emendo ADR-0090 D2.2, disegno la configurazione hash + core 3 senza flip e la provo ora: un avvio in più nella seduta di R0573 e una release più grande."

His answer: **"a: rinvio a P6 (Recommended)"**.

## D4

The question: "R0573, D4: nell'immagine di R0573 non c'è il mouse (è P5, e il Pico non si legge). Il testo digitato e il Caps Lock si vedono solo in una Shell, ma il Workbench 1.3 di serie non lascia una Shell aperta. In R0470 si usò una copia modificata con la CLI aperta. Come proviamo il testo?"

- "a: dischetto con la Shell (Recommended)": "Uno tuo che parte su una Shell, se ce l'hai; altrimenti preparo io una copia di Workbench 1.3 con la CLI aperta come in R0470 (solo per la scheda, mai nel repository). In seduta: lo scegli dal menu F12, Ctrl-Amiga-Amiga, digiti nella Shell, Caps Lock due volte."
- "b: niente Shell": "Provo solo il menu F12 con Invio, Ctrl-Amiga-Amiga e la spia del Caps Lock. Il testo digitato e l'accordo del Caps Lock con l'Amiga restano a P5/P6, dove costeranno di più."

His answer: **"a: dischetto con la Shell (Recommended)"**.

## What follows

- **D3 a.** No board-hash boot in R0573. The equivalence is shown on the PC. P6 reads the board Oracle with the USB keyboard on its own hash image. ADR-0090 D2.2's flip-core requirement and R0568-4 stay unchanged in R0573. The question check also corrected the record, the spec KB-3.4 and the ADR-0090 A3 draft: "two ratified texts must change" was wrong. Those corrections go into the Gate 1 redraft.
- **D4 a.** The sitting uses a diskette that boots to a Shell. If he has none, the session prepares a Workbench 1.3 copy with the CLI open, for the card only. It is never committed, and no ADF bytes enter the evidence. The sitting order is: choose it in the F12 menu, then Ctrl-Amiga-Amiga, then the Shell appears.
- **Still open, and not asked yet:** whether his keyboard is ISO or ANSI (raised by the ADR-0093 draft). It goes through the question check before it reaches him.

## D4, what he has (2026-11-26)

Asked in my reply after R0574's ratification: "hai un dischetto con la Shell? Se no, ti preparo io una copia del Workbench 1.3 con la CLI aperta, solo per la scheda (la tua D4 a)."

His answer, verbatim: **"Non ho dischetto con la shell"**.

So the second road of D4 a applies (`docs/gate1/sitting_plan.md`, "IL DISCHETTO CON LA SHELL", road 2). At Gate 3 the session prepares a Workbench 1.3 copy with the CLI open, for the card only. It is never committed, and no ADF bytes enter the evidence. The sitting sheet names it, with its sha256.
