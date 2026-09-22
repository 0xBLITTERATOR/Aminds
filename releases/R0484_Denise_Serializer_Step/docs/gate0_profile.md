# R0484 Gate 0 — the profile that chose the target, and the two bounds

Research-grade instruments (Roadmap §6): `tools/research/run_guest_perf.c`
built on the host at `-O3 -g -pg`, the real Kickstart 1.3 and the demo
diskette read in place, `moncontrol()` restricting gprof's samples to frames
9250–10250 (the heaviest phase, `bplcon0=$2000`). Five passes merged with
`gprof -s`; `gprof -l` for lines. Host: the development machine, not the
board; relative figures only, per the standing measurement rule.

## 1. Where Denise's time was (before this release; 1,862 samples of 10 ms)

| | seconds | share |
|---|---|---|
| all sampled | 18.62 | 100 % |
| **Denise** (`den_*`, `spr_tick`) | **6.61** | **35.5 %** |
| `den_tick` (self, tail inlined) | 2.48 | |
| **`den_shift_cck`** | **2.14** | 11.5 % of the machine |
| `den_colour` | 0.53 | |
| `den_emit` | 0.42 | |
| `den_flush` | 0.32 | |
| `den_collide` | 0.25 | |
| `spr_tick` | 0.19 | |
| `den_window` | 0.15 | |
| `den_sprites` | 0.06 | |

Hot lines: `den_shift_cck:8746` (the history push and `bq` assembly loop)
**1.29 s**; `den_tick:9066` (the window compare) 0.75; `den_tick:9094`
(colour selection) 0.53; `den_tick:9201` (the `den_pf_quiet` re-derivation)
0.47; `den_emit:9012` 0.40; `den_shift_cck:8684` (the `outq` gather) 0.32.

## 2. What the phase is (state sampled after every machine step, 5,318,016 samples)

`pf_quiet` 44.1 %, `spr_quiet` **100 %**, hires 0 %, any sprite armed 0 %,
dual playfield / HAM / EHB 0 %; `DIWSTRT=$2281`, `DIWSTOP=$36C1`;
`bplcon0=$2000` — **two bitplanes, lores, sprites idle**. Four of the six
planes carry nothing on every colour clock of the phase.

## 3. Bounds measured (min of 3 interleaved runs per 250-frame window)

| build | heaviest phase (4 windows) | `$4000` phase (8 windows) | run to 10250 |
|---|---|---|---|
| before | 3,493.0 ms | 4,529.8 | 24,471.6 |
| **this release** (`den_shift_cck`) | **3,292.6 (−5.7 %)** | 4,398.4 (−2.9 %) | 23,253.7 (−5.0 %) |
| + lores pair repeat (NOT taken) | 3,224.3 (−1.9 % more) | 4,333.7 | 23,005.4 |

The lores pair repeat: on an odd period in lores with `bq[q] == bq[q-1]`,
re-emit the previous period's colour, code and presence and skip the colour
selection, the sprite merge and the collision (all read-only on odd periods,
and idempotent where they write). Exact, and cheap to prove — but it changes
the per-period tail ADR-0042 D3 / ADR-0053 pin, so it is an amendment with a
Gate 2 of its own, and −1.9 % does not buy one.

### 3b. A second bound after the release, also not taken

`dsk_tick` shows 2.8 % with the drive idle. An exact early return
(`dsk_active == 0 && dsk_wser_run == 0` — the slot block is skipped and the
serializer boundary returns at its first line, so nothing is written) was
measured: heaviest phase **3,289.7 → 3,306.9 ms — no gain, inside the noise**.
The 2.8 % is sample skid onto a call the compiler already reduces to a few
tests; there is nothing there to remove. Recorded so it is not tried again.

The other per-clock bookkeeping (`aud_tick` 8 % for four live channels,
`bpl_tick` 7 % inside the display window) cannot be bounded by a crude skip:
skipping either changes what the guest sees (audio interrupts drive the
music player; bitplane fetch drives the picture) and the workload diverges,
which invalidates the comparison. Their ceiling can only be measured by an
exact deferral — which is the structural step, and a design.

## 4. After this release (4 merged passes, 1,432 samples)

Denise **28.4 %** of the machine (from 35.5 %); `den_shift_cck` 0.93 s of
4.07 (from 2.14 of 6.61 — per pass, 0.43 → 0.23 s). What remains is the
per-period tail — `den_tick` 1.24, `den_collide` 0.46, `den_colour` 0.41,
`den_emit` 0.39, `den_sprites` 0.24 — spread thin over several sites, with
no single line above 0.35 s. **The next lever in the model is no longer
Denise's arithmetic**; it is the per-colour-clock structure itself (one
`den_tick` per clock, four periods each), and that is architecture.
