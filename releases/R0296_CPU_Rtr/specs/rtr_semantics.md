# R0296 — RTR Semantics

## Encoding

`RTR`: fixed single-word opcode `0x4E77`, MASK `0xFFFF`. No operand
fields at all.

Reserved single-word-opcode sub-range this codebase's own doc
comments track: RESET=`0x4E70`, NOP=`0x4E71`, STOP=`0x4E72`,
RTE=`0x4E73`, `0x4E74` architecturally unassigned on real MC68000
(RTD, which would occupy it, is 68010+ only), RTS=`0x4E75`,
TRAPV=`0x4E76`, RTR=`0x4E77`.

## Semantics

1. Read the current stack pointer (`am_cpu_get_a7`, the current-mode
   alias — NOT `ssp` directly).
2. Pop a 16-bit word from that address. Only its own low byte is
   meaningful (the CCR: X/N/Z/V/C); the high byte is discarded.
3. Pop a 32-bit longword from `address + 2`. This becomes the new
   `pc`.
4. Merge the popped CCR byte into the LOW byte of `sr`, leaving the
   HIGH byte (Trace/Supervisor/IPL — the "system byte") completely
   untouched.
5. Advance the current stack pointer by 6 (`am_cpu_set_a7`).

## Comparison with RTE

| | RTE (R0279) | RTR (R0296) |
|---|---|---|
| Stack accessed | `ssp` directly | current-mode alias (`usp` or `ssp`, whichever is active) |
| Privilege check | Yes (vector 8 on failure) | No — unprivileged |
| `sr` update | Full word replacement | Low byte (CCR) only; system byte untouched |
| Frame shape | word (sr) + longword (pc) | word (ccr, low byte only) + longword (pc) — identical byte layout |

## CCR

RTR does not compute any flags itself — it RESTORES them from the
stack. The popped word's own reserved bits (7-5) are written verbatim
into `sr`'s own low byte along with the five meaningful bits, matching
real hardware (which does not mask them specially on the way in,
since real CCR pushes already keep them at 0).

## PC Advancement

`pc` is entirely REPLACED by the popped longword — there is no
"advance by N" step the way ordinary instructions have.

## Register-Access Pattern Verification

This codebase has now catalogued three genuinely different register-
access patterns for superficially similar "pop a return frame"
operations:

1. **RTE** — direct `ssp` field access (always the supervisor stack,
   regardless of current mode, since RTE is only reachable from
   supervisor mode after its own privilege check passes)
2. **RTS / RTR** — the `am_cpu_get_a7`/`set_a7` current-mode alias
   (whichever stack is currently active)
3. **MOVE USP** — direct `usp` field access (bypasses the current-mode
   alias entirely, the specific reason MOVE USP requires Supervisor
   mode)

`test_rtr_uses_current_mode_a7_not_ssp_directly` confirms RTR belongs
to category 2, not category 1, by deliberately poisoning `ssp` and
showing RTR still succeeds using only `usp`.
