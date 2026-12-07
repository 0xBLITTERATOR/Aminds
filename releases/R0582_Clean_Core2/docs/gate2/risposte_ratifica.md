# R0582: the ratification, Francesco's answers (2026-12-07), word for word

The questions were asked with AskUserQuestion, after the fresh check `question_check_ratifica.txt`.

The full text is in `domanda_ratifica.md`. The question as asked follows that page's short form, with light formatting changes: µs in place of "microsecondi", the path to the full text added, and the L1/L2 option texts slightly shortened. No figure differs from the page.

## Question 1: ratification

**Question:** "R0582 (la pulizia sul core 2): ratifichi? A t=10 di Spooky Town R0581 legge -9700 µs di ritardo, con limite 5000. R0582 toglie al core 0 la pulizia dell'immagine (circa 560 µs a campo, una STIMA) e la fa fare al core 2. CAMBIA UNA TUA DECISIONE: R0546 A-Q1 (xii), 'la pulizia sul core 0', e ADR-0084 D4.7. Quanto tempo torna davvero al core 0 non si sa: lo misura solo l'avvio (nessun avvio di prova, come hai detto), e può fallire. La macchina non deve cambiare (epsilon 0), e lo provano le prove dopo la tua risposta. Il secondo esame su Opus ha detto 'passa con correzioni': tutte di testo, tutte fatte. Testo completo in releases/R0582_Clean_Core2/docs/gate2/domanda_ratifica.md."

**Options:**
- "a: ratifico (Recommended)": "Ratifico i punti 1-11 dell'emendamento A-4. Il Gate 3 (Opus) scrive prove e codice. Poi UN avvio con UN'immagine (R0581+R0582): Spooky Town per almeno 390 secondi, circa nove minuti in tutto. Un fallimento o un risultato diverso tornano a te prima di qualsiasi rimedio."
- "b: correggi prima": "Dimmi cosa: un punto, la regola, la seduta. Il testo torna sul PC per una revisione e un nuovo controllo, prima del codice."
- "c: non ora": "R0582 resta ferma al Gate 2 e R0581 resta ferma. Di serie resta R0580."

**Answer:** "a: ratifico (Recommended)"

## Question 2: the late-field rule

**Question:** "R0582, la regola per i campi in ritardo. In circa 3 campi su 100 la pulizia non è finita quando lo schermo aspetta il campo nuovo. L1: il campo nuovo parte appena è pulito, fino a 0,56 ms dopo (in media 0,27); ripetizioni e tagli come oggi. L2: il campo nuovo parte in orario solo se è già pulito, altrimenti si mostra ancora il vecchio e il nuovo esce un campo dopo; dallo 0,9% al 4,8% di ripetizioni e tagli in più, secondo il tempo di pulizia. Le cifre sono del modello al PC, non misure: il tempo di pulizia vero lo dirà l'avvio."

**Options:**
- "L1: parte appena pulito (Recommended)": "Nessuna ripetizione in più, nessuno stato in più, e la regola con cui il core 2 sceglie il campo (D4.4) resta com'è. Costo: in circa 3 campi su 100 il campo nuovo esce fino a 0,56 ms dopo. Quando due campi arrivano ravvicinati, fino a circa 1,1 ms: è un limite del codice, quanto spesso succeda non si sa."
- "L2: mostra ancora il vecchio": "Mai in ritardo, salvo una pulizia più lenta di tutte le precedenti. Ma circa lo 0,9% di ripetizioni e tagli in più: l'1,5% se una pulizia su 200 è lenta, il 2,6% e il 4,8% se la pulizia dura 1,8 ms. In più una parola di stato e la regola D4.4 cambiata."

**Answer:** "L1: parte appena pulito (Recommended)"

## What follows

- **R0582 is RATIFIED 2026-12-07** at specification revision 3, ADR-0084 Amendment A-4 points 1-11. This includes the change to his R0546 A-Q1 (xii) and ADR-0084 D4.7.
- **The late-field rule is L1.** L2's guard, state word and D4.4 change are not built.
- **Gate 3 runs on Opus.** It produces tests first, then code, mutants and injected sitting failures. Then comes one sitting with one F image, R0581+R0582.
- **Two points stay open, to be asked at the freeze:**
  - the freeze order;
  - the image on which R0581's rule L is read.
