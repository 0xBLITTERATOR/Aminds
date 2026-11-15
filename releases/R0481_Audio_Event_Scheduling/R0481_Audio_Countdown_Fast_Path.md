# R0481 — Paula's countdown fast path: a quarter of the machine's cost, removed without changing a bit

**OPENED and IMPLEMENTED 2026-09-21** under Manifest §28.3, against the benchmark
Francesco set that day: *"il 100% fisso sulla demo"*. Owner: performance.

*(The folder is named `Audio_Event_Scheduling` because that is what Gate 0 set
out to build. Gate 0 found something smaller and better, and the name is left as
the record of the intent rather than quietly changed — identifiers are
permanent, §10.1.)*

## What Gate 0 found

The evaluation (`docs/research/2026-09-21_performance_evaluation.md`) measured
Paula's audio at **about a quarter of the machine's whole cost** on a
four-channel demo, and proposed event scheduling: evaluate a channel at its
period expiry instead of every colour clock.

**Reading the state machine showed that no scheduling is needed.** In the two
output states, 010 and 011, `aud_arc`'s entire effect on almost every colour
clock is one line —

```c
if (!perfin) { chipset->aud_percnt[channel]--; return; }
```

— but it reached that line only after computing `on`, `napnav` (two ADKCON
tests), `lenfin` and `dat`, entering a `switch`, and was then followed by
`aud_requiet`. **Every one of those is a pure read**, and `aud_requiet` in an
output state can only re-clear a quiet bit that is already clear.

## The change

`aud_tick` tests for that case first and performs the same decrement:

```c
if ((st == AM_CHIPSET_AUD_OUT_HI || st == AM_CHIPSET_AUD_OUT_LO)
        && chipset->aud_percnt[channel] != 1u) {
    chipset->aud_percnt[channel]--;
    continue;
}
```

**Nothing is deferred, batched or made lazy.** Every field of every channel holds
the same value after every colour clock as before. That is why **no ADR moves**:
event scheduling with a lazily materialised counter would have changed the
model's observable state between events and needed an amendment with its own
Gate 2; this does not. It is the smaller of the two designs and it is the one
§6.5 asks for.

> **[Annotated by ADR-0041 Amendment A1 (R0559), RATIFIED by Francesco 2026-11-15, in place and not deleted:** *"Nothing is deferred, batched or made lazy"* is true of R0481 and **false of R0559**, which defers exactly this decrement between a closed set of observation points; A1 is the amendment *"with its own Gate 2"* that this paragraph said such a design would need. The fast path above still runs, on the evaluated colour clocks. The code comment says the same (`src/machine/am_chipset.c`, `aud_tick`).**]**

Two edges were checked rather than assumed: with `aud_percnt == 0` both versions
decrement into the same 16-bit wrap, and an out-of-range state still falls into
`aud_arc`'s `default`, exactly as before.

## Evidence

| criterion | result |
|---|---|
| the audio suite, **unchanged** | host `verify` **rc=0, 29,533 `[PASS]`, 0 `[FAIL]`** — the same count, because no assertion was touched |
| **equivalence, proved and not argued** | `tools/research/run_guest_hash.c` folds the four channels' period counters, length counters, states, output samples, pending and request flags, `aud_quiet`, INTREQ, the PC and the colour clock into a hash **after every machine step**. Old build and new build over 10,300 frames of a four-channel demo: **72,491,777 steps, 729,655,258 colour clocks, and the same hash at all 11 checkpoints** |
| **the gain, at identical guest workload** | every 250-frame window executes the same number of steps in both builds, so the comparison is like for like |
| cross | build rc=0, `kernel8.img` 887,084 bytes; cross `verify` rc=0, 40 `[PASS]` |

| demo phase | host ms / window: before → after | gain | board capacity: measured → projected |
|---|---|---|---|
| heaviest, `bplcon0=$2000` | 1,140 → 873 | **−23.4 %** | **0.87× → ~1.14×** |
| `$6400` | 915 → 753 | −17.7 % | 0.985× → ~1.20× |
| `$4000` | 802 → 608 | −24.2 % | 1.14× → ~1.50× |
| raster wait, `$4400` | 931 → 775 | −16.7 % | 0.965× → ~1.16× |
| whole run | 51.9 s → 42.7 s | −17.9 % | |

The projection scales each phase's **own measured board capacity** by the host's
before/after ratio, which the evaluation showed to be a steady proxy.

**The measured bound was −30 %; this captures −23.4 %.** The rest is the
per-colour-clock loop itself, which stays.

## What it does and does not claim

**It projects the demo's worst phase above 1.0× on the board — the benchmark —
and it projects it at ~1.14×, a hair under RTF-3's 1.15× margin.** That is a
projection from a host proxy. **The board decides**, and B3 on the next sitting
is where it does: `ratio=` must read 100 through frames 9250–10250, where it
read 87.

If the margin proves thin, the evaluation ranks what is next — Denise (~21 %)
and the line-mode blitter (~14 %) — and neither is started: the standing rule is
to go to the target and re-measure, not to stack optimisations on a projection.

## Register

| id | item | owner / trigger |
|---|---|---|
| **R-AF1** | The gain is a HOST measurement and a projection to the board through a proxy factor of ~5.2 (range 5.0–5.4) | Francesco; trigger: his next sitting — `ratio=` through the demo's frames 9250–10250 |
| **R-AF2** | The per-step hash proves equivalence on ONE workload. It is a strong one — four channels, 72 M steps, period expiries, DMA restarts and audio interrupts all exercised — but it is one | performance; trigger: any audio-dependent divergence between board and host |

---

## Gate 5 — FROZEN 2026-09-29 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

§32.1 functional: Paula's countdown fast path, implemented at commit `7d6f55fc` (2026-09-21) — the per-step hash proves the output identical on the demo workload (R-AF2 states the bound). §32.3 validation: host `verify` `rc=0`, 29,533 `[PASS]`, 0 `[FAIL]`, unchanged count; cross build and cross `verify` `rc=0`, 40 `[PASS]` (table above); bare-metal — the demo ran on the board with this release on 2026-09-22 (register: *"THE DEMO ON THE BOARD WITH R0481 — benchmark 1 NOT met"*, commit `24804471`). **The criterion this release was opened against — Francesco's benchmark 1, `ratio` fixed at 100 on the demo — was NOT met by it and is recorded as missed**: the heavy phase read 95, then 98 with R0484, then 95 again with R0496 (R0499-OQ1, discharged: the price of ADR-0036 A2's correctness). The release is functionally complete and correct; the benchmark belongs to the machine, not to this release, and under Manifest v2.0 it is the Frozen Reference's baseline to record, not to improve. §32.4: R-AF1, R-AF2 carried. Frozen on this evidence by R0502.
