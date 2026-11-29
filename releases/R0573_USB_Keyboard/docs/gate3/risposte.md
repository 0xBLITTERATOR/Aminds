# R0573, Gate 3: his answer to the dated notes (2026-11-29)

The question went out after its question check (`question_check_gate3.txt`: five drafts became one question; Q-HK6's figure found in `logs/r0562_probe_spooky.log`; Q-HOLD and Q-DEMO settled within the ratified text and told him for information). The context paragraphs (points 1-4 and the "per tua informazione" list) are section C of that file, as put to him.

## The question, verbatim as put

"R0573 (tastiera USB), Gate 3: ratifichi le note datate? Sono: (1) la verifica I6 giudicata solo a stato fermo, per non dare FAIL a una tastiera sana nel secondo dopo averla staccata o attaccata; (2) i controlli K2/K8, il diciassettesimo livello del frozen view e la riga M5 letti come adattati; (3) il limite dell'immagine da 1 a 2 MiB; (4) i quattro controlli di R0567, R0543, R0536 e R0546 allargati al codice della tastiera. Nessuna tocca il codice della scheda."

- "a: ratifico tutte (Recommended)": "Il lettore resta com'è, i controlli adattati restano e le note entrano nella specifica (sezione 21). Il Gate 3 si chiude dopo il verify, poi ti consegno le due immagini e il foglio per la seduta S3a."
- "b: tranne alcune": "Indica i numeri da escludere. Per ognuno che rifiuti rifaccio la parte corrispondente, o la riporto al Gate 1. Il resto va avanti."
- "c: non ratifico": "Il Gate 3 si ferma e torno da te con le alternative. Nessuna immagine viene consegnata."

His answer: **"a: ratifico tutte (Recommended)"**.

## What follows

- The spec's section 21 carries N-6 and N-7 (the ratification); nothing above section 21 is edited.
- The reader is unchanged; the run sheet's reading command passes `--uart-drain 3091.05` (HK6, information).
- Gate 3 closes on the verify's attempt 6 (VERIFY_EXIT=0); the images are delivered by the coordinating session.
