# R0454 — Gate 4, host (2026-09-11)

**Model:** Opus 5. **Branch:** `release/r0454-audio-dma-delivery`. The
implementation is `fc55e76e` and the ADR annotations are `588f9f42`, on
`origin/main` `d3e9fa81`. **Host:** Debian arm64, gcc 14.2.0. **Cross
toolchain:** `arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf`.

## Verdict

Every host check passes, with **one reported conflict that is not a pass**
(`gate3_notes.md` F2): ADR-0056 D7 rule 1 as ratified false-trips on D4's
legitimate late-entry path. The unit classifies all 19 such trips and has
0 unclassified. The amendment is Francesco's decision, before Gate 5.

## Results

| check | reading | verdict |
|---|---|---|
| Host `verify` (default configuration) | exit 0; **172 commands** (main: 171; +1 = `test_pwm_dma_chain`); 0 `[FAIL]` lines | PASS |
| `test_pwm_dma_chain` | 1,128 checks, 0 failures, 11.3 s in the default build. Warning-free at `-O3 -DNDEBUG` too (R0448's Release rule) | PASS + reported conflict |
| Cross build, default | `kernel8.img` **542,186 B** (main 530,752; +11,434). Warnings: the four known `freestanding.c:113` only | PASS |
| Cross build, profile (`-DAMINDS_ENGINE_PROFILE=ON`) | **540,292 B** (main 532,828; +7,464). The same four warnings only | PASS |
| `check_rpi4_boot_image.sh`, default and profile | 19 PASS each, 0 FAIL, the new clause included (4 new PASS lines) | PASS |
| The new clause, mutation run (scratch mirror of the tree) | `uart0_puts` in `am_audio_rpi4.c`: FAIL. `uart0_putc` in `am_pwm_dma_rpi4.c`: FAIL. `am_fb_rpi4_query_dma_mask` in `am_audio_rpi4.c`: FAIL. `mbox_call` in `am_pwm_dma_rpi4.c`: FAIL. A comment naming all three: PASS. Mirror restored byte-identical | PASS (the clause bites; comments ignored) |
| Chain-logic mutation run (`tests/host/mutate_pwm_dma_chain.py`) | **23 of 25 killed.** The 2 survivors are equivalent: M1 (free rule `<` → `<=`) is subsumed by the N − 1 bound, and killed once that bound is relaxed (M1+M20). M14b (zero guard dropped) is subsumed by the `first == 0` sentinel, and killed together with M14 | PASS |
| Storage | `g_store` 18,624 B at 0x0010C000 (64-aligned, below 1 GB); `g_chain` 304 B | PASS |

### The unit's own figures (default build)

- **T5, the campaign.**
  - 243 runs, 0 failing: 965,462 segments appended and 4,126,619 fresh pairs
    played exactly once, in order.
  - 114,251 starvation holds and 166,636 late links.
  - The maximum number of hold pairs after a visible re-link was **32**
    (the bound is 32).
  - The races named in ADR-0056's Consequences were exercised: C_tail
    fetched with its link not yet visible 78,526 times; a hold fetched
    racing its re-link 265,167 times.
  - 8,275 D6 reads were checked against the truth, 196 of them across a
    boundary with a retry.
  - **Known conflict:** 18 trips, all at S = 256, all classified.
- **T5b, the D8 regime.** 24 runs, N = 8, S ∈ {64, 256}: 0 trips,
  `min_fresh` ≥ 1, no starvation hold.
- **T5c.** The conflict's second path, deterministic: a trip 1.15 ms after
  the link with D8's counters clean. Classified.
- **T6.** N = 2: 40 runs, 57,218 appends through two slots.
- **T11.** 30 of 30 re-init-while-live runs, 6 of them through the arm
  alone, played exactly once and in order.
- **NC1–NC5.** Each injected violation was caught: a rewritten reachable
  hold, a link before its publish, a skipped pair, an R1 break, and a store
  to a reachable buffer.

### The mutation set, one line each

| mutant | first failure |
|---|---|
| M2 the publish barrier removed | a store to a reachable line |
| M3 H_tail not linked | the links never became visible (T3) |
| M4 C_tail not linked | the D4 "both places" invariant |
| M5 the segment data not cleaned | a store to a reachable line |
| M6 h_k from the first pair | R1 broken |
| M7 rule 1 at one lap | an unclassified false trip |
| M8 rule 2 removed | rule 2 did not trip (T8a) |
| M9 rule 2 in holds (N-2 undone) | T2: the prefill's self-linked `H_init` false-trips rule 2 (T2's combined check reports it as "appends 0, state not PREFILL") |
| M10 no prefill gate | a link before prefill-ready (T2) |
| M11 CS.ERROR ignored | T7 |
| M12 unknown `CONBLK_AD` ignored | T9 |
| M13 the re-fetch self-test never fails | the unit hangs (timeout) |
| M14 the pacing test counts 0 | the no-DREQ engine passes (T10) |
| M15 the arm does not stop a live engine | a store to a reachable line (T11, arm alone) |
| M16 the fallback does not quiesce | T7 |
| M17 the fallback not sticky | R1 broken after a re-arm |
| M18 D6 without the retry | a D6 read off by a segment |
| M19 D6 remainder in a hold | a D6 read off |
| M20 queue cap N | T2's count |
| M21 the time read after the position (F1) | the re-fetch false trip |
| M1+M20, M14+M14b | killed (see above) |

## Images staged for the target session

Staged in `~/aminds-target-images/`; never committed, never pushed.

| image | built from | size | sha256 |
|---|---|---|---|
| `kernel8-r0454-rpo.img` | this branch's default image, a clean rebuild at `588f9f42` (identical to the pre-commit build) | **542,186 B** | `92d0ae65eb1d90ffa65033cd0173389eea49f8f700674aa0aa5114a3d0f0091f` |
| `kernel8-r0454-ks.img` | scratch merge of `release/r0449-kickstart-cold-start` `e263ef84`, `release/r0456-presentation-coherency` `77160568` and this branch `588f9f42`, with the resolutions in `gate3_notes.md` (Integration notes). Configured in `build-rpi4-kickstart/` with `-DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`; CMake read the ROM in place: 262,144 B, sha256 `ee05862d…13ca53`. Four known warnings; cross check 20 PASS, 0 FAIL (R0456's clause and R0454's included) | **798,232 B** | `2d28004ed08fe184499c5085a6b364e6366e9eb07ac10a4143f33cae7b27cab1` |

Both images carry D7 rule 1 **as ratified** (F2).

## Not done here (by rule)

- Bare-Metal Target Validation is Francesco's (D8.1–D8.10; the list
  closes `gate3_notes.md`).
- Freeze is Gate 5, a separate step.
