# R0491 — Gate 2 blind review of the HAL / execution-boundary analysis

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied. The brief tells the reviewer
that R0454 is FROZEN and MERGED (`PLATFORM_OUTPUT_MILESTONE_STATE.md:83`),
because three earlier reviewers reported it "parked" from a stale row.

## Attempt 1 — verdict FAIL (on revision 1; 7 blocking, 10 conditions, 10 minor)

### Blocking, all confirmed and applied in revision 2

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the release's one "LIMITS" verdict — the HAL ends Denise's run at the line — is wrong: `den_flush` runs at `hpos == 0` inside `am_chipset_tick` whether or not a sink is attached; the ceiling is the machine model's | `am_chipset.c:10293–10294`; the ladder's `+hook = none = 135` | §0 and §3.2 rewritten: PRESERVED, ceiling model-side (ADR-0037 D5, ADR-0054 D1), carried to F/G as such |
| B-2 | the per-line sink is ADR-0044 D1/D2, not D5 (D5 is the mapping of units to columns) | ADR-0044 | corrected in §1 |
| B-3 | the field hook was described as the only input path; `ks_drain` polls UART0 every 32 steps and writes the models' queues | `main.c:1952–1962`, `kbd_input.c:43–78`, `:109–115` | B4 row rewritten; the two grains of input (queue at the drain, seam at the field) stated |
| B-4 | ADR-0034 D2 ratifies scanline-boundary visibility; the image ticks the models per field — a coarsening the release did not disclose | ADR-0034 `:131–133`; R0470 I-KB2 `:419`; `main.c:1263` | §3.5 added, classified Aminds-architectural |
| B-5 | `gov_prime` and `ks_field` cited at stale lines (1003, 2181) | `main.c:1014`, `:2192` | corrected |
| B-6 | the "≤ 1.4 %" bound on Denise's line ceiling was derived from a figure (busy_real) that does not shrink with a longer run | R0486 `:55` | bound withdrawn; stated as a machine-model question for F/G |
| B-7 | the D form as revision 1 shaped it (Core 0 joins the worker at the flush clock) contradicts the execution document's Sec. 6.1 "Core 0 never waits for a worker"; Sec. 10's scanline boundary tension unnamed | exec doc `:713–720`, `:1001–1007` | §4.3 rewritten as compute-or-adopt; both tensions named and handed to G/I |

### Conditions, all applied

C-1 the R0467 capture is dated 2026-09-17 (not "2026-09-19") — corrected
with the line range `:211–226`. C-2 the throttle wait is 123 → 100 (23
points), not 126 → 100. C-3 the storage stops: first commits 156–218 ms /
333 ms worst, later commits 2.7–4.1 ms — cited from the state file
`:211`, `:216`, `:217` instead of paraphrased. C-4 `TARGET_FILL` 2,304 is the
WHOLE output queue (ring + queued segments), and `drain` copies ring → DMA
segments — the audio row and §3.3 rewritten. C-5 "≈ 41 ms of slack" needs
the premise that nothing in the machine reads the mixed sample — stated,
and the slack named OUTPUT slack with no production slack at the sample.
C-6 the status line makes one mailbox round-trip per print
(`main.c:1696–1701`) and is ≈ 378 + 70 characters — B6 row rewritten.
C-7 the disk-select swap and the ADF read side were missing — B3/B7 rows
and the note under the table. C-8 `on_frame` at the wrap (`am_bus.c:184–186`)
is a boundary even though the shipped sink's is a no-op — B1′ row added.
C-9 ADR-0034 D2 is the input rule to cite, not D3 alone. C-10 [C]/[D] tags
were inflated on sentences that were inferences — retagged; [I] used for
the probe-needs-no-vectors inference.

### Minor, all applied

M-1 `boot.S:24–32` (not 24–31). M-2 R0485 §5's phrase is "decouple machine
time from wall time"; the loop row is §4's. M-3 the captures' `steps` are
per 1,000 frames — heavy 5,318 and KS screen 67,611 a frame given as
per-frame means with the capture line cited. M-4 R0486's input writes are
2.0–7.1 a frame on the demo (not "≈ 2"). M-5 1,280 stores a window line
with LACE clear, 640 woven — both stated. M-6 "Kickstart screen", not
"Workbench screen", for `chipdep_ks_screen`. M-7 the DMA → PWM path is
ADR-0056 D1/D2, not D4. M-8 "inside the exclusions" → the exclusion cited
(state file §5, brief §21). M-9 `am_bus.c:220–222` for the sample predicate.
M-10 the SMP measurement's minimum was overstated (a probe needs no vector
table) — restated as an [I] with the boot-path change as the real minimum.

Revision 2 committed for attempt 2.
