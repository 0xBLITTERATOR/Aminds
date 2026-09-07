# Per-engine PMU cycle profile of `am_chipset_tick` — E1's datum

**Research activity (Roadmap §6)** — no Gates, no Freeze; a measurement
instrument and its result. Companion to `design.md` / `findings.md`.

## Why it exists

On 2026-09-06 RTF-3's **pre-declared re-measure rule fired**: with the
shippable (efficient, batchable) framebuffer fill on the reference config
(force_turbo=1, heatsink, cool, `throttled=0x0`), the busy machine measured
`none=125` (1.25×), `+fbeff=117`, **`+fbeff+audio=116` (1.16×) < 1.25×** →
RTF-3 does not close and **E1's evaluation OPENS** (findings.md, last
section). The efficient fill (117) ≈ the naive fill (118) showed the ~6%
erosion is memory-bandwidth-bound, not the temporary artifact the earlier
one-time exception assumed.

E1 (next-event scheduling) has its own standing rule (state file, E1 row):
**its ADR is quantified from a per-engine profile measured on the target,
never from projection.** This instrument produces that profile. It does
not widen or decide E1 — E1's ADR, when drafted from these numbers, still
goes to ratification, and E1's evaluation must also weigh the DMA-offload
alternative (findings.md).

## What is measured

`am_chipset_tick` calls its engines once per colour clock, in this order:
the CIA E-clock block, `aud_tick`, `dsk_tick`, `ser_tick`, `bpl_tick`,
`cop_tick`, `spr_tick`, `den_tick`, `blt_tick`. The instrument attributes
the tick's cycles to those nine engines, **one engine per run**:

- **Cycle source:** the Cortex-A72 PMU cycle counter `PMCCNTR_EL0`
  (one count per core cycle at the locked 1.5 GHz; 64-bit via
  `PMCR_EL0.LC`, since a 30 s run is 4.5e10 cycles).
- **One engine ACTIVE per run.** Only the active engine's BEGIN/END pair
  reads the counter; every other engine runs unwrapped. So each measured
  interval holds one engine's work plus a *fixed* instrument overhead (the
  tail of the BEGIN read, the head of the END read).
- **Calibration.** Run 0 (`cal`) wraps an *empty* interval and measures
  exactly that overhead; the reporter subtracts it per call from every
  engine ("net").
- **Calls are counted.** Every wrapped site executes once per colour
  clock, so cycles/call **is** cycles/CCK; ns/CCK follows at 1.5 GHz.
- **`% of run`** = the engine's net cycles over the run's total `PMCCNTR`
  cycles: the **upper bound** E1 could recover from that engine by
  skipping every idle colour clock. The nine summed are the whole chipset
  tick's share of the busy run; the remainder is CPU, bus, timing.
- **Controls printed per run:** the R0375 ratio (×100) — the `cal` run
  against the same-boot R-PO `none=125` shows what the instrumentation
  itself costs the run; and MHz = run cycles / wall, an independent
  confirmation of the 1.5 GHz lock.
- **No `isb` around the reads**, deliberately: an `isb` drains the
  pipeline and would charge each engine for its neighbours' in-flight
  work. Over ~1.35e8 calls the out-of-order skew averages out. The result
  is a *profile* (relative attribution across engines), never a
  cycle-exact claim about any single call.
- Workload: the frozen busy guest under R0375's method — the same
  134.78M-CCK run as every R-PO number, so the profile is directly
  comparable to them. The ~20 CCK of init/reset before the timed loop are
  inside the count: 1.5e-7 of the run, below reporting resolution.

## Where it lives, and the byte-identity proof

