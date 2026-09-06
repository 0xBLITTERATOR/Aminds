# Real-Time Fidelity Recovery — dossier (Research, Roadmap §6)

**Vehicle:** Research activity (Roadmap §6 — no Gates, no Freeze, may
fail, may be discarded). **Authorises nothing.** Opened 2026-09-04 on
Francesco's Prompt 2 (`PROMPT_2_Performance_Fidelity.md`, filed in this
folder) with his four pre-flight conditions applied
(`attribution.md` §0). **Branch:** `research/rt-fidelity` carries the
measurement instruments only (compile-time engine exclusions, the PMU
image, the build-flag override); nothing on it merges to main.

**Model in force, read from the settings files:** the project's
`.claude/settings.json` carries a `permissions` block and nothing else;
`~/.claude/settings.json` carries `"model": "opus"` and no
`fallbackModel` or `effortLevel` key. Research carries no Gate model
rule; recorded for the audit trail only.

**Ground-truth boundary (Manifest §4.3.1, §6.4, §35.5).** Claims about
the Cortex-A72 and the BCM2711 cite the Arm Architecture Reference
Manual (DDI 0487) or the BCM2711 peripherals datasheet; claims about the
Amiga and the MC68000 cite the AHRM, the RKMs or the Motorola PRM. The
two groups are not interchangeable. Anything this dossier could not cite
is marked **VERIFY** and blocks nothing until verified.

---

## 1. Why this is fidelity, not performance

Manifest §4.5.1: "Achieving hard real-time execution requirements is not
considered optional performance optimization. Requirements such as:
50Hz/60Hz frame pacing; DMA slot timing; Copper execution timing; input
latency constraints; are classified as requirements of Historical
Fidelity." §17.7 repeats it: "Real-time behavior is not treated as
optional optimization. It is part of recreating the machine." §7.3
places Historical Fidelity first and Performance fifth. A machine that
cannot hold real time therefore fails the first principle, and the
"Performance is fifth" argument — which ADR-0040 D3 used, before
ratification, to defer measurement — does not license leaving the
deficit in place. Every candidate below is evaluated as remediation of
a fidelity requirement, and every one that would trade §7.3's higher
priorities for speed is rejected by name (§8).

## 2. What is established, and by which instrument

Three instruments exist and are frozen; nothing here invents a fourth.

- **The R0375 method** — the R0362 guest (26,916,013 instructions;
  134,782,603 CCK = 38.000 s of Amiga time since R0425's X-C1, 605
  before), run to completion, its twenty UART lines diffed against
  `tests/execution/frozen/rulez68k.golden`; wall clock from the ARM
  generic timer. On the target it is Francesco's alone. On the host the
  same guest runs through the `timed68k` target, whose R0365 check
  asserts bit-identity with the recorded values.
- **The R0396 per-cycle bus trace** — every bus cycle recorded, two
  runs compared cycle by cycle; the instrument for §23 equivalence
  claims. Off by default; cost when off measured at R0396: 19.52 ns per
  bus cycle traced-off against 20.85 traced-on.
- **The host proxy** — this development host (Apple M1 Pro; CMake
  Release, i.e. `-O3`; `CPU implementer 0x61`). R0425's target report
  established the proxy's validity: the R0396→R0425 slowdown was 3.97×
  on the host and 4.08× on the target, the same workload; and the two
  absolute pairs on record give a host→target factor of **6.47×**
  (R0396/R0377: 0.788 s → 5.095 s) and **6.61×** (R0425: 3.147 s →
  20.788 s). The proxy ranks engines and predicts; it does not replace
  the target figure.

The measured record, target side (all R0375 method; all captured):

| when | build | wall clock | ns/CCK | speed | capture |
|---|---|---|---|---|---|
| 2026-08-25 (R0377) | CPU + memory (R0375 image) | 5.095 s | 37.8 | 7.45× | `releases/R0375_Guest_On_Hardware/target/validation_report.md` |
| 2026-09-03 (R0425) | + CIAs, interrupts, Agnus, bitplane DMA, Copper, sprite/audio/disk DMA, serial UART, prefetch | 20.788 s | 154.2 | 1.82× | `releases/R0425_CPU_Prefetch_Queue/target/validation_report.md` |
| 2026-09-03 (Francesco) | "without Denise" | ~47.5 s | ~352 | ~0.80× | **none — hypothesis H-P1** (`attribution.md` §0, §3) |

**Two facts the prompt framed, re-examined.** (1) "The post-R0426
increment alone exceeds Agnus and the CIAs combined" — the 20.788 s
build is R0425's and already carried every Agnus DMA engine but the
Blitter, so the row labelled "+ Agnus, CIA" understates its content by
seven engines; the arithmetic that follows (11% / 33% / 56%) is
re-labelled in `attribution.md` §2 and the host proxy replaces it with
a per-release series. (2) "This guest emits twenty UART lines and
nothing else … ~352 ns/CCK is what an inactive chipset costs" — the
second half holds for whatever the true figure is: the R0362 guest
leaves DMACON at its reset value, opens no display, arms no sprite, no
audio channel, no disk, no serial transfer, so every engine cost it
measures is the cost of an engine with no work.

## 3. Attribution — the answer, in short (full detail in `attribution.md`)

Host proxy, release by release (median of three, ns per CCK, Release
build; the guest's CCK total is printed by every run and is identical
across the series except for the two-CCK X-C1 change at R0425):

