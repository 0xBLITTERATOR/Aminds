# Denise cost — findings

## §1 — Where the cost is inside Denise (host, 2026-09-09)

**Environment:** `MEASURED ON QEMU/M1`, gprof, `-O2 -pg -g -fno-omit-frame-pointer`
(no LTO). Denise functions marked `__attribute__((noipa))` so each keeps a
plain symbol (see §2 for why `noinline` was not enough). Workloads: the frozen
busy guest and the representative `busy_real` (landed on main this morning),
both 134,784,170 CCK. Collision is the shipped R0443 LUT.

| function | self % (busy_real) | self % (busy) | calls | reading |
|---|---:|---:|---:|---|
| **`den_tick` own body** | **27.35** | **25.81** | 135,031,661 (1/CCK) | the per-CCK core: six-plane serialiser shift, `den_hist`, priority resolution, the hold, the four-period emit — with every callee separated out |
| `am_chipset_tick` (rest, inlined) | 19.60 | 19.22 | 134,784,170 | bpl/cop/aud/cia glue |
| `den_colour` | 6.09 | 5.81 | ~312M | colour/code lookup — partly per-call overhead |
| `den_collide` | 5.09 | 5.36 | 539,136,680 (4/CCK) | the LUT; **this % is instrumentation overhead** (mcount + a forced call ×539M) — the target measured it net ~0 |
| `den_sprites` | 4.98 | 7.60 | 539,136,680 (4/CCK) | sprite mux — partly per-call overhead |
| `den_load` | 0.00 | 0.11 | 9,743,360 | bitplane load, negligible |
| `den_collide_rebuild` | 0.00 | 0.00 | **2** | init + reset only — confirms the eager rebuild fires exactly as designed |

**Conclusions.**
1. **Denise's cost is concentrated in `den_tick`'s own per-CCK body (~27%)**,
   not in the callees. Colour + sprites together are ~11% and part of that is
   the forced-call overhead of this measurement. This is the research's target.
2. **It is largely content-independent:** busy (uniform) and busy_real
   (non-uniform) give den_tick 25.8% vs 27.4%. The serialiser shifts every CCK
   regardless of the bits; F-2's "the uniform guest understates a real bitmap"
   applied to collision (now free) and the colour shortcut, not to the
   serialiser body.
3. Denise total ≈ 43% here, consistent with the A72's ~40% (`den` classes,
   Boot 2/3). The host split is therefore a usable map of the target.
4. Caveat (standing): per-call gprof overhead inflates the billion-call callees;
   treat `den_colour`/`den_sprites` as *at most* ~5-6% each, and `den_tick`'s
   ~27% as the robust figure (one call per CCK, the same call rate the shipped
   build has).

## §2 — Method lesson: `noinline` is not enough for gprof; use `noipa`

A first pass with `__attribute__((noinline))` produced a nonsensical profile:
`den_collide_rebuild` at ~45% with 135,031,663 calls, and `den_tick`,
`den_colour`, `den_sprites` absent. `nm` showed why: GCC honoured `noinline` but
emitted **IPA clones** (`den_tick.isra.0`, `den_colour.constprop.0`,
`den_sprites.constprop.0`); gprof did not index those local clone symbols, so
every address between `den_collide_rebuild` (0xdbe0) and the next symbol it knew
(`am_chipset_tick`, 0x11280) was attributed to `den_collide_rebuild`. The 135M
"calls" were den_tick's. (A rebuild really running 135M times would take minutes
per run — 37 cycles/call was the tell; the 2-call figure after the fix is the
truth.) **`__attribute__((noipa))`** forbids inlining *and* cloning, yields plain
symbols, and gives the table above. Recorded so the next profile does not
repeat it — the same family of instrumentation artifact that inflated
`den_collide` to "~50%" earlier in this campaign.

## §3 — Dependency analysis for S2/S3 (from the source, 2026-09-09)

