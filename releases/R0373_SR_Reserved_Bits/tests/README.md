# R0373 — Tests

- `test_cpu_move_sr.c` — +3: `$FFFF` lands as `$A71F`; `$A71F` survives
  untouched, so the mask removes nothing that exists; and `$275A` reads
  back as `$271A`, the exact value real hardware returned in the
  upstream report.
- `test_cpu_rtr.c` — +1: a stacked CCR of `$FF` restores `$1F`, with the
  system byte untouched.
- `test_cpu_move_ccr.c` — one §24.2 redefinition, named in the release
  document.
- `tests/mcl68/mcl68_run.c` — eight MOVE-from-SR checks quarantined,
  each carrying the upstream issue citation.
