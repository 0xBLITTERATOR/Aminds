# R0326 — Instruction Timing Exposure Semantics

**Release:** R0326_CPU_Instruction_Timing_Exposure
**Status:** Gate 1 specification (design phase; Fable 5 at effort Max
under the `CLAUDE.md` design-phase override)
**Normative basis:** ADR-0013 Decisions 3(a)/3(c) (inherited, binding);
ADR-0014 (Proposed, this Release's own)
**Ground truth:** every timing figure below traces to a cell of the
M68000 User's Manual Section 8 tables as transcribed in R0325's Research
record, finding F-10
(`releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`).
Figures that F-10 does not settle are numbered conventions (Sec 8), never
silent facts (Manifest Sec 6.4).

---

## 1. What this Release adds, in one paragraph

The CPU states what its last execution cost, in the source's own
vocabulary: `n(r/w)` — total 68000 clock periods, word-read bus cycles,
word-write bus cycles (a 32-bit access is two bus cycles; ADR-0013
3(a)). The value is *documented data*, published into one new CPU-owned
state field by the code that completed the execution. Nothing is
charged, wired, or timed — `am_cpu_execute_instruction` remains isolated
(ADR-0006 posture), the clock is untouched, and the machine's observable
execution behavior is byte-for-byte identical before and after this
Release. R0326 is the mechanism singleton; per-family data attachment
follows as a batched campaign (Release Document, Sec 15).

## 2. Public interface (`include/aminds/am_cpu.h`)

### 2.1 New types

```c
/* R0326/ADR-0014: classification of the published timing values. */
typedef enum am_cpu_timing_kind {
    AM_CPU_TIMING_KIND_NONE        = 0, /* no successful execution since init/reset */
    AM_CPU_TIMING_KIND_UNAVAILABLE = 1, /* executed; this form's data not yet attached */
    AM_CPU_TIMING_KIND_EXACT       = 2, /* documented cell/formula, exact */
    AM_CPU_TIMING_KIND_MAXIMUM     = 3, /* tabulated maximum (recorded convention, ADR-0013 3(c)) */
    AM_CPU_TIMING_KIND_CONVENTION  = 4  /* fixed by a numbered per-form convention, Sec 8 */
} am_cpu_timing_kind_t;

/* R0326/ADR-0014: documented cost of the most recent successful
 * execution. Four uint16_t fields, deliberately: no padding bytes, so
 * whole-struct memcmp determinism comparisons stay exact. */
typedef struct am_cpu_instruction_timing {
    uint16_t kind; /* an am_cpu_timing_kind_t value */
    uint16_t n;    /* total 68000 clock periods (n/2 CCK; ADR-0013 Decision 1) */
    uint16_t r;    /* word-read bus cycles (documented) */
    uint16_t w;    /* word-write bus cycles (documented) */
} am_cpu_instruction_timing_t;
```

### 2.2 New field on `am_cpu_t`

`am_cpu_instruction_timing_t last_instruction_timing;` — appended after
`sr`. Owner: the CPU subsystem (Manifest Sec 15.6, "execution state").
No new public function is added: the field is plain observable state
(Sec 15.7), read directly, exactly like `pc` or `sr`.

### 2.3 Field semantics (the contract)

- After `am_cpu_init`: all four fields 0 (`kind == NONE`).
- After `am_cpu_reset` (successful): all four fields 0 (`kind == NONE`).
  The reset sequence's own documented cost (Table 8-14, RESET 40(6/0))
  is deliberately **not** published: reset-sequence timing is ADR-0013
  obligation C(i), owned by the timed-bus-path ADR (ADR-0015).
- After `am_cpu_execute_instruction` returns `AM_OK`: the field
  describes **that execution** —
  - `kind == EXACT | MAXIMUM | CONVENTION`: the values are this form's
    published data for the outcome that actually happened (branch taken
    vs not, exception entry vs normal completion, etc.);
  - `kind == UNAVAILABLE`: the executed form's data is not yet attached
    (rollout state); `n == r == w == 0`.
- After `am_cpu_execute_instruction` returns anything other than
  `AM_OK`: the field is **bit-for-bit untouched**, like every other CPU
  field — the frozen "cpu untouched on failure" contract extends to it.
- The field never holds a stale value that could be mistaken for fresh
  data: `kind` is rewritten on every successful execution (Sec 4.3).
- `r` and `w` are always the **documented word bus-cycle counts**, never
  measured ones. Actual access counts are a validation-harness quantity
  at this Release (Sec 7) and a bus-path quantity from ADR-0015 on;
  they are never CPU state (one owner per quantity, Sec 15.6).
- A **direct bench call** to `am_cpu_raise_exception` (with a mapped
  vector) or `am_cpu_raise_address_error` also publishes on success:
  the primitive cannot know its caller, so a direct invocation
  publishes exactly as an execution-path one does. The `am_cpu.h` field
  contract states this (Gate 2 Rec2).

## 3. Unit rules (inherited, restated for implementers)

- One bus cycle = one 16-bit word transfer = 4 clock periods = 2 CCK
  (F-1, F-9). `am_memory_read32`/`write32` = **two** bus cycles;
  `read16`/`write16`/`read8`/`write8` = one each (byte accesses occupy a
  full bus cycle; ADR-0013 3(a)).
- Every Section 8 `n` is even; `n/2` is a whole CCK count. Idle
  (internal) clocks per form = `n − 4·(r + w)` and are never negative in
  published data (Sec 8.1 resolves the one printed negative, STOP).

## 4. Publication mechanism (`src/machine/am_cpu.c`)

### 4.1 The publish helper

One internal helper, the only writer of the field:

```c
static void timing_publish(am_cpu_t *cpu, uint16_t kind,
                           uint16_t n, uint16_t r, uint16_t w);
```

Unconditional four-field store. Callers invoke it **only on paths that
end in `AM_OK`**, after the last fallible operation of the execution —
the same commit-only-on-success discipline as every register write.

### 4.2 Who calls it

1. **Rolled-out handlers**, on their normal completion path, with their
   form's cell (or formula result, or matrix cell) and its kind. A
   shared resolver publishes once for its whole family when it alone
   knows the outcome (R0326: `resolve_conditional_branch` publishes the
   Table 8-9 cell for the taken/not-taken × byte/word case it resolved).
2. **`am_cpu_raise_exception`**, centrally, immediately before its
   successful return, from a static vector→cell mapping covering exactly
   the instruction-originated Table 8-14 rows:

   | vector(s) | published | cell (F-10, Table 8-14) |
   |---|---|---|
   | 4 | EXACT 34(4/3) | Illegal Instruction |
   | 5 | EXACT 38(4/3) | Divide by Zero — base; the "+" (the form's own word-EA time) is added by the DIV handler's batch; a Dn-source form adds 0 |
   | 6 | EXACT 40(4/3) | CHK Instruction — base, same "+" rule |
   | 7 | EXACT 34(5/3) | TRAPV Instruction |
   | 8 | EXACT 34(4/3) | Privilege Violation |
   | 32–47 | EXACT 34(4/3) | TRAP Instruction |
   | all others | *no write* | vectors 0–3 (reset/bus error: not instruction-originated or not modelled), 9 (Trace: no handler generates it yet), 10/11 (Table 8-14 has no A-line/F-line row — publishing one would fabricate), 24–31 (interrupt entry: excluded until H-6 is resolved at the bus-wiring Release; keeps R0324's `am_cpu_request_autovector_interrupt`, which calls this primitive with vectors 25–31, publication-free), everything else |

   Central publication rests on one standing discipline, inherited by
   every future caller: a successful `am_cpu_raise_exception` or
   `am_cpu_raise_address_error` must remain the caller's **last
   fallible operation**. This is true of every current caller (verified
   at Gate 2 — TRAP, TRAPV, CHK, DIVU/DIVS, ILLEGAL, the
   privilege-violation helper, the wrappers, the odd-`pc` path), and
   any future violation would already break the untouched-on-failure
   contract independently of timing (Gate 2 Rec1).

3. **`am_cpu_raise_address_error`**, immediately before its successful
   return: CONVENTION 50(4/7) (Table 8-14, Address Error) under
   hypothesis H-8 (Sec 8.2). This single point covers all three Address
   Error paths — the four ADR-0011 `data_*` wrappers, the odd-`pc`
   instruction-fetch check in `am_cpu_execute_instruction`, and any
   direct handler use — with zero wrapper edits.
4. **`am_cpu_execute_instruction`** — the backstop only (Sec 4.3). It
   publishes no cells itself.

`am_cpu_request_autovector_interrupt` is **not** a publication point and
is not modified (zero diff): interrupt-entry cost exposure is explicitly
excluded until H-6 (autovector IACK duration / E-clock phase) is
consulted at the bus-wiring Release.

### 4.3 Freshness: the row gate and the dispatcher backstop

`am_cpu_opcode_entry_t` gains a fourth member:

```c
uint8_t publishes_timing; /* 1u = this row's handler publishes on every
                           * successful outcome; 0u = not yet rolled out */
```

`am_cpu_execute_instruction`'s dispatch changes from a tail call to:

```c
status = k_opcode_table[i].handler(cpu, memory, opcode);
if (status == AM_OK && k_opcode_table[i].publishes_timing == 0u) {
    timing_publish(cpu, AM_CPU_TIMING_KIND_UNAVAILABLE, 0u, 0u, 0u);
}
return status;
```

Properties this buys, each test-asserted (see
`specs/validation_strategy.md`):

- `kind` always describes the execution that just completed — stale
  data is structurally impossible;
- failure paths write nothing (the write sits behind `status == AM_OK`);
- during the rollout, a not-yet-attached form reports a disclosed
  absence (`UNAVAILABLE`), never a wrong number — including when its
  execution ended in a centrally-published exception entry (the gate
  intentionally masks the central publication for ungated rows, one
  uniform rule; the correct entry cell becomes visible the moment the
  form's batch sets its gate);
- a wrong gate in either direction is caught by the form's own
  acceptance test (0-with-publishing-handler → test sees `UNAVAILABLE`;
  1-without → test sees the previous execution's values).

All 1,165 rows receive an explicit fourth initializer in this Release
(`, 0u`, or `, 1u` for the Sec 5 proof set) — a one-time mechanical
edit whose completeness the build enforces (`-Wextra -Werror`,
missing-field-initializers). Batches thereafter only flip existing
values, on the same line as the row they alter.

Gate 3 states, in its own record, where the member sits inside
`am_cpu_opcode_entry_t` and why (Sec 7.2 — Gate 2 Rec3): appended after
`handler`, it costs 8 padding bytes per row (~9 KB of `static const`,
negligible but nonzero); placed between `match` and `handler`, it costs
nothing but puts the new initializer mid-row. Either is acceptable; the
choice must be written down.

### 4.4 Data representation rules (for this Release and every batch)

- The stored data mirrors the source's own shape: named constants for
  fixed cells (each comment citing table and row); the Table 8-2 / 8-3
  matrices as matrices when the MOVE batch lands; one shared Table 8-1
  effective-address cost table for the "+"-notation families; documented
  formulas (`6+2n(1/0)`, `12+4n(3+n/0)`, …) computed from the value the
  handler alone knows (shift count, register-mask population, condition
  outcome).
- No derived cell is ever stored where the source prints one; no
  printed cell is silently "corrected" — a suspect cell either passes
  the page-image re-check or rolls out under a numbered convention
  (Sec 8.3).
- The acceptance tests carry their own independent transcription of
  every attached cell; implementation tables and test tables are
  deliberately differently shaped so one transcription error cannot
  silently satisfy both.

## 5. R0326 proof set (the forms that carry real data in this Release)

Chosen to exercise every structural element of the mechanism at least
once, while staying a singleton-sized change. All cells from F-10.

| # | Form (dispatch row) | Published (kind, n(r/w)) | Cell | What it proves |
|---|---|---|---|---|
| 1 | NOP (`handle_nop`) | EXACT 4(1/0) | Table 8-12 | fixed cell; the minimal case |
| 2 | MOVE.L Dn,(An) (`handle_move_l_dn_ai`) | EXACT 12(1/2) | Table 8-3, row Dn, col (An) | matrix cell; **32-bit write = two bus cycles** (3(a)) |
| 3 | MOVE.W (An),Dn (`handle_move_w_ai_dn`) | EXACT 8(2/0) | Table 8-2, row (An), col Dn | matrix cell; and, with odd `A0`, the wrapper-trapped outcome → CONVENTION 50(4/7) via Sec 4.2(3) |
| 4 | Bcc byte/word, all 14 conditions, via `resolve_conditional_branch` | EXACT — taken 10(2/0); not-taken byte 8(1/0); not-taken word 12(2/0) | Table 8-9 | dynamic outcome known only at resolution; one edit covers a family; class-P entry X-P1 (Sec 8.4). BRA is **not** among them: `handle_bra` does not dispatch through the resolver (R0021 deliberately duplicated rather than modify R0020's frozen handler — verified at Gate 2, `am_cpu.c` comment at the resolver; Gate 3 re-verifies), so BRA stays gated 0 and reads `UNAVAILABLE` |
| 5 | LSL.W #q,Dn (`handle_lsl_w_dn`) | EXACT (6+2q)(1/0), q = 1..8 from the opcode count field | Table 8-7 | documented formula with a handler-known parameter |
| 6 | DIVU ⟨Dn⟩,Dn (`handle_divu_w`; verified the Dn-source row at Gate 0) | non-zero divisor (success **or** overflow-with-V-set — both `AM_OK` completions of the division, covered by Table 8-4's single starred cell): MAXIMUM 140(1/0) (+ EA = 0 for Dn); zero divisor: EXACT 38(4/3) via Sec 4.2(2) | Table 8-4 (max, starred); Table 8-14 | the MAXIMUM kind; a three-outcome handler where one outcome publishes centrally |
| 7 | STOP (`handle_stop`) | supervisor: CONVENTION 8(2/0) (X-C1, Sec 8.1); user mode: EXACT 34(4/3) (PV, central) | Table 8-12 (printed 4(0/0)); Table 8-14 | the named negative-remainder defect, resolved; the PV outcome |
| 8 | TRAP #0–#15 (`handle_trap`) | EXACT 34(4/3), published centrally — the handler body needs no edit, only its gate | Table 8-14 | an instruction whose only outcome is an entry |
| 9 | odd `pc` at `am_cpu_execute_instruction` | CONVENTION 50(4/7) via Sec 4.2(3) | Table 8-14 | instruction-fetch Address Error path |
| 10 | ADD.W (An),Dn (`handle_add_w_ai_dn`) | EXACT 8(2/0) | Table 8-4, op ⟨ea⟩,Dn, B/W: 4(1/0)+ **plus** Table 8-1, (An), B/W: 4(1/0) | the "+EA" composition — a base cell added to the shared Table 8-1 effective-address table, the mechanism batches B2–B4 hang on (Gate 2 R1; introduces the shared EA table one batch early, deliberately) |

Row gates set to `1u`: rows 1–3, 5–8 and 10 above plus the fourteen
Bcc rows — **22 rows** (BRA's is not among them; see row 4). Every
other row: `0u` → `UNAVAILABLE`.

Implementation note for Gate 3 (Gate 2 Rec6): DIVU's publication lives
in `divu_w_finish` — only it distinguishes the three outcomes. That
placement is safe for the gated-0 EA sibling forms that share the
helper: the dispatcher backstop masks their publications until their
own batch flips their gates.

The proof set deliberately excludes: every form touching a
transcription-flagged cell (Sec 8.3); MOVEM (its batch owns the flagged
cells and the mask-popcount formula); interrupt entry (H-6); Trace;
RESET-the-instruction and reset-the-sequence.

## 6. Error contract

No new `am_status_t` values. Publication cannot fail; it is a plain
store on already-successful paths. All existing error semantics of
`am_cpu_execute_instruction`, the exception primitives, and the wrappers
are unchanged, including "cpu untouched" on every non-`AM_OK` return —
now covering the new field. `am_status.h` is on the zero-diff list.

## 7. The actual-vs-documented cross-check (validation harness only)

Required by the Gate 2 record and ADR-0013 3(c): per form, the word bus
cycles the handler actually performs are measured and compared with the
documented `r`/`w` — turning Section 8 into an independent check on
every handler's Memory-access discipline.

- **Mechanism:** a dedicated test executable links with GNU linker
  symbol interposition (`-Wl,--wrap=am_memory_read8,...` for all six
  accessors). The `__wrap_` functions increment word-equivalent counters
  — `read8`/`read16`/`write8`/`write16` by 1, `read32`/`write32` by 2
  (3(a) size-derived arithmetic) — then delegate to the `__real_`
  implementations. Zero machine sources touched; zero call sites
  touched; the instrument exists only in that test binary (Manifest
  Sec 15.7: validation mechanisms must not become part of the machine
  model). Host-side only; the host validation environment is the
  project's documented Debian ARM64 / GCC baseline, whose binutils and
  LLD both support `--wrap`. If a future host lacks it, the recorded
  contingency is a test-local reimplementation of the six-accessor
  contract — an explicitly named fallback, not built now.
- **Assertion:** for every proof-set form and outcome, counted (r, w)
  equals the documented (r, w) — except the forms on the exception
  list, where it equals that entry's recorded expected-actual, and the
  test message names the entry.
- The harness itself is validated first: one direct `am_memory_read32`
  must count 2, one `read16` must count 1.

## 8. The per-form exception list

The list is normative (this section and its batch-extensions),
machine-readable (`kind`), and test-enforced (Sec 7). Entries carry an
identifier, the printed cell, the published data, the reason, and the
verification trigger. Three classes.

### 8.1 Class C — numbered conventions (kind = CONVENTION)

**X-C1 — STOP.** Printed 4(0/0) (Table 8-12). The handler performs two
reads (the opcode word, read by the dispatcher, and the immediate SR
word) = 8 clocks of bus time > 4: the negative remainder ADR-0013 3(c)
names. On hardware both words arrive through the prefetch stream and
Section 8's accounting charges them to earlier instructions; the
no-prefetch model (S-1) performs them as this instruction's own bus
cycles. **Resolution: publish 8(2/0)** — exactly the bus time of the two
real accesses, zero invented idle clocks — so the future charging rule
(total = published `n`, remainder ≥ 0) holds uniformly with no clamp and
no engine special case. Deviation from the printed cell disclosed here
and in `accuracy_classification.md` (event-accurate for this form).
Trigger: bus-trace evidence (same as H-2/S-1).

**X-C2 — executions consumed by an Address Error (hypothesis H-8).**
Table 8-14 documents the entry sequence, 50(4/7), including the fetch of
the handler's first instruction; no source documents the clocks the
aborted instruction consumed before the fault. **Convention: the
published (and, from ADR-0015 on, charged) cost of such an execution is
the entry cost alone, 50(4/7).** The pre-fault accesses the model
actually performed remain visible to the Sec 7 harness and are part of
this entry's expected-actual. Registered as **H-8** in the milestone
hypotheses register (this Release's report hands the registration to the
orchestrating session). Trigger: bus-trace evidence.

*Latent consequence, disclosed at Gate 2 (review finding (h), condition
R3):* for trapped executions with deep effective addresses, the
pre-fault bus cycles the model performs plus the entry's own cycles can
exceed the published 50 clocks — e.g., `MOVE.L (xxx).L,(xxx).L` trapped
on its destination write performs 7 pre-fault word reads (28 clocks)
plus the entry's 9 word cycles (36 clocks) = 64 clocks of actual bus
time against a published `n` of 50, a remainder of −14 under the future
charging rule. This is a second instance of the negative-remainder
class ADR-0013 3(c) named for STOP. It is latent at R0326 — nothing is
charged, and this Release's own entries are safe (X-P5 totals 40 ≤ 50;
X-P6 totals 36 ≤ 50). Defining the charging of such executions —
without silent clamping, and **not** by making the published value
depend on pre-fault actuals, which would breach "documented values
only" — is a named obligation of ADR-0015 (recorded in ADR-0014's
Future Implications); the per-form expected-actuals each batch records
bound the exposure exactly.

### 8.2 Class M — tabulated maxima (kind = MAXIMUM)

DIVS 158(1/0)+, DIVU 140(1/0)+ (Table 8-4, starred — "less than 10%
difference"; charging the maximum is ADR-0013 3(c)'s recorded
convention). Also starred maxima to be published as MAXIMUM by their
batches: Table 8-8's long-form BCHG 8(1/0)/12(2/0), BCLR 10(1/0)/14(2/0),
BSET 8(1/0)/12(2/0). MULS/MULU 70(1/0)+ are starred maxima **with a
documented exact formula in the same source** (38+2n, n defined per
mnemonic); their batch decides — and records — whether to publish the
exact formula (EXACT, recommended: strictly more fidelity from the same
primary source) or the maximum; this specification permits both.

### 8.3 Transcription-flagged cells (no data until settled)

These cells may not be attached by any batch until the User's Manual
page image confirms them, or — if the image is unobtainable — until the
batch registers a numbered convention with the proposed value below.

| Cell | Printed (F-10) | Anomaly | Proposed convention |
|---|---|---|---|
| Table 8-3, (d16,PC) → (xxx).L | 32(5/2) | column pattern and the source's own additive structure give (6/2); n unaffected | 32(6/2) |
| Table 8-10, MOVEM.L M→R, (An)+ | 12+8n(3+n/0) | every neighbouring long cell has 2n reads; (3+2n) gives the table's own zero-idle pattern | 12+8n(3+2n/0) |
| Table 8-10, MOVEM.W M→R, (d16,PC) | 16+4n(4n/0) | F-10 itself notes "evidently (4+n/0)"; (4+n) gives zero idle | 16+4n(4+n/0) |
| Table 8-12, RTR | 20(2/0) | **new finding, this Gate 0:** semantically impossible — RTR must read at least four words (opcode, CCR word, PC high, PC low); r = 2 cannot be right. 20(5/0) matches RTS's 16(4/0) zero-idle pattern plus the CCR word | 20(5/0) |

The RTR row is to be appended to the milestone state file's "Open
transcription checks" (orchestrating session; this Release's report
requests it). One further observation, flagged but **not** suspect
enough to quarantine: Table 8-12 prints MOVE to CCR as 12(1/0) beside
MOVE to SR 12(2/0); the asymmetry is odd, but the cell is arithmetically
and semantically possible, so it rolls out as printed, with its batch
noting the asymmetry.

### 8.4 Class P — documented counts the no-prefetch model does not reproduce (kind stays EXACT)

For these forms the documented `n` is published and (later) charged
exactly; only the *actual* access stream differs from the documented
`r`/`w`, by the fetch-ahead the model deliberately omits (S-1). Each
entry records the expected-actual for the Sec 7 harness. R0326's own
entries (each traced from the handler code; re-verified at test
authoring):

| ID | Form / outcome | Documented | Expected actual | Difference |
|---|---|---|---|---|
| X-P1 | Bcc.B taken; BRA.B (if resolver-shared) | 10(2/0) | (1/0) | −1 read: the second target-fetch is prefetch (S-1); no extension word exists |
| X-P2 | TRAP #n | 34(4/3) | (3/3) | −1 read: Table 8-14 counts the handler's first-instruction fetch |
| X-P3 | Privilege Violation entry (proof set: STOP in user mode) | 34(4/3) | (3/3) | same as X-P2 |
| X-P4 | Divide by Zero entry (proof set: DIVU Dn form) | 38(4/3) | (3/3) | same as X-P2 |
| X-P5 | Address Error entry, data access (with X-C2) | 50(4/7) | (3/7) | −1 read: handler's first-instruction fetch |
| X-P6 | Address Error entry, instruction fetch (odd `pc`) | 50(4/7) | (2/7) | −2 reads: the faulting fetch itself was never performed, plus X-P5's |

Forms whose expected actual **equals** the documented counts are the
default and appear on no list: in the proof set that is NOP (1/0),
MOVE.L Dn,(An) (1/2), MOVE.W (An),Dn (2/0), ADD.W (An),Dn (2/0),
Bcc.B not-taken (1/0), Bcc.W taken and not-taken (2/0), LSL.W #q,Dn
(1/0), DIVU's non-zero-divisor completions — success or
overflow-with-V-set — (1/0), and STOP under X-C1's published (2/0). Batches extend this section with
their own traced entries (JMP/JSR/RTS/RTE and the other flow-control
forms are expected to join class P; single-operand forms join only if
their handler's access pattern — e.g. CLR's read-before-write — is
traced to differ).

## 9. Determinism and observability

- Publication is a pure function of (cpu state, memory contents,
  opcode): two machines fed identical inputs remain `memcmp`-identical
  through any sequence of executions, failures included.
- `am_cpu_instruction_timing_t` has no padding (four `uint16_t`);
  `sizeof` is asserted by test so a future edit cannot silently
  reintroduce indeterminate bytes.
- The field is plain state: no accessor, no hook, no side effect on
  read (Sec 15.7).

## 10. Deliberately excluded (each with its owner)

- **Charging, wiring, any clock interaction** — the bus-wiring Release
  (ADR-0015); R0326 changes no observable execution timeline.
- **Interrupt-entry cost (vectors 24–31)** — H-6; the bus-wiring
  Release consults User's Manual Sec 3.7, Sec 5, Appendix B first.
- **Reset-sequence cost (RESET 40(6/0) entry; `am_cpu_reset`)** —
  ADR-0013 obligation C(i), ADR-0015.
- **Trace (vector 9), A-line/F-line (10/11)** — no generator exists; no
  Table 8-14 row exists for 10/11; mapped only when a Release needs
  them.
- **The remaining ~1,140 forms' data** — the batched campaign (Release
  Document Sec 15), each batch a Release under the unchanged Gate
  system.
- **Runtime actual-cycle counting inside the machine** — ADR-0013
  obligation C(g), decided by ADR-0015; at R0326 actual counts exist
  only in the Sec 7 harness.
- **Intra-instruction placement of bus cycles and idle clocks** — H-2;
  nothing here constrains or claims it.
- **MULS/MULU exact-formula publication** — permitted, decided at their
  batch (Sec 8.2).
