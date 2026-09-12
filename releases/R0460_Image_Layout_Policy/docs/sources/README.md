# R0460's sources

**S1 — Arm Cortex-A72 MPCore Processor Technical Reference Manual, r0p3**,
document **ARM 100095_0003_06_en**, © 2014-2016 ARM Limited,
Non-Confidential. Fetched 2026-09-12 from a public copy
(`https://www.scs.stanford.edu/~zyedidia/docs/arm/cortex_a72.pdf`), 577
pages; text extracted with `pdfminer` and swept with
`LC_ALL=C /bin/grep -a`.

**The PDF itself is not committed** — it is ARM's document, and the
project's practice (R0440, R0454) is to commit the excerpts a decision
cites, not the source. The excerpts here are those passages, each with the
section it comes from.

**S2**, the r0p1 copy from ARM's documentation service, was fetched first
and is superseded by S1; nothing cites it (Gate 0 §3, B-1).

**S3 — the toolchain**, `aarch64-none-elf-gcc 15.2.1 (Arm GNU Toolchain
15.2.Rel1, Build arm-15.86)`, queried with
`-Q --help=optimizers -O3 -mcpu=cortex-a72`: `-falign-functions=16`,
`-falign-loops=8`, `-falign-jumps=4`, `-falign-labels` unset.
