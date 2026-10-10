# R0540 - sources (Gate 0)

Two new excerpts of **DDI 0487 Issue M.d (S5)** (the PDF Francesco holds outside the tree,
`/home/francesco/aminds-sources/ddi0487/DDI0487M_d_a-profile_architecture_reference_manual.pdf`, sha256
`80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5`, recomputed 2026-10-10), extracted with `pdfminer` under
`python3 -I`, short verbatim cuts, on R0460's terms (the document itself is never committed):

- `ddi0487_md_d24_5_4_pmceid0_el0.txt` - D24.5.4 `PMCEID0_EL0`: "ID[n] corresponds to Common event n." and "The Common event is implemented."
  The board's own capture prints `pmceid0=0x7FFF0F3F` (`releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log:61`), so common events
  0x10-0x1E are implemented and counted on this core.
- `ddi0487_md_d14_1_pmu_event_numbers.txt` - D14.1 Definitions, the common-event numbers 0x0009-0x0023. **The extractor flattens the table into
  three columns (numbers, mnemonics, descriptions); the pairing used by the record (0x0015 `L1D_CACHE_WB`, 0x0016 `L2D_CACHE`, 0x0017
  `L2D_CACHE_REFILL`, 0x0018 `L2D_CACHE_WB`, 0x0019 `BUS_ACCESS`) is by order and is graded [inferred]**; 19 numbers, 19 mnemonics and 19 descriptions line up,
  and the numbers agree with those the project already uses.

Two derivations, each reproducible by one command and writing nothing under the repository:

- `stack_usage_denise.sh` (output `stack_usage_denise.out`): the static stack frames of `am_denise.c` with the board's flags and `-fstack-usage`
  (no LTO), the calls that remain, and `sizeof` of the record, the row and Denise's state (R-SMP-STACKSIZE; G0 7.2).
- `class_table_search.py` (output `class_table_search.out`): the two-class table counts of G0 4.4.

**How the PMU excerpt was found.** No renderer exists on this host. A coarse sample of the PDF's pages (one in a hundred) located D24.5 at pages 10600-10950; a
single pass over pages 10600-10700 located `PMCEID0_EL0` at pdfminer index 10680-10681; a pass over pages 7966-8030 located D14.1 at index 7993. Nothing else
from those passes was kept.

**Cited, not copied** (read from their own directories by `verify_quotes.sh`): R0533's A72 TRM excerpts `a72_trm_r0p3_cpuectlr_smpen.txt`,
`a72_trm_r0p3_actlr_el2.txt`; R0536's `a72_trm_r0p3_l2ectlr_access.txt`; R0539's `ddi0487_md_d1_4_6_4_async_masking_text.txt`. The A72 TRM PDF itself is not on this host
(only those committed excerpts): nothing new is claimed from it.

Check: `bash verify_quotes.sh` ("ALL QUOTATIONS PRESENT"; 95 checks: 25 quotations of excerpts or of this release's derived output, 62 lines of the repository and its committed captures read at
`a24bc5d1`, 8 git facts about the Reference-era tree).

## Gate 1 additions

- `verify_quotes_gate1.sh` - every passage `docs/adr_0079.md` and `specs/reference_baseline.md` quote from a ratified text (read from the base commit `3ad8061d`, emphasis markers removed on both sides), the Reference-era HAL's printed fields (read at `40be259d`), the E-LPROF sweep (every file of `src include tests tools CMakeLists.txt` that names the line profile, and that no other does), the prototype's outputs, the class-table output and the arithmetic. 89 checks, "ALL QUOTATIONS PRESENT".
- `class_table_select.py` (output `class_table_select.out`) - the exhaustive class-table search of Gate 0 section 4.4 rerun without its `s[0] = S` pin (448 words, 28 rotation classes) and the selection rule of ADR-0079 D5.3.

## Revision 2 additions (2026-10-11, Gate 2 attempt 1's condition C3)

- `ddi0487_md_d14_3_cpu_cycles_wfe.txt` - two short verbatim cuts of **DDI 0487 Issue M.d (S5)** (same PDF and sha256 as above), extracted with `pdfminer` under `python3 -I` from the two pages the Gate 2 reviewer named (pdfminer indexes 8065 and 7950; nothing else from them was kept): D14.3 `0x0011 CPU_CYCLES` ("The counter increments on every cycle when the PE is not in WFI or WFE state. When the PE is in WFI or WFE state: If FEAT_PMUv3p9 is implemented, then the counter does not count. Otherwise, it is IMPLEMENTATION SPECIFIC whether the counter counts.") and Arm's recommendation that `PMCCNTR_EL0` follow the same boundary conditions. It is why ADR-0079 D5.2 forbids `WFE`/`WFI` on core 0 inside a counted field of a tripwire image. Four check lines in `verify_quotes_gate1.sh`.
- `verify_quotes_gate1.sh` now has **132 checks** (89 at revision 1): the added section "revision 2" reads, at the base commit, the lines of `am_denise.h`, `am_bus.c`, `main.c`, `CMakeLists.txt` and the ratified ADR passages the new text cites, the git facts about `40be259d` and `config.txt`, the excerpt above and the review, and the arithmetic of the queue and the tolerances. `verify_quotes.sh` is unchanged (**95** checks).

