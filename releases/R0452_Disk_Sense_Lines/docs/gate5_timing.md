# R0452 — Gate 5: the real-time measurement owed by a chipset release (2026-09-10)

Host, `am68k_timed_check`, Release `-O3 -flto`, interleaved ×7 in one run,
identical guest workload (MEASURED ON the aarch64 host; A72 TO VERIFY):

| guest | base (main `f727d5a5`) | merged (`4aa494d7`, + R0452) | speed |
|---|---|---|---|
| busy_real | 4.6787–4.6922 s (three runs) | 4.7141–4.7249 s | −0.6 … −0.8 % |
| rulez (timed) | 1.8337–1.8423 s | 1.8749–1.8788 s | −1.9 … −2.3 % |

The distributions do not overlap: the delta is real on this host. **Its
cause is layout, not executed code** — established, not assumed:
1. the new code never runs in these guests: a counting build records **0**
   calls of `am_chipset_disk_sense` in both (neither reads CIA-A PRA);
2. moving the call into a `noinline, cold` helper leaves the delta
   (−0.56 % / −2.17 %), and so does placing all three new functions in the
   cold section (−0.83 % / −2.25 %);
3. `nm` sizes of the functions change by +236 bytes in total, while LTO
   re-partitions the CPU's ~1000 instruction handlers (their `lto_priv`
   suffixes move) — a different code layout of the hot interpreter;
4. text size does not track the time (the cold variant is 3.8 KB larger
   than base, the merged one 12.4 KB, both equally slower).

This is the same class of effect the R0446 bisection met (±1 % from
inlining/partitioning); its sign on the A72, with a different cache, is
not predictable from the host. **Disposition:** R0452 ships (its code is
correct and never on these guests' path); the A72 reading is taken in
R0449's single target session by ONE extra ordinary boot of the main image
built without the ROM (R-PO stage): the `none` ratio on busy_real against
the R0446 second reading's spike value (135) — pre-declared: ≥ 134 = no
A72 regression for R0450 + R0452 + R0453 together; < 134 opens the layout
residual's investigation before any further chipset release. **Register:**
a residual "host timing moves ±2 % from LTO layout shifts caused by code
that never executes" — owner: a build-reproducibility release (pinning the
layout: `-flto-partition`, function ordering, alignment); trigger: an A72
reading below the pre-declared value, or a host delta > 2 % on a release
whose new code is not on the measured path.
