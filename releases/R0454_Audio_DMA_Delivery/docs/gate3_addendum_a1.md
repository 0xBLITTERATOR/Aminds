# R0454 — Gate 3 addendum: ADR-0056 Amendment A1 (2026-09-11)

**Model:** Opus 5, main session. This is an escalated release, so Gate 3 on
Opus satisfies the Gate Model Policy.
**Authority:** ADR-0056 Amendment A1, revision 2, RATIFIED by Francesco
2026-09-11 ("Ratifico e aspetto le nuove versioni per Pi"). Its A1.3 lists
the addendum's ten items.
**Branch:** `release/r0454-audio-dma-delivery`, from `2ff51412`.

## The ten items of A1.3

| # | item | where | done |
|---|---|---|---|
| 1 | F2's diff: `seen[]`/`t_seen[]`, the reset at the link, the first-sighting branch | `am_pwm_dma_rpi4.c/.h` | yes |
| 2 | the stale origin comments rewritten (the link's dsb is now the self-test's origin; rule 1's comment states A1's rule, margin and premises) | `am_pwm_dma_rpi4.c` | yes |
| 3 | comments on the two new fields; `t_link`'s comment names its remaining user (the self-test) | `am_pwm_dma_rpi4.h` | yes |
| 4 | `am_pwm_dma_chain_bind` initialises `seen[]` and `t_seen[]` | `am_pwm_dma_rpi4.c` | yes |
| 5 | the unit's "known conflict" classifier removed: any trip on a healthy schedule fails (T5, T5b, T5c, T11) | the unit | yes |
| 6 | T8(b) re-based on `t_seen`: the trip is in (96, 96 + 12] words after the sighting | the unit | yes |
| 7 | T8c, a late-entry stall case, with gaps of 0, 8, 97, 500 and 4,000 words: `STALL_HOLD`, sighting to trip in (96, 104] | the unit | yes |
| 8 | T8d, a later hold that is not re-fetched: `STALL_HOLD` | the unit | yes |
| 9 | the mutation set: M7 re-anchored; R0 (the ratified origin), Ma, Mb, Mc, Md added, plus Me (400 laps) | `mutate_pwm_dma_chain.py` | yes |
| 10 | T11's S ≤ 16 restriction lifted: S ∈ {4, 16, 64, 256}, with 12,000 calls at S = 256 | the unit | yes |

**T5c now asserts its own scenario.** It checks that H_6 was first sighted
more than three laps after its link (128 words), which is exactly where the
ratified origin tripped. So the case keeps discriminating between the two
origins.

## Results

All on Debian arm64, host gcc 14.2.0, and the cross toolchain
`arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf`.

### `test_pwm_dma_chain`

**1,205 checks, 0 failures.** It runs inside `verify` too.

- **T5:** 243 runs, 0 failing. 6,232,150 fresh pairs played exactly once
  and in order; the ratified rule stopped at 4,126,619 because it truncated
  18 runs. 173,540 late links and 118,634 starvation holds. D4's bound held
  at 32 hold pairs.
- **T5b:** 24 runs in the D8 regime, 0 trips.
- **T5c:** no trip. H_6 was first sighted 128 words after the link, and the
  engine played one lap of it, then C_7.
- **T8(b):** 8 words from link to sighting, 101 words from sighting to
  trip.
- **T8c:** the review's Appendix B figures, reproduced exactly:

  | gap before the first call (words) | link → sighting | sighting → trip | link → trip |
  |---|---|---|---|
  | 0 | 507 | 104 | 611 (5.5 ms) |
  | 8 | 515 | 104 | 619 |
  | 97 | 604 | 104 | 708 |
  | 500 | 1,007 | 104 | 1,111 |
  | 4,000 | 4,507 | 104 | 4,611 |

- **T8d:** caught as `stall-rule-1-hold` after 16 calls.
- **T11:** 30 of 30 runs re-initialised live, now including S = 64 and 256.
- **NC1–NC5:** each injected violation is still caught.

### The mutation set

**29 of 31 killed.** The two survivors are the equivalent pair already
documented in `gate4_host_result.md`: M1, which is subsumed by the N − 1
bound, and M14b, subsumed by the `first == 0` sentinel. Both are killed in
their combined forms.

| A1's mutants | first failure |
|---|---|
| R0: the ratified origin (the link's dsb) | a false trip in a legitimate run (N = 2, S = 256) |
| Ma: `t_seen` read before the position | a false trip (N = 2, S = 256) |
| Mb: `seen` not reset at the link | a false trip (N = 2, S = 1) |
| Mc: the sighting call judges | a false trip (N = 2, S = 1) |
| Md: the threshold at two laps | T8(b): 69 words after the sighting |
| Me: the threshold at 400 laps | T8(b): rule 1 did not trip |
| M7 (re-anchored): one lap | a false trip (N = 2, S = 1) |

### `verify`, the cross builds, the boot-image check

- **Host `verify`:** exit 0, 0 `[FAIL]` lines. The log also shows
  `sh: 0: getcwd() failed` lines between the R0001 and R0002 suites. They
  are shell noise and have no bearing on any result.
- **Cross build, default:** `kernel8.img` 542,202 B, 16 B more than the
  pre-A1 542,186 B. The only warnings are the four known
  `freestanding.c:113` ones.
- **Cross build, profile:** 540,324 B, 32 B more than 540,292 B. The same
  four warnings.
- **`check_rpi4_boot_image.sh`:** 19 PASS and 0 FAIL, in both builds.

## F2's status

**Resolved by A1 in the code.** The register row stays open until the
target reading on the A1 build (boots 3 and 4 of the next session), then
closes at Gate 5.

## The images for the target session

These are built from a scratch merge in the integration order R0449 →
R0456 → R0454 (with A1), applying `gate3_notes.md`'s integration notes.
Both images come from **the same merged tree**:
- the Kickstart image, configured with the ROM read in place;
- the R-PO image, the default configuration without the ROM.

**Why the R-PO image changed composition.** The pre-A1 R-PO image was built
from this branch alone, so it lacked R0456's per-field clean. That clean is
on the paced path, so a D8.6 capacity read on that image could not carry
over to the integrated image (A1.3). The new R-PO image is the
configuration that ships.

**The staged images** (2026-09-11). They are staged in
`~/aminds-target-images/`, never committed and never pushed. The scratch
merge is local commit `c67917b8`, never pushed. It carries the
integration-note resolutions: the check script keeps both clauses;
`main.c`'s two hunks; `am_audio_rpi4_init(&g_audio, g_dma_mask)` in the
Kickstart stage; `run_end()` at each 5 s status instant; `print_d8_line("[R0454 KS]")`
after the status line's health fields.

| image | configuration | size | sha256 | cross check |
|---|---|---|---|---|
| `kernel8-r0454a1-ks.img` | the Kickstart ROM read in place, from a build directory outside every git work tree (CMake: "allowed"; ROM 262,144 B, `ee05862d…13ca53`) | 798,824 B | `655a7d0eef3bcbe16328607100708f3d82ce536b09e91dd294b26aa4f428f6c8` | 20 PASS, 0 FAIL |
| `kernel8-r0454a1-rpo.img` | default, no ROM | 542,744 B | `6996d5c44f8c0c873060d88970d7b6ea9917d93237fc732e437ba9db2d5a2af2` | 20 PASS, 0 FAIL |

Both builds show only the four known `freestanding.c:113` warnings. The
pre-A1 images are renamed `kernel8-r0454-{ks,rpo}-preA1-SUPERSEDED.img`.
