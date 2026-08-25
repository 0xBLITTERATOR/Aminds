# R0380 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Nothing changed

`git status --porcelain` on `src/` and `include/`: **empty**.
`verify`: 25,446 PASS, zero FAIL. MCL68: `ALL_DONE` at 1,611,724.

## V-2 — The divergence, characterised exactly

1,022 SSW defined-bit divergences remain after R0379. They take two
values — supervisor data 5 against program 6 (535), and user data 1
against program 2 (487) — with the R/W and I/N bits agreeing in every
case.

Decoded by opcode: **522 `(d8,PC,Xn)` and 500 `(d16,PC)`, and nothing
else at all.**

## V-3 — The manual, searched exhaustively

The function-code encoding appears twice, identically, in Table 3-3 and
Table 6-1. Which space a PC-relative operand fetch asserts appears
nowhere: in the whole document only two sentences relate program to data
space, and both concern exception vectors.

## V-4 — What this validates

That the divergence is real, uniform, confined to two addressing modes,
and **not decidable from the Authorized source available**.

It validates nothing about the CPU, which is unchanged.
