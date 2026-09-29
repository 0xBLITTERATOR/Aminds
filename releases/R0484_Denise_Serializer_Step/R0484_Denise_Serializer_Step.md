# R0484 — Denise's serializer step: the same three steps, without the per-bit assembly

**OPENED and IMPLEMENTED 2026-09-22** under Manifest §28.3, against benchmark 1
(*"il 100% fisso sulla demo"*), after R0481 closed two thirds of the gap on the
board (87 → 95) and the evaluation's addendum measured that the obvious Denise
skip makes things worse. Owner: performance. Register: **R-PERF1**.

## What Gate 0 found, with a profiler and not a guess

A line-level profile of the demo's heaviest phase (frames 9250–10250, five
merged passes, 1,860 samples; `docs/gate0_profile.md`) put **Denise at 35.5 %
of the machine** and, inside it, **`den_shift_cck` at a third of Denise** —
2.14 s of 6.61. One line carried 1.29 s of that: the six-plane loop's history
push, where R0445's hoist built each plane's 4-bit push from four separate
extractions of `outq[0..3]` and then took the tap's 4-bit field apart bit by
bit into `bq[0..3]` — about 150 scalar bit operations per colour clock.

The state sampler (`docs/gate0_profile.md` §2) said what the phase is: **lores,
two bitplanes, sprites quiet on 100 % of clocks, no dual playfield, HAM or
EHB**, serializer active on 56 % of clocks. Four of the six planes carry
nothing, and were shifted, pushed and disassembled all the same.

## The change — inside one helper, state and outputs identical

`den_shift_cck` computes ADR-0037 D3's steps 1–3 exactly as before; the
arithmetic is rearranged (the function's own header derives each piece):

- the four periods' push is **read straight off the serializer** — its top
  nibble in hires, `b15 b15 b14 b14` in lores — masked for dry periods;
- `den_out` is bit 0 of every plane's push, the last period's output;
- the tap's field is **spread** into four byte lanes by a 16-entry table and
  placed with one shift and one OR per plane; `bq` is unpacked once;
- **a plane whose serializer and history are both zero is left alone**: every
  value the ungated arithmetic would write back is the value it already holds.

Same signature, same one call site, same guard, same `k`. The structural check
(`tests/check_denise_structure.sh`) counts the same writers. **No ADR moves**,
on R0481's reasoning: every field holds the same value after every colour clock.

## Evidence

| criterion | result |
|---|---|
| **the R0445 oracle, unchanged** | `test_denise_hoists`: 2,506,752 colour clocks against `den_shift_reference` — PASS |
| **the cases R0445's random domain never produces** | `tests/host/test_denise_serializer_step.c` (this release's directory): all 64 zero-plane subsets, serializer-zero/history-live and the converse, a two-plane drain over 40 clocks, the quiet guard — **231,344 colour clocks, state and `bq` identical** |
| **the test bites** | five mutations applied by hand and reverted: skip on serializer-zero alone, dry mask dropped, `den_out` from the wrong bit, lores push swapped, spread lanes reversed — **each caught at family A** |
| **equivalence on real software, per step** | `tools/research/run_guest_hash.c`, extended to fold Denise's serializers, histories, latch, hold, the line being built, CLXDAT and the two flags **after every machine step**. Old build and new build over 10,300 frames of the demo: **72,491,777 steps, 729,655,258 colour clocks, the same hash at all 11 checkpoints** (`docs/hash_equivalence.md`). **Workbench 1.3, hires — 3,000 frames, 156,477,584 steps, 212,472,108 colour clocks: identical** |
| host `verify` (fresh Release build) | **rc=0, 29,552 `[PASS]`, 0 `[FAIL]`** — +5 over R0483's 29,547, exactly this test's five lines. `check_denise_structure.sh` passes unchanged |
| cross (`r0484-bench`) | build rc=0, `kernel8.img` **895,908 bytes**; cross `verify` rc=0, 40 `[PASS]`. Six `-Wstringop-overflow` hits under `-flto` at `freestanding.c:164` and `am_sha256.c:106` — I-SD15's known class, not new |

### The gain, at identical guest workload (host, min of 3 interleaved runs per window)

| phase | before | after | gain |
|---|---|---|---|
| heaviest, `bplcon0=$2000` (4 windows) | 3,493 ms | 3,293 ms | **−5.7 %** |
| `$4000`, four planes (8 windows) | 4,530 ms | 4,398 ms | −2.9 % |
| whole run to frame 10250 | 24,472 ms | 23,254 ms | −5.0 % |

**Projection for the board:** the heaviest phase read `ratio=95` with R0481;
scaled by 873/823 it projects to **~100 — the benchmark, with no margin.** The
board decides, as always.

### Measured and NOT taken: the lores pair

In lores the colour clock's periods 0/1 and 2/3 carry the same pixel, and the
per-period tail computes each twice. A runtime-checked repeat (`bq[q] ==
bq[q-1]`, odd `q`, lores) was measured on top of this change: **a further
−1.9 %** on the heaviest phase. It would touch den_tick's per-period tail,
which ADR-0042 D3 / ADR-0053 pin, and so needs an amendment with its own
Gate 2 — **not worth it for −1.9 %**. Recorded so it is not re-derived.

## Register

| id | item | owner / trigger |
|---|---|---|
| **R-DS1** | The gain is a host measurement projected through the ~5.2 proxy; the projection lands ON the benchmark with no margin | Francesco; trigger: `ratio=` through frames 9250–10250 on the next sitting |
| **R-DS2** | The per-step hash proves equivalence on two workloads (the demo, Workbench); the oracle tests prove it on the function's whole input structure | performance; trigger: any Denise divergence between board and host |

---

## Gate 5 — FROZEN 2026-09-29 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

§32.1 functional: the serializer's three steps without the per-bit assembly; commit `88a08ec8` (2026-09-22); the per-step hash proves equivalence on two workloads (R-DS2). §32.3 validation: host `verify` (fresh Release build) `rc=0`, 29,552 `[PASS]`, 0 `[FAIL]`; cross build `rc=0`, `kernel8.img` 895,908 bytes, cross `verify` 40 `[PASS]`; bare-metal — `r0484-bench`, captures 2 and 3 of 2026-09-22 (commit `074c6acf`): persistence and typing confirmed, the demo's heaviest phase at **98** (from 95). **Benchmark 1 was not met by this release either, and is recorded as missed** (see R0481's block). §32.4: **R-DS1**, **R-DS2** carried. Frozen on this evidence by R0502.