| step | engine(s) landed | host ns/CCK after | Δ host ns/CCK | share of the R0396→R0431 growth |
|---|---|---|---|---|
| R0396 | (baseline: CPU, memory, bus, trace hook) | 5.85 | — | — |
| R0406–R0409 | CIA pair, interrupt backbone, ESYNC, Agnus skeleton | 9.22 | +3.37 | 6% |
| R0410–R0412 | bitplane DMA, Copper, sprite DMA | 10.31 | +1.09 | 2% |
| R0413 | **audio DMA** | 16.92 | **+6.61** | 12% |
| R0416–R0420 | disk DMA, serial UART, ports, keyboard | 19.23 | +2.31 | 4% |
| R0425 | CPU prefetch queue (per instruction) | 23.35 | +4.12 | 7% |
| R0426 | Blitter | 20.58 | **−2.77** | −5% |
| R0427 | **Denise playfield** | 37.38 | **+16.80** | 29% |
| R0428 | **Denise sprites** | 55.44 | **+18.07** | 32% |
| R0429 | Denise collisions | 62.76 | +7.32 | 13% |
| R0431 | interlace timing | 63.03 | +0.27 | 0.5% |

**Denise, idle, is two thirds of everything added since R0396 (42.2 of
57.2 ns/CCK on the host).** The audio engine is the next single item.
The Blitter release made the machine slightly faster, not slower. The
interlace release is within noise. The engine-exclusion variants at HEAD
(`attribution.md` §4, `host_variants.csv`; every one golden-identical)
isolate each engine's idle cost independently of release order:

| engine skipped | saved ns/CCK (host) | share of BASE 62.77 |
|---|---|---|
| Denise | 42.19 | 67.2% |
| audio | 7.00 | 11.2% |
| sprite DMA (prologue + gate) | 2.72 | 4.3% |
| serial | 1.25 | 2.0% |
| Copper / Blitter / disk / bitplane prologues | 0.56 / 0.45 / 0.24 / −0.29 | ≤ 0.9% each |
| all eight (the floor: CPU, memory, bus, timing, CIA, POT, derive) | 51.49 → floor 11.28 | — |

The floor is R0396's 5.85 plus the prefetch queue's 4.12 plus ~1.3 of
per-clock CIA/POT/derive work.

**MEASURED on the target, 2026-09-04 (Francesco's M1 session,
`attribution.md` §7) — the prediction that stood here (≈ 55 s, ≈ 0.69×)
is WITHDRAWN:** R0431's engine runs the guest in **140.4 s — 1,042
ns/CCK, 0.27× real Amiga speed**; the machine without Denise in 20.2 s
(1.88×); the floor (no engines) in 12.1 s (3.13×). Denise, idle, is
**86%** of the target's per-clock cost (the host said 67%): the
host→target factor is 7–8× for the CPU path and clock, and 20–70× for
the per-colour-clock engines. **H-P1 is refuted**: no build gives
~47.5 s. The machine is in open violation of §4.5.1/§17.7 today.

## 4. Measurement hygiene — what must be excluded before any conclusion

