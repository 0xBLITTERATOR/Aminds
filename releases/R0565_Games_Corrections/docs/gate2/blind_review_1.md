# R0565 Games Corrections — Blind Gate 2 Architecture Review, attempt 1

- **Reviewer.** Subagent `gate-architecture-review`, run on Opus 5.5 by explicit override (his Q10 a). Effort is `high` per the user settings, not Max.
- **Input.** Worktree `r0565-gate0` at `2ec7cacc`, read-only.
- **Record.** Committed by the coordinating session from the reviewer's final message. The subagent cannot write files.

**Recommendation: BLOCKED (narrowly).** There are two BLOCKING findings and ten CONDITIONS. Every fix is a text or test fix. None changes a rule A–G, so none has to go back to Francesco under `risposte.md`'s bounds. A targeted blind re-review of the corrected texts would be enough to clear the block.

## Blindness

The shared scratchpad already held the Gate 1 session's `um.txt` and `prm.txt`. The reviewer checked their claims against independent sources:

- **UM and PRM pages.** Every page relied on was re-extracted with pdfminer from the PDFs: UM sha256 `89b690b1…`, PRM sha256 `06e4864b…`. The old `prm.txt` was used only to locate TST.
- **AHRM quotes.** Checked against `/home/francesco/ahrm_adcd21/txt`.
- **D's sweep.** Re-run with the reviewer's own script.
- **Kickstart 1.3.** The relevant ranges were disassembled, ROM sha256 `ee05862d…`.

## What is genuinely new

- **F, a new CPU mechanism.**
  - The trace becomes a separate machine step, ahead of the interrupt poll.
  - It adds new CPU state, `trace_pending`, and a new primitive, `am_cpu_take_trace`.
  - It adds a third place that clears `stopped`.
  - It adds a second exception that can be pending at an instruction boundary. That discharges the obligation named in `am_machine_step`'s comment (Table 6-3's ordering).
- **E, new CPU state.** It adds `cur_opcode`, plus a decoder that runs only when the fault is raised.
- **G, a new write path from memory to bus to clock.** It adds `CUSTOM_CLASS_BEAM_WRITE` and `am_bus_field_flop_write`.
- **B, new CIA state.** Two output-mode transmission fields.
- **A, C and D change existing rules only.** A is one statement, C is one table row plus one mask, and D is one clause.

## Priority order (§7.3)

- **Historical fidelity.** Every correction moves toward the primary text, or toward a convention his questions settled. All spot-checked quotes match their sources.
- **Architectural correctness.** Ownership is respected:
  - The CPU module is the only writer of CPU state.
  - Only the bus writes the clock, and it holds the only non-const clock pointer.
  - The HAL is untouched.
- **Performance.** The hot-path additions are small and correctly listed:
  - F adds one test per step.
  - E adds one store per instruction.
  - C adds one AND per chip access.
  - The Spooky Town rule-L board row stays mandatory.
- **Scanline determinism.** No cross-core wait is added.

## Boundaries

| Boundary | Status |
|---|---|
| §14.2 / §14.3 | Respected. G goes from memory to bus to clock (the R0467 pattern), and memory keeps a const clock pointer. |
| §14.4 HAL | No code change. `pacing_313.md` was checked against the HAL source and its conclusion is agreed: `gov_deadline` uses total CCK (`main.c:1285-1294`); the status window is 5 s of CCK (`guest.c:758-759`); presentation is gated `!lace \|\| lof` (`main.c:1441`); `gov_field_at` passes lof to the present path only. |
| §15.6 | Respected. `trace_pending` and `cur_opcode` are CPU-owned. `lof` goes through the clock's setter. The CIA fields are the CIA's. |
| §16.2 / §16.3 | Respected. B reads only its own CRA. Gate 3 must document two couplings: F's clause order against the poll, and D's window end moving to $E0. |

## Is a new ADR needed?

Exactly one is needed: **ADR-0087**. The trace is a new mechanism and amends ADR-0015 D10's step contract. The other six changes are correctly amendments.

