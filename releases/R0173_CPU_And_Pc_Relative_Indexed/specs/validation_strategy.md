# Validation Strategy — R0173

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 24 new test
functions (43 new checks, 1820 total in the suite), covering:

- correct `AM_OK` return and `pc += 4` advancement;
- the basic AND computation via the three-term-sum effective address;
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
- non-collision against AND.L (An),Dn (R0144), AND.L (d16,An),Dn
  (R0156), AND.L (d8,An,Xn),Dn (R0160), AND.L (xxx).W,Dn (R0164),
  AND.L (xxx).L,Dn (R0168), AND.L (d16,PC),Dn (R0172), AND.L Dn,Dn
  (R0016), and MULU.W's own opmode-011 shape — an eight-sibling
  non-collision proof;
- determinism and N-times-repeated reproducibility, with `pc` advancing
  by exactly `4*N`.

One test-authoring bug found and fixed during Gate 4:
`test_and_l_pcix_dn_targets_correct_registers_only` initially wrote its
own 32-bit destination value at the same address the extension word
itself occupies, silently corrupting the extension word before it was
read. Fixed by giving the extension word a nonzero displacement and
moving the destination write to the resulting effective address,
clear of the extension-word region — full detail in the Release
Document's own Section 9.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
