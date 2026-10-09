# R0535 — sources (Gate 0)

Excerpts the Gate 0 record (`../gate0_research.md`) cites, on R0460's terms: the documents themselves are
**not** committed; each excerpt is a short verbatim cut with its section and printed page in its header.

- **S5 — DDI 0487 Issue M.d** (`ddi0487_md_*.txt`, 17 files: 15 at Gate 0, and at Gate 1 `ddi0487_md_cpacr_el1_msr.txt` (D24.2 `MSR CPACR_EL1` pseudocode, the EL1 and EL2 branches) and `ddi0487_md_esr_ec_rows.txt` (the EC rows the SMP report decodes, including ESR_EL2's `0b010110` HVC row); both extracted 2026-10-09 with `pdfminer` under `python3 -I`, the ESR_EL2 page located by a one-process scan of PDF pages 8690-8760): extracted 2026-10-09 with `pdfminer` under
  `python3 -I` from the PDF Francesco holds outside the tree
  (`/home/francesco/aminds-sources/ddi0487/DDI0487M_d_a-profile_architecture_reference_manual.pdf`,
  sha256 `80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5`). Printed page = PDF index + 1.
- **S1 — Cortex-A72 TRM r0p3**: no new excerpt; the record quotes R0533's and R0534's committed ones.
- **S3 — the firmware stub**, `raspberrypi/tools` `fc0e73c13865450e95edd046200e42a6e52d8256`
  `armstubs/armstub8.S`, sha256 `af6ed222708c9227591165a5c8cdcf0e4be252122b3bd065fcd42c15f7ee9bf8`
  (ADR-0073 Addendum A2): **never copied**. `verify_stub_fc0e73c_r0535.sh <armstub8.S>` checks the extra
  fragments this record quotes on a copy the reader fetches; R0534's
  `verify_stub_fragments_fc0e73c.sh` checks the rest.

Checks: `bash verify_quotes.sh` (127 checks at Gate 1: 98 at Gate 0, plus the two new excerpts and 20 repository lines the specification relies on; "ALL QUOTATIONS PRESENT");
`bash verify_stub_fc0e73c_r0535.sh <fetched armstub8.S>` ("R0535 STUB FRAGMENTS VERIFIED"; Gate 1 added four fragments: the secondary loop to `br x4`, `boot_kernel`, the `CPTR_EL3` write and the three spin words).
