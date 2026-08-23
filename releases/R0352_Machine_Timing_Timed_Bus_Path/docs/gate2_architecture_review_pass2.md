# R0352 — Gate 2 Architecture Review (independent second pass, blind)

**Release:** R0352_Machine_Timing_Timed_Bus_Path (design phase; ADR-0015 Proposed)
**Gate:** 2 — Architecture Review (Manifest Sec 28.5, Sec 31.4), second of two
independent passes per this project's Gate 2 practice established at R0325
**Reviewer:** `gate-architecture-review` subagent
**Date:** 2026-08-23
**Verdict (recommendation for Francesco's approval, not a completed
gate-pass):** PASS WITH CONDITIONS — seven, Section 6.

## 0. Model, override, and blindness statement

Invoked with the explicit Agent-tool parameter `model: fable` under the
Machine Timing design-phase override (`CLAUDE.md`; Gate Model Policy rule
14). Configured model, read from the settings actually in force, not
assumed: repository pin `.claude/settings.json` = `"model": "fable"`,
`"fallbackModel": ["opus"]`; user settings `~/.claude/settings.json` =
`"model": "claude-fable-5[1m]"`, `"effortLevel": "max"`. The harness
identifies the running model as Fable 5 (`claude-fable-5`). This subagent
cannot introspect its own weights or effort; the CONFIGURED statement
above is the disclosure. One invocation note, recorded per rule 14: a
prior attempt at this same pass on Fable was terminated by a session-limit
API error before producing any output; this run is the retry, again on
`model: fable` — no Opus fallback occurred at any point.

**Blindness:** the first pass
(`docs/gate2_architecture_review.md`) was not opened, searched, quoted or
summarized before this review's verdict was frozen. The reconciliation
appendix (Section 8) was written strictly afterwards. Gate 0's escalation
finding (genuinely new architecture) is taken as given, not re-litigated.

## 0.1 Verification results recorded before the report

Every safety-relevant claim below was checked against the code and the
primary-source extraction, not taken from the design prose:

- `k_opcode_table` has exactly **1,165** rows; **all 1,165** carry
  `publishes_timing == 1u`; **zero** rows are gated 0. The load-bearing
  claim (no decodable form reads `UNAVAILABLE`) is TRUE; the count
  "1,164" in ADR-0015, the Gate 0 record and the state file is off by
  one (Section 4, P2-C3). R0325's own Gate 2 pass A recorded 1,165.
- `test_machine_skeleton.c` contains exactly two cross-instance
  whole-`am_machine_t` `memcmp`s (init determinism, reset idempotence) —
  the Gate 0 collision is real. A **third** cross-instance whole-machine
  `memcmp` exists in `test_timing_master_clock.c`
  (`test_machine_stepping_is_deterministic`, line ~620), which the Gate 0
  record and Decision 8 do not name (P2-C2).
- `test_timing_master_clock.c:test_machine_reset_returns_time_to_the_origin`
  asserts `cck == 0` after `am_machine_reset` — an assertion Decision 9
  (`cck == 20`) breaks and that condition C7's frozen declaration ("exact
  CCK count **per `am_machine_step`**") does not cover (P2-C2(d)).
- `am_memory_t` is `{ int initialized; unsigned char data[1024]; }`; the
  six accessors match the record; reads take `const am_memory_t *`;
  exactly **3** `const am_memory_t *` signatures exist in `am_cpu.c`
  (`am_cpu_reset`, `resolve_conditional_branch`, `resolve_dbcc`); exactly
  **48** test files `memcmp` an `am_memory_t` — all either same-instance
  snapshots or bench cross-instance pairs whose `bus` pointer will be
  NULL in both; no test anywhere asserts `sizeof(am_memory_t)` /
  `sizeof(am_machine_t)`. `am_memory_reset` deliberately preserves
  `data[]`.
- `am_machine_reset` order today is cpu, memory, timing, chipset —
  obligation (i) is real; `am_machine_step` is one `am_timing_tick`;
  ADR-0013 Decision 2 is verbatim in `am_machine.h` (with a now-stale
  "R0327" annotation).
- `handle_stop` sets `sr`, advances `pc` by 4, publishes X-C1
  `CONVENTION`, returns; **no** `stopped` field exists on `am_cpu_t`.
- The dispatcher's `UNAVAILABLE` backstop sits behind `status == AM_OK`;
  `timing_publish` is the single writer; `am_cpu_raise_exception`
  captures `old_sr` before the pushes, modifies `sr` only after the last
  push, and publishes Table 8-14 entries through
  `timing_exception_entry_cell`; `am_cpu_raise_address_error` pushes the
  7-word Group-0 frame (7 word writes + 2 vector-read word cycles = 9
  cycles = 36 clocks) and publishes X-C2 `CONVENTION`;
  `am_cpu_request_autovector_interrupt` keeps the mask update immediately
  after the `AM_OK` check with the ADR-0012 invariant comment intact —
  Decision 13's structural confirmations have a sound base.
- `am_cpu_reset` performs exactly two `am_memory_read32` = 4 word cycles;
  with `am_timing_tick`'s actual semantics (counters name the current
  position; reset places the machine AT slot 0; each tick leaves the
  current position) the Decision 9 arithmetic — grants at hpos 0/2/4/6,
  fetches end at cck 8, +12 remainder = **cck 20 = 40 clocks** — is
  exact, but ONLY under a loop-boundary convention Decision 4's own
  enumerated order does not state (Section 3.1, P2-C1).
