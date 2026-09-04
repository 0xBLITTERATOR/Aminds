# Session 3 — run sheet (up to seven captures, about ten minutes; Francesco's alone)

Same procedure as session 2 (`../session2/RUN_SHEET.md`); logs to
`data/images/target/rtf-s3-<NN>-<IMAGE>.log`. **Check the `RESEARCH
VARIANT:` line of each capture against the image name** — in session 2
the two PMU captures turned out to be session 1's images.

| order | image | answers | proof of life |
|---|---|---|---|
| 1 | PMU_GATED_SET1 | cost class (wraps counted); **`CLOCK at start` / `CLOCK at end` lines: ARM rate, max, throttled flags** | the `PMU:` header, then `CLOCK at start: …`; `no reply` on a CLOCK line is itself a result |
| 2 | PMU_GATED_SET2 | the memory/TLB side | ditto |
| 3 | GATED_O3 | the reserve, plain `-O3` | banner, twenty lines, `RESEARCH VARIANT: GATED_O3` |
| 4 | GATED_O3_MCPU | `-O3 -mcpu=cortex-a72` | ditto |
| 5 | GATED_O2_LTO | link-time optimisation | ditto (or nothing — then note it) |
| 6 | GATED_O3_MCPU_LTO | all three | ditto |
| 7 | BASE_GATED (session 2's image) | drift | ditto |