**Per-CCK Denise INPUTS** (what `den_tick`/`den_colour`/`den_sprites` read each
colour clock): `bplcon0` (HIRES, BPU), `bplcon1` (PF1H/PF2H scroll), `diwstrt`/
`diwstop` (the window, recomputed EVERY CCK — C-DN1), `den_color[32]`, `clxcon`,
the sprite registers/state, `den_pf_quiet`; and the bitplane data itself —
`den_sr[6]`/`den_sr_left` loaded by `den_load` at each BPLxDAT landing. Every one
is written at CCK granularity by the CPU/Copper (register writes) or by DMA
(`den_load`), and `den_tick` samples them once per call, at the top — the
per-period loop sees them constant within a CCK.

**Denise OUTPUTS the CPU can READ back mid-line:** exactly one — **CLXDAT**
(`am_chipset_custom_read_effect`, read-and-clear, per-period-exact by ADR-0039).
`VPOSR`/`VHPOSR` are timing's, `JOYxDAT`/`POTx` are not Denise's, and the
display line itself is only published at the line boundary (the sink). So:

- **S2 (deferred per-line Denise) is semantically admissible:** the inputs are a
  CCK-stamped event log (register writes + BPLxDAT landings), and the only
  observable that constrains deferral is CLXDAT. The replay horizon is
  therefore "up to the CCK of the next CLXDAT read (or the line end)"; a program
  that never reads CLXDAT can be replayed a whole line at a time. The dependency
  is **organisational for the pixel/colour output** (published per line anyway)
  and **inevitable only for CLXDAT** — a bounded, well-defined horizon, not a
  blocker. This is the "is the dependency inevitable or organisational" answer
  the charter asked for.
- **S3 (helper core) inherits exactly that horizon:** the helper computes a pure
  function of the log; the model core must only synchronise before a CLXDAT
  read (and at the line boundary for the sink). The parallel fraction is
  bounded by Denise's ~31-40% (Amdahl ceiling ~1.45-1.65× before sync cost).

## §4 — S1 design: batch the four hires periods of a CCK, exactly

`den_tick`'s per-CCK body (~27%) is dominated by two six-plane loops run per
period: **step 2/3** (`den_hist[i] = (den_hist[i]<<1) | out_bit; tap =
(den_hist[i] >> (6+2d)) & 1`) runs **4×6 = 24 iterations per CCK**, and **step 1**
(`den_sr[i] <<= 1`, output bit 15) runs 2× (lores) or 4× (hires) per CCK, ×6
planes. Each is a pure **shift register**. Because `hires/bpu/pf1h/pf2h/hstart/
hstop/vertical_open` are hoisted above the loop (constant within the CCK), the
four periods' shift-register work is algebraically batchable **with an identical
result**:

- serialiser: one shift by `k = min(shifts_this_cck, den_sr_left)` bits per
  plane (k∈{0,1,2} lores / {0..4} hires — the **run-dry-mid-CCK** case where
  `den_sr_left` reaches 0 between periods must be reproduced exactly), extracting
  the k output bits;
- history: form the four per-period bits per plane (in lores the odd periods
  repeat `den_out`, C-DN5/step-1 case B), do **one** `den_hist[i] <<= 4 | bits`,
  and extract the four taps as a 4-bit field at `(6+2d)` — no per-period shift;
- then run the existing per-period tail (window compare, colour, sprites,
  collide-LUT, emit) unchanged, feeding it the precomputed `b[q]`.

Exact by construction (a shift register batched is the same shift register);
verified by the `denise_state_*` per-clock goldens (which record `den_out`,
`den_sr_left`, `den_hist`-derived outputs every CCK), the frozen busy/rulez/
busy_real goldens and the cross-instance memcmp. **No architecture change, no
convention touched — the cheapest strategy, prototyped first (scratch branch
`research/denise-s1-batch`).** The gprof gain of the prototype is the finer
"split inside den_tick" measurement, made on the real thing rather than an
instrumented approximation.

## §5 — S1 prototype result: exact, but small (2026-09-09)

Prototype on scratch branch `research/denise-s1-batch` (commit there; never
main): steps 1-3 of `den_tick` batched over the CCK's four periods exactly as §4
designed.

**Fidelity — exact on every oracle:** `verify` 129 suites green including the
`denise_state_*` per-clock goldens (which record `den_out` and `den_sr_left`
every CCK — the sharpest check for this change); busy and busy_real
134,784,170 CCK / 26,885,971 steps and rulez 134,782,603 bit-identical; the
Release build `-Werror` clean.

