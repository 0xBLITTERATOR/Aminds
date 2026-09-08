# PGO / code-layout — host research (2026-09-08)

**Activity:** Research (Roadmap §6 — no Gates, no Freeze, may be discarded).
**Question:** does profile-guided optimisation (PGO) on top of the shipped
`-O3 -flto` speed up the Aminds model? It is the one lever that attacks the
~40% interpreter/loop slice without touching a line of semantics (byte-
identical output), so it was worth a cheap host measurement.

**Environment (label discipline):** `MEASURED ON QEMU/M1` — the research host
is a QEMU VM on Apple Silicon (`systemd-detect-virt`=qemu, 4 vCPU),
`cc (Debian 14.2.0)`. Absolute ratios are host-specific; PGO's effect is
strongly microarchitecture-specific, so the A72 result is `TO VERIFY` (but
see the recommendation — the negative here does not justify a target session).

**Workload:** the frozen busy guest (`build/busy68k.bin`, 26,885,971 steps /
134,784,170 CCK = 38.001 s Amiga) — the RTF-3 compute referent, and the
correct referent for a compute-cost lever (unlike dirty-line skipping, whose
benefit the busy guest's static display cannot represent).

## Method

Three CMake Release builds of `am68k_timed_check` + `aminds_machine`:
1. **baseline** `-O3 -flto` (the target's shipped optimisation);
2. **generate** `-O3 -flto -fprofile-generate` → run the busy guest once
   (8 `.gcda` produced into a shared `-fprofile-dir`);
3. **use** `-O3 -flto -fprofile-use -fprofile-correction` (profile trained
   AND tested on the SAME busy guest — PGO's ideal case).

Profile genuinely applied: the use binary differs in size (854,904 vs
723,968 bytes) and no missing-profile/coverage-mismatch fallback occurred.

## Result — MEASURED ON QEMU/M1

Interleaved wall-clock (busy guest, seconds; lower = faster):

| run | baseline `-O3 -flto` | PGO |
|----:|---------------------:|----:|
| 1 | 5.403 | 5.263 |
| 2 | 5.110 | 5.256 |
| 3 | 4.975 | 5.263 |
| 4 | 4.967 | 5.262 |
| 5 | 4.963 | 5.266 |
| 6 | 5.243 | 5.263 |
| **best** | **4.963** | **5.256** |
| **median** | **~5.04** | **~5.262** |

- **PGO is ~4-6% SLOWER**, not faster (best-case 4.96 vs 5.26 = +5.9%;
  median ~5.04 vs 5.26 = +4.4%).
- PGO's wall time is nearly noiseless (σ ≈ 0.004 s) while the baseline swings
  4.96-5.40 s (QEMU scheduling). The tight PGO cluster confirms a different,
  stable code layout was applied — the slowdown is the layout, not noise.
- **Even under PGO's ideal condition** (trained on the exact workload it is
  measured on), it produced no gain. GCC's static `-O3 -flto` heuristics on
  this interpreter's dispatch already lay the hot path out at least as well
  as the profile does here; PGO's block reordering pessimised it slightly.

## Determinism (a side finding, valid)

The model is **bit-identical across all three builds and every run**:
26,885,971 steps / 134,784,170 CCK, always. -O3, LTO, instrumentation and
PGO change codegen but not the modelled result — the determinism the
multicore prompt demands is already robust to aggressive compiler transforms.

## Conclusion — PGO is NOT a lever (negative result)

Under current evidence PGO does not speed up Aminds and carries real cost
(on bare metal the `.gcda` must be extracted over UART, or approximated from
a host proxy). It is neutral-to-negative on host even in its best case. **Do
not pursue PGO, and do not spend a target session on it**, unless some new
evidence (e.g. an A72-specific reason to expect a win) emerges. The A72
result is formally `TO VERIFY`, but a lever that loses under ideal training
on the development host does not clear the bar for the project's scarcest
resource (a target boot).

**Where the compute lever actually is, then:** the big compute slice is the
model itself (Denise 42.6%, interpreter/loop ~40%), and PGO — the cheapest,
semantics-free way at it — does not move it. Real compute-side recovery
therefore means the model-side levers already recorded (Q-DN-COST on Denise's
in-window cost; a per-line rather than per-CCK Denise-idle mode) with their
golden-verification cost, or algorithmic restructuring — not a build-flag
change. The cheap wins remain on the presentation side (the LUT, then
dirty-line skipping / Core-1 offload).