- `um.txt` (scratchpad): "If a long-word operand is located at address n
  (n even), then the second word of that operand is located at address
  n+2" and "The numbers indicate the order of accessing the data from
  the processor" are both present **verbatim**, adjacent in Section 2.4,
  with Figure 2-5's "the high-order byte of a word has the same address
  as the word" preceding them. The VPA/E-clock claims check out: Sec 3.7
  gives E = 10 CPU clocks (6 low, 4 high), "internal ring counter that
  may come up in any state... At power-on, it is impossible to guarantee
  phase relationship of E to CLK"; Sections 4/5 give "When VPA is
  asserted during S4, the cycle becomes a peripheral cycle (refer to
  Appendix B)"; VPA/BERR sampled from S4; VPA "also indicates that the
  processor should use automatic vectoring for an interrupt". Appendix B
  is present but its synchronization timing is carried by figures/AC
  tables (nanosecond specs), yielding no clock-period duration formula —
  the Gate 0 record's Sec 3.2 is accurate.
- H-3 parity: F-5's transcription places lores planes 1–4 at slots
  1/3/5/7 of each 8-CCK group (planes 4,6,2 at 1–3; 3,5,1 at 5–7 — the
  odd ones), F-7 confirms four-plane lores leaves the alternate slots to
  the 68000, and a fixed channel set on the even class would contradict
  F-6's "full speed" statement outright. CPU-eligible = even `hpos` is
  the right structural reading (F-13 discipline), and the hpos-not-cck
  qualification is correct because 227 is odd.
- `.claude/settings.json` carries the design-phase pin; the Gate 0
  record, ADR-0015 and the Release Document are committed (HEAD
  5169e9c); `specs/` in the Release folder is **empty** (Section 5,
  P2-C6).

## 1. What is genuinely new

1. **The Machine Bus** — the first inter-subsystem runtime coupling in
   the project's history, resolving ADR-0004/0005's deferral: a new
   module `am_bus`, Memory's attachment, and the first conditional
   behavior of the six most-cited functions in the codebase.
2. **Machine time advanced by CPU activity.** For the first time a read
   is a machine event: the `const am_memory_t *` contract is refined
   (storage-only promise), and the accessors become the CPU's bus-cycle
   path.
3. **The executing machine step** (clause (iii)) — the first wiring of
   `am_cpu_execute_instruction` into `am_machine_step`, retiring
   ADR-0006's isolation posture after ~348 Releases, with the boundary
   charge computed from ADR-0014's exposure.
4. **A timed, ordered, historically-charged reset** (cck == 20; new
   subsystem reset order; X-P15).
5. **New machine state with new owners**: arbitration policy and
   `cpu_word_cycles` on the bus (obligation (g)); at R0353, the first
   new CPU execution state since R0326 (`stopped`) and the first
   interrupt wiring (poll, level-7 history on the bus, X-C7).
6. **A refined determinism contract** ("wiring is identity, not state"),
   forced by the first stored wiring pointers.

An ADR is plainly required — ADR-0013 scheduled this record by name and
listed its obligations; ADR-0015 also resolves ADR-0004/0005's deferred
question. The review therefore evaluates completeness, not necessity.

## 2. Obligation compliance (the ADR's completeness)

Checked decision-by-decision against ADR-0013 (obligations (a)–(i),
Decisions 2/3/5/6, Future Implications) and ADR-0014 (Future
Implications). ADR-0015 **implements without superseding**: the one
place it overrides a parent expectation — settling (d) from the manual's
normative text instead of the Figure 2-6 page image — is disclosed in its
own words and is a stronger evidentiary basis, not a weaker one; Decision
8 stays within ADR-0013 Alternatives C's own "may refine it without
superseding" latitude (with a provenance correction owed, P2-C2(c)).

