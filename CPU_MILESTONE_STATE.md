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

## Active Release

**R0041** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0040_CPU_Move_Displacement_Write_Byte_Word**
(2026-08-12, commits `fa16f52` feature + `5b8ee7b` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0040)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2828 total checks (982 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0040) — hardware not yet available. Every
  Release's own `target/NOT_APPLICABLE.md` records this. Target
  validation resumes once the Pi 4 arrives and Raspberry Pi 4 Platform
  Bring-Up work begins (a distinct, not-yet-scheduled body of work,
  out of the CPU Architecture milestone's own scope).

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (CPU calls Memory directly, no Bus
  yet; still holds, re-verified every Release via empty
  `am_machine.c`/`am_machine.h` diff)
- ADR-0006 — CPU-Level Instruction Execution Primitive
  (`am_cpu_execute_instruction`, deliberately not wired into
  `am_machine_step`)
- ADR-0007 — Opcode Dispatch Table (one handler per exact opcode
  pattern, no shared/branching handlers deciding dispatch)

No new ADR has been required since R0006 (35 consecutive Releases,
R0006 through R0040, each reasoned fresh against Manifest Sec 7.5's
bar and found not to cross an existing boundary). This streak is
tracked, not assumed — every future Release re-evaluates the question
on its own facts.

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — deferred since R0003/
  R0004, re-affirmed after Francesco's own proposal during R0004
  planning was declined (would conflate an Aminds-gap with the real
  MC68000 Address Error exception).
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — belongs to a future Machine Timing milestone (explicitly
  NOT to be started under this grant).
- **The historical Amiga Chip RAM / full memory map** — the CPU core
  uses an interim 1024-byte flat backing store
  (`AM_MEMORY_INTERIM_SIZE`). Belongs to a future Memory System
  milestone.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005); no arbitration layer exists yet.
- **Raspberry Pi 4 bare-metal target work of any kind** — hardware not
  yet available; explicitly out of the CPU Architecture milestone's
  own scope regardless.

Addressing-mode / instruction-set gaps, current as of R0040:

- **FOUR addressing-mode mechanisms are now FULLY COMPLETE for MOVE**:
  plain Address Register Indirect (R0025-R0028), Postincrement
  (R0029-R0032), Predecrement (R0033-R0036), and Displacement
  (R0037-R0040) — each with its own full read/write × byte/word/long
  matrix (twelve cells each for the first three; Displacement's own
  matrix has the same twelve cells: `.L`/`.B`/`.W` × read/write).
- **Indexed addressing `(d8,An,Xn)`, MC68000 mode 110** — not yet
  implemented. Natural next release (R0041): `MOVE.L (d8,An,Xn),Dn`
  (the read direction, establishing the mechanism first, mirroring
  every prior mechanism's own "establish at `.L` first" pattern -
  R0025/R0029/R0033/R0037 each did this). This is a GENUINELY NEW
  mechanism, more complex than Displacement: the extension word's own
  bit layout is `Xn-register(4 bits: 1 mode bit + 3 register bits) :
  size(1 bit, W or L) : 000 : displacement(8 bits, signed)` per the
  brief-extension-word format (the only format the real MC68000 -
  pre-68020 - supports; the full-extension-word format is a 68020+
  feature explicitly out of scope for this project's own A500/68000
  target). The effective address is
  `An + Xn(sign-or-zero-extended per its own size bit) + sign-extended
  d8`. This needs: (1) decoding the Xn field itself (which register,
  Dn or An, and which size to read it at); (2) an SECOND register
  read beyond An (the index register's own value); (3) narrower 8-bit
  (not 16-bit) displacement math nested inside the same 16-bit
  extension word as the Xn field. Expect this to require genuinely new
  helper logic (extension-word field decoding for Xn), unlike
  R0039/R0040's own "no new machinery" findings for Displacement's
  byte/word waves - reason this fresh during R0041's own Gate 0,
  cross-checking the exact bit layout against BOTH the Motorola PRM
  AND Musashi's own opcode-table source before implementing (per the
  now-established discipline of never trusting a single source, and
  fetching raw Musashi source directly via curl rather than trusting
  AI-mediated table transcription).
