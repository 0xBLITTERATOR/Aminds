# R0539 - sources (Gate 0)

Three new excerpts of **DDI 0487 Issue M.d (S5)** (the PDF Francesco holds outside the tree,
`/home/francesco/aminds-sources/ddi0487/DDI0487M_d_a-profile_architecture_reference_manual.pdf`, sha256
`80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5`), extracted 2026-10-10 with `pdfminer` under
`python3 -I`, short verbatim cuts, on R0460's terms (the document itself is never committed). They close
R-SMP-DDI0487's remaining part, "*Asynchronous exception masking* A/B tables", which R0535's ADR-0074 D8.3 graded
[inferred] and named for this Gate 0:

- `ddi0487_md_d1_4_6_4_async_masking_text.txt` - D1.4.6.4's rule that a lower-target interrupt is masked, and the EL1 case.
- `ddi0487_md_d1_22_irq_fiq_masking.txt` - Table D1-22 (physical IRQ/FIQ): the A/B/C legend and the row of the shipped configuration.
- `ddi0487_md_d1_24_serror_masking.txt` - Table D1-24 (physical SError): the legend and its first row.

**How the rows were read.** The extractor flattens a table into a column of cells. The two rows were reconstructed from the text boxes'
x/y positions (`pdfminer` layout: one line per row, the columns in the header's order) and are marked so in each file. The row selection
is the reader's: it depends on the configuration the record states in `gate0_research.md` section 5 (SCR_EL3 bits [hypothesis: S3, the
stub], HCR_EL2 bits [read], PSTATE.{A,I,F} masked [read]). Everything else cited from R0535/R0534/R0533's committed excerpts is cited
there by path; **nothing from those directories is copied here**.

Check: `bash verify_quotes.sh` ("ALL QUOTATIONS PRESENT").

**Gate 1 and Gate 2 revision 2 additions.** `ddi0487_md_d1_4_4_1_eret_context_sync.txt` (Gate 1: PDF p.7222, the `SCTLR_ELx.EOS` sentences) and, in revision 2 (Gate 2 condition C6),
`ddi0487_md_cptr_el3_tfp.txt` (PDF p.8614, `CPTR_EL3.TFP`: a trap to EL3 of every instruction that accesses the Advanced SIMD and floating-point registers or FPCR/FPSR,
extracted 2026-10-10 with `pdfminer` under `python3 -I` from the same PDF, short verbatim cut). Their checks are in `verify_quotes_gate1.sh` (16 checks since revision 2; 10 before),
which also checks the Cortex-A72 TRM r0p3 reset value of `CPTR_EL3` (`0x00000400`, `TFP` = 1 "This is the reset value") in R0533's committed excerpts, read from their own directory and not copied.
