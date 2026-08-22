# ADR-0011: Data-Access Alignment — A CPU-Level Wrapper Layer, Not a Memory-Level Check

**Status:** Accepted
**Release:** R0311_CPU_Address_Error_Data_Access_Move_Ai
**Date:** 2026-08-22

## Context

ADR-0010 (R0310) introduced Address Error (vector 3) with the real
Group-0 exception frame, wired to exactly one trigger — instruction-
fetch alignment — and explicitly deferred the "materially larger"
question its own Future Implications section named: how should
word/long DATA-access alignment (the reads and writes individual
instruction handlers perform against computed effective addresses) be
checked, given that `am_memory_read16`/`read32`/`write16`/`write32`
have no CPU-state access today and so cannot themselves raise a CPU
exception?

Two structural facts narrow the design space considerably:

1. **Alignment is a CPU bus property, not a RAM property.** On real
   hardware, the RAM chips do not care about odd addresses — the
   68000's own bus interface unit raises the fault before any bus
   cycle happens. Architecturally, the check belongs on the CPU side
   of the ADR-0005 boundary, not inside the Memory subsystem.
2. **Extension-word and vector-table reads can never fault.** Every
   extension-word read in this codebase happens at `cpu->pc + even
   offset`, and `pc` itself is now guaranteed even at handler entry
   by R0310's own instruction-fetch check. Vector-table reads happen
   at `vector * 4`. Neither path can produce an odd address, so
   neither needs (or should pay for) a check — ONLY accesses at a
   COMPUTED effective address (an An-derived, displacement-derived,
   indexed, absolute, or immediate-supplied address) can be odd.

## Alternatives Considered

- **Add the alignment check inside `am_memory_read16`/`read32`/
  `write16`/`write32`, returning a new `AM_ERROR_ADDRESS_MISALIGNED`
  status that the dispatch loop translates into the trap.** Rejected:
  (a) it puts a CPU-architecture concept inside the Memory subsystem,
  crossing the ADR-0005 boundary in the wrong direction; (b) the
  status code alone cannot carry the faulting address, access
  direction, or function code the Group-0 frame needs — recovering
  them would require side-band mutable state on `am_memory_t`,
  violating State Ownership (Manifest Sec 15.6); (c) it would apply
  the check indiscriminately to ALL word/long accesses at once
  (stack pushes, vector reads, extension words), a big-bang global
  behavior change — the exact opposite of the conservative slicing
  discipline this project's own protocol mandates.
- **Roll the check out to every handler's own Memory-access call
  sites in one Release.** Rejected for R0311's own scope, for the
  same reason ADR-0010 rejected it for R0310's: the genuinely new
  part is the MECHANISM (how a mid-handler access failure becomes an
  Address Error trap without corrupting handler state), not the
  breadth of call sites. Prove the mechanism on one representative
  family first.
- **Introduce four file-local CPU-level wrapper helpers in
  `am_cpu.c` — `data_read16`, `data_read32`, `data_write16`,
  `data_write32` — each checking `address & 1` BEFORE delegating to
  the corresponding `am_memory_*` call, and raising the Address Error
  trap itself (via `am_cpu_raise_address_error`, reused verbatim)
  when the address is odd. Signal "the trap consumed this
  instruction" back to the calling handler via an explicit
  `out_trapped` flag, so the handler can return `AM_OK` immediately
  without executing its own remaining body. Convert exactly ONE
  representative handler family in this same Release: MOVE's own
  plain Address Register Indirect word/long forms (`MOVE.W/L (An),Dn`
  and `MOVE.W/L Dn,(An)`) — the codebase's own OLDEST memory-
  addressing family (R0025-R0028), covering read+write and both
  checkable sizes in four small handlers.** Chosen.

## Decision

R0311 introduces four file-local (`static`) wrappers in `am_cpu.c`:

```c
static am_status_t data_read16 (am_cpu_t*, am_memory_t*, uint32_t address,
                                 uint16_t *out_value, int *out_trapped);
static am_status_t data_read32 (am_cpu_t*, am_memory_t*, uint32_t address,
                                 uint32_t *out_value, int *out_trapped);
static am_status_t data_write16(am_cpu_t*, am_memory_t*, uint32_t address,
                                 uint16_t value, int *out_trapped);
static am_status_t data_write32(am_cpu_t*, am_memory_t*, uint32_t address,
                                 uint32_t value, int *out_trapped);
```

