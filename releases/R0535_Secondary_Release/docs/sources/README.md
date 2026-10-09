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

Checks: `bash verify_quotes.sh` (**157 checks after Gate 1 revision 2**: 127 at Gate 1 revision 1 (98 at Gate 0, plus the two new excerpts and 20 repository lines the specification relies on), plus 30 added by revision 2 for blind Gate 2 attempt 1's BL-1/C7 etc.: the four abort rows complete, the `0x07` and `0x18` table rows, D1.7.1.4's interrupt bullet, and 19 repository lines; "ALL QUOTATIONS PRESENT");
`bash verify_stub_fc0e73c_r0535.sh <fetched armstub8.S>` ("R0535 STUB FRAGMENTS VERIFIED"; Gate 1 added four fragments: the secondary loop to `br x4`, `boot_kernel`, the `CPTR_EL3` write and the three spin words; Gate 1 revision 2 added the `SCR_EL3` write, the `spin_cpu3` overlay with the firmware's clearing comment, the GIC CPU-interface enable, and `lacks "SCR_IRQ"`).

**Revision 2 (Gate 1, after blind Gate 2 attempt 1):** `ddi0487_md_esr_ec_rows.txt` was extended and its header corrected (BL-1: the abort rows `0b100000/0b100001/0b100100/0b100101` complete from PDF p8642 incl. "without a change in Exception level"; the `0b000111` and `0b011000` rows from p8640/p8641; the header no longer says the abort rows are in `ddi0487_md_esr_el1_ec.txt`, which stops at "Data Abort exception taken" and now carries a pointer), and `ddi0487_md_d1_7_event_register_sev.txt` gained D1.7.1.4's interrupt bullet (p7266; C7). Extracted with `pdfminer` under `python3 -I`, short excerpts only.

**Gate 4 (2026-10-10):** one new S5 excerpt, `ddi0487_md_cnthctl_el2_el1pcen_reset.txt` (D24.10 `CNTHCTL_EL2`, E2H0 variant, EL1PCEN bit [1] and EL1PCTEN bit [0]: "On a Warm reset, this field resets to an architecturally UNKNOWN value."; printed page D24-11224), extracted with `pdfminer` under `python3 -I` from the same PDF; `verify_quotes.sh` gains three checks (**160**). It is the source against which `../gate4_board_sitting.md` grades the secondaries' `cnthctl=0x00000003`. **At HEAD five of the earlier repository-line checks fail, by Gate 3's design, not by a lost quotation:** they quote the base tree's text of three files Gate 3 edited as specified (`tools/check_rpi4_boot_image.sh`'s comment, `tests/check_pmu_confinement.sh`'s allow-list, header and PASS message, `main.c`'s `static void vs_status(void)` before R-PLAIN-WERROR's attribute). Each of the five is present at the base `3977983b` (checked with `git grep -F` at Gate 4); run the script against that tree to reproduce Gate 1's 157/157. They are not rewritten: they are Gate 0's and Gate 1's record of the base.