| Obligation | Settled by | Assessment |
|---|---|---|
| (a) timed/untimed form | Alt A3, D1–D3 | Sound. Zero CPU churn; storage sextet named for DMA/seeding/observation (15.7); the sextet never consulting the bus is also what breaks the call cycle. |
| (b) `const` meaning | Alt B2 | Substance right (C protects the pointer member, not the pointee; the honesty contract belongs in `am_memory.h`). Normative sentence sits only in Alternatives — P2-C5. |
| (c) per-CCK order list | D4 | Right order (Timing → participants in F-6 priority → 68000 last; structural code via `am_chipset_tick`). One boundary ambiguity — P2-C1. |
| (d) 32-bit word order | D2 | Verified verbatim against `um.txt`; low address (high-order word) first; per-grant 16-bit transfers (Alt C2) correctly foreclose a latent atomicity bug. One bridging-inference sentence recommended — P2-R2. |
| (e) failure contract | D6 | Sound: charged time stays charged, no remainder, CPU untouched, deterministic, disclosed as non-historical; refusing a poisoned flag is right (an owner-less state for a non-historical case). |
| (f) attached from init, asserted by test | D1/Alt E3 | Wiring at `am_machine_init` stated; the test assertion the parent demands is not — P2-C5. |
| (g) single count owner | D1 | `bus.cpu_word_cycles` — one owner (15.6); harness `--wrap` stays validation-side (15.7); no duplication on `am_cpu_t`. Correct. |
| (h) module cycle break | Alt E3 | Verified feasible against the real include graph: `am_bus.h` forward-declares; `am_memory.h` holds only the pointer; participants get storage access by parameter. No function-pointer seams (7.2). |
| (i) reset | D2/D9 | Order timing → chipset → memory → cpu verified necessary against the code (today cpu is reset FIRST and any timed fetch would charge onto a clock zeroed afterwards); arithmetic exact (Sec 0.1); X-P15 is the right S-1-class registration; `am_memory_reset` preserving `data[]` means seeded vectors survive, so `test_cpu_reset.c`'s machine test stays green. |
| clauses (ii)–(iii) | D5, D10/D11 | (iii) now; (ii) decided here, implemented R0353 — follows ADR-0013 FI's own split instruction and keeps ADR-0012's two halves together. Instruction-originated entries are correctly covered by clause (iii) charging via the central publisher (X-C2 et al.) — verified coherent. |
| H-3 even-slot rule | D4 | Endorsed (Sec 0.1); parity as an `hpos` property is correct and the mis-phase 1-CCK wait stays a hypothesis-backed convention. The design genuinely reproduces F-6's "cycles missed" phenomenon: any instruction whose n/2 is odd flips the boundary parity and costs the next fetch one wait. |
| poll, H-7, H-6 | D10 | The H-6 consultation ADR-0013 condition 5 required was performed and documented (Sec 0.1); a duration formula is genuinely not extractable; X-C7 (44(5/3) as printed, footnote disclosed) is exactly the route the hypothesis register pre-authorized ("E phase to be fixed by a documented convention"). ADR-0014's "publishes nothing until H-6 is resolved" is superseded in the only honest way available — by a numbered convention with H-6 kept open — and D10 says so. Charging checks out: 5 real word cycles (3 pushes + 2 vector reads) = 20 clocks, remainder 24, total 44. |
| STOP state | D10/D11 | New CPU state, CPU-owned; a stopped CPU not offered an instruction; exit via clause (ii). One writer ambiguity — P2-C7. |
| D5/D6 structural confirmations | D13 | Scheduled as Gate obligations with the right split (D5 at R0352, D6 at R0353); the code base for both verified intact today (Sec 0.1). |
| H-8 named consequence | D7 (X-C6) | The arithmetic is real (16 word cycles = 64 clocks vs published 50, verified against the wrappers' trap-before-write behavior); zero-remainder-charge-the-granted-time is the disclosed opposite of a silent clamp; the published X-C2 value stays untouched, honoring ADR-0014's "not by making the published value depend on pre-fault actuals" to the letter; "possible only for Group-0-consumed executions" matches the campaign's measured record (every non-trapped divergence runs in the fewer-than-documented direction). |
| S-2 lock primitive | D12 | Right call: with no second bus master a lock is unobservable, and F-6 says the cycle will not fit a slot AT ALL — the eventual semantics are an arbiter exclusion, Custom Chipset research; a lock flag now would encode unverified behavior (6.4). Trigger transfer recorded. |
| ADR-0014: `kind == UNAVAILABLE` behavior | — | **Not settled.** P2-C4. |

## 3. Findings

### 3.1 The grant loop's boundary convention (Decision 4 vs Decision 9)

`am_timing_tick`'s real semantics (read, not assumed): the counters name
the machine's **current** position; `am_timing_reset` places it AT "CCK 0
... the first colour clock of line 0 of frame 0"; each tick leaves the
current position (the carry comment says the length consulted is the
line "being LEFT"). Decision 9's arithmetic (grants at hpos 0/2/4/6,
cck == 20, "the initial slot phase is hpos == 0, even, CPU-eligible")
is exact **only** if a pending access is tested against the current
slot FIRST, before any tick — the origin slot being grantable without a
preceding tick. But Decision 4 says "Per CCK, in this order and no
other: (1) Timing (`am_timing_tick` ...); (2) every clocked participant
...; (3) the CPU's pending access is tested." Read literally from the
reset state, that order ticks to hpos 1 before the first test, grants at
2/4/6/8, and ends reset at cck 22 — off the documented 40 clocks. The
two decisions are mutually consistent only under an unstated convention,
and "in this order and no other" is normative language a Gate 3
implementer (on a different model) could follow into the wrong
arithmetic and then "fix" numerically. ADR-0013 3(b)'s "after that
CCK's participants have run" is satisfiable at the origin — reset
itself makes every participant's state current as of CCK 0 — but that
too must be said, not implied. One clarifying amendment (P2-C1) closes
this. Mid-stream the convention is self-consistent: each tick that
arrives at a slot runs Timing then participants for it, so every
non-origin test slot has current participant state from its arriving
tick; a refused (odd) slot costs one tick — H-3's one-CCK wait; a grant
consumes the grant slot plus the next (2 ticks), yielding F-6's
full-speed alternate-slot cadence exactly.

### 3.2 The charging rule (Decision 5) — arithmetic verified