| Piece | File | Role |
|---|---|---|
| Model-side header | `include/aminds/am_engine_profile.h` | engine ids; `AM_ENGINE_PROF_BEGIN/END(id)` macros; declares `am_engine_prof_now()` (platform-provided) |
| Model-side storage | `src/machine/am_engine_profile.c` | accumulators + reset; research build only |
| Cycle source | `src/hal/rpi4/am_pmu_rpi4.c/.h` | `PMCCNTR_EL0` read; PMU enable + advancing probe (ADR-0008: the `mrs` lives in the HAL, never in `src/machine`) |
| Wrapped sites | `src/machine/am_chipset.c` | one BEGIN/END pair around each of the nine engine calls + the `cal` pair |
| Trap guard | `src/hal/rpi4/boot.S` | `#ifdef AM_ENGINE_PROFILE`: clear `MDCR_EL2.TPM/TPMCR` before the EL2→EL1 drop so EL1's PMU access cannot trap |
| Stage | `src/hal/rpi4/main.c` | `R-PMU` stage after the R-PO stage: ten runs + report |
| Build switch | `src/hal/rpi4/CMakeLists.txt` | `option(AMINDS_ENGINE_PROFILE OFF)` → `-DAM_ENGINE_PROFILE` + the two extra sources |

**OFF by default and byte-identical when off.** With `AM_ENGINE_PROFILE`
undefined every macro expands to nothing and no profiler symbol is
referenced or linked. Proven, not asserted — the shipped image rebuilt
from the instrumented sources on 2026-09-06:

| Image | Size | sha256 |
|---|---|---|
| `build-rpi4/kernel8.img` **before** the instrument (the re-measure kernel Francesco ran) | 515,760 | `d1d4834c7d0a19e68f2152cd1ffcc64501c290fa7a454252cf677dcfd6f0a1c8` |
| `build-rpi4/kernel8.img` **after** the instrument, profiling OFF | 515,760 | `d1d4834c7d0a19e68f2152cd1ffcc64501c290fa7a454252cf677dcfd6f0a1c8` |
| `build-rpi4-pmu/kernel8.img` — the research image, profiling ON | 519,780 | `bcf65dc54938f672caacb38b2fdefe5c80751389bc0b4090ec6991a4df968842` |

Identical hash: the frozen model hot path is unchanged in the shipped
kernel. The host suite agrees: `cmake --build build --target verify` on
the instrumented tree — ALL CHECKS PASSED, exit 0 (2026-09-06). The
research image is +4,020 bytes of instrument; its own static checks
(`cmake --build build-rpi4-pmu --target verify`) all PASS, and its
disassembly carries exactly the expected 24 `pmccntr_el0` reads (ten
slots × 2, the enable probe's 2, the per-run stamps' 2), the `mdcr_el2`
clear in boot, and the three PMU enable writes; the shipped image carries
none of them and no profiler symbol.

## Hand-off — the profiling session (Francesco's, §34.5)

One boot, ~11 minutes, no cable other than UART (HDMI/audio optional):

1. Copy **`build-rpi4-pmu/kernel8.img`** onto the SD card's boot partition
   (replacing the previous kernel8.img). `config.txt` is unchanged —
   `force_turbo=1` and `hdmi_force_hotplug=1` already stand.
2. Boot with the UART capture running. The R-PO stage runs first (same as
   before, ~5 min; its `none` values are the same-boot 1.25× reference),
   then:
   ```
   === Aminds R-PMU - per-engine cycle profile of am_chipset_tick (E1 datum) ===
   [PMU] enabling the A72 cycle counter ...
   [PMU] counter advancing: yes. ...
   [PMU] cal: cycles=... calls=... run_cycles=... ratio=... MHz~...
   [PMU] cia: ...        (then aud dsk ser bpl cop spr den blt)
   [PMU] instrument overhead ('cal') = N.nnn cycles/call, subtracted ...
   [PMU] engine  raw_cyc/CCK  net_cyc/CCK  net_ns/CCK  net_%_of_run
   [PMU] cia     ...
   ...
   ```
3. Send the capture (the whole file, as before). The nine `net_%_of_run`
   rows and the `cal` ratio are what E1's evaluation reads.

If the line reads `[PMU] counter NOT advancing`, the PMU is inaccessible
at EL1 on this firmware; the R-PO stage above it still stands and the
instrument needs a different enable path (recorded as a finding, not a
guess). If the boot hangs *after* `[PMU] enabling ...` with no further
line, a PMU access trapped despite the `MDCR_EL2` clear — also a finding.

## Reading the result (rules set before the capture, so it cannot be re-read)

