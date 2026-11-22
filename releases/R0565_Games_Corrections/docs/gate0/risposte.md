# R0565 Gate 0: his answers (2026-11-22)

Received through the session's question dialog. Each is his choice, as
received. Q1 and Q5-Q11 were asked as one bundled question.

| Question | His choice, as received |
|---|---|
| Q3 (G: VPOSW bit 15 writes LOF; 313-line fields; every golden regenerated; 49.92 Hz on the board) | "a: accetto (Recommended)" |
| Q2 (C: chip RAM repeated up to $1FFFFF, address AND $7FFFF, a convention with a hardware trigger) | "a: accetto (Recommended)" |
| Q4 (D: node0072's formula at DDFSTOP $D8 in hires, 44/50 words; node0085 recorded as dissent with a hardware trigger) | "a: la formula, 44 (Recommended)" |
| Q1, Q5-Q11 together | "a: tutte raccomandate (Recommended)" |

The bundled answer therefore selects the recommended option of each question:

- **Q1 a:** one Reference correction patch for the release.
- **Q5 (i) a:** SDR written with Timer A stopped or one-shot still arms the transmission.
- **Q5 (ii) a:** SPMODE back to input abandons the transmission.
- **Q6 a:** the stacked PC is the address of the first instruction word not yet read (WinUAE's rule).
- **Q7 a:** the DSKLEN write that starts DMA closes the WORDSYNC gate.
- **Q8 a:** the double fault stays out of R0565, as a register row.
- **Q9 a:** three board rows (Spooky Town rule L, Workbench 1.3 board Oracle, Shinobi with the real keyboard and joystick).
- **Q10 a:** blind Gate 2 on Opus and Gate 3 on Opus, for the whole release.
- **Q11 a:** Gate 1 starts now; Gate 3 runs on a main that already contains R0563.

The question texts are in `domande.md`.

## Advance ratification (2026-11-22)

His words, as received, in answer to the session's outline of the next
steps (step 2 was the Gate 1 ratification sheet):
"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2".

The session bounds it as follows, and has told him so:

- **What it covers.** Gate 1's texts, exactly as Gate 1 commits them, for
  as long as they stay within his decisions Q1-Q11: the ADR amendments, the
  new ADR-0087, the Release Document and the specs.
- **Recording.** Each text is recorded as RATIFIED by these words, with
  their date and the commit of the ratified text.
- **What still goes back to him.** Anything new:
  - a choice the sources leave open that Q1-Q11 do not settle;
  - a ratified rule reopened beyond D;
  - a change of scope;
  - a Gate 2 BLOCKING finding whose fix changes a rule.

## The five points outside the advance ratification, and the sitting (2026-11-22)

His choices, as received, in the session's question dialog. The point
numbers refer to `docs/gate1/ratifica.md`, DA DECIDERE.

| Point | His choice, as received |
|---|---|
| 1. E-1: only this instruction's own words; WinUAE's prefetch adjustments recorded as dissent (R-AE-PREFETCH) | "a: solo questa istruzione (Recommended)" |
| 3. G4: LOF is 0 at power-on only; the RESET instruction leaves it | "a: solo l'accensione (Recommended)" |
| 2. CC-45, 4. the C-IL6 line-312 case, 5. CC-48 (1), asked together | "a: tutte raccomandate (Recommended)" |
| The sitting: three rows (Q9 a) despite G changing every title's output | "a: tre righe (Recommended)" |

With these answers, every Gate 1 text is ratified: the advance words cover
the rest. The texts are pending only the Gate 2 corrections, which change
no rule.

## The sitting's form (2026-11-22)

His choice, as received, on the Gate 3 run sheet's proposal (two boots,
Shinobi from the F12 menu and a Ctrl-Amiga-Amiga reset in boot 1):
"a: due avvii (Recommended)". If Shinobi fails only after the warm reset,
its row is repeated in a boot of its own.
