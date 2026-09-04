| image | C/ASM flags | opt | kernel8.img sha256 | bytes | build checks |
|---|---|---|---|---|---|
| GATED_O3 | — | -O3 | 5c697ae54a60a1a3… | 473027 | 14 PASS / 0 FAIL |
| GATED_O3_MCPU | — | -O3 -mcpu=cortex-a72 | 39b1bc4d8ae5f4d7… | 476267 | 14 PASS / 0 FAIL |
| GATED_O2_LTO | — | -O2 -flto | fa8d49502d065cb7… | 417816 | 11 PASS / 3 FAIL |
| GATED_O3_MCPU_LTO | — | -O3 -mcpu=cortex-a72 -flto | be40d2603f070047… | 502840 | 11 PASS / 3 FAIL |
