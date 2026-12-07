# R0583 Gate 0: the question for Francesco (final text, 2026-12-07)

The draft is `domanda_draft.txt`. The fresh check (Sonnet) is `question_check_gate0.txt`: 38 claims, about 22 TRUE, 12 LOOSE, 3 FALSE, 1 NO SOURCE; 11 omissions; 14 corrections.

The corrections, applied:
- the palette 5-9 %;
- core 0, not Denise, was the late and heavier side;
- the 11 windows with one late field;
- the host profile qualified;
- R0582 merged;
- his words quoted (2026-12-07 and R0553 Q2 a);
- Domanda 2 dropped, because his R0553 Q2 a already decides it ("Se SIMD non paga, lo scriviamo come risultato della milestone ... Niente modifiche alla Roadmap");
- a scalar sprite rider added to b;
- the real cost of c;
- the NEON gain is not estimable;
- State of the Art and Capricorn One added.

## Context put in the message
- His words: "Ok se riesci avvia in parallelo anche la milestone SIMD Paths" (2026-12-07). R0553 Q2 a (2026-11-08): "decidere dopo la misura sulla scheda ... Se SIMD non paga, lo scriviamo come risultato della milestone ... Niente modifiche alla Roadmap".
- Spooky Town passes rule L after R0582: the worst window is -1920 µs (the limit is -5000). 11 of 73 windows have one late field each, all inside the rule.
- At the last per-core reading on the board (15 November), core 0 was the side that ran late, not Denise. Denise reached 97 % of a line and never went over, and core 0 never waited for it. Since then nobody has measured the cores one by one.
- On the PC with today's code, where Denise weighs most in Spooky Town, about half of its work is the sprites. The two paths the Roadmap names (turning planes into pixels 12-15 %, the palette 5-9 %) are small. On State of the Art and Capricorn One the opposite holds: the sprites are 4-6 %. It is a PC profile carried over to the board, not a board measurement.
- Paula weighs about 1.5 % of a core; its filter takes only two lanes.
- NEON costs new architecture in three places: compiling NEON, which today is forbidden for the whole image; the rules of the control that checks where it may appear; and, for pixels and palette, the restructuring of Denise. It needs an ADR, a blind review on Opus and your ratification. How much it would gain cannot be estimated: the ARM tables for NEON times were not read.

## Q1 (header "NEON")
"SIMD Paths, studio NEON (R0583): oggi nessun ritardo misurato che il NEON chiuderebbe. Spooky passa la regola L (peggiore -1920 µs). Il punto più pesante di Denise sono gli sprite (circa metà, stima dal PC), non i pixel e la palette che dice la Roadmap. Come procedo?"
- "a: non apro il NEON (Recommended)": "Come la tua Q2 a di R0553: 'se SIMD non paga, lo scriviamo come risultato della milestone', senza toccare la Roadmap. Una riga di registro lo riapre se una misura mostra un ritardo. Costo: nessuno."
- "b: prova solo sul PC sugli sprite": "Ricerca senza Gate, scartabile: sprite col NEON contro una versione scalare, sulle finestre con sprite veri. Se vince lo scalare, si fa una release normale, senza NEON. Costo: tempo di agenti, nessun tuo avvio."
- "c: prima una lettura dei core sulla scheda": "Un'immagine strumento e un tuo avvio: dice quanto margine hanno oggi il core 0 e il core 1. Non giudica la regola L."
- "d: apro una release NEON": "Sugli sprite o su Paula: ADR, esame su Opus, tua ratifica, poi codice. Guadagno non stimabile oggi."
