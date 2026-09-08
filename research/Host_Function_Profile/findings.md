# Host function-level profile of the busy guest (2026-09-08)

**Activity:** Research (Roadmap §6 — no Gates, scartabile). **Question:** at
FUNCTION granularity (the target PMU profile was per-ENGINE), where does the
busy guest's compute time actually go on host — is the ~40% the per-engine
instrument left "unprofiled" a concentrated, semantics-neutrally-optimisable
hotspot, or diffuse?

**Environment:** `MEASURED ON QEMU/M1` (gprof; `cc (Debian 14.2.0)`). Built
`-O2 -pg -g -fno-omit-frame-pointer` (no `-flto`, so functions stay distinct
for attribution — a different inlining shape than the shipped `-O3 -flto`, so
this LOCATES the hot region, it is not an absolute timing of the shipped
build). Workload: the frozen busy guest (26,885,971 steps / 134,784,170 CCK).

## Flat profile (gprof, self-time)

| self % | calls | function |
|-------:|------:|----------|
| **68.8** | 134,784,170 | **`am_chipset_tick`** (once per CCK) |
| 2.7 | 134,784,170 | `am_timing_tick` |
| 2.7 | 26,885,972 | `am_bus_instruction_boundary` |
| 2.6 | 40,330,957 | `am_bus_cpu_cycle` |
| 2.4 | 134,431,714 | `timed_byte_read` |
| 1.8 | 40,328,459 | `am_memory_read16` |
| 1.7 | 54,122,256 | `enter_one_cck` |
| **1.5** | 26,885,971 | **`am_cpu_execute_instruction`** (the CPU interpreter) |
| 1.5 | 40,329,755 | `path_word_read` |
| ~1.0 ea | — | `handle_subq_l_dn`, `am_machine_step`, `am_memory_storage_read16` |

(`_init` 5.1% and `handle_beq` 2.9%/30-calls are gprof sample-histogram
artefacts, not real work — the exact `mcount` call counts are trustworthy;
the dominant `am_chipset_tick` signal is unambiguous on both self-time AND its
134M call count.)

## The decisive finding — the engines ARE `am_chipset_tick`, and the CPU is not the cost

The call graph confirms `den_tick`/`bpl_*`/`copper_*`/`aud_*` do **not appear
as separate functions** — at -O2 they are **inlined into `am_chipset_tick`**,
whose only non-inlined children are tiny (`am_memory_storage_read16` 0.06 s,
`am_cia_e_tick` 0.01 s, `blt_area_word` 0.01 s). So `am_chipset_tick`'s ~69%
self-time IS the engines' compute, and it matches the target PMU per-engine
sum (Denise 42.6 + aud 8 + bpl 6 + cop 1.3 ≈ 58%, plus the chipset-tick glue).
An independent host tool corroborates the target PMU profile.

**Two conclusions, both decision-relevant:**

1. **The CPU interpreter is negligible (~1.5% self).** This CORRECTS an
   earlier loose framing in this project's notes ("interpreter/loop ~40%"):
   the ~40% the per-engine PMU instrument had not attributed to a named engine
   is NOT the CPU interpreter — it is the chipset-tick glue + timing + bus +
   memory, and the single dominant term inside it is the per-CCK chipset
   advance itself. `am_cpu_execute_instruction` and the `handle_*` opcode
   handlers together are a low-single-digit percentage.

2. **No interpreter-level lever can matter.** Computed-goto dispatch, opcode
   handler tuning, a faster decode table, or PGO on "the interpreter" cannot
   move a 1.5% term — which is consistent with, and explains, the PGO
   negative (`research/PGO_Layout/findings.md`): there was no interpreter
   hotspot for a profile to help. The compute cost is concentrated, not
   diffuse, and it sits in the per-CCK chipset tick.

## Consequence for the lever list

The only compute-side lever with meaningful headroom is **reducing
`am_chipset_tick`'s per-CCK cost, i.e. Denise (Q-DN-COST)** — model-side,
golden-verified, gated on the representative-guest `den_tick` re-measure
(needs the target PMU). There is no cheap, semantics-neutral compute win
hiding in the CPU, memory, bus, or dispatch paths — the profile rules them
out. The cheap wins remain on the PRESENTATION side (the LUT R0442, then
dirty-line skipping / Core-1 offload); the big compute term (Denise) is
expensive to touch and stays behind its existing gates.

This is a locating result: it tells us where NOT to look (the CPU/dispatch),
confirms the target PMU independently, and leaves the standing lever list
unchanged — but now on measured, not assumed, ground.

## Addendum — den_tick anatomy: den_collide is ~HALF the model (2026-09-08)

To split Denise cleanly, TWO builds were used. The first, a global `-O2 -pg
-fno-inline`, was **discarded as distorted** — with every helper a real call,
the flat profile was dominated by the call overhead of billion-call helpers
(`aud_requiet` 539M, `blt_line_pixel` ~961M), so its self-% and its apparent
"den_collide 3.4%→9.8% busy→busy_real" delta were **artefacts of that
distortion, not real** (an earlier draft of this addendum reported that delta;
it is retracted here).

The clean measurement is a **targeted** build: `-O2 -pg` with `noinline` on
ONLY the five Denise functions (`den_tick`, `den_colour`, `den_sprites`,
`den_collide`, `den_load`), everything else inlined as shipped. This resolves
Denise without the global call-overhead distortion.

