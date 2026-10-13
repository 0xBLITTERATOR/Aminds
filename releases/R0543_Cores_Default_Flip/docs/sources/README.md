# R0543 Gate 0 - docs/sources

Short verified excerpts and the scratch evidence behind `docs/gate0_research.md`. Nothing here carries ROM, ADF or firmware bytes; every number is console text or a hash.

| file | what it is |
|---|---|
| `verify_quotes.sh` | every quotation of the research, grepped against its excerpt or the file it names ("A quotation that does not grep is not a citation"); prints `ALL QUOTATIONS PRESENT (n checks)` |
| `ddi0487_md_d24_2_83_isar0_atomic.txt` | DDI 0487 M.d, D24.2.83 `ID_AA64ISAR0_EL1.Atomic` (pdfminer pages 9214-9215, extracted 2026-10-13 from `/home/francesco/aminds-sources/ddi0487/`) |
| `ddi0487_md_b2_12_2_global_monitor.txt` | DDI 0487 M.d, B2.12.2 the global monitor (pdfminer page 336) |
| (read in place) | the A72 TRM r0p3 excerpts of R0533 (`a72_trm_r0p3_l1_coherence_sync.txt`) and R0536 (`a72_trm_r0p3_id_aa64isar0.txt`); the Manifest, the Roadmap, the ADRs, the state file |
| `p_flip_naive.patch`, `p_flip_computed.patch` | the two prototype edits of `src/hal/rpi4/CMakeLists.txt` the measurements were made on (scratch clones of `1ae48e01`; **not proposals of code**) |
| `p_matrix.sh`, `p_cfg.sh` | the configure-only matrix of 22 configurations and the one-image build helper (scratch paths inside; `bash p_matrix.sh <tree>`) |
| `p_matrix_base.out`, `p_matrix_naive.out`, `p_matrix_computed.out` | the matrix on the unmodified tree, on the plain ON default and on the computed default |
| `p_checks.out` | the frozen checks run on the unmodified, the naive and the computed trees, with every failing line |
| `identity_computed_default.out` | R0541's `offbuild_identity.sh check` on the computed-default tree: 7 of 8 images equal, `ks` differs |
| `image_facts.out` | sizes, banners, the byte-identity facts (`ks` = C at the default; `ks` with `-DAMINDS_SMP_CORES=OFF` = today's; `-mno-outline-atomics` neutral on today's image; no `__aarch64_*` symbols) |
| `code_identity.sh`, `code_identity.out` | C, H and K built from one tree and compared function by function (addresses removed, immediates kept) |
| `state_equality_probe.py`, `state_equality_probe.out` | the status-line machine-state fields compared by `t` across captures the project already holds |
| `verify_quotes_gate1.sh` | (Gate 1) every quotation of `docs/adr_0082.md` and `specs/cores_default_flip.md` from a ratified text, a source file, a frozen release's evidence or the prototype's output, grepped against the file it names; prints `ALL QUOTATIONS PRESENT (n checks)` (97 at Gate 1, as Gate 0's, by coincidence) |

Reproduce: the scratch builds need the Arm toolchain (`~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`), the Kickstart ROM read in place (`/home/francesco/Amiga_ROM/...`, never copied), and a git clone of the commit (the hash image's identity is read from git). The scratch directory `/home/francesco/projects/r0543-g0-scratch/` was deleted when the Gate was written.
