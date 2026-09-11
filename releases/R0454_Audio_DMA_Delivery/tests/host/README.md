# R0454 — host checks

*Added 2026-09-11 by R0455 (Documentary Consistency) to complete this folder's Manifest §30.2 structure. Filled at Gate 3, 2026-09-11.*

- `test_pwm_dma_chain.c` — the adversarial unit of the DMA chain logic
  (ADR-0056 D4/D5/D7). It compiles the shipped `src/hal/rpi4/am_pwm_dma_rpi4.c`
  and drives its part 1 against a simulated engine, which fetches CBs from a
  simulated DRAM at every transfer start, and a simulated cache, where a store
  becomes visible only at its clean or an earlier random eviction. It is
  registered in `CMakeLists.txt` and runs in `verify`. Since ADR-0056
  Amendment A1 (`../docs/gate3_addendum_a1.md`) any watchdog trip on a
  healthy schedule fails; T8, T8c and T8d check that genuine stalls are
  still caught.
- `mutate_pwm_dma_chain.py` — the mutation set run at Gate 4, outside
  `verify`: `python3 mutate_pwm_dma_chain.py <worktree> <scratch-dir>`.
  Results are in `../docs/gate4_host_result.md`.
- The boot-image clause lives in `tools/check_rpi4_boot_image.sh`: no
  `uart0_` and no mailbox call in `am_audio_rpi4.c` or `am_pwm_dma_rpi4.c`.
