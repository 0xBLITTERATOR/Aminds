# Validation Strategy — R0174

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 36 new test
functions (67 new checks, 1887 total in the suite: 18 for
`AND.B (d8,PC,Xn),Dn`, 18 for `AND.W (d8,PC,Xn),Dn`), covering per
handler:

- basic AND computation, destination upper-bits preservation
- full isolation, including confirming every A register is completely
  untouched — there is no base register at all
- N/Z boundaries, V/C unconditionally cleared (re-confirmed with
  poisoned starting flags), X confirmed never touched in both starting
  states
- system byte unaffected
- TWO distinct failure-point tests per handler: the extension-word
  read failing, and the effective-address read failing after the
  extension word already succeeded
- misdecode regression against R0173's own `.L` PC-relative-indexed
  row, each other's own new sibling row within this Release, R0146's
  own byte/word plain-indirect row, `AND.B/W Dn,Dn` (R0019), and
  MULU.W's own opmode-011 shape
- determinism and N-times-repeated reproducibility, with `pc` advancing
  by exactly `4*N`

Every new test's own target address was deliberately chosen well clear
of the opcode/extension-word region (`0x10`-`0x13`), proactively
applying R0173's own just-caught overlap lesson rather than
discovering it a second time: handler-level tests use a fixed `0x20`
displacement (target `0x32`), and the repeated-execution tests use a
computed per-iteration displacement against a fixed target (`0x220`),
reusing the exact fix R0173 needed at Gate 4.

Zero test-authoring bugs — all 36 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
