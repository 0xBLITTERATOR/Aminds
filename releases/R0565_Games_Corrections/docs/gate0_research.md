# R0565 Gate 0: the games

Gate 0 ran on 2026-11-21, on Opus 5.5 (a rule-14 deviation, recorded in the Release Document). It was host only: no board, no `src/` or `reference/` change on any branch. The records are under `docs/gate0/`:
- `t1_titles.md`: every unexplained title, traced to a cause;
- `t2_sources.md`: the seven mechanisms, their sources, the sweeps and the weighing;
- `t3_goldens_cost.md`: the acceptance set under each correction, and the board cost;
- `t4_adr_drafts.md`: the draft ADR texts, NOT ratified;
- `domande.md`: his questions, in Italian, with recommended answers;
- `sitting_plan.md`: the minimal board sitting;
- `evidence/`: the sweeps, the input hashes, the VPOSW log, the emulator reading;
- `tools/`: the probe diff, the runners, the scratch patches.

## 1. The titles

- **Seven model bugs**, each proved by a scratch change compiled into the machine and the Frozen Reference. With each change the title reaches gameplay, and the Oracle stays at epsilon = 0:
  - A: *Pang*, WORDSYNC;
  - B: *Double Dragon* and *Shinobi* with keys, CIA serial output;
  - C: *Toki*, chip RAM repeated through $1FFFFF;
  - D: *Lionheart*, hires fetch at DDFSTOP $D8;
  - E: *Shinobi*, the address-error frame's PC;
  - F: *Last Ninja 3*, the 68000 trace exception;
  - G: *Shinobi*, VPOSW's long-frame bit, which Kickstart 1.3 itself sets at boot.
- **Not model faults:**
  - *Arkanoid*: the script's SPACE is its pause key;
  - *Fire and Ice*: the level loads for about four minutes, then plays;
  - *Last Ninja 3*'s slow load: the loader's own pace;
  - *Double Dragon II*: the ADF.

## 2. Sources

| bug | what decides it | sources |
|---|---|---|
| A | the AHRM | node0195, node0194, node0192 |
| B | the AHRM, which gives the count of 16 | node0140 |
| E | the MC68000 UM: the stacked PC is "advanced 2-10 bytes" | 6.3.9.1 and 6.3.10 |
| F | the MC68000 UM; the exact value in 2-10 is a convention | 6.3.8 and Table 8-14 |

**G.** VPOSW writes the frame flop (node0045, node015F), and Kickstart 1.3 writes it at boot ($FCAF84-$FCAF90). The forced short field was the model's own convention (C-IL3).

**C.** No primary source states it. The evidence class is his (Q2).

**D.** Two primary passages disagree:
- node0072's formula gives 44 words;
- node0085's "49 ... only one word at this limit" gives 43, which is what the model follows.

The program and both emulators side with the formula. It re-opens a ratified rule, so the decision is his (Q4).

WinUAE 975a167c and vAmiga 7ae95310 (hypothesis grade) were read for every mechanism:
- they agree on A, C, D, F and on Shinobi's case of E;
- they disagree on B (16 against 15 underflows) and on G at power-on;
- both honour Kickstart's VPOSW write.

## 3. What it needs

- **One Reference correction patch** (Q1), cut after R0563's, and the same rules in the new machine.
- **The Gate model.** E needs new CPU state: the instruction words consumed at a fault. F is a new CPU mechanism. So Gate 2 runs blind on Opus and Gate 3 on Opus, for the release (Q10).
- **G changes every field after Kickstart's boot to 313 lines.** The acceptance set's goldens change (t3), and the board's field rate moves from 50.08 Hz to 49.92 Hz.
- **D, C and G are predicted to change the shape of the board's hot functions** (read from the base ELF's inlining; not built), so the release's sitting must carry a Spooky Town rule-L row (D-A3.8).

## 4. Next

His answers to `domande.md`. Then Gate 1:
- the amendment texts and ADR-0087;
- the specification of each rule;
- the HAL's field pacing under G.