- The datum E1's ADR quantifies from is **`net_%_of_run` per engine** on
  the busy guest — the normative referent, as for RTF-3 (findings.md,
  Francesco's ruling). No realistic-workload substitution.
- The **`cal` run's ratio vs `none=125`** is the instrument's own cost;
  if it is large, the per-engine `net` numbers are still valid
  (calibration-subtracted) but the run ratios are not RTF-3 numbers.
- **MHz~1500** on every run confirms the lock; a lower value on some runs
  means DVFS/thermal re-entered and that run's `% of run` is suspect.
- E1's recovery cannot exceed the summed `net_%_of_run` of the engines it
  would schedule; against the ~6% Platform Output erosion and the 1.25×
  line, that sum is the first number E1's ADR must state.

## Result (2026-09-06, one boot, cool 45 C, `throttled=0x0`, MHz 1488-1499 on every run)

Controls first: the counter advanced; every run's MHz sits at 1.49-1.50
GHz (the force_turbo lock, confirmed by a second, independent clock);
steps (26,885,971) and CCK (134,784,170) identical on all ten runs; the
`cal` run's ratio is **118 vs the same-boot R-PO `none=125`** — the
instrument itself costs ~6.5% of the run, and every engine run reads
117-118, consistent. Instrument overhead = **9.000 cycles/call**, and it
is deterministic to the cycle: `cal`, `dsk`, `ser`, `blt` all measured
1,213,057,5xx cycles over 134.78M calls (a spread of a few hundred cycles
in 1.2e9), so an engine reading exactly 9.000 raw means its whole body
executes inside the read-to-read shadow: **below resolution (≲1 cycle),
not literally zero**.

| engine | raw cyc/CCK | net cyc/CCK | net ns/CCK | % of instrumented run (printed) | % of the UNinstrumented run (30.245 s × 1.495 GHz ≈ 45.2e9 cycles; the session-1 column was first computed against 45.4e9 — ≤0.5% relative — and is restated here on the single denominator both sessions now share) |
|---|---:|---:|---:|---:|---:|
| **den** | 150.009 | **141.009** | **94.0** | **39.2%** | **42.0%** |
| aud | 35.567 | 26.567 | 17.7 | 7.4% | 7.9% |
| bpl | 29.935 | 20.935 | 14.0 | 5.8% | 6.2% |
| cia (E block) | 14.978 | 5.978 | 4.0 | 1.7% | 1.8% |
| cop | 13.298 | 4.298 | 2.9 | 1.2% | 1.3% |
| spr | 9.117 | 0.117 | 0.08 | 0.03% | 0.03% |
| dsk | 9.000 | ≲1 | — | below resolution | — |
| ser | 9.000 | ≲1 | — | below resolution | — |
| blt | 9.000 | ≲1 | — | below resolution | — |
| **nine summed** | | | **~133** | **55.3%** | **~59%** |

The last column is the one E1 reasons with (net engine cycles over the
real, uninstrumented busy run); the printed column uses the instrumented
run as denominator and is ~6.5% smaller in relative terms.

### Reading (against the rules set above)

1. **Denise is the machine's cost.** `den_tick` alone is ~42% of the
   busy run — 94 ns of the 224 ns/CCK budget the busy machine spends
   (real time is 282 ns/CCK). The next two, audio (8%) and the bitplane
   fetch engine (6%), together are a third of Denise. Everything else in
   the tick is small; the CPU model, bus, timing and the tick's own glue
   are the remaining ~41%.
2. **Three engines are already at zero: dsk, ser, blt.** Their RTF-3
   quiescence gates (and the blitter's idle path) already do, per engine,
   exactly what E1 would do globally — skip the colour clocks where
   nothing happens. There is nothing left for E1 to recover there.
3. **What E1 needs to recover:** with output the busy machine runs 38 s
   of Amiga time in 32.76 s (1.16×); the 1.25× line is 30.40 s; the gap
   is **2.36 s = 7.2% of the run** (more with any margin). Only Denise
   is large enough to yield that on its own; audio + bitplane could
   yield it only if nearly all of their cost were idle.
4. **This profile measures TOTAL cost per engine, not its idle share.**
   E1's recovery from an engine is at most (its cost) × (its idle CCK
   fraction on the busy guest). For Denise the busy guest keeps the
   display open, so its idle fraction is the blanking share of the
   frame, and the R0433 Denise quiescence gate already covers part of
   it. That idle fraction is a property of the frozen busy guest and the
   frozen model, so it is **host-derivable, deterministically, with no
   target session** — a count, per engine and per CCK, of "this tick was
   a no-op" over the same 134.78M CCK. That count × this table = E1's
   recovery bound from data, which is what E1's ADR must state.
5. **A reading that is not E1's:** if Denise's active-CCK cost dominates
   (likely — pixels are produced on active CCKs), the lever is the
   per-CCK cost of `den_tick` itself (a Denise efficiency release, the
   C-DN8 trigger's own territory) and/or taking the output copy off Core
   0 (DMA), not scheduling. E1's evaluation records this rather than
   assuming E1 is the answer; the idle-fraction count decides between
   them from data.

**Next step (this activity, no target session):** the host idle-fraction
instrument for den/aud/bpl/cia/cop on the busy guest, then E1's ADR
drafted from (this table × those fractions), then its Gate 2 blind review
and ratification. The capture is in `07-R0438_Platform_Output_Cost.log`.


---

# Session 2 — the CLASS dimension (built 2026-09-06, awaiting the capture)

## Why a second session

Session 1 measured each engine's TOTAL cost. E1's recovery from an engine
is at most its cost on the colour clocks where it has nothing to do, and
that idle share was not in the data. Rather than a host count of idle
fractions plus a projected per-class cost, the instrument now tags every
measured call with a CLASS computed at the call site — from the same
state and the same expressions the engine itself gates on, evaluated
BEFORE the first counter read, so it costs nothing inside the measured
interval — and accumulates cycles and calls per (engine, class). ONE boot
then yields both the fractions (calls per class, a deterministic property
of the frozen busy guest) and the per-class costs, and the E1 bound is
arithmetic on measured numbers. This is the whole matrix: no third
session is designed in.

## Classes

| engine | class 0 | class 1 | class 2 | class 3 |
|---|---|---|---|---|
| den | **vclosed** — vertical window closed (blanking): `!bpl_vertical_open` | **border** — vertical open, neither lores period of the CCK in [HSTART,HSTOP) | **window** — a period is inside | — |
| aud | **quiet** — `aud_quiet==0x0F` (the early return) | 1 active channel | 2 | 3-4 |
| bpl | **idle** — `!gate_open && !bpl_fetched` (the early return) | gate open, hpos outside the DDF window | inside the DDF window | — |
| cop | **dmaoff** — DMAEN\|COPEN not both set | **wait** — WAITING and (beam compare fails or BFD gate shut) | active (fetch/execute/wake) | — |
| cia | **noE** — `cck % 5 != 0` | Etick | — | — |
| cal, dsk, ser, spr, blt | all | — | — | — |

**Strictly idle for E1** (the engine has nothing to do — bold above):
den:vclosed, aud:quiet, bpl:idle, bpl:open-outDDF, cop:dmaoff, cop:wait,
cia:noE. **Denise border is listed apart**: it is not idle (every period
still emits COLOR00 into the Display Representation) but a run of
identical units is batchable, so it is a second, weaker number.

Expected fractions for the busy guest (DIWSTRT `$2C81`, DIWSTOP `$2CC1`:
lines 44-299 open, lores positions 129-448): den vclosed ≈ 18%, border
≈ 25%, window ≈ 57% of CCK. The capture's own counts are the datum; these
are only what a mismatch would be checked against.

## What the report prints, and the rule for reading it

Per run: `run_cycles ratio MHz~` then one line per non-empty class with
its `calls` and `cycles`. Then the table `engine:class %ofCCK
net_cyc/CCK net_ns/CCK contrib_%run [idle]`, the instrument overhead
(`cal`, subtracted per class), `CCK/run` (must be 134,784,170 — the class
counts of any engine sum to it), and:

```
[PMU] E1 BOUND (strictly idle classes summed) = A% of the run
[PMU] + Denise border (batchable, not idle) = B%  -> together C%
        NEEDED: >= 7.2% (1.16x -> 1.25x, no margin)
```

- **A ≥ 7.2% (with the ~6.5% denominator correction applied: A×0.935)**
  → E1 can, from data, close the gap by skipping idle colour clocks;
  E1's ADR is drafted as a scheduling change and states A and its per-
  engine composition.
- **A < 7.2% ≤ C** → skipping alone is insufficient; only with Denise's
  border batched does the bound reach the line. E1's ADR must then be a
  Denise-representation change as much as a scheduler, and says so.
- **C < 7.2%** → E1 cannot recover the gap on the busy guest even at its
  upper bound. E1's evaluation records that E1 is NOT the lever, and the
  levers become Denise's in-window per-CCK cost (C-DN8's territory) and
  the DMA output offload — each its own ADR.

The rule is written before the capture so the number cannot be re-read
afterward. `contrib_%run` uses the instrumented run as denominator (the
instrumented run is ~6.5% longer than the real one, session 1), so the
bound against the real run is ~6.5% smaller in relative terms; the
reader applies that before comparing to 7.2%.

## The image

| Image | Size | sha256 |
|---|---|---|
| `build-rpi4/kernel8.img` — shipped, rebuilt from the session-2 sources, profiling OFF | 515,760 | `d1d4834c7d0a19e6…` — **unchanged** (byte-identical for the third rebuild) |
| `build-rpi4-pmu/kernel8.img` — research image, session 2 | 519,540 | `ec2b615ee9553d93…` |

The research image SKIPS the R-PO stage (`#ifndef AM_ENGINE_PROFILE`):
it has been measured twice with identical numbers and the PMU runs carry
their own ratio/MHz controls — ~5 minutes of session saved. Static checks
14/14 PASS; 24 `pmccntr_el0` reads as in session 1; host `verify` ALL
CHECKS PASSED on the session-2 tree.

## Test-layer deviation, recorded

`tests/check_denise_structure.sh` check (6) counts the textual callers of
`bpl_vertical_open` in `am_chipset.c` and wants exactly two (ADR-0037 D8:
one spelling of V8 = /V7, used by `bpl_tick` and `den_tick`). The two
classifiers `am_ep_bpl_class` / `am_ep_den_class` call it too — precisely
so that research code does not spell the complement rule a second time —
and the literal count became four; the first full `verify` on the
session-2 tree failed there (and stopped, so later checks did not run).
The check was amended, not the classifiers: the CALLER count is now taken
over the model's code with `#ifdef AM_ENGINE_PROFILE` blocks removed,
while the COMPLEMENT-spelling count (want 1) stays over the whole file,
research blocks included — the invariant D8 protects is unchanged and
now also covers the research code. Alternatives rejected: re-deriving
vertical-open in the classifiers (a second spelling — the exact thing D8
forbids); aliasing the helper to dodge the grep (gaming the check).
Recorded here and in the state file's E1 row; the amended `verify` run
is ALL CHECKS PASSED on the final tree.

## Hand-off (Francesco's, §34.5)

1. Copy **`build-rpi4-pmu/kernel8.img`** (519,540 bytes) to the SD card
   as `kernel8.img`; config.txt unchanged.
2. Boot with the UART capture. After the R0374/R0375/R0436/R0438 stages
   the first new line is `=== Aminds R-PMU/2 - per-engine per-class cycle
   profile ...`; ten runs, ~6 minutes; the table and the `E1 BOUND` lines
   close it.
3. Send the capture. The decision rule above is applied to `A` and `C`
   as printed (after the 0.935 correction).

## Result (2026-09-06, one boot, cool 42-45 C, `throttled=0x0`, MHz 1487-1498 on every run)

**Controls.** Counter advancing; MHz 1.49-1.50 on all ten runs; steps and
CCK identical; `cal` = 9.000 cycles/call again (deterministic to the
cycle: dsk/ser/blt read 1,213,057,5xx, as in session 1); `CCK/run` =
134,784,170 and every engine's class counts sum to exactly it. The
measured class fractions match the busy guest's own window (predicted
~18/25/57): den vclosed **17.95%**, border **23.86%**, window **58.19%**.