| item | status | how excluded |
|---|---|---|
| R0396 bus trace on | trace hook is NULL unless attached; the R0375 image never attaches it; cost when off 19.52 vs 20.85 ns per bus cycle (~7%) — cannot explain a factor of 4 or 10 | print of the hook state added to no image (it has no accessor); **the R0375 image has no attach call — verified by grep on `src/hal/rpi4/`** |
| optimisation level | target `-O2` fixed in `src/hal/rpi4/CMakeLists.txt` (R0374); host Release = `-O3` | the configuration line each image prints; the research images name their variant on the same line |
| residual instrumentation from Blitter/Denise work | none found in the tick path: `den_tick`, `blt_tick` carry no counters; the only per-CCK bookkeeping added since R0426 is `dma_slot_taken`, `blt_claimed`, `blt_step_kind` (machine semantics, not instrumentation) | sweep of `src/machine/*.c` for `printf`, `fprintf`, `clock`, `cck %`, `bench_` — none inside `am_chipset_tick`'s reach |
| same frozen binary | `guest_image.h` carries the frozen hash; the image's build-time check asserts it (`[PASS] the frozen binary still matches its recorded hash`) | every image's check count is in `data/images/MANIFEST.md` |
| workload identity (Francesco's condition 2) | every run prints instructions and CCK; the series is identical except 605→603 CCK at R0425 (X-C1); the guest's timed intervals are asserted by the run itself | compare only on equal totals; otherwise normalise per CCK — `attribution.md` does both |
| thermal state | the target's clock falls under sustained load (Exec v1.4 §4.5); a single 50-s run after idle is the most favourable case, a run after several is not | M1 session protocol: record the order of captures and the idle time between them; run BASE first AND last, the pair bounds the drift; **VERIFY** the BCM2711's throttling threshold and the board's cooling — not citable here, Francesco's to state |
| host proxy contamination | the host runs in a Linux VM on Apple silicon (`implementer 0x61`); other processes, frequency scaling | three runs per point, median reported, spread in the CSVs (≤1.5%); the proxy is used for ranking and prediction, never as the cadence figure |
| Debug vs Release on the host | the tree `verify` uses is Debug (`-O0`: 43.0 s for the same guest); only Release figures are used here | build type printed by the run (`built optimised, NDEBUG`) |
| the "built -O2" string in `guest.c` is a literal, not derived from the flags | true of the frozen image; a `-O3` image built from main would lie in its own capture | the research images append `RESEARCH VARIANT: <name>`; a future release should derive the line from the flags (R0363's own rule) — **noted, not changed** |
| golden identity of every variant | asserted host-side by the `timed68k` target's R0365 check on every variant before its image is built; a variant that diverges is a defect, not a data point | `host_variants.csv` column `golden_identity` |

## 5. Cost class — memory-, branch- or instruction-bound?

**SETTLED 2026-09-05, session 3 (`attribution.md` §9.3): INSTRUCTION-BOUND.**
The overflow-safe PMU on the gated engine measured IPC 2.16 (of the
A72's 3-wide issue), branch misprediction 0.83%, and L1D/L1I/L2 refills
and TLB refills all at or below the noise floor (L1D refills 0.03 per
1000 CCK). By the decision rule below — IPC near the core's width with
near-zero misses — the loop is compute-dense and cache-resident; the
per-CCK cost is instructions retired, not memory stalls. **The
memory-bound prior that stood in this section is refuted.** Two
consequences: the build reserve (RTF-2) is the right lever and measured
16–24% on the target (`-O3`/`-O3 -mcpu -flto`, §9.4); and Group C1's
hot/cold struct split is dropped — L1D refills are already zero, so it
has nothing to recover. The core, measured by cycles against wall time,
runs the gated guest at 1.502 GHz and the board is not throttled, so the
earlier "≈ 1.0 GHz" clock lever is refuted too (§9.2). The prior below
is kept for the record.

**Prior (inference, not measurement) — REFUTED, kept for the record.** The M1 Pro at `-O3` ran the
R0375 workload at 49.38× against the target's 7.45×, a 6.6× ratio. The
same ratio holds at R0425 (6.6×) and R0396 (6.5×) — it did not widen as
the chipset grew, which argues that the chipset's added cost is of the
same class as the CPU interpreter's, whatever that class is. Clock
alone (a Cortex-A72 at 1.5 GHz against a Firestorm core at ~3.2 GHz)
explains about 2.1×; issue width and memory hierarchy must carry the
remaining ~3×, which is the signature of a loop bound by memory latency
or by branch misprediction rather than by instruction count. The idle
chipset's shape supports it: per colour clock the tick touches
`am_chipset_t` fields scattered across a 1.3 MB machine struct (the
guest RAM sits between hot fields), and every engine's early-out is a
data-dependent branch.

**Evidence from the target (2026-09-04): the cycle count only.** Both
PMU images ran; the six 32-bit event counters WRAPPED over the 140-s
run (residues modulo 2³², `attribution.md` §7.4) — an instrument
defect, repaired for the next session with overflow counting. The
64-bit cycle counter gave **1,039 cycles per colour clock against 1,042
ns of wall time: the core ran at ≈ 1.0 GHz, not its rated 1.5** —
either the SoC's soft-throttle step or an un-boosted firmware default
that a bare-metal image must lift through the mailbox. VERIFY next
session (clock and throttle queries at start and end). Cost class:
**undetermined**, honestly, for that stated reason; the engine
attribution decided the ordering on its own (§7.5 of the attribution).

**Evidence the M1 session produces.** Two images (`PMU_SET1`,
`PMU_SET2`) count, over the whole guest run, with the architectural PMU
(Arm ARM DDI 0487, chapter D7 "The Performance Monitors Extension";
register descriptions D13): the cycle counter plus, set 1,
`INST_RETIRED` (0x08), `BR_MIS_PRED` (0x10), `BR_PRED` (0x12),
`L1D_CACHE_REFILL` (0x03), `L1I_CACHE_REFILL` (0x01),
`L2D_CACHE_REFILL` (0x17); set 2, `MEM_ACCESS` (0x13), `L1D_CACHE`
(0x04), `L1I_CACHE` (0x14), `L2D_CACHE` (0x16), `L1D_TLB_REFILL`
(0x05), `L1I_TLB_REFILL` (0x02). These are the Arm ARM's common
architectural event numbers (D7.10, "Common event numbers"); whether
the A72 implements each is read from `PMCEID0_EL0` at run time and
printed as a bitmap, so the capture carries its own proof rather than a
citation to the A72 TRM. Justification per event: cycles and
instructions give IPC (an A72 issues up to three instructions per cycle
— **VERIFY** against the A72 TRM if the figure is used, not needed for
the IPC ratio itself); `BR_MIS_PRED`/`BR_PRED` give the misprediction
rate; L1D/L1I/L2 refills give the miss rates per CCK; `MEM_ACCESS` the
load/store density; the TLB refills exclude the 1 GiB block mapping as
a cause. The decision rule, written before the run: IPC below ~1 with
L1D or L2 refills per CCK above one → memory-bound; IPC below ~1 with a
misprediction rate above ~5% of branches → branch-bound; IPC near the
core's width → instruction-bound (only then does `-O3`'s
instruction-count effect matter more than its I-cache effect). **The
honest outcome "undetermined" is reachable**: if the PMU registers trap
(MDCR_EL2 set-up wrong) the image prints its own failure and the
question stays open at zero cost to the other captures.

## 6. Candidates, uniform record

Each record: **layer** (machine semantics / execution architecture /
platform / build only); **expected return** with basis (M = measured,
I = inferred); **fidelity and determinism risk** with the governing
Manifest section; **instrument** that proves it (R0375 golden; R0396
per-cycle trace over one PAL frame, 70,824 CCK, at two offsets; or
both); **target sessions**; **expiry**; **owning Gate**.

### Group A — entry gates on unconditionally-ticked engines

**The pattern, named (Francesco, Prompt 3 §3.1).** Denise idle at 67%
is not a Denise finding; it is the third instance of one design shape
already documented twice in the source as deliberate: `aud_tick` runs
every channel's arc every colour clock ("AUDxON is a PER-CHANNEL
condition on the arcs themselves, not a freeze switch like SPREN");
`ser_tick` runs TX and RX every clock because the UART "can run with
every DMA channel off"; and `den_tick` runs four periods per clock
whatever BPLCON0 holds. Three instances is a pattern, not three
oversights: **an engine whose per-clock work does not depend on
whether it has work.** It is named here so that Paula's output path and
the Platform Output work do not reproduce it and re-earn the same
margin later — every new per-CCK participant must state, at its Gate 2,
what its idle arc costs and why it cannot be gated, or gate it. Where
the missing gate is documented as deliberate, the remediation must
ARGUE observable equivalence (the idle arcs shown to be no-ops; every
gating scalar invalidated at every register write that could change
it) — a Gate 2 obligation of the release that carries it, never an
implementation detail.

The idle-cost table (§3, `attribution.md` §4) is the basis. The
absence of gates is documented as deliberate in `aud_tick` (every
channel's arc runs every colour clock so that the state machine's
transitions happen on the clock the AHRM's Figure 5-8 places them) and
in `ser_tick` (TX and RX every clock so a bit interval is counted by
the clock). A gate must therefore prove observable equivalence: the
arcs taken while idle are no-ops, and every scalar the gate consults is
recomputed at every register write that could change the answer.

**A1 — Denise: skip `den_tick` when no pixel can change.** Layer:
machine semantics (a gate inside the Denise engine). Idle cost: the
largest single item (§3: +42 ns/CCK host across R0427–R0429; the
`NO_DENISE` variant gives the HEAD figure). The idle arcs: with BPU = 0
and the reset window open, `den_tick` runs four periods per colour
clock, each calling `den_colour` (COLOR00), `den_sprites` (eight
channels, none armed) and `den_collide` (bit 0 of CLXDAT set —
**observable**: CLXDAT reads $0001 from reset, ADR-0039's own fact), and
publishes a 908-period line. Equivalence is NOT free: (i) CLXDAT's
continuous PF1–PF2 bit under the all-disabled rule is set every period
while the window is open — a gate must set it once per window-open
period or preserve the per-period write; (ii) the Display
Representation line must still be published every line (its consumers
are outside machine time, §21.3, but its content is validated by
R0427's suite); (iii) `den_hold` (HAM) carries across periods. A
correct gate is "BPU = 0 and no sprite armed and the line's colour is
uniform" → publish the line by fill instead of by period, keep the
CLXDAT semantics by a per-line equivalent. Expected return: I — most of
the Denise idle cost, i.e. up to two thirds of the growth since R0396,
on an idle screen; **zero return on a working display**, which is the
case that matters for Historical Boot (Kickstart 1.3 opens a display
immediately). Risk: §19 chipset fidelity, §15.5 state completeness
(the representation must be identical), ADR-0039 D3/D4 (CLXDAT
timing). Instrument: R0375 golden (blind to Denise) is insufficient —
**the R0427/R0428/R0429 suites plus a per-line memcmp of the Display
Representation between gated and ungated builds over one PAL frame at
two DIWSTRT settings** are the proof; the R0396 trace is unaffected
(Denise makes no bus cycles). Sessions: 0 for the equivalence proof
(host), shared campaign for the figure. Expiry: none, but its value
falls to zero as soon as the display is on — it protects the idle case
only. Owning Gate: Gate 2 of a Denise-gating release (it changes when
CLXDAT bits are written — a chipset design question wearing a
performance costume, per Francesco's rule 4: it goes to the Denise
owner as an input, not into a performance milestone).

**A2 — Audio: gate `aud_tick` on "no channel out of IDLE and none
enabled".** Layer: machine semantics. Idle cost: +6.61 ns/CCK host at
R0413 (the `NO_AUDIO` variant gives the HEAD figure). The idle arc:
`aud_arc` in state IDLE with `on` false does one thing — reloads
`aud_percnt` from `aud_per` — every colour clock for four channels.
Equivalence: the reload is idempotent while idle; a gate scalar
`aud_any_active = OR(state != IDLE) | (DMACON & AUDxEN & DMAEN)` must be
recomputed at every DMACON write, every AUDxLEN/PER/VOL/DAT write, and
at every state transition inside the engine; the four slot checks
(`hpos == AUD_SLOT0 + 2·channel`) call `aud_service` only when a
channel is in a DMA state, so they are covered by the same scalar.
Expected return: I — the audio idle cost, ~10% of the growth, on any
program not playing sound (the guest; Kickstart's boot screen). Risk:
§19 (the engine's transitions must stay on Figure 5-8's clocks), C-12's
recorded reason for the ungated shape (ADR-0029). Instrument: the R0413
suite plus the R0396 trace over one PAL frame with audio DMA enabled on
one channel at two offsets (the DMA cycles must be identical) plus the
R0375 golden. Sessions: shared campaign. Expiry: none. Owning Gate:
Gate 2 of the gating release (audio design owner).

**A3 — Serial: gate `ser_tick` on TX idle and RX line idle.** Layer:
machine semantics. Idle cost: part of R0417's +1.95 ns/CCK (the
`NO_SERIAL` variant gives it alone). The idle arcs: `ser_tx` returns
after two compares when `ser_dat` is 0 and the TSR idle; `ser_rx`
computes the bit interval and the data-bit count (two register reads
and a shift) before testing `ser_rx_cnt == 0` and the start-edge
condition — the start-edge detection needs the previous RXD level every
clock while the line is idle, so RX cannot be gated to zero work: it
can be gated to "level unchanged and counter zero → return". Expected
return: I — small (≤2 ns/CCK host). Risk: §19; the RXD sampling instant
(ADR-0031's bit-interval model). Instrument: R0417 suite (a byte
received at every interval) plus golden. Sessions: shared. Owning
Gate: the gating release's Gate 2.

**A4 — the fixed-slot engines' prologues (`bpl_tick`, `cop_tick`,
`spr_tick`, `blt_tick`, `dsk_tick`).** Each already returns early when
its DMACON gate is closed; the residual per-CCK work is the prologue
(`*_claimed = 0`, two loads, one compare). `dsk_tick` has a full gate.
The variants measure the residual; if it is below the noise (expected:
each ≤0.5 ns/CCK host), no candidate. Recorded so the sweep is complete.

**A5 — `derive_ipl` and the CIA E-tick.** `am_chipset_tick` ends with a
derive when `changed` is set; the CIA pair's E-tick runs every fifth
colour clock. Neither is a candidate: both are the machine's own
timing. Listed for completeness of the per-CCK inventory.

### Group B — the build reserve

**Finding from building the images (not from running them):** `-O3`,
`-O3 -mcpu=cortex-a72`, `-O2 -mcpu=cortex-a72` and `-O2 -flto` all
compile the whole tree under `-Wall -Wextra -Werror` with the
aarch64-none-elf 15.2 toolchain — R0374's reason for stopping at `-O2`
("this code had never met the compiler at any optimisation level") no
longer applies. The LTO image's `nm` shows `am_timing_tick`,
`am_chipset_tick`, `memset` and `memcpy` with no symbol of their own:
LTO inlined the entire per-CCK path across translation units, which is
exactly B3's mechanism; the price is that three of the fourteen
build-time checks (symbol-presence tests for the freestanding
`memset`/`memcpy`/`snprintf`) become vacuous under LTO and must be
re-based on the linked ELF's behaviour before an LTO image could ever
ship. The `-O3` image is 13% larger (471,963 vs 416,475 bytes) — the
I-cache question is real.

**The once-only cost of Group B, quantified as far as it can be before
the session (Francesco, Prompt 3 §3.2).** The reserve is spendable
exactly once; an entry gate is not. The number that decides whether
Platform Output is approached with a net is **the margin remaining
after the reserve is spent**: (speed after RTF-3 with the reserve
unspent) − 1.25×. Prediction from the host proxy: the two gates alone
take the idle machine from ≈ 0.68× to ≈ 3.2×, i.e. ≈ 1.9× of margin
above the criterion with the reserve untouched; spending the reserve
first would buy, by R0363's only measurement of an optimisation level
(`-O0`→`-O3` on the host, 5.3×) scaled to the `-O2`→`-O3` step, at most
a few tens of percent — captures 9–12 give the real figure — and would
leave zero net for Platform Output. If the ordering rule points at
RTF-3 first, that is the expected outcome; if at RTF-2, the reason is
stated before it is followed (Prompt 3 §3.2). The number itself is
computed in `attribution.md` §7 after the session.

**B1 — `-O3`.** Layer: build only. Basis: R0363 measured `-O0` 5.3×
slower than `-O3` on the host; `-O2`→`-O3` on the target is
unmeasured (I). The host proxy runs at `-O3` already, so the host
cannot measure this lever; only the target can. Both outcomes are
plausible on an in-order-ish, small-I-cache core: `-O3`'s inlining and
unrolling can either shorten the per-CCK path or blow the 48 KB
instruction cache (**VERIFY** the A72's L1I size against the A72 TRM).
Risk: none to semantics — the golden must stay byte-identical, and if
it does not, the divergence is a defect in the code's reliance on
undefined behaviour, to be investigated (Francesco's rule: never
normalised away). `-Werror` at `-O3` is the known obstacle (R0374's
reason for `-O2`). Instrument: R0375 golden + the image's own build
checks. Sessions: 0 to build, shared campaign to measure. **Expiry:
the reserve is spendable once** (Roadmap v1.4 "held reserve"): once
spent, Platform Output's pacing and output path land without it —
written into the milestone proposal as M2's cost. Owning Gate: a
build-configuration release's Gate 4 (§30.11 reproducibility: the flag
set is a documented artefact property).

**B2 — `-mcpu=cortex-a72`.** Layer: build only. Basis: I — scheduling
and tuning for the A72 pipeline; typically single-digit percent on
scalar integer code, never measured here. Must be declared as a
reproducibility constraint (§30.11: "target architecture
configuration"), and it binds the image to the A72 — a Pi 5 (Cortex-A76)
image would need its own flag, which is the Roadmap §12 boundary made
visible in the build. Risk: none to semantics; the golden proves it.
Instrument, sessions, expiry, Gate: as B1.

**B3 — LTO (`-flto`).** Layer: build only. Basis: I — on this
component-isolated architecture the per-CCK path crosses `am_bus.c` →
`am_timing.c` → `am_chipset.c` → `am_cia.c` at least four times per
colour clock through non-inlinable calls; LTO lets the compiler inline
across translation units, which is the lever with the largest plausible
return of the three. Constraint, stated: `tests/check_bus_discipline.sh`
sweeps per translation unit, so a unity build would void that
guarantee while LTO preserves it (the TUs still exist; only the link
sees them together). Unknowns: `-flto` with `-ffreestanding`,
`-mgeneral-regs-only` and the custom `link.ld`; the freestanding
`memset`/`memcpy` implementations must survive (they are called by the
compiler's own expansions). The `O2_LTO` image either builds or its
failure log is filed. Instrument, sessions, expiry, Gate: as B1.

### Group C — memory layout and platform

**C1 — hot/cold split of `am_machine_t`.** Layer: execution
architecture (struct layout is not machine semantics, but the
`machine_state_equal` memcmp suites and the HAL size assertion depend
on it). Basis: I — `am_machine_t` is 1,319,000 bytes; `am_memory_t`
holds the 512 KB chip RAM and 512 KB slow RAM inline, and the chipset,
timing, bus and CPU sit around them; the per-CCK hot set is a few
hundred bytes of `am_chipset_t` plus `am_timing_t`, and their L1D
lines compete with the guest RAM's only when the guest touches RAM,
which it does on every bus cycle. Whether that competition costs
anything is exactly what `L1D_CACHE_REFILL` per CCK (set 1) tells.
Risk: §15.5 (the state model must remain complete and whole —
splitting the struct into two objects would put machine state in two
places, against §15.6's one-owner rule, unless the split is inside the
struct as field ordering, which is admissible). Instrument: PMU delta
before/after; golden; the determinism suites (they memcmp the whole
struct). Sessions: 1 (a layout change cannot be measured on the host
with the target's cache). Expiry: none. Owning Gate: Gate 2 of a
layout release. **Cannot be ordered until set 1's L1D figure exists.**

**C2 — block-descriptor mapping of the guest RAM.** **Already in
place**: `mmu.c` maps 0–3 GiB as three 1 GiB Normal blocks and the top
gigabyte in 2 MiB blocks; the guest RAM lives inside the first block.
No TLB pressure candidate exists; set 2's `L1D_TLB_REFILL` per CCK
confirms it and closes the item.

**C3 — region-descriptor memoisation on the bus path.** Layer:
execution architecture (memory decode). Basis: I — see D1 for the
decode cost; a per-access memo is a cache of a pure function of the
address, so ADR-0018 Decision 8's admissibility test applies
("identity, not state": recomputable from nothing, invisible to
`machine_state_equal`, placed outside the machine struct) and Decision
5's restore-hole hazard applies (a memo that survives a snapshot
restore would describe the wrong machine — no savestate exists today,
recorded). The overlay bit (`memory->overlay`) changes the answer for
the low 256 KB and must invalidate the memo — the same "invalidated at
every write that could change the answer" rule as Group A. Superseded
by D1 if D1 is taken (an O(1) table needs no memo). Sessions: shared.
Owning Gate: Gate 2 of a decode release (ADR-0016 territory).

### Group D — decode and dispatch

**D1 — O(1) memory decode.** Layer: execution architecture.
`resolve_cycle` scans a 10-row window table linearly per BYTE
(ADR-0016 U1: a word access is two byte cycles, by design), and
`timed_byte_read` tries `custom_reg_for_cycle` (one masked compare,
then `am_chipset_custom_decode` on a hit) and `cia_for_cycle` (two
range compares) before storage — so a chip-RAM or ROM byte pays two
failed decodes and a linear scan every time. Basis: I for the return;
the cost is per BUS CYCLE, not per CCK, so it scales with the CPU's
access rate (~1 bus cycle per 5 CCK in this guest), i.e. it is part of
the "CPU + memory" 37.8 ns of R0375, not of the chipset's growth. A
256-entry table on A23–A16 (64 KB pages) resolves region kind and
class in one load and preserves U1 (still per byte) and the overlay
test (the table is consulted after it, or two tables are kept). Risk:
§18 memory-is-hardware (the map must remain the ADR-0016 map, not a
new one), determinism (a `static const` table — identity, not state).
Instrument: R0396 per-cycle trace over one PAL frame at two offsets
(every cycle's address, class and grant must be identical) plus the
memory-map suites plus golden. Sessions: shared. Expiry: none. Owning
Gate: Gate 2 of a decode release. **Return bounded by the R0375 figure
(37.8 ns/CCK), not by the chipset's growth — it cannot be the first
lever.**

**D2 — a composite `claims_any` scalar for `cpu_slot_is_eligible`.**
Layer: execution architecture (the arbiter's shape, not its rule).
The predicate consults three header inlines per denial-loop iteration
(`bitplane_claims`, `copper_claims`, `blitter_claims`), each a load and
a compare of a scalar the engines write once per colour clock. A
composite written by the engines (each ORs its bit) makes it one load.
Basis: I — the denial loop runs only while an access waits (odd slots
and stolen slots), i.e. a fraction of bus cycles; the saving is two
loads per iteration. Small. Risk: none to the rule (ADR-0026 D3,
ADR-0027, ADR-0036 D7's predicates keep their definitions; the
composite is derived from them and must be invalidated where each is
written). Instrument: R0396 trace (grant instants identical) + golden.
Sessions: shared. Owning Gate: Gate 2 of a bus release (ADR-0015).
Expected below the measurement floor; listed, not recommended first.

**D3 — the CPU prefetch queue's own cost.** Not a candidate — R0425's
+4.12 ns/CCK host is the price of ADR-0035's fidelity — but recorded
because it is the one CPU-side step in the series; any later CPU
optimisation ADR would start from it.

### Group E — structural: next-event scheduling

> *Annotated 2026-09-06: **E1 evaluated and NOT adopted — ADR-0047 D1 (ratified).** Measured on the busy guest (per-engine, per-class PMU profile, `research/Platform_Output_Cost/pmu_profile.md`): under E1's own whole-clock definition it recovers ≈0% (the audio channel is active on 99.997% of colour clocks); under the generous per-engine reading 1.82 s against 2.36 s needed. The idle-machine ceiling this section reasons from is mostly spent by RTF-3's per-engine gates. The time-advance mechanism (ADR-0013 D1, ADR-0015 D4/D5) stays as it is.*

**E1 — skip colour clocks when no engine has scheduled work.** Layer:
execution architecture — the ADR-0013/0014/0015 engine itself. Basis:
I — the ceiling is the whole idle cost (an idle colour clock would cost
one comparison instead of the full tick), which is why it is the
highest-return candidate; it is also the only one that changes the
machine's time-advance mechanism. The two objections, answered rather
than waved: (1) **the R0396 trace is per bus cycle, not per colour
clock** — a skipped span contains no bus cycle by construction (the
CPU's cycles are the requester that ends a span; DMA cycles belong to
engines that would have scheduled work), so the trace records the same
cycles at the same CCK stamps whether the span was iterated or
skipped; §23 equivalence remains verifiable with the frozen instrument
provided the span-skip is proven never to cross an event that would
have generated a cycle — that proof is the ADR's whole content, and the
trace over one PAL frame at two offsets is its test; (2) **it requires
its own ADR**: ADR-0015 Decision 5's catch-up loop ("idle CCKs tick
Timing and participants; no arbiter test") is the exact window, and
changing it from iteration to arithmetic amends Decisions 4 and 5 and
ADR-0013 Decision 1's "advanced only by `am_timing_tick`, one CCK per
call". The CIA E-tick (every 5 CCK), TOD (every line), VERTB (every
field), the Copper's WAIT wake-up, the audio/disk/sprite slot
positions, Denise's per-line publication and the POT counter are the
events any span must stop at; several of them are per line, which caps
the skippable span at one line minus the engines' slots (~180 of 227
CCK on an idle line) unless Denise is gated (A1). Risk: §16.2/§16.3
(determinism: the next-event computation must be a pure function of
machine state, and every engine's next event must be derivable without
running it — a second spelling of each engine's timing, which is the
very thing §7.2 and the E-period comment warn about). Instrument: both
(golden and the R0396 trace at two offsets; the Denise line memcmp).
Sessions: 1 for the figure; 0 for the equivalence proof. Expiry: none;
its return grows with every engine added. Owning Gate: its own ADR
(architectural authority, §6.3 — Francesco's), then Gate 2. **Cannot
be ordered against Groups A–D until M1 says whether the deficit is
per-visit or per-instruction; if per-visit, E1 and A1 are the only two
levers with a ceiling above the deficit.**

### Group F — exclusions, confirmed with citation

- **Instantaneous blit with cycle charging.** Rejected. §19.6: "Aminds
  must model: blit operations; memory access patterns; DMA
  interaction; bus contention; operation timing" — an instantaneous
  blit models none of the middle three; ADR-0036's per-slot datapath is
  the ratified form. Inverts §7.3 (Fidelity below Performance).
- **Copper-list compilation or caching.** Rejected. §19.5: "The Copper
  must not be implemented as a high-level graphics script processor.
  Its behavior must derive from hardware timing." A compiled list
  derives behaviour from the list, not the beam.
- **CCK dropping under overload.** Rejected. The Exec architecture's
  governor rule — no CCK dropped, no event reordered — and §17.7:
  dropping clocks abandons the fidelity requirement this dossier exists
  to recover; it would make the machine "hold time" by not being the
  machine.
- **Lazy CCR flags.** Rejected. §20.2 ("status register effects" among
  the preserved behaviours) and §15.5 (the state model must represent
  every condition required for deterministic execution — a
  materialise-on-read CCR is state in two representations, and the
  R0396 trace and the savestate obligations under §24.3 both see the
  seam). Also outside this research's subject: the CPU's cost is 37.8
  ns/CCK of the total and was never the growth.

## 7. What can and cannot be ordered today (→ `ranking.md`)

Ordered now, on measurement (host proxy, ranking only): the idle cost
sits in Denise (A1), then audio (A2), then everything else below the
per-item noise. Ordered now, on structure: D1 is bounded by the CPU's
37.8 ns and cannot be first; A4/D2 are below the floor; Group F is out.
**Not orderable without measurement X:** B1/B2/B3 against A1/E1
(needs the target's own -O3/-mcpu/LTO figures, one session, and the
cost class); C1 (needs L1D refills per CCK); E1 against A1 (needs to
know whether an idle line's cost is dominated by Denise's four periods,
in which case A1 alone recovers most of it, or by the sum of prologues,
in which case only E1 does).

## 8. Candidates that would invert §7.3, named

Group F's four; A1 in any form that changes WHEN a CLXDAT bit or a
Display Representation line is written (Fidelity below Performance — it
must be equivalence, proven, or not done); E1 in any form whose
next-event table is a second, independent spelling of an engine's
timing (Maintainability and Reproducibility below Performance — §7.2's
no-magic rule; the table must be derived from the same constants the
engines use, or generated from them).

## 9. Open questions and VERIFY obligations

1. ~~VERIFY H-P1~~ **REFUTED 2026-09-04** (capture 1: 140.4 s; no build
   gives ~47.5 s).
2. ~~VERIFY the host→target factor~~ **MEASURED: not one number** — 8.0×
   for the floor, 7.3× without Denise, 21× for Denise, 21× for audio,
   70× for serial, 16.5× overall. Every 6.5×-scaled prediction is
   withdrawn.
3. ~~VERIFY the exclusion images' goldens~~ **DONE**: all nine booted
   images byte-identical on the twenty timed lines (the totals line
   carries R0425's recorded −2 CCK, as R0425's own report did).
4. ~~VERIFY the PMU image runs at EL1~~ **DONE**: it does (N = 6,
   PMCEID0 = 7FFF0F3F); **but the event counters wrapped at 32 bits —
   repaired for session 2.** NEW: **VERIFY the ARM clock** (≈ 1.0 GHz
   measured by cycles/ns; throttle or default?) via the mailbox in the
   next PMU image. NEW: **VERIFY why `-O3`, `-mcpu=cortex-a72` and
   `-flto` images do not boot** — three boot-marker diagnostics
   prepared; until then the build reserve is not spendable.
5. **VERIFY** the A72's L1I/L1D/L2 sizes and issue width against the
   Cortex-A72 TRM before any I-cache argument for or against `-O3` is
   made on them; the PMU refill counts stand on their own without them.
6. **VERIFY** the BCM2711 throttling behaviour and this board's cooling
   (Francesco's to state); the BASE-first/BASE-last pair bounds the
   drift within the session regardless.
7. **VERIFY** `-flto` builds at all under the freestanding flags and
   `link.ld` (the `O2_LTO` image's build log answers).
8. Open: the margin Platform Output needs (§10's numeric criterion is
   proposed against an estimate until that milestone's own cost is
   measured).
9. Open, not touched (Francesco's constraint): the Correctness
   Campaign's debts and H-9. D1 interacts with H-M2 (unclaimed offsets
   stay placeholder) and H-M7 (the window's arbitration class) — noted,
   left alone.

## 10. The numeric criterion this Research proposes (Francesco's condition 4)

The project has no numeric real-time requirement; without one,
remediation is unbounded. Proposed, in the form the latency annex used
for §7.1 ("what it may not do is leave the requirement unnumbered"):

> **Recovered** means: the R0375 method, on the reference Raspberry Pi
> 4, in a thermally stabilised condition (the BASE image run after ≥
> 10 minutes of the same workload, or the last of a session's captures,
> whichever is later), reports **≥ 1.00× sustained plus a declared
> margin of 0.25×** — i.e. ≥ **1.25× (wall clock ≤ 30.4 s for the
> 38.000 s guest)** — **with the build reserve's state stated in the
> number** ("1.25× with the reserve unspent" and "1.25× with -O3 and
> -mcpu spent" are different results, and only the first leaves
> Platform Output a net).

The 0.25× margin is a **declared convention**, not a derivation: it is
the size of the largest single unmeasured cost still to land (the
output path — rasterising the Display Representation, audio output,
pacing — Roadmap "Platform Output"), estimated from the fact that the
Denise engine alone cost 42 ns/CCK on the host proxy and the output
consumer will touch the same 908-entry lines once per line.
**Discharge trigger, named (Francesco, Prompt 3 §4, accepted with the
criterion):** *the first Platform Output release that measures the
per-CCK cost of the output path — rasterisation of the Display
Representation, audio, and pacing. At that point the margin is
re-derived from measurement and this criterion is restated. Owner: the
Platform Output work.* Without the trigger the figure would stop
biting the moment a Denise gate lands and become a number later readers
mistake for a requirement. Under
the same rule the earlier "SMP suspended below 1.5×" is re-labelled: the
Stage-5 question (Exec §25's "Parallelize derived work, never the
authority of the machine") is closed in the direction the prompt
states — none of the measured cost is delegable, and the presentation
worker's justification (absorbing load variance) has no headroom to act
in below 1.0× — and **SMP is recommended removed from consideration
until the criterion above is met**, "1.25× with the reserve unspent"
being the threshold, by the same convention, not by a separate number —
and with the **same named trigger**: the first Platform Output release
that measures the output path re-derives the margin and restates the
SMP condition with it (owner: the Platform Output work).

**Status of the criterion after session 2 (2026-09-04, `attribution.md`
§8.4):** the idle guest, reserve unspent, no drift over the session —
**1.61×: met for the idle workload.** `-O3 -mstrict-align` alone would
add 15% (1.90×) if spent. The busy machine has never been measured on
the target and needs its own frozen guest; the criterion's "sustained"
is unproven until it exists. The ARM clock (≈ 1.0 GHz on two boots) is
the largest unexamined lever and still needs the mailbox reading.

## 10a. Governance notes recorded at approval (Prompt 3, 2026-09-04)

- The Roadmap revision in `milestone_proposal.md` is **APPROVED** by
  Francesco (Prompt 3 §1); the M1 session is **AUTHORISED** (§2) with
  the run-sheet reorder applied in `attribution.md` §5.
- `Aminds_Strategic_Roadmap_v1.4.md` is pointed at by `CLAUDE.md` and
  the state file as the current Roadmap document; **its content remains
  a proposal pending Francesco's approval** — pointing at it is correct,
  treating its content as adopted is not (Prompt 3 §5). This dossier
  cites v1.4's cadence and held reserve as the record of what was
  proposed there, not as adopted policy.
- The golden-identity admissibility rule for build variants (a variant
  whose diff diverges is a defect, not a measurable variant) is
  confirmed as the formulation (Prompt 3 §5).
- The R0426 (1.82×) and 2026-09-03 (H-P1) measurements are the first
  entries of the per-component cadence and supersede the interim 7.45×
  figure `Aminds_Bare-Metal_Multi-Core_Exec_v1.4` §4.3 cites (recorded
  there in place and in the state file §3d).

## 11. Known weaknesses of this dossier

1. ~~Every target figure after R0425 is a prediction from a host
   proxy~~ **This weakness materialised exactly as written**: the A72
   punishes the per-CCK engines 3× more than the M1 does relative to
   the CPU path; the ranking held, the magnitudes did not. The target
   figures now stand on captures (`attribution.md` §7); the remaining
   predictions are the gated build's figure (owed to session 2) and
   nothing else.
2. ~~The cost class is inferred, not measured~~ **MEASURED 2026-09-05,
   session 3 (§9.3): INSTRUCTION-BOUND** — IPC 2.16, misses ~0. The
   branch this weakness anticipated is the one that occurred: `-O3`/LTO
   (RTF-2) outrank further gating, C1 drops out, and E1 still removes
   instructions. Every "memory-bound" conclusion in this dossier is
   withdrawn.
3. **The idle case is not the case that matters most.** Every Group A
   figure is measured with the engines idle; Historical Boot opens a
   display, runs the Copper and plays sound. A1's return on a live
   display is zero by construction; A2's is zero while sound plays.
   Only Group B, D and E return anything on a busy machine, and only E1
   scales.
4. **H-P1 is probably mislabelled, not merely unproven.** If the M1
   session shows the R0431 BASE near 55 s, the ~47.5 s run was an
   R0427/R0428-era build and the "without Denise" label was wrong; the
   remediation case does not depend on it (1.82× → predicted 0.69× is
   the case), but the state file's §3d row must be corrected either
   way.
5. **The numeric criterion's margin is a convention** (§10) until
   Platform Output measures its own cost.
6. **Group A's equivalence proofs are sketched, not done.** A1 in
   particular touches CLXDAT's continuous bit, whose per-period write
   ADR-0039 ratified; the sketch may not survive its Gate 2.
7. **No BCM2711 or A72 micro-architectural claim in this dossier is
   cited to a datasheet or TRM** beyond the Arm ARM's architectural
   PMU; every such claim is marked VERIFY or is left to the PMU
   capture's own evidence.
