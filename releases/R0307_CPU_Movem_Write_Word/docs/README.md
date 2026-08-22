# R0307 — Release-Specific Documentation

R0307 introduces **no new ADR**. Six more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) unchanged;
CPU-Memory interaction (ADR-0005) is unchanged in shape.

## A subtle correctness property proven by construction

The "addressing register included in its own predecrement list"
question is the kind of edge case that could easily be gotten wrong
without deliberate verification: does the value written reflect the
register's own original state, or some partially-decremented
intermediate? This Release's own implementation gets it right not by
special-casing the scenario, but by construction - the register file
is read directly on each loop iteration, and the address-register
commit is deferred to the very end, exactly mirroring Musashi's own
code shape. A dedicated test (`test_movem_re_pd_addressing_register_
included_in_list_writes_its_own_original_value`) verifies this
explicitly rather than trusting the "it should just work" intuition.

## Two debug-program sanity checks, one of which caught its own mistake

Before writing the full 39-check test file, two standalone debug
programs were run against the freshly-built library. The first (AI
form) passed immediately. The second (PD form) did NOT match its own
expected values - not because the implementation was wrong, but
because the debug script itself set `cpu.ssp` while leaving the CPU
in its default User mode (`am_cpu_init` zeroes `sr`), so A7 actually
aliased to the unset `usp` instead. This was diagnosed, the debug
script corrected, and re-run to full agreement before any assertion
in the actual test file was written - the same "verify the mechanism
in isolation before authoring the full suite" discipline R0305's own
address-range-bug lesson and R0306's own pre-test-file sanity check
both already established, now paying off a second time by catching a
test-harness mistake rather than an implementation one.

## MOVEM.W now complete; MOVEM.L is the clear next step

With both directions of MOVEM.W proven (R0306's own read direction,
this Release's own write direction, including its genuinely distinct
predecrement sub-mechanism), extending to `.L` size is now a
well-understood, low-risk follow-up - the same "prove the mechanism,
then extend size/breadth" pattern this codebase has applied
consistently since CHK's own R0298 -> R0299 pair.

See `specs/movem_write_word_semantics.md` for the full addressing-
mode derivation and the reversed-bit-order/decrement-before-write
mechanics.