**Speed — `MEASURED ON QEMU/M1`, `-O3 -flto`, interleaved ×4 against a clean
current-main baseline (git worktree):**

| guest | baseline (main) | S1 | Δ |
|---|---:|---:|---|
| busy (uniform) | ~5.02 s | ~5.00 s | ≈ neutral (~0.4%, within noise; one warm-up outlier) |
| busy_real (representative) | 5.116 s | 5.036 s | **~1.6% faster** (all 4 S1 runs below all 4 baseline runs) |

**Conclusion — and the recurring lesson, for the third time this campaign.**
The `-O2 -pg` profile attributed ~27% to `den_tick`'s own body, and the body's
obvious work is the two six-plane shift-register loops (24 + 12-24 iterations
per CCK). Removing three-quarters of those iterations exactly bought ~1.6% on
real content and ~0 on the uniform guest. Therefore **the shift-register loops
are not where the optimized build spends `den_tick`'s time** — `-O3 -flto`
already unrolls/keeps them in registers. Instrumented-profile attribution
(PGO → "interpreter", `-fno-inline` → "collision 50%", now `-O2 -pg` → "shift
loops") keeps failing to survive the shipped optimization level; **only
differential measurement at `-O3 -flto` has told the truth** (R0441, R0442,
R0443, and now S1).

**Disposition of S1:** a small, exact, zero-risk, zero-architecture positive —
kept on the scratch branch as a *minor candidate* (it could ship as a
housekeeping win with the goldens as proof), but it is **not the lever**.

**Next (the method that works):** differential cost probes of the per-period
tail at `-O3 -flto` — research-only builds that skip ONE sub-part to bound its
cost ceiling (output-changing, cost-attribution only, never shippable): (a) the
per-period `den_sprites` call (539M/run, called in the border too), (b) the
12 emit stores per CCK into `den_line/den_code/den_spr`, (c) the window compare
+ colour path. Whichever probe moves the wall clock is where S1/S2 should aim.

## §6 — Differential cost probes of the per-period tail at -O3 -flto (2026-09-09)

**The method that survives the shipped optimization level:** three research-only
Release builds of current main, each skipping ONE sub-part of `den_tick`'s
per-period tail (output-changing — cost attribution only, never shippable),
timed round-robin against the untouched baseline binary. `MEASURED ON QEMU/M1`.
Scratch branch `research/denise-probes` (edits reverted; the binaries are the
record).

| variant | what is skipped | busy_real wall | Δ | busy wall | Δ |
|---|---|---:|---:|---:|---:|
| baseline (main) | — | 5.128 s | — | 5.019 s | — |
| **C** | window compare true-branch + `den_colour` (border path forced; also disables the in-window collide OR and passes `in_window=0` to sprites) | **4.449 s** | **−13.2%** | 4.380 s | −12.7% |
| **A** | the per-period `den_sprites` call (present=0) | **4.798 s** | **−6.4%** | 4.744 s | −5.5% |
| **B** | the three emit stores (`den_line/den_code/den_spr`; `den_units++` kept) | **4.892 s** | **−4.6%** | 4.802 s | −4.3% |

Three rounds each, clusters within ±0.01 s — the deltas are real.

**The cost map of `den_tick` in the optimized build (busy_real):**
window + colour path ≈ **13%** · sprites ≈ **6%** · emit stores ≈ **4.5%** ·
shift-register loops ≈ **1.6%** (S1, §5) → ≈ 25%, which reconciles with the
~27% the function-level profile attributed to `den_tick`'s body. The map is
closed and consistent across both guests.

**Conclusions.**
1. **`den_colour` (the colour/code selection) and the window path are the
   dominant Denise cost — not the serialiser.** Probe C is an upper bound (it
   also removes the in-window collide OR, which the target showed ≈ free, and
   changes sprites' `in_window` argument), so the colour path proper is
   ~10-13%. It runs ~2.3×/CCK (312M calls, in-window periods only).
2. `den_sprites` ≈ 6%: called every period, border included (ADR-0038 D5
   records presence everywhere) — a second, smaller exact-restructure target.
3. The emit ≈ 4.5%: 12 stores/CCK into three separate arrays (`den_line`
   uint16, `den_code` uint8, `den_spr` uint8 — three cache lines per period).
   Packing would touch the published contract/sink boundary — noted, not a
   first target.
4. Together these bound what **single-core exact restructuring (S1-family)**
   can win inside Denise: up to ~25% of the run if all were made free (they
   cannot be — each does real work), realistically a fraction of that. This
   number is also the single-core alternative any multicore S3 must beat after
   its sync cost.

**Next:** read `den_colour` to find why a lookup costs ~13% at -O3 (mode decode
per period? the four-path branch? the out-parameter writes?) and design an
exact per-CCK hoist (the mode bits are constant within a CCK, like S1's
parameters; HAM's hold is the stateful part to keep per period).

## §7 — Why `den_colour` costs ~13%, and the S1b design (2026-09-09)

`den_colour` (am_chipset.c ~6792) is called ~2.3×/CCK (in-window periods) and
per call: re-reads `bplcon0` and decodes `hires/homod/dblpf/bpu` (4 loads/tests),
walks the path chain (DBLPF? → HAM `homod && !hires && bpu>=5`? → EHB `!homod &&
bpu==6`? → ordinary), reads `bplcon2` in the DBLPF path, and writes three
out-params through pointers (`*out_code/*out_pf1/*out_pf2`) — which also forces
`code/pf1/pf2` in `den_tick` to live in memory (address-taken). The actual
lookup is one load. So most of the per-call cost is **redundant per-period
decode**.

**Why the compiler does not remove it:** everything decoded is constant within a
CCK (register writes land at CCK granularity; `den_tick` samples `hires/bpu`
once per call for that reason), but the period loop stores through the same
`chipset` pointer (`den_line/den_code/den_spr`, `den_hold`), so by aliasing the
compiler must **reload `bplcon0` every period** even with `den_colour` inlined.
The hoist has to be done by hand — exactly as `den_tick` already does for
`hires/bpu/pf1h/pf2h/hstart/hstop`.

**S1b design (exact):** decode the colour PATH once per CCK at the top of
`den_tick` — `cpath ∈ {ORD, DBLPF, HAM, EHB}` from the same four conditions, and
`pf2_in_front` from `bplcon2` — and pass them to `den_colour`, whose body keeps
its four paths and every ADR-0037 convention verbatim but tests `cpath` instead
of re-decoding registers. HAM still reads `den_hold` per period (the one
genuinely per-period input). Single call site unchanged (structural checks).
Prototype on `research/denise-s1b-colour` from **main** (not on top of S1), so
its gain is attributed cleanly; the same oracles (per-clock goldens, frozen
guests, memcmp) prove exactness; the same interleaved `-O3 -flto` timing
measures it.

## §8 — S1b result, the probe-C correction, and the first-cycle conclusion (2026-09-09)

**S1b (den_colour path hoisted once per CCK) — exact, small.** verify 129 suites
green (per-clock goldens intact), busy/busy_real/rulez bit-identical, Release
`-Werror` clean (branch `research/denise-s1b-colour`). Interleaved `-O3 -flto`
against the same-run baseline (QEMU drifted slower this run; only the deltas
count):

| guest | baseline | S1 (shift batch) | S1b (colour hoist) |
|---|---:|---:|---:|
| busy_real | 5.275 s | 5.183 s (**−1.7%**) | 5.204 s (**−1.3%**) |
| busy | 5.168 s | 5.129 s (−0.8%) | 5.100 s (−1.3%, noisier) |

**Probe C was inflated — the method's own caveat.** Forcing `in_window = 0` is
a constant the optimizer propagates through the rest of the period body: the
window's true branch, `den_colour`, the in-window parts of `den_sprites`' merge
and the collide OR are all pruned as dead code. So its −13% bounded "everything
that depends on the window", not the colour path. S1b recovering only ~1.3% is
the proof. **Rule for future probes:** remove an opaque *call* (probe A) or a
*store* (probe B); never force a *condition* the optimizer can fold. Recorded.

**The revised cost map of `den_tick`'s ~27% at `-O3 -flto` (busy_real):**
sprite phase ≈ **6%** (probe A, clean) · emit stores ≈ **4.5%** (probe B, clean)
· shift-register loops ≈ **1.7%** (S1, exact) · colour decode ≈ **1.3%** (S1b,
exact) · **the remaining ~13% is diffuse per-period overhead** — loop control,
the `p`/window computation, `den_hold`, `den_out`, the pf-quiet checks, and the
per-period call/state traffic of four sub-steps × four periods with
aliasing-forced reloads through `chipset`. No single sub-part dominates.

**First-cycle conclusion.** Exact single-core micro-restructuring *inside* the
per-period loop is largely exhausted at ~1-2% per lever (S1 + S1b ≈ 3%
combined, both exact and shippable as housekeeping if wanted; sprites and the
emit are the only larger single terms and are bounded at ~6% and ~4.5%). Denise
is expensive not because of one hot line but because of its **structure**: a
fine-grained per-CCK, per-period dispatch that keeps state in memory and
reloads it. **The headroom is structural — S2, deferred per-line Denise**
(§3 showed it admissible: the event log + a CLXDAT-bounded horizon), where the
908 periods of a line run in register-resident tight loops with no aliasing
reloads and a vectorizable shape — and S3 is S2 on a helper core. That is what
the second cycle should prototype, on the scratch branch, under the same
oracles.

## §9 — Cycle 2, the S2 spike: deferred Denise, first form (2026-09-09)

**Mandate:** Francesco, "ok procedi con S2" (2026-09-09), after R0445 shipped
S1+S1b. Scratch branch `research/denise-s2-defer` from main `3e5f10c5`; no
code on main.

**Spike design — the cheapest exact form of S2.** No event log and no shadow
register file: `den_tick` is not run at its own colour clock but appended to
a pending run `[hpos0, hpos0+n)` of the current line, and the run is replayed
in order at the first of (1) a write to any register `den_tick` reads (all
CPU/Copper/sprite-DMA writes go through `am_chipset_custom_write`; predicate
`den_input_select`), (2) a plane-1 landing (`den_load`), (3) a CLXDAT read
(the one mid-line-observable output, §3), (4) the line boundary. Exact by
construction — every replayed `den_tick` sees exactly the inputs it would
have seen, because every input write flushes first; the "log" is the fact the
registers did not change. `den_tick`'s signature became `(chipset, hpos,
vpos)` (it read nothing else from `timing`). Compile-time knob
`AM_RESEARCH_DENISE_DEFER`; the knob-off build is main.

**Exactness oracle — `research/Denise_Cost/tools/denise_trace.c`.** The
frozen guest goldens fix serial timing only, not the display, so the spike
has its own oracle: a trace of every published display line (FNV-1a over
colour/code/sprites/units/vpos) plus, every 997 steps, a CLXDAT read through
the read-and-clear path (a flush point, as for a program) and a hash of the
whole Denise + sprite-converter state. Built against the OFF and ON
libraries and diffed. **Result: IDENTICAL on busy_real, busy and rulez** —
8,000,000 steps each (≈ 11 s of Amiga time), 176,675 published lines per
guest, 8,024 state samples, non-degenerate content (377 / 547 / 313 distinct
line hashes). The ON build also reproduces busy_real's serial golden
(26,885,971 steps / 134,784,170 CCK).

**Speed — `MEASURED ON QEMU/M1`, `-O3 -flto`, interleaved ×4, OFF vs ON:**

| guest | defer OFF | defer ON | Δ |
|---|---:|---:|---|
| busy_real | 5.018 s (7.57×) | 5.142 s (7.39×) | **−2.5 % (slower)**, every ON run above every OFF run |
| busy | 4.948 s (7.68×) | 5.064 s (7.50×) | **−2.3 % (slower)**, every ON run above every OFF run |

**Reading, before the batch statistics are in:** running the *same*
`den_tick` body back to back instead of interleaved with the other engines
does not pay — it costs ~2.4 % (the per-clock bookkeeping, the flush loop,
and no locality gain). One structural caveat is built into this first form:
the plane-1 landing is a Denise input, so *inside the display window the
run is flushed every 8 colour clocks (lores) or 4 (hires)* — batches are long
only in the border and the vertical blank, which is not where the cost is.
The next step logs the loads per line (the one event class that fragments the
window) so the in-window batching is actually exercised, and counts the
batches.

**Second form — the landings logged, whole-line batches (2026-09-09).** The
plane-1 landing is logged per line (index = the pending clock it precedes,
plus the six words `bpl_dat` held; capacity 64 > the 49 a hires line can carry under the DDF clamps (the earlier "57" ignored them); overflow
falls back to a flush) instead of flushing; `den_load` became
`den_load_words(chipset, words)` + a wrapper. Exactness: the oracle traces are
**IDENTICAL on busy_real, busy and rulez** again (184,700 / 184,700 / 184,501
trace lines). **Batch statistics (busy_real, 8M steps; identical on busy):**
191,444 flushes — 176,675 at the line boundary, 8,024 at the oracle's CLXDAT
samples, 6,800 at register writes, 0 overflows; 39.9M clocks replayed;
2,898,708 landings logged; **mean run 208.6 clocks, 175,660 runs of 128+
clocks (92 %)** — the display window is now inside the batches.

| guest | defer OFF | defer ON (2nd form) | Δ |
|---|---:|---:|---|
| busy_real | 5.033 s (7.55×) | 5.106 s (7.44×) | **−1.4 % (slower)**, every ON run above every OFF run |
| busy | 4.947 s (7.68×) | 5.058 s (7.51×) | **−2.3 % (slower)**, every ON run above every OFF run |

**Conclusion on the structural hypothesis, dispatch/locality form: REFUTED.**
With ~209 consecutive `den_tick` calls per batch and the display window inside
them, the model is not faster — it is 1.4–2.3 % slower than the interleaved
per-clock form (the per-clock bookkeeping, the flush loop, the load log). The
per-period body costs what it costs wherever it is called from; there is no
icache/branch/data-locality dividend to collect by reordering the same work.
S2's estimated 1.35–1.58× (cycle-1 checkpoint) rested on this and on a
register-resident rewrite of the line kernel; the first leg is gone, the
second is untested and is a multi-session rewrite of `den_tick` and its three
callees with no measured basis yet. What the deferral DOES provide is the
extent of a run before it executes — the precondition for the one lever the
charter listed as untried: a per-LINE (per-run) idle/border path, tested once
per batch instead of once per period (R0439's per-CCK form regressed because
its predicate cost the in-window periods more than the skip saved elsewhere;
a per-run predicate touches no in-window period). Measured next, in the same
spike.

## §10 — Cycle 2, third form: the QUIET RUN — deferral turned into a gain (2026-09-09)

**Design.** The deferral's one dividend is knowing a run's extent before it
executes. With both quiescence flags set (ADR-0042 D1: no bitplane data in
the serialisers/history, no sprite armed/loading/held) and no landing before
the next logged one, every period of the clocks `[k, next_load)` is the same
period: b = 0, colour COLOR00 in and out of the window (D3's colour skip),
present 0 (den_spr_quiet), code 0, `den_hold` = COLOR00, and the in-window
collision is `clxdat |= hits(0, 0)` — an idempotent OR of a word constant
within the run (CLXCON writes flush). `den_quiet_run(chipset, h, cnt, v)`
emits the 4·cnt periods as one loop (window compare reduced to "does any
period fall inside": `vertical_open && 2h < hstop && 2(h+cnt) > hstart`),
advances `den_units` under the same bound, sets `den_hold`, ORs once if any
period was in-window. Both flags are constant over the span: `den_pf_quiet`
is cleared only by `den_load` (the next is at `next_load`), `den_spr_quiet`
only by an SPRx write (flushed first) and set only at hpos 0 (never inside
a run). This is **the per-LINE form of the idle path R0439 tried per clock**:
one predicate per run, no per-period predicate anywhere — the in-window
periods are untouched, which is exactly where R0439's per-CCK form lost.

**Exactness:** oracle traces **IDENTICAL on busy_real, busy and rulez** (third
form vs OFF), the same 184,700 / 184,700 / 184,501 trace lines; CLXDAT
identical at all 8,024 samples. **Coverage (STATS):** quiet clocks =
**36.8 %** of replayed clocks on busy_real (179,628 runs), **41.9 %** on busy
(331,368 runs), **100 %** on rulez (no display: 184,441 runs, one per line).

**Speed — `MEASURED ON QEMU/M1`, `-O3 -flto`, interleaved ×4, OFF vs ON (3rd form):**

| guest | defer OFF | defer ON + quiet run | Δ | Amiga-speed |
|---|---:|---:|---|---|
| **busy_real** | 5.033 s | **4.681 s** | **+7.0 %** faster, every ON run below every OFF run | 7.55× → 8.12× |
| **busy** | 4.950 s | **4.551 s** | **+8.1 %** | 7.68× → 8.35× |
| rulez (no display) | 3.211 s | **1.828 s** | **+43.1 %** | 11.84× → 20.78× |

**Reading.** (1) Net of the deferral's own cost (−1.4 % / −2.3 %, §9 second
form), the quiet run is worth ~8.5–10 % on the busy guests — consistent with
the A72's vclosed 3.63 % + border 5.84 % = 9.5 % share (Boot 3) being spent
almost entirely on the kept per-period work (three stores, the bound test,
the hold, two helper entries, the loop) that a run-level emit collapses.
(2) The rulez number says something on its own: **an idle Denise costs ~43 %
of a display-less run today** — the per-period border/vblank path is not
cheap, it is merely cheaper than the window. (3) The window itself is
untouched — this lever does nothing for `den:window`'s ~31 %; that remains
the structural residue, now known NOT to yield to reordering (§9).

**What this is architecturally — to be decided by ADR, not here.** The
quiet run is alternative (G)'s collapsed loop *restricted to the quiet
case*, which ADR-0042 rejected on Architectural-Correctness grounds (§7.3
puts it above Performance): as prototyped it adds a third `bpl_vertical_open`
caller (check 6), a second `den_hold` site (11), a second `den_collide` call
site (12), a second `den_line/den_code/den_spr/den_units` writer (8), a
second spelling of the window arithmetic, and `den_load`'s call-site count
changes (3). A candidate ADR must either restore the single-site invariants
by extracting shared helpers (one window helper, one emit helper called from
both paths — the same discipline `den_shift_cck`/`den_cpath` used) or re-decide
them explicitly; and it must decide the observation contract of a deferred
Denise (a program sees exactly today's values at every observable point —
CLXDAT read, published line — proven by the trace oracle, which would become
a golden-backed host test; the per-clock `denise_state_*` goldens observe
`den_out` mid-line from the test harness and would need a sync hook or a
flush-at-observation reading). The deferral itself is the enabling
architecture: Denise runs later than its clock, never observably so.

**A72:** TO VERIFY. R0439's per-CCK cousin regressed on the A72 while
host-neutral; this form has no per-period predicate and was host-positive by
7–8 %, but the sign is a measurement. Prepared for the next target session:
`kernel8-S2-spike-arm.img` (this branch `22d31e9c` — the profiling instrument
kept symmetric with the base: DEN classes accounted per replayed clock inside
`den_flush`, class 3 = the quiet run (one call per run), DENCOL wrapped in the
quiet run, `total_cck` from the CHIP slot; `-DAMINDS_ENGINE_PROFILE=ON`
`-DAM_RESEARCH_DENISE_DEFER`, busy_real swap; 529,900 bytes, sha256
`0071b5a38617da6b…`) against the already-staged `kernel8-E-r0445-arm.img` (its
base): **superseded 2026-09-09 by ADR-0054 D5 (Gate 2 attempts 2–3):** the
engine-profile comparator carries an instrumentation asymmetry (10 inactive
wrap tests per quiet clock on the per-clock arm, on a ≈ 388 cyc/CCK budget —
the Boot 3 percentages are contribution-to-run), so the pre-declared reading
uses NON-profile arms (`kernel8-S2-base.img` main 3e5f10c5 vs
`kernel8-S2-spike.img` this branch c5449e66, busy_real): the median `wall_ms`
of each boot's six `none` runs, spike ≤ 96.5 % of base, `none` flat ±1,
`throttled = 0x0`, identical `steps`/`cck`. The profile arm stays optional
for the class picture only (`den:quiet/RUN` + its clock-coverage line).
