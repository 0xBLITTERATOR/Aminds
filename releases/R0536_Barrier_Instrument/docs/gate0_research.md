# R0536 — Barrier Instrument, Gate 0: research record

**Model in force for this step: Opus (Opus 5.5, `claude-opus-5-5`)** — a recorded rule-14
deviation from the Gate Model Policy's Sonnet default (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`,
rules 11, 13, 14; rule 13 keeps Gate 0 on Sonnet even in an escalated release). Reason: R0533's
Gate 0 classified R0536 as new architecture needing an ADR with Opus for Gates 2–3 (the first
cross-core synchronisation primitive and its measurement; `releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md`
§4.1 and §4.3), and the orchestrator ran this Gate 0 on Opus by instruction. Settings read, not
assumed: `.claude/settings.json` carries a `permissions` block only (no `model`, `fallbackModel`
or `effortLevel` key); `~/.claude/settings.json` carries no `model` or `fallbackModel` key and a
`modelSettings` entry `claude-opus-5-5: {effortLevel: high}`. No fallback was observed.

**Date:** 2026-10-10. **Tree:** `main` at `515c0365`, clean. **Scope:** research only
(`docs/guides/GATE0_RESEARCH_PROTOCOL.md`): no `src/`, `include/`, `tests/`, `tools/` change; no ADR
text; `reference/` untouched; nothing committed; nothing run on the board. The only files written are
this record, the Release Document and `docs/sources/` (short excerpts and their check).

**Grades used on every claim:** **[read]** — the cited source, the cited line of this repository or
a recorded board capture carries the claim, verbatim where quoted; **[inferred]** — derived from
[read] facts by a stated step; **[hypothesis]** — rests on nothing observed yet, or on a
hypothesis-grade or supplementary source. Every quotation from an Arm document or from this
repository is checked by `docs/sources/verify_quotes.sh` against a committed excerpt or the file it
names (R0460's rule: "A quotation that does not grep is not a citation.").

---

## 1. Sources and pins

| id | document | pin | grade | how obtained |
|---|---|---|---|---|
| **S1** | Arm Cortex-A72 MPCore Processor TRM | ARM 100095_0003_06_en, r0p3 (R0533's pin), PDF sha256 `47f52c93…738f` | primary for the A72 implementation (ADR-0073 S1) | re-fetched 2026-10-10 into a scratch directory outside the repository from R0533's URL; **the hash equals the pin**; full text extracted (575 pages) for the sweeps |
| **S5** | Arm Architecture Reference Manual for A-profile, **DDI 0487 Issue M.d** | file `DDI0487M_d_a-profile_architecture_reference_manual.pdf`, sha256 `80d589a4…eee3d5`, held by Francesco outside the repository (H1 of R0533) | primary, host platform (Manifest §4.3.1) | hash recomputed 2026-10-10: equal; **title page read:** "Document version" "M.d", "Document quality" "EAC" (pdfminer page index 0); full text extracted (all pages) for the sweeps |
| **S6** | board captures in the repository | R0532 A2 sitting (`releases/R0532_Window_Copy/docs/gate4_board_sitting_a2.md`), R0534 (`…/R0534_Substrate_Probe/tests/target/01-probe.log`, `docs/gate4_board_sitting.md`), R0535 (`…/R0535_Secondary_Release/tests/target/01–03`, `docs/gate4_board_sitting.md`) | validated observations (§4.3.1) | committed |
| **S7** | this repository at `515c0365` | the machine (`src/machine/`, `include/aminds/`), the board layer (`src/hal/rpi4/`), the Manifest v2.1, the Roadmap v2.1, ADR-0057, ADR-0066–0068, ADR-0072, ADR-0074 | normative (Manifest, ratified ADRs) / existing implementation | read |

**Supplementary, used only as corroboration:** DDI 0487's Appendix K11 (*Barrier Litmus Tests*),
whose own note reads "This information is not part of the Arm architecture specification."
(`docs/sources/ddi0487_md_k11_message_passing_wfe.txt`) [read]. No rule below rests on it alone.

**Not admitted and not used** (ADR-0073 S5): the Linux arm64 barrier and lock code, QEMU,
vendor latency benchmarks, and the earlier multi-core design document (not an input, Roadmap
`:304`). None was opened. ADR-0073 admits the A72 TRM, the GIC documents and the firmware stub;
DDI 0487 is admitted by Manifest §4.3.1 as a host-platform source (R0533 S5) [read].

---

## 2. What "the barrier" is in this machine (question 1)

### 2.1 The Manifest's definition

- "The scanline is the machine's execution quantum, and the **barrier** at its end is the machine's
  only synchronisation point." (Manifest v2.1 §17.3) [read].
- "Inside a line the schedule has exactly one dependency: the bus process before Denise, pipelined;
  **no cross-core wait exists inside a line**." (§13.5) [read]; and "No cross-core wait inside a
  line. Every in-line dependency is inside the bus process, on one core, or is the schedule's one
  pipelined dependency, bus process → Denise." (§17.3) [read].
- At the barrier the merge applies, in order: "**Denise's collision bits for the line before**,
  after the bus process has run the current line (Denise runs one line behind)", under Erratum E1;
  "**then the HAL-side models' machine-facing steps**"; then the input events. "Paula's output
  publishes nothing back." (§17.3) [read].

So the barrier is **not** a symmetric all-cores rendezvous. It has exactly one back-edge — Denise's
collision delta for line N−1, which the bus process must have before it passes barrier N — and
otherwise forward-only hand-offs (records out to Denise and Paula's output, rows on to presentation,
events in from the HAL halves through queues) [inferred from the four [read] sentences above].

### 2.2 Where it is in the code at `515c0365`

| element | where | what it does today, on one core | grade |
|---|---|---|---|
| line close | `src/machine/am_bus.c:1258-1286` (`bus_den_close` → `bus_den_hand_over`) | closes the record of the line just ended; on the host schedule Denise replays it and Paula processes it **at once**: `if (!bus->den_defer) { bus_den_process(bus, rec); bus_pa_through(bus, rec->serial, 0); return; }` | [read] |
| the barrier's merge | `src/machine/am_machine.c:312-326` (`machine_merge`), called at `:359` | its comment: "wait to S+k-2, then the accumulators up to S+k-2"; `uint64_t upto = (s_first + k) - 2u; /* S+k-2 */`, `am_bus_den_wait(&machine->bus, upto);`, then the collision bits are ORed into `CLXDAT` | [read] |
| the wait itself | `src/machine/am_bus.c:1319-1336` (`am_bus_den_wait`) | on the deferred (test-only) schedule, *performs* Denise's pending replays up to `upto`; on cores this is where core 0 would wait for Denise | [read]; "on cores" [inferred] |
| rows and the drain | `am_machine.c:361-368` | `am_bus_deliver_rows`, then `am_bus_present(&machine->bus);` — the presentation drain, the last statement of a successful step | [read] |
| the HAL halves' machine-facing steps | `src/hal/rpi4/guest.c:979-1009` | after every step: `unsigned b = am_line_watch_step(&watch, m);` then `if (b & AM_LINE_WATCH_LINE) {` … `am_pmu_rpi4_poll();` … `on_field` / `on_boundary` | [read] |

**The barrier is per step boundary, not per line.** A step is one 68000 instruction (or interrupt
entry, or one colour clock while stopped); "The boundary closes serials S..S+k-1"
(`am_machine.c:1343` comment) and the merge takes `k` [read]. A long step closes several lines at
once: the board has seen a 45,210-CCK step (`guest.c:985`) [read], about 199 lines [inferred:
45,210 ÷ 227]. The instrument must therefore count **boundaries and lines separately** and report
cost per boundary and per line [inferred].

### 2.3 What crosses the barrier, per line (sizes from the headers, directions from §17.3)

Sizes are `sizeof` on an LP64 AArch64 host compile of the unmodified headers (a scratch program
outside the repository, `gcc -std=c11`); the board uses the same AArch64 LP64 layout [inferred: same
ABI; the board's own `sizeof` was not printed].

| direction | object | size | per line | grade |
|---|---|---|---|---|
| bus → Denise and Paula's output | the line record `am_den_record_t` (`include/aminds/am_denise.h:39-60`): 48-byte header, `am_den_entry_t e[AM_DEN_ENTRY_CAP];` (8 B each, cap 320), `uint16_t words[AM_DEN_WORDS_CAP][6];` (12 B each, cap 320), Paula's list (14 B each, cap 16; bound 9, `am_paula.h:20-26`) | **6,680 B capacity** (104.4 cache lines); the used prefix is 48 + 8·n + 12·n_words bytes plus 2 + 14·pa_n | one record | sizes [read] by compile; the used fraction on real lines is **unmeasured** (R0537 can count `n`, `n_words`) |
| Denise → bus (the back-edge) | collision delta: `uint16_t clx_due; am_den_key_t due_key[16];` (`am_denise.h:107`) | 130 B (three lines) | read once per barrier by `am_denise_take_merge` | [read] |
| Denise → presentation | the row `am_den_row_t` (ring of `AM_DEN_RING` = 2) then the log row `am_pres_row_t` | 3,680 B and 1,856 B | one row per displayed line | [read] |
| Paula's output → audio sink | `am_pa_sample_t` (24 B), at most four per line (`am_paula.h:28-33`) | ≤ 96 B | ≤ 4 | [read] |
| HAL halves → bus | input events, disk publications (ADR-0068) | small; field-granular | rare | [read: ADR-0068 register rows R-IC-PORTCORE, R-IC-DISKCORE] |
| bus process's own state | never crosses: it stays on core 0 | — | — | [read: §13.5] |

The record ring has **two slots** on the host schedule (`am_machine.c:149`, `machine->den_rec, 2u`)
[read]: a record is overwritten two lines after it closes. *Components on Cores* owns its depth on
cores (R-DN4) [read: state file]. For R0536 this matters only because an instrument that reads the
just-closed record from another core must tolerate a slot being rewritten under it (§4.3).

### 2.4 The per-line time budget on the A72

- A PAL line is 227 colour clocks at `#define AM_TIMING_CCK_HZ_PAL 3546895u` (`include/aminds/am_timing.h:58`)
  = **64.0 µs** [read + arithmetic: 227 ÷ 3,546,895 = 63.9996 µs].
- The core runs at **1.507 GHz** (R0533 §2.7, from R0375's PMU cycles over the generic timer;
  `force_turbo=1` in `src/hal/rpi4/config.txt:42`) [read: R0533's inference]. A real-time line is
  therefore **≈ 96,450 cycles** [inferred].
- **What a line costs today on the heaviest recorded workload.** R0532's A2 sitting (State of the Art,
  steady state t = 65…120 s, image K `r0532-bench`) reads mean `ratio` **83.17**, mean `cyc` a window
  9.0384e9, mean `inst` a window 1.5944e10, F = 250.42 fields a window [read: S6]. At 312.5 lines a
  field (PAL long and short fields alternate, ADR-0040) that is **≈ 115,500 cycles and ≈ 203,700
  instructions a line**; 96,450 ÷ 115,500 = 0.835, consistent with `ratio` 83 [inferred]. The HEAD
  Kickstart bench image is code-identical to K: the milestone file records "A1: the last benchmark
  sitting on HEAD's source is R0532's A2 sitting at `16ffce03`" (R0534's row), and R0535's OFF builds
  are byte-identical to their base (R0535 Gate 3) [read; the conclusion inferred].
- **Scale of one hand-off.** R0499's estimate is "40–200 ns per ROUND TRIP" [E]
  (`releases/R0499_Architecture_Decision/docs/architecture_decision.md:840-845`) [read] = 60–300
  cycles = 0.05–0.26 % of today's line [inferred]. The Roadmap: "A barrier alone is expected to cost
  well under a microsecond on this cluster [I, unmeasured]" (`Aminds_Strategic_Roadmap_v2.1.md:306`)
  [read]. No source gives a figure for this A72 (§3.6).

### 2.5 What the go/no-go must measure, and the critical path

The Roadmap's acceptance: "the **per-line critical path over the line's dependency graph** (Manifest
v2.1 §17.3: bus process → Denise pipelined; Paula's output, the HAL-side models' host-facing halves
and presentation beside them), measured on this Cortex-A72 against the single-core line time"; "If it
does not pay, the track stops here with an honest number." (`:306`) [read]. R0533 §2.7 wrote the
steady-state model `G = S / (max(B, D, P + R + H) + X + C)` [read].

**A refinement this Gate 0 adds, from the back-edge in §2.1 [inferred].** Because the bus process
cannot pass barrier N until Denise has finished line N−1, and Denise cannot start line N−1 before
barrier N−1, Denise's window for line N−1 is the bus process's line N. With per-line costs `B_N`
(bus, line N) and `D_{N−1}` (Denise, line N−1), the bus core's line is

`T_N = B_N + X_N + max(0, D_{N−1} + x_d − B_N)`

where `X_N` is the barrier's cost on core 0 (publish the record, read the back-edge) and `x_d` the
hand-off latency to Denise's core. The mean of `T_N` is **not** `max(mean B, mean D) + X`: lines
whose Denise work exceeds the next line's bus work stall the bus even when Denise is faster on
average (vertical-blank lines have little Denise work and much 68000 work; display lines the
reverse) [inferred]. **Consequences:** (1) R0537 must record **per-line pairs** `(B_N, D_{N−1})`, or
at least the distribution of `D_{N−1} − B_N`, not only per-process means (R-BAR-JOINT below); (2)
R0536 must measure `X_N` per boundary as a distribution, and `x_d` (the one-way latency to the
worker), because both enter `T_N` per line. Paula's output, presentation and the HAL halves have no
back-edge (§2.1), so they enter only through their own core's throughput (`mean(P + R + H)` below the
line time) and through `C`, the inflation of `B` by shared-L2 and DRAM traffic [inferred].

### 2.6 The go/no-go threshold at today's reading — a finding

Francesco's Q4 answer (R0533, 2026-10-08): *"Q4 b con a come minimo"* — go when `G ≥ 100 / r`, `r`
the heaviest phase's `ratio` at its reading, **and** `G > 1 + δ` [read: R0533 Release Document]. The
"about 1.05" written with it came from *Capricorn One*'s `ratio` 95 (R0499-OQ1) [read]. **Since
then the board has read *State of the Art*'s steady state at 76.00 (C) and 83.17 (K) (R0532 A2
sitting)** [read]. If that phase is the heaviest of the acceptance set, today's threshold is
`G ≥ 100 / 83.17 ≈ 1.20` [inferred] — four times the margin the 1.05 figure suggested, against an
Amdahl ceiling of about 1.36–1.48 from Denise's host shares (`1/(1 − 0.2637)` to `1/(1 − 0.325)`,
Roadmap `:306`) [inferred; host shares, not board]. The rule is Francesco's and stands as he
worded it; what changes is the number it yields. Q4 below asks him to confirm the reading.

