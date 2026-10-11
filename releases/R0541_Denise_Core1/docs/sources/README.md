# R0541 - sources (Gate 0)

**No new Arm excerpt.** Every architecture claim of `docs/gate0_research.md` stands in an excerpt that an earlier release committed (DDI 0487 Issue M.d, sha256 `80d589a4...eee3d5`, held outside the tree; Cortex-A72 TRM r0p3, ARM 100095_0003_06_en); `verify_quotes.sh` reads them from their own directories and checks the sentence each carries:

| claim | excerpt (release) | sentence checked |
|---|---|---|
| a store by another observer clears the global monitor; the monitor may also be cleared without a cause | `ddi0487_md_b2_12_exclusives_monitor.txt`, `ddi0487_md_b2_12_5_single_outstanding_monitor_clear.txt` (R0536) | "Any successful write to the marked block by any other observer ... is guaranteed to clear the marking."; "The Exclusives monitor can be cleared at any time without an application-related cause" |
| the clearing of the global monitor is a WFE wakeup event | `ddi0487_md_d1_7_wfe_wakeup_sev_latency.txt` (R0536) | "An event caused by the clearing of the global monitor for the PE." |
| Load-Acquire / Store-Release carry a message-passing flag (supplementary appendix, corroboration only) | `ddi0487_md_k11_message_passing_wfe.txt` (R0536) | "Weakly-ordered message passing can be solved by the use of Load-Acquire and Store-Release instructions ..." |
| reads of `CNTPCT_EL0` are speculative and out of order (hence `isb` before) | `ddi0487_md_d12_counter_ordering.txt` (R0536) | "Reads of CNTPCT_EL0 can occur speculatively and out of order ..." |
| `CPU_CYCLES` under `WFE` | `ddi0487_md_d14_3_cpu_cycles_wfe.txt` (R0540) | "The counter increments on every cycle when the PE is not in WFI or WFE state." and "it is IMPLEMENTATION SPECIFIC whether the counter counts." |
| L1 data caches and L2 are coherent through the SCU | `a72_trm_r0p3_l2_cache_coherency.txt` (R0533) | "The SCU uses hybrid ... (MOESI) protocols to maintain coherency between the individual L1 data caches and the L2" |
| one PMU block per core | `a72_trm_r0p3_per_core_pmu_map.txt` (R0533) | "0x130000 - 0x13FFFF Core 1 PMU" |
| `WFE` completes the core's earlier accesses | `a72_trm_r0p3_wfe_sev.txt` (R0533) | "The WFE instruction ensures that all explicit memory accesses occurred before ..." |

## Derivations of this Gate (each reproducible by one command, writing nothing under the repository)

- `layout_offsets.sh` -> `layout_offsets.out`: `sizeof`/`offsetof` of `am_denise_t`, `am_den_record_t`, `am_bus_t` and the members around Denise in `am_machine_t`, from a host compile of the repository's headers. The host is aarch64 with a 64-bit data model, as the board; the types hold fixed-width members and pointers only.
- `atomics_codegen.sh` -> `atomics_codegen.out`: what the board's toolchain (`aarch64-none-elf-gcc 15.2.1`, the board's own flags) emits for C11 acquire loads, release stores and read-modify-writes, with and without `-mno-outline-atomics`, and the link of one exchange with the image's `-nostdlib`.
- `sweeps.sh` -> `sweeps.out`: three `git grep` sweeps at the base commit: the files naming the line profile (14), the units that reach Denise's state, and the files that name `ring_r`.
- `arithmetic.py` -> `arithmetic.out`: the queue and ring arithmetic, Delta and Delta_lock against R0537's measured Denise tail, the wrap wait's cost, the tripwire window's counted fields, the cross-check's granularity. Run as `python3 -I arithmetic.py`.

R0540's `stack_usage_denise.sh` was rerun at HEAD; its output is identical to the committed `stack_usage_denise.out` (checked by `diff` in the Gate 0 session and cited by path here).

## Check

`bash verify_quotes.sh`: "ALL QUOTATIONS PRESENT", 114 checks: 10 Arm sentences (excerpts of R0533, R0536, R0540), 30 quotations of ratified texts and records read from the base commit `59c8fe54`, 45 lines of the code at the base, 27 lines of this release's recorded derivations, 2 git facts. (The base is the commit the research was done on; the working tree is not read for repository lines.)

## Gate 1 (added 2026-10-11)

`verify_quotes_gate1.sh`: the passages `docs/adr_0080.md` and `specs/denise_core1_host.md` quote from ratified texts and from the code (read from the base commit `8763cebe`; its `src`, `include`, `tools`, `tests`, root `CMakeLists.txt`, `docs/adr` and `reference` equal `59c8fe54`'s, checked by a git fact), the facts they state about the prototypes' recorded output (`../prototype/`), every A-Q1 item (i)-(xxix), and every mutant row 1-22. "ALL QUOTATIONS PRESENT", 153 checks. Gate 0's `verify_quotes.sh` (114) still passes.
