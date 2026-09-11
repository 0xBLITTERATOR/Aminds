# R0454 — host checks

*Added 2026-09-11 by R0455 (Documentary Consistency) to complete this folder's Manifest §30.2 structure. Filled at Gate 3, 2026-09-11.*

- `test_pwm_dma_chain.c` — the adversarial unit of the DMA chain logic
  (ADR-0056 D4/D5/D7). It compiles the shipped `src/hal/rpi4/am_pwm_dma_rpi4.c`
  and drives its part 1 against a simulated engine, which fetches CBs from a
  simulated DRAM at every transfer start, and a simulated cache, where a store
  becomes visible only at its clean or an earlier random eviction. It is
  registered in `CMakeLists.txt` and runs in `verify`. It reports ADR-0056 D7
  rule 1's known conflict (`../docs/gate3_notes.md` F2) as classified, never
  as a pass.
- `mutate_pwm_dma_chain.py` — the mutation set run at Gate 4, outside
  `verify`: `python3 mutate_pwm_dma_chain.py <worktree> <scratch-dir>`.
  Results are in `../docs/gate4_host_result.md`.
- The boot-image clause lives in `tools/check_rpi4_boot_image.sh`: no
  `uart0_` and no mailbox call in `am_audio_rpi4.c` or `am_pwm_dma_rpi4.c`.
