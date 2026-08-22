# CPU Architecture Milestone — Persistent State

This file is the resumption point for autonomous work on the "CPU
Architecture" milestone (Aminds Strategic Roadmap v1.3, Sec 7-9), per
Francesco's standing COMPREHENSIVE AUTONOMY grant. On any restart 
or new session, read this file together with the Manifest, Roadmap, 
ADRs, CONCURRENT_RELEASE_PROTOCOL.md, and the frozen release history,
then resume from "Next Atomic Action" below without asking for confirmation 
(the sole named exception being an actual bare-metal Raspberry Pi 4 
target-validation step).

Do not stop to report between individual releases. Only stop when the
entire CPU Architecture milestone reaches 100% completion (final
release past Gate 5), or when an actual bare-metal validation step is
reached, or on a genuinely insurmountable blocker.

---

## MILESTONE MARKER: MOVE's own addressing-mode surface is 100%
complete (R0025-R0058). ADD's own addressing-mode surface is 100%
COMPLETE (R0059-R0086). **SUB's own addressing-mode surface is now
ALSO 100% COMPLETE (R0087-R0122)** — all TEN mechanisms (plain Address
Register Indirect, Postincrement, Predecrement, Displacement, Indexed,
Absolute Short, Absolute Long, PC-relative Displacement, PC-relative
Indexed, Immediate), every size each supports, both directions where
real hardware has one. **This is the THIRD of the CPU Architecture
milestone's own multi-mnemonic `<ea>` surfaces to close entirely.**
The next major phase is CMP/AND/OR/EOR's own `<ea>` support, starting
from Dn,Dn only (their own current state, inherited from the Dn,Dn
arithmetic/logical family established earlier in this milestone).

---

## Active Release

**R0100** — FROZEN (2026-08-14, commits `55cf8cc` feature + `5ef5470`
freeze). `SUB.L Dn,(d16,An)` — Displacement's own write-direction
mirror to R0099, mirroring ADD's own R0070 establishment pattern. Same
`0xF1F8` MASK shape; `MATCH = 0x91A8` (from `0x9190`, the established
`+0x18` ea-mode step). *** THREE FALLIBLE MEMORY OPERATIONS — A
GENUINELY NEW COUNT FOR SUB ***: extension-word read, then destination
read, then destination write, all at the extension-word-derived
effective address for the latter two. On ANY failure, `cpu` is
completely unmodified and `pc` is NOT advanced. In this project's own
flat Memory model, the destination read/write share one bounds check,
so a genuinely separate "read succeeds, write fails" scenario does not
exist (mirroring R0088's/R0093's/R0096's own equivalent finding). CCR
reuses R0088's own write-direction formula unchanged. No A7 exception.
25 new tests / 51 new checks (973 total in `test_cpu_sub`). ZERO
test-authoring bugs — all 25 tests passed on the FIRST full build/test
run. No new ADR (99th consecutive).

**MILESTONE: with R0100's own freeze, SUB's own Displacement mechanism
is COMPLETE at `.L` size, both directions — the FOURTH mechanism,
`.L`-complete, byte/word wave still outstanding.**

Between R0099 and R0100, Francesco requested an independent
architectural review of five proposed revisions to the CPU core (EA
abstraction, PC/transient-state separation, Memory API `const`
correctness, `set_nz_flags` size parameterization, CLR/NOT byte/word
completion) plus a proposed roadmap PAUSE. The review — grounded in
direct inspection of the actual codebase, ADR-0005, ADR-0006, the
Manifest, and the Roadmap, not just the proposal's own claims —
concluded: **REJECT the PAUSE**. Two items approved for opportunistic,
non-blocking scheduling (`const` correctness; CLR/NOT `.B`/`.W`
completion, which is ordinary ISA breadth, not debt remediation).
Three items deferred with named triggers, recorded below in the Known
Architectural Gaps Registry. Francesco confirmed: resume the SUB
`<ea>` sequence as planned, fold in the approved items whenever
opportune. R0100 proceeds unaffected.

**R0101** — FROZEN (2026-08-14, commits `928e8fb` feature + `0fbda48`
freeze). `SUB.B/W (d16,An),Dn` — Displacement's own byte/word
read-direction wave, mirroring ADD's own R0071 establishment pattern.
Same `0xF1F8` MASK shape; `MATCH = 0x9028` (byte, from R0089's own
`0x9010`) and `MATCH = 0x9068` (word, from R0089's own `0x9050`), the
established `+0x18` ea-mode step. Genuine narrow reads at the
extension-word-derived effective address, re-confirmed via Musashi.
CCR reuses SUB.B/W Dn,Dn's own R0014 formula. `pc += 4` at both sizes.
Two fallible operations per size (extension-word read, source read).
No A7 exception. 42 new tests / 84 new checks (1057 total in
`test_cpu_sub`). ONE test-authoring bug found and fixed during Gate 4
(destination/source operands swapped in the V/C overflow boundary
tests for both sizes — see
`releases/R0101_CPU_Sub_Displacement_Byte_Word/tests/README.md`). No
new ADR (100th consecutive).

**R0102** — FROZEN (2026-08-14, commits `76d137f` feature + `99a86dc`
freeze). `SUB.B/W Dn,(d16,An)` — Displacement's own byte/word
write-direction wave, mirroring ADD's own R0071 write-direction
counterpart. Same `0xF1F8` MASK shape; `MATCH = 0x9128` (byte, from
R0090's own `0x9110`) and `MATCH = 0x9168` (word, from R0090's own
`0x9150`), the established `+0x18` ea-mode step. Combines R0100's own
`.L`-size write-direction ordering (extension word first, then
read-modify-write) with R0090's own byte/word write-direction finding
(genuine narrow read-modify-write). CCR reuses R0090's own byte/word
write-direction formula. THREE fallible operations per size (extension
word read, destination read, destination write), identical count to
R0100's own `.L`-size finding. No A7 exception. 42 new tests / 86 new
checks (1143 total in `test_cpu_sub`). ZERO test-authoring bugs — all
42 tests passed on the FIRST full build/test run. No new ADR (101st
consecutive).

**MILESTONE: with R0102's own freeze, SUB's own Displacement mechanism
is 100% COMPLETE — all three sizes, both directions — the FOURTH of
SUB's own ten mechanisms to reach that state**, mirroring ADD's own
R0069-R0071 milestone exactly.

**R0103** — FROZEN (2026-08-14, commits `3bb6b60` feature + `d45b3e2`
freeze). CPU Memory API `const` Correctness — the first of the two
APPROVED architecture-review items. Changed `am_cpu_execute_instruction`
and every one of the 203 opcode handler signatures from
`const am_memory_t *memory` to `am_memory_t *memory`, removing all ~55
now-unnecessary `(am_memory_t *)memory` casts and their 27 accompanying
stale explanatory comment blocks. `am_cpu_reset`, `resolve_conditional_
branch`, and `resolve_dbcc` correctly kept `const` (verified by direct
inspection — they genuinely only read Memory). Pure signature refactor,
ZERO behavioral change: the full pre-existing test suite passed with
an IDENTICAL total check count (7016) before and after, no test file
modified — that unchanged count was itself the acceptance criterion.
No new ADR (mechanical API correctness fix, not an architectural
decision).

**R0104** — FROZEN (2026-08-14, commits `1be4d44` feature + `393d731`
freeze). `CLR.B`/`CLR.W`/`NOT.B`/`NOT.W` — the second and final
APPROVED architecture-review opportunistic item. Register-direct
byte/word forms of R0006's own `.L`-only `CLR`/`NOT`, using the same
two-sided partial-width idiom MOVE's own R0009 and ADD's own R0013
established. Same `0xFFF8` MASK shape; MATCH derived from the size
field: `CLR.B=0x4200`, `CLR.W=0x4240` (from `0x4280`); `NOT.B=0x4600`,
`NOT.W=0x4640` (from `0x4680`). CLR's own result is a fixed literal
zero at every width (no width-specific sign-extension needed); NOT's
own byte/word forms use genuine narrow complement plus sign-extension
for N. V/C unconditionally cleared, X unaffected, `pc += 2` at every
size (no extension words, no fallible operations — register-direct
addressing touches no Memory). 16 new tests / 86 new checks (7102
total across twenty suites). Two pre-existing R0006 regression tests
(asserting CLR.W/CLR.B/NOT.W/NOT.B were rejected as not-yet-
implemented) were found genuinely obsolete on the first verify run (4
failing checks) and updated in place to confirm correct decoding
instead. No new ADR (reclassified as ordinary ISA breadth, not
architectural debt).

**MILESTONE: both APPROVED architecture-review opportunistic items
(R0103, R0104) are now DONE.** SUB's own `<ea>` sequence resumes.

**R0105** — FROZEN (2026-08-14, commits `719cec6` feature + `f1685df`
freeze). `SUB.L (d8,An,Xn),Dn` — Indexed, the FIFTH of SUB's own ten
addressing-mode mechanisms, mirroring ADD's own R0072 establishment
pattern. Deliberately scoped to `.L` only, read direction only. Same
`0xF1F8` MASK shape; `MATCH = 0x90B0` (from `0x9090`, the established
`+0x20` ea-mode step). Reused the brief extension-word format
unchanged from MOVE's own R0041/ADD's own R0072 finding: bit 15 =
index type (Dn/An), bits 14-12 = index register, bit 11 = index size
(word/long), bits 7-0 = 8-bit signed displacement — effective address
= base + index(sign-extended per its own size bit) + displacement.
`read_address_register` reused for both the base AND the index role,
re-confirmed for SUB. TWO fallible Memory operations (extension word,
effective address). CCR reuses R0087's own plain-indirect formula. No
A7 exception on the base; the index CAN independently be A7. `pc +=
4`. 26 new tests / 49 new checks (1192 total in `test_cpu_sub`). ZERO
test-authoring bugs — all 26 tests passed on the FIRST full build/test
run. No new ADR (104th consecutive).

**R0106** — FROZEN (2026-08-14, commits `b831156` feature +
`f5e55ea` freeze). `SUB.L Dn,(d8,An,Xn)` — Indexed's own write-
direction mirror to R0105, mirroring ADD's own R0073 establishment
pattern. Same `0xF1F8` MASK shape; `MATCH = 0x91B0` (from `0x9190`,
R0088's own write-direction MATCH, via the established `+0x20`
ea-mode step). Combines R0088's own read-modify-write shape with
R0105's own brief-extension-word-first ordering — a data-flow-level
composition of two already-proven mechanisms, not a new subsystem
relationship. THREE fallible Memory operations (extension word,
destination read, destination write), identical count to R0100's own
`.L`-size write-direction finding; the shared-bounds-check "no
genuinely separate write-only failure" finding re-confirmed. CCR
reuses R0088's own write-direction formula. No A7 exception on the
base; the index CAN independently be A7, re-confirmed for the write
direction. `pc += 4`. 26 new tests / 57 new checks (1249 total in
`test_cpu_sub`). ZERO test-authoring bugs — all 26 tests passed on the
FIRST full build/test run. No new ADR (105th consecutive).

**MILESTONE: with R0106's own freeze, SUB's own Indexed mechanism is
100% COMPLETE at `.L` size, both directions — the FIFTH of SUB's own
ten mechanisms to reach that state at `.L`. Byte/word wave still
outstanding.**

**R0107** — FROZEN (2026-08-14, commits `c640820` feature +
`deafbb5` freeze). `SUB.B (d8,An,Xn),Dn` / `SUB.W (d8,An,Xn),Dn` —
Indexed's own byte/word second wave for the READ direction, mirroring
R0089's/R0092's/R0097's/R0101's own analogous byte/word waves for the
prior mechanisms. Same `0xF1F8` MASK shape; `MATCH = 0x9030` (byte,
from R0089's own `0x9010`) and `MATCH = 0x9070` (word, from R0089's
own `0x9050`), the established `+0x20` ea-mode step. Combines R0105's
own Indexed address-computation machinery with R0089's own narrow-read
finding — a data-flow-level composition of two already-proven
mechanisms. CCR reuses R0014's own SUB.B/W formula. TWO fallible
Memory operations per size (extension word, effective address). No A7
exception at either size, for either the base or the index register.
`pc += 4` at both sizes. NOTE ON RELEASE GRANULARITY: ADD's own R0074
bundled BOTH directions of Indexed's byte/word wave into one Release;
SUB's own established convention (consistently applied at every one
of the six prior mechanisms, R0087-R0102) instead splits every
byte/word wave into a separate read-direction and write-direction
Release — this Release follows SUB's own precedent, not ADD's
bundling shortcut. 48 new tests / 94 new checks (1343 total in
`test_cpu_sub`). ZERO test-authoring bugs — all 48 tests passed on
the FIRST full build/test run. No new ADR (106th consecutive).

**R0108** — FROZEN (2026-08-14, commits `4836636` feature +
`ec25227` freeze). `SUB.B Dn,(d8,An,Xn)` / `SUB.W Dn,(d8,An,Xn)` —
Indexed's own byte/word second wave for the WRITE direction, mirroring
R0090's/R0094's/R0098's/R0102's own analogous byte/word waves for the
prior mechanisms' own write direction. Same `0xF1F8` MASK shape;
`MATCH = 0x9130` (byte, from R0090's own `0x9110`) and `MATCH =
0x9170` (word, from R0090's own `0x9150`), the established `+0x20`
ea-mode step. Combines R0106's own extension-word-first read-modify-
write ordering with R0090's own narrow-width write-direction shape —
a data-flow-level composition of two already-proven mechanisms. CCR
reuses R0014's own SUB.B/W formula. THREE fallible Memory operations
per size (extension word, destination read, destination write),
identical count to R0106's own `.L`-size write-direction finding; the
shared-bounds-check "no genuinely separate write-only failure"
finding re-confirmed. No A7 exception at either size, for either the
base or the index register. `pc += 4` at both sizes. 46 new tests /
96 new checks (1439 total in `test_cpu_sub`). ZERO test-authoring
bugs — all 46 tests passed on the FIRST full build/test run. No new
ADR (107th consecutive).

**MAJOR MILESTONE: with R0108's own freeze, SUB's own Indexed
mechanism reaches 100% COMPLETION at all three sizes, both
directions (R0105-R0108) — the FIFTH of SUB's own ten addressing-mode
mechanisms to reach that state, mirroring ADD's own R0072-R0074
milestone (at a different release granularity — SUB splits every
byte/word wave into a separate read/write Release, unlike ADD's own
later-converged bundling).**

**R0109** — FROZEN (2026-08-14, commits `538bde3` feature +
`0a95acf` freeze). `SUB.L (xxx).W,Dn` — the SIXTH SUB addressing-mode
mechanism, Absolute Short, mirroring ADD's own R0075 establishment
pattern (itself mirroring MOVE's own R0045). Deliberately scoped to
`.L` only, read direction only. **A NEW MASK SHAPE**, re-verified
fresh rather than assumed to transfer from ADD's own R0075: mode
111's own low 3 bits are a FIXED sub-mode selector, not a wildcarded
register field. `AM_CPU_OPCODE_SUB_L_AW_DN_MASK = 0xF1FF`; `MATCH =
0x90B8` (opmode `010`, same as R0087, combined with ea-mode `111` and
sub-mode `000`). No `read_address_register` call at all — the first
SUB addressing-mode handler with zero register reads for its own
address computation. A7 aliasing NOT APPLICABLE (no register operand
at all — a third distinct reason for A7-independence). TWO fallible
Memory reads (extension word, effective address). CCR reuses R0087's
own plain-indirect formula. `pc += 4`. 22 new tests / 44 new checks
(1483 total in `test_cpu_sub`). ZERO test-authoring bugs — all 22
tests passed on the FIRST full build/test run. No new ADR (108th
consecutive).

**R0110** — FROZEN (2026-08-14, commits `349d0d6` feature +
`898e5c0` freeze). `SUB.L Dn,(xxx).W` — Absolute Short's own write-
direction mirror to R0109, mirroring ADD's own R0076 establishment
pattern. Same MASK shape as R0109 (`0xF1FF`, not MOVE's own two-field
write-direction shape, re-verified fresh); `MATCH = 0x91B8` (from
R0109's own `0x90B8` via the established `+0x100` opmode step).
Combines R0100's own extension-word-first read-modify-write ordering
with R0109's own no-base-register address computation. THREE fallible
Memory operations (extension word, destination read, destination
write). No `read_address_register` call at all. A7 aliasing NOT
APPLICABLE (no register operand at all). CCR reuses R0088's own
write-direction formula. `pc += 4`. 22 new tests / 46 new checks
(1529 total in `test_cpu_sub`). ZERO test-authoring bugs — all 22
tests passed on the FIRST full build/test run. No new ADR (109th
consecutive).

**MILESTONE: with R0110's own freeze, SUB's own Absolute Short
mechanism is COMPLETE at `.L` size, both directions — the SIXTH
mechanism, `.L`-complete, byte/word wave still outstanding.**

**R0111** — FROZEN (2026-08-14, commits `efd76fc` feature +
`f92a337` freeze). `SUB.B (xxx).W,Dn` / `SUB.W (xxx).W,Dn` — Absolute
Short's own byte/word second wave for the READ direction, mirroring
R0089's/R0092's/R0097's/R0101's/R0107's own analogous byte/word waves
for the prior five mechanisms. Same `0xF1FF` MASK shape; `MATCH =
0x9038` (byte, from R0109's own `0x90B8` minus the opmode `010`'s own
`0x80` contribution) and `MATCH = 0x9078` (word, `+0x40`). No register
operand at all, no A7 involvement at either size. Genuine narrow
reads. TWO fallible Memory operations per size (extension word,
effective address). CCR reuses R0014's own SUB.B/W formula. `pc += 4`
at both sizes. 38 new tests / 72 new checks (1601 total in
`test_cpu_sub`). ZERO test-authoring bugs — all 38 tests passed on
the FIRST full build/test run. No new ADR (110th consecutive).

**R0112** — FROZEN (2026-08-14, commits `7af9df5` feature +
`270c275` freeze). `SUB.B Dn,(xxx).W` / `SUB.W Dn,(xxx).W` — Absolute
Short's own byte/word second wave for the WRITE direction, mirroring
R0090's/R0094's/R0098's/R0102's/R0108's own analogous byte/word waves
for the prior mechanisms' own write direction. Same `0xF1FF` MASK
shape; `MATCH = 0x9138` (byte, from R0110's own `0x91B8`) and `MATCH =
0x9178` (word), the established opmode-weight arithmetic. Combines
R0110's own extension-word-first read-modify-write ordering (no base
register at all) with R0090's own narrow-width write-direction shape.
THREE fallible Memory operations per size (extension word, destination
read, destination write); the shared-bounds-check "no genuinely
separate write-only failure" finding re-confirmed. No register operand
at all, no A7 involvement whatsoever. CCR reuses R0014's own SUB.B/W
formula. `pc += 4` at both sizes. 40 new tests / 82 new checks (1683
total in `test_cpu_sub`). ZERO test-authoring bugs — all 40 tests
passed on the FIRST full build/test run. No new ADR (111th
consecutive).

**MAJOR MILESTONE: with R0112's own freeze, SUB's own Absolute Short
mechanism reaches 100% COMPLETION at all three sizes, both
directions (R0109-R0112) — the SIXTH of SUB's own ten addressing-mode
mechanisms to reach that state, mirroring ADD's own R0075-R0077
milestone.**

**R0113** — FROZEN (2026-08-14, commits `1b55876` feature +
`58b3832` freeze). `SUB.L (xxx).L,Dn` — the SEVENTH SUB addressing-
mode mechanism, Absolute Long, mirroring ADD's own R0078 establishment
pattern (itself mirroring MOVE's own R0049). Deliberately scoped to
`.L` only, read direction only. Same `0xF1FF` MASK shape as R0109;
`MATCH = 0x90B9` (from R0109's own `0x90B8`, flipping bit 0 to select
sub-mode `001`). Re-verified fresh (not assumed): only TWO fallible
Memory operations, not three — the 32-bit absolute address is read
with a SINGLE `am_memory_read32` call at `pc+2`, no sign-extension
needed (already full-width, unlike Absolute Short's own 16-bit value).
`pc += 6` — a NEW advancement amount for SUB, never used before in
SUB's own history. A7 aliasing NOT APPLICABLE (no register operand at
all). CCR reuses R0087's own plain-indirect formula. 20 new tests / 38
new checks (1721 total in `test_cpu_sub`). ONE test-authoring bug
found and fixed during Gate 4 (Memory's own fixed subtrahend and D0's
own accumulator starting value swapped in the `repeated_n_times`
test — caught by 1 failing check on the first verify run, fixed to
match R0109's own precedent). No new ADR (112th consecutive).

**R0114** — FROZEN (2026-08-14, commits `9bee4d7` feature +
`f4092cc` freeze). `SUB.L Dn,(xxx).L` — Absolute Long's own write-
direction mirror to R0113, mirroring ADD's own R0079 establishment
pattern. Same `0xF1FF` MASK shape as R0113; `MATCH = 0x91B9` (from
R0113's own `0x90B9` via the established `+0x100` opmode step).
Combines R0110's own extension-word-first read-modify-write ordering
(no base register) with R0113's own single-32-bit-read address
formula (no sign-extension). THREE fallible Memory operations (address
word, destination read, destination write), the SAME count R0110's
own Absolute-Short-write mechanism used. A7 aliasing NOT APPLICABLE.
CCR reuses R0088's own write-direction formula. `pc += 6`. 22 new
tests / 42 new checks (1763 total in `test_cpu_sub`). ZERO
test-authoring bugs — all 22 tests passed on the FIRST full build/test
run. No new ADR (113th consecutive).

**MILESTONE: with R0114's own freeze, SUB's own Absolute Long
mechanism is COMPLETE at `.L` size, both directions — the SEVENTH
mechanism, `.L`-complete, byte/word wave still outstanding.**

**R0115** — FROZEN (2026-08-14, commits `72db9a5` feature +
`3268ab2` freeze). `SUB.B (xxx).L,Dn` / `SUB.W (xxx).L,Dn` — Absolute
Long's own byte/word second wave for the READ direction, mirroring
R0089's/R0092's/R0097's/R0101's/R0107's/R0111's own analogous byte/
word waves for the prior six mechanisms. Same `0xF1FF` MASK shape;
`MATCH = 0x9039` (byte, from R0113's own `0x90B9`) and `MATCH =
0x9079` (word), the established opmode-weight arithmetic, cross-
checked against R0114's own write-direction MATCH. No register operand
at all, no A7 involvement. Genuine narrow reads. TWO fallible Memory
operations per size (address word, effective address). CCR reuses
R0014's own SUB.B/W formula. `pc += 6` at both sizes. 28 new tests /
50 new checks (1813 total in `test_cpu_sub`). ZERO test-authoring
bugs — all 28 tests passed on the FIRST full build/test run. No new
ADR (114th consecutive).

**R0116** — FROZEN (2026-08-14, commits `acacc78` feature +
`6b18ca9` freeze). `SUB.B Dn,(xxx).L` / `SUB.W Dn,(xxx).L` — Absolute
Long's own byte/word second wave for the WRITE direction, mirroring
R0090's/R0094's/R0098's/R0102's/R0108's/R0112's own analogous byte/
word waves for the prior mechanisms' own write direction. Same
`0xF1FF` MASK shape; `MATCH = 0x9139` (byte, from R0114's own
`0x91B9`) and `MATCH = 0x9179` (word), the established opmode-weight
arithmetic. Combines R0114's own address-word-first read-modify-write
ordering (no base register) with R0090's own narrow-width write-
direction shape. No register operand at all, no A7 involvement. CCR
reuses R0014's own SUB.B/W formula. `pc += 6` at both sizes. 24 new
tests / 42 new checks (1855 total in `test_cpu_sub`). ZERO
test-authoring bugs — all 24 tests passed on the FIRST full build/test
run. No new ADR (115th consecutive).

**MAJOR MILESTONE: with R0116's own freeze, SUB's own Absolute Long
mechanism reaches 100% COMPLETION at all three sizes, both directions
(R0113-R0116) — the SEVENTH of SUB's own ten addressing-mode
mechanisms to reach that state, mirroring ADD's own R0078-R0080
milestone.**

**R0117** — FROZEN (2026-08-14, commits `57fa2bc` feature +
`6dc4db4` freeze). `SUB.L (d16,PC),Dn` — the EIGHTH SUB addressing-
mode mechanism, PC-relative Displacement, mirroring ADD's own R0081
establishment pattern (itself mirroring MOVE's own R0053). Same
`0xF1FF` MASK shape as Absolute Short/Long; `MATCH = 0x90BA` (sub-mode
`010`). Base = `cpu->pc + 2` (the address of the extension word
itself) — no `read_address_register` call at all, a genuinely new
register role for SUB. **INDEPENDENTLY RE-CONFIRMED FOR SUB (not
merely assumed from ADD/MOVE): NO WRITE DIRECTION exists** — direct
inspection of the cached Musashi source's own `sub 32 re .` row shows
allowed-ea legend `A+-DXWL...`, omitting the `d`/`x`/`I` letters
present in the read-direction row's own legend. TWO fallible Memory
operations (extension word, effective address). CCR reuses R0087's
own plain-indirect formula. `pc += 4`. A7 aliasing NOT APPLICABLE (no
An/Dn register operand at all). 20 new tests / 35 new checks (1890
total in `test_cpu_sub`). ONE test-authoring bug found and fixed
during Gate 4 (D1/Memory operand roles swapped in the
`v_set_c_set_positive_minus_negative_overflow` test — caught by 2
failing checks, fixed to match R0113's own precedent). No new ADR
(116th consecutive).

**R0118** — FROZEN (2026-08-14, commits `356f389` feature +
`3eac14b` freeze). `SUB.B/W (d16,PC),Dn` — PC-relative Displacement's
own byte/word wave, its own only direction, mirroring ADD's own R0082
establishment pattern at the identical mechanism. Same `0xF1FF` MASK
shape as R0117; `MATCH = 0x903A` (byte, from R0117's own `0x90BA`
minus the `010` opmode's own `0x80` contribution), `MATCH = 0x907A`
(word, minus `0x40`) — cross-checked against ADD's own identical
opmode-substitution step (`0xD03A`/`0xD07A`) and the cached Musashi
source. Base formula unchanged from R0117's own `.L` finding
(`cpu->pc + 2`). TWO fallible Memory operations per size. CCR reuses
R0014's own SUB.B/W formula. `pc += 4` at both sizes. **RELEASE
GRANULARITY**: byte and word bundled into ONE Release (no write
direction to split against), mirroring ADD's own R0082 at the
identical mechanism — NOT SUB's own R0100 (a write-direction release,
an incorrect citation caught and corrected during this Release's own
Gate 0). 34 new tests / 66 new checks (1956 total in `test_cpu_sub`).
ZERO test-authoring bugs — all 34 new tests passed on the first full
build/test run. No new ADR (117th consecutive). *** MAJOR MILESTONE:
WITH R0118's OWN FREEZE, SUB's OWN PC-RELATIVE DISPLACEMENT MECHANISM
REACHES 100% COMPLETION at all three sizes, its own only direction —
the EIGHTH of SUB's own ten addressing-mode mechanisms to reach that
state, mirroring ADD's own R0081-R0082 milestone. SUB's own
addressing-mode surface is now 80% complete (eight of ten
mechanisms). ***

**R0119** — FROZEN (2026-08-14, commits `ccda7c3` feature +
`863e23e` freeze). `SUB.L (d8,PC,Xn),Dn` — the NINTH SUB
addressing-mode mechanism, PC-relative Indexed, mirroring ADD's own
R0083 establishment pattern (itself mirroring MOVE's own R0055). Same
`0xF1FF` MASK shape as R0117/R0118; `MATCH = 0x90BB` (from R0117's own
`0x90BA`, the sub-mode-increments-by-1 arithmetic already confirmed
across the MOVE/ADD mnemonic boundaries). Combines R0105's own
index-decode machinery (index register type/number/W-L-size bit,
8-bit displacement, all from one brief extension word) with R0117's
own `cpu->pc + 2` base machinery — the first SUB mechanism to combine
"no register base" with "a real register index" in one handler.
**INDEPENDENTLY RE-CONFIRMED FOR SUB (not merely assumed from
ADD/MOVE): NO WRITE DIRECTION exists** — direct inspection of the
cached Musashi source's own `sub 32 re .` row shows allowed-ea legend
`A+-DXWL...`, omitting the `x` letter present in the read-direction
row's own legend. TWO fallible Memory operations (extension word,
effective address). CCR reuses R0087's own plain-indirect formula.
`pc += 4`. A7 aliasing NOT APPLICABLE to the base (no base register at
all) but APPLICABLE to the index role (reused from R0105, correctly
aliases usp/ssp per privilege mode). 18 new tests / 36 new checks
(1992 total in `test_cpu_sub`). ZERO test-authoring bugs — all 18 new
tests passed on the first full build/test run. No new ADR (118th
consecutive). *** WITH R0119's OWN FREEZE, SUB's OWN NINTH
ADDRESSING-MODE MECHANISM (PC-relative Indexed) IS ESTABLISHED at `.L`
size, its own only direction — SUB's own addressing-mode surface is
now 90% complete by mechanism count (byte/word wave still outstanding
for this mechanism, plus Immediate remaining entirely). ***

**R0120** — FROZEN (2026-08-14, commits `3911753` feature +
`c54e325` freeze). `SUB.B/W (d8,PC,Xn),Dn` — PC-relative Indexed's own
byte/word wave, its own only direction, mirroring ADD's own R0084
establishment pattern at the identical mechanism. Same `0xF1FF` MASK
shape as R0119; `MATCH = 0x903B` (byte, from R0119's own `0x90BB`
minus the `010` opmode's own `0x80` contribution), `MATCH = 0x907B`
(word, minus `0x40`) — cross-checked against ADD's own identical
opmode-substitution step (`0xD03B`/`0xD07B`) and the cached Musashi
source. Base/index-decode formulas unchanged from R0119's own `.L`
finding. TWO fallible Memory operations per size. CCR reuses R0014's
own SUB.B/W formula. `pc += 4` at both sizes. A7 aliasing NOT
APPLICABLE to the base at either size, APPLICABLE to the index role
(reused from R0105/R0119). **RELEASE GRANULARITY**: byte and word
bundled into ONE Release (no write direction to split against),
mirroring ADD's own R0084 and SUB's own R0118 precedent at the
sibling PC-relative mechanism. 26 new tests / 51 new checks (2043
total in `test_cpu_sub`). ZERO test-authoring bugs — all 26 new tests
passed on the first full build/test run. No new ADR (119th
consecutive). *** MAJOR MILESTONE: WITH R0120's OWN FREEZE, SUB's OWN
PC-RELATIVE INDEXED MECHANISM REACHES 100% COMPLETION at all three
sizes, its own only direction — the NINTH of SUB's own ten
addressing-mode mechanisms to reach that state, mirroring ADD's own
R0083-R0084 milestone. SUB's own addressing-mode surface is now 90%
complete (nine of ten mechanisms) — only Immediate remains. ***

**R0121** — FROZEN (2026-08-14, commits `42a516b` feature +
`2a68fcb` freeze). `SUB.L #imm,Dn` — the TENTH AND FINAL SUB
addressing-mode mechanism, Immediate, mirroring ADD's own R0085
establishment pattern (itself mirroring MOVE's own R0057). Same
`0xF1FF` MASK shape as R0119/R0120; `MATCH = 0x90BC` (from R0119's own
`0x90BB`, continuing the sub-mode-increments-by-1 arithmetic, the
SIXTH successive confirmation at the MOVE/ADD/SUB mnemonic
boundaries). No effective address at all — the extension words
themselves ARE the operand's own value, reused directly from ADD's own
R0085/MOVE's own R0057 finding. A single `am_memory_read32` call at
`cpu->pc + 2` reads the full 32-bit immediate value directly — the
FIRST SUB handler with only ONE fallible Memory operation total.
**INDEPENDENTLY RE-CONFIRMED FOR SUB (not merely assumed from
ADD/MOVE): NO WRITE DIRECTION exists, FOR A DIFFERENT REASON THAN THE
PC-RELATIVE FAMILY** — direct inspection of the cached Musashi
source's own `sub 32 re .` row shows allowed-ea legend `A+-DXWL...`,
with no uppercase `I` letter: an immediate value has no address at all
to write back to, not even by hardware-convention prohibition — it is
not semantically well-formed as a destination. CCR reuses R0087's own
plain-indirect formula. `pc += 6`. A7 aliasing NOT APPLICABLE — no
register operand of ANY role whatsoever. 20 new tests / 36 new checks
(2079 total in `test_cpu_sub`) — SUB's own largest non-collision proof
yet, checking against all nine prior mechanisms plus Dn,Dn and SUBA.
ZERO test-authoring bugs — all 20 new tests passed on the first full
build/test run. No new ADR (120th consecutive). *** WITH R0121's OWN
FREEZE, SUB's OWN ADDRESSING-MODE COVERAGE IS COMPLETE AT `.L` SIZE FOR
ALL TEN MECHANISMS — only the byte/word Immediate wave remains before
SUB's own addressing-mode surface is 100% closed. ***

**R0122** — FROZEN (2026-08-18, commits `ad8720e` feature + `694f70f`
freeze). `SUB.B/W #imm,Dn` — Immediate's own byte/word wave, its own
only direction, mirroring ADD's own R0086 establishment pattern at the
identical mechanism. Same `0xF1FF` MASK shape as R0121; `MATCH =
0x903C` (byte, from R0121's own `0x90BC` minus the `010` opmode's own
`0x80` contribution), `MATCH = 0x907C` (word, minus `0x40`) —
cross-checked against ADD's own identical opmode-substitution step
(`0xD03C`/`0xD07C`) and the cached Musashi source. The byte-size
extension word is STILL read as a FULL 16-bit `am_memory_read16` and
masked to the low 8 bits (never a direct 8-bit read), reused from
ADD's own R0086/MOVE's own R0058 finding. `pc += 4` at both sizes (ONE
extension word, genuinely different from `.L`'s own `pc += 6`). ONE
fallible Memory operation at each size (the immediate read itself), no
"effective address read failure" category, reused unchanged from
R0121's own finding. CCR reuses R0014's own SUB.B/W formula. A7
aliasing does not arise at all — no register operand of any role
whatsoever, not even an index. **RELEASE GRANULARITY**: byte and word
bundled into ONE Release (no write direction to split against),
mirroring ADD's own R0086 and SUB's own R0118/R0120 precedent at the
sibling PC-relative mechanisms. 26 new tests / 49 new checks (2128
total in `test_cpu_sub`). ZERO test-authoring bugs — all 26 new tests
passed on the first full build/test run. No new ADR (121st
consecutive). *** MAJOR MILESTONE: WITH R0122's OWN FREEZE, SUB's OWN
ADDRESSING-MODE SURFACE REACHES 100% COMPLETION — ALL TEN MECHANISMS,
EVERY SIZE, EVERY DIRECTION THAT EXISTS ON REAL HARDWARE. This is the
THIRD of the CPU Architecture milestone's own multi-mnemonic `<ea>`
surfaces to close entirely, after MOVE's own (R0025-R0058) and ADD's
own (R0059-R0086). ***

Open Gate 0 for **R0123**: with SUB's own addressing-mode surface now
100% complete, the next major phase is the next mnemonic in this
family — CMP, AND, OR, or EOR — chosen fresh by that transition's own
Gate 0. Key research questions this transition must resolve, not
assume: CMP's own write-direction absence should be confirmed via
Musashi's own table BEFORE any CMP `<ea>` code is written, since it
changes that mnemonic's entire addressing-mode matrix shape from the
start (no "write" Release needed at any mechanism, if confirmed); this
is also the recommended moment to revisit the deferred EA abstraction
(`am_cpu_ea_resolve`) per the architecture review's own named trigger
(see Known Architectural Gaps Registry below) — by now every
address-computation formula is a fully retired question (proven by
MOVE/ADD/SUB across three complete surfaces), so the redundant
per-mnemonic verification's own bug-catching value is much reduced;
the MASK/MATCH derivation scheme (modes 2-6: `0xF1F8`, mode 111:
`0xF1FF` with sub-mode incrementing by 1 per sub-form) is expected to
hold, but each mnemonic's own opcode-class top nibble/opmode
assignment must be freshly derived from the Motorola PRM/Musashi
source, never assumed to match ADD's/SUB's own numeric values.

## *** MILESTONE STOP CONDITION REACHED (2026-08-18): R0123, CPU
Bare-Metal Bring-Up ***

Immediately after R0122's own freeze, Francesco reported that his
Raspberry Pi 4 Model B Rev. 1.5 (1GB RAM) reference hardware has
physically arrived and been tested, and requested a Release dedicated
exclusively to bare-metal bring-up on it, with initial debug/test
output over PL011 UART0. Reaching real target hardware is the named
stop condition in this milestone's own COMPREHENSIVE AUTONOMY grant
("an actual bare-metal Raspberry Pi 4 validation step is reached") —
the autonomous R0123→R0124 SUB-surface-complete→CMP/AND/OR/EOR
transition that would otherwise have proceeded unattended was paused
here, and R0123 itself was planned and executed with direct, explicit
confirmation from Francesco at each open architectural decision
(release numbering/framing, UART TX+RX observable-result scope,
toolchain identity), not autonomously — consistent with how every
other genuinely architectural decision in this project has always
required his review, not just the CPU `<ea>` mechanical-extension
work the autonomy grant covers.

**R0123** — commits `8094798` (feature) + `fbb0ea7` (docs). `src/hal/rpi4/`
boots the Pi 4 (BCM2711) to a known state at physical address `0x80000`
(core 0 only; cores 1-3 independently parked via `MPIDR_EL1`, not
merely relying on the firmware's own undocumented spin-table parking —
Manifest Sec 4.6 "No Magic"), zeroes `.bss` in assembly before any C
code runs, and brings up PL011 UART0 (GPIO14/15 → ALT0, BCM2711's own
direct 2-bit-per-pin pull-control register rather than the older
GPPUD/GPPUDCLK0 sequence, 115200 8N1 via `IBRD=26`/`FBRD=3` against a
48 MHz `UARTCLK` pinned explicitly through `config.txt`'s own
`init_uart_clock=48000000`) for polled TX+RX. **NEW ADR REQUIRED —
ADR-0008** (Bare-Metal Bootstrap Directory Boundary, Full HAL Interface
Deferred), the first new ADR since ADR-0007/R0007 and the first
architectural decision of any kind since R0006 — establishes
`src/hal/rpi4/` as the project's first real HAL boundary, mirroring
ADR-0004's own reasoning to defer the full abstract HAL interface
(host-side mock + target-side real implementation duality) until a
real emulation-core consumer exists. The bare-metal build is a fully
INDEPENDENT CMake project (`src/hal/rpi4/CMakeLists.txt`, configured
via `tools/rpi4-baremetal.toolchain.cmake`, built in a separate
`build-rpi4/` directory) — the root `CMakeLists.txt` has ZERO DIFF, and
the pre-existing 8073-check host-side `verify` pipeline is completely
unaffected. `tests/check_no_dynamic_allocation.sh` extended to also
scan `src/hal/` (one pre-existing file touched, small and well-scoped).
Host-Side Automated Validation (`tools/check_rpi4_boot_image.sh`, a
static ELF/objdump inspection since a freestanding target has no C
library to run the usual `CHECK()` harness in) confirms: ELF entry
point exactly `0x80000`; no floating-point/SIMD instruction anywhere in
the disassembly (the whole build is compiled `-mgeneral-regs-only`, and
this check independently re-confirms the compiler flag rather than
trusting it alone); `kernel8.img` a sane 778 bytes. Disassembly/`nm`
sanity check separately confirmed `_stack_top` = `__bss_end + 0x4000`
and `kernel_main` correctly reached.

**Bare-Metal Target Validation was APPLICABLE for the FIRST TIME in
this project's history** (R0001-R0122 were all `NOT_APPLICABLE.md`),
and Francesco performed it directly on the physical Raspberry Pi 4
Model B Rev. 1.5 on 2026-08-18: flashed the SD card with this
Release's own `kernel8.img`+`config.txt`, wired the UART adapter to
GPIO14/15/GND at 115200 8N1, powered on — the banner appeared and
typed characters echoed back correctly. **PASS, recorded in
`releases/R0123_CPU_Bare_Metal_Bring_Up/target/validation_report_template.md`.**

## *** MAJOR MILESTONE: FIRST-EVER SUCCESSFUL BARE-METAL TARGET
VALIDATION (R0123, 2026-08-18) ***

R0123 is FROZEN — commits `8094798`/`fbb0ea7` (feature+docs, Host-Side
complete), `2566ca4` (in-progress state), `6ffe666` (freeze, Target-Side
PASS recorded). This closes out the CPU Architecture milestone's own
named autonomy stop condition cleanly: the Raspberry Pi 4 reference
platform is now a PROVEN, WORKING target — boot, `.bss` clearing,
core-parking, and PL011 UART0 (both directions) are all independently
confirmed correct on real hardware, not just in host-side static
analysis. `src/hal/rpi4/` and ADR-0008 stand as the project's first
real HAL boundary, ready to receive whatever platform service a future
Custom Chipset/Machine Timing Release needs first (per ADR-0008's own
Future Implications).

**With R0123 now frozen, the COMPREHENSIVE AUTONOMY grant for the CPU
Architecture milestone resumed**, and R0124 opened CMP's own `<ea>`
support the same day.

**R0124** — FROZEN (2026-08-18, commits `21740c3` feature + `aa9aec2`
freeze). `CMP.L (An),Dn` — the FIRST of CMP's own `<ea>` mechanisms,
mirroring ADD's own R0059/SUB's own R0087 establishment pattern. Same
`0xF1F8` MASK shape; `MATCH = 0xB090` (from CMP.L Dn,Dn's own `0xB080`,
the established `+0x10` ea-mode step). Reuses MOVE's own plain Address
Register Indirect address-computation machinery combined with CMP.L
Dn,Dn's own R0012 CCR formula. *** KEY STRUCTURAL FACT, independently
confirmed via direct inspection of the cached Musashi opcode-table
source rather than assumed by analogy: CMP HAS NO WRITE DIRECTION AT
ANY MECHANISM, EVER *** — every `M68KMAKE_OP(cmp, ...)` row uses
direction `.` (flags only), no `re` row exists for CMP at any size.
AND's and OR's own future write directions were independently
confirmed in the same pass to be read-modify-write (matching ADD/SUB),
for forward planning. X is confirmed never touched (Musashi's own
`cmp, 32, ., .` handler sets only N/Z/V/C). The computed comparison is
never stored anywhere (not to Dn, not to the address register) - CMP's
own defining "compute but discard" shape, reused unchanged from R0012.
A7 aliasing applicable to the source (reused from SUB's own R0087
finding). `pc += 2`. 20 new tests / 39 new checks (155 total in
`test_cpu_cmp`). ZERO test-authoring bugs - all 20 new tests passed on
the FIRST full build/test run. No new ADR (1st of a fresh streak,
R0123's own ADR-0008 having reset the count).

**R0125** — FROZEN (2026-08-18, commits `b56c626` feature + `3feb52c`
freeze). `CMP.B/W (An),Dn` — Address Register Indirect's own byte/word
wave, CMP's own only direction at this mechanism, mirroring ADD's own
R0061/SUB's own R0089 read-direction pattern. Same `0xF1F8` MASK shape
as R0124; `MATCH = 0xB010` (byte, from CMP.B Dn,Dn's own `0xB000`) and
`MATCH = 0xB050` (word, from CMP.W Dn,Dn's own `0xB040`), the
established mode-2-6 `+0x10` step. Combines SUB's own R0089 narrow-read
address-computation shape with CMP's own compute-but-never-store,
X-never-touched CCR shape (R0012/R0015/R0124), both re-confirmed
unchanged at narrower width. **RELEASE GRANULARITY**: byte and word
bundled into ONE Release as a STRUCTURAL GUARANTEE (not a judgment call
the way it was for ADD/SUB) — R0124's own Gate 0 already confirmed CMP
has no write direction at any mechanism, ever, so this bundling will
hold at every one of CMP's own remaining nine mechanisms too. A7
aliasing applicable to the source at both sizes. `pc += 2` at both
sizes. 41 new tests / 73 new checks (228 total in `test_cpu_cmp`).
ZERO test-authoring bugs - all 41 new tests passed on the FIRST full
build/test run. No new ADR (2nd of the fresh streak). *** MILESTONE:
WITH R0125's OWN FREEZE, CMP's OWN ADDRESS REGISTER INDIRECT MECHANISM
REACHES 100% COMPLETION — the FIRST of CMP's own ten addressing-mode
mechanisms to do so. ***

**R0126** — FROZEN (2026-08-18, commits `5b33bb9` feature + `2164622`
freeze). `CMP.L (An)+,Dn` — CMP's own SECOND addressing-mode mechanism,
Postincrement, mirroring ADD's own R0063/SUB's own R0091 establishment
pattern. Same `0xF1F8` MASK shape; `MATCH = 0xB098` (from R0124's own
`0xB090`, the established `+0x08` mode step, `010`→`011`). Reuses
SUB's own R0091 Postincrement address-computation shape (read at the
pre-increment address, THEN increment `An` by 4) combined with CMP's
own compute-but-never-store, X-never-touched CCR shape. TWO
INDEPENDENT FACTS re-confirmed: the comparison result is never stored,
but `An` IS incremented unconditionally on success (not incremented on
a failed read) — the address-register side effect is completely
independent of CMP's own "never store" property, which applies only to
the comparison result itself. A7 aliasing applicable, increment reaches
usp/ssp itself. `pc += 2`. 22 new tests / 43 new checks (271 total in
`test_cpu_cmp`). ZERO test-authoring bugs - all 22 new tests passed on
the FIRST full build/test run. No new ADR (3rd of the fresh streak).

**R0127** — FROZEN (2026-08-18, commits `d00dd80` feature + `c64406e`
freeze). `CMP.B/W (An)+,Dn` — Postincrement's own byte/word wave,
CMP's own only direction at this mechanism, mirroring ADD's own R0065/
SUB's own R0092 read-direction pattern. Same `0xF1F8` MASK shape as
R0126; `MATCH = 0xB018` (byte)/`0xB058` (word) via the established
opmode step. Combines SUB's own R0092 narrow-read Postincrement
address-computation shape (including the `postincrement_byte_amount()`
A7 stack-alignment exception at byte size) with CMP's own
compute-but-never-store, X-never-touched CCR shape. Byte and word
bundled as a structural guarantee. `pc += 2` at both sizes. 39 new
tests / 77 new checks (348 total in `test_cpu_cmp`). ZERO
test-authoring bugs - all 39 new tests passed on the FIRST full
build/test run. No new ADR (4th of the fresh streak). *** MILESTONE:
WITH R0127's OWN FREEZE, CMP's OWN POSTINCREMENT MECHANISM REACHES
100% COMPLETION — the SECOND of CMP's own ten addressing-mode
mechanisms to do so. ***

**R0128** — FROZEN (2026-08-18, commits `f8d01d9` feature + `b4f2963`
freeze). `CMP.L -(An),Dn` — CMP's own THIRD addressing-mode mechanism,
Predecrement, mirroring ADD's own R0066/SUB's own R0095 establishment
pattern. Same `0xF1F8` MASK shape; `MATCH = 0xB0A0` (from R0126's own
`0xB098`, the established `+0x08` mode step, `011`→`100`). Reuses
SUB's own R0095 Predecrement address-computation shape (decrement
computed first into a local, read at the NEW address, `An` write
committed ONLY on a successful read — the opposite ordering from
Postincrement's own read-then-modify, independently re-confirmed not
assumed symmetric) combined with CMP's own compute-but-never-store,
X-never-touched CCR shape. A7 aliasing applicable, decrement reaches
usp/ssp itself. `pc += 2`. 22 new tests / 43 new checks (391 total in
`test_cpu_cmp`). ZERO test-authoring bugs - all 22 new tests passed on
the FIRST full build/test run. No new ADR (5th of the fresh streak).

**R0129** — FROZEN (2026-08-18, commits `a8d7ffc` feature + `d097f65`
freeze). `CMP.B/W -(An),Dn` — Predecrement's own byte/word wave, CMP's
own only direction at this mechanism, mirroring ADD's own
R0067-R0068/SUB's own R0097 read-direction pattern. Same `0xF1F8` MASK
shape as R0128; `MATCH = 0xB020` (byte)/`0xB060` (word) via the
established opmode step. Combines SUB's own R0097 narrow-read
Predecrement address-computation shape (including the
`predecrement_byte_amount()` A7 stack-alignment exception) with CMP's
own compute-but-never-store, X-never-touched CCR shape. Byte and word
bundled as a structural guarantee. `pc += 2` at both sizes. 39 new
tests / 77 new checks (468 total in `test_cpu_cmp`). ZERO
test-authoring bugs. No new ADR (6th of the fresh streak). *** MAJOR
MILESTONE: WITH R0129's OWN FREEZE, CMP's OWN PREDECREMENT MECHANISM
REACHES 100% COMPLETION — the THIRD of CMP's own ten addressing-mode
mechanisms to do so. ***

**R0130** — FROZEN (2026-08-18, commits `4393f07` feature + `cd3e833`
freeze). `CMP.L (d16,An),Dn` — CMP's own FOURTH addressing-mode
mechanism, Displacement, mirroring ADD's own R0069/SUB's own R0099
establishment pattern. Same `0xF1F8` MASK shape; `MATCH = 0xB0A8` (from
`0xB090`, the established `+0x18` ea-mode step). *** FIRST CMP
MECHANISM WITH AN EXTENSION WORD, `pc += 4` for the first time; FIRST
WITH TWO FALLIBLE OPERATIONS *** (extension word, then effective
address) — a genuinely new failure shape, on either failure nothing
commits. Reuses MOVE's own R0037/SUB's own R0099 Displacement
address-computation shape (extension-word-first ordering, sign
extension) combined with CMP's own compute-but-never-store,
X-never-touched CCR shape. No A7 exception (no auto-modify side
effect). 26 new tests / 47 new checks (515 total in `test_cpu_cmp`).
ZERO test-authoring bugs. No new ADR (7th of the fresh streak).

**R0131** — FROZEN (2026-08-18, commits `0b75638` feature + `c482d99`
freeze). `CMP.B/W (d16,An),Dn` — Displacement's own byte/word wave,
CMP's own only direction at this mechanism, mirroring ADD's own
R0071/SUB's own R0101 read-direction pattern. Same `0xF1F8` MASK shape
as R0130; `MATCH = 0xB028` (byte)/`0xB068` (word) via the established
opmode step. Combines SUB's own R0101 narrow-read Displacement
address-computation shape (extension-word-first, sign extension, TWO
fallible reads per size) with CMP's own compute-but-never-store,
X-never-touched CCR shape. No A7 exception. Byte and word bundled as a
structural guarantee. `pc += 4` at both sizes. 36 new tests / 67 new
checks (582 total in `test_cpu_cmp`). ZERO test-authoring bugs. No new
ADR (8th of the fresh streak). *** MAJOR MILESTONE: WITH R0131's OWN
FREEZE, CMP's OWN DISPLACEMENT MECHANISM REACHES 100% COMPLETION — the
FOURTH of CMP's own ten addressing-mode mechanisms to do so. ***

**R0132** — FROZEN (2026-08-18, commits `fd7414d` feature + `d29cd24`
freeze). `CMP.L (d8,An,Xn),Dn` — CMP's own FIFTH addressing-mode
mechanism, Indexed, mirroring ADD's own R0072/SUB's own R0105
establishment pattern. Same `0xF1F8` MASK shape; `MATCH = 0xB0B0` (from
`0xB0A8`, the established `+0x08` ea-mode step). Reuses MOVE's own
R0041/SUB's own R0105 brief-extension-word index-decode formula (index
type/register/size bits, 8-bit signed displacement) combined with
CMP's own compute-but-never-store, X-never-touched CCR shape. A7
aliasing re-confirmed independently at both the base role (NOT
APPLICABLE, no auto-modify) and the index role (APPLICABLE). TWO
fallible operations (extension word, effective address). `pc += 4`. 22
new tests / 39 new checks (621 total in `test_cpu_cmp`). ZERO
test-authoring bugs. No new ADR (9th of the fresh streak).

**R0133** — FROZEN (2026-08-18, commits `1ebf342` feature + `ea14f27`
freeze). `CMP.B/W (d8,An,Xn),Dn` — Indexed's own byte/word wave,
bundled into one Release as CMP's own structural guarantee (no write
direction at any mechanism, so byte+word always bundle). Same
`0xF1F8` MASK; from R0132's own `.L` `MATCH = 0xB0B0`, byte is opmode
`000` (`MATCH = 0xB030`) and word is opmode `001` (`MATCH = 0xB070`).
Reuses R0132's own Indexed address-computation machinery verbatim,
narrowed to byte/word reads exactly as R0125/R0127/R0129/R0131
narrowed their own `.L` predecessors. CCR reuses CMP.B/W (An),Dn's own
R0125 formula. 34 new tests / 58 new checks (679 total in
`test_cpu_cmp`). ZERO test-authoring bugs. No new ADR (10th of the
fresh streak). *** MILESTONE: WITH R0133'S OWN FREEZE, CMP'S OWN
INDEXED MECHANISM IS 100% COMPLETE — THE FIFTH OF CMP'S OWN TEN
MECHANISMS. ***

**R0134** — FROZEN (2026-08-18, commits `c412aa9` feature + `9eb4502`
freeze). `CMP.L (xxx).W,Dn` — CMP's own SIXTH addressing-mode
mechanism, Absolute Short, mirroring ADD's own R0075/SUB's own R0109
establishment pattern. Ea-mode `111` overloads the register field to
select a sub-addressing-mode, widening the MASK from CMP's own
`0xF1F8` to `0xF1FF` (reused from ADD's own R0075 finding). `MATCH =
0xB0B8` (continuing the `+0x08` ea-mode step from R0132's own
`0xB0B0`). No base address register at all — effective address comes
directly from a sign-extended 16-bit extension word. TWO fallible
operations (extension word, effective address). Sign-extension proven
via a directed-failure test. 17 new tests / 30 new checks (709 total
in `test_cpu_cmp`). ZERO test-authoring bugs. No new ADR (11th of the
fresh streak).

**R0135** — FROZEN (2026-08-18, commits `c662022` feature + `eb5ae4f`
freeze). `CMP.B/W (xxx).W,Dn` — Absolute Short's own byte/word wave,
bundled into one Release as CMP's own structural guarantee. Same
`0xF1FF` MASK; from R0134's own `.L` `MATCH = 0xB0B8`, byte is opmode
`000` (`MATCH = 0xB038`) and word is opmode `001` (`MATCH = 0xB078`).
Reuses R0134's own sign-extended address-computation machinery
verbatim, narrowed to byte/word reads. 29 new tests / 53 new checks
(762 total in `test_cpu_cmp`). **ONE test-authoring bug caught and
fixed during Gate 4** - the byte-size effective-address-failure test
reused R0134's own 32-bit-read-shaped poison address (`0x03FE`),
in-bounds for a single-byte read; fixed to `0x0400`. First
test-authoring bug across the entire CMP `<ea>` sequence (R0124-
R0135) - caught by the test itself failing, not a silent false pass.
No new ADR (12th of the fresh streak). *** MILESTONE: WITH R0135'S
OWN FREEZE, CMP'S OWN ABSOLUTE SHORT MECHANISM IS 100% COMPLETE - THE
SIXTH OF CMP'S OWN TEN MECHANISMS. ***

**R0136** — FROZEN (2026-08-18, commits `16b3215` feature + `65c606f`
freeze). `CMP.L (xxx).L,Dn` — CMP's own SEVENTH addressing-mode
mechanism, Absolute Long, mirroring ADD's own R0078/SUB's own R0113
establishment pattern. Same `0xF1FF` MASK shape as Absolute Short;
register field `001` (vs `000`). `MATCH = 0xB0B9`, one more than
R0134's own `0xB0B8`. **NO SIGN-EXTENSION AT ALL - a genuinely new
fact**: the 32-bit extension word IS the effective address directly.
`pc` advances by 6 (not 4). TWO fallible operations (32-bit address
word, effective address). No base register at all. 17 new tests / 31
new checks (793 total in `test_cpu_cmp`). ZERO test-authoring bugs -
the fallible-read boundary addresses were reused directly from ADD's
own R0078 template rather than re-derived, avoiding a repeat of
R0135's own off-by-boundary mistake. No new ADR (13th of the fresh
streak).

**R0137** — FROZEN (2026-08-18, commits `c357dbd` feature + `6e22d4d`
freeze). `CMP.B/W (xxx).L,Dn` — Absolute Long's own byte/word wave,
bundled into one Release as CMP's own structural guarantee. Same
`0xF1FF` MASK; from R0136's own `.L` `MATCH = 0xB0B9`, byte is opmode
`000` (`MATCH = 0xB039`) and word is opmode `001` (`MATCH = 0xB079`).
Reuses R0136's own full-32-bit address-computation machinery verbatim
(no sign-extension), narrowed to byte/word reads. `pc += 6` at both
sizes. 29 new tests / 51 new checks (844 total in `test_cpu_cmp`).
ZERO test-authoring bugs - the word-size boundary address was
deliberately re-derived per width (`0x3FF`) rather than reused from
R0136's own `.L` template, applying the lesson from R0135's own
mistake. No new ADR (14th of the fresh streak). *** MILESTONE: WITH
R0137'S OWN FREEZE, CMP'S OWN ABSOLUTE LONG MECHANISM IS 100%
COMPLETE - THE SEVENTH OF CMP'S OWN TEN MECHANISMS. ***

**R0138** — FROZEN (2026-08-18, commits `04736df` feature + `5f3df47`
freeze). `CMP.L (d16,PC),Dn` — CMP's own EIGHTH addressing-mode
mechanism, PC-relative Displacement, mirroring ADD's own R0081/SUB's
own R0117 establishment pattern. Same `0xF1FF` MASK shape; register
field `010` (one more than Absolute Long's own `001`). `MATCH =
0xB0BA`, one more than R0136's own `0xB0B9`. **PC-relative base is
the address of the extension word itself (`pc+2`), not the opcode
word** - confirmed by direct inspection of ADD's own
`handle_add_l_pcdi_dn`. TWO fallible operations (extension word,
effective address). No base address register at all, and CMP's own
ONLY direction at this mechanism (real hardware has no PC-relative
destination form). 17 new tests / 31 new checks (875 total in
`test_cpu_cmp`), including the self-overlapping zero-displacement
test proving the `pc+2` base. ZERO test-authoring bugs. No new ADR
(15th of the fresh streak).

**R0139** — FROZEN (2026-08-18, commits `151a0e1` feature + `4af0f80`
freeze). `CMP.B/W (d16,PC),Dn` — PC-relative Displacement's own
byte/word wave, bundled into one Release as CMP's own structural
guarantee. Same `0xF1FF` MASK; from R0138's own `.L` `MATCH = 0xB0BA`,
byte is opmode `000` (`MATCH = 0xB03A`) and word is opmode `001`
(`MATCH = 0xB07A`). Reuses R0138's own `pc+2`-base address-computation
machinery verbatim, narrowed to byte/word reads. `pc += 4` at both
sizes. 29 new tests / 53 new checks (928 total in `test_cpu_cmp`),
including the self-overlapping zero-displacement test restated
independently at each size. ZERO test-authoring bugs. No new ADR
(16th of the fresh streak). *** MILESTONE: WITH R0139'S OWN FREEZE,
CMP'S OWN PC-RELATIVE DISPLACEMENT MECHANISM IS 100% COMPLETE - THE
EIGHTH OF CMP'S OWN TEN MECHANISMS. ***

**R0140** — FROZEN (2026-08-18, commits `70dad43` feature + `9d9631e`
freeze). `CMP.L (d8,PC,Xn),Dn` — CMP's own NINTH addressing-mode
mechanism, PC-relative Indexed, mirroring ADD's own R0083/SUB's own
R0119 establishment pattern. Same `0xF1FF` MASK shape; register field
`011` (one more than PC-relative Displacement's own `010`). `MATCH =
0xB0BB`, one more than R0138's own `0xB0BA`. **COMBINES TWO
PREVIOUSLY-SEPARATE MACHINERY PIECES**: the same brief-extension-word
index-decode formula as Indexed (R0132's own finding) but with
`base = cpu->pc + 2u` (PC-relative Displacement's own R0138 finding)
instead of an address-register base. TWO fallible operations. No base
address register at all, but the INDEX role IS applicable - A7
aliasing re-confirmed independently in both privilege modes. 18 new
tests / 32 new checks (960 total in `test_cpu_cmp`). ZERO
test-authoring bugs. No new ADR (17th of the fresh streak).

**R0141** — FROZEN (2026-08-18, commits `a8958b5` feature + `48457ea`
freeze). `CMP.B/W (d8,PC,Xn),Dn` — PC-relative Indexed's own byte/word
wave, bundled into one Release as CMP's own structural guarantee.
Same `0xF1FF` MASK; from R0140's own `.L` `MATCH = 0xB0BB`, byte is
opmode `000` (`MATCH = 0xB03B`) and word is opmode `001` (`MATCH =
0xB07B`). Reuses R0140's own `pc+2`-base index-decode
address-computation machinery verbatim, narrowed to byte/word reads.
32 new tests / 56 new checks (1016 total in `test_cpu_cmp`). An
address-overlap issue in the misdecode-regression tests (zero
displacement made the comparison operand's own write coincide with
the extension word's own address) was caught and fixed DURING
AUTHORING, before the suite was ever built or run - all 32 tests
passed on the actual first build/test run. No new ADR (18th of the
fresh streak). *** MILESTONE: WITH R0141'S OWN FREEZE, CMP'S OWN
PC-RELATIVE INDEXED MECHANISM IS 100% COMPLETE - THE NINTH OF CMP'S
OWN TEN MECHANISMS. ONLY IMMEDIATE REMAINS. ***

**R0142** — FROZEN (2026-08-18, commits `b497a60` feature + `4f85530`
freeze). `CMP.L #imm,Dn` — CMP's own TENTH and FINAL addressing-mode
mechanism, Immediate, mirroring ADD's own R0085/SUB's own R0121
establishment pattern. Register field `100` (one more than
PC-relative Indexed's own `011`). `MATCH = 0xB0BC`, one more than
R0140's own `0xB0BB`. **ONLY ONE FALLIBLE OPERATION** - the immediate
value is read directly from `pc+2` and used AS the comparison
operand, with no separate effective-address computation, unlike every
prior mechanism (all of which had TWO). `pc += 6`. No base register,
no index register, nothing to alias A7 against at all - the simplest
mechanism in CMP's own entire surface. 16 new tests / 30 new checks
(1046 total in `test_cpu_cmp`), including misdecode-regression checks
against SIX sibling mechanisms (the mode-`111` register-field ladder's
own final row). ZERO test-authoring bugs. No new ADR (19th of the
fresh streak).

**R0143** — FROZEN (2026-08-18, commits `0b22e7a` feature + `7415d03`
freeze). `CMP.B/W #imm,Dn` — Immediate's own byte/word wave, bundled
into one Release as CMP's own structural guarantee. Same `0xF1FF`
MASK; from R0142's own `.L` `MATCH = 0xB0BC`, byte is opmode `000`
(`MATCH = 0xB03C`) and word is opmode `001` (`MATCH = 0xB07C`). Both
sizes read a FULL 16-bit word regardless of width (low byte used for
`.B`, full word for `.W`). ONE fallible operation per size. `pc += 4`
at both sizes. 26 new tests / 49 new checks (1095 total in
`test_cpu_cmp`). ZERO test-authoring bugs. No new ADR (20th of the
fresh streak). **\*\*\* MAJOR MILESTONE: WITH R0143'S OWN FREEZE,
CMP'S OWN ENTIRE ADDRESSING-MODE SURFACE REACHES 100% COMPLETION —
ALL TEN MECHANISMS, EVERY SIZE CMP ITSELF SUPPORTS, ITS OWN SINGLE
(COMPARISON) DIRECTION THROUGHOUT (R0012, R0015, R0124-R0143).
MATCHES ADD'S OWN R0059-R0086 AND SUB'S OWN R0087-R0122 PRECEDENT.
\*\*\***

**R0144** — FROZEN (2026-08-19, commits `24d90ab` feature + `a52aacb`
freeze). `AND.L (An),Dn` — AND's own FIRST addressing-mode mechanism,
Address Register Indirect, mirroring ADD's own R0059/SUB's own R0087/
CMP's own R0124 establishment pattern. **This opens AND's own `<ea>`
phase**, the first Release in this phase since CMP's own entire
addressing-mode surface completed at R0143. `MATCH = 0xC090`, derived
from AND.L Dn,Dn's own `0xC080` (R0016) via the same `+0x10`
mode-000-to-mode-010 step ADD's own R0059 used. Covers AND's own
forward READ-direction form (`Dn = Dn & <ea>`) — AND's own eventual
write-direction mirror is a later Release. ONE fallible Memory
operation (no extension word). CCR reuses AND.L Dn,Dn's own R0016
formula unchanged (N/Z from result, V/C unconditionally cleared, X
never touched). A7 aliasing NOT APPLICABLE at this mechanism (no
auto-modify), re-confirmed independently. 17 new tests / 31 new checks
(144 total in `test_cpu_and`). ZERO test-authoring bugs. No new ADR
(1st of a fresh streak for AND's own `<ea>` phase, continuing the same
overall project streak at 21 consecutive since R0123's own ADR-0008).

**R0145** — FROZEN (2026-08-19, commits `373ed4e` feature + `6202df9`
freeze). `AND.L Dn,(An)` — the write-direction mirror of AND.L
(An),Dn (R0144), mirroring ADD's own R0060/SUB's own R0088
establishment pattern. `MATCH = 0xC190`, from R0144's own `0xC090` via
the same `+0x100` read-to-write opmode step ADD's own R0059→R0060
used. READ-MODIFY-WRITE, confirmed by direct inspection of ADD's own
`handle_add_l_dn_ai`: TWO fallible operations (read old value, write
result). CCR reuses R0144's own formula unchanged. A7 aliasing NOT
APPLICABLE, re-confirmed independently. 19 new tests / 37 new checks
(181 total in `test_cpu_and`), including the documented
shared-bounds-check finding (a successful destination read always
implies a successful destination write in this project's own flat
Memory model, reused from ADD's own R0060 finding). ZERO
test-authoring bugs. No new ADR (2nd of AND's own fresh sub-streak;
22nd overall since R0123's own ADR-0008). Note: R0145 closed `.L`
size, both directions — NOT the full mechanism (byte/word was still
outstanding); the "100% COMPLETE" language originally recorded here
was premature and is corrected by R0146's own entry below, which
closes the byte/word READ direction specifically.

**R0146** — FROZEN (2026-08-19, commits `5f9b93a` feature + `737d37c`
freeze). `AND.B/W (An),Dn` — Address Register Indirect's own byte/word
wave, READ direction, mirroring ADD's own R0061/SUB's own R0089
establishment pattern. From R0144's own `.L` `MATCH = 0xC090`, byte is
opmode `000` (`MATCH = 0xC010`) and word is opmode `001` (`MATCH =
0xC050`). Narrows R0144's own address-computation shape to byte/word
reads, combined with R0019's own two-sided partial-width idiom
(destination upper bits preserved). ONE fallible read per size. A7
aliasing NOT APPLICABLE, re-confirmed independently. 36 new tests / 64
new checks (245 total in `test_cpu_and`). One `-Wparentheses` issue in
a draft test was caught and fixed during authoring, before the suite
was ever built — all 36 tests passed on the actual first build/test
run. No new ADR (3rd of AND's own fresh sub-streak; 23rd overall since
R0123's own ADR-0008). Address Register Indirect's own WRITE-direction
byte/word wave (`AND.B/W Dn,(An)`) remains outstanding before this
mechanism is genuinely 100% complete at every size and direction.

**R0147** — FROZEN (2026-08-19, commits `2ccca45` feature + `b2d5730`
freeze). `AND.B/W Dn,(An)` — Address Register Indirect's own byte/word
wave, WRITE direction, mirroring ADD's own R0062/SUB's own R0090
establishment pattern. From R0145's own `.L` `MATCH = 0xC190`, byte is
opmode `100` (`MATCH = 0xC110`) and word is opmode `101` (`MATCH =
0xC150`). Narrows R0145's own read-modify-write shape to byte/word;
the narrow write functions naturally touch only their own width, no
manual byte-preservation logic needed. TWO fallible operations per
size. A7 aliasing NOT APPLICABLE, re-confirmed independently. 38 new
tests / 67 new checks (312 total in `test_cpu_and`), including a
dedicated "does not clobber adjacent bytes" check at each size. ZERO
test-authoring bugs. No new ADR (4th of AND's own fresh sub-streak;
24th overall since R0123's own ADR-0008). *** MILESTONE: WITH R0147'S
OWN FREEZE, ADDRESS REGISTER INDIRECT IS 100% COMPLETE AT EVERY SIZE
AND DIRECTION — THE FIRST OF AND'S OWN TEN MECHANISMS FULLY DONE. ***

**R0148** — FROZEN (2026-08-19, commits `435b067` feature + `2c883c8`
freeze). `AND.L (An)+,Dn` — AND's own SECOND addressing-mode
mechanism, Postincrement, READ direction, mirroring ADD's own
R0063/SUB's own R0091 establishment pattern. `MATCH = 0xC098`, from
R0144's own `0xC090` via the ea-mode `011` `+0x08` step. READ-THEN-
INCREMENT ordering, confirmed by direct inspection of ADD's own
`handle_add_l_pi_dn`. ONE fallible operation. A7 exception NOT
APPLICABLE at `.L` size (only byte-size Postincrement/Predecrement
have the `+2`/`-2` exception) — re-confirmed independently, both usp
and ssp increment by the full 4 when aliased as A7. CCR reuses R0144's
own formula unchanged. 19 new tests / 37 new checks (349 total in
`test_cpu_and`), including a dedicated "reads before incrementing"
test with distinct pre-/post-increment values. ZERO test-authoring
bugs. No new ADR (5th of AND's own fresh sub-streak; 25th overall
since R0123's own ADR-0008).

**R0149** — FROZEN (2026-08-19, commits `394af5e` feature + `b1e3261`
freeze). `AND.L Dn,(An)+` — Postincrement's own write-direction mirror
to R0148, mirroring ADD's own R0064/SUB's own R0092 establishment
pattern. `MATCH = 0xC198`, from AND.L Dn,(An)'s own R0145 `0xC190` via
the ea-mode `011` `+0x08` step, cross-checked against ADD's own
`0xD190`→`0xD198`. READ-MODIFY-WRITE THEN INCREMENT, confirmed by
direct inspection of ADD's own `handle_add_l_dn_pi`: read the old
value at the pre-increment address, compute the AND result, write it
back to that SAME address, THEN increment the address register by 4 —
only after a successful write. TWO fallible operations, sharing one
bounds check at the same address (the "shared bounds check" finding
first established at R0145 — a successful destination read always
implies a successful destination write in this project's own flat
Memory model). A7 exception NOT APPLICABLE at `.L` size, same as
R0148's own finding — both usp and ssp increment by the full 4. CCR
reuses R0145's own formula unchanged. 19 new tests / 38 new checks
(387 total in `test_cpu_and`). ZERO test-authoring bugs — all 19 new
tests passed on the FIRST full build/test run. No new ADR (6th of
AND's own fresh sub-streak; 26th overall since R0123's own ADR-0008).
*** MILESTONE: WITH R0149's OWN FREEZE, AND's OWN POSTINCREMENT
MECHANISM IS 100% COMPLETE AT `.L` SIZE, BOTH DIRECTIONS — the SECOND
of AND's own ten mechanisms to reach that state at `.L`. Byte/word
wave still outstanding. ***

**R0150** — FROZEN (2026-08-19, commits `423b0e7` feature + `a038798`
freeze). `AND.B/W (An)+,Dn` — Postincrement's own byte/word wave, READ
direction only, mirroring ADD's own R0065 establishment pattern at this
mechanism. From R0148's own `.L` `MATCH = 0xC098`, byte is opmode `000`
(`MATCH = 0xC018`) and word is opmode `001` (`MATCH = 0xC058`),
cross-checked against ADD's own actual `AM_CPU_OPCODE_ADD_B_PI_DN_MATCH
= 0xD018` / `AM_CPU_OPCODE_ADD_W_PI_DN_MATCH = 0xD058`. Combines
R0146's own narrow-read, two-sided partial-width AND idiom with R0148's
own read-then-increment Postincrement ordering, INCLUDING the byte-size
A7 stack-alignment exception (`postincrement_byte_amount`: `+2` for A7,
`+1` otherwise), re-confirmed independently for AND. Word size has no
such exception (always `+2`). ONE fallible operation per size. CCR
reuses R0146's own byte/word formula unchanged. **RELEASE GRANULARITY:
READ direction only** — following AND's own established split-by-
direction convention (R0146/R0147 at Address Register Indirect), NOT
ADD's own R0065 single-Release bundling of both directions at this
mechanism. 41 new tests / 78 new checks (465 total in `test_cpu_and`).
ZERO test-authoring bugs — all 41 new tests passed on the FIRST full
build/test run. No new ADR (7th of AND's own fresh sub-streak; 27th
overall since R0123's own ADR-0008). Postincrement's own write-
direction byte/word wave (`AND.B/W Dn,(An)+`) remains outstanding
before this mechanism is genuinely 100% complete at every size and
direction.

**R0151** — FROZEN (2026-08-19, commits `50c938d` feature + `36fa97d`
freeze). `AND.B/W Dn,(An)+` — Postincrement's own byte/word wave,
WRITE direction, completing the mechanism ADD's own R0065 bundled into
one Release but which AND's own fresh sub-streak split by direction
(R0150 read / R0151 write). From R0149's own `.L` write-direction
`MATCH = 0xC198`, byte is opmode `100` (`MATCH = 0xC118`) and word is
opmode `101` (`MATCH = 0xC158`), cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DN_PI_MATCH = 0xD118` /
`AM_CPU_OPCODE_ADD_W_DN_PI_MATCH = 0xD158`. Combines R0147's own
byte/word write-direction narrow read-modify-write shape with R0149's
own read-modify-write-then-increment ordering, INCLUDING the byte-size
A7 stack-alignment exception, re-confirmed independently for the WRITE
direction (not merely assumed to transfer from R0150's own READ-
direction finding). TWO fallible operations per size, sharing one
bounds check at the same address (the "shared bounds check" finding,
re-confirmed). CCR reuses R0147's own byte/word write-direction formula
unchanged. 41 new tests / 85 new checks (550 total in `test_cpu_and`).
ZERO test-authoring bugs — all 41 new tests passed on the FIRST full
build/test run. No new ADR (8th of AND's own fresh sub-streak; 28th
overall since R0123's own ADR-0008). *** MAJOR MILESTONE: WITH R0151's
OWN FREEZE, AND's OWN POSTINCREMENT MECHANISM REACHES 100% COMPLETION
AT EVERY SIZE AND DIRECTION — the SECOND of AND's own ten addressing-
mode mechanisms to reach that full state, mirroring ADD's own
R0059-R0065/SUB's own R0087-R0094 milestone at this mechanism. ***

**R0152** — FROZEN (2026-08-19, commits `34726e7` feature + `eb7dd51`
freeze). `AND.L -(An),Dn` — AND's own THIRD addressing-mode mechanism,
Predecrement, mirroring ADD's own R0066/SUB's own R0095/CMP's own
R0128 establishment pattern. `MATCH = 0xC0A0`, from R0144's own
`0xC090` via the ea-mode `010`→`100` step, cross-checked against ADD's
own actual `AM_CPU_OPCODE_ADD_L_PD_DN_MATCH = 0xD0A0`. DECREMENT-THEN-
READ ordering, confirmed by direct inspection of ADD's own
`handle_add_l_pd_dn`: the decrement is computed FIRST into a local,
the read happens at the NEW (post-decrement) address, and the
address-register write commits ONLY on a successful read — the
OPPOSITE ordering from Postincrement's own read-then-modify,
independently re-confirmed for AND (not assumed symmetric merely
because CMP's own R0128 already established it for CMP). ONE fallible
Memory operation. A7 aliasing applicable, decrement reaches usp/ssp
itself. CCR reuses R0144's own formula unchanged. 19 new tests / 39
new checks (589 total in `test_cpu_and`). ZERO test-authoring bugs —
all 19 new tests passed on the FIRST full build/test run. No new ADR
(9th of AND's own fresh sub-streak; 29th overall since R0123's own
ADR-0008).

**R0153** — FROZEN (2026-08-19, commits `5c53e84` feature + `cc68fda`
freeze). `AND.L Dn,-(An)` — the write-direction mirror of AND.L
-(An),Dn (R0152), mirroring ADD's own R0067/SUB's own R0096
establishment pattern. `MATCH = 0xC1A0`, from R0152's own `0xC0A0` via
the established `+0x100` write-opmode step, cross-checked against
ADD's own actual `AM_CPU_OPCODE_ADD_L_DN_PD_MATCH = 0xD1A0`.
DECREMENT-THEN-READ-MODIFY-WRITE, confirmed by direct inspection of
ADD's own `handle_add_l_dn_pd`: the decrement is computed FIRST into a
local, the read AND the write both happen at that SAME new address,
and the address-register write commits ONLY after a successful WRITE
(not merely after the read, unlike the read-only direction). TWO
fallible operations, sharing one bounds check at the same address (the
"shared bounds check" finding, re-confirmed). CCR reuses R0145's own
write-direction formula unchanged. A7 aliasing applicable, decrement
reaches usp/ssp itself. 21 new tests / 46 new checks (635 total in
`test_cpu_and`). ZERO test-authoring bugs — all 21 new tests passed on
the FIRST full build/test run. No new ADR (10th of AND's own fresh
sub-streak; 30th overall since R0123's own ADR-0008). *** MILESTONE:
WITH R0153's OWN FREEZE, AND's OWN PREDECREMENT MECHANISM IS 100%
COMPLETE AT `.L` SIZE, BOTH DIRECTIONS — the THIRD of AND's own ten
mechanisms to reach that state at `.L`. Byte/word wave still
outstanding. ***

**R0154** — FROZEN (2026-08-19, commits `a5f82d7` feature + `1700b84`
freeze). `AND.B/W -(An),Dn` — Predecrement's own byte/word wave, READ
direction only, mirroring ADD's own R0068 establishment pattern at
this mechanism. From R0152's own `.L` `MATCH = 0xC0A0`, byte is opmode
`000` (`MATCH = 0xC020`) and word is opmode `001` (`MATCH = 0xC060`),
cross-checked against ADD's own actual `AM_CPU_OPCODE_ADD_B_PD_DN_MATCH
= 0xD020` / `AM_CPU_OPCODE_ADD_W_PD_DN_MATCH = 0xD060`. Combines
R0146's own narrow-read AND idiom with R0152's own decrement-then-read
Predecrement ordering, INCLUDING the byte-size A7 stack-alignment
exception (`predecrement_byte_amount`: `-2` for A7, `-1` otherwise) —
the FIRST Release to actually exercise this exception for AND (R0152
opened at `.L` size only, where it does not apply). Word size has no
such exception (always `-2`). ONE fallible operation per size. CCR
reuses R0146's own byte/word formula unchanged. **RELEASE GRANULARITY:
READ direction only**, following AND's own established split-by-
direction convention, NOT ADD's own R0068 single-Release bundling. 41
new tests / 79 new checks (714 total in `test_cpu_and`). **TWO
test-authoring bugs found and fixed**: both
`repeated_n_times_is_reproducible` tests (byte and word) only
pre-initialized the FINAL address a four-instruction predecrement
sequence reaches, not every address visited along the way — caught by
2 failing checks on the actual first build/test run, fixed by
pre-writing every visited address (see
`releases/R0154_CPU_And_Predecrement_Byte_Word/specs/validation_strategy.md`).
No new ADR (11th of AND's own fresh sub-streak; 31st overall since
R0123's own ADR-0008). Predecrement's own write-direction byte/word
wave (`AND.B/W Dn,-(An)`) remains outstanding before this mechanism is
genuinely 100% complete at every size and direction.

**R0155** — FROZEN (2026-08-19, commits `a249daf` feature + `baf373a`
freeze). `AND.B/W Dn,-(An)` — Predecrement's own byte/word wave, WRITE
direction, completing the mechanism ADD's own R0068 bundled into one
Release but which AND's own fresh sub-streak split by direction
(R0154 read / R0155 write). From R0154's own byte/word read-direction
`MATCH = 0xC020`/`0xC060`, the write direction is at the established
`+0x100` opmode step (`MATCH = 0xC120`/`0xC160`), cross-checked
against ADD's own actual `AM_CPU_OPCODE_ADD_B_DN_PD_MATCH = 0xD120` /
`AM_CPU_OPCODE_ADD_W_DN_PD_MATCH = 0xD160`. Combines R0147's own
byte/word write-direction narrow read-modify-write shape with R0153's
own decrement-then-read-modify-write ordering, INCLUDING the byte-size
A7 stack-alignment exception, re-confirmed independently for the WRITE
direction. TWO fallible operations per size, sharing one bounds check
at the same address (the "shared bounds check" finding, re-confirmed).
CCR reuses R0147's own byte/word write-direction formula unchanged. 41
new tests / 87 new checks (801 total in `test_cpu_and`). ZERO
test-authoring bugs — this Release directly applied the lesson from
R0154's own bug (both `repeated_n_times_is_reproducible` tests
pre-set memory at every address the predecrement sequence visits, not
just the final one); all 41 new tests passed on the FIRST full
build/test run. No new ADR (12th of AND's own fresh sub-streak; 32nd
overall since R0123's own ADR-0008). *** MAJOR MILESTONE: WITH R0155's
OWN FREEZE, AND's OWN PREDECREMENT MECHANISM REACHES 100% COMPLETION
AT EVERY SIZE AND DIRECTION — the THIRD of AND's own ten addressing-
mode mechanisms to reach that full state. ***

**R0156** — FROZEN (2026-08-19, commits `e75f7fd` feature + `574ef18`
freeze). `AND.L (d16,An),Dn` — AND's own FOURTH addressing-mode
mechanism, Displacement, mirroring ADD's own R0069/SUB's own
R0099/CMP's own R0130 establishment pattern. `MATCH = 0xC0A8`, from
R0144's own `0xC090` via the ea-mode `010`→`101` step (`+0x18`),
cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_DI_DN_MATCH = 0xD0A8`. *** AND's OWN FIRST
MECHANISM WITH AN EXTENSION WORD ***, confirmed by direct inspection
of ADD's own `handle_add_l_di_dn`: the 16-bit displacement extension
word is read FIRST at `pc+2`, sign-extended to 32 bits; the effective
address is `An + displacement`; only THEN is the destination read. TWO
fallible Memory operations — on EITHER failure, `pc` is NOT advanced.
No A7 exception. CCR reuses R0144's own formula unchanged. `pc += 4`
for the first time in AND's own history. 24 new tests / 44 new checks
(845 total in `test_cpu_and`). ZERO test-authoring bugs — all 24 new
tests passed on the FIRST full build/test run. No new ADR (13th of
AND's own fresh sub-streak; 33rd overall since R0123's own ADR-0008).

**R0157** — FROZEN (2026-08-19, commits `1c77f03` feature + `8a12143`
freeze). `AND.L Dn,(d16,An)` — the write-direction mirror of AND.L
(d16,An),Dn (R0156), mirroring ADD's own R0070/SUB's own R0100
establishment pattern. `MATCH = 0xC1A8`, from R0156's own `0xC0A8` via
the established `+0x100` write-opmode step, cross-checked against
ADD's own actual `AM_CPU_OPCODE_ADD_L_DN_DI_MATCH = 0xD1A8`.
EXTENSION-WORD-FIRST READ-MODIFY-WRITE, confirmed by direct inspection
of ADD's own `handle_add_l_dn_di`: the extension word is read FIRST,
the effective address is computed, THEN the destination is read and
written at that same address. *** THREE FALLIBLE MEMORY OPERATIONS —
A GENUINELY NEW COUNT FOR AND ***, different from every prior
mechanism's own two-operation write shape. CCR reuses R0145's own
write-direction formula unchanged. No A7 exception. 23 new tests / 44
new checks (889 total in `test_cpu_and`). ZERO test-authoring bugs —
all 23 new tests passed on the FIRST full build/test run. No new ADR
(14th of AND's own fresh sub-streak; 34th overall since R0123's own
ADR-0008). *** MILESTONE: WITH R0157's OWN FREEZE, AND's OWN
DISPLACEMENT MECHANISM IS 100% COMPLETE AT `.L` SIZE, BOTH DIRECTIONS
— the FOURTH of AND's own ten mechanisms to reach that state at `.L`.
Byte/word wave still outstanding. ***

**R0158** — FROZEN (2026-08-19, commits `7b4487f` feature + `271cb75`
freeze). `AND.B/W (d16,An),Dn` — Displacement's own byte/word wave,
READ direction only, mirroring ADD's own R0071 establishment pattern
at this mechanism. From R0156's own `.L` `MATCH = 0xC0A8`, byte is
opmode `000` (`MATCH = 0xC028`) and word is opmode `001`
(`MATCH = 0xC068`), cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DI_DN_MATCH = 0xD028` /
`AM_CPU_OPCODE_ADD_W_DI_DN_MATCH = 0xD068`. Combines R0146's own
narrow-read AND idiom with R0156's own extension-word-first
Displacement address-computation shape. TWO fallible operations per
size. NO A7 exception at either size (Displacement has no auto-modify
side effect at all), re-confirmed explicitly per ADD's own R0071
finding. CCR reuses R0146's own byte/word formula unchanged.
**RELEASE GRANULARITY: READ direction only**, following AND's own
established split-by-direction convention, NOT ADD's own R0071
single-Release bundling of all four byte/word forms. 41 new tests / 78
new checks (967 total in `test_cpu_and`). ZERO test-authoring bugs —
all 41 new tests passed on the FIRST full build/test run. No new ADR
(15th of AND's own fresh sub-streak; 35th overall since R0123's own
ADR-0008). Displacement's own write-direction byte/word wave
(`AND.B/W Dn,(d16,An)`) remains outstanding before this mechanism is
genuinely 100% complete at every size and direction.

**R0159** — FROZEN (2026-08-19, commits `e62332e` feature + `f88d2eb`
freeze). `AND.B/W Dn,(d16,An)` — Displacement's own byte/word wave,
WRITE direction, completing the mechanism ADD's own R0071 bundled into
one Release but which AND's own fresh sub-streak split by direction
(R0158 read / R0159 write). From R0158's own byte/word read-direction
`MATCH = 0xC028`/`0xC068`, the write direction is at the established
`+0x100` opmode step (`MATCH = 0xC128`/`0xC168`), cross-checked against
ADD's own actual `AM_CPU_OPCODE_ADD_B_DN_DI_MATCH = 0xD128` /
`AM_CPU_OPCODE_ADD_W_DN_DI_MATCH = 0xD168`. Combines R0147's own
byte/word write-direction narrow read-modify-write shape with R0157's
own extension-word-first three-fallible-operation ordering
(extension word, destination read, destination write). NO A7 exception
at either size, re-confirmed independently for the WRITE direction.
Shared bounds check re-confirmed. CCR reuses R0147's own byte/word
write-direction formula unchanged. 41 new tests / 88 new checks (1055
total in `test_cpu_and`). ZERO test-authoring bugs — all 41 new tests
passed on the FIRST full build/test run. No new ADR (16th of AND's own
fresh sub-streak; 36th overall since R0123's own ADR-0008). *** MAJOR
MILESTONE: WITH R0159's OWN FREEZE, AND's OWN DISPLACEMENT MECHANISM
REACHES 100% COMPLETION AT EVERY SIZE AND DIRECTION — the FOURTH of
AND's own ten addressing-mode mechanisms to reach that full state. ***

**R0160** — FROZEN (2026-08-19, commits `098b359` feature + `53a9f4c`
freeze). `AND.L (d8,An,Xn),Dn` — AND's own FIFTH addressing-mode
mechanism, Indexed, mirroring ADD's own R0072/SUB's own R0105/CMP's
own R0132 establishment pattern. `MATCH = 0xC0B0`, from R0144's own
`0xC090` via the ea-mode `010`→`110` step (`+0x20`), cross-checked
against ADD's own actual `AM_CPU_OPCODE_ADD_L_IX_DN_MATCH = 0xD0B0`.
Reuses MOVE's own R0041/ADD's own R0072 brief-extension-word
index-decode formula (index type/register/size bits, 8-bit signed
displacement), confirmed by direct inspection of ADD's own
`handle_add_l_ix_dn`. TWO fallible operations. A7 aliasing NOT
APPLICABLE to the base role (no auto-modify), APPLICABLE to the index
role. CCR reuses R0144's own formula unchanged. 25 new tests / 42 new
checks (1097 total in `test_cpu_and`). ZERO test-authoring bugs — all
25 new tests passed on the FIRST full build/test run. No new ADR (17th
of AND's own fresh sub-streak; 37th overall since R0123's own
ADR-0008).

**R0161** — FROZEN (2026-08-19, commits `83de62f` feature + `bca0689`
freeze). `AND.L Dn,(d8,An,Xn)` — the write-direction mirror of AND.L
(d8,An,Xn),Dn (R0160), mirroring ADD's own R0073/SUB's own R0106
establishment pattern. `MATCH = 0xC1B0`, from R0160's own `0xC0B0` via
the established `+0x100` write-opmode step, cross-checked against
ADD's own actual `AM_CPU_OPCODE_ADD_L_DN_IX_MATCH = 0xD1B0`. Combines
R0157's own `.L`-size three-fallible-operation extension-word-first
read-modify-write shape with R0160's own index-decode formula. THREE
fallible operations, sharing one bounds check at the destination
address. A7 aliasing NOT APPLICABLE to the base role, APPLICABLE to
the index role, re-confirmed independently for the WRITE direction.
CCR reuses R0145's own write-direction formula unchanged. 25 new
tests / 47 new checks (1144 total in `test_cpu_and`). ZERO
test-authoring bugs — all 25 new tests passed on the FIRST full
build/test run. No new ADR (18th of AND's own fresh sub-streak; 38th
overall since R0123's own ADR-0008). *** MAJOR MILESTONE: WITH R0161's
OWN FREEZE, AND's OWN INDEXED MECHANISM REACHES 100% COMPLETION AT
`.L` SIZE, BOTH DIRECTIONS — the FIFTH of AND's own ten addressing-
mode mechanisms to reach that state at `.L`. Byte/word wave still
outstanding. ***

**R0162** — FROZEN (2026-08-19, commits `2f3d782` feature + `d0af2de`
freeze). `AND.B/W (d8,An,Xn),Dn` — Indexed's own byte/word wave, READ
direction only, mirroring ADD's own R0074/SUB's own R0107-R0108
pattern. From R0160's own `.L` `MATCH = 0xC0B0`, byte is opmode `000`
(`MATCH = 0xC030`) and word is opmode `001` (`MATCH = 0xC070`).
Combines R0146's own two-sided partial-width idiom with R0160's own
brief-extension-word index-decode formula, confirmed by direct
inspection of ADD's own `handle_add_b_ix_dn`. NO A7 exception at
either size or role — Indexed has no auto-modify side effect at all,
re-confirmed per ADD's own R0074 finding. CCR reuses AND's own
forward-role, fixed-V/C-clear, X-untouched formula unchanged. Per
AND's own established split-by-direction convention, this Release
covers the READ direction only. 43 new tests / 76 new checks (1220
total in `test_cpu_and`). ZERO test-authoring bugs — all 43 new tests
passed on the FIRST full build/test run. No new ADR (19th of AND's own
fresh sub-streak; 39th overall since R0123's own ADR-0008).

**R0163** — FROZEN (2026-08-19, commits `327eb55` feature + `d5cac97`
freeze). `AND.B/W Dn,(d8,An,Xn)` — the write-direction mirror of
R0162's own Indexed byte/word read direction, mirroring ADD's own
R0074/SUB's own R0107-R0108 pattern. From R0162's own byte/word READ-
direction `MATCH = 0xC030`/`0xC070`, write is opmode `100`/`101`
(`MATCH = 0xC130`/`0xC170`) via the established `+0x100` write-opmode
step, cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DN_IX_MATCH = 0xD130` /
`AM_CPU_OPCODE_ADD_W_DN_IX_MATCH = 0xD170`. Combines R0159's own
byte/word write-direction three-fallible-operation extension-word-
first read-modify-write shape with R0160's own index-decode formula.
THREE fallible operations, sharing one bounds check at the destination
address. NO A7 exception at either size, for either the base or the
index role, re-confirmed explicitly for the WRITE direction too. CCR
reuses R0147's own write-direction formula unchanged. 48 new tests /
91 new checks (1311 total in `test_cpu_and`). ZERO test-authoring
bugs — all 48 new tests passed on the FIRST full build/test run. No
new ADR (20th of AND's own fresh sub-streak; 40th overall since
R0123's own ADR-0008). *** MAJOR MILESTONE: WITH R0163's OWN FREEZE,
AND's OWN INDEXED MECHANISM REACHES 100% COMPLETION AT EVERY SIZE AND
DIRECTION — the FIFTH of AND's own ten addressing-mode mechanisms to
reach that full state. ***

**R0164** — FROZEN (2026-08-19, commits `100b321` feature + `8b28f4e`
freeze). `AND.L (xxx).W,Dn` — AND's own SIXTH addressing-mode
mechanism, Absolute Short, mirroring MOVE's own R0045/ADD's own R0075
establishment pattern. AND's own FIRST mechanism living in MC68000
addressing mode 111. From R0144's own baseline `MATCH = 0xC090`
(ea-mode 010), Absolute Short is ea-mode 111, sub-mode 000: `MATCH =
0xC0B8`, cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_AW_DN_MATCH = 0xD0B8`. *** A NEW MASK SHAPE: `MASK
= 0xF1FF` (not `0xF1F8`) - the low 3 bits are a FIXED sub-mode
selector, not a wildcarded register field, re-verified fresh via
direct inspection of ADD's own R0075 finding. *** Effective address =
sign-extend(16-bit extension word) to 32 bits - no
`read_address_register` call at all, the first AND addressing-mode
handler with zero register reads for its own address computation. A7
ALIASING NOT APPLICABLE by construction (no register operand at all) -
a THIRD distinct reason for A7-independence. Two sequential fallible
Memory reads. CCR reuses R0144's own formula unchanged. 17 new tests /
35 new checks (1346 total in `test_cpu_and`). ZERO test-authoring
bugs — all 17 new tests passed on the FIRST full build/test run. No
new ADR (21st of AND's own fresh sub-streak; 41st overall since
R0123's own ADR-0008).

**R0165** — FROZEN (2026-08-19, commits `758aa08` feature + `b3badf3`
freeze). `AND.L Dn,(xxx).W` — the write-direction mirror of R0164's
own Absolute Short read direction, mirroring ADD's own R0076
establishment pattern. `MATCH = 0xC1B8`, from R0164's own `0xC0B8` via
the established `+0x100` write-opmode step, cross-checked against
ADD's own actual `AM_CPU_OPCODE_ADD_L_DN_AW_MATCH = 0xD1B8`. `MASK =
0xF1FF` (identical to R0164's own mask, unchanged). Combines R0157's
own extension-word-first read-modify-write ordering with R0164's own
no-base-register address computation. THREE fallible operations,
sharing one bounds check at the destination address. A7 aliasing NOT
APPLICABLE, re-confirmed for the WRITE direction too. CCR reuses
R0145's own write-direction formula unchanged. 20 new tests / 39 new
checks (1385 total in `test_cpu_and`). ZERO test-authoring bugs — all
20 new tests passed on the FIRST full build/test run. No new ADR (22nd
of AND's own fresh sub-streak; 42nd overall since R0123's own
ADR-0008). *** MAJOR MILESTONE: WITH R0165's OWN FREEZE, AND's OWN
ABSOLUTE SHORT MECHANISM REACHES 100% COMPLETION AT `.L` SIZE, BOTH
DIRECTIONS — the SIXTH of AND's own ten addressing-mode mechanisms to
reach that state at `.L`. Byte/word wave still outstanding. ***

**R0166** — FROZEN (2026-08-19, commits `e49ecfe` feature + `66482ef`
freeze). `AND.B/W (xxx).W,Dn` — Absolute Short's own byte/word wave,
READ direction only, mirroring ADD's own R0077 establishment pattern.
From R0164's own `.L` `MATCH = 0xC0B8`, byte is opmode `000`
(`MATCH = 0xC038`) and word is opmode `001` (`MATCH = 0xC078`).
Combines R0146's own two-sided partial-width idiom with R0164's own
no-base-register address computation. A7 aliasing NOT APPLICABLE at
either size. CCR reuses R0146's own byte/word formula unchanged. Per
AND's own established split-by-direction convention, READ direction
only, both sizes bundled into one Release. 38 new tests / 67 new
checks (1452 total in `test_cpu_and`). **ONE test-authoring bug caught
and fixed during Gate 4** — the byte-direction source-read-failure
test initially used absolute address `0x03FF` (the LAST VALID byte in
this project's own 1024-byte interim Memory) as an "out of range"
address, copying the `.L`-direction test's own `0x03FE` choice without
re-deriving it for byte width; fixed to `0x0400`. All 67 checks passed
after the fix. No new ADR (23rd of AND's own fresh sub-streak; 43rd
overall since R0123's own ADR-0008).

**R0167** — FROZEN (2026-08-19, commits `cad6119` feature + `27d5493`
freeze). `AND.B/W Dn,(xxx).W` — the write-direction mirror of R0166's
own Absolute Short byte/word read direction, mirroring ADD's own
R0078 establishment pattern. From R0166's own byte/word READ-direction
`MATCH = 0xC038`/`0xC078`, write is opmode `100`/`101`
(`MATCH = 0xC138`/`0xC178`), cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DN_AW_MATCH = 0xD138` /
`AM_CPU_OPCODE_ADD_W_DN_AW_MATCH = 0xD178`. Combines R0165's own
extension-word-first read-modify-write ordering with R0164's own
no-base-register address computation, narrowed to byte/word width.
THREE fallible operations per size, sharing one bounds check. A7
aliasing NOT APPLICABLE at either size, re-confirmed for the WRITE
direction too. CCR reuses R0147's own byte/word write-direction
formula unchanged. 39 new tests / 71 new checks (1523 total in
`test_cpu_and`). ZERO test-authoring bugs — the R0166 lesson (deriving
out-of-range addresses fresh per width) was explicitly applied and all
39 new tests passed on the FIRST full build/test run. No new ADR (24th
of AND's own fresh sub-streak; 44th overall since R0123's own
ADR-0008). *** MAJOR MILESTONE: WITH R0167's OWN FREEZE, AND's OWN
ABSOLUTE SHORT MECHANISM REACHES 100% COMPLETION AT EVERY SIZE AND
DIRECTION — the SIXTH of AND's own ten addressing-mode mechanisms to
reach that full state. Six of ten mechanisms are now fully done. ***

**R0168** — FROZEN (2026-08-19, commits `6cced48` feature + `d6f7bed`
freeze). `AND.L (xxx).L,Dn` — AND's own SEVENTH addressing-mode
mechanism, Absolute Long, MC68000 mode 111 with register-field sub-
selector `001` (fixed, distinct from Absolute Short's own `000`).
Same `MASK` shape as R0164 (`0xF1FF`) — only the MATCH's own low 3
bits change from `000` to `001`. `MATCH = 0xC0B9`, cross-checked
against ADD's own actual `AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9`
and MOVE's own actual `AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`.
*** RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations, not
three *** - the 32-bit absolute address is read with a SINGLE
`am_memory_read32` call at `pc+2`, already big-endian; no sign-
extension either, since the value is already full-width. `pc += 6` -
a NEW advancement amount for AND, never used before, but already
established by MOVE's own R0049/ADD's own R0078. A7 aliasing NOT
APPLICABLE by construction. CCR reuses R0144's own formula unchanged.
18 new tests / 35 new checks (1558 total in `test_cpu_and`). ZERO
test-authoring bugs — all 18 new tests passed on the FIRST full
build/test run. No new ADR (25th of AND's own fresh sub-streak; 45th
overall since R0123's own ADR-0008).

**R0169** — FROZEN (2026-08-19, commits `e019962` feature + `f26573a`
freeze). `AND.L Dn,(xxx).L` — the write-direction mirror of R0168's
own Absolute Long read direction, mirroring ADD's own R0079
establishment pattern. `MATCH = 0xC1B9`, from R0168's own `0xC0B9` via
the established `+0x100` write-opmode step, cross-checked against
ADD's own actual `AM_CPU_OPCODE_ADD_L_DN_AL_MATCH = 0xD1B9`. Combines
R0165's own extension-word-first read-modify-write ordering with
R0168's own single-32-bit-read address computation. THREE fallible
operations, re-verified fresh (not assumed from the READ direction's
own two), sharing one bounds check. A7 aliasing NOT APPLICABLE,
re-confirmed for the WRITE direction too. CCR reuses R0145's own
write-direction formula unchanged. 22 new tests / 40 new checks (1598
total in `test_cpu_and`). ZERO test-authoring bugs — all 22 new tests
passed on the FIRST full build/test run. No new ADR (26th of AND's own
fresh sub-streak; 46th overall since R0123's own ADR-0008). *** MAJOR
MILESTONE: WITH R0169's OWN FREEZE, AND's OWN ABSOLUTE LONG MECHANISM
REACHES 100% COMPLETION AT `.L` SIZE, BOTH DIRECTIONS — the SEVENTH of
AND's own ten addressing-mode mechanisms to reach that state at `.L`.
Byte/word wave still outstanding. ***

**R0170** — FROZEN (2026-08-19, commits `f3f9d36` feature + `637ae39`
freeze). `AND.B/W (xxx).L,Dn` — Absolute Long's own byte/word wave,
READ direction only, mirroring ADD's own R0079-R0080 establishment
pattern. From R0168's own `.L` `MATCH = 0xC0B9`, byte is opmode `000`
(`MATCH = 0xC039`) and word is opmode `001` (`MATCH = 0xC079`).
Combines R0146's own two-sided partial-width idiom with R0168's own
single-32-bit-read, no-sign-extension address computation. A7
aliasing NOT APPLICABLE at either size. CCR reuses R0146's own
byte/word formula unchanged. Per AND's own established split-by-
direction convention, READ direction only, both sizes bundled into
one Release. 38 new tests / 68 new checks (1666 total in
`test_cpu_and`). ZERO test-authoring bugs — all 38 new tests passed on
the FIRST full build/test run. No new ADR (27th of AND's own fresh
sub-streak; 47th overall since R0123's own ADR-0008).

**R0171** — FROZEN (2026-08-19, commits `48366e6` feature + `5486b51`
freeze). `AND.B/W Dn,(xxx).L` — the write-direction mirror of R0170's
own Absolute Long byte/word read direction, mirroring ADD's own
R0079-R0080 establishment pattern. From R0170's own byte/word READ-
direction `MATCH = 0xC039`/`0xC079`, write is opmode `100`/`101`
(`MATCH = 0xC139`/`0xC179`), cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DN_AL_MATCH = 0xD139` /
`AM_CPU_OPCODE_ADD_W_DN_AL_MATCH = 0xD179`. Combines R0169's own
extension-word-first read-modify-write ordering with R0168's own
single-32-bit-read address computation, narrowed to byte/word width.
THREE fallible operations per size, sharing one bounds check. A7
aliasing NOT APPLICABLE at either size, re-confirmed for the WRITE
direction too. CCR reuses R0147's own byte/word write-direction
formula unchanged. 40 new tests / 74 new checks (1740 total in
`test_cpu_and`). ZERO test-authoring bugs — all 40 new tests passed on
the FIRST full build/test run (the R0166 lesson on freshly-derived
out-of-range addresses was applied). No new ADR (28th of AND's own
fresh sub-streak; 48th overall since R0123's own ADR-0008). *** MAJOR
MILESTONE: WITH R0171's OWN FREEZE, AND's OWN ABSOLUTE LONG MECHANISM
REACHES 100% COMPLETION AT EVERY SIZE AND DIRECTION — the SEVENTH of
AND's own ten addressing-mode mechanisms to reach that full state.
Seven of ten mechanisms are now fully done. ***

**R0172** — FROZEN (2026-08-19, commits `0a8d25b` feature + `fae55f2`
freeze). `AND.L (d16,PC),Dn` — the EIGHTH AND addressing-mode
mechanism, PC-relative Displacement, mirroring MOVE's own R0053/ADD's
own R0081 establishment pattern. Same `0xF1FF` MASK shape as R0164/
R0168; `MATCH = 0xC0BA` (from R0168's own `0xC0B9`, continuing the
sub-mode-increments-by-1 arithmetic already confirmed at the MOVE, ADD,
and AND mnemonic boundaries). Base = `cpu->pc + 2` (the address of the
extension word itself), reused directly from MOVE's own R0053/ADD's own
R0081 finding — no `read_address_register` call at all, a genuinely new
register role for AND. **RE-VERIFIED FRESH (not assumed): THIS
MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE CONSTRUCTION** —
confirmed via direct inspection of ADD's own R0081 finding and its own
citation of Musashi's own opcode table (no `and ... pcdi d`-shaped
destination row exists anywhere). This is the FIRST AND mechanism to
permanently break the read-then-write-mirror pattern established across
R0144-R0171. TWO fallible Memory operations (extension word, effective
address). CCR reuses R0144's own formula unchanged. A7 aliasing NOT
APPLICABLE, for a THIRD distinct reason within AND's own history (no
An/Dn register operand of any kind — the base is the program counter
itself). `pc += 4`. 20 new tests / 37 new checks (1777 total in
`test_cpu_and`), including a five-sibling non-collision proof (R0144,
R0156, R0164, R0168, R0016, plus MULU.W's opmode-011 shape). ZERO
test-authoring bugs — all 20 new tests passed on the FIRST full
build/test run (the R0081 lesson on matching a non-default `cpu.pc` to
the opcode word's own placement was applied from the outset). No new
ADR (29th of AND's own fresh sub-streak; 49th overall since R0123's own
ADR-0008).

**R0173** — FROZEN (2026-08-19, commits `8b6490a` feature + `c4d1bec`
freeze). `AND.L (d8,PC,Xn),Dn` — the NINTH AND addressing-mode
mechanism, PC-relative Indexed, mirroring MOVE's own R0055/ADD's own
R0083 establishment pattern. Same `0xF1FF` MASK shape as R0172; `MATCH
= 0xC0BB` (from R0172's own `0xC0BA`, continuing the
sub-mode-increments-by-1 arithmetic already confirmed at the MOVE, ADD,
and AND mnemonic boundaries). Combines R0160's own Indexed index-decode
machinery (brief extension word: index type/register/W-L-size bit,
8-bit displacement) unchanged with R0172's own program-counter-as-base
machinery (`cpu->pc + 2` substituted for `read_address_register(cpu,
reg_an)` as the base term only) — the FIRST AND mechanism to combine
"no register base" with "a real register index" in one handler.
**RE-VERIFIED FRESH (not assumed, independently of R0172's own
finding): THIS MECHANISM ALSO HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION** — confirmed via direct inspection of ADD's own R0083
finding and Musashi's own opcode table (no `and ... pcix x`-shaped
destination row exists anywhere). TWO fallible Memory operations
(extension word, effective address). CCR reuses R0144's own formula
unchanged. A7 aliasing NOT APPLICABLE to the base (no base register at
all, same reason as R0172) but APPLICABLE to the index role (reused
from R0160, confirmed in both user mode/usp and supervisor mode/ssp).
`pc += 4`. 24 new tests / 43 new checks (1820 total in `test_cpu_and`),
including an eight-sibling non-collision proof (R0144, R0156, R0160,
R0164, R0168, R0172, R0016, plus MULU.W's opmode-011 shape). ONE
test-authoring bug found and fixed during Gate 4 (`targets_correct_
registers_only`'s own 32-bit destination write collided with and
silently corrupted the extension word at the same address — fixed by
giving the extension word a nonzero displacement so the effective
address lands clear of the extension-word region; the same class of
bug ADD's own R0083 caught at the identical mechanism, independently
re-discovered here since a lesson recorded for one mnemonic's own test
file does not automatically prevent a fresh instance in a different
mnemonic's own test file). No new ADR (30th of AND's own fresh
sub-streak; 50th overall since R0123's own ADR-0008).

**R0174** — FROZEN (2026-08-19, commits `15cfc83` feature + `586400e`
freeze). `AND.B/W (d8,PC,Xn),Dn` — PC-relative Indexed's own byte/word
wave, its own only direction, mirroring ADD's own R0084 establishment
pattern at the identical mechanism. Same `0xF1FF` MASK shape as R0173;
`MATCH = 0xC03B` (byte, from R0173's own `0xC0BB` minus the `010`
opmode's own `0x80` contribution), `MATCH = 0xC07B` (word, minus
`0x40`) — cross-checked against ADD's own identical opmode-substitution
step (`0xD03B`/`0xD07B`) and the cached Musashi source. Base/index
formulas unchanged from R0173's own `.L` finding. TWO fallible Memory
operations per size (extension word, effective address). CCR reuses
R0019's own AND.B/W formula. `pc += 4` at both sizes. Only TWO new
rows, not four, the same structural consequence already established at
R0172-R0173's own precedent (no write direction exists at any size for
this mechanism). **RELEASE GRANULARITY**: byte and word bundled into
ONE Release (no write direction to split against), mirroring ADD's own
R0084 and AND's own R0172-precedent-shaped sibling PC-relative
mechanism. 36 new tests / 67 new checks (1887 total in `test_cpu_and`).
ZERO test-authoring bugs — all 36 new tests passed on the FIRST full
build/test run (R0173's own overlap lesson was applied proactively
from the outset, both in fixed-displacement handler tests and in
computed-per-iteration-displacement repeated tests). No new ADR (31st
of AND's own fresh sub-streak; 51st overall since R0123's own
ADR-0008). *** MAJOR MILESTONE: WITH R0174's OWN FREEZE, AND's OWN
PC-RELATIVE INDEXED MECHANISM REACHES 100% COMPLETION at all three
sizes, its own only direction — the NINTH of AND's own ten
addressing-mode mechanisms to reach that full state. AND's own
addressing-mode surface is now 90% complete (nine of ten mechanisms) —
only Immediate remains. ***

**R0175** — FROZEN (2026-08-19, commits `0a7d0fe` feature + `63a4461`
freeze). `AND.L #imm,Dn` — the TENTH AND FINAL AND addressing-mode
mechanism, Immediate, mirroring MOVE's own R0057/ADD's own R0085
establishment pattern. Same `0xF1FF` MASK shape as R0173/R0174; `MATCH
= 0xC0BC` (from R0173's own `0xC0BB`, continuing the
sub-mode-increments-by-1 arithmetic already confirmed at the MOVE, ADD,
and AND mnemonic boundaries), cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`. *** THE KEY FACT, reused
directly from MOVE's own R0057/ADD's own R0085 finding: immediate
operands are NOT fetched via any effective-address computation at all
- the extension word(s) themselves ARE the operand's own value. The
FIRST AND addressing-mode handler with only ONE fallible Memory
operation total (a single `am_memory_read32` at `cpu->pc + 2`, no
`read_address_register` call at all). **RE-VERIFIED FRESH (not
assumed): THIS MECHANISM HAS NO WRITE DIRECTION, FOR A GENUINELY
DIFFERENT REASON THAN EITHER PC-RELATIVE MECHANISM (R0172/R0173)** —
confirmed via direct inspection of ADD's own R0085 finding and
Musashi's own opcode table: an immediate value has no address at all
to write back to, not even semantically well-formed as a destination
(unlike the PC-relative family's own hardware-forbidden-but-
addressable case). CCR reuses R0144's own formula. `pc += 6`. A7
aliasing NOT APPLICABLE - no register operand of ANY role whatsoever,
not even an index. 21 new tests / 36 new checks (1923 total in
`test_cpu_and`), including AND's own FIRST TEN-sibling non-collision
proof (R0144, R0156, R0160, R0164, R0168, R0172, R0173, R0016, plus
MULU.W's opmode-011 shape) - the final and largest non-collision proof
AND's own addressing-mode surface will ever require. ZERO
test-authoring bugs - all 21 new tests passed on the FIRST full
build/test run. No new ADR (32nd of AND's own fresh sub-streak; 52nd
overall since R0123's own ADR-0008). *** WITH R0175's OWN FREEZE,
AND's OWN ADDRESSING-MODE COVERAGE IS COMPLETE AT `.L` SIZE FOR ALL TEN
MECHANISMS - only the byte/word Immediate wave remains before AND's
own addressing-mode surface is 100% closed. ***

**R0176** — FROZEN (2026-08-19, commits `bc03303` feature + `3a764a6`
freeze). `AND.B/W #imm,Dn` — Immediate's own byte/word second wave for
the (only) read direction, mirroring ADD's own R0086 establishment
pattern at the identical mechanism. Same `0xF1FF` MASK shape as R0175;
`MATCH = 0xC03C` (byte, from R0175's own `0xC0BC` minus `0x80`) and
`MATCH = 0xC07C` (word, minus `0x40`), cross-checked against ADD's own
actual `AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C` /
`AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`. *** THE KEY FACT,
re-verified fresh against ADD's own R0086/MOVE's own R0058 finding: a
byte-sized immediate is read as a FULL 16-bit extension word via
`am_memory_read16`, then masked to its own low 8 bits - NOT a direct
`am_memory_read8` call, a genuine departure from every OTHER byte-sized
AND handler in this project. The WORD form reads the full 16-bit value
directly. `pc += 4` for BOTH sizes (genuinely different from R0175's
own `.L`-size `pc += 6`). ONE fallible Memory operation only, at each
size. CCR reuses R0019's own AND.B/W formula. A7 aliasing NOT
APPLICABLE at either size. **RELEASE GRANULARITY**: byte and word
bundled into ONE Release (no write direction to split against),
mirroring ADD's own R0086 and AND's own R0172/R0174-precedent-shaped
PC-relative mechanisms. 35 new tests / 66 new checks (1989 total in
`test_cpu_and`), including the project's FINAL non-collision proof for
AND's own addressing-mode surface. ZERO test-authoring bugs - all 35
new tests passed on the FIRST full build/test run. No new ADR (33rd of
AND's own fresh sub-streak; 53rd overall since R0123's own ADR-0008).

## *** MAJOR MILESTONE: WITH R0176's OWN FREEZE, AND's OWN ENTIRE
ADDRESSING-MODE SURFACE REACHES 100% COMPLETION ***

All ten mechanisms (plain Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed, Absolute Short, Absolute Long,
PC-relative Displacement, PC-relative Indexed, Immediate), every size
each supports, both directions where real hardware has one (AND has
NO write direction at three mechanisms - PC-relative Displacement,
PC-relative Indexed, and Immediate - each confirmed independently for
a genuinely distinct underlying reason). **This is the FOURTH of the
CPU Architecture milestone's own multi-mnemonic `<ea>` surfaces to
close entirely**, after MOVE's own (R0025-R0058), ADD's own
(R0059-R0086), and SUB's own (R0087-R0122). AND's own `<ea>` phase ran
from R0144 through R0176 (33 Releases).

**R0177** — FROZEN (2026-08-19, commits `cb82fb9` feature + `683920c`
freeze). `OR.L (An),Dn` — OR's own FIRST addressing-mode mechanism,
Address Register Indirect, mirroring AND's own R0144/ADD's own R0059/
SUB's own R0087/CMP's own R0124 establishment pattern for this same
mechanism. Opens OR's own `<ea>` phase. Same `0xF1F8` MASK shape;
`MATCH = 0x8090` (from OR.L Dn,Dn's own `0x8080`, the established
`+0x10` ea-mode step, re-derived fresh from OR's own actual base
value). `read_address_register` reused unchanged, ONE fallible Memory
operation (no extension word). CCR reuses OR.L Dn,Dn's own R0016
formula unchanged (N/Z data-dependent, V/C unconditionally cleared, X
never touched, identical shape to AND's own). A7 aliasing NOT
APPLICABLE at Address Register Indirect (no auto-modify), but
APPLICABLE at the source role itself, confirmed in both privilege
modes. `pc += 2`. 17 new tests / 34 new checks (144 total in
`test_cpu_or`), non-collision confirmed against OR.L Dn,Dn (R0016) and
DIVU.W's own opmode-011 shape. ZERO test-authoring bugs — all 17 new
tests passed on the FIRST full build/test run. No new ADR.

**R0178** — FROZEN (2026-08-19, commits `b0846a2` feature + `0093a40`
freeze). `OR.L Dn,(An)` — the write-direction mirror of OR.L (An),Dn
(R0177), mirroring AND's own R0145/ADD's own R0060/SUB's own R0088
establishment pattern. `MATCH = 0x8190` (from R0177's own `0x8090`,
the established `+0x100` write-opmode step). READ-MODIFY-WRITE,
confirmed by direct inspection of AND's own `handle_and_l_dn_ai`: TWO
fallible Memory operations (destination read, destination write; no
extension word). This is the first genuine implementation spot-check
of OR's own read-modify-write shape, already pre-confirmed via
Musashi at R0124's own Gate 0. CCR reuses R0177's own formula
unchanged. A7 aliasing NOT APPLICABLE (no auto-modify), re-confirmed
for the WRITE direction, but APPLICABLE at the destination role,
confirmed in both privilege modes. `pc += 2`. The "shared bounds
check" finding re-confirmed (a successful destination read always
implies a successful destination write in this project's own flat
Memory model). 20 new tests / 37 new checks (181 total in
`test_cpu_or`), non-collision confirmed against OR.L (An),Dn (R0177),
OR.L Dn,Dn (R0016), and DIVU.W's own opmode-011 shape. ZERO
test-authoring bugs — all 20 new tests passed on the FIRST full
build/test run. No new ADR. *** MILESTONE: WITH R0178's OWN FREEZE,
OR's OWN ADDRESS REGISTER INDIRECT MECHANISM REACHES 100% COMPLETION
AT `.L` SIZE, BOTH DIRECTIONS — the FIRST of OR's own ten
addressing-mode mechanisms to reach that full state. ***

**R0179** — FROZEN (2026-08-19, commits `a13608a` feature + `1151dc6`
freeze). `OR.B/W (An),Dn` — Address Register Indirect's own byte/word
wave, READ direction, mirroring AND's own R0146 establishment pattern.
From R0177's own `MATCH = 0x8090`, byte is opmode `000` (`MATCH =
0x8010`) and word is opmode `001` (`MATCH = 0x8050`), cross-checked
against AND's own actual `0xC010`/`0xC050`. Genuine narrow reads,
narrowing R0177's own address-computation shape. ONE fallible Memory
operation per size. A7 aliasing NOT APPLICABLE for auto-modify but
APPLICABLE at the source role, split across the pair (byte tests
usp/user-mode, word tests ssp/supervisor-mode). `pc += 2` at both
sizes. CCR reuses R0019's own AND.B/W-shaped formula (V/C
unconditionally cleared). Bundled into ONE Release for the READ
direction, matching AND's own R0146 bundling choice. 35 new tests / 64
new checks (245 total in `test_cpu_or`), non-collision confirmed
against OR.L (An),Dn (R0177), OR.B/W Dn,Dn (R0019), each other, and
DIVU.W's own opmode-011 shape. ZERO test-authoring bugs — all 35 new
tests passed on the FIRST full build/test run. No new ADR.

**R0180** — FROZEN (2026-08-19, commits `898fb23` feature + `4f52b35`
freeze). `OR.B/W Dn,(An)` — Address Register Indirect's own byte/word
wave, WRITE direction, mirroring AND's own R0147 establishment
pattern. From R0178's own `MATCH = 0x8190`, byte is opmode `100`
(`MATCH = 0x8110`) and word is opmode `101` (`MATCH = 0x8150`),
cross-checked against AND's own actual `0xC110`/`0xC150`. Narrowed
read-modify-write: `read8`/`read16` then `write8`/`write16` at the
same address, the narrow write functions naturally touching only
their own width (no manual byte-preservation logic needed, confirmed
by a dedicated adjacent-bytes non-clobbering test). TWO fallible
Memory operations per size, same shared-bounds-check behavior as
R0178's own finding. CCR reuses R0178's own formula. A7 aliasing NOT
APPLICABLE for auto-modify but APPLICABLE at the destination role,
split across the pair (byte tests usp/user-mode, word tests
ssp/supervisor-mode). `pc += 2` at both sizes. 37 new tests / 67 new
checks (312 total in `test_cpu_or`), non-collision confirmed against
OR.B/W (An),Dn (R0179), OR.L Dn,(An) (R0178), and OR.B/W Dn,Dn
(R0019). ZERO test-authoring bugs — all 37 new tests passed on the
FIRST full build/test run. No new ADR. *** MAJOR MILESTONE: WITH
R0180's OWN FREEZE, OR's OWN ADDRESS REGISTER INDIRECT MECHANISM
REACHES 100% COMPLETION AT EVERY SIZE AND DIRECTION — the FIRST of
OR's own ten addressing-mode mechanisms fully done, mirroring AND's
own R0144-R0147 milestone. ***

**R0181** — FROZEN (2026-08-19, commits `674da87` feature + `80e396c`
freeze). `OR.L (An)+,Dn` — OR's own SECOND addressing-mode mechanism,
Postincrement, READ direction, mirroring AND's own R0148 establishment
pattern. From R0177's own `MATCH = 0x8090`, Postincrement is ea-mode
`011` (`+0x08` step). `MATCH = 0x8098`, cross-checked against AND's
own actual `0xC098`. READ-THEN-INCREMENT ordering, confirmed by direct
inspection of AND's own `handle_and_l_pi_dn`: source read at the
PRE-increment address first, address register incremented by 4 only on
success. ONE fallible Memory operation. A7 stack-alignment increment
exception NOT APPLICABLE at `.L` size (only matters for byte-size
Postincrement/Predecrement) — A7 register aliasing itself fully
applicable, tested in both privilege modes with the full `+4`
increment. CCR reuses R0177's own formula. `pc += 2`. 19 new tests /
37 new checks (349 total in `test_cpu_or`), non-collision confirmed
against OR.L (An),Dn (R0177), OR.L Dn,Dn (R0016), and DIVU.W's own
opmode-011 shape. ZERO test-authoring bugs — all 19 new tests passed
on the FIRST full build/test run. No new ADR.

**R0182** — FROZEN (2026-08-19, commits `0b5e1f9` feature + `0dd9a91`
freeze). `OR.L Dn,(An)+` — the write-direction mirror of OR.L
(An)+,Dn (R0181), mirroring AND's own R0149 establishment pattern.
`MATCH = 0x8198` (from R0178's own `0x8190`, the established `+0x08`
ea-mode step). READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct
inspection of AND's own `handle_and_l_dn_pi`: read old value, compute
OR result, write it back, THEN increment the address register by 4 —
only after a successful write (the opposite ordering from the read
direction, where the increment follows the READ). TWO fallible Memory
operations. CCR reuses R0178's own formula. A7 exception NOT
APPLICABLE at `.L` size, A7 aliasing itself confirmed in both
privilege modes for the WRITE direction. `pc += 2`. The "shared bounds
check" finding re-confirmed. 19 new tests / 38 new checks (387 total
in `test_cpu_or`), non-collision confirmed against OR.L (An)+,Dn
(R0181) and OR.L Dn,(An) (R0178). ZERO test-authoring bugs — all 19
new tests passed on the FIRST full build/test run. No new ADR. ***
MILESTONE: WITH R0182's OWN FREEZE, OR's OWN POSTINCREMENT MECHANISM
REACHES 100% COMPLETION AT `.L` SIZE, BOTH DIRECTIONS — the SECOND of
OR's own ten mechanisms fully closed at `.L` size (byte/word wave
still outstanding), mirroring AND's own R0148-R0149 milestone. ***

**R0183** — FROZEN (2026-08-19, commits `e708969` feature + `bbfcab7`
freeze). `OR.B/W (An)+,Dn` — Postincrement's own byte/word wave, READ
direction, mirroring AND's own R0150 establishment pattern. From
R0181's own `MATCH = 0x8098`, byte is opmode `000` (`MATCH = 0x8018`)
and word is opmode `001` (`MATCH = 0x8058`), cross-checked against
AND's own actual `0xC018`/`0xC058`. Combines R0179's own narrow-read,
two-sided partial-width OR idiom with R0181's own read-then-increment
Postincrement ordering, INCLUDING the byte-size A7 stack-alignment
exception (`postincrement_byte_amount()`, re-verified fresh for OR by
direct inspection of AND's own `handle_and_b_pi_dn`, not assumed to
transfer merely because AND already reused it). Word size has no such
exception. ONE fallible Memory operation per size. CCR reuses R0179's
own byte/word formula. `pc += 2` at both sizes. 41 new tests / 78 new
checks (465 total in `test_cpu_or`), non-collision confirmed against
OR.L (An)+,Dn (R0181), OR.B/W (An),Dn (R0179), OR.B/W Dn,Dn (R0019),
the sibling byte/word row, and DIVU.W's own opmode-011 shape. ZERO
test-authoring bugs — all 41 new tests passed on the FIRST full
build/test run. No new ADR. *** MILESTONE: WITH R0183's OWN FREEZE,
OR's OWN POSTINCREMENT MECHANISM'S OWN BYTE/WORD WAVE, READ DIRECTION,
REACHES 100% COMPLETION — the write-direction byte/word wave remains
outstanding before Postincrement is genuinely 100% complete at every
size and direction. ***

**R0184** — FROZEN (2026-08-19, commits `327d066` feature + `a120f93`
freeze). `OR.B/W Dn,(An)+` — Postincrement's own byte/word wave, WRITE
direction, mirroring AND's own R0151 establishment pattern. From
R0182's own `MATCH = 0x8198`, byte is opmode `100` (`MATCH = 0x8118`)
and word is opmode `101` (`MATCH = 0x8158`), cross-checked against
AND's own actual `0xC118`/`0xC158`. Combines R0180's own narrow-width
write-direction read-modify-write idiom with R0182's own
read-modify-write-then-increment Postincrement ordering, INCLUDING the
byte-size A7 stack-alignment exception (`postincrement_byte_amount()`,
re-verified fresh for OR's own write direction by direct inspection of
AND's own `handle_and_b_dn_pi`, not assumed to transfer merely because
R0183 already re-verified it for the read direction). Word size has no
such exception. TWO fallible Memory operations per size, sharing one
bounds check at the same address (the "shared bounds check" finding
re-confirmed). CCR reuses R0180's own byte/word write-direction
formula. `pc += 2` at both sizes. 43 new tests / 85 new checks (550
total in `test_cpu_or`), non-collision confirmed against OR.B/W
(An)+,Dn (R0183), OR.B/W Dn,(An) (R0180), OR.B/W Dn,Dn (R0019), the
sibling byte/word row, and DIVU.W's own opmode-011 shape. ZERO
test-authoring bugs — all 43 new tests passed on the FIRST full
build/test run. No new ADR. *** MAJOR MILESTONE: WITH R0184's OWN
FREEZE, OR's OWN POSTINCREMENT MECHANISM REACHES 100% COMPLETION AT
EVERY SIZE AND DIRECTION — the SECOND of OR's own ten addressing-mode
mechanisms to reach that full state, mirroring AND's own R0150-R0151
milestone. ***

**R0185** — FROZEN (2026-08-19, commits `9682569` feature + `42aef5c`
freeze). `OR.L -(An),Dn` — OR's own THIRD addressing-mode mechanism,
Predecrement, mirroring AND's own R0152 establishment pattern (itself
mirroring ADD's own R0066/SUB's own R0095/CMP's own R0128).
`MATCH = 0x80A0`, from OR.L (An),Dn's own R0177 `0x8090` via the
ea-mode `010`→`100` step, cross-checked against AND's own actual
`0xC0A0` (from `0xC090`). DECREMENT-THEN-READ ordering, confirmed by
direct inspection of AND's own `handle_and_l_pd_dn`: the decrement is
computed FIRST into a local, the read happens at the NEW
(post-decrement) address, and the address-register write is committed
ONLY on a successful read — the OPPOSITE ordering from Postincrement's
own read-then-modify (R0181), independently re-confirmed for OR. ONE
fallible Memory operation. A7 aliasing applicable, decrement reaches
usp/ssp itself, tested in both privilege modes with the full `-4`
decrement (no byte-size exception at `.L` size). CCR reuses R0177's
own formula. `pc += 2`. 18 new tests / 39 new checks (589 total in
`test_cpu_or`), non-collision confirmed against OR.L (An),Dn (R0177),
OR.L (An)+,Dn (R0181), OR.L Dn,Dn (R0016), and DIVU.W's own
opmode-011 shape. ZERO test-authoring bugs — all 18 new tests passed
on the FIRST full build/test run. No new ADR. OR's own Predecrement
mechanism is now established at `.L` size, its own READ direction —
the THIRD of OR's own ten addressing-mode mechanisms.

**R0186** — FROZEN (2026-08-19, commits `2ac01f4` feature + `a3f8c74`
freeze). `OR.L Dn,-(An)` — the write-direction mirror of OR.L
-(An),Dn (R0185), mirroring AND's own R0153 establishment pattern.
`MATCH = 0x81A0` (from R0185's own `0x80A0`, the established `+0x100`
write-opmode step), cross-checked against AND's own actual `0xC1A0`
(from `0xC0A0`). DECREMENT-THEN-READ-MODIFY-WRITE, confirmed by direct
inspection of AND's own `handle_and_l_dn_pd`: the decrement is
computed FIRST into a local, the read AND the write both happen at
that SAME new (post-decrement) address, and the address-register write
is committed ONLY after a successful WRITE — not merely after the
read, the opposite of the read-only direction (R0185). TWO fallible
Memory operations, sharing one bounds check at the same address (the
"shared bounds check" finding re-confirmed). CCR reuses R0178's own
write-direction formula. A7 aliasing applicable, decrement reaches
usp/ssp itself. `pc += 2`. 22 new tests / 46 new checks (635 total in
`test_cpu_or`), non-collision confirmed against OR.L -(An),Dn (R0185),
OR.L Dn,(An) (R0178), OR.L Dn,(An)+ (R0182), OR.L Dn,Dn (R0016), and
DIVU.W's own opmode-011 shape. ZERO test-authoring bugs — all 22 new
tests passed on the FIRST full build/test run. No new ADR. ***
MILESTONE: WITH R0186's OWN FREEZE, OR's OWN PREDECREMENT MECHANISM
REACHES 100% COMPLETION AT `.L` SIZE, BOTH DIRECTIONS — the THIRD of
OR's own ten mechanisms fully closed at `.L` size (byte/word wave
still outstanding), mirroring AND's own R0152-R0153 milestone. ***

**R0187** — FROZEN (2026-08-19, commits `9492019` feature + `4702836`
freeze). `OR.B/W -(An),Dn` — Predecrement's own byte/word wave, READ
direction, mirroring AND's own R0154 establishment pattern. From
R0185's own `MATCH = 0x80A0`, byte is opmode `000` (`MATCH = 0x8020`)
and word is opmode `001` (`MATCH = 0x8060`), cross-checked against
AND's own actual `0xC020`/`0xC060`. Combines R0179's own narrow-read,
two-sided partial-width OR idiom with R0185's own decrement-then-read
Predecrement ordering, INCLUDING the byte-size A7 stack-alignment
exception (`predecrement_byte_amount()`, re-verified fresh for OR by
direct inspection of AND's own `handle_and_b_pd_dn`). Word size has no
such exception. ONE fallible Memory operation per size. CCR reuses
R0179's own byte/word formula. `pc += 2` at both sizes. 42 new tests /
79 new checks (714 total in `test_cpu_or`), non-collision confirmed
against OR.L -(An),Dn (R0185), OR.B/W (An),Dn (R0179), OR.B/W
(An)+,Dn (R0183), OR.B/W Dn,Dn (R0019), the sibling byte/word row, and
DIVU.W's own opmode-011 shape. ZERO test-authoring bugs — the
`repeated_n_times_is_reproducible` tests reused AND's own
already-corrected R0154 template directly (pre-initializing every
address the predecrement sequence visits, not just the final one),
avoiding the two test-authoring bugs R0154 itself caught. All 42 new
tests passed on the FIRST full build/test run. No new ADR. ***
MILESTONE: WITH R0187's OWN FREEZE, OR's OWN PREDECREMENT MECHANISM'S
OWN BYTE/WORD WAVE, READ DIRECTION, REACHES 100% COMPLETION — the
write-direction byte/word wave remains outstanding before Predecrement
is genuinely 100% complete at every size and direction. ***

**R0188** — FROZEN (2026-08-19, commits `04488d0` feature + `2d8fe80`
freeze). `OR.B/W Dn,-(An)` — Predecrement's own byte/word wave, WRITE
direction, mirroring AND's own R0155 establishment pattern. From
R0187's own byte/word read-direction `MATCH = 0x8020`/`0x8060`, the
write direction is at the established `+0x100` opmode step
(`MATCH = 0x8120`/`0x8160`),
cross-checked against AND's own actual `0xC120`/`0xC160`. Combines
R0186's own `.L`-size decrement-then-read-modify-write ordering with
R0180's own narrow-width write-direction idiom, INCLUDING the
byte-size A7 stack-alignment exception (re-verified fresh for OR's
own write direction by direct inspection of AND's own
`handle_and_b_dn_pd`). Word size has no such exception. TWO fallible
Memory operations per size, sharing one bounds check (re-confirmed).
CCR reuses R0180's own write-direction formula. `pc += 2` at both
sizes. 42 new tests / 87 new checks (801 total in `test_cpu_or`),
non-collision confirmed against OR.L Dn,-(An) (R0186), OR.B/W
-(An),Dn (R0187), OR.B/W Dn,(An) (R0180), OR.B/W Dn,Dn (R0019), the
sibling byte/word row, and DIVU.W's own opmode-011 shape. ZERO
test-authoring bugs — the `repeated_n_times_is_reproducible` tests
pre-initialized every address the predecrement sequence visits (not
just the final one), directly applying the lesson from AND's own
R0154 bug. All 42 new tests passed on the FIRST full build/test run.
No new ADR. *** MAJOR MILESTONE: WITH R0188's OWN FREEZE, OR's OWN
PREDECREMENT MECHANISM REACHES 100% COMPLETION AT EVERY SIZE AND
DIRECTION — the THIRD of OR's own ten addressing-mode mechanisms to
reach that full state, mirroring AND's own R0154-R0155 milestone. ***

**R0189** — FROZEN (2026-08-19, commits `c286581` feature + `6061928`
freeze). `OR.L (d16,An),Dn` — OR's own FOURTH addressing-mode
mechanism, Displacement, mirroring AND's own R0156 establishment
pattern. `MATCH = 0x80A8` (from OR.L (An),Dn's own R0177 `0x8090`, the
established ea-mode `010`→`101` step, `+0x18`), cross-checked against
AND's own actual `0xC0A8` (from `0xC090`). *** OR's own FIRST
mechanism with an extension word. *** Confirmed by direct inspection
of AND's own `handle_and_l_di_dn`: the 16-bit displacement extension
word is read FIRST at `pc+2`, sign-extended to 32 bits; the effective
address is `An + displacement`; only THEN is the destination read.
TWO fallible Memory operations (extension word, effective address) —
on either failure, `pc` is NOT advanced and nothing commits. No A7
exception (no auto-modify side effect). CCR reuses R0177's own
formula. `pc += 4` for the first time in OR's own history. 22 new
tests / 44 new checks (845 total in `test_cpu_or`), non-collision
confirmed against OR.L (An),Dn (R0177), OR.L (An)+,Dn (R0181), OR.L
-(An),Dn (R0185), OR.L Dn,Dn (R0016), and DIVU.W's own opmode-011
shape. ZERO test-authoring bugs — all 22 new tests passed on the
FIRST full build/test run. No new ADR. OR's own Displacement
mechanism is now established at `.L` size, its own only READ
direction — the FOURTH of OR's own ten addressing-mode mechanisms.

**R0190** — FROZEN (2026-08-19, commits `942a076` feature + `5db90bb`
freeze). `OR.L Dn,(d16,An)` — the write-direction mirror of OR.L
(d16,An),Dn (R0189), mirroring AND's own R0157 establishment pattern.
`MATCH = 0x81A8` (from R0189's own `0x80A8`, the established `+0x100`
write-opmode step), cross-checked against AND's own actual `0xC1A8`
(from `0xC0A8`). EXTENSION-WORD-FIRST READ-MODIFY-WRITE, confirmed by
direct inspection of AND's own `handle_and_l_dn_di`: the extension
word is read FIRST, the effective address is computed, THEN the
destination is read and written at that same address. THREE fallible
Memory operations — a genuinely new count for OR, different from
every prior mechanism's own two-operation write shape. On ANY
failure, `cpu` is completely unmodified and `pc` is NOT advanced. CCR
reuses R0178's own write-direction formula. No A7 exception. `pc +=
4`. 22 new tests / 44 new checks (889 total in `test_cpu_or`),
non-collision confirmed against OR.L (d16,An),Dn (R0189), OR.L
Dn,(An) (R0178), OR.L Dn,Dn (R0016), and DIVU.W's own opmode-011
shape. ZERO test-authoring bugs — all 22 new tests passed on the
FIRST full build/test run. No new ADR. *** MAJOR MILESTONE: WITH
R0190's OWN FREEZE, OR's OWN DISPLACEMENT MECHANISM REACHES 100%
COMPLETION AT `.L` SIZE, BOTH DIRECTIONS — the FOURTH of OR's own ten
addressing-mode mechanisms to reach that state at `.L` (byte/word wave
still outstanding), mirroring AND's own R0156-R0157 milestone. ***

**R0191** — FROZEN (2026-08-19, commits `f9fb855` feature + `8f4c34a`
freeze). `OR.B/W (d16,An),Dn` — Displacement's own byte/word wave,
READ direction, mirroring AND's own R0158 establishment pattern. From
R0189's own `MATCH = 0x80A8`, byte is opmode `000` (`MATCH = 0x8028`)
and word is opmode `001` (`MATCH = 0x8068`), cross-checked against
AND's own actual `0xC028`/`0xC068`. Combines R0179's own narrow-read,
two-sided partial-width OR idiom with R0189's own extension-word-first
Displacement address-computation shape. TWO fallible Memory
operations per size (extension word, effective address). NO A7
exception at either size — Displacement has no auto-modify side
effect at all. CCR reuses R0179's own byte/word formula. `pc += 4` at
both sizes. 43 new tests / 78 new checks (967 total in `test_cpu_or`),
non-collision confirmed against OR.L (d16,An),Dn (R0189), OR.B/W
(An),Dn (R0179), OR.B/W Dn,Dn (R0019), the sibling byte/word row, and
DIVU.W's own opmode-011 shape. ZERO test-authoring bugs — all 43 new
tests passed on the FIRST full build/test run. No new ADR. ***
MILESTONE: WITH R0191's OWN FREEZE, OR's OWN DISPLACEMENT MECHANISM'S
OWN BYTE/WORD WAVE, READ DIRECTION, REACHES 100% COMPLETION — the
write-direction byte/word wave remains outstanding before Displacement
is genuinely 100% complete at every size and direction. ***

**R0192** — FROZEN (2026-08-19, commits `47f239b` feature + `036e1e3`
freeze). `OR.B/W Dn,(d16,An)` — Displacement's own byte/word wave,
WRITE direction, mirroring AND's own R0159 establishment pattern.
From R0191's own byte/word read `MATCH = 0x8028`/`0x8068`, the write
direction is at the established `+0x100` opmode step (`MATCH =
0x8128`/`0x8168`), cross-checked against AND's own actual
`0xC128`/`0xC168`. EXTENSION-WORD-FIRST READ-MODIFY-WRITE AT NARROW
WIDTH, confirmed by direct inspection of AND's own
`handle_and_b_dn_di`/`handle_and_w_dn_di`: combines R0190's own
`.L`-size three-fallible-operation shape with R0180's own narrow-
width write-direction idiom. NO A7 exception at either size,
re-verified fresh for OR's own write direction. THREE fallible Memory
operations per size, sharing one bounds check (re-confirmed). CCR
reuses R0180's own write-direction formula. `pc += 4` at both sizes.
46 new tests / 88 new checks (1055 total in `test_cpu_or`),
non-collision confirmed against OR.L Dn,(d16,An) (R0190), OR.B/W
(d16,An),Dn (R0191), OR.B/W Dn,(An) (R0180), OR.B/W Dn,Dn (R0019),
the sibling byte/word row, and DIVU.W's own opmode-011 shape. ZERO
test-authoring bugs — all 46 new tests passed on the FIRST full
build/test run. No new ADR. *** MAJOR MILESTONE: WITH R0192's OWN
FREEZE, OR's OWN DISPLACEMENT MECHANISM REACHES 100% COMPLETION AT
EVERY SIZE AND DIRECTION — the FOURTH of OR's own ten addressing-mode
mechanisms to reach that full state, mirroring AND's own R0158-R0159
milestone. ***

## Host-Side / Target-Side Validation (as of last freeze, R0192)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check (now also covering `src/hal/`). 11887 total
  checks (1095 in `test_cpu_cmp`, 1989 in `test_cpu_and`, 2128 in
  `test_cpu_sub`, 71 in `test_cpu_clr`, 73 in `test_cpu_not`, 1055 in
  `test_cpu_or`, 5476 across the other fourteen suites). `build-rpi4`
  (independent bare-metal build, unaffected by R0192) unverified this
  Release — no `src/hal/rpi4/` changes since R0123.
- Target-Side (bare-metal Raspberry Pi 4): **APPLICABLE and PASSING
  since R0123** for platform bring-up work; **Not Applicable to R0192**
  (an ordinary CPU `<ea>` Release touching no platform-specific code).
  R0001-R0123 (excluding R0123 itself) remain Not Applicable.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table
- ADR-0008 — Bare-Metal Bootstrap Directory Boundary, Full HAL
  Interface Deferred (R0123)

No new ADR was required from R0006 through R0122 (117 consecutive
Releases). **R0123 broke that streak** — the first Release to
introduce platform-specific code at all is exactly the kind of new
architectural boundary the streak's own reasoning never covered, not a
lapse in its discipline. The streak resumed fresh at R0124 (25
consecutive Releases so far reaching "no new ADR needed": R0124-R0148).

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — deferred since R0003/
  R0004.
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — belongs to a future Machine Timing milestone.
- **The historical Amiga Chip RAM / full memory map** — interim
  1024-byte flat backing store (`AM_MEMORY_INTERIM_SIZE`). Belongs to
  a future Memory System milestone. The real 68000's 16-MB/24-bit
  address bus (and any associated bus masking) is explicitly deferred
  here.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005).
- **Raspberry Pi 4 bare-metal target work beyond R0123's own UART0
  bring-up** — hardware has been available and validated since R0123
  (2026-08-18); ordinary CPU `<ea>` Releases remain host-side-only by
  architectural design (per the Historical Boot milestone deferral
  discussed with Francesco), not because the hardware is unavailable.

**MOVE's own addressing-mode surface: COMPLETE (R0025-R0058).**

**ADD's own addressing-mode surface: COMPLETE (R0059-R0086).** All ten
mechanisms, every size, both directions where real hardware has one:
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE (R0075-R0077).
- Absolute Long: COMPLETE (R0078-R0080).
- PC-relative Displacement: COMPLETE, its own only direction
  (R0081-R0082).
- PC-relative Indexed: COMPLETE, its own only direction
  (R0083-R0084).
- Immediate: COMPLETE, its own only direction (R0085-R0086).

**SUB's own addressing-mode surface: COMPLETE (R0087-R0122).** All ten
mechanisms, every size, both directions where real hardware has one:
- Plain Address Register Indirect: COMPLETE (R0087-R0090).
- Postincrement: COMPLETE (R0091-R0094).
- Predecrement: COMPLETE (R0095-R0098).
- Displacement: COMPLETE (R0099-R0102).
- Indexed: COMPLETE (R0105-R0108).
- Absolute Short: COMPLETE (R0109-R0112).
- Absolute Long: COMPLETE (R0113-R0116).
- PC-relative Displacement: COMPLETE, its own only direction
  (R0117-R0118).
- PC-relative Indexed: COMPLETE, its own only direction
  (R0119-R0120).
- Immediate: COMPLETE, its own only direction (R0121-R0122).

**Architecture review items deferred with named triggers (2026-08-14,
see `aminds_dev_process.md` for the full review):**
- **EA abstraction (`am_cpu_ea_resolve`)** — deferred. Trigger:
  revisit when CMP/AND/OR/EOR open their own `<ea>` phases, since by
  then every address-computation formula is a fully retired question
  (already proven by MOVE/ADD/SUB) and what remains is pure mechanical
  duplication rather than exploratory, independently-verified work. Do
  NOT introduce speculatively before then — the current per-mnemonic
  redundant verification has repeatedly caught real bugs (R0087→R0088,
  R0092, R0096) that a shared abstraction would instead propagate
  silently and universally.
- **PC ownership / transient state (`instruction_pc`/`next_pc`)** —
  deferred. Trigger: the Release that opens the Machine Timing
  milestone, or the first CPU Architecture Release that specifically
  targets TRAP/exception vector delivery — whichever comes first. Per
  ADR-0006's own "Future Implications," this is explicitly Machine
  Timing's decision to make, not CPU Architecture's to make by
  default. Odd-address (Address Error) checking is already tracked
  above as the concrete manifestation of this same deferral.
- **`set_nz_flags` size parameterization** — deferred, low priority.
  Trigger: only if a real defect is ever traced to the existing
  per-call-site cast idiom (148 call sites currently, zero defects
  traced to this pattern in the project's own history as of R0100).
- **`const am_memory_t *` API cleanup** — **DONE (R0103, 2026-08-14).**
  Zero behavioral change, confirmed by an identical total check count
  (7016) before and after. See `releases/R0103_CPU_Memory_Const_Correctness/`.
- **`CLR.B`/`CLR.W`/`NOT.B`/`NOT.W`** — **DONE (R0104, 2026-08-14).**
  Reclassified: this is ordinary register-direct ISA breadth (CLR.L/
  NOT.L are R0006's own `.L`-only forms; same pattern as MOVE's R0009
  and ADD's R0013 byte/word waves), not architectural debt. See
  `releases/R0104_CPU_Clr_Not_Byte_Word/`.

**Both APPROVED architecture-review opportunistic items are now
DONE.** SUB's own `<ea>` sequence resumes at R0105. Only the two
DEFERRED items above (EA abstraction, PC/transient-state) plus the
low-priority `set_nz_flags` parameterization remain outstanding, each
with its own named trigger, not scheduled now.

**CMP's own addressing-mode surface: COMPLETE (R0012, R0015,
R0124-R0143).** All ten mechanisms, every size CMP itself supports,
its own single (comparison) direction throughout (CMP has NO write
direction at any mechanism, ever — see below):
- Dn,Dn: COMPLETE (R0012, R0015).
- Address Register Indirect: COMPLETE (R0124-R0125).
- Postincrement: COMPLETE (R0126-R0127).
- Predecrement: COMPLETE (R0128-R0129).
- Displacement: COMPLETE (R0130-R0131).
- Indexed: COMPLETE (R0132-R0133).
- Absolute Short: COMPLETE (R0134-R0135).
- Absolute Long: COMPLETE (R0136-R0137).
- PC-relative Displacement: COMPLETE, its own only direction
  (R0138-R0139).
- PC-relative Indexed: COMPLETE, its own only direction (R0140-R0141).
- Immediate: COMPLETE, its own only direction (R0142-R0143).

**AND's own addressing-mode surface — Dn,Dn COMPLETE (R0016, R0019).
Address Register Indirect 100% COMPLETE at every size and direction
(R0144-R0147, the FIRST of ten). AND's own Postincrement mechanism is
100% COMPLETE at every size and direction (R0148-R0151, the SECOND).
Predecrement is now 100% COMPLETE at every size and direction
(R0152-R0155, the THIRD). Displacement is now 100% COMPLETE at every
size and direction (R0156-R0159, the FOURTH). Indexed is 100% COMPLETE
at every size and direction (R0160-R0163, the FIFTH). Absolute Short is
100% COMPLETE at every size and direction (R0164-R0167, the SIXTH).
Absolute Long is 100% COMPLETE at every size and direction
(R0168-R0171, the SEVENTH). AND's own EIGHTH addressing-mode mechanism,
PC-relative Displacement, is ESTABLISHED at `.L` size, its own only
direction (R0172) — **CONFIRMED, not merely assumed: this mechanism
has NO write direction, by real hardware construction**, the first AND
mechanism to permanently break the read-then-write-mirror pattern.
AND's own NINTH addressing-mode mechanism, PC-relative Indexed, is now
100% COMPLETE at every size, its own only direction (R0173-R0174) —
**RE-CONFIRMED INDEPENDENTLY: this mechanism also has NO write
direction**, the second AND mechanism to permanently break that
pattern. AND's own TENTH AND FINAL addressing-mode mechanism,
Immediate, is now ESTABLISHED at `.L` size, its own only direction
(R0175) — **RE-CONFIRMED INDEPENDENTLY, FOR A GENUINELY DIFFERENT
REASON: this mechanism also has NO write direction** (an immediate
value has no address to write back to at all, not even semantically
well-formed as a destination), the third AND mechanism to permanently
have no write direction.

**AND's own addressing-mode surface: COMPLETE (R0016, R0019,
R0144-R0176).** All ten mechanisms, every size AND itself supports,
both directions where real hardware has one (AND has NO write
direction at three mechanisms - PC-relative Displacement, PC-relative
Indexed, and Immediate - each confirmed independently for a genuinely
distinct underlying reason):
- Dn,Dn: COMPLETE (R0016, R0019).
- Address Register Indirect: COMPLETE (R0144-R0147).
- Postincrement: COMPLETE (R0148-R0151).
- Predecrement: COMPLETE (R0152-R0155).
- Displacement: COMPLETE (R0156-R0159).
- Indexed: COMPLETE (R0160-R0163).
- Absolute Short: COMPLETE (R0164-R0167).
- Absolute Long: COMPLETE (R0168-R0171).
- PC-relative Displacement: **`.L` size only (R0172) — see gap noted
  below, byte/word wave was never implemented for AND.**
- PC-relative Indexed: COMPLETE, its own only direction (R0173-R0174).
- Immediate: COMPLETE, its own only direction (R0175-R0176).

**KNOWN GAP DISCOVERED 2026-08-20 (during OR's own R0206 Gate 0):
AND.B/W (d16,PC),Dn was NEVER IMPLEMENTED.** Confirmed via direct
`grep` of `include/aminds/am_cpu.h` — no `AM_CPU_OPCODE_AND_B_PCDI_DN`/
`AND_W_PCDI_DN` constants exist anywhere, unlike MOVE (`R0053`+byte/
word), ADD (`R0081`-`R0082`), SUB (`R0117`-`R0118`), and CMP
(`R0138`-`R0139`), each of which correctly implemented BOTH the `.L`
establishment Release AND a following byte/word-wave Release at this
identical mechanism. AND's own R0172 doc even explicitly listed
`AND.B/W (d16,PC),Dn` as a live "Next Release" candidate in its own
Section 15, but R0173 chose PC-relative Indexed instead, and the
byte/word Displacement wave was never subsequently revisited — R0175
jumped straight to Immediate. AND's own "100% COMPLETE" claims
elsewhere in this file (repeated at every subsequent milestone marker
through R0205) are therefore SLIGHTLY INACCURATE for this one
mechanism: AND supports PC-relative Displacement at `.L` size only,
not byte/word, even though real MC68000 hardware supports all three
sizes there. This is a genuine, if minor, functional gap (missing ISA
breadth), not a documentation-only issue. **Not fixed as part of this
discovery** — correcting it would be a new, separate AND-scoped
Release requiring its own Gate 0-5, out of scope for OR's own
in-progress sequence — but tracked here so it is not silently
forgotten. OR's own equivalent mechanism (R0205, `.L` establishment)
correctly proceeds to its own byte/word wave at R0206, following ADD's/
SUB's/CMP's own correct precedent rather than repeating AND's own gap.

**OR's own addressing-mode surface: COMPLETE (R0016, R0019,
R0177-R0210).** All ten mechanisms, every size OR itself supports,
both directions where real hardware has one (OR has NO write direction
at three mechanisms - PC-relative Displacement, PC-relative Indexed,
and Immediate - each confirmed independently for a genuinely distinct
underlying reason, exactly mirroring AND's own shape):
- Dn,Dn: COMPLETE (R0016, R0019).
- Address Register Indirect: COMPLETE (R0177-R0180).
- Postincrement: COMPLETE (R0181-R0184).
- Predecrement: COMPLETE (R0185-R0188).
- Displacement: COMPLETE (R0189-R0192).
- Indexed: COMPLETE (R0193-R0196).
- Absolute Short: COMPLETE (R0197-R0200).
- Absolute Long: COMPLETE (R0201-R0204).
- PC-relative Displacement: COMPLETE, its own only direction
  (R0205-R0206).
- PC-relative Indexed: COMPLETE, its own only direction (R0207-R0208).
- Immediate: COMPLETE, its own only direction (R0209-R0210).

**EOR's own addressing-mode surface: COMPLETE (R0017, R0018,
R0211-R0224).** All SEVEN mechanisms EOR itself supports (not ten —
PC-relative and Immediate forms are permanently out of scope, since
`<ea>` is always EOR's own destination), its own single direction
(read-modify-write) at every mechanism:
- Dn,Dn: COMPLETE (R0017, R0018).
- Address Register Indirect: COMPLETE (R0211-R0212).
- Postincrement: COMPLETE (R0213-R0214).
- Predecrement: COMPLETE (R0215-R0216).
- Displacement: COMPLETE (R0217-R0218).
- Indexed: COMPLETE (R0219-R0220).
- Absolute Short: COMPLETE (R0221-R0222).
- Absolute Long: COMPLETE (R0223-R0224).

**ADDQ/SUBQ's own addressing-mode surface — `ADDQ`'s own `Dn`
destination form is 100% COMPLETE at all three sizes (R0225: `.L`,
R0226: `.B`/`.W`).** Key facts to carry
forward:
- Quick 3-bit data field (bits 11-9, values `1`-`8`, `0` means `8`) is
  wildcarded in MASK/MATCH exactly like a register field, yielding the
  same `0xF1F8` shape used throughout this project for a structurally
  different reason (confirmed via direct Musashi inspection, not
  assumed from the coincidence). CONFIRMED at R0225, not just
  predicted.
- `Dn` destination reuses ADD's/SUB's own byte/word/long CCR formula
  unchanged (R0009/R0011/R0013/R0014) — CONFIRMED at `.L` size (R0225,
  reusing R0010's own `handle_add_l_dn_dn` formula directly).
- **GENUINELY NEW, discovered at R0225's own Gate 0/4, proven by a
  dedicated boundary-sweep regression test**: because the quick data
  operand is always positive and small (1-8), V and C can NEVER both
  be set by ADDQ (unlike general ADD, which can) — the classic
  "two-large-negative-operands" overflow-and-carry case is
  structurally unreachable. A finding with no ADD/SUB/CMP/AND/OR/EOR
  precedent, since none of those mnemonics have an operand
  permanently restricted to a small positive range.
- **`An` destination is 100% COMPLETE for BOTH ADDQ and SUBQ, at both
  word and long size (R0229)** — word/long only (no byte form exists
  on real hardware), and leaves the CCR COMPLETELY UNTOUCHED (not even
  N/Z) — this project's own FIRST flag-untouched handler. Confirmed
  via direct Musashi inspection that `.W` and `.L` compute IDENTICALLY
  (both update the FULL 32-bit register, not just the low 16 bits at
  `.W`) — a genuinely new structural fact with no ADD/SUB/CMP/AND/OR/
  EOR precedent, since no prior mnemonic in this project had an
  address-register destination at all. MOVEA and ADDA themselves
  remain deliberately deferred, unchanged posture, confirmed via
  direct `grep` immediately before R0229 began (not assumed to still
  hold) — R0229 implements only the simpler quick-immediate An forms.
- **`<ea>` memory-destination form: Address Register Indirect is
  100% COMPLETE at all three sizes (R0230-R0231), for BOTH
  mnemonics — the FIRST of the expected seven mechanisms to fully
  close.** Confirmed ordinary read-modify-write, FULL CCR shape
  identical to `Dn` (genuinely different from `An`'s own flag-
  untouched shape, re-verified via direct Musashi inspection rather
  than assumed). Expected to need the same seven mechanisms EOR
  needed (PC-relative/Immediate permanently invalid as a destination).
  Francesco explicitly directed continuing this phase rather than
  pivoting to a fresh family (2026-08-21). R0231's own proactive
  cross-file check found ZERO collisions (contrast R0227's/R0228's own
  two corrections) — the discipline holds regardless of outcome, an
  empty result is still evidence the check ran for real.
- **Postincrement is 100% COMPLETE at all three sizes
  (R0232-R0233), for BOTH mnemonics — the SECOND of the expected
  seven mechanisms to fully close.** Write-back-only-on-success
  ordering re-confirmed by direct inspection of EOR's own R0213
  handler, not assumed from Address Register Indirect's own (no
  auto-modify) shape. A7's own postincrement-by-2 byte-width exception
  confirmed observable for the first time in ADDQ's/SUBQ's own history
  at R0233.
- **Predecrement is 100% COMPLETE at all three sizes (R0234-R0235),
  for BOTH mnemonics — the THIRD of the expected seven mechanisms to
  fully close.** Decrement-before-access ordering re-derived by direct
  inspection of EOR's own R0215 handler, not assumed by mechanical
  mirror-image reasoning from Postincrement's own shape. A7's own
  predecrement-by-2 byte-width exception confirmed observable for the
  first time in ADDQ's/SUBQ's own history at R0235. R0234 also caught
  a genuinely new test-authoring risk specific to this mechanism (its
  own operand address, `An - N`, is the first ADDQ/SUBQ `<ea>` address
  that doesn't equal `An` directly) - the lesson was applied
  PROACTIVELY at R0235's own Gate 0 (pre-planned separated address
  ranges), producing zero test-authoring bugs there, a genuinely
  different outcome from R0234's own reactive discovery.
- **Displacement is 100% COMPLETE at all three sizes (R0236-R0237),
  for BOTH mnemonics — the FOURTH of the expected seven mechanisms to
  fully close.** **The FIRST ADDQ/SUBQ `<ea>` mechanism with an
  extension word**, confirmed by direct inspection of EOR's own R0217/
  R0218 handlers: THREE fallible Memory operations (extension-word
  read, destination read, destination write) instead of every prior
  mechanism's two, `pc += 4` instead of `+= 2` at every size, and NO
  A7 byte-width exception at ANY size since Displacement has no
  auto-modify at all — A7 participates only as a base register via
  `read_address_register`. This is a genuinely DIFFERENT outcome from
  Postincrement's own R0233 finding and Predecrement's own R0235
  finding, both of which DID discover an A7 byte-width exception at
  their own byte/word wave — re-confirmed rather than assumed at
  R0237's own Gate 0/4. CCR reuses R0230's own full-32-bit `<ea>`
  formula at `.L` (R0236) and R0231's own AI byte/word partial-width
  idiom at `.B`/`.W` (R0237). Both R0236 and R0237 pre-applied R0234's
  own address-collision lesson from the start (Displacement's own
  `An + displacement` effective address is, like Predecrement's
  `An - N`, not equal to `An` directly) — zero test-authoring bugs
  resulted at either Release.
- **Indexed is OPEN at `.L` size only (R0238)** — the FIFTH mechanism,
  byte/word wave deferred to R0239. **Indexed's own "brief extension
  word" is GENUINELY MORE COMPLEX than Displacement's own**, confirmed
  by direct inspection of EOR's own R0219 handler: three packed fields
  (index register-file select Dn/An, register-number select,
  word/long size select) plus only an 8-bit displacement (not
  Displacement's own 16-bit field), forming a THREE-term effective
  address (`An + index_value + disp8`). **STILL THREE fallible Memory
  operations — re-confirmed, NOT grown**, despite the greater decoding
  complexity, since the index-register lookup is pure register
  arithmetic, never a Memory access. `pc += 4`, matching Displacement's
  own finding. NO A7 auto-modify exception, and for the FIRST time A7
  is proven correct in TWO distinct roles — base register AND index
  register — across both privilege modes, a genuinely new
  combinatorial surface no prior mechanism exercised. CCR reuses
  R0230's own full-32-bit `<ea>` formula unchanged. R0238 pre-applied
  R0234's own address-collision lesson from the start — zero
  test-authoring bugs resulted.
- **Indexed is 100% COMPLETE at all three sizes (R0238-R0239)** — the
  FIFTH mechanism closed. R0239's own byte/word wave re-confirmed NO
  A7 exception in EITHER register role (base, index), matching
  Displacement's own outcome.
- **Absolute Short and Absolute Long are BOTH 100% COMPLETE at all
  three sizes (R0240, batched)** — the SIXTH and SEVENTH mechanisms,
  closed together in one Release under the new Release Optimization
  Protocol. `MASK = 0xF1FF` (register field fixed, not wildcarded) -
  the first ADDQ/SUBQ `<ea>` mechanism where this differs from
  `0xF1F8`. NEITHER mechanism reads any register at all for the
  destination address. `pc += 6` for Absolute Long, a new value.
  **ADDQ's and SUBQ's own ENTIRE instruction surface (Dn/An
  destinations plus all seven `<ea>` mechanisms) is now 100%
  COMPLETE.**
- **SUBQ's own `Dn` destination form is 100% COMPLETE at all three
  sizes (R0227: `.L`, R0228: `.B`/`.W`)**, matching ADDQ's own
  R0225-R0226 completion. Substitutes SUB's own CCR formula for ADD's
  throughout, confirmed pixel-identical to `handle_sub_l_dn_dn`'s/
  `handle_sub_b_dn_dn`'s/`handle_sub_w_dn_dn`'s own R0011/R0014
  shapes. A genuinely new, symmetric "V and C never both set"
  structural fact was discovered at `.L` (R0227) and re-confirmed at
  `.B`/`.W` (R0228) - re-derived from SUBQ's own overflow/borrow
  formulas at each width, never merely assumed to mirror ADDQ's own
  R0225/R0226 findings. R0228 also surfaced a genuine SECOND cross-
  file Gate-4 correction (`test_cpu_addq.c`'s own independently-
  defined SUBQ.B/W-shaped regressions, encoded with a different data
  field than `test_cpu_subq.c`'s own placeholders, so a targeted hex-
  literal `grep` at R0227's own Gate 0 did not catch it in advance) -
  the lesson carried forward into R0229's own Gate 0 and successfully
  applied there: search by opcode CONCEPT, not just specific hex
  literals, catching all four affected regressions proactively before
  any code was written (zero reactive Gate-4 corrections at R0229).

Key facts still worth restating for any future non-EOR mnemonic, all
requiring per-mnemonic
re-verification against Musashi's own C decode logic, never assumed
from ADD's own finding alone:
- **EOR's own defining structural quirk, CONFIRMED via direct Musashi
  inspection at R0211's own Gate 0**: EOR shares ONE opmode value
  between `Dn,Dn` and every `<ea>` form (distinguished by mode field
  alone, unlike every other mnemonic's own different-opmode-per-
  direction shape), and has only ONE direction per mechanism
  (`<ea> = Dn ^ <ea>`, always read-modify-write, no separate
  read-into-Dn form) - a structural mirror image of AND's/OR's own
  WRITE direction. This halves EOR's own expected Release count per
  mechanism versus AND's/OR's own, and caps its own mechanism count at
  seven instead of ten.
- SUB's own write direction is CONFIRMED read-modify-write
  (`<ea> = <ea> - Dn`), verified directly via the cached Musashi
  source at R0087's own Gate 0 (`M68KMAKE_OP(sub, 32, re, .)`) - not
  merely assumed by analogy with ADD.
- **AND's and OR's own eventual write directions are now CONFIRMED
  read-modify-write** (`res = DX & m68ki_read_32(ea); ...
  m68ki_write_32(ea, res);` for AND, identical shape with `|` for OR) -
  verified directly via the cached Musashi source at R0124's own Gate
  0, ahead of either mnemonic's own `<ea>` work actually beginning, as
  a forward-planning fact. Still worth a fresh spot-check at whichever
  Release first implements each one's own write-direction handler, per
  this project's own "instruction-specific facts must be re-verified
  per mnemonic" discipline - but the general shape is no longer an open
  question.
- **CMP has NO write direction at any mechanism, ever - CONFIRMED, not
  merely a near-certainty**, verified directly via the cached Musashi
  source at R0124's own Gate 0: every `M68KMAKE_OP(cmp, ...)` row uses
  direction `.` (flags only), no `re` row exists for CMP at any size.
  This changes the shape of CMP's entire addressing-mode surface: no
  "write" Release will ever be needed at any of its ten mechanisms,
  roughly halving its own total Release count versus ADD's/SUB's own
  equivalent coverage.
- EOR has a role-reversal quirk already documented at MOVE-adjacent
  work (see EOR's own R0017/R0018 history) - re-confirm whether the
  same reversed-role shape applies once EOR gains `<ea>` support
  beyond Dn,Dn.
- The MASK/MATCH derivation scheme (modes 2-6: `0xF1F8`, `mode_value *
  8`; mode 111: `0xF1FF`, sub-mode increments by 1 per sub-form) is
  expected to hold for every one of these mnemonics too, since it is a
  property of the MC68000's own opcode encoding, not of ADD
  specifically - but each mnemonic's own opcode-class top nibble and
  opmode assignment must be freshly derived from the Motorola PRM/
  Musashi source, not guessed.

- **Every other non-MOVE/non-ADD instruction family's own
  addressing-mode support** — MOVEQ, CLR, NOT, SWAP, EXT
  (single-operand/immediate-only, `<ea>` applicability TBD); JMP, JSR,
  MOVEM, MOVEP, LEA, PEA (not started at all).

## Confirmed cross-cutting findings (apply to every future non-ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at all seven
  mechanisms that HAVE a write direction (Immediate and both
  PC-relative mechanisms permanently have none, for three distinct
  reasons — hardware-forbidden destination, hardware-forbidden
  destination, and "not even semantically well-formed,"
  respectively).
- **Byte/word forms use genuine narrow reads/writes** at every ea-mode
  with an actual effective address. Immediate is the sole exception:
  the "narrowing" instead applies to the extension word's own width/
  interpretation (byte-size quirk: fetched as a full 16-bit word,
  masked to the low byte — reused from MOVE's own R0058 finding).
- **CCR formula is fully general** — reused unchanged at every ADD
  Release, every size, every mechanism, across the ENTIRE addressing-
  mode surface now that it's complete.
- **`read_address_register`/`write_address_register`** — NOT used for
  the BASE role by Absolute Short, Absolute Long, PC-relative
  Displacement, PC-relative Indexed, or Immediate.
- **A "reuse across mnemonic boundary" pattern**: facts that are
  properties of the ADDRESSING MODE ITSELF (base formulas, "no write
  direction" facts, extension-word formats, byte-size quirks) are
  safely reused directly from MOVE's own findings without re-deriving
  via fresh Musashi inspection each time — confirmed successfully
  across ADD's ENTIRE addressing-mode surface (R0059-R0086). Facts
  about a SPECIFIC INSTRUCTION's own semantics (read-modify-write vs.
  overwrite, fallible-operation counts on writes, whether a write
  direction exists at all) must always be re-verified fresh per
  mnemonic — this distinction is expected to matter MORE, not less,
  once SUB/CMP/AND/OR/EOR begin, since their own write-direction facts
  are explicitly flagged above as "likely but unverified."
- **MATCH/MASK derivation for ADD, modes 2-6**: MASK always `0xF1F8`.
  Mode 111: MASK always `0xF1FF`, sub-mode values increment by 1 per
  sub-form — this sequence is now CLOSED for ADD (Immediate, sub-mode
  100, was the last sub-form). The SAME derivation scheme is expected
  to apply to SUB/CMP/AND/OR/EOR's own future `<ea>` mechanisms, but
  each mnemonic's own opcode-class top nibble/opmode assignment must
  be freshly derived, never assumed to match ADD's own numeric values.
- **Test-authoring pitfalls, four independently-tracked categories**:
  (1) boundary/access-width literals must be re-derived exactly for
  the access width in play; (2) a test's own computed target address
  must not overlap the opcode/extension-word's own placement in
  Memory; (3) this project's warnings-as-errors build config catches
  some test mistakes (e.g. out-of-bounds array indexing) at COMPILE
  time, before any test executable runs; (4) [R0096] for a
  non-commutative operation (SUB's `dst - src`, unlike ADD's
  commutative `dst + src`), test literals copy-adapted from a
  commutative mnemonic's own test set must have their operand roles
  re-checked, not copied verbatim — the established pattern for
  "poisoned register participates in the computation" tests is to set
  the OTHER operand to `<poisoned_value> <op> <desired_result>` (e.g.
  `0xDEAD0005u + 4u` for a subtraction expected to yield `4u`), never
  a plain arbitrary literal. All four apply to every future
  addressing-mode Release, regardless of mnemonic.
- **Francesco's own mid-session verification request (2026-08-14)**:
  three technical claims investigated and reported back, none required
  a code change — see `aminds_dev_process.md` for full detail. DURABLE
  LESSON: when Francesco sends a verification request with explicit
  "only intervene if truly necessary," investigate each claim
  independently against the actual code/tests/architecture before
  changing anything.

**R0193** — FROZEN (2026-08-19, commits `9db8cf6` feature + `9732899`
freeze). `OR.L (d8,An,Xn),Dn` — OR's own FIFTH addressing-mode
mechanism, Indexed, mirroring AND's own R0160 establishment pattern
(itself mirroring MOVE's own R0041/ADD's own R0072/SUB's own R0105/
CMP's own R0132). Same `0xF1F8` MASK shape; `MATCH = 0x80B0` (from
OR.L (An),Dn's own R0177 `0x8090`, ea-mode `010`→`110`, `+0x20`),
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_IX_DN_MATCH = 0xC0B0` (from `0xC090`). Reuses
MOVE's/ADD's/SUB's/CMP's/AND's own brief-extension-word index-decode
formula unchanged: bit 15 = index type (Dn/An), bits 14-12 = index
register, bit 11 = index size (word/long), bits 7-0 = 8-bit signed
displacement; effective address = base + index(sign-extended per its
own size bit) + displacement. `read_address_register` reused for both
the base AND the index role. TWO fallible Memory operations (extension
word, effective address). A7 aliasing NOT APPLICABLE to the base (no
auto-modify side effect); APPLICABLE to the index role, re-confirmed
independently for OR at both privilege modes. CCR reuses OR.L
(An),Dn's own R0177 formula unchanged. `pc += 4`. 24 new tests / 42
new checks (1097 total in `test_cpu_or`). ZERO test-authoring bugs —
all 24 new tests passed on the FIRST full build/test run. No new ADR.

OR's own Indexed mechanism is now established at `.L` size, its own
only READ direction — the FIFTH of OR's own ten addressing-mode
mechanisms.

**R0194** — FROZEN (2026-08-19, commits `4365b66` feature + `5253e9e`
freeze). `OR.L Dn,(d8,An,Xn)` — Indexed's own write-direction mirror
to R0193, mirroring AND's own R0161 establishment pattern. Same
`0xF1F8` MASK shape; `MATCH = 0x81B0` (from R0193's own `0x80B0`, the
established `+0x100` write-opmode step), cross-checked against AND's
own actual `AM_CPU_OPCODE_AND_L_DN_IX_MATCH = 0xC1B0` (from `0xC0B0`).
Combines R0190's own `.L`-size three-fallible-operation extension-
word-first read-modify-write shape with R0193's own brief-extension-
word index-decode formula, confirmed by direct inspection of AND's
own `handle_and_l_dn_ix`. THREE fallible Memory operations (extension
word, destination read, destination write), the read and write
sharing one bounds check at the same address (the "shared bounds
check" finding, re-confirmed). A7 aliasing NOT APPLICABLE to the base
role; APPLICABLE to the index role, re-confirmed independently for the
WRITE direction too. CCR reuses OR.L Dn,(An)'s own R0178 write-
direction formula unchanged. `pc += 4`. 24 new tests / 47 new checks
(1144 total in `test_cpu_or`). ZERO test-authoring bugs — all 24 new
tests passed on the FIRST full build/test run. No new ADR.

*** MILESTONE: WITH R0194's OWN FREEZE, OR's OWN INDEXED MECHANISM
REACHES 100% COMPLETION AT `.L` SIZE, BOTH DIRECTIONS — the FIFTH of
OR's own ten addressing-mode mechanisms to reach that state at `.L`.
Byte/word wave still outstanding. ***

**R0195** — FROZEN (2026-08-19, commits `8e45fc3` feature + `a00d38f`
freeze). `OR.B/W (d8,An,Xn),Dn` — Indexed's own byte/word wave, READ
direction, mirroring AND's own R0162 establishment pattern. From
R0193's own `.L` `MATCH = 0x80B0`, byte is opmode `000` (`MATCH =
0x8030`) and word is opmode `001` (`MATCH = 0x8070`), the established
opmode-step substitution used at every prior OR byte/word wave this
segment (R0179, R0183, R0187, R0191). Combines R0179's own narrow-read
two-sided partial-width idiom with R0193's own brief-extension-word
index-decode formula, confirmed by direct inspection of AND's own
`handle_and_b_ix_dn`. NO A7 exception at either size or role — Indexed
has no auto-modify side effect at all, re-confirmed per AND's own
R0162 finding. CCR reuses OR's own forward-role, fixed-V/C-clear,
X-untouched formula unchanged. `pc += 4` at both sizes. Byte and word
bundled into ONE Release (no write direction to split against),
mirroring AND's own R0162/OR's own R0183/R0187/R0191 precedent. 43
new tests / 76 new checks (1220 total in `test_cpu_or`). ZERO
test-authoring bugs — all 43 new tests passed on the FIRST full
build/test run. No new ADR.

*** MILESTONE: WITH R0195's OWN FREEZE, OR's OWN INDEXED MECHANISM'S
OWN BYTE/WORD WAVE REACHES 100% COMPLETION IN THE READ DIRECTION — the
WRITE direction still outstanding. ***

**R0196** — FROZEN (2026-08-19, commits `dee168f` feature + `50f4de1`
freeze). `OR.B/W Dn,(d8,An,Xn)` — Indexed's own byte/word wave, WRITE
direction, mirroring AND's own R0163 establishment pattern, closing
Indexed entirely at every size and direction. From R0195's own
byte/word READ-direction `MATCH = 0x8030`/`0x8070`, write is opmode
`100`/`101` (`MATCH = 0x8130`/`0x8170`) via the established `+0x100`
write-opmode step, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_IX_MATCH = 0xC130` /
`AM_CPU_OPCODE_AND_W_DN_IX_MATCH = 0xC170`. Combines R0192's own
byte/word write-direction three-fallible-operation extension-word-
first read-modify-write shape with R0193's own brief-extension-word
index-decode formula, confirmed by direct inspection of AND's own
`handle_and_b_dn_ix`/`handle_and_w_dn_ix`. THREE fallible Memory
operations per size (extension word, destination read, destination
write), the read and write sharing one bounds check at the same
address (the "shared bounds check" finding, re-confirmed). NO A7
exception at either size, for either the base or the index role,
re-confirmed explicitly for the WRITE direction too, per AND's own
R0163 finding. CCR reuses R0180's own byte/word write-direction
formula unchanged. `pc += 4` at both sizes. 44 new tests / 91 new
checks (1311 total in `test_cpu_or`). ZERO test-authoring bugs — all
44 new tests passed on the FIRST full build/test run. No new ADR.

*** MAJOR MILESTONE: WITH R0196's OWN FREEZE, OR's OWN INDEXED
MECHANISM REACHES 100% COMPLETION AT EVERY SIZE AND DIRECTION,
mirroring AND's own R0162-R0163 milestone. FIVE of OR's own ten
addressing-mode mechanisms are now fully closed — HALFWAY THROUGH OR's
own entire addressing-mode surface. ***

**R0197** — FROZEN (2026-08-19, commits `2236656` feature + `b8d2f95`
freeze). `OR.L (xxx).W,Dn` — OR's own SIXTH addressing-mode mechanism,
Absolute Short, mirroring AND's own R0164 establishment pattern
(itself mirroring MOVE's own R0045/ADD's own R0075). OR's own FIRST
mechanism living in MC68000 addressing mode `111`. From R0177's own
baseline `MATCH = 0x8090` (ea-mode `010`), Absolute Short is ea-mode
`111`, sub-mode `000`: `MATCH = 0x80B8`, cross-checked against AND's
own actual `AM_CPU_OPCODE_AND_L_AW_DN_MATCH = 0xC0B8`. *** A NEW MASK
SHAPE ***: mode `111`'s own low 3 bits are a SUB-MODE SELECTOR, not a
wildcarded register field — `MASK = 0xF1FF` (not `0xF1F8`),
re-verified fresh via direct inspection of AND's own R0164 finding.
Effective address = sign-extend(16-bit extension word) to 32 bits; no
`read_address_register` call at all — the first OR addressing-mode
handler with zero register reads for its own address computation. A7
aliasing NOT APPLICABLE by construction (no register operand at all).
TWO sequential fallible Memory reads (extension word, then effective
address). CCR reuses OR.L (An),Dn's own R0177 formula unchanged.
`pc += 4`. 18 new tests / 35 new checks (1346 total in `test_cpu_or`).
ZERO test-authoring bugs — all 18 new tests passed on the FIRST full
build/test run. No new ADR.

OR's own SIXTH addressing-mode mechanism, Absolute Short, is now
established at `.L` size, read direction only.

**R0198** — FROZEN (2026-08-19, commits `d2ee98d` feature + `c3bd87c`
freeze). `OR.L Dn,(xxx).W` — Absolute Short's own write-direction
mirror to R0197, mirroring AND's own R0165 establishment pattern.
`MATCH = 0x81B8` (from R0197's own `0x80B8`, the established `+0x100`
write-opmode step), cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AW_MATCH = 0xC1B8`. `MASK = 0xF1FF` (identical
to R0197's own mask, unchanged). Combines R0190's own extension-word-
first read-modify-write ordering with R0197's own no-base-register
address computation, confirmed by direct inspection of AND's own
`handle_and_l_dn_aw`. THREE fallible Memory operations (extension
word, destination read, destination write), the read and write
sharing one bounds check at the same address (the "shared bounds
check" finding, re-confirmed). A7 aliasing NOT APPLICABLE, re-
confirmed for the WRITE direction too. CCR reuses R0178's own write-
direction formula unchanged. `pc += 4`. 21 new tests / 39 new checks
(1385 total in `test_cpu_or`). ZERO test-authoring bugs — all 21 new
tests passed on the FIRST full build/test run. No new ADR.

*** MILESTONE: WITH R0198's OWN FREEZE, OR's OWN ABSOLUTE SHORT
MECHANISM IS COMPLETE AT `.L` SIZE, BOTH DIRECTIONS — the SIXTH
mechanism, `.L`-complete, byte/word wave still outstanding. ***

**R0199** — FROZEN (2026-08-19, commits `8e48dec` feature + `83cf11d`
freeze). `OR.B/W (xxx).W,Dn` — Absolute Short's own byte/word wave,
READ direction, mirroring AND's own R0166 establishment pattern. From
R0197's own `.L` `MATCH = 0x80B8`, byte is opmode `000` (`MATCH =
0x8038`) and word is opmode `001` (`MATCH = 0x8078`), the established
opmode step, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_AW_DN_MATCH = 0xC038` /
`AM_CPU_OPCODE_AND_W_AW_DN_MATCH = 0xC078`. `MASK = 0xF1FF` for both.
Combines R0179's own narrow-read two-sided partial-width idiom with
R0197's own no-base-register address computation, confirmed by direct
inspection of AND's own `handle_and_b_aw_dn`. A7 aliasing NOT
APPLICABLE at either size. CCR reuses R0019's own byte/word formula
unchanged. `pc += 4` at both sizes. Byte and word bundled into ONE
Release (no write direction to split against), mirroring AND's own
R0166/OR's own R0183/R0187/R0191/R0195 precedent. 38 new tests / 67
new checks (1452 total in `test_cpu_or`). ZERO test-authoring bugs —
all 38 new tests passed on the FIRST full build/test run; the byte-
and word-direction "out of range address" boundary tests were each
derived fresh for their own access width, deliberately avoiding
AND's own R0166 test-authoring bug in the equivalent category of
test. No new ADR.

*** MILESTONE: WITH R0199's OWN FREEZE, OR's OWN ABSOLUTE SHORT
MECHANISM'S OWN BYTE/WORD WAVE REACHES 100% COMPLETION IN THE READ
DIRECTION — the WRITE direction still outstanding. ***

## Next Atomic Action

**MOVE's, ADD's, SUB's and CMP's own addressing-mode surfaces are all
100% COMPLETE (R0025-R0058, R0059-R0086, R0087-R0122, and R0012/R0015/
R0124-R0143 respectively). R0123 (CPU Bare-Metal Bring-Up) delivered
the milestone's own first-ever successful real-hardware validation.
AND's own addressing-mode surface is NOW ALSO 100% COMPLETE
(R0016, R0019, R0144-R0176). OR's own Address Register Indirect
mechanism is 100% COMPLETE at every size and direction (R0177-R0180,
the FIRST of ten mechanisms). Postincrement is 100% COMPLETE at every
size and direction (R0181-R0184, the SECOND of ten). Predecrement is
100% COMPLETE at every size and direction (R0185-R0188, the THIRD of
ten). Displacement is 100% COMPLETE at every size and direction
(R0189-R0192, the FOURTH of ten). Indexed is 100% COMPLETE at every
size and direction (R0193-R0196, the FIFTH of ten). Absolute Short is
100% COMPLETE at `.L` size, both directions, and byte/word READ
direction (R0197-R0199, the SIXTH of ten) — see above.**

**R0200** — FROZEN (2026-08-19, commits `96c4c98` feature + `dee0a0e`
freeze). `OR.B/W Dn,(xxx).W` — Absolute Short's own byte/word wave,
WRITE direction, mirroring AND's own R0167 establishment pattern,
closing Absolute Short entirely at every size and direction. From
R0199's own byte/word READ-direction `MATCH = 0x8038`/`0x8078`, write
is opmode `100`/`101` (`MATCH = 0x8138`/`0x8178`), cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_B_DN_AW_MATCH = 0xC138` /
`AM_CPU_OPCODE_AND_W_DN_AW_MATCH = 0xC178`. Combines R0198's own
extension-word-first read-modify-write ordering with R0197's own
no-base-register address computation, narrowed to byte/word width.
THREE fallible Memory operations per size, shared bounds check
re-confirmed. A7 aliasing NOT APPLICABLE at either size. CCR reuses
R0180's own byte/word write-direction formula unchanged. `pc += 4` at
both sizes. 40 new tests / 71 new checks (1523 total in
`test_cpu_or`). *** THREE test-authoring bugs caught and fixed during
Gate 4*** — all self-caught by the test suite's own first run: a
`0xFFFF`-poisoned register value copy-adapted from AND's own
`&`-semantics test was NOT a safe identity element for OR's own `|`
semantics (the correct OR identity is `0x0000`, all-zeros, not
all-ones), affecting two "does not misdecode" tests; one further
`repeated_n_times` test asserted the wrong fixed-point value. All
fixed before freeze — see
`releases/R0200_CPU_Or_Absolute_Short_Byte_Word_Write/specs/validation_strategy.md`
for the full account. No new ADR.

*** MAJOR MILESTONE: WITH R0200's OWN FREEZE, OR's OWN ABSOLUTE SHORT
MECHANISM REACHES 100% COMPLETION AT EVERY SIZE AND DIRECTION,
mirroring AND's own R0166-R0167 milestone. SIX of OR's own ten
addressing-mode mechanisms are now fully closed. ***

## Next Atomic Action

**MOVE's, ADD's, SUB's and CMP's own addressing-mode surfaces are all
100% COMPLETE (R0025-R0058, R0059-R0086, R0087-R0122, and R0012/R0015/
R0124-R0143 respectively). R0123 (CPU Bare-Metal Bring-Up) delivered
the milestone's own first-ever successful real-hardware validation.
AND's own addressing-mode surface is NOW ALSO 100% COMPLETE
(R0016, R0019, R0144-R0176). OR's own Address Register Indirect
mechanism is 100% COMPLETE at every size and direction (R0177-R0180,
the FIRST of ten mechanisms). Postincrement is 100% COMPLETE at every
size and direction (R0181-R0184, the SECOND of ten). Predecrement is
100% COMPLETE at every size and direction (R0185-R0188, the THIRD of
ten). Displacement is 100% COMPLETE at every size and direction
(R0189-R0192, the FOURTH of ten). Indexed is 100% COMPLETE at every
size and direction (R0193-R0196, the FIFTH of ten). Absolute Short is
100% COMPLETE at every size and direction (R0197-R0200, the SIXTH of
ten) — see above.**

**R0201** — FROZEN (2026-08-19, commits `b0846c7` feature + `c912afe`
freeze). `OR.L (xxx).L,Dn` — OR's own SEVENTH addressing-mode
mechanism, Absolute Long, mirroring AND's own R0168 establishment
pattern (itself mirroring MOVE's own R0049/ADD's own R0078). Same
`0xF1FF` MASK shape as R0197-R0200 — only the MATCH's own low 3 bits
change from `000` (Absolute Short) to `001` (Absolute Long). `MATCH =
0x80B9` (from R0197's own `0x80B8`, flipping bit 0), cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_L_AL_DN_MATCH = 0xC0B9`
and MOVE's own actual `AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`.
RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations, not
three — the 32-bit absolute address is read with a SINGLE
`am_memory_read32` call at `pc+2`, no sign-extension needed. `pc +=
6` — a NEW advancement amount for OR, never used before in OR's own
history. A7 aliasing NOT APPLICABLE — no register operand at all. CCR
reuses OR.L (An),Dn's own R0177 formula unchanged. 19 new tests / 35
new checks (1558 total in `test_cpu_or`). ZERO test-authoring bugs —
every test literal was derived fresh for OR's own `|` semantics
rather than copy-adapted from AND's own `&` tests, applying the
lesson from R0200's own three self-caught bugs. No new ADR.

OR's own seventh addressing-mode mechanism, Absolute Long, is now
established at `.L` size, read direction only.

**R0202** — FROZEN (2026-08-19, commits `2a515bd` feature + `bd31a54`
freeze). `OR.L Dn,(xxx).L` — Absolute Long's own write-direction
mirror to R0201, mirroring AND's own R0169 establishment pattern.
`MATCH = 0x81B9` (from R0201's own `0x80B9`, the established `+0x100`
write-opmode step), cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9`. `MASK = 0xF1FF` (identical
to R0201's own mask, unchanged). Combines R0198's own extension-word-
first read-modify-write ordering with R0201's own single-32-bit-read,
no-sign-extension address computation, confirmed by direct inspection
of AND's own `handle_and_l_dn_al`. THREE fallible Memory operations
(address-word read, destination read, destination write) —
re-verified fresh, not assumed from the READ direction's own
TWO-operation count. A7 aliasing NOT APPLICABLE, re-confirmed for the
WRITE direction too. CCR reuses R0178's own write-direction formula
unchanged. `pc += 6`. 22 new tests / 40 new checks (1598 total in
`test_cpu_or`). ZERO test-authoring bugs — every test literal derived
fresh for OR's own `|` semantics, continuing the discipline from
R0201. No new ADR.

*** MILESTONE: WITH R0202's OWN FREEZE, OR's OWN ABSOLUTE LONG
MECHANISM IS COMPLETE AT `.L` SIZE, BOTH DIRECTIONS — the SEVENTH
mechanism, `.L`-complete, byte/word wave still outstanding. ***

**R0203** — FROZEN (2026-08-20, commits `7b7f07c` feature + `b5d40e1`
freeze). `OR.B/W (xxx).L,Dn` — Absolute Long's own byte/word wave,
READ direction, mirroring AND's own R0170 establishment pattern. Same
`0xF1FF` MASK shape as R0201/R0202; `MATCH = 0x8039` (byte, from
R0201's own `0x80B9`, `-0x80`) and `MATCH = 0x8079` (word, `-0x40`),
the established opmode-weight arithmetic, cross-checked against AND's
own actual `AM_CPU_OPCODE_AND_B_AL_DN_MATCH = 0xC039` /
`AM_CPU_OPCODE_AND_W_AL_DN_MATCH = 0xC079`. Combines R0201's own
no-register, single-32-bit-read, no-sign-extension address computation
with R0179's own narrow-read two-sided partial-width idiom. TWO
fallible Memory operations per size (address word, effective address).
CCR reuses R0019's own OR.B/W formula. A7 aliasing NOT APPLICABLE at
either size — no register operand at all. `pc += 6` at both sizes.
**RELEASE GRANULARITY**: byte and word bundled into ONE Release (no
write direction to split against in this half of the wave), mirroring
AND's own R0170/OR's own R0183/R0187/R0191/R0195/R0199 precedent. 39
new tests / 68 new checks (1666 total in `test_cpu_or`: 20 byte, 19
word — word direction correctly omits a duplicate "high addresses are
not sign extended" test, that fact proven once in the byte direction
per the R0170 precedent). ZERO test-authoring bugs — every
"poisoned register" literal re-derived fresh for OR's own `|`
semantics, continuing the discipline from R0200/R0201/R0202. No new
ADR.

*** MILESTONE: WITH R0203's OWN FREEZE, OR's OWN ABSOLUTE LONG
MECHANISM'S OWN BYTE/WORD WAVE IS 100% COMPLETE IN THE READ DIRECTION
— the WRITE direction (`OR.B/W Dn,(xxx).L`) is the only piece
remaining before Absolute Long reaches full completion, the SEVENTH of
OR's own ten mechanisms. ***

**R0204** — FROZEN (2026-08-20, commits `19330ee` feature + `d9a61e4`
freeze). `OR.B/W Dn,(xxx).L` — Absolute Long's own byte/word wave,
WRITE direction, mirroring AND's own R0171 establishment pattern. Same
`0xF1FF` MASK shape as R0201-R0203; `MATCH = 0x8139` (byte, from
R0203's own `0x8039`, the established `+0x100` write-opmode step) and
`MATCH = 0x8179` (word, from R0203's own `0x8079`), cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_B_DN_AL_MATCH = 0xC139` /
`AM_CPU_OPCODE_AND_W_DN_AL_MATCH = 0xC179`. Combines R0202's own
extension-word-first read-modify-write ordering with R0201's own
no-register, single-32-bit-read, no-sign-extension address
computation, narrowed to byte/word width. THREE fallible Memory
operations per size (address-word read, destination read, destination
write), the shared-bounds-check finding re-confirmed. CCR reuses
R0180's own byte/word write-direction formula. A7 aliasing NOT
APPLICABLE at either size, re-confirmed for the WRITE direction too.
`pc += 6` at both sizes. **RELEASE GRANULARITY**: byte and word
bundled into ONE Release, mirroring AND's own R0171/OR's own
R0184/R0188/R0192/R0196/R0200 precedent. 41 new tests / 74 new checks
(1740 total in `test_cpu_or`). ZERO test-authoring bugs — every
"poisoned register" literal re-derived fresh for OR's own `|`
semantics, continuing the discipline from R0200-R0203. No new ADR.

*** MAJOR MILESTONE: WITH R0204's OWN FREEZE, OR's OWN ABSOLUTE LONG
MECHANISM REACHES 100% COMPLETION AT EVERY SIZE AND DIRECTION — the
SEVENTH of OR's own ten addressing-mode mechanisms to reach that full
state. ***

**R0205** — FROZEN (2026-08-20, commits `ce7fa23` feature + `9a7a02b`
freeze). `OR.L (d16,PC),Dn` — the EIGHTH OR addressing-mode mechanism,
PC-relative Displacement, mirroring MOVE's own R0053/ADD's own R0081/
AND's own R0172 establishment pattern. Same `0xF1FF` MASK shape as
R0197-R0204; `MATCH = 0x80BA` (from R0201's own `0x80B9`, continuing
the sub-mode-increments-by-1 arithmetic already confirmed at the MOVE,
ADD, AND, and OR mnemonic boundaries), cross-checked against AND's own
actual `AM_CPU_OPCODE_AND_L_PCDI_DN_MATCH = 0xC0BA`. Base = `cpu->pc +
2` (the address of the extension word itself), reused directly from
MOVE's own R0053/ADD's own R0081/AND's own R0172 finding — no
`read_address_register` call at all, a genuinely new register role for
OR. **RE-VERIFIED FRESH, NOT ASSUMED: THIS MECHANISM HAS NO WRITE
DIRECTION, BY REAL HARDWARE CONSTRUCTION** — confirmed via direct
inspection of AND's own R0172 finding and its own citation of
Musashi's own opcode table (no `or ... pcdi d`-shaped destination row
exists anywhere). This is the FIRST OR mechanism to permanently break
the read-then-write-mirror pattern established across R0177-R0204.
TWO fallible Memory operations (extension word, effective address).
CCR reuses R0177's own OR.L (An),Dn formula. A7 aliasing NOT
APPLICABLE, for a THIRD distinct reason within OR's own history (no
An/Dn register operand of any kind — the base is the program counter
itself). `pc += 4`. 20 new tests / 37 new checks (1777 total in
`test_cpu_or`), including a five-sibling non-collision proof (R0177,
R0189, R0197, R0201, R0016, plus DIVU.W's own opmode-011 shape). ZERO
test-authoring bugs — the R0081/R0172 lesson (opcode word placement
must match a non-default `cpu.pc`) was applied from the outset, and
every "poisoned register" literal was re-derived fresh for OR's own
`|` semantics. No new ADR.

**IMPORTANT DISCOVERY DURING THIS RELEASE'S OWN GATE 0: AND's own
equivalent mechanism (R0172) was found to have NEVER received a
byte/word wave** — unlike MOVE/ADD/SUB/CMP, which all correctly
implemented `AND.B/W (d16,PC),Dn`'s counterpart. This is recorded as a
genuine architectural gap in the Known Architectural Gaps Registry
above (AND's own section), not silently repeated for OR — OR's own
sequence correctly proceeds to its own byte/word wave next.

**R0206** — FROZEN (2026-08-20, commits `1a9f36c` feature + `83829ed`
freeze). `OR.B/W (d16,PC),Dn` — PC-relative Displacement's own
byte/word wave, its own only direction, mirroring ADD's own R0082/
SUB's own R0118/CMP's own R0139 establishment pattern at the identical
mechanism (deliberately NOT mirroring AND's own R0172 transition, per
the gap noted above). Same `0xF1FF` MASK shape as R0205; `MATCH =
0x803A` (byte, from R0205's own `0x80BA` minus the `010` opmode's own
`0x80` contribution) and `MATCH = 0x807A` (word, minus `0x40`), the
established opmode-weight arithmetic, cross-checked against ADD's own
actual `AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH = 0xD03A` /
`AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH = 0xD07A` and SUB's own actual
`AM_CPU_OPCODE_SUB_B_PCDI_DN_MATCH = 0x903A` /
`AM_CPU_OPCODE_SUB_W_PCDI_DN_MATCH = 0x907A`. Base = `cpu->pc + 2`
unchanged from R0205's own finding, combined with R0179's own
narrow-read two-sided partial-width OR idiom. TWO fallible Memory
operations per size (extension word, effective address). NO WRITE
DIRECTION at either size, re-confirmed unchanged from R0205's own
finding. A7 aliasing NOT APPLICABLE at either size, reused from
R0205's own finding. CCR reuses R0019's own byte/word formula. `pc +=
4` at both sizes. **RELEASE GRANULARITY**: byte and word bundled into
ONE Release (no write direction to split against), mirroring ADD's own
R0082/SUB's own R0118/CMP's own R0139/OR's own R0183/R0187/R0191/
R0195/R0199 precedent. 40 new tests / 67 new checks (1844 total in
`test_cpu_or`). ZERO test-authoring bugs — every "poisoned register"
literal re-derived fresh for OR's own `|` semantics, continuing the
discipline from R0200-R0205. No new ADR.

*** MAJOR MILESTONE: WITH R0206's OWN FREEZE, OR's OWN PC-RELATIVE
DISPLACEMENT MECHANISM REACHES 100% COMPLETION AT ALL THREE SIZES, ITS
OWN ONLY DIRECTION — the EIGHTH of OR's own ten addressing-mode
mechanisms to reach that full state. OR's own addressing-mode surface
is now 80% complete (eight of ten mechanisms). ***

**R0207** — FROZEN (2026-08-20, commits `ca61d47` feature + `b9b6e74`
freeze). `OR.L (d8,PC,Xn),Dn` — the NINTH OR addressing-mode
mechanism, PC-relative Indexed, mirroring MOVE's own R0055/ADD's own
R0083/AND's own R0173 establishment pattern. Same `0xF1FF` MASK shape
as R0205-R0206; `MATCH = 0x80BB` (from R0205's own `0x80BA`,
continuing the sub-mode-increments-by-1 arithmetic already confirmed
at the MOVE, ADD, AND, and OR mnemonic boundaries), cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH = 0xC0BB`.
Combines R0193's own Indexed index-decode machinery (brief extension
word: index type/register/W-L-size bit, 8-bit displacement) unchanged
with R0205's own program-counter-as-base machinery (`cpu->pc + 2`
substituted for `read_address_register(cpu, reg_an)` as the base term
only) — the FIRST OR mechanism to combine "no register base" with "a
real register index" in one handler. **RE-VERIFIED FRESH,
INDEPENDENTLY OF R0205's OWN FINDING (not assumed transitively): THIS
MECHANISM ALSO HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION** — confirmed via direct inspection of AND's own R0173
finding and Musashi's own opcode table (no `or ... pcix x`-shaped
destination row exists anywhere). TWO fallible Memory operations
(extension word, effective address). CCR reuses R0177's own formula
unchanged. A7 aliasing NOT APPLICABLE to the base (no base register at
all, same reason as R0205) but APPLICABLE to the index role (reused
from R0193, confirmed in both user mode/usp and supervisor mode/ssp).
`pc += 4`. 25 new tests / 43 new checks (1887 total in `test_cpu_or`),
including an eight-sibling non-collision proof (R0177, R0189, R0193,
R0197, R0201, R0205, R0016, plus DIVU.W's own opmode-011 shape). ZERO
test-authoring bugs — the AND R0173 test-authoring hazard (destination
write colliding with the extension word's own address) was flagged in
advance during this Release's own Gate 0 and successfully avoided from
the outset. No new ADR.

**R0208** — FROZEN (2026-08-20, commits `2b0376b` feature + `d68b6bf`
freeze). `OR.B/W (d8,PC,Xn),Dn` — PC-relative Indexed's own byte/word
wave, its own only direction, mirroring ADD's own R0084/AND's own
R0174 establishment pattern at the identical mechanism. Same `0xF1FF`
MASK shape as R0207; `MATCH = 0x803B` (byte, from R0207's own `0x80BB`
minus the `010` opmode's own `0x80` contribution) and `MATCH = 0x807B`
(word, minus `0x40`), cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B` /
`AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B` and AND's own actual
`AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH = 0xC03B` /
`AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH = 0xC07B`. Base/index formulas
unchanged from R0207's own `.L` finding, narrowed to byte/word width
combined with R0179's own narrow-read two-sided partial-width OR
idiom. TWO fallible Memory operations per size (extension word,
effective address). NO WRITE DIRECTION at either size, re-confirmed
unchanged from R0207's own finding. A7 aliasing NOT APPLICABLE to the
base at either size; APPLICABLE to the index role at either size,
reused from R0193's/R0207's own finding. CCR reuses R0019's own
byte/word formula. `pc += 4` at both sizes. Only TWO new rows, not
four, the same structural consequence already established at
R0205-R0207's own precedent. **RELEASE GRANULARITY**: byte and word
bundled into ONE Release, mirroring ADD's own R0084/AND's own
R0174/OR's own R0183/R0187/R0191/R0195/R0199/R0206 precedent. 37 new
tests / 67 new checks (1954 total in `test_cpu_or`). ZERO
test-authoring bugs — R0207's own overlap-avoidance discipline
(target addresses deliberately clear of the opcode/extension-word
region) was applied proactively from the outset. No new ADR.

*** MAJOR MILESTONE: WITH R0208's OWN FREEZE, OR's OWN PC-RELATIVE
INDEXED MECHANISM REACHES 100% COMPLETION AT EVERY SIZE, ITS OWN ONLY
DIRECTION — the NINTH of OR's own ten addressing-mode mechanisms to
reach that full state. OR's own addressing-mode surface is now 90%
complete (nine of ten mechanisms) — only Immediate remains. ***

**R0209** — FROZEN (2026-08-20, commits `3fa00d5` feature + `46ae5fc`
freeze). `OR.L #imm,Dn` — the TENTH AND FINAL OR addressing-mode
mechanism, Immediate, mirroring MOVE's own R0057/ADD's own R0085/
AND's own R0175 establishment pattern. Same `0xF1FF` MASK shape as
R0207-R0208; `MATCH = 0x80BC` (from R0207's own `0x80BB`, continuing
the sub-mode-increments-by-1 arithmetic already confirmed at the
MOVE, ADD, AND, and OR mnemonic boundaries), cross-checked against
AND's own actual `AM_CPU_OPCODE_AND_L_IMM_DN_MATCH = 0xC0BC` and
ADD's own actual `AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`. *** THE
KEY FACT, reused from MOVE/ADD/AND: immediate operands are NOT
fetched via any effective-address computation at all — the extension
word(s) themselves ARE the operand's own value. *** The FIRST OR
addressing-mode handler with only ONE fallible Memory operation total
(a single `am_memory_read32` at `cpu->pc + 2`, no
`read_address_register` call at all). **RE-VERIFIED FRESH: THIS
MECHANISM HAS NO WRITE DIRECTION, FOR A GENUINELY DIFFERENT REASON
THAN EITHER PC-RELATIVE MECHANISM (R0205/R0207)** — an immediate
value has no address at all to write back to, not even semantically
well-formed as a destination. CCR reuses R0177's own formula. `pc +=
6`. A7 aliasing NOT APPLICABLE — no register operand of ANY role
whatsoever, not even an index. 21 new tests / 36 new checks (1990
total in `test_cpu_or`), including OR's own FIRST TEN-sibling
non-collision proof (R0177, R0189, R0193, R0197, R0201, R0205, R0207,
R0016, plus DIVU.W's own opmode-011 shape) — the final and largest
non-collision proof OR's own addressing-mode surface will ever
require. ZERO test-authoring bugs — every "poisoned register" literal
re-derived fresh for OR's own `|` semantics. No new ADR.

*** WITH R0209's OWN FREEZE, OR's OWN ADDRESSING-MODE COVERAGE IS
COMPLETE AT `.L` SIZE FOR ALL TEN MECHANISMS — only the byte/word
Immediate wave remains before OR's own addressing-mode surface is
100% closed. ***

**R0210** — FROZEN (2026-08-20, commits `7acd5d8` feature + `b39e6e5`
freeze). `OR.B/W #imm,Dn` — Immediate's own byte/word second wave for
the (only) read direction, mirroring ADD's own R0086/AND's own R0176
establishment pattern at the identical mechanism. Same `0xF1FF` MASK
shape as R0209; `MATCH = 0x803C` (byte, from R0209's own `0x80BC`,
subtracting `0x80`) and `MATCH = 0x807C` (word, subtracting `0x40`) —
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_IMM_DN_MATCH = 0xC03C` /
`AM_CPU_OPCODE_AND_W_IMM_DN_MATCH = 0xC07C` and ADD's own actual
`AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C` /
`AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`. *** THE KEY FACT,
re-verified fresh against AND's own R0176 finding and Musashi's own
`m68ki_read_imm_8`: a byte-sized immediate is read as a FULL 16-bit
extension word via `am_memory_read16`, then masked to its own low 8
bits — NOT a direct `am_memory_read8` call, a genuine departure from
every OTHER byte-sized OR handler in this project. *** The WORD form
reads the full 16-bit value directly. `pc += 4` for BOTH sizes
(genuinely different from R0209's own `.L`-size `pc += 6`). ONE
fallible Memory operation only, at each size. CCR reuses R0019's own
OR.B/W formula. A7 aliasing NOT APPLICABLE at either size. **RELEASE
GRANULARITY**: byte and word bundled into ONE Release (no write
direction to split against), mirroring ADD's own R0086/AND's own
R0176/OR's own R0183/R0187/R0191/R0195/R0199/R0206/R0208 precedent. 36
new tests / 66 new checks (2056 total in `test_cpu_or`: 18 byte, 18
word), including the project's FINAL non-collision proof for OR's own
addressing-mode surface. ZERO test-authoring bugs — all 36 new tests
passed on the FIRST full build/test run; every "poisoned register"
literal re-derived fresh for OR's own `|` semantics. No new ADR.

## *** MAJOR MILESTONE: WITH R0210's OWN FREEZE, OR's OWN ENTIRE
ADDRESSING-MODE SURFACE REACHES 100% COMPLETION ***

All ten mechanisms (plain Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed, Absolute Short, Absolute Long,
PC-relative Displacement, PC-relative Indexed, Immediate), every size
each supports, both directions where real hardware has one (OR has NO
write direction at three mechanisms - PC-relative Displacement,
PC-relative Indexed, and Immediate - each confirmed independently for
a genuinely distinct underlying reason, exactly mirroring AND's own
shape). **This is the FIFTH of the CPU Architecture milestone's own
multi-mnemonic `<ea>` surfaces to close entirely**, after MOVE's own
(R0025-R0058), ADD's own (R0059-R0086), SUB's own (R0087-R0122), and
AND's own (R0144-R0176). OR's own `<ea>` phase ran from R0177 through
R0210 (34 Releases). `test_cpu_or` now stands at 2056 checks.

**R0211** — FROZEN (2026-08-21, commits `f1bb5a4` feature + `fc8eab7`
freeze). `EOR.L Dn,(An)` — EOR's own FIRST addressing-mode mechanism,
Address Register Indirect, opening EOR's own `<ea>` phase, the final
mnemonic in the CMP/AND/OR/EOR family. Same `0xF1F8` MASK shape as
every prior `<ea>` mechanism; `MATCH = 0xB190` (from EOR.L Dn,Dn's own
`0xB180`, the established `+0x10` ea-mode step). **GENUINE GATE 0
RESEARCH PERFORMED BEFORE ANY CODE WAS WRITTEN, using the cached
Musashi source (`m68k_in.c`) directly** — confirmed a genuinely
different structural shape from every other mnemonic in this project:
EOR uses the SAME opmode value (`110` for `.L`) for BOTH `Dn,Dn` (mode
fixed at `000`) AND every `<ea>` form (mode `010`-`111`), distinguished
purely by the mode field, not by a different opmode as AND/OR/ADD/SUB/
CMP each do. Also confirmed: EOR's `<ea>` form is ALWAYS
read-modify-write at `<ea>` (`<ea> = Dn ^ <ea>`, verified directly
from Musashi's own `eor_32_._.` handler), with NO separate "read `<ea>`
into Dn" direction at all — a structural mirror image of AND's/OR's
own WRITE direction, meaning EOR needs only ONE Release per mechanism
where AND/OR each needed two. TWO fallible Memory operations
(destination read, destination write; no extension word). CCR reuses
R0017's own Dn,Dn formula. A7 aliasing NOT APPLICABLE at Address
Register Indirect (no auto-modify) but APPLICABLE at the destination
role, confirmed in both privilege modes. `pc += 2`. 20 new tests / 36
new checks (154 total in `test_cpu_eor`), non-collision confirmed
against EOR.L Dn,Dn (R0017), the pre-existing CMPA.L-shaped
regression, and the pre-existing CMPM.L-shaped regression. ZERO
test-authoring bugs — all 20 new tests passed on the FIRST full
build/test run. No new ADR.

**R0212** — FROZEN (2026-08-21, commits `e2b4e6f` feature + `c69f3bb`
freeze). `EOR.B/W Dn,(An)` — the byte/word wave completing EOR's own
FIRST addressing-mode mechanism, Address Register Indirect. Same
`0xF1F8` MASK shape as R0211; `MATCH = 0xB110` (byte, from R0211's own
`0xB190` via `-0x80`) and `MATCH = 0xB150` (word, via `-0x40`) — both
re-derived fresh from EOR's own actual `0xB190` base value. No new
structural finding: this Release combines two already-proven idioms
(R0211's own read-modify-write-at-`<ea>` shape, AND's/OR's own
narrow-width partial-write idiom), exactly as predicted at R0211's own
Gate 0. TWO fallible Memory operations per size (destination read,
destination write; no extension word). CCR reuses R0018's own EOR.B/W
Dn,Dn formula. A7 aliasing APPLICABLE at the destination role, split
per privilege mode across the two sizes (user mode via byte, ssp via
word) per this project's own established practice. `pc += 2` at both
sizes. 40 new tests / 78 new checks (232 total in `test_cpu_eor`),
non-collision confirmed against EOR.L Dn,(An) (R0211), EOR.B/W Dn,Dn
(R0018), the CMPA.L-shaped regression, and the CMPM.B/W-shaped
regressions. ZERO test-authoring bugs — all 40 new tests passed on the
FIRST full build/test run. No new ADR. **This closes EOR's own Address
Register Indirect mechanism ENTIRELY — in just TWO Releases
(R0211-R0212), versus AND's/OR's own FOUR apiece**, since EOR's `<ea>`
form is always read-modify-write with no separate write-direction
Release to split against.

**R0213** — FROZEN (2026-08-21, commits `be4cb2a` feature + `19ebca7`
freeze). `EOR.L Dn,(An)+` — EOR's own SECOND addressing-mode
mechanism, Postincrement, its own only direction. Same `0xF1F8` MASK
shape; `MATCH = 0xB198`, from R0211's own `0xB190` via the same
`+0x08` ea-mode step AND's own R0145→R0149 and OR's own R0178→R0182
each used at this mechanism. No new structural finding: READ-MODIFY-
WRITE THEN INCREMENT, combining R0211's own read-modify-write-at-`<ea>`
shape with AND's/OR's own read-modify-write-then-increment ordering,
confirmed by direct inspection of AND's own `handle_and_l_dn_pi` — the
increment is strictly conditioned on write success, and since EOR
reads and writes the SAME pre-increment address (unlike AND's/OR's own
separate-destination shape), the increment step is unambiguous. TWO
fallible Memory operations. A7 exception NOT APPLICABLE at `.L` size
(the `+2` stack-alignment exception only matters for byte size). CCR
reuses R0211's own formula unchanged. `pc += 2`. 21 new tests / 41 new
checks (274 total in `test_cpu_eor`), non-collision confirmed against
EOR.L Dn,Dn (R0017), EOR.L Dn,(An) (R0211), the CMPA.L-shaped
regression, and the CMPM.L-shaped regression. ZERO test-authoring bugs
— all 21 new tests passed on the FIRST full build/test run. No new
ADR.

**R0214** — FROZEN (2026-08-21, commits `3e1d4be` feature + `d0f9d04`
freeze). `EOR.B/W Dn,(An)+` — the byte/word wave completing EOR's own
SECOND addressing-mode mechanism, Postincrement. Same `0xF1F8` MASK
shape as R0213; `MATCH = 0xB118` (byte, from R0212's own `0xB110` via
`+0x08`) and `MATCH = 0xB158` (word, via `+0x08` from R0212's own
`0xB150`) — both re-derived fresh. No new structural finding: combines
R0213's own read-modify-write-then-increment shape with AND's/OR's own
narrow-width write-direction idiom. **A7 stack-alignment `+2` exception
CONFIRMED OBSERVABLE FOR THE FIRST TIME IN EOR'S OWN HISTORY** at byte
size (both `.L` and `.W` naturally increment by an even amount, so the
exception was structurally invisible until now) — reuses
`postincrement_byte_amount` unchanged, confirmed in both privilege
modes. TWO fallible Memory operations per size. CCR reuses R0018's own
EOR.B/W Dn,Dn formula. `pc += 2` at both sizes. 46 new tests / 90 new
checks (364 total in `test_cpu_eor`), non-collision confirmed against
EOR.L Dn,(An)+ (R0213), EOR.B/W Dn,(An) (R0212), EOR.B/W Dn,Dn (R0018),
the CMPA.L-shaped regression, and the CMPM.B/W-shaped regressions.
ZERO test-authoring bugs — all 46 new tests passed on the FIRST full
build/test run. No new ADR. **This closes EOR's own Postincrement
mechanism ENTIRELY — in just TWO Releases (R0213-R0214), versus AND's/
OR's own FOUR apiece.**

**R0215** — FROZEN (2026-08-21, commits `12b3835` feature + `1b3c7c8`
freeze). `EOR.L Dn,-(An)` — EOR's own THIRD addressing-mode mechanism,
Predecrement, its own only direction. Same `0xF1F8` MASK shape;
`MATCH = 0xB1A0`, from R0211's own `0xB190` via the same `+0x10`
ea-mode step AND's own R0145→R0149 and OR's own R0178→R0186 each used
at this mechanism. No new structural finding: DECREMENT-THEN-READ-
MODIFY-WRITE, combining R0211's own read-modify-write-at-`<ea>` shape
with AND's/OR's own decrement-before-access ordering, confirmed by
direct inspection of AND's own `handle_and_l_dn_pd` — the ORIGINAL
pre-decrement address is never touched, only the NEW decremented
address is read/written, and `An` is committed to the new address only
after a successful write. TWO fallible Memory operations. A7 exception
NOT APPLICABLE at `.L` size. CCR reuses R0211's own formula unchanged.
`pc += 2`. 22 new tests / 46 new checks (410 total in `test_cpu_eor`),
non-collision confirmed against EOR.L Dn,Dn (R0017), EOR.L Dn,(An)
(R0211), EOR.L Dn,(An)+ (R0213), the CMPA.L-shaped regression, and the
CMPM.L-shaped regression. ZERO test-authoring bugs — all 22 new tests
passed on the FIRST full build/test run. No new ADR.

**R0216** — FROZEN (2026-08-21, commits `d1bcc68` feature + `ecfdc1a`
freeze). `EOR.B/W Dn,-(An)` — the byte/word wave completing EOR's own
THIRD addressing-mode mechanism, Predecrement. Same `0xF1F8` MASK
shape as R0215; `MATCH = 0xB120` (byte, from R0212's own `0xB110` via
`+0x10`) and `MATCH = 0xB160` (word, via `+0x10` from R0212's own
`0xB150`) — both re-derived fresh. No new structural finding: combines
R0215's own decrement-then-read-modify-write shape with AND's/OR's own
narrow-width write-direction idiom. **A7 stack-alignment `-2` exception
CONFIRMED OBSERVABLE FOR THE FIRST TIME IN EOR'S OWN PREDECREMENT
HISTORY** at byte size — reuses `predecrement_byte_amount` unchanged,
confirmed in both privilege modes. TWO fallible Memory operations per
size. CCR reuses R0018's own EOR.B/W Dn,Dn formula. `pc += 2` at both
sizes. 46 new tests / 90 new checks (500 total in `test_cpu_eor`),
non-collision confirmed against EOR.L Dn,-(An) (R0215), EOR.B/W
Dn,(An) (R0212), EOR.B/W Dn,Dn (R0018), the CMPA.L-shaped regression,
and the CMPM.B/W-shaped regressions. ZERO test-authoring bugs. No new
ADR. **This closes EOR's own Predecrement mechanism ENTIRELY — in just
TWO Releases (R0215-R0216), versus AND's/OR's own FOUR apiece.**

**R0217** — FROZEN (2026-08-21, commits `65c5fa1` feature + `9f74a2e`
freeze). `EOR.L Dn,(d16,An)` — EOR's own FOURTH addressing-mode
mechanism, Displacement, its own only direction. Same `0xF1F8` MASK
shape; `MATCH = 0xB1A8`, from R0211's own `0xB190` via the `+0x18`
ea-mode step (three mode-field steps). **GENUINELY NEW FALLIBLE-
OPERATION COUNT, CONFIRMED BY DIRECT INSPECTION OF AND'S OWN
`handle_and_l_dn_di` BEFORE WRITING ANY CODE**: extension-word-first
read-modify-write — the displacement extension word is read FIRST
(fallible #1), THEN the destination is read (#2) and written (#3) at
the computed address. THREE fallible Memory operations — the first
time EOR's own `<ea>` phase has exceeded R0211's own established TWO.
No A7 exception (Displacement has no auto-modify). CCR reuses R0211's
own formula. `pc += 4`. 23 new tests / 45 new checks (545 total in
`test_cpu_eor`), non-collision confirmed against EOR.L Dn,Dn (R0017),
EOR.L Dn,(An) (R0211), the CMPA.L-shaped regression, and the CMPM.L-
shaped regression. **ONE test-authoring bug caught and fixed**: the
`repeated_n_times_is_reproducible` test initially assumed Postincrement's/
Predecrement's own "settles to zero after an even count" framing,
without accounting for Displacement's own lack of auto-modify (all N
repetitions target the SAME fixed address here) — an even count of
XORs against the same fixed value at the same fixed address cancels
back to the ORIGINAL value, not zero. Caught on the first test run,
corrected before freeze. No new ADR.

**R0218** — FROZEN (2026-08-21, commits `8fdb3c7` feature + `1f52a67`
freeze). `EOR.B/W Dn,(d16,An)` — the byte/word wave completing EOR's
own FOURTH addressing-mode mechanism, Displacement. Same `0xF1F8` MASK
shape as R0217; `MATCH = 0xB128` (byte, from R0212's own `0xB110` via
`+0x18`) and `MATCH = 0xB168` (word, via `+0x18` from R0212's own
`0xB150`) — cross-checked against AND's own actual R0159 matches
(`0xC128`/`0xC168`, correcting the earlier R0154/R0188 mis-citation).
No new structural finding: combines R0217's own three-fallible-
operation extension-word-first shape with AND's/OR's own narrow-width
write-direction idiom. NO A7 exception at either size (Displacement
has no auto-modify). `pc += 4` at both sizes. 46 new tests / 90 new
checks (635 total in `test_cpu_eor`), non-collision confirmed against
EOR.L Dn,(d16,An) (R0217), EOR.B/W Dn,(An) (R0212), EOR.B/W Dn,Dn
(R0018), the CMPA.L-shaped regression, and the CMPM.B/W-shaped
regressions. ZERO test-authoring bugs — the R0217 lesson (fixed-
address reproducibility loops) applied directly from the start. No new
ADR. **This closes EOR's own Displacement mechanism ENTIRELY — in just
TWO Releases (R0217-R0218), versus AND's/OR's own FOUR apiece.**

**R0219** — FROZEN (2026-08-21, commits `5116eab` feature + `88ce5e2`
freeze). `EOR.L Dn,(d8,An,Xn)` — EOR's own FIFTH addressing-mode
mechanism, Indexed, its own only direction. Same `0xF1F8` MASK shape;
`MATCH = 0xB1B0`, from R0211's own `0xB190` via the `+0x20` ea-mode
step (four mode-field steps), cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_IX_MATCH = 0xC1B0` (R0161). **BRIEF-EXTENSION-
WORD INDEX DECODE, CONFIRMED BY DIRECT INSPECTION OF AND'S OWN
`handle_and_l_dn_ix` BEFORE WRITING ANY CODE**: extension word bit 15
selects An/Dn as index, bits 14-12 select the register, bit 11 selects
long/word width, low byte is a signed 8-bit displacement;
`address = base + index_value + disp8`. Combines R0217's own THREE-
fallible-operation shape with this index-decode formula — no new
fallible-operation count. A7 aliasing NOT APPLICABLE to the base role;
APPLICABLE to the INDEX role, re-confirmed independently for EOR's own
reversed-role write-back (not assumed to transfer). CCR reuses R0211's
own formula. `pc += 4`. 25 new tests / 48 new checks (683 total in
`test_cpu_eor`), non-collision confirmed against EOR.L Dn,Dn (R0017),
EOR.L Dn,(An) (R0211), the CMPA.L-shaped regression, and the CMPM.L-
shaped regression. ZERO test-authoring bugs — the R0217 lesson applied
directly. No new ADR.

**R0220** — FROZEN (2026-08-21, commits `1f5a60a` feature + `f40764f`
freeze). `EOR.B/W Dn,(d8,An,Xn)` — the byte/word wave completing EOR's
own FIFTH addressing-mode mechanism, Indexed. Same `0xF1F8` MASK shape
as R0219; `MATCH = 0xB130` (byte) and `MATCH = 0xB170` (word), both
cross-checked against AND's own actual R0163 matches (`0xC130`/
`0xC170`). No new structural finding: combines R0219's own brief-
extension-word index-decode shape with AND's/OR's own narrow-width
write-direction idiom. NO A7 exception at either size, at either role.
`pc += 4` at both sizes. 49 new tests / 95 new checks (778 total in
`test_cpu_eor`), non-collision confirmed against EOR.L Dn,(d8,An,Xn)
(R0219), EOR.L/B/W Dn,(An) (R0211/R0212), EOR.L Dn,Dn (R0017), the
CMPA.L-shaped regression, and the CMPM.B/W-shaped regressions. ZERO
test-authoring bugs — the R0217/R0219 fixed-address lesson applied
directly. No new ADR. **This closes EOR's own Indexed mechanism
ENTIRELY — in just TWO Releases (R0219-R0220), versus AND's/OR's own
FOUR apiece.**

**R0221** — FROZEN (2026-08-21, commits `253f9a3` feature + `75d48fc`
freeze). `EOR.L Dn,(xxx).W` — EOR's own SIXTH addressing-mode
mechanism, Absolute Short, its own only direction — the FIRST EOR
mechanism living in MC68000 addressing mode 111. **GENUINELY NEW MASK
SHAPE FOR EOR, RE-VERIFIED VIA DIRECT INSPECTION OF AND'S OWN R0164/
R0165 FINDING BEFORE WRITING ANY CODE**: mode 111's own low 3 bits are
a FIXED SUB-MODE SELECTOR (`000`=absolute short, `001`=absolute long,
`010`/`011`=PC-relative, `100`=immediate), not a wildcarded register
field — `MASK = 0xF1FF` (not `0xF1F8`). `MATCH = 0xB1B8`, from R0211's
own `0xB190` via the `+0x28` ea-mode step (five mode-field steps),
cross-checked against AND's own actual `AM_CPU_OPCODE_AND_L_DN_AW_MATCH
= 0xC1B8` (R0165). Combines R0217's/R0219's own extension-word-first
shape with AND's own no-base-register address computation (zero
register reads for the address at all — the first EOR handler with
this property). THREE fallible Memory operations. A7 aliasing NOT
APPLICABLE by construction (no register operand at all — a THIRD
distinct reason for A7-independence, after "no auto-modify" for
Displacement/Indexed). CCR reuses R0211's own formula. `pc += 4`. 21
new tests / 40 new checks (818 total in `test_cpu_eor`), non-collision
confirmed against EOR.L Dn,Dn (R0017), EOR.L Dn,(An) (R0211), the
CMPA.L-shaped regression, and the CMPM.L-shaped regression. ZERO
test-authoring bugs. No new ADR.

**R0222** — FROZEN (2026-08-21, commits `94eccde` feature + `2b1830f`
freeze). `EOR.B/W Dn,(xxx).W` — the byte/word wave completing EOR's
own SIXTH addressing-mode mechanism, Absolute Short. Same `0xF1FF`
MASK shape as R0221; `MATCH = 0xB138` (byte) and `MATCH = 0xB178`
(word), both cross-checked against AND's own actual R0167 matches
(`0xC138`/`0xC178`). No new structural finding: combines R0221's own
no-base-register address computation with AND's/OR's own narrow-width
write-direction idiom. NO A7 exception at either size, by
construction. `pc += 4` at both sizes. 41 new tests / 77 new checks
(895 total in `test_cpu_eor`), non-collision confirmed against EOR.L
Dn,(xxx).W (R0221), EOR.L/B/W Dn,(An) (R0211/R0212), EOR.L Dn,Dn
(R0017), the CMPA.L-shaped regression, and the CMPM.B/W-shaped
regressions. ZERO test-authoring bugs. No new ADR. **This closes EOR's
own Absolute Short mechanism ENTIRELY — in just TWO Releases
(R0221-R0222), versus AND's/OR's own FOUR apiece.**

**R0223** — FROZEN (2026-08-21, commits `d36159d` feature + `7ebe482`
freeze). `EOR.L Dn,(xxx).L` — EOR's own SEVENTH and FINAL addressing-
mode mechanism, Absolute Long, its own only direction. Same `0xF1FF`
MASK shape as R0221/R0222; `MATCH = 0xB1B9`, from R0221's own `0xB1B8`
via a `+1` sub-mode step, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9` (R0169). **RE-VERIFIED, NOT
ASSUMED, VIA DIRECT INSPECTION OF AND'S OWN `handle_and_l_dn_al`**: a
SINGLE 32-bit `am_memory_read32` at `pc+2` (no sign-extension, unlike
Absolute Short's own 16-bit value) is fallible operation #1, followed
by the destination read (#2) and destination write (#3) — THREE
fallible Memory operations total, identical count to every prior EOR
extension-word mechanism. `pc += 6` — a NEW advancement amount for
EOR, never used before (previously only `+= 2` or `+= 4`). A7 aliasing
NOT APPLICABLE, by construction. CCR reuses R0211's own formula. 22
new tests / 41 new checks (936 total in `test_cpu_eor`), non-collision
confirmed against EOR.L Dn,(xxx).W (R0221, a genuine sibling-mechanism
adjacency check), EOR.L Dn,(An) (R0211), EOR.L Dn,Dn (R0017), the
CMPA.L-shaped regression, and the CMPM.L-shaped regression. ZERO
test-authoring bugs. No new ADR. **This opens the FINAL of EOR's own
seven addressing-mode mechanisms — only the byte/word wave remains
before EOR's own entire `<ea>` surface reaches 100% completion.**

**R0224** — FROZEN (2026-08-21, commits `04b2f48` feature + `a843d24`
freeze). `EOR.B/W Dn,(xxx).L` — the byte/word wave closing EOR's own
SEVENTH and FINAL addressing-mode mechanism, Absolute Long. Same
`0xF1FF` MASK shape as R0221-R0223; `MATCH = 0xB139` (byte, from
R0221's own `0xB138` via the same `+1` sub-mode step) and
`MATCH = 0xB179` (word, from R0221's own `0xB178`), cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_B_DN_AL_MATCH = 0xC139`/
`AM_CPU_OPCODE_AND_W_DN_AL_MATCH = 0xC179` (R0171). No new structural
finding: combines R0223's own single-32-bit-read no-sign-extension
address computation with AND's/OR's own narrow-width write-direction
idiom, exactly as predicted at R0223's own Gate 0. THREE fallible
Memory operations per size (address-word read, destination read,
destination write). CCR reuses R0018's own EOR.B/W Dn,Dn formula.
`pc += 6` at both sizes — confirmed to persist from R0223, not revert
to `+= 4`. NO A7 exception at either size, by construction (Absolute
Long has no register operand at all). 42 new tests / 76 new checks
(1012 total in `test_cpu_eor`), non-collision confirmed against EOR.L
Dn,(xxx).L (R0223), EOR.L Dn,(xxx).W (R0221), EOR.L/B/W Dn,(An)
(R0211/R0212), EOR.L Dn,Dn (R0017), the CMPA.L-shaped regression, and
the CMPM.B/W-shaped regressions. ZERO test-authoring bugs — all 42 new
tests passed on the FIRST full build/test run. No new ADR.

## *** MAJOR MILESTONE: WITH R0224's OWN FREEZE, EOR's OWN ENTIRE
ADDRESSING-MODE SURFACE REACHES 100% COMPLETION ***

All SEVEN mechanisms EOR supports (plain Address Register Indirect,
Postincrement, Predecrement, Displacement, Indexed, Absolute Short,
Absolute Long), every size each supports, EOR's own single direction
(EOR has NO read-from-`<ea>`-into-Dn direction at all — `<ea>` is
always its own destination in a read-modify-write, confirmed via
direct Musashi source inspection at R0211's own Gate 0, and PC-relative
Displacement, PC-relative Indexed, and Immediate forms are permanently
out of scope for EOR since a destination can never be PC-relative or
immediate on real MC68000 hardware). **This is the SIXTH of the CPU
Architecture milestone's own multi-mnemonic `<ea>` surfaces to close
entirely**, after MOVE's own (R0025-R0058), ADD's own (R0059-R0086),
SUB's own (R0087-R0122), AND's own (R0144-R0176), and OR's own
(R0177-R0210). EOR's own `<ea>` phase ran from R0211 through R0224 (14
Releases) — closing in exactly HALF the Releases AND's/OR's own
equivalent phases each needed (33-34 Releases apiece for ten
mechanisms), since EOR needed only ONE Release per mechanism (or TWO
for a byte/word wave) where AND/OR each needed TWO (or FOUR). Two
genuinely new structural findings were discovered mid-phase, each
re-verified via direct Musashi/AND source inspection before any code
was written rather than assumed: the `0xF1FF` MASK shape at mode 111
(R0221, since the low 3 bits there are a fixed sub-mode selector, not
a wildcarded register field) and the `pc += 6` advancement for a
32-bit absolute address (R0223, a genuinely new value never used
before in EOR's own history). `test_cpu_eor` now stands at 1012
checks.

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and now EOR's own
addressing-mode surfaces are ALL 100% COMPLETE** — the entire
CMP/AND/OR/EOR logical-family plus MOVE/ADD/SUB's own `<ea>` phases are
finished. This is the natural point to open the CPU Architecture
milestone's own next unscoped instruction family, none of which have
received any Gate 0 research until now.

**GENUINE GATE 0 RESEARCH PERFORMED before selecting or committing to
any encoding**, using the cached Musashi source (`m68k_in.c`) directly
(`addq`/`subq` opcode handlers, all three sizes, both `Dn`/`An`
register-direct destinations and the full `<ea>` memory destination
forms). Selected **ADDQ/SUBQ** (Quick Add/Subtract) as the next family
to open, over the other unscoped candidates (shifts/rotates, bit
manipulation, MULU/MULS/DIVU/DIVS, LEA/PEA, LINK/UNLK, MOVEM/MOVEP, the
immediate-to-`<ea>` forms ANDI/ORI/EORI/CMPI, TRAP/TRAPV/CHK, RTE),
because it reuses the MOST already-proven project infrastructure of
any remaining family: the entire `<ea>` dispatch mechanism (ADR-0007)
built out across R0025-R0224, AND ADD's own byte/word/long CCR formula
(R0009/R0013) unchanged at the memory-destination and Dn-destination
forms.

Key findings from this first pass over Musashi's own `addq`/`subq`
handlers, confirmed by direct inspection (`m68k_in.c` lines ~1393-1503
for `addq`, ~9845-9941 for `subq`):

1. **Encoding**: `0101 DDD 0SS MMM RRR` (`0` fixed at bit 8 for
   ADDQ/`1` at bit 8 for SUBQ — top nibble `0101` shared, bit 8
   discriminates the two mnemonics), where `DDD` (bits 11-9) is a
   3-bit "quick data" field encoding `1`-`8` (`data = (((opcode >> 9)
   - 1) & 7) + 1` — value `0` in the field means `8`, NOT `0`), `SS`
   (bits 8-6, but bit 8 is the ADDQ/SUBQ discriminator so effectively
   bits 7-6 vary: `00`=byte, `01`=word, `10`=long), and `MMM RRR` is an
   ordinary `<ea>` field.
2. **GENUINELY NEW MASK-DERIVATION RATIONALE, same `0xF1F8` SHAPE**:
   for the `Dn` register-direct destination form, `MMM = 000` fixed
   and `RRR` (destination Dn) is wildcarded exactly like every prior
   `<ea>`-shaped instruction's own destination/source register field —
   but here it is the QUICK DATA field (bits 11-9), not a second
   operand register, that gets wildcarded in that position, since the
   data value never affects which handler dispatches, only what the
   handler computes. The resulting bit-shape is `1111 0001 1111 1000`
   = `0xF1F8` — IDENTICAL to every `<ea>`-Dn MASK already used
   throughout this project, but for a structurally different reason
   confirmed fresh here, not assumed from the coincidence.
3. **`Dn` destination CCR (byte/word/long)**: full ADD-shaped CCR (N/Z
   data-dependent, V/C data-dependent via the same `VFLAG_ADD`/
   `CFLAG_ADD` formulas ADD.B/W/L Dn,Dn already established at
   R0009/R0013, X mirrors C) — confirmed via direct inspection this is
   pixel-identical to ADD's own Dn,Dn CCR shape, just with the quick
   immediate value substituted for the second Dn's own value.
4. **`An` destination is STRUCTURALLY DISTINCT and genuinely new**:
   word AND long only (NO byte form exists for `An` destination — byte
   operations on address registers are invalid on real MC68000
   hardware, mirroring MOVE's/ADD's/SUB's own established "no byte An
   destination" finding), and **CRITICALLY, the CCR is COMPLETELY
   UNAFFECTED** — confirmed via direct inspection that `addq_16_.,a`/
   `addq_32_.,a` write the full 32-bit sum back to `*r_dst` with ZERO
   flag-register writes at all (not even N/Z), an ADDA-shaped
   "no-CCR-effect" behavior never yet implemented anywhere in this
   project (every prior `<ea>` mnemonic's Dn/memory-destination forms
   always at least computed N/Z). This must NOT be assumed to reuse
   any existing CCR helper — it needs its own explicitly
   flag-untouched code path, confirmed and documented at whichever
   Release opens the `An`-destination form.
5. **`<ea>` memory-destination form**: ordinary read-modify-write
   (`dst = read(ea); res = data + dst; write(ea, res)`), same CCR
   shape as the `Dn` destination form, reusing this project's own
   already-proven `<ea>` dispatch/fallible-operation-count/A7-aliasing
   discipline built out across R0025-R0224 — expected to need the SAME
   set of mechanism Releases (AI/PI/PD/Displacement/Indexed/Absolute
   Short/Absolute Long — SEVEN mechanisms, since ADDQ/SUBQ's `<ea>` is
   always a destination, PC-relative and Immediate forms are
   permanently invalid here exactly as they are for EOR) — to be
   RE-VERIFIED at each Release's own Gate 0, not assumed from EOR's
   own count.
6. **SUBQ mirrors ADDQ exactly**, substituting SUB's own CCR formula
   (`VFLAG_SUB`/`CFLAG_SUB`, already established at R0011/R0014) for
   ADD's own, at every one of the above three destination shapes.
7. **New ADR needed?** Not yet decided — reason fresh at whichever
   Release first reaches Gate 2. The `An`-destination "CCR completely
   unaffected" shape is a genuinely new *data-flow* finding but may
   still not cross the ADR bar (Sec 7.5) if it is confined to a
   `handle_*` function's own body, the same reasoning applied to every
   prior first-of-its-kind CCR shape in this project.

**R0225** — FROZEN (2026-08-21, commits `bbbd92d` feature + `db876c7`
freeze). `ADDQ.L #<data>,Dn` — opens the ADDQ/SUBQ family. Resolved
Gate 0's own open granularity question by explicit reasoning (not
default mirroring): bundled `Dn` destination at `.L` size ALONE into
this Release, mirroring ADD.L Dn,Dn's own R0009/R0010 "isolate the new
mechanism first" precedent, rather than bundling all three sizes or
bundling `An` destination alongside - `An` destination's own
"CCR completely untouched" shape is different enough (and, per direct
inspection, this project has NEVER yet implemented ANY
address-register-destination arithmetic form: MOVEA and ADDA are both
still deliberately excluded/deferred gaps, confirmed via `grep` before
committing to this scope decision) to warrant its own Release, exactly
the same isolation ADD.L Dn,Dn (R0010) applied to its own new V/C/X
mechanism versus SUB.L (R0011). Same `0xF1F8` MASK shape;
`MATCH = 0x5080`. Confirmed via direct Musashi inspection: the 3-bit
quick data field (bits 11-9) is wildcarded in MASK/MATCH exactly like
a register field (a field value of `0` means `8`, not `0`) - the SAME
bit-shape as every prior `<ea>`-Dn MASK, for a genuinely different
reason (a quick-data field, not a second register, at that position).
CCR reuses `handle_add_l_dn_dn`'s own formula (R0010) unchanged, with
the quick data value substituted for the second Dn's own value.
**GENUINELY NEW STRUCTURAL FACT, discovered and proven (not merely
argued) via a dedicated boundary-sweep regression test**: V and C can
NEVER both be set by ADDQ.L, since the quick data operand is always
positive and small (1-8) - unlike general ADD.L Dn,Dn, which CAN set
both simultaneously (e.g. `0x80000000+0x80000001`). NO fallible Memory
operation at all (Dn-direct, `(void)memory`). `pc += 2`. No
MOVEA/ADDA-style adjacency hazard, but BY DELIBERATE EXCLUSION this
time (a real mode-field adjacency, unlike ADD's own opmode-based
exclusion) - mode 001 (ADDQ to An) deliberately left unmatched,
confirmed via a dedicated regression proving `cpu` is completely
untouched on rejection. 22 new tests / 44 new checks (a new file,
`test_cpu_addq.c`), non-collision confirmed against an ADDQ-to-An-
shaped opcode, ADDQ.B/W-shaped opcodes, a SUBQ.L-shaped opcode, and an
ADDQ.L `<ea>`-shaped opcode. ONE test-authoring bug caught and fixed
before the first build attempt: an initial boundary-sweep test used
`for (a = 0x7FFFFFF8u; a != 0u; a++)`, which would have iterated ~2^31
times instead of sweeping only the intended 16-value boundary window -
corrected to a bounded `offset < 16` loop before ever compiling. No
new ADR.

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ/SUBQ's own
family has now OPENED (R0225: `ADDQ.L #<data>,Dn`, Dn-direct, `.L`
size only).

Open Gate 0 for **R0226**: the natural "second wave" for ADDQ's own
`Dn` destination form, mirroring ADD.L→ADD.B/W's own R0010→R0013
precedent - `ADDQ.B/W #<data>,Dn`. Key research questions Gate 0 must
resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape as R0225. Expected
   `MATCH = 0x5000` (byte, size field `000`) and `MATCH = 0x5040`
   (word, size field `001`) - re-derive fresh from the encoding
   formula in `specs/addq_semantics.md`, not by pattern-matching
   ADD.B/W's own numeric values.
2. **CCR formula**: expected to reuse R0018-shaped byte/word logic -
   but re-verify against R0013's own `handle_add_b_dn_dn`/
   `handle_add_w_dn_dn` (NOT R0018, which is EOR's own formula) for
   the correct partial-width idiom, since ADDQ is an ADD-family
   instruction, not an EOR-family one. Watch for this exact citation
   mistake before writing it into any doc.
3. **Quick data field**: same "0 means 8" rule, unaffected by size -
   re-confirm, not assume, since the data field's own bit position
   (11-9) is independent of the size field (7-6).
4. **ADDQ-to-An adjacency**: re-confirm whether a byte form of
   "ADDQ to An" exists on real hardware - EXPECTED NO (address
   registers cannot hold byte quantities, the same fact MOVE.B's own
   R0009 and ADD.B's own R0013 each already established for their own
   mnemonics), meaning ADDQ.B's own mode-001 slot may be RESERVED/
   ILLEGAL rather than a real adjacent mnemonic - re-derive from the
   Motorola PRM/Musashi source, not assumed from the `.W` case.
5. **PC advancement**: expected `pc += 2` at both sizes, no extension
   words, unchanged from R0225.
6. **V/C reachability**: re-verify whether the "V and C never both set"
   finding still holds at byte/word width (expected YES, same
   underlying reason - quick data is always positive and small
   relative to the narrower width too).
7. **New ADR needed?** Reason fresh at R0226's own Gate 2 - expected
   "no".

**R0226** — FROZEN (2026-08-21, commits `4988859` feature + `8c71a7d`
freeze). `ADDQ.B/W #<data>,Dn` — the deferred "second wave" for
ADDQ's own `Dn` destination form, mirroring ADD.L Dn,Dn's own
R0010→R0013 precedent exactly. Same `0xF1F8` MASK shape;
`MATCH = 0x5000` (byte) / `0x5040` (word), re-derived fresh from the
encoding formula. CCR reuses R0013's own `handle_add_b_dn_dn`/
`handle_add_w_dn_dn` partial-width formula (NOT R0018's EOR formula -
the citation trap flagged at R0225's own Gate 0 was successfully
avoided). **GENUINELY NEW research question resolved, not assumed
from the `.W` case**: the "ADDQ to An" adjacency does NOT exist at
byte width - address registers cannot hold byte quantities on real
MC68000 hardware, the same fact MOVE.B's own R0009 and ADD.B's own
R0013 each already established for their own mnemonics. ADDQ.B's own
mode-001 slot (`0x5208`) is a RESERVED/ILLEGAL pattern, not a real
adjacent mnemonic - both this case and the genuine word-width
ADDQ-to-An form (`0x5248`) surface identically as
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` here, but the underlying fact
differs and is now documented precisely. **RE-CONFIRMED, not merely
assumed to persist**: the "V and C can never both be set" structural
fact from R0225 holds at byte and word width too, each proven by its
own dedicated boundary-sweep regression test (byte: `0x78`-`0x87`
boundary; word: `0x7FF8`-`0x8007` boundary). Two R0225 misdecode
regressions (`0x5200`/`0x5240`) updated in place to assert real
effect - a planned, Gate-0-anticipated correction, the same pattern
`test_cpu_add.c` used for its own R0010→R0013 transition. 51 new
checks (95 total in `test_cpu_addq.c`, extended in place). ZERO
test-authoring bugs. No new ADR. **This closes ADDQ's own Dn-direct
family entirely at all three sizes (R0225-R0226).**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own
`Dn`-destination form is now 100% COMPLETE at all three sizes
(R0225-R0226).

Open Gate 0 for **R0227**: not pre-committed by any prior Release's
own "Next Release" note - genuine research required to choose among
several viable candidates, mirroring the same open-choice situation
R0013's own "Next Release" section left for SUB.B/W vs CMP.B/W vs
Raspberry Pi bring-up. Viable candidates for R0227, each requiring its
own fresh Gate 0 research before any code is written:

1. **SUBQ.L/B/W** — the mirrored instruction, substituting SUB's own
   CCR formula (`handle_sub_l_dn_dn`'s own V/C shape, R0011/R0014) for
   ADD's. Reuses the MOST already-proven infrastructure of any
   candidate (identical quick-data-field extraction, identical MASK
   derivation, only the arithmetic operator and CCR formula differ) -
   likely the lowest-research-cost next step, closing the ADDQ/SUBQ
   pair's own Dn-direct family entirely.
2. **The ADDQ/SUBQ-to-An forms** — this project's first-ever
   address-register-destination arithmetic implementation (MOVEA and
   ADDA have both been deliberately deferred since R0008/R0010 and
   remain unimplemented as of R0226, confirmed via direct `grep`). A
   genuinely new "CCR completely untouched" code path, no prior
   handler in this project has ever needed to write zero flag bits at
   all - a real architectural first, not just a data-flow variant.
3. **ADDQ/SUBQ's own `<ea>` memory-destination form** — across the
   same seven mechanisms EOR needed (R0211-R0224: Address Register
   Indirect, Postincrement, Predecrement, Displacement, Indexed,
   Absolute Short, Absolute Long - PC-relative/Immediate forms are
   permanently invalid as a destination). The largest-scope candidate,
   likely 14+ Releases if it mirrors EOR's own pacing.

**R0227** — FROZEN (2026-08-21, commits `99a2a9e` feature + `71fb872`
freeze). `SUBQ.L #<data>,Dn` — the mirrored instruction to ADDQ.L
#<data>,Dn (R0225), chosen from R0226's own three open candidates as
the lowest-research-cost step (reuses the quick-data-field extraction
and MASK derivation unchanged, only the arithmetic operator and CCR
formula differ). Same `0xF1F8` MASK shape; `MATCH = 0x5180` (bit 8 set
as the SUBQ discriminator). **Operand order explicitly re-verified**
via direct Musashi inspection (`M68KMAKE_OP(subq, 32, ., d)`:
`res = dst - src`) rather than assumed by analogy with ADDQ's own
commutative operation: `Dn - data -> Dn`, the same "destination is the
real accumulator" shape `handle_sub_l_dn_dn` (R0011) already
established. CCR reuses R0011's own formula unchanged (non-negated
overflow XOR term, plain unsigned-less-than borrow). **GENUINELY NEW,
SYMMETRIC STRUCTURAL FACT, re-derived (not assumed) from SUBQ's own
formulas and proven by a dedicated boundary-sweep regression test**: V
and C can also never both be set by SUBQ.L - overflow requires a
NEGATIVE destination (since the quick data operand is always positive
and small), and a negative destination read as unsigned is always
`>= 0x80000000`, far exceeding any reachable quick-data value, so
borrow can never co-occur with overflow (the mirror-image argument to
R0225's own ADDQ.L finding). NO fallible Memory operation. `pc += 2`.
No SUBQ-to-An adjacency hazard, by deliberate exclusion (same posture
as ADDQ's own R0225 exclusion). 21 new tests / 43 new checks (a new
file, `test_cpu_subq.c`), including a dedicated non-collision
regression confirming ADDQ.L's own pre-existing real opcode still
decodes correctly alongside SUBQ's new table row. **ONE genuine
Gate-4-caught regression, NOT anticipated in advance this time**:
`test_cpu_addq.c`'s own `OPCODE_SUBQ_L_SHAPE` (`0x5380`) misdecode
regression was invalidated by SUBQ.L becoming real - caught by the
full `verify` target (a single `[FAIL]`), then corrected in place
using the same established "opcode became real" pattern already used
twice before (`test_cpu_swap.c` R0007, `test_cpu_add.c` R0013). No new
ADR. **This opens SUBQ alongside ADDQ's own completed Dn-direct family
(R0225-R0226).**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own
`Dn`-destination form is 100% COMPLETE at all three sizes
(R0225-R0226). SUBQ's own `Dn`-destination form is now open at `.L`
size only (R0227).

Open Gate 0 for **R0228**: the natural "second wave" for SUBQ's own
`Dn` destination form, mirroring ADDQ.L→ADDQ.B/W's own R0225→R0226
precedent - `SUBQ.B/W #<data>,Dn`. Key research questions Gate 0 must
resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape as R0227. Expected
   `MATCH = 0x5100` (byte, size field `100`) and `MATCH = 0x5140`
   (word, size field `101`) - re-derive fresh, cross-check against
   ADDQ.B/W's own actual `0x5000`/`0x5040` (R0226) for the `+0x0100`
   bit-8 step shape.
2. **CCR formula**: expected to reuse `handle_sub_b_dn_dn`/
   `handle_sub_w_dn_dn`'s own R0014 partial-width idiom (NOT
   R0013's ADD formula, NOT R0018's EOR formula) - watch this
   citation carefully, the same trap flagged (and successfully
   avoided) at R0225's/R0226's own Gate 0.
3. **Byte-width "SUBQ to An" adjacency**: expected NO real mnemonic
   exists at byte width (address registers cannot hold byte
   quantities), mirroring ADDQ.B's own R0226 finding - re-derive, not
   assume, from the Motorola PRM/Musashi source.
4. **V/C reachability**: re-verify whether the "V and C never both
   set" finding still holds at byte/word width, mirroring ADDQ's own
   R0226 re-confirmation at narrower widths.
5. **PC advancement**: expected `pc += 2` at both sizes.
6. **New ADR needed?** Reason fresh at R0228's own Gate 2 - expected
   "no".
7. **Watch for a repeat Gate-4 surprise**: check whether any existing
   test file (in `test_cpu_addq.c`, `test_cpu_subq.c`, or elsewhere)
   already defines `0x5100`/`0x5140`-shaped opcodes as
   "not yet implemented" regressions that this Release's own new
   opcodes would invalidate - learn from R0227's own uncaught-in-
   advance correction and check proactively at Gate 0 this time,
   not just react at Gate 4.

**R0228** — FROZEN (2026-08-21, commits `899ce31` feature + `70a02dc`
freeze). `SUBQ.B/W #<data>,Dn` — the deferred "second wave" for
SUBQ's own `Dn` destination form, mirroring ADDQ.L→ADDQ.B/W's own
R0225→R0226 precedent exactly. Same `0xF1F8` MASK shape;
`MATCH = 0x5100` (byte) / `0x5140` (word). CCR reuses R0014's own
`handle_sub_b_dn_dn`/`handle_sub_w_dn_dn` partial-width formula.
**GENUINELY NEW research question resolved**: the "SUBQ to An"
adjacency does NOT exist at byte width - the SAME underlying
address-register fact ADDQ.B's own R0226 already established (a
property of the `An` register file itself, not specific to addition
vs. subtraction), re-confirmed rather than assumed. **RE-CONFIRMED**:
the "V and C can never both be set" structural fact from R0227 holds
at byte and word width too, each proven by its own dedicated
boundary-sweep regression test. **TWO test-authoring corrections
caught during Gate 4, neither silently absorbed**:
1. Two new register-isolation tests initially computed expected
   values via full 32-bit subtraction instead of the correct
   narrow-width wraparound - caught by the first
   `./build/test_cpu_subq` run, fixed before the full `verify` target
   ever ran.
2. **A SECOND cross-file consequence, NOT anticipated by R0227's own
   Gate 0 "watch for a repeat surprise" note** (which flagged the risk
   only in the abstract, not by enumerating every affected file):
   `test_cpu_addq.c`'s own two SUBQ.B/W-shaped misdecode regressions
   (`0x5300`/`0x5340`, defined independently at R0226 using a
   DIFFERENT data-field encoding than `test_cpu_subq.c`'s own
   `0x5100`/`0x5140` placeholders, which is why a targeted `grep` for
   the specific hex literals at R0227's own Gate 0 did not catch it)
   were invalidated by this Release's own new opcodes - caught only
   by the full `cmake --build build --target verify` run, corrected in
   place. 51 new checks (94 total in `test_cpu_subq.c`, extended in
   place). No new ADR. **This closes SUBQ's own Dn-direct family
   entirely at all three sizes (R0227-R0228), matching ADDQ's own
   R0225-R0226 completion - BOTH mnemonics' own Dn-direct forms are
   now fully complete.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination forms are BOTH 100% COMPLETE at all three
sizes (R0225-R0226, R0227-R0228 respectively).

Open Gate 0 for **R0229**: not pre-committed - genuine research
required to choose between the two remaining viable candidates R0226's
own Gate 0 already identified (the third, the `<ea>` memory-
destination phase, remains the largest-scope option and is also still
viable):

1. **The ADDQ/SUBQ-to-An forms** — this project's first-ever
   address-register-destination arithmetic implementation. MOVEA and
   ADDA have both been deliberately deferred since R0008/R0010 and
   remain unimplemented as of R0228 (re-confirm via direct `grep`
   before committing, not assumed to still hold). A genuinely new
   "CCR completely untouched" code path - no prior handler in this
   project has ever needed to write zero flag bits at all.
2. **ADDQ/SUBQ's own `<ea>` memory-destination form** — across the
   same seven mechanisms EOR needed (R0211-R0224). The largest-scope
   candidate, likely 14+ Releases per mnemonic if it mirrors EOR's own
   pacing (28+ combined for both ADDQ and SUBQ).
3. **A fresh instruction family entirely** — now that BOTH ADDQ's and
   SUBQ's own Dn-direct forms are complete, this is also a natural
   pause point to reconsider the milestone's own remaining unscoped
   scope (shifts/rotates, bit manipulation, MULU/MULS/DIVU/DIVS,
   LEA/PEA, LINK/UNLK, MOVEM/MOVEP, the immediate-to-`<ea>` forms,
   TRAP/TRAPV/CHK, RTE) rather than continuing deeper into ADDQ/SUBQ's
   own surface immediately - not a foregone conclusion either way.

**Before writing any code for whichever candidate is chosen**: proactively
`grep` across ALL test files (not just the two files touched most
recently) for opcode SHAPES the new work would make real - by
CONCEPT (e.g. "any ADDQ/SUBQ-to-An-shaped opcode, any data field"),
not just specific hex literals - learning from R0228's own experience
that a same-underlying-cause invalidation can hide behind a
differently-encoded opcode in a different file.

**R0229** — FROZEN (2026-08-21, commits `b9e88d4` feature + `5261f11`
freeze). `ADDQ.W/L #<data>,An`, `SUBQ.W/L #<data>,An` — this project's
FIRST-EVER address-register-destination arithmetic implementation,
chosen over the `<ea>` memory-destination phase as the smaller-scope
candidate. MOVEA/ADDA/SUBA re-confirmed (via direct `grep`) still
deliberately deferred, unchanged posture - this Release does not
touch that gap. Same `0xF1F8` MASK shape; `MATCH = 0x5048` (ADDQ.W),
`0x5088` (ADDQ.L), `0x5148` (SUBQ.W), `0x5188` (SUBQ.L), each the
corresponding Dn-destination MATCH `+0x0008` (mode `001` instead of
`000`). **TWO mnemonics AND two sizes bundled into ONE Release** - a
genuine, reasoned departure from every prior ADDQ/SUBQ Release's own
`.L`-then-`.B/W` sequencing: confirmed via direct Musashi inspection
that `.W` and `.L` compute IDENTICALLY for the An-destination form
(`MASK_OUT_ABOVE_32` applied to the full register both times) - the
size field only selects dispatch, not arithmetic width, so splitting
them would have been artificial isolation of zero semantic
difference, unlike every genuine byte/word split before it. **TWO
GENUINELY NEW STRUCTURAL FACTS, both proven by dedicated tests using
starting values chosen to trip every relevant boundary**:
1. **The CCR is COMPLETELY UNTOUCHED - this project's own FIRST
   handler to write zero flag bits at all**, confirmed via direct
   Musashi inspection (no `FLAG_*` assignment anywhere in the source
   handler body).
2. **The word-size form updates the FULL 32-bit address register, not
   just its low 16 bits** - unlike every Dn-destination `.W` handler
   in this project, which preserves the destination's stale upper 16
   bits.
Reuses `read_address_register`/`write_address_register` (R0025/R0029)
unchanged for A7/usp/ssp aliasing, exercised in both privilege modes.
**PROACTIVE cross-file check performed BEFORE writing any code**,
directly applying R0228's own documented lesson: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for every "ADDQ/SUBQ-to-An"
misdecode-regression test by CONCEPT (not hex literal), found and
fixed all FOUR affected tests (two per file: the byte-shaped tests
correctly stayed `NOT_IMPLEMENTED`; the word/`.L`-shaped tests now
assert real effect) as part of THIS SAME Release, not as a later
Gate-4 surprise - zero cross-file corrections needed reactively this
time. **ONE test-authoring bug caught during Gate 4, unrelated to the
new mechanism**: every new test initially used out-of-bounds memory
addresses (`0x400`-`0x4C0`, exceeding the 1024-byte
`AM_MEMORY_INTERIM_SIZE`), diagnosed via a standalone scratch
reproduction isolating the failure to the opcode fetch itself (not
instruction decode), fixed by moving into the valid `0x000`-`0x0D0`
range. 26 new checks in `test_cpu_addq.c` (120 total), 22 new checks
in `test_cpu_subq.c` (116 total). No new ADR. **This completes BOTH
ADDQ's and SUBQ's own Dn-direct AND An-direct forms - the only
remaining unstarted ADDQ/SUBQ surface is the `<ea>` memory-destination
form.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE as of R0229.

Open Gate 0 for **R0230**: not pre-committed - genuine research
required. The only remaining unstarted ADDQ/SUBQ surface is their own
`<ea>` memory-destination form (across the same seven mechanisms EOR
needed, R0211-R0224 - PC-relative/Immediate permanently invalid as a
destination). This is a natural point to decide, fresh, whether to:

1. **Continue deeper into ADDQ/SUBQ's own surface** - begin the `<ea>`
   memory-destination phase, likely 14+ Releases per mnemonic if it
   mirrors EOR's own pacing (28+ combined for both).
2. **Pivot to a fresh unscoped instruction family** - shifts/rotates,
   bit manipulation, MULU/MULS/DIVU/DIVS, LEA/PEA, LINK/UNLK,
   MOVEM/MOVEP, the immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI),
   TRAP/TRAPV/CHK, RTE - none have received any Gate 0 research yet.

Both ADDQ's and SUBQ's own Dn-direct/An-direct completion (R0225-R0229)
is itself a natural milestone-doc checkpoint - not a foregone
conclusion which path R0230 takes. Whichever is chosen, **proactively
`grep` for opcode-shape concepts BEFORE writing code**, per R0229's
own successfully-applied lesson from R0228.

**Francesco explicitly directed (2026-08-21, chat instruction "go
depper in ADDQ/SUBQ"): continue deeper into ADDQ/SUBQ's own surface,
not pivot to a fresh instruction family.** This resolves R0229's own
open fork in favor of option 1 above.

**R0230** — FROZEN (2026-08-21, commits `dc041e9` feature + `141d613`
freeze). `ADDQ.L #<data>,(An)`, `SUBQ.L #<data>,(An)` — opens ADDQ's
and SUBQ's own `<ea>` memory-destination phase, its first mechanism
(Address Register Indirect), mirroring EOR's own R0211 establishment
pattern for this identical mechanism exactly (same `0xF1F8` MASK
shape, same `+0x0010`/`mode_value * 8` mode-field step from the
Dn-destination MATCH). `MATCH = 0x5090` (ADDQ.L), `0x5190` (SUBQ.L).
**GENUINELY DIFFERENT CCR shape from R0229's own An-direct form,
confirmed via direct Musashi inspection rather than assumed to extend
R0229's own finding**: the `<ea>` memory-destination form computes
FULL CCR (N/Z/V/C/X), reusing `handle_add_l_dn_dn`'s/
`handle_sub_l_dn_dn`'s own R0010/R0011 formulas exactly - the
flag-untouched behavior R0229 established is specific to the
An-DIRECT destination-register form (mode `001`), not a general
ADDQ/SUBQ quality. Read-modify-write, single direction (mirroring
EOR's own R0211 finding: `<ea>` is always ADDQ's/SUBQ's own
destination, no separate read-into-Dn direction exists). TWO fallible
Memory operations (destination read, destination write; no extension
word). A7 aliasing NOT APPLICABLE at Address Register Indirect itself
but APPLICABLE as the base-register role, re-confirmed in both
privilege modes. The "V and C never both set" finding (R0225/R0227)
RE-CONFIRMED at this mechanism too, by dedicated boundary-sweep
regressions for both mnemonics. **PROACTIVE cross-file check performed
BEFORE writing any code**, continuing R0229's own successfully-
established discipline: found and fixed the ONE affected misdecode-
regression test per file (`OPCODE_ADDQ_L_AI_SHAPE`/
`OPCODE_SUBQ_L_AI_SHAPE`, previously `NOT_IMPLEMENTED`) as part of
this same Release. Dedicated non-collision regressions confirm the
Dn-direct AND An-direct shapes still decode through their OWN
handlers (the An-direct check additionally re-confirms the CCR stays
untouched, proving the correct handler ran). 34 new checks in
`test_cpu_addq.c` (154 total), 34 new checks in `test_cpu_subq.c` (150
total). **ZERO test-authoring bugs this time** - all checks passed on
the first build/test run for both files, unlike R0229's own
out-of-bounds address mistake. No new ADR.

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). ADDQ's own AND SUBQ's own `<ea>`
memory-destination phase is now OPEN at its first mechanism, Address
Register Indirect, `.L` size only (R0230).

Open Gate 0 for **R0231**: the natural "second wave" for THIS
mechanism, mirroring EOR's own R0211→R0212 precedent -
`ADDQ.B/W #<data>,(An)`, `SUBQ.B/W #<data>,(An)`. Key research
questions Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x5010` (ADDQ.B), `0x5050` (ADDQ.W), `0x5110` (SUBQ.B),
   `0x5150` (SUBQ.W) - each the corresponding Dn-destination byte/word
   MATCH `+0x0010` (mode `010` instead of `000`) - re-derive fresh,
   cross-check against R0226's/R0228's own actual byte/word Dn-direct
   values for the step shape.
2. **CCR formula**: expected to reuse `handle_add_b_dn_dn`/
   `handle_add_w_dn_dn`'s own R0013 partial-width idiom for ADDQ, and
   `handle_sub_b_dn_dn`/`handle_sub_w_dn_dn`'s own R0014 idiom for
   SUBQ - NOT R0230's own full-32-bit `<ea>` formula, NOT R0018's EOR
   formula. Watch this citation carefully.
3. **Fallible operations**: expected TWO per size (destination read,
   destination write) - re-confirm, matching EOR's own R0212 finding
   at this identical mechanism.
4. **A7 aliasing**: NOT APPLICABLE at Address Register Indirect itself
   but APPLICABLE as the base-register role - re-confirm at each
   size, not assume from `.L`.
5. **PC advancement**: expected `pc += 2` at both sizes.
6. **V/C reachability**: re-verify whether "V and C never both set"
   still holds at byte/word width for the `<ea>` form too, mirroring
   R0226's/R0228's own re-confirmation at the Dn-direct form.
7. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing byte/word `<ea>`-shaped
   misdecode regression BEFORE writing any code, continuing R0229's/
   R0230's own established discipline.
8. **New ADR needed?** Reason fresh at R0231's own Gate 2 - expected
   "no".

**R0231** — FROZEN (2026-08-21, commits `d267227` feature + `8945805`
freeze). `ADDQ.B/W #<data>,(An)`, `SUBQ.B/W #<data>,(An)` — the
natural "second wave" for Address Register Indirect, mirroring EOR's
own R0211→R0212 precedent for this identical mechanism exactly.
`MATCH = 0x5010` (ADDQ.B), `0x5050` (ADDQ.W), `0x5110` (SUBQ.B),
`0x5150` (SUBQ.W), each the corresponding Dn-destination byte/word
MATCH (R0226/R0228) `+0x0010`. CCR reuses R0013's/R0014's own
partial-width formulas (NOT R0230's own full-32-bit formula, NOT
R0018's EOR formula — the citation trap flagged and successfully
avoided). TWO fallible Memory operations per size, matching EOR's own
R0212 finding. A7 aliasing re-confirmed at each size. The "V and C
never both set" finding RE-CONFIRMED at byte width for both mnemonics.
**PROACTIVE cross-file check performed BEFORE writing any code, found
ZERO collisions this time** — a genuinely different outcome from
R0227's/R0228's own experience, since this mechanism's own byte/word
opcode values were never speculatively referenced by any prior
Release. Dedicated non-collision regressions confirm the `.L` `<ea>`
shape (R0230's own real opcode) still decodes through its own handler.
24 new checks in `test_cpu_addq.c` (178 total), 25 new checks in
`test_cpu_subq.c` (175 total). **ZERO test-authoring bugs** — all
checks passed on the first build/test run for both files. No new ADR.
**This CLOSES Address Register Indirect entirely for both ADDQ and
SUBQ, at all three sizes (R0230-R0231) — the FIRST of ADDQ's/SUBQ's
own seven expected `<ea>` mechanisms to reach full closure.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). ADDQ's own AND SUBQ's own `<ea>`
memory-destination phase has closed its FIRST mechanism entirely
(Address Register Indirect, R0230-R0231) — six mechanisms remain
(Postincrement, Predecrement, Displacement, Indexed, Absolute Short,
Absolute Long).

Open Gate 0 for **R0232**: the next mechanism, Postincrement, mirroring
EOR's own R0213 establishment pattern for this identical mechanism -
`ADDQ.L #<data>,(An)+`, `SUBQ.L #<data>,(An)+`. Key research questions
Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x5098` (ADDQ.L), `0x5198` (SUBQ.L) - the `+0x0008` mode
   step from Address Register Indirect (mode `011` instead of `010`),
   re-derive fresh, cross-check against EOR's own R0213 step shape.
2. **Auto-modify amount**: expected `+= 4` for `.L` (postincrement by
   the operand's own byte width) - re-confirm, not assume, the same
   `postincrement_byte_amount`-style reasoning already established for
   every prior `<ea>`-mode mnemonic.
3. **Write-back semantics**: expected `write_address_register` used
   to store the incremented An value AFTER the read/modify/write
   completes successfully - re-verify the exact ordering (does a
   failed write still leave An incremented? Re-derive from EOR's own
   R0213 finding, not assumed).
4. **CCR formula**: expected to reuse R0010's/R0011's own full-32-bit
   `handle_add_l_dn_dn`/`handle_sub_l_dn_dn` formula, matching R0230's
   own AI finding (full CCR, not flag-untouched).
5. **Fallible operations**: expected TWO or THREE (destination read,
   destination write, possibly a separate write-back step) - re-derive
   fresh from EOR's own R0213 Gate 0, not assumed from AI's own count.
6. **A7 exception**: re-confirm whether A7's own postincrement-by-2-
   not-1 exception (established at MOVE's own R0033) applies to `.L`
   size here (expected NOT APPLICABLE at `.L`, since `.L` is always
   a multiple of 2 anyway - the A7 exception only matters at byte
   width, deferred to this mechanism's own byte/word wave).
7. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Postincrement-shaped misdecode
   regression BEFORE writing any code.
8. **New ADR needed?** Reason fresh at R0232's own Gate 2 - expected
   "no".

After Postincrement, five mechanisms remain (Predecrement,
Displacement, Indexed, Absolute Short, Absolute Long), each following
EOR's own R0215-R0224 pacing (establishment + byte/word wave per
mechanism).

**R0232** — FROZEN (2026-08-21, commits `ecdf5fa` feature + `2537ec4`
freeze). `ADDQ.L #<data>,(An)+`, `SUBQ.L #<data>,(An)+` — opens ADDQ's/
SUBQ's own second `<ea>` mechanism, Postincrement, mirroring EOR's own
R0213 establishment pattern for this identical mechanism exactly.
`MATCH = 0x5098` (ADDQ.L), `0x5198` (SUBQ.L), each R0230's own AI
MATCH `+0x0008` (mode `011`), confirmed against EOR's own R0213
`+0x0008` step. **Write-back-only-on-success ordering re-confirmed by
direct inspection of `handle_eor_l_dn_pi`'s own R0213 source, not
assumed to extend Address Register Indirect's own (no auto-modify)
shape**: read-modify-write at the PRE-increment address, then
increment An by 4 ONLY AFTER a successful write. CCR reuses R0230's
own full-32-bit `<ea>` formula unchanged (full CCR, not the
flag-untouched An-direct shape). TWO fallible Memory operations,
matching EOR's own R0213 finding (the write-back to the address
register itself cannot fail). A7's own byte-width postincrement-by-2
exception (MOVE's own R0033) confirmed NOT YET OBSERVABLE at `.L` size
— explicitly deferred to this mechanism's own byte/word wave. A
dedicated non-collision regression confirms the Address Register
Indirect shape (R0230's own real opcode) still decodes through its own
handler AND does NOT increment its own An — positively proving which
handler ran, not inferring it from the result value alone. **PROACTIVE
cross-file check performed BEFORE writing any code, found ZERO
collisions**, continuing R0229-R0231's own discipline. 24 new checks
in `test_cpu_addq.c` (202 total), 24 new checks in `test_cpu_subq.c`
(199 total). **ZERO test-authoring bugs** — all checks passed on the
first build/test run for both files. No new ADR.

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). Address Register Indirect is 100% COMPLETE
for both mnemonics (R0230-R0231). Postincrement is now OPEN at `.L`
size only (R0232).

Open Gate 0 for **R0233**: the natural "second wave" for THIS
mechanism, mirroring EOR's own R0213→R0214 precedent -
`ADDQ.B/W #<data>,(An)+`, `SUBQ.B/W #<data>,(An)+`. Key research
questions Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x5018` (ADDQ.B), `0x5058` (ADDQ.W), `0x5118` (SUBQ.B),
   `0x5158` (SUBQ.W) - each R0231's own AI byte/word MATCH `+0x0008`
   (mode `011` instead of `010`).
2. **CCR formula**: reuse R0231's own AI byte/word partial-width
   idiom (which itself reuses R0013's/R0014's own ADD.B/W/SUB.B/W
   formulas), NOT R0230's/R0232's own full-32-bit `.L` formula.
3. **A7's own byte-width postincrement-by-2 exception**: THIS is the
   mechanism where it first becomes observable for ADDQ/SUBQ - MOVE's
   own R0033/R0034 established A7 always advances by 2 (not 1) at
   BYTE width specifically to preserve word alignment, while every
   other register (A0-A6) advances by exactly 1. Re-derive fresh from
   MOVE's own `postincrement_byte_amount` helper, not assumed.
4. **Fallible operations**: expected TWO per size, matching R0232's
   own `.L` finding and EOR's own R0214 finding at this identical
   mechanism.
5. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Postincrement byte/word-shaped
   misdecode regression BEFORE writing any code.
6. **New ADR needed?** Reason fresh at R0233's own Gate 2 - expected
   "no".

After R0233, five mechanisms remain (Predecrement, Displacement,
Indexed, Absolute Short, Absolute Long), each following EOR's own
R0215-R0224 pacing.

**R0233** — FROZEN (2026-08-21, commits `5d8ebec` feature + `45a10f0`
freeze). `ADDQ.B/W #<data>,(An)+`, `SUBQ.B/W #<data>,(An)+` — the
natural "second wave" for Postincrement, mirroring EOR's own
R0213→R0214 precedent for this identical mechanism exactly.
`MATCH = 0x5018` (ADDQ.B), `0x5058` (ADDQ.W), `0x5118` (SUBQ.B),
`0x5158` (SUBQ.W), each R0231's own AI byte/word MATCH `+0x0008`.
CCR reuses R0231's own AI byte/word partial-width formula. **A7's own
postincrement-by-2-not-1 byte-width exception (MOVE's own R0033)
CONFIRMED OBSERVABLE FOR THE FIRST TIME in ADDQ's/SUBQ's own history**
— re-derived by direct inspection of `handle_eor_b_dn_pi`'s own R0214
usage of `postincrement_byte_amount`, not assumed to apply merely
because the helper already exists in the codebase. Proven by dedicated
tests confirming both the A3-advances-by-1 case and the
A7-advances-by-2 case, in both privilege modes. TWO fallible Memory
operations per size, matching R0232's own `.L` finding and EOR's own
R0214 finding. Dedicated non-collision regressions confirm the AI
shape (R0231's own real opcode) still decodes through its own handler
and does NOT increment. **PROACTIVE cross-file check performed BEFORE
writing any code, found ZERO collisions**, continuing R0229-R0232's
own discipline. 18 new checks in `test_cpu_addq.c` (220 total), 18 new
checks in `test_cpu_subq.c` (217 total). **ZERO test-authoring bugs**
— all checks passed on the first build/test run for both files. No
new ADR. **This CLOSES Postincrement entirely for both ADDQ and SUBQ,
at all three sizes (R0232-R0233) — the SECOND of ADDQ's/SUBQ's own
seven expected `<ea>` mechanisms to reach full closure.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). Address Register Indirect (R0230-R0231) AND
Postincrement (R0232-R0233) are BOTH 100% COMPLETE for both mnemonics
— the first two of ADDQ's/SUBQ's own seven expected `<ea>` mechanisms.
Four mechanisms remain: Predecrement, Displacement, Indexed, Absolute
Short, Absolute Long.

Open Gate 0 for **R0234**: the next mechanism, Predecrement, mirroring
EOR's own R0215 establishment pattern for this identical mechanism -
`ADDQ.L #<data>,-(An)`, `SUBQ.L #<data>,-(An)`. Key research questions
Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x50A0` (ADDQ.L), `0x51A0` (SUBQ.L) - the `+0x0008` mode
   step from Postincrement (mode `100` instead of `011`), re-derive
   fresh, cross-check against EOR's own R0215 step shape.
2. **Decrement-BEFORE-access ordering**: Predecrement is structurally
   the MIRROR of Postincrement - the address register is decremented
   FIRST, then the (now-current) address is used for the read/modify/
   write. Re-derive this ordering fresh from EOR's own R0215 finding
   (`handle_eor_l_dn_pd`), not assumed by symmetry with Postincrement's
   own "increment after" shape - the two mechanisms are NOT simple
   mirror images in every respect (e.g. does a failed read/write still
   leave An decremented, or does the decrement get "undone"? EOR's own
   R0215 answer must be checked directly, not guessed).
3. **CCR formula**: expected to reuse R0230's own full-32-bit `<ea>`
   formula, matching every prior mechanism.
4. **Fallible operations**: expected TWO, matching every prior
   mechanism, but re-confirm the exact ordering relative to the
   decrement.
5. **A7's own predecrement-by-2 byte-width exception**: `predecrement_
   byte_amount` (established at R0035) - expected to apply
   symmetrically, deferred to this mechanism's own byte/word wave
   where it first becomes observable for ADDQ/SUBQ, same posture as
   R0232's own deferral of the postincrement exception.
6. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Predecrement-shaped misdecode
   regression BEFORE writing any code.
7. **New ADR needed?** Reason fresh at R0234's own Gate 2 - expected
   "no".

After Predecrement, four mechanisms remain (Displacement, Indexed,
Absolute Short, Absolute Long), each following EOR's own R0217-R0224
pacing.

**R0234** — FROZEN (2026-08-21, commits `7d41ae8` feature + `fc3c996`
freeze). `ADDQ.L #<data>,-(An)`, `SUBQ.L #<data>,-(An)` — opens ADDQ's/
SUBQ's own third `<ea>` mechanism, Predecrement, mirroring EOR's own
R0215 establishment pattern for this identical mechanism exactly.
`MATCH = 0x50A0` (ADDQ.L), `0x51A0` (SUBQ.L), each R0232's own PI
MATCH `+0x0008` (mode `100`), confirmed against EOR's own R0215
`+0x0008` step. **Decrement-before-access ordering re-derived by
direct inspection of `handle_eor_l_dn_pd`'s own R0215 source, NOT
assumed by mechanical mirror-image reasoning from Postincrement's own
"increment after" shape**: the decremented address is computed FIRST
(into a local variable, `An - 4`), used for the read-modify-write, and
committed to An only AFTER a successful write. CCR reuses R0230's own
full-32-bit `<ea>` formula unchanged. TWO fallible Memory operations,
matching every prior mechanism. A7's own predecrement-by-2 byte-width
exception confirmed NOT YET OBSERVABLE at `.L` size — deferred to this
mechanism's own byte/word wave. A dedicated test proves the operation
reads/writes at the NEW (decremented) address using an explicit
poison value at the original address — not just checking the final
register value, which alone couldn't distinguish the correct ordering
from a plausible-sounding wrong one. A dedicated non-collision
regression confirms the Postincrement shape (R0232's own real opcode)
still decodes through its own handler AND increments (not decrements)
its own An. **PROACTIVE cross-file check performed BEFORE writing any
code, found ZERO collisions**, continuing R0229-R0233's own
discipline. **ONE genuine test-authoring bug caught during Gate 4,
specific to Predecrement's own addressing shape**: the initial
determinism test wrote both the opcode word and the operand data at
the same address, since Predecrement's own operand address (`An - 4`)
is the FIRST ADDQ/SUBQ `<ea>` shape that doesn't equal `An` directly —
a genuinely new collision risk no prior mechanism's own tests could
have hit, caught by the first build/test run and fixed. 25 new checks
in `test_cpu_addq.c` (245 total), 25 new checks in `test_cpu_subq.c`
(242 total). No new ADR.

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). Address Register Indirect (R0230-R0231) AND
Postincrement (R0232-R0233) are BOTH 100% COMPLETE for both mnemonics.
Predecrement is now OPEN at `.L` size only (R0234).

Open Gate 0 for **R0235**: the natural "second wave" for THIS
mechanism, mirroring EOR's own R0215→R0216 precedent -
`ADDQ.B/W #<data>,-(An)`, `SUBQ.B/W #<data>,-(An)`. Key research
questions Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x5020` (ADDQ.B), `0x5060` (ADDQ.W), `0x5120` (SUBQ.B),
   `0x5160` (SUBQ.W) - each R0233's own PI byte/word MATCH `+0x0008`
   (mode `100` instead of `011`).
2. **CCR formula**: reuse R0233's own PI byte/word partial-width
   idiom, NOT R0234's own full-32-bit `.L` formula.
3. **A7's own predecrement-by-2 byte-width exception**: THIS is the
   mechanism where it first becomes observable for ADDQ/SUBQ -
   `predecrement_byte_amount` (established at R0035) expected to apply
   symmetrically to `postincrement_byte_amount`'s own R0233 usage, but
   re-derive fresh from EOR's own R0216 finding
   (`handle_eor_b_dn_pd`), not assumed.
4. **Watch for the R0234-discovered address-collision risk**: test
   addresses for byte/word Predecrement need the SAME care R0234's own
   fix required, since `An - 1`/`An - 2` are just as capable of
   accidentally aliasing an opcode address as `An - 4` was.
5. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Predecrement byte/word-shaped
   misdecode regression BEFORE writing any code.
6. **New ADR needed?** Reason fresh at R0235's own Gate 2 - expected
   "no".

After R0235's own byte/word wave closes Predecrement entirely, four
mechanisms remain (Displacement, Indexed, Absolute Short, Absolute
Long), each following EOR's own R0217-R0224 pacing.

**R0235** — FROZEN (2026-08-21, commits `8511061` feature + `d5ae239`
freeze). `ADDQ.B/W #<data>,-(An)`, `SUBQ.B/W #<data>,-(An)` — the
natural "second wave" for Predecrement, mirroring EOR's own
R0215→R0216 precedent for this identical mechanism exactly.
`MATCH = 0x5020` (ADDQ.B), `0x5060` (ADDQ.W), `0x5120` (SUBQ.B),
`0x5160` (SUBQ.W), each R0233's own PI byte/word MATCH `+0x0008`. CCR
reuses R0233's own PI byte/word partial-width formula. **A7's own
predecrement-by-2-not-1 byte-width exception (MOVE's own R0035)
CONFIRMED OBSERVABLE FOR THE FIRST TIME in ADDQ's/SUBQ's own history**
— re-derived by direct inspection of `handle_eor_b_dn_pd`'s own R0216
usage of `predecrement_byte_amount`, not assumed merely because
R0233's own postincrement-by-2 exception already confirmed the general
pattern for these two mnemonics. Proven by dedicated tests confirming
both the A3-decrements-by-1 case and the A7-decrements-by-2 case, in
both privilege modes. TWO fallible Memory operations per size,
matching R0234's own `.L` finding and EOR's own R0216 finding.
Dedicated non-collision regressions confirm the Postincrement shape
(R0233's own real opcode) still decodes through its own handler and
INCREMENTS (not decrements). **PROACTIVE cross-file check performed
BEFORE writing any code, found ZERO collisions**, continuing
R0229-R0234's own discipline. **ZERO test-authoring bugs — R0234's own
address-collision lesson applied PROACTIVELY this time**: every test
address was chosen from a pre-planned, strictly separated opcode/data
range before any test was written, rather than discovered reactively.
18 new checks in `test_cpu_addq.c` (263 total), 18 new checks in
`test_cpu_subq.c` (260 total). No new ADR. **This CLOSES Predecrement
entirely for both ADDQ and SUBQ, at all three sizes (R0234-R0235) —
the THIRD of ADDQ's/SUBQ's own seven expected `<ea>` mechanisms to
reach full closure.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). Address Register Indirect (R0230-R0231),
Postincrement (R0232-R0233), AND Predecrement (R0234-R0235) are ALL
100% COMPLETE for both mnemonics — the first three of ADDQ's/SUBQ's
own seven expected `<ea>` mechanisms. Four mechanisms remain:
Displacement, Indexed, Absolute Short, Absolute Long.

Open Gate 0 for **R0236**: the next mechanism, Displacement, mirroring
EOR's own R0217 establishment pattern for this identical mechanism -
`ADDQ.L #<data>,(d16,An)`, `SUBQ.L #<data>,(d16,An)`. Key research
questions Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x50A8` (ADDQ.L), `0x51A8` (SUBQ.L) - the `+0x0008` mode
   step from Predecrement (mode `101` instead of `100`), re-derive
   fresh, cross-check against EOR's own R0217 step shape.
2. **A GENUINELY NEW mechanism shape**: Displacement is the FIRST
   ADDQ/SUBQ `<ea>` mechanism with an EXTENSION WORD - a signed 16-bit
   displacement added to An to form the effective address. Re-derive
   the exact fallible-operation count fresh from EOR's own R0217
   finding (THREE fallible operations: extension-word read,
   destination read, destination write - not the TWO every prior
   mechanism needed), not assumed to still be two.
3. **CCR formula**: expected to reuse R0230's own full-32-bit `<ea>`
   formula, matching every prior mechanism (Displacement has no
   auto-modify, so no reason to expect a different CCR shape).
4. **No A7 exception expected**: Displacement has no auto-modify at
   all, so A7 aliasing is APPLICABLE only as the base-register role
   (same as every prior mechanism), with NO byte-width special case -
   re-confirm, not assume.
5. **PC advancement**: expected `pc += 4` (opcode word + one 16-bit
   extension word) - a NEW value, never used before in ADDQ's/SUBQ's
   own history (every mechanism so far used `pc += 2`).
6. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Displacement-shaped misdecode
   regression BEFORE writing any code.
7. **New ADR needed?** Reason fresh at R0236's own Gate 2 - expected
   "no".

After Displacement, three mechanisms remain (Indexed, Absolute Short,
Absolute Long), each following EOR's own R0219-R0224 pacing.

**R0236** — FROZEN (2026-08-21, commits `86c6bd0` feature + `ad3e9be`
freeze). `ADDQ.L #<data>,(d16,An)`, `SUBQ.L #<data>,(d16,An)` — opening
Displacement, ADDQ's/SUBQ's own fourth `<ea>` mechanism, mirroring
EOR's own R0217 establishment pattern for this identical mechanism
exactly. `MATCH = 0x50A8` (ADDQ.L), `0x51A8` (SUBQ.L), each R0234's own
PD MATCH `+0x0008` (mode `101` instead of `100`), re-confirmed against
EOR's own `AM_CPU_OPCODE_EOR_L_DN_DI_MATCH -
AM_CPU_OPCODE_EOR_L_DN_PD_MATCH == 0x0008` step. **CONFIRMED: THE
FIRST ADDQ/SUBQ `<ea>` MECHANISM WITH AN EXTENSION WORD** — re-derived
by direct inspection of `handle_eor_l_dn_di`'s own R0217 source, not
assumed. **THREE fallible Memory operations — a genuinely new count**:
extension-word read (at `pc + 2`, the FIRST fallible operation — on
failure, `cpu` is completely untouched and `pc` is NOT advanced),
destination read, destination write, matching EOR's own R0217 finding
exactly. The displacement is sign-extended
(`(int32_t)(int16_t)ext_word`) and added to the base address register
via an `int64_t` intermediate to avoid signed-overflow UB, proven by a
dedicated negative-displacement test (`0xFFFC` = -4) that confirms the
effective address is computed by SUBTRACTING, not merely producing
some numeric result. **`pc += 4` CONFIRMED — a new value**, every
prior ADDQ/SUBQ mechanism used `pc += 2`. **NO A7 byte-width
exception CONFIRMED** — Displacement has no auto-modify at all, a
dedicated test proves the address register itself is bit-for-bit
unchanged after execution; A7 is used purely as a base-register role
via `read_address_register`, exercised in both privilege modes. CCR
reuses R0230's own full-32-bit `<ea>` formula unchanged, matching
every prior mechanism. Dedicated non-collision regression confirms the
Predecrement shape (R0234's own real opcode) still decodes through its
own handler and DECREMENTS its own An, positively distinguishing which
handler ran. **PROACTIVE cross-file check performed BEFORE writing any
code, found ZERO collisions**, continuing R0229-R0235's own
discipline. **ZERO test-authoring bugs** — continuing R0235's own
proactive application of R0234's own address-collision lesson, every
test address was pre-planned into strictly separated ranges
(opcode+extension-word: `0x000-0x0A0`, data: `0x100+`) before any test
was written, extended here to Displacement's own distinct
`An + displacement` effective-address shape. 22 new checks in
`test_cpu_addq.c` (285 total), 22 new checks in `test_cpu_subq.c` (282
total). No new ADR. **Displacement is now OPEN at `.L` size only for
both ADDQ and SUBQ — the byte/word second wave is deferred to R0237,
mirroring EOR's own R0217→R0218 precedent.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). Address Register Indirect (R0230-R0231),
Postincrement (R0232-R0233), AND Predecrement (R0234-R0235) are ALL
100% COMPLETE for both mnemonics. Displacement is now OPEN at `.L`
size only (R0236).

Open Gate 0 for **R0237**: the natural "second wave" for THIS
mechanism, mirroring EOR's own R0217→R0218 precedent -
`ADDQ.B/W #<data>,(d16,An)`, `SUBQ.B/W #<data>,(d16,An)`. Key research
questions Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x5028` (ADDQ.B), `0x5068` (ADDQ.W), `0x5128` (SUBQ.B),
   `0x5168` (SUBQ.W) - each R0231's own AI byte/word MATCH `+0x0018`
   (mode `101` instead of `010`), re-derive fresh, cross-check against
   EOR's own R0217→R0218 step shape.
2. **CCR formula**: expected to reuse R0231's own AI byte/word
   partial-width idiom, NOT R0236's own full-32-bit `.L` formula -
   re-derive fresh, do not assume merely because Displacement's own
   `.L` form reused R0230's formula.
3. **THREE fallible operations persist at byte/word too**: expected to
   still be extension-word read, destination read, destination write -
   re-confirm the count doesn't collapse or change at narrower widths.
4. **No A7 exception, still**: Displacement has no auto-modify at any
   size, so no byte-width A7 exception is expected at `.B`/`.W`
   either - re-confirm, not assume merely because R0236's own `.L`
   form already confirmed it.
5. **Address-collision risk persists**: the SAME `An + displacement`
   non-`An`-equal address shape R0236 pre-planned for applies
   identically at byte/word - continue the proactive separated-range
   discipline from the start.
6. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Displacement byte/word-shaped
   misdecode regression BEFORE writing any code.
7. **New ADR needed?** Reason fresh at R0237's own Gate 2 - expected
   "no".

After R0237's own byte/word wave closes Displacement entirely, three
mechanisms remain (Indexed, Absolute Short, Absolute Long), each
following EOR's own R0219-R0224 pacing.

**R0237** — FROZEN (2026-08-21, commits `11d0fb3` feature + `6196a9f`
freeze). `ADDQ.B/W #<data>,(d16,An)`, `SUBQ.B/W #<data>,(d16,An)` —
the natural "second wave" for Displacement, mirroring EOR's own
R0217→R0218 precedent for this identical mechanism exactly.
`MATCH = 0x5028` (ADDQ.B), `0x5068` (ADDQ.W), `0x5128` (SUBQ.B),
`0x5168` (SUBQ.W), each R0231's own AI byte/word MATCH `+0x0018`
(three mode steps), re-confirmed against EOR's own
`AM_CPU_OPCODE_EOR_B_DN_DI_MATCH - AM_CPU_OPCODE_EOR_B_DN_AI_MATCH ==
0x0018` step. Combines R0236's own extension-word-first,
three-fallible-operation shape with R0231's own AI byte/word
partial-width CCR idiom, re-confirmed via direct inspection of
`handle_eor_b_dn_di`'s own R0218 source, not assumed to persist merely
because it held at `.L`. **NO A7 byte-width exception CONFIRMED at
this mechanism — a genuinely DIFFERENT outcome from R0233's own
Postincrement finding and R0235's own Predecrement finding, both of
which DID discover an A7 exception at their own byte/word wave.**
Proven by a dedicated test confirming the address register is
bit-for-bit unchanged after execution at byte width, in both privilege
modes. `pc += 4` at every size, matching R0236's own `.L` finding.
Dedicated non-collision regression confirms the `.L`-size Displacement
shape (R0236's own real opcode) still decodes through its own
32-bit-wide handler. **PROACTIVE cross-file check performed BEFORE
writing any code, found ZERO collisions**, continuing R0229-R0236's
own discipline. **ZERO test-authoring bugs** — continuing R0235's own
and R0236's own proactive application of R0234's own address-collision
lesson, every test address was pre-planned into strictly separated
ranges (opcode+extension-word: `0x0B0-0x180`, data: `0x210+`) before
any test was written. 26 new checks in `test_cpu_addq.c` (311 total),
26 new checks in `test_cpu_subq.c` (308 total). No new ADR. **This
CLOSES Displacement entirely for both ADDQ and SUBQ, at all three
sizes (R0236-R0237) — the FOURTH of ADDQ's/SUBQ's own seven expected
`<ea>` mechanisms to reach full closure.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). Address Register Indirect (R0230-R0231),
Postincrement (R0232-R0233), Predecrement (R0234-R0235), AND
Displacement (R0236-R0237) are ALL 100% COMPLETE for both mnemonics —
the first four of ADDQ's/SUBQ's own seven expected `<ea>` mechanisms.
Three mechanisms remain: Indexed, Absolute Short, Absolute Long.

Open Gate 0 for **R0238**: the next mechanism, Indexed, mirroring
EOR's own R0219 establishment pattern for this identical mechanism -
`ADDQ.L #<data>,(d8,An,Xn)`, `SUBQ.L #<data>,(d8,An,Xn)`. Key research
questions Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x50B0` (ADDQ.L), `0x51B0` (SUBQ.L) - R0236's own DI
   MATCH `+0x0008` (mode `110` instead of `101`), re-derive fresh,
   cross-check against EOR's own
   `AM_CPU_OPCODE_EOR_L_DN_IX_MATCH - AM_CPU_OPCODE_EOR_L_DN_DI_MATCH
   == 0x0008` step (already confirmed via direct inspection this
   session: `0xB1B0 - 0xB1A8 == 0x8`).
2. **A GENUINELY MORE COMPLEX extension word than Displacement's
   own**: Indexed's own "brief extension word" (confirmed via direct
   inspection of `handle_eor_l_dn_ix`) packs THREE distinct fields -
   bit 15 selects Dn vs An as the index register, bits 14-12 select
   which register, bit 11 selects word (sign-extended) vs long index
   size, and bits 7-0 hold an 8-bit displacement (NOT 16-bit like
   Displacement's own extension word) - re-derive each field's exact
   bit position fresh, do not assume the shape resembles Displacement's
   own simpler 16-bit-displacement-only extension word.
3. **Still THREE fallible Memory operations**: extension-word read,
   destination read, destination write - re-confirm the count doesn't
   change despite the more complex address computation (which is pure
   register/immediate arithmetic, not a Memory operation itself).
4. **CCR formula**: expected to reuse R0230's own full-32-bit `<ea>`
   formula, matching every prior mechanism.
5. **No A7 exception expected, following R0237's own precedent**:
   Indexed has no auto-modify at all (same as Displacement), so re-
   confirm rather than assume merely because Displacement's own byte/
   word wave already found no exception - Indexed's own byte/word wave
   (a future Release) is where this must actually be re-tested.
6. **`pc += 4`**: expected, matching Displacement's own finding (one
   extension word regardless of its own greater internal complexity).
7. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Indexed-shaped misdecode
   regression BEFORE writing any code.
8. **New ADR needed?** Reason fresh at R0238's own Gate 2 - expected
   "no".

After Indexed, two mechanisms remain (Absolute Short, Absolute Long),
each following EOR's own R0221-R0224 pacing.

**R0238** — FROZEN (2026-08-21, commits `e680f39` feature + `fa55733`
freeze). `ADDQ.L #<data>,(d8,An,Xn)`, `SUBQ.L #<data>,(d8,An,Xn)` —
opening Indexed, ADDQ's/SUBQ's own fifth `<ea>` mechanism, mirroring
EOR's own R0219 establishment pattern exactly. `MATCH = 0x50B0`
(ADDQ.L), `0x51B0` (SUBQ.L), each R0236's own DI MATCH `+0x0008` (mode
`110` instead of `101`), re-confirmed against EOR's own
`AM_CPU_OPCODE_EOR_L_DN_IX_MATCH - AM_CPU_OPCODE_EOR_L_DN_DI_MATCH ==
0x0008` step. **CONFIRMED: Indexed's own "brief extension word" is
GENUINELY MORE COMPLEX than Displacement's own** — re-derived by
direct inspection of `handle_eor_l_dn_ix`'s own R0219 source, not
assumed to resemble Displacement's own simpler shape: bit 15 selects
Dn(0)/An(1) as the index register's own file, bits 14-12 select which
register, bit 11 selects word-sign-extended(0)/long(1) index width,
and bits 7-0 hold only an 8-bit signed displacement (not
Displacement's own 16-bit field). The effective address is a
THREE-term sum (`An + index_value + disp8`), computed via an
`int64_t` intermediate. **STILL THREE fallible Memory operations —
re-confirmed, NOT grown** despite the greater decoding complexity: the
index-register lookup is pure register arithmetic, never a Memory
access. `pc += 4`, matching Displacement's own finding. CCR reuses
R0230's own full-32-bit `<ea>` formula unchanged. NO A7 auto-modify
exception (same reasoning as Displacement's own R0236/R0237 finding),
and for the FIRST time A7 is proven correct in TWO distinct roles —
base register AND index register — across both privilege modes (four
combinations), a genuinely new combinatorial surface no prior
mechanism exercised. Dedicated test confirms an ADDRESS register (not
just a data register) can serve as the index. Dedicated non-collision
regression confirms the Displacement shape (R0236's own real opcode)
still decodes through its own handler. **PROACTIVE cross-file check
performed BEFORE writing any code, found ZERO collisions**, continuing
R0229-R0237's own discipline. **ZERO test-authoring bugs** —
continuing R0235's/R0236's/R0237's own proactive application of
R0234's own address-collision lesson, every test address was
pre-planned into strictly separated ranges (opcode+extension-word:
`0x1A0-0x260`, data: `0x2E0+`) before any test was written. 26 new
checks in `test_cpu_addq.c` (337 total), 26 new checks in
`test_cpu_subq.c` (334 total). No new ADR. **Indexed is now OPEN at
`.L` size only for both ADDQ and SUBQ — the byte/word second wave is
deferred to R0239, mirroring EOR's own R0219→R0220 precedent.**

## Next Atomic Action

**MOVE's, ADD's, SUB's, CMP's, AND's, OR's, and EOR's own
addressing-mode surfaces are ALL 100% COMPLETE.** ADDQ's own AND
SUBQ's own `Dn`-destination AND `An`-destination forms are ALL 100%
COMPLETE (R0225-R0229). Address Register Indirect (R0230-R0231),
Postincrement (R0232-R0233), Predecrement (R0234-R0235), AND
Displacement (R0236-R0237) are ALL 100% COMPLETE for both mnemonics.
Indexed is now OPEN at `.L` size only (R0238).

Open Gate 0 for **R0239**: the natural "second wave" for THIS
mechanism, mirroring EOR's own R0219→R0220 precedent -
`ADDQ.B/W #<data>,(d8,An,Xn)`, `SUBQ.B/W #<data>,(d8,An,Xn)`. Key
research questions Gate 0 must resolve, not assume:

1. **MATCH derivation**: same `0xF1F8` MASK shape. Expected
   `MATCH = 0x5030` (ADDQ.B), `0x5070` (ADDQ.W), `0x5130` (SUBQ.B),
   `0x5170` (SUBQ.W) - each R0237's own DI byte/word MATCH `+0x0008`
   (mode `110` instead of `101`), re-derive fresh, cross-check against
   EOR's own `AM_CPU_OPCODE_EOR_B_DN_IX_MATCH -
   AM_CPU_OPCODE_EOR_B_DN_DI_MATCH == 0x0008` step (already confirmed
   via direct inspection this session: `0xB130 - 0xB128 == 0x8`).
2. **CCR formula**: expected to reuse R0231's own AI byte/word
   partial-width idiom, NOT R0238's own full-32-bit `.L` formula -
   re-derive fresh, do not assume merely because Indexed's own `.L`
   form reused R0230's formula.
3. **THREE fallible operations persist at byte/word too**: expected to
   still be extension-word read, destination read, destination write -
   re-confirm the count doesn't collapse or change at narrower widths.
4. **No A7 exception, still, in EITHER role**: Indexed has no
   auto-modify at any size, so no byte-width A7 exception is expected
   at `.B`/`.W` either, whether A7 appears as base or index - re-
   confirm, not assume merely because R0238's own `.L` form already
   confirmed it.
5. **Address-collision risk persists**: the SAME three-term
   non-`An`-equal address shape R0238 pre-planned for applies
   identically at byte/word - continue the proactive separated-range
   discipline from the start.
6. **PROACTIVE cross-file check**: `grep` both `test_cpu_addq.c` and
   `test_cpu_subq.c` for any existing Indexed byte/word-shaped
   misdecode regression BEFORE writing any code.
7. **New ADR needed?** Reason fresh at R0239's own Gate 2 - expected
   "no".

**R0239** — FROZEN (2026-08-21, commits `f93b34b` feature + `2323083`
freeze). `ADDQ.B/W`/`SUBQ.B/W #<data>,(d8,An,Xn)` — Indexed's own
byte/word wave, combining R0238's own brief-extension-word decode with
R0231's own AI partial-width CCR idiom. NO A7 exception in EITHER
register role (base or index), re-confirmed via four dedicated tests -
matching Displacement's own R0237 outcome, not Postincrement's/
Predecrement's own "exception found" outcome. 31 new checks in each
suite (368/365 total). No new ADR. **Indexed CLOSES entirely for both
ADDQ and SUBQ, at all three sizes (R0238-R0239) — the FIFTH of seven
expected `<ea>` mechanisms.**

## *** PROTOCOL CHANGE (2026-08-21): CPU Architecture Release Optimization Protocol ***

Francesco has adopted an experimental, milestone-scoped protocol
replacing the fine-grained one-mechanism-per-release cadence used
through R0239. Full text saved to memory
(`aminds-cpu-release-optimization-protocol`). Core change: Claude now
determines release scope dynamically from repo state, batching
aggressively when patterns are already proven (as with every ADDQ/SUBQ
`<ea>` mechanism since R0230) and reserving small isolated releases
for genuinely new architecture/CPU state. Governance, the Definition
of Done, and all validation requirements are UNCHANGED. Scoped ONLY to
CPU Architecture; not to be extended to future milestones without
Francesco's explicit approval, evaluated once this milestone
completes.

## Next Atomic Action

Two mechanisms remain for ADDQ/SUBQ: Absolute Short (`(xxx).W`) and
Absolute Long (`(xxx).L`). Per the new protocol, both are batched into
a SINGLE release (R0240) across all three sizes and both mnemonics (12
new opcode rows total), since neither introduces new architecture:
both reuse the already-proven `<ea>` full-32-bit CCR formula (R0230)
and byte/word partial-width idiom (R0231), both have NO register
operand at all for the destination (no base register, no index, hence
no A7-aliasing surface whatsoever - simpler than every prior
mechanism), and EOR's own R0221-R0224 reference handlers
(`handle_eor_*_dn_aw`/`_al`) confirm the same three-fallible-operation
extension-word-first shape throughout (one 16-bit sign-extended
extension word for Absolute Short, one 32-bit extension for Absolute
Long, `pc += 4`/`+= 6` respectively). `MASK` for these two mechanisms
is `0xF1FF` (not `0xF1F8`), since the register field is fully fixed
(`000` for AW, `001` for AL), not wildcarded. Completing R0240 closes
ADDQ's/SUBQ's own ENTIRE `<ea>` phase — mirroring EOR's own R0224
"entire addressing-mode surface complete" milestone marker.

**R0240** — FROZEN (2026-08-21, commits `3fc7a19` feature + `b15bb58`
freeze). `ADDQ`/`SUBQ #<data>,(xxx).W` (Absolute Short) and
`#<data>,(xxx).L` (Absolute Long), ALL THREE SIZES, BOTH MNEMONICS,
batched into ONE Release — the first executed under the new CPU
Architecture Release Optimization Protocol. Twelve new handlers.
`MASK = 0xF1FF` confirmed (register field fixed, not wildcarded) via
direct inspection of EOR's own `AM_CPU_OPCODE_EOR_B_DN_AW_MASK`.
Absolute Short sign-extends a 16-bit extension word (`pc += 4`);
Absolute Long reads a full 32-bit extension address directly
(`pc += 6`, a NEW value never used before in ADDQ's/SUBQ's own
history). STILL THREE fallible Memory operations at both mechanisms.
NEITHER mechanism reads any register at all for the destination
address — no base register, no index register, hence NO A7-aliasing
surface whatsoever, the simplest `<ea>` shape of all seven. CCR reuses
R0230's own full-32-bit formula at `.L` and R0231's own byte/word
partial-width idiom at `.B`/`.W`, both unchanged. A permanent
test-coverage limitation is documented (not silently assumed covered):
this project's own 1024-byte flat host Memory model cannot represent
an address large enough to positively distinguish Absolute Short's own
sign-extension from zero-extension via any in-bounds test. Proactive
cross-file check found ZERO collisions across all twelve new opcode
values. **ZERO test-authoring bugs despite the twelve-handler batched
scope** — all checks passed on the first build/test run for both
files. 22 new checks in `test_cpu_addq.c` (390 total), 22 new checks
in `test_cpu_subq.c` (387 total). No new ADR.

## *** MAJOR MILESTONE: WITH R0240's OWN FREEZE, ADDQ's AND SUBQ's OWN ENTIRE `<ea>` ADDRESSING-MODE PHASE IS 100% COMPLETE ***

All seven expected `<ea>` mechanisms (Address Register Indirect,
Postincrement, Predecrement, Displacement, Indexed, Absolute Short,
Absolute Long), at all three sizes, for both mnemonics, are now fully
implemented and tested. Combined with their own already-complete `Dn`-
and `An`-destination forms (R0225-R0229), **ADDQ's and SUBQ's own
entire instruction surface is now 100% COMPLETE** — the 8th and 9th
mnemonics (after MOVE, ADD, SUB, CMP, AND, OR, EOR) to reach this
state in this project's own history.

**R0241** — FROZEN (2026-08-21, commits `4704c10` feature + `e86c797`
freeze). `LEA <ea>,An` (Load Effective Address) — the FIRST genuinely
new instruction family since ADDQ/SUBQ opened at R0225, and the second
Release executed under the CPU Architecture Release Optimization
Protocol. Scoped as its own isolated Release (new architecture: zero
CCR effect, no destination Memory access), but batched across all
seven of its own valid "control" addressing submodes (AI, DI, IX, AW,
AL, PCDI, PCIX) since every submode's own address computation reuses
an already-proven formula unchanged (R0230/R0236/R0238/R0240 and
MOVE's own R0053/R0055 PC-relative establishment). Encoding
`0100 aaa 111 mmm rrr`, cross-checked against two well-known real
opcode values (`LEA (A0),A0 = 0x41D0`, `LEA (xxx).W,A0 = 0x41F8`) —
both matched the derivation exactly. **CONFIRMED: the first
instruction in this project's own history that touches NO CCR bit at
all**, proven by a dedicated test poisoning the entire SR beforehand.
**CONFIRMED: LEA's own AI submode is the first decode path with a
GUARANTEED-success outcome** — no fallible Memory operation exists at
all (no extension word, no destination access). PC-relative base
(`cpu->pc + 2`, the extension word's own address) re-derived from
MOVE's own R0053/R0055 handlers, not assumed. A7 correctness proven
separately in both its distinct roles (read-only source, write-only
destination). New file `tests/machine/test_cpu_lea.c`, new
`test_cpu_lea` executable — the first new build target since
`test_cpu_subq` at R0227. 45 checks across 27 tests, zero
test-authoring bugs on the first run. No new ADR.

**R0242** — FROZEN (2026-08-21, commits `43859cc` feature + `6d7ebda`
freeze). `PEA <ea>` (Push Effective Address) — the natural companion
to LEA (R0241), and the third Release executed under the CPU
Architecture Release Optimization Protocol. The union of two
already-proven mechanisms, batched across all seven of its own valid
addressing submodes: LEA's own R0241 address-computation formulas
(reused byte-for-byte unchanged) and BSR's own R0022 stack-push
discipline (`am_cpu_get_a7`/`am_cpu_set_a7`, decrement-before-write,
commit-only-after-success, reused unchanged). Encoding
`0100 1000 01 mmm rrr` (no destination-register field at all - unlike
LEA's own `aaa`, PEA's own destination is always A7), cross-checked
against the well-known real opcode value `PEA (A0) = 0x4850`.
**CONFIRMED: a genuinely new failure class** - PEA's own push write
can fail (out-of-range new stack address), applying to EVERY submode
including AI (which has no extension-word read to fail but DOES have
its own push write). A dedicated test confirms `PEA (A7)` correctly
reads A7's own OLD value as the source BEFORE independently
decrementing A7 as the destination, ruling out a plausible ordering
bug. CCR re-confirmed untouched, matching LEA's own R0241 finding. New
file `tests/machine/test_cpu_pea.c`, new `test_cpu_pea` executable. 42
checks across 25 tests, zero test-authoring bugs on the first run. No
new ADR.

**R0243** — FROZEN (2026-08-21, commits `f81566b` feature + `e64ce20`
freeze). `BTST`/`BCHG`/`BCLR`/`BSET Dn,Dn` (register bit-number form,
Dn destination) — the first genuinely new instruction family since
LEA/PEA, and the fourth Release executed under the CPU Architecture
Release Optimization Protocol. Batches all four mnemonics (identical
structure, differing only in a 2-bit opmode field and a one-line
modification rule) into one isolated Release. Encoding
`0000 sss 1 oo mmm rrr`, `MASK = 0xF1F8`, cross-checked against the
well-known real opcode value `BTST D1,D0 = 0x0300`. **CONFIRMED: the
FIRST mnemonic family where Z is NOT "result == 0"** — Z is set from
the tested bit's own PRE-modification value ("Z: Set if the bit
tested is zero... N, V, C: Not affected"), requiring a new
`set_z_flag_from_tested_bit` helper since `set_nz_flags` would compute
the wrong value and incorrectly touch N. Bit number confirmed modulo
32 for the Dn destination width. Same-register source/destination
case (`BTST D0,D0` etc.) proven correct per mnemonic. No fallible
operation exists at all (guaranteed success, matching LEA's own AI
submode). Four new files (`test_cpu_btst.c`/`bchg`/`bclr`/`bset.c`),
four new executables — the largest single-Release build-target
addition since R0016 (AND.L+OR.L). 61 checks across 36 tests, zero
test-authoring bugs on the first run. No new ADR.

**R0244** — FROZEN (2026-08-21, commits `f8bfe15` feature + `9de0ee9`
freeze). `BTST`/`BCHG`/`BCLR`/`BSET #<data>,Dn` (immediate bit-number
form, Dn destination) — Bit Manipulation's own natural "second wave",
mirroring R0243's own register-bit-number establishment. Encoding
`0000 1000 oo mmm rrr`, `MASK = 0xFFF8` (a NEW mask shape — only the
destination register is wildcarded now, vs R0243's own two-field
wildcard), cross-checked against the well-known real opcode value
`BTST #0,D0 = 0x0800`. **CONFIRMED: a genuinely new failure mode** —
the extension-word read can fail, the FIRST fallible operation Bit
Manipulation has ever had (R0243's own register form is guaranteed to
succeed). `pc += 4`, a new value for this family (R0243's own register
form used `pc += 2`). `set_z_flag_from_tested_bit` reused unchanged;
the modulo-32 bit-number wrap re-confirmed (not assumed) at this form
too. Non-collision with the register form proven by direction of `pc`
advancement, not just successful decode. Extends the four existing
R0243 test files in place (no new build target). 64 new checks across
the four suites (32/31/31/31), zero test-authoring bugs on the first
run. No new ADR. **Bit Manipulation's own register AND immediate
bit-number forms are now both complete for the Dn destination; Memory
`<ea>` destinations (modulo-8 bit numbering) remain deferred.**

**R0245** — FROZEN (2026-08-21, commits `640eae0` feature + `e82c2fb`
freeze). `ASL`/`ASR #<data>,Dn` (quick-immediate count, Dn destination,
`.L` size only) — opens the Shift/Rotate family, the largest remaining
unscoped mnemonic family in this milestone, and the second genuinely
new instruction family (after Bit Manipulation) opened under the
Release Optimization Protocol. Scoped conservatively, mirroring
ADDQ's own R0225 precedent (`.L` only, quick count only, Dn
destination only), since shift/rotate CCR rules are genuinely more
complex than any prior mnemonic's own V/C formula. Encoding
`1110 ccc d ss i tt rrr`, `MASK = 0xF1F8`, cross-checked against
`ASL.L #1,D0 = 0xE380`/`ASR.L #1,D0 = 0xE280`. CCR formulas re-derived
directly from Musashi's own `asl,32,s`/`asr,32,s` reference handlers
(the project's own approved secondary cross-check reference), not
assumed from any prior mnemonic: `X = C` = the last bit shifted out;
ASL's own `V` set unless the top `(data+1)` bits of the original value
are all identical (sign changed during the shift); ASR's own `V`
ALWAYS CLEAR. **CONFIRMED: V and C CAN both be set together for ASL —
a genuinely DIFFERENT outcome from ADDQ's own R0225 "never both set"
finding**, proven by a dedicated test (`D0=0x80000000`,
`ASL.L #1,D0` → Z, C, X, AND V all set). No "shift count is 0" special
case needed (the quick field is always 1-8, never literally 0),
re-confirmed via Musashi's own `,32,s` vs `,32,r` handler distinction.
**A genuine bug caught and fixed during Gate 4**: the initial MATCH
constants were derived with the quick-count field baked in (data=1)
instead of wildcarded to 0 (the convention every other quick-data
MATCH constant in this project uses), causing the opcode-builder's
own field-OR step to double-count the field and never match the
dispatch table — every check in the first test run failed, diagnosed
via a standalone scratch C reproduction and fixed before the clean
run. New files `test_cpu_asl.c`/`test_cpu_asr.c`, two new executables.
39 checks across 22 tests (21/18). No new ADR.

**R0246** — FROZEN (2026-08-21, commits `dd3e4cd` feature + `7e4a124`
freeze). `LSL`/`LSR #<data>,Dn` (quick-immediate count, Dn destination,
`.L` size only) — the natural companion to ASL/ASR (R0245), reusing
the exact same table shape (`tt = 01` instead of `00`). Every CCR fact
re-derived directly from Musashi's own `lsl,32,s`/`lsr,32,s` reference
handlers, not assumed to mirror ASL/ASR merely because the opcode
shape is identical: **LSL's own `X`/`C` formula is byte-for-byte
identical to ASL's own, but `V` is ALWAYS CLEAR** — proven with a
dedicated test using the EXACT operand (`D0=0x80000000`) that sets V
for ASL, positively demonstrating the difference. **LSR's own result
is a plain UNSIGNED right shift with ZERO fill** (genuinely different
from "ASR without the sign check" — contrasted directly against ASR's
own sign-extension in a dedicated test), and `V` is ALWAYS CLEAR too.
`N` re-confirmed always clear for LSR at any quick count 1-8 via
direct reasoning about the zero-filled result's own bit 31, not merely
trusted because `set_nz_flags` happened to be reused. **R0245's own
MATCH-constant lesson applied PROACTIVELY** — both constants correctly
derived as their own field=0 base from the start, verified by direct
arithmetic before any handler code was written. Zero test-authoring
bugs, all checks passed on the first run for both files. New files
`test_cpu_lsl.c`/`test_cpu_lsr.c`, two new executables. 39 checks
across 21 tests (19/20). No new ADR.

**R0247** — FROZEN (2026-08-21, commits `3e3ec3e` feature + `9150075`
freeze). `ROL`/`ROR #<data>,Dn` (quick-immediate count, Dn destination,
`.L` size only) — the third Shift/Rotate type opened, reusing
ASL/ASR/LSL/LSR's own table shape with `tt = 11`. Every CCR fact
re-derived directly from Musashi's own `rol,32,s`/`ror,32,s` reference
handlers. **CONFIRMED: X is NOT touched at all by Rotate** — a
genuinely new finding, since every Shift instruction (ASL/ASR/LSL/LSR)
sets `X = C` together, while Rotate only ever affects `C`. Proven with
a TWO-SIDED test pair per mnemonic (X starts clear/rotation sets C →
X stays clear; X starts set/rotation clears C → X stays set),
positively ruling out both "X silently mirrors C" and "X gets cleared
unconditionally". `V` ALWAYS CLEAR for both; `C` reuses the same
bit-position formulas ASL/LSL and ASR/LSR established, re-confirmed
independently rather than assumed to transfer. Encoding cross-checked
against `ROL.L #1,D0 = 0xE398`/`ROR.L #1,D0 = 0xE298`, plus an
out-of-scope cross-check of `tt = 10` (`ROXL.L #1,D0 = 0xE390`)
confirming the `tt` field ordering for whichever Release opens
ROXL/ROXR next. **R0245's own MATCH-constant lesson applied correctly
for the THIRD consecutive Shift/Rotate Release** — zero test-authoring
bugs. New files `test_cpu_rol.c`/`test_cpu_ror.c`, two new
executables. 36 checks across 20 tests (18/18). No new ADR.

**R0248** — FROZEN (2026-08-21, commits `2a49e14` feature + `e93f7c4`
freeze). `ROXL`/`ROXR #<data>,Dn` (quick-immediate count, Dn
destination, `.L` size only) — the fourth and final Shift/Rotate type
at this scope level, reusing ASL/ASR/LSL/LSR/ROL/ROR's own table shape
with `tt = 10` (Rotate through Extend). **With this freeze, the entire
quick-count, `.L`-size, Dn-destination Shift/Rotate family
(ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR) is now 100% COMPLETE.** Every CCR
fact re-derived directly from Musashi's own `roxl,32,s`/`roxr,32,s`
reference handlers. **CONFIRMED: a third distinct CCR relationship for
this family** — unlike Shift (`X = C`, both freshly computed) and
plain Rotate (`X` never touched, R0247), ROXL/ROXR consume the OLD `X`
value as an INPUT to the rotation itself (filling the bit vacated at
the far end), and set the NEW `C` and `X` TOGETHER to the bit rotated
out — a 33-bit rotation. Proven with a same-operand,
different-starting-`X` test pair (isolating `X`'s own role as input)
plus a two-sided pair for the new-`C`/`X`-together finding (old `X`
clear → new `C`/`X` set; old `X` set → new `C`/`X` clear), mirroring
ROL's/ROR's own two-sided-pair discipline but proving the opposite
relationship. `V` ALWAYS CLEAR for both. Encoding cross-checked
against `ROXL.L #1,D0 = 0xE390`, consuming R0247's own already-
verified `tt` field ordering directly rather than re-deriving it.
**R0245's own MATCH-constant lesson applied correctly for the FOURTH
consecutive Shift/Rotate Release** — zero test-authoring bugs. The
result-value formulas — genuinely without precedent in this codebase,
since no prior mnemonic has `X` as both an input and an output — were
independently verified via a standalone 256-case numeric cross-check
against an iterative single-bit reference implementation BEFORE any
test file was written, specifically resolving the ROXR formula (the
one formula lacking a fully independent hand-verified numeric trace
during derivation). New files `test_cpu_roxl.c`/`test_cpu_roxr.c`, two
new executables. 48 checks across 22 tests (24/24). No new ADR.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, Bit Manipulation's own register+immediate forms, and the ENTIRE
quick-count `.L` Shift/Rotate family (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/
ROXR) are ALL 100% COMPLETE. Per the CPU Architecture Release
Optimization Protocol (see the "PROTOCOL CHANGE" entry above), the
next Release's own scope is determined from the actual repository
state at that time, not prescribed here in advance. Candidates flagged
in R0248's own Release Document: the byte/word "second wave" for any
of ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR, the register-count form
(shift/rotate by a Dn value instead of a quick immediate),
MULU/MULS/DIVU/DIVS, Bit Manipulation's own Memory `<ea>` destination
forms (modulo-8 bit numbering), or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI). The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/BTST-BCHG-BCLR-BSET(Dn)/
ASL-ASR-LSL-LSR-ROL-ROR-ROXL-ROXR(L,quick,Dn) remains unscoped: the
rest of Shift/Rotate (byte/word, register-count, Memory `<ea>` forms),
the Bit Manipulation Memory `<ea>` forms, MULU/MULS/DIVU/DIVS,
LINK/UNLK, MOVEM/MOVEP, the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE, and exception handling
beyond RESET all remain entirely unscoped, with no Gate 0 research
done on any of them yet — flagged explicitly here so this is not
silently forgotten.

**R0249** — FROZEN (2026-08-21, commits `b76b773` feature + `509e163`
freeze). `ASL`/`ASR Dx,Dy` (register-count form, Dn destination, `.L`
size only) — opens the register-count Shift/Rotate form, reusing the
quick-count family's own `1110 ccc d ss i tt rrr` table shape with bit
5 (`i`) now `1` (register count) instead of `0` (quick count); bits
11-9 are now the SOURCE register holding the count (`Dx & 0x3F`, range
0-63), not a data field. `MASK = 0xF1F8` unchanged; bit 5 is INCLUDED
in the mask, so quick-count and register-count opcodes structurally
cannot collide. **Scoped CONSERVATIVELY to ONLY ASL/ASR** (not all
eight register-count mnemonics), per the Release Optimization
Protocol's own "scope conservatively when genuinely new architecture
is introduced" guidance — re-derived directly from Musashi's own
`asl,32,r`/`asr,32,r` reference handlers, which branch THREE ways on
the count (impossible for the quick-count form, whose field is always
1-8). **CONFIRMED: `count == 0` leaves the destination COMPLETELY
UNCHANGED, clears `C`, but leaves `X` UNTOUCHED** — the only case in
the entire Shift/Rotate family where a Shift instruction does not set
`X = C` together, proven via a poisoned-`X`-beforehand test per
mnemonic. **CONFIRMED: `count >= 32` collapses the result to a fixed
value, with a genuine divergence between the two mnemonics** — ASL's
own `C`/`X` depend on `count == 32` EXACTLY (clearing unconditionally
for any larger count), while ASR's own `C`/`X` depend ONLY on the
original value's sign bit, identically for every count `>= 32` alike;
proven with dedicated per-mnemonic tests using a count strictly
greater than 32. `1 <= count < 32` reuses the quick-count form's own
proven formulas unchanged. Both formulas independently verified via a
1152-case numeric cross-check (all 64 count values × 9 operand
patterns × both directions) against an independently-coded bit-by-bit
reference implementation, zero mismatches, performed BEFORE any
handler code was written. `tests/machine/test_cpu_asl.c`/
`test_cpu_asr.c` EXTENDED IN PLACE (not forked) — no new executables.
60 new checks across 22 new tests (30/30). No new ADR.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, Bit Manipulation's own register+immediate forms, and the ENTIRE
quick-count `.L` Shift/Rotate family (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/
ROXR) are ALL 100% COMPLETE. ASL's/ASR's own register-count form is
also now complete. Per the CPU Architecture Release Optimization
Protocol (see the "PROTOCOL CHANGE" entry above), the next Release's
own scope is determined from the actual repository state at that
time, not prescribed here in advance. Candidates flagged in R0249's
own Release Document: the remaining six register-count Shift/Rotate
mnemonics (LSL/LSR, ROL/ROR, ROXL/ROXR — the three-way-branch pattern
is now proven and could be batched more aggressively than R0249's own
conservative two-mnemonic scope, now that the pattern is confirmed
safe to reuse), the byte/word "second wave" for the quick-count
family, MULU/MULS/DIVU/DIVS, Bit Manipulation's own Memory `<ea>`
destination forms (modulo-8 bit numbering), or the immediate-to-`<ea>`
forms (ANDI/ORI/EORI/CMPI). The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/BTST-BCHG-BCLR-BSET(Dn)/
ASL-ASR-LSL-LSR-ROL-ROR-ROXL-ROXR(L,quick,Dn)/ASL-ASR(L,register,Dn)
remains unscoped: the rest of Shift/Rotate (byte/word, the remaining
six register-count mnemonics, Memory `<ea>` forms), the Bit
Manipulation Memory `<ea>` forms, MULU/MULS/DIVU/DIVS, LINK/UNLK,
MOVEM/MOVEP, the immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI),
TRAP/TRAPV/CHK, RTE, and exception handling beyond RESET all remain
entirely unscoped, with no Gate 0 research done on any of them yet —
flagged explicitly here so this is not silently forgotten.

**R0250** — FROZEN (2026-08-21, commits `3ec5ff3` feature + `3464c46`
freeze). `LSL`/`LSR Dx,Dy` (register-count form, Dn destination, `.L`
size only) — the natural companion to ASL's/ASR's own R0249
register-count form, reusing the same table shape (`tt = 01` instead
of `00`). **BATCHED both mnemonics together in one Release** (unlike
R0249's own deliberately conservative two-mnemonic-in-isolation
scope), per the Release Optimization Protocol's own "batch
aggressively once a pattern is proven" guidance — re-derived
independently from Musashi's own `lsl,32,r`/`lsr,32,r` reference
handlers, NOT assumed to mirror ASL/ASR merely because the table shape
and `1 <= count < 32` formula are identical. **CONFIRMED: the SAME
three-way branch shape applies** (`count == 0`: destination unchanged,
`X` untouched; `count >= 32`: result collapses to 0). **CONFIRMED: `V`
is ALWAYS CLEAR in every branch for both mnemonics** — a genuine
difference from ASL's own `count >= 32` "nonzero" test. **CONFIRMED: a
genuine divergence between LSL and LSR at `count >= 32`** — LSL's own
`C`/`X` match ASL's own count-sensitive shape (depend on `count == 32`
exactly), but LSR's own `C`/`X` are genuinely DIFFERENT from ASR's own
R0249 finding: LSR reads bit 31 only at `count == 32` exactly and
clears unconditionally for any larger count, UNLIKE ASR where the sign
governs every count `>= 32` alike (LSR's zero-fill result has no
persistent "sign" the way ASR's sign-extension does) — proven via a
dedicated `count = 40` test. Both formulas independently verified via
the same 1152-case numeric cross-check methodology R0249 established,
zero mismatches. **This Release's own Gate 0 also consulted Musashi's
own `rol,32,r`/`ror,32,r`/`roxl,32,r`/`roxr,32,r` handlers and
confirmed they do NOT share this three-way branch shape** — ROL's/
ROR's own register-count form uses a genuinely different TWO-way
branch (count reduced modulo 32 via `& 31`, with a subtle distinction
between `orig_shift == 0`, a true no-op, and `orig_shift == 32`, value
unchanged but `C` freshly recomputed) — deliberately NOT batched into
this Release; deferred to a future Release with its own dedicated
scoping. `tests/machine/test_cpu_lsl.c`/`test_cpu_lsr.c` EXTENDED IN
PLACE (not forked) — no new executables. 46 new checks across 20 new
tests (23/23). No new ADR.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, Bit Manipulation's own register+immediate forms, and the ENTIRE
quick-count `.L` Shift/Rotate family (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/
ROXR) are ALL 100% COMPLETE. ASL's/ASR's/LSL's/LSR's own register-count
forms are also now complete. Per the CPU Architecture Release
Optimization Protocol (see the "PROTOCOL CHANGE" entry above), the
next Release's own scope is determined from the actual repository
state at that time, not prescribed here in advance. Candidates
flagged in R0250's own Release Document: ROL's/ROR's own register-count
form (its OWN dedicated Release, given the genuinely different
two-way-branch-with-modulo-32-wraparound shape R0250's own Gate 0 just
discovered — do NOT assume it batches with ROXL/ROXR without
re-deriving each independently), ROXL's/ROXR's own register-count form
(likely yet another distinct shape given the 33-bit rotation period),
the byte/word "second wave" for the quick-count family, MULU/MULS/
DIVU/DIVS, Bit Manipulation's own Memory `<ea>` destination forms
(modulo-8 bit numbering), or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI). The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/BTST-BCHG-BCLR-BSET(Dn)/
ASL-ASR-LSL-LSR-ROL-ROR-ROXL-ROXR(L,quick,Dn)/ASL-ASR-LSL-LSR(L,register,Dn)
remains unscoped: the rest of Shift/Rotate (byte/word, ROL/ROR's and
ROXL/ROXR's own register-count forms, Memory `<ea>` forms), the Bit
Manipulation Memory `<ea>` forms, MULU/MULS/DIVU/DIVS, LINK/UNLK,
MOVEM/MOVEP, the immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI),
TRAP/TRAPV/CHK, RTE, and exception handling beyond RESET all remain
entirely unscoped, with no Gate 0 research done on any of them yet —
flagged explicitly here so this is not silently forgotten.

**R0251** — FROZEN (2026-08-21, commits `a12cae3` feature + `aaddd6d`
freeze). `ROL`/`ROR Dx,Dy` (register-count form, Dn destination, `.L`
size only) — its OWN dedicated Release, unlike R0250's own batched
LSL/LSR treatment, since R0250's own Gate 0 had already discovered
ROL/ROR use a genuinely different branch architecture. **CONFIRMED:
only a TWO-way branch exists, not three** — `orig_shift == 0` is a
true no-op (C cleared, X untouched); any other `orig_shift` rotates by
`orig_shift & 0x1F` (Rotate's own periodicity collapses a full
multiple of 32 to a value no-op, with no separate `count >= 32`
collapse branch needed at all, unlike every Shift mnemonic).
**CONFIRMED: a subtle THIRD state hides inside the second branch** —
`orig_shift == 32` EXACTLY also produces a value no-op IDENTICAL to
the true `orig_shift == 0` no-op's own RESULT, but `C` is FRESHLY
RECOMPUTED there (from bit 0 of the original value for ROL, bit 31 for
ROR) rather than unconditionally cleared — two inputs producing an
IDENTICAL destination value can produce DIFFERENT `C` outcomes, proven
via a dedicated same-value test pair per mnemonic. `X` re-confirmed
NOT TOUCHED AT ALL in either branch (matching ROL's/ROR's own
quick-count R0247 finding); `V` always clear. Formulas independently
verified via a 1152-case numeric cross-check against a reference that
performs the rotation the LONG way (one bit at a time, `orig_shift`
times, NOT pre-reduced modulo 32), positively CONFIRMING the
periodicity assumption itself rather than merely assuming it — zero
mismatches, performed BEFORE any handler code was written.
`tests/machine/test_cpu_rol.c`/`test_cpu_ror.c` EXTENDED IN PLACE (not
forked) — no new executables. 50 new checks across 22 new tests
(25/25). No new ADR.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, Bit Manipulation's own register+immediate forms, and the ENTIRE
quick-count `.L` Shift/Rotate family (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/
ROXR) are ALL 100% COMPLETE. ASL's/ASR's/LSL's/LSR's/ROL's/ROR's own
register-count forms are also now complete. Per the CPU Architecture
Release Optimization Protocol (see the "PROTOCOL CHANGE" entry above),
the next Release's own scope is determined from the actual repository
state at that time, not prescribed here in advance. Candidates flagged
in R0251's own Release Document: ROXL's/ROXR's own register-count form
(the LAST remaining register-count Shift/Rotate mnemonic pair —
likely yet another distinct shape given the 33-bit rotation period; its
own Gate 0 should re-derive it fresh from Musashi's own `roxl,32,r`/
`roxr,32,r` handlers, not assume it matches either this Release's own
two-way branch or ASL/ASR/LSL/LSR's own three-way branch), the
byte/word "second wave" for the quick-count family, MULU/MULS/DIVU/
DIVS, Bit Manipulation's own Memory `<ea>` destination forms (modulo-8
bit numbering), or the immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI).
The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/BTST-BCHG-BCLR-BSET(Dn)/
ASL-ASR-LSL-LSR-ROL-ROR-ROXL-ROXR(L,quick,Dn)/ASL-ASR-LSL-LSR-ROL-ROR(L,register,Dn)
remains unscoped: the rest of Shift/Rotate (byte/word, ROXL's/ROXR's
own register-count form, Memory `<ea>` forms), the Bit Manipulation
Memory `<ea>` forms, MULU/MULS/DIVU/DIVS, LINK/UNLK, MOVEM/MOVEP, the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE,
and exception handling beyond RESET all remain entirely unscoped, with
no Gate 0 research done on any of them yet — flagged explicitly here
so this is not silently forgotten.

## *** MAJOR MILESTONE: WITH R0252's OWN FREEZE, THE ENTIRE REGISTER-COUNT SHIFT/ROTATE FAMILY IS 100% COMPLETE ***

**R0252** — FROZEN (2026-08-21, commits `7f7caf5` feature + `d511dab`
freeze). `ROXL`/`ROXR Dx,Dy` (register-count form, Dn destination,
`.L` size only) — the LAST remaining register-count Shift/Rotate
mnemonic pair. **With this freeze, ASL/ASR (R0249), LSL/LSR (R0250),
ROL/ROR (R0251), and ROXL/ROXR (R0252) together complete the ENTIRE
register-count Shift/Rotate family**, mirroring the quick-count
family's own R0245-R0248 completion. Re-derived directly from
Musashi's own `roxl,32,r`/`roxr,32,r` reference handlers (non-64-bit
fallback branch), revealing a GENUINELY DIFFERENT architecture from
BOTH prior register-count shapes: **the rotation's own period is 33**
(32 data bits plus X), so `effective_shift = orig_shift % 33`, NOT
`& 0x1F`/mod 32 the way ROL/ROR reduce. **CONFIRMED: only ONE no-op
condition exists, and it is the OPPOSITE of ROL's/ROR's own R0251
divergence** — `orig_shift == 0` and `orig_shift == 33` (the only
other multiple of 33 reachable within `Dx & 0x3F`'s own 0-63 range)
behave IDENTICALLY: destination unchanged, `C` simply mirrors `X`'s
own CURRENT value in both cases — unlike ROL/ROR, where the analogous
`orig_shift == 0` vs. `== 32` pair produced DIFFERENT C outcomes for
an identical destination value. Proven via a dedicated same-value,
two-sided (both starting-X) equivalence test pair per mnemonic. For
`effective_shift` in `1..32`, the quick-count form's own R0248
"old X rotates in, new C/X set together" mechanic generalizes
unchanged from a fixed `data` of 1-8 to any `effective_shift` of 1-32
— independently verified via a 1152-case numeric cross-check (shift
values 1 through 32, extending R0248's own 1-8-only verification),
zero mismatches, performed BEFORE any handler code was written. `V`
always clear. `tests/machine/test_cpu_roxl.c`/`test_cpu_roxr.c`
EXTENDED IN PLACE (not forked) — no new executables. 45 new checks
across 22 new tests (22/23). No new ADR. **Zero test-authoring bugs
across all four register-count Shift/Rotate Releases (R0249-R0252).**

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, Bit Manipulation's own register+immediate forms, the ENTIRE
quick-count `.L` Shift/Rotate family, AND the ENTIRE register-count
`.L` Shift/Rotate family (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR, both
count forms) are ALL 100% COMPLETE. Per the CPU Architecture Release
Optimization Protocol (see the "PROTOCOL CHANGE" entry above), the
next Release's own scope is determined from the actual repository
state at that time, not prescribed here in advance. Candidates flagged
in R0252's own Release Document: the byte/word "second wave" for
either Shift/Rotate count form (quick or register), MULU/MULS/DIVU/
DIVS, Bit Manipulation's own Memory `<ea>` destination forms
(modulo-8 bit numbering), or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI). The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/BTST-BCHG-BCLR-BSET(Dn)/
ASL-ASR-LSL-LSR-ROL-ROR-ROXL-ROXR(L,quick-AND-register,Dn) remains
unscoped: the rest of Shift/Rotate (byte/word for either count form,
Memory `<ea>` forms), the Bit Manipulation Memory `<ea>` forms,
MULU/MULS/DIVU/DIVS, LINK/UNLK, MOVEM/MOVEP, the immediate-to-`<ea>`
forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE, and exception
handling beyond RESET all remain entirely unscoped, with no Gate 0
research done on any of them yet — flagged explicitly here so this is
not silently forgotten.

**R0253** — FROZEN (2026-08-21, commits `19d4258` feature + `3097b16`
freeze). `BTST`/`BCHG`/`BCLR`/`BSET Dn,(An)` (register bit-number
source, Address Register Indirect Memory destination) — the FIRST
Memory `<ea>` destination form for Bit Manipulation; every prior
Release (R0243 Dn form, R0244 immediate-bit-number form) targeted Dn
only. Moves the milestone's own active focus off Shift/Rotate (now
100% complete for both count forms) onto a different mnemonic family.
Reuses the exact same `0000 sss 1 tt mmm rrr` table shape R0243's own
register form established, with `mmm` changed from `000` (Dn) to `010`
(AI). Re-derived directly from Musashi's own `btst,8,r`/`bchg,8,r`/
`bclr,8,r`/`bset,8,r` reference handlers. **CONFIRMED: bit number
modulo 8, not modulo 32** — genuinely re-derived, not assumed to
transfer from the Dn form, since the destination is now a single BYTE
in memory; proven with bit-number 9 (`9%8=1` vs `9%32=9`, genuinely
different). **CONFIRMED: BTST's own FIRST fallible operation ever** —
its Dn form (R0243) never touches Memory at all; the destination byte
read can now fail. **CONFIRMED: BCHG/BCLR/BSET now perform a genuine
Memory read-modify-write**, reusing ADDQ's/SUBQ's own R0230
"read-compute-write-commit-only-after-both-succeed" idiom
(`handle_addq_b_ai`'s own shape) applied to bit-test-and-modify instead
of arithmetic. Z continues to be set from the tested bit's own
PRE-modification value (reusing `set_z_flag_from_tested_bit`
unchanged); N/V/C re-confirmed unaffected.
`tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/`test_cpu_bclr.c`/
`test_cpu_bset.c` EXTENDED IN PLACE (not forked) — no new executables.
72 new checks across 35 new tests (18 checks/8 tests BTST; 18
checks/9 tests each BCHG/BCLR/BSET). No new ADR. One operational fix
during Gate 4: the `verify` target's own echo strings containing
literal `Dn,(An)` parentheses caused a shell syntax error — the SAME
class of issue R0241's own `<ea>` lesson already documented — fixed by
rewording to avoid parentheses entirely.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, the ENTIRE quick-count AND register-count `.L` Shift/Rotate
family, and Bit Manipulation's own Dn-destination forms (register +
immediate bit-number) are ALL 100% COMPLETE. Bit Manipulation's own
Memory `<ea>` destination now has its FIRST submode (Address Register
Indirect) complete too. Per the CPU Architecture Release Optimization
Protocol (see the "PROTOCOL CHANGE" entry above), the next Release's
own scope is determined from the actual repository state at that time,
not prescribed here in advance. Candidates flagged in R0253's own
Release Document: the remaining Memory `<ea>` addressing modes for Bit
Manipulation's own register form (Post-Increment, Pre-Decrement,
Displacement, Indexed, Absolute Short/Long — each following the exact
same idiom R0253 established, likely batchable more aggressively now
that the pattern is proven), the immediate-bit-number form's own
Memory `<ea>` destination, the byte/word "second wave" for either
Shift/Rotate count form, MULU/MULS/DIVU/DIVS, or the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI). The milestone's own
true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/Shift-Rotate(both count
forms, `.L`)/BTST-BCHG-BCLR-BSET(Dn-destination, Dn,(An)) remains
unscoped: the rest of Bit Manipulation's own Memory `<ea>` forms, the
rest of Shift/Rotate (byte/word for either count form, Memory `<ea>`
forms), MULU/MULS/DIVU/DIVS, LINK/UNLK, MOVEM/MOVEP, the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE,
and exception handling beyond RESET all remain entirely unscoped, with
no Gate 0 research done on any of them yet — flagged explicitly here
so this is not silently forgotten.

## *** MAJOR MILESTONE: WITH R0254's OWN FREEZE, BIT MANIPULATION'S OWN REGISTER-BIT-NUMBER SOURCE SUPPORTS EVERY DATA-ALTERABLE DESTINATION MODE ***

**R0254** — FROZEN (2026-08-21, commits `6fa1d0c` feature + `7a7b3d4`
freeze). `BTST`/`BCHG`/`BCLR`/`BSET Dn,<ea>` (register bit-number
source, remaining data-alterable Memory `<ea>` submodes: Post-
Increment, Pre-Decrement, Displacement, Indexed, Absolute Short,
Absolute Long) — batches all SIX remaining submodes across all FOUR
mnemonics in one Release (24 handlers), now that R0253's own Address
Register Indirect submode proved the "combine Bit Manipulation's own
register-bit-number source with ADDQ's own Memory `<ea>`
read-modify-write idiom" pattern with zero test-authoring bugs.
Matches R0240's own aggressive ADDQ/SUBQ `<ea>` batching precedent.
Every addressing computation and read/write sequencing copied
VERBATIM from the corresponding ADDQ.B handler (R0230-R0240),
substituting bit-test-and-modify for arithmetic. Bit number remains
modulo 8 (R0253's own finding, unchanged across every submode); Z
continues to be set from the tested bit's own PRE-modification value;
N/V/C unaffected. PC-relative control addressing explicitly EXCLUDED
(cannot serve as a BCHG/BCLR/BSET destination at all; deferred for
BTST's own dedicated future Gate 0). **With this freeze, Bit
Manipulation's own register-bit-number source now supports EVERY
data-alterable destination mode — Dn plus all seven Memory `<ea>`
submodes.** `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
`test_cpu_bclr.c`/`test_cpu_bset.c` EXTENDED IN PLACE (not forked) —
no new executables. 116 new checks across 48 new tests (29 checks/12
tests per mnemonic — 2 tests per submode: basic correctness +
failure path, deliberately lighter than R0253's own first-Memory-
submode battery since the modulo-8 formula, Z convention, and
dispatch correctness don't vary by submode). No new ADR. Fifteenth
consecutive Release in this segment (R0240-R0254) with zero
test-authoring bugs.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, the ENTIRE quick-count AND register-count `.L` Shift/Rotate
family, and Bit Manipulation's own register-bit-number source (now
covering Dn AND every Memory `<ea>` submode) are ALL 100% COMPLETE.
Per the CPU Architecture Release Optimization Protocol (see the
"PROTOCOL CHANGE" entry above), the next Release's own scope is
determined from the actual repository state at that time, not
prescribed here in advance. Candidates flagged in R0254's own Release
Document: the immediate-bit-number form's own Memory `<ea>`
destinations (mirroring this Release's own batch, now that both the
AI-first-then-batch-the-rest pattern AND the modulo-8 formula are
proven), the byte/word "second wave" for either Shift/Rotate count
form, MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI). The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/Shift-Rotate(both count
forms, `.L`)/BTST-BCHG-BCLR-BSET(Dn+every-Memory-ea-submode, register-
bit-number) remains unscoped: the immediate-bit-number form's own
Memory `<ea>` destinations, BTST's own PC-relative control addressing,
the rest of Shift/Rotate (byte/word for either count form, Memory
`<ea>` forms), MULU/MULS/DIVU/DIVS, LINK/UNLK, MOVEM/MOVEP, the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE,
and exception handling beyond RESET all remain entirely unscoped, with
no Gate 0 research done on any of them yet — flagged explicitly here
so this is not silently forgotten.

**R0255** — FROZEN (2026-08-21, commits `a827d91` feature + `a7570b8`
freeze). `BTST`/`BCHG`/`BCLR`/`BSET #<data>,(An)` (immediate bit-number
source, Address Register Indirect Memory destination) — the FIRST
Release combining Bit Manipulation's own immediate-bit-number mechanic
(R0244) with its own Memory `<ea>` destination mechanic (R0253).
Scoped CONSERVATIVELY to ONLY the AI submode, per the Release
Optimization Protocol's own "scope conservatively when genuinely new
architecture is introduced" guidance. Re-derived directly from
Musashi's own `btst,8,s`/`bchg,8,s`/`bclr,8,s`/`bset,8,s` reference
handlers. **CONFIRMED: TWO extension words, in a specific order** —
the bit-number word is read BEFORE the `<ea>` is computed, in every
handler; for AI specifically (no addressing extension word of its
own), this collapses to a single extension word, matching R0244's own
Dn-form `pc += 4` by COINCIDENCE of AI's own simplicity, NOT
independent proof of the ordering — the ordering itself remains
untested until a submode with its own extension word (DI/IX/AW/AL) is
implemented, explicitly flagged as deferred rather than assumed.
**CONFIRMED: two INDEPENDENT fallible steps** — the bit-number
extension-word read and the destination byte access can each fail
separately, proven via two dedicated tests per mnemonic that each
isolate one failure point while holding the other input valid. Bit
number remains modulo 8 (R0253's own finding); Z/N/V/C unchanged.
`tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/`test_cpu_bclr.c`/
`test_cpu_bset.c` EXTENDED IN PLACE (not forked) — no new executables.
65 new checks across 36 new tests (17 checks/9 tests BTST; 16
checks/9 tests each BCHG/BCLR/BSET). No new ADR. Sixteenth consecutive
Release in this segment (R0240-R0255) with zero test-authoring bugs.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, the ENTIRE quick-count AND register-count `.L` Shift/Rotate
family, Bit Manipulation's own register-bit-number source (Dn plus
every Memory `<ea>` submode), and Bit Manipulation's own immediate-
bit-number source's own AI submode (both Dn and AI) are ALL 100%
COMPLETE. Per the CPU Architecture Release Optimization Protocol (see
the "PROTOCOL CHANGE" entry above), the next Release's own scope is
determined from the actual repository state at that time, not
prescribed here in advance. Candidates flagged in R0255's own Release
Document: the remaining six Memory `<ea>` submodes for the immediate-
bit-number form (DI/IX/AW/AL specifically will be the FIRST to
actually exercise the two-extension-word ordering R0255's own AI
submode could not independently prove — re-derive it fresh from
Musashi's own source, do not assume it transfers from AI's own
degenerate case), the byte/word "second wave" for either Shift/Rotate
count form, MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI). The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/Shift-Rotate(both count
forms, `.L`)/Bit-Manipulation(register-bit-number: Dn+all-Memory-
submodes; immediate-bit-number: Dn+AI-only) remains unscoped: Bit
Manipulation's own immediate-bit-number Memory `<ea>` submodes beyond
AI, BTST's own PC-relative control addressing, the rest of Shift/
Rotate (byte/word for either count form, Memory `<ea>` forms), MULU/
MULS/DIVU/DIVS, LINK/UNLK, MOVEM/MOVEP, the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE, and exception handling
beyond RESET all remain entirely unscoped, with no Gate 0 research
done on any of them yet — flagged explicitly here so this is not
silently forgotten.

## *** MAJOR MILESTONE: WITH R0256's OWN FREEZE, BIT MANIPULATION IS COMPLETE ACROSS BOTH BIT-NUMBER SOURCES AND EVERY DATA-ALTERABLE DESTINATION MODE ***

**R0256** — FROZEN (2026-08-21, commits `a873d18` feature + `c57acc9`
freeze). `BTST`/`BCHG`/`BCLR`/`BSET #<data>,<ea>` (immediate bit-number
source, remaining data-alterable Memory `<ea>` submodes: Post-
Increment, Pre-Decrement, Displacement, Indexed, Absolute Short,
Absolute Long) — batches all SIX remaining submodes across all FOUR
mnemonics in one Release (24 handlers), mirroring R0254's own
equivalent batch for the register-bit-number source. **GENUINELY
EXERCISES the two-extension-word ordering R0255's own AI submode could
not independently prove** — DI/IX/AW/AL are the FIRST submodes with
their own addressing extension word(s), finally making the "bit-number
word read before addressing word" ordering (re-derived from Musashi's
own `,8,s` handlers) independently observable; proven per submode with
tests using DELIBERATELY MISMATCHED numeric values for the bit number
vs. the addressing computation, so a swapped-order implementation
would produce an observably wrong result rather than an accidentally
correct one. `pc` advances by 4 (PI/PD), 6 (DI/IX/AW), or 8 (AL). Bit
number remains modulo 8; Z/N/V/C unchanged. **With this freeze, Bit
Manipulation's own immediate-bit-number source is complete across
EVERY data-alterable destination mode**, matching the register-bit-
number source's own R0254 completion — **Bit Manipulation as a whole
is now complete across BOTH bit-number sources and ALL EIGHT
destination modes** (Dn plus all seven Memory `<ea>` submodes), with
only BTST's own narrow PC-relative control addressing gap remaining
(applicable to BTST alone, since it never writes back).
`tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/`test_cpu_bclr.c`/
`test_cpu_bset.c` EXTENDED IN PLACE (not forked) — no new executables.
120 new checks across 48 new tests (30 checks/12 tests per mnemonic).
No new ADR. Seventeenth consecutive Release in this segment
(R0240-R0256) with zero test-authoring bugs.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, the ENTIRE quick-count AND register-count `.L` Shift/Rotate
family, and Bit Manipulation as a whole (both bit-number sources, all
eight data-alterable destination modes) are ALL 100% COMPLETE. Per the
CPU Architecture Release Optimization Protocol (see the "PROTOCOL
CHANGE" entry above), the next Release's own scope is determined from
the actual repository state at that time, not prescribed here in
advance. Candidates flagged in R0256's own Release Document: BTST's
own PC-relative control addressing (the one remaining Bit Manipulation
gap, applicable to BTST alone), the byte/word "second wave" for either
Shift/Rotate count form, MULU/MULS/DIVU/DIVS, or the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI). The milestone's own
true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/Shift-Rotate(both count
forms, `.L`)/Bit-Manipulation(complete except BTST's own PC-relative
forms) remains unscoped: BTST's own PC-relative control addressing,
the rest of Shift/Rotate (byte/word for either count form, Memory
`<ea>` forms), MULU/MULS/DIVU/DIVS, LINK/UNLK, MOVEM/MOVEP, the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE,
and exception handling beyond RESET all remain entirely unscoped, with
no Gate 0 research done on any of them yet — flagged explicitly here
so this is not silently forgotten.

## *** MAJOR MILESTONE: WITH R0257's OWN FREEZE, BIT MANIPULATION IS 100% COMPLETE — EVERY SOURCE, EVERY DESTINATION MODE ***

**R0257** — FROZEN (2026-08-21, commits `182a257` feature + `2d9c644`
freeze). `BTST Dn,(d16,PC)` / `Dn,(d8,PC,Xn)` / `#<data>,(d16,PC)` /
`#<data>,(d8,PC,Xn)` — BTST's own PC-relative control addressing, the
mnemonic's own final gap. `BCHG`/`BCLR`/`BSET` explicitly excluded:
PC-relative addressing is read-only on real hardware, and those three
always write back, so none can ever legally target it — confirmed
directly from Musashi's own `btst,8,r`/`btst,8,s` reference handlers
(generic templates instantiated across every valid addressing mode
including PC-relative, with no equivalent instantiation for
`bchg`/`bclr`/`bset`). No new addressing mechanism introduced: reuses
LEA's/PEA's own PC-relative base-address formula (R0241/R0242)
verbatim — `base = address of the extension word actually used for
the displacement/index calculation`, not the opcode address. The
register form has no bit-number extension word (the bit number comes
from a Dn register), so its own base is `cpu->pc + 2u`, exactly
matching LEA's/PEA's own finding (`pc += 4` total). **The immediate
form required genuine re-derivation, not assumption**: its own
bit-number extension word occupies `pc + 2` (the ordering R0255/R0256
already established), so the displacement/brief word — and therefore
the PC-relative base — sits at `cpu->pc + 4u`, one extension word
later than the register form's own convention (`pc += 6` total).
Confirmed BEFORE any code was written by reading Musashi's own
`m68ki_get_ea_pcdi`/`m68ki_get_ea_pcix` directly (`old_pc = REG_PC` is
captured AFTER the immediate word has already been consumed for the
`,8,s` variant), avoiding what would have been a subtle, plausible-
looking off-by-one-extension-word bug. Both derivations proven by
dedicated tests using the extension word's own address (not the
opcode address) as the expected base, with the immediate-form tests
additionally using deliberately mismatched bit-number/displacement
values (mirroring R0255's/R0256's own ordering-proof design) so an
incorrect base offset would produce an observably wrong result.
Encoding: mode `111`, reg `010`/`011`, same split as LEA's/PEA's own
PCDI/PCIX constants; register form `MASK = 0xF1FF` (only the
bit-number source register wildcarded), immediate form `MASK =
0xFFFF` (fully fixed). Bit number modulo 8; Z/N/V/C unchanged from
every prior BTST form. `tests/machine/test_cpu_btst.c` EXTENDED IN
PLACE (not forked) — no new executable; `test_cpu_bchg.c`/
`test_cpu_bclr.c`/`test_cpu_bset.c` untouched, since none of the three
has a PC-relative form. 25 new checks across 12 new tests (151 total
in `test_cpu_btst`). No new ADR. Eighteenth consecutive Release in
this segment (R0240-R0257) with zero test-authoring bugs — including
the immediate form's own genuinely unverified-before-this-Release
base-address offset, passing on the first build/test run. **With this
freeze, Bit Manipulation is complete in its entirety**: both
bit-number sources, every data-alterable destination mode, and BTST's
own PC-relative control addressing. No further Bit Manipulation gap
remains.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, the ENTIRE quick-count AND register-count `.L` Shift/Rotate
family, and Bit Manipulation IN ITS ENTIRETY (both bit-number sources,
all eight data-alterable destination modes, AND BTST's own PC-relative
control addressing) are ALL 100% COMPLETE. Per the CPU Architecture
Release Optimization Protocol (see the "PROTOCOL CHANGE" entry above),
the next Release's own scope is determined from the actual repository
state at that time, not prescribed here in advance. Candidates flagged
in R0256's/R0257's own Release Documents: the byte/word "second wave"
for either Shift/Rotate count form (quick-count or register-count),
MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI). The milestone's own true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/Shift-Rotate(both count
forms, `.L`)/Bit-Manipulation(complete) remains unscoped: the rest of
Shift/Rotate (byte/word for either count form, Memory `<ea>` forms),
MULU/MULS/DIVU/DIVS, LINK/UNLK, MOVEM/MOVEP, the immediate-to-`<ea>`
forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE, and exception
handling beyond RESET all remain entirely unscoped, with no Gate 0
research done on any of them yet — flagged explicitly here so this is
not silently forgotten.

**R0258** — FROZEN (2026-08-21, commits `8c7061e` feature + `818be60`
freeze). `ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W #<data>,Dn` - the
quick-count form's own byte/word "second wave" (register-count
byte/word deferred to a follow-up Release). Pure size-field
substitution reusing the already-frozen `.L` quick-count encoding and
CCR shapes (R0245-R0248) for seven of the eight mnemonics. **GENUINE
NEW EDGE CASE FOUND AND RESOLVED**: quick-count's own maximum data
value (8) exactly equals `.B`'s own width (8) for the first time in
this family (never arising at `.W`/`.L`, whose widths comfortably
exceed 8). ASL's own V-flag formula (`top_bits_mask = mask << (width -
(data + 1))`) hits an undefined negative shift at exactly this
boundary - caught by a standalone numerical pre-verification program
(2304 cases: 8 mnemonics x 2 widths x count 1-8 x nine operand
patterns x both `X`-states, cross-checked against an independent
bit-by-bit reference) BEFORE any handler code was written, then
resolved by consulting Musashi's own `asl,8,s,.` reference handler
directly - its own V-flag line carries an explicit `&& shift < 8`
guard found in NO other ASL size variant, confirming a real hardware
boundary Musashi's own authors already had to special-case.
`handle_asl_b_dn` branches: `data < 8` uses the general formula;
`data == 8` sets overflow whenever the original value is nonzero at
all. ROL.B/ROR.B's own same boundary is a VALUE no-op with `C`
freshly recomputed (mirroring R0251's own register-count `count == 32`
finding, restated here for the quick-count form's own byte-width
boundary; no UB, since neither formula carries ASL's own `+1` term).
ROXL.B/ROXR.B's own same boundary is explicitly NOT a value no-op
(their own rotation period is `width + 1`, so `data == 8` is only 8 of
9 steps in a full period). All three distinct outcomes proven by
dedicated tests using operand values chosen specifically to
distinguish the correct formula from the tempting-but-wrong naive
generalization. All eight `test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,
roxr}.c` files EXTENDED IN PLACE (not forked) - no new executables.
143 new checks across 106 new tests. No new ADR. **Two of my own
test-authoring arithmetic errors** (wrong hand-computed expected
values in ASR.W's own misdecode test and ROXL.B's own width-boundary
test - not handler defects, since both underlying handlers had already
passed the numerical pre-verification) were caught by `[FAIL]` output
on first run and corrected, breaking the eighteen-Release clean streak
(R0240-R0257) - recorded plainly rather than omitted.

## *** MAJOR MILESTONE: WITH R0259's OWN FREEZE, THE DN-DESTINATION SHIFT/ROTATE ENCODING GRID (8 MNEMONICS x 2 COUNT FORMS x 3 SIZES) IS 100% COMPLETE ***

**R0259** — FROZEN (2026-08-21, commits `68a4813` feature + `424a6ac`
freeze). `ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W Dx,Dy` - the
register-count form's own byte/word "second wave", the natural
symmetric completion of R0258's own quick-count byte/word batch.
Encoding: `MATCH = <quick-count .B/.W MATCH, R0258> | 0x0020`, the
same bit-5 substitution R0249 already established for `.L`. Count
masked from the SAME 6-bit field (`Dx & 0x3F`, 0-63) at every size,
confirmed against Musashi's own `,8,r,.`/`,16,r,.` handlers. **Every
mnemonic's own width-boundary shape was RE-DERIVED, not assumed to
mirror R0258's own quick-count findings** — numerically pre-verified
(5472 cases: 8 mnemonics x 2 widths x nineteen representative counts
x nine operand patterns x both `X`-states) BEFORE any handler code,
finding ZERO mismatches (unlike R0258's own genuine UB hazard) since
register-count's own collapse-branch formulas (ASL/LSL/LSR: gated on
`count == width` exactly, checking a FIXED bit; ASR: unconditional on
sign alone) never carry the `+1` term that caused R0258's own ASL.B
hazard. **Genuinely new finding**: ROL/ROR's own periodic reduction
(`& (width-1)`) and ROXL/ROXR's own (`% (width+1)`) reach their
respective value-no-op boundary at MULTIPLE distinct `orig_shift`
values per width (e.g. 8, 16, 24, 32, 40, 48, 56 for ROL.B - seven
values, vs. the `.L` form's own single value, 32) - proven per
mnemonic with TWO separate such values using different operands, since
register-count's own wide 0-63 range genuinely exercises this
multi-value territory the quick-count form's own narrow 1-8 field
could never reach. ROL/ROR's own `C` is freshly recomputed at every
such value; ROXL/ROXR's own `C` simply mirrors `X` at every one,
confirming R0252's own distinction persists across all of them, not
merely once. 16 new handlers, 16 new table rows, all eight
`test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,roxr}.c` files EXTENDED IN
PLACE - no new executables. 286 new checks across 121 new tests, all
passing on first run (twentieth consecutive clean Release,
R0240-R0259). No new ADR. **With this freeze, the Dn-destination
Shift/Rotate encoding grid is complete in its entirety** — only the
family's own Memory `<ea>` destination form (word-only, shift-by-1,
either count form) remains.

**Also this session**: a comprehensive, read-only status assessment of
the ENTIRE CPU implementation against the full MC68000 specification
was conducted (2026-08-21, no files modified), independently of
release count/LOC/roadmap narrative. Key findings, now the standing
reference for future scope decisions: overall functional completion
≈47%, instruction-set completion ≈51%, architectural-mechanism
completion ≈34%, exception/interrupt completion ≈2% (the single
least-complete area of the entire CPU). Two of the HIGHEST-FREQUENCY
real-world 68000 opcodes — **TST and MOVEA** — are entirely absent and
were not previously flagged as a standalone gap in this file's own
registry (they were only implicitly covered by the generic "unscoped"
closing sentence each entry below already carries). **CLR and NOT are
Dn-only** (≈15% of their own real addressing surface) despite reading
as long-frozen "done" families in a release-count view — real hardware
supports the full alterable `<ea>` for both. **ABCD/SBCD/NBCD (Binary-
Coded Decimal) have never been Gate-0-scoped at all** — absent even
from this file's own prior "remains unscoped" lists, a genuine
omission now corrected here. Full assessment published as an Artifact;
these findings are carried forward into this section's own candidate
list below rather than re-deriving them from scratch next time.

**R0260** — FROZEN (2026-08-21, commits `0124c8d` feature + `9c2d086`
freeze). `TST.B/.W/.L Dn` — a new mnemonic, the first following this
session's own comprehensive status assessment (see above), which
flagged TST as one of the highest-frequency real 68000 opcodes and
entirely unimplemented. Opens a brand-new opcode line (`0x4Axx`) with
zero coupling to the already-frozen MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/
SUBQ/Bit-Manipulation/Shift-Rotate surface, reusing CLR's/NOT's own
R0006 size-field arithmetic (`MASK = 0xFFF8`, `+0x40` per size step)
verbatim. Scoped to all three sizes at once (unlike CLR's/NOT's own
two-release split), since TST computes nothing at all — only reads —
so there is no per-size formula divergence to isolate the way NOT's
own fresh bitwise complement needed. TST is the FIRST single-operand
mnemonic in this codebase's own history that never writes back to its
own destination; this is positively proven (not merely stated) by a
dedicated test per size using a poison-register pattern across the
entire register file. N/Z set from the tested value's own size-
appropriate slice (sign-extended via the established two-sided
partial-width idiom for `.B`/`.W`); V/C unconditionally cleared; X
unaffected. Size field `11` (reserved for TAS, a structurally
adjacent but still-unimplemented mnemonic on the same `0x4Axx` top
byte) confirmed to never collide, since the size field is a disjoint
2-bit partition. New file `tests/machine/test_cpu_tst.c` (63 checks,
28 tests) plus a new `test_cpu_tst` CMake executable, all passing on
first run. No new ADR. Twenty-first consecutive clean Release
(R0240-R0260). Scoped Dn-only; TST's own seven Memory `<ea>`
mechanisms remain deferred, mirroring CLR's/NOT's own still-open gap.

**R0261** — FROZEN (2026-08-21, commits `261d435` feature + `19c01f5`
freeze). `MOVEA.W/.L <ea>,An` — a new mnemonic, the second following
this session's own comprehensive status assessment, alongside TST
(R0260) one of the highest-frequency real-world 68000 opcodes.
UNLIKE TST, structurally COUPLED to the already-frozen MOVE opcode
surface (211 existing constants): shares MOVE's own top-level format,
distinguished only by destination-mode field `001`. Re-verified by
direct bit-level review of every one of MOVE's own ~70 existing
constants BEFORE writing any code (not merely trusted from the
header's own prior "already excluded" comments) — ZERO collision.
Scoped to both sizes × all twelve legal MOVE source addressing forms
in ONE Release, since every addressing computation is already fully
proven by MOVE's own existing handlers (R0025-R0058) and reused
verbatim. CCR: NO FLAGS AT ALL (confirmed via Musashi's own bare-
assignment `movea` handlers — zero `FLAG_*` writes, simpler than TST).
MOVEA.W's own word form sign-extends into the FULL 32-bit destination,
replacing it entirely (confirmed via Musashi's own `MAKE_INT_16`) —
UNLIKE ordinary MOVE.W into Dn, which preserves upper bits. Source An
DIRECT is the FIRST time this codebase reads An as a genuine operand
value (not a base address) via `read_address_register` — ordinary
MOVE's own source-An form was never built either, confirmed via grep.
24 new handlers, 24 new table rows, new `test_cpu_movea.c` (94 checks,
33 tests, one own arithmetic slip caught and fixed on first run).
**Twenty-one pre-existing regression tests in `test_cpu_move.c`**
— which asserted MOVEA-shaped opcodes were rejected as not-
implemented, correct when written — were UPDATED, not deleted, to
assert MOVEA's own real effect, mirroring CLR's/NOT's own R0006/R0104
precedent; each of 30 similarly-named tests was individually read and
classified before touching any file, correctly leaving 9 genuinely
different tests (MOVEA.B's own non-existence; ordinary MOVE's own
still-unimplemented source-An form) untouched. No new ADR.
Twenty-second consecutive Release with the underlying implementation
correct on first try (one test-authoring slip only, immediately caught
and fixed).

**R0262** — FROZEN (2026-08-21, commits `02a66cc` feature +
`be379d6` freeze). `ADDA.W/.L <ea>,An` and `SUBA.W/.L <ea>,An` — two
mnemonics batched together, the third and fourth following this
session's own comprehensive status assessment, address-register
arithmetic. Structurally COUPLED to ADD's/SUB's own already-frozen
opcode surface (their own top nibbles `0xD`/`0x9`), distinguished from
the ordinary Dn-destination forms purely by opmode `011` (word) /
`111` (long) — the same adjacency-disambiguation shape MOVEA's own
destination-mode field `001` established relative to MOVE in R0261.
Scoped to both sizes x all twelve legal source addressing forms x
both mnemonics in ONE Release (48 handlers total), reusing MOVEA's own
already-proven addressing computations verbatim. **Two of three CCR/
sign-extension questions matched MOVEA's own shape, one did not,
and a fourth question MOVEA never posed had to be answered from
scratch** — each independently re-derived against Musashi rather than
assumed to transfer: NO CCR flags at all (re-confirmed via Musashi's
own bare-assignment `adda`/`suba` handlers, not assumed to carry over
from MOVEA — CMPA is the deliberate counter-example, since it DOES set
N/Z/V/C, which is exactly why CMPA was excluded from this Release
rather than batched in); the word form sign-extends only the SOURCE
OPERAND (unlike MOVEA.W's own full-register overwrite), which then
ACCUMULATES onto An's own existing value rather than replacing it; and
the genuinely new same-register postincrement/predecrement ordering
question (e.g. `ADDA.L (A0)+,A0`) was resolved by directly tracing
Musashi's own C statement evaluation order (the source read, including
its own postincrement side effect, completes before the destination
register is dereferenced for accumulation) rather than guessed —
confirmed via dedicated same-register tests with operand values
deliberately chosen so the two plausible orderings diverge. New files
`tests/machine/test_cpu_adda.c` (95 checks, 35 tests, all passing
first run) and `tests/machine/test_cpu_suba.c` (95 checks, 35 tests,
one own arithmetic slip caught and fixed), plus two new CMake
executables. **Fifty pre-existing regression tests across TWO files**
(`test_cpu_add.c`, 25; `test_cpu_sub.c`, 25) — which asserted ADDA-/
SUBA-shaped opcodes were rejected as not-implemented, correct when
written — were UPDATED, not deleted, mirroring MOVEA's own R0261/
`test_cpu_move.c` precedent. **Process finding worth carrying
forward**: the `verify` target's own chained `COMMAND` sequence stops
at the FIRST nonzero exit, so `test_cpu_sub.c`'s own equivalent 25
failures were silently HIDDEN behind `test_cpu_add.c`'s own earlier
failure in the very first post-implementation `verify` run — only
surfaced in a SECOND `verify` run after `test_cpu_add.c` was fixed and
rebuilt in isolation. A future multi-file regression should not be
assumed complete after only the first file's failures are visible in
one `verify` pass. No new ADR. Twenty-third consecutive Release
(R0240-R0262). CMPA deliberately excluded, not merely deferred: its
own genuinely different flag-setting CCR shape (N/Z/V/C, like ordinary
CMP) deserves its own dedicated Release rather than being conflated
with ADDA's/SUBA's own no-flags-at-all shape in the same batch.

**R0263** — FROZEN (2026-08-21, commits `85aa8a6` feature +
`5a3f24c` freeze). `CMPA.W/.L <ea>,An` — the mnemonic deliberately
EXCLUDED from R0262's own ADDA/SUBA batch, now given its own dedicated
Release precisely because its own CCR shape needed its own dedicated
derivation. Structurally COUPLED to CMP's own already-frozen opcode
surface (its own top nibble `0xB`), distinguished from CMP's own
Dn-destination opmodes and from CMPM's own fixed shape by opmode
`011`(word)/`111`(long) — the SAME two opmode values R0262's own
ADDA/SUBA already proved collision-free against their own families.
24 handlers, reusing ADDA's own operand-fetch machinery (R0262)
verbatim, combined with CMP's own flag formula (R0015) verbatim:
computes `An - sign_extend(source)` (`.W`) or `An - source` (`.L`)
purely to derive N/Z/V/C (X unaffected), NEVER writing An back —
confirmed R0262's own prediction that CMPA is the genuine counter-
example to ADDA's/SUBA's own no-flags shape. **Genuinely new
confirmation this Release answered that no prior address-register
Release had ever posed**: at what bit width does the WORD form compute
its own flags? Musashi's own `cmpa,16,.,.` handler sign-extends the
source to a full 32-bit value FIRST, then compares against the FULL
32-bit An using exclusively `_32`-suffixed flag macros — there is no
16-bit-width computation anywhere in this codepath, even for the word
form. Proven with a dedicated differentiator test (`An = 0x00020000`,
source `= 0x0001`: a WRONG 16-bit-only computation would produce N=1,
C=1, while the correct 32-bit computation produces N=0, C=0). The
same-register postincrement-ordering question was NOT re-derived from
scratch — since this Release's own handlers were mechanically
generated from R0262's own already-correct ADDA handlers, the ordering
carries over by construction — but was still independently proven with
a dedicated test using operand values engineered so a wrong ordering
would produce a visibly different C-flag outcome. New file
`tests/machine/test_cpu_cmpa.c` (91 checks, 36 tests, three own
hand-computed flag-expectation slips caught and fixed BEFORE the first
run, then all checks passed on the actual first run). **Thirty-four
pre-existing regression tests across TWO files** (`test_cpu_cmp.c`,
12; `test_cpu_eor.c`, 22) — which asserted CMPA-shaped opcodes were
rejected as not-implemented, correct when written — were UPDATED, not
deleted, mirroring R0261's/R0262's own precedent. **Gate 0 research
correctly predicted `test_cpu_cmp.c`'s own 12 tests but did NOT
surface `test_cpu_eor.c`'s own 22** — discovered only after a first
post-fix `verify` run still failed, the same "chained-command hides
later failures" shape R0262 already documented, recurring here to
hide an entire second file Gate 0 had not even flagged as a candidate.
No new ADR. Twenty-fourth consecutive Release. CMPM remains
deliberately excluded (a structurally distinct, still-unscoped
mnemonic); CMPA.B does not exist on real hardware.

**R0264** — FROZEN (2026-08-21, commits `266e053` feature +
`8de8977` freeze). `CLR.B/.W/.L <ea>` and `NOT.B/.W/.L <ea>` — closing
CLR's/NOT's own long-standing Dn-only gap (R0006/R0104), flagged since
this session's own comprehensive status assessment as ≈15% of their
own real addressing surface. 42 handlers (2 mnemonics x 3 sizes x 7
data-alterable forms: (An), (An)+, -(An), (d16,An), (d8,An,Xn),
(xxx).W, (xxx).L), reusing ADD's/SUB's own memory-destination
addressing computation (R0059-R0122) with the separate source-register
field removed, and MOVEA's own mode-field offset ladder (R0261) for
the encoding derivation. CCR identical to the already-implemented Dn
forms at every size, independently re-confirmed against Musashi, not
assumed to transfer. **Genuinely new architectural question this
Release answered**: CLR's own memory destination performs a discarded
READ before the WRITE, deliberately diverging from Musashi's own
bare-write memory-form handlers to match real MC68000 silicon's own
documented microcode quirk (the same modify-cycle sequence is reused
across every single-operand instruction in this family; CLR simply
never uses the read result) — chosen because the Manifest's own
"Historical Accuracy Over Convenience" priority (Sec 4.2) and the
Motorola manual's own status as Authorized Technical Ground Truth
(Sec 4.3.1) outrank Musashi, an approved secondary cross-check
reference only. This has genuine Amiga-preservation significance:
clearing a memory-mapped hardware register with CLR can trigger that
register's own read side effects, a documented real-hardware gotcha.
**This claim was explicitly NOT overclaimed as empirically tested** —
this project's own `am_memory_read8`/`write8` share an identical
bounds check, so no black-box test can currently distinguish "a
genuine read occurred and failed" from "a bare write would have failed
at the same address anyway"; the dedicated test states this limitation
directly in its own check message, deferred until a memory-mapped I/O
device model exists. New tests: 20 in `test_cpu_clr.c`, 20 in
`test_cpu_not.c`, both EXTENDED IN PLACE (no new executables), all
passing on first run. **Zero pre-existing regression tests required
updating** — an exhaustive grep across the entire test tree for all
42 new MATCH values (applying R0263's own "check the whole tree, not
just the predicted file" lesson proactively rather than reactively)
found zero collisions, a genuine departure from R0261's/R0262's/
R0263's own pattern (21/50/34 updates respectively). Two long-standing
regression tests probing CLR's/NOT's own illegal An-direct mode
(mode=001, permanently out of scope on real hardware) were individually
re-examined and correctly continue to assert rejection, unchanged. No
new ADR. Twenty-fifth consecutive Release.

**R0265** — FROZEN (2026-08-21, commits `bc51761` feature +
`529870b` freeze). `CMPI.B/.W/.L #imm,Dn` — the FIRST Release in this
codebase's own history to open the immediate-group opcode nibble (top
nibble `0000`). Began from a genuine ambiguity, not a settled plan:
this file's own prior "Next Atomic Action" listed CMPI as unscoped,
but `test_cpu_cmp.c` already had passing tests named `test_cmp_*_imm_
dn_*` that read, on the surface, like exactly what CMPI would be.
Rather than trust either signal blindly, direct encoding inspection
was run before any code was written. **Result: both were correct, and
they describe two genuinely different real 68000 opcodes.** The
existing tests cover CMP's own GENERAL opcode (top nibble `0xB`) with
its EA field set to immediate addressing mode (mode=111, reg=100) - a
real, independently legal encoding, since immediate addressing is a
legal source for CMP's own general opcode (the same mechanism ADD's/
SUB's/AND's/OR's own already-implemented `_IMM_DN` forms all use).
CMPI is Motorola's own wholly separate, dedicated opcode (`0000 1100
ss mmm rrr`) that real assemblers conventionally emit for "CMP
#imm,Dn" source syntax - never touched by any prior Release. **The
same check was extended to EOR, unprompted**, to see whether EORI
might have the same "hiding under the general opcode" property CMP/
ADD/SUB/AND/OR all share: it does not, since EOR's own general opcode
is one-directional (Dn is always the source, never able to accept an
immediate the way an EA-field slot would) - EORI, whenever scoped,
will introduce a genuinely NEW capability, not a second route to an
already-reachable one, a distinction now recorded for that future
Release. 3 handlers (Dn-only, all three sizes), reusing CMP's own
flag formula verbatim (CCR identical to ordinary CMP - no new formula,
only a new opcode shape and register-field position). Deliberately
scoped conservatively per the Protocol's own "new architecture" clause:
CMPI's own memory `<ea>` forms and the sibling immediate-group
mnemonics (ADDI/SUBI/ANDI/ORI/EORI, each of which writes back - a
genuinely different concern from CMPI's own never-writes shape) are
deferred. 12 new tests in `test_cpu_cmp.c` (EXTENDED IN PLACE, own
clearly-separated section with its own opcode-builder helpers to avoid
confusion with the pre-existing `_imm_dn_` tests), all passing on
first run. Zero pre-existing regression tests required updating,
confirmed via exhaustive collision grep across the whole test tree
(continuing R0264's own proactive-verification discipline). No new
ADR. Twenty-sixth consecutive Release.

**R0266** — FROZEN (2026-08-21, commits `8be6629` feature +
`d6556cc` freeze). `ADDI/SUBI/ANDI/ORI/EORI.B/.W/.L #imm,Dn` - five
mnemonics batched aggressively behind R0265's own now-proven
immediate-group opcode shape (15 handlers total: 5 mnemonics x 3
sizes, Dn-only). Each top byte spaced by `0x02` within the immediate-
group nibble, matching the real MC68000 opcode map exactly (`ORI=0x00,
ANDI=0x02, SUBI=0x04, ADDI=0x06, [0x08=Bit Manipulation, occupied],
EORI=0x0A, [0x0C=CMPI, R0265]`). **Two distinct CCR formulas, each
independently re-confirmed by direct reading of its own mnemonic's
existing Dn,Dn register-form handler before being reused, not assumed
uniform across all five**: ADDI/SUBI mirror X into C exactly (confirmed
against `handle_add_l_dn_dn`/`handle_sub_l_dn_dn`, R0010/R0011); ANDI/
ORI/EORI clear V/C unconditionally and leave X untouched (confirmed
against `handle_and_l_dn_dn`/`handle_or_l_dn_dn`/`handle_eor_l_dn_dn`,
R0016/R0017). **EORI independently re-confirmed as a genuinely new
capability** (not a second route to an already-reachable effect, per
R0265's own finding): EOR's own general opcode is one-directional
(Dn always the source, never able to accept an immediate), so EORI is
the FIRST way to XOR an immediate into a register in this codebase's
own history - proven with a dedicated full-bit-inversion test, not
merely asserted. Write-back reduces to a single-sided partial-width
case (source and destination are both Dn), a strict subset of ADD.B/W
Dn,Dn's own already-proven two-sided idiom (R0013), confirmed by
tracing the reduction explicitly rather than assumed by analogy. Five
new test files (`test_cpu_addi.c`, `test_cpu_subi.c`, `test_cpu_
andi.c`, `test_cpu_ori.c`, `test_cpu_eori.c`), 65 tests total, all
passing on first run. **A specific collision concern was resolved by
observed `verify` behavior, not grep alone**: opcode `0x0000` (now
ORI.B D0) is also an extremely common plain data-value literal
throughout the test tree, so a raw grep hit list could not by itself
distinguish "dispatched opcode" from "unrelated data value" - a full
`verify` run after implementation confirmed zero pre-existing test
regressions, letting the real dispatcher settle the ambiguity grep
alone could not. No new ADR. Twenty-seventh consecutive Release.

**R0267** — FROZEN (2026-08-21, commits `30297d7` feature +
`05f7fc2` freeze). `CMPI.B/.W/.L <ea>` — closing CMPI's own Dn-only
gap (R0265) across all seven data-alterable memory forms, matching
CLR's/NOT's own R0264 scope exactly (21 handlers: 3 sizes x 7 forms).
Every addressing computation reused verbatim from ADDA's/CMPA's own
memory-form handlers (R0262/R0263); CMPI's own flag formula unchanged
from its Dn-only forms (R0265). **Genuinely new question this Release
answered**: extension-word ORDERING when an instruction carries BOTH
an immediate operand AND an addressing-mode extension word - no prior
handler in this codebase's own history needed both at once (CMPI's
own Dn forms need an immediate but no ea extension word; every
existing memory-form handler needs an ea extension word but no
immediate). Resolved by direct derivation from the Motorola opcode
format: the immediate operand always occupies the extension word(s)
immediately after the opcode word, with any addressing-mode extension
word following it. **Proven, not just asserted**: a dedicated test
(`test_cmpi_l_di_extension_word_ordering`) constructs operand values
where a swapped ordering would compare against a different memory
address using a different immediate, landing on still-zero memory and
mismatching (Z=0) versus the correct ordering's Z=1 - an unambiguous
pass/fail signal. New file `tests/machine/test_cpu_cmpi.c` (61 checks,
20 tests), all passing on first run. **A generator-script bug was
caught by reading the generated source directly before compiling, not
by a failing test**: an early version incorrectly interleaved the
immediate-fetch code into the middle of the address-computation code's
own `if` block for the register-field-free AW/AL forms, splitting a
single fallible read's own error-check across two unrelated
statements - caught on inspection, fixed, and all 21 handlers
regenerated before any table row was wired. Zero pre-existing
regression tests required updating, confirmed via exhaustive collision
grep across the whole test tree. No new ADR. Twenty-eighth consecutive
Release.

**R0268** — FROZEN (2026-08-21, commits `3977751` feature +
`36583ec` freeze). `ANDI/ORI/EORI #imm,CCR` — a small,
self-contained three-handler Release closing part of the long-deferred
"ANDI/ORI/EORI to CCR/SR" gap. Each mnemonic's own already-established
top byte (R0266) combined with the fixed low byte `0x3C`
(register-field-free, `MASK=0xFFFF`, matching CLR's/NOT's own AW/AL
and CMPI's own AW/AL precedent). **Architecturally distinct from these
same three mnemonics' own Dn-only forms (R0266): the bitwise-combined
result BECOMES the new CCR directly** - no N/Z-from-result computation,
no unconditional V/C clear, covering all five condition bits at once.
Only the low byte of `cpu->sr` is ever touched; the system byte
(Trace, Supervisor, IPL) is always preserved. **Deliberately NOT
implemented by copying the Dn-only handler bodies** - written from the
Motorola manual's own description directly, specifically because a
copy-paste would most likely have carried over the Dn-only forms' own
V/C-clear step by accident. **Each mnemonic got its own dedicated
proof, not one shared assertion**: three tests (one per mnemonic)
construct a CCR/immediate pair where the correct "whole byte replaced"
formula and a wrong "clear V/C afterward" formula produce observably
different results. SR forms remain deliberately EXCLUDED - this
codebase has zero privilege-checking/trap-on-privilege-violation
machinery anywhere, confirmed via grep BEFORE scoping this Release
(a checked fact, not an assumption). 21 new tests across `test_cpu_
ori.c`/`test_cpu_andi.c`/`test_cpu_eori.c` (EXTENDED IN PLACE, 7 each),
all passing on first run. Zero pre-existing regression tests required
updating, confirmed via exhaustive collision grep. No new ADR.
Twenty-ninth consecutive Release.

**R0269** — FROZEN (2026-08-21, commits `cf0c175` feature +
`fc8bd16` freeze). `ADDI.B/.W/.L <ea>` — closing ADDI's own Dn-only
gap (R0266) across all seven data-alterable memory forms, matching
CLR's/NOT's own R0264 and CMPI's own R0267 scope exactly (21
handlers: 3 sizes x 7 forms). **The first Release to combine CMPI's
own R0267 proven extension-word ordering with a GENUINE write-back**
(unlike CMPI's own read-only shape) - a pure composition of three
already-proven mechanisms (CMPI's own extension-word ordering, ADD's
own R0059-era memory-destination read-modify-write idiom, ADDI's own
already-proven X-mirrors-C CCR formula from R0266), each traced back
to its own specific prior Release rather than assumed to compose
safely just because each piece works alone. **Applied R0267's own
generator-bug lesson proactively**: a representative sample of the 21
generated handlers (AI, PI, AW, AL, DI) was read in full before any
table row was wired, rather than trusting the generator's own success
message alone. **Deliberately scoped to ADDI alone, not batched with
SUBI** despite SUBI's own Dn-only forms already existing and being
structurally identical modulo the operator - the milestone file had
already flagged the full five-mnemonic memory-form effort as needing
a split, and ADDI's own 21 write-back handlers are already the
largest write-back batch attempted (CMPI's own 21 were read-only, a
simpler failure surface); SUBI's own near-identical memory forms are
the natural next Release. `tests/machine/test_cpu_addi.c` extended in
place (20 new tests, each memory-form basic test confirming the
written-back result via a post-execution memory read), all passing on
first run. Zero pre-existing regression tests required updating,
confirmed via exhaustive collision grep. No new ADR. Thirtieth
consecutive Release.

**R0270** — FROZEN (2026-08-21, commits `7fbff7b` feature +
`51e3248` freeze). `SUBI.B/.W/.L <ea>` — closing SUBI's own Dn-only
gap (R0266) across all seven data-alterable memory forms, matching
ADDI's own R0269 scope exactly (21 handlers: 3 sizes x 7 forms), the
release explicitly named next in R0269's own Release Document Section
15. **Derived mechanically by a scripted transformation of R0269's
own already-frozen ADDI source** (add -> subtract, carry -> borrow,
overflow formula un-inverted: `(a ^ b) & (a ^ result)` with no `~`,
the mirror image of ADDI's own `~(a ^ b) & (a ^ result)`), rather
than hand-written from scratch - the transformation script asserted
the complete absence of leftover ADD-shaped tokens (`is_carry`,
`~(a ^ b)`, `handle_addi_`) across its own output before any line
reached `am_cpu.c`, and a representative sample (AI, AW) was read
directly afterward, applying R0267's own and R0269's own "verify
generated/transformed output by reading it" lesson one level further
(the risk here was a transformation bug in the arithmetic
substitution, not a structural bug in already-proven addressing
logic). `tests/machine/test_cpu_subi.c` extended in place (20 new
tests, mirroring ADDI's own R0269 structure), all passing on first
run. Zero pre-existing regression tests required updating, confirmed
via exhaustive collision grep. **Deliberately kept solo, not batched
with ANDI/ORI/EORI's own memory forms** - SUBI's own 21 handlers
already match ADDI's own R0269 size (the largest write-back
memory-form batch so far), and batching three more mnemonics on top
(63 handlers total) would repeat the exact over-large-Release risk
R0269's own docs/README.md reasoned through when declining to batch
ADDI with SUBI. No new ADR. Thirty-first consecutive Release.

**R0271** — FROZEN (2026-08-21, commits `9840d92` feature +
`0906002` freeze). `ANDI.B/.W/.L <ea>` — closing ANDI's own Dn-only
gap (R0266) across all seven data-alterable memory forms, matching
ADDI's own R0269 and SUBI's own R0270 scope exactly (21 handlers: 3
sizes x 7 forms). **The first of the three write-back memory-form
Releases whose own transformation DELETED arithmetic logic rather
than substituting it** - ANDI's own CCR formula (N/Z from the result,
V/C unconditionally cleared, X untouched) has no carry/overflow
computation at all, unlike ADDI's/SUBI's own X-mirrors-C formula, so
the scripted transformation from R0269's own ADDI source removed the
`is_carry`/`is_overflow` locals and conditional flag-setting entirely
rather than substituting a different formula - and still asserted the
complete absence of leftover arithmetic-shaped tokens across its own
output before any line reached `am_cpu.c`, on the reasoning that a
deletion can introduce a bug just as easily as a substitution can.
Confirmed by direct bit-level inspection (not just grep) that the new
AW/AL constants (register field `000`/`001` at mode `111`) do not
collide with ANDI's own already-frozen `#imm,CCR` form (R0268,
register field `100` at the same mode). `tests/machine/test_cpu_andi.c`
extended in place (19 new tests - one fewer than ADDI's/SUBI's own 20,
since ANDI needs only a single "X untouched" test rather than the
two-state when-set/when-clear pair the X-mirrors-C formula required),
all passing on first run. Zero pre-existing regression tests required
updating, confirmed via exhaustive collision grep. **Deliberately kept
solo, not batched with ORI/EORI's own memory forms** - same
over-large-Release reasoning R0269's and R0270's own docs/README.md
each already applied. No new ADR. Thirty-second consecutive Release.

**R0272** — FROZEN (2026-08-21, commits `001a9ba` feature +
`5945b99` freeze). `ORI.B/.W/.L <ea>` — closing ORI's own Dn-only gap
(R0266) across all seven data-alterable memory forms, matching
ADDI's/SUBI's/ANDI's own R0269/R0270/R0271 scope exactly (21
handlers: 3 sizes x 7 forms). **The smallest transformation yet**:
since ORI's own CCR shape is IDENTICAL to ANDI's own (both N/Z from
result, V/C unconditionally cleared, X untouched), deriving these 21
handlers from ANDI's own already-frozen R0271 source required
substituting only the bitwise operator itself (`&` to `|`) - yet the
transformation script still asserted the complete absence of leftover
`handle_andi_`/`a & b` tokens across its own output before any line
reached `am_cpu.c`, on the reasoning that a single-character-class
substitution missed in one of twenty-one near-identical handlers is
exactly the kind of error that "looks too simple to get wrong" until
it is wrong. `tests/machine/test_cpu_ori.c` extended in place (19 new
tests, mirroring ANDI's own R0271 structure), all passing on first
run. **Two grep hits surfaced during the collision check** (in
`test_cpu_ext.c` and `test_cpu_swap.c`, both mentioning `0x0078` as an
unrelated data value in a comment, not an opcode) were investigated
rather than dismissed, resolved definitively by a zero-regression full
`verify` run - the same empirical-resolution method R0266's own
`0x0000` ambiguity used, now applied a second time. Confirmed by
direct bit-level inspection that the new AW/AL constants (register
field `000`/`001`) do not collide with ORI's own already-frozen
`#imm,CCR` form (register field `100`, same mode). **Deliberately
kept solo, not batched with EORI's own memory forms** - same
over-large-Release reasoning R0269's, R0270's, and R0271's own
docs/README.md each already applied. No new ADR. Thirty-third
consecutive Release.

**R0273** — FROZEN (2026-08-21, commits `2b67303` feature +
`c108249` freeze). `EORI.B/.W/.L <ea>` — closing EORI's own Dn-only
gap (R0266) across all seven data-alterable memory forms, matching
ADDI's/SUBI's/ANDI's/ORI's own R0269-R0272 scope exactly (21
handlers: 3 sizes x 7 forms). **CLOSES THE ENTIRE FIVE-MNEMONIC
IMMEDIATE MEMORY-FORM EFFORT first opened at R0269** - ADDI, SUBI,
ANDI, ORI, and now EORI all have complete addressing-mode parity
between their own Dn-only and seven-form memory-destination shapes.
Derived by the same scripted transformation approach as ORI's own
R0272 (`|` substituted for `^` this time, from ORI's own already-
frozen source), with the same assertion discipline applied
unconditionally. `tests/machine/test_cpu_eori.c` extended in place
(19 new tests, mirroring ORI's own R0272 structure), all passing on
first run. Zero pre-existing regression tests required updating,
confirmed via exhaustive collision grep - unlike ORI's own R0272
check, no textual data-literal false positives surfaced this time.
Confirmed by direct bit-level inspection that the new AW/AL constants
do not collide with EORI's own already-frozen `#imm,CCR` form. **No
batching decision was needed** - EORI is the last mnemonic in the
family, so this Release's own docs explicitly note the absence of a
sibling to weigh against, rather than silently omitting the
discussion the other four Releases each included. No new ADR.
Thirty-fourth consecutive Release.

**R0274** — FROZEN (2026-08-21, commits `2dc8d00` feature +
`ca8bc03` freeze). `TST.B/.W/.L <ea>` — closing the Memory `<ea>` gap
TST's own R0260 comment explicitly flagged in advance, across all
seven data-alterable memory forms (21 handlers: 3 sizes x 7 forms).
**Structurally the SIMPLEST memory-form Release yet** - TST has no
second operand at all, so its own handlers need only a single
fallible read (the destination) with no immediate fetch and no
write-back, unlike every prior memory-form Release. **Generated from
fresh per-form Python templates rather than transforming a sibling
Release's own source** - TST's own shape differs from CMPI's own
R0267 read-only precedent in three simultaneous dimensions (no
immediate fetch, no write-back combined with that, and PC advancement
uniform across size rather than immediate-width-dependent), and a
blind text-substitution transformation risked compounding errors
across all three; explicit templates kept each difference visible and
independently verifiable. Confirmed by direct bit-level inspection
(not just grep) that TST's own new MASK values fully cover the size
field distinguishing TST from TAS's own still-unimplemented opcode
space, so no future TAS implementation could ever collide. Re-verified
(not just assumed) that the pre-existing R0260 regression test for
TST's own still-illegal An-direct mode (`0x4A08`, mode `001`) remains
correct and untouched by this Release's own new AI form (`0x4A10`,
mode `010`) - genuinely distinct encodings. `tests/machine/
test_cpu_tst.c` extended in place (20 new tests), all passing on
first run. Zero pre-existing regression tests required updating,
confirmed via exhaustive collision grep. No new ADR. Thirty-fifth
consecutive Release, and the first Release after the closure of the
five-mnemonic immediate memory-form family (R0269-R0273).

**R0275** — FROZEN (2026-08-22, commits `c453648` feature +
`de1bad0` freeze). `ASL/ASR.W <ea>` — the Shift/Rotate family's own
FIRST Release with a fallible Memory operand, closing the memory-form
gap for these two mnemonics across all seven data-alterable forms
(14 handlers: 2 mnemonics x 7 forms, word-only, fixed count of 1).
**Genuinely different opcode sub-format, not an offset-ladder
extension** - unlike every prior memory-form Release, the Shift/
Rotate memory form repurposes the register form's own size field
(normally B/W/L) to an otherwise-illegal value as its own "this is
the memory form" marker, with the type field relocated to a different
bit position (10-9 vs. 4-3 in the register form). **Required a
dedicated Gate 0 research subagent** to derive the exact bit-level
encoding BEFORE any code was written, cross-checked against
Musashi's own opcode-info table (approved secondary source) - the
first memory-form Release since R0264 to need this kind of
dedicated pre-implementation research rather than a direct
offset-ladder derivation from an already-implemented base, per the
CPU Architecture Release Optimization Protocol's own "scope
conservatively when genuinely new architecture is introduced"
guidance. **Handlers generated from fresh per-form Python templates**
(no sibling Release existed yet to transform from - this is the
family's own first memory-form Release). `tests/machine/
test_cpu_asl.c` and `test_cpu_asr.c` each extended in place (14 new
tests each, 28 total), all passing on first run. Zero pre-existing
regression tests required updating, confirmed via exhaustive
collision grep; Gate 0 research also confirmed no adjacency hazard
anywhere in the `0xE000`-`0xEFFF` range (dedicated exclusively to
Shift/Rotate on the plain MC68000) and flagged the family's own
unassigned/reserved opcode sub-range (`1110 1?? d 11 mmmrrr`) for the
eventual exception-architecture Release's own Gate 0. **Deliberately
scoped to ASL/ASR alone**, mirroring R0245's own Dn-form pairing
precedent exactly (shared `tt=00` "arithmetic" type) - LSL/LSR,
ROL/ROR, and ROXL/ROXR's own memory forms each remain their own
future Release, each now derivable by TRANSFORMING this Release's own
frozen source once its mechanism is proven, the same way SUBI/ANDI/
ORI/EORI's own memory forms were each derived from ADDI's own R0269
precedent. No new ADR. Thirty-sixth consecutive Release.

**R0276** — FROZEN (2026-08-22, commits `a3989b0` feature +
`d776bce` freeze). `LSL/LSR.W <ea>` — closing the memory-form gap for
LSL and LSR across all seven data-alterable forms (14 handlers: 2
mnemonics x 7 forms), transformed from ASL's/ASR's own frozen R0275
source (the shift computations are identical; only the V formula
differs - LSL/LSR always clear V instead of ASL's own computed
top-bits check, and LSR zero-fills instead of ASR's sign-extension).
**Returns to the transformation-script discipline after R0275's own
dedicated Gate 0 research** - no new bit-level derivation was needed
since R0275 already established the type field's own position for
the entire eight-mnemonic Shift/Rotate memory-form family; this
Release simply substituted `tt=01` for `tt=00` and adjusted the CCR
formula per mnemonic, the same "batch aggressively once a pattern is
proven" half of the Release Optimization Protocol R0275's own
"scope conservatively for genuinely new architecture" half had
deliberately deferred. `tests/machine/test_cpu_lsl.c` and
`test_cpu_lsr.c` each extended in place (13/14 new tests), all
passing on first run. Zero pre-existing regression tests required
updating, confirmed via exhaustive collision grep. **Deliberately
scoped to LSL/LSR alone**, mirroring R0246's own Dn-form pairing
precedent (shared `tt=01` "logical" type) - ROL/ROR and ROXL/ROXR
each remain their own future Release. No new ADR. Thirty-seventh
consecutive Release.

**R0277** — FROZEN (2026-08-22, commits `e96b57e` feature +
`a7c9a22` freeze). `ROL/ROR.W <ea>` — closing the memory-form gap for
ROL and ROR across all seven data-alterable forms (14 handlers: 2
mnemonics x 7 forms), reusing R0275's own already-derived opcode
sub-format (`tt=11`) with no new bit-level research needed.
**Deliberately generated fresh per-form templates rather than
transforming R0276's own source** - ROL's/ROR's own CCR-clear mask
omits X ENTIRELY (not merely leaves it unset by a conditional, the
way R0276's own LSL/LSR transformation did relative to ASL/ASR),
so a text-substitution transformation risked silently reintroducing
Shift-family X-mirrors-C behavior into a Rotate-family handler;
writing fresh templates that reuse R0247's own already-proven
`cpu->sr & ~(V | C)` mask verbatim removed that risk by construction.
`tests/machine/test_cpu_rol.c` and `test_cpu_ror.c` each extended in
place (14 new tests each, 28 total), all passing on first run,
including a dedicated "X is genuinely never touched, even when C is
freshly set" differentiator test for each mnemonic. Zero pre-existing
regression tests required updating, confirmed via exhaustive
collision grep. **Deliberately scoped to ROL/ROR alone**, mirroring
R0247's own Dn-form pairing precedent - ROXL/ROXR's own memory forms
remain their own future Release, their own X-consumed-as-an-input
rotate-through-extend mechanic having no memory-form precedent yet
anywhere in this codebase. No new ADR. Thirty-eighth consecutive
Release.

**R0278** — FROZEN (2026-08-22, commits `807e24c` feature +
`7c48c5d` freeze). `ROXL/ROXR.W <ea>` — closing the memory-form gap
for ROXL and ROXR across all seven data-alterable forms (14
handlers: 2 mnemonics x 7 forms), reusing R0275's own already-derived
opcode sub-format (`tt=10`). **CLOSES THE ENTIRE EIGHT-MNEMONIC
SHIFT/ROTATE MEMORY-FORM EFFORT first opened at R0275** - ASL, ASR,
LSL, LSR, ROL, ROR, ROXL, and ROXR all now have complete addressing-
mode parity between their own Dn-only and seven-form memory-
destination shapes. **A third genuinely distinct CCR shape within
this family, structurally requiring fresh templates** - unlike ROL's/
ROR's own R0277 mask-shape difference, ROXL's/ROXR's own compute step
reads the OLD X value as an INPUT before any flag computation begins
at all, a data-flow shape no prior Shift/Rotate memory-form handler's
own source contains anywhere, so no candidate transformation source
existed even in principle; fresh templates were the only structurally
available approach, not merely the safer one. `tests/machine/
test_cpu_roxl.c` and `test_cpu_roxr.c` each extended in place (15 new
tests each, 30 total), all passing on first run, including a
dedicated "old X is genuinely consumed as an input, not merely
ignored" differentiator test for each mnemonic (X set to a known
non-default value beforehand, confirming the destination's own
vacated bit picks up exactly that value). Zero pre-existing
regression tests required updating, confirmed via exhaustive
collision grep. **No batching decision was needed** - ROXL/ROXR is
the last pair in the family, so this Release's own docs explicitly
note the absence of a sibling to weigh against, matching the same
practice R0273's own closure of the immediate memory-form family
already established. No new ADR. Thirty-ninth consecutive Release.

**R0279** — FROZEN (2026-08-22, commits `ef29304` feature +
`94532a4` freeze). `am_cpu_raise_exception`, `ILLEGAL` (`0x4AFC`),
`RTE` (`0x4E73`) — **THE PROJECT'S FIRST REAL MC68000 EXCEPTION
MECHANISM**, ending the ten-consecutive-Release gap (R0269-R0278)
this file's own prior entry flagged as the milestone's single
highest-significance remaining gap. **The first new ADR since
ADR-0008 (R0123)**: `docs/adr/0009-cpu-exception-entry-primitive.md`
records the full Context/Alternatives/Decision/Rationale/
Consequences/Future Implications treatment. `am_cpu_raise_exception`
is a new, isolated CPU-level primitive (ADR-0006-style): reads the
handler address from `vector_number * 4`, pushes the real 6-byte
frame (PC then SR, the real hardware push order) onto `ssp`
EXPLICITLY (never through the current-mode-dependent
`am_cpu_get_a7`/`set_a7` alias BSR/RTS use, since an exception raised
from user mode must still target `ssp`), sets Supervisor, clears
Trace. Deliberately scoped to exactly ONE unambiguous trigger
(`0x4AFC`, the one opcode the MC68000 ISA itself reserves as
always-illegal-by-definition) rather than reinterpreting "any
unmatched opcode" as illegal — that broader rule was explicitly
rejected (see ADR-0009's own Alternatives Considered) because most
currently-unmatched opcodes in this codebase are legally defined
MC68000 instructions not yet decoded, and reclassifying them would
have silently broken `AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own
established "legal but undecoded" contract (R0004) for dozens of
already-frozen regression tests — re-verified untouched via a
dedicated TRAP #0 regression test. **RTE bundled with ILLEGAL in this
same Release**, a deliberate scope-widening judgment call made
directly from the BSR+RTS/R0022 precedent of pairing a push mechanism
with its own matching pop mechanism, rather than the background
research's own more conservative two-phase suggestion — confirmed as
exact inverses via a dedicated `ILLEGAL`-then-`RTE` round-trip test.
`tests/machine/test_cpu_exception.c` — **NEW FILE** (unlike every
R0269-R0278 Release, which extended an existing test file), 18 tests,
all passing after one authoring-time test-data bug (an out-of-bounds
fetch address, `0x00000400` sitting exactly at Memory's own
1024-byte bound) was caught by the first test run and corrected — no
production-code rework required. RTE's own real-hardware
privilege-violation enforcement (executing RTE outside Supervisor
mode should itself raise Privilege Violation) is explicitly NOT
implemented — no privilege-checking machinery exists anywhere yet;
documented as a real, tracked limitation in both the handler's own
doc comment and ADR-0009's own Consequences section, not hidden.
Fortieth consecutive Release.

**R0280** — FROZEN (2026-08-22, commits `f5f2eb2` feature +
`9c033b1` freeze). `TRAP #0`-`#15` (`0x4E40`-`0x4E4F`) — the second
Release extending R0279's own `am_cpu_raise_exception`, chosen first
among ADR-0009's own four named candidates (TRAP, Privilege
Violation, Address Error, Interrupts) specifically because it reuses
the primitive completely unchanged, requiring no new privilege or
alignment machinery. `handle_trap` derives `vector_number = 32 +
(opcode & 0xF)` from its own opcode argument, covering all sixteen
vectors with one `0xFFF0`-masked dispatch-table row. **The one
genuine behavioral difference from ILLEGAL**: TRAP always completes
normally (a software trap, not a fault), so the pushed pc must be the
address of the NEXT instruction, not TRAP's own — `handle_trap`
temporarily advances `pc` by 2 before calling
`am_cpu_raise_exception`, and correctly rolls this back if the call
fails, confirmed via a dedicated test
(`test_trap_via_dispatch_leaves_cpu_completely_unchanged_on_failure`)
specifically because a wrong rollback here would not fail loudly - it
would silently corrupt the NEXT fetch instead of this one. **A
planned, not reactive, cross-file canary-opcode correction**: making
TRAP #0 real invalidated its own prior role as the "legally-defined-
but-undecoded" canary in `test_cpu_instruction_cycle.c` (R0004,
itself already once corrected from RTS at R0022) and
`test_cpu_exception.c` (R0279); a proactive grep for `0x4E4` across
the entire header/source/test tree, run BEFORE any handler code was
written, surfaced both sites in advance, and both were corrected to
NBCD Dn (`0x4800`, confirmed via grep still entirely unimplemented)
in this same Release. `tests/machine/test_cpu_trap.c` — **NEW FILE**,
21 tests, all passing on first run, including a round-trip test
(`TRAP #0` then `RTE`) confirming pc returns to exactly
`original_pc + 2`, distinguishing TRAP's own normal-completion
semantics from ILLEGAL's own fault semantics (which returns to
`original_pc` exactly) at the round-trip level. No new ADR - a named,
anticipated extension of ADR-0009's own primitive, not a new
architectural boundary. Forty-first consecutive Release.

**R0281** — FROZEN (2026-08-22, commits `691b52a` feature +
`1c5b100` freeze). Privilege Violation (vector 8) enforcement on
`RTE` — the third Release extending R0279's own
`am_cpu_raise_exception`, closing a gap explicitly flagged as
deferred since R0279 in both `handle_rte`'s own doc comment and
`specs/accuracy_classification.md`. A dedicated Gate 0 background
research pass confirmed the real MC68000's own complete
eight-instruction privileged list (`ANDI/ORI/EORI #imm,SR`, `MOVE to
SR`, `RESET`-as-instruction, `STOP`, `RTE`, `MOVE USP`) and, via grep,
that **`RTE` is the ONLY one of the eight currently implemented in
this codebase** — making "enforce on RTE only" not a conservative
slice of a larger buildable feature but the complete realizable scope
given what else exists. New file-local helper
`enforce_supervisor_or_raise_privilege_violation` checked as
`handle_rte`'s own FIRST statement - before any of its own pop logic
runs - so a violating RTE leaves whatever frame was already on the
stack completely untouched, confirmed by a dedicated test
(`test_rte_privilege_violation_does_not_pop_the_original_frame`) that
pre-seeds an unrelated frame and confirms it survives byte-for-byte.
Reuses ILLEGAL's own frame shape (pushed pc = RTE's own unadvanced
address), not TRAP's, since Privilege Violation is a genuine fault -
RTE never begins executing. **Zero new opcode-table rows** - the
first of the three exception-extending Releases (R0279/R0280/R0281)
to be purely behavioral, confirmed via an unchanged
`k_opcode_table[]` entry count. **Six pre-existing tests corrected**
(5 in `test_cpu_exception.c`, 1 in `test_cpu_trap.c`) to set
Supervisor before their own RTE call, identified via direct
inspection during Gate 0 - not discovered by a failing `verify` run -
while two round-trip tests (ILLEGAL-then-RTE, TRAP-then-RTE) were
confirmed to already have Supervisor set by the time RTE runs and
needed no change. 4 new tests added to `test_cpu_exception.c`, all
passing on first run. No new ADR. Forty-second consecutive Release.

**R0282** — FROZEN (2026-08-22, commits `9245059` feature +
`c74aebf` freeze). `ANDI/ORI/EORI #imm,SR` — closing the deferral
R0268's own doc comment explicitly recorded ("this codebase has ZERO
privilege-checking... machinery anywhere... Deferred together with
that future work") using the exact mechanism R0281 built to unblock
it: each new handler calls `enforce_supervisor_or_raise_privilege_
violation` (R0281) as its own literal FIRST statement, the "second
privileged instruction" (times three) that helper's own doc comment
anticipated. **Encoding derived by direct cross-check, not
re-derivation from scratch**: the CCR and SR forms differ in exactly
ONE bit (bit 6, the size field's high bit) - `0x003C/0x023C/0x0A3C`
(CCR, R0268) become `0x007C/0x027C/0x0A7C` (SR) - confirmed against
both the Motorola manual and this codebase's own already-frozen CCR
constants. **The one genuine semantic difference from the CCR forms**:
the FULL 16-bit `sr` is the operand (Trace/Supervisor/IPL all live),
not just the CCR low byte - confirmed via dedicated differentiator
tests per mnemonic, including a test proving `ANDI #imm,SR` can
genuinely demote the CPU out of Supervisor mode as part of its own
single effect (real, documented MC68000 behavior, not special-cased
or rejected by the handler). **A deliberate deviation from the Gate 0
research's own suggestion**: `enforce_supervisor_or_raise_privilege_
violation` was kept file-local `static` rather than promoted to a
shared `am_cpu.h` declaration, since all four of its call sites live
in the same translation unit - promoting it would have added public
API surface with zero external callers, contradicting this project's
own "no speculative abstraction" discipline; this reasoning is stated
explicitly in both the header doc comment and the release's own
`accuracy_classification.md` rather than silently diverging from the
research's own recommendation. **Zero addressing-mode dimension**:
confirmed SR is always register-implicit on real hardware for these
three mnemonics - no memory-form ever exists. 22 new tests across
three extended files (8 ORI, 8 ANDI, 7 EORI), all passing on first
run. No new ADR. Forty-third consecutive Release.

**R0283** — FROZEN (2026-08-22, commits `ed89a2c` feature +
`dec4544` freeze). `MOVE An,USP` / `MOVE USP,An` — the smallest of
the real MC68000's own five-form `MOVE to/from SR/CCR/USP` family,
confirmed via dedicated Gate 0 research to require ZERO effective-
address decoding (pure register-to-register); the other four forms
(`MOVE <ea>,CCR`, `MOVE SR,<ea>`, `MOVE <ea>,SR`) each require general
`<ea>` decoding this codebase has never abstracted into a shared
dispatcher, and are deliberately deferred to their own future
Releases - directly following the precedent R0268/R0282 already set
by splitting the CCR-immediate and SR-immediate forms into separate
Releases despite a one-bit encoding difference. **`usp` is referenced
DIRECTLY, not through the current-mode-dependent `am_cpu_get_a7`/
`set_a7` alias** - a real correctness distinction, not a style choice
(the alias answers "what does A7 currently mean," these instructions
ask "what is the value of the register explicitly named usp,"
conflating the two would silently break the instruction's own defined
behavior in exactly the case it exists to handle). **`reg==7` (A7) on
the An side needed NO new logic**: since the privilege check
(R0281's own helper, reused verbatim, fifth and sixth call sites) has
already succeeded by the time either handler runs, Supervisor is
guaranteed set, so the EXISTING `read_address_register`/
`write_address_register`'s own `reg==7` resolution already produces
the correct real-hardware result (`ssp`) - verified by direct
reasoning from the call site's own guaranteed precondition, then
confirmed by a dedicated test per direction, not merely assumed.
New test file `tests/machine/test_cpu_move_usp.c` (mirroring RTE/
TRAP's own new-file-for-privileged-mechanism precedent), 22 checks
across 9 test functions, all passing on first run, including a
round-trip test confirming the pair are exact inverses. No new ADR.
Forty-fourth consecutive Release.

**R0284** — FROZEN (2026-08-22, commits `f997972` feature +
`e451c37` freeze). `MOVE <ea>,CCR` across all twelve addressing
modes (Dn, An, AI, PI, PD, DI, IX, AW, AL, PCDI, PCIX, IMM) - the
first of the three-Release plan R0283's own Gate 0 proposed for the
remaining `MOVE to/from SR/CCR` forms. **Unprivileged, confirmed by
cross-check against R0281's own already-frozen complete
eight-instruction privileged list** (this form is absent from it),
not assumed. **Encoding derived by direct cross-check against
MOVEA's own already-frozen constants**: base opcode `0x44C0` (no free
destination-register field - CCR is fixed, unlike MOVEA's own
bits-11-9 destination-An field), each form's own MATCH equal to
`0x44C0` plus the identical per-mode offset ladder MOVEA's own R0261
doc comment established, verified bit-for-bit against MOVEA_W's own
AW/AL/PCDI/PCIX/IMM MATCH values before any new constant was written.
**Every handler is a direct copy-adaptation of its own same-suffixed
`handle_movea_w_*` counterpart** - identical addressing-mode decode
and extension-word/pc-advancement shape, with only the destination
step (register write → fixed low-byte-into-sr write) and the sign-
extension step (removed - CCR has no sign) changed. **The value
REPLACES CCR directly, not combined via any bitwise operator** -
distinct from ANDI's/ORI's/EORI's own R0268 combine shape - confirmed
via a dedicated differentiator test using non-overlapping bit
patterns specifically so a wrongly-combined result would be visibly
wrong, not coincidentally correct. New test file `tests/machine/
test_cpu_move_ccr.c`, 36 checks across 18 test functions (full
battery on AI, one basic test each for the remaining eleven forms),
all passing on first run. **One build-system bug caught and fixed
immediately**: a literal `<ea>` inside a `CMakeLists.txt` `COMMAND
... echo` string was interpreted by the shell as input redirection
("cannot open ea: No such file"); corrected to plain "ea" in that one
string only - every doc comment and spec elsewhere in the codebase
continues to use `<ea>` freely, since only shell-executed `COMMAND`
strings are affected; worth remembering for any future echo string
mentioning `<ea>`. No new ADR. Forty-fifth consecutive Release.

**R0285** — FROZEN (2026-08-22, commits `25c516c` feature +
`9cefd70` freeze). `MOVE <ea>,SR` across all twelve addressing modes -
the second of the three-Release plan R0283's own Gate 0 proposed,
kept directly adjacent to R0284 so the freshly-built source-`<ea>`
pattern was reused immediately. **Encoding derived by direct cross-
check against R0284's own already-frozen constants, independently
corroborated a second way**: base opcode `0x46C0` differs from `MOVE
<ea>,CCR`'s own `0x44C0` in exactly bit 9 (the real Motorola "to CCR"
vs "to SR" opmode selector bit) - confirmed both against R0284's own
constants directly AND against this codebase's own already-frozen
CLR/NOT doc comment (R0264), which independently names this exact
`0x46C0`-`0x46FF` territory as "real hardware's own MOVE-to-SR/
reserved territory" from an entirely separate Release written earlier
in this codebase's own history - two independent sources agreeing,
not one assumption checked twice. **Privileged**: each handler calls
`enforce_supervisor_or_raise_privilege_violation` (R0281) as its own
literal first statement, before the source `<ea>` is decoded or read
at all - twelve new call sites, still entirely within `am_cpu.c`.
**The one genuine semantic difference from MOVE <ea>,CCR (R0284)**:
the FULL 16-bit `sr` is the destination, not just the low byte - the
source word REPLACES `sr` directly with no masking, the same "full sr
is the operand" shape ANDI's/ORI's/EORI's own R0282 SR-immediate
forms already established, **including the identical self-demotion
consequence, re-verified rather than assumed to transfer** (a
dedicated test confirms `MOVE <ea>,SR` can genuinely demote the CPU
out of Supervisor mode, the same property R0282's own `ANDI #imm,SR`
already demonstrated for a different instruction). Every handler is a
direct copy-adaptation of its own same-suffixed `handle_move_ccr_*`
counterpart (R0284) - building on that intermediate adaptation rather
than re-deriving from MOVEA a second time. New test file
`tests/machine/test_cpu_move_sr.c`, 40 checks across 18 test
functions, all passing on first run - **R0284's own CMakeLists.txt
`<ea>`-in-echo-string shell-escaping lesson was applied proactively**
(plain "ea" used from the start), avoiding a repeat of that build
failure. No new ADR. Forty-sixth consecutive Release.

**R0286** — FROZEN (2026-08-22, commits `d010b4b` feature +
`6546f66` freeze). `MOVE SR,<ea>` across all eight destination forms
(Dn + seven data-alterable memory forms) - the third and FINAL step
of R0283's own three-Release plan. **With this Release, the entire
five-form `MOVE to/from SR/CCR/USP` family (R0283's own `MOVE An,USP`/
`MOVE USP,An`, R0284's own `MOVE <ea>,CCR`, R0285's own `MOVE
<ea>,SR`, this Release's own `MOVE SR,<ea>`) is 100% COMPLETE.**
**Encoding identified as the fourth slot of an already-partially-
confirmed four-instruction family**: R0264's own CLR/NOT doc comment
establishes the real Motorola opmode row this opcode lives in
(NEGX=0x40/CLR=0x42/NEG=0x44/NOT=0x46); R0284 already confirmed the
`0x44` `SS=11` slot, R0285 already confirmed the `0x46` slot, and by
the identical pattern NEGX's own `SS=11` slot (`0x40C0`-`0x40FF`) is
this instruction - a stronger three-independent-data-point cross-
check than either R0284's or R0285's own single-sibling check. **The
destination set is 8 forms, not 12** - a WRITE, not the read-only
twelve-form source set the sibling Releases used - correctly
identified as a role reversal rather than naively continuing the
prior pattern, matching CLR's own already-established destination
set exactly. **Unprivileged**, confirmed absent from R0281's own
complete eight-instruction privileged list. **No CCR effect at all**
- `cpu->sr` itself is never modified (this instruction only reads it).
**Resolved the one open question this family's own Gate 0 line had
explicitly flagged and declined to answer**: whether `MOVE SR,<ea>`
shares CLR's own documented discarded-read-before-write bus quirk. A
dedicated Gate 0 research pass concluded NO, reasoned from first
principles (CLR's own quirk arises from sharing read-modify-write
microcode with NEGX/NEG/NOT, all three of which functionally NEED the
read; `SS=11` is an encoding-space escape hatch to a completely
different, dedicated-data-transfer-pathway instruction, not a
continuation of that shared execution pathway) rather than either
guessed or defensively copied - implemented as a clean write, full
reasoning recorded explicitly in the doc comment per R0264's own
precedent of stating an architectural decision's reasoning openly.
Handlers use a `_dest_` naming infix
(`handle_move_sr_dest_{dn,ai,pi,pd,di,ix,aw,al}`) to avoid silently
colliding with R0285's own source-direction `handle_move_sr_*`
handlers. `tests/machine/test_cpu_move_sr.c` extended in place, 13
new tests, all passing on first run. **No batching decision needed** -
the last step of an already-committed three-Release plan, the same
"state explicitly when a family-closing Release has no remaining
sibling" practice R0273/R0278 already established. No new ADR.
Forty-seventh consecutive Release.

**R0287** — FROZEN (2026-08-22, commits `06b475f` feature +
`0616c6a` freeze). `CMPM.B/.W/.L (Ay)+,(Ax)+` (Compare Memory to
Memory) - structurally distinct from CMPA despite the similar name:
exactly ONE addressing shape, architecturally fixed (always both
operands postincrement-addressed, NOT predecrement - this file's own
prior candidate-list wording was corrected during this Release's own
Gate 0), so all three sizes fit in one small Release with no
addressing-mode fan-out. **Encoding confirmed via convergence across
THREE independent sources** - a fresh bit-level derivation, PLUS two
pre-existing regression canaries already living in this codebase's
own history (`test_cpu_eor.c`'s own `OPCODE_CMPM_{B,W,L}_SHAPE`
constants and `test_cpu_cmp.c`'s own discussion of the same opmode/
mode boundary, both written in earlier Releases specifically
anticipating this exact collision risk before CMPM itself existed) -
disambiguated from EOR (same top nibble, same opmode values 4/5/6) by
the `<ea>` mode field fixed at `001`, a value EOR's own destination
can never legally reach. Reuses `handle_cmp_{b,w,l}_dn_dn`'s own
exact N/Z/V/C formula verbatim, X unaffected. **The FIRST instruction
in this codebase to perform two independent fallible memory reads,
each with its own address-register side effect, in one instruction**:
Ay (source) read and postincremented first, Ax (destination) read and
postincremented second, each committing independently immediately
after its own successful read - the existing "commit only after
success" idiom, applied twice in sequence, handles the partial-
failure case (destination read fails after source already succeeded)
correctly BY CONSTRUCTION, reasoned through explicitly rather than
assumed, then confirmed by a dedicated test. **The same-register case
(`CMPM.W (A3)+,(A3)+`) identified as the one genuinely new
correctness risk this shape introduces** and tested directly with
hand-verified values: the destination read must genuinely observe the
source read's own already-incremented address, and the register ends
up advanced by TWICE the operand size. **A real cross-file regression
correction, planned during Gate 0 via proactive grep, not discovered
by a failing run**: 24 pre-existing `test_cpu_eor.c` sites that
asserted CMPM-shaped opcodes were rejected as unimplemented are now
corrected to assert CMPM's own real effect (confirmed via "no Dn
register touched," since CMPM never writes to any Dn register while
EOR always does) - the same R0018/R0263 "own regression opcode now
real" precedent. New test file `tests/machine/test_cpu_cmpm.c`, 15
tests, all passing on first run alongside all 24 corrected EOR
assertions. No new ADR. Forty-eighth consecutive Release.

**R0288** — FROZEN (2026-08-22, commits `aadcd80` feature +
`9c0cf3a` freeze). `JMP <ea>` and `JSR <ea>`, all seven control-
addressing forms each (AI, DI, IX, AW, AL, PCDI, PCIX) - both
"control address" instructions that compute an effective address and
do something with it, never reading/writing the addressed location's
own data, the same shape LEA/PEA (R0021) already established.
**Bundled following the BSR+RTS/ILLEGAL+RTE "complementary pair in
one Release" precedent**: JSR's own "push then jump" is the direct
complementary half of RTS's own already-implemented "pop then jump,"
even though RTS predates this Release. **Encoding derived by direct
cross-check against PEA's own already-frozen constants** (JSR base
`0x4E80`, JMP base `0x4EC0`, both plus the identical per-mode offset
ladder LEA's/PEA's own constants establish - JSR/JMP share PEA's own
shape, no destination-register field, not LEA's own). **JMP: pc is
set DIRECTLY, a replacement not an addition** - recognized as
combining two ALREADY-PROVEN shapes for the first time (the branch
handlers' own `handle_bra`/`handle_bsr`/`resolve_conditional_branch`
"assign pc directly" shape, applied here to LEA's own `<ea>`-
computation ladder instead of a PC-relative displacement), not as
requiring fresh design. **JSR: pushes the return address via the
ORDINARY current-mode A7 alias** (`am_cpu_get_a7`/`set_a7`, the same
mechanism BSR/PEA already use) **- deliberately NOT `am_cpu_raise_
exception`'s own explicit-ssp targeting**, a real correctness
distinction verified by directly reading that primitive's own doc
comment during Gate 0, not assumed from the surface similarity of
"both push a 4-byte value" (conflating the two would have silently
broken JSR in User mode). New test file `tests/machine/test_cpu_jmp_
jsr.c` mirrors `test_cpu_bsr_rts.c`'s own bundled-pair structure
including a JSR-then-RTS round-trip test. **Two authoring-time test-
data bugs caught and fixed on the first test run, zero production-
code rework needed**: an out-of-range `ssp` value (`0x500`, exceeding
Memory's own 1024-byte range) in six JSR tests, and the round-trip
test's own subroutine target address (`0x400`, exactly at Memory's
own 1024-byte boundary) being genuinely dereferenced by the round-
trip's own second instruction fetch - unlike every other JMP/JSR
target address in the file, which is only ever assigned to pc and
never subsequently fetched from - the same class of off-address-
planning mistake R0279's own first authoring pass already made and
corrected, recurring here as a reminder that any address used as a
genuine fetch/read/write target must be checked against Memory's own
bound, not just treated as "a plausible-looking hex value." No new
ADR. Forty-ninth consecutive Release.

**R0289** — FROZEN (2026-08-22, commits `5a02a76` feature +
`ce4f43e` freeze). `LINK An,#<displacement>` and `UNLK An` - the
natural next step of R0288's own Program Control family, occupying
the genuinely untouched `0x4E50`-`0x4E5F` gap between TRAP's own
`0x4E40`-`0x4E4F` and MOVE USP's own `0x4E60`-`0x4E6F`. Unprivileged
- unlike MOVE USP, LINK/UNLK only ever touch "the current stack" via
the ordinary `am_cpu_get_a7`/`set_a7` alias, never `usp`/`ssp` by
name. **Two genuine implementation bugs caught and fixed via direct
hand-tracing and a standalone debug harness BEFORE the test file was
even written** - the same discipline this session has now applied
multiple times (R0281's own privilege-check-first ordering, R0287's
own dual-postincrement partial-failure reasoning), here catching two
real bugs rather than merely confirming correct reasoning: (1) LINK's
own initial draft never committed the push's own stack-pointer
decrement into the REAL A7 for the non-A7 case (only writing the
post-push value into An itself), which would have left the
displacement-reservation step reading a stale pre-push A7 value -
caught by hand-tracing `LINK A3,#-8`; (2) UNLK's own initial draft
set A7 directly to `an_value + 4` and then separately wrote An's own
restored value, which for `UNLK A7` specifically (An and A7 being the
SAME storage) silently overwrote the `+4` and left A7 at the popped
value instead of popped-value-plus-4 - caught via a standalone debug
harness observing the actual output disagree with the hand-derived
expected value. **Both bugs share the same root cause**: any step
that independently computes "the new An value" and "the new A7
value" as separate quantities gets the `An == A7` self-referential
case wrong unless later steps correctly observe earlier steps' own
mutations when they target the same storage - this is why this
Release's own Gate 0 treated `An == A7` as the central correctness
question, not a peripheral edge case. **A real hardware property,
verified before being written into any test rather than assumed**:
`LINK A7,#<displacement>` then `UNLK A7` does NOT round-trip to the
original stack pointer, even with displacement 0 (confirmed via the
same debug harness: `usp=0x300` -> after `LINK A7,#0` -> `0x2FC` ->
after `UNLK A7` -> `0x304`, not `0x300`) - genuine, correct MC68000
behavior (UNLK's own final `+4` step compounds on top of whatever the
pop just restored, since An and SP are the same physical register),
not an emulation bug; the test file documents this explicitly instead
of asserting a false round trip for the A7 case, while still testing
a clean round trip for a non-A7 register. New test file
`tests/machine/test_cpu_link_unlk.c`, 26 checks across 10 test
functions, all passing on the first run of the FINISHED file (the two
bugs above were both caught and fixed earlier, during implementation
itself). No new ADR. Fiftieth consecutive Release.

**R0290** — FROZEN (2026-08-22, commits `50f5178` feature +
`2a31f51` freeze). `NEG.B/.W/.L`, Dn AND all seven data-alterable
`<ea>` memory forms - the next standing candidate after R0289's
LINK/UNLK closed the Program Control family, occupying the genuinely
untouched `0100 010 0` row of the same single-operand top-nibble
family CLR (`0100 001 0`) and NOT (`0100 011 0`) already fully
occupy - NEGX (`0100 000 0`) remains the only sibling in this
four-slot family still unimplemented, deliberately deferred to its own
future Release (see below). Batched as ALL 24 forms (Dn + seven
memory forms, three sizes) in ONE Release, following R0264's own
precedent of bundling CLR's/NOT's entire memory-form wave at once
rather than one addressing mode per Release, per the CPU Release
Optimization Protocol's own "batch aggressively when a pattern is
proven" clause. **Needed no background Gate 0 research agent at
all** - a first for a mnemonic-introducing Release this session -
because both halves of the work were pure direct cross-checks against
already-frozen code: the encoding (base `0x4400`, `+0x40` per size,
`+0x10` per addressing mode) against CLR's (`0x4200`)/NOT's (`0x4600`)
own already-frozen constants, and the CCR formula against SUB's own
already-proven borrow/overflow formula (`is_borrow = operand != 0`,
`is_overflow = (operand & result & sign_bit) != 0`, `X` set identically
to `C`) with the minuend simply fixed at 0 - the same "subtraction
from a fixed zero minuend" relationship CMPM's own R0287 already
established as a reuse pattern (there: CMP's formula; here: SUB's).
**No adjacency hazard, confirmed by direct inspection of a specific
already-implemented neighbor rather than fresh derivation**: this
exact opcode row's own size=`11` slot (`0x44C0`-`0x44FF`) already
belongs to `MOVE <ea>,CCR` (R0284), confirmed by reading that block's
own doc comment directly - a regression test now encodes this
cross-check permanently. Memory forms reuse R0264's own CLR/NOT
clean-write template verbatim: genuine read, compute, genuine write,
fallible at either step, cpu left completely untouched on failure.
New test file `tests/machine/test_cpu_neg.c`, 60 checks across 24 test
functions, covering every (is_borrow, is_overflow) combination NEG can
ever produce (zero operand as the one true no-op; a small nonzero
operand for borrow-without-overflow; each width's own most-negative
value for borrow-with-overflow; an ordinary mid-range value), all
passing on the first run. No new ADR. Fifty-first consecutive Release.

**R0291** — FROZEN (2026-08-22, commits `5f6e4a5` feature + `0853980`
freeze). `NEGX.B/.W/.L`, Dn AND all seven data-alterable `<ea>` memory
forms - the fourth and final sibling in the `0100 0dd0` single-operand
family, deliberately deferred from R0290's own NEG batching Release
because it introduces a genuinely new mechanism: NEGX is the FIRST
"extend" instruction in this codebase, consuming the incoming X flag
as a real computational input (`result = 0 - operand - X`), not merely
mirroring C on output - the same family ADDX/SUBX/ABCD/SBCD/NBCD all
belong to. Encoding derived by the same direct cross-check discipline
(base `0x4000`, confirmed genuinely unclaimed by a proactive grep
across `0x4000`-`0x40BF` before any code was written; the row's own
size=`11` slot, `0x40C0`-`0x40FF`, already belongs to `MOVE SR,<ea>`,
R0286, the identical non-collision shape NEG's own row already
demonstrated). **Introduces this codebase's first STICKY flag**: "Z:
Cleared if the result is nonzero; unchanged otherwise" (Motorola
manual, verbatim) - the first flag ever conditionally left alone
rather than unconditionally overwritten from the current result. A new
file-local helper, `set_negx_nz_flags`, was introduced rather than
reusing `set_nz_flags`, the same "family has a genuinely different CCR
definition, so a dedicated helper is warranted" precedent BTST's own
R0243 Z redefinition already established. A dedicated two-instruction
chain test proves the rule is not decorative: a low word's own nonzero
result clears Z and sets X (the carry); a subsequent zero-operand high
word, chained via that same X, still produces a NONzero final result
(absorbing the incoming borrow) - and even in the case where a chained
word's own RESULT would be zero, sticky-Z guarantees an earlier word's
own nonzero finding is never erased. **A non-obvious real-hardware
property, proven algebraically before being encoded as a test**:
overflow can NEVER occur when X=1 on entry, for ANY width - negating a
negative-signed operand with the extra `-1` from an incoming X always
lands the result back in non-negative range, a structural
impossibility, not an implementation gap; confirmed by direct test
against the width's own most-negative operand at both X=0 (overflows,
matching NEG's own known boundary) and X=1 (never overflows). New test
file `tests/machine/test_cpu_negx.c`, 65 checks across 25 test
functions, all passing on the first run. **The entire `0100 0dd0`
single-operand family (CLR/NEG/NOT/NEGX) is now 100% COMPLETE.** No
new ADR. Fifty-second consecutive Release.

**R0292** — FROZEN (2026-08-22, commits `45be74d` feature + `b845762`
freeze). `ADDX.B/.W/.L` and `SUBX.B/.W/.L`, each across `Dy,Dx` and
`-(Ay),-(Ax)` - bundled together in ONE Release, following the AND/OR
and CLR/NOT precedent for two mnemonics sharing an IDENTICAL
mechanism, unlike NEG/NEGX's own deliberate split (NEGX introduced a
genuinely new mechanism; ADDX/SUBX both reuse R0291's own extend-
arithmetic shape verbatim and differ only in add vs. subtract, the
same relationship ADD/SUB already have). **The one genuinely load-
bearing derivation this Release made**: the R/M bit's own position
(bit 3, not the more "natural"-seeming bit 5) - a bit-5 guess would
have collided with the REAL, already-implemented `ADD.B Dn,-(An)`
memory-destination opcode (`0xD120`); bit 3 correctly places ADDX's
own predecrement form at the `<ea>` mode value (An-direct) always
excluded from ADD's own memory-alterable destination set, confirmed
via a proactive header-wide grep before any code was written and
permanently encoded as a regression test. CCR formula: ADD's/SUB's
own already-proven carry/borrow/overflow formula extended with the X
term (the same technique R0291's own NEGX applied to NEG's formula);
`Z` reuses R0291's own `set_negx_nz_flags` helper verbatim (a rename
to a family-generic name is a trivial future follow-up, deliberately
not done this Release). The `-(Ay),-(Ax)` forms commit BOTH address
registers only after every fallible step (both reads AND the write)
succeeds - full atomicity, deliberately chosen over CMPM's own (R0287)
partial-commit-per-successful-read precedent, since ADDX/SUBX perform
a genuine memory write CMPM never does; two dedicated tests confirm a
destination-read failure leaves even an already-successfully-read
source register uncommitted. New test file
`tests/machine/test_cpu_addx_subx.c`, 62 checks across 26 test
functions, following `test_cpu_bsr_rts.c`'s own bundled-pair
structure, all passing on the first run. One unrelated build-system
issue was caught and fixed during this Release's own first `verify`
attempt: a literal `-(Ay),-(Ax)` in a `CMakeLists.txt` `COMMAND ...
echo` string broke the shell - the same class of bug R0284's own
`<ea>` lesson already flagged, reworded to avoid parentheses entirely.
No new ADR. Fifty-third consecutive Release.

**R0293** — FROZEN (2026-08-22, commits `d775465` feature + `027d840`
freeze). `ABCD` and `SBCD`, each across `Dy,Dx` and `-(Ay),-(Ax)` -
the remaining "extend" family members after R0292's own ADDX/SUBX,
bundled together (SBCD introduces no mechanism beyond ABCD's own,
mirroring ADDX/SUBX's own pairing) but deliberately NOT bundled with
ADDX/SUBX itself, since packed BCD decimal correction is a genuinely
different mechanism from binary extend arithmetic - the same "split
when a genuinely new mechanism is introduced" reasoning R0290/R0291's
own NEG/NEGX split established. Encoding occupies AND's (`1100`) and
OR's (`1000`) own top-nibble rows, mirroring exactly how ADDX/SUBX
occupy ADD's/SUB's own rows - the identical bit-3 R/M position R0292's
own Gate 0 derived, confirmed collision-free here the same way:
`ABCD`'s own predecrement form (`0xC108`) does not collide with the
REAL, already-implemented `AND.B Dn,-(An)` (`0xC120`). **A hand-
verified two-nibble decimal-correction algorithm**, traced by hand
against four known decimal examples before being trusted (15+27=42,
99+1=100 wraps to 00 with carry, 42-27=15, 10-11=-1 wraps to 99 with
borrow) - see `specs/abcd_sbcd_semantics.md` for the full traces.
**This codebase's first encounter with architecturally UNDEFINED CCR
fields**: the Motorola manual defines `X`/`Z`/`C` exactly (Z sticky,
reusing R0291's own `set_negx_nz_flags` verbatim) but declares BOTH
`N` and `V` "Undefined." Rather than attempt to bit-precisely
replicate an unspecified real-silicon quirk with no primary-source-
confirmed formula - itself exactly the kind of undocumented-reason
"magic" Manifest Sec 7.2 flags - this Release makes an explicit,
DOCUMENTED, deterministic choice: `N` computed from the result's own
sign bit (consistent with every other flag-setting instruction in
this codebase); `V` unconditionally CLEARED (the honest "we do not
claim to know the real undefined value" choice). This is this
Release's own single most significant judgment call, stated openly
rather than silently encoded. The `-(Ay),-(Ax)` forms reuse R0292's
own full-atomicity register-commit discipline verbatim. New test file
`tests/machine/test_cpu_abcd_sbcd.c`, 44 checks across 19 test
functions, following `test_cpu_addx_subx.c`'s own bundled-pair
structure, all passing on the first run. `NBCD` (the single-operand
sibling) is deliberately deferred: its own opcode (`0x4800`) is
ALREADY a canary-opcode replacement in two pre-existing test files
(`test_cpu_instruction_cycle.c`, `test_cpu_exception.c`, flagged since
R0280), requiring the "own regression opcode now real" correction this
codebase has applied before (R0018, R0280, R0287) - a distinct,
separable concern from ABCD/SBCD's own clean encoding space. No new
ADR. Fifty-fourth consecutive Release.

**R0294** — FROZEN (2026-08-22, commits `e1269dd` feature + `f07aaab`
freeze). `NBCD`, Dn AND all seven data-alterable `<ea>` memory forms -
the deferred single-operand sibling of R0293's own ABCD/SBCD, and the
LAST member of the entire "extend" family (ADDX/SUBX, ABCD/SBCD,
NEGX, NBCD) to be implemented. Occupies opmode `00` in the same
`0100 1000 oo mmmrrr` row SWAP (`01`) and EXT.W/EXT.L (`10`/`11`)
already share - confirmed genuinely unclaimed by direct inspection of
`AM_CPU_OPCODE_EXT_W_MASK`'s own doc comment, extended across the
full seven-form data-alterable memory ladder CLR/NEG/NOT/NEGX already
established. Semantics: `result = 0 -BCD operand -BCD X`, R0293's own
SBCD algorithm applied with the minuend fixed at 0 - the identical
relationship NEGX has to SUBX, now completing the pattern for the BCD
side of the extend family; CCR resolution identical to ABCD/SBCD
(Z sticky, N from result sign, V unconditionally cleared). **This
Release performed the THIRD "own regression opcode now real"
correction this codebase has needed** (R0018, R0280, now R0294):
NBCD's own opcode (`0x4800`) had served as the canary value for
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` coverage in `test_cpu_instruction_
cycle.c` and `test_cpu_exception.c` since R0280 - both corrected to
use `TAS.B Dn` (`0x4AC0`) instead, confirmed still genuinely
unimplemented by direct inspection of TST's own doc comment (which
already documented TAS's own untouched `0x4AC0`-`0x4AFF` range) and a
proactive grep. Unlike the first two canary corrections, this one was
NOT a surprise: `CPU_MILESTONE_STATE.md` flagged it explicitly since
R0280, four Releases in advance - the concrete payoff of this
codebase's own standing "exhaustive grep before the first `verify`
attempt" discipline (R0263) applied as planned Gate 0 work rather
than reactive cleanup. New test file `tests/machine/test_cpu_nbcd.c`,
40 checks across 16 test functions, all passing on the first run; the
two corrected files also re-verified passing with the new canary
value. **The entire "extend" family (ADDX/SUBX/ABCD/SBCD/NEGX/NBCD)
is now 100% COMPLETE** - the first complete instruction family this
milestone has closed out across more than two Releases (R0291-R0294,
four Releases). No new ADR. Fifty-fifth consecutive Release.

**R0295** — FROZEN (2026-08-22, commits `75fb9e1` feature + `1023cad`
freeze). `TAS`, Dn AND all seven data-alterable `<ea>` memory forms -
Test And Set, reusing TST's own top byte (`0x4A`) and mode ladder,
repurposing the otherwise-illegal size-field value `11`. Semantics:
`N`/`Z` set from the operand's own CURRENT (pre-modification) value -
the plain non-sticky `set_nz_flags`, matching TST's own convention,
NOT the extend family's sticky-Z rule (TAS has no relationship to
NEGX's own family) - then bit 7 is unconditionally set and written
back; `V`/`C` unconditionally cleared, `X` left completely unaffected
(the same shape CLR/NOT already established). A dedicated test
(`test_tas_flags_reflect_original_value_not_result`) exists
specifically to catch the easy mistake of computing flags from the
POST-modification value instead, which would silently force `N=1` for
every operand. **Known, explicitly disclosed simplification**: real
hardware performs TAS's own read-modify-write as an indivisible
locked bus cycle (a multiprocessor test-and-set safety guarantee);
this codebase performs it as two ordinary separately-fallible steps,
functionally identical for single-CPU emulation, outside this
milestone's own scope to model bus arbitration at all. **This Release
performed the FOURTH "own regression opcode now real" correction**
(R0018, R0280, R0294, now R0295): TAS's own opcode (`0x4AC0`) moved to
`RTR` (`0x4E77`) in `test_cpu_instruction_cycle.c`/`test_cpu_
exception.c` - deliberately chosen as a MORE STABLE canary than every
prior choice, since RTR has no size/register/addressing-mode fields
at all and so can never be "partially" implemented one form at a
time, breaking the cycle of ever-more-frequent canary corrections
future Releases would otherwise keep triggering. New test file
`tests/machine/test_cpu_tas.c`, 42 checks across 17 test functions,
all passing on the first run; both corrected files re-verified
passing with the new canary value. No new ADR. Fifty-sixth
consecutive Release.

**R0296** — FROZEN (2026-08-22, commits `f8c4d17` feature + `e88c9a7`
freeze). `RTR` (Return and Restore Condition Codes) - a fixed single-
word opcode (`0x4E77`) in the same `0x4E70`-`0x4E77` reserved sub-
range this codebase's own doc comments have tracked since early
Releases. Pops a word (only its own low byte, the CCR, is meaningful)
then a longword (the return `pc`) - the SAME 6-byte frame shape RTE's
own `0x4E73` already uses, but **RTR is UNPRIVILEGED, unlike RTE**: it
uses the current-mode `am_cpu_get_a7`/`set_a7` alias RTS already uses,
NOT `ssp` directly, and merges only the LOW byte of the popped word
into `sr`, leaving the system byte (Trace/Supervisor/IPL) completely
untouched. **This deliberately deviates from what a naive "RTE without
the privilege check" reading would produce** - a dedicated test
poisons `ssp` with garbage and confirms RTR succeeds anyway using only
`usp`, the THIRD genuinely different register-access pattern this
codebase has now catalogued for "pop a return frame" operations (RTE's
own direct `ssp`; RTS's/RTR's own current-mode alias; MOVE USP's own
direct `usp` access). **This Release performed the FIFTH "own
regression opcode now real" correction** (R0018, R0280, R0294, R0295,
now R0296): RTR's own opcode moved to `TRAPV` (`0x4E76`) in
`test_cpu_instruction_cycle.c`/`test_cpu_exception.c` - the sole
remaining fixed-value opcode in the same reserved sub-range, sharing
RTR's own stability; once TRAPV is also implemented, a future canary
will need to be chosen from OUTSIDE this range entirely. New test file
`tests/machine/test_cpu_rtr.c`, 15 checks across 7 test functions, all
passing on the first run; both corrected files re-verified passing
with the new canary value. No new ADR. Fifty-seventh consecutive
Release.

**R0297** — FROZEN (2026-08-22, commits `4138a55` feature + `e6922cd`
freeze). `TRAPV` - a fixed single-word opcode (`0x4E76`) that tests
the `V` flag: a genuine no-op (confirmed by a dedicated test showing
the stack pointer is completely untouched) when `V` is clear;
otherwise reuses `am_cpu_raise_exception` (vector 7) exactly like
TRAP's own already-established pattern (R0280), pushing the address
of the NEXT instruction. **This Release's own genuine correctness
work was verifying BOTH branches with equal rigor** - the V-set path's
own test reads back the ACTUAL pushed frame bytes from memory, not
just the final `pc`/`sr`, the same "verify actual memory contents"
discipline this codebase has applied since its earliest Releases.
**This Release performed the SIXTH "own regression opcode now real"
correction** (R0018, R0280, R0294, R0295, R0296, now R0297): TRAPV's
own opcode moved to `STOP` (`0x4E72`) in `test_cpu_instruction_
cycle.c`/`test_cpu_exception.c`. **This correction also fixed an
inaccuracy in R0296's own doc comment**, which had incorrectly claimed
TRAPV was "the last fixed-value opcode" in the `0x4E70`-`0x4E77`
reserved sub-range - `RESET` and `STOP` both remain genuinely
unimplemented (privileged, deliberately deferred) and were still
available; the inaccurate claim was corrected directly in `am_cpu.h`
rather than propagated. New test file `tests/machine/test_cpu_trapv.c`,
13 checks across 4 test functions, all passing on the first run; both
corrected files re-verified passing with the new canary value. No new
ADR. Fifty-eighth consecutive Release.

**R0298** — FROZEN (2026-08-22, commits `8d51ede` feature + `b444aef`
freeze). `CHK.W Dy,Dx` - scoped conservatively to the register-direct
source form only, per the CPU Release Optimization Protocol's own
"scope conservatively when a genuinely new mechanism is introduced"
clause: CHK's own MECHANISM (a conditional trap comparing a register
against zero and an upper bound) had never been built in this
codebase before, so this Release proves it out on the simplest source
first, the same "register-direct source first" precedent nearly every
multi-form family here has followed (ADD/SUB/AND/OR/CMP all started
as `Dn,Dn`) - the remaining eleven source addressing forms are an
explicit, disclosed scope gap for a future batch Release. Occupies
opmode `110` in the same `0100 xxx ooo mmmrrr` row LEA's own opmode
`111` already occupies (R0241). Traps (vector 6, reusing `am_cpu_
raise_exception` and TRAP's/TRAPV's own "push the NEXT instruction"
convention) if `value<0` (`N` set) or `value>bound` (`N` cleared);
otherwise a genuine no-op beyond advancing `pc`. **CHK's own CCR
resolution deliberately takes the OTHER defensible answer to R0293's
own "Undefined" question**: unlike ABCD/SBCD/NBCD (which compute a
deterministic value on every execution, since their own CCR update
has no branch that skips it), CHK's own control flow has a genuine
"sometimes nothing happens" branch (the in-bounds case, the
overwhelmingly common one in real software) - so `N`/`Z`/`V`/`C` are
left COMPLETELY UNTOUCHED whenever the manual gives them no defined
value for the actual outcome, extending `X`'s own already-established
"Not affected" rule to the other three fields too; `N` is written
ONLY when a trap actually fires. Full atomicity preserved on the trap
path (`N` computed locally, committed only immediately before the
raise-exception call, both `pc` and `sr` restored on failure). New
test file `tests/machine/test_cpu_chk.c`, 26 checks across 10 test
functions, passing after one self-caught test-design correction (the
vector-read-failure test initially assumed an "uninitialized"
in-range vector entry would fail to read - this codebase's own Memory
model only fails on genuinely out-of-range addresses - corrected to
the "ssp too small for the push" technique `test_cpu_trap.c`'s own
via-dispatch failure test already established). No new ADR.
Fifty-ninth consecutive Release.

**R0299** — FROZEN (2026-08-22, commit `23c9812` feature + `0382d0a`
freeze). `CHK.W <ea>,Dx` - the remaining ten valid source addressing
forms, closing out CHK's own scope now that R0298 already proved the
conditional-trap-on-bounds mechanism. Same `+0x10`-per-mode ladder
CMPA's own R0263 constants already established, applied to CHK's own
`0x4180` base; An-direct remains permanently excluded (not a deferral
- a bounds value must be an actual data value). **The bounds-check-
and-trap core was factored into a shared helper**, `chk_check_bounds`
- `handle_chk_w` itself was refactored to call it, and R0298's own
already-frozen 26-check test suite was re-run UNCHANGED immediately
after the refactor, BEFORE writing a single new test, confirming the
extraction did not alter `Dy,Dx`'s own observable behavior - the same
"prove the refactor first, build on top of it second" discipline this
codebase applies whenever release-specific logic gets promoted to
shared status. `test_cpu_chk.c` extended (not forked) with 35 new
checks (61 total): full depth via `(An)` alone (in-bounds, both trap
directions, fallible read), one basic correctness test per remaining
form confirming its own addressing math only - the same "full depth
once, economy for the rest" pattern this codebase's own large memory-
form batches already established, since every form delegates to the
identical shared decision logic and only the address computation
itself carries new risk. `CHK` is now 100% COMPLETE across every
valid source form. No new ADR. Sixtieth consecutive Release.

**R0300** — FROZEN (2026-08-22, commits `c433961` feature + `1190802`
freeze) - the three-hundredth Release overall in this project's own
numbering. `EXG Dx,Dy` / `EXG Ax,Ay` / `EXG Dx,Ay` - a genuine
register swap, shares ABCD's own top nibble (`1100`) but occupies a
genuinely different, wider FIVE-bit opmode field distinguishing the
three forms (`0xC140`/`0xC148`/`0xC188`). **No adjacency hazard
against AND's own opmode-based reverse forms, verified using the
identical bit-field reasoning applied for the THIRD time** (after
R0292's ADDX/ADD and R0293's ABCD/AND): EXG's own fixed mode-field
bits always correspond to Dn-direct or An-direct in AND's own `<ea>`
terms, both permanently excluded from AND's own memory-alterable
destination set - re-verified against the actual opcode values
involved each time, never assumed to transfer automatically from the
prior instance. `Dx,Ay` is the ONLY MC68000 instruction that ever
writes a 32-bit data-register-shaped value directly into an address
register, or vice versa, with no addressing-mode computation at all -
both `Ax,Ay` and `Dx,Ay` correctly reuse `read_address_register`/
`write_address_register` for A7's own current-mode aliasing, confirmed
via dedicated tests in both User and Supervisor mode. EXG affects NO
CCR bits whatsoever - not even an unconditional clear, stronger than
every prior "unaffected" instance in this codebase. **The second
instruction in this project's own history (after LEA's own AI form)
where a successful decode is GUARANTEED never to fail** - no Memory
access exists anywhere in EXG's own execution. New test file
`tests/machine/test_cpu_exg.c`, 24 checks across 10 test functions,
all passing on the first run. No new ADR. Sixty-first consecutive
Release.

**R0301** — FROZEN (2026-08-22, commits `6a87254` feature + `0ec0c5e`
freeze). `RESET` and `STOP` - the LAST two members of the
`0x4E70`-`0x4E77` reserved single-word-opcode sub-range; with both
frozen, that entire eight-value range is now 100% COMPLETE. Both
privileged, reusing `enforce_supervisor_or_raise_privilege_violation`
(R0281) as their own literal first statement. **RESET's own real
effect is fully out of scope, disclosed explicitly rather than
silently approximated**: real hardware pulses the external RESET line
for connected peripherals, but this codebase models no external bus
or peripheral state at all, so RESET's own handler is a genuine
no-op beyond the privilege check and `pc` advancement - the FULL
correct behavior for the in-scope portion, not a shortcut. **STOP's
own real effect is PARTIALLY out of scope**: the `sr`-load half is
real, fully implemented, and tested; the "halt fetching until
interrupt" half is inherently unobservable in this codebase's own
single-call execution model (no continuously-running instruction loop
exists yet, ADR-0006). **This Release performed the SEVENTH "own
regression opcode now real" correction** (R0018, R0280, R0294, R0295,
R0296, R0297, now R0301): with the entire `0x4E70`-`0x4E77` range now
closed, no genuinely flat, zero-operand-field opcode remains anywhere
in this project's own target instruction set - the canary moved to
`DIVU.W Dy,Dx` (`0x80C0`), independently corroborated by
`test_cpu_or.c`'s own already-existing `OPCODE_OR_OPMODE_011_SHAPE`
regression constant. New test file `tests/machine/test_cpu_reset_
stop.c`, 20 checks across 7 test functions, passing after one self-
caught bug (an early test placed RESET's own opcode at address
`0x20`, numerically identical to vector 8's own table entry address
`8*4=32=0x20`, silently overwriting the opcode - the same class of
address-planning mistake this codebase has hit before, caught on the
first test run and corrected). No new ADR. Sixty-second consecutive
Release.

**R0302** — FROZEN (2026-08-22, commits `6904697` feature + `1867f33`
freeze). `MULU.W Dy,Dx` and `MULS.W Dy,Dx`, scoped to the register-
direct source form only. **The first instruction family in this
codebase's own history whose result WIDENS beyond either operand's
own width** (16-bit x 16-bit -> 32-bit). Encoding derived from AND's
own already-documented opmode territory: the `1100` top nibble is
AND's own; opmode `011` (MULU) / `111` (MULS) were already named -
but deliberately left unclaimed - in AND's own R0016 doc comment and
independently corroborated by `test_cpu_and.c`'s own pre-existing
`OPCODE_AND_OPMODE_011_SHAPE` regression constant. V and C are
unconditionally cleared - a 16x16 product can never overflow 32 bits,
verified at each mnemonic's own widest-magnitude operand pair
(`0xFFFF * 0xFFFF` for MULU, `0x8000 * 0x8000` for MULS) - so unlike
ADD/SUB/CMP there is no boundary case to compute. X is not affected.
**DIVU/DIVS deliberately excluded** - division introduces its own new
divide-by-zero/quotient-overflow trap mechanism (vector 5) that
multiplication has no equivalent of, matching the NEG/NEGX and
ADDX/ABCD split precedent; DIVU.W Dy,Dx's own canary opcode
(`0x80C0`, active since R0301) is untouched. **This Release performed
the NINTH "own regression opcode now real" correction** (R0018,
R0280, R0294, R0295, R0296, R0297, R0301, now R0302): implementing
MULU.W at `0xC0C0` made all 49 sites in `test_cpu_and.c` using
`OPCODE_AND_OPMODE_011_SHAPE` describe a real, now-implemented
instruction (every site shares an identical fresh-`am_cpu_init`
setup, so `D0 == 0` at execution time, meaning `MULU.W D0,D0` is a
genuine value no-op but `Z` newly becomes set) - corrected via a
Python regex script matching the exact two-CHECK assertion block
uniformly across all 49 sites. New test file `tests/machine/
test_cpu_mulu_muls.c`, 34 checks across 17 test functions, all
passing on the first run. **Scoped deliberately to `Dy,Dx` only** -
the remaining eleven `<ea>` source forms are a disclosed future scope
gap, matching CHK's own Dn,Dn-then-memory-forms precedent (R0298 ->
R0299). No new ADR. Sixty-third consecutive Release.

**R0303** — FROZEN (2026-08-22, commits `d8e5779` feature + `d1795a0`
freeze). `MULU.W`/`MULS.W`'s own remaining ten `<ea>` source
addressing forms (AI, PI, PD, DI, IX, AW, AL, PCDI, PCIX, IMM),
closing the gap R0302 disclosed explicitly. **`MULU`/`MULS` are now
100% COMPLETE across every valid source addressing form** - the same
eleven-form completeness CHK already holds. Encoding derived by
direct substitution into R0302's own already-frozen `Dy,Dx` base
MATCH (mode-based offset for AI/PI/PD/DI/IX, mode-111-base-plus-
register-subfield for AW/AL/PCDI/PCIX/IMM), verified against known
real-hardware values (`MULU.W (A0),D0 = 0xC0D0`, `MULU.W #imm,D0 =
0xC0FC`, `MULS.W #imm,D0 = 0xC1FC`) before implementation. No new
collision-hazard analysis required - opmode `011`/`111` has been
MULU's/MULS's own exclusive territory within AND's own top nibble
since R0016, re-confirmed against EXG's own three real rows. **The
mechanism itself was factored into two new file-local shared
helpers**, `mulu_w_finish`/`muls_w_finish`, the same "one mechanism,
many source forms" pattern `chk_check_bounds` (R0299) established -
the refactor of `handle_mulu_w`/`handle_muls_w` to use these helpers
was verified behavior-preserving by re-running R0302's own frozen
34-check suite UNCHANGED before any new coverage was added.
`test_cpu_mulu_muls.c` extended in place (not forked) with 67 new
checks across 21 new test functions (101 checks total), all passing
on the first run - no canary-opcode correction was triggered (a
proactive grep confirmed all twenty new opcode values were collision-
free against the entire test tree before the first build attempt).
No new ADR. Sixty-fourth consecutive Release.

## *** PROCESS NOTE (2026-08-22): Concurrent Release Execution
protocol added ***

Francesco added `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`,
extending the CPU Architecture Release Optimization Protocol with
rules for planning and implementing MULTIPLE releases concurrently
(separate worktrees/subagents) while keeping integration and freeze
STRICTLY SERIAL in ID order - governance, validation, ADR, and
Definition-of-Done requirements are explicitly unchanged per release.
Key constraints: single-milestone boundary (CPU Architecture only), a
verified (not eyeballed) pairwise-disjoint touched-region check at
Gate 0 before any batch opens, a fail-stop integration queue (a
full-suite failure after a merge halts the entire queue until fixed
or reverted per Roadmap Sec. 10 Rollback), permanent identifier
retirement for any abandoned batch member, and a typical batch size
of 2-4 releases. Scoped only to the CPU Architecture milestone and
expires with it. Applies starting with the NEXT batch opened after
R0303's own freeze above - R0290 through R0303 were all executed
sequentially, one release at a time, under the prior protocol
version. R0304 below is the first Release opened after this addition.

**R0304** — FROZEN (2026-08-22, commits `c5ac0a5` feature + `59e7067`
freeze). `DIVU.W Dy,Dx`/`DIVS.W Dy,Dx`, scoped to the register-direct
source form only. **The FIRST instruction family in this codebase's
own history with TWO independent failure paths for the same
operation**: divide-by-zero TRAPS (vector 5, Zero Divide, reuses
`am_cpu_raise_exception` verbatim), while quotient overflow ABORTS
WITHOUT TRAPPING (`Dx` left completely unchanged, only `V` set - no
trap at all). Encoding derived via the identical opmode-bit-8
substitution MULU's/MULS's own R0302 already proved, applied to OR's
own top nibble (`0x80C0`/`0x81C0`, the mirror-image of MULU's/MULS's
own `0xC0C0`/`0xC1C0` in AND's top nibble). On overflow, `N`/`Z` are
left completely UNTOUCHED - deliberately matching CHK's own R0298
"no data value exists to reflect" resolution, NOT ABCD's own R0293
"compute something deterministic" resolution, since `Dx` genuinely
does not change on this path. `N`/`Z` on success reflect the 16-bit
QUOTIENT's own bit 15/zero, not the packed 32-bit register's own bit
31 (the remainder occupies the upper word) - verified with a
dedicated test where the two would disagree. DIVS's own most-
negative-dividend-by-`-1` case is detected via a bit-pattern
comparison BEFORE any signed division, avoiding the C-level undefined
behavior `INT32_MIN / -1` would otherwise invoke. **This Release
performed the EIGHTH "own regression opcode now real" correction**
(R0018, R0280, R0294, R0295, R0296, R0297, R0301, now R0304):
implementing DIVU.W at `0x80C0` made `TEST_OPCODE_UNIMPLEMENTED`
(`test_cpu_instruction_cycle.c`/`test_cpu_exception.c`) AND
`OPCODE_OR_OPMODE_011_SHAPE` (`test_cpu_or.c`, 51 dedicated
misdecode-regression functions) both describe a real instruction. The
new canary is `DIVU.W (A0),D0` (`0x80D0`), derived mechanically via
the same `MASK/(mode << 3)` formula CHK's own R0299 and MULU's/
MULS's own R0303 already proved - **a first, incorrect attempt to
recall `MOVEM`'s own base opcode from memory (`0x4880`) was caught
via direct cross-check against the current `k_opcode_table` BEFORE
landing in any file** (it was already `EXT.W`'s own real opcode,
R0007) and discarded in favor of the mechanically-derivable value,
recorded explicitly as the concrete lesson: never write a specific
real-hardware opcode claim into a permanent doc comment without
verifying it first. New test file `tests/machine/test_cpu_divu_divs.c`,
61 checks across 23 test functions, all passing on the first run. No
new ADR. Sixty-fifth consecutive Release, and the first opened after
the Concurrent Release Execution protocol extension above -
evaluated at Gate 0 and found not viable for a batch this time, since
every remaining candidate (DIVU/DIVS, MOVEM, MOVEP, Address Error)
introduces genuinely new architecture and the protocol's own rule 3
requires those stay singleton releases.

**R0305** — FROZEN (2026-08-22, commits `a0c2511` feature + `8870e4d`
freeze). `DIVU.W`/`DIVS.W`'s own remaining ten `<ea>` source
addressing forms (AI, PI, PD, DI, IX, AW, AL, PCDI, PCIX, IMM),
closing the gap R0304 disclosed explicitly - the THIRD application of
the "prove the mechanism on Dn,Dn first, then extend to every source
form" precedent (after CHK's own R0298 -> R0299 and MULU's/MULS's own
R0302 -> R0303). **`DIVU`/`DIVS` are now 100% COMPLETE across every
valid source addressing form** - the same eleven-form completeness
CHK and MULU/MULS already hold. **With this Release, `MULU`/`MULS`/
`DIVU`/`DIVS` are ALL 100% addressing-mode-complete - the entire
arithmetic mnemonic set (ADD/SUB/CMP/MULU/MULS/DIVU/DIVS) has no
remaining scope gap of this kind.** Encoding derived by the identical
`MASK/(mode << 3)` formula MULU's/MULS's own R0303 already proved,
re-applied to DIVU's/DIVS's own `Dy,Dx` base (`0x80C0`/`0x81C0`)
instead of MULU's/MULS's own (`0xC0C0`/`0xC1C0`). No refactor was
needed this time (unlike R0303's own refactor of `handle_mulu_w`/
`handle_muls_w`): R0304 already wrote `handle_divu_w`/`handle_divs_w`
to call the shared `divu_w_finish`/`divs_w_finish` cores directly,
anticipating this exact extension. **This Release performed the
NINTH "own regression opcode now real" correction** (R0018, R0280,
R0294, R0295, R0296, R0297, R0301, R0304, now R0305): implementing
DIVU's own AI form at `0x80D0` made the canary R0304 chose from
exactly this future candidate describe a real instruction. Since
every DIVU/DIVS source form is now real, the new canary is DIVU's own
permanently-EXCLUDED An-direct slot (`0x80C8`, mode `001`) - a fact
already established by this same Release's own encoding derivation,
not a fresh guess, and (unlike every prior canary in this codebase's
history) architecturally guaranteed to remain unclaimed forever, so
no tenth correction is expected within this family. **A self-caught
address-range bug**: the first run of the 60 new checks failed
completely (every single one) because the new tests used addresses
`>= 0x400`, past `AM_MEMORY_INTERIM_SIZE` (1024 bytes). A standalone
debug program built directly against the freshly-compiled library
confirmed the IMPLEMENTATION was correct at an in-bounds address
BEFORE any code was touched, isolating the bug to the test file's own
address choices - corrected by reusing MULU's/MULS's own already-
proven `0x200`-`0x2C4` range. `test_cpu_divu_divs.c` extended in
place with 60 new checks across 21 new test functions (121 checks
total), all passing after the address fix. No new ADR. Sixty-sixth
consecutive Release.

**R0306** — FROZEN (2026-08-22, commits `e7ab296` feature + `c34cd27`
freeze). `MOVEM.W <ea>,register-list`, scoped to the memory-to-
register (read) direction, word size only, across eight addressing
forms (AI, PI, DI, IX, AW, AL, PCDI, PCIX). **This codebase's own
FIRST genuinely new mechanism since DIVU's/DIVS's own R0304 trap-vs-
abort split**: an instruction that transfers a VARIABLE NUMBER of
registers (0-16) in one execution, selected by a 16-bit register-list
mask read as its own first extension word. **A verified-not-guessed
encoding**: cross-checked directly against Musashi's own cached
opcode table and `M68KMAKE_OP(movem, 16, er, ...)` handler source
BEFORE any constant was written, with two entries (`pcdi`=`0x4CBA`,
`pcix`=`0x4CBB`) verified byte-for-byte against Musashi's own
explicit fixed-pattern rows before trusting the general `mode << 3`
derivation for the rest - directly resolving R0304's own explicit
warning against guessing MOVEM's own bit layout from memory. Confirms
structurally that mode `000` (Dn-direct) lies outside MOVEM's own
legal `<ea>` set (permanently EXT.W's own, R0007), so the earlier
discarded `0x4880` guess never actually collided - MOVEM's own usable
range starts at mode `010` (`0x4C90`). Encoding follows PEA's/JMP's
own `0xFFF8`/`0xFFFF` MASK shape (no destination-register field of
its own), NOT CHK's/MULU's/DIVU's own `0xF1F8`/`0xF1FF` shape. PD is
excluded for a genuinely different reason than CHK's/MULU's/DIVU's
own An-direct exclusion: predecrement is not a legal `<ea>` for the
READ direction at all (confirmed: Musashi's own table has no `movem
16 er pd` row). **The FIRST instruction with a two-extension-word
ordering** (register-list at `pc+2`, the `<ea>`'s own extension word
at `pc+4`) - PCDI's/PCIX's own PC-relative base is therefore `pc+4`,
verified directly against Musashi's own `m68ki_get_ea_pcdi`. **A
genuinely new atomicity question, resolved and disclosed explicitly**:
unlike every prior instruction (cpu completely unchanged on any
failure), MOVEM can perform up to sixteen fallible reads - a failure
partway through does NOT roll back registers already loaded,
matching real MC68000 hardware's own non-atomic behavior; `pc` and
postincrement's own `An` update remain the two exceptions kept fully
atomic (committed only on full success). New test file
`tests/machine/test_cpu_movem.c`, 40 checks across 16 test functions,
all passing after a pre-test-file sanity check via a standalone debug
program (learning directly from R0305's own address-range-bug
lesson) and one shell-quoting bug in `CMakeLists.txt`'s own new echo
string (an unescaped literal parenthesis - the same class of bug
R0284's own `<ea>` lesson already documented, a different
metacharacter this time). No new ADR. Sixty-seventh consecutive
Release.

**R0307** — FROZEN (2026-08-22, commits `46c189e` feature + `9667829`
freeze). `MOVEM.W register-list,<ea>`, the register-to-memory (write)
direction counterpart to R0306's own read direction, word size only,
across six addressing forms (AI, PD, DI, IX, AW, AL). **The genuinely
distinct sub-mechanism this Release exists to prove**: predecrement's
own REVERSED register-list bit order (bit 0 = A7, ..., bit 15 = D0,
confirmed via Musashi's own `REG_DA[15-i]` indexing - the exact
opposite of every other MOVEM form) combined with decrement-before-
write ordering. Encoding derived by R0306's own already-proven
formula, with ONE genuinely different finding stated explicitly
rather than assumed: the write direction's own general base
(`0x4880`, mode `000`) is the EXACT SAME bit pattern as EXT.W's own
real opcode - not merely structurally excluded the way the read
direction's own distinct base (`0x4C80`) was. `PD`'s own MATCH
(`0x48A0`) verified byte-for-byte against Musashi's own explicit
fixed-pattern row. `PI`/`PCDI`/`PCIX`/`IMM` confirmed absent from the
write direction's own legal `<ea>` set (no corresponding Musashi
opcode-table rows exist), a genuinely different exclusion shape than
the read direction's own PD-only exclusion. **A subtle correctness
question resolved by construction, not special-casing**: if the
addressing register itself is included in its own predecrement list,
the value written is its own ORIGINAL pre-instruction value, not a
partially-decremented one - this falls out naturally from reading the
register file directly each iteration and deferring the address-
register commit to the very end, verified with a dedicated test
rather than assumed safe. Verified via two standalone debug programs
before the test file was written - the SECOND of which caught its own
setup mistake (A7's default User-mode aliasing to `usp`, not `ssp`)
before any test assertion was committed, the same "verify the
mechanism in isolation first" discipline R0305's/R0306's own lessons
already established, this time catching a test-harness error rather
than an implementation one. New test file `tests/machine/
test_cpu_movem_write.c`, 39 checks across 14 test functions, all
passing on the first run. **With this Release, MOVEM.W reaches its
own COMPLETE addressing surface at word size** (both directions, all
fourteen legal forms combined across R0306 and R0307) - only `.L`
size remains before MOVEM's own entire scope closes. No new ADR.
Sixty-eighth consecutive Release.

**R0308** — FROZEN (2026-08-22, commits `7c7e202` feature + `0275cbd`
freeze). `MOVEM.L`, both directions, all fourteen forms, extending
R0306's/R0307's own already-proven word-size mechanism to 32-bit
transfers. **The FIRST MOVEM Release to batch rather than split**:
unlike R0306/R0307's own deliberate two-Release split (justified
specifically to isolate predecrement's own then-unproven reversed-
bit-order sub-mechanism), this Release covers all fourteen forms in
one pass, confirmed via direct inspection of Musashi's own `movem,
32, ...` handlers that no genuinely new mechanism exists - matching
the CPU Release Optimization Protocol's own "batch aggressively once
proven" guidance. Encoding: every `.L` MATCH is its `.W` sibling's own
MATCH `+0x40` (the size bit), re-verified against Musashi's own
compact table for two representative general-base rows before
trusting the substitution. `MOVEM.L register-list,-(An)` at register 7
(`0x48E7`) is the well-known real-world "save all registers" constant
- now independently corroborated through TWO separate derivation
paths (this formula AND direct Musashi table lookup), directly
vindicating the intuition behind R0304's own earlier discarded,
unverified `0x4880` guess. **The one genuinely distinct quirk this
Release exists to prove**: predecrement's own long-size write is NOT
a single 32-bit write - it performs TWO SEPARATE 16-bit writes, LOW
word at `ea+2` FIRST, HIGH word at `ea` SECOND (opposite of address
order), confirmed directly against Musashi's own `movem, 32, re, pd`
handler and preserved exactly (not simplified) because it changes the
OBSERVABLE partial-failure state under this codebase's own disclosed
non-atomic policy - proven with a dedicated test that places an
invalid boundary at exactly the low word's own address while leaving
the high word's own address independently valid, then confirms the
high word's own slot was never touched. `movem_w_read_register`
(R0307) reused UNCHANGED for the write direction's own source read at
both sizes. New test file `tests/machine/test_cpu_movem_long.c`, 47
checks across 18 test functions, all passing on the first run after
both mechanisms were sanity-checked via standalone debug programs
first. **With this Release, MOVEM reaches its own COMPLETE scope**:
both sizes, both directions, every legal addressing form (twenty-
eight total table rows across R0306/R0307/R0308) - no remaining
addressing-mode or size gap of any kind. No new ADR. Sixty-ninth
consecutive Release.

**R0309** — FROZEN (2026-08-22, commits `706aa63` feature + `11177f2`
freeze). `MOVEP.W`/`MOVEP.L`, both directions - an entirely unrelated
mnemonic from MOVEM despite the naming similarity: a BYTE-INTERLEAVED
transfer between a data register and Memory, where each byte occupies
its own separate 16-bit-spaced Memory location. Cross-checked
directly against Musashi's own compact opcode table before any
constant was written; the four MASK/MATCH pairs (`0x0108`/`0x0148`/
`0x0188`/`0x01C8`, MASK `0xF1F8` throughout) were derived
programmatically, bit-by-bit, then re-verified by hand. MOVEP always
uses exactly ONE addressing mode, `(d16,Ay)` - the same Address
Register Indirect with Displacement mechanism already proven many
times over, so no new addressing-mode mechanism is introduced. The
genuinely new mechanism: `.W` moves two interleaved bytes (`ea`,
`ea+2`); `.L` moves four (`ea`, `ea+2`, `ea+4`, `ea+6`, most-
significant-first) - confirmed byte-for-byte against Musashi's own
handlers. The read direction's own `.W` form PRESERVES the
destination register's own upper word (matching MOVE.W's own R0009
idiom); `.L` replaces the entire register. **This is the FIRST CPU
handler in this codebase's own history to call `am_memory_write8`
directly** - every prior byte-sized write was part of a wider
partial-width register update; `am_memory_write8`'s own doc comment
(accurate since R0027, claiming no CPU handler called it) is
corrected to name MOVEP as its first real caller. Sanity-checked via
a standalone debug program before the full test file was written; one
test-setup arithmetic mistake (a stale non-zero displacement left
over from a copy-pasted earlier test) was caught on the first test
run and corrected. New test file `tests/machine/test_cpu_movep.c`, 33
checks across 13 test functions, all passing after the one fix. **With
this Release, every named mnemonic this codebase's own milestone
tracking has carried as "not yet started" since early in the CPU
Architecture milestone is now at least minimally addressed** -
remaining scope is exception architecture (Address Error) and
timing-blocked work (interrupts/autovectoring) only. No new ADR.
Seventieth consecutive Release.

**R0310** — FROZEN (2026-08-22, commits `191461f` feature + `4f0cf77`
freeze). Address Error (vector 3), scoped conservatively to
INSTRUCTION-FETCH alignment checking only. **This codebase's own
first genuinely new exception-frame mechanism since ILLEGAL/RTE
(R0279)** - requires its own new ADR, **ADR-0010, the first new ADR
since ADR-0009**. Real MC68000 hardware's own Address Error trap
pushes the "Group 0" frame - 7 words (14 bytes): PC, SR, IR, the
faulting access address, and a status word - genuinely different from
the simple 6-byte (PC, SR) frame every other trigger (ILLEGAL, TRAP,
CHK, TRAPV, DIVU's/DIVS's zero-divide) uses. Cross-checked directly
against Musashi's own `m68ki_stack_frame_buserr` before any code was
written. A NEW, standalone primitive, `am_cpu_raise_address_error`,
implements this frame - deliberately NOT overloading `am_cpu_raise_
exception`'s own signature, since that would burden its five existing
callers with meaningless placeholder parameters. **The IR field is a
disclosed placeholder (`0x0000`)**: for an instruction-fetch address
error, no opcode is ever successfully fetched, and this codebase's
own single-call execution model (ADR-0006) tracks no persistent
"current instruction register" state between calls - genuinely no
real value exists to report. `am_cpu_execute_instruction` gains
exactly one new check, at its own first line: an odd `pc` now raises
Address Error BEFORE the opcode read is even attempted. **Deliberately
scoped to the single lowest-risk trigger**: ADR-0009 had explicitly
flagged Address Error as "materially larger... would touch every
fallible Memory-access handler" - rather than sweep the check across
roughly 1165 `k_opcode_table` entries' own read/write call sites, this
Release wires exactly the ONE trigger that already funnels through a
single existing choke point (`am_cpu_execute_instruction`'s own
opcode fetch), proving the Group-0 frame mechanism completely before
any future rollout to word/long DATA-access alignment (explicitly
deferred). **Two genuine regressions found and fixed**: the full
`verify` target was run IMMEDIATELY after the implementation change,
BEFORE any new test was written, specifically to separate "does the
new mechanism work" from "did it break something old" - surfacing two
pre-existing `test_cpu_addx_subx.c` checks that had (harmlessly,
before real alignment enforcement existed) placed their own opcode at
an arbitrary ODD `pc`. A proactive whole-suite scan for odd `cpu.pc`
assignments found exactly one other occurrence (`test_cpu_exception.c`,
calling `am_cpu_raise_exception` directly, unaffected) confirming no
further correction was needed. New test file `tests/machine/
test_cpu_address_error.c`, 26 checks across 11 test functions, all
passing after a pre-test-file debug-program sanity check first. No
change to `am_machine.c`/`.h`. Seventy-first consecutive Release.

**R0311** — FROZEN (2026-08-22, commits `774b7b6` feature + `f870525`
freeze). Address Error's own DATA-access alignment rollout **begins**:
the "materially larger" work R0310/ADR-0010 explicitly deferred. **A
NEW ADR, ADR-0011, the second consecutive new ADR** (after ADR-0010),
documents the chosen mechanism - a CPU-level wrapper layer, NOT a
Memory-level status code. Four new file-local `static` functions in
`am_cpu.c` (`data_read16`, `data_read32`, `data_write16`,
`data_write32`, plus a small `data_access_function_code` helper) each
check a computed effective address for oddness BEFORE delegating to
the corresponding `am_memory_*` call, raising R0310's own `am_cpu_
raise_address_error` (reused verbatim, zero changes) with the DATA-
space function codes (5=supervisor, 1=user - distinct from R0310's
own program-space 6/2) when odd, signaling "this instruction is
consumed" back to the calling handler via an explicit `out_trapped`
flag. **Extension-word and vector-table reads correctly need no
wrapping**: every extension-word read happens at `cpu->pc + even
offset` (pc itself guaranteed even at handler entry by R0310's own
check), and vector-table reads happen at `vector * 4` - only a
COMPUTED effective address (An-derived, displacement-derived,
indexed, absolute, or immediate) can ever be odd. **Exactly FOUR
handlers converted as the first proof slice**: `handle_move_w_ai_dn`,
`handle_move_l_ai_dn`, `handle_move_w_dn_ai`, `handle_move_l_dn_ai` -
MOVE's own OLDEST addressing-mode family (R0025-R0028), deliberately
chosen because it covers BOTH directions (read and write) and BOTH
checkable sizes (word and long) in one small family, closing the
"does the mechanism actually generalize" question in a single
Release. The conversion pattern is a uniform three lines per call
site (`status = data_read16(...); if (status != AM_OK) return status;
if (trapped) return AM_OK;`), now mechanical for future Releases to
replicate. **The pushed `pc` is a disclosed deterministic choice**:
since these handlers never advance `pc` before their own access
succeeds, the frame's own pushed `pc` is always exactly the faulting
instruction's own address - more debuggable than, and explicitly
disclosed as differing from, real hardware's own less-deterministic
mid-instruction value (Musashi itself pushes its own mid-instruction
`REG_PC`). **Zero regressions found**: unlike R0310's own two, the
full `verify` target run IMMEDIATELY after the implementation change
(before any new test was written) found no pre-existing test that
used an odd data address for any of the four converted handlers. New
test file `tests/machine/test_cpu_address_error_data.c`, 22 checks
across 8 test functions, all passing on the first run. **No change to
`include/aminds/am_cpu.h`** - the four wrapper functions are file-
local, needing no header declaration; `am_machine.c`/`.h`, `am_status.h`,
`am_memory.h`/`.c` are all zero-diff, verified. Roughly **1160 word/
long data-access call sites remain unconverted** - a disclosed,
named, tracked, mechanical rollout campaign for future Releases, NOT
a silent gap. Seventy-second consecutive Release.

**R0312** — FROZEN (2026-08-22, commits `ee24a7d` feature + `b53eeab`
freeze). The data-access Address Error rollout campaign's own SECOND
slice: ADD's and SUB's entire memory-form family, 64 handlers, 92 call
sites. **No new ADR** - reuses ADR-0011/R0311's own wrapper mechanism
verbatim. **First Release to record a Gate Model Policy decision**
(Concurrent Release Protocol rule 10): Sonnet throughout, since this
Release reuses an established pattern and introduces no new
architecture or CPU state. **A full repository inventory preceded
scoping**: a dedicated research pass across the entire `am_cpu.c` file
found 871 remaining "needs wrapper" call sites across 580 functions,
grouped by mnemonic family and ordered by call-site count - ADD and
SUB (46+46=92 sites, 64 handlers) were chosen as the next slice, the
two highest-count families after MOVE (already done). **Converted via
a scripted mechanical transform**, not hand-editing: a Python script
locates each `am_memory_read{16,32}/write{16,32}` call whose address
argument is NOT `cpu->pc`-literal (excluding always-even extension-
word reads) and rewrites it to the wrapper pattern, inserting one `int
trapped;` declaration per touched function. Proven correct on a
scratch copy first - hand-diffed against representative handlers,
INCLUDING a Displacement (DI) and a PC-relative (PCDI) form
specifically chosen because they contain BOTH an excluded call
(extension word at `pc+2`) and an included call (the computed operand
address) in the same function - before being applied to the real file.
**Confirms the wrapper mechanism generalizes beyond R0311's own plain
Address Register Indirect slice**: DI/PCDI handlers read their own
extension word at a guaranteed-even address, then compute a SEPARATE
operand address (base+displacement) that CAN be odd - both correctly
and independently handled, with the pushed frame's own fault address
confirmed (by dedicated test) to be the computed address, not the
extension word's. **Zero regressions** (matching R0311, unlike
R0310's own two): full `verify` run immediately after the scripted
conversion, before any new test was written, found nothing broken.
New test file `tests/machine/test_cpu_address_error_add_sub.c`, 21
checks across 7 test functions, all passing on the first run. No
change to `include/aminds/am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/
`am_memory.h`/`.c`. A full repository inventory (performed at this
Release's own Gate 0) found 871 word/long data-access call sites
across 580 functions still needing the wrapper as of the R0311 freeze
(this figure EXCLUDES the 4 call sites R0311 itself already converted,
and excludes 21 further ambiguous SP-relative implicit push/pop sites
- PEA/JSR/BSR/RTS/RTR/RTE/LINK - flagged as needing their own scope
decision before any future Release treats them as in/out of campaign
scope). This Release converts 92 of those 871, leaving **779 word/
long data-access call sites** (across roughly 516 remaining functions)
unconverted after this freeze. Seventy-third consecutive Release.

**R0313** — FROZEN (2026-08-22, commits `214ec56` feature + `c37da55`
freeze). The rollout campaign's own THIRD slice: AND's and OR's entire
memory-form family, 63 handlers, 91 call sites (AND has one fewer
handler than a fully symmetric family would, due to a pre-existing,
unrelated gap: `handle_and_w_pcdi_dn` was never implemented - noted,
not filled, by this Release). No new ADR - reuses ADR-0011 unchanged;
no new script-correctness check needed - R0312's own scratch-copy
review already proved the transform correct for exactly this shape
(plain AI, DI, PCDI). Gate Model Policy: Sonnet throughout. Zero
regressions (full `verify` run immediately after the scripted
conversion, before any new test). New test file `tests/machine/
test_cpu_address_error_and_or.c`, 21 checks across 7 test functions,
all passing on the first run, restating R0312's own DI/PCDI-
distinction coverage for AND/OR. No change to `include/aminds/
am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`. **688
word/long data-access call sites remain unconverted** (779 - 91 = 688)
after this freeze. Seventy-fourth consecutive Release.

**R0314** — FROZEN (2026-08-22, commits `0ee9a99` feature + `b134999`
freeze). The rollout campaign's own FOURTH slice, and its LARGEST
single batch so far: ADDI's, SUBI's, ANDI's, ORI's, and EORI's entire
memory-form family, 70 handlers, 140 call sites (Dn-only and `#imm,
SR`/`#imm,CCR` forms are register-only, no Memory access, correctly
untouched - the script found zero call sites there). No new ADR -
reuses ADR-0011 unchanged; the conversion script, unchanged since
R0312, required no modification. **Proves the exclusion rule handles
a TWO-extension-word shape**: the immediate value (always at `pc+2`,
excluded) AND the ea displacement for DI/IX forms (always at `pc+4`,
also excluded) both precede the wrapped, computed-destination access
in the same handler - confirmed the rule is evaluated per call site,
not per handler, with no counting or state needed. Gate Model Policy:
Sonnet throughout. Zero regressions (full `verify` run immediately
after the scripted conversion, before any new test). New test file
`tests/machine/test_cpu_address_error_immediate.c`, 19 checks across
8 test functions, all passing on the first run, including a dedicated
DI-form test confirming both extension words are read normally before
the computed destination traps. No change to `include/aminds/
am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`. **548
word/long data-access call sites remain unconverted** (688 - 140 =
548) after this freeze. Seventy-fifth consecutive Release.

**R0315** — FROZEN (2026-08-22, commits `9053fb9` feature + `84fda47`
freeze). The rollout campaign's own FIFTH slice: CLR's, NOT's, NEG's,
and NEGX's entire memory-form family, 56 handlers, 112 call sites. No
new ADR - reuses ADR-0011 unchanged. **This Release also caught and
fixed a latent conversion-script bug**: after the session's own
scratchpad state was lost between turns, the conversion script had to
be re-derived from scratch; during that re-derivation, CLR's own
handlers were noticed to document their real-hardware discarded-
read-before-write behavior with a THREE-LINE trailing comment after
`return status;`, a shape the original single-line-comment regex
would have silently failed to match (leaving the read call
unconverted, no crash, no visible symptom). Fixed by widening the
comment capture to span multiple lines (non-greedy, DOTALL). **A full
re-scan of every previously-converted family** (MOVE, ADD, SUB, AND,
OR, ADDI, SUBI, ANDI, ORI, EORI - R0311-R0314's own scope) confirmed
ZERO missed call sites elsewhere - CLR is the only mnemonic family in
the codebase with this multi-line-comment shape on this code path, so
R0311-R0314 remain fully complete and correct as frozen; nothing
needs reopening. Gate Model Policy: Sonnet throughout (a script bug
fix within an established mechanism is not "genuinely new
architecture," per rule 13). Zero regressions (full `verify` run
immediately after the corrected scripted conversion, before any new
test). New test file `tests/machine/
test_cpu_address_error_single_operand.c`, 18 checks across 7 test
functions, all passing on the first run, including a dedicated test
proving CLR's own discarded read still correctly traps BEFORE any
write is attempted (the exact call site the bug would have skipped).
No change to `include/aminds/am_cpu.h`/`am_machine.c`/`.h`/
`am_status.h`/`am_memory.h`/`.c`. **436 word/long data-access call
sites remain unconverted** (548 - 112 = 436) after this freeze.
Seventy-sixth consecutive Release.

**R0316** — FROZEN (2026-08-22, commits `cd1a270` feature + `43a2e54`
freeze). The rollout campaign's own SIXTH slice: the eight shift/
rotate mnemonics' own entire Memory `<ea>` form (ASL/ASR/LSL/LSR/ROL/
ROR/ROXL/ROXR), 56 handlers, 112 call sites, word-only (real hardware
has no byte/long memory-operand shift/rotate, and no register-count
field for the memory form - always exactly one bit). No new ADR -
reuses ADR-0011 unchanged; uses R0315's own corrected script. Gate 0
explicitly checked whether any of the eight mnemonics' own handlers
used the multi-line-comment shape R0315 fixed for CLR - confirmed
none do (all use the standard single-line convention), so the fix was
precautionary here, not load-bearing; the corrected script was still
used as the safer default. Gate Model Policy: Sonnet throughout. Zero
regressions (full `verify` run immediately after the scripted
conversion, before any new test). New test file `tests/machine/
test_cpu_address_error_shift_rotate.c`, 17 checks across 7 test
functions, all passing on the first run. No change to `include/
aminds/am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`.
**324 word/long data-access call sites remain unconverted** (436 -
112 = 324) after this freeze. Seventy-seventh consecutive Release.

**R0317** — FROZEN (2026-08-22, commits `18c2d5a` feature + `4bf4c21`
freeze). The rollout campaign's own SEVENTH slice: CMP's, MOVEA's,
ADDA's, SUBA's, and CMPA's entire memory-form family, 90 handlers, 90
call sites - **the first slice with zero write-direction call sites**
(CMP compares without storing; MOVEA/ADDA/SUBA/CMPA operate on address
registers, never on the source Memory location), the simplest
structural shape in the campaign so far - one read, no write, per
handler. No new ADR - reuses ADR-0011 unchanged. Gate Model Policy:
Sonnet throughout. Zero regressions (full `verify` run immediately
after the scripted conversion, before any new test). New test file
`tests/machine/test_cpu_address_error_read_only.c`, 18 checks across
7 test functions, all passing on the first run - deliberately omits
any "before any write" assertion, since none of this family's own
handlers ever write. No change to `include/aminds/am_cpu.h`/
`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`. **234 word/long
data-access call sites remain unconverted** (324 - 90 = 234) after
this freeze. Seventy-eighth consecutive Release.

**R0318** — FROZEN (2026-08-22, commits `54acc95` feature + `f26d099`
freeze). The rollout campaign's own EIGHTH slice: EOR's own reversed-
role memory-form family (Dn is always the source, ea is always the
destination - the opposite of AND's/OR's own forward role) and ADDQ's/
SUBQ's own opcode-embedded-count memory-form family (a 3-bit
immediate baked into the opcode itself, no extension word, no
register read for the "source" operand), 42 handlers, 84 call sites.
No new ADR - reuses ADR-0011 unchanged. **Confirms the wrapper's own
concern (the computed effective address) is fully decoupled from how
the OTHER operand is derived** - two structurally different
derivation mechanics (role reversal; opcode-embedded literal)
converted in the same batch, both producing the identical read-
modify-write Memory-access shape every prior slice already proved,
with zero adjustment to the wrapper or the script. Gate Model Policy:
Sonnet throughout. Zero regressions (full `verify` run immediately
after the scripted conversion, before any new test). New test file
`tests/machine/test_cpu_address_error_eor_addq_subq.c`, 15 checks
across 6 test functions, all passing on the first run. No change to
`include/aminds/am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/
`am_memory.h`/`.c`. **150 word/long data-access call sites remain
unconverted** (234 - 84 = 150) after this freeze. Seventy-ninth
consecutive Release.

**R0319** — FROZEN (2026-08-22, commits `d05bc94` feature + `cb141c0`
freeze). The rollout campaign's own NINTH slice: MULU's, MULS's,
DIVU's, DIVS's, and CHK's entire memory-form family, 45 handlers, 45
call sites, all read-only, word-only (no long-source form exists for
any of these five on real hardware). No new ADR - reuses ADR-0011
unchanged. **The first slice to test interaction with a DIFFERENT
CPU exception**: CHK has its own separate bounds-violation trap
(vector 6, R0298/R0299) - a dedicated test confirms an odd-address
read failure raises Address Error (vector 3) and never reaches the
bounds comparison at all, even when the unread value would have been
a genuine bounds violation, proving the wrapper's own `if (trapped)
return AM_OK;` early-return correctly preempts CHK's own downstream
trap logic by construction. Gate Model Policy: Sonnet throughout.
Zero regressions (full `verify` run immediately after the scripted
conversion, before any new test). New test file `tests/machine/
test_cpu_address_error_mul_div_chk.c`, 18 checks across 7 test
functions, all passing on the first run. No change to `include/
aminds/am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`.
**105 word/long data-access call sites remain unconverted** (150 - 45
= 105) after this freeze. Eightieth consecutive Release.

**R0320** — FROZEN (2026-08-22, commits `142dfbc` feature + `dec5785`
freeze). The rollout campaign's own TENTH slice: MOVE's own remaining
28 addressing-mode forms (Postincrement, Predecrement, Displacement,
Indexed, Absolute Word/Long, PC-relative - every form beyond R0311's
own plain-AI slice) plus CMPI's and TST's own entire memory-form
family, 56 handlers, 56 call sites. **MOVE's own data-access alignment
coverage is now 100% COMPLETE across every addressing mode.** No new
ADR - reuses ADR-0011 unchanged. **Confirms auto-modify side effects
(Postincrement/Predecrement) correctly do NOT commit when the trap
fires** - direct inspection of `handle_move_w_pi_dn`'s own source
confirmed the address-register write happens strictly after the
wrapper's own trapped-check early return, before the corresponding
test assertion was written (not assumed from the general pattern).
CMPI mirrors ADDI's/SUBI's own shape (R0314, minus the write); TST
mirrors CMP's/MOVEA's own shape (R0317) - no new argument needed for
either. A prefix-collision check (`handle_move_` alone would have
swept in MOVEA/MOVEM/MOVE USP/CCR/SR, three separately-scoped
families) confirmed zero accidental inclusion before the change was
trusted. Gate Model Policy: Sonnet throughout. Zero regressions (full
`verify` run immediately after the scripted conversion, before any
new test). New test file `tests/machine/
test_cpu_address_error_move_cmpi_tst.c`, 15 checks across 6 test
functions, all passing on the first run, including the dedicated
proof that MOVE's own postincrement is not committed on a trap. No
change to `include/aminds/am_cpu.h`/`am_machine.c`/`.h`/
`am_status.h`/`am_memory.h`/`.c`. **49 word/long data-access call
sites remain unconverted** (105 - 56 = 49) after this freeze.
Eighty-first consecutive Release.

**R0321** — FROZEN (2026-08-22, commits `cc6eefa` feature + `7673244`
freeze). The rollout campaign's own ELEVENTH slice: MOVE to/from
CCR/SR's own entire memory-form family plus ADDX's/SUBX's own
`-(Ay),-(Ax)` memory forms, CMPM's own `(Ay)+,(Ax)+` forms, and
UNLK's own single Memory pop, 32 handlers, 42 call sites. No new ADR
- reuses ADR-0011 unchanged. **MOVE SR's own existing privilege gate
(`enforce_supervisor_or_raise_privilege_violation`, R0281) confirmed
correctly ordered BEFORE the new alignment check** - exercised
explicitly in Supervisor mode so the alignment trap, not a privilege
violation, is what the test actually proves. **ADDX's/SUBX's own
`-(Ay),-(Ax)` and CMPM's own `(Ay)+,(Ax)+` forms are the first in the
campaign to touch Memory on BOTH operand sides** - an odd address on
EITHER side traps, confirmed by separate source-side and destination-
side tests; CMPM's own postincrement confirmed not committed on a
trap, matching R0320's own MOVE precedent. **MOVEM's own 6 shared
transfer-loop helpers are DELIBERATELY DEFERRED**, identified by
direct signature inspection at Gate 0 (not discovered as a script
failure): their signature doesn't match the scripted conversion's own
assumed shape, and more importantly, a trap inside the helper's own
loop must be signaled back through the CALLING handler (which has its
own `cpu->pc +=` advance AFTER the helper returns) - the established
in-handler `return AM_OK` idiom would let the caller silently
overwrite the trap's own already-redirected pc, a genuine correctness
bug if forced through unmodified. Fixing this needs an `out_trapped`
parameter threaded through the helper and all 28 calling handlers - a
small design step, deferred to its own dedicated Release rather than
rushed into this one. Gate Model Policy: Sonnet throughout. Zero
regressions (full `verify` run immediately after the scripted
conversion, before any new test). New test file `tests/machine/
test_cpu_address_error_ccr_sr_extend.c`, 18 checks across 8 test
functions, all passing on the first run. No change to `include/
aminds/am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`.
**7 word/long data-access call sites remain unconverted** (49 - 42 =
7, all six MOVEM helpers) after this freeze - the LAST piece of the
campaign's own disclosed 871-site scope, plus the still-separate 21
ambiguous SP-relative sites. Eighty-second consecutive Release.

## *** MAJOR MILESTONE: WITH R0322's OWN FREEZE, THE DATA-ACCESS
## ADDRESS ERROR ROLLOUT CAMPAIGN'S OWN DISCLOSED 871-CALL-SITE SCOPE
## (ADR-0011, BEGUN R0311) IS 100% COMPLETE ***

**R0322** — FROZEN (2026-08-22, commits `6454f6a` feature + `ead4e02`
freeze). The rollout campaign's own TWELFTH AND FINAL slice: MOVEM's
own 6 shared transfer-loop helpers (`movem_w_er_transfer`,
`movem_w_re_transfer`, `movem_w_re_pd_transfer`, `movem_l_er_
transfer`, `movem_l_re_transfer`, `movem_l_re_pd_transfer`), 7 call
sites, transitively fixing all 28 MOVEM opcode handlers - the last
piece R0321 deliberately deferred. No new ADR - reuses ADR-0011
unchanged, applied to a genuinely different call shape. **Designed
(not merely scripted) the `out_trapped` propagation mechanism R0321's
own Gate 0 identified as necessary**: each helper gains a new `int
*out_trapped` parameter, set on a trap before an early `return AM_OK;`
inside the helper's own loop; all 28 calling handlers now declare a
local `trapped`, thread it through their own transfer call, and check
it BEFORE their own `cpu->pc += N;` advance - without this, a trap
inside the helper would leave `status == AM_OK`, and the caller would
silently overwrite the trap's own already-redirected `pc`, corrupting
execution flow rather than crashing (the worst kind of bug for an
emulator whose purpose is behavioral fidelity). The 6 helpers were
hand-edited (distinct loop bodies); the 28 callers via a small
dedicated script, proven on a scratch copy first - independently
re-encountered and fixed the SAME class of multi-line/trailing-
comment regex miss R0315 first found (a different script, sharing no
code, hitting the identical bug shape on `handle_movem_w_er_pcdi`'s
own comment). `movem_l_re_pd_transfer`'s own two independent 16-bit
writes (low word at `ea+2`, high word at `ea`, Musashi's own real
order, R0308) are each wrapped and checked independently, preserving
the disclosed non-atomic partial-write policy exactly. **A SECOND
R0284-class shell-quoting bug** (literal parentheses in the new
`verify` echo string) was caught by the very first `verify` run and
fixed before the suite passed cleanly - the same bug class, a
different string, a different Release, caught the same way every
time: run `verify` immediately, don't assume. Gate Model Policy:
Sonnet throughout (a propagation-design step within an established
mechanism, not new architecture). Zero regressions, including every
pre-existing MOVEM suite (R0306/R0307/R0308, completely unmodified,
confirmed still passing). New test file `tests/machine/
test_cpu_address_error_movem.c`, 12 checks across 4 test functions,
all passing, including the CENTRAL proof that the calling handler's
own `pc` advance does not execute after a trap fires inside the
shared helper's own loop, plus a positive control confirming `pc`
DOES advance when the transfer succeeds. No change to `include/
aminds/am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`.
**0 word/long data-access call sites remain unconverted within the
871-site scope** - CAMPAIGN COMPLETE. The 21 ambiguous SP-relative
implicit push/pop sites remain a SEPARATE, still-open, explicitly
disclosed scope decision, never part of the 871 count. Eighty-third
consecutive Release.

Summary of the entire twelve-Release campaign (R0311-R0322): 871 call
sites across every mnemonic family with a computed-effective-address
Memory access converted to the ADR-0011 wrapper mechanism, MOVE's
own family reaching 100% coverage first (R0311+R0320), the mechanism
proven to generalize across plain Address Register Indirect,
Displacement, PC-relative, two-extension-word, discarded-read (CLR),
word-only-single-bit (shift/rotate), zero-write, reversed-role,
opcode-embedded-operand, different-downstream-exception (CHK),
auto-modify-not-committed-on-trap, pre-existing-privilege-gate-
ordering, two-sided-Memory-access, and shared-helper-trap-propagation
(MOVEM) shapes - twelve distinct addressing/access variations, zero
architectural surprises after ADR-0011's own initial design, two
tooling bugs found and fixed along the way (R0315's multi-line-
comment regex; two separate instances of the R0284-class shell-
quoting bug, at R0310 and again at R0322), and one genuine design
step (R0321/R0322's own out_trapped propagation) correctly recognized
as needing its own dedicated Release rather than forced through a
mechanical script.

## *** MAJOR MILESTONE: WITH R0323's OWN FREEZE, ADDRESS ERROR'S OWN
## ENTIRE SCOPE (INSTRUCTION-FETCH, R0310 + DATA-ACCESS INCLUDING
## SP-RELATIVE, R0311-R0323) IS 100% COMPLETE ***

**R0323** — FROZEN (2026-08-22, commits `d3f19a4` feature + `6580990`
freeze). Resolves the SP-relative implicit push/pop scope question
ADR-0011 flagged at R0311 and R0322 explicitly left open: converts
PEA's/JSR's/BSR's/RTS's/RTR's/RTE's/LINK's own 21 call sites (implicit
stack accesses through the current-mode A7 alias, or ssp directly for
RTE) to the wrapper mechanism. No new ADR - the reentrancy question
was resolved by DIRECT INSPECTION of `am_cpu_raise_exception`/`am_cpu_
raise_address_error`'s own source at Gate 0, before any code changed:
both already push their own exception frame via plain, UNWRAPPED
`am_memory_*` calls, by deliberate design since R0310/R0311 - the
trap machinery is never subject to the check it itself implements.
Converting the 21 sites therefore introduces ZERO NEW reentrancy risk
- an odd ssp at trap time behaves identically whether the fault came
from one of these 21 sites or any of the 871 already-converted ones.
**A conversion-script false positive found and fixed before building**:
`handle_bsr`'s own extension-word read uses a local variable (`base =
cpu->pc + 2u`) rather than the literal `cpu->pc` expression, so the
script's own textual exclusion rule missed it and wrapped a read that
can never be odd - the FOURTH instance of a shape R0312's own
inventory had already hand-excluded for `handle_bra`/`resolve_dbcc`/
`resolve_conditional_branch`, just never previously run through the
script. Caught via a post-conversion call-count check (`handle_bsr`
showed 2 conversions where 1 was expected) before the file was even
built; reverted by hand. **Two genuine regressions found via a
proactive whole-suite scan** (matching R0310's own discipline, applied
to every PEA/JSR/BSR/RTS/RTR/RTE/LINK test file): `test_cpu_
exception.c`'s own RTE sr-pop-failure test and `test_cpu_rtr.c`'s own
RTR ccr-pop-failure test each used an odd ssp/usp as an arbitrary
out-of-range address, now correctly intercepted by the new check
before reaching the intended bounds failure - both corrected to the
nearest even out-of-range address. Gate Model Policy: Sonnet
throughout (the reentrancy question was answered by reading existing
code, not by introducing new architecture). New test file `tests/
machine/test_cpu_address_error_sp_relative.c`, 20 checks across 7
test functions, all passing after one test-authoring correction
(PEA's own fault address is the COMPUTED push address, usp-4, not usp
itself - caught on the test's own first run). No change to `include/
aminds/am_cpu.h`/`am_machine.c`/`.h`/`am_status.h`/`am_memory.h`/`.c`.
**Address Error's own entire scope (instruction-fetch, R0310, plus
data-access including SP-relative, R0311-R0323) is now 100%
COMPLETE.** What remains explicitly, deliberately out of scope, not
by oversight: the trap machinery's own frame-push alignment (a real
HALT/double-fault question, requiring a CPU state this codebase does
not model, genuinely separate architecture). Eighty-fourth
consecutive Release.

## *** MAJOR MILESTONE: WITH R0324's OWN FREEZE, ADR-0009's OWN ENTIRE
## TWO-ITEM EXCEPTION-ARCHITECTURE EXTENSION ROADMAP (ADDRESS ERROR +
## INTERRUPTS/AUTOVECTORING) IS 100% CLOSED ***

**R0324** — FROZEN (2026-08-22, commits `19ff095` feature + `c36e0a9`
freeze). Introduces `am_cpu_request_autovector_interrupt` — closing
ADR-0009's own second and last named extension point for this
codebase's own exception architecture (Address Error, R0310-R0323,
was the first). **New ADR-0012**, the first new ADR since ADR-0011
(R0311), and **the first Release in this session requiring Gate 2
escalation to Opus** (Concurrent Release Protocol, Gate Model Policy
rule 13) — Gate 0 found this introduces the first external, priority-
based, maskable exception trigger in the codebase's own history (every
prior exception trigger is internal and opcode-driven). **TWO Opus
architecture-review passes**, not one: an initial `gate-architecture-
review` pass produced ADR-0012's own first draft (PASS WITH
CONDITIONS); Francesco then requested an independent second pass
focused specifically on VERIFYING, not merely arguing, that the
intermediate CPU state between the composed `am_cpu_raise_exception`
call and the interrupt-mask update is unobservable — the second pass
traced the actual call chain (`am_memory.c` has no `#include` of
`am_cpu.h` and no path to CPU state at all; the codebase's only
function-pointer type is unreachable from `am_cpu_raise_exception`; no
mutable global state exists; `am_cpu_raise_exception` uses the raw
`am_memory_*` calls, never ADR-0011's own reentrancy-capable `data_*`
wrappers, so it cannot recurse back into itself) and confirmed the
claim true — while also correcting the first draft's own WEAKER stated
reasoning ("single-threaded, no bus model" — properties on the Roadmap
to change) to the stronger structural argument. Seven factual/
evidential corrections came from the second pass (a call-site
miscount, the reasoning replacement, an explicit implementation
invariant, a named revisit trigger, citation of two already-frozen
tests that make duplication impossible without breaking them, an
SR.IPL wording fix, binding the required test matrix into the ADR
itself) — none changed the API, signature, or architecture.
**Composes `am_cpu_raise_exception` VERBATIM** for the same simple
6-byte Group 1 frame every other exception already uses (confirmed:
interrupts do NOT use Address Error's own Group-0 frame) — `am_cpu_
raise_exception` itself is completely unmodified, now with 8 call
sites (7 pre-existing + this Release's own first INTERNAL one),
confirmed by two already-frozen tests
(`test_cpu_exception.c:126-139`, `test_cpu_trap.c:94-113`) that assert
it preserves the interrupt mask — a property this composition depends
on rather than needing to introduce. The recognition rule (level 7
always taken, unconditionally nonmaskable; every other level taken
only strictly above the current mask; level 0 a valid no-op requiring
no special-case branch, since it can never exceed a 3-bit mask) is
performed by the primitive itself, on CPU-owned state only — argued
and verified against the codebase's own State Ownership rule
(`am_cpu.h`'s own opening comment: "nothing outside this module may
read or write [CPU registers] directly"). Gate 3 (Opus, `gate-new-
mechanism-implementation`): acceptance tests written FIRST, 73 checks
across 14 test functions in new file `tests/machine/
test_cpu_interrupt.c`, ALL PASSING ON THE FIRST RUN — no test-
authoring bug found or corrected, unlike R0323's own PEA fault-address
correction. **Nothing is wired into any execution loop** — this
primitive has NO live in-codebase trigger and CANNOT have one (no
MC68000 instruction raises an autovectored interrupt, no interrupt
source exists anywhere in this codebase), reachable only from host-
side tests, the SAME isolation-not-absence posture ADR-0006
established for `am_cpu_execute_instruction` itself (R0004), now
applied a third time. Gate 4 (Sonnet, independently re-verified, not
merely trusted from Gate 3's own report): full suite 88 executables,
19169 individual checks, **zero `[FAIL]` lines**; zero diff confirmed
on `am_machine.*`/`am_memory.*`/`am_status.h`/`src/hal/**`. Gate Model
Policy: Gates 2 and 3 on Opus (twice for Gate 2), Gates 0/1/4/5 on
Sonnet. **ADR-0009's own entire exception-architecture extension
roadmap (Address Error, Interrupts/autovectoring) is now 100%
CLOSED.** Eighty-fifth consecutive Release.

## Next Atomic Action

MOVE's, ADD's, SUB's, CMP's, AND's, OR's, EOR's, ADDQ's, SUBQ's, LEA's,
PEA's, Bit Manipulation, MOVEA/ADDA/SUBA/CMPA (the entire address-
register-arithmetic trio-plus-move, all twelve source forms, both
sizes each), CLR/NOT (all sizes, Dn AND all seven data-alterable
memory forms), CMPI (Dn-only AND all seven data-alterable memory
forms, all three sizes), ADDI/SUBI/ANDI/ORI/EORI (each: Dn-only AND
all seven data-alterable memory forms, all three sizes; ANDI/ORI/EORI
additionally have their own `#imm,CCR` register-direct form), TST
(Dn-only AND all seven data-alterable memory forms, all three sizes),
and ALL EIGHT of ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR (each: the ENTIRE
Dn-destination family - both count forms, all three sizes - PLUS
their own `.W` Memory `<ea>` forms across all seven data-alterable
forms) remain ALL 100% COMPLETE (at their own current scope), and —
as of this freeze — the project's first real MC68000 exception
mechanism now exists and has been extended six times:
`am_cpu_raise_exception`, `ILLEGAL` (`0x4AFC`), `RTE` (`0x4E73`,
R0279), `TRAP #0`-`#15` (`0x4E40`-`0x4E4F`, R0280), Privilege
Violation enforcement on `RTE` (vector 8, R0281), `ANDI/ORI/EORI
#imm,SR` (R0282, the deferral R0268 explicitly recorded, now closed),
and **the entire five-form `MOVE to/from SR/CCR/USP` family, now
100% COMPLETE**: `MOVE An,USP`/`MOVE USP,An` (R0283), `MOVE <ea>,CCR`
(R0284, unprivileged), `MOVE <ea>,SR` (R0285, privileged, FULL 16-bit
`sr`), and `MOVE SR,<ea>` (R0286, unprivileged, 8 destination forms,
resolving the discarded-read-before-write open question the family's
own Gate 0 line had flagged - concluded NO shared quirk with CLR,
implemented as a clean write). **The single highest-significance gap
this file flagged across ten consecutive Releases (R0269-R0278) is no
longer unaddressed** - exception architecture has genuinely begun and
is now eight Releases deep, not merely scoped. Per the CPU
Architecture Release Optimization Protocol (see the "PROTOCOL CHANGE"
entry above), the next Release's own scope is determined from the
actual repository state at that time, not prescribed here in advance.
ADR-0009's own Future Implications section named four concrete
candidates for extending or closing gaps around `am_cpu_raise_
exception`; TRAP and Privilege Violation are both closed, leaving
two, in increasing order of scope: **Address Error** (vector 3 — a
materially larger Release, since it requires the still-deferred
odd-address alignment check this codebase has skipped since R0004's
own opcode fetch path, touching every fallible Memory-access handler,
not just adding one table row); and **Interrupts/autovectoring**
(Manifest Sec 20.3/20.4 — explicitly blocked until the Machine Timing
milestone provides a real clock to interleave against, the same
reasoning ADR-0006 already established for why `am_cpu_execute_
instruction` itself is not wired into any running loop). The
file-local helper `enforce_supervisor_or_raise_privilege_violation`
(R0281, in `src/machine/am_cpu.c`, adjacent to `handle_rte`/
`handle_trap`) has EIGHTEEN call sites (`handle_rte`/`handle_ori_w_sr`
/`handle_andi_w_sr`/`handle_eori_w_sr`/`handle_move_an_usp`/
`handle_move_usp_an`/twelve `handle_move_sr_*` handlers from R0285;
R0286's own `handle_move_sr_dest_*` handlers add NO new call sites,
since `MOVE SR,<ea>` is unprivileged), all still within `am_cpu.c`,
and remains file-local `static` per R0282's own established reasoning
(promotion should wait until a caller OUTSIDE that translation unit
genuinely needs it). **The entire five-form `MOVE to/from SR/CCR/USP`
family R0283's own Gate 0 opened is now fully closed** - no
batching decision needed for R0286, the last step of an already-
committed plan, the same "state explicitly when a family-closing
Release has no remaining sibling" practice R0273/R0278 already
established. Any future Release whose own `COMMAND ... echo` string
in `CMakeLists.txt` mentions `<ea>` should write it as plain "ea"
instead - R0284's own first `verify` attempt failed with a shell
"cannot open ea" error because the shell interpreted the literal `<`
as input redirection; this is scoped ONLY to shell-executed `COMMAND`
strings, every doc comment and spec elsewhere in the codebase uses
`<ea>` freely and should continue to. Other
no standing candidates outside exception architecture and timing-
blocked work remain named in this file's own tracking - the active
canary is `DIVU.W An,D0`, `0x80C8`, architecturally guaranteed to
remain unclaimed forever, so no future correction is anticipated for
it. **`LINK`/`UNLK` are now CLOSED
(R0289)** -
the natural next step of R0288's own Program Control family, now
100% complete: both mnemonics correctly handle the `An == A7`
self-referential case in both directions (two genuine bugs caught and
fixed via hand-tracing/a debug harness before any test existed), and
the `LINK A7`/`UNLK A7` non-round-trip property is documented as
verified real hardware behavior rather than asserted as a false round
trip. **The entire `0100 0dd0` single-operand family (CLR/NEG/NOT/
NEGX) is now 100% CLOSED (R0290/R0291)** - NEGX introduced this
codebase's first sticky flag (Z: cleared on nonzero, unchanged
otherwise), a mechanism ADDX/SUBX/ABCD/SBCD/NBCD all share. **`ADDX`/
`SUBX` (Dy,Dx AND -(Ay),-(Ax), all three sizes each) are now CLOSED
(R0292)** - bundled together since both reuse R0291's own extend-
arithmetic mechanism verbatim. **`ABCD`/`SBCD` (Dy,Dx AND
-(Ay),-(Ax)) are now CLOSED (R0293)** - the first architecturally
UNDEFINED CCR fields (N/V) this codebase has ever encountered,
resolved with an explicit documented choice rather than an
unverifiable real-silicon replication attempt. **`NBCD` is now CLOSED
(R0294)** - the LAST member of the extend family, completing it: the
entire ADDX/SUBX/ABCD/SBCD/NEGX/NBCD family is now 100% COMPLETE. Its
own opcode-canary correction (the third of this class: R0018, R0280,
R0294) moved the "legally-defined-but-undecoded" test opcode from
`0x4800` to `TAS.B Dn` (`0x4AC0`) in `test_cpu_instruction_cycle.c`
and `test_cpu_exception.c`. **`TAS` is now CLOSED (R0295)** - N/Z
computed from the operand's own ORIGINAL value, not the post-
modification result, its own fourth canary-opcode correction moving
the constant to `RTR` (`0x4E77`). **`RTR` is now CLOSED (R0296)** -
unprivileged, uses the current-mode a7 alias rather than `ssp`
directly (confirmed by deliberately poisoning `ssp`), its own fifth
canary-opcode correction moving the constant to `TRAPV` (`0x4E76`).
**`TRAPV` is now CLOSED (R0297)** - a genuine no-op when `V` is
clear, otherwise reuses `am_cpu_raise_exception` (vector 7) exactly
like TRAP's own pattern; its own sixth canary-opcode correction moved
the constant to `STOP` (`0x4E72`), correcting R0296's own inaccurate
"last fixed-value opcode" claim in the process - `RESET` and `STOP`
both remain genuinely unimplemented in the same reserved sub-range.
**`CHK.W Dy,Dx` is now CLOSED (R0298)** - scoped deliberately to the
register-direct source only, proving out the conditional-trap-on-
bounds mechanism (vector 6). **`CHK` is now 100% COMPLETE across
every valid source form (R0299)** - the remaining ten forms reuse the
mechanism via a shared `chk_check_bounds` helper, verified behavior-
preserving against R0298's own unchanged test suite before any new
coverage was added. **`EXG` is now CLOSED (R0300)** - all three
register-pair forms, no CCR effect at all, no fallible operation
anywhere (the second such instruction in this codebase's own history,
after LEA's own AI form). **`RESET`/`STOP` are now CLOSED (R0301)** -
closing the entire `0x4E70`-`0x4E77` reserved sub-range at 100%; both
mnemonics' own out-of-scope real effects (RESET's own external-bus
pulse, STOP's own "halt fetching") are explicitly disclosed rather
than silently approximated.
A future Release's own
Gate 0 should weigh these against each other on their own merits, not
default to momentum in either direction (neither "keep extending
exceptions because that's what's fresh" nor "go back to addressing-
mode work because that's proven" is automatically correct — decide
from the actual state). When a family's own
final pair requires an approach genuinely different from every prior
pair in that same family (as ROXL's/ROXR's own input-reading data-
flow shape required fresh templates where NO transformation source
could even in principle exist, distinct again from ROL's/ROR's own
"transformation source exists but its shape doesn't fit" case), state
explicitly why no transformation was even considered, not just why it
was rejected - distinguishing "this could work but I chose not to"
from "this was never structurally possible" helps a future reader
calibrate how much residual risk a chosen approach actually carries.
When a family-closing Release has no remaining sibling to weigh
batching against, its own docs should say so explicitly rather than
silently omitting the "batch vs. solo" discussion every non-final
sibling Release in that family included - R0278's own explicit note
(mirroring R0273's own precedent for the immediate memory-form
family) is the concrete lesson motivating this. Any future Release
introducing a new opmode/mode value inside a densely-populated
top-nibble family (as CMP's `0xB` and EOR's `0x[8BC]` both are) should
run an exhaustive `grep` across the ENTIRE test tree for the new
opcode's own MATCH values BEFORE the first `verify` attempt, not only
after a partial failure suggests it — R0263's own `test_cpu_eor.c`
discovery is the concrete lesson motivating this. The milestone's own
true full scope beyond
MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ/LEA/PEA/Bit-Manipulation/MOVEA/
ADDA/SUBA/CMPA/CLR(all forms)/NOT(all forms)/CMPI(Dn AND all seven
memory forms)/ADDI(Dn AND all seven memory forms)/SUBI(Dn AND all
seven memory forms)/ANDI(Dn AND all seven memory forms + CCR)/ORI(Dn
AND all seven memory forms + CCR)/EORI(Dn AND all seven memory forms
+ CCR)/TST(Dn AND all seven memory forms)/ASL/ASR/LSL/LSR/ROL/ROR/
ROXL/ROXR (each: Dn both count forms all sizes + `.W` memory forms)/
`am_cpu_raise_exception`/ILLEGAL(real exception, vector 4)/RTE/
TRAP(vectors 32-47, all sixteen)/Privilege Violation(vector 8,
enforced on RTE)/ANDI/ORI/EORI(#imm,SR, all three)/the ENTIRE
five-form MOVE to/from SR/CCR/USP family(MOVE An,USP/MOVE USP,An/
MOVE ea,CCR all twelve source forms/MOVE ea,SR all twelve source
forms/MOVE SR,ea all eight destination forms - 100% COMPLETE)/
CMPM.B/W/L (Ay)+,(Ax)+/JMP ea/JSR ea(all seven control-addressing
forms each)/LINK An,#displacement/UNLK An(the entire Program Control
family - BSR/RTS/JMP/JSR/LINK/UNLK - now 100% COMPLETE)/the entire
`0100 0dd0` single-operand family - CLR.B/.W/.L, NEG.B/.W/.L,
NOT.B/.W/.L, NEGX.B/.W/.L (each: Dn AND all seven data-alterable
memory forms, all three sizes) - now 100% COMPLETE/ADDX.B/.W/.L,
SUBX.B/.W/.L (each: Dy,Dx AND -(Ay),-(Ax), all three sizes) - now
100% COMPLETE/ABCD, SBCD (each: Dy,Dx AND -(Ay),-(Ax))/NBCD (Dn AND
all seven data-alterable memory forms) - now 100% COMPLETE (the
entire extend family: ADDX/SUBX/ABCD/SBCD/NEGX/NBCD)/TAS (Dn AND all
seven data-alterable memory forms)/RTR/TRAPV/CHK (all eleven valid
source addressing forms)/EXG (all three register-pair forms)/RESET/
STOP (the entire 0x4E70-0x4E77 reserved sub-range) - now 100%
COMPLETE/MULU.W, MULS.W (all eleven valid source addressing forms) -
now 100% COMPLETE/DIVU.W, DIVS.W (all eleven valid source addressing
forms) - now 100% COMPLETE/MOVEM (both sizes, both directions, all
twenty-eight legal forms combined across R0306/R0307/R0308) - now
100% COMPLETE/MOVEP.W, MOVEP.L (both directions, all four forms) -
now 100% COMPLETE. Every named mnemonic this milestone's own
tracking has EVER carried is now at least minimally addressed./
Address Error (vector 3): **100% COMPLETE** - instruction-fetch
alignment (R0310) and data-access alignment, including the 871-site
mnemonic-family campaign (R0311-R0322, twelve Releases) AND the
21-site SP-relative implicit push/pop family (R0323) - see the "MAJOR
MILESTONE" entries above for the full campaign summaries. The
ADR-0011 CPU-level wrapper mechanism covers every Memory access an
MC68000 instruction can make at a computed or implicit-stack address:
every mnemonic family (MOVE, ADD/SUB, AND/OR, the immediate family,
CLR/NOT/NEG/NEGX, shift/rotate, CMP/MOVEA/ADDA/SUBA/CMPA, EOR/ADDQ/
SUBQ, MULU/MULS/DIVU/DIVS/CHK, CMPI/TST, MOVE to/from CCR/SR, ADDX/
SUBX/CMPM/UNLK, MOVEM) plus PEA/JSR/BSR/RTS/RTR/RTE/LINK's own
implicit stack accesses. **Deliberately, explicitly out of this
scope, not by oversight**: the trap machinery's own exception-frame
push/pop (`am_cpu_raise_exception`/`am_cpu_raise_address_error`)
remains unchecked by design - a genuine double-fault/HALT question
requiring CPU state this codebase does not model, confirmed by direct
inspection at R0323's own Gate 0 to introduce no reentrancy risk from
leaving it that way.
Interrupts/autovectoring (the MECHANISM): **100% COMPLETE** (R0324) -
`am_cpu_request_autovector_interrupt` implements the MC68000's own
interrupt-recognition decision and entry as a standalone, fully
host-tested primitive, composing `am_cpu_raise_exception` verbatim.
**ADR-0009's own entire two-item exception-architecture extension
roadmap (Address Error + Interrupts/autovectoring) is now 100%
CLOSED** - see the R0324 "MAJOR MILESTONE" entry above for the full
two-pass Gate 2 review history. What R0324 does NOT close, by its
own explicit, disclosed design (not a gap discovered later):
Interrupts/autovectoring's own WIRING - an interrupt-request/pending
mechanism, the instruction-boundary poll, level-7 edge/transition
detection, STOP-state exit, exception priority arbitration, the
interrupt-acknowledge bus cycle, device-vectored interrupts, and
Spurious/Uninitialized Interrupt vectors - all remain blocked until
the Machine Timing milestone provides a real clock to interleave
against (Manifest Sec 20.3/20.4, the same reasoning ADR-0006 already
established for why `am_cpu_execute_instruction` itself is not wired
into any running loop). The Manifest's own CPU-as-hardware-component/
timing/bus integration work (interrupts/DMA/bus arbitration) remains
unscoped, blocked on the same milestone.

**Every named mnemonic AND every named exception mechanism this CPU
Architecture milestone's own tracking has EVER carried is now
addressed to at least the extent achievable without the Machine
Timing milestone.** The natural next body of work is Machine Timing
itself - a separate Roadmap milestone, whose opening is Francesco's
own decision, not an automatic continuation of the CPU Architecture
Release Optimization Protocol.

Proceed through Gate 1-5 exactly as R0025-R0235 each did (R0123's own
Gate 4/5 had a genuinely different, Target-Side-applicable shape — see
above — but the same discipline). Update this file's "Active Release"
and "Known Architectural Gaps Registry" sections immediately after
every freeze. Continue this loop without stopping to report until the
entire CPU Architecture milestone is complete, or another genuinely new
stop condition (e.g. a further bare-metal validation step requiring
Francesco's own hands-on involvement) is reached, or a genuinely
insurmountable blocker occurs.
