# R0352 — Gate 0 Design Record: the Timed Bus Path (evidence base for ADR-0015)

**Phase:** Machine Timing design phase (CLAUDE.md model override in force)
**Configured model, stated per the No Magic principle (Manifest Sec 7.2),
read from the settings actually in force, not assumed:** repository pin
`.claude/settings.json` = `fable` with `fallbackModel: ["opus"]`; session
set to `claude-fable-5[1m]` by Francesco at the CLI (2026-08-23);
`~/.claude/settings.json` carries `effortLevel: "xhigh"` — the nominal
xhigh/"Max" discrepancy flagged at R0326 remains open and is restated
here rather than resolved silently.
**Date:** 2026-08-23

This record is the evidence base for ADR-0015. It contains only what was
verified this session against the current code and the primary-source
material on hand; the decisions themselves are in the ADR.

---

## 1. The obligation inventory (what ADR-0015 must settle)

Collected from ADR-0013 (Alternatives C (a)–(i), Decisions 2, 3, 5, 6,
Future Implications), ADR-0014 (obligation C(g) handoff), and the
milestone state file's registry:

| # | Obligation | Source |
|---|---|---|
| (a) | Form of the timed/untimed distinction | ADR-0013 C |
| (b) | Meaning of `const am_memory_t *` once a read advances the machine | ADR-0013 C |
| (c) | Full sub-CCK order list at each CCK | ADR-0013 C, Sec 17.5 |
| (d) | Word order of a 32-bit access's two bus cycles | ADR-0013 C (Figure 2-6) |
| (e) | Step contract on mid-instruction handler failure | ADR-0013 C |
| (f) | Bus attached from `am_machine_init` onward, asserted by test | ADR-0013 C |
| (g) | Single owner of the per-instruction bus-cycle count | ADR-0013 C; ADR-0014 handoff |
| (h) | Breaking the Memory → Bus → Chipset → Memory module cycle | ADR-0013 C |
| (i) | Reset-sequence bus cycles; subsystem reset order; initial slot phase | ADR-0013 C (IR F-09) |
| — | `am_machine_step` clauses (ii)–(iii) | ADR-0013 Decision 2 |
| — | Even-slot rule (H-3), parity from structure not labels (F-13) | ADR-0013 FI |
| — | Interrupt boundary poll (level 0), sample point H-7, IACK duration H-6 | ADR-0013 FI |
| — | STOP state; ADR-0012's "both halves together" | ADR-0013 FI |
| — | Structural confirmation of Decisions 5 and 6 | ADR-0013 D5/D6 |
| — | H-8's named consequence (negative remainder on deep-EA Group 0) | state file, R0326 |
| — | S-2: whether a locked-bus-cycle primitive is introduced for TAS | state file, R0340 |
| — | Split STOP+poll into a follow-up Release? | ADR-0013 FI (IR F-10) |

## 2. What was verified against the code, this session

### 2.1 The module surfaces as they stand

- `am_memory_t` = `{ int initialized; unsigned char data[1024]; }`; the
  six accessors; reads take `const am_memory_t *`. No bus, no map.
- `am_machine_t` = `{ cpu, memory, timing, chipset, initialized }` by
  value; `am_machine_step` implements clause (i)'s not-yet-driven case
  only (one `am_timing_tick`).
- `am_chipset_t` = `{ int initialized; }` — placeholder, no members, no
  tick function.
- `am_timing_t` — real since R0325: `cck`/`hpos`/`vpos`/`frame`,
  `am_timing_tick`, per-standard constants.
- `am_machine_reset` order today: **cpu, memory, timing, chipset** — any
  timed reset access would charge onto a clock that is reset immediately
  after it, which is the operative defect of this order. (An earlier
  draft of this record also claimed the CPU "reads pre-reset storage
  contents" here; that was wrong — `am_memory_reset` deliberately
  preserves contents, per its own comment — and was corrected under Gate
  2 union item 5.) Obligation (i) is real, not theoretical.

### 2.2 A design collision found: whole-struct machine memcmp vs wiring pointers

