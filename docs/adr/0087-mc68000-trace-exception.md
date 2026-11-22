# ADR-0087 - The MC68000 trace exception: T sampled at an instruction's start, taken as its own machine step after the instruction, before the boundary poll (bug F, *Last Ninja 3*; convention CC-48)

> **Implemented and FROZEN 2026-11-22 with R0565**, by his choice, as received, *"a: congela e unisci (Recommended)"*; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0565_games_corrections.patch` (tag `frozen-reference-r0565`); the shipped image `kernel8-r0565-shipped.img` (`releases/R0565_Games_Corrections/docs/gate5_freeze.txt`). **Ratified 2026-11-22** by his advance words, as received, *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*, within his Q1-Q11, and by his answers of 2026-11-22 to the five points outside them, as received (`releases/R0565_Games_Corrections/docs/gate0/risposte.md`). The ratified text is `releases/R0565_Games_Corrections/docs/gate1/adr_0087.md` at commit `242f8c21`, copied here at R0565's Gate 3 (2026-11-22, Opus 5.5) with nothing changed but this note. **Paths:** `docs/...` and `specs/...` are under `releases/R0565_Games_Corrections/` unless they name `docs/adr/`.

- **Status:** **IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, by his choice, as received, *"a: congela e unisci (Recommended)"* (`releases/R0565_Games_Corrections/docs/gate5_freeze.txt`); no text of this ADR changes at the freeze. **RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (also reworked for Gate 2 attempt 2, C-2, C-7: `docs/gate2/blind_review_2.md`, `docs/gate2/response_2.md`).** D8 (CC-48 (1)) was decided by his answer, as received, within *"a: tutte raccomandate (Recommended)"* (`docs/gate0/risposte.md`, 2026-11-22). This is the Gate 2 rework of attempt 1 (`docs/gate2/blind_review_1.md`, conditions 7, 8, 9; `docs/gate2/response_1.md`), which changes no rule; the first ratified text is `eb8c6adf`. At Gate 3 it is copied to `docs/adr/0087-mc68000-trace-exception.md` (the number is free: `docs/adr/` ends at 0086, and no branch carries 0087).
- **Release:** R0565 *The games*, a Reference-correcting release (Manifest §28.5, §31.4; ADR-0023 A1, base plus patch).
- **Model in force:** Opus 5.5, a rule-14 deviation from the Sonnet default, recorded in the Release Document. This is a new CPU mechanism, so by his Q10 a the blind Gate 2 and Gate 3 run on Opus.
- **His answer, as received (2026-11-22, `docs/gate0/risposte.md`):** the bundled *"a: tutte raccomandate (Recommended)"* covers Q8 a, Q10 a and Q11 a. Q8 a keeps the double fault out (it is rowed by ADR-0011 A1). Q10 a puts the blind Gate 2 and Gate 3 on Opus. F itself was not a question: its sources state the whole rule set (Context). Its inclusion is his release decision, *"ok vorrei che facessi un'unica release che corregge tutti i giochi."* (R-DM-GAMES).
- **Evidence:** Gate 0 `docs/gate0/t2_sources.md` section F; `docs/gate0/evidence/emulator_reading.txt` Q7; `docs/gate1/citation_check.md` F1-F13.
- **Amends and annotates:** ADR-0015 Decision 10 (a new machine-step clause, in place); ADR-0014 Decision 2 (the Table 8-14 mapping gains vector 9); ADR-0009 (the primitive gains a caller). It sits beside ADR-0023 A2/A3 (CC-41's sample point) and says how it composes with it (D5).

## Context

1. **What the model does.** SR's T bit (bit 15) is stored and never acted on. MOVE to SR, ORI to SR and RTE load it, and every exception entry clears it (`am_cpu.c:1912`, `:1981`). `timing_exception_entry_cell`'s comment says *"9 (Trace): no code generates it yet"* (`am_cpu.c:1731`, both trees), and `am_cpu_t`'s STOP comment says *"NOT modelled here, disclosed: the TRACE exception's own path out of the stopped state (trace is not modelled at all)"* (`include/aminds/am_cpu.h`, the `stopped` block).
2. **Why it matters now.** *Last Ninja 3*'s protection (after disk 2) decrypts itself with a trace-vector decoder: each traced instruction's handler rewrites the next one (Gate 0 `t1_titles.md` section 3b). Without the exception it executes encrypted words and dies.
3. **[established] What the primary sources state** (MC68000 UM, `MC68000UM.pdf`; locators checked, `citation_check.md`):
   - UM 6.3.8 Tracing (printed pp.6-15/6-16, PDF 100-101): *"If the T bit is set (on) at the beginning of the execution of an instruction, a trace exception is generated after the instruction is completed. If the instruction is not executed because an interrupt is taken or because the instruction is illegal or privileged, the trace exception does not occur. The trace exception also does not occur if the instruction is aborted by a reset, bus error, or address error exception. If the instruction is executed and an interrupt is pending on completion, the trace exception is processed before the interrupt exception. During the execution of the instruction, if an exception is forced by that instruction, the exception processing for the instruction exception occurs before that of the trace exception."* And: *"After the execution of the instruction is complete and before the start of the next instruction, exception processing for a trace begins. A copy is made of the status register. The transition to supervisor mode is made, and the T bit of the status register is turned off, disabling further tracing. The vector number is generated to reference the trace exception vector, and the current program counter and the copy of the status register are saved on the supervisor stack. ... The saved value of the program counter is the address of the next instruction."*
   - UM 6.2.3 Multiple Exceptions (printed p.6-8, PDF 93): *"if simultaneous trap, trace, and interrupt exceptions are pending, the exception processing for the trap occurs first, followed immediately by exception processing for the trace and then for the interrupt. When the processor resumes normal instruction execution, it is in the interrupt handler, which returns to the trace handler, which returns to the trap execution handler."* And: *"Within group 1, trace has priority over external interrupts."*
   - UM Table 6-3 (printed p.6-9): group 1 is Trace, Interrupt, Illegal and Privilege, *"Exception Processing Begins before the Next Instruction"*. UM Table 6-2 (printed p.6-7, PDF 92): *"9 9 36 024 SD Trace"*. UM 2.1.3 Figure 2-4 (printed p.2-3, PDF 17): the 68000's SR, bit 15 T, "TRACE MODE".
   - UM 6.2.5 (printed p.6-11): *"Group 1 and 2 exceptions use a short format exception stack frame"*; and the T bit *"is cleared, which allows the exception handler to execute unhindered by tracing"*.
   - UM Table 8-14 (printed p.8-11, PDF 127): *"Trace 34(4/3)"*. The counts *"include the times for all stacking, the vector fetch, and the fetch of the first instruction of the handler routine."*
   - **STOP: the UM is silent.** The only carrier is the family text, PRM STOP (printed p.6-85, PDF 539): *"A trace, interrupt, or reset exception causes the processor to resume instruction execution. A trace exception occurs if instruction tracing is enabled (T0 = 1, T1 = 0) when the STOP instruction begins execution."* It is written for the family's T1/T0. For the 68000 the one T bit is UM Figure 2-4's bit 15 [inferred mapping].
4. **[hypothesis grade]** WinUAE 975a167c (`newcpu.cpp` do_specialties `:4723-4747`, MakeFromSR_x `:2502-2514`, exception_check_trace `:2535-2549`; `gencpu.cpp:6944-6954` traced STOP) and Moira 7ae95310 (`Moira.cpp:327-344`, `MoiraExceptions_cpp.h:445-458`) agree with every sentence above. They fill the gaps the same way:
   - an SR write that sets T is not itself traced, and one that clears T is;
   - TRAP, TRAPV, CHK and divide by zero keep the trace pending;
   - illegal, privilege, line A/F, address error and bus error drop it;
   - a traced STOP is ended by the trace.

## Decision

- **D1 - sampled at the start.**
  - `am_cpu_t` gains **`trace_pending`** (`uint8_t`, appended after ADR-0011 A1's `cur_opcode`). `am_cpu_execute_instruction` sets it to SR.T's value at its top, beside `reset_line = 0` (Ref and new `am_cpu.c:55912`), before the odd-PC check and before dispatch.
  - The deviation from untouched-on-failure is the `reset_line` argument: a transient report about the instruction now executing.
  - **On any non-`AM_OK` return** of `am_cpu_execute_instruction` the field is cleared again before returning (Gate 2 condition 7). A failed execution is retried as the same work (ADR-0015 D6), and the retry samples T at its own top. A flag left set would make the next step take a trace instead of retrying.
  - `am_cpu_init` and `am_cpu_reset` clear it; the external reset is the reset exception, which drops a trace (UM 6.3.8).
- **D2 - what drops it.** The trace is dropped when the instruction is illegal or privileged, or aborted by an address error (UM 6.3.8). In the code, the CPU module clears `trace_pending` in:
  - `am_cpu_raise_address_error` (every caller: the data wrappers and the odd-PC fetch check);
  - `am_cpu_raise_exception` for **vector 4** (illegal; also the row-less fallback, `:56008`), **vector 8** (privilege), and **vectors 10 and 11** (line A, line F) [inferred: UM 6.3.6, printed p.6-14, treats them as "Illegal and Unimplemented Instructions"; WinUAE and Moira agree].
  - Bus error and the reset exception are not raised by any instruction here.
- **D3 - an instruction's own exception keeps it.** TRAP #n (vectors 32-47), TRAPV (7), CHK (6) and divide by zero (5) leave `trace_pending` as sampled. The trace is therefore taken after that exception's entry, stacking **the handler's first address** and the post-entry SR (S = 1, T = 0) [inferred from UM 6.2.3's "returns to the trace handler, which returns to the trap execution handler", and from 6.3.8's order].
- **D4 - taken as its own machine step, before the boundary poll.** The step function gains a clause **ahead of the boundary poll** (before ADR-0015 D10's clause (ii)). Its place, exactly (Gate 2 condition 8):
  - in the Reference, `am_machine_step` (`reference/src/machine/am_machine.c:219`);
  - in the new machine, the static `machine_step` (`src/machine/am_machine.c:408`), not the public wrapper at `:336`;
  - in both, **immediately after clause (1)'s `bus.cpu_word_cycles = 0`** (Ref `:251`, new `:440`), so the trace step never charges the previous step's word cycles to its own boundary.

  The step's comment that names the obligation, *"whoever adds a second boundary-pending source (trace, or an external reset) must implement Table 6-3's ordering at this point"* (Ref `:274-280`, new `:463-469`), is annotated as discharged for trace by this clause.

  > if `cpu.trace_pending`, the step is the trace entry: `am_cpu_take_trace(&cpu, &memory)`, then `am_bus_instruction_boundary` charging the published cell, then the step-end stamp `bus.cpu_req_end = timing.cck` (R0563, D-A2.2), and return. A failure follows clause (ii)'s contract: settle, return the status.

  `am_cpu_take_trace`, the new CPU primitive (the CPU module stays the only writer of CPU state, §15.6), does this, **in this order** (Gate 2 condition 7, aligned with spec section F item 6):
  1. it calls `am_cpu_raise_exception(cpu, memory, 9)`, which pushes the short frame (the PC of the next instruction, the SR copy), sets S, clears T, loads vector 9, and publishes Table 8-14's **Trace 34(4/3), kind EXACT**, through `timing_exception_entry_cell` (vector 9 added, ADR-0014 D2's mapping extended by one row);
  2. **only if that succeeded**, it clears `trace_pending` and `stopped` (D6);
  3. on failure it changes neither (untouched on failure), so the next step retries the trace entry.

  **The order this gives:**
  1. the traced instruction (its own exception included, D3);
  2. the trace entry;
  3. at the next step's poll, a pending interrupt, whose frame lands above the trace frame.

  The interrupt handler runs first and returns to the trace handler (UM 6.3.8, 6.2.3).
- **D5 - composition with CC-41** (ADR-0023 A2/A3, R0563). The trace step performs bus cycles (the vector read and the pushes) through the timed path. So the next poll's sample point, the request CCK of the CPU's last bus cycle (`bus.cpu_req_cck`), is the trace entry's last bus cycle. The step-end stamp is written exactly as clause (ii) writes it. A register write's 3-CCK window is unaffected: the trace step writes no custom register. No new rule; stated so that it is tested.
- **D6 - STOP.**
  - A STOP that began with T = 1 executes (loads SR from its immediate, sets `stopped`) and leaves `trace_pending` set.
  - The next step takes the trace, which clears `stopped`, and stacks the address after STOP and the SR STOP loaded (PRM STOP, the family text; Context 3).
  - A STOP that began with T = 0 is not traced, even if its immediate sets T. The instruction after the wake is traced.
- **D7 - SR writes and RTE** follow from D1. An instruction that sets T is not traced, and one that clears T is. RTE is traced iff T was set when it began [inferred, a consequence of 6.3.8's "set (on) at the beginning"; WinUAE `MakeFromSR_x` states the same].
- **D8 - an instruction that leaves an odd PC is not traced** (CC-48). Decided by his answer, as received, within *"a: tutte raccomandate (Recommended)"*. In the model the odd-PC Address Error is raised at the next execution's top (ADR-0010). The UM's "aborted by ... address error" (6.3.8) is read as covering the faulting fetch of the next instruction, which on the 68000 belongs to the instruction that changed the PC [inferred]. So at the end of a successful execution, an odd `cpu->pc` clears `trace_pending`, and the Address Error follows as today. Without D8 a traced JMP to an odd address would enter the trace handler first.

## Convention

| id | convention | trigger |
|---|---|---|
| **CC-48** | (1) An instruction that completes with an odd PC is not traced; the Address Error of the next fetch is raised as today (D8). (2) The trace entry is its own machine step, placed before the boundary poll; its cost is Table 8-14's 34(4/3) charged by the step's boundary, as every exception entry's is. | an admitted source or hardware evidence of a traced JMP/RTS to an odd address; a bus-level trace of trace-exception timing |

## Amends / annotates (at ratification; the code is Gate 3's)

| text | change |
|---|---|
| ADR-0015 D10 (`docs/adr/0015-timed-bus-path.md:403-430`) | annotated in place: "a pending trace is taken as the step's first clause, before the poll (ADR-0087 D4)"; `stopped` gains a third writer, `am_cpu_take_trace` |
| ADR-0014 D2 (`docs/adr/0014-cpu-instruction-timing-exposure.md:146`) | the mapping gains vector 9, Trace 34(4/3) EXACT |
| `am_cpu.c:1731` comment "9 (Trace): no code generates it yet" (both trees) | rewritten in the patch with an annotation naming ADR-0087 |
| `include/aminds/am_cpu.h` `stopped` block ("trace is not modelled at all"; "M68000 User's Manual Sec 6, STOP: the processor resumes when a trace ...", whose carrier is the PRM, not the UM: citation_check (f)) | annotated |
| ADR-0009 | annotated: `am_cpu_raise_exception` gains the trace primitive as a caller |

## Alternatives considered

- **Take the trace inside `am_cpu_execute_instruction`** (Gate 0's scratch). Rejected. The step would publish the instruction's cell and the trace entry's, but the boundary charges one cell per step, so the trace's 34 clocks would be lost or would overwrite the instruction's. The scratch also dropped the trace after every exception (TRAP included), against D3.
- **Take the trace after the poll.** Rejected: the UM processes trace before interrupt.
- **A machine-owned pending flag.** Rejected: the CPU module is the only writer of CPU state (§15.6, ADR-0015 D10's precedent for `stopped`).

## Consequences

- **The hot path.**
  - One SR test and one byte store per instruction (D1).
  - One test per machine step (D4).
  - One odd-PC test per successful instruction (D8). It reuses the epilogue's existing `(cpu->pc & 1u) == 0u` test (`:56041`).

  Rule L is the board's to decide: D-A3.8's Spooky Town row (the sitting's row 1).
- **The CPU validation corpus (R0367) is unaffected by construction.** Its harness calls `am_cpu_execute_instruction` alone, never `am_machine_step`, so a vector whose initial SR has T set changes only `trace_pending`. Gate 3 confirms the corpus figures are unchanged, and states how many vectors start with T set.
- **The acceptance set.** No title of the set sets T (Gate 0 t3: 0 F lines under F). Gate 3 re-measures with this design.
- **State.** `sizeof(am_cpu_t)` grows (with ADR-0011 A1); the size pins are re-measured. In the new machine `trace_pending` is hashed in the barrier's group 2.

## Acceptance obligations

1. *Last Ninja 3*'s decoder runs and the game starts (host, Oracle epsilon = 0; disk 2 by the host's swap).
2. Host tests (spec section F), each with frame, PC, SR and the cycle charge:
   - T-F1: a traced NOP at X pushes PC = X+2 and SR with T = 1; the entry is SR | S & ~T, vector 9, 17 CCK beyond the instruction (34 clocks).
   - T-F2: MOVE #$A000,SR from T = 0 is not traced, and the next instruction is. [Was "#$8000", which would also clear S; the spec's $A000 governs. Gate 2 attempt 2, C-7.]
   - T-F3: ANDI #$7FFF,SR from T = 1 is traced.
   - T-F4: a traced TRAP #0 gives the TRAP frame, then the trace frame with PC = the TRAP handler and SR with S = 1, T = 0.
   - T-F5: a traced illegal opcode and a traced odd-address TST.L give no trace frame.
   - T-F6: **a traced instruction that unmasks an already-pending interrupt** (SR $A300 with level 3 pending; `MOVE #$A000,SR`) gives the trace frame first, then the interrupt frame above it. The interrupt handler runs, and its RTE enters the trace handler. It kills F-M1, which would take the interrupt first (Gate 2 attempt 2, C-2).
   - T-F6b: a traced instruction that raises the request by a register write (a MOVE to INTREQ) gives the trace frame first. The interrupt follows when CC-41 lets the sample see it. This is a guard for D5's composition, not F-M1's killer, because CC-41 hides the level from step 2 in the correct machine and the mutant alike.
   - T-F7: a traced STOP gives the trace (PC = STOP + 4, SR = STOP's immediate) and `stopped` = 0.
   - T-F8: a traced JMP to an odd address gives no trace, then the Address Error (CC-48 (1)).
   - T-F9: a traced RTE is traced iff T was set at its start.
   - T-F10: a traced line-A opcode is not traced.
   - T-F11: CC-41's sample after a trace step is the trace entry's last bus cycle.
   - T-F12, T-F14, T-F15: traced DIVU #0, CHK and TRAPV each give their own frame, then the trace frame stacking that handler's address (D3; Gate 2 condition 9).
   - T-F13: a traced instruction whose execution fails leaves `trace_pending` 0, and the retry is traced (D1, Gate 2 condition 7).
3. The full verify suite and the R0367 corpus harness pass unchanged in their figures.

## Register rows it opens

CC-48 is rowed at the freeze. R-DM-GAMES gains "F corrected".

## What his advance words ratify

His words, as received (2026-11-22, `docs/gate0/risposte.md`, "Advance ratification"): *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*. Within their bounds they ratify the following.

This ADR, D1-D8, with CC-48. D8 (CC-48 (1)) was decided by his answer, as received, within *\"a: tutte raccomandate (Recommended)\"*. Gate 2's corrections (the failure path, the clause's exact place, the test cases) change no rule. They make the text keep the contracts the ADR already named: untouched on failure, and ADR-0015 D6's retry.