Letters and numbers check out:

- ADR-0022 A2 correctly skips A1, which belongs to R0561 (held).
- CC-42 to CC-48 are free.
- C-IL6 is **not** free; see finding 12.

## Findings

### BLOCKING

**1. CC-47's instruction-fetch clause claims a source bound the source does not give.**

- **Where:** `adr_0011_a1.md:33` and the CC-47 row at `:71`.
- **The claim:** "Both values are conventions inside the UM's … 'in the vicinity'".
- **The source:** UM 6.3.9.1 (p. 6-16, read independently): *"If the bus error occurred during the fetch of the next instruction, the saved program counter has a value in the vicinity of the current instruction, even if the current instruction is a branch, a jump, or a return instruction."*
- **Why it is wrong:** The model stacks the odd jump target. For a far JMP or RTS, that is not in the vicinity of the jumping instruction.
- **Fix (text only):** Restate the clause as "today's value kept unchanged, outside R0565's scope (Q6 covered data accesses only); the UM places the PC near the branching instruction, which the model does not follow". Add a register row with a trigger (e.g. R-AE-FETCHPC). T-E14 then pins a disclosed divergence.

**2. G's evidence is misquoted, and goldens check (2) would stop Gate 3.**

- **Where:** `adr_0040_a1_0025_a1.md:23` says the probe "logs exactly one VPOSW write … at field 105". `goldens_plan.md:48-50` requires "exactly one".
- **The evidence:** `evidence/vposw_writes.txt` records **two** write cycles to $DFF02A, at lines 273 and 274 of field 105, on both titles. The tap records no data, and the file says *"Whether both cycles come from it … was not traced"*.
- **The ROM:** The disassembly of $FCAF70-$FCAF94 shows one `MOVE.W D0,42(A1)` followed by `RTS`. The second PC in the log, $FC16D8, is AllocMem: it is the PC sampled at line start, not the writer.
- **Fix:**
  - Correct the text to two cycles.
  - At Gate 3, record each write's value and its writing PC.
  - Rewrite check (2) as "two writes in field 105, both bit 15 = 1 (or the last one), from $FCAF90; none in fields 0-104".
- **The rule is unchanged.** Gate 0 measured 313-line fields from field 105.

### CONDITIONS

**3. D's annotation list is incomplete, and Release Document item 6 is false.**

- **The false statement:** `R0565_Games_Corrections.md:60` says the $DB bound "lives in the code comment …, not in the ADR's text".
- **Where the bound actually is:** ADR-0026 D2 states it (`docs/adr/0026-bitplane-dma.md:167-169`). A1 calls it "Decision 2's `$DB` bound" (`:788`, `:917`, `:929-933`, `:951-957`).
- **A1 sections whose rationale and register depend on the old 49 at $18/$D8, each to be annotated under B-iv:**
  - A1.3.2 (`:629-640`);
  - the A1.3.3 table (`:660-668`);
  - A1.4's "keeps all six AHRM figures" (`:805-812`);
  - the I-8, dissent A and dissent B rows (`:915-917`).
- **Dissent B survives at one word.** Under A3, $3C/$D8 gives 41, while A1.7 says the emulators give 42. A3.3 should say so.
- **Stale comments and assertions missing from the list:**
  - the window ends by $DB: new `am_chipset.c:4354`, Ref `:4331`;
  - "at most 49": new `:4475`, Ref `:4452`;
  - 49 landings: `am_chipset.h:2901`, Ref `:2888`;
  - `am_denise.h:21`;
  - `tests/machine/test_bitplane_dma.c`: the test's own oracle `ddf_units` (`:304-324`) and the checks at `:1308` and `:1642-1652`.
- **The landing cap** of 64 still covers 50 landings.
- **The reviewer's independent sweep agrees with Gate 1.** In hires, 8,800 raw pairs differ, all at a clamped stop of $D8, each by +1 word, and each equals node0072's formula. In lores, none differ. The maximum window end is $E0.

