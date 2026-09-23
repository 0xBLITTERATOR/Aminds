# R0497 — the bench image's short path: bring-up stages built out by default

Specification, Gate 1. Authority: Manifest → this release → this spec →
the checks → the implementation. Instruction: Francesco, 2026-09-24 —
*"dal prossimo test riduci al minimo le evidenze di boot (stampe, colori,
scale, cavalcata delle valchirie, etc..), per contenere i tempi dei test su
RPi4."* Governing: ADR-0057 D2 (every image announces its name), ADR-0056
D1/D8 (the DMA mask once per boot; the run-end snapshot), ADR-0059 D3 item 2
(the storage driver's wait hook feeds the audio), R0447 C-AO-R1 (the
framebuffer's wait hook), R0453 (the UART's).

## 1. What a bench image printed and ran before this release

Banner → [BOOT] 1–8 → R0374's register/timing/expected tables → R0375's
timed guest (38 s of Amiga time, ≈ 11.4 s wall) and its PMU block →
R0436's colour bands → R0438's 3 s tone and D5/D8 blocks → R0447's 10 s
scale and D8 block → R0459's 30 s music and D8 block → the Kickstart stage.
About 55 s of wall time and ≈ 90 lines before the ROM's first instruction,
re-proving on every sitting what their releases proved and froze.

## 2. The decision

One CMake option, `AMINDS_BRINGUP_STAGES` (default **OFF**), in
`src/hal/rpi4/CMakeLists.txt`:

- **OFF (the bench image):** banner (now carrying `stages=off`), [BOOT]
  1–8, **R0374's verdict line only** (its tables print only on a
  MISMATCH, where the diagnosis needs them), the machine shut down, the
  **short path** — framebuffer init, the firmware DMA-mask query, audio
  init, the four hooks installed, one line — then the stage the image was
  built for (Kickstart, or the R-PO ladder).
- **ON:** the 2026-09-23 boot exactly (banner `stages=on`), for the
  occasions that need the bring-up evidence again.

A build option, never a runtime switch: the banner says which image
booted (ADR-0057 D2's reason).

## 3. What the short path must carry — the dependencies the stages hid

Read from `main.c` before cutting anything:

1. `am_machine_shutdown` before the stage (R0375's line, kept
   unconditional): `guest_run_kickstart` and the R-PO runs call
   `am_machine_init` themselves and fail on an initialised machine.
2. **The DMA channel mask** (`am_fb_rpi4_query_dma_mask`), queried once
   per boot inside R0438's stage — now queried on the short path, after a
   framebuffer init (the mailbox path the stage used).
3. **The wait hooks** — the framebuffer's (R0447), the UART's (R0453), the
   storage driver's (R0463, ADR-0059 D3 item 2) and the run-end snapshot
   (R0454) — installed inside R0438's stage. Without them the Kickstart
   stage starves the PWM FIFO on every mailbox wait, print and card
   transfer. Factored into **one** function, `install_wait_hooks()`,
   called from R0438's stage and from the short path; the boot-image
   check's clause "the storage driver's wait hook is installed and feeds
   the audio drain" keeps counting exactly one installation site.
4. The audio device's init (the Kickstart stage re-inits it; done on the
   short path too so the hooks have a live device, as R0438's stage did).

Helpers only the stages call (`print_pmu_reading`, `print_health`) are
marked `AM_R0497_STAGE_HELPER` (`__attribute__((unused))`) rather than
gated, so the code is one text for both images.

## 4. What does not change

The stages' code (moved nothing, changed nothing inside them); the
Kickstart stage; the R-PO stage; the status line; `AMINDS_NO_MUSIC` (R0460
C5) keeps its meaning inside `stages=on`; the boot-image check
(`tools/check_rpi4_boot_image.sh`) and the Pi 4 `verify` target, which
must pass on BOTH images.

## 5. Acceptance

- Both images build: `stages=off` (bench) and `stages=on`; the banner
  carries the flag; Pi 4 `verify` 40 PASS / 0 FAIL on each.
- Host `verify` unchanged (rc 0).
- Board (Francesco, in the next sitting he does anyway): the bench image
  boots to Workbench with no stage between the banner and the ROM; the
  audio through Workbench and the demo is as it was with `r0496-bench`
  (the hooks are installed — `fifo_empty_drains=0` on the status lines
  is the check).
