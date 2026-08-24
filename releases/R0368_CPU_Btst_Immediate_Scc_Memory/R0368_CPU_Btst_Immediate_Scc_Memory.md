# R0368 — BTST Dn,#<data> and Scc with a Memory Destination

**Status:** FROZEN
**Opened / frozen:** 2026-08-25
**Model / effort:** Fable, effort Max (read from the settings in force).
**New ADR:** none — see `docs/README.md`.

## 1. Purpose

Francesco: *"chiudi le due forme e poi rivalutiamo l'adozione di
MCL68."* This release closes the two, and only the two.

They were found by an exploratory probe (Roadmap §6, discarded) that
measured this CPU's decode coverage against MicroCoreLabs' MCL68
opcode suite: **763 distinct opcode words, 758 decoded (99.3%)**, the
misses being `FFFF` (Easy68K's `SIMHALT` marker, not an instruction)
and exactly two real forms.

## 2. Scope

**In scope**
- `BTST Dn,#<data>` — the dynamic BTST with an immediate destination.
- `Scc <ea>` for **every** data-alterable memory mode, all 16
  conditions — 112 rows, not just the `(xxx).L` the probe happened to
  execute. Implementing to a test rather than to the architecture is
  the hidden compatibility hack §7.2 forbids.

**Out of scope, explicitly**
- Adopting MCL68 as a validation harness. Francesco reserved that
  decision; §8 supplies the evidence for it and nothing more.
- The ABCD divergence this work uncovered (§8) — a real finding, and
  deliberately not chased here.
- `src/hal/rpi4/` and anything on physical hardware.

## 3. Ground truth (Gate 0, F-1)

Consulted directly: the **MC68000 8-/16-/32-Bit Microprocessors User's
Manual**, Section 8 (16-bit timing, the section that governs a 68000 at
Amiga bus width). The UM-for-PRM substitution is this project's
existing disclosure (§4.3.1).

- **Table 8-1** — `#<data>` Immediate: **4 (1/0)** byte/word.
- **Table 8-8** — BTST Byte: Dynamic/Register —, Dynamic/**Memory
  4 (1/0)+**, Static/Register —, Static/Memory 8 (2/0)+; BTST Long:
  Dynamic/Register 6 (1/0), Static/Register 10 (2/0).
- **Table 8-6** — `Scc Byte, False  4 (1/0) | 8 (1/1)+` and
  `Scc Byte, True  6 (1/0) | 8 (1/1)+`.

Table 8-6 is the load-bearing one: the memory form is **8 (1/1) for
both outcomes**. Unlike the register form, Scc writes its byte whether
the condition holds or not, so nothing but the value written is
outcome-dependent. Getting that wrong is invisible in the register
form, so `tests/machine/test_cpu_timing_scc.c` asserts every new cell
with the condition **false**.

## 4. The DBcc adjacency hazard, and why the masks are narrow

`Scc` is `0101 cccc 11 mmmrrr`; **`DBcc` is `0101 cccc 11 001 rrr`** —
the same ten leading bits, separated only by mode `001`, which for Scc
would be `An` direct and is illegal.

One row per condition at mask `0xFFC0` would swallow DBcc whole.
Leaning on ADR-0018's first-writer-wins ordering to protect it would
make correctness depend on table order — implicit and fragile, exactly
what §7.2 forbids. This release therefore uses narrow, explicitly
disjoint masks: per condition, five rows at `0xFFF8` (modes 010–110)
and two at `0xFFFF` (`(xxx).W`, `(xxx).L`). **Mode 001 is covered by no
new row at all**, so DBcc survives by construction, and
`test_scc_memory_rows_do_not_swallow_dbcc` executes `0x54C8` and
asserts it still decrements D0 and takes its displacement.

## 5. The one divergence, and how it was resolved (H-1)

`BTST Dn,#<data>`: the manual composes **4 + 4 = 8 (2/0)**. The R0367
reference corpus reports **10**, unanimously across all 58 of its
cases.

The extraction is not in doubt: the same method reproduced **20 of 20**
BTST cells this project already implements — every dynamic and static
form, register and all nine memory modes — exactly.

But **the manual admits no composition that yields 10.** The only
arithmetic reaching 10 is 6 (Dynamic/Register) + 4 (EA), and Table
8-8's Register entry carries **no `+`**, so no effective-address time
may be added to it. There is no reading of the Authorized source that
produces the corpus's number.

The corpus is generated from MAME's microcoded core, is not an
Authorized Technical Ground Truth source, and its own README warns that
MAME's bugs are reproduced in it. **The manual outranks it** (§11.1).

**We implement 8 (2/0).** The divergence is recorded as **H-1**, with a
falsifying trigger: it falls if a bus-level hardware trace, or a
Motorola cell that explicitly addresses an immediate destination for
dynamic BTST, shows 10. The timing test carries that reasoning inline
so the deliberate disagreement cannot later be mistaken for a bug.

This is R0367's specification S-6 doing its job on its first real case:
a disagreement was treated as a question, investigated against the
manual, and resolved in the manual's favour — not silently tuned away
to raise a percentage.

## 6. Result

Against the R0367 reference-vector track:

| | registers | sr | pc | memory | cycles |
|---|---|---|---|---|---|
| **Scc** (2500) | 100% | 100% | 100% | 100% | **100%** |
| **BTST** (2500) | 100% | 100% | 100% | 100% | 97.68% |

Scc is **2500/2500 on all five dimensions** — 16 conditions across
every addressing mode, cycle counts included.

BTST's 58 cycle misses are **exactly and only** the 58
`BTST Dn,#<data>` cases of §5. Nothing else in the family moved.

## 7. Verification

- `cmake --build build --target verify` — **25,414 PASS, zero FAIL.**
- Release configuration builds clean, zero warnings (R0364's lesson:
  `verify` builds Debug only).
- `test_cpu_dispatch_index.c`'s exact ADR-0018 counts were updated:
  1,394 → **1,507** rows, 44,944 → **45,624** covered opcodes, 20,592 →
  **19,912** uncovered. The new figures were **predicted from the
  arithmetic before being measured** (8 opcodes for the BTST row; 16 ×
  42 = 672 for Scc; 680 total) and the test's independent count
  confirmed 45,624 exactly — so the 113 rows cover precisely what was
  intended, with no overlap and nothing wasted.
- 12 new semantic tests and 8 new timing tests, all passing.

## 8. What this uncovered, and did not chase

With both forms closed, the MCL68 probe advances from 366 executed
instructions to **334,880** — roughly 915× further — and then stops on
a genuine *semantic* assertion, not a decode gap: the suite's exhaustive
**ABCD** test (10,000 combinations). Our carry count is exactly right
(`d4 = $5AFC`, as the suite expects); our **sum of results** is not
(`d5 = $1C4E44` against `$1C9A34`).

Corroborated independently, and quantified, against the reference
vectors: **ABCD agrees on registers 88.84%, sr 67.88%, memory 90.72%.**

Two independent sources — a hand-written suite whose oracle is Easy68K,
and a corpus generated from MAME — agree that this CPU's decimal
arithmetic is wrong. That is exactly the class of defect a self-authored
test suite cannot find, and it is registered as the next release's
subject, not folded into this one.

## 9. Accuracy classification

**Historically accurate** for both forms, with one **disclosed
deviation from the reference corpus** (H-1, §5) which is an agreement
with the Authorized source, not a departure from it.