`n/2 − 2·cpu_word_cycles` is dimensionally and historically right: waits
elapse during the grant loop and are deliberately NOT subtracted, so a
contended total is n/2 + waits — exactly F-10's premise ("wait states
... must be added to the total instruction times"). Every published `n`
is even (checked across the tables and formulas; the implementation
asserts it — good). Class P forms (documented r/w include unperformed
prefetches) still charge exactly `n` because the remainder is computed
from GRANTED cycles. Instruction-originated exception entries charge
correctly through clause (iii) because the central publisher overwrites
the exposure with the entry's cost (X-C2 et al.) — verified against
`am_cpu_raise_exception`/`am_cpu_raise_address_error`. Sample checks:
TRAP = 34 clocks vs 6 real cycles (24) → +10 remainder; odd-pc fetch
fault = 50 vs 9 entry cycles (36) → +14; NOP/MOVEQ/TST hit remainder 0
exactly. The one hole is the posture on `kind == UNAVAILABLE` (P2-C4):
ADR-0014's Future Implications assign that definition to this ADR by
name, and "the rollout guarantees every row publishes" is a true
precondition, not a definition — a future Release adding a dispatch row
(the disclosed Scc memory-form gap is a live candidate) would reopen the
hole silently.

### 3.3 The determinism refinement (Decision 8) — right change, incomplete inventory

The collision is real and structural; excluding once-set wiring pointers
from state equality is the correct resolution (the pointers are
topology, identical by construction across instances; everything that
evolves is compared). Three corrections are owed:

