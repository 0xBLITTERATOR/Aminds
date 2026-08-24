# Release R0363
## Performance Measurement Honesty

**Release ID:** R0363 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Track:** host-side validation · **Manifest** 1.3 · **Roadmap** 1.3
**Authority:** Francesco's question of 2026-08-24 — "why does this host
run the model at 0.469x real Amiga speed, should I be worried?"

# 1. The answer, and the defect it exposed

**No — and the number was misleading.** R0362 measured 0.469x on the
CMake **Debug** build, which this repository selects by default
(`CMakeLists.txt` line 12) and which compiles with `-g` and **no
optimisation at all**. The same guest, the same machine, the same host,
built `Release`:

| Build | Wall clock for 38 s of Amiga time | Ratio |
|---|---|---|
| Debug (`-O0 -g`, the default) | 80.9 s | **0.469x** |
| Release (`-O3 -DNDEBUG`) | 15.3 s | **2.477x** |

**5.3x**, from the compiler alone. Confirmed on a second, unrelated
workload — R0359's compiled test suite, 0.456 s → 0.090 s, **5.1x**.

The defect is not the speed. The defect is that R0362 published a
performance ratio without publishing the build configuration that
produced it, which made a fact about compiler flags read as a fact
about the machine model. This release closes that.

# 2. The change

`am68k_timed_check` now detects its own build configuration
(`__OPTIMIZE__`, `NDEBUG`) and prints it on the same line as the ratio,
with an explicit warning when the build is unoptimised. A performance
number can no longer leave this project without the context that makes
it meaningful.

# 3. The secondary factor, measured and disclosed

Optimisation is the dominant term but not the only one. The dispatch
table is scanned linearly, and the timed guest's two instructions sit
deep in it:

```
SUBQ.L #1,D0  ->  row  767 of 1394
BNE.S         ->  row 1341 of 1394
```

So each delay iteration walks about 2,100 table rows. This is the cost
ADR-0017 Decision 6 disclosed and accepted when R0361 moved MOVE's 280
rows to the front: MOVE became the cheapest dispatch and everything
else moved 280 rows deeper. §7.3 ranks Performance fifth and the
decision stands — but the number is now on the record rather than in
someone's head.

# 4. What is NOT claimed

- **Nothing is claimed about the Raspberry Pi 4.** The reference target
  cannot be measured from here. Both figures above are this development
  host only, and the target's own figure is Francesco's to obtain.
- **2.477x is today's headroom, not the finished machine's.** The model
  currently runs a CPU, a clock, a bus and a memory map. Chipset DMA,
  video, audio and the blitter will consume that headroom, and the
  honest reading of 2.477x is "comfortable now, to be re-measured as
  the machine grows" rather than "solved".

# 5. Registered, not done

The linear dispatch scan is O(rows) per instruction and now walks up to
1,394 rows. A first-nibble index or a direct 65,536-entry lookup would
remove it entirely. Deliberately untouched: §7.3 ranks Performance
fifth, nothing is currently too slow, and an optimisation with no
measured need is machinery without a case. Registered here so that
whoever does need it finds the measurement already taken.

**One decision is left open for Francesco** (§6.3, ADR-0001 territory):
whether this repository should keep defaulting to `Debug`. Defaulting
to `RelWithDebInfo` would make casual measurements meaningful and keep
debug symbols; keeping `Debug` keeps the default build the most
debuggable. R0363 does not decide it — changing a repository-wide build
default is not a call this release makes on its own.

# 6. Gate trail

Gate 0/1: this document + specs/. Gate 2: N/A (no new mechanism; the
machine model is untouched). Gate 3: main session. Gate 4: both builds
exercised, `verify` unchanged at 119/119 with zero warnings, zero-diff
on the machine model. Gate 5: frozen 2026-08-24. Target: N/A.
