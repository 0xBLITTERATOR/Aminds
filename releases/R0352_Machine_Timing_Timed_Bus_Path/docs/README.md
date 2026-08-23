# R0352 — Release-Specific Documentation

The implementation narrative for the timed bus path. Five things are
worth keeping: the debt model and why it satisfies Decision 4's
normative text; a specification example that does not exist in this
codebase; the frozen-suite revisions and their genuinely distinct
causes; a parity wait nobody predicted; and what the constant scans
found beyond "no violations".

## 1. The debt model, and why it IS Decision 4

ADR-0015 Decision 4 says a granted word cycle "performs its transfer at
the grant CCK and then elapses two CCK". Read as an instruction to the
implementation that is ambiguous in one specific place: does the bus
elapse those two CCK before returning to the caller, or after?

It cannot be before. The caller — Memory — performs the 16-bit transfer
*after* `am_bus_cpu_cycle` returns. If the bus elapsed the cycle's two
colour clocks first, the machine would already be two CCK past the grant
slot when the transfer happened, and "the transfer is AT the grant CCK"
would be false of every access in the model.

So the two CCK are recorded as `cycle_cck_debt` and paid at the first
moment anything could observe the machine again: the next eligibility
test, an idle elapse, or the instruction boundary. The specification
calls this the deferred-elapse form and it is what Sec 1.1 prescribes;
the point worth recording is *why* it is the only form that satisfies
the Decision's own words rather than a convenience.

The claim is not argued, it is checked. Decision 4 declares its worked
reset example NORMATIVE — grants at hpos 0/2/4/6, fetches complete at
cck 8, reset ends at cck 20 — precisely so that any reading producing a
different trace is the wrong reading. The debt model reproduces it
exactly, and `test_reset_ends_at_the_documented_reset_cost` asserts all
of it.

One consequence is worth stating plainly, because it looks like a
defect until it is named: **after a granted cycle the machine is
deliberately NOT caught up.** `timing.cck` sits on the grant slot with
two colour clocks owed. Any code that reads the clock between a grant
and its settle sees the grant's own CCK — which is correct, because that
is when the transfer happened — and every path that closes an
instruction settles first. The tests that read `cck` mid-access
(`test_a_32_bit_access_is_two_word_cycles_low_address_first`) call
`am_bus_settle` explicitly for exactly this reason.

## 2. `MOVE.L (xxx).L,(xxx).L` does not exist in this codebase

ADR-0015 Decision 7 and the specification's Sec 5 both name
`MOVE.L (xxx).L,(xxx).L` as the worked example of X-C6 — a
Group-0-consumed execution whose 16 granted word cycles (64 clocks)
out-spend X-C2's published 50.

**There is no memory-to-memory MOVE dispatch row in this codebase.**
Verified directly rather than inferred: opcode `0x23F9` returns
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`, and every MOVE handler is an
`ea,Dn` or `Dn,ea` form. The ADR says "e.g.", so the example is
illustrative and no Decision depends on that particular form — but a
test cannot be written against an instruction that does not decode.

The test uses the deepest form that DOES exist: **`ADDI.L #imm,(xxx).L`
trapped on its destination read**, with the arithmetic shown rather than
asserted. Fourteen real word cycles — opcode fetch (1), the 32-bit
immediate (2), the 32-bit absolute address (2), and the Address Error
entry's nine (vector `read32`, PC push `write32`, SR, IR, fault-address
push `write32`, status word) — is 28 CCK of already-granted time against
a published 25. The remainder is negative by 3, X-C6 applies, and the
total stands at the time granted.

This is a smaller overrun than the ADR's example (56 clocks against 50,
rather than 64 against 50), and it is flagged here rather than quietly
substituted: **the substitution should be carried into ADR-0015 if
Francesco ratifies it**, so the ADR's worked example names a form the
model can actually execute.

## 3. Three frozen-suite revisions, three distinct causes

`test_machine_skeleton.c` and `test_timing_master_clock.c` are revised,
and the causes are kept apart deliberately. Merging them would write a
false cause into the record — the same discipline R0345 applied when it
refused to fold X-P8/9/10 into X-P1, and R0347 when it refused to reuse
`expect_recorded_difference` for MOVEM.

- **Cause (a), foreseen and declared.** R0325's Gate 2 condition C7
  declared that every assertion fixing an exact CCK count per
  `am_machine_step` would be revised by the Release implementing clause
  (iii). Two tests are revised on that account, exactly as declared.
