# R0425 (DS-1) — Gate 0 research record

**Status:** IN PROGRESS. **Protocol:** `docs/guides/GATE0_RESEARCH_PROTOCOL.md`
(Family A completeness; Family B source weighting).

## Dependency analysis (for the Gate Model Policy escalation decision)

**Genuinely new CPU state: YES.** The MC68000 prefetch queue (the
two-word instruction pipe and its refill discipline) is not currently
modelled — the CPU carries no prefetch registers; S-1 is precisely the
statement that it does not. Introducing the queue changes the core
fetch/execute path. **Escalation decided here, once:** Gate 2 →
`gate-architecture-review` (Opus); Gate 3, if approved → Opus.

## The deviation inventory this release must discharge (Family A)

> **CORRECTED at Gate 2 (2026-09-02).** The first pass of this section
> enumerated only the deviations named in the state file's own list
> (X-P8/9/10/11/16, X-C1) and wrongly called it "complete" — an
> enumeration-from-memory that violated the standing blast-radius-sweep
> rule. The Gate 2 review (FAIL, Condition B1) caught it. A full-repo
> sweep (`grep -rhoE "X-P[0-9]+" src specs releases docs`) is below;
> it is the authoritative inventory.

Swept `src/machine/am_cpu.c`, `specs/`, and prior release specs for
every S-1-rooted deviation. Each is currently disclosed via a numbered
convention with the standing trigger "bus-trace evidence"; this release
is that trigger arriving as a MODEL.

- **S-1** — root: no fetch-ahead; opcode reads performed inline instead
  of being charged to the previous instruction's prefetch. Correct on
  total clocks, wrong on *when* each access lands. (`am_cpu.c:1047`,
  `1386`, `1429`; `R0326 accuracy_classification.md`.)
- **X-P8** — BRA byte form 1 read short (`am_cpu.c:1059`).
- **X-P9** — BSR byte form 1 read short (`am_cpu.c:1060`).
- **X-P10** — DBcc counter-expired: the third read is prefetch the
  model omits (`am_cpu.c:1063`).
- **X-P11** — JMP (An), JMP (d8,An,Xn), JMP (d8,PC,Xn), JSR (An): each
  1 read short (`am_cpu.c:1078`, `1088`–`1095`).
