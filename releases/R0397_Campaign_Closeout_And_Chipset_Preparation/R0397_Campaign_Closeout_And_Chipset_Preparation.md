# R0397 — Close-out, and the Chipset Prepared but Not Opened

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.
**Closes:** the post-group-0 roadmap brief, §1 through §6.

Documentation only. No source, no test, no behaviour.

## 1. The brief, section by section

| § | subject | outcome |
|---|---|---|
| **1** | decode gaps; Line A / Line F traps | **R0386, R0387** |
| **2** | odd instruction address | **VOID by its own precondition** |
| **3.1** | CHK, BCHG/BCLR/BSET, ADD.w/AND.l/MOVE.l | **R0388, R0389** |
| **3.2** | DIVU/DIVS, TAS | **R0392, R0393** |
| **3.3** | ABCD/SBCD/NBCD V, BTST H-1 | already closed; **not reopened** |
| **4** | four recorded debts | **R0394, R0395** (debts 2 and 4); 1 and 3 recorded |
| **5** | the bus trace instrument | **R0396** |
| **6** | chipset opening order | **prepared here; not opened** |

**§2 was void and stayed void.** Its own clause opened it only *"if
R0379's Gate 0 concluded that a 68000 detects an odd instruction
address within the transferring instruction."* R0383 concluded the
opposite, and handed the residual prefetch question to Francesco. It
remains his.

## 2. What the campaign found that the brief did not predict

Worth recording, because it is the pattern rather than the exceptions:

**Three of the brief's defect lists were not defect lists.** CHK's `sr`,
BCHG/BCLR/BSET's cycles, and DIVU/DIVS's `sr` each measured badly and
each turned out correct wherever the manual defines anything. Twice the
instrument was at fault, once the manual simply declares the bits
undefined.

**Two instruments were lying, and both were ours.** `am68k_vectors`
silently dropped five MOVEM.l cases for many releases (R0387), and
reported every disclosed maximum as a cycle divergence (R0389). Both
made percentages that had been quoted in planning documents wrong.

**A defect can be invisible to every oracle.** Vector 5's missing
Table 8-14 `+` could not be seen by the reference corpus, which
contains no divide-by-zero case at all. Hand-written tests were its
entire safety net.

**Two page images settled more than the cells they were fetched for.**
Table 8-5 confirmed 202 constants; Tables 8-2/8-3 confirmed 216 cells
and closed F-10, open since R0325.

## 3. Where the model stands

| | |
|---|---|
| reference corpus | **317,500 cases, 127 families, 0 refused, 0 unparsed** |
| ALL FIVE | **254,887** |
| EXACT agreements / divergences | 251,694 / **7,930** |
| tabulated maxima honoured / **falsified** | 4,276 / **0** |
| timing figures unattached | **0** |
| oracle-quarantined | 2,108 (TAS, disclosed by its README) |
| host suite | **25,518 PASS, zero FAIL** |
| MCL68 | `ALL_DONE` |

Every family in the corpus is decoded. Every execution publishes a
figure. No published maximum is falsified anywhere.

## 4. §4's four debts — status, not silence

| # | debt | status |
|---|---|---|
| 1 | exception priority arbiter | **OPEN.** CPU work. Trigger: the release that lets interrupts, trace and address errors coincide. |
| 2 | H-3 / F-13 slot grid | **SETTLED — R0395.** F-13 closed, H-5 answered, H-M8 registered. |
| 3 | H-M4 CIA E clock | **OPEN by design.** CIA pages are UNCONDITIONED until an E-clock model exists, and the CIA is the chipset's own first item — it discharges naturally there, not before. |
| 4 | machine profiles | **SETTLED — R0394**, ADR-0020 pending ratification. |

The brief asked for 2 and 4 to be settled before the chipset. They are.
1 and 3 are recorded with triggers rather than left implicit.

## 5. §6 — prepared, deliberately not opened

The brief gives the opening order: **CIA A, CIA B, Agnus, Paula,
Denise.**

**Opening a milestone is a Roadmap decision and is Francesco's**
(CLAUDE.md: *"no milestone is open; the next opens per Roadmap §12 on
Francesco's confirmation"*). This release therefore prepares the
opening and does not perform it.

`docs/custom_chipset_opening_plan.md` records what is already in hand
for each of the five, so that opening becomes a decision rather than a
research project. Two things are already built and waiting: the **fixed
DMA slot grid** (R0395) and the **bus trace instrument** (R0396).

## 6. What is owed to Francesco

Three items, none blocking:

1. **ADR-0020 ratification** (machine profiles). What it commits to is
   set out in R0394's `docs/README.md`.
2. **The independent review pass for ADR-0020** was not run — this
   session cannot spawn review subagents. Recorded in the ADR itself,
   not worked around.
3. **The prefetch question** from R0383 §6.3, which keeps §2 void.