`test_machine_skeleton.c` asserts `memcmp(&a, &b, sizeof(a)) == 0` for
two **independently declared** `am_machine_t` instances (init
determinism, reset idempotence). Any stored wiring pointer
(`memory.bus → &machine->bus`, `bus.timing → &machine->timing`) differs
between two instances at different addresses, so **the attachment design
ADR-0013 C3 adopted is structurally incompatible with cross-instance
whole-struct memcmp**. One of the two must be refined; ADR-0015 decides
which and how (Decision 8). Meanwhile the 48 suites that memcmp a bench
`am_memory_t` snapshot against itself are unaffected (same instance,
same NULL bus in both copies).

### 2.3 `const am_memory_t *` usage measured

Only **3** intermediate signatures inside `am_cpu.c` hold
`const am_memory_t *` (e.g. `resolve_dbcc`); the ~1,300 accessor call
sites pass a non-const pointer down. So either resolution of (b) is
cheap at the signature level; the decision turns on the honesty of the
`const` contract, not on churn.

### 2.4 STOP has no state today

`handle_stop` sets `sr`, advances `pc`, publishes X-C1, returns — the
"halt until interrupt" half is explicitly documented in the handler as
unobservable under the current single-call model. There is **no
`stopped` field on `am_cpu_t`**. Clause (i)'s stopped case therefore
requires new CPU execution state, introduced by the Release that wires
the boundary poll (ADR-0012's "both halves together").

### 2.5 The exposure mechanism is complete and load-bearing

As of R0351, **all 1,165 dispatch rows publish** (`EXACT`/`MAXIMUM`/
— the figure corrected from this record's original "1,164" by Gate 2
pass 2 (Appendix A.4): the campaign's counting regex missed the NOP
row's literal `0xFFFFu` mask — (
`CONVENTION`); no row reads `UNAVAILABLE`. The remainder charge at each
instruction boundary can therefore be computed from
`cpu->last_instruction_timing` for **every** decodable instruction —
the precondition ADR-0014's campaign was run to establish. Instruction-
originated exceptions already publish through the central publisher
(X-C2 et al.), so clause (iii) charging covers them with no extra
mechanism. Every published `n` in the campaign is even (68000 clock
counts come in CCK pairs); the implementation Release asserts this
rather than assuming it.

### 2.6 Interrupt entry publishes nothing today

`am_cpu.h` states it explicitly: "am_cpu_request_autovector_interrupt
publishes NOTHING: vectors 24-31". R0326 deliberately excluded
interrupt-entry cost (H-6). The Release that wires the boundary poll
must attach it (as a numbered convention — see ADR-0015 Decision 10).

## 3. What was verified against the primary sources, this session

The R0325 research session's extracted source text survives in this
session's scratchpad (`um.txt` — M68000 User's Manual, ninth edition,
pre-extracted text; the same PRM-encrypted / UM-substitution disclosure
as R0324 and R0325 applies and is restated here).

### 3.1 Obligation (d): the 32-bit word order is settled by TEXT, not by figure

ADR-0013 asked for Figure 2-6 "transcribed from the page image". The
figure's text extraction is layout-garbled and was **not** relied on.
The adjacent normative text suffices, transcribed verbatim:

> "If a long-word operand is located at address n (n even), then the
> **second word** of that operand is located at address n+2."

and, introducing Figure 2-6:

> "The numbers indicate the **order of accessing** the data from the
> processor."

