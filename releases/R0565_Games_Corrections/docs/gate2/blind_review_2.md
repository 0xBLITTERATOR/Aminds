# R0565 Games Corrections — Blind Gate 2 Architecture Review, attempt 2 (targeted)

**Review setup**
- **Reviewer.** Subagent `gate-architecture-review`, run on Opus 5.5 at effort `high` (his Q10 a).
- **Input.** Worktree `r0565-gate0` at `8d237aba`. The rework under review is `a9b279f2`, diffed against `71a71467`. The worktree was read only.
- **Record.** The coordinating session committed this record from the reviewer's final message.

**Independent checks the reviewer ran**
- UM 6.3.8 and 6.3.9.1 (sha256 `89b690b1…`) and PRM p.4-193 (sha256 `06e4864b…`), re-extracted with pdfminer.
- Kickstart 1.3 (`ee05862d…`) at $FCAF84-$FCAF94 and $FE527E-$FE53A8.
- WinUAE `memory.cpp:2688-2716`.
- The code and ADR-0026 lines at the places cited.

## Recommendation: PASS WITH CONDITIONS C-1 to C-7

- Both blocking findings from attempt 1 are resolved. Nine of its ten conditions are fully resolved, and condition 9 partly: the rewritten T-F6 lost F-M1's killer.
- The rework introduced three new test defects. A fourth defect is older; attempt 1 missed it.
- None changes a rule A-G, so none goes back to Francesco under `risposte.md`'s bounds.
- C-2 to C-6 must be applied to the spec before Gate 3 writes its tests.
- **No further blind attempt is needed.** The coordinating session checks the applied conditions against this list.

## Attempt-1 findings

| # | Status | Evidence |
|---|---|---|
| 1 | RESOLVED | `adr_0011_a1.md:33` restates the fetch case, quoting UM 6.3.9.1 verbatim (PDF p.101). The CC-47 row (`:73`) covers data accesses only. R-AE-FETCHPC is at `:115`, and T-E14 (`spec.md:302`) pins the divergence. |
| 2 | RESOLVED | The ROM bytes `7000 3029 0004 0080 0000 8000 3340 002A 4E75` match. The evidence and goldens check (2) agree (point 4 below). |
| 3 | RESOLVED, with a residue | The Release Document's item 6 is struck. The code and test sites check out. The counts re-derive: 8,800 = 220 × 40; dissent A is 25 + 24; dissent B is 24. The residue is C-1. |
| 4 | RESOLVED | WinUAE `memory.cpp:2702-2713` maps the ROM over 32 banks with OVL set. This is recorded as R-CHIP-OVL. node0171 is weighed correctly. |
| 5 | RESOLVED; remedy created C-3/C-4 | MOVE size in bytes, the CCR/SR immediates and the line-E register shifts are now right. MOVEM, LINK, STOP, $4E4x-$4E7x and line-E memory were checked as well. |
| 6 | RESOLVED | PRM p.4-193 is verified. `$B07A $0001` = `CMP.W (d16,PC),D0`. T-E11/12 run in user mode, with the frame at $3FF2 and SSW $0001/$0011 consistent with `am_cpu.c:1949-1951`. |
| 7 | RESOLVED | Clear-on-failure is in place (`spec.md:347`, `adr_0087.md:32`), and D4 has been reordered. T-F13 is feasible (`am_memory.c:1306-1311`, `am_cpu.c:55912/55937`). |
| 8 | RESOLVED | The cited lines check out in both trees. The clause sits before the `stopped` clause, so D6's traced STOP is reachable. |
| 9 | PARTLY RESOLVED | The handlers, T-F12, T-F14 and T-F15 are fixed, and the encodings are right. T-F6 no longer kills F-M1 (C-2). |
| 10 | RESOLVED | CRA's only writers are `am_cia.c:119/582/697` plus the reset memset, so `sdr_out_left != 0` implies SPMODE = 1. The new B-M4 killer is undefined (C-6). |
| 11 | RESOLVED | The consequence is stated and C-IL2 annotated. T-G5 checks both phases. See also N-4. |
| 12 | RESOLVED | C-IL6 was struck at R0431 attempt 3. C-IL7 is free. |
| N1-N6 | APPLIED | N4 was verified in the ROM: $FE5286 `1028 0C00`, $FE528A `0028 0040 0E00`, $FE53A2 `0239 00BF 00BF EE01`; $FE5296 is `CMPI.B #$78,D0`. N5's citation was verified in both trees. |

## Point 4: VPOSW evidence against goldens check (2)

They match exactly.

The evidence, identical on both titles:
- Field 105 has two writes, at L273 hpos 78 (CCK 7,498,569) and L274 hpos 66 (CCK 7,498,784).
- Both write $8001 from PC $FCAF90 (op $3340, A1 $DFF000).
- LOF is 0 before the writes, and LACE is 0.

Goldens check (2) requires:
- no write in fields 0-104;
- exactly those two writes in field 105, both $8001 from $FCAF90;
- no write afterwards.

The hook is minimal and sound. The corrected run's CCKs are recorded rather than required to be equal, consistent with C's re-convergence after field 57.

## Point 5: does A1's rounding survive A3?

**Yes, and Francesco does not need to re-decide it.**

A3 rejects A1.3.2's premise, that node0085 falsifies node0072 at $18/$D8. The grounds for $3C/$D0 = 40 that remain:
- A1.1 and A1.3.7: Kickstart 1.3 draws an unsheared Workbench, and a line consumes 40 words; the measured +78 against +80 advance.
- A1.3.1: the pair is never printed.
- A1.3.4: node02CD's 80-byte arithmetic.
- A1.3.6: the emulators (hypothesis grade).
- §7.2's rejection of a special case.

