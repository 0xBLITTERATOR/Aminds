# R0321 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0321 introduces no new primitives. It applies R0311's own four
wrapper functions and the uniform conversion pattern to 42 more call
sites, across MOVE to/from CCR/SR's own entire memory-form family and
ADDX's/SUBX's own `-(Ay),-(Ax)` forms, CMPM's own `(Ay)+,(Ax)+`
forms, and UNLK's own single Memory pop.

## MOVE SR's own existing privilege gate, ordering confirmed

`handle_move_sr_ai` (and its ten siblings for the other addressing
modes) call `enforce_supervisor_or_raise_privilege_violation(cpu,
memory, &status)` as their own FIRST statement, before computing the
source address or reading anything. This means: in User mode, an odd-
address `MOVE (An),SR` raises Privilege Violation (vector 8), never
reaching the alignment check at all; in Supervisor mode, the
privilege gate passes and the alignment check (now wired) correctly
fires. A dedicated test explicitly sets `cpu.sr = AM_CPU_SR_
SUPERVISOR` before exercising the odd-address case, to confirm the
alignment trap - not a coincidental pass-through - is what actually
happens.

## Two-sided Memory access: ADDX/SUBX's `-(Ay),-(Ax)` and CMPM's
## `(Ay)+,(Ax)+`

Unlike every prior slice's own single-side Memory access (one
source OR one destination), these Memory-form pairs touch Memory on
BOTH sides: `ADDX.W -(Ay),-(Ax)` predecrements both `Ay` and `Ax`,
then reads at the (now-decremented) source address, reads at the
(now-decremented) destination address, computes the sum, and writes
back to the destination address. Each of the (up to three) Memory
calls is independently wrapped - an odd address on the SOURCE side
traps before the destination is ever touched; an odd address on the
DESTINATION side (with an even source) traps after the source read
succeeds but before any write. Two dedicated tests confirm both
sides independently.

## CMPM's own postincrement, confirmed not committed on trap

Matching R0320's own established pattern for MOVE's postincrement,
CMPM's own `(Ay)+`/`(Ax)+` increments happen strictly after each
side's own successful read - a dedicated test confirms `A0` is NOT
incremented when the source read traps.

## MOVEM's own helpers: a genuinely different shape, deliberately
## deferred

`movem_w_er_transfer` and its five siblings have the signature
`(am_cpu_t *cpu, am_memory_t *memory, uint16_t register_list,
uint32_t ea, uint32_t *out_final_ea)` - not `(am_cpu_t *cpu,
am_memory_t *memory, uint16_t opcode)`. The scripted conversion's own
function-boundary regex only matches the latter shape, so these six
functions are correctly left untouched by the script (not silently
skipped by a bug - genuinely out of the script's own intended scope).
More importantly, even a hand-written conversion cannot simply reuse
the in-handler `if (trapped) return AM_OK;` idiom: the trap occurs
INSIDE the helper's own per-register loop, but the CALLING handler
(e.g. `handle_movem_w_er_ai`) has its own `cpu->pc += 4u;` statement
that runs AFTER the helper returns. If the helper returned `AM_OK`
on a trap (mimicking the in-handler idiom), the caller would advance
`cpu->pc` again, overwriting the trap's own already-redirected vector
address - a genuine correctness bug, not a cosmetic one. Fixing this
correctly requires threading an `out_trapped` parameter through the
helper AND checking it in all 28 calling handlers, a small but real
design step deferred to its own dedicated Release.
