# Performance evaluation — the two benchmarks Francesco set on 2026-09-21

**Research (Roadmap §6): no Gates, no Freeze.** It decides nothing; it measures,
so that the releases it points at start from numbers instead of guesses.

**The benchmarks, in his words:** *"il nostro benchmark è il 100% fisso sulla
demo e il 100% fisso dopo la scrittura su disco."*

## 0. The instrument, and why its numbers may be trusted

`tools/research/run_guest_perf.c` boots the real Kickstart with the demo on the
**host** machine model and prints the host time of every 250-frame window (5 s
of Amiga time). The workload is deterministic, so two builds are compared **at
identical guest workload** — the standing measurement rule.

The host is Apple Silicon, so **absolute times do not transfer** to a
Cortex-A72. **Relative ones do, and that was checked rather than assumed**
against the `ratio=` the board printed for the same frames:

| demo phase (frames) | board `ratio` | board capacity | host ms / window | board÷host |
|---|---|---|---|---|
| 9250–10250, `bplcon0=$2000` | 87–89 | 0.87× | 1,145 | 5.0 |
| 10250–11750, `$6400` | 98–99 | 0.985× | 935 | 5.4 |
| 13000–14250, `$4000` | 114 (catch-up) | 1.14× | 815 | 5.4 |
| 15500+, `$4400`, raster wait | 96–97 | 0.965× | 975 | 5.3 |

The factor is steady at ~5.2, and the board's own PMU says why it should be:
`ipc=1.90`, `l1i_miss=0`, `l1d_miss=0` — pure compute inside L1.

**The target follows from it:** for the board to hold 100 % with RTF-3's 1.15×
margin, a window must cost at most ~**830 ms on the host**. The heaviest phase
costs 1,145. **The gap is −28 % to reach 1.0× and −40 % to reach 1.15×.**

## 1. Benchmark 1 — the demo at a fixed 100 %

### Where the time goes (gprof, heaviest phase, 63.7 M colour clocks)

| subsystem | share of attributed time |
|---|---|
| **Paula audio** (`aud_arc`, `aud_tick`, `aud_napnav`, `aud_requiet`) | **~24 %** |
| **Denise** (`den_tick`, `den_shift_cck`, `den_emit`, `den_collide`) | ~21 % |
| **Blitter**, line mode (`blt_line_pixel`, `blt_area_word`, `blt_tick`) | ~14 % |
| bitplane DMA (`bpl_tick`) | ~6 % |
| chipset frame (`am_chipset_tick`, `enter_one_cck`, `current_line_length`) | ~7 % |
| serial (`ser_tick`) | ~3 % |
| the 68000 itself | **barely visible** |

*(CORRECTED 2026-09-21, the same day: this table first carried a "calls per
colour clock" column, and the text called the serial port "ticked six times per
colour clock". **Both were a misreading of gprof.** `moncontrol()` restricts the
TIME SAMPLES to the profiled window, but the CALL COUNTS cover the whole run, so
dividing them by the window's colour clocks was meaningless. `ser_tick` already
has a quiet fast path; its ~3 % is the residue of the call and its test. The
shares above are sample-based and stand.)*

**The CPU is not the problem and neither is the demo's arithmetic** (R-PERF3
already showed it mostly polls). **The cost is per-colour-clock bookkeeping in
subsystems whose state changes far less often than once per colour clock.**

### The dominant lever, measured rather than estimated

`aud_tick` runs every colour clock and, for every channel that is not quiet,
calls `aud_arc` and `aud_requiet` — although a channel's state changes only when
its period expires (every ≥ 124 colour clocks) or at its DMA slot. The existing
`aud_quiet` shortcut covers only SILENT channels; the demo has all four on.

**Knock-out bound** (scratch copy, per-cck arc skipped, DMA slot kept):

| | host ms / window, frames 9250–10250 | steps / window |
|---|---|---|
| baseline | **1,137** | 1,331,404 |
| audio arc knocked out | **796** | 1,344,319 |

**−30 %.** It is an upper bound and slightly overstated — with no audio
interrupts the guest does ~1 % less work — but an event-scheduled arc keeps
almost all of it, since what remains is one evaluation per period expiry
instead of one per colour clock.

**On the board: 796 × 5.0 ≈ 4,000 ms per window → the WORST phase goes from
0.87× to about 1.25×.** One change clears benchmark 1 for this demo, with margin.

### Candidates, in the order the evidence ranks them

| # | candidate | bound | risk | note |
|---|---|---|---|---|
| **P1** | **event-scheduled Paula audio** — evaluate a channel at its period expiry and its DMA slot, not every colour clock | **−30 %** measured | medium: must be **bit-identical**; the audio suite and a state-hash run at identical workload are the proof | the **R0467 pattern** (the drive went from per-cck to event-sampled the same way, under an ADR amendment with its own Gate 2) |
| P2 | ~~event-scheduled serial~~ | ~−3 % at most | — | **withdrawn**: `ser_tick` already returns at once when quiet; the "six calls per colour clock" was a misreading of gprof's whole-run call counts |
| P3 | Denise batching | ~−15 % plausible, **unmeasured** | **high** — mid-line Copper writes make per-line batching subtle | only if P1 proves insufficient on heavier software |
| P4 | blitter line mode | unmeasured | medium | 6.8 helper calls per colour clock suggests per-pixel call overhead |
| — | R-PERF2, the governor's catch-up bound | removes the LURCH, not the deficit | low | becomes nearly moot for this demo once P1 lands, still right as robustness |