**What falls:** the manual's self-correction, one of the four legs of the trade ratified in A1.8 (`0026-bitplane-dma.md:966-969`). The resulting position is coherent: the model follows the program and the emulators where they agree, at $D8 and at $3C/$D0 alike. But it is a different justification from the one ratified.

**Scope:** A3 keeps A1 inside Q4's scope. The texts do not name the surviving grounds; see C-1.

## New conditions

**C-1. Name A1's surviving grounds and complete A3.5's list** (`adr_0026_a3.md:76-83`).
- Replace "on A1's other grounds" with the grounds named in point 5.
- Annotate:
  - `0026-bitplane-dma.md:689` (A1.3.5);
  - `:884` (A1.6 alternative C, whose stated rejection rests on node0085's 49; the surviving reason is the shear at $3C/$D0);
  - `:966-969` (A1.8's trade);
  - the "falsified" sentences at `:809` and `:915`, explicitly.
- Add one "DA SAPERE" line to `ratifica.md`: the A1 trade he ratified loses its self-correction leg, and the rule is unchanged.

**C-2. The rewritten T-F6 cannot kill F-M1** (`spec.md:385`, `:397`; `adr_0087.md:110`).
- **Why:** Under CC-41 (ADR-0023 A2, `:696`), a level raised by `MOVE.W #$8020,$DFF09C` is hidden from step 2's sample in both the correct machine and the mutant.
- **Fix — make the request visible without a register write in the traced instruction:**
  1. Set SR = $A300.
  2. Set INTENA $C020 and INTREQ $8020 beforehand.
  3. At X, put `MOVE #$A000,SR` ($46FC $A000).
- **Expected:**
  - step 2: the trace entry (frame SR $A000, PC $1004);
  - step 3: the interrupt (frame PC $2000).
- **Mutant F-M1** instead gives the interrupt at step 2.
- Keep the current T-F6 as a guard for CC-41's composition (D5).

**C-3. T-F3's stacked SR $A000 cannot occur** (`spec.md:382`; older than the rework).
- **Why:** UM 6.3.8 (p.100) copies the SR after the instruction completes. `am_cpu_raise_exception` pushes the current SR (`am_cpu.c:1896`, `:1905`), and after `ANDI #$7FFF,SR` that is $2000.
- **Fix:** Expect SR $2000, PC $1004. F-M4 is still killed.

**C-4. E-M3 is unkillable** (`spec.md:325`; `response_1.md:137`; introduced by the rework).
- **Why:**
  - Static bit operations on memory are byte-only, and on Dn register-only.
  - The re-scoped T-E-LEN excludes both, so the row is unreachable at a fault and the mutant is equivalent.
  - The same holds for the MOVEP and dynamic-bit-op rows.
- **Fix:**
  - Retarget E-M3 to the immediates row's `(ss == 10 ? 4 : 2)` → `2`.
  - Add `ADDI.L #1,(A0)` ($0690 $0000 $0001) with A0 = $1001. Expected: $001006; the mutant gives $001004.

**C-5. T-E-PREMISE inverts the R/W sense** (`spec.md:318`; `adr_0011_a1.md:99`).
- **Why:** SSW R/W is 1 for a read (`am_cpu.c:1949`), while the function's argument is `is_write`.
- **Fix:**
  - Write `is_write = ((SSW & $10) == 0)`.
  - For MOVE, test both an odd source and an odd destination.
  - Exclude the forms whose `<ea>` is not accessed: LEA, JMP, PEA and JSR (computed only), and MOVEP (byte accesses).
  - State the oracle for "SSW and access address as today".

**C-6. The new B-M4's killer is undefined** (`spec.md:133` against `:135`).
- **Why:** T-B5 turns SPMODE off before any SP.
- **Fix:**
  - Add T-B12: raise SP at 16, leave ICR unread, write CRA = $17, then read ICR; SP must be set.
  - Correct `:135`.

**C-7. ADR-0087 and the spec disagree on T-F2** (`adr_0087.md:106` `$8000` against `spec.md:381` `$A000`).
- **Why it matters:** The ADR wins by the spec's own authority rule, and $8000 clears S.
- **Fix:** Correct the ADR to `$A000`.

## Notes

- **N-1.** T-E15 is a changed case: the base gives $1000 and A1 gives $1004. Correct `spec.md:284`.
- **N-2.** Label T-F10, T-F14 and T-F15 (`spec.md:35`'s rule). T-F10 passes on the base; T-F14 and T-F15 fail on it.
- **N-3.**
  - T-B11 is machine-level.
  - ESYNC places every CPU write to the CIA at an E anchor (`am_bus.c:760-781`), so N5's ordering applies to every SDR or CRA write.
  - State how T-F13's failure is induced (clear and then restore `memory.initialized`).
- **N-4.** node004D fixes the 312/313 alternation, not which field comes first relative to LACE. Say so in `adr_0040_a1_0025_a1.md:41`; the phase stays C-IL2's convention.

## Rules A-G

No rule moves beyond his decisions.

## What the reviewer could not verify

- Hardware behaviour, and anything on the board.
- The VPOSW run, which was not re-run.
- The sweep scripts, which were not executed (their counts were re-derived by arithmetic).
- Vector 4 for $4A7A.
- C-2, which was reasoned, not run.
- The UM's SSW I/N polarity (out of scope).
- vAmiga beyond the cited lines.