**A correction, declared before the reading.** The reading rule above
said "the bound against the real run is ~6.5% SMALLER; apply ×0.935".
That is the wrong direction: the instrument LENGTHENS the run (`ratio`
108-115 here against `none=125`, because the classifiers cost cycles
outside the measured interval), so `contrib_%run`, which divides by the
instrumented run, UNDERSTATES against the real run. The honest figures
below divide each class's net cycles (net cyc/CCK × calls, both
measured) by the real busy run, 30.245 s × 1.495 GHz ≈ 45.2e9 cycles.
The bucket the rule selects is the same under either direction (printed
A = 5.3%, C = 9.9%; corrected A = 6.0%, C = 11.3%), so the error changes
no outcome; it is corrected here so the numbers carried forward are the
right ones.

| engine:class | % of CCK | net cyc/CCK | net ns/CCK | % of the REAL run | E1 |
|---|---:|---:|---:|---:|---|
| **den:window** | 58.19 | **194.0** | **129.4** | **33.66%** | not idle, not batchable |
| aud:1ch | 99.99 | 27.1 | 18.1 | 8.09% | not idle |
| **den:border** | 23.86 | 73.6 | 49.1 | **5.23%** | batchable (B) |
| bpl:inDDF | 57.83 | 27.2 | 18.1 | 4.69% | not idle |
| **den:vclosed** | 17.95 | 70.1 | 46.7 | **3.75%** | idle (A) |
| cia:Etick | 20.00 | 30.7 | 20.5 | 1.83% | not idle |
| cop:wait | 99.84 | 3.5 | 2.3 | 1.03% | idle (A) |
| bpl:open-outDDF | 24.22 | 12.6 | 8.4 | 0.91% | idle (A) |
| bpl:idle | 17.95 | 3.8 | 2.5 | 0.20% | idle (A) |
| cia:noE | 80.00 | 0.5 | 0.3 | 0.12% | idle (A) |
| spr:all | 100 | 0.2 | 0.1 | 0.06% | — |
| cop:active | 0.16 | 46.3 | 30.9 | 0.02% | — |
| aud:quiet, cop:dmaoff, aud:3-4ch | ≈0 | — | — | ≈0 | boot transients |
| dsk, ser, blt | 100 | ≲1 | — | below resolution | already gated |
| **nine engines** | | | | **59.6%** | |

