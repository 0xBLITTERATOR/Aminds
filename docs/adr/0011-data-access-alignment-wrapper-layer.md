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

> *[R0565, ADR-0011 Amendment A1, RATIFIED 2026-11-22: the pushed PC of a DATA-access Address Error is **re-decided: X + 2 + E**, the bytes of the extension words consumed before the faulting access (CC-47; UM 6.3.9.1's 2-10 bytes). The instruction-fetch case keeps the odd fetch address (R-AE-FETCHPC). The rest of this paragraph stands.]*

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

## Amendment A1 (R0565) — a data-access Address Error stacks, as its program counter, the address of the first instruction word not yet consumed (bug E, *Shinobi*; convention CC-47)

**Status: IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, by his choice, as received, *"a: congela e unisci (Recommended)"* (without a further boot; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0565_games_corrections.patch`, tag `frozen-reference-r0565`; the shipped image `kernel8-r0565-shipped.img`; `releases/R0565_Games_Corrections/docs/gate5_freeze.txt`); no text of A1 changes at the freeze. **RATIFIED 2026-11-22** by his advance words, as received, *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*, within his Q1-Q11, and by his answers of 2026-11-22 to the five points outside them, as received (`releases/R0565_Games_Corrections/docs/gate0/risposte.md`). The ratified text is `releases/R0565_Games_Corrections/docs/gate1/adr_0011_a1.md` at commit `242f8c21` (the Gate 2 rework of attempts 1 and 2; the first ratified text is `eb8c6adf`), reproduced below with its headings demoted one level and nothing else changed. Appended at R0565's Gate 3 (2026-11-22, Opus 5.5). **Paths:** in this text `docs/...` and `specs/...` are under `releases/R0565_Games_Corrections/` unless they name `docs/adr/`.

**Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (also reworked for Gate 2 attempt 2, C-5: `docs/gate2/blind_review_2.md`, `docs/gate2/response_2.md`).** Question E-1 was decided by his answer, as received: *"a: solo questa istruzione (Recommended)"* (`docs/gate0/risposte.md`, 2026-11-22). This is the Gate 2 rework of attempt 1 (`docs/gate2/blind_review_1.md`, findings 1, 5, 6, N1; `docs/gate2/response_1.md`), which changes no rule; the first ratified text is `eb8c6adf`. Model: Opus 5.5.

- **His answer, as received (2026-11-22, `docs/gate0/risposte.md`):** Q6 within the bundled answer *"a: tutte raccomandate (Recommended)"*. As asked (`docs/gate0/domande.md`, Q6): *"a) L'indirizzo della prima parola dell'istruzione non ancora letta (regola di WinUAE; per TST.L $0001.W a X: X+4)."*
- **Letter, checked.** `docs/adr/0011-data-access-alignment-wrapper-layer.md` has no amendment on any branch, so this is **A1**. **CC-47** follows CC-46.

### A1.1 - Why

*Shinobi*'s first protection raises a deliberate Address Error (`TST.L $0001.W`) and RTEs through the frame (Gate 0 `t1_titles.md` section 2a). The model stacks the instruction's own address: *"The pushed `pc` in the resulting frame is the faulting instruction's OWN address ... this codebase's own choice is the more debuggable one and is disclosed, not hidden"* (`docs/adr/0011-data-access-alignment-wrapper-layer.md:105-110`). The RTE therefore re-executes the faulting TST, and the game loops for ever.

The campaign set the stacked PC aside as *"out of scope on documentary grounds - the manual calls the stacked PC 'unpredictable'"* (`CORRECTNESS_CAMPAIGN_STATE.md:460-462`). That rested on the manual's general sentence alone. The specific sentence (A1.3) bounds it, and +0 is outside the bound.

### A1.2 - The decision

1. **The rule.** For an Address Error raised by a **data** access (the eight `data_*` wrappers, `reference/src/machine/am_cpu.c:2269-2440`, and their callers: an odd word or long operand, stack or vector-relative access of an instruction), the stacked program counter is
   **PC = X + 2 + E**,
   where X is the address of the instruction's first word and E is the number of bytes of extension words **consumed before the faulting access**.
2. **Consumption order (CC-47).** The instruction's extension words are consumed in instruction-stream order. Each operand specifier's extension words (an immediate operand's, a MOVEM register mask, a displacement, an absolute address, a brief index word) are consumed **immediately before that operand's first access**.

   The rule therefore reduces to two cases:
   - **every instruction except MOVE:** PC = X + L, where L is the instruction's length in bytes. Every extension word precedes the one memory operand's access, or the stack access of JSR, BSR, PEA and LINK.
   - **MOVE/MOVEA:** a **source read** fault gives PC = X + 2 + (the source operand's extension bytes). A **destination write** fault gives PC = X + L.

   Examples:
   - `TST.L $0001.W` at X gives **X+4** (*Shinobi*);
   - `MOVE.L $1001.L,(d16,A1)` source fault gives X+6;
   - `MOVE.L D0,$1001.L` gives X+6;
   - `RTS` with an odd SP gives X+2;
   - `MOVEM.L (d16,A0),D0-D7` with an odd base gives X+6.

   The result is always within 2-10 bytes. The minimum is 2. The maximum, 10, is the length of the longest MC68000 instructions (e.g. `MOVE.L abs.L,abs.L`, `MOVE.L #imm,abs.L`), which matches the UM's upper bound.
3. **The instruction-fetch case: today's value kept unchanged, outside R0565's scope.** With an odd PC (the check at the top of `am_cpu_execute_instruction`, ADR-0010), the stacked PC stays the odd fetch address, as today. His Q6 covered data accesses only. **This is a disclosed divergence from the UM, not a convention inside it** (Gate 2 finding 1). UM 6.3.9.1 says: *"If the bus error occurred during the fetch of the next instruction, the saved program counter has a value in the vicinity of the current instruction, even if the current instruction is a branch, a jump, or a return instruction"*. The UM thus places the PC near the branching instruction. The model stacks the odd target, which for a far JMP, JSR, RTS or RTE is not in the vicinity of that instruction. A1 does not change it. It is rowed as **R-AE-FETCHPC** (A1.9).
4. **IR stays the disclosed placeholder $0000** (ADR-0010). The frame's other fields (the special status word, the access address, SR) are unchanged, and the CPU corpus holds them at 47,389/47,389 (`CORRECTNESS_CAMPAIGN_STATE.md:460-463`).
5. **The new state, and why it is this.** `am_cpu_t` gains one field, **`cur_opcode`** (`uint16_t`): the opcode word of the instruction being executed. `am_cpu_execute_instruction` stores it immediately before dispatch (`entry->handler(...)`, Ref and new `am_cpu.c:56012`), and nothing else writes it. At the fault, `am_cpu_raise_address_error` computes E from `cur_opcode` and `is_write` with a new static decoder (the spec's section E: `ae_consumed_bytes`). It reads no memory and adds no bus cycle.

   This rests on an invariant the code already holds: **when a wrapper raises the fault, `cpu->pc` still equals X**. Handlers never advance `pc` before their accesses succeed (ADR-0011 `:105-107`). Gate 1 checked it structurally: of 633 functions that reach a fault-raising access in each tree, none assigns `cpu->pc` before it (one false positive, `resolve_scc`, whose `pc += 2` is in a branch that returns first). The check is `specs/tools/ae_pc_scan.py.txt`, with its output `specs/tools/ae_pc_scan_output.txt`. Gate 3 makes it a test.

   Gate 0 proposed a counter of words consumed, advanced at every extension-word read. That is about 900 read sites, on the hot path. A1 replaces it with one 16-bit store per instruction and a decoder on the cold fault path (A1.6).
6. **The untouched-on-failure contract.** `cur_opcode` is written ahead of the dispatch, the second such write after `reset_line` (Ref `:55912`). The deviation is stated with the same argument: the field is a transient description of the instruction now executing, not architectural state a failed instruction must not have moved.

### A1.3 - Sources and weighing

**[established] Primary (MC68000 User's Manual, `MC68000UM.pdf`, sha256 89b690b1...; locators checked by `docs/gate1/citation_check.md`):**
- UM **6.2.5** Exception Processing Sequence (printed p.6-11, PDF 96): *"The stacked program counter value usually points to the next unexecuted instruction. However, for bus error and address error, the value stacked for the program counter is unpredictable and may be incremented from the address of the instruction that caused the error."* Gate 0 cited this as "6.2.4"; it is 6.2.5 (citation check E1).
- UM **6.3.9.1** (printed p.6-16, PDF 101): *"The value saved for the program counter is advanced 2–10 bytes beyond the address of the first word of the instruction that made the reference causing the bus error. If the bus error occurred during the fetch of the next instruction, the saved program counter has a value in the vicinity of the current instruction, even if the current instruction is a branch, a jump, or a return instruction."*
- UM **6.3.10** (printed p.6-19, PDF 104): *"The exception processing sequence is the same as that for a bus error, including the information to be stacked, except that the vector number refers to the address error vector."*
- UM Table 8-14 (printed p.8-11): *"Address Error 50(4/7)"* (the entry cost; X-C2 unchanged). PRM Figure B-2 (printed p.B-3): the frame layout.

**Weighing within the primary (B-ii).** 6.2.5's "unpredictable" is the general sentence. 6.3.9.1 is the specific one and bounds it: 2-10 bytes, never 0. So +0 is a primary-source error, and correcting it is a Reference correction (§2.3.1). Which value in 2-10 is not stated; that is the convention, CC-47 (his Q6 a).

**[hypothesis grade] Cross-check** (`docs/gate0/evidence/emulator_reading.txt`; the WinUAE source as Gate 0 downloaded it, `/home/francesco/aminds-build/r0565-scratch/emusrc/winuae_gencpu.cpp`):
- **WinUAE 975a167c**: the base rule is the words fetched before the fault (`gencpu.cpp:5430`, `:3352`, `:3592-3595`, `:3721-3729`, `:3267-3270`; frame `newcpu_common.cpp:1657-1666`). That is A1's rule, and for `TST.L $0001.W` it gives X+4. **WinUAE then adjusts it in two places Gate 0's question did not show** (read by Gate 1 at `gencpu.cpp:3256-3264`):
  - **MOVE writes:** `pcextra = -2` when the source is a memory mode other than immediate and the destination is (xxx).L; `0` for destination modes from (d16,An) on; `+2` otherwise;
  - **`exception_pc_offset_extra_000`** for SUBX, SBCD, ADDX, ABCD, CMPM and MOVE from SR (`:5676`, `:5750`, `:5892`, `:5966`, `:6314`, `:6752`).

  These encode the 68000's prefetch, a queue this model does not represent (ADR-0035, the level-2 residual). WinUAE generates them only for its prefetch and cycle-exact 68000 cores (`:3178`).
- **Moira (vAmiga) 7ae95310**: the PC at the faulting read, plus a per-addressing-mode table (`MoiraExec_cpp.h:25-30`): -2 for (d16,An), (d8,An,Xn) and the PC-relative modes, +2 for byte/word -(An). Recorded as dissent (his Q6 chose a, not b).
- On *Shinobi*'s case all three give X+4.

### A1.4 - Question E-1, decided by his answer (a): *"a: solo questa istruzione (Recommended)"* (`docs/gate0/risposte.md`, 2026-11-22)

His Q6 a reads *"la prima parola dell'istruzione non ancora letta (regola di WinUAE)"*. Gate 0's question described WinUAE's rule as the words fetched, and did not show its prefetch adjustments. The two readings differ only for MOVE writes and for SUBX/SBCD/ADDX/ABCD/CMPM/MOVE from SR. They are equal for *Shinobi* and for every case the survey needs.
- **(a) [his choice]** The rule as his answer's words state it: this instruction's own words, in the order of CC-47, one rule and no table. WinUAE's prefetch adjustments are recorded as dissent, row **R-AE-PREFETCH**, with its trigger: the prefetch queue's level-2 work (ADR-0035), or an admitted source or measurement. Reason: the adjustments describe a prefetch the model does not have. Adopting them as a table would model a mechanism's effect without the mechanism, and they are hypothesis grade.
- **(b)** Also adopt WinUAE's two adjustments, as a second table in the decoder. Not chosen.

**The scope of the dissent, exactly** (Gate 2 N1). SBCD and ABCD are byte-only, so they never raise a data Address Error, and their WinUAE adjustment is unreachable on a 68000. R-AE-PREFETCH's real scope is MOVE writes, ADDX/SUBX/CMPM in .W/.L, and MOVE from SR.

### A1.5 - Convention

| id | convention | trigger |
|---|---|---|
| **CC-47** | A data-access Address Error stacks PC = X + 2 + the bytes of the extension words consumed before the faulting access. Extension words are consumed in instruction-stream order, each operand's immediately before its first access (so MOVE's source fault excludes the destination's words). The value is a convention inside the UM's "2-10 bytes" (6.3.9.1). The instruction-fetch case is not part of CC-47: it is today's value, kept, a divergence rowed as R-AE-FETCHPC. | an admitted source or an original-hardware measurement of the stacked PC; or the prefetch queue's level-2 work (ADR-0035), which would reopen MOVE writes' and ADDX/SUBX/CMPM/MOVE from SR's cases (R-AE-PREFETCH) |

### A1.6 - What changes, and the texts annotated

- **Code (both trees, `am_cpu.c`):**
  - `am_cpu_raise_address_error` (Ref and new `:1924`) pushes `cpu->pc + ae_consumed_bytes(...)` for `is_instruction == 0`, and `cpu->pc` unchanged for `is_instruction == 1` (the push at `:1957`);
  - `ae_consumed_bytes` is new, static, beside it (spec section E gives its exact case table);
  - `am_cpu_execute_instruction` stores `cur_opcode` before dispatch (`:56012`).
- **A direct bench call** of `am_cpu_raise_address_error` (the primitive's own tests) computes E from whatever `cur_opcode` holds. That is 0 after init and reset, and opcode $0000 is ORI.B #imm,D0, so E = 2 (its immediate word) and the stacked PC is X+4. **The spec pins this.** A bench that wants +0 cannot ask for it any more, and the existing tests that assert the old value are amended where they live (spec section E lists them).
- **Header (both trees):** `include/aminds/am_cpu.h`, `cur_opcode` appended after `reset_line` (`:19367`), with its contract; the primitive's comment is annotated.
- **ADR-0011 annotated in place:** `:105-110` ("the faulting instruction's OWN address ... disclosed"), as "re-decided by A1: X + 2 + E, CC-47".
- **ADR-0010 annotated in place:** the frame's PC field description (the IR placeholder stays).
- **Register annotated:** `CORRECTNESS_CAMPAIGN_STATE.md:460-462`: "the stacked PC is in scope since R0565 (UM 6.3.9.1's 2-10 bytes), ADR-0011 A1".
- **Size pins (new machine):** `sizeof(am_cpu_t)` grows, together with ADR-0087's `trace_pending`. The pins in `src/hal/rpi4/main.c:252-255` and `tests/machine/test_disk_drive.c:1411-1434` are re-measured at Gate 3 and annotated as R0563's were.
- **Barrier hash (new machine):** `cur_opcode` is hashed in group 2 (`src/machine/am_machine.c`, after `last_instruction_timing`).

### A1.7 - Acceptance

1. *Shinobi* passes its first protection (host, Oracle epsilon = 0).
2. Host tests (spec section E). There is one per addressing-mode family, read and write, each pinning the stacked PC:
   - abs.W, abs.L, (An), (An)+, -(An), (d16,An), (d8,An,Xn) as single-operand forms, and the PC-relative modes as the source of a two-operand form (e.g. `CMP.W (d16,PC),D0`). PRM p.4-193 says of TST: *"PC relative addressing modes do not apply to MC68000"* (Gate 2 finding 6);
   - the stack cases (JSR, BSR, PEA, LINK, RTS) in **user mode with an odd USP and an even SSP**. An odd SSP would put the frame itself at an odd address: the double fault, R-AE-DOUBLE (Gate 2 finding 6);
   - MOVE source-fault and destination-fault pairs over the eleven source modes, including the 10-byte case;
   - MOVEM, JSR, BSR, PEA, LINK, RTS, RTE, RTR, UNLK, CMPM, ADDX/SUBX -(An);
   - the instruction-fetch case (unchanged).
3. **The decoder's exhaustiveness** (spec section E, T-E-LEN, re-scoped by Gate 2 finding 5): for every opcode that the dispatch table decodes **and that can raise a data Address Error**, `ae_consumed_bytes(op, 1)` equals the handler's own `pc` advance on a successful, non-branching execution, and MOVE's source case equals 2 + the source extension. "Can raise one" means a word or long memory operand, or an implicit stack access. Register-only forms (including the line-E register shifts), byte-only forms and the immediate-to-CCR/SR forms are excluded: they can never reach the decoder. Flow-control opcodes are pinned against an explicit list.
4. **The dynamic premise test** (spec section E, T-E-PREMISE, Gate 2 finding 5, corrected by attempt 2 C-5). For every opcode of item 3, the instruction is executed with its **accessed** memory operand at an odd address (MOVE: an odd source and an odd destination; LEA, JMP and the `<ea>` of PEA and JSR are computed, not accessed, and get no such case; MOVEP's accesses are bytes, so it is excluded). **The stacked PC must equal X + `ae_consumed_bytes(op, is_write)`, with `is_write = ((SSW & $0010) == 0)`**, since the SSW's R/W bit is 1 for a read (`am_cpu.c:1949`). The SSW and the access address must equal the same case's frame on the base tree, field by field, all but the PC. That is, `cpu->pc` was still X at the fault. This is the dynamic counterpart of the regex scan (A1.2 item 5), which cannot prove completeness.
5. The CPU validation corpus (R0367's harness) is re-run: the special status word and the access address stay 47,389/47,389. **Informative only, if the corpus is fetched** (`tools/fetch_vectors.sh`; MAME-generated, hypothesis grade): the share of frames whose stacked PC agrees with A1, stated by instruction family.
6. The acceptance set: **0 F lines differ under E** (Gate 0 t3: no Address Error is raised in the set).

### A1.8 - Alternatives

- **The words-consumed counter** (Gate 0's draft): equal results, about 900 hot-path sites. Rejected (§6.5, and rule L).
- **Re-read the opcode at the fault** (no new field). Rejected: within the instruction a DMA channel may have rewritten the word, and then the decoder would describe an instruction that is not the one executed. Exactness costs one store.
- **Moira's per-mode table** (Q6 b): rejected by his Q6 a. Recorded as dissent.
- **Also stack the opcode as IR** (`cur_opcode` makes it available): not needed by any title, and outside his Q6. Rejected under §6.5 and rowed as **R-AE-IR** (trigger: a title that reads the frame's IR).

### A1.9 - Register

New rows at the freeze:
- CC-47;
- **R-AE-PREFETCH** (E-1 a): WinUAE's prefetch adjustments for MOVE writes and ADDX/SUBX/CMPM (.W/.L)/MOVE from SR are not followed (scope per N1). Trigger: the prefetch queue's level-2 work (ADR-0035), or an admitted source or measurement;
- **R-AE-FETCHPC** (Gate 2 finding 1): an instruction-fetch Address Error stacks the odd fetch address. UM 6.3.9.1 places it *"in the vicinity of the current instruction, even if the current instruction is a branch, a jump, or a return instruction"*, and the model keeps today's value, outside R0565 (his Q6 covered data accesses). Trigger: a title or test that RTEs through an instruction-fetch Address Error frame, or the prefetch queue's level-2 work (ADR-0035), which models the faulting fetch as the branching instruction's own;
- R-AE-IR;
- **R-AE-DOUBLE**, his Q8 a: *"if an address error occurs during the exception processing for a bus error, address error, or reset, the processor is halted"* (UM 6.3.10, p.6-19). The model re-enters the vector. It stays out of R0565: no title needs it, and only how a crash looks changes. Trigger: a title or test that depends on the halt.

R-DM-GAMES gains "E corrected".

### A1.10 - What his advance words ratify

His words, as received (2026-11-22, `docs/gate0/risposte.md`, "Advance ratification"): *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*. Within their bounds they ratify the following.

This text with CC-47. **Question E-1 is decided by his answer, as received: *\"a: solo questa istruzione (Recommended)\"*.** The instruction-fetch case is kept as today and disclosed (R-AE-FETCHPC). That keeps no new rule: finding 1's fix is a text and a row, and it is within Q6, which covered data accesses only.
