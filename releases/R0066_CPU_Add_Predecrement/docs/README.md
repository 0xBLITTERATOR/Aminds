# R0066 — Release-Specific Documentation

R0066 introduces **no new ADR** — the 62nd consecutive Release
reaching this determination (after R0006 through R0065), reasoned
fresh against Manifest §7.5's actual bar.

## Why a genuinely new addressing mode still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32`, already existing since R0004.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

`read_address_register`/`write_address_register` (R0025/R0029) are
reused completely unchanged at a genuinely new addressing mode
(predecrement) — a data-flow-level reuse of already-proven helpers,
not a new subsystem relationship.

## Correction made during this Release's own Gate 0

An earlier, unverified assumption in `CPU_MILESTONE_STATE.md` claimed
predecrement decrements the address register even on a failed read.
Direct inspection of MOVE's own `handle_move_l_pd_dn` before writing
any R0066 code corrected this: the address register is untouched on
failure, the same invariant postincrement already follows. See the
corrective `chore:` commit preceding this Release's own feature commit.

## MILESTONE THIS RELEASE ESTABLISHES

R0066 opens ADD's own THIRD addressing-mode mechanism, Predecrement,
at `.L` size, read direction only — mirroring MOVE's own R0033
establishment pattern.

See `specs/add_pd_dn_semantics.md` for the full instruction-semantics
treatment.