**Result — `den_collide` (collision detection) is ~half the entire run, on
BOTH guests:**

| build / guest | `den_collide` self% | `am_chipset_tick` self% | sum |
|---|---:|---:|---:|
| Denise-noinline, **busy** (uniform) | 47.3 | 20.4 | 67.7 |
| Denise-noinline, **busy_real** (repr.) | 50.0 | 22.6 | 72.5 |
| fully inlined, busy / busy_real (reference) | — | 68.8 / 70.7 | — |

**Cross-check:** in the fully-inlined build the engines are all inside
`am_chipset_tick` (68.8% busy / 70.7% busy_real); splitting out den_collide
gives den_collide + am_chipset_tick = 67.7% / 72.5% — the SAME totals. So
den_collide's ~half-the-run self-time is real, not noinline overhead.

**Corrected conclusion:** collision detection (`den_collide`) is the single
dominant hotspot in the whole model — **~47-50% of the run — and it is NOT
strongly workload-sensitive between these two guests** (uniform vs non-uniform
playfield move it only ~47→50%). This overturns the retracted "collision is
cheap on the uniform guest / expensive on a real bitmap" reading. `den_collide`
runs once per display period, unconditionally, computing collision bits for
every pixel even though CLXDAT is rarely read; even its 3-operation closed-form
fast path (code=0/present=0, `am_chipset.c:7347`) aggregates to ~half the run
at that call frequency. The PMU "Denise 42.6%" is, in the main, THIS.

**Is den_collide a lever? Not a cheap one (recorded, not opened).**
`den_collide` reads CLXCON and ORs this period's hits into CLXDAT once per
period (`am_chipset.c:2926-2930`). On real hardware collisions accumulate
CONTINUOUSLY whether or not the program ever reads CLXDAT — so skipping it
when CLXDAT is "not needed" requires frame-lookahead the model does not have,
and is a fidelity risk, not a free win. It is a genuine fidelity-vs-
performance tradeoff for Q-DN-COST to weigh (with the target PMU re-measure),
not a cheap semantics-neutral optimisation. Recorded as a candidate; NOT
opened (Q-DN-COST stays gated).

**Net:** the host profiling campaign has located the compute cost precisely,
and the headline is sharper than "Denise 42%": **collision detection
(`den_collide`) alone is ~half the entire model run**, roughly two-thirds of
the chipset tick, on both guests. Everything else is small — the CPU
interpreter ~1.5%, the "40%" diffuse machinery (bus/timing/memory) with no
hotspot, and the other engines (bpl/aud/cop/spr) a few % each. Every cheap,
semantics-neutral compute lever (build flags, dispatch, interpreter) is ruled
out by measurement. The ONE concentrated compute opportunity in the whole
model is `den_collide` — but it is fidelity-sensitive (collisions accumulate
continuously on real hardware) so it is not a free win, and it stays behind
Q-DN-COST's gates. What a future Denise lever should target is now known
precisely: the per-period collision computation, not the colour/serialiser
path. This is the edge of what host research can decide without the target PMU
(which would confirm the split on the A72 and measure any candidate exact
speed-up of the collision path).

## Proposed move IF the target confirms collision is the bottleneck (2026-09-08)

`den_collide` computes `hits = f(code, present)` for a fixed `clxcon`
(`code` 6-bit planar code, `present` 8-bit sprite-group presence,
`am_chipset.c:7387-7470`). `clxcon` is written only at reset and on a register
write (`am_chipset.c:1508`) — rare — so the mapping is STABLE between writes.
The lever is therefore a **collision LUT**, the same proven family as R0442's
colour LUT: precompute `hits` into a small table keyed by (code, present),
rebuilt only when `clxcon` changes; the per-pixel path becomes
`clxdat |= clx_lut[...]` — ~2 ops replacing the ~15-20-op branchy loop (the
i=1..6 plane-presence loop, the k=0..3 sprite loop, the pairwise sprite checks).
Feasible sizes: a single 64×256 = 16,384-entry uint16 table (32 KB), or the
factored form (cpf1/cpf2 from code = 64 entries; sp[0..3] from present = 256
entries; combine 6 bits → hits = 64 entries) which is <1 KB. The R0433
closed-form fast path (code==0/present==0) is simply entry [0] — the LUT
subsumes it.

**Fidelity-exact:** CLXDAT is recomputed bit-identically EVERY period (no
batching, no lookahead), so a mid-line CPU read of $00E (CLXDAT reads-and-
clears) stays exact — zero fidelity change, guarded by `test_denise_collisions`
+ the golden.

**Key property — this lever is HOST-measurable, unlike the display levers.**
`den_collide` is pure model code, so the collision LUT's speed-up can be
confirmed on host with the same gprof method BEFORE any target session; the
target only confirms the A72 magnitude. So "how we move" is largely target-free.

**Caveat:** if a guest churns `clxcon` per line the table rebuild could offset
the win — guard with a lazy/dirty rebuild (mark on write, rebuild on next use).
A Gate-0 detail.

**Flow (unchanged gates):** Q-DN-COST stays CLOSED to code until the target
confirms collision is the cost (Single_Session_Target_Plan Images B/C). Then:
Gate 0 (domain/factoring) → ADR under Q-DN-COST amending ADR-0039 (collision) →
blind Gate 2 → Francesco ratifies → implement, golden proves bit-identical
CLXDAT, host gprof shows den_collide collapse → target re-measure batched into
the next sitting.
