# R0326 — Validation Strategy

## Pre-implementation validation (this design phase)

Gate 0 and Gate 1 ran on Fable 5 under the design-phase model override
(subagent invocation with explicit `model: fable`; the orchestrating
session was on Opus and rule 14 forbids pre-emptive substitution).
Gate 2 — Architecture Review on Fable (`gate-architecture-review`,
explicit `model: fable`) — must pass, and Francesco must approve its
verdict, before any implementation begins (Manifest Sec 5.1). Gate 3's
model is decided at Gate 2.

Every expected value below traces to a named F-10 cell or to a numbered
convention in `instruction_timing_semantics.md` Sec 8; the test author
transcribes them independently from F-10 (not by copying the
implementation's constants) — that independence is itself part of the
validation design (double-entry transcription).

## Required Host-Side Automated Validation (Gate 3 acceptance tests —
## written before implementation, Manifest Sec 5.5)

### 1. Frozen regression (the largest single check of this Release)

All 88 pre-existing suites pass **unmodified** — zero edits, identical
check counts. This is load-bearing evidence for the design's central
compatibility claim, verified at Gate 0 against the actual test corpus:
failure paths never write the new field (so every frozen
"cpu completely unchanged" `memcmp` holds), success-path full-struct
compares in the corpus all assert *in*equality, determinism pairs
receive identical publications, and the new struct block adds no
padding. Any frozen-test failure at Gate 3 is a design falsification to
report, not a test to edit.

### 2. `tests/machine/test_cpu_timing_exposure.c` — new

Lifecycle and contract:
- After `am_cpu_init`: `kind == NONE`, `n == r == w == 0`.
- `sizeof(am_cpu_instruction_timing_t) == 8` (no-padding guard for the
  determinism `memcmp`s).
- After a successful execution then `am_cpu_reset`: all four fields 0
  again — and the message states that the reset sequence's own cost
  (Table 8-14 RESET 40(6/0)) is deliberately unpublished (ADR-0013
  C(i) / ADR-0015).

Proof-set forms — for each, seed memory, execute once, assert all four
fields (values in `instruction_timing_semantics.md` Sec 5):
- NOP → EXACT 4(1/0); executed twice in a row, same result (fresh, not
  accumulated).
- MOVE.L Dn,(An) → EXACT 12(1/2) — the message names ADR-0013 3(a):
  one `write32`, two documented write cycles. This is also the Release
  Document's Sec 10 Observable Result, asserted directly.
- MOVE.W (An),Dn → EXACT 8(2/0).
- MOVE.W (An),Dn with odd address in An → returns `AM_OK` (ADR-0011
  trapped path), `kind == CONVENTION`, 50(4/7); message names H-8 and
  X-C2.
- Odd `pc` at `am_cpu_execute_instruction` → `AM_OK`, CONVENTION
  50(4/7) (instruction-fetch Address Error path).
- Bcc, all four Table 8-9 shapes, using BEQ with Z set/clear: byte
  taken 10(2/0); byte not-taken 8(1/0); word taken 10(2/0); word
  not-taken 12(2/0). At least one additional condition (e.g. BNE)
  spot-checked to prove the resolver publishes for the whole family.
  BRA byte/word 10(2/0) if and only if Gate 3 confirmed the shared
  resolver (otherwise BRA stays gated 0 and is asserted UNAVAILABLE).
- LSL.W #q,Dn for every q in 1..8 → EXACT (6+2q)(1/0) — eight
  assertions, the formula exercised across its whole immediate range.
- DIVU Dn,Dn, non-zero divisor → MAXIMUM 140(1/0); message cites the
  Table 8-4 star ("maximum") and ADR-0013 3(c)'s recorded convention.
- DIVU Dn,Dn, zero divisor → `AM_OK`, EXACT 38(4/3) (Divide by Zero
  entry; the "+EA" term is 0 for the Dn form, stated in the message).
- STOP in supervisor mode → CONVENTION 8(2/0); the message cites the
  printed 4(0/0), S-1, and X-C1.
- STOP in user mode → `AM_OK`, EXACT 34(4/3) (Privilege Violation
  entry).
- TRAP #0 and TRAP #15 → EXACT 34(4/3) (both ends of the vector range
  exercise the 32–47 mapping).

Freshness and the rollout posture:
- A proof-set execution (NOP) followed by an un-attached form (a
  gated-0 row, e.g. CLR.W Dn) → `kind == UNAVAILABLE`, `n == r == w ==
  0`: the EXACT 4(1/0) must NOT survive. The message names the
  dispatcher backstop.