- **Cause (b), NOT foreseen.** The cross-instance whole-struct `memcmp`
  in three places — two in the skeleton suite, one in the timing suite —
  cannot survive ANY bus-attachment design, because `am_machine_t` now
  holds wiring pointers that differ between instances by construction.
  This is the Gate 0 collision finding, resolved by ADR-0015 Decision 8.
  C7's declaration does not cover it and does not get to.
- **Cause (c), outside the declaration's scope.** `am_machine_reset` no
  longer ends at `cck == 0`. That is Decision 9, disclosed on its own
  account. The test is REWRITTEN rather than replaced, following
  R0345's precedent: the fact it fixed — reset puts machine time in a
  known, documented place — survives in a new form, so the test survives
  with it under a name that says what it now asserts.

The state-equality helper is written once per affected file rather than
shared through a new test-support header: three small copies of a
comparison, each next to the assertions it serves, are cheaper than a
new build dependency between suites, and the project has no test-support
library to put it in.

## 4. The finding nobody predicted: PAL lines re-phase the slot grid

The revised determinism test first asserted that 300 NOP steps cost
exactly 600 CCK — 2 CCK each, no waits, since a 2-CCK instruction leaves
the next boundary even. It measured **602**.

The two extra colour clocks are real, correct, and interesting. **A PAL
line is 227 CCK — an ODD number.** So slot 226 is followed by slot 0 of
the next line, two EVEN slots in a row, and the even-slot grid re-phases
against absolute CCK at every line boundary. A NOP granted at hpos 226
finishes at hpos 1 — odd — and the next instruction pays exactly one
parity-denial CCK. The run crossed two line boundaries (`vpos == 2`
confirms it independently), so it paid two.

`am_bus.h` states the underlying rule — "the parity is a property of
hpos, never of cck, because line lengths are odd" — and the Gate 0
record derived it. Neither noticed that it makes a mis-phasing event
happen spontaneously **once per scanline**, on a completely uncontended
bus, in a program with no branches. The assertion is now derived from
the documented line length rather than assumed, and carries the `vpos`
cross-check.

This is squarely inside H-2/H-3's declared event-accuracy class — the
totals are unaffected, only intra-instruction placement — but it is the
first time this project has seen the beam structure reach into
instruction timing on its own, and it will matter to the Visual68000
validation track.

## 5. What the scans found besides zero violations

Both Gate-4 scans are clean: 1,080 assertions each, no odd `n`, no
violation of `4*(r+w) <= n`. The number worth recording is the MARGIN.

The tightest cases sit at **exactly zero slack** — `k_timing_unlk`
`12(3/0)`, the whole `k_timing_tst_w_*` family, and many others satisfy
`4*(r+w) == n` with nothing to spare. The invariant is tight, not
vacuous, and that is what makes it load-bearing: it says a documented
cell leaves room for its own documented bus cycles and not one cycle
more. So the X-C6 branch can only be entered by an execution performing
MORE real word cycles than its published `r + w`, which the existing
access-count harness already establishes happens only for a
Group-0-consumed execution's pre-fault cycles. The zero-remainder branch
cannot absorb a non-trapped divergence — Decision 5(iii)'s guarantee,
measured rather than assumed.

## 6. Two smaller notes

**The failure path's settle.** Decision 6 says a failed step "returns
that status". The implementation settles first, and checks the settle's
own status (the coding standard forbids discarding it). If the settle
fails — reachable only on a machine whose clock is itself broken — the
granted cycles are NOT charged and Decision 6's contract cannot be
honoured, so the settle's status is returned instead. On any well-formed
machine that branch is unreachable and the caller receives exactly what
Decision 6 specifies. Recorded because it is a place where the ADR's
text and the no-silent-failure rule had to be reconciled rather than
merely obeyed.

**The refuse-to-charge branch is untestable today, and that is said out
loud.** All 1,165 dispatch rows publish, so no step can reach the
`NONE`/`UNAVAILABLE` check. The suite asserts the positive fact instead
(a stepped instruction publishes a real kind and an even `n`) and the
test file records that the branch exists for a future Release that adds
an ungated row. The odd-`n` branch, by contrast, IS directly testable
through `am_bus_instruction_boundary`, and is tested.
