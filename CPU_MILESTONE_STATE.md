# CPU Architecture Milestone — Persistent State

This file is the resumption point for autonomous work on the "CPU
Architecture" milestone (Aminds Strategic Roadmap v1.3, Sec 7-9), per
Francesco's standing COMPREHENSIVE AUTONOMY grant. On any restart or
new session, read this file together with the Manifest, Roadmap, ADRs,
and the frozen release history, then resume from "Next Atomic Action"
below without asking for confirmation (the sole named exception being
an actual bare-metal Raspberry Pi 4 target-validation step).

Do not stop to report between individual releases. Only stop when the
entire CPU Architecture milestone reaches 100% completion (final
release past Gate 5), or when an actual bare-metal validation step is
reached, or on a genuinely insurmountable blocker.

---

## MILESTONE MARKER: MOVE's own addressing-mode surface is 100%
complete (R0025-R0058); ADD's own plain Address Register Indirect
matrix is 100% complete (R0059-R0062); ADD's own Postincrement
mechanism is 100% complete at ALL THREE SIZES, both directions
(R0063-R0065); ADD's own Predecrement mechanism is ESTABLISHED at
`.L` size, read direction only (R0066)

---

## Active Release

**R0067** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0066_CPU_Add_Predecrement**
(2026-08-13, commits `19af11a` feature + `d37f0d3` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0066)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4668 total checks (742 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0066) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (62 consecutive Releases,
R0006 through R0066).

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — deferred since R0003/
  R0004.
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — belongs to a future Machine Timing milestone.
- **The historical Amiga Chip RAM / full memory map** — interim
  1024-byte flat backing store. Belongs to a future Memory System
  milestone.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005).
- **Raspberry Pi 4 bare-metal target work of any kind** — hardware not
  yet available.

**MOVE's own addressing-mode surface: COMPLETE (R0025-R0058).**

**ADD's own addressing-mode surface — IN PROGRESS:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE at all three sizes, both directions
  (R0063-R0065). MOVE's own A7 byte-size postincrement exception
  (R0031/R0032) is CONFIRMED to transfer to ADD, for both the
  pure-read and the read-modify-write direction.
- Predecrement: ESTABLISHED at `.L` size, read direction only
  (R0066). Write direction and byte/word waves NOT YET IMPLEMENTED —
  next candidate (R0067+). The A7 PREdecrement exception (MOVE's own
  R0035 finding) has NOT yet been re-confirmed for ADD.
