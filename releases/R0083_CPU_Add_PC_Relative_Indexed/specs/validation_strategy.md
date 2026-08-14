# Technical Specification — Validation Strategy
Release: R0083_CPU_Add_PC_Relative_Indexed

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 19 new tests, 33
new checks, 1934 total checks in this suite), covering:

- basic sum, address-register-as-index, sign-extension of a
  word-sized index (only the index register's own low 16 bits are
  used and sign-extended when the W/L bit is clear)
- full isolation, including confirming every A register is completely
  untouched — there is no base register at all
- N/Z boundaries, one representative V/C overflow quadrant, X mirrors C
- system byte unaffected
- A7-as-index confirmed in both user and supervisor mode
- TWO distinct failure-point tests: the extension-word read failing,
  and the effective-address read failing after the extension word
  already succeeded
- ADD's own first NINE-sibling misdecode regression against R0059's
  own plain-indirect row, R0072's own Indexed row, R0081's own
  PC-relative Displacement row, `ADD.L Dn,Dn` (R0010), and ADDA.L's
  own opmode-111 shape
- determinism

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TWENTY-FIFTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5860
across all twenty suites (1934 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0083 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0083 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched.

## The property requiring hand-verification beyond automated testing

That combining R0072's own index-decode machinery with R0081's own
program-counter-as-base machinery produces the correct three-term-sum
effective address was confirmed by direct inspection of the resulting
handler body, reusing MOVE's own R0055 finding (itself independently
re-verified there against a second Musashi function) rather than
re-derived from scratch here.

## One test-authoring bug this time

`test_add_l_pcix_dn_sign_extends_word_sized_index` initially chose a
target address (`0x0E`) close enough to the opcode word's own
placement (`0x10`) that the 4-byte target write overlapped and
corrupted the opcode word itself. Fixed by moving the target address
to `0x2A`, safely clear of the opcode/extension-word region. Full
detail in the Release Document's own Section 9 and `../docs/README.md`.
