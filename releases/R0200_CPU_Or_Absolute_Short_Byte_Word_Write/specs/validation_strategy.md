# Validation Strategy — R0200

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 40 new test
functions (71 new checks, 1523 total in the suite: 20 for
`OR.B Dn,(xxx).W`, 20 for `OR.W Dn,(xxx).W`), covering:

- the OR result written back to the extension-word-given effective
  address;
- the source register left completely unchanged;
- sign-extension of high addresses (byte direction), reapplying
  R0199's own finding to the write direction, proven via a directed
  failure;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation), the
  destination read failure (the SECOND), and the destination write
  failure case (the THIRD, documenting the shared-bounds-check
  finding);
- non-collision against OR.L Dn,(xxx).W (R0198, opmode `110`), OR.B/W
  (xxx).W,Dn (R0199, opmode `000`/`001`), OR.B/W Dn,(An) (R0180,
  ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`), DIVU.W's own
  opmode-011 shape, and (word direction only) this Release's own new
  byte-direction row;
- determinism and N-times-repeated reproducibility, confirming both
  CPU state and resulting memory state are byte-for-byte identical.

## THREE test-authoring bugs caught and fixed during Gate 4

All three were self-caught by the test suite's own first build/test
run (3 checks FAILED) and fixed before freeze; the root cause in all
three cases was copy-adapting a test literal from AND's own equivalent
test (which uses `&`) without re-deriving it for OR's own `|`
semantics:

1. **`test_or_w_dn_aw_repeated_n_times_is_reproducible`**: the test
   correctly computed a fixed point of `0x0F | 0x0F0F = 0x0F0F` across
   four repeated instructions, but the assertion's own expected value
   was mistakenly written as `0x0Fu` (copied from a differently-scoped
   AND assertion) instead of `0x0F0Fu`. Fixed by correcting the
   expected value to `0x0F0Fu`.
2. **`test_or_w_dn_aw_does_not_misdecode_aw_dn_shape`**: initialized
   `D1 = 0xFFFF` before the OR, a value that is a safe "no-op" starting
   point for AND's own `&` semantics (`0xFFFF & X == X`) but is NOT a
   no-op for OR's own `|` semantics (`0xFFFF | X == 0xFFFF`
   unconditionally, masking the real read value entirely). Fixed by
   initializing `D1 = 0x0000` instead, so the OR result equals the
   memory operand cleanly and the assertion (`D1 == 0x0F0F`) is
   actually exercised.
3. **`test_or_w_dn_aw_does_not_misdecode_dn_dn_shape`**: the identical
   `0xFFFF`-as-poison mistake, this time on `D1` before `OR.W D0,D1`.
   Fixed the same way — `D1 = 0x0000` instead of `0xFFFF`.

**DURABLE LESSON for any future AND-to-OR (or generally, any
`&`-to-`|`) test-adaptation Release**: a poisoned/starting register
value that is a safe identity element for AND's own `&` (`0xFFFF`,
all-ones) is NOT a safe identity element for OR's own `|` — the
correct OR identity element is `0x0000` (all-zeros) instead. This is
now the second distinct test-authoring pitfall category documented for
this project (after R0166's own "stale out-of-range address" lesson),
and is recorded here for the next Release to check against explicitly
rather than trusting the AND-derived literal at face value.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
