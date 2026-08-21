# Technical Specification — PEA Semantics
Release: R0242_CPU_Pea

## Objective
Derive `PEA <ea>`'s encoding and effects precisely enough to
implement and test all seven of its own valid addressing submodes
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

```
PEA <ea>: 0100 1000 01 mmm rrr
```

Unlike LEA's own `0100 aaa 111 mmm rrr` (where `aaa` selects an
arbitrary destination register), PEA has NO destination-register field
at all — the destination is always A7 — so ten bits (`0100100001`) are
fixed rather than LEA's own seven, and `mmm rrr` is the source `<ea>`.

Cross-checked against the well-known real-hardware opcode value
`PEA (A0) = 0x4850` (mode `010`, register `000`) — matches this
derivation exactly.

```
PEA (An)       (AI):   MASK 0xFFF8, MATCH 0x4850
PEA (d16,An)   (DI):   MASK 0xFFF8, MATCH 0x4868
PEA (d8,An,Xn) (IX):   MASK 0xFFF8, MATCH 0x4870
PEA (xxx).W    (AW):   MASK 0xFFFF, MATCH 0x4878
PEA (xxx).L    (AL):   MASK 0xFFFF, MATCH 0x4879
PEA (d16,PC)   (PCDI): MASK 0xFFFF, MATCH 0x487A
PEA (d8,PC,Xn) (PCIX): MASK 0xFFFF, MATCH 0x487B
```

AW/AL/PCDI/PCIX use `MASK = 0xFFFF` — a single exact opcode value per
submode, since there is no register field at all (neither a
destination, as LEA has, nor a source register in these four
submodes).

## Address computation: reused byte-for-byte from LEA's own R0241 handlers

Each submode's own formula is IDENTICAL to its `handle_lea_*`
counterpart:

- **AI**: `address = read_address_register(cpu, reg_src)` — no
  extension word.
- **DI**: `address = base + sign_extend(ext_word)`, base = the source
  address register.
- **IX**: brief extension word decode, `address = base + index_value +
  disp8`.
- **AW**: `address = sign_extend(ext_word)`.
- **AL**: `address = ext_word32` (no sign-extension).
- **PCDI**: `base = cpu->pc + 2` (the extension word's own address);
  `address = base + sign_extend(ext_word)`.
- **PCIX**: same brief extension word decode as IX, `base = cpu->pc +
  2`.

## The push itself: reused unchanged from BSR's own R0022 discipline

Confirmed by direct inspection of `handle_bsr`'s own R0022 source:
`am_cpu_get_a7(cpu, &old_a7)` reads the CURRENT stack pointer (usp or
ssp, resolved by privilege mode — NOT `read_address_register`, which
would require an explicit register-number argument PEA's own
destination doesn't have); `new_a7 = old_a7 - 4`; the computed address
is written via `am_memory_write32(memory, new_a7, address)`; only on
success is `am_cpu_set_a7(cpu, new_a7)` called to commit the
decrement. On ANY failure (the address computation's own extension-
word read, OR the push write itself), `cpu` is left completely
unmodified — A7 is NOT decremented.

## A genuinely new failure class: the push itself can fail

Every LEA submode can only fail at its own extension-word read (if
any) — LEA's own AI submode is even guaranteed to succeed, since it
has no fallible operation at all. PEA's own destination write (unlike
LEA's own register-only destination) is itself a fallible Memory
operation, introducing a failure mode that applies to EVERY PEA
submode, including AI (which has no extension-word read to fail, but
DOES have its own push write to fail). A dedicated test constructs an
out-of-range new stack address (`usp = 0x2`, decrementing by 4
underflows) and confirms the push fails with `cpu` completely
unchanged, `usp` NOT decremented.

## `PEA (A7)`: source and destination are the SAME register, read independently of the write

A dedicated test confirms `PEA (A7)` in supervisor mode correctly
reads ssp's own OLD value as the SOURCE (via `read_address_register`,
which does NOT know or care that this same register will also serve
as PEA's own implicit destination), pushes that old value, and THEN
independently decrements ssp by 4 as the DESTINATION stack pointer —
proving the two roles are computed and applied in the correct order
(source read happens before the destination's own decrement is even
computed), not accidentally coupled.

## CCR: untouched, matching LEA's own R0241 finding

A dedicated test poisons every CCR flag bit before execution and
confirms all are bit-for-bit unchanged afterward.

## Non-collision between every submode's own sibling

Confirmed by dedicated regressions per submode pair adjacent in the
mode-field ordering, mirroring LEA's own R0241 non-collision coverage.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for PEA's own seven new opcode
values before writing any code. Found zero existing constants or
handlers in this range.

## What remains deferred

Every other `0100`-prefixed instruction (NEGX, CLR, NEG, NOT, TST,
JSR, JMP, MOVEM, LINK, UNLK, TRAP, RTS, RTE, CHK).
