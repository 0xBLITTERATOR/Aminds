# R0054 — Release-Specific Documentation

R0054 introduces **no new ADR** — the 49th consecutive Release
reaching this determination (after R0006 through R0053), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release needs no new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`, both already existing
   since R0027.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows (byte, word), reusing R0053's own exact MASK shape (`0xF1FF`)
   with only the size field substituted.

## The milestone this Release completes

With R0054, PC-relative Displacement addressing (`(d16,PC)`) is FULLY
COMPLETE: all three MOVE sizes, permanently read-only. This is the
first mechanism in the project to reach "complete" status without ever
receiving a write-direction Release — a direct, expected consequence
of R0053's own confirmed structural finding (PC-relative addressing
cannot be a destination on real MC68000 hardware).

## The methodological point worth stating explicitly

This Release re-confirms, rather than assumes, that PC-relative
Displacement's own first byte-sized Release introduces no new
machinery — the same discipline applied at R0039/R0043/R0047/R0051,
now applied a fifth time. `am_memory_read8`/`read16` already exist,
and there is no A7 exception because the base is the program counter,
not any register at all — checked fresh, not inherited from R0047's/
R0051's own conclusions for different mechanisms.

## Test-authoring lesson applied proactively, not re-discovered

R0053's own Gate 4 caught a genuine test-authoring bug: a zero
displacement makes the effective-address read overlap the extension-
word read, since both start at `pc+2`. This Release applied that
lesson from the very first test written, rather than re-discovering
it via failing tests — all 42 new tests passed on the first full
build/test run.

See `specs/move_pcdi_dn_semantics_bw.md` for the full instruction-
semantics treatment.
