# Session 3 — run sheet (up to eight captures, about ten minutes; Francesco's alone)

*Updated after R0434's freeze: the PMU images are rebuilt on the current engine (all three gates) and a BASE_GATED_R0434 image is added first. The four GATED_O3/MCPU/LTO images are still the R0433-era engine (built before R0434) — their figures compare against session 2's BASE_GATED (23.5 s), not against capture 0.*

Same procedure as session 2 (`../session2/RUN_SHEET.md`); logs to
`data/images/target/rtf-s3-<NN>-<IMAGE>.log`. **Check the `RESEARCH
VARIANT:` line of each capture against the image name** — in session 2
the two PMU captures turned out to be session 1's images.

| order | image | answers | proof of life |
|---|---|---|---|
| 0 | **BASE_GATED_R0434** | the figure R0434 (the serial gate) owes: main 1187dbd, all three gates in | banner, twenty lines, `RESEARCH VARIANT: BASE_GATED_R0434` |
| 1 | PMU_R0434_SET1 | cost class of the current machine (wraps counted); **`CLOCK at start` / `CLOCK at end` lines: ARM rate, max, throttled flags** | the `PMU:` header, then `CLOCK at start: …`; `no reply` on a CLOCK line is itself a result |
| 2 | PMU_R0434_SET2 | the memory/TLB side | ditto |
| 3 | GATED_O3 | the reserve, plain `-O3` | banner, twenty lines, `RESEARCH VARIANT: GATED_O3` |
| 4 | GATED_O3_MCPU | `-O3 -mcpu=cortex-a72` | ditto |
| 5 | GATED_O2_LTO | link-time optimisation | ditto (or nothing — then note it) |
| 6 | GATED_O3_MCPU_LTO | all three | ditto |
| 7 | BASE_GATED (session 2's image) | drift | ditto |
