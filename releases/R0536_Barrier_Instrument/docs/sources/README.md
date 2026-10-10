# R0536 — sources (Gate 0; extended at Gate 1)

Excerpts the Gate 0 record (`../gate0_research.md`) cites, on R0460's terms: the documents themselves are
**not** committed; each excerpt is a short verbatim cut with its section and printed page in its header.
The cuts were made by a slicing script (kept outside the repository) that takes the pdfminer text of one page
between two literal markers and drops blank lines; nothing else is changed. Each cut is preceded by
`[pdfminer page index N]`; the printed page is N + 1 for DDI 0487 and is given in the header for the TRM.

- **S5 — DDI 0487 Issue M.d** (`ddi0487_md_*.txt`, 18 files; revision 1 said 15 after adding the sixteenth), from the PDF Francesco holds outside the tree
  (`/home/francesco/aminds-sources/ddi0487/DDI0487M_d_a-profile_architecture_reference_manual.pdf`, sha256
  `80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5`, recomputed 2026-10-10; title page read:
  "Document version" "M.d", "Document quality" "EAC"). Extracted 2026-10-10 with `pdfminer` under `python3 -I`;
  for the Family A sweeps every one of the PDF's 17,150 pages was extracted in one process into a scratch
  directory outside the repository (no extraction error reported); nothing of it is committed.
  - `ddi0487_md_b2_2_atomicity.txt` — B2.2.1 (single-copy atomicity), B2.2.3–B2.2.4 (Other-multi-copy atomic)
  - `ddi0487_md_glossary_other_mca.txt` — the Glossary's definition of Other-multi-copy atomic
  - `ddi0487_md_b2_3_ordered_before.txt` — B2.3 opening; B2.3.7 Barrier-ordered-before (DMB FULL, Release, Acquire clauses); B2.3.9
  - `ddi0487_md_b2_6_dmb_acquire_release.txt` — B2.6.2 DMB; B2.6.10 Load-Acquire / Store-Release
  - `ddi0487_md_c6_2_150_dmb_options.txt` — the DMB option table (shareability qualifiers deprecated in M.d)
  - `ddi0487_md_b2_8_2_alignment_acquire_exclusive.txt` — alignment faults of Load-Acquire/Store-Release and exclusives without FEAT_LSE2
  - `ddi0487_md_a2_2_2_feat_lse.txt`, `ddi0487_md_a2_2_5_feat_lse2.txt` — when FEAT_LSE and FEAT_LSE2 are optional or mandatory
  - `ddi0487_md_id_aa64isar0_atomic.txt` — `ID_AA64ISAR0_EL1.Atomic`
  - `ddi0487_md_b2_12_exclusives_monitor.txt` — B2.12 pair model, global monitor, ERG, usage restriction, the event on the monitor's clearing
  - `ddi0487_md_d24_2_41_ctr_el0_erg.txt` — `CTR_EL0.ERG`
  - `ddi0487_md_d1_7_wfe_wakeup_sev_latency.txt` — D1.7.1.2, D1.7.1.4 (global-monitor wakeup), D1.7.1.5 (SEV latency guidance, DSB before SEV)
  - `ddi0487_md_d12_counter_ordering.txt` — the uniform system counter; speculative counter reads; Example D12-1
  - `ddi0487_md_d13_2_pmu_accuracy.txt` — D13.2 opening
  - `ddi0487_md_k11_message_passing_wfe.txt` — Appendix K11 (**supplementary**: "not part of the Arm architecture specification"), used only as corroboration
  - `ddi0487_md_hcr_el2_tid2_tid3.txt` — **added at Gate 1**: D24.2 `HCR_EL2.TID3` (bit [18], the `ID_AA64ISAR0_EL1` read trap) and `TID2` (bit [17], the `CTR_EL0` read trap); the one new Arm claim of ADR-0075 (Part A reads both at EL1). Cut from pdfminer `extract_pages` text of PDF page indices 8943-8944 (printed D24-8944, D24-8945).
  - `ddi0487_md_b2_3_7_b2_3_8_hwreq_observed_by.txt` — **added at Gate 1 revision 2** (blind Gate 2 attempt 1, BL-1): B2.3.7 Locally-ordered-before (its Barrier-ordered-before member), Locally-hardware-required-ordered-before, Hardware-required-ordered-before; B2.3.8 Explicit-Observed-by (the Reads-from-memory clause) and Observed-by — with `ddi0487_md_b2_3_ordered_before.txt`, the chain of ADR-0075 O8. Cut from PDF page indices 279, 280, 282 (printed B2-280, B2-281, B2-283).
  - `ddi0487_md_b2_12_5_single_outstanding_monitor_clear.txt` — **added at Gate 1 revision 2** (C8, m3): B2.12.5's single outstanding exclusive access and the monitor cleared at any time without an application-related cause (indices 340, 341; printed B2-341, B2-342).
- **S1 — Cortex-A72 TRM r0p3** (`a72_trm_r0p3_*.txt`, 4 files), ARM 100095_0003_06_en, PDF sha256
  `47f52c93806507962c2cd0b77991d7aebacfaae5734ac617fc45a5babdff738f` (R0533's pin), re-fetched 2026-10-10 into a
  scratch directory from R0533's URL (hash equal), all 575 pages extracted for the sweeps:
  - `a72_trm_r0p3_id_aa64isar0.txt` — 4.3.20, accessibility and bits [63:20] RES0 (no Atomic field: no LSE)
  - `a72_trm_r0p3_ctr_el0_erg_cwg.txt` — 4.3.26 Table 4-40 (ERG, CWG, DminLine: 16 words = 64 B)
  - `a72_trm_r0p3_l2_scu_latency.txt` — 7.1 (SCU, 64-byte lines), 7.2.5 (RAM latency arithmetic), L2CTLR latency fields
  - `a72_trm_r0p3_l2ectlr_access.txt` — 4.3.59 accessibility and its notes (R-PROBE-L2CTL)
- **Read in place, not copied:** R0533's S1 excerpts (`../../../R0533_SMP_Substrate_Gate0/docs/sources/`:
  `a72_trm_r0p3_l1_coherence_sync.txt`, `a72_trm_r0p3_l2_cache_coherency.txt`, `a72_trm_r0p3_wfe_sev.txt`) and
  R0535's S5 excerpts (`../../../R0535_Secondary_Release/docs/sources/`: `ddi0487_md_d1_7_event_register_sev.txt`,
  `ddi0487_md_b2_6_9_dsb.txt`, and the others ADR-0074 cites).

Check: `bash verify_quotes.sh` — every quotation of the record from an Arm document or from this repository is
looked up in the excerpt or file it names, on flattened text (**228 checks**, "ALL QUOTATIONS PRESENT": 130 at Gate 0, tree
`515c0365`; 57 added at Gate 1 for ADR-0075 and the specification, tree `51f6b665`; 41 added at Gate 1 revision 2, tree `b2b238b1`).
