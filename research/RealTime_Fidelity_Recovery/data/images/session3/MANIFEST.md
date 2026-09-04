| image | C/ASM flags | opt | kernel8.img sha256 | bytes | build checks |
|---|---|---|---|---|---|
| GATED_O3 | — | -O3 | 5c697ae54a60a1a3… | 473027 | 14 PASS / 0 FAIL |
| GATED_O3_MCPU | — | -O3 -mcpu=cortex-a72 | 39b1bc4d8ae5f4d7… | 476267 | 14 PASS / 0 FAIL |
| GATED_O2_LTO | — | -O2 -flto | fa8d49502d065cb7… | 417816 | 11 PASS / 3 FAIL |
| GATED_O3_MCPU_LTO | — | -O3 -mcpu=cortex-a72 -flto | be40d2603f070047… | 502840 | 11 PASS / 3 FAIL |
| BASE_GATED_R0434 | — | -O2 (fixed) | 4510b24ef1dbb283… | 417195 | 14 PASS / 0 FAIL |
| PMU_R0434_SET1 | -DAM_RESEARCH_PMU -DAM_RESEARCH_PMU_SET=1 | -O2 (fixed) | e286b2443531c921… | 419315 | 14 PASS / 0 FAIL |
| PMU_R0434_SET2 | -DAM_RESEARCH_PMU -DAM_RESEARCH_PMU_SET=2 | -O2 (fixed) | e6bdeeca4362ac2c… | 419299 | 14 PASS / 0 FAIL |
