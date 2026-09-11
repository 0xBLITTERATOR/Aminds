# R0457 — host checks

- `tests/check_vecmem_wraps.sh` (in `verify`): the flat-memory harness wraps every `am_memory_*` accessor `am_cpu.c` calls.
- `test_mcl68_suite` (in `verify`): a reached `$FFFF` word is now a FAIL.
- The reference corpus and the frame sweep are run outside `verify` (`tools/fetch_vectors.sh`, `tools/frame_sweep.sh`); results in the release document.