### 2.7 Read against the DTP research (Gate B)

The DTP track's result: "the Amiga 500's temporal structure does not contain a multicore
architecture." and it recommended Gate B (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md`) [read].
R0499 named what was missing to reopen the question: "the cross-core join's real cost on this A72",
"the worker's wake-up from `wfe`", "the late fraction", "whether the A72 cores participate in cluster
coherency when Aminds takes control" (R0499 `architecture_decision.md:921-940`) [read]. Under v2.1
the blitter domain R0499 studied is inside the bus process; Denise, Paula's output and presentation
remain the movable work (§13.5) [read]. **R0536 supplies the first two and the fourth of those
quantities by observation and decides nothing**: a measured `X` far below 1 % of a line does not
contradict Gate B, which rests on the critical path (R0537) and not on the barrier; the honest
reading is that R0536 can only remove one excuse for a no-go, never make a go [inferred].

---

## 3. The barrier primitive's design space on this A72 (question 2)

### 3.1 What the architecture guarantees (S5, DDI 0487 M.d)

- **Atomic single accesses.** "A read that is generated by a load instruction that loads a single
  general-purpose register and is aligned to the size of the read in the instruction is single-copy
  atomic." and the same for a store (B2.2.1) [read]. A 64-bit aligned sequence word is read and
  written whole [inferred].
- **Alignment.** Without FEAT_LSE2, a Load-Acquire/Store-Release whose address "is not aligned to
  the size of the data element being accessed" generates an Alignment fault even with
  `SCTLR_ELx.A` = 0 ("If FEAT_LSE2 is not implemented, then these instructions generate an Alignment
  fault.", B2.8.2.1.3), and so do exclusives "when the address being accessed is not aligned to the
  overall size of the access" (B2.8.2.1.2) [read]. "FEAT_LSE2 is OPTIONAL from Armv8.2." (A2.2.5) [read], so
  it is [inferred] absent on this ARMv8.0 core (its ID field, `ID_AA64MMFR2_EL1.AT`, was not read). Every
  sequence word must therefore be naturally aligned — free inside 64-byte-aligned lines, and a rule
  the structural check can read from the symbols [inferred]. A misaligned word would fault and be
  named by R0535's vectors, never silently mis-order [read: ADR-0074 D6].
- **The model.** "The Arm memory model is Other-multi-copy atomic." "For Normal memory, writes are
  not required to be multi-copy atomic." (B2.2.4) [read]; the Glossary: "This is a Memory Write
  effect from an observer that, if observed by a different observer, is then observed by all other
  observers that access the location coherently." [read]. For a single-writer flag this is what a
  barrier needs: once any worker has seen core 0's sequence, every other observer that reads the
  line coherently sees it too [inferred]. Executions are allowed only if they
  "must not exhibit a cycle in the Ordered-before relation" (B2.3.9) [read], and the relations "are
  automatically transliterated from the formal concurrency model" (B2.3) [read]. The formal model
  itself (the cat files) is not part of the PDF and was not consulted [read: B2.3 opening].
- **DMB.** "The DMB instruction is a memory barrier instruction that ensures the relative order of
  memory accesses before the barrier with memory accesses after the barrier. The DMB instruction does
  not ensure the completion of any of the memory accesses for which it ensures relative order."
  (B2.6.2) [read]; formally, "E3 is a DMB FULL Effect" between two Explicit Memory Effects makes the
  first Barrier-ordered-before the second (B2.3.7) [read].
- **DMB's shareability options, in this issue.** The C6.2.150 option table lists `ISH` with "This
  option has the same behavior as SY and is deprecated." (and `ISHLD`/`ISHST` with LD/ST) [read; the
  label-to-text pairing is by order in a flattened table: inferred]. Every barrier in this design
  orders accesses among the four cores of one Inner Shareable domain (`mmu.c` maps all RAM Inner
  Shareable, ADR-0074 D4.3), so `DMB ISH` and `DMB SY` order the same accesses here whatever an
  ARMv8.0 implementation does with the qualifier [inferred]. The A72 was designed against an earlier
  issue; nothing below depends on the qualifier being honoured or ignored.