**Recommendation: P1 alone, then re-measure.** Not P1–P4 together — the standing
rule is to go straight to the target configuration, and P1's bound already
clears the benchmark.

## 2. Benchmark 2 — a fixed 100 % after a disk write

### What a commit costs today, accounted for to the millisecond

The board printed `stop=35385us bytes=512 runs=2`. A host count of the block
operations behind **one single-sector commit** gives **25 reads + 2 writes**, and
R0466 measured this card at 461 µs per read and 3,285 µs per isolated write:

| component | cost | why it is there |
|---|---|---|
| 25 block reads | ~11.5 ms | mount, the `/aminds/disks` walk, guard 2, the FAT walk for `f_lseek` — **repeated at every commit** |
| 2 block writes | ~6.6 ms | the data sector, and a directory entry **whose contents cannot have changed** (in-place write, size constant) |
| the `storage: written … sha256=…` line | **~15 ms** | ~170 bytes at 115200 8N1, **with the machine stopped** |
| SHA-256 | a few ms | recomputed over the **whole 880 KB image** for a 512-byte write |
| **total** | **~35 ms** ✓ | matches the measured stop |

Add the `[R0480] write-through` announcement (~4.5 ms, outside `stop=`), and the
periodic backstop that fired anyway: **`stop=355629us bytes=901120`**, 355 ms to
rewrite an image write-through had already made current (A2-W1).

### Candidates

| # | candidate | effect | note |
|---|---|---|---|
| **W1** | **write the changed sectors by LBA, through the sector map recorded at load** — no FatFs call per commit | 25 reads → **0**, 2 writes → **1** | the map (`g.sectors[]`) already exists and IS guard 2's whitelist; an in-place write changes neither the FAT nor the directory |
| **W2** | **no UART line per commit** — counters on the 5-second status line instead (`wt_commits`, `wt_sectors`, `wt_failures` already exist) | **−15 to −20 ms** | the same "instrument measuring itself" cost that explains `lead_min5_us` |
| **W3** | no whole-image SHA-256 per commit | a few ms | it proves nothing about a 512-byte write |
| **W4** | **retire the periodic backstop** | −355 ms per occurrence | A2.4 kept it deliberately; it is now measured as pure waste |
| **W5** | do not re-anchor after a SHORT stop — let the absolute deadline absorb it | `ratio` reads exactly 100 | needs headroom, which P1 provides; consistent with R-PERF2's bound |

**With W1–W3 a commit is one block write: ~3.3 ms, a tenth of today's**, and
well inside both the 41 ms audio queue and one field's slack.

## 3. What is Francesco's

- **P1** amends the audio model's tick contract → an ADR amendment with a blind
  Gate 2, on R0467's precedent. His ratification at Gate 2.
- **W1 and W4** amend ADR-0059 Amendment A2 (decision 4 routes write-through
  through FatFs; A2.4 keeps the backstop). His ratification.
- **W2, W3, W5** are HAL-side and carry no ratified text.


## 4. Addendum, 2026-09-22 — after R0481, re-profiled and re-bounded

**The profile moved, as it should.** With the countdown fast path in, Paula is
down to ~4 %. The heaviest phase now costs **870 ms** per window on the host
(was 1,140); the target for 1.0× on the board is ~830 and for 1.15× ~720.

| subsystem (heaviest phase, after R0481) | share |
|---|---|
| **Denise** — `den_tick`, `den_shift_cck`, `den_emit`, `den_collide`, and the 7.9 % gprof mis-attributes to `blt_line_pixel` (its call graph shows 342 M of those "calls" from `den_tick`, which never calls the blitter: an `-O3` symbol fold) | **~33 %** |
| bitplane DMA (`bpl_tick`) | ~6 % |
| blitter proper (`blt_tick`, `blt_area_word`, `blt_build_sequence`) | ~8 % |
| Paula | ~4 % |
| chipset frame, bus, CPU | the rest, diffuse |

**Two bounds measured, one of them negative.**

- **Skipping Denise's per-pixel path outside the display window** — the
  obvious next "fast path" — costs **+30 %** (1,130 vs 870 ms), not less. The
  substitute (`den_emit_run` for four pixels) does more per call than the four
  `den_emit`s it replaces. **The per-pixel path is already cheap; Denise's cost
  is the sheer count, not waste per pixel.** Denise is already deferred and
  run-batched (ADR-0054) with a quiet-run lane; on a demo with four planes and
  live sprites the lane never engages, and it should not.
- **`ser_tick` at "six calls per colour clock"** and the "calls per cck" column
  of §1 were misreadings of gprof: `moncontrol()` windows the samples, not the
  call counts. Withdrawn.

**What this leaves for benchmark 1.** R0481 closed about two thirds of the gap
(87 → 95 on the board). What remains is Denise's per-pixel cost times its
count — a micro-optimisation of a ratified unit whose bit-exactness must be
proved per step, on the pattern R0481 used (the per-step hash). It is a day's
release, not an hour's, and it starts from `den_tick`'s inner loop with the
profiler, not from a guess. **Not started here.**

*(2026-09-22, later the same day: **started, as R0484.** The line profile put
a third of Denise in `den_shift_cck`'s six-plane push loop; rewritten with the
same state after every clock, proved by oracle, by 231 k forced cases and by a
per-step hash over the demo. Heaviest phase **−5.7 %** on the host, projected
95 → ~100 on the board — on the benchmark, no margin. The lores pair repeat
was measured at a further −1.9 % and not taken. After it Denise is 28 % and its
cost has no single hot line left; the next step is structural. Record:
`releases/R0484_Denise_Serializer_Step/`.)*
