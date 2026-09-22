# R0485 — Gate 2 blind review of the inventory (attempts 1–5 FAIL; attempt 6 PASS WITH CONDITIONS)

Independent reviewer (Opus, read-only, instructed to audit every citation and
to try to break E1–E5), 2026-09-22, on revision 1 of
`temporal_model_inventory.md`. Every finding was re-verified by the session
against the source before being applied; the verification is noted per item.

## Attempt 1 — verdict FAIL

### Blocking (Manifest §6.4 class), all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §6's cost table cited R0484's profile record, which carries only "Denise 28.4 %"; the other rows (8.8 %, 1.8 %, ~4 %, ~11 %, ~14 %, "≈ 3–4 %") were unsourced in the record; the CPU figure had no source at all | `gate0_profile.md` §4 | the session's own aggregation of the same gprof run is now recorded as `host_profile_after_r0484.md` (per-group and per-symbol tables) and §6 cites it; the 68000 figure is restated as an UPPER bound (≤ 10.5 %, the group includes memory accessors DMA also uses); E5 restated |
| B-2 | "an ODD slot by `AM_SLOT_CPU_ELIGIBLE`" — the rule is EVEN | `am_chipset.h:2936` `((hpos & 1) == 0)` | corrected |
| B-3 | CIA E period given as 10 CCK in four places; it is 5 (E = CPU/10 = CCK/5) | `am_timing.h:84`, ADR-0024 D6 | corrected everywhere; the "coarsest interrupt granularity" figure halved |
| B-4 | `:4794` cited for copper MOVEs; it is `spr_deliver`. The copper writes through `am_chipset_custom_write_offset` from `cop_execute` | `:4462`, `:4474`, `:2997` | corrected, with the offset→write path spelled out |
| B-5 | `:5188` cited for sprite delivery; it is `aud_deliver` | `:5182–5188` | corrected; audio DMA's delivery through the write path ADDED to stage d and Fact 3.1 |
| B-6 | serial bit period "SERPER × 2 CCK"; the code is `(SERPER RATE) + 1` CCK | `ser_bit_interval`, `:6178–6181` | corrected, class [C] |
| B-7 | ADR-0059 A3 listed under "ratified, shipped"; it is PROPOSED. "the governor re-primes" unconditional; it is gated on a field-length stop | `0059:1429`, `main.c:2003–2005` | status column added to §5; A3 marked PROPOSED; re-prime gate stated |

### Conditions, all confirmed and applied

C-1 `bpl_tick` does not write `dma_slot_taken` (writers: `:4988`, `:5373`,
`:6133`) — corrected. C-2 `dma_slot_taken`'s only reader is `blt_tick`
(`:7428`), not the grant loop — corrected. C-3 `am_bus_elapse` is a third
entry path (STOPped CPU, HAL stages) — Fact 1.4 added, E1 and 1.5 restated.
C-4 HAL stages read `vpos`/`cck` per CCK (`main.c:2616`, `:2432`) — Fact 4.1
and E3 scoped to the Kickstart guest loop. C-5 bus cycle debt, atomic handler,
`derive_ipl`'s `changed` gate and the governor added to §5. C-6 count
corrected (thirteen in-machine mechanisms + two decouplings). C-7 the §6
buckets no longer overlap; "frame ~16 %" removed. C-8 the ~1.0× projection is
tagged [E, host] apart from the board figures. C-9 the margin is 13 %
(1 − 1/1.15), −12.5 % on the host figures. C-10 §7 now answers Q1–5 for every
entry, with DMA (7.4) and inter-component register paths (7.16) added.
C-11 Q4 restated as WHEN. C-12 the in-tick order is cited to ADR-0036 D6,
ADR-0038 D6, ADR-0054 D1, ADR-0029 D7, ADR-0023 D3; F-6 scoped to the bus
grant. C-13 the widening of [D] is replaced by a declared class [C] (read from
code; not evidence of intent, per the brief §1).

### Minors, all applied

M-1 line ranges re-anchored. M-2 ESYNC settles inside the call. M-3 only the
steal branch counts. M-4 the landing log is bounded at 64 and its overflow is
a flush; five flush sites listed. M-5 the append branch reads `hpos`/`vpos`.
M-6 `ks_write_through` `main.c:1904`, `ks_field:2189`. M-7 "blitter busy"
dropped from the phase description. M-8 R-PERF1's own label restored. M-9
ADR-0015 D5 cited for the boundary charge. M-10 ADR-0061 Amendment A1 (R0467)
cited for the scheduled boundary. M-11 a kind column added to §5.

## What attempt 1 taught, recorded for the track

Three of the seven blocking findings were **numbers carried from memory
instead of read** (the E period, the slot parity, the serial interval) and two
were **citations shifted by one engine** in a file where the engines' deliver
functions sit a few hundred lines apart. The research track's artifacts will
be read against the source line by line before review, not after — the
reviewer's time is better spent on the reasoning than on the arithmetic.

