# R0571 Gate 0: his answers, 2026-11-24

His answers to the questions put to him as AskUserQuestion selections, recorded verbatim. The questions and options are given in Italian, exactly as he saw them. The research behind them is `docs/gate0_research.md`, §14.

## B1

**Question:** "R0571, B1. Dove scriviamo sulla SD quali drive sono collegati (DF1, DF2, DF3)?"

**Options:**
- "a: un file /aminds/drives.txt (Recommended)": "Un file a parte, accanto ai dischi. Ogni volta che ti consegno una cartella kernel con il suo config.txt, la tua scelta resta intatta. Costo: un file in più da leggere all'avvio."
- "b: nel config.txt del Pi": "Una riga nel config.txt del firmware. Costo: ogni nuova cartella kernel che ti consegno porta il config.txt del repository, che sovrascriverebbe la tua scelta. In più non sappiamo come il firmware tratti una riga che non conosce."
- "c: cartelle segnaposto": "Per esempio una cartella /aminds/df1 presente significa DF1 collegato. Niente da leggere dentro un file. Costo: meno chiaro, e non può contenere altro, come il dischetto all'accensione."

**His answer:** **"a: un file /aminds/drives.txt (Recommended)"**

## B2

**Question:** "R0571, B2. La configurazione può dire quale dischetto mettere in ogni drive all'accensione?"

**Options:**
- "b: sì, per DF1-DF3 (Recommended)": "DF0 resta com'è oggi; per DF1-DF3 si può indicare un ADF all'accensione. Così il confronto PC-scheda di P3 con DF1 controlla un disco vero letto, non solo un drive vuoto interrogato. Costo: un campo in più nella configurazione."
- "a: no, si scelgono solo dal menu": "All'accensione DF1-DF3 sono vuoti e i dischetti si mettono con il menu F12 (P3). Più semplice. Costo: in P3 il confronto con DF1 vede solo un drive vuoto, a meno di un cambio disco durante la seduta."

**His answer:** **"b: sì, per DF1-DF3 (Recommended)"**

## S1

**Question:** "R0571, S1. Si può cambiare dischetto in più drive nello stesso momento?"

**Options:**
- "a: uno alla volta (Recommended)": "Un cambio alla volta per tutta la macchina; il successivo aspetta che il primo sia finito. Riusa la regola di oggi (ADR-0071) senza moltiplicarla per quattro. Costo: due cambi ravvicinati vanno uno dopo l'altro."
- "b: uno per drive": "Ogni drive ha il suo cambio indipendente. Costo: la regola dei cambi va quadruplicata, con più codice e più casi da provare."

**His answer:** **"a: uno alla volta (Recommended)"**

## S2, W1, H1 (put together)

**Question:** "R0571, le altre tre: (S2) se dal gesto di DF0 si sceglie un dischetto che è già in un altro drive, il cambio viene rifiutato con una riga nel log; (W1) se due drive scrivono nello stesso campo video, tutti e due vengono salvati sulla SD entro quel campo, come la tua regola "entro un campo", con una pausa di circa 70 ms; (H1) P2 fa compilare l'immagine per la scheda con i drive accesi e ne registra il costo solo come informazione, mentre la misura vera resta di P3. Vanno bene come proposte?"

**Options:**
- "a: sì, tutte e tre (Recommended)": "S2: saltare il dischetto invece di rifiutarlo toccherebbe l'ADR-0086, che è di P3. W1: si mantiene la regola che una scrittura arriva sulla SD entro un campo. H1: si toglie un ostacolo a P3 senza anticipare la sua seduta."
- "b: no, ti dico quali cambiare": "Mi dici quale e come."

**His answer:** **"a: sì, tutte e tre (Recommended)"**

> **Dated note, 2026-11-24 (R0571 Gate 2 attempt 1, finding B-1; `docs/gate2/blind_review_1.md`, `docs/gate2/response_1.md`).** The W1 part of the question above MISSTATED THE COST: its words "con una pausa di circa 70 ms" came from ADR-0059 A2-W4's 35 ms per commit, measured on the write path that ADR-0059 A3 replaced. On the current path the board read every later commit at 2,677-2,727 us and the first commit after the card has been idle at 181-333 ms (`PLATFORM_INPUT_MILESTONE_STATE.md:296-297`); whether that long stop is the card's or each file's is unsourced. Option "a"'s own text gives no cost. *(Corrected 2026-11-24, Gate 2 attempt 2, C2-6: this note first said the cost was misstated in "the question and option a"; it was in the question only. Fixed, not worked around.)* His answer above is kept verbatim; W1 is re-presented to him for confirmation with the corrected cost (`docs/gate1/ratifica.txt`).

## Not put to him

**The model.** Opus runs Gates 2 and 3. This is the coordinating session's decision under the Gate Model Policy's rule 13, because the board chooses the machine's profile at run time from a file read before composition, which is new architecture.