**Denise alone = 42.6% of the busy run**: 33.7% inside the window, 5.2%
in the border, 3.75% with the vertical window closed. It costs **70
cycles per colour clock when it has nothing visible to do** (the
four-period loop still runs the window compare, the sprite compare, the
colour resolution and the representation write for every period), 74 in
the border, 194 in the window.

### The rule, applied

- **A (strictly idle, summed) = 6.01% of the real run.** Below 7.2%.
  A perfect next-event scheduler with zero overhead, skipping every
  colour clock on which some engine has nothing to do, recovers less than
  the gap. **E1 as a scheduler cannot close the gap — from data.**
- **C = A + B = 11.25%.** Above 7.2% only because Denise's border
  (5.23%) is added — and the border is not idle: every period emits
  COLOR00 into the Display Representation; it is a run of identical units
  that could be produced in one sweep rather than four per colour clock.
- **Bucket: A < 7.2% ≤ C.** Per the pre-declared rule: skipping alone is
  insufficient; the recovery must be **a Denise-representation change as
  much as a scheduler**, and E1's ADR says so.

### What the data add beyond the rule

1. **Three engines are already where E1 would put them** (dsk, ser, blt
   at ≲1 cycle) and two more are nearly there (cop:wait 3.5 cycles,
   bpl:idle 3.8): the per-engine quiescence gates of RTF-3 (R0432-R0434)
   have already harvested most of what global scheduling harvests. The
   remaining strictly-idle budget is 6%, and 3.75 points of it are ONE
   engine, ONE class: Denise with the vertical window closed.