- Remaining, in the same order MOVE itself established each
  mechanism: displacement; indexed; absolute short/long; PC-relative
  displacement/indexed (read-only, per real hardware); immediate
  (read-only, `<ea>,Dn` form only).

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete. SUB/AND/OR's own
eventual write directions are flagged as LIKELY also read-modify-
write (by analogy with ADD's own finding), but this must be verified
fresh per mnemonic against Musashi's own C decode logic when reached
— never assumed from ADD's own finding alone.

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## Confirmed cross-cutting findings (apply to every future ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at plain indirect
  (`.L` R0060, `.B/.W` R0062) and postincrement (all three sizes,
  R0064-R0065). Predecrement's own write direction (R0067) is EXPECTED
  to follow the same pattern but must be re-verified fresh, not
  assumed.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic at R0061/R0062 and re-confirmed at
  R0065.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`** — ALL THREE confirmed reusable across
  the MOVE-to-ADD mnemonic boundary. `read_address_register`/
  `write_address_register` are ALSO now confirmed reusable across
  addressing modes (R0066, predecrement) - not just across the
  mnemonic boundary.
- **Predecrement's own failure invariant matches postincrement's**:
  VERIFIED BY DIRECT INSPECTION (correcting an earlier unverified
  assumption caught during R0066's own Gate 0) - the decremented
  address is computed into a LOCAL variable, and
  `write_address_register` is only called AFTER the Memory operation
  succeeds. So the address register is untouched on ANY failure,
  identical to postincrement's own "only on success" rule - NOT a
  structurally different invariant. LESSON: verify a claim about a
  prior release's own handler by reading its actual code before
  writing it into a NEXT release's own Gate-0 research notes, even
  when the claim sounds plausible from the general pattern.
- **THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION TRANSFERS TO ADD**
  (R0065): confirmed in both directions and both privilege modes -
  expect (not yet verified) the mirror A7 PREdecrement exception
  (MOVE's own R0035 finding, -2 not -1) to transfer similarly once
  ADD's own byte/word predecrement wave is reached.
- **Read-before-increment / decrement-before-access ordering**: this
  project's own established CONVENTION (not necessarily identical to
  Musashi's own internal C timing) is: the address register is only
  ever modified AFTER the relevant Memory operation succeeds -
  preserving the "cpu completely untouched on any failure" invariant.
  Postincrement accesses at the CURRENT address then increments;
  Predecrement computes the NEW (decremented) address FIRST and
  accesses there, but STILL only commits the address register after
  success. Established at R0029/R0030/R0033/R0034 (MOVE), re-confirmed
  at R0063-R0066 (ADD). This ordering pattern now governs every future
  auto-modify addressing-mode Release.
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  The ea-mode field's own raw contribution is `mode_value * 8`: plain
  indirect (mode 2) contributes `0x10`, postincrement (mode 3)
  contributes `0x18` (a `+0x08` step from plain indirect), predecrement
  (mode 4) contributes `0x20` (a `+0x10` step from plain indirect).
  Confirmed at R0066: `ADD_L_PD_DN_MATCH = 0xD0A0` (from R0059's own
  `0xD090` + `0x10`).

## Next Atomic Action

Open Gate 0 for **R0067**: research and plan `ADD.L Dn,-(An)` — the
write-direction mirror of R0066, mirroring MOVE's own R0033->R0034
pattern IN STRUCTURE ONLY (like R0059->R0060 and R0063->R0064, this is
expected to be a read-modify-write, not a plain write - re-confirm,
don't assume, exactly as R0060/R0064 each did).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive `AM_CPU_OPCODE_ADD_L_DN_PD_MATCH` from R0060's
   own write-direction plain-indirect match (`0xD190`) by the same
   `+0x10` ea-mode step R0066 already used (`010`→`100`), giving an
   expected `0xD1A0` - confirm against the cached Musashi opcode-table
   row (general `add 32 re .` catch-all, legend `-` for predecrement
   as a legal destination) before committing to code.
2. **Read-modify-write PLUS decrement-before-access, ordering**:
   confirm via the cached Musashi source (`/tmp/claude-1000/.../
   scratchpad/m68k_in.c`, or re-derive from `M68KMAKE_OP(add, 32, re,
   .)` combined with the `-` ea-mode's own EA computation) that the
   read-modify-write happens at the NEW (decremented) address - then
   apply this project's own established convention that the
   decremented address is only committed to the address register
   after the FINAL Memory operation (the write) succeeds, mirroring
   R0064's own postincrement-write ordering exactly but with the
   decrement computed first instead of the increment computed last.
3. **CCR**: identical formula to R0060's own finding, re-confirmed via
   a four-quadrant matrix.
4. **Failure handling**: mirroring R0064's own three-scenario
   structure: (a) the destination READ fails at the new address - cpu
   and address register both untouched; (b) in this project's own flat
   Memory model, read and write share one bounds check at one address,
   so no genuinely separate write-only failure exists (document this,
   don't fabricate a scenario); (c) success - Dn unchanged, Memory
   updated at the new address, address register decremented by 4.
5. **Non-collision**: against ADD.L -(An),Dn (R0066, different
   opmode), ADD.L Dn,(An) (R0060, different ea-mode), ADDA (different
   opmode), ADD.L Dn,Dn (different ea-mode).
6. **New ADR needed?** Reason fresh - expected "no."

After R0067 closes ADD's own Predecrement matrix at `.L` size (both
directions), continue with the byte/word waves (re-confirming the A7
PREdecrement exception for ADD, not yet tested), then displacement,
indexed, absolute short/long, PC-relative (read-only), immediate
(read-only) — each Release re-confirming "no new mechanism" or
identifying what IS new, exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0066 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0067 freezes, before opening R0068.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