- An un-attached memory form driven into the ADR-0011 trapped path →
  `AM_OK` and `kind == UNAVAILABLE` (the gate masks the central
  publication for un-rolled forms — asserted deliberately, as the
  disclosed uniform rule).

Failure paths (field bit-for-bit untouched — extend `before = cpu`
full-struct compares):
- An opcode the table does not decode (author verifies at writing, e.g.
  the A-line pattern 0xA000 → `AM_ERROR_OPCODE_NOT_IMPLEMENTED`) after
  a successful NOP: fields still read EXACT 4(1/0), whole struct
  unchanged.
- A mid-instruction Memory range failure (established frozen pattern,
  e.g. an operand read past the 1 KB store) — whole struct unchanged.
- `am_cpu_execute_instruction` on an uninitialised CPU — unchanged.

Determinism:
- Two CPUs + memories driven through the identical mixed sequence
  (proof-set forms, an UNAVAILABLE form, one failure) are
  `memcmp`-identical at every step.

Interrupt primitive isolation:
- `am_cpu_request_autovector_interrupt` taken on a bench CPU leaves
  `last_instruction_timing` bit-for-bit unchanged (vectors 25–31 are
  unmapped; H-6 exclusion asserted, message says so).

### 3. `tests/machine/test_cpu_timing_access_count.c` — new, instrumented

Linked with `-Wl,--wrap=` on all six `am_memory_*` accessors; `__wrap_`
functions count word-equivalents (read8/16, write8/16 → +1; read32,
write32 → +2) and delegate to `__real_`. Counters are test-local,
reset before each measured execution (seeding via the wrapped calls is
excluded by the reset point).

- Harness self-check first: one direct `am_memory_read32` counts 2; one
  `am_memory_read16` counts 1; one `am_memory_write32` counts 2 writes
  — the ADR-0013 3(a) unit, proven in the instrument before it judges
  anything.
- For every proof-set form and outcome of Sec 2, execute once and
  compare counted (reads, writes) against the table below (from
  `instruction_timing_semantics.md` Sec 8.4; the author re-traces each
  from the handler code at writing time):

| Form / outcome | Documented | Expected actual | List entry |
|---|---|---|---|
| NOP | (1/0) | (1/0) | — |
| MOVE.L Dn,(An) | (1/2) | (1/2) | — |
| MOVE.W (An),Dn | (2/0) | (2/0) | — |
| Bcc.B not-taken | (1/0) | (1/0) | — |
| Bcc.W taken / not-taken | (2/0) | (2/0) | — |
| Bcc.B taken (and BRA.B if resolver-shared) | (2/0) | (1/0) | X-P1 |
| LSL.W #q,Dn | (1/0) | (1/0) | — |
| DIVU success (Dn form) | (1/0) | (1/0) | — |
| DIVU zero divisor | (4/3) | (3/3) | X-P4 |
| STOP supervisor | published (2/0) | (2/0) | X-C1 |
| STOP user (PV entry) | (4/3) | (3/3) | X-P3 |
| TRAP #n | (4/3) | (3/3) | X-P2 |
| MOVE.W (An),Dn, odd An (AErr entry) | (4/7) | (3/7) | X-P5 |
| odd `pc` (AErr entry) | (4/7) | (2/7) | X-P6 |

  Match rows assert equality of documented and actual; exception rows
  assert the recorded expected-actual AND that documented ≠ actual in
  exactly the recorded direction, with the entry ID in the message — so
  the exception list is enforced, not just narrated. If the author's
  re-trace of any expected-actual disagrees with this table, that is a
  specification defect to raise before implementation, never a number
  to adjust silently.
- One un-attached form measured too (e.g. CLR.W Dn): counts are
  whatever the handler does — asserted only to be recorded in the
  message, establishing the campaign's baseline discipline, with
  `kind == UNAVAILABLE` re-asserted.

## Immediate full-regression check

`cmake --build build --target verify` after implementation: all 88
pre-existing suites byte-identical and passing, the two new suites
passing, `check_no_dynamic_allocation.sh` passing. Expected totals:
90 test executables + 2 scripts (banner conventions per R0325's Gate 4
record).

## Zero-diff confirmation

`git diff --stat` empty on: `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`, `src/hal/`,
`src/bootstrap/`, and every file in `tests/machine/` other than the two
new ones.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
