# R0581: Francesco's answers after sitting S2 (2026-12-07), word for word

The capture is `logs/r0581_s2_f.log`. The reading is `reading_s2.txt`.

The draft of the second question is `domanda_s2_draft.txt`. A fresh agent checked it beforehand: `question_check_s2.txt` (6 TRUE, 4 LOOSE, 0 FALSE, four points not covered by his words). The text he was asked corrects the following:
- Q-1 (b) covered only one round and one sitting, so a third round is an extension he decides.
- R-CLEAN-CORE2 is his decision.
- "Margine per State of the Art" was removed because it had no source.
- The figures carry no thousands separator.
- DC ZVA is explained in plain words.
- Changing rule L is not proposed.

## The four answers of S2 (AskUserQuestion)

| Question as asked | Answer |
|---|---|
| "Avvio S2 (kernel8-r0581-f2): hai visto strappi nell'immagine?" | "no" |
| "Avvio S2: immagine e suono erano come sempre?" | "si" |
| "Avvio S2: hai visto scatti o lampeggi?" | "no" |
| "Avvio S2: il firmware della scheda è lo stesso di sempre (non l'hai cambiato)?" | "si" |

`statement_s2.txt` carries them as `tearing_seen: no`, `picture_sound_usual: si`, `stutter_or_flashing_seen: no`, `firmware_same: si`. With these answers both readers still give `FAIL RULE-L` at t=10, and the two lines are identical.

## The route

**Question:** "R0581, avvio S2. Nel funzionamento normale il giro 2 è servito: da t=15 a t=365 il margine del core 0 (quanto è in anticipo sul tempo reale) è in media di 42 µs migliore di R0580, mentre a S1 era di 489 µs peggiore. Anche t=120 ora va bene: -1241 µs. Fallisce solo la partenza della demo, la finestra di t=10: il core 0 resta indietro fino a 9700 µs, con 69 quadri in ritardo. La regola consente al massimo 5000 µs. A S1 erano 24110 µs; R0580 nello stesso punto ha fatto 1226, e nei sei avvii di R0580 e R0579 al peggio 3384. La tua autorizzazione Q-1 (b) copriva un solo giro e una sola seduta, ed è già usata. Non propongo di cambiare la regola L. Come procedo?"

**Options:**
- "a: estendo, terzo giro (Recommended)": "Estendi la Q-1 (b) a un terzo giro, pixel identici, e a un terzo avvio di 8 minuti. Leva principale DC ZVA (istruzione ARM che prepara la memoria senza leggerla), usata solo dopo la verifica sul manuale ARM. Le altre due leve sul PC non hanno dato guadagno: l'esito è incerto. Se fallisce, torno da te."
- "b: pulizia sul core 2": "Niente terzo giro. Apro come release a parte lo spostamento sul core 2 della pulizia dell'immagine: circa 560 µs a campo tolti al core 0. È lavoro lungo: la bozza c'è, ma il suo primo esame si era bloccato su 10 rilievi. Ti porto la ratifica; R0581 aspetta."
- "c: tutt'e due in parallelo": "Il terzo giro (come a) e, in parallelo, la release della pulizia sul core 2 (come b). Se il terzo giro passa, decidi tu se la pulizia continua."
- "d: fermo R0581": "R0581 si ferma. Resta di serie R0580: 784 colonne, 256 righe. Il quadro alto resta fermo finché non decidi."

**Answer:** "c: tutt'e due in parallelo"

## What follows from it

- **R0581, Gate 3 round 3.** The Q-1 (b) authorisation is extended to a third round and a third sitting. The bounds are unchanged:
  - core 0's drawing only;
  - every pixel identical;
  - no VideoCore, no R-CLEAN-CORE2, no second copy, no machine change.
  
  DC ZVA is used only after its behaviour on this memory type is sourced in the ARM manuals (Manifest §6.4). If round 3's sitting fails, the release returns to him.
- **R0582, the picture clean on core 2 (R-CLEAN-CORE2).** It opens as a separate release, in parallel, and starts from the draft on `r0562-gate0` (revision 1, whose Gate 2 attempt 1 was BLOCKED with 10 findings). It goes up to ratification, which he gives.
- **If round 3 passes,** he decides whether R0582 continues.
