# Technical Specification — ADDQ/SUBQ #<data>,(d8,An,Xn) Semantics
Release: R0238_CPU_Addq_Subq_Indexed

## Objective
Derive ADDQ.L #<data>,(d8,An,Xn) and SUBQ.L #<data>,(d8,An,Xn)'s
encoding and CCR effects precisely enough to implement and test them
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

Mode `110` (Address Register Indirect with Index) instead of `101`
(Displacement):

```
ADDQ.L #<data>,(d8,An,Xn): 0101 ddd 010 110 AAA, + brief extension word
SUBQ.L #<data>,(d8,An,Xn): 0101 ddd 110 110 AAA, + brief extension word
```

`AM_CPU_OPCODE_ADDQ_L_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_L_IX_MATCH = 0x50B0`.
`AM_CPU_OPCODE_SUBQ_L_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_L_IX_MATCH = 0x51B0`.

Each is R0236's own DI MATCH `+0x0008` (mode `110` instead of `101`),
the same `mode_value * 8` step EOR's own R0219 established at this
identical mechanism — confirmed via direct inspection:
`AM_CPU_OPCODE_EOR_L_DN_IX_MATCH - AM_CPU_OPCODE_EOR_L_DN_DI_MATCH ==
0x0008`.

## Indexed's own brief extension word — genuinely MORE complex than Displacement's own

Confirmed via direct inspection of `handle_eor_l_dn_ix`'s own R0219
source: unlike Displacement's own extension word (a single 16-bit
signed displacement field), Indexed's own "brief extension word" packs
THREE distinct fields:

- bit 15: selects the index register's own register FILE — `0` = data
  register (Dn), `1` = address register (An);
- bits 14-12: select WHICH register (0-7) within that file;
- bit 11: selects the index register's own contributed WIDTH — `0` =
  the register's low 16 bits, sign-extended to 32 bits before use, `1`
  = the register's full 32-bit value used as-is;
- bits 7-0: an 8-bit SIGNED displacement (NOT Displacement's own
  16-bit field).

The effective address is a THREE-term sum: `An + index_value + disp8`,
computed via an `int64_t` intermediate
(`(int64_t)base + (int64_t)index_value + (int64_t)disp8`) to avoid
signed-overflow UB, extending Displacement's own two-term approach by
one term.

## STILL THREE fallible Memory operations — re-confirmed, not assumed to grow

Despite Indexed's own more complex extension-word decoding and
three-term address arithmetic, the fallible-Memory-operation count
stays at THREE (extension-word read, destination read, destination
write) — identical to Displacement's own R0236 finding. The additional
complexity (index register lookup, sign-extension, three-way addition)
is pure register/immediate arithmetic, never a Memory access itself,
so it cannot introduce a new fallible operation.

## `pc += 4` — unchanged from Displacement

One 16-bit extension word regardless of its own greater internal
field complexity — matching R0236's own finding exactly.

## CCR — reuses R0230's own full-32-bit formula

Identical to `handle_addq_l_ai`'s/`handle_subq_l_ai`'s own R0230
formula, matching every prior mechanism.

## NO A7 byte-width exception — no auto-modify of either register

Indexed has no auto-modify at all, for EITHER the base register or the
index register: both are used purely by value via
`read_address_register`/direct `cpu->d[]` access, with no write-back.
A7 may appear in EITHER role (base or index) and is exercised in both
privilege modes for each — four combinations total, each proven to
leave usp/ssp completely untouched.

## Non-collision with the Displacement shape

Confirmed by a dedicated regression: an ADDQ.L/SUBQ.L
`#<data>,(d16,An)`-shaped opcode (R0236's own real encoding, mode
`101`) still decodes through its OWN Displacement handler, not
misrouted through this Release's new Indexed handlers.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values before writing any code. Found
zero existing misdecode-regression tests using these shapes.

## Address-collision risk, pre-planned rather than discovered

Continuing R0235's/R0236's/R0237's own proactive discipline, every
test address in this Release was pre-planned into strictly separated
ranges (opcode+extension-word: `0x1A0-0x260`, data: `0x2E0+`) BEFORE
any test was written.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism (a natural "second wave",
mirroring EOR's own R0219→R0220 precedent); every other addressing-
mode mechanism (Absolute Short, Absolute Long); PC-relative and
Immediate forms; odd-`pc` Address Error checking.
