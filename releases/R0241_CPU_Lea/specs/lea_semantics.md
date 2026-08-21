# Technical Specification — LEA Semantics
Release: R0241_CPU_Lea

## Objective
Derive `LEA <ea>,An`'s encoding and effects precisely enough to
implement and test all seven of its own valid addressing submodes
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

```
LEA <ea>,An: 0100 aaa 111 mmm rrr
```

`aaa` (bits 11-9) is the destination address register (wildcarded for
AI/DI/IX, fixed per-submode for AW/AL/PCDI/PCIX exactly as ADDQ's/
SUBQ's own Absolute Short/Long forms established at R0240). The fixed
`111` at bits 8-6 is LEA's own opmode field — unique among the
`0100`-prefixed instruction class (none of which are implemented in
this project yet, so no cross-mnemonic exclusion check was necessary
this Release). `mmm rrr` is the source `<ea>`.

Cross-checked against two well-known real-hardware opcode values:
`LEA (A0),A0 = 0x41D0` (mode `010`, register `000`) and
`LEA (xxx).W,A0 = 0x41F8` (mode `111`, register `000`) — both match
this derivation exactly, confirming the bit-position understanding
before any code was written.

```
LEA (An),An       (AI):   MASK 0xF1F8, MATCH 0x41D0
LEA (d16,An),An   (DI):   MASK 0xF1F8, MATCH 0x41E8
LEA (d8,An,Xn),An (IX):   MASK 0xF1F8, MATCH 0x41F0
LEA (xxx).W,An    (AW):   MASK 0xF1FF, MATCH 0x41F8
LEA (xxx).L,An    (AL):   MASK 0xF1FF, MATCH 0x41F9
LEA (d16,PC),An   (PCDI): MASK 0xF1FF, MATCH 0x41FA
LEA (d8,PC,Xn),An (PCIX): MASK 0xF1FF, MATCH 0x41FB
```

AW/AL/PCDI/PCIX use `MASK = 0xF1FF` (register field fixed, not
wildcarded), matching the shape ADDQ's/SUBQ's own R0240 established
for the same structural reason — no register operand exists for these
four submodes; the low 3 bits distinguish the submode itself.

## LEA computes an address, never touches Memory for the destination, never touches the CCR

Re-confirmed via direct reasoning from the MC68000 Programmer's
Reference Manual and cross-checked against the general shape every
prior `<ea>`-reading mechanism in this codebase already established:
LEA reads ONLY its own extension word(s) (never the address it
computes), writes ONLY the destination address register (never
Memory), and affects NO condition code bits at all — not even N/Z.
This was proven directly by a dedicated test that poisons the entire
SR (`0xFFFF`) before execution and confirms it is bit-for-bit
unchanged afterward — the first such test in this project's own
history, since every prior mechanism computed at least N/Z.

## Per-submode address computation — each reused unchanged, not re-derived from scratch

- **AI**: `address = read_address_register(cpu, reg_src)` — no
  extension word, `pc += 2`. Re-confirmed as the FIRST instruction in
  this project's own history where a successful decode is GUARANTEED
  never to fail (no fallible Memory operation exists at all).
- **DI**: `base = read_address_register(...); address = base +
  sign_extend(ext_word)`, `pc += 4` — reused unchanged from R0236's
  own Displacement formula.
- **IX**: brief extension word decode (index register-file select,
  register select, size select, 8-bit displacement), `address = base +
  index_value + disp8`, `pc += 4` — reused unchanged from R0238's own
  Indexed formula.
- **AW**: `address = sign_extend(ext_word)`, `pc += 4` — reused
  unchanged from R0240's own Absolute Short formula.
- **AL**: `address = ext_word32` (no sign-extension), `pc += 6` —
  reused unchanged from R0240's own Absolute Long formula.
- **PCDI**: `base = cpu->pc + 2` (the address of the extension word
  itself, NOT the opcode address); `address = base +
  sign_extend(ext_word)`, `pc += 4` — re-derived by direct inspection
  of `handle_move_l_pcdi_dn`'s own R0053 source, not assumed.
- **PCIX**: same brief extension word decode as IX, but `base = cpu->pc
  + 2` instead of an address register — re-derived by direct
  inspection of `handle_move_l_pcix_dn`'s own R0055 source.

## The destination register: always written via `write_address_register`

Correct usp/ssp aliasing in either privilege mode when An = A7 is the
DESTINATION, proven by a dedicated test. When a source register (AI's
own base, IX's own index) is A7, it is read via
`read_address_register`/direct `cpu->d[]`/`cpu->a[]` access exactly as
every prior mechanism does, and never written back — LEA never
auto-modifies a source register.

## Non-collision between every submode's own sibling

Confirmed by dedicated regressions per submode pair adjacent in the
mode-field ordering (AI vs DI, DI vs IX, AW vs AL vs IX, PCDI vs AL) —
each sibling's own real opcode still decodes through its own handler
when the current submode's handler is also present in the table.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for LEA's own seven new opcode
values and the `0100`-prefixed opcode space generally before writing
any code. Found zero existing constants or handlers in this range.

## What remains deferred

`PEA` (a related but structurally distinct instruction — writes to the
stack via Predecrement-to-SP, not a register); every other
`0100`-prefixed instruction (NEGX, CLR, NEG, NOT, TST, JSR, JMP,
MOVEM, LINK, UNLK, TRAP, RTS, RTE, CHK); Dn/An-direct, Postincrement,
Predecrement, and Immediate as a LEA source (permanently invalid).
