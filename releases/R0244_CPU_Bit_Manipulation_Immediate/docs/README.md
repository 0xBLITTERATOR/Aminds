# R0244 — Release-Specific Documentation

R0244 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Each handler body reuses
`set_z_flag_from_tested_bit` (introduced at R0243) unchanged, and each
mnemonic's own one-line modification rule is identical to its R0243
counterpart, differing only in where the bit number comes from
(extension word instead of a register) — instruction semantics
(documented in `specs/bit_manipulation_immediate_semantics.md`), not a
dispatch-mechanism or module-boundary change.

## Why this "second wave" was batched across all four mnemonics again

Per Francesco's CPU Architecture Release Optimization Protocol, a
"second wave" extending an already-proven family with a structurally
uniform change (here: swap the bit-number source from a register to an
extension word) qualifies for the same batching R0243's own first wave
used. All four mnemonics' own immediate-form handlers differ from
their register-form counterparts in exactly the same two lines (the
extension-word read, and reading the bit number from `ext_word &
0x00FF` instead of `cpu->d[reg_bitnum]`) — reusing R0243's own
established pattern uniformly, not four independent designs.

## Why the extension-word-read-failure test matters here specifically

R0243's own register form is the first (and, until this Release, only)
instruction shape in this project's own history with a GUARANTEED
successful decode — no fallible operation exists at all. This
Release's own immediate form breaks that guarantee by introducing a
real Memory read. A dedicated test per mnemonic proves this new
failure path leaves `cpu` completely unchanged, the same discipline
every fallible-operation-introducing Release in this project applies,
rather than assuming the existing "return status on failure" pattern
was correctly copied without verification.

See `specs/bit_manipulation_immediate_semantics.md` for the full
instruction-semantics treatment.