2. **Denise's in-window cost (33.7%) is the machine's cost.** 194 cycles
   per colour clock = 48.5 cycles per hires period, for a ONE-bitplane
   lores display with no sprites. Neither idle nor batchable: it is the
   per-period cost of the pipeline itself (serializer, window, sprites,
   priority, colour, three representation writes). A 25% reduction of this
   one class is worth 8.4% of the run — more than the whole idle budget.
   This is the C-DN8 trigger's own territory ("measured Core 0 per-line
   video cost exceeding the Platform Output line budget — remedy on the
   presentation side"), now measured.
3. **The output cost itself (~6%, memory-bandwidth-bound fill) is
   removable from Core 0 by DMA** without touching the model: busy
   without output IS 1.25×. That alone puts busy+output AT the line
   (Francesco's rule: an open, recorded margin decision), not above it.

**Outcome: E1's evaluation is complete. Its ADR (ADR-0047) records E1
as evaluated and NOT adopted as a scheduler, and proposes the recovery
the data point to** — drafted next, Gate 2 blind review, then
ratification. The capture is appended to `08-R0438_Platform_Output_Cost.log`.

---

# Session 3 — the unprofiled ~40% (built 2026-09-07, awaiting the capture)

## Why

Sessions 1-2 attributed ~59% of the busy run to the nine chipset
engines and left **~40% unprofiled** — the CPU interpreter, the bus
grant loop, the timing tick, and `am_chipset_tick`'s own glue. Every
lever after R0440 (Q-DN-COST, the audio next-event idea, any build
change) is chosen against where that 40% actually is; without it, an
intervention there is projection. This session measures it, from the
same instrument, byte-identical when off (the shipped kernel rebuilt
from these sources is `d1d4834c…`, 515,760 bytes — unchanged).

## The four new slots (aminds/am_engine_profile.h, session 3)

| slot | wraps | classed by | note |
|---|---|---|---|
| `cpu` | `am_cpu_execute_instruction` (am_machine.c) | — | **per INSTRUCTION**, not per CCK; INCLUDES the colour clocks its bus cycles consume through the grant loop (`cck:grant`). The interpreter's own cost = `cpu` − `cck:grant`. Its line prints calls and net_cyc/call, not cyc/CCK. |
| `cck` | `enter_one_cck` (am_bus.c) at its three call sites | 0 `elapse` (am_bus_elapse: stopped CPU / explicit), 1 `grant` (the grant loop inside an instruction), 2 `debt` (settle_debt at a boundary) | the whole colour clock, wherever entered |
| `tim` | `am_timing_tick` | — | inside `enter_one_cck` |
| `chip` | `am_chipset_tick` whole | — | inside `enter_one_cck`; minus the nine engines (session 2, same model) = the tick's own glue |

Derived: **bus glue** = `cck` − `tim` − `chip` (per colour clock);
**step glue** = the whole run − `cpu` − `cck:elapse` − `cck:debt` (the
grant-loop CCKs are inside `cpu`). The run order puts `cal` then the
four session-3 slots FIRST, so a short session (five runs) yields the
40% datum; the nine engines follow (runs 5-13).

## Byte-identity and build

`AM_ENGINE_PROF_BEGIN/END` around the six new sites (one CPU, three
CCK, tim, chip) expand to nothing without `AM_ENGINE_PROFILE`. Proven:
`build-rpi4/kernel8.img` rebuilt from the session-3 tree is
`d1d4834c7d0a19e68f2152cd1ffcc64501c290fa7a454252cf677dcfd6f0a1c8`,
515,760 bytes — identical to the pre-instrument shipped image. Research
image `build-rpi4-pmu/kernel8.img` **525,212 bytes**, sha256
`a8d10761aac95e84…`, static checks 14/14. `am_bus.c` and `am_machine.c`
carry the same OFF-by-default include the frozen `am_chipset.c` does.

## Hand-off (Francesco's, one boot — combinable with R0440's session)

Independent of R0440: this profiles the MODEL, which is byte-identical
between `main` and R0440's branch (R0440 touches only `src/hal/rpi4`).
Build from `main`: `cmake --build build-rpi4-pmu` → the 525,212-byte
image. Boot, capture the `=== Aminds R-PMU/3 ===` block; the `cpu`,
`cck` (three classes), `tim`, `chip` lines are session 3's datum. If
the session is short, the five runs after `cal` are enough; the nine
engines can wait for another boot.

## Result

*Awaiting the capture.*
