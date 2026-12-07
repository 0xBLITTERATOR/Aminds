# R0581 after round 3, and R0582 Gate 0: Francesco's answers (2026-12-07), word for word

They were asked together, in a single AskUserQuestion, after an independent check of every figure and premise. The check is
`question_check_r3.txt`: R0581 had about 16 TRUE, 12 LOOSE, 2 OVERSTATED, 1 UNVERIFIED and 0 FALSE; it also found several R0582 points stale after round 3's stop.

## What the asked text corrected

The drafts are R0581 `domanda_r3_draft.txt` and R0582 `domanda.md`. The asked text differs from them as follows:
- DC ZVA is "scartata: il manuale ARM non dice cosa fa", not "non serve".
- The PC figure is said to be the PC's, and the 31-34 µs and 27 µs figures are called estimates.
- The text gives the limit (5000) and today's figure (9700).
- It says "campo" in place of "quadro", and 69 late fields in place of "70 di fila".
- The 560 µs figure is called an estimate.
- Option a states the R0582 ratification and that the sitting decides.
- R0581 option c does not say "te lo chiedo a parte"; the R0582 questions are marked "(se continua)".
- R0582 Q2 a no longer carries the DC ZVA phrase.
- R0582 Q3 c (a probe in a round-3 sitting) was dropped, because there is none.
- The R0582 base options were rewritten for the parked R0581.
- **One error in the asked text, recorded:** the second question said "Il core 2 e il Gate 2 girano su Opus". What was meant is "il Gate 2 e il Gate 3 girano su Opus", as `dependency_and_options.txt` records. Core 2 is a processor core, not a model; the sentence has no other meaning in the records.

## Question 1, R0581

"R0581: il terzo giro si è fermato prima di scrivere codice, come il mandato permetteva. Limite: 5000 µs di ritardo; a t=10 oggi siamo a 9700. Sul PC il disegno alla partenza della demo costa come il resto, e meno di R0580. Ma a t=10 il core 0 accumula 69 campi in ritardo, e lì ogni microsecondo in più si somma. Servono, per stima, almeno 31-34 µs in meno a campo; le leve rimaste ne danno, al centro della stima, circa 27. DC ZVA è scartata: il manuale ARM non dice cosa fa su questa memoria. R0581 come procede?"
- "a: aspetta R0582 (Recommended)": "R0581 si ferma e resta di serie R0580. t=10 sul quadro alto si prova all'avvio di R0582, con un'immagine R0582+R0581. Dopo la congelata di R0582, R0581 ci si appoggia sopra. R0582 cambia la tua decisione di R0546 e serve la tua ratifica. Anche così potrebbe non bastare: lo dice l'avvio."
- "b: terzo giro comunque": "Letture del colore più larghe e pulizia più corta, pixel identici, poi un avvio S3 di 8 minuti. Stima: più probabile che fallisca. Se fallisce, torno da te."
- "c: fermo R0581, R0582 da sola": "R0581 si ferma. R0582 continua solo sul quadro di oggi, 256 righe, per dare margine al core 0. Il quadro alto resta fermo finché non decidi."
- "d: fermo tutto": "Si fermano sia R0581 sia R0582. Resta di serie R0580."

**Answer:** "a: aspetta R0582 (Recommended)"

## Question 2, R0582's design

"R0582 (se continua). La pulizia: a ogni campo il core 0 riscrive in memoria il disegno, perché la scheda video lo legga da lì. Costa circa 505 µs a campo sul quadro di oggi e circa 560 su quello alto: è una stima, quanto ne torna al core 0 lo dirà l'avvio. Il core 2 oggi lavora circa 53 µs ogni 20 ms. I 10 rilievi del primo esame ora hanno ciascuno una risposta scritta; la barriera tra i core è confermata dal manuale ARM. Il core 2 e il Gate 2 girano su Opus. Che cosa porto all'esame?"
- "a: pulizia alla consegna (Recommended)": "Quando il core 0 consegna un campo, il core 2 mette la barriera, lo pulisce e lo manda allo schermo solo quando è pulito. È il meccanismo più piccolo. Costo (stima): circa il 3% dei campi esce fino a 0,6 ms dopo, oppure si ripete. La regola la scegli alla ratifica, con i numeri del modello."
- "b: pulizia riga per riga": "Il core 2 pulisce dietro al core 0 mentre disegna. Nessun ritardo d'immagine, ma più meccanismo nuovo e più prove: una riga riscritta dopo la pulizia sarebbe una riga sporca."
- "c: tutte e due, sceglie l'esame": "Scrivo entrambe e il Gate 2 le confronta. Più tempo prima della ratifica."

**Answer:** "a: pulizia alla consegna (Recommended)"

## Question 3, R0582's base and images

"R0582 (se continua): da che base parto e che immagini porto all'avvio?"
- "a: main, due immagini (Recommended)": "Parto da R0580 congelata. All'avvio ci sono due immagini: R0582 da sola (256 righe) e R0582+R0581 (il quadro alto, dove fallisce t=10). Si congela prima R0582, poi R0581 si appoggia sopra."
- "b: base il ramo di R0581": "Una sola linea di lavoro, tutta sul quadro alto. Ma costruisco su lavoro non congelato, e R0582 non può congelarsi senza R0581."
- "c: main, una sola immagine": "Come a, ma all'avvio solo R0582 sul quadro di oggi. Un'immagine in meno, ma t=10 sul quadro alto resta da provare."

**Answer:** "b: base il ramo di R0581"

## Question 4, the probe boot

"R0582 (se continua): faccio un avvio di prova prima della ratifica? Non si sa quanto il core 2 impieghi a pulire, né quanto rallenti il core 0 mentre lo fa."
- "a: no (Recommended)": "Lo misura l'avvio finale. Fino ad allora uso il modello con un intervallo di valori. Nessun avvio in più, come chiede la tua regola di ridurre al minimo gli avvii."
- "b: sì, un avvio di prova": "Un'immagine di misura prima della ratifica, così la regola per i campi in ritardo si sceglie su numeri della scheda. Prima va scritta ed esaminata."

**Answer:** "a: no (Recommended)"

## What follows (recorded, not interpreted beyond the option texts)

- **R0581** is parked. It is not frozen, and R0580 stays shipped. Its t=10 is read at R0582's sitting.
- **R0582's base and order.** R0582 is built on `r0581-gate0`. Branch `r0582-gate0` was rebased onto it on 2026-12-07 (`c1ceb32e`); it contained only Gate 0 records. As option 3 b says, R0582 cannot freeze without R0581.
- **What his words do not cover yet.** Q1 a's text says "dopo la congelata di R0582, R0581 ci si appoggia sopra"; Q3 b's text says "R0582 non può congelarsi senza R0581". Two points are therefore open:
  - the freeze order of the two releases;
  - on which image R0581's own rule L is read.
  
  Neither is needed before the sitting. Both are asked at the freeze question and are written into R0582's sitting plan as open.
- **The sitting's images.** Option 3 b says "tutta sul quadro alto". The sitting plan therefore carries the R0581+R0582 image only, with no 256-line R0582 image.
- **Design and probe.** The design is the clean at publication: core 2 places the barrier, cleans, then posts. The late-field rule is chosen at ratification, on the model's numbers. There is no probe boot before ratification.
- **Next steps.** R0582 Gate 1 (Sonnet), then Gate 2 blind on Opus (`gate-architecture-review`), then ratification by him.
