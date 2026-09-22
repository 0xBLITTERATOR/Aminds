# R0484 — per-step hash equivalence, old Denise vs new

`tools/research/run_guest_hash.c` (research tool, not in CMake), built twice at
`-O3` against the same nine model files and either `am_chipset.c` as committed
at `3fa20137` (old) or this release's (new). The fold, after EVERY machine
step: Paula's state as in R0481, INTREQ, the PC, the colour clock, and now
Denise's `den_sr[6]`, `den_hist[6]`, `den_sr_left`, `den_out`, `den_hold`,
`den_units`, `den_done_units`, `den_pf_quiet`, `den_spr_quiet`, `clxdat`, the
line being built (`den_line`, `den_code`, `den_spr` up to `den_units`) and the
finished line's colours (up to `den_done_units`).

## Capricorn One (Cydonia), 10,300 frames

```
frame  1000  steps   14541019  hash 5079278acc7a1305
frame  2000  steps   21951208  hash cb1fc3d52186dc10
frame  3000  steps   28668784  hash 364126010f9157c6
frame  4000  steps   33356276  hash 1cf9612dc09ccd0c
frame  5000  steps   35647348  hash c696787787d89bab
frame  6000  steps   45296966  hash e31e1e2bff777aae
frame  7000  steps   52114666  hash b34ab31ea14a7372
frame  8000  steps   58618071  hash b23418a1402d5fa8
frame  9000  steps   65232443  hash 104d01f8f4112937
frame 10000  steps   70861611  hash d3fafce5be02477d
FINAL frame 10300 steps 72491777 cck 729655258 hash 8ede5fcbc7577a6a
```

`diff` of the two outputs: **empty**. The step count equals R0481's for the
same frames, which is the identical-workload check.

## Workbench 1.3, `Wb13_1.adf`

3,000 frames from power-on with the diskette inserted — Kickstart 1.3's own
hires two-plane screen (`bplcon0=$A302`) and the DOS boot from disk, which is
the HIRES case the demo never enters. Both builds with the incremental fold:

```
frame  1000  steps   48831778  hash bb0f0ce91ea25de6
frame  2000  steps  104826840  hash 28742565265ed2c2
frame  3000  steps  156477584  hash 661d604a80b2bbe5
FINAL frame 3000 steps 156477584 cck 212472108 hash 661d604a80b2bbe5
```

`diff`: **empty**. 156,477,584 steps, 212,472,108 colour clocks.

## A note on the tool

The first Workbench run folded the whole line being built at every step and
did not reach frame 1,000 in eight minutes: Workbench idles at ~4 colour clocks
per step, so the fold was O(periods × steps). The tool now folds each emitted
period exactly once, at the first step boundary after it exists (the demo's
hash under the incremental fold is `b801d208b5ce5399`, different from the
full fold's by construction and identical between builds — the demo was
compared under the full fold first, as recorded above).