## Attempt 2 — verdict FAIL (on revision 2; a fresh reviewer, same brief)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | The bus-cycle-debt row cited ADR-0013 D3(c) / ADR-0015 D5, which decide the *boundary remainder*; the decision that places a cycle's own two clocks after the transfer is **ADR-0015 D4** (*"at the grant CCK and then elapses two CCK"*), the DEFERRED-ELAPSE form `am_bus.h:414–425` names | `0015:241`, `am_bus.h:420` | D4 cited; D3(c)/D5 kept for the boundary |
| B-2 | `main.c:2432` cited as a per-CCK external read; it is a one-shot post-reset check. The per-CCK reads are `:2616` and `:2627` | `main.c:2430–2432`, `:2616`, `:2627` | corrected; the guest loop's own per-step timing reads (`guest.c:827`, `:846–849`) added as a row |

### Conditions, all confirmed and applied

C-1 E4 counted "two defer + eleven" against a table with three `defer` rows
— restated: three defer (two of *time*, one of *work*), six skip, two reorder,
two event. C-2 the release document still carried revision 1's E1/E3/E4 and a
third count — revised; A3 gained `decouple`; the profile record is now an
evidence source. C-3 `am_bus_settle` (ADR-0015 D6's failure contract,
`am_machine.c:350/430/565/587`) is a fourth entry path — added; the three
`enter_one_cck` call sites and the single `am_timing_tick` caller stated.
C-4 the guest loop reads `timing.cck` per step, which is per CCK under STOP —
Fact 4.1 and E3 re-scoped to *participants' state*. C-5 "coarsest interrupt
granularity" withdrawn: DSKSYN's cadence is 112 CCK. C-6 the sprite engine
reads `bpl_claimed` (`:4951`) written by stage h (`:4282`) — the h→j
same-clock edge added to stages h and j and to 7.5/7.7. C-7 the `changed`
gate on `derive_ipl` is code-level, acknowledged by ADR-0029 D7 (`0029:162`),
not decided by ADR-0023 D3 — re-attributed, status "shipped".

### Minors, all applied

M-1 Fact 3.2 → [C]; Fact 3.1's routing cited to ADR-0028 and ADR-0029. M-2 the
68000-side group's symbol list completed; the shared write entry noted.
M-3 the Denise 28.4 % ↔ 27.3 % + 1.1 % reconciliation and the reproducibility
note added to the profile record. M-4 13.0 % and 716 ms stated once. M-5 the
poll cost stated as a floor (ARBITRATED, `am_memory.c:135`). M-6 `derive_ipl`'s
out-of-tick caller on the DSKSYN path (`:3296–3303`) added to stage m and 7.14.

### Verified clean by attempt 2

All 47 other code citations, every ADR section cited, the five flush sites,
`dma_slot_taken`'s three writers and one reader, the profile's internal
arithmetic, the board/host class separation, and §7's coverage of the brief's
sixteen components (seventeen entries: Paula split three ways, memory and bus
merged) with Q1–5 each.

## Attempt 3 — verdict FAIL (on revision 3; a fresh reviewer; 124 citations checked)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §4 said a CPU memory read sees chip RAM "up to the previous clock". The transfer happens at the grant CCK **after** that clock's `am_chipset_tick` (blitter and disk writes included) and before the two owed clocks are entered — ADR-0015 D4, and the artifact's own Fact 1.7 | `am_bus.c:480–505`, `:600–667`, `0015:235–241` | row rewritten; 7.1 item 4 given the symmetric statement |
| B-2 | Fact 1.4's fourth path said `am_bus_settle` is called "only when a CPU step fails"; `am_bus_instruction_boundary` calls it at `:968` on the success path of every instruction | `am_bus.c:966–971` | Fact 1.4 rewritten from the call graph: three `enter_one_cck` sites, four reaching paths, `am_bus_settle` inside path 2 and path 4 |

### Conditions, all confirmed and applied

C-1 the `waits++` branch is `:589–591`, not inside `:561–565` — both cited.
C-2 "one `am_timing_tick` caller" scoped to `src/` (48 test sites tick
composed machines directly). C-3 "at most a tenth" → "at most 10.5 %"
(1.51/14.32) in three places. C-4 the master counter's **rewind at reset**
(R0475, `am_machine.c:159`/`:182`, `main.c:2138–2139`, `guest.c:857–860`)
recorded in Fact 1.1 as a qualification every frontier design must answer.

### Minors, all applied

M-1 four live channels are §3b of R0484's record, not §2. M-2
`am_bus_elapse`'s boundary-remainder caller (`:998`) listed under path 2.
M-3 ADR-0034/0035/0056 added to the release document's evidence sources.
M-4 the brief lists sixteen components; corrected above. M-5 stage k's range
starts at `:10293`.

