# R0018 — Release-Specific Documentation

R0018 introduces **no new ADR** — the 13th consecutive Release
reaching this determination (after R0006 through R0017), reasoned
fresh against Manifest §7.5's actual bar rather than assumed from
precedent.

The dispatch mechanism (ADR-0007) is untouched: two more rows,
mechanically the same "N+1th/N+2th row" pattern every Release since
R0005 has followed. Combining two already-proven idioms — the
two-sided partial-width read/write shape (MOVE.B/W, R0009) and EOR.L's
own reversed register roles (R0017) — inside two new handler functions
(`handle_eor_b_dn_dn`, `handle_eor_w_dn_dn`) is a per-instruction
data-flow detail, not a boundary change. Neither ADR-0005 (CPU↔Memory
direct call: EOR.B/W Dn,Dn touches no memory), ADR-0006 (execution
stays a CPU-local primitive), nor state ownership (Manifest Sec 15.6:
both the `Dn` source and the `<ea>` destination stay inside
`am_cpu_t`) are affected.

## Making good on R0016's and R0017's own prediction, precisely

R0016's `docs/README.md` first flagged that "the eventual EOR
Release" would need to update `test_cpu_cmp.c`'s regression test at
opcode `0xB100`, using an imprecise "CMPM's territory" framing. R0017
re-examined that claim and corrected the framing: `0xB100` is opmode
`100` (byte) - EOR.B's own future territory, not EOR.L's (opmode
`110`, R0017's actual scope) - and confirmed via `git diff` that
R0017 itself correctly left `test_cpu_cmp.c` untouched, deferring the
fix to whichever Release implements EOR.B specifically.

This Release is that Release. The correction is made precisely:
`test_cpu_cmp.c`'s `OPCODE_CMP_OPMODE_100_SHAPE` constant's comment is
rewritten to name EOR.B Dn,Dn as the opcode's real occupant, and
`test_cmp_does_not_misdecode_opmode_100_shaped_opcode`'s assertion is
changed from `AM_ERROR_OPCODE_NOT_IMPLEMENTED` to EOR.B's real
self-XOR-to-zero effect. Test name and constant name are both kept -
they remain accurate descriptions of what is being tested (an
opmode-100-shaped opcode, from CMP's own dispatch perspective).

## Why this is a *cross-mnemonic* correction, not just another
"own regression opcode now real" instance

R0013 (ADD.B/W), R0014 (SUB.B/W), and R0015 (CMP.B/W) each corrected a
test **within their own mnemonic's own file** - a byte/word Release
making its own prior `.L`-only Release's "not yet implemented"
misdecode-regression opcode real. This Release's correction is
different in kind: `test_cpu_cmp.c` belongs to CMP, and CMP itself
gains nothing new here - EOR.B becoming real is what invalidates
CMP's own prior assumption about opcode `0xB100`, purely because CMP
and EOR happen to share the top nibble `0xB` in the 68000's encoding
space. This is named explicitly as its own distinct category in this
Release Document (Section 2) and in `specs/logical_eor_semantics_bw.md`,
not folded silently into "the usual own-file extension."

See `specs/logical_eor_semantics_bw.md` for the full instruction-
semantics treatment, including the encoding, the CMPM.B/W non-hazard
facts, and the reversed-roles-plus-partial-width combination this
Release introduces for the first time.