- **Acquire and Release.** "These instructions support the Release Consistency sequentially
  consistent (RCsc) model." (B2.6.10) [read]. A Store-Release orders every earlier access of its PE
  before it ("RWx … are observed by each PE … before Wrel is observed by that PE") and a Load-Acquire
  orders itself before every later access (B2.6.10, B2.3.7's clauses "E2 is an Explicit Memory Write
  Effect with Release semantics" and "E1 is an Explicit Memory Read Effect with Acquire semantics")
  [read]; a Store-Release followed by a Load-Acquire is ordered too ("E1 is an Explicit Memory Write
  Effect with Release semantics." … "E2 is an Explicit Memory Read Effect with Acquire semantics.")
  [read]; and "The Load-Acquire, Load-AcquirePC, and Store-Release instructions can remove the
  requirement to use the explicit DMB instruction." (B2.6.10) [read].
- **The message-passing idiom** that a per-line hand-off is: data stores, then `STLR` of the flag;
  the reader waits with a Load-Acquire of the flag, then loads the data (K11.2.1.1, supplementary)
  [read]. Its normative basis is the B2.6.10 / B2.3.7 text above [inferred].
- **The counter.** "Reads of CNTPCT_EL0 can occur speculatively and out of order relative to other
  instructions executed on the same PE." (D12.2.1); Example D12-1 puts an `ISB` between the load of a
  signal and the counter read, and `DSB` `ISB` after earlier accesses (D12.2.1) [read]. The system
  counter "provides a uniform view of system time" (D12.1.1) [read]: a stamp taken on core 1 and a
  stamp taken on core 0 are comparable [inferred from D12.1.1], at the counter's 54 MHz resolution
  (18.5 ns, ≈ 28 cycles) (R0535: `cntfrq` 54,000,000 on all four cores) [read + arithmetic].

### 3.2 This A72 has no LSE atomics; exclusives and the global monitor

- **No LSE.** S1 Table 4-34: `ID_AA64ISAR0_EL1` "[63:20]" "Reserved, RES0." [read], so the Atomic
  field, bits [23:20] (S5 D24.2.83), reads `0b0000`, which S5 defines as "No Atomic instructions
  implemented." and adds "From Armv8.1, the value 0b0000 is not permitted." [read]. **No `CAS`,
  `LDADD`, `SWP` on this core** [inferred from two [read] sources]. Being ARMv8.0 (`MIDR` r0p3) does
  not by itself settle it: "FEAT_LSE is OPTIONAL from Armv8.0." and "FEAT_LSE is mandatory from
  Armv8.1." (S5 A2.2.2) [read] — the decisive statement is S1's RES0 field (Family B, §10).
  The silicon's register is unread (R-BAR-ISAR below: the boot micro-benchmark reads it, cheaply, on
  core 0 at EL1).
- **Exclusives exist.** The pair model: "The corresponding Store-Exclusive instruction succeeds in
  writing back to memory address x only if no other observer, process, or thread has performed a
  more recent store to address x." (B2.12) [read]. The global monitor: "Any successful write to the
  marked block by any other observer in the shareability domain of the memory location is guaranteed
  to clear the marking." (B2.12.2) [read]; architecturally guaranteed only for "Inner Shareable,
  Inner Write-Back, Outer Write-Back Normal memory." among others (B2.12.2) [read]. On the A72, for
  "Shareable Normal Write-Back and the cache is enabled", "the global monitor function is handled in
  the L1 cache using the cache coherence information." (S1 §6.4.5, R0533's excerpt) [read]. All RAM
  is Normal WB Inner Shareable and every released core has `SCTLR_EL1.C` = 1 after the join
  (`sctlr_el1=0x30D01805`, R0535 Gate 4) [read], so the internal monitor applies [inferred].
- **The reservation granule.** S5 D24.2.41 defines ERG as "Log2 of the number of words of the maximum
  size of the reservation granule" [read]; S1 Table 4-40: ERG "Exclusive reservation granule size is 16 words."
  and CWG "Cache writeback granule size is 16 words." [read] — 64 bytes each, equal to the line
  ("Fixed line length of 64 bytes.", S1 §7.1; L1D `CCSIDR_EL1` 64-byte lines, R0534 V10) [read +
  arithmetic]. This **upgrades** ADR-0074 D7.6's "[inferred] at most that" for the writeback granule
  to [read: S1]; `CTR_EL0` itself is unread on silicon (R-BAR-ISAR).

### 3.3 Waiting: spin, WFE with SEV, WFE with the monitor

| discipline | what the sources say | cost and risk |
|---|---|---|
| **spin** on a Load-Acquire (`LDAR` loop) | the reader's line is snooped away when the writer writes; the next `LDAR` misses and fetches it (S1 §7.5: "Any access that hits against a line in this state must be serviced by the L1 memory system", R0533 excerpt) [read] | lowest latency expected; the core burns power; core 0 spinning is free (the bus core has nothing else to do while it waits) [inferred] |
| **WFE + SEV** | "SEV, Send Event: Causes an event to be signaled to all PEs" (D1.7.1.5); "Arm recommends that software includes a DSB instruction before any SEV instruction." [read]; "Standard software should not rely on low latency wakeup of another PE following execution of an SEV instruction. The latency before another PE wakes might be significantly greater and more variable than the latency resulting from a write that clears the global monitor of that PE." (D1.7.1.5) [read] | a `DSB` on the signaller's path every line, and a wake-up S5 itself calls slow and variable; ADR-0074 D8.2 forbids `sev` on secondaries, so only core 0 could signal this way [read] |
| **WFE + monitor** (`LDAXR` arms the monitor, `WFE` sleeps, the writer's ordinary store clears it) | "when the global monitor for a PE changes from Exclusive Access state to Open Access state, an event is generated." (B2.12.6) [read]; it is a WFE wakeup event ("An event caused by the clearing of the global monitor for the PE.", D1.7.1.4) and sets the Event Register (R0535's excerpt: "The clearing of the global monitor for the PE.") [read]; "The preferred approach for performance is use of the SEVL and LDXR instructions" (D1.7.1.5) [read]; the idiom `SEVL` … `WFE` / `LDAXR` / `CBNZ` (K11.3.4, supplementary) [read] | no `DSB`, no `SEV` on the signaller; the waiter sleeps between lines. **Wake-up latency unmeasured** on this A72 |

Two A72 facts bear on the WFE forms: in WFE "the clocks in the core are temporarily enabled without
causing the core to exit WFE low-power state" for "An L2 snoop request that must be serviced by the
core L1 data cache." (S1 §2.4.1, R0533 excerpt) [read] — so core 0 reading a sleeping worker's line
does not wake it; and `CPUACTLR_EL1` bit 7 = 0 on all four cores, so `WFE` is not a NOP (R0534 V14,
R0535 P2) [read]. Spurious wake-ups must be tolerated (D1.7.1.2, R0535's excerpt) [read]; after a
wakeup that sets the Event Register "the state of the Event Register is IMPLEMENTATION DEFINED"
(D1.7.1.2) [read], so a waiter re-checks its condition every time [inferred]. **B2.12.5**: exclusives
are "intended to work together as a pair … executed as part of a loop that contains only a single
Load-Exclusive and Store-Exclusive pair" [read]; an `LDAXR` used only to arm the monitor, with no
`STXR`, is the D1.7.1.5 / K11.3.4 waiting idiom, not a read-modify-write; the specification must
say so and the structural check must forbid any `STXR` in the barrier code unless an ADR decision
adds one [inferred; Gate 1 decides].

### 3.4 Barrier shapes

| shape | needs | fits §17.3? | verdict |
|---|---|---|---|
| **star with epochs**: core 0 owns one control line (a monotonic 64-bit sequence = the last closed line serial, plus the record's address and length); each worker owns one acknowledgement line (its last completed sequence, a counter stamp) | single-writer lines only; `STLR`/`LDAR`; no read-modify-write | yes: the schedule is star-shaped (bus ↔ each consumer; one back-edge, from Denise) | **recommended** [inferred] |
| central counter (each arrival increments one shared word) | `LDXR`/`STXR` loops on one line (no LSE, §3.2): k-way contention for a line that migrates on every arrival | no gain: nobody but core 0 waits for an arrival | rejected [inferred] |
| sense-reversing barrier | a shared count plus a sense flag, reused every episode | the reuse problem it solves does not arise with a monotonic 64-bit sequence (2⁶⁴ lines ≈ 3.7 × 10⁷ years at 64 µs) | unnecessary [inferred + arithmetic] |
| dissemination / tree | log₂ k rounds | k ≤ 3 workers, and only one back-edge | no benefit [inferred] |

The star with epochs is also the form R-IC-PORTCORE already asks for ("single-writer counters or
epochs", state file) and the single-writer rule ADR-0074 D7.2 set for the records ("Every line has
one writer and one attribute for its whole life") [read]. Monotonic sequences make every message
idempotent and every lost wake-up harmless: a worker that wakes late sees the latest sequence and
knows how many it missed (the instrument's "lag") [inferred].

### 3.5 Placement

- Line size 64 B (S1 §7.1; R0534 V10), ERG and CWG 64 B (S1 Table 4-40) [read]. **Each writer's
  words in a line of their own; the line a worker arms with `LDAXR` holds only core 0's control
  words**, so that only core 0's publish clears it (any store to the granule clears the monitor,
  B2.12.2) [inferred].
- **Spacing:** 64-byte alignment is the architectural minimum [read]. Whether the A72's prefetchers
  fetch a neighbouring line (which would make two adjacent single-writer lines interfere) is not
  stated in the TRM text this Gate 0 read; `CPUECTLR_EL1` = `0x40` leaves the L2 prefetch fields zero
  (R-SMP-PREFETCH) [read]. Proposal: 128-byte spacing costs nothing and removes the question
  [hypothesis; Gate 1 decides, and the micro-benchmark could compare 64 and 128 if Gate 1 wants it].
- **A new class of shared line.** The barrier lines are written and read only **cacheably**, by
  cores whose MMU and caches are on (core 0 after `mmu_enable`; each secondary after its join), so
  hardware coherence applies and **no cache maintenance is needed** ("All memory requests for pages
  that are marked as Inner Shareable … are coherent", S1 §6.4.2, ADR-0074 D4.3) [read]. ADR-0074
  D7.4's read protocol (`dc civac`, `dsb sy`, load, in `smp_fetch`, "the only function that loads a
  record or a spin word") exists because the early areas are written with the MMU off [read]; the
  barrier lines are not records in that sense, and the ADR must say so explicitly or R0535's rule R3
  would read as covering them [inferred].
- Storage: `.bss`, after the join only (a worker's first barrier access follows its `JOINED`); core
  0's `.bss` clear runs before any release (ADR-0074 D7.3) [read].

### 3.6 The cost model, and what no source gives

- **What S1 says.** The cluster's L2 contains "an integrated Snoop Control Unit (SCU), connecting up
  to four cores" (§7.1) [read]; "The SCU contains buffers that can handle direct cache-to-cache
  transfers between processors without reading or writing any data on the ACE or CHI interface."
  (§7.5, R0533 excerpt) [read]; a line held Modified/Exclusive in one L1 "must be serviced by the L1
  memory system" (§7.5) [read]. A hand-off is therefore a line migrating L1 → SCU → L1 inside the
  cluster, never DRAM, while both cores keep it [inferred].
- **What S1 does not say.** The sweep of the whole TRM (§10) finds "latency" only on the L2 RAM
  pages: "RAM latency = programmed value + strobe setup." and "The total effective latency = RAM
  latency + 2×N" (§7.2.5) [read]. With the board's `L2CTLR_EL1` = `0x03002422` (R0534 V15: [2:0] =
  `010`, [5] = 1, [11:10] = `01`, [8:6] = 0) [read], the total effective L2 Data latency is 6 cycles
  (the maximum "otherwise the maximum is set to 6 cycles", §7.2.5) and the Tag latency 2 cycles
  [inferred: Table 7-2's row `010`, one slice, setup 1; Table 7-1's row `000`]. These are RAM access
  times inside one L2 lookup, not a core-to-core transfer; **no core-to-core latency figure exists in
  S1 or S5** (A-v: what they state adjacent is the RAM latency arithmetic above and the SCU's direct
  transfers). **It must be measured.**
- **The terms an instrument has to separate** [inferred]:
  1. `X_pipe` — core 0's cost at a boundary when the worker keeps up: one `STLR` of the control line
     (invalidating the worker's copy) and one `LDAR` of the worker's acknowledgement line (a miss:
     the worker wrote it) — about two transfers.
  2. `X_rt` — the full round trip (core 0 publishes, waits until the worker has seen it and
     answered): the upper bound if the bus ever had to wait for a worker in the same boundary.
  3. `x_d` — the one-way latency publish → worker running, by discipline (spin, monitor, SEV).
  4. readers `k` — a control line read by three workers must be invalidated in three L1s.
  5. `C` — the inflation of core 0's own line by the record's lines migrating to the worker (and
     core 0's later write-misses when it reuses the slot) and by shared-L2 capacity and bandwidth:
     the L2 is 1 MiB and smaller than the machine struct alone (`sizeof(am_machine_t)` = 1,486,032 B;
     "ratio 1.42", R0534 V10) [read].
- **Why the A72's event-stream and interrupt wake sources do not pollute the measurement:** the
  event streams are cleared on every core (ADR-0074 D3 step 9; core 0 at `boot.S:81-84`) and all
  interrupts are masked (D6.4) [read]; R0535 saw `wk=3/2/1` constant for 185 s — no spurious wake
  [read].

### 3.7 What an instrument must measure (the list Gate 1 specifies)

1. The round trip core 0 ↔ core n for n = 1, 2, 3 and per discipline (spin `LDAR`/`STLR`; plain
   `LDR`/`STR` with `DMB ISH`; `LDAXR` + `WFE`; `WFE` + `DSB` + `SEV`), as a **distribution**
   (min, median, p99, max) [inferred from 3.3–3.6].
2. The star barrier with k = 1, 2, 3 workers acknowledging.
3. The one-way latency `x_d` (counter stamps, 18.5 ns grain) per discipline.
4. **In the running machine**, at every line boundary: `X_pipe` per boundary (distribution), lines
   per boundary, the worker's lag, timeouts; and `C`, as core 0's cycles per line with the shadow on
   against off, **in one image**, with an A/A control giving its noise floor.
5. **Coherence observed**: every value a worker echoes equals what core 0 sent — the first
   observation that data written cacheably on one core is read correctly on another (R0499's
   coherency item) [inferred].

---

## 4. The instrument (question 3)

### 4.1 Shape: two parts in one image, behind one OFF-default option

**`AMINDS_SMP_BARRIER`** (CMake, default OFF; refused unless `AMINDS_SMP` is ON; refused with
`AMINDS_BOARD_HASH` unless Q3 says otherwise; refused with `AMINDS_SUBSTRATE_PROBE` as `AMINDS_SMP`
already is, ADR-0074 D1.3) [proposal]. OFF: every image byte-identical to the base (ADR-0074 D1.4's
method). ON: the K-SMP image plus

- **Part A — the boot micro-benchmark**, on core 0 after the `[SMP]` lines and before the Kickstart
  stage: §3.7 items 1–3 and 5; about 10⁵ samples per variant per core; ≈ 1 s in all [inferred:
  ~1.2 × 10⁶ round trips at ≤ 1 µs].
- **Part B — the shadow barrier**, at every line boundary of the running machine: §3.7 item 4.

### 4.2 Part A, the micro-benchmark

- In the one-worker variants, one worker at a time runs the requested discipline and the other two
  stay in R0535's idle `wfe` loop; the star variants (k = 2, 3) add workers.
- **Timing on core 0 only**, per sample, from `PMCCNTR_EL0` read with an `ISB` on each side of the
  timed region (D12's rule for the counter applies in spirit to the PMU's cycle counter, whose reads
  are also system-register reads; the bracket's own cost measured by an empty bracket and subtracted,
  as E-PROF's CAL slot does, `am_engine_profile.h`) [read for D12; the extension to `PMCCNTR` is
  inferred: S5's PMU chapter was swept (§10) and states no ordering rule this record relies on].
- **One-way latency** from counter stamps: core 0 stamps `CNTPCT_EL0` after `DSB` `ISB` and before
  its `STLR`; the worker stamps after its acquiring load and an `ISB` (Example D12-1) and stores the
  stamp in its acknowledgement line [read: D12 for the rule; the protocol is inferred].
- **Histograms on core 0** (fixed buckets, e.g. 8-cycle buckets to 4,096 and an overflow), printed as
  min / median / p99 / max per variant: core 0 does every computation and every print.
- **The data check:** the worker echoes the sequence it acquired; core 0 compares; a mismatch counter
  that must read 0 (P3 below).
- `ID_AA64ISAR0_EL1` and `CTR_EL0` read and printed once on core 0 (EL1-readable; S1 §4.3.20 gives
  `ID_AA64ISAR0_EL1` RO at EL1(NS); `CTR_EL0` is EL0-readable) [read: S1 4.3.20 access table;
  `CTR_EL0` EL0 access is inferred] — R-BAR-ISAR.

### 4.3 Part B, the shadow barrier in the running machine

- **Where:** in `guest.c`'s Kickstart stage loop, inside `if (b & AM_LINE_WATCH_LINE) {`, beside
  `am_pmu_rpi4_poll();` (`guest.c:981-987`) — outside `am_machine_step` and outside `src/machine`,
  the same placement ADR-0072 A2.D2 ratified for the PMU's wrap poll [read]. No model file changes.
- **The protocol (PIPE), mirroring §2.5's back-edge:** at boundary N core 0 writes the control
  line's payload (the closed record's address and length, the mode) and then `STLR`s the sequence
  `s` = the last closed line serial; it then waits, bounded, until every active worker's
  acknowledgement equals the sequence core 0 published **at the previous boundary** — the shadow's
  analogue of the merge's `upto = S+k−2`, *everything but the line just closed* [inferred]. (Not
  `s − 1`: a boundary that closes k > 1 lines skips sequences the worker never received, and a wait
  for `s − 1` would then end only by timeout.) A worker waits (`LDAXR` + `WFE`), reads the payload after its
  acquire, streams the record **read-only** (the loads' values discarded), and `STLR`s `s` with a
  counter stamp.
- **Why stream the real record:** it is the transfer Denise's core will make (§2.3), so `C` includes
  the true lines and core 0's later write-misses when it reuses the slot [inferred]. The secondary
  learns only an address and a length; it includes no `aminds/` header (R0533 §3's rule) [read]. A
  slot rewritten under a slow worker (two-slot ring, §2.3) yields torn values nobody uses: only time
  is affected [inferred].
- **The schedule, keyed to the field count** (the line watch's `fields`, which no reset rewinds,
  ADR-0069 D6) [read]: field mod 4 = 0 OFF, 1 ON with one worker (k = 1), 2 OFF, 3 ON with three
  workers (k = 3). Deterministic, no input, no keyboard; ON and OFF fields alternate every 20 ms, so
  the demo's slow phase changes cancel within a 5 s window [inferred].
- **Measured per field class, on core 0:** `X_pipe` per boundary (`PMCCNTR`, `ISB`-bracketed,
  histogram), boundaries, lines, the worker's maximum lag in sequences, timeouts; and the field's
  **machine cycles** = the field's `PMCCNTR` delta minus the time spent inside `on_field` (the
  governor's wait and the flip) [inferred; Gate 1 fixes the brackets]. Windows count only when every
  field was late (`late = fields`), the validity rule R0532 used, so the governor never waits
  [read: R0532 A2, "`late` = `fields` on every steady-state line of all three parts."].
- **`C` and its noise floor:** `C` per line = (cycles per line in ON-k fields − cycles per line in
  OFF fields) − mean `X_pipe` per line; the **A/A control** = the difference between the two OFF
  classes (mod 4 = 0 against mod 4 = 2). The two differ only in which ON class preceded them (k = 3
  before 0, k = 1 before 2), so the A/A difference bounds noise **plus** any carry-over of an ON
  field's cache state into the next field; it is the declared `δ_C`, and a carry-over large enough to
  matter shows there instead of hiding [inferred].
- **Bounded wait:** a timeout (e.g. 100,000 cycles ≈ 66 µs, one line) counts, voids that field's
  sample and lets the machine go on; core 0 never hangs on a worker [proposal; Gate 1 fixes it].

### 4.4 Does a secondary need C now? — no

R0535 kept the secondaries assembly-only: "**No C, no `bl`, no `blr`, no call of any symbol outside
`smp_entry.S`** — from entry to the idle loop — in R0535." (ADR-0074 D8.1) [read]. Part A's worker
loop and Part B's wait–stream–acknowledge loop are a few dozen instructions each; nothing in them
needs a compiler, a stack frame or a library [inferred]. C would bring the ABI, compiler-chosen
`memcpy` and the stack into play, and relax a rule that is checkable on the object ("the
secondary's call graph is empty") for no gain. **Recommendation: stay assembly-only in R0536**; the
16 KiB stacks stay unused (proved once by R0535's `stk=ok`). The change comes with *Components on
Cores*, whose Denise replay is C: that milestone's ADR relaxes D8.1 (R-SMP-STACKSIZE already waits
there) [inferred]. What changes in `smp_entry.S`: the idle loop gains a barrier-worker branch,
selected by core 0's control line; the worker still never prints, never `sev`s, never touches the PMU
(R29), never writes outside its own lines (D8.2, D10) [proposal].

### 4.5 The PMU

Every PMU access stays in `am_pmu_rpi4.c` (`tests/check_pmu_confinement.sh`; R0535's R29 forbids PMU
`mrs`/`msr` in `smp_layout.h`, `smp_rpi4.h`, `smp_rpi4.c`) [read]. The shipped API has no per-sample
cycle read: `am_pmu_rpi4_cycles()` exists only under `AM_ENGINE_PROFILE` (`am_pmu_rpi4.c:248-263`)
[read]. **R0536 needs one** (an `ISB`-bracketed `PMCCNTR_EL0` read, compiled only under the new
option so OFF images do not move) — an amendment of ADR-0057 D2's call-site list and an annotation
of R0460's `pmu_instrument.md` §7 ("No other call site"), as ADR-0072 A2 did for the wrap poll
[proposal]. Secondaries time with `CNTPCT_EL0` only (EL1 access enabled on every core, ADR-0074 D3
step 9) [read].

### 4.6 Console

A Platform Output convention of ADR-0057 D6.0's class, in ON images only, printed by core 0 alone
(ADR-0074 D10; secondaries "never print") [read]: one `[BAR]` line per variant after the `[SMP]`
lines (variant, core(s), N, min, median, p99, max cycles; the one-way medians; the data-check count;
`isar0`, `ctr`), and a ` bar:` field on every Kickstart status line, after ` smp=`: per ON class the
boundaries, lines, `X_pipe` median/p99/max, maximum lag, timeouts; per class the cycles per line;
the A/A difference [proposal]. A grammar check on every capture before it is committed, as R0534
and R0535 did (`releases/R0535_Secondary_Release/tests/host/check_log_grammar.sh`) [read].

### 4.7 How the result feeds R0537 and R0538

- **To R0537 (line profile):** the per-line pair requirement of §2.5 (R-BAR-JOINT), and **one
  image**: R0537's profile build should be built on R0536's option so that `X`, `C` and the
  per-process line costs are read in the same image (§6.4, R-LAYOUT-LOTTERY) [inferred].
- **To R0538 (go/no-go):** `X_pipe` and `x_d` (distributions), `C` with `δ_C`, the k-dependence, and
  the coherence observation; R0538 computes `T_N` line by line from R0537's pairs plus these, and
  compares the mean with `S` [inferred].

---

## 5. Determinism (question 4)

**Claim: R0536 changes no value the machine computes; it changes only when core 0 executes.**

| route by which a value could change | why it cannot | how it is proven |
|---|---|---|
| a secondary writes machine memory | the worker stores only to its own acknowledgement line (and R0535's record lines) | an **object-level rule** on `smp_entry.S.obj`: every store's base is one of the barrier or record symbols (the R3/R16 pattern of `tests/check_smp_release.sh`) [proposal] |
| a secondary's read disturbs the machine | a read of Normal WB memory changes cache state only (§3.1) | [inferred from S5's model: loads produce no Write Effect] |
| core 0's machine calls change | the hook sits between steps, calls no `am_machine_*` and no model entry point (the pattern of `check_input_boundary.sh` check (6), which `main.c:1896-1897` cites for the reset callback: "am_machine_step, am_machine_line*, any model entry point."), and its only branch is on its own timeout | structural rule on `guest.c` and `main.c`: the hook names only `smp_*`/`bar_*` functions [proposal] |
| timing changes an input | live input is applied at the first step boundary at or after the line's start (§17.3); a hands-off sitting has none; the governor and presentation consume time, never feed the machine | [read: §17.3; ADR-0059 governor]; the sitting is hands-off |
| the schedule depends on time | it is keyed to the field count | [read: ADR-0069 D6's `fields_closed`] |
| a shipped image changes | the option is OFF by default | OFF builds byte-identical to the base by hash (plain and Kickstart bench), the R0534/R0535 identity script |
| the model or Reference changes | no file under `src/machine/`, `include/aminds/`, `reference/` is edited | `git diff --stat <base> -- src/machine include/aminds reference` empty, as a structural rule; `check_reference_frozen.sh` |

**The Oracle is not rerun**, on R0535's precedent ("the Oracle not rerun (nothing the machine
computes changes)", R0535 Release Document) [read]: no model file changes, so the host machine is
bit-identical by construction; host `verify` still runs (it builds the board-independent tree).
**The board's hash comparison** (ADR-0070) would observe the claim rather than argue it, but
`AMINDS_SMP` with `AMINDS_BOARD_HASH` is refused because `[SMP]` lines would corrupt the parsed
capture (ADR-0074 D1.3) [read]. Allowing it would amend D1.3 and D10 (no `[SMP]`/`[BAR]` output in a
hash image) — Q3.

---

## 6. Verification (question 5)

### 6.1 Host

- A new structural check (`tests/check_smp_barrier.sh`, the release's own file per CLAUDE.md's rule
  for new tests), with object-level rules on the real ON build's objects, never SKIPped at Gate 4
  (ADR-0074 D12.1's discipline): the worker stores only to its lines; `STLR`/`LDAR` (or `LDAXR`) on
  the sequence words; no `STXR`, no `sev` on a secondary, no `bl`/`blr` from the worker; no PMU access
  outside `am_pmu_rpi4.c`; the hook's single site in `guest.c` and its callee set; the control line
  written only by core 0; 64-B alignment (or Gate 1's spacing) of every barrier line from the
  symbols; the option's refusals; the no-model-diff rule [proposal].
- R0535's rules that the barrier legitimately changes (R7 call sites, R14 the idle loop, R16 core 0's
  stores, R8's untouched set if it names `guest.c`) are **amended where the assertion lives**, the
  one case CLAUDE.md allows [read: CLAUDE.md "Where things live"].
- Unit tests through seams (the R0535 pattern, `tests/host/test_smp_rpi4.c`): histogram and
  percentiles, the field schedule, the timeout path, lag accounting, the A/A arithmetic, the `[BAR]`
  and ` bar:` formatting, the grammar checker [proposal].
- Mutants: one per rule at least (R0535: 54/54 killed) [read].
- OFF identity by hash; boot-image check on OFF and ON images; `verify`; `check_reference_frozen.sh`;
  `check_pmu_confinement.sh` (its allow-list unchanged if the new read lives in `am_pmu_rpi4.c`).

### 6.2 The board sitting (Francesco alone)

- **Images:** one image, **K-BAR** (Kickstart bench + `AMINDS_SMP` + `AMINDS_SMP_BARRIER`), with
  *State of the Art* on the card — the heaviest recorded workload (§2.6). No cross-image comparison
  is part of the rule.
- **Protocol:** two cold boots of K-BAR, hands off, each captured for ≤ 180 s (power-on to t ≈ 175 s);
  steady state t = 65…120 s as in R0532's A2 sitting. Two boots give the run-to-run spread of every
  figure (part of `δ`) [inferred].
- **Pass rule (validity only, pre-declared, falsifiable):**
  - **P1 release:** `smp=3/3`, no WARNING, no `FATAL`, in both boots.
  - **P2 micro-benchmark complete:** every variant prints N samples with min ≤ median ≤ p99 ≤ max
    and no timeout.
  - **P3 coherence:** the data-check count is 0 in every variant.
  - **P4 shadow sound:** in the steady-state windows, timeouts = 0, every ON boundary acknowledged,
    and ON + OFF lines = all lines.
  - **P5 validity of the in-situ windows:** `late = fields` and `throttled=0x00000000` in every
    steady-state window; otherwise the window is excluded (and at least 8 of 12 must remain).
  - **P6 grammar** on each original before anything is committed.
  - **Recorded, not judged:** every number (`X`, `x_d`, the k-dependence, `C`, the A/A `δ_C`, the
    two boots' spread). The Roadmap's "well under a microsecond" and R0499's 40–200 ns are written
    down beforehand as **predictions** the median round trip confirms or falsifies; a falsification
    is a finding for Francesco, not a failure of the release.
- **What the rule deliberately does not contain** — the lesson of R0532's six Gate 2 attempts, whose
  pass rule grew to residuals, attribution bills and a closing test (`releases/R0532_Window_Copy/docs/adr_history.md`)
  [read]: no threshold on `C` or `X`, no attribution, no cross-image term. The instrument either
  measured soundly or it did not; what the numbers mean is R0538's, under Francesco's Q4 rule.

### 6.3 Determinism at the sitting

Hands-off; the machine-side counters the status line already prints (`max_step_cck`, `late`,
`fields`) compared between the two boots at equal `t=` are a sanity check, not a proof (timing
moves them) [inferred]. The proof is §5's.

### 6.4 R-LAYOUT-LOTTERY

Every comparison the rule or the go/no-go uses is **inside one image** (ON against OFF fields; A/A),
so the ≈ 6.3 % layout spread between images cannot enter it [read: R0460's figure; inferred]. What
the lottery still touches: the **absolute** cycles per line of K-BAR differ from the shipped image's
by up to that spread, so R0538 must take `C` as a **fraction** of the same image's OFF line, not as
cycles added to another image's line [inferred], and R0537's profile must run in the same image
(§4.7). R-LAYOUT-LOTTERY's live row (ADR-0057 register row 1, `PLATFORM_INPUT_MILESTONE_STATE.md`)
records any cross-image reading; R0536 makes none [read: state file].

---

## 7. The ADR, the model, the sequence (question 6)

### 7.1 ADR-0075 (the next free number at `515c0365`) — "The cross-core barrier primitive and its in-image instrument" (outline)

- **D1 option and shipping:** `AMINDS_SMP_BARRIER`, OFF by default, requires `AMINDS_SMP`; refusals;
  OFF images byte-identical.
- **D2 the primitive:** a star with epochs — one control line (core 0, single writer: sequence,
  record address and length, mode), one acknowledgement line per worker (single writer: sequence,
  stamp); `STLR` publishes, `LDAR`/`LDAXR` acquires; no read-modify-write, no `STXR`; 64-bit
  monotonic sequences; spacing (64 or 128 B).
- **D3 the ordering rules and their sources:** DDI 0487 B2.2.1, B2.2.4, B2.3.7, B2.3.9, B2.6.2,
  B2.6.10, B2.8.2.1.2–3 (alignment), B2.12.2, B2.12.6, D1.7.1.4–5, D12.2.1 (this Gate 0's excerpts); closes R-SMP-DDI0487's
  ordering part.
- **D4 waiting:** core 0 spins on `LDAR` with a bounded timeout; workers wait with `LDAXR` + `WFE`
  (monitor wake-up); `SEV` only from core 0 and only in Part A's comparison variant; spurious
  wake-ups tolerated.
- **D5 the barrier lines are a coherent class:** written and read only cacheably after the join; not
  records; no maintenance; ADR-0074 D7.4's protocol stays for records and spin words only.
- **D6 the micro-benchmark (Part A)** and **D7 the shadow (Part B)**: variants, the field schedule,
  the hook site, what is measured, the bounded wait.
- **D8 secondaries stay assembly-only;** the worker loop's rules (stores, no print, no `sev`, no PMU).
- **D9 the PMU read** (amends ADR-0057 D2; annotates `pmu_instrument.md` §7).
- **D10 console** (`[BAR]`, ` bar:`; amends ADR-0074 D10's list of ON-image output).
- **D11 verification and the sitting** (§6).
- **Amends:** ADR-0074 D7.4 (scope of the read protocol), D8.1–D8.3 (the idle loop gains the worker
  branch), D10 (console), and D1.3 if Q3 is answered (b); ADR-0057 D2 (a new PMU read site); R0460's
  `pmu_instrument.md` §7 (annotation); ADR-0072 A2.D2 cited, not amended (the hook shares its
  placement).

### 7.2 Model recommendation (rule 13)

R0536 writes new cross-core state and a new synchronisation mechanism: escalated. **Gate 1 Sonnet**
(rule 13: "Gates 0, 1, and 5 stay on Sonnet even in an escalated release"); **Gates 2, 3, 4 Opus**
(Gate 2 blind, `gate-architecture-review`; Gate 3 `gate-new-mechanism-implementation`); **Gate 5
Sonnet**; **Fable** via `gate-deep-investigation` for one finding only if the memory model is in
question (e.g. a non-zero P3 count, or a wake-up behaviour S5 does not explain) [read: protocol
`:136-157`]. This Gate 0 on Opus is a recorded deviation, not a precedent.

### 7.3 The sequence revisited

| release | R0533's plan | revisited |
|---|---|---|
| **R0536 Barrier Instrument** | the word protocol, measured; ADR | as planned; ADR-0075; the shadow streams the real record so `C` is the real transfer's |
| **R0537 Line Profile** | per-process per-line histograms, E-PROF style | **keep, with two changes**: (a) per-line **pairs** `(B_N, D_{N−1})` (or the distribution of their difference) and the Paula/presentation costs, not only per-process histograms (§2.5); (b) built **on R0536's image** (the barrier option and the profile in one image, each switchable), so R0538 reads one image |
| **R0538 Go/No-Go** | computation and Francesco's decision; no new sitting | **one decisive sitting of the combined image** (or the computation from R0537's sitting if R0537 already ran the combined image), then `T_N` per line, `G`, and the decision under Q4's rule with the heaviest phase re-read in that image |
| **R0539 GIC** | after a go (Q5) | unchanged: only after a go |

Merging R0536 and R0537 is possible but not recommended: R0537's profile is a named, expiring
exception inside `src/machine` (the E-PROF pattern), R0536 touches no model file; merged, a model
change would ride in a release whose determinism argument rests on touching none [inferred].

---

## 8. Register — rows this Gate 0 touches or proposes

| row | effect | grade / owner |
|---|---|---|
| **R-SMP-DDI0487** | the ordering part is **answered at this Gate 0** by the excerpts of §3 (B2.2, B2.3, B2.6, B2.12, D1.7, D12; C6.2.150; D24.2.83); it closes for R0536 when ADR-0075 is ratified. Still open: the *Asynchronous exception masking* A/B tables (R0539) | owner R0536 (Gate 1 cites), then R0539 |
| **R-PROBE-L2CTL** | trigger not fired: R0536 measures the transfer directly and needs no L2 latency model. Reading `L2ECTLR_EL1` at EL1 is not settled: S1 4.3.59's table shows `RWam` for EL1(NS) and its notes speak of *write* access ("am Write access if ACTLR_EL3.L2ECTLR is 1 and ACTLR_EL2.L2ECTLR is 1"), the same ambiguity R0533 §7 B-ii.2 left open for `CPUECTLR_EL1`; `ACTLR_EL2` = 0 on the board (R0534 V7), so a safe read is an EL2 read | stays open; owner R0538's Gate 0 |
| **R-SMP-PREFETCH** | not R0536's: Q7's measurement needs EL2 writes (`ACTLR_EL3`-gated) on core 0; orthogonal to the barrier | stays open; owner R0538's Gate 0 or a release of its own |
| **R-LAYOUT-LOTTERY** | R0536 makes no cross-image comparison (§6.4) | unchanged |
| **R-UART-RX-DAMAGE** | the sitting's captures stay ≤ 180 s (§6.2), below the onset seen at 215–235 s | unchanged |
| **R-SMP-FLIP** | R0536 supplies "the in-image on/off measurement (R0536's handshake)" the flip needs | unchanged; input provided |
| **R-SMP-ASYNC** | unchanged (interrupts stay masked) | R0539 |
| **R-BAR-HEAVIEST** (new) | the go/no-go's heaviest phase is now *State of the Art* at `ratio` 83 → `G ≥ 1.20` (§2.6) | Francesco (Q4); R0538 |
| **R-BAR-JOINT** (new) | the critical path needs per-line pairs `(B_N, D_{N−1})` (§2.5) | R0537's Gate 0 |
| **R-BAR-ISAR** (new) | `ID_AA64ISAR0_EL1` (no LSE) and `CTR_EL0` (ERG, CWG) are [read] from S1, unread on silicon | R0536's sitting (Part A prints them) |
| **R-BAR-SPACING** (new) | whether neighbouring 64-B lines interfere through a prefetcher is unstated in the text read | Gate 1 decides 64 or 128 B; the micro-benchmark may compare |

---

## 9. Questions for Francesco

**Q1 — Secondaries stay assembly-only in R0536?** The worker loops are a few dozen instructions; C
would relax ADR-0074 D8.1's checkable rule ("No C, no `bl`, no `blr`") for no gain now.
**Recommendation: yes, assembly-only; the change comes with *Components on Cores*, whose Denise
replay is C and whose ADR relaxes D8.1.**

**Q2 — The shadow streams the real closed record (read-only) from the worker core?** The alternative
is a synthetic buffer core 0 fills, which adds work to core 0 and misses the slot-reuse write-misses
that `C` is about. The worker learns only an address and a length; it never writes machine memory
(object-level rule). **Recommendation: yes, the real record — it makes `C` the transfer Denise's core
will actually make.**

**Q3 — How is *only timing changes* shown on the board?** (a) structurally only, as R0535 (no model
file changes; the worker's stores confined by an object rule; the hook calls no machine entry); (b)
also by one hash part with the shadow on, which needs ADR-0074 D1.3 and D10 amended (no `[SMP]`/`[BAR]`
lines in a hash image) and a capture ≤ 3,000 fields. **Recommendation: (a)** — nothing the workers
write is read by the machine, the hook is outside `src/machine`, and the hash part would widen
ADR-0074 for a claim the structure settles; (b) belongs to the release whose secondaries first do
machine work (*Components on Cores*), where it is indispensable.

**Q4 — The go/no-go's heaviest phase is now *State of the Art* (`ratio` 83.17 at R0532's A2 sitting),
which makes your rule read `G ≥ 1.20`, not 1.05.** Your rule ("Q4 b con a come minimo") is unchanged;
the number it yields has moved because the board has since read a heavier phase than *Capricorn One*'s
95. **Recommendation: confirm that `r` is re-read in the go/no-go image on the heaviest phase of the
acceptance set as measured then (today *State of the Art*'s steady state), so R0538 is not surprised
by a margin (0.20) four times the one written in R0533 (0.05).**

**Q5 — Fold the line profile into the same image (R0537 built on R0536's option) and let R0538's
decision rest on one sitting of that image?** Two images would put the ≈ 6.3 % layout lottery
between `X`/`C` and the per-process line costs, larger than the barrier's expected cost.
**Recommendation: yes — R0537 keeps its own release and ADR exception, but its image carries R0536's
option, and R0538 decides from one image.**

**Q6 — Spend Part A's time on the `SEV` variant at all?** S5 itself says `SEV` wake-up "might be
significantly greater and more variable" than the monitor's and recommends the latter. Measuring it
costs a few hundred milliseconds at boot and one `[BAR]` line, and turns the S5 sentence into a
number for this A72. **Recommendation: yes, keep it as a comparison variant in Part A only; the
shadow (Part B) uses the monitor wake-up.**

---

## 10. Gate 0 protocol, applied (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

### Family A — completeness

**A-i / A-ii — sweeps and dispositions.** Text extracted per page with `pdfminer` under `python3 -I`
into a scratch directory outside the repository (S1: all 575 pages; S5: every page of the PDF, one
process); names searched with whitespace flattened (A-iv-ter); the page **list** produced by a
bare-pattern match and the context printed separately (A-iv-quinquies). Page numbers below are
pdfminer page indices: the PDF page is index + 1; DDI 0487's printed page is index + 1 as well; the
TRM's printed pages are chapter-numbered (e.g. index 113 is printed 4-114).

*S1 (A72 TRM, 575 pages):*

| name | pages returned | disposition |
|---|---|---|
| `ID_AA64ISAR0_EL1` | 76, 113, 114, 363 | **used** 113–114 (4.3.20, Table 4-34); 76 register summary (consulted); 363 the memory-mapped debug view (irrelevant) |
| `Atomic` | none | A-v: the field is absent because bits [63:20] are "Reserved, RES0." (Table 4-34) |
| `latency` | 169, 170, 171, 298, 300–304 | **used** 170–171 (L2CTLR fields), 301, 303 (7.2.5); 169 field figure (consulted); 298 the "Software-programmable variable latency RAMs." bullet (consulted); 300, 302, 304 ECC/slice examples (consulted, same arithmetic) |
| `SCU` | 298, 307 | **used** both (7.1; 7.5 via R0533's excerpt) |
| `snoop` / `Snoop` | 33 + 24 pages | **used** 42 (WFE wakes for snoops, R0533 excerpt), 307 (7.5); the rest are power-mode, ACP, signal-list and register-field mentions (consulted by context print; none states a transfer latency) |
| `exclusive monitor` / `global monitor` | 42, 195, 198, 312, 379, 537 / 291 | **used** 291 (6.4.5, R0533 excerpt), 42 (CLREXMON wake); 195, 198 `CPUACTLR` bits (consulted: performance disables, not used), 312 (L2, consulted), 379, 537 (signals, irrelevant) |
| `ERG` / `Exclusives Reservation` | 121 | **used** (Table 4-40) |
| `CTR_EL0` | 76, 120, 121, 126, 134 | **used** 120–121; 76 summary; 126, 134 trap controls (consulted) |
| `Load-Acquire` / `Store-Release` | 106, 196, 197 / 106, 197 | consulted: 106 the `ID_ISAR` field (AArch32 feature), 196–197 `CPUACTLR` bits disabling load-acquire/store-release optimisations (consulted; reset 0 on the board, R0534 V14) |
| `DMB` | 99, 108, 195–197, 218, 232, 292, 429 | consulted: 99, 108 AArch32 ID fields; 195–197 `CPUACTLR` bits disabling the load-pass-DMB and DMB-nullification optimisations (enabled at the board's `CPUACTLR_EL1` = 0, R0534 V14); 218, 232 the deprecated CP15 barrier operations; 292 `LDRT`/`STRT` bracketed by `DMB` (irrelevant); 429 the PMU event `DMB_SPEC` (not one of the six shipped events); none states a cost |
| `WFE` / `SEV` | 15 / 5 pages | **used** 42 (2.4.1); 126, 134 (`SCTLR`/`HCR` traps, consulted, configured by R0535); 201, 204 (`CPUACTLR` bit 7, R0534 V14); rest power modes and signals (irrelevant) |
| `cycles` | 22 pages | consulted by context print: power-mode timings, ECC, PMU events, debug; **no core-to-core transfer figure** — the basis of §3.6's "must be measured" |

*S5 (DDI 0487 M.d, all 17,150 pages, one process, no extraction error reported):*

| name | pages returned (index) | disposition |
|---|---|---|
| `Other-multi-copy atomic` | 251, 17134 | **used** both (B2.2.4; Glossary) |
| `Barrier-ordered-before` | 254, 277, 279, 287, 299, 303–304, 321, 324, 7925, 11520, 11523–11524, 11540 | **used** 254, 277–279, 299, 303–304; 287 (B2.4.1 completion and endpoint ordering: Device / Non-cacheable endpoints, consulted, irrelevant to WB memory), 321, 324 (B2.10 gathering rules, consulted), 7925 (GCS, irrelevant), 11520–11540 (E2, the AArch32 restatement, consulted) |
| `Load-Acquire` / `Store-Release` | 183 / 182 pages | **used** 298, 303–304, 311–312 (B2.8 alignment), 333; consulted: A2 feature lists (99, 116, 123, 154–155: FEAT_LOR, FEAT_LRCPC and later — not on an ARMv8.0 core), 289 (LORegions), 325 (gathering), 380–397 (C3 instruction-class lists), 1888–2400 (C6 instruction pages: each refers to B2.6.10), E/F/G parts (AArch32), J (pseudocode), K10/K11 (supplementary) |
| `LDAR ` / `STLR ` / `LDAXR` | 14 / 25 / 13 | **read** 2251, 2696, 2259 (instruction pages; semantics by reference to B2.6.10); 389–390 (C3.2.11 class description, consulted); 333 (B2.12 table, used); 893–896, 958 (encoding index, DIT list: irrelevant); 9223 (`ID_AA64ISAR1_EL1` LRCPC field, irrelevant); 14930 (Debug state, irrelevant); 16909–16987 (K10 examples, supplementary, consulted); 17003–17017 (K11, **used** as corroboration) |
| `DMB ISH` | 17014, 17020 | consulted (K11.5 cache-maintenance examples, supplementary); the option's meaning is C6.2.150's (**used**) |
| `global monitor` | 336–340, 342–343, 7265, 7267, 11553–11559, 11935–12015, 13515, 17008, 17010 | **used** 336, 339, 343, 7267; 337–338, 340, 342 (state machines and restrictions, consulted; the restriction used is B2.12.5's opening); 7265 (Event Register, R0535's excerpt); 11553–11559, 11935–12015, 13515 (AArch32 restatements, consulted); 17008–17010 (K11, corroboration) |
| `clearing of the global monitor` | 7265, 7267, 13515 | **used** 7265 (via R0535), 7267; 13515 AArch32 (consulted) |
| `low latency wakeup` | 7267 | **used** |
| `SEVL` | 31 pages | **used** 343, 7267, 17010–17011; consulted: instruction pages and encodings (2214–2215, 2634, 12273), ID fields (9354–9357, 14121–14123: `SEVL` present from v8.0), AArch32 (11559, 13514–13515), hints (11613, 11645, 11686, 11730), pseudocode (16184, 16705), Debug (14931, 14939) |
| `Exclusives reservation granule` | 339, 341, 8627, 11556–11558, 13911 | **used** 339, 8627; 341 (restriction on accesses inside the granule, consulted: the barrier uses no `STXR`), 11556–11558, 13911 (AArch32, consulted) |
| `FEAT_LSE ` | 26 pages | **used** 100, 9215; consulted: 176 (Armv9.4 list), 341, 877–921 (atomic-instruction encodings), 8390, 8676, 8752, 8829 (ESR syndromes for atomics), 11557, 14930 — none applies to a core without FEAT_LSE |
| `FEAT_LSE2` | 23 pages | **used** 311–312; consulted 112, 123 (Armv8.4 list), 250–251 (single-copy atomicity extensions), 387–407, 9259 (`ID_AA64MMFR2_EL1.AT`), 9713–9784, 16069–16176 (pseudocode) |

The instruction pages for `LDAR` (2251), `STLR` (2696), `LDXR` (2418), `STXR` (2803) and `WFE` (2927)
were read: each points back to B2.6.10 or B2.12 for its semantics (consulted; no further rule). The
PMU chapter (D13, indices 7944–7990) was swept for ordering statements on counter reads: it states
that the PMU "Must provide broadly accurate and statistically useful count information." (D13.2) and
gives synchronisation rules for register writes and snapshots, none for a `PMCCNTR_EL0` read against
memory accesses — the reason §4.2's `ISB` brackets are graded [inferred].

**A-iii:** no completeness claim beyond the sweeps shown.
**A-iv (text layer):** S1's short pages were examined at R0533 (none content-only-as-image); S5's
extraction reports per page any extraction error in-line — the README states the count. The tables
quoted (C6.2.150's options, D24.2.83's values, S1 Tables 4-34, 4-40, L2CTLR fields) come out
flattened: each label/meaning pairing is graded [inferred] where used.
**A-iv-bis/ter/quinquies:** Python over flattened text; the page list and the context are separate
operations.
**A-v:** §3.6 states what S1/S5 say adjacent to the missing latency figure; §3.2 what S1 says where
`Atomic` is absent.

### Family B — weighting

- **B-i, single-source claims.** "No LSE" rests on S1's RES0 bits read against S5's field
  definition; the core's ARMv8.0 identity (`MIDR` r0p3) does **not** corroborate it, because S5 makes
  FEAT_LSE optional from Armv8.0 — the brief's premise "ARMv8.0: no LSE" was checked and found
  insufficient on its own; the silicon read is owed (R-BAR-ISAR). ERG/CWG = 64 B: S1 alone, consistent with the 64-byte line read on silicon (R0534
  V10); `CTR_EL0` read owed. The SEV-latency guidance: S5 alone (D1.7.1.5), corroborated by the
  supplementary K11.3.4; it is a *recommendation*, which is why Part A measures it (Q6).
- **B-ii, conflicts.** (1) *DMB qualifiers.* M.d says `ISH` behaves as `SY` and is deprecated; the
  A72 (ARMv8.0) predates the change. Resolved by not depending on it (§3.1): every barrier here is
  intra-cluster, Inner Shareable. (2) *ADR-0074 D7.4 vs the barrier lines.* D7.4 makes `smp_fetch`
  "the only function that loads a record or a spin word"; the barrier lines are neither, and are
  coherent; resolved by an explicit ADR decision (D5), not by reading D7.4 loosely. (3) *R0533's
  "about 1.05".* Superseded by a later board reading (R0532 A2); the rule is unchanged (§2.6, Q4).
- **B-iii:** no claim rests on a count of agreeing sources.
- **B-iv:** no outlier followed. K11 (supplementary) is never the authority for a rule.

---

## 11. Limits — what could not be verified

- **No core-to-core latency, wake-up latency or contention figure exists in the admitted sources**;
  every such number in this record is R0499's estimate or the Roadmap's [I], marked as such.
- The formal concurrency model (the machine-readable model B2.3 transliterates) is not in the PDF and
  was not consulted; the ordering argument rests on B2.3's transliterated relations and B2.6's text.
- `ID_AA64ISAR0_EL1` and `CTR_EL0` are unread on silicon (R-BAR-ISAR).
- Whether the A72's prefetchers make neighbouring lines interfere is not stated in the text read
  (R-BAR-SPACING).
- The record's **used** size per line, and the per-line distribution of `D_{N−1} − B_N`, are unmeasured
  (R0537).
- Struct sizes come from a host LP64 compile, not the board's object.
- No host or board build, test or run was made; `reference/` untouched.
