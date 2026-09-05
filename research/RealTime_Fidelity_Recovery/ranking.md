# Ranking — what can be ordered today, and what cannot

**Rule (Prompt 2 §7):** a confident order built on inference is a
worse outcome than an honest "cannot be ordered without measurement X".
Every row states the basis: **M-host** (measured on the host proxy),
**M-target** (measured on the target, captured), **I** (inferred),
**structural** (follows from the code's shape without measurement).

## A0. After the M1 session (2026-09-04, `attribution.md` §7)

The order is decided by measurement: **RTF-3 first** (91% of the
target's per-clock cost is the idle engines' visits; Denise alone 86%),
and it was already under way — R0432 and R0433 are frozen; their target
figure is session 2's first capture. **RTF-2 is blocked**: the four
build-reserve images do not boot (cause unknown — three diagnostics
prepared). Two new rows enter the table: the ARM clock (≈ 1.0 GHz
measured by cycles/ns — a platform-layer lever or a throttle, to be
told apart by the mailbox queries) and the PMU instrument's 32-bit
overflow (repaired). The cost class stays undetermined until session 2.

## A0000. After session 4 (2026-09-05, `attribution.md` §10)

**The busy machine is at 0.81× on the target — below the real-time
floor.** The three RTF-3 gates buy nothing here (they disengage under
load by construction); the 348 ns/CCK is the genuine cost of a working
display, Copper and audio. The criterion is met for the idle machine
(1.70×) and failed for the busy one, which is the §4.5.1 crossing this
exercise existed to find. The ranked lever is now **RTF-2, the build
reserve, spent by need not opportunity** — projected 1.06× busy, to be
measured (BUSY_O3_MCPU_LTO, session 5). Beyond it, E1 (structure, its
own ADR) is the only lever whose ceiling exceeds the busy deficit. The
decision is Francesco's (§10.2).

## A000. After session 3 (2026-09-05, `attribution.md` §9)

Two questions settled by the overflow-safe PMU. **Cost class:
instruction-bound** (IPC 2.16, misses ~0), so the ranked lever now is
**RTF-2, the build reserve** — measured on the target at −16% (`-O3`)
to −24% (`-O3 -mcpu -flto`, 2.11×) — ahead of any further gating and
ahead of the structural E1 for return-per-risk, and Group C1 (hot/cold
split) is dropped (zero L1D refills). **The clock is not a lever**: the
core boosts to 1.5 GHz and is not throttled (the 1.0 GHz reading is
refuted). RTF-3's three gates are frozen; the idle machine is at 1.70×,
2.11× with the reserve spent. The one thing still unranked is the busy
machine, which needs a busy frozen guest before any of this can be
ordered against the workload that matters.

## A00. After session 2 (2026-09-04, `attribution.md` §8)

The two RTF-3 gates measured on the target: **140.4 s → 23.5 s, 0.27× →
1.61×**. The remaining idle cost above the floor is 84.6 ns/CCK, and the
ungated serial engine alone measured 88 ns/CCK in session 1 — **A3, the
serial gate, is RTF-3's next release and the first-ranked lever now.**
The reserve boots (session 1's silence not reproduced); `-O3
-mstrict-align` measured −15%: RTF-2 is unblocked on the boot ground and
waits for session 3's plain figures and for Francesco's decision to
spend. The clock query and the cost class are still owed to session 3.

## A. Ordered today (as written before the session; superseded where §A0/§A00 say)

| rank | lever | basis | why it sits here | sessions |
|---|---|---|---|---|
| 1 | **RTF-1 characterisation** (the twelve-image session, `attribution.md` §5) | structural | every other row's order depends on it; it costs one session and spends nothing | 1 |
| 2 | **A1 Denise idle gate** — but only as an *input to the Denise owner's Gate 2*, and only in the equivalence-preserving form | M-host: +42 ns/CCK across R0427–R0429 = 2/3 of the growth since R0396; the `NO_DENISE` variant gives the HEAD figure | the largest single idle cost by a factor of six over the next; **zero return on a live display**, so it protects the idle case (boot, text screens) and nothing else | shared |
| 3 | **A2 audio quiescence gate** | M-host: +6.61 ns/CCK at R0413; `NO_AUDIO` gives the HEAD figure | the second single item; its equivalence proof is the simplest (an idempotent reload in IDLE) | shared |
| 4 | **D1 O(1) memory decode** | structural + M-target: bounded by R0375's 37.8 ns/CCK (CPU + memory), a per-bus-cycle cost, not part of the chipset growth | real, scales with CPU activity (which a busy machine has more of, not less), but cannot be first: its ceiling is below the deficit | shared |
| 5 | **A3 serial gate** | M-host: within R0417's +1.95 ns/CCK | small and safe | shared |
| — | A4 fixed-slot prologues, D2 `claims_any` | M-host: below the per-item noise (`host_variants.csv`) unless the variants say otherwise | recorded, not recommended | — |
| — | C2 block mapping | structural: already in place (`mmu.c`, 1 GiB blocks) | closed | — |
| — | Group F (instant blit, Copper caching, CCK dropping, lazy CCR) | Manifest §19.6, §19.5, §17.7 + governor rule, §20.2/§15.5 | excluded by citation | — |

## B. Cannot be ordered without measurement X

| levers | X | why | who produces X |
|---|---|---|---|
| **B1/B2/B3 (the reserve) against A1/A2/E1** | the target's own figures for O3, O2_MCPU, O3_MCPU, O2_LTO, and the cost class (set 1: IPC, refills, mispredictions per CCK) | the host proxy already runs at `-O3`, so it cannot measure `-O3`; and whether the compiler or the structure is the cheaper lever is exactly the cost-class question — a memory-bound loop gains little from `-O3` and may lose I-cache to it | RTF-1 |
| **E1 next-event scheduling against A1** | whether an idle line's cost is dominated by Denise's four periods per CCK (then A1 alone recovers most of it) or by the sum of every engine's prologue plus the tick's own overhead (then only E1 does) | `NO_DENISE` vs `NO_ENGINES` on the target answers it: the gap between them is the non-Denise per-CCK floor E1 would remove | RTF-1 |
| **C1 hot/cold split** | `L1D_CACHE_REFILL` and `L2D_CACHE_REFILL` per CCK (set 1), `L1D_CACHE` accesses (set 2) | a layout change buys nothing if refills per CCK are already near zero; it cannot be measured on the host (different cache) | RTF-1 |
| **C3 decode memoisation** | superseded by D1 if D1 is taken; otherwise the same X as D1 | — | RTF-1 / RTF-3's Gate 2 |
| **the order of RTF-2 and RTF-3** | the cost class and the per-visit share | Francesco's condition 3: an output of RTF-1, never an input | RTF-1 |

## C. What is deliberately left unspent, and under what condition it gets spent

- **The build reserve (B1/B2)** — unspent until RTF-1 has measured it
  AND the ordering rule has said the deficit is not structural, AND
  Francesco has decided to spend the one-shot reserve knowing Platform
  Output then lands without it.
- **LTO (B3)** — not part of the registered reserve; measured in RTF-1;
  spent, if at all, with B1/B2 in RTF-2 under the same conditions.
- **E1** — unspent until RTF-3's figure misses the criterion and RTF-1
  has shown the deficit is per visit; then an ADR of its own.
- **A1 in any form that changes when a CLXDAT bit or a Display line is
  written** — never; only the equivalence-preserving form, through the
  Denise owner's Gate 2.
- **SMP** — removed from consideration until the criterion (≥ 1.25×
  with the reserve unspent) is met.

## D. The single lever spent first, and its cost

**None is spent first; RTF-1 is run first**, at one session, because
the only levers whose return is known today are A1 and A2 (host proxy,
idle case), and both have zero return on the machine the project is
building toward (a live display, sound playing). Spending them first
would recover the idle figure and teach nothing about the busy one.
The first lever *spent* is whichever RTF-1's rule selects; if RTF-1
cannot run soon, the safest lever to spend without it is **A2 (audio
gate)**: measured on the host, the simplest equivalence proof, no
reserve consumed, no ADR amended — and it recovers about a tenth of the
growth, not the deficit.
