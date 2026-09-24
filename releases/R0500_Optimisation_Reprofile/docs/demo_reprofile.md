# The demo's heavy phase, re-profiled on the shipped code — and the correction it forces

**MEASURED, HOST.** `run_guest_perf.c` at `-O3 -g -pg`, Kickstart 1.3 +
`Capricorn One (Cydonia).adf` read in place, **five passes merged**,
**`gprof -l`** (never `-p`: see the method finding in
`workbench_profile.md` §0). `moncontrol()` on **frames 9000–10000** —
the **interior** of the `bplcon0=$2000` phase on this build.

## 0. The window R0485 used no longer matches the phase

**On the shipped code the `$2000` phase runs frames 8750–10000.** R0485 §6
profiled **9250–10250**, so its last 250 frames now fall in `$6400`, a
different phase. The plan's whole target table was therefore built on a
window that mixes two phases on today's code. **This alone justifies
O-1's existence and vindicates phase-anchoring over frame-anchoring**,
which R0499's seventh blind Gate 2 forced.

## 1. The re-ranked table

| group | **demo, shipped** | R0485 §6 (stale) | Workbench boot |
|---|---|---|---|
| **Denise** (`den_*`) | **26.37 %** | 27.3 % | 32.50 % |
| **blitter** (`blt_*`) | **15.85 %** | 14.3 % | 0.55 % |
| **PLUMBING, total** | **16.45 %** | ≈ 16.2 % | **34.89 %** |
| bitplane DMA (`bpl_*`) | 9.66 % | 11.2 % | 8.67 % |
| audio (`aud_*`) | 8.75 % | 9.4 % | 1.61 % |
| memory | 2.27 % | — | 1.23 % |
| CPU execution proper | 2.22 % | — | 0.71 % |
| **Copper** | **2.22 %** | 2.0 % | 3.77 % |
| **disk** | **2.10 %** | 4.1 % | 2.68 % |
| **sprite** | **1.10 %** | 1.1 % | 2.36 % |
| **serial** | **0.87 %** | 0.9 % | 0.55 % |
| **CIA** | **0.59 %** | 0.7 % | 0.66 % |
| audio filter (R0498) | 0.23 % | — | 0.30 % |
| `_init` / unattributed | 4.65 % | 2.2 % | 8.25 % |

## 2. The correction: O-3's Workbench ranking does NOT transfer

`workbench_profile.md` §3 said O-3 should be re-ranked above O-2 because
the plumbing measured **34.89 %** there, against the plan's 16.2 %.
**On the demo the plumbing is 16.45 % — the plan's figure was right, and
the Workbench reading was workload-specific.** The reason is exact and
measurable:

| symbol | demo calls | Workbench calls | ratio |
|---|---|---|---|
| `am_machine_step` | 30,615,530 | 338,055,100 | **11.0 × fewer** |
| `am_cpu_request_autovector_interrupt` | 30,615,530 | 338,055,100 | **11.0 × fewer** |
| `am_timing_tick` | 354,120,200 | 354,120,100 | **identical** |

**The plumbing splits into two kinds, and only one of them transfers
between workloads.** The **per-STEP** part — `am_machine_step` and the
interrupt request, which cost 10.26 points on Workbench — costs **0.79
points on the demo**, because the demo's guest spends its time inside
long blits and DMA waits rather than executing instructions. The
**per-CLOCK** part — chipset dispatch, timing, bus — is 15.66 points on
the demo and does transfer, because `am_timing_tick`'s call count is
**identical on both workloads to within 100 calls**: colour clocks do not
care what the guest is doing.

**Consequence for O-3:** its target is the **per-clock** dispatch, worth
≈ 15.7 points on the workload that misses benchmark 1. The per-step
interrupt derivation — the 6-point prize the Workbench profile seemed to
offer — is worth **under one point** where it matters. **O-3 stays where
the plan put it and is not promoted.** The Workbench claim is withdrawn.

## 3. O-2, re-measured on the workload that decides

The ungated idle participants on the demo: Copper **2.22 %** + disk
**2.10 %** + sprite **1.10 %** + serial **0.87 %** + CIA **0.59 %** =
**6.88 host points** (the plan estimated ≈ 7.9 from the stale table;
Workbench reads 9.47). **O-2's thesis holds on all three readings and its
size on the deciding workload is ≈ 6.9 points.**

Note `serial` at 0.87 % **despite R0434's gate**, and `audio` at 8.75 %
despite R0432's: the existing gates do not eliminate a participant, they
reduce it. O-2's Gate 0 must establish, per participant, what the
shipped gates already cover before promising anything.

## 4. What did NOT move, and what did

- **Denise remains the largest single participant** on every workload
  measured: 26.37 % here.
- **The blitter rose**, 14.3 → 15.85 %. Not interpreted here: shares are
  shares, and this phase's total host cost rose ≈ 4.6 % under R0496
  (R0499-OQ1's discharge). Whether the blitter's absolute cost moved is a
  question this profile cannot answer and O-6's Gate 0 must.
- **R0498's filter costs 0.23 %** on the demo over 5,533,130 calls —
  measured, not estimated, and consistent with the 0.30 % on Workbench.
  **It does not account for a board point on its own**, which is
  evidence for, but not proof of, the `r0498-stage` ladder's verdict.

## 5. Disclosures

- **Host, not board.** Brief §19: no conversion in either direction.
- **`_init` and unattributed residue is 4.65 %**, left as its own row.
- Five passes merged by `gprof -s` before shares are computed, so no
  per-pass spread is available here; the spread that matters for
  between-build comparison is `host_ms`, reported by
  `tools/research/oq1_grant_cadence.sh`.
