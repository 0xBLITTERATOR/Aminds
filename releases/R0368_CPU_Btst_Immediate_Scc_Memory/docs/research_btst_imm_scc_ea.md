# R0368 — Gate 0 Research: BTST Dn,#<data> and Scc <ea>

**Model / effort:** Fable, effort Max (repository `.claude/settings.json`
carries no milestone pin; user-level `~/.claude/settings.json` forces
`effortLevel: max`). Read from the settings in force, per §7.2.

## Origin

R0367's reference-vector track was stood up. Francesco then pointed at
MicroCoreLabs' MCL68 opcode suite as a possible second instrument. An
exploratory probe (Roadmap §6 — discarded, nothing committed) measured
our decode coverage against it: **763 distinct opcode words, 758
decoded (99.3%)**. The five misses were `FFFF` (Easy68K's `SIMHALT`
marker, not an instruction) and exactly two genuine forms:

- `BTST Dn,#<data>` — the dynamic BTST with an immediate destination.
- `Scc <ea>` with a memory destination — our `Scc` is
  `AM_CPU_OPCODE_SCC_MASK 0xFFF8 / MATCH 0x54C0`, i.e. **`Scc Dn`
  only**, and the suite uses `scc $00010000`.

Francesco's instruction: close the two forms, then re-evaluate MCL68
adoption separately. This release closes them **architecturally** — for
every addressing mode the MC68000 permits — not merely for the two
encodings the probe happened to execute. Implementing to a test rather
than to the architecture is precisely the hidden compatibility hack the
No Magic Principle (§7.2) forbids.

## F-1 — Ground truth, quoted from the Authorized source

Consulted: **MC68000 8-/16-/32-Bit Microprocessors User's Manual**
(Motorola/Freescale, MC68000UM). The UM-for-PRM substitution is the
disclosure this project already uses (Manifest §4.3.1); the tables
below are Section 8, the 16-bit timing section that governs a 68000 at
Amiga bus width.

**Table 8-1, Effective Address Calculation Times** — `#<data>`
Immediate: **4 (1/0)** for Byte,Word; 8 (2/0) for Long. The section's
own preamble states the total "includes fetching any extension words,
computing the address, and fetching the memory operand."

**Table 8-8, Bit Manipulation Instruction Execution Times** —
```
              Dynamic                Static
Instr  Size   Register   Memory      Register   Memory
BTST   Byte   —          4 (1/0)+    —          8 (2/0)+
       Long   6 (1/0)    —           10 (2/0)   —
+Add effective address calculation time.
```

**Table 8-6, Single Operand Instruction Execution Times** —
```
Scc    Byte, False   4 (1/0)   8 (1/1)+
       Byte, True    6 (1/0)   8 (1/1)+
+Add effective address calculation time.
```

## F-2 — Scc: manual and corpus agree exactly, on all seven forms

Table 8-6 gives a memory base of **8 (1/1) for both outcomes** — Scc
writes its byte whether the condition is true or false, so unlike the
register form there is no true/false split. Composed with Table 8-1:

| EA | base + EA | cell | SingleStepTests |
|---|---|---|---|
| `(An)`      | 8 + 4  | 12 (2/1) | 12 |
| `(An)+`     | 8 + 4  | 12 (2/1) | 12 |
| `-(An)`     | 8 + 6  | 14 (2/1) | 14 |
| `(d16,An)`  | 8 + 8  | 16 (3/1) | 16 |
| `(d8,An,Xn)`| 8 + 10 | 18 (3/1) | 18 |
| `(xxx).W`   | 8 + 8  | 16 (3/1) | 16 |
| `(xxx).L`   | 8 + 12 | 20 (4/1) | 20 |

Seven for seven. The corpus also reproduces our **existing** register
cells (4 false / 6 true) exactly — an independent corroboration of
R0023's transcription, obtained for free.

The corpus further confirms the no-split property directly: each memory
mode shows a **single** length across all 16 conditions and both
outcomes.