- **Absolute short/long addressing — mode 111, register field
  000/001** — not yet implemented; simpler than Indexed (no An or Xn
  involved at all - the extension word(s) directly ARE the address)
  but still a new mechanism (no base register read at all, a genuine
  structural difference from every mechanism built so far). A
  plausible alternative next release to Indexed addressing if Indexed
  proves to need more Gate 0 research time than expected.
- **PC-relative addressing — mode 111, register field 010/011** — not
  yet implemented; combines Displacement's own extension-word
  arithmetic with `pc` instead of `An` as the base.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves.
- **MOVE.L/B/W (An),(An) and (An)+/-,(An)+/- (memory-to-memory
  addressing)** — explicitly excluded by every mask so far; proven by
  regression tests but not implemented.
- **MOVE.L/B/W Dn,An / An,Dn (Address Register Direct as the OTHER
  operand)** — MOVEA implemented (R0008/R0009); the reverse
  (An-direct as SOURCE) is not.
- **Every non-MOVE instruction family's own addressing-mode support**
  — MOVE is the only mnemonic with any memory-addressing-mode coverage
  so far. This is expected to be the single largest remaining body of
  work in the milestone, and may be worth prioritizing over completing
  every remaining MOVE addressing mode first (Indexed/absolute/PC-
  relative/immediate) — a scope-sequencing judgment call for a future
  Gate 0 to make explicitly, not yet decided.
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement addressing has NO A7 byte-size exception at all, at any
  size, on either direction — confirmed across R0037-R0040.
- Indexed addressing's own A7 involvement (R0041) is UNKNOWN and must
  be researched fresh — An is read (same as Displacement, likely no
  exception on the An side), but the INDEX register (Xn) could in
  principle be A7 too (An index registers are legal) - whether THAT
  read has any special-casing needs its own explicit check, not
  assumed from Displacement's own precedent.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — reused UNCHANGED across all four
  addressing-mode mechanisms so far. Expected to be reused again for
  Indexed addressing's own base register AND its own index register
  read (if the index register can also be A7 - confirm fresh).
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — each reused unchanged across its own mechanism's
  read/write sides. Not applicable to Displacement (confirmed) or
  presumably Indexed (An is still only read) - confirm fresh.
- The extension-word-read-at-pc-plus-2 primitive (`am_memory_read16`,
  BRA/R0020) — now reused for THREE distinct downstream roles (branch
  target, source-address computation, destination-address
  computation). Indexed addressing will be a FOURTH variant: the
  extension word's own BITS must be decoded into sub-fields (Xn
  register+mode+size, displacement) rather than treated as one atomic
  signed value the way Displacement's own extension word is - this is
  a genuinely new parsing shape, not just a new use of the same value.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) — reused
  throughout for byte/word MOVE forms.
- Handler-initiated Memory write discipline (R0022).
- Two-step (and now potentially three-step, for Indexed's own base+
  index+displacement composition) fallible-operation discipline
  (R0037) — each failure point tested separately with full `memcmp`.
- MATCH/MASK-derivation discipline, sharpened R0038: different opcode
  FIELDS have different PLACE VALUES - a step size correct for one
  field must never be reused for a different field without re-deriving
  from that field's own actual bit position.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline (R0027, extended R0037): decode
  bits and cross-check against an independently-known-correct anchor;
  fetch raw Musashi source directly (`curl` + `grep`) rather than
  trust AI-mediated table transcription, especially for a genuinely
  NEW, more complex bit-layout like Indexed addressing's own.
