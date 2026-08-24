# R0371 — Gate 2 Architecture Review: **FAIL**

Independent review of ADR-0019, run per Francesco's standing requirement
that every new-architecture ADR gets a structured independent review
before he approves Gate 2. Reviewer: `gate-architecture-review`
subagent, Opus, effort Max. It built a scratchpad copy of the tree,
applied S-1 exactly as specified, and re-ran the suite; it modified no
file in the repository.

**Verdict: FAIL.** The release is sent back to **Gate 0** (scope) and
**Gate 1** (specification). It did not proceed to Gate 3.

The reviewer was explicit that the *direction* of ADR-0019 is probably
right, and offered a corroboration the ADR had missed: R0370 measured
ADDX.B and SUBX.B at 100% while ADDX.W sits at 67.32% and ADDX.L at
89.52%. **A byte access can never raise an Address Error**, so a
commit-order defect is invisible at byte size by construction and
visible only at word and long. That is a stronger argument than the one
the ADR made. The failure is on scope, evidence handling, and one
refuted sentence — not on the decision.

## The three findings I verified myself before accepting the verdict

A reviewing agent can be wrong; these were re-measured directly.

**F-1 — "Observable only on a fault" is FALSE.** Confirmed structurally:
`src/machine/am_cpu.c` documents *"cpu completely untouched"* on the
plain `am_status_t != AM_OK` path at **1,981 sites**, and the R0355
memfault `--wrap` harness makes that path observable. It is **not** a
68000 fault. Applying S-1 breaks 23 frozen CHECKs across five binaries,
21 of them on that non-fault path. The ADR reasoned about one failure
channel when the model has two.

**F-3 — A success-path counterexample exists at the rule's stated
scope.** Confirmed: `include/aminds/am_cpu.h:1353` documents that when
MOVEM's own address register appears in its register list, the value
written is its **original pre-instruction** value — achieved precisely
by deferring the commit to the end of the transfer. `MOVEM.W A1-A3,-(A3)`
faults nowhere and every access succeeds, yet a per-transfer commit
changes what is stored. Decision 1 as drafted is universal; it is
therefore wrong as drafted.

**F-8 — Two arithmetic errors in my own evidence.** Re-derived:

- `761 decremented + 0 unchanged = 761`, not 817. **56 cases were
  unaccounted for.** They are all `Ay == A7` — the supervisor-switch
  artefact — but the Gate 0 record attached that explanation to a
  *different* table and left this one reading as exhaustive.
- The 269-case table is a **subset** of the 817 (548 source-odd + 269
  destination-only = 817). "Unanimous over 1,086 relevant cases"
  therefore **double-counts**. The true sample is **817**.

## The remaining blocking findings, accepted without independent re-check

- **F-2 — the scope statement is short by 213 sites.** 221 hand-written
  handlers compute a side-effecting address and then access it; the
  release named 8. Every one of the other 213 implements the convention
  Decision 4 calls wrong. Either the release is a 221-site sweep (not
  "surgical", and against §6.5), or Decision 4's claim to close
  ADR-0017's divergence is false because it opens a larger one.
- **F-4** — no §24.2 enumeration of the frozen assertions the ADR
  invalidates. ADR-0017's own Decision 5 correction named all six of
  its; ADR-0019 names zero.
- **F-5** — the ADR omits *Alternatives Considered* and *Future
  Implications*, which §7.5 and the project template require. The
  reviewer notes this is why F-2 and F-3 went unnoticed.
- **F-6** — provenance misdescribed: the ADR calls the corpus
  "hardware-derived" in the two load-bearing sentences and
  "emulator-derived" only where Francesco reads to decide. It is
  MAME-microcode-derived, and must say so uniformly.
- **F-7** — the evidence is entirely `ADDX.W`, a hand-written handler
  that does not use `ea_read`/`ea_write`, yet the change alters the
  generic layer serving 280 MOVE cells, Scc and BTST.
- **F-9** — no Release Definition Document existed (§30.3, §30.10).

Non-blocking conditions F-10 … F-21 are recorded in the reviewer's own
verdict and are to be resolved in the same pass. Of these, **F-20** is
already actioned here: the ADR's status was set to "Accepted subject to
ratification" before its Gate 2 ran, which inverts the order ADR-0017
followed, and has been reverted to **Proposed**.

## The reviewer's drafting recommendation, adopted

> *the side effect commits with the address computation **for a single-
> access operand evaluated by the EA layer or by a per-operand
> handler**; MOVEM's multi-transfer forms commit once, at the end, and
> that is a different rule with its own documented evidence.*

That version survives F-3, is supported by the measurement, and does not
open a 213-site debt.

## Gate 3 escalation, decided here

Once the above is resolved, Gate 3 escalates to
`gate-new-mechanism-implementation` (Opus), maximum effort — on
evidence, not habit: the layer change alone breaks 18 frozen CHECKs
across three binaries, and the same path serves MOVE, Scc and BTST.

## Independent defect found, and not this release's

**F-22.** `test_move_l_dn_pi_odd_destination_traps_without_incrementing_an`
(`tests/machine/test_cpu_address_error_move_cmpi_tst.c:72`) is
**vacuous**. Its macro puts the source register into MOVE's
*destination* register field, so `OPCODE_MOVE_L_DN_PI(1u, 0u)` assembles
`$22C0` = `MOVE.L D0,(A1)+`. Executed directly: status `AM_OK`, pc
0x20→0x22 (**no trap**), ssp unchanged (**no frame**), and A0 untouched
only because **A0 is not an operand**. Both CHECKs pass for the wrong
reason.

Verified independently by execution before being accepted. It matters to
this release beyond housekeeping: R0371 exists to invert exactly this
behaviour, and of the three assertions pinning it, one turns out to hold
nothing. Fixed as **R0372**.
