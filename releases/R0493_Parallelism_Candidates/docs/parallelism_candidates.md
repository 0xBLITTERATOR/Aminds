# The parallelism candidates — classes A–E on the evidence, with the cost each would pay

**DTP Research Release G (R0493), revision 9 — 2026-09-23** (revision 1
failed its blind review on 6 blocking findings, revision 2 on 3, revision
3 on 2, revision 4 on 3, revision 5 on 2, revision 6 on 2, revision 7 on 1
— §0 still stating ADR-0048's unmeasured cause as fact; revision 8 PASS
WITH CONDITIONS, applied here as revision 9: the host→board proxy carried
as the range 5.2–6.1, the WAR direction that bears on a pending source
range named — "doubled"
surviving in §1's table; "the two D candidates" in the hand-off, the
third recurrence of an uncounted reclass — form 7's "none inside"
against the document's own machine-side candidates; audio's < 4.7 left
unscoped in §0 and §4 — a mean grant cadence called a floor; audio's
bound covering fetch and volume only, the mix never having run in the
profile; two mirrors and the §16 table lagging audio's reclass — the Class D count not re-derived after audio's reclass; the
worst case stated against a different baseline from the expected case — audio's
deferrable mass bounded wrongly from a symbol group, the item-2 argument
comparing a 4-plane count against a heavy-phase blit length, the demo's
board figure misattributed — `docs/gate2_blind_review.md`:
the host window is 250 frames, not 1,000 — the per-blit figure was 4× too
small; a blit has A and D slots only — its length was overstated 2×; the
item-2 counterexample's premise was refuted by the line it cited; the
presentation worker is Class D under ADR-0037's lifetime contract, not C).** Model in
force this session: Fable (read from the session, not assumed; a research
release runs on the main session under the Gate Model Policy — recorded
per rule 14). Evidence classes: **[M]** measured (run and environment
named), **[D]** derived at the line cited, **[I]** inferred, **[E]**
estimated, **[H]** hypothesis; **[C]** a constant read from the code. No
`src/` change, no instrument of its own, no board step: every figure is a
frozen release's, cited to its line; what this release adds is the cost
model of the brief's §11 and §14 applied to F's edges, the seven
architectural forms of §16 examined conceptually, and the class of each
candidate — A–E — with the strongest counterexample each must survive,
handed to H.

Reads: R0492 (the graph: §2.2–2.4, §3, §4, §6), R0491 (§0, §2, §3.2, §3.3, §3.8,
§4.2–4.4, B1, B2), R0490 (§3.5 `:551–560`, `:704–731`; §3.6 `:741–795`; F-D1–F-D7
`:916–989`), R0487 (§5.2 `:236–248`, §5.3 `:274–283`, §8 `:428–480`), R0486 (§2, §4,
T3), R0485 (§6 `:264–304`, E4 `:515–521`, E5 `:522`), the brief §11, §13, §14, §15, §16,
§17 G; ADR-0037 C3 (`0037:491–498`) and D5 (`:500–508`), ADR-0048
(`0048:22–33`), ADR-0041, ADR-0052 D1/A1.1, ADR-0054 D1 (R0446), ADR-0056 C-AD1,
ADR-0058 A2; `am_chipset.h:2853–2866`; `am_chipset.c:5342`, `:5748`;
`am_bus.c:220–221`; `tools/research/run_guest_perf.c`; `PLATFORM_INPUT_MILESTONE_STATE.md:205–208`
(R-PERF1/R-PERF2/R-PERF3); `R0484…/docs/gate0_profile.md:38` (the 250-frame
window);
`docs/research/2026-09-21_performance_evaluation.md` §0–§1 (the board's
demo phases and the audio knock-out bound, pre-R0481). A citation pass
was made before review (DTP-3, DTP-6, DTP-9), each repair grepped in the
analysis, the release document and the state file.

## 0. The result in one paragraph

**No Class C candidate exists — not in the machine model and not on the
platform** (R0492's hand-off, `:387`, still calls the presentation work
"the one Class C candidate" — F's loose prose, which F's own §2.3
`:216–218` corrects to the brief's Class D)**. Four classifications are Class D: three worker candidates —
the blitter's per-slot work, the platform's presentation work, and
audio's, ranked last — each conditional on the SMP Bring-Up release and
on its own further conditions (the blitter's: a measured join and H's two
bounds; the presentation's: a line queue under C3 and ADR-0048's
regression beaten; audio's: the `aud_tick` split and a sink-attached
profiled run), and a fourth (Denise beyond the line) that is a
representation question, not recommended.** Of F's three
sparse-observer deferrable edges: Denise's is the shipped same-core form,
whose measured gain came not from deferral — deferral alone COST 1.4 % on
the host (R0486 §2) — but from the quiet-run skip and the fill that a
known run extent allowed; the blitter's per-slot work has no such skip
(every word is real work), so its same-core deferral is **Class B in kind
with no proven same-core gain**, while its **cross-core form is Class D
with a computed bound**: on the heavy phase a blit is ≈ 192 D words over
≈ 28.7 busy steps [M, host] ≈ 382 clocks ≈ 108 µs of Amiga time [D]
(R0490 `:610`; R0487 `:242`'s 13.32 CCK a step), 99.08 a frame (`:319`), ≈ 3.9 µs of host time
each [D] for the per-slot work (11.6 % of 823 ms per 250-frame window, R0485
`:302`; R0484 `:38`) ≈ 20–24 µs on the board [E, through the proxy —
≈ 5.2 pre-R0481, `2026-09-21_performance_evaluation.md:20–27`; ≈ 6.1
after R0484, 5,050 ms of board wall for a 250-frame window at ratio ≈ 0.99
against 823 ms host, the host having gained more than the board]; the earliest observer is
the software's DMACONR poll — worst case one grant interval after
BLTSIZE at the phase's MEASURED MEAN cadence, ≈ 6.11 clocks ≈ 1.7 µs
(R0487 `:242`; the record holds no minimum inter-grant distance, so this
is a mean-derived bound [D], not a floor — the true worst case is shorter
and unrecorded), ≈ 11 µs on average [I] — and it needs only BZERO, i.e. the first non-zero D
word, which the worker produces at ≈ 0.10–0.13 µs a word (board [E]) after the
hand-off (typically early: F-D3); the end instant at
≈ 108 µs needs the whole run: a worker handed the frozen run at BLTSIZE has
≈ 4.5–5× the time it needs for the whole blit and, for the first word, ≈ 1.7 µs
against a hand-off plus one word of ≈ 0.14–0.3 µs [E] — the wake-up bound H
owes; the
≈ 99 round trips a frame (two transfers each) cost ≈ 0.02–0.1 % of the
frame at R0487 5.3's [E] 40–200 ns — carried below as ≈ 0.04–0.2 %, each
transfer priced as a full round trip; the D-word landing stays on Core 0 (R0491 §4.3). The bound is
therefore **up to ≈ 11 host points before the landing (unquantified) and
the flush set's tests — ≈ 9–10 % of the heavy phase in the expected case;
in the worst case — the worker late at every flush — a LOSS against
today's non-deferred Core 0 of the flush set's tests, ≈ 1–2 host points
by the Denise analogue [E], plus the hand-offs' ≈ 0.04–0.2 %; against the
same-core B form as baseline, the hand-offs alone [I]**, conditional on the SMP release,
a measured join (F-D7 [H]) and H's bounds on two counterexamples — the
beam race's 8 clocks ≈ 2.26 µs against the worker's wake-up, and a foreign
write INTO a pending source range, whose rate R0490 did not record (on
the heavy phase no cpu → blt RAW row exists at all — below the table's
0.05-a-frame threshold; the 4-plane row's 2,897-clock minimum bounds
nothing without a 4-plane blit extent, which is not in the record). Audio's per-slot work is **Class B** on the same core; its FETCH AND
VOLUME are bounded by the record only ABOVE, at < 4.7 host points ("the
countdown that stays per clock is the larger part" of 9.4, R0490
`:790–792`, I for the split), and its mix never ran in the profiled run
(no audio sink in `run_guest_perf.c`), so the deferrable total is
unmeasured — so its cross-core form is **D, lowest
priority, conditional first on a host symbol split of `aud_tick` AND a profiled
run with an audio sink attached** — a `tools/research/` harness change,
not `src/`, without which the mix's mass stays unmeasured — both of which
this track could make and has not; E is not established. The platform's presentation work is the second worker
candidate in rank (the third Class D in this paragraph's order): the draw's 6, the audio sink's 3 and the governor's 3 of R0491 §2 (12
of 135 capacity points on the busy guest [M, board]; ≈ 8.3–9.1 % of the
real workload's speed, the HAL's total share being bounded below by it [I]) touch no machine ownership,
but the Display Representation's pointers are BORROWED for one line —
64 µs — by ADR-0037's lifetime contract C3 (`0037:491–498`: "not an
inter-core work item: the queue that carries a line to a presentation
worker … must copy within the window this contract gives it"), so a Core 1
presentation pipeline needs a publication mechanism — §15's Class D by
definition — and must beat the one measured attempt to take the draw off
Core 0, ADR-0048's DMA line copy, which REGRESSED (+fb 115 against the
direct draw's 117/118, `0048:22–33`), attributed by that ADR (analysis, not measured) to a
synchronous per-line `dc cvac` drain a coherent core would not pay and
DRAM traffic that "rises rather than falls" [E]. Of the brief's seven forms, four are ruled
out by F's graph, one is shipped (conservative deferral, where a skip
exists), and the remaining two are one thing: "one auxiliary worker" is
the shape of all three worker D candidates,
and the temporal pipeline is what that worker runs (freeze → compute →
adopt for the blitter; a sample-run ahead, re-handed per flush item, for
audio).
**The maximum useful deterministic parallelism this evidence supports is
two conditional workers — one for the platform's presentation, which is
not a machine participant, and one inside the Amiga temporal model, for
the blitter's per-slot work — neither an implementation recommendation
yet: each waits on the SMP release, and
each on a measurement this track cannot make; a third, audio's, waits on a
measurement this track could make and would rank last.**

## 1. The cost model (brief §11, §14), and what it can and cannot be fed

The brief's speedup is

    useful / (useful + synchronisation + communication + waiting
              + serialisation + cache/memory + execution-boundary overhead)

evaluated worst case, and the question is whether the useful work a
candidate moves off Core 0 exceeds what keeping the boundary costs, on
the Raspberry Pi 4. The terms this repository can feed:

| term | what exists | class |
|---|---|---|
| useful work per candidate | host profile shares (R0485 §6: Denise 27.3 %, blitter 14.3 % — of which per-slot ≈ 11.6 [M for the symbols], audio 9.4 — of which the deferrable FETCH AND VOLUME are bounded only above, < 4.7 [I: the countdown "is the larger part", R0490 `:790–792`; `aud_service` has one static call site inside `aud_tick`, `am_chipset.c:5342`, `:5748`, and no profile row of its own — inlined at -O3, I — so `aud_tick`'s 8.1 contains the fetch; 1.3 is merely the non-`aud_tick` `aud_*` mass, `host_profile_after_r0484.md:21`, `:37`]; the MIX (`am_chipset_audio_output`) is outside the `aud_*` group and never ran in the profiled run at all — `run_guest_perf.c` attaches no audio sink and `am_bus.c:220–221` gates the tap on one — so its mass is unmeasured, bitplane 11.2, CPU ≤ 10.5, tick + IPL 8.8, `enter_one_cck` 7.4); 823 ms of host time per 250-frame window on the heavy phase (R0485 `:302`, R0484 `:38`); board capacity points for the platform's work (R0491 §2: 6 / 3 / 3 of 135) | [M, host] / [M, board] |
| the board's speed on the real workload | 1.15–1.26× unpaced with both sinks (R-PERF1, pre-R0483); the demo's heaviest phase 0.87× → 0.95× [M, board, the R0481 sitting — R0485 6.2 `:299–300`], ≈ 1.0× after R0484 [E, host projection through the ≈ 5.2 proxy of the pre-R0481 evaluation — the post-R0484 pair gives ≈ 6.1, the range this release carries]; ratio 100, 98, 98, 98, 101, 106 at t = 185–210 s on the 2026-09-22 sitting (`capture3_demo.txt:3`; the 106 read as the catch-up sprint R-PERF2 describes [I]) | [M, board] / [E] |
| synchronisation + communication (the join) | **unmeasured** — F-D7 [H]; R0487 5.3's [E]: an A72 cross-core hand-off of the order of tens to a hundred nanoseconds each way | [E] |
| waiting | zero by construction under Sec. 6.1 (Core 0 never waits; compute-or-adopt falls back) — the cost moves into "serialisation": the same-core path taken when the worker is late | [D] |
| serialisation | the same-core B form's cost when adopted late: the full per-slot work, plus the hand-off already paid | [D] |
| cache / memory | the four A72 cores share the L2 and the DRAM controller, and the VideoCore shares DRAM with all of them (R0491 §4.4); the board is L1-resident on the R0375 stage (`ipc_x100` 190–204, misses rounding to zero — the transfer to the demo workload [I], R0491 §4.4); a worker's inputs and outputs cross L2 — cost unmeasured, owner the SMP release's coherency protocol (Sec. 13); the one measured attempt to move the draw off Core 0 by another agent (a DMA engine, ADR-0048) regressed — its own likely cause, "analysis, not measured", a synchronous per-line `dc cvac` drain of a DRAM-backed staging buffer and DRAM traffic that "rises rather than falls" (`0048:26–30`) | [M, board] for the R0375 residency and ADR-0048's numbers; ADR-0048's cause and the crossing [E] |
| execution-boundary overhead | the flush set's implementation cost — the address test against the pending D range on every foreign RAM access (F-D2: a strided rectangle or a bounding box), the DMACONR test, the register-write test — **unmeasured**; R0486 §2 measured Denise's per-clock bookkeeping plus its replay at 1.4 % `busy_real` on the host — an upper bound on the bookkeeping alone | [M, host] for the analogue; the blitter's [E] |

Two terms are therefore estimates and one is a hypothesis; the brief's
own rule (§11: "never present an estimate as a measurement") governs
every speedup figure below — each is a BOUND under stated assumptions,
tagged [I] or [E], never [M].

## 2. The candidates, one by one

### 2.1 The blitter's per-slot work

**The figures, all from R0490, R0487 and R0485 [M, host] unless tagged.**
Heavy phase: 99.08 blits a frame (`:319`), 1,015 DMACONR reads a frame
≈ 10.2 a blit (`:509`), 843–891 of 896–939 busy reads finding BZERO already
0 (F-D3); blits of ≈ 192 D words over ≈ 28.7 busy steps (`:610`), set up
with BLTCON0, BLTAPTH/L, BLTDPTH/L and BLTSIZE only (`:319`) — A and D,
no B or C pointer written, USEB/USEC clear by inference [I, corroborated
by the ≈ 2 clocks a word the 382-clock derivation below gives — `:610`
with R0487 `:242`] — all with BLTDMOD ≠ 0 and width and height above
1 (F-D2); the blitter's per-slot symbols 11.3–11.6 of its 14.3 host points
(`:713–716`); 13.32 clocks a step on this phase (R0487 `:242`); 823 ms of
host time per 250-frame window after R0484 (R0485 `:302`; the window
`R0484…/gate0_profile.md:38`). Derived: a blit ≈ 28.7 × 13.32 ≈ **382
clocks ≈ 108 µs** of Amiga time [D] (consistent with 192 words × 2 slots =
384); the rest of this paragraph [I]: per-slot work ≈ 0.116 × 823 ms / (99.08 × 250) ≈ **3.9 µs of host
time per blit** [D], ≈ 20–24 µs on the board through the proxy [E: ≈ 5.2 from
the pre-R0481 evaluation `:20–27`, ≈ 6.1 from the post-R0484 pair — 823 ms
host per 250 frames against ≈ 5,050 ms board at ratio ≈ 0.99,
`capture3_demo.txt:3` — the upper end the §11 worst case takes]; the first
DMACONR read: on average ≈ 1/10 of the way in ≈ 11 µs [I from 10.2 reads
a blit spread over it]; **worst case, the case §11 governs by, one granted CPU bus cycle after
BLTSIZE** — R-PERF3's loop is `btst #6` on DMACONR followed by
BLTCON0/BLTDPT/BLTSIZE (`PLATFORM_INPUT_MILESTONE_STATE.md:208`), KS boot
polls ≈ 23 times a blit (R0490 `:513–515`), and a granted CPU cycle
recurs every ≈ 6.11 clocks on the heavy phase with DMACONR 8.8 % of them
(R0487 `:242`) — so one grant interval at the MEAN cadence is ≈ 6 clocks ≈ 1.7 µs
(a mean-derived bound [D]: the record holds no minimum inter-grant
distance, and the 68000's own bus cycle is 2 CCK, so the true worst case
is shorter and unrecorded); the frame-average DMACONR spacing is ≈ 69
clocks [D from `:242`, 6.11 / 0.088], and inside a busy blit the density
is higher — 896–939 busy reads a frame over ≈ 99 × 382 ≈ 37,850 busy
clocks, ≈ 41 clocks a poll [D from F-D3 and `:610`]; a read AT BLTSIZE's clock materialises nothing (the
run has no slot yet) and sees BZERO = 1 correctly; the worker's throughput requirement ≈ 99 × 20–24 µs =
2.0–2.4 ms per 20 ms frame ≈ 10–12 % of one core [E, through the proxy].

**Same-core, run-granular (Class B in kind; gain unproven).** R0490 §3.5
establishes the eight-item flush set and the end instant from the slot
stream alone (F-D4) — and does NOT establish that a run-granular form is
exact under every blit shape (`:1007–1009`: the instrument for that is
R0484's per-step hash, "to be run when a design exists"). What it does NOT establish is a
same-core gain, and R0486 §2 says why none should be assumed: deferral
alone cost 1.4 % `busy_real` on the host for Denise; the gain came from
the quiet-run skip and the fill, which need identical periods — the
blitter has none (every word is a minterm on real data). *(A separate
remark on cost isolation, not evidence for this: the blitter's own
BLTCON1 FILL mode is inline in `blt_area_word` and not isolable in the
profile, R0490 §5 `:1009–1011`.)* A same-core blitter
history would be built and paid for with nothing to skip. **Class B,
recorded; not a design candidate on the same core.**

**Cross-core (Class D).** The shape is R0491 §4.3's compute-or-adopt: at
BLTSIZE Core 0 freezes the run's inputs (the live registers, unchanged
during the run by item 5; the A words at their slots (B and C unused on this phase [I]); the run's own
earlier writes (item 7); the slot COUNT per word, known from the
registers at BLTSIZE (`:556–557`) — the obtained-slot SEQUENCE is Core
0's arbitration's, produced clock by clock, and the D words do not depend
on it when no input moves (F-D4) — R0490 `:704–708`), a worker computes the D words and
BZERO, Core 0 adopts them at each flush clock if present and computes
the remainder itself if not. Worst-case terms:

- **useful work** ≈ 20–24 µs (board [E, through the proxy]) per blit of per-slot work ≈ 11.6 host
  points on the heavy phase, LESS the D-word landing, which Core 0 does at
  the flush (R0491 §4.3, "Core 0 landing them in chip RAM") — 192 stores a
  blit, part of `blt_area_word`'s 7.1 points, not isolated [E for the
  split]; the worker's result is complete before any flush needs the
  whole of it: the first observer, the DMACONR read — worst case ≈ 1.7 µs after
  BLTSIZE, ≈ 11 µs on average — needs only BZERO, cleared by the first
  non-zero D word (R0490 D3 step 7, F-D3), which the worker produces at ≈ 0.1
  µs a word after the hand-off (20 µs / 192 words) [I] — the first
  non-zero word typically early (843–891 of 896–939 busy reads already
  find BZERO 0, F-D3; 48–96 a frame still find it 1, R0490 `:510–513`); compute-or-adopt works
  prefix-wise at each flush (Core 0 computes the words up to the reader's
  clock if the worker has not delivered them; the frozen inputs make the
  prefixes identical), so a late first word costs Core 0 one word, not
  the blit; the end instant at
  ≈ 108 µs needs the whole run, which the worker finishes at ≈ 20 µs plus
  the hand-off [I: an expected-case figure, see the worst case below];
- **communication** ≈ two transfers per blit at R0487 5.3's [E] tens to a
  hundred nanoseconds each way — ≈ 99 round trips a frame at 40–200 ns
  ≈ 4–20 µs of a 20 ms frame ≈ 0.02–0.1 %; carried as ≈ 0.04–0.2 % [E]
  with each of the ≈ 200 transfers priced as a full round trip;
- **waiting**: none (Sec. 6.1); **serialisation**: the same-core path on a
  late worker, plus the hand-off already paid — the WORST case, which the
  brief's §11 makes the governing one: if the worker is late at every
  flush, the D form is the B form plus 0.04–0.2 % (R0491 §4.3: "never
  cheaper than B in the worst case and pays a hand-off in every case").
  The expected-case bound below holds only as far as H bounds the late
  fraction;
- **execution-boundary overhead**: the flush set's tests — the address
  test on every foreign chip-RAM access against a strided rectangle or a
  bounding box (F-D2), the DMACONR test, the register-write test — cost
  unmeasured [E]; the Denise analogue was 1.4 % (R0486 `:54–55`);
- **cache/memory**: the run's inputs (≤ 192 A words + the registers) and
  outputs (192 D words) cross L2 once each per blit [D from the counts;
  cost E]; the A72 cores are coherent within the cluster, so no `dc cvac`
  of ADR-0048's kind is owed for a core-to-core hand-off [I — the
  execution document's Sec. 13 owns the protocol];
- **Sec. 10 of the execution document** (R0491 §4.3's open point): the D
  words are derived output crossing into the authoritative domain at the
  flush clock — a deterministic, clock-stamped machine boundary, but not
  Sec. 10's proposed scanline. G's reading: Sec. 10's rule is satisfied in
  KIND (a deterministic event boundary) and its scanline grain governs
  EXTERNAL events, which the D words are not; that reading is the
  execution document's ADR's to confirm (I).

Speedup bound on the heavy phase [I, expected case]: Core 0's time falls
by up to ≈ 11 host points minus the tests (≈ 1–2 points by the Denise
analogue: 1.4 % `busy_real`, 2.3 % `busy`, R0486 `:54–55`) minus the
hand-offs (0.04–0.2 % of the 20 ms frame's wall time, taken at 0.2 as a
point of Core 0's time) — **≈ 9–10 host points before the
landing (8.8–9.8 by the arithmetic), ≈ 9–10 % of the phase as an upper
bound**; the landing (192
stores a blit inside `blt_area_word`'s 7.1) is a further subtraction the
profile does not isolate [E], where the board reads 0.98–1.01× with a 1.06 at t = 210 s
(`capture3_demo.txt:3`: 100, 98, 98, 98, 101, 106 — the 106 read as the
catch-up sprint R-PERF2 describes for the pre-R0481 sitting [I]; R0485
6.2 [E]). Worst case, named against the same baseline (today's non-deferred Core
0): the flush set's tests are paid on every foreign access whether or not
the worker delivers, so a worker late at every flush leaves Core 0 with
the whole per-slot work PLUS the tests (≈ 1–2 points [E]) PLUS the
hand-offs (≈ 0.04–0.2 %) — a loss of ≈ 1–2 host points; against the
same-core B form as baseline, the hand-offs alone. The expected case is
the margin benchmark 1 lacks on this demo; the worst case is what the
design must be shown not to be.

**Two counterexamples, for H (brief §13):**

1. **The beam race.** F-D2: a bitplane fetch reads a D word 8 clocks ≈ 2.26
   µs after the blitter wrote it (KS boot, line mode). Under item 1 the run
   is materialised to the reader's clock; for a worker that means the D
   word must be joined within 2.26 µs of ITS write clock — and for the
   first words of a blit, within 2.26 µs plus a few slots of the hand-off.
   The hand-off estimate fits; the worker's wake-up from `wfe` does not
   have an estimate (F-D7: "no measured figure for a core-to-core hand-off
   on this platform exists"). If the worker is asleep, Core 0 computes
   (compute-or-adopt) and the D form degrades to the same-core B form for
   that blit — correct, and a loss of the hand-off. The bound H owes is
   the fraction of blits whose first observer falls inside the wake-up.
2. **A foreign write INTO a pending source or D range (item 2) —
   unmeasured.** On the heavy phase — the phase the cost model is built on —
   R0490's RAW table (`:241–252`) carries NO cpu → blt row at all (rows
   under 0.05 events a frame are omitted, `:237–238`), and the WAR
   direction that bears on a write into an already-fetched source range —
   blt → X, which R0490 itself calls item 2's source half — is "none on
   heavy" (`:503–508`, `:585`), so no such write is measured there. The 4-plane row (`:504`: cpu → blt RAW 3,255 a frame,
   minimum distance 2,897 clocks) bounds nothing here: the 4-plane blits
   are a different shape (all contiguous, 11,467 blits, `:929`, in the 2,000-frame window
   7000–9000, `:196`)
   and their extent is not in the record, so whether 2,897 clocks lands
   before or inside a pending 4-plane run cannot be said. What would force a
   re-hand-off — a write into a range the frozen run has not yet fetched,
   or into its D range — is unrecorded on the halves that matter: the D-range half
   is what R0490 §5 lists (`:1013–1015`: "the rate of a foreign write INTO
   a pending blit's D range … not recorded by the instrument"); the
   not-yet-fetched half is not separable from the cpu → blt RAW rows
   (absent on heavy), which pair a writer with a later reader and never
   say whether the write fell inside a pending run; the already-fetched
   half (WAR blt → X, R0490 `:585`'s "source half") is recorded and is
   none on heavy. H owes the measurement — an
   instrument that stamps every chip-RAM write against the pending run's
   ranges while a blit is busy — before any re-hand-off rate can be put
   against the ≈ 0.04–0.2 µs [E] each would cost (one round trip at
   R0487 5.3's estimate). Until then the density
   case is open, not bounded.

**Class: D** — a new boundary (the SMP release), a new representation
(the frozen run and its adopt), and two bounds H must supply. Not E: the
cost model finds a credible ≈ 9–10 % of the heavy phase in the expected
case, the worst case is a bounded loss of ≈ 1–2 points, and neither counterexample
is fatal on its face — one is a wake-up bound, the other an unmade
measurement. Not an implementation recommendation (brief §14): the path
to a measurable improvement runs through a release this track excludes
and a join this repository has never measured.

### 2.2 Paula audio's per-slot work

**Same-core (Class B).** R0490 §3.6: the seven-item flush set,
deferrable to the 64-clock sample. Useful work: the record bounds the
deferrable per-slot mass only ABOVE — audio is 9.4 host points [M, host]
"of which the countdown that stays per clock is the larger part [M for the
shares, I for the split]" (R0490 `:790–792`), so the FETCH AND VOLUME are
**< 4.7 points**; the 1.3 that is the `aud_*` mass outside `aud_tick`
(`host_profile_after_r0484.md:21`, `:37`) is NOT the deferrable mass,
because the per-slot fetch runs inside `aud_tick` (`aud_service`, one
static call site, `am_chipset.c:5342`, `:5748`, no profile row of its own
— inlined at -O3 [I]); and the MIX (`am_chipset_audio_output`, R0490
`:757–758`'s third deferrable part) is outside the `aud_*` group and
**never executed in the profiled run** — `run_guest_perf.c` attaches no
audio sink and `am_bus.c:220–221` gates the tap on one — so the total
deferrable mass is bounded above only in part and is otherwise
unmeasured. The same-core gain is unproven for the same reason as
the blitter's (R0486 §2: deferral alone costs; there is no skip beyond
the quiescence gate ADR-0041 already ships). **Class B; the split is a host symbol measurement, plus a profiled run
with a sink attached for the mix, that this track could make and has
not.**

**Cross-core (Class D, lowest priority; E not established).** Per
sample-run the fetch-and-volume work is at most ≈ 0.14 µs of host time
(< 4.7 % of 3.29 ms a frame over 1,106.6 samples — 312 lines × 227 clocks
/ 64, R0491 B2) ≈ 0.7–0.85 µs on the board [E, through the proxy], plus the
mix's unmeasured share; the record gives no lower bound. That upper bound
is 3.5–21× R0487 5.3's [E] round trip on the board; because only an upper
bound exists, the true per-sample work may sit at or well below it, so a
per-sample hand-off is not shown to pay; the ≈ 41 ms of OUTPUT slack behind B2 (R0491 §3.3) is
the platform's, not the model's (the mix must exist at the sample clock),
so a worker would be a pipeline one sample-run ahead, re-handed at each
of the seven flush items — the first four measured at ≈ 8.6–16 a frame
across the demo's three phases, item 5 zero in every window, item 6
(reset) uncounted, item 7 ≈ 1.4 a frame on heavy (R0490 `:768–777`) —
rather than per sample — at which rate the hand-offs are negligible and
the useful work is whatever the split turns out to be — fetch and
volume < 4.7 points, the mix unmeasured.
Revision 2 called this E on a mass of 1.3; that mass was the wrong
symbol group. **Class D on the record — conditional first on the split and on a
profiled run with a sink (a `tools/research/` change) for the mix, then
on everything the blitter's form is conditional on — and ranked
last: the part of it that is bounded is under half the blitter's, and the
rest is unmeasured rather than large — no line in the record puts the
mix above the countdown.**

### 2.3 Denise beyond the line

**Same-core, per line: shipped (Class B, measured).** R0446/ADR-0054 D1:
the pending run and landing log, the frontier moving 314 times a frame on
the demo, 418 on the Kickstart screen (R0486 §4). Nothing further to gain
on the same core inside the line; the line's own fragmentation on real
software is small (T3: at least 310 of 312 lines one whole run on the two-plane heavy
phase, 305 on four-plane — R0486 `:212`).

**Beyond the line (Class D).** A band- or field-granular Display
Representation would let the run span lines — an Aminds-architectural
change to ADR-0037 D5, not a HAL matter (R0491 §3.2). What it would buy:
the per-line flush and publication (the line boundary's own cost —
R0486 `:54–56`'s 1.4 % is the per-clock bookkeeping plus the replay, not the flush;
`den_flush` itself is 0.19 s / 1.3 % of host time after R0484,
`host_profile_after_r0484.md:55` — but that is the whole flush driver,
and its per-invocation share, the part a longer run would remove, is not
separated from its per-deferred-clock loop, which a longer run would not) minus a larger
state and a coarser publication that ADR-0037 D5's own rationale already weighed
against a frame (≈ 850 KB of state; a fixed frame-rate coupling — `0037:500–508`). The
useful work does not grow with the run's length — Denise's per-clock
pipeline is the same per pixel however the run is bounded — so the gain
is the flush's per-invocation share alone — at most 1.3 host points, its
split unmeasured — and the D form's cross-core
half inherits every objection of 2.1 with a smaller mass per unit of
slack. **Class D on the representation; not recommended** — the
measurement that would justify it (the per-line flush's cost) is cheap to
make on the host and should precede any design; recorded for I as a
machine-model option, not a parallelism one.

### 2.4 The platform's presentation work (Class D)

R0491 §3.8: the display sink's stores (1,280 a window line), the audio
sink's tap and the governor's flip and clean run synchronously inside the
colour clock or after the step, on the same core, and nothing in the
machine reads what they produce. Useful work: **6 + 3 + 3 = 12 of 135
capacity points on the busy guest [M, board, R0467's ladder]**, ≈ 8.3–9.1 % of
the real workload's speed and ≈ 33–41 % of its headroom above real time
(R0491 §0: a lower bound on the HAL's TOTAL share, these three parts
being the part the ladder isolates) [I] — of which what can MOVE is less
than 12: the audio sink's tap is the machine's synchronous call (B2) and
stays, its producer (the segment refill) can move; the governor's
deadline arithmetic and throttle wait hold Amiga time and stay on Core 0,
its flip round-trip and clean can move; the draw's 6 can move whole [D;
the split unquantified].

**Slack** — corrected against ADR-0037's lifetime contract C3
(`0037:491–498`, mirrored at `am_chipset.h:2852–2859`): the Display
Representation's pointers are BORROWED and valid only until the machine's
next line boundary, **64 µs**; a consumer holding them across it reads a
buffer being rewritten; "the Display Representation is the machine's
STATE, not an inter-core work item: the queue that carries a line to a
presentation worker, its depth and its copy discipline belong to the
Platform Output ADR, which must copy within the window this contract
gives it." So the draw's slack is one line, not one field — the field
(≈ 20 ms) bounds the FLIP, the output queue (≈ 41.6 ms, C-AD1) bounds the
sound — and the candidate needs a **publication mechanism**: a line queue
into which Core 0 copies the Representation (≈ 3.6 KB a line: `units` ×
(2 + 1 + 1) bytes, `am_chipset.h:2861–2866`, 908 periods on a PAL line)
within 64 µs, or a Representation whose lifetime contract is changed.
That is §15's Class D by definition ("requires a new architectural
boundary, representation, or publication mechanism"), and it is where F
placed this edge (R0492 §2.4, its fourth row).

**Cost terms.** Communication: the copy into the queue — 3.6 KB a line at
Core 0 on the 256 window lines the draw stores today (the other 56
published lines return early, R0491 B1; queueing them would be new cost)
— a per-line cost Core 0 keeps, smaller than the 1,280 framebuffer stores
it sheds [D]; Core 1 reads the queue from L2 and does the 1,280
stores and the clean. Synchronisation: the queue's depth and the flip's
field boundary — the governor's already. Cache/memory: **the one measured
precedent is a regression** — ADR-0048's R0440 DMA line copy (`0048:22–33`)
moved the framebuffer write off Core 0 to a DMA engine and read +fb 115
against the direct draw's 117/118: "the DMA line-copy did not remove the
display cost; it added to it", attributed (analysis, not measured) to a
synchronous per-line `dc cvac` drain of a DRAM-backed staging buffer and
DRAM traffic that "rises rather than falls". A Core 1 reader differs in the one respect that
matters — the A72 cores are coherent within the cluster, so no drain is
owed for a core-to-core queue [I] — but the DRAM traffic term stands (the
framebuffer is written once either way; the queue adds 3.6 KB a line of
L2 traffic), and the regression is the strongest counterexample this
candidate must beat on the board, not the field deadline. Determinism:
untouched by construction — the worker reads a copy, never the machine's
state, and the picture and the sound are the same bytes drawn later;
Sec. 6.1's degrade-output rule is met trivially.

**Speedup bound** [I]: up to the movable part of 12 points of 135 on the
busy guest (≈ 10 of ≈ 125 on the real workload) minus Core 0's queue copy
minus the queue's L2 traffic — an expected case of a few points to ≈ 9;
worst case, ADR-0048's shape: a net loss of 2–3 points. **Class D**, with
a credible path (a coherent core instead of a DMA engine, a copy discipline
inside 64 µs) and a measured precedent against it; conditional on the SMP
Bring-Up release and on the Platform Output ADR that C3 already names as
the owner of the queue. **Counterexamples for H:** ADR-0048's regression,
re-derived for a core reader; and the flip's clean under ADR-0052 A1.1 and
the interlace pair (ADR-0058 A2) — a presentation worker that misses a
field presents the previous one (Sec. 6.1), a two-field event under LACE;
H owes both bounds.

### 2.5 The rest (Class A, restated)

The CPU (R0487 §8), Agnus's grid and arbitration, the blitter's slot
stream, the Copper, the sprites, the interrupts, the register paths, the
bitplane claim: immediate causal on the historical constraints; no
candidate. The disk, the serial port and the CIAs: Class B in kind,
declined on mass by R0490 (§3.7–3.9). Input: the keyboard's per-field
visibility is a Platform Input matter (R0491 §3.5), not a parallelism one.

## 3. The seven forms of the brief's §16, examined

| form | what the graph says | verdict |
|---|---|---|
| 1. conservative temporal deferral | the same-core B forms: Denise's shipped and measured (R0446 — the gain from the skip and the fill, not the deferral, R0486 §2); the blitter's has nothing to skip (2.1); audio's bounded only above, and part of it unmeasured (2.2) | **the form the evidence supports where a skip exists** — already the project's method (R0485 E4: of the thirteen mechanisms three defer, six skip, two reorder, two are events) |
| 2. one auxiliary worker | for the platform: the presentation worker (2.4, D — a line queue under C3, ADR-0048's regression to beat); for a machine participant: the blitter's compute-or-adopt form (2.1, D — ≈ 9–10 % of the heavy phase in the expected case, H's two bounds) and, last, audio's flush-item pipeline (2.2, D) | **the shape of all three worker D candidates** — the only form with a credible path to a measurable gain on the board, and none yet a recommendation |
| 3. temporal pipeline | the blitter's D form IS this shape (freeze → compute → adopt, one run ahead); audio's is the same shape at flush-item granularity (2.2, D, ranked last) — only its per-sample form is not shown to pay | the blitter's and audio's, under form 2 |
| 4. CPU / chipset domain separation | R0487 §5: distance zero one way and one clock the other, exercised at one grant per 6.11 clocks on the heavy phase (`:242`), with ≥ 26.8 % of the phase's clocks stolen by Agnus claimants while a CPU access is pending (`:456`); fails on distance and density | **ruled out — historical** |
| 5. limited multi-domain execution | every chipset participant's edges to the centre are per clock or per slot (R0492 §2.1); no domain has a boundary coarser than a run between observations, and only three participants have that | ruled out beyond form 2 |
| 6. CPU-internal decomposition | R0487 §6: the atomic instruction handler collapsed the CPU's internal time; nothing left to decompose without re-creating it | **ruled out — Aminds-architectural by design, historical in what it renders** |
| 7. broader deterministic multicore | "do not optimise for using all four cores" (§16); the graph offers no more than one worker's worth of independent work in total — the platform's presentation outside the machine, the blitter's ≈ 10 % of one core and audio's smaller share inside — the three candidates' independent work totals well under one core (presentation ≈ 10 of ≈ 125 points; the blitter ≈ 10–12 % of one core; audio's smaller and part unmeasured) — the two supported workers are separated by domain, not by volume, and nothing here justifies a general four-core framework | ruled out on the evidence |

## 4. What this establishes, and what it does not

Establishes [D from A–F's [M]/[D], with the bounds [I]/[E] as tagged]:
the class of every candidate — Denise B (shipped) and D beyond the line
(a representation question, not recommended); the blitter's per-slot work
B in kind on the same core with no proven gain (R0486 §2) and **D across
cores** (≈ 9–10 % of the heavy phase as an expected-case upper bound before
the landing; a loss of ≈ 1–2 points plus the hand-offs in the worst,
against today's Core 0; two bounds for H); audio B on the same core and
D across cores, ranked last, conditional first on a host split of its
mass and a profiled run with a sink (fetch and volume < 4.7 points; the
mix unmeasured); the presentation work
**D** (a line queue under ADR-0037 C3; ADR-0048's regression to beat;
conditional on the SMP release and the Platform Output ADR); everything
else A or declined. The seven forms: one shipped (conservative deferral), two that are one
thing (one auxiliary worker — for presentation, for the blitter, last for
audio — running a temporal pipeline), four ruled out (CPU/chipset
separation, limited multi-domain, CPU-internal decomposition, broader
multicore). The answer to
§14's question — *does the temporal model provide enough independent
useful work for parallel execution to beat the cost of the boundary on
the Raspberry Pi 4?* — is **conditionally yes, twice on this evidence — for the platform's
presentation work (D: the SMP release, a line queue under C3, ADR-0048's
regression beaten) and for one machine participant, the blitter (D: the
SMP release, a measured join, H's two bounds) — a third time behind a
measurement this track has not made (audio, D, ranked last), and no for
everything else; no candidate is an implementation recommendation on
this evidence.**

Does not establish: any measured join latency (H, conditional on the SMP
release); the flush set's implementation cost for the blitter (a host
measurement H or a design release can make); the per-invocation share of
Denise's `den_flush` (1.3 points in all; same); the presentation worker's frame-drop bound (H); the
performance of any form on the board.

Hands to **H** (the adversarial pass on the two D candidates the research
supports — of four D classifications, three of them worker candidates —
the blitter's against the eight flush items, the beam race's wake-up bound,
the unmeasured rate of a write into a pending range (an instrument to
build), self-overlap, a mid-blit register write, the gate closing; the
presentation worker against ADR-0048's regression re-derived for a core
reader, C3's 64 µs copy window, the flip's clean and the interlace pair —
and, behind its own measurement, audio's flush-item pipeline (the split
and a profiled run with a sink first, then the same bounds) — with the
determinism argument of brief §12 for each of the three), and **I** (the
decision: the research's answer is two conditional workers, neither a
recommendation yet; both need the SMP Bring-Up release, Francesco's to
open for V0.2; the presentation worker needs the Platform Output ADR C3
names; the blitter's needs H's bounds and a measured join).