### Verified clean by attempt 3

Every attempt-2 repair except C-3's (B-2 above); all stage orders; the five
flush sites; the `dma_slot_taken` writers/reader; the h→j edge; the profile
arithmetic; the class separation; the §5 tally (3/6/2/2 + 2).

## Attempt 4 — verdict FAIL (on revision 4; a fresh reviewer; 153 citations checked)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | Fact 4.1 / E3 claimed no external per-clock observer of a participant's state in the Kickstart loop. **The loop samples CIA-A's PA1 pin (the power LED) after every step**, deliberately, because the ROM's 15-CCK pulse would escape a sparser sampler | `guest.c:914–918`, reason at `:798–802` | Fact 4.1 and E3 restated exactly: two per-step external observations in the shipped loop — timing and the LED pin; instruments outside the image excluded by name |
| B-2 | the profile record attributed "four audio channels live" to R0484's §2; it is §3b (attempt 3's M-1, applied to the inventory but not to the record) | `gate0_profile.md:31–36`, `:62` | corrected in the record |

### Conditions, all confirmed and applied

C-1 the test-site count was wrong (48); actual 22 `am_timing_tick` + 59
`am_bus_settle` under `tests/machine/`. C-2 E3 was unscoped where E1 was
scoped; `run_guest_hash.c` observes participant state per step — E3 now names
the shipped image and excludes instruments. C-3 the 823 ms base is cited at
its point of use (`R0484_Denise_Serializer_Step.md`, 3,292.6/4).

### Minors, all applied

M-1 `am_chipset_note_cpu_denied` is at `:588`, cited. M-2 the macro's
parameter is `cck` and the bus applies it to `hpos` — stated, with
`0015:232`'s reason. M-3 E2's write-path sentence narrowed to what Fact 3.1
says: only the CPU and the copper write arbitrary registers. M-4 the blitter
note now reconciles against the addendum's ~8 % (grouping: `blt_step` and
`blt_minterm` added), not against the pre-fold ~14 %.

### Verified clean by attempt 4

All eight attempt-3 repairs, at the source.

## Attempt 5 — verdict FAIL (on revision 5; a fresh reviewer; ≈140 citations checked)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "exactly two things" observed per step from outside was still false: the loop reads **the CPU's PC** every iteration (`guest.c:826`), consumed on the failure path | `guest.c:825–829` | the enumeration replaced by the class: per step the loop reads timing, the PC and the LED pin, all plain reads; a periodic status set added as its own row (C-3) |

### Conditions, all confirmed and applied

C-1 the 3,292.6 figure lives in R0484's `gate0_profile.md` §3, not in the
release document (which rounds to 3,293) — cited there. C-2 the evaluation
carries no per-symbol `blt_area_word` figure; the "~6 % there" was a
back-derivation — removed. C-3 the status line's periodic reads of participant
state (`guest.c:946–1010`) added to §4 as a fourth external channel.

### Minors, all applied

M-1 the brief says "same-**cycle**"; quoted exactly, with the unit noted.
M-2 `:827` is before the step, `:846–848` after, `frame` at `:850` — cited so.
M-3 the LED quotation restored with its opening qualifier, *"on the host
model"*. M-4 the 2.2 % "everything else" row added to §6; 6.1's "the rest" made
87 %. M-5 the review record's title updated.

### What the five attempts converged on

Attempts 3–5 each found one more **external per-step read in the shipped
loop** that the previous revision's summary had generalised away (timing,
then the LED pin, then the PC and the status set). The lesson for the track:
**an observation inventory is enumerated from the code's reads, not from the
architecture's intent** — the intent (three coarse sinks) is true and the
enumeration (what the loop actually touches every step) is what Release E
will need.

## Attempt 6 — verdict PASS WITH CONDITIONS (on revision 6; a fresh reviewer; 142 citations checked)

No blocking finding; A1–A5 judged met. Two conditions and four minors, all
confirmed and applied:

C-1 R0483's console transmit ring is a third out-of-model decoupling under
§5's own definition (the wire's 32.8 ms no longer stops machine time) —
added; E4 says three. C-2 the HAL stage that elapses the machine also WRITES a
Denise input from outside (COLOR00 per line, `main.c:2622` → flush site 1) —
added to §4 and to 7.16's writers. M-1 the blitter note now splits the
6.3-point gap into grouping (4.2) and denominator (≈2). M-2 the release
document's E5 carries the 87 % / 2.2 % split. M-3 the governor reads
`timing.cck` twice per field (`main.c:1065`, `:1077`) — cited. M-4 "never a
computation" → "mutates nothing and flushes nothing" (the LED read is derived
from a `const` CIA, `am_cia.c:401–406`).

**Revision 7 is frozen.**
