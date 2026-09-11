# Strategic Roadmap v1.4 — Covering Note

> **Status, 2026-09-11 (R0455): APPROVED by Francesco on 2026-09-10**
> ("approvo Roadmap v1.4", in the same message that closed Custom Chipset
> and opened Historical Boot). v1.4 is the Roadmap in force, and v1.3 is
> history. The paragraph below is the note as written on 2026-08-26.

**Status: a proposal for Francesco's approval.** v1.3 remains in force
until he approves; both coexist. The Roadmap is non-normative — it
provides direction, and the commitment lives in releases (§28.2). No
code, no specification, and `git diff` on `src/`, `include/`, `tests/`
is empty.

**What was read.** `Aminds_Strategic_Roadmap_v1.3.md` and ADR-0008 **in
full**; R0397's chipset opening plan in full; Manifest §1.5, §14.4,
§19.2, §19.5, §19.6, §21.3, §21.4, §28.2, §28.5, §33.3, §34.5, §34.7 at
the named sections; R0375's and R0377's figures and R0383's recorded
question rather than the whole documents; `CLAUDE.md` and the active
state file as orientation.

## Citations: 14 checked, 1 failed

Every quotation and section reference was verified against the actual
text. **One failed, and it is the most consequential one in the
prompt.**

| claim | result |
|---|---|
| ADR-0015 Decision 5 contains `n/2 − 2·cpu_word_cycles` and *"idle CCKs tick Timing and participants; no arbiter test"* | ✅ **verbatim** (the phrase spans a line break, which is why a naive grep misses it) |
| **X-P13 covers RTS/RTE/RTR at −1 read** | ❌ **FALSE — twice.** X-P13 is `ANDI/EORI/ORI to CCR/SR`, Table 8-12's 20(3/0) forms. And **no class-P entry names RTS, RTE or RTR at all** |
| X-P1 covers taken byte branches at −1 read | ✅ *"Bcc.B taken; BRA.B"* |
| 5.095 s / 38.000 s / 7.45× | ✅ R0375 |
| 49.38× host, Apple M1 Pro `-O3`, 0.770 s | ✅ R0377 |
| 54 MHz `CNTFRQ_EL0` | ✅ |
| 3,546,895 CCK/s PAL | ✅ |
| R0374 §8's two levers, `-O3` and `-mcpu=cortex-a72` | ✅ both |
| ADR-0008's trigger wording | ✅ **with a correction**: the prompt's quotation omits *"or a hardware tick source in the Machine Timing milestone."* v1.4 quotes it whole |
| Manifest §19.5, §19.6, §19.2 (Copper, Blitter, Agnus coordinating) | ✅ |
| Manifest §21.3's pipeline, §21.4, §1.5, §14.4, §34.5, §34.7 | ✅ |
| `src/hal/rpi4/` has no display, audio or input code | ✅ boot, MMU, UART0, guest loader |
| Manifest §28.5 places design questions at Gate 2 | ✅ |
| R0378's Gate 0: the stacked PC is *"unpredictable"* | ✅ |

**Per the prompt's own rule — a citation that does not check out does
not go into the Roadmap.** The failed one is out. v1.4's prefetch entry
cites **X-P1, X-P8, X-P9, X-P10 and X-P11** instead: the branch and
jump family, each verified, each at −1 read.

The failure matters beyond bookkeeping. Someone reading the prompt's
version would carry away that returns-from-subroutine are part of the
read deficit. **They are not, as far as the exception list records**,
and a Roadmap saying otherwise would have made a false claim about the
model's fidelity in the document people plan from.

## What changed against v1.3

| § | change |
|---|---|
| header | marked a proposal; v1.3 stays in force |
| **§8** | **Platform Output** added between Custom Chipset and Historical Boot |
| **§9 Custom Chipset** | rewritten from four bullets to: a six-step component order including **Copper and Blitter**; what is already in hand (R0394/R0395/R0396); ADR-0008's obligation at Paula; the prefetch trigger before the Blitter; a measurement cadence; the held reserve |
| **§9 Platform Output** | new milestone description, with the fidelity question named as needing its own ADR |
| §9 Historical Boot onward | unchanged |

Everything else in v1.3 is untouched.

## Two things this note declines to do

**It does not decide P1-f.** The proposed source-consultation release is
below, with its alternative, unadopted.

**It does not re-argue the prefetch placement.** Francesco decided it;
§9 records it and cites its reasoning to sources.

## P1-f — a proposal, not a decision

Three open questions are answered by **the same pages of the same two
sources**. Reading those pages once is cheaper and less error-prone
than reading them three times.

