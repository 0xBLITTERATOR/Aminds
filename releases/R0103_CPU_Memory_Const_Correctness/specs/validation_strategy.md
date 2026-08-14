# Validation Strategy — R0103

## Host-Side Automated Validation

No new tests are added — this Release introduces no new behavior.
Instead, the validation strategy is:

1. Confirm the full pre-existing test suite (all twenty executables,
   7016 checks total as of the immediately preceding frozen state,
   R0102) builds and passes with an IDENTICAL total check count after
   the refactor. Any difference — fewer checks, more checks, or any
   failure — would indicate an unintended behavioral change and must
   be investigated before freezing.
2. Confirm `git diff --stat` on every file under `tests/` is empty —
   no test file needed any modification, since every caller already
   passes a genuinely non-const `am_memory_t` object.
3. Confirm by direct `grep` that zero `(am_memory_t *)memory` casts
   remain in `src/machine/am_cpu.c`.
4. Confirm by direct inspection that `am_cpu_reset`,
   `resolve_conditional_branch`, and `resolve_dbcc` still take
   `const am_memory_t *` — these three genuinely only read Memory and
   must NOT be widened, since doing so would (unlike the handler
   signatures) actually weaken a currently-true guarantee for no
   benefit.
5. Confirm a clean, zero-warning build under the project's own
   warnings-as-errors configuration.

All five were satisfied on the first attempt — the total check count
was 7016 both before and after, byte-for-byte.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