- **X-P16** — interrupt autovector entry: the handler-prefetch pair
  (partly; the acknowledge half is ADR-0012's scope) (`am_cpu.c:1428`).
- **X-C1** — STOP printed 4(0/0), unreproducible without the prefetch
  stream; the model really performs 8(2/0) (`am_cpu.c:1381`;
  `R0326 accuracy_classification.md:29`).
- **DS-3 / DS-4** — **CORRECTED at Gate 2 (C1): these do NOT discharge
  with DS-1.** The state file / campaign register had labelled them
  "prefetch class; discharges with DS-1," but the campaign register's
  own root columns show DS-3 = S-3 = X-P12 (MOVEM) and DS-4 = S-4 =
  X-P14 (MOVE-from-SR). R0347 §5 establishes MOVEM's extra word as a
  transfer-loop behaviour, not prefetch; R0349 §7 establishes X-P14 as a
  two-handler inconsistency (repaired at R0379, frozen). Both are
  therefore non-prefetch and OUT of R0425; the mislabels are corrected
  in `CORRECTNESS_CAMPAIGN_STATE.md` and the state file.

## Source plan (Family B — weighting) — THE SUBSTANTIAL WORK, NOT YET WRITTEN

The prefetch *bus* behaviour (when the refill cycle happens, the
IRC/IR/IRD staging, the always-one-word-ahead invariant) is **not** in
the programmer-facing MC68000 Programmer's Reference Manual (§4.3.1) —
confirmed by sweep (`prmtext.txt`: "prefetch" appears only in a CPU32
stack-frame figure, not the 68000 bus model). It must be sourced from:

1. **MC68000 User's Manual** (`MC68000UM.pdf`, scratchpad) — bus
   operation and instruction-execution chapters. Primary for the bus
   placement.
2. The **instruction-timing tables** already in hand (Chapter 8, the
   source of every X-P cell) — the arithmetic of "1 read short"
   directly encodes where the missing prefetch read belongs.
3. Cross-check against the **Emu68 secondary reference** (approved
   secondary only, never primary or donor) and any bus-trace precedent.

**Open research questions to answer before the ADR:**
- The queue's reset/power-up state and the first-fetch sequence.
- Exactly where the refill access sits relative to execute, and how
  that maps onto the R0395 fixed DMA slot grid (H-2/H-3's first real
  CPU-side stress).
- The mapping from each discharged X-P/X-C1 cell to its now-EXACT
  placement — the acceptance evidence.

## Note on authorized sources

If the bus-level prefetch behaviour proves to rest on the User's Manual
rather than the PRM named in §4.3.1, that is a source-scope question
for the ADR to state explicitly (the manuals are a family, not a single
book), not a silent widening — recorded here so Gate 2 sees it.

---

## Gate 0 findings (2026-09-02 research pass)

### F1 — the authorized timing ground truth (in hand, MC68000UM/um.txt Section 8)

The combined M68000 User's Manual Section 8 ("16-Bit Instruction
Execution Times") is the (n,r,w) ground truth for the MC68000: read and
write cycles are four clock periods; the format is `n(r/w)`; and — the
load-bearing note — **"The total number of clock periods (n) includes
instruction fetch and all applicable operand fetches and stores."** The
prefetch EFFECT is thus baked into every printed cell. The read-cycle
bus timing (S0–S7) is documented in the bus-operation section.

### F2 — SOURCE GAP: the plain-68000 prefetch MECHANISM is not in this manual

Sweeping `um.txt`, the word "prefetch" appears only in **MC68010**
contexts (loop mode; the bus-error stack-frame's "advanced by as many
as five words … the prefetch mechanism on the MC68010"). The plain
MC68000's prefetch pipe (the two-word queue, IRC/IR/IRD staging, the
exact points at which each prefetch read is issued, branch flush/refill)
is **not described** in the combined 1993 manual — it carries the
effect (F1) and the bus-cycle timing, but not the mechanism. The
authoritative primary source for the mechanism is the original MC68000
User's Manual instruction-execution section; the cycle-exact placement
is the domain of the Visual68000 validation track (the project's stated
end-goal oracle, a track after the current CPU sequence).

### F3 — our own architecture (the seam the model plugs into)

`am_bus_cpu_cycle(address, is_write, width, class, storage)`
(`src/machine/am_bus.c`) is where each CPU word access meets the R0395
fixed slot grid: it advances to the next CPU-eligible slot (EVEN hpos,
not taken by an Agnus claimant), charging `waits` (mis-phase, H-3),
`steal_wait` (a CPU slot Agnus/Copper took, R0410/R0411) and `e_wait`
(E-clock, R0408), then transfers. The CPU model calls it in sequence as
it executes. **S-1 today issues each opcode fetch INLINE where the
instruction executes.** The prefetch model must instead issue the
fetch-ahead of the next opcode word at the current instruction's TAIL,
so it lands in a different slot — this is the cycle-placement change the
Blitter's contention model requires, not mere (r) accounting.

### F4 — the modelling question the ADR must resolve

Two levels are possible, and the ADR must choose (and Gate 2 weigh):
1. **(n,r,w)-discharge level** — correct each instruction's read count
   and issue the fetch-ahead as the instruction's final bus cycle, from
   the timing tables + F1. Grounded entirely in authorized in-hand
   data; discharges S-1 and the X-P/X-C1 cells; places the prefetch at
   the instruction tail (defensible, table-consistent).
2. **Cycle-exact pipe level** — model IRC/IR/IRD and the exact refill
   points per the mechanism (F2). Needs the original MC68000 UM or
   Visual68000 traces; higher fidelity, but rests on a source not yet
   in hand.

The recommendation carried into the ADR: level 1 is the Smallest
Correct Change (§6.5) that discharges S-1 and serves the Blitter, with
the residual cycle-exact placement (level 2) named against the
Visual68000 track — provided the mechanism sourcing below confirms the
tail-placement is faithful, not a convenient guess.

### F5 — mechanism sourcing (Family B weighting) and its honest provenance

The prefetch MECHANISM (F2's gap) was cross-checked against external
sources under the source-weighting discipline:

- **Primary, in hand, highest weight: the MC68000 UM Section 8 timing
  tables + F1's note.** Every (n,r,w) cell already encodes the prefetch
  effect. The model rests here.
- **Confirming, secondary: the decapped-68000 microcode
  reconstruction** (the community/Visual68000 lineage). It describes
  the register chain **IRC → IR → IRD** (IRD holds the executing
  opcode; IR the next; IRC the incoming word) and states the timing:
  *"at an appropriate time during the execution of each instruction, a
  prefetch microinstruction … transfers the first word of the next
  instruction from IRC into IR and loads the next word from memory into
  IRC."* This CONFIRMS that placing the fetch-ahead during/at the tail
  of the current instruction is faithful — it is not a modelling
  convenience.
- **Rejected as a source (recorded, No Fabricated Knowledge §6.4):** a
  web search surfaced "instruction prefetch" patents; on checking,
  US4561052 is **Toshiba's** (inventor Tateno, 1981), not Motorola's
  and not about the 68000. It is NOT cited or relied on.

**Conclusion.** The tail/during-execution placement is source-faithful.
The exact intra-instruction cycle of each prefetch is per-instruction
microcode detail whose authoritative oracle is the Visual68000 track
(the project's stated end goal), not any manual in hand — so it is the
named residual, not a fabrication risk.

## Full-repo S-1-prefetch family sweep (Gate 2 re-sweep, authoritative)

`grep -rhoE "X-P[0-9]+"` across `src/ specs/ releases/ docs/` returns
X-P1…X-P16. Dispositioning each by ROOT (the spec that defines it):

| Dev | Instruction(s) | Printed → model today | Root | Post-R0425 route |
|-----|----------------|------------------------|------|------------------|
| X-P1 | Bcc.B taken (NOT BRA — `handle_bra` is not resolver-shared, R0021) | 10(2/0)→(1/0) | S-1 | taken-branch refill (D4) |
| X-P2 | TRAP #n | 34(4/3)→(3/3) | S-1 | exception-entry refill (D4) |
| X-P3 | Privilege Violation entry | 34(4/3)→(3/3) | S-1 | D4 |
| X-P4 | Divide by Zero entry | 38(4/3)→(3/3) | S-1 | D4 |
| X-P5 | Address Error entry, data access | 50(4/7)→(3/7) | S-1 (+X-C2) | D4 refill; X-C2 pre-fault residual stays |
| X-P6 | Address Error entry, odd-pc instr fetch | 50(4/7)→(2/7), −2 | S-1 (+X-C2) | needs fault-composition (M1); PARTIAL |
| X-P8 | BRA.B | 10(2/0)→(1/0) | S-1 | BRA-own refill (D4) |
| X-P9 | BSR.B | 18(2/2)→−1 | S-1 | D4 |
| X-P10 | DBcc counter-expired | 14(3/0)→−1 | S-1 | DBcc-specific 3rd read (M2) |
| X-P11 | JMP (An)/(d8,An,Xn)/(d8,PC,Xn), JSR (An) | −1 each | S-1 | target refill (D4) |
| X-P13 | MOVE to SR ×12, ANDI/EORI/ORI to CCR&SR ×6, RTS/RTE/RTR ×3 | −1 each | S-1 | SR-change + return refill (D4, B2); CCR-form cause is a Gate 3 sourcing item |
| X-P15 | RESET sequence | 40(6/0)→(4/0) | S-1 | reset fill (D3) |
| X-P16 | Interrupt autovector | 44(5/3)→(2/3) | S-1 (+X-C7) | handler-fetch pair →(4/3); PARTIAL — IACK read stays CONVENTION |
| X-C1 | STOP | 4(0/0)→8(2/0) | S-1 | queue-resident words (D2/D4) |

**RTR dual status:** RTR is both **X-C5** (a numbered convention, real
20(4/0) exceeds printed on the pop side) AND an **X-P13** member (the
−1 prefetch shape). The ADR must handle both facets, not silently one.

**Correctly EXCLUDED** (roots are NOT prefetch — verified at source,
not misses; receipts per Gate 2 C4): X-P7 (TAS, S-2 — R0340 §7), X-P12
(MOVEM, S-3 — R0347 §5, "a hardware behaviour of the transfer loop, not
instruction prefetch"; = DS-3), X-P14 (MOVE-from-SR RMW, S-4 — R0349 §7,
"neither prefetch nor a manual artefact but an inconsistency between two
handlers," repaired at R0379 frozen; = DS-4).

## Gate 0 verdict

New CPU state confirmed (→ Opus for Gate 2/3). Timing ground truth in
hand (F1); mechanism confirmed (F5). Inventory: the full sweep above is
authoritative (the earlier "complete" claim is retracted). The ADR
proposes the **level-1 model** (F4) — prefetch queue, fetch-ahead at
the instruction tail on the R0395 grid — routing every family member
above, with X-P6/X-P16 partial, the CCR-refill cause and DBcc quirk as
Gate 3 sourcing items, and cycle-exact placement a Visual68000
residual. No cell is pre-declared EXACT before its Gate 4 test.

## Clean-sweep receipt (Gate 2 attempt 3, C1 — 2026-09-02)

The incomplete-sweep defect recurred three times (B1 → the campaign
register → the ledger/covering-note, missed because the earlier grep
used "prefetch class" and the covering note wrote "prefetch-class").
This receipt replaces the "done" assertion with the actual commands and
their disposition, per the reviewer's request.

**Command (all lexical variants, whole repo):**
```
grep -rniE "prefetch[ -]?class|discharge[s]?.{0,40}DS-1|DS-1.{0,40}discharge|prefetch implementation release" --include=*.md .
grep -rniE "(X-P12|X-P14|DS-3|DS-4).{0,60}(prefetch|discharge)|(prefetch|discharge).{0,60}(X-P12|X-P14|DS-3|DS-4)" --include=*.md .
```

**Live (editable) documents — all corrected:**
- `PROMPT_CAMPAIGN_LEDGER.md:245` — corrected (X-P12/DS-3 not prefetch).
- `docs/roadmap_v1_4_covering_note.md:135` — corrected.
- `CORRECTNESS_CAMPAIGN_STATE.md:411-412, 443-455` — corrected (rows +
  Class P over-claim).
- `CUSTOM_CHIPSET_MILESTONE_STATE.md:359, 804` — corrected.
- The three R0425 artifacts — correct.

**Frozen history — dispositioned, NOT edited (§11.2 forbids editing
frozen artifacts):**
- `releases/R0348_...:67` — "five separate prefetch entries (X-P1, X-P8
  through X-P12)" groups X-P12 as prefetch. Imprecise, but frozen, makes
  no discharge-with-DS-1 claim, and does not name R0425. Left as frozen
  history; the erratum is recorded here.
- `releases/R0410_.../docs/gate2_review_attempt2.md:136` — a frozen Gate
  review calling DS-1…DS-4 "the prefetch/TAS family." Loose but frozen
  and historical; no live claim. Left as-is.
- `MACHINE_TIMING_MILESTONE_STATE.md:1584-1586` — closed history;
  already states X-P14/S-4 correctly for its date ("non S-1";
  "registrata, non riparata" pre-R0379). Accurate for its time; no edit.

**Result: zero remaining live false-premise claims.** Every surviving
hit is either a correction or frozen history dispositioned above.
