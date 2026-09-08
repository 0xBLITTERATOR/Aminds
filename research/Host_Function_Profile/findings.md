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
