# Technical Specification — OR.B/W (An),Dn Semantics
Release: R0179_CPU_Or_Address_Register_Indirect_Byte_Word

## Objective
Derive Address Register Indirect's own byte/word wave, READ direction,
mirroring AND's own R0146 establishment pattern for this same
mechanism.

## Encoding

```
OR.B (An),Dn: 1000 DDD 000 010 SSS
OR.W (An),Dn: 1000 DDD 001 010 SSS
```

## MATCH derivation

From OR.L (An),Dn's own R0177 `MATCH = 0x8090`, byte is opmode `000`
(`MATCH = 0x8010`, step `-0x80`) and word is opmode `001` (`MATCH =
0x8050`, step `-0x40`) — cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_AI_DN_MATCH = 0xC010` /
`AM_CPU_OPCODE_AND_W_AI_DN_MATCH = 0xC050`, the identical
opmode-substitution step at the AND mnemonic boundary.

## Genuine narrow reads: reused directly from R0177's own finding,
narrowed

`am_memory_read8`/`am_memory_read16` directly at the address held in
the source address register (`read_address_register`, reused
unchanged) — not a wider read masked down.

## CCR

OR.B/W Dn,Dn's own R0019 formula reused unchanged (N/Z data-dependent
at the narrow width, V/C unconditionally cleared, X untouched).

## A7 aliasing

NOT APPLICABLE for auto-modify (there is none at this mechanism), but
APPLICABLE at the source role itself — re-confirmed at each size (byte
tests usp/user-mode, word tests ssp/supervisor-mode, splitting
coverage rather than duplicating both cases at both sizes, matching
AND's own R0146 convention).

## PC advancement

`pc += 2` at both sizes (no extension word).

## One fallible Memory operation per size

Reused from R0177's own `.L`-size finding.

## Release granularity

Bundled into ONE Release for the READ direction, matching AND's own
R0146/ADD's own R0061/SUB's own R0089 bundling choice — the
write-direction byte/word wave is a separate later Release.

## No adjacency hazard

Confirmed against `OR.L (An),Dn` (R0177, opmode `010`), `OR.B/W Dn,Dn`
(R0019, mode `000`), each other's own new sibling row within this
Release, and DIVU.W's own opmode-011 shape.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read8`/`read16` primitives, reused unchanged from
R0177's own Address Register Indirect finding, narrowed exactly as
R0019's own two-sided partial-width idiom. ADR-0007 is unaffected —
two more rows, decoded exactly like every other row.

## MILESTONE THIS RELEASE ESTABLISHES

Address Register Indirect's own byte/word wave is now 100% complete,
READ direction.

## What remains deferred

`OR.B/W Dn,(An)` (byte/word write wave); every other OR addressing-
mode mechanism; EOR's own `<ea>` support; every other non-MOVE/non-
ADD/non-SUB/non-CMP/non-AND instruction family's own addressing-mode
support; JMP, JSR.