## F-3 — BTST Dn,#<data>: manual and corpus DIVERGE

Manual: dynamic BTST to a non-register destination is Byte,
**4 (1/0)+**, plus Table 8-1's `#<data>` cost **4 (1/0)** → **8 (2/0)**.

Corpus: **10**, over all 58 cases, unanimously.

**The extraction is not in doubt.** The same method was run across
every BTST form and reproduced **20 of 20** cells we already implement —
every dynamic and static form, register and all nine memory modes —
exactly. The reading of 10 is what the corpus says.

**The manual admits only one composition.** The 10 could arise only as
6 (Dynamic *Register*, Long) + 4 (EA), but Table 8-8's Register entry
carries **no `+`**, so no effective-address time may be added to it.
Under the manual's own stated rule the Register row cannot compose with
Table 8-1 at all. There is no reading of the Authorized source that
yields 10.

**Resolution (S-6, and Manifest §11.1).** The corpus is generated from
MAME's microcoded core, is not an Authorized Technical Ground Truth
source, and its own README warns that MAME's bugs are reproduced in it.
The manual outranks it. **We implement 8 (2/0)** and record the
divergence rather than silently matching the corpus to raise a
percentage.

**H-1, with its trigger.** Hypothesis: the manual's composition is
correct and the corpus is wrong for this cell. It falls if a bus-level
hardware trace, or a Motorola cell that explicitly addresses an
immediate destination for dynamic BTST, shows 10. Until then the
divergence is a **declared, expected** disagreement of the R0367 track,
and the first entry in its ledger — S-6 working as designed rather than
being tested for the first time in an emergency.

## F-4 — Legality, established rather than assumed

The corpus contains cases for `BTST Dn,#<data>` (dynamic) and **none**
for `BTST #n,#<data>` (static). That matches the MC68000's rule that
the immediate destination is available to BTST alone — BTST does not
write its destination, so `#<data>` is a legal *data* addressing mode
for it while remaining illegal for BCHG/BCLR/BSET, which are alterable.

`Scc <ea>` is **data alterable**: `Dn`, `(An)`, `(An)+`, `-(An)`,
`(d16,An)`, `(d8,An,Xn)`, `(xxx).W`, `(xxx).L`. Not `An` direct, not
PC-relative, not immediate. This release adds the seven memory modes;
`Dn` already exists.

## F-5 — The DBcc adjacency hazard (blocking, and why the masks are
narrow)

`Scc` is `0101 cccc 11 mmmrrr`. **`DBcc` is `0101 cccc 11 001 rrr`** —
the same 10 leading bits, distinguished only by mode `001`, which for
Scc would be `An` direct and is illegal.

A single row per condition with mask `0xFFC0` would therefore swallow
DBcc entirely. Relying instead on ADR-0018's first-writer-wins ordering
to protect DBcc would make correctness depend on table order — implicit,
fragile, and exactly the kind of unexplained behavior §7.2 forbids.

This release therefore uses **narrow, explicitly disjoint masks**, the
same shape the 280 MOVE rows and the 29 BTST rows already use: per
condition, five rows at mask `0xFFF8` (modes 010–110) and two rows at
mask `0xFFFF` (`(xxx).W` = `…F8`, `(xxx).L` = `…F9`). Mode `001` is
never covered by any new row, so DBcc is untouched by construction and
not by luck.

16 conditions × 7 modes = **112 new rows**, plus 1 for BTST.

## F-6 — No new ADR

Reasoned fresh. No new mechanism, no new CPU state, no boundary moved.
Both forms are existing mnemonics gaining addressing modes through
**ADR-0017's generic effective-address layer**, which exists for exactly
this; `ea_write` already refuses non-alterable modes explicitly, and
`ea_read` already serves `#<data>`. Dispatch is ADR-0018's index,
unchanged — 113 more rows.

Gate Model Policy: no escalation trigger. Gate 0 finds no genuinely new
architecture or CPU state, so Gates 2–5 stay on the main session.