Each wrapper: if `address` is odd, calls `am_cpu_raise_address_error`
with `fault_address = address`, `is_write` per the wrapper's own
direction, `is_instruction = 0`, and `function_code` derived from the
current Supervisor bit (`5` = supervisor DATA space, `1` = user DATA
space — the data-space codes, distinct from R0310's own program-space
`6`/`2`); sets `*out_trapped = 1`; and returns the trap's own status
(`AM_OK` when the trap itself succeeds). If `address` is even,
delegates to the corresponding `am_memory_*` call unchanged with
`*out_trapped = 0`.

The converted handler pattern is uniform and three lines long:

```c
status = data_read16(cpu, memory, address, &value, &trapped);
if (status != AM_OK) return status;
if (trapped) return AM_OK; /* the Address Error trap consumed this instruction */
```

The pushed `pc` in the resulting frame is the faulting instruction's
OWN address (handlers never advance `pc` before their accesses
succeed — the codebase's own long-established discipline makes this
deterministic). Real hardware pushes a less deterministic "in the
vicinity" value (Musashi pushes its own mid-instruction `REG_PC`);
this codebase's own choice is the more debuggable one and is
disclosed, not hidden. Auto-modify side effects (postincrement/
predecrement `An` updates) are NOT committed when the trap fires,
matching the same commit-only-on-success discipline every handler
already follows for ordinary access failures.

Exactly four handlers are converted by R0311: `handle_move_w_ai_dn`,
`handle_move_l_ai_dn`, `handle_move_w_dn_ai`, `handle_move_l_dn_ai`.
Byte-sized forms are untouched (no alignment constraint exists on
real hardware). Every OTHER word/long data access in the codebase
remains unchecked — a disclosed, tracked rollout campaign for future
Releases, mechanical now that the mechanism is proven.

## Rationale

The wrapper layer keeps the ADR-0005 boundary intact (Memory stays a
pure storage abstraction; the CPU's own bus semantics live CPU-side),
carries all four Group-0 frame inputs naturally (the wrapper knows
the address, direction, and CPU mode at the moment of the check), and
converts incrementally — each handler's own conversion is a local,
mechanical, three-line change, so the rollout can be batched
aggressively in follow-up Releases per the Optimization Protocol
without any further architectural decisions.

## Consequences

- Four handlers now fault correctly on odd data addresses; roughly
  1160 others do not yet — a known, named, in-progress rollout, not
  an inconsistency to be discovered by surprise. `CPU_MILESTONE_
  STATE.md` tracks the campaign explicitly.
- `am_memory_*`'s own contracts are completely unchanged — zero diff
  on `am_memory.h`/`.c`, verified.
- The `out_trapped` flag convention is file-local; nothing outside
  `am_cpu.c` sees it.
- A converted handler's own "cpu completely untouched on failure"
  guarantee now has one refinement: on an odd address, `cpu` IS
  modified — by the trap itself (sr/ssp/pc, plus the frame in
  Memory), exactly as real hardware would. The pre-trap instruction
  state (registers, auto-modify side effects) remains untouched.

## Future Implications

Revisit this ADR when:
- **The rollout campaign batches the remaining handlers.** The
  conversion is mechanical (the same three-line pattern per call
  site); batches should follow the Optimization Protocol's own
  batching guidance. Stack-operation alignment (BSR/JSR/PEA pushes,
  RTS/RTR/RTE pops, exception-frame pushes themselves at an odd
  `ssp`) is a related but distinct question — real hardware faults
  there too, but a fault DURING exception-frame pushing is the real
  68000's own double-fault/halt case, needing its own careful
  treatment — deliberately not folded into the data-access campaign.
- **A persistent instruction-register field is ever added to
  `am_cpu_t`** (ADR-0010's own IR-placeholder note): converted
  data-access trap sites genuinely ARE mid-instruction, so a real IR
  value could be pushed at that point, unlike R0310's own fetch-
  failure case.
