# R0534 - Substrate Probe: a read-only look at the firmware's state on core 0

**Model in force: Sonnet** (Gate Model Policy default; R0533 recommended it; confirmed in
`docs/gate0_research.md` section 8, with one disclosed first: C executing at EL2, in an OFF-by-default
diagnostic build). **Gates 0 and 1 DONE 2026-10-08** (documents only: no `src/`, `tests/`,
`tools/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed; nothing run
on the board). Second release of *SMP Substrate* (`SMP_SUBSTRATE_MILESTONE_STATE.md`), after
R0533. Evidence: `docs/gate0_research.md` (cited G0 section n), `specs/substrate_probe.md`,
`docs/sources/` (`verify_quotes.sh`: ALL QUOTATIONS PRESENT; `verify_stub_fragments.sh`: STUB PIN
AND FRAGMENTS VERIFIED).

## Release definition (Manifest 28.3)

- **Objective:** convert R0533's hypotheses about the firmware's state into observations,
  before R0535 writes any: on core 0, at EL2, at boot, read and print `SCTLR_EL2`, `HCR_EL2`,
  `CPTR_EL2`, `ACTLR_EL2`, `CPACR_EL1`, `CLIDR_EL1`/`CCSIDR_EL1` (L1D, L1I, L2), `CBAR_EL1`,
  `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`, `MIDR`/`MPIDR`, the spin-table words, the stub's
  low 512 bytes, and six GIC-400 ID and control words.
- **Expected outcome:** a capture from one sitting that settles R-SMP-GICREV, R-SMP-L2,
  R-SMP-PREFETCH, evidence for R-SMP-LOADADDR, and core 0's half of R-SMP-STUB (which stub
  runs: the bytes against the pinned source).
- **Affected subsystems:** the board layer only: a new `src/hal/rpi4/substrate_probe.c/.h`, a
  conditional `boot.S` fragment, the board `CMakeLists.txt`, one structural check. Nothing the
  machine computes.
- **Excluded:** releasing a core; any write to system state (one cache selector, restored);
  vectors, stacks for other cores, FP/SIMD enable (R0535); the interrupt controller beyond six
  read-only words (R0539); the firmware revision; decoding a non-matching dump; a benchmark;
  an ADR.
- **Machine configuration baseline:** unchanged (Amiga 500 OCS PAL; the machine is not touched).
- **Validation expectations:** spec section 6 (identity of the OFF images by hash; structural
  check with twelve mutants; a host unit test driving the same file through seams; the existing
  boot-image, syntax and PMU-confinement checks; host `verify`) and the board sitting of section 7.

## Decisions taken at Gate 0

1. **The image:** a build option `AMINDS_SUBSTRATE_PROBE`, OFF by default, shipping nothing in
   any normal image (ADR-0057 D6.0 puts any permanent change to what every image prints to
   Francesco; his 2026-09-24 "riduci al minimo le evidenze di boot"; precedent `AMINDS_VSYNC_PROBE`;
   Manifest 15.7/23.3). The probe image is the plain image (no ROM, no disk) built with it ON.
2. **Where it runs:** `kernel_main` runs at EL1, after `boot.S` has dropped from EL2, so the
   EL2 registers (and `CPUECTLR_EL1` through them) are unreachable there. The probe is a C
   function called from `boot.S` on the EL2 path before the first EL2 write.
3. **Safety:** everything Class A is architecturally readable; three implementation-defined
   registers and two GIC blocks cannot be proved untrappable from the admitted text, so each
   is preceded by a flushed marker line and has a build-time skip token; a hang names itself.
4. **Mapping:** the GIC window is already mapped Device by `mmu.c` (block `0xFF800000`); no mapping
   change, and the probe reads before `mmu_enable` anyway.
5. **Model and ADR:** Sonnet confirmed; no ADR (ADR-0008 location, D6.0 not engaged, R0510-B
   precedent).
6. **Corrections to the brief:** `L2CTLR_EL1` holds no L2 size (it comes from `CCSIDR_EL1`);
   `kernel_main` cannot read EL2 registers.
7. **H2 and H1 are answered** (R0533, "Hand-offs answered"): no `armstub*.bin`, `start4.elf`
   2026-06-18, so the built-in stub is in effect [read] and its identity is what the dump tests;
   DDI 0487 Issue M.d is in hand but was not consulted here (section 9 of the record).

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** - research | **DONE 2026-10-08** | Sonnet | `docs/gate0_research.md`, `docs/sources/` |
| **1** - specification | **DONE 2026-10-08** (draft for Gate 3) | Sonnet | `specs/substrate_probe.md` |
| 2 - architecture review | not applicable (no ADR); a blind read of the spec may be ordered | - | - |
| 3 - implementation | not started | Sonnet | - |
| 4 - validation | not started; the Italian run sheet is written here | Sonnet | - |
| 5 - freeze | not started | Sonnet | - |

## Questions for Francesco

- **Q1** The milestone says every step needs "a board benchmark before it ships". R0534 ships an
  OFF option, so the shipped bytes are identical by hash and the probe image is not a benchmark
  image. Recommendation: accept the hash plus the probe sitting as the board evidence.
- **Q2** (Manifest 6.3) Proceed without an ADR, with a `boot.S` fragment running C at EL2 under an
  OFF option, leaving the real EL2 path to R0535's ADR? Recommendation: yes.
- **Q3** Only if the dump matches no open-source build: may the session decode the firmware's
  own bytes (ADR-0073 S5, closed binaries)? Recommendation: decide only if it happens.

## Register

Settled at the sitting: R-SMP-GICREV, R-SMP-L2, R-SMP-PREFETCH; evidence for R-SMP-LOADADDR;
core 0's half of R-SMP-STUB. New: R-PROBE-TRAP, R-PROBE-DISASM, R-PROBE-FWREV, R-PROBE-L2CTL
(record section 11).