| | Question | Source |
|---|---|---|
| **H-6** | Autovector IACK duration and the E-clock phase convention. *Currently scheduled on the CIA release.* | MC68000 User's Manual §5, Appendix B |
| **Q2** | Does the manual place the **prefetch bus cycle** within the instruction's access sequence? If it does, **H-2 and DS-1 may close together** — which materially changes what implementing prefetch costs, since the expensive part is deciding where the access goes, not performing it | same sections |
| **Q1** | Does the AHRM characterise CPU **prefetch** against slot allocation? Chapter 6 explains why the CPU *"appears to have memory all the time"*; does anything address instruction fetch specifically, as opposed to CPU accesses generically? | AHRM ch. 6, DMA time-slot material |

**Shape:** an investigation release like R0371 and R0383 — Gate 0 only,
empty `src/` diff.

**Three constraints, recorded with it:**

- **A documented silence is a result.** If a source says nothing, that
  is reported as a finding, not as a deferral (R0367 S-6: an absent
  source may not be replaced by inference).
- **Moving H-6 here unloads the CIA release**, the densest of the
  opening group. That is the point of the placement, not a side effect.
- If H-6 stays on the CIA release, the proposal reduces to Q1 and Q2.

**The alternative, presented alongside and legitimate:** leave H-6 on
the CIA release, and let Q1 and Q2 be answered wherever the prefetch
implementation's own Gate 0 puts them. That costs a second reading of
the same pages and saves a release.

**Which I would pick, since asked:** the consultation release, with H-6
moved into it. The reason is not the saved reading — it is that Q2's
answer *changes the cost estimate of a decision already taken*. If the
manual places the prefetch cycle in the access sequence, prefetch is
substantially cheaper than the Blitter-adjacent schedule assumes, and
that is worth knowing **before** the schedule is committed rather than
during it.

**But this is not mine to adopt.** Manifest §33.3 reserves scope
expansion to explicit authorisation, and neither Francesco nor any
project artifact has asked for this release. It is in front of him; it
is not taken.

## Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| P1-a | Platform Output placed | **DONE** | v1.4 §8 (overview) and §9 (*Platform Output*), placed as a **milestone** between Custom Chipset and Historical Boot, with the reasoning and the alternative recorded | — |
| P1-b | Copper and Blitter placed | **DONE** | v1.4 §9 *Custom Chipset → Component order*: CIA A, CIA B, Agnus, **Copper**, Paula, **Blitter**, Denise, each placement justified | — |
| P1-c | Prefetch trigger before the Blitter | **DONE** | v1.4 §9 *The prefetch trigger*. **Every citation verified: 14 checked, 1 failed.** The failure — the prompt's claim that X-P13 covers RTS/RTE/RTR — is excluded from the Roadmap; X-P1/X-P8/X-P9/X-P10/X-P11 are cited instead. Design question explicitly left to the implementing release's Gate 2 | — |
| P1-d | Measurement cadence | **DONE** | v1.4 §9 *Performance measurement cadence*: after each component, R0375's frozen method, execution Francesco's alone. Presented as a cadence, **not** a prediction | — |
| P1-e | Reserve recorded as unspent | **DONE** | v1.4 §9 *The performance reserve, held and unspent* | — |
| P1-f | Source-consultation release | **DEFERRED** | Presented with **both arrangements** — H-6 moved in, or H-6 left on the CIA release reducing it to Q1+Q2 — and with the do-nothing alternative. A recommendation is given; the decision is not taken. §33.3 | **Francesco**; trigger: **before the Custom Chipset milestone opens** |
| A3 | ADR-0008 trigger in the Roadmap | **DONE** | v1.4 §9 *The HAL interface obligation, at Paula*, quoting the trigger whole and naming the Gate 2 obligation | — |

**Six DONE, one DEFERRED.**

### Found while working, not in scope

1. **The prompt's X-P13 citation is wrong twice**, and no class-P entry
   names RTS/RTE/RTR at all. Recorded above.
2. **The prompt's ADR-0008 quotation is truncated** — it omits *"or a
   hardware tick source in the Machine Timing milestone."* Harmless
   here, since Paula is still the trigger that fires, but v1.4 quotes
   the whole clause.
3. **`MOVEM` has a class-P entry (X-P12) that the campaign's DS-3
   describes**, not named in the prompt's list. **Corrected 2026-09-02
   (R0425 Gate 2 C1): it is NOT a prefetch-class debt and does NOT
   discharge with DS-1.** R0347 §5 establishes MOVEM's extra word as a
   transfer-loop behaviour, not instruction prefetch; DS-3 = X-P12 is
   non-prefetch and is not owned by the prefetch release (R0425). It
   discharges only when the MOVEM transfer loop is modelled. *(The prior
   "prefetch-class debt … discharges with DS-1 … owner: the prefetch
   implementation release" was wrong.)*