Together with the big-endian word organisation (Figure 2-5's text: "the
high-order byte of a word has the same address as the word"), the word
at `n` is the high-order word and is accessed **first**; the word at
`n+2` is, in the manual's own words, *the second word*. **A 32-bit
access is two word cycles, low address (high-order word) first.** No
convention needed; this is a transcription. (The special stacking order
of predecrement pushes on real hardware, if it differs, is a
trace-stream question with zero effect on totals or grants; it is left
to the Visual68000 validation track and noted in the ADR.)

### 3.2 H-6: what the on-hand UM text does and does not settle

`um.txt` contains the VPA material (Sections 3/5, Appendix B present in
the extraction): an interrupt-acknowledge cycle terminated by VPA
"becomes a peripheral cycle" synchronised to the E clock; VPA/BERR are
sampled from S4. What the text alone does **not** yield is a usable
duration formula (Appendix B's synchronisation timing is carried by its
figures, which are not legible in text form) — and the E clock's
power-on phase is undocumented in any case. Consequence for the ADR:
the IACK duration cannot be charged from transcription today; it is a
numbered-convention decision (Decision 10), with the E-clock model
deferred to the milestone that must build one anyway (the CIAs are
E-clock peripherals — every CIA access is a VPA cycle, so the Custom
Chipset milestone needs the E clock for far more than the IACK).

### 3.2-bis H-7: Figure 5-11's named re-read, discharged by disclosure

The hypothesis register names "Figure 5-11 re-read at the bus-wiring
Release". Figure 5-11 lies within the consulted extraction but is a
waveform figure, illegible in text form — the same limit disclosed for
Appendix B above. H-7's boundary-sampling convention (sample at the
step's start, the same CCK as the previous boundary) therefore stands
unchanged and remains open; the re-read obligation is discharged by this
disclosure, not skipped silently (Gate 2 union item 9).

### 3.3 H-3 parity, taken from structure (F-13 discipline)

Figure 6-9's structure (F-5) places the fixed channels — refresh, disk,
audio, sprites, and lores planes 1–4 — on the **odd** positions of each
line; four-plane lores leaves the alternate (even) slots to the 68000
(F-7's cross-check). The CPU-eligible parity is therefore **even
`hpos`**, chosen from the figure's structure, not from the chapters'
inconsistent labels (F-13). Note the parity is a property of `hpos`,
not of `cck`: PAL lines are 227 CCK long (odd), so absolute-CCK parity
flips every line while the slot grid does not.

### 3.4 The reset-sequence arithmetic (obligation (i)) checks out

Table 8-14 RESET = 40(6/0) = 20 CCK. `am_cpu_reset` performs two
`read32` = 4 word cycles. With the clock reset first and grants at even
`hpos` 0/2/4/6 (back-to-back, 2 CCK each), the fetches end at cck 8; a
12-CCK remainder charge lands the machine at **cck 20 = the documented
40 clocks** exactly. The two documented-but-unperformed reads are the
handler-prefetch pair (S-1), the same −2 shape the campaign recorded
across Table 8-14 entries — a new exception-list entry for the reset
sequence is owed by the implementation Release (X-P15 proposed).

### 3.5 H-8's named consequence is real and must be resolved here

Worked example already in the record (state file, H-8): a deep-EA
Group-0-consumed execution can make more word cycles than its published
X-C2 cost covers. (H-8's own illustration, `MOVE.L (xxx).L,(xxx).L`,
turned out at Gate 3 not to exist in this codebase's dispatch surface —
no memory-to-memory MOVE row is decoded; the implemented and tested
example is `ADDI.L #imm,(xxx).L` trapped on its destination read:
14 word cycles = 28 CCK against the published 25. The phenomenon, not
the example, is what H-8 names.) Under the
bus path those cycles are **already charged when granted** — a grant
cannot be uncharged — so the boundary remainder would be negative.
ADR-0013 3(c) forbids silent clamping; ADR-0015 must register the
resolution as a numbered convention (Decision 7 → X-C6).

## 4. Sources

- ADR-0013 (Accepted), ADR-0014 (Accepted) — read in full this session.
- R0325 `docs/research_machine_timing_ground_truth.md` (F-1…F-13,
  H-1…H-8, S-1) and `docs/machine_timing_architecture.md` Secs 4–9, 12.
- `um.txt` (M68000 UM, ninth ed., pre-extracted text; scratchpad copy of
  the R0325 session's source) — Sections 2 and 5 quoted above verbatim.
- Current code: `am_machine.h/.c`, `am_memory.h/.c`, `am_timing.h/.c`,
  `am_chipset.h/.c`, `am_cpu.h`, `am_cpu.c` (STOP handler, dbcc
  resolver, exposure publisher), `test_machine_skeleton.c`.
