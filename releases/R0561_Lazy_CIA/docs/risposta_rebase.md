# R0561 after the rebase: Francesco's answer (2026-12-08), word for word

Question as asked (header "R0561"): "R0561 (CIA pigro) è pronta sul codice di oggi ed esatta (716 programmi casuali uguali alla macchina di riferimento, confronto a epsilon 0 su quattro titoli, 27 difetti su 27 trovati). Il guadagno è solo una stima: circa l'1% del lavoro del core 0 su Spooky (85-330 µs a campo, su cifre di novembre), mai misurato sulla scheda. Il ritardo per cui era nata non c'è più: Spooky passa la regola L (peggiore -1920 µs contro -5000) e già dopo R0559 il core 0 stava sotto il suo limite (96,7%). A novembre avevi detto che l'immagine con R0561 serviva solo se la regola L continuava a fallire: non fallisce. Cosa ne faccio?"

Options as put:
- "b: resta ferma (Recommended)": "Il ramo resta pronto e verificato; si riprende se un titolo (per esempio un gioco) mostra un ritardo del core 0. Costo: ogni release che tocca il chipset la renderà più cara da riallineare (questa volta 13 commit, 4 verifiche, sei difetti trovati lungo la strada)."
- "a: la porto avanti": (an F boot for harm, a merge and freeze, two technical confirmations)
- "c: la chiudo senza unirla": (ADR-0022 A1 and ADR-0041 A1's sentences annotated as not realised; R-BUS-LAZY closed "not done")

**Answer: "b: resta ferma (Recommended)"**

## What follows
- R0561 stays HELD, not merged, no image. The branch r0561-rebase (verified head 01aaa7ae; records after it) is its resumption point, on main 059ff565.
- Trigger to resume: a title showing core 0 late on the board.
- Q-R1, Q-R2 (horizon extension, R0565's twin check) and Q-R3 (the noinline lever) are not asked now; they are asked if R0561 resumes.

## His second answer to the same question (2026-12-08), which REPLACES the first

While I was recording "b", he interrupted and wrote, word for word: "Voglio rispondere nuovamente all'ultima domanda". I put the same question again, with the same text and options.

**Answer: "a: la porto avanti"**

The first answer "b" above is kept for the record and is superseded.

So R0561 goes forward:
- one F boot of about nine minutes, rule L on Spooky, which says whether R0561 does harm and does not measure the gain;
- if it passes, the merge and freeze with a verify;
- whichever of R0561 and R0583 lands second rebases onto the other.

The two technical confirmations (Q2 horizon, Q3 R0565's twin check) are asked next, in the corrected text of question_check_rebase.txt.

## The two technical confirmations (2026-12-08), word for word
- Header "Orizzonte" (the horizon's third Timer A condition for R0565's serial output mode; text as put in the session, from question_check_rebase.txt's corrected Q2): **"a: applicazione della regola (Recommended)"**. It is recorded as an application of ADR-0022 A1, tests first; no addendum.
- Header "Controllo" (R0565's twin rule B admits one declared A1 block per CIA file; text from the corrected Q3): **"a: confermo (Recommended)"**.
