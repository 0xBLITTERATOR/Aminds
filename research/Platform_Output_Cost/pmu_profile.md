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

| engine | raw cyc/CCK | net cyc/CCK | net ns/CCK | % of instrumented run (printed) | % of the UNinstrumented run (30.245 s ≈ 45.4e9 cycles) |
|---|---:|---:|---:|---:|---:|
| **den** | 150.009 | **141.009** | **94.0** | **39.2%** | **41.9%** |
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
