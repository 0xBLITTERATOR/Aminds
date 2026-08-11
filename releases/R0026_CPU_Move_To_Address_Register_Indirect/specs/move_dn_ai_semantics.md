# Technical Specification — MOVE.L Dn,(An) Semantics
Release: R0026_CPU_Move_To_Address_Register_Indirect

## Objective
Derive `MOVE.L Dn,(An)`'s encoding precisely as the mirror image of
R0025's own `MOVE.L (An),Dn`, confirm `read_address_register`'s reuse
on the destination side, and establish the write-path non-partial-
update discipline this Release's own Memory write requires, per
Manifest Sec 4.2.

## Encoding

MOVE's own general field layout, already documented precisely in
`am_cpu.h`'s own MOVE.L Dn,Dn comment (R0008) and reused unchanged by
R0025: `dest register` (bits 11-9), `dest mode` (bits 8-6), `source
mode` (bits 5-3), `source register` (bits 2-0), with the size nibble
(bits 15-12) idiosyncratic to MOVE (`01`=byte, `11`=word, `10`=long).

```
MOVE.L Dn,(An): 0010 AAA 010 000 SSS
```

This is the exact mirror of R0025's own `0010 DDD 000 010 AAA`: the
mode value `010` (Address Register Indirect) and the mode value `000`
(Data Register Direct) swap which SIDE of the instruction they occupy
— destination mode is now `010` (fixed at bits 8-6) instead of source
mode; source mode is now `000` (fixed at bits 5-3) instead of
destination mode. The register FIELD POSITIONS themselves (bits 11-9
for the field written into the dest-register slot, bits 2-0 for the
field written into the src-register slot) are unchanged — only their
ROLE changes: bits 11-9 now select the destination An (not Dn), bits
2-0 now select the source Dn (not An).

`AM_CPU_OPCODE_MOVE_L_DN_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH = 0x2080`. Verified: `MOVE.L
D0,(A1) = 0x2280` (`& 0xF1F8 == 0x2080`).

This mask was re-derived directly from the bit layout above, not
copied from R0025's own `MATCH = 0x2010` under the assumption that
"the same two fields are wildcarded, so the match must be similar" —
that assumption would be true of the MASK (both instructions wildcard
exactly the same two 3-bit register fields, bits 11-9 and bits 2-0)
but false of the MATCH (the two fixed mode nibbles occupy the same bit
positions but hold each other's own values, `000`+`010` vs `010`+
`000`). This is the same re-derive-don't-pattern-match discipline
R0023's own MASK-derivation bug made load-bearing for this project.

## No adjacency hazard

MOVE's own destination-mode-`001` (MOVEA) exclusion, established in
R0008, is unaffected here — this Release's own match fixes destination
mode at `010`, structurally distinct from MOVEA's own `001`, so the
same non-hazard argument applies without re-derivation.
`OPCODE_MOVEA_L_D0_A0` (R0008's own regression constant) is reused
directly to prove this, rather than a new constant being introduced
for the same fact.

The genuinely new adjacency fact this Release introduces is a
DIFFERENT one, the mirror of R0025's own: source mode `010` (Address
Register Indirect as SOURCE too — "MOVE.L (An),(An)", a distinct,
still-unimplemented memory-to-memory addressing combination) must not
be misdecoded as source mode `000` (this Release's own Data Register
Direct source). `OPCODE_MOVE_L_AI_AI_SHAPE` (`0x2090`) proves this via
a dedicated regression test.

## `read_address_register` is reused unchanged, on the destination side

R0025's own `read_address_register(cpu, reg)` — correctly resolving
`reg == 7` to `am_cpu_get_a7` (`usp` or `ssp` depending on the
Supervisor bit) rather than an out-of-bounds `cpu->a[7]` index — is
called here with the DESTINATION register field (bits 11-9) instead
of the source field R0025 used. The helper itself required zero
changes: it was already written generally enough (it takes a plain
register index, with no assumption about which opcode field the
caller extracted it from) for exactly this reuse, confirming R0025's
own design intent. `test_move_l_dn_ai_uses_usp_for_a7_in_user_mode`
and `..._uses_ssp_for_a7_in_supervisor_mode` both verify this directly
on the destination side, mirroring R0025's own source-side tests.

## MOVE's own first handler-initiated Memory write

Every prior MOVE handler (R0008, R0009, R0025) either read from or
wrote to registers only, or (R0025) read FROM Memory into a register.
`handle_move_l_dn_ai` is `MOVE`'s own first handler that WRITES to
Memory (`am_memory_write32`) — the project's second handler-initiated
Memory write overall, after R0022's `BSR`. The same local `const`-
discard idiom `BSR` established is reused unchanged: the shared
`am_cpu_opcode_handler_t` typedef keeps `const am_memory_t *memory`
for every handler (preserving the "read-only" guarantee in the type
system for the many handlers that never write), and this ONE handler
locally casts it away (`(am_memory_t *)memory`) rather than weakening
the shared signature for everyone.

## Non-partial-update discipline, reapplied to the write side

All values (`reg_dst_an`, `reg_src`, `value`, `address`) are computed
into locals BEFORE the write is attempted. `am_memory_write32` is
called; only on `AM_OK` are `cpu`'s own flags and `pc` updated. On
failure, the function returns immediately, `cpu` completely untouched
— the same discipline R0022's own `BSR` and R0025's own read path both
already established, reapplied here to a write.

This Release's own write-failure test
(`test_move_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_
unchanged`) goes one property further than R0025's own read-failure
test: it `memcmp`s the ENTIRE `am_memory_t`, not just `cpu`, because
this is the project's first test where the fallible operation ITSELF
could have partially mutated the object being checked (a failed
`am_memory_write32` call, if it were not already bounds-checked before
writing any byte, could leave a partial four-byte write behind in
`memory->data`). `am_memory_write32`'s own source
(`src/machine/am_memory.c`) was read directly to confirm the bounds
check (`address + 4u < address || address + 4u > AM_MEMORY_INTERIM_
SIZE`) happens before any byte is written — not merely assumed from
the fact that the test passes.

## The address register is never modified

Identical fact to R0025's own read side: plain Address Register
Indirect addressing has no side effect on the register it uses to
compute the address, whether that register is read from (R0025) or
merely used as a destination pointer while the register itself is
never touched (R0026). `test_move_l_dn_ai_leaves_address_register_
unchanged` proves this directly for the write side.

## CCR effects

Identical shape to MOVE.L Dn,Dn (R0008) and MOVE.L (An),Dn (R0025):
`N`/`Z` data-dependent from the moved value, `V`/`C` unconditionally
cleared, `X` unaffected. The value's own destination changed (Memory
instead of a register); the flag-setting rule itself did not.

## What remains deferred

MOVE.B/W Dn,(An) (this mnemonic's own byte/word second wave, on the
write side); MOVE.L (An),(An) (memory-to-memory); MOVE.L Dn,An
(Address Register Direct as destination); postincrement, predecrement,
displacement, indexed, absolute, and PC-relative addressing modes;
JMP, JSR; odd-address checking.
