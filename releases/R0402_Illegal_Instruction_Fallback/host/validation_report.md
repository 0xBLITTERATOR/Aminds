# R0402 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Suite

`verify`: **25,522 PASS across 124 suites, zero FAIL.**
Baseline 25,524; delta **−2**, accounted for in the release document.

MCL68: **`ALL_DONE`, 1,611,724 instructions, 16 quarantined** —
byte-identical to before. A change here would have meant the release
altered behaviour on legal opcodes.

## V-2 — The safety check, done two ways

| | |
|---|---|
| uncovered opcodes, re-measured | **11,512**, per-line distribution matching the prompt exactly |
| distinct corpus opcodes tested against the dispatcher | **41,766** |
| of those, uncovered | **0** |
| uncovered opcodes classified by a named structural rule (Gate 2) | **11,512 of 11,512** |
| legal MC68000 encodings among them | **0** |

## V-3 — The decode-gap detector was proved to FIRE

A detector never seen firing is not evidence. A synthetic case on
opcode `0x0008` (`ORI.B #imm,A0`):

```
  *** DECODE GAP: opcode 0008 took Illegal Instruction.
  DECODE GAPS (took vector 4)  1   <-- must be zero
```

Exit status **1** — the gate fired.

## V-4 — Corpus regression

| | before | after |
|---|---|---|
| cases | 317,500 | 317,500 |
| **decode gaps** | — | **0** |
| ALL FIVE | 254,887 | **254,887** |
| EXACT divergences | 7,930 | **7,930** |

**Zero new divergences**, criterion 7 satisfied with the corpus
present.

## V-5 — `amcheck`

```
Build check OK
  a machine composes                 : yes
  a legal instruction executes       : yes
  an illegal encoding traps to vec 4 : yes
```

## V-6 — What is NOT validated

**No independent oracle corroborates the change itself.** The corpus
contains only legal encodings; MCL68 runs a real program. The
acceptance evidence is purpose-built tests written alongside the change
by the same session — the weakest validation posture in this campaign,
stated here rather than left for a large PASS count to obscure.

What the corpus *does* give is a regression guarantee, and it holds
exactly.
