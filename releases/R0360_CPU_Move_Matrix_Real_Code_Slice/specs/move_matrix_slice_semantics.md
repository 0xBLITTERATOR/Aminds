# R0360 — Technical Specification: the MOVE-Matrix Slice

Binding on Gate 3. Sources: MC68000 UM Tables 8-1/8-2/8-3/8-4 (cells
transcribed in the Release Document, double-read); PRM semantics as
established by the owning family releases.

## 1. Semantics per form (established idioms recombined)

- **MOVE.L An,Dn**: full 32-bit An value into Dn; NZ set from the
  value, V/C cleared, X untouched (MOVE sets flags; only MOVEA
  suppresses them). pc += 2.
- **ADD/SUB/CMP.L An,Dn**: byte-identical flag/value semantics to the
  frozen Dn,Dn handlers with the source read switched to
  read_address_register. CMP stores nothing. pc += 2.
- **MOVE.L #imm,-(An)**: imm32 fetched at pc+2 first (untouched on
  failure); destination address = An − 4 via the established
  predecrement order (write first, register committed only on
  success; Address Error trap consumes the instruction). Flags NZ/VC
  from the value. pc += 6.
- **MOVE.L An,-(An)**: source VALUE read before the decrement, so
  `MOVE.L A3,-(A3)` stores A3's ORIGINAL value (68000 behaviour).
  pc += 2.
- **MOVE.L d16(An),-(An)** / **MOVE.L (xxx).L,-(An)**: extension
  word(s) → source data_read32 (trap consumes; failure leaves cpu
  untouched) → predecrement write. pc += 4 / 6.
- **MOVE.L (An)+,(An)+**: source read, source An incremented (a
  COMMITTED step, cmpm precedent), then destination write at the
  destination An, destination An incremented on success. Same-register
  case: write lands at original+4 and the register nets +8. pc += 2.
- **MOVE.B #imm,(d8,An,Xn)**: imm word at pc+2 (low byte), brief
  extension at pc+4 (established ix decode); byte write (no alignment
  trap by nature). pc += 6.
- **MOVE.L #imm,(xxx).W**: imm32 at pc+2, then aw word at pc+6
  (source extensions precede destination extensions); sign-extended
  destination; data_write32. pc += 8.

## 2. Dispatch and timing

11 appended rows, each publishes_timing=1 with its EXACT UM cell (the
Release Document table). The table grows 1,165 → 1,176 with the
all-attached invariant intact.

## 3. Acceptance tests (owning family suites)

Per form, following each file's house idioms: value+flags; the
form-specific edge (A7 predecrement byte/long rules, same-register
An,-(An) and (An)+,(An)+, aw sign extension, negative d16/d8);
poison-isolation; memfault-armed failure atomicity for every
memory-touching form (+ one representative odd-address Address Error
probe through the shared wrapper); published-cell equality. Timing
suites gain one R0360 sample function each (move/add/sub/cmp) plus
access-count MATCH rows per batch precedent.

## 4. Zero-diff for Gate 4

Expected non-empty: include/aminds/am_cpu.h, src/machine/am_cpu.c,
tests/machine/test_cpu_{move,add,sub,cmp}.c,
tests/machine/test_cpu_timing_{move,add,sub,cmp}.c and
test_cpu_timing_access_count.c (sample extensions), CMakeLists.txt
NOT touched. Zero-diff: everything else — am_memory.*, am_bus.*, the
machine, every other suite, R0359's guest sources and binaries
(REBUILD FORBIDDEN for the re-audit: same bytes, new decoder).