- The **third** cross-instance whole-machine `memcmp`
  (`test_timing_master_clock.c:test_machine_stepping_is_deterministic`)
  breaks for the same reason and is named nowhere; its "byte-for-byte
  identical" assertion is a determinism assertion, not an
  exact-CCK-per-step assertion, so C7's frozen declaration does not
  cover it. "A single comparison helper in the skeleton suite" is
  therefore the wrong scope: the helper (or its duplicate, per this
  project's dependency-free-suite style) is needed in both files.
- The Consequences' provenance claim — "the revision R0325's
  Consequences already forewarned" — is wrong for the skeleton file:
  what R0325 forewarned (ADR-0013 Consequences; C7) was the revision of
  the composed-machine **exact-CCK** assertions, and the skeleton's step
  test was deliberately engineered monotonic so R0002's lifecycle test
  "survives the Machine Timing milestone unchanged" (its own comment).
  The skeleton helper revision is a NEW change, justified by the Gate 0
  collision finding — a strong reason under Sec 11.2, which deserves its
  own honest attribution, not a borrowed one.
- Decision 8's "refines a *Consequence* sentence of ADR-0013" — ADR-0013's
  Consequences contain no memcmp/determinism sentence; the refined
  statement lives in `machine_timing_architecture.md` Sec 10. Nothing
  normative is being altered either way, which is the point worth
  stating precisely.
- One further frozen assertion falls outside every declared class:
  `test_machine_reset_returns_time_to_the_origin`'s "am_machine_reset
  returns machine time to its origin" (`cck == 0`) becomes `cck == 20`
  under Decision 9. It fixes an exact CCK count NOT per step, so C7 does
  not cover it. It must be named as a Decision-9-caused revision.

All bundled as P2-C2. Everything else in the tree survives, verified by
classification of all 77 memcmp-using files: cross-instance `am_cpu_t`
pairs (no new field at R0352; an identical-valued flag at R0353),
cross-instance bench `am_memory_t` pairs (both `bus` NULL after init's
`memset`), same-instance snapshots (pointer values copied), and the
composed suite's same-instance memory snapshot. `--wrap` interposition
is unaffected on the bench (no bus attached). The skeleton's own step
test survives clause (iii) — stepping a never-reset machine executes
`ORI.B #0,D0` at pc 0 and stays `AM_OK`/monotonic, exactly as R0325's
C7 header predicted.

### 3.4 Boundaries touched, and how

- **14.2 Layer Responsibility / 16.2 Component Isolation:** a new
  emulation-core component with a one-function bus operation, explicit
  wiring, and placeholder participant hook; Memory delegates timing,
  never data. No layer bypassed.
- **14.3/14.4 No Leakage / HAL:** untouched — no HAL include, no host
  time; pacing stays platform-layer (restated in the ADR's FI).
  ADR-0008's revisit trigger is not reached.
- **15.6 State Ownership:** clock → Timing; storage → Memory; arbitration
  + `cpu_word_cycles` (+ R0353's previous-level) → Bus; exposure and (at
  R0353) `stopped` → CPU. One owner each. The machine step reading
  `last_instruction_timing` is that field's DOCUMENTED purpose — its own
  header contract says "read it directly, exactly like pc or sr" — so
  this is not the outside-read shape ADR-0012 rejected for `sr` (there,
  the CPU's own DECISION would have moved outside; here the exposure IS
  the interface Manifest 20.3 mandates). The stopped flag's writer needs
  naming (P2-C7).
- **15.7 State Visibility:** the storage sextet is precisely the
  observation path 15.7 requires now that a timed read advances the
  machine; the harness stays link-level. Composed-machine test seeding
  must be directed to the storage path in the Gate 1 specs (a seeding
  write through the timed path would advance the clock — harmless
  before a reset, misleading after one).
- **16.3 No Hidden Coupling:** attach and wiring are explicit and
  init-time; E2's function-pointer seam was rightly rejected; the one
  subtle point — a `const` read mutating machine time — is made an
  explicit documented contract rather than an idiom (P2-C5 places it in
  the Decision section).
- **17.5 / 18.1 / 18.3 / 20.3 / 20.4:** the per-CCK order list is the
  17.5 mechanism; timing-as-memory-behavior follows 18.1 and F-8's
  region reality; the arbiter is deterministic and data-driven-ready;
  the CPU initiates but never owns (ADR-0013 3(d) preserved verbatim).

### 3.5 Priority order (Sec 7.3), applied to the contested choices

- **A3 (accessors are the timed path):** Historical Fidelity — equal to
  any alternative (same cycles timed); Architectural Correctness — the
  timed/untimed split mirrors the real distinction (a bus master's
  cycle vs a granted DMA slot vs observation); Maintainability — zero
  churn across ~1,300 sites; the campaign-shaped alternatives were
  already rejected by ADR-0013. Right.
- **B2 (keep `const`):** no fidelity dimension; wins on Maintainability
  and keeps the compiler's storage guarantee doing real work in 48
  suites; honesty preserved by contract text. Right, with P2-C5.
- **C2 (per-grant 16-bit transfers):** chosen ON fidelity against a
  cheaper C1 — the correct direction of the priority order, foreclosing
  an atomicity bug that would only surface when a second master exists.
  Right.
- **D2 (reset reorder):** Historical Fidelity first (the documented 40
  clocks, vectors read from post-reset storage as hardware does) over
  the convenience of exempting reset. Right.
- **X-C6:** fidelity cannot be manufactured where the source is silent
  (H-8); the convention charges real, granted time and discloses. Right.

### 3.6 Scope findings (backward pressure on Gates 0/1)

Nothing goes back to Gate 0: the scope is the parent-scheduled bus
Release; the two-Release split (D11) follows ADR-0013's own instruction
and keeps ADR-0012's halves together; deciding R0353's design content
inside this ADR while implementing it separately is the same shape
ADR-0013 itself used for clauses (ii)–(iii).

One item is a genuine Gate 1 gap rather than a Gate 2 condition on the
ADR's content: **R0352 has no technical specifications** (`specs/` is
empty). Both prior design-phase Releases carried a Gate 1 spec set
before their Gate 2 (R0325: three specs; R0326: three specs, whose Gate 2
amendments were applied "in the Release's Gate 1 artifacts"); the
Manifest orders Gate 1 before Gate 2 (Sec 9.1) and forbids
implementation without approved specifications (Sec 31.3); and the
design-phase override's own scope includes "technical specification
drafting" on Fable — implying the specs are this phase's work, before
the pin is removed at closure. The ADR is unusually operational and
carries most of the contract, so this does not fail the review; it must
be closed before Gate 3 (P2-C6).

## 4. Factual corrections required

The dispatch table has **1,165** rows, all publishing (Sec 0.1). The
"1,164" figure — ADR-0015 Context, Gate 0 record Sec 2.5, and the state
file from R0351's freeze note onward — is a drift of exactly one against
the code, against ADR-0013/ADR-0014's own "1,165", and against the sum
of the campaign's recorded gate flips (22 + 1,143 = 1,165). Nothing
architectural turns on it, which is exactly why it must not survive into
an Accepted ADR (Sec 7.2: figures trace to reality).

## 5. Gate 3 model decision for R0352 (owed by this review per CLAUDE.md's scope boundary)

**Opus, via `gate-new-mechanism-implementation`** — the ordinary rule-13
shape for an escalated singleton, matching R0325's and R0326's recorded
precedent. Fable is not warranted: the override deliberately excludes
Gate 3, and implementing this now-fully-specified design is the
mechanical shape rule 13 already trusts Opus with. Sonnet is not
sufficient: this is the mechanism Release par excellence (first wiring,
first inter-subsystem coupling). Gates 4–5 on Sonnet per ordinary rules.
Record the decision in the Release Document. R0353's own Gates get their
own Gate 0 decision when it opens (expected: escalated singleton too —
it adds CPU state).

## 6. Required conditions and recommendations

**P2-C1 — REQUIRED — ADR-0015 Decision 4.** After "...the parity is a
property of `hpos`, not of `cck`, because line lengths are odd." add:
"The counters name the machine's current CCK. A pending access is tested
first against the CCK the machine is already at — its start CCK — whose
participants' state is current by construction: established by the tick
that arrived there or, at the origin, by reset itself (Decision 9). The
(1)-(2)-(3) order governs every CCK entered thereafter: each tick runs
Timing, then the participants, before any test at the new CCK. A granted
word cycle performs its transfer at the grant CCK and then elapses two
CCK through the same order with no arbiter test. This is what makes
Decision 9's grants at hpos 0/2/4/6 and reset's cck == 20 exact, and it
satisfies ADR-0013 3(b) at the origin because reset leaves every
participant's state current as of CCK 0."

**P2-C2 — REQUIRED — ADR-0015 Decision 8 and Consequences (frozen-test
inventory and provenance).** (a) In Decision 8, extend the collision's
named scope to both affected suites: the skeleton's two cross-instance
memcmps AND `test_timing_master_clock.c`'s
`test_machine_stepping_is_deterministic`; reword "a single comparison
helper in the skeleton suite" to a state-equality helper applied in each
affected suite. (b) In Consequences, delete "— the revision R0325's
Consequences already forewarned" and attribute the skeleton revision to
the Gate 0 collision finding (Sec 11.2's documented reason). (c) In
Decision 8, replace "This refines a *Consequence* sentence of ADR-0013
(not a Decision)" with "This refines the milestone design document's
determinism statement (`machine_timing_architecture.md` Sec 10); no
ADR-0013 Decision or Consequence is altered." (d) In Consequences, add
the reset-time revision to the disclosed list:
`test_machine_reset_returns_time_to_the_origin`'s `cck == 0` assertion
becomes `cck == 20` under Decision 9 — a revision NOT covered by C7's
per-step declaration, disclosed here with Decision 9 as its cause. (The
step test's cpu/memory/chipset-unchanged memcmps are covered by C7's
prediction and their own "in this Release" wording; no further class
exists — verified across all 77 memcmp-using files.)

**P2-C3 — REQUIRED — factual count.** Correct "1,164" to "1,165" in
ADR-0015's Context and the Gate 0 record Sec 2.5 (three occurrences
total), and correct the state file's figure at its next ordinary update.

**P2-C4 — REQUIRED — ADR-0015 Decision 5.** Discharge ADR-0014's named
obligation: define the wired machine's behavior on
`last_instruction_timing.kind == UNAVAILABLE` (and, defensively, `NONE`)
after an `AM_OK` execution. Proposed text: "If the published kind is
UNAVAILABLE or NONE — impossible while every row publishes, which the
implementation asserts; possible again only if a future Release adds an
ungated dispatch row — the step charges no remainder and returns a
distinct error status: a disclosed refuse-to-charge posture, never a
silent zero-cost instruction. Already-granted cycles stay charged
(Decision 6). Asserted by a test." The exact status code is Gate 1's to
name; the definition is this ADR's to own.

**P2-C5 — REQUIRED — obligations (b) and (f) stated in the Decision
section.** Add to Decision 2 (or 3): "**`const am_memory_t *` promises
the storage is not modified; it has never promised that machine time
stands still** — stated as an explicit contract in `am_memory.h`
(obligation (b), Alt B2)." Add to Decision 2 (or Consequences): "The
composed machine has its bus attached from `am_machine_init` onward,
**asserted by a test**; the no-bus posture exists only on the bench
(obligation (f))."

**P2-C6 — REQUIRED — Gate 1 technical specifications before design-phase
closure.** Produce R0352's spec set in `specs/` while the Fable pin
stands (the override's own scope names specification drafting): the
accessor contract with a bus attached (including propagation when
`am_bus_cpu_cycle` returns non-`AM_OK`: no storage transfer), the
storage sextet's contract, the grant-loop worked examples (P2-C1's
convention, the reset trace to cck 20, a mis-phased wait), the
accuracy-classification restatement, and the validation strategy (the
P2-C2 frozen-test inventory; the every-published-n-is-even assertion;
composed-machine seeding directed at the storage path; the obligation-(f)
attachment test; X-C6's test). Record Gate 1 in the Release Document.
Implementation may not begin without them (Manifest Sec 31.3).

**P2-C7 — REQUIRED — ADR-0015 Decision 10.** Name the stopped flag's
writer: replace "set by `handle_stop`, cleared by interrupt entry" with
"set by `handle_stop`, cleared by `am_cpu_request_autovector_interrupt`
when it reports the entry taken — the CPU module remains the only writer
of CPU state (Sec 15.6); the machine loop never writes `cpu->stopped`."

**P2-R1 — RECOMMENDED.** Record the Gate 3 model decision (Section 5) in
the Release Document's Gate tracking.

**P2-R2 — RECOMMENDED — Decision 2.** Add one bridging sentence to the
word-order claim: the manual's "second word" names the word at n+2
positionally, and Figure 2-6's adjacent access-order framing plus
big-endian organization make the ascending-address access order the only
reading consistent with the text — so the inference step is visible
rather than silently folded into "transcription". The predecrement
carve-out already present is right.

**P2-R3 — RECOMMENDED — Decision 8.** The state-equality helper should
also assert the wiring-identity invariant per instance
(`m.memory.bus == &m.bus`; the bus's pointers point into the same
machine), so "wiring is identity" is itself tested, not just exempted.

**P2-R4 — RECOMMENDED.** Update stale identifiers in files this Release
already edits: `am_machine.h`'s "arrive with R0327" annotation (R0352);
at R0353, `am_cpu.h`'s "publishes NOTHING ... until H-6 is resolved"
exposure comment (superseded by X-C7).

**P2-R5 — RECOMMENDED — Consequences.** Complete R0353's touch list:
`am_bus.h/.c` gain the previously-presented-level field and
`am_machine.c` the boundary poll.

**P2-R6 — RECOMMENDED.** `am_bus.h` should name `cpu_word_cycles`'
consumer (the machine step's boundary charge) — Sec 16.3 traceability in
the header itself.

## 7. Gate 2 verdict (frozen before reconciliation)

**PASS WITH CONDITIONS** — recommended to Francesco for approval, which
remains his alone (Manifest Sec 6.3; Preface). Conditions before
ADR-0015 moves to Accepted: **P2-C1, P2-C2, P2-C3, P2-C4, P2-C5, P2-C7**;
condition before Gate 3 begins: **P2-C6**. Recommendations at his
discretion. Nothing returns to Gate 0. The architecture itself — the
bus module, the accessor-as-timed-path attachment, the grant loop, the
charging rule, the reset, X-C6, the split — is sound, verified against
the code and the primary sources, and discharges every parent obligation
except the one P2-C4 names.

---

# Appendix — Reconciliation with pass 1 (written only after this pass's verdict was frozen)

Pass 1 (`gate2_architecture_review.md`, same date, Fable-configured) was
opened only after Section 7 above was written. Both passes: PASS WITH
CONDITIONS, Gate 3 on Opus via `gate-new-mechanism-implementation`,
nothing back to Gate 0, final authority Francesco's. Pass 1 carries ten
conditions and four recommendations; this pass seven conditions and six
recommendations. The de-duplicated union is **thirteen required items**
(mapping below) — with **one direct factual contradiction, resolved
against pass 1 by re-verification at its own cited commit**.

## A.1 Agreements (found independently by both passes)

1. **The grant-loop off-by-one** (pass 1 Condition 1 ≡ P2-C1): identical
   derivation, down to the same wrong endpoint (cck 22 vs 20) under the
   tick-first reading. Pass 1 adds that Decision 9's worked example be
   declared normative — endorsed; fold into the merged condition.
2. **The third cross-instance machine memcmp**
   (`test_timing_master_clock.c:test_machine_stepping_is_deterministic`)
   missing from Decision 8's inventory (pass 1 4(a)/Condition 4b ≡
   P2-C2(a)).
3. **Decision 8's provenance defects**: ADR-0013's Consequences contain
   no memcmp sentence (true parent: design doc Sec 10), and "the
   revision R0325's Consequences already forewarned" is false for the
   skeleton file (pass 1 Condition 4a ≡ P2-C2(b),(c)).
4. **The UNAVAILABLE/NONE refuse-to-charge definition** — ADR-0014's
   named obligation, undischarged (pass 1 Condition 3(i) ≡ P2-C4).
5. **The word-order evidence class**: transcription of layout plus a
   stated-reasoning inference for access order, not a bare transcription
   (pass 1 Condition 6 ≡ P2-R2; pass 1 requires, this pass recommended —
   defer to the stricter form, plus pass 1's non-quarantining
   page-image open check).
6. **Obligations (b)/(f) anchored normatively**: the `const` contract
   into the Decision section; obligation (f)'s attachment test named
   (pass 1 Conditions 7/8(ii) ≡ P2-C5).
7. **Wiring-identity assertions in the comparison helper** (pass 1
   Condition 4c ≡ P2-R3; again defer to the stricter, required form).
8. **Gate 3 model**: identical decision and reasoning, including
   R0353's own future Gate 0 finding (pass 1 Sec 8 ≡ Sec 5 above).
9. Matching independent verifications throughout: STOP has no state;
   X-C6's 7+9-cycle arithmetic against the wrappers and
   `am_cpu_raise_address_error`; exactly 3 `const am_memory_t *`
   signatures (both noting `am_cpu_reset` is public API, which
   strengthens B2); X-C7/H-6 discharged the way this project discharges
   source silence; D10/D11 honour ADR-0012's "both halves together";
   D12/S-2 right; ledger numbering right; the split right; ADR-0005's
   do-not-copy warning satisfied. The bench `am_memory_t` snapshot count
   differs trivially by method (48 here, ~49 there); the ADR's "~48"
   absorbs it.

## A.2 Findings only pass 1 made — this pass's assessment of each

1. **Condition 2 — the dropped `size` parameter.** GENUINE; accepted as
   a missed finding here. ADR-0013 Decision 6's bus-cycle vocabulary
   includes "size", the milestone design's sketch carried it, and
   byte-vs-word is not recoverable from the address (an even-address
   byte access exists). Pass 1's preferred fix (carry a width parameter,
   ignored today — the ADR's own carried-for-the-trace-hook logic) is
   the right one.
2. **Condition 3(ii)/(iii) — the evenness assertion's location/failure
   mode, and the `4·(r+w) ≤ n` invariant asserted at Gate 4** so X-C6's
   zero-remainder branch can never silently absorb a non-trapped
   divergence. Accepted: this pass verified the invariant analytically
   (it holds, with equality at STOP X-C1 and RTR X-C5) but did not
   require it tested; pass 1's strengthening is correct.
3. **Condition 5 — reset completeness**: the bus's own bookkeeping
   absent from Decision 9's order; wiring-survives-reset asserted; and
   the sharp catch that Alternative D1's stated defect is false
   (`am_memory_reset` deliberately preserves `data[]` — a fact this pass
   verified but under-weighted), so the recorded reason must be the real
   one (the clock). Accepted in full, including the Gate 0 record
   Sec 2.1 phrasing fix.
4. **Condition 8(i) — the mirror structural check** (`am_cpu.c` never
   calls the storage sextet). Accepted; the exact complement of
   Decision 13's participants-cannot-reach-CPU trace.
5. **Condition 9 — H-7's Figure 5-11 re-read discharged by disclosure.**
   Accepted; the hypothesis register names the re-read at this Release
   and the Gate 0 record documents only H-6's consultation.
6. **Condition 10 — `am_chipset.h/.c` missing from R0352's
   modified-file list** while Decision 4 introduces `am_chipset_tick`
   "now". Accepted; verified against the ADR's own Consequences text.
7. **R1/R2** (document the never-reset-machine step posture; note the
   entry's internal cycle order for the trace track): endorsed — this
   pass verified both underlying facts (the ORI.B #0,D0 survival chain;
   vector-read-before-pushes) and drew no documentation requirement.

## A.3 Findings only this pass made (pass 1 lacks)

1. **P2-C2(d)** — the fourth frozen-test casualty:
   `test_machine_reset_returns_time_to_the_origin` asserts `cck == 0`
   after `am_machine_reset`; Decision 9 makes it 20; C7's frozen
   declaration ("exact CCK count per `am_machine_step`") does not cover
   it. Pass 1's inventory stops at the stepping-determinism memcmp.
2. **P2-C6** — `specs/` is empty: no Gate 1 technical specifications
   exist, against Manifest Sec 9.1/31.3's gate order and both
   design-phase precedents (R0325 and R0326 each carried three specs at
   Gate 2 time), with the override's own scope naming "technical
   specification drafting" as design-phase work on Fable. Pass 1 states
   "Gate 1's Release Document accurately describes the deliverables"
   without noticing the missing artifact class. This pass regards it as
   the most consequential unique finding of either pass.
3. **P2-C7** — the stopped flag's writer must be named
   (`am_cpu_request_autovector_interrupt` on a taken entry; the machine
   loop never writes `cpu->stopped` — Sec 15.6).
4. **P2-R4/R5/R6** — stale R0327/H-6 comments in touched files; R0353's
   touch list missing `am_bus.h/.c` (previous-level field) and
   `am_machine.c` (poll); `cpu_word_cycles`' consumer documented in
   `am_bus.h`. (Pass 1's Condition 10 covers a different file-list gap —
   chipset at R0352; the two are complementary.)
5. Verification breadth recorded here and not there: the full 77-file
   memcmp classification; the absence of any `sizeof(am_memory_t)`/
   `sizeof(am_machine_t)` assertion anywhere; the composed-machine
   seeding-through-the-timed-path caveat (folded into P2-C6's spec
   content).

## A.4 Direct contradiction — the dispatch-table row count — RESOLVED

Pass 1's finding 4(d) states the table "holds exactly 1,164 rows",
that it "already held 1,164 rows" at R0326's freeze commit `db3a337`,
that the frozen "1,165" in ADR-0013/ADR-0014 "was a documentation
miscount from the start", and its Recommendation R3 would write that
into the milestone state file. This pass found 1,165 (Sec 0.1/Sec 4)
and, on reconciliation, **re-verified decisively**:

- Working tree, three independent methods on `k_opcode_table`: strict
  full-row regex = **1,165** rows (gate `1u`: 1,165; `0u`: 0; zero
  non-row non-comment lines inside the table); initializer-brace count
  = **1,165**; distinct handler names = **1,165**, zero duplicates.
- `git show db3a337:src/machine/am_cpu.c`, parsed the same way:
  **1,165 rows, gates {1u: 22, 0u: 1,143}** — matching R0326's own
  frozen record ("22 rows carry the gate") and the campaign's recorded
  flip sum (22 + 1,143 = 1,165) exactly.

**Resolution: 1,165 is correct; "1,164" is the miscount** — it first
appears at R0351's freeze note and propagated into the Gate 0 record,
ADR-0015 and pass 1. The likeliest mechanism is a count keyed on
`AM_CPU_OPCODE_*_MASK`/`_MATCH` macros, which misses exactly one row:
the table's first, NOP, whose mask is the literal `0xFFFFu` and whose
match is `AM_CPU_OPCODE_NOP`. Consequences for the merged set: P2-C3
stands as written (correct "1,164" → "1,165" in ADR-0015, the Gate 0
record, and the state file's forward text); pass 1's finding 4(d) and
its Recommendation R3 are **withdrawn from the union** — applying R3
would have written a false statement over a correct frozen record. The
frozen ADR-0013/ADR-0014 figures need no note: they were right. Pass
1's adjacent claim (row set identical between `db3a337` and today,
gate column aside) is consistent with these counts and uncontested.

No other direct contradiction exists between the passes.

## A.5 The merged union, for Francesco (de-duplicated; 13 required items)

1. P2-C1 ≡ pass 1 C1, plus "worked example is normative".
2. Pass 1 C2 (bus-cycle width parameter or reasoned refinement note).
3. P2-C4 ≡ pass 1 C3(i), plus C3(ii) evenness contract and C3(iii)
   the `4·(r+w) ≤ n` / trapped-only-overrun invariant at Gate 4.
4. P2-C2 ≡ pass 1 C4, plus P2-C2(d) (the reset-origin assertion) and
   pass 1 C4c (wiring-identity assertions).
5. Pass 1 C5 (reset: bus bookkeeping; wiring survives reset; the true
   D1 reason, in the ADR and the Gate 0 record).
6. Pass 1 C6 ≡ P2-R2 (word-order evidence class + page-image open
   check).
7. P2-C5 ≡ pass 1 C7 (obligations (b)/(h) anchored; accessor
   atomicity sentence).
8. Pass 1 C8 (storage-sextet-never-from-CPU check; obligation (f)
   test) — absorbing P2-C5's (f) half.
9. Pass 1 C9 (H-7 / Figure 5-11 disclosure).
10. Pass 1 C10 (chipset files in R0352's list) + P2-R5's R0353
    completeness as its recommended twin.
11. P2-C3 (1,164 → 1,165; pass 1's 4(d)/R3 withdrawn per A.4).
12. P2-C6 (Gate 1 technical specifications before design-phase
    closure; Gate 1 recorded in the Release Document).
13. P2-C7 (the stopped flag's writer named).

Recommendations (union, non-blocking): pass 1 R1/R2/R4; P2-R1 (Gate 3
decision recorded — identical to pass 1 Sec 8's closing instruction),
P2-R3 (subsumed by item 4), P2-R4, P2-R5, P2-R6. Pass 1 R3 withdrawn
(A.4).

This pass's own verdict (Section 7) is unchanged by reconciliation:
**PASS WITH CONDITIONS**, now presented to Francesco with the merged
thirteen-item set above — his approval, not this document, passes the
Gate.
