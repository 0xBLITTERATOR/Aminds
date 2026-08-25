# R0383 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Nothing changed

`git status --porcelain` on `src/` and `include/`: **empty**.
`verify`: 25,446 PASS, zero FAIL. MCL68: `ALL_DONE` at 1,611,724.

## V-2 — The model already implements §6.3.10

A direct two-step trace: `JMP $00001001` succeeds and leaves an odd pc;
the next step's instruction fetch raises the Address Error, vectors to
`$2000`, and stacks a fourteen-byte frame with SSW `$001E` — read,
instruction, supervisor program — and fault address `$00001001`.

Every field is correct. The exception simply falls in the next step.

## V-3 — The scope, corrected by R0378

8,026 cases across eight families, not RTR alone: BSR 1,271, RTS 1,237,
JMP 1,228, RTR 1,215, JSR 1,159, Bcc 670, DBcc 632, RTE 614.

## V-4 — What this validates

That the odd-target divergence is a **prefetch** question and nothing
else, and therefore S-1's boundary — which the campaign forbids a
release from crossing on its own.
