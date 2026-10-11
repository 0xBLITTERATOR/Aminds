# R0542 - sources (Gate 0)

**No new Arm excerpt.** Every architecture claim of `docs/gate0_research.md` stands in an excerpt that an earlier release committed (DDI 0487 Issue M.d, sha256 `80d589a4...eee3d5`, held outside the tree at `/home/francesco/aminds-sources/ddi0487/`; Cortex-A72 TRM r0p3, ARM 100095_0003_06_en). `verify_quotes.sh` reads them from their own directories and checks the sentence each carries; nothing is copied here:

| claim | excerpt (release) | sentence checked |
|---|---|---|
| a store by another observer clears the global monitor | `ddi0487_md_b2_12_exclusives_monitor.txt` (R0536) | "Any successful write to the marked block by any other observer ... is guaranteed to clear the marking." |
| the clearing of the global monitor is a WFE wakeup event | `ddi0487_md_d1_7_wfe_wakeup_sev_latency.txt` (R0536) | "An event caused by the clearing of the global monitor for the PE." |
| `CPU_CYCLES` under `WFE` (why core 0 never `wfe`s in a counted field) | `ddi0487_md_d14_3_cpu_cycles_wfe.txt` (R0540) | "The counter increments on every cycle when the PE is not in WFI or WFE state." |
| one PMU block per core (core 1's PMU is its own and never programmed) | `a72_trm_r0p3_per_core_pmu_map.txt` (R0533) | "0x130000 - 0x13FFFF Core 1 PMU" |
| `WFE` at EL1 is not trapped when `HCR_EL2.TWE` is 0 | `a72_trm_r0p3_hcr_el2_imo_twe.txt` (R0533) | "WFE instruction is not trapped." |
| HPMN is the number of counters accessible at NS-EL1; TPM traps EL0/EL1 PMU access | `a72_trm_r0p3_mdcr_el2_hpmn.txt`, `a72_trm_r0p3_mdcr_el2_tpm.txt` (R0460) | "Defines the number of Performance Monitors counters that are accessible from Non-secure EL1"; "any valid Non-secure EL0 or EL1 access to the Performance Monitors registers is trapped to Hyp mode." |
| six event counters; 32-bit event counters (the wrap) | `a72_trm_r0p3_pmu_counters_and_access.txt`, `a72_trm_r0p3_pmu_register_widths.txt` (R0460) | "The processor PMU provides six counters."; "RW 32-bit Performance Monitors Event Count Registers" |
| the write-side events exist in the A72 event table (the pairing of names to numbers 0x15-0x19 is by order and [inferred], as R0540 recorded) | `a72_trm_r0p3_pmu_events.txt` (R0460) | `L1D_CACHE_WB`, `L2D_CACHE_REFILL`, `BUS_ACCESS` |

## Derivations of this Gate (each reproducible; none writes under the repository except its own `.out`)

- `p_proto.sh <scratch-dir> [out-dir]` -> `p_offsets.out`, `p_size.out`, `p_w9_lto.out`, `p_w9_nolto.out`, `p_wrap.out`, `p_wfe.out`, `p_stack.out`: builds, in a scratch tree OUTSIDE the repository, the base image and three prototype cores images (LTO as shipped; `--wrap` under LTO; `am_cores.c` and the wrapper `-fno-lto` with `--wrap`) from `git archive 341e985e`, and reads them (nm, objdump, size, `-fstack-usage`) with `p_w9scan.py` (the scratch form of ADR-0079 W9's instruction scan) and `p_offsets.c` (a host compile). **Nothing is booted.** The prototype worker and wrapper are written by the script; they are not the Gate 3 files. About 25 s.
- `p_pne.c` -> `p_pne.out`: the worker's wake predicate, `b.ne` against `b.hi`, in the state of an S field of a K image (`pub < replayed_serial`), on this host's aarch64 cores. Compile with `gcc -O2 -pthread`.
- `golden_framelines.sh` -> `golden_framelines.out`: the golden manifests' F lines whose `frame_lines` is not 312 or 313.
- `arithmetic.py` -> `arithmetic.out` (`python3 -I arithmetic.py`): ticks and cycles, Delta and its 1 ms reading rule, the 229-record run, the forced-wait delay in ticks, the tripwire window's counted fields, the bracket's assumed cost, the `[BF]` volume, the BSS growth.

## Check

`bash verify_quotes.sh`: "ALL QUOTATIONS PRESENT": 12 Arm sentences (excerpts of R0460, R0533, R0536, R0540), the ratified texts of ADR-0057, 0070, 0079, 0080, the state file and earlier records, the code read from the base commit `341e985e` (not the working tree), this release's derivation outputs, and three git facts (the base is an ancestor of HEAD; no tracked file of `src`, `include`, `tools`, `tests`, `reference`, `docs/adr` or the root `CMakeLists.txt` differs from HEAD or from the base).