- Non-collision-against-siblings idiom — now SIX three-sibling checks
  across this project (R0037 read .L, R0038 write .L, R0039 read
  .B/.W x2, R0040 write .B/.W x2). R0041 (Indexed) will need a
  FOUR-sibling check once implemented (against all four already-real
  mode-010/011/100/101 siblings) - the first four-way check.
- Naming-clarity-over-value-reuse precedent (R0033) — don't reuse a
  helper across DIFFERENT mechanisms just because values coincide; DO
  reuse across the read/write sides of the SAME mechanism.
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (PLANNED) then
  `docs(release): freeze RXXXX ...` (FROZEN). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).
- "First vs. mirror" pattern, WITH R0039's own refinement: the
  determining factor for new machinery is never the numbered slot in
  the sequence - it's whether THIS SPECIFIC mechanism has an ACTUAL
  UNMET NEED at THIS SPECIFIC width/direction, checked fresh every
  time. R0041, as Indexed addressing's own FIRST instruction, is
  expected (per the general "first" pattern) to introduce genuinely
  new machinery (Xn-field decoding) - but confirm this specifically,
  don't just invoke the general pattern without checking the actual
  bit layout.
- Test-authoring self-check (R0037): always confirm a test's own
  target address stays within `AM_MEMORY_INTERIM_SIZE` (1024 bytes).

## Next Atomic Action

Open Gate 0 for **R0041**: research and plan `MOVE.L (d8,An,Xn),Dn` —
the project's FIFTH addressing-mode mechanism, Indexed addressing
(MC68000 mode 110), establishing the mechanism first at `.L` size
(mirroring R0025/R0029/R0033/R0037's own "establish at `.L` first"
pattern for every prior mechanism).

Key research questions Gate 0 must resolve, not assume:

1. **Extension word bit layout**: the brief format (this project's own
   68000/A500 target does NOT support the 68020+ full-extension-word
   format) is `Xn-register(bit15-12, 1 bit for D/A + 3 bits for
   register number) : W/L size bit(bit11) : 000(bits10-8, always zero
   in brief format) : displacement(bits7-0, signed 8-bit)`. Verify
   this precisely against BOTH the Motorola PRM AND Musashi's own
   opcode-table source (fetch directly via `curl`, per the now-
   established discipline) before implementing - do not trust from
   memory alone given this is more complex than any prior extension
   word this project has decoded.
2. **Effective address formula**: `An + (Xn, sign-extended if W-sized
   or used as-is if L-sized) + sign-extend(d8)`. Confirm the EXACT
   order/rounding (real hardware always computes this as a single
   32-bit sum, same `int64_t`-widen-then-truncate idiom already
   established) and confirm the d8's own range (-128..+127, much
   narrower than Displacement's own d16).
3. **A7 involvement on the index register side**: An (the base) is
   read via `read_address_register`, presumably with no exception,
   mirroring Displacement. But can Xn (the index register) ALSO be A7?
   If so, does `read_address_register` handle that correctly already
   (it should, being register-number-agnostic) - confirm explicitly
   with a dedicated test, don't assume.
4. **New ADR needed?** Reason fresh. This is more architecturally
   novel than Displacement (a THREE-term address computation instead
   of two, and the first time an extension word's own BITS are
   decoded into multiple sub-fields rather than read as one atomic
   value) - genuinely evaluate whether this crosses ADR-0005/ADR-0007
   or needs a new one, rather than assuming the recent "no new ADR"
   streak continues automatically.

If Indexed addressing's own Gate 0 research reveals it needs
substantially more design work than a single release can absorb
cleanly, consider Absolute short/long addressing (mode 111, reg
000/001) as an alternative next release instead - simpler (no base
register at all), and explicitly named as a viable alternative in
R0040's own Section 15. Make this choice explicitly during R0041's own
Gate 0, with reasoning recorded, not silently.

Update this file's "Active Release" and "Known Architectural Gaps
Registry" sections immediately after R0041 freezes, before opening
R0042. Continue this loop without stopping to report until the entire
CPU Architecture milestone is complete.