**4. C's overlay clause omits adjacent evidence that reads the other way.**

- **Where:** `adr_0016_a1.md:21`, `:36`, `:46`.
- **WinUAE:** About 15 lines after the cited 2693-2696, `map_overlay` maps the **ROM** over all 32 banks ($000000-$1FFFFF) while OVL is set.
- **vAmiga:** It maps the ROM over $00-$07 only (`Memory.cpp:935-938`).
- **So** "the two agree" holds only with OVL clear: WinUAE dissents from CC-46's overlay half, and vAmiga agrees.
- **node0171 is adjacent (A-v):** *"On some Amiga models, portions of the RAM still respond. On other models, no RAM responds."*
- **Fix:** Record both. The rule is unchanged, since it is already a convention with a hardware trigger.

**5. E's decoder table (`spec.md:241-255`) contradicts T-E-LEN's "0 mismatches".**

- **ORI/ANDI/EORI to CCR/SR** ($003C, $007C, $023C, $027C, $0A3C, $0A7C) decode to 6 bytes. They are 4.
- **Line-E register shifts** have bits 5-3 that are not an addressing mode. For example, ROR.W D1,D0 reads as "mode 7, reg 0", i.e. abs.W, giving 4 bytes for a 2-byte instruction.
- **MOVE's size code** (1/3/2) must be converted to a byte count (1/2/4) before it is passed to `ea_extension_bytes(..., size)`.
- **Fix:** Complete the table, or limit T-E-LEN to opcodes that can raise a data Address Error.
- **The static premise scan is regex-based.** Add a dynamic premise test: for every opcode with odd operands, require stacked PC = X + `ae_consumed_bytes(op, SSW.R/W)`.

**6. E test cases that cannot work as written.**

- **T-E6** (`spec.md:270`) uses `TST.W (d16,PC)`.
  - PRM p. 4-193: *"PC relative addressing modes do not apply to MC68000"*. The model correctly does not decode $4A7A, so the test raises vector 4.
  - Use e.g. `CMP.W (d16,PC),D0`.
- **T-E11 and T-E12** (`:275-276`) use an odd SSP in supervisor mode.
  - The AE frame would land at an odd SSP. That is the double-fault halt (UM 6.3.10, R-AE-DOUBLE), and it contradicts the spec's own "SSP = $003FF2" (`:261`).
  - Run them in user mode, with an odd USP and an even SSP.

**7. F's failure path breaks the retry contract.**

- **The problem:** `trace_pending` is set at the top of `am_cpu_execute_instruction` (`spec.md:319`). Nothing clears it when the instruction returns a non-OK status.
- **The effect:** The next step's trace clause takes the trace instead of retrying the instruction, against ADR-0015 D6 ("the same work is attempted again").
- **Fix:** Clear it on any non-OK status, add a test, and keep the untouched-on-failure contract.
- **Align the texts:** Make ADR-0087 D4's bullet order (`adr_0087.md:42-46`, which clears the flags before the call) match spec F item 6 (clear only on success).

**8. Where F's clause goes in `am_machine_step`.**

- **After clause (1)'s `bus.cpu_word_cycles = 0`.** Otherwise the trace step charges the previous step's cycles to the step boundary.
- **In the static `machine_step`** (`am_machine.c:408`) in the new machine, not in the wrapper at `:336`.
- **Annotate** the "THE OBLIGATION TO REVISIT IS NAMED HERE … trace" comment in both trees as discharged by ADR-0087 D4.

**9. F tests.**

- **T-F6** (`spec.md:358`) sets INTENA/INTREQ to level 3 with IPL 0 before step 1.
  - Step 1's poll takes the interrupt before the NOP runs, so the expected sequence cannot happen. T-F11 inherits the problem.
  - Have the traced instruction raise the request itself.
- **The setup** puts a NOP at $5000, but T-F6's row puts an RTE there.
- **T-F12** needs a vector-5 handler.
- **Add** traced CHK and TRAPV cases (D3).

