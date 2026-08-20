# Validation Strategy — R0207

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 25 new test
functions (43 new checks, 1887 total in the suite), covering:

- correct `AM_OK` return and `pc += 4` advancement;
- the basic OR computation via the three-term-sum effective address;
- address-register-as-index (the index type bit correctly selects An
  instead of Dn);
- sign-extension of a word-sized index (only the index register's own
  low 16 bits are used and sign-extended when the W/L bit is clear);
- full isolation confirming every A register is completely untouched —
  there is no base register at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7-as-index confirmed in both user mode (aliases usp) and supervisor
  mode (aliases ssp);
- the extension-word read failure (the FIRST fallible operation) and
  the effective-address read failure (the SECOND) — each leaving `cpu`
  completely unmodified, `pc` NOT advanced even when the first read
  already succeeded;
- non-collision against OR.L (An),Dn (R0177), OR.L (d16,An),Dn
  (R0189), OR.L (d8,An,Xn),Dn (R0193), OR.L (xxx).W,Dn (R0197),
  OR.L (xxx).L,Dn (R0201), OR.L (d16,PC),Dn (R0205), OR.L Dn,Dn
  (R0016), and DIVU.W's own opmode-011 shape — an eight-sibling
  non-collision proof;
- determinism and N-times-repeated reproducibility, with `pc` advancing
  by exactly `4*N`.

**Zero test-authoring bugs** — all 25 new tests passed on the first
full build/test run. `CPU_MILESTONE_STATE.md`'s own Gate 0 research
flagged AND's own R0173 test-authoring bug in advance (a destination
write silently corrupting the extension word at the same address when
the effective address is not deliberately offset clear of it); this
Release's own `test_or_l_pcix_dn_targets_correct_registers_only` was
written from the outset with a nonzero displacement placing the
destination write at the resulting effective address, clear of the
extension-word region, avoiding the bug entirely rather than
discovering and fixing it after a failing run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