**10. Mutant B-M4 cannot be killed.**

- **Why:** The tick's `SPMODE` test (`spec.md:93`) is redundant. A transmission only starts with SPMODE = 1 (rule 1), and CC-44 clears it on 1→0. So `sdr_out_left != 0` implies SPMODE = 1.
- **The effect:** B-M4 (`:125`) is not killed by T-B1–T-B6, contrary to the spec.
- **Fix:** Drop the test (the smaller change), or declare it defensive and B-M4 equivalent.

**11. G changes the interlace phase, and the text does not say so.**

- **What happens:** After Kickstart's write (LOF = 1), the first LACE wrap toggles LOF from 1 to 0, so the first interlaced field becomes **short**. Today it is long (the C-IL2 comment at `am_timing.c:183-194`).
- **Fix:** State this in A1.2 as a consequence, and make T-G5 assert the order. Note that the board's LOF-based weave and present gate follow it.

**12. The identifier C-IL6 is already used.**

- R0431 drafted a C-IL6 and struck it (`releases/R0431_Interlace_Timing/docs/adr_history.md:23-24`, `:70-79`).
- Use C-IL7, or record the reuse explicitly.

### NOTES

- **N1.** SBCD and ABCD are byte-only and never raise a data AE. E-1's scope is really MOVE writes, ADDX/SUBX/CMPM in .W/.L, and MOVE from SR. E-M3 is killed only by T-E-LEN.
- **N2 (G4).** node0171 is adjacent: "The 68000 RESET instruction works much like external reset or power on". Also, `ratifica.md`'s "come già per LACE" is loose: after RESET, LACE does become 0 (BPLCON0 is cleared and republished at step (0)). Only the clock is not reset.
- **N3 (R0561).** R0561 composes with B: `am_cia_advance` runs every underflow tick through `am_cia_e_tick`. R0561's L1 lists that function's actions, and B adds one, so its row should say "re-check L1's text and `check_cia_lazy_structure.sh`".
- **N4.** The ROM's keyboard handshake ($FE527E-$FE53A8) reads SDR, does `ORI #$40` to CRA and later `ANDI #$BF`, and never writes SDR. This supports t3's unsourced "toggles CRA6 only"; t3 should cite these offsets.
- **N5.** CC-45's "first underflow after the write" should state the model's ordering of a CPU write against an E tick in the same E period.
- **N6.** Goldens check (2) contradicts itself ("exactly one write in fields 0-104 … in field 105"). Finding 2 fixes it.

## The five DA DECIDERE points

All five are genuinely open in the sources, and every recommendation is sound:

- **E-1:** (a) is sound. WinUAE's adjustments model a prefetch queue the model lacks, and WinUAE is hypothesis-grade.
- **CC-45:** (a) is sound, and close to node0140, whose paragraph is scoped "In the output mode".
- **G4:** (a) is consistent with ADR-0040 D3 (vi). Weigh node0171 (N2).
- **C-IL6's line-312 case:** (a) is the only reading that cannot run away.
- **CC-48 (1):** (a) is supported by UM 6.3.8's "aborted by … address error".

## What the reviewer could not verify

- Real hardware behaviour on any point.
- Gate 0's measured golden differences, the 11-CCK shift at field 57, and the title runs. None was re-run.
- Whether the AE-premise scan is complete, beyond reading its regex.
- WinUAE and vAmiga beyond the lines read: `gencpu.cpp:3245-3275`, `memory.cpp:2660-2720`, `Memory.cpp:840-950`.
- Whether the goldens' stage-anchor rule works in practice.
- The value and origin of the second VPOSW write.
- Anything on the board, which is Francesco's alone.

## Verdict

**BLOCKED** on findings 1 and 2. It should pass with conditions 3–12 applied. To re-attempt:

1. Correct the two blocking texts and goldens check (2).
2. Apply the conditions.
3. Run a targeted blind re-review of the changed texts only.

None of the fixes changes a rule A–G.
